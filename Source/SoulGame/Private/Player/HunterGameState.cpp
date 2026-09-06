// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "Player/HunterGameState.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HunterGameInstance.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Player/HunterGameMode.h"
#include "SoulGameMatchSettingsUtils.h"

DEFINE_LOG_CATEGORY(LogHunterGameState)

AHunterGameState::AHunterGameState()
{
	TimerEndTimeServer = 0.f;
	TimerStartTimeServer = 0.f;
	TimerDurationSeconds = 0.f;

	bTimerActive = false;
	bTimerPaused = false;
	PausedRemainingSeconds = 0.f;
}

void AHunterGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHunterGameState, TimerEndTimeServer);
	DOREPLIFETIME(AHunterGameState, TimerStartTimeServer);
	DOREPLIFETIME(AHunterGameState, TimerDurationSeconds);
	DOREPLIFETIME(AHunterGameState, bTimerActive);
	DOREPLIFETIME(AHunterGameState, bTimerPaused);
	DOREPLIFETIME(AHunterGameState, PausedRemainingSeconds);
	DOREPLIFETIME(AHunterGameState, ConnectedPlayers);
	DOREPLIFETIME(AHunterGameState, bCanToggleReadyStatus);
}

void AHunterGameState::OnRep_MatchState()
{
	Super::OnRep_MatchState();
	OnMatchStateChanged.Broadcast();
}

void AHunterGameState::WarnNotAuthoritativeCall(const TCHAR* FuncName) const
{
	if (!HasAuthority())
	{
		UE_LOG(LogHunterGameState, Warning,
			TEXT("%s called on a client. This function is server-only."),
			FuncName);
	}
}

float AHunterGameState::GetNowServerTime() const
{
	/**
	 * IMPORTANT:
	 * - On the server: this is the real authoritative server time.
	 * - On clients: this is a synchronized estimate automatically maintained by GameState.
	 */
	const float ServerTime = GetServerWorldTimeSeconds();
	if (HasAuthority())
	{
		return ServerTime;
	}

	return ServerTime + (GetLocalRoundTripTimeSeconds() * 0.5f);
}

float AHunterGameState::GetLocalRoundTripTimeSeconds() const
{
	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return 0.f;
	}

	const APlayerController* PlayerController = World->GetFirstPlayerController();
	const APlayerState* PlayerState = IsValid(PlayerController)
		? PlayerController->GetPlayerState<APlayerState>()
		: nullptr;

	return IsValid(PlayerState)
		? FMath::Max(0.f, PlayerState->GetPingInMilliseconds() * 0.001f)
		: 0.f;
}

void AHunterGameState::BroadcastTimerChanged_Implementation(bool bStarted)
{
	if (bStarted)
	{
		OnGameTimerStarted.Broadcast();
	}
	else
	{
		OnGameTimerStopped.Broadcast();
	}
}

void AHunterGameState::StartGameTimer(float InDurationSeconds)
{
	if (!HasAuthority())
	{
		WarnNotAuthoritativeCall(TEXT("StartGameTimer"));
		return;
	}

	const float ClampedDuration = FMath::Max(0.f, InDurationSeconds);

	TimerDurationSeconds = ClampedDuration;
	TimerStartTimeServer = GetNowServerTime();
	TimerEndTimeServer = TimerStartTimeServer + TimerDurationSeconds;

	bTimerActive = (TimerDurationSeconds > 0.f);
	bTimerPaused = false;
	PausedRemainingSeconds = 0.f;

	GetWorld()->GetTimerManager().ClearTimer(GameTimerEndHandle);
	
	// Fire server-side event immediately.
	// Clients will react via OnRep callbacks.
	if (bTimerActive)
	{
		GetWorld()->GetTimerManager().SetTimer(
			GameTimerEndHandle,
			this,
			&AHunterGameState::HandleGameTimerFinished,
			TimerDurationSeconds,
			false
		);
		
		BroadcastTimerChanged(true);
	}
	else
	{
		BroadcastTimerChanged(false);
	}
}

void AHunterGameState::StopGameTimer()
{
	if (!HasAuthority())
	{
		WarnNotAuthoritativeCall(TEXT("StopGameTimer"));
		return;
	}

	const bool bWasActive = bTimerActive;

	TimerEndTimeServer = 0.f;
	TimerStartTimeServer = 0.f;
	TimerDurationSeconds = 0.f;

	bTimerActive = false;
	bTimerPaused = false;
	PausedRemainingSeconds = 0.f;

	if (bWasActive)
	{
		GetWorld()->GetTimerManager().ClearTimer(GameTimerEndHandle);
		BroadcastTimerChanged(false);
	}
}

void AHunterGameState::SetGameTimerPaused(bool bPause)
{
	if (!HasAuthority())
	{
		WarnNotAuthoritativeCall(TEXT("SetGameTimerPaused"));
		return;
	}

	if (!bTimerActive)
	{
		return;
	}

	if (bPause)
	{
		if (!bTimerPaused)
		{
			// Enter pause: freeze remaining time
			GetWorld()->GetTimerManager().ClearTimer(GameTimerEndHandle);
			PausedRemainingSeconds = GetGameTimerRemainingSeconds();
			bTimerPaused = true;

			OnGameTimerPausedChanged.Broadcast(true);
		}
	}
	else
	{
		if (bTimerPaused)
		{
			// Resume: rebuild EndTime from the frozen remaining value
			const float Remaining = FMath::Max(0.f, PausedRemainingSeconds);
			const float Now = GetNowServerTime();
			TimerEndTimeServer = Now + Remaining;

			bTimerPaused = false;
			PausedRemainingSeconds = 0.f;

			GetWorld()->GetTimerManager().ClearTimer(GameTimerEndHandle);
			if (Remaining > 0.f)
			{
				GetWorld()->GetTimerManager().SetTimer(
					GameTimerEndHandle,
					this,
					&AHunterGameState::HandleGameTimerFinished,
					Remaining,
					false
				);
				OnGameTimerPausedChanged.Broadcast(false);
			}
			else
			{
				HandleGameTimerFinished();
			}
		}
	}
}

