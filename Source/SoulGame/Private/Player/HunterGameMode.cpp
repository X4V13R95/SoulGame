// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "Player/HunterGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Player/HunterGameState.h"
#include "Player/HunterPlayerState.h"
#include "SoulCore/ItemSpawner.h"
#include "HunterGameInstance.h"
#include "SoulGameStringConstants.h"
#include "GameFramework/GameSession.h"
#include "SoulGameMatchSettingsUtils.h"
#include "SoulCore/Portal.h"
#include "SoulCore/Trap.h"

DEFINE_LOG_CATEGORY(LogHunterGameMode);

#define LOCTEXT_NAMESPACE "HunterGameMode"

AHunterGameMode::AHunterGameMode()
{
	bUseSeamlessTravel = true;
	bTravelToMainMenuAfterMatch = false;
	bDedicatedServerOverrideMatchSettingsFromCommandLine = false;
	bUseUserDefinedMatchSettingsIfAvailable = true;
	bDisconnectLastPlayerEvenIfWeAreWaitingToStart = true;
	bUseReadySystemForMatchStart = false;
	NumPublicConnectionsFromCommmandline = 100;
	NumPlayersReady = 0;
}

void AHunterGameMode::PreInitializeComponents()
{
	Super::PreInitializeComponents();
	
	HunterGameState = GetGameState<AHunterGameState>();
		
	if (IsValid(HunterGameState.Get()))
	{
		MatchSettings = HunterGameState->GetMatchSettings();
		HunterGameState->OnGameTimerStopped.AddDynamic(this, &AHunterGameMode::HandleMatchTimerStopped);
		SetCanToggleReadyStatus(bUseReadySystemForMatchStart);
	}
#if WITH_EDITOR 
	else
	{
		FMessageLog("PIE").Warning(FText::FromString("GameState is not a valid HunterGameState. Cannot manage match timer with this instance."));
	}
#endif

	// Initialize match settings using the user-defined configuration, if present.
	// AHunterGameState::SetupMatchSettings() is called in BeginPlay, at this time MatchSettings in GameState actor
	// still contains default values and GameMode must be synced with the GameInstance.
	if (const UHunterGameInstance* GameInstance = GetGameInstance<UHunterGameInstance>())
	{
		if (FEditableMatchSettings MatchSettingsFromGameInstance; GameInstance->GetMatchSettings(MatchSettingsFromGameInstance) && bUseUserDefinedMatchSettingsIfAvailable)
		{
			MatchSettings.ItemRespawnDelayMaxSeconds = MatchSettingsFromGameInstance.ItemRespawnDelayMaxSeconds;
			MatchSettings.ItemRespawnDelayMinSeconds = MatchSettingsFromGameInstance.ItemRespawnDelayMinSeconds;
			
			if (MatchSettings.ItemRespawnDelayMinSeconds >= MatchSettings.ItemRespawnDelayMaxSeconds)
			{
				UE_LOG(
					LogHunterGameMode,
					Warning,
					TEXT("Invalid item respawn delay settings. Min: %.2f Max: %.2f. Adjusting max to min + 1."),
					MatchSettings.ItemRespawnDelayMinSeconds,
					MatchSettings.ItemRespawnDelayMaxSeconds);

				MatchSettings.ItemRespawnDelayMaxSeconds = MatchSettings.ItemRespawnDelayMinSeconds + 1.0f;
			}
			
			MatchSettings.PointsLostAfterDeath = MatchSettingsFromGameInstance.PointsLostAfterDeath;
			MatchSettings.ItemsPickupPolicy = MatchSettingsFromGameInstance.ItemsPickupPolicy;
			MatchSettings.MatchTimeInSeconds = MatchSettingsFromGameInstance.MatchTimeInSeconds;
			SoulGame::MatchSettingsUtils::Normalize(MatchSettings);
		}
	}
	
	//For dedicated servers commandline arguments (if present) overrides the game instance settings.
	DedicatedServerParseMatchSettingsFromCommandLine();
	
}

void AHunterGameMode::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId,
	FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	
	int32 MaxPlayers = 100;
	
	if (IsRunningDedicatedServer())
	{
		MaxPlayers = NumPublicConnectionsFromCommmandline;
	}
	else if (const UHunterGameInstance* GameInstance = GetGameInstance<UHunterGameInstance>())
	{
		MaxPlayers = GameInstance->NumPublicConnections;
	}

	MaxPlayers = SoulGame::MatchSettingsUtils::ClampPublicConnections(MaxPlayers);
	
	if (NumPlayers >= MaxPlayers)
	{
		UE_LOG(
			LogHunterGameMode,
			Warning,
			TEXT("Connection rejected. Server full. Players=%d MaxPlayers=%d"),
			NumPlayers,
		MaxPlayers);
		
		ErrorMessage = ERROR_SERVER_FULL;
	}
}

void AHunterGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	
	if (!HunterGameState.IsValid() || !IsValid(NewPlayer))
	{
		return;
	}

	if (const auto HunterPlayerState = NewPlayer->GetPlayerState<AHunterPlayerState>())
	{
		HunterGameState->ConnectedPlayers.AddUnique(FPlayerInfo{
			HunterPlayerState->GetPlayerName(),
			HunterPlayerState->GetPlayerId(),
			HunterPlayerState->GetIsReadyToPlay()
		});
		HunterGameState->OnPlayerAdded.Broadcast(
			HunterPlayerState->GetPlayerName(),
			HunterPlayerState->GetPlayerId(),
			HunterPlayerState->GetIsReadyToPlay()
		);
	}
	
	TryStartPreMatchTimer();
}


template <typename TValueType>
void AHunterGameMode::LogCommandLineOverride(const TCHAR* SettingName, const TValueType& Value)
{
	UE_LOG(
		LogHunterGameMode,
		Log,
		TEXT("MatchSettings from command line: %s = %s"),
		SettingName,
		*LexToString(Value)
	);
}

void AHunterGameMode::DedicatedServerParseMatchSettingsFromCommandLine()
{
	FString Value;

	if (FParse::Value(FCommandLine::Get(), TEXT("--numPublicConnections="), Value))
	{
		NumPublicConnectionsFromCommmandline = SoulGame::MatchSettingsUtils::ClampPublicConnections(FCString::Atoi(*Value));
		LogCommandLineOverride(TEXT("NumPublicConnections"), NumPublicConnectionsFromCommmandline);
	}

	if (!IsRunningDedicatedServer() || bCommandlineMatchSettingsSet)
	{
		return;
	}
	
	if (FParse::Value(FCommandLine::Get(), TEXT("--serverLocation="), Value))
	{
		ServerLocation = Value.TrimStartAndEnd();

		UE_LOG(
			LogHunterGameMode,
			Log,
			TEXT("ServerLocation from command line  = \"%s\""),
			*ServerLocation
		);
	}
	
	if (FParse::Value(FCommandLine::Get(), TEXT("--matchTime="), Value))
	{
		CommandLineMatchSettings.MatchTimeInSeconds = FCString::Atof(*Value);
		LogCommandLineOverride(TEXT("MatchTimeInSeconds"), CommandLineMatchSettings.MatchTimeInSeconds);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--preMatchTime="), Value))
	{
		CommandLineMatchSettings.PreMatchTimeInSeconds = FCString::Atof(*Value);
		LogCommandLineOverride(TEXT("PreMatchTimeInSeconds"), CommandLineMatchSettings.PreMatchTimeInSeconds);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--postMatchTime="), Value))
	{
		CommandLineMatchSettings.PostMatchTimeInSeconds = FCString::Atof(*Value);
		LogCommandLineOverride(TEXT("PostMatchTimeInSeconds"), CommandLineMatchSettings.PostMatchTimeInSeconds);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--itemRespawnDelayMin="), Value))
	{
		CommandLineMatchSettings.ItemRespawnDelayMinSeconds = FCString::Atof(*Value);
		LogCommandLineOverride(TEXT("ItemRespawnDelayMinSeconds"), CommandLineMatchSettings.ItemRespawnDelayMinSeconds);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--itemRespawnDelayMax="), Value))
	{
		CommandLineMatchSettings.ItemRespawnDelayMaxSeconds = FCString::Atof(*Value);
		LogCommandLineOverride(TEXT("ItemRespawnDelayMaxSeconds"), CommandLineMatchSettings.ItemRespawnDelayMaxSeconds);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--pointsLostAfterDeath="), Value))
	{
		CommandLineMatchSettings.PointsLostAfterDeath = FCString::Atoi(*Value);
		LogCommandLineOverride(TEXT("PointsLostAfterDeath"), CommandLineMatchSettings.PointsLostAfterDeath);
		bCommandlineMatchSettingsSet = true;
	}

	if (FParse::Value(FCommandLine::Get(), TEXT("--itemsPickupPolicy="), Value))
	{
		const UEnum* Enum = StaticEnum<EPickupPolicy>();
		const int64 EnumValue = Enum ? Enum->GetValueByNameString(Value) : INDEX_NONE;

		if (EnumValue != INDEX_NONE)
		{
			CommandLineMatchSettings.ItemsPickupPolicy = static_cast<EPickupPolicy>(EnumValue);

			UE_LOG(
				LogHunterGameMode,
				Log,
				TEXT("CommandLineMatchSettings from command line: ItemsPickupPolicy = %s"),
				*Enum->GetNameStringByValue(EnumValue)
			);
		}
		else
		{
			UE_LOG(
				LogHunterGameMode,
				Warning,
				TEXT("Invalid command line value for itemsPickupPolicy: '%s'. Using default value: %s."),
				*Value,
				*Enum->GetNameStringByValue(static_cast<int64>(CommandLineMatchSettings.ItemsPickupPolicy))
			);
		}
		
		bCommandlineMatchSettingsSet = true;
	}

	SoulGame::MatchSettingsUtils::Normalize(CommandLineMatchSettings);

	if (bCommandlineMatchSettingsSet && bDedicatedServerOverrideMatchSettingsFromCommandLine)
	{
		MatchSettings = CommandLineMatchSettings;

		if (HunterGameState.IsValid())
		{
			HunterGameState->SetMatchSettings(MatchSettings);
		}

		UE_LOG(LogHunterGameMode, Log, TEXT("MatchSettings overwritten with the ones set on the commandline."));
	}
}

void AHunterGameMode::RemainingPlayersReturnToMenuWithMessage(const FText& InMessage) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();

		if (!IsValid(PC))
		{
			continue;
		}

		PC->ClientReturnToMainMenuWithTextReason(InMessage);
	}
}

void AHunterGameMode::TryStartPreMatchTimer()
{
	if (!IsValid(HunterGameState.Get()))
	{
		return;
	}

	if (!bDelayedStart)
	{
		return;
	}

	if (MatchState != MatchState::WaitingToStart)
	{
		return;
	}

	if (NumPlayers < 2)
	{
		return;
	}

	if (bUseReadySystemForMatchStart && NumPlayersReady <= 0)
	{
		return;
	}

	if (HunterGameState->IsGameTimerActive())
	{
		return;
	}

	if (MatchSettings.PreMatchTimeInSeconds > 0.f)
	{
		HunterGameState->StartGameTimer(MatchSettings.PreMatchTimeInSeconds);
	}
	else
	{
		StartMatch();
	}
}

void AHunterGameMode::LogExitingPlayerName(AController* ExitingController) const
{
	if (!IsValid(ExitingController))
	{
		UE_LOG(LogHunterGameMode, Log, TEXT("A player exited."));
		return;
	}
	
	auto PS = ExitingController->GetPlayerState<APlayerState>();
	if (!IsValid(PS))
	{
		UE_LOG(LogHunterGameMode, Log, TEXT("A player exited."));
		return;
	}
	
	UE_LOG(LogHunterGameMode, Log, TEXT("Player %s exited."), *PS->GetPlayerName())
}

bool AHunterGameMode::AreAllPlayersReady() const
{
	return bUseReadySystemForMatchStart && NumPlayers >= 2 && NumPlayers == NumPlayersReady;
}

void AHunterGameMode::SetCanToggleReadyStatus(const bool bCanToggle) const
{
	if (!HunterGameState.IsValid() || HunterGameState->bCanToggleReadyStatus == bCanToggle)
	{
		return;
	}

	HunterGameState->bCanToggleReadyStatus = bCanToggle;
	HunterGameState->OnRep_CanToggleReadyStatus();
}

void AHunterGameMode::Logout(AController* ExitingController)
{
	if (HunterGameState.IsValid() && IsValid(ExitingController))
	{
		if (const auto HunterPlayerState = ExitingController->GetPlayerState<AHunterPlayerState>())
		{
			if (HunterPlayerState->GetIsReadyToPlay())
			{
				NumPlayersReady = FMath::Max(0, NumPlayersReady - 1);
			}
			
			HunterGameState->ConnectedPlayers.Remove(FPlayerInfo{HunterPlayerState->GetPlayerName(), HunterPlayerState->GetPlayerId()});
			HunterGameState->OnPlayerRemoved.Broadcast(HunterPlayerState->GetPlayerName(), HunterPlayerState->GetPlayerId());
		}
	}
	
	Super::Logout(ExitingController);

	LogExitingPlayerName(ExitingController);

	if (bUseReadySystemForMatchStart && MatchState == MatchState::WaitingToStart && NumPlayersReady <= 0)
	{
		if (HunterGameState.IsValid())
		{
			HunterGameState->StopGameTimer();
		}
	}
	
	const bool bInsufficientPlayers = NumPlayers < 2;
	const bool bShouldReturnToMenu =
		MatchState == MatchState::InProgress ||
		(MatchState == MatchState::WaitingToStart && bDisconnectLastPlayerEvenIfWeAreWaitingToStart);

	if (bInsufficientPlayers && MatchState == MatchState::WaitingToStart)
	{
		if (HunterGameState.IsValid())
		{
			HunterGameState->StopGameTimer();
		}
	}

	if (bInsufficientPlayers && bShouldReturnToMenu)
	{
		RemainingPlayersReturnToMenuWithMessage(LOCTEXT("ReturnToMenuReason","You have been returned to the main menu because no other players remained in the session."));
	}
	
	if (IsRunningDedicatedServer() && bInsufficientPlayers && bShouldReturnToMenu)
	{
		UE_LOG(LogHunterGameMode, Log, TEXT("No player left. Closing dedicated server..."));
		FPlatformMisc::RequestExit(false);
	}
}

void AHunterGameMode::HandleSeamlessTravelPlayer(AController*& C)
{
	Super::HandleSeamlessTravelPlayer(C);
	TryStartPreMatchTimer();
}

void AHunterGameMode::ScheduleRespawn(AController* PlayerToRespawn)
{
	if (!IsValid(PlayerToRespawn))
	{
		return;
	}

	if (RespawnDelaySeconds == 0.f)
	{
		Respawn(PlayerToRespawn);
		return;
	}
	
	FTimerHandle Handle;
	FTimerDelegate Del;
	Del.BindUObject(this, &AHunterGameMode::Respawn, PlayerToRespawn);

	GetWorldTimerManager().SetTimer(Handle, Del, RespawnDelaySeconds, false);
}

void AHunterGameMode::Respawn(AController* PlayerToRespawn)
{
	if (!IsValid(PlayerToRespawn))
		return;
	
	const AHunterPlayerState* PlayerState = PlayerToRespawn->GetPlayerState<AHunterPlayerState>();
	if (!IsValid(PlayerState))
	{
		return;
	}

	if(IsValid(PlayerToRespawn->GetPawn()))
	{
		PlayerToRespawn->GetPawn()->Destroy();
	}
	
	APawn* NewPawn = SpawnDefaultPawnAtTransform(PlayerToRespawn, PlayerState->GetLastValidTransformForRespawn());
	if (!IsValid(NewPawn))
	{
		// fallback
		RestartPlayer(PlayerToRespawn);
		return;
	}

	PlayerToRespawn->Possess(NewPawn);
}

void AHunterGameMode::LeaveMap(const bool bTravelAbsolute)
{
	bAbsolute = bTravelAbsolute;
	SetMatchState(MatchState::LeavingMap);
}

bool AHunterGameMode::GetCommandlineMatchSettings(FMatchSettings& CommandlineSettings) const
{
	if (!IsRunningDedicatedServer() || !bCommandlineMatchSettingsSet)
	{
		return false;
	}
	
	CommandlineSettings = CommandLineMatchSettings;
	
	return true;
}

void AHunterGameMode::HandleLeavingMap()
{

	Super::HandleLeavingMap();
	if (bTravelToMainMenuAfterMatch)
	{
		GameSession->ReturnToMainMenuHost();
		return;
	}
	const FString LevelName = FPackageName::ObjectPathToPackageName(LevelToTravelAfterLeaveMap.ToString()) + TEXT("?listen");
	if (LevelName == "?listen")
	{
		return;
	}

	UE_LOG(LogHunterGameMode, Display, TEXT("Server travelling to URL: %s"), *LevelName);
	GetWorld()->ServerTravel(LevelName, bAbsolute);
}

bool AHunterGameMode::CanModifyPlayerReadyCount(const AHunterPlayerState* PlayerState, const bool bReady) const
{
	if (!IsValid(PlayerState))
	{
		return false;
	}
	
	const bool bOldReady = PlayerState->GetIsReadyToPlay();
	
	return bOldReady != bReady;
}

bool AHunterGameMode::ReadyToStartMatch_Implementation()
{
	if (!bDelayedStart)
	{
		return true;
	}
	
	return HunterGameState.IsValid()
		&& MatchState == MatchState::WaitingToStart
		&& (FMath::IsNearlyEqual(HunterGameState->GetGameTimerRemainingSeconds(), 0.f) || AreAllPlayersReady());
}

bool AHunterGameMode::ReadyToEndMatch_Implementation()
{
	if (!bDelayedStart)
	{
		return false;
	}
	return (HunterGameState.IsValid()
		&& FMath::IsNearlyEqual(HunterGameState->GetGameTimerRemainingSeconds(), 0.f)
		&& MatchState == MatchState::InProgress)
		|| NumPlayers < 2;
}

void AHunterGameMode::SpawnAllItems() const
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsWithInterface(this, UItemSpawner::StaticClass(), FoundActors);
	
	for (AActor* Actor : FoundActors)
	{
		IItemSpawner::Execute_RespawnItem(Actor);
	}
}

void AHunterGameMode::ActivateTraps() const
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsWithInterface(this, UTrap::StaticClass(), FoundActors);
	
	for (AActor* Actor : FoundActors)
	{
		if (ITrap::Execute_AutoActivateTrap(Actor))
		{
			ITrap::Execute_ActivateTrap(Actor);
		}
	}
}

void AHunterGameMode::ActivatePortals() const
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsWithInterface(this, UPortal::StaticClass(), FoundActors);
	
	for (AActor* Actor : FoundActors)
	{
		if (IPortal::Execute_AutoActivatePortal(Actor))
		{
			IPortal::Execute_ActivatePortal(Actor);
		}
	}
}

