#include "BlueprintTasks/WaitForHunterPlayerStateAsyncAction.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/HunterPlayerState.h"
#include "TimerManager.h"

UWaitForHunterPlayerStateAsyncAction* UWaitForHunterPlayerStateAsyncAction::WaitForHunterPlayerState(
	UObject* InWorldContextObject,
	float InTimeoutSeconds,
	float InCheckInterval)
{
	UWaitForHunterPlayerStateAsyncAction* Action = NewObject<UWaitForHunterPlayerStateAsyncAction>();

	Action->WorldContextObject = InWorldContextObject;
	Action->TimeoutSeconds = FMath::Max(0.0f, InTimeoutSeconds);
	Action->CheckInterval = FMath::Max(0.01f, InCheckInterval);

	return Action;
}

void UWaitForHunterPlayerStateAsyncAction::Activate()
{
	if (!IsValid(WorldContextObject))
	{
		Timeout();
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		Timeout();
		return;
	}

	RegisterWithGameInstance(WorldContextObject);

	World->GetTimerManager().SetTimer(
		TimerHandle,
		this,
		&UWaitForHunterPlayerStateAsyncAction::CheckPlayerState,
		CheckInterval,
		true
	);

	CheckPlayerState();
}

void UWaitForHunterPlayerStateAsyncAction::CheckPlayerState()
{
	if (!IsValid(WorldContextObject))
	{
		Timeout();
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		Timeout();
		return;
	}

	const APlayerController* PlayerController = World->GetFirstPlayerController();
	if (IsValid(PlayerController))
	{
		if (AHunterPlayerState* PlayerState = PlayerController->GetPlayerState<AHunterPlayerState>())
		{
			ClearTimer();
			OnReady.Broadcast(PlayerState);
			SetReadyToDestroy();
			return;
		}
	}

	ElapsedSeconds += CheckInterval;
	if (TimeoutSeconds > 0.0f && ElapsedSeconds >= TimeoutSeconds)
	{
		Timeout();
	}
}

void UWaitForHunterPlayerStateAsyncAction::ClearTimer()
{
	if (IsValid(WorldContextObject))
	{
		if (UWorld* World = WorldContextObject->GetWorld())
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
		}
	}
}

void UWaitForHunterPlayerStateAsyncAction::Timeout()
{
	ClearTimer();
	OnTimedOut.Broadcast();
	SetReadyToDestroy();
}