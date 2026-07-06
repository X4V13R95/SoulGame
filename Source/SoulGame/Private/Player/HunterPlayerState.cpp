// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "Player/HunterPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Player/HunterGameMode.h"
#include "Player/HunterGameState.h"

void AHunterPlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHunterPlayerState, PlayerScore)
	DOREPLIFETIME(AHunterPlayerState, bReadyToPlay)
	DOREPLIFETIME(AHunterPlayerState, AssignedMannyColor)
	DOREPLIFETIME_CONDITION(AHunterPlayerState, AvatarClass, COND_OwnerOnly)
}

void AHunterPlayerState::SetAvatarClass(const TSubclassOf<AHunterCharacter>& NewAvatarClass)
{
	if (!HasAuthority())
	{
		return;
	}
	
	AvatarClass = NewAvatarClass;
}

void AHunterPlayerState::SetMannyColor(const FLinearColor& MannyColorToAssign)
{
	if (!HasAuthority())
	{
		return;
	}
	
	AssignedMannyColor = MannyColorToAssign;
	OnRep_AssignedMannyColor();
}

void AHunterPlayerState::SetReadyToPlay(const bool bInReadyToPlay)
{
	if (!HasAuthority())
	{
		return;
	}
	
	bReadyToPlay = bInReadyToPlay;
	OnRep_ReadyToPlay();
}

void AHunterPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);

	AHunterPlayerState* HunterPlayerState = Cast<AHunterPlayerState>(PlayerState);
	if (!IsValid(HunterPlayerState))
	{
		return;
	}
	
	HunterPlayerState->PlayerScore = PlayerScore;
	HunterPlayerState->AvatarClass = AvatarClass;
	HunterPlayerState->AssignedMannyColor = AssignedMannyColor;
}

void AHunterPlayerState::AddSoul(const ESoulState State, const int32 Delta)
{
	if (!HasAuthority()) return;

	PlayerScore.TotalPoints += Delta;
	auto& SoulCounts = PlayerScore.CapturedSouls;
	
	for (FCapturedSoulCount& Entry : SoulCounts)
	{
		if (Entry.SoulState == State)
		{
			Entry.Count = FMath::Max(0, ++Entry.Count);
			OnRep_PlayerScore();
			return;
		}
	}
	
	FCapturedSoulCount NewEntry;
	NewEntry.SoulState = State;
	NewEntry.Count = 1;

	SoulCounts.Add(NewEntry);
	OnRep_PlayerScore();
}

void AHunterPlayerState::PlayerDead()
{
	if (!HasAuthority() || !IsValid(GetWorld())) return;

	const AHunterGameState* GameState = Cast<AHunterGameState>(GetWorld()->GetGameState());
	if (!IsValid(GameState))
	{
		return;
	}
	
	PlayerScore.TotalPoints = PlayerScore.TotalPoints - GameState->GetMatchSettings().PointsLostAfterDeath;
	++PlayerScore.Deaths;
	OnRep_PlayerScore();
	
	StartRespawnTimer();
}

void AHunterPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();
	PlayerScore.PlayerName = GetPlayerName();
}

void AHunterPlayerState::StartRespawnTimer()
{
	if (!HasAuthority())
	{
		return;
	}

	const AHunterGameMode* GameMode = Cast<AHunterGameMode>(GetWorld()->GetAuthGameMode());
	if (!IsValid(GameMode))
	{
		return;
	}
	
	const float Now = GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
	RespawnAvailableAtServerTime = Now + GameMode->GetRespawnDelaySeconds();
	OnRep_RespawnAvailableAtServerTime();
}

void AHunterPlayerState::OnRep_PlayerScore() const
{
	OnPlayerScoreChanged.Broadcast(PlayerScore);
}

void AHunterPlayerState::OnRep_ReadyToPlay()
{
	OnReadyToPlayReplicated.Broadcast(bReadyToPlay);
}

void AHunterPlayerState::OnRep_AssignedMannyColor()
{
	bAssignedMannyColorReplicated = true;
	OnAssignedMannyColorReplicatedEvent.Broadcast(AssignedMannyColor);
}

void AHunterPlayerState::OnRep_RespawnAvailableAtServerTime() const
{
	OnRespawnTimeUpdated.Broadcast();
}