void AHunterGameMode::SetPlayerReady(AController* Controller, bool bReady)
{
	if (!IsValid(Controller))
	{
		return;
	}

	if (!bUseReadySystemForMatchStart || MatchState != MatchState::WaitingToStart)
	{
		return;
	}
	
	if (AHunterPlayerState* PS = Controller->GetPlayerState<AHunterPlayerState>(); IsValid(PS) && IsValid(HunterGameState.Get()))
	{
		if (!CanModifyPlayerReadyCount(PS, bReady))
		{
			return;
		}
		
		PS->SetReadyToPlay(bReady);
		NumPlayersReady = bReady ? FMath::Min(NumPlayersReady + 1, NumPlayers) : FMath::Max(0, NumPlayersReady - 1);

		if (FPlayerInfo* PlayerInfo = HunterGameState->ConnectedPlayers.FindByKey(FPlayerInfo{PS->GetPlayerName(), PS->GetPlayerId()}))
		{
			PlayerInfo->bIsReady = bReady;
			HunterGameState->OnConnectedPlayersReplicated.Broadcast();
		}
		
		HunterGameState->BroadcastPlayerReadyStatusChanged(PS->GetPlayerName(), PS->GetPlayerId(), bReady);

		if (NumPlayersReady <= 0)
		{
			HunterGameState->StopGameTimer();
		}
		else
		{
			TryStartPreMatchTimer();
		}
	}
}

