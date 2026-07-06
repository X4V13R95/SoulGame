#include "BlueprintTasks/MonitorPingAsyncAction.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "TimerManager.h"

UMonitorPingAsyncAction* UMonitorPingAsyncAction::MonitorPingThreshold(
	UObject* InWorldContextObject,
	APlayerController* InPlayerController,
	float InPingThresholdMs,
	float InCheckInterval)
{
	UMonitorPingAsyncAction* Action = NewObject<UMonitorPingAsyncAction>();

	Action->WorldContextObject = InWorldContextObject;
	Action->PlayerController = InPlayerController;
	Action->PingThresholdMs = FMath::Max(0.0f, InPingThresholdMs);
	Action->CheckInterval = FMath::Max(0.1f, InCheckInterval);

	return Action;
}

void UMonitorPingAsyncAction::Activate()
{
	if (!IsValid(WorldContextObject) || !IsValid(PlayerController))
	{
		SetReadyToDestroy();
		return;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		SetReadyToDestroy();
		return;
	}

	World->GetTimerManager().SetTimer(
		TimerHandle,
		this,
		&UMonitorPingAsyncAction::CheckPing,
		CheckInterval,
		true
	);

	CheckPing();
}

void UMonitorPingAsyncAction::CheckPing()
{
	if (!IsValid(PlayerController))
	{
		StopMonitoring();
		return;
	}

	APlayerState* PlayerState = PlayerController->PlayerState;
	if (!IsValid(PlayerState))
	{
		return;
	}

	const float CurrentPingMs = PlayerState->GetPingInMilliseconds();

	const bool bIsAboveThreshold = CurrentPingMs > PingThresholdMs;

	if (bIsAboveThreshold && !bWasAboveThreshold)
	{
		bWasAboveThreshold = true;
		OnPingExceeded.Broadcast(CurrentPingMs);
	}
	else if (!bIsAboveThreshold && bWasAboveThreshold)
	{
		bWasAboveThreshold = false;
		OnPingRecovered.Broadcast(CurrentPingMs);
	}
}

void UMonitorPingAsyncAction::StopMonitoring()
{
	if (IsValid(WorldContextObject))
	{
		if (UWorld* World = WorldContextObject->GetWorld())
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
		}
	}

	SetReadyToDestroy();
}