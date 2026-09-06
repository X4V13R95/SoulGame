// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilitySystem/Abilities/HunterGameplayAbility.h"

#include "AbilitySystemComponent.h"
#include "SoulGameBlueprintFunctionLibrary.h"

UHunterGameplayAbility::UHunterGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	bHasInitVariables = false;
}

void UHunterGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                             const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                             const FGameplayEventData* TriggerEventData)
{
	InitAbilityVariables();
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

bool UHunterGameplayAbility::TryCommitAbility(const TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, const float AbilityCost,
                                              const TSubclassOf<UGameplayEffect> CooldownEffectClass, const FGameplayTag CooldownSetByCallerTag, const float AbilityCooldownInSeconds) const
{
	if (!CanApplyAbilityCooldown(CooldownEffectClass))
	{
		return false;
	}
	
	if (!CanApplyAbilityCost(CostEffectClass, CostSetByCallerTag, AbilityCost))
	{
		return false;
	}
	
	if (!TryCommitAbilityCost(CostEffectClass, CostSetByCallerTag, AbilityCost))
	{
		return false;
	}
	if (!TryCommitAbilityCooldown(CooldownEffectClass, CooldownSetByCallerTag, AbilityCooldownInSeconds))
	{
		return false;
	}
	
	return true;
}

bool UHunterGameplayAbility::TryCommitAbilityCost(const TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, const float AbilityCost) const
{
	const UAbilitySystemComponent* Asc =  GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(Asc) || !IsValid(CostEffectClass))
	{
		return false;
	}
	
	
	FGameplayEffectSpecHandle CostEffectSpec;
	if (!CanApplyAbilityCost(CostEffectClass, CostSetByCallerTag, AbilityCost, &CostEffectSpec))
	{
		return false;
	}
	
	auto _ = ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, CostEffectSpec);
	
	return true;
}

bool UHunterGameplayAbility::TryCommitAbilityCooldown(const TSubclassOf<UGameplayEffect> CooldownEffectClass, const FGameplayTag CooldownSetByCallerTag,
                                                      const float AbilityCooldownInSeconds) const
{
	const UAbilitySystemComponent* Asc =  GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(Asc) || !IsValid(CooldownEffectClass))
	{
		return false;
	}

	if (!CanApplyAbilityCooldown(CooldownEffectClass))
	{
		return false;
	}

	const auto EffectContext = Asc->MakeEffectContext();
	const auto CostEffectSpec = Asc->MakeOutgoingSpec(CooldownEffectClass, 0.f, EffectContext);
	CostEffectSpec.Data.Get()->SetSetByCallerMagnitude(CooldownSetByCallerTag, AbilityCooldownInSeconds);
	
	const auto ActiveHandle = ApplyGameplayEffectSpecToOwner(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, CostEffectSpec);
	
	return ActiveHandle.IsValid();
}

void UHunterGameplayAbility::InitAbilityVariables()
{
	//Init this ability variables once
	if (!bHasInitVariables)
	{
		K2_InitAbilityVariables();
		bHasInitVariables = true;
	}
}

bool UHunterGameplayAbility::CanApplyAbilityCooldown(const TSubclassOf<UGameplayEffect> CooldownEffectClass) const
{
	const UAbilitySystemComponent* Asc =  GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(Asc) || !IsValid(CooldownEffectClass))
	{
		return false;
	}
	
	if (const FGameplayTagContainer& CooldownTags = CooldownEffectClass->GetDefaultObject<UGameplayEffect>()->GetGrantedTags(); !CooldownTags.IsEmpty())
	{
		if (Asc->HasAnyMatchingGameplayTags(CooldownTags))
		{
			
			return false;
		}
	}
	return true;
}

bool UHunterGameplayAbility::CanApplyAbilityCost(const TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, const float AbilityCost, FGameplayEffectSpecHandle* CostEffectSpecHandle) const
{
	const UAbilitySystemComponent* Asc =  GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(Asc) || !IsValid(CostEffectClass))
	{
		return false;
	}
	
	const auto EffectContext = Asc->MakeEffectContext();
	const auto CostEffectSpec = Asc->MakeOutgoingSpec(CostEffectClass, 0.f, EffectContext);
	CostEffectSpec.Data.Get()->SetSetByCallerMagnitude(CostSetByCallerTag, AbilityCost * -1);
	
	if (!USoulGameBlueprintFunctionLibrary::CanApplyAttributeModifiers(Asc, CostEffectSpec, 0.f, EffectContext))
	{
		return false;
	}
	
	if (CostEffectSpecHandle)
	{
		*CostEffectSpecHandle = CostEffectSpec;
	}
	
	return true;
}