void AHunterGameMode::HandleMatchHasStarted()
{
	Super::HandleMatchHasStarted();
	SetCanToggleReadyStatus(false);
	
	// Start the match timer only when delayed start is enabled.
	// With delayed start disabled, match flow is controlled manually this is a design choice.
	if (bDelayedStart)
	{
		if (HunterGameState.IsValid())
		{
			HunterGameState->StartGameTimer(MatchSettings.MatchTimeInSeconds);
		}
	}
	
	if (MatchSettings.MatchTimeInSeconds > 0)
	{
		SpawnAllItems();
		ActivateTraps();
		ActivatePortals();
	}
	else
	{
		EndMatch();
	}
}

void AHunterGameMode::HandleMatchIsWaitingToStart()
{
	Super::HandleMatchIsWaitingToStart();
	SetCanToggleReadyStatus(bUseReadySystemForMatchStart);
	
	TryStartPreMatchTimer();
}

void AHunterGameMode::HandleMatchHasEnded()
{
	Super::HandleMatchHasEnded();
	SetCanToggleReadyStatus(false);
	
	if (MatchSettings.PostMatchTimeInSeconds > 0)
	{
		if (HunterGameState.IsValid())
		{
			HunterGameState->StartGameTimer(MatchSettings.PostMatchTimeInSeconds);
		}
	}
	else
	{
		LeaveMap();
	}
}

void AHunterGameMode::HandleMatchTimerStopped_Implementation()
{
	if (MatchState == MatchState::WaitingPostMatch)
	{
		LeaveMap();
	}
}

#undef LOCTEXT_NAMESPACE
