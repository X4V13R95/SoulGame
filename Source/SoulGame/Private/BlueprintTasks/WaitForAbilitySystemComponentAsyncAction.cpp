#include "BlueprintTasks/WaitForAbilitySystemComponentAsyncAction.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

UWaitForAbilitySystemComponentAsyncAction* UWaitForAbilitySystemComponentAsyncAction::WaitForAbilitySystemComponent(
	UObject* InWorldContextObject,
	AActor* InAbilitySystemOwner,
	float InTimeoutSeconds,
	float InCheckInterval)
{
	UWaitForAbilitySystemComponentAsyncAction* Action = NewObject<UWaitForAbilitySystemComponentAsyncAction>();

	Action->WorldContextObject = InWorldContextObject;
	Action->AbilitySystemOwner = InAbilitySystemOwner;
	Action->TimeoutSeconds = FMath::Max(0.0f, InTimeoutSeconds);
	Action->CheckInterval = FMath::Max(0.01f, InCheckInterval);

	return Action;
}

void UWaitForAbilitySystemComponentAsyncAction::Activate()
{
	if (!IsValid(WorldContextObject) || !IsValid(AbilitySystemOwner))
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
		&UWaitForAbilitySystemComponentAsyncAction::CheckAbilitySystemComponent,
		CheckInterval,
		true
	);

	CheckAbilitySystemComponent();
}

void UWaitForAbilitySystemComponentAsyncAction::CheckAbilitySystemComponent()
{
	if (!IsValid(WorldContextObject) || !IsValid(AbilitySystemOwner))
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

	if (UAbilitySystemComponent* AbilitySystemComponent =
		UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AbilitySystemOwner))
	{
		ClearTimer();
		OnReady.Broadcast(AbilitySystemComponent);
		SetReadyToDestroy();
		return;
	}

	ElapsedSeconds += CheckInterval;
	if (TimeoutSeconds > 0.0f && ElapsedSeconds >= TimeoutSeconds)
	{
		Timeout();
	}
}

void UWaitForAbilitySystemComponentAsyncAction::ClearTimer()
{
	if (IsValid(WorldContextObject))
	{
		if (UWorld* World = WorldContextObject->GetWorld())
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
		}
	}
}

void UWaitForAbilitySystemComponentAsyncAction::Timeout()
{
	ClearTimer();
	OnTimedOut.Broadcast();
	SetReadyToDestroy();
}