float AHunterGameState::GetGameTimerRemainingSeconds() const
{
	if (!bTimerActive)
	{
		return -1.f;
	}

	if (bTimerPaused)
	{
		return FMath::Max(0.f, PausedRemainingSeconds);
	}

	const float Now = GetNowServerTime();
	return FMath::Max(0.f, TimerEndTimeServer - Now);
}

float AHunterGameState::GetGameTimerElapsedSeconds() const
{
	if (!bTimerActive || TimerDurationSeconds <= 0.f)
	{
		return 0.f;
	}

	const float Remaining = GetGameTimerRemainingSeconds();
	const float Elapsed = TimerDurationSeconds - Remaining;
	return FMath::Clamp(Elapsed, 0.f, TimerDurationSeconds);
}

float AHunterGameState::GetGameTimerProgress01() const
{
	if (!bTimerActive || TimerDurationSeconds <= 0.f)
	{
		return 0.f;
	}

	return FMath::Clamp(GetGameTimerElapsedSeconds() / TimerDurationSeconds, 0.f, 1.f);
}

void AHunterGameState::SetMatchSettings(const FMatchSettings& NewMatchSettings)
{
	if (!HasAuthority())
	{
		WarnNotAuthoritativeCall(TEXT("SetMatchSettings"));
		return;
	}

	MatchSettings = NewMatchSettings;
	SoulGame::MatchSettingsUtils::Normalize(MatchSettings);
}

void AHunterGameState::SetupMatchSettings()
{
	if (!GetWorld())
	{
		return;
	}

	if (const AHunterGameMode* GameMode = GetWorld()->GetAuthGameMode<AHunterGameMode>())
	{
		SetMatchSettings(GameMode->GetMatchSettings());
		UE_LOG(LogHunterGameState, Log, TEXT("Match settings synced from HunterGameMode."))
		return;
	}

	UHunterGameInstance* GameInstance = Cast<UHunterGameInstance>(GetWorld()->GetGameInstance());
	if (IsValid(GameInstance))
	{
		FEditableMatchSettings UserMatchSettings;
		if (GameInstance->GetMatchSettings(UserMatchSettings))
		{
			MatchSettings.ItemRespawnDelayMaxSeconds = UserMatchSettings.ItemRespawnDelayMaxSeconds;
			MatchSettings.ItemRespawnDelayMinSeconds = UserMatchSettings.ItemRespawnDelayMinSeconds;
			MatchSettings.MatchTimeInSeconds = UserMatchSettings.MatchTimeInSeconds;
			MatchSettings.PointsLostAfterDeath = UserMatchSettings.PointsLostAfterDeath;
			MatchSettings.ItemsPickupPolicy = UserMatchSettings.ItemsPickupPolicy;
			UE_LOG(LogHunterGameState, Log, TEXT("Overwritten default match settings with the new one set by the user."))
		}
		else
		{
			UE_LOG(LogHunterGameState, Log, TEXT("No match settings set by the user. Default will be used."))
		}
	}
}

void AHunterGameState::BeginPlay()
{
	Super::BeginPlay();
	
	if (!HasAuthority())
	{
		return;
	}
	
	SetupMatchSettings();
}

void AHunterGameState::OnRep_TimerEndTimeServer()
{
	// EndTime changed usually means a start or resume.
	// Avoid firing events if the timer is not active.
	if (bTimerActive && !bTimerPaused && TimerEndTimeServer > 0.f)
	{
		BroadcastTimerChanged(true);
	}
}

void AHunterGameState::OnRep_TimerFlags()
{
	// Handle state changes replicated to clients.
	// Note: flags and timestamps may arrive in different frames,
	// so logic here must stay simple and defensive.

	if (!bTimerActive)
	{
		BroadcastTimerChanged(false);
		return;
	}

	OnGameTimerPausedChanged.Broadcast(bTimerPaused);
}

void AHunterGameState::OnRep_ConnectedPlayers(const TArray<FPlayerInfo>& Old)
{
	for (const FPlayerInfo& NewPlayer : ConnectedPlayers)
	{
		if (!Old.Contains(NewPlayer))
		{
			OnPlayerAdded.Broadcast(NewPlayer.PlayerName, NewPlayer.PlayerId, NewPlayer.bIsReady);
		}
	}

	for (const FPlayerInfo& OldPlayer : Old)
	{
		if (!ConnectedPlayers.Contains(OldPlayer))
		{
			OnPlayerRemoved.Broadcast(OldPlayer.PlayerName, OldPlayer.PlayerId);
		}
	}
	
	OnConnectedPlayersReplicated.Broadcast();
}

void AHunterGameState::OnRep_CanToggleReadyStatus()
{
	OnCanToggleReadyStatusChanged.Broadcast(bCanToggleReadyStatus);
}

void AHunterGameState::BroadcastPlayerReadyStatusChanged_Implementation(const FString& PlayerName, const int32 PlayerId, const bool bIsReady)
{
	OnPlayerReadyStatusChanged.Broadcast(PlayerName, PlayerId, bIsReady);
}

void AHunterGameState::HandleGameTimerFinished()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!bTimerActive || bTimerPaused)
	{
		return;
	}

	StopGameTimer();
}
