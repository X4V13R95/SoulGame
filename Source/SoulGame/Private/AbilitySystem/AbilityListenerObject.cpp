/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#include "AbilitySystem/AbilityListenerObject.h"

#include "AbilitySystem/SoulGameAbilitySystem.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayTagContainer.h"

void UAbilityListenerObject::Setup(UAbilitySystemComponent* AbilitySystemComponent)
{
	StopListening();
	ObservedASC = Cast<USoulGameAbilitySystem>(AbilitySystemComponent);
}

void UAbilityListenerObject::StartListening()
{
	// Avoid duplicate bindings if called multiple times.
	StopListening();

	USoulGameAbilitySystem* ASC = ObservedASC.Get();
	if (!IsValid(ASC))
	{
		return;
	}

	// Ability Given
	ASC->OnAbilityGiven.AddUObject(this, &UAbilityListenerObject::HandleAbilityGiven);

	// Ability Removed
	ASC->OnAbilityRemoved.AddUObject(this, &UAbilityListenerObject::HandleAbilityRemoved);

	// Ability Activated
	ASC->AbilityActivatedCallbacks.AddUObject(this, &UAbilityListenerObject::HandleAbilityActivated);

	// Ability Ended / Deactivated
	ASC->AbilityEndedCallbacks.AddUObject(this, &UAbilityListenerObject::HandleAbilityDeactivated);

	// Ability Failed
	ASC->AbilityFailedCallbacks.AddUObject(this, &UAbilityListenerObject::HandleAbilityFailed);
}

void UAbilityListenerObject::StopListening()
{
	if (USoulGameAbilitySystem* ASC = ObservedASC.Get())
	{
		ASC->OnAbilityGiven.RemoveAll(this);
		ASC->OnAbilityRemoved.RemoveAll(this);
		ASC->AbilityActivatedCallbacks.RemoveAll(this);
		ASC->AbilityEndedCallbacks.RemoveAll(this);
		ASC->AbilityFailedCallbacks.RemoveAll(this);
	}
}

void UAbilityListenerObject::BeginDestroy()
{
	StopListening();
	Super::BeginDestroy();
}

static FGameplayTag GetFirstAssetTagSafe(const UGameplayAbility* Ability)
{
	if (!Ability)
	{
		return FGameplayTag();
	}

	const FGameplayTagContainer& Tags = Ability->GetAssetTags();

	return Tags.Num() > 0 ? Tags.First() : FGameplayTag();
}

void UAbilityListenerObject::HandleAbilityGiven(FGameplayAbilitySpec& Spec, const float TimeRemaining) const
{
	if (!Spec.Ability)
	{
		return;
	}

	const FGameplayTag AbilityTag = GetFirstAssetTagSafe(Spec.Ability);
	if (!AbilityTag.IsValid())
	{
		return;
	}

	OnAbilityGiven.Broadcast(AbilityTag, Spec, TimeRemaining);
}

void UAbilityListenerObject::HandleAbilityRemoved(FGameplayAbilitySpec& Spec) const
{
	if (!Spec.Ability)
	{
		return;
	}

	const FGameplayTag AbilityTag = GetFirstAssetTagSafe(Spec.Ability);
	if (!AbilityTag.IsValid())
	{
		return;
	}

	OnAbilityRemoved.Broadcast(AbilityTag);
}

void UAbilityListenerObject::HandleAbilityActivated(UGameplayAbility* Ability) const
{
	const FGameplayTag AbilityTag = GetFirstAssetTagSafe(Ability);
	if (!AbilityTag.IsValid())
	{
		return;
	}

	OnAbilityActivated.Broadcast(AbilityTag);
}

void UAbilityListenerObject::HandleAbilityDeactivated(UGameplayAbility* Ability) const
{
	const FGameplayTag AbilityTag = GetFirstAssetTagSafe(Ability);
	if (!AbilityTag.IsValid())
	{
		return;
	}

	OnAbilityDeactivated.Broadcast(AbilityTag);
}

void UAbilityListenerObject::HandleAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& TagContainer) const
{
	const FGameplayTag AbilityTag = GetFirstAssetTagSafe(Ability);
	if (!AbilityTag.IsValid())
	{
		return;
	}

	// Treat "failed" as a deactivation for UI purposes (same as your original behavior).
	OnAbilityDeactivated.Broadcast(AbilityTag);
}