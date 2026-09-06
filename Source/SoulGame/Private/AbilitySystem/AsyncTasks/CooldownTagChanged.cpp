// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilitySystem/AsyncTasks/CooldownTagChanged.h"

#include "AbilitySystemComponent.h"

void UCooldownTagChanged::EndTask()
{
	if (IsValid(SourceAbilitySystem.Get()))
	{
		SourceAbilitySystem->RegisterGameplayTagEvent(SourceTagToWatch, EGameplayTagEventType::NewOrRemoved).RemoveAll(this);
	}
	SetReadyToDestroy();
	MarkAsGarbage();
}

UCooldownTagChanged* UCooldownTagChanged::WatchCooldownTag(
	UAbilitySystemComponent* TargetAbilitySystem, const FGameplayTag CooldownTagToWatch)
{
	if (!IsValid(TargetAbilitySystem))
	{
		return nullptr;
	}
	
	UCooldownTagChanged* CooldownTagChangedTask = NewObject<UCooldownTagChanged>();
	
	CooldownTagChangedTask->SourceAbilitySystem = TargetAbilitySystem;
	CooldownTagChangedTask->SourceTagToWatch = CooldownTagToWatch;

	TargetAbilitySystem->RegisterGameplayTagEvent(CooldownTagToWatch, EGameplayTagEventType::NewOrRemoved).AddUObject(CooldownTagChangedTask, &UCooldownTagChanged::CooldownTagChanged);
	return CooldownTagChangedTask;
}

void UCooldownTagChanged::CooldownTagChanged(const FGameplayTag ChangedTag, int32 Count) const
{
	if (Count > 0)
	{
		OnCooldownTagAdded.Broadcast();
	}
	else
	{
		OnCooldownTagRemoved.Broadcast();
	}
}
