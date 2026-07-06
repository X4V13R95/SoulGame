// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "BlueprintTasks/WaitForHunterGameStateAsyncAction.h"

#include "Engine/World.h"
#include "Player/HunterGameState.h"
#include "TimerManager.h"

UWaitForHunterGameStateAsyncAction* UWaitForHunterGameStateAsyncAction::WaitForHunterGameState(
	UObject* InWorldContextObject,
	float InTimeoutSeconds,
	float InCheckInterval)
{
	UWaitForHunterGameStateAsyncAction* Action =
		NewObject<UWaitForHunterGameStateAsyncAction>();

	Action->WorldContextObject = InWorldContextObject;
	Action->TimeoutSeconds = FMath::Max(0.0f, InTimeoutSeconds);
	Action->CheckInterval = FMath::Max(0.01f, InCheckInterval);

	return Action;
}

void UWaitForHunterGameStateAsyncAction::Activate()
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
		&UWaitForHunterGameStateAsyncAction::CheckGameState,
		CheckInterval,
		true
	);

	CheckGameState();
}

void UWaitForHunterGameStateAsyncAction::CheckGameState()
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

	if (AHunterGameState* GameState =
		World->GetGameState<AHunterGameState>())
	{
		ClearTimer();

		OnReady.Broadcast(GameState);

		SetReadyToDestroy();

		return;
	}

	ElapsedSeconds += CheckInterval;

	if (TimeoutSeconds > 0.0f &&
		ElapsedSeconds >= TimeoutSeconds)
	{
		Timeout();
	}
}

void UWaitForHunterGameStateAsyncAction::ClearTimer()
{
	if (IsValid(WorldContextObject))
	{
		if (UWorld* World = WorldContextObject->GetWorld())
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
		}
	}
}

void UWaitForHunterGameStateAsyncAction::Timeout()
{
	ClearTimer();

	OnTimedOut.Broadcast();

	SetReadyToDestroy();
}