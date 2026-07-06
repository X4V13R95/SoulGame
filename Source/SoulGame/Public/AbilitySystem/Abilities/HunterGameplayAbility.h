// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "HunterGameplayAbility.generated.h"

class UAbilitiesDataConfig;
/**
 * 
 */
UCLASS()
class SOULGAME_API UHunterGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()
	
public:
	UHunterGameplayAbility();
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
protected:
	UFUNCTION(BlueprintCallable, BlueprintPure = "false")
	bool TryCommitAbility(TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, float AbilityCost, TSubclassOf<UGameplayEffect> CooldownEffectClass, const FGameplayTag CooldownSetByCallerTag, float AbilityCooldownInSeconds) const;
	
	UFUNCTION(BlueprintCallable, BlueprintPure = "false")
	bool TryCommitAbilityCost(TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, float AbilityCost) const;

	UFUNCTION(BlueprintCallable, BlueprintPure = "false")
	bool TryCommitAbilityCooldown(TSubclassOf<UGameplayEffect> CooldownEffectClass, const FGameplayTag CooldownSetByCallerTag, float AbilityCooldownInSeconds) const;

	//Used by blueprints to init custom ability config from AbilitiesConfig
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName="Init Ability Variables"))
	void K2_InitAbilityVariables();
	
	void InitAbilityVariables();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Configuration Data")
	TObjectPtr<UAbilitiesDataConfig> AbilitiesConfig;
	
private:
	bool CanApplyAbilityCooldown(TSubclassOf<UGameplayEffect> CooldownEffectClass) const;
	bool CanApplyAbilityCost(TSubclassOf<UGameplayEffect> CostEffectClass, const FGameplayTag CostSetByCallerTag, float AbilityCost, FGameplayEffectSpecHandle* CostEffectSpecHandle = nullptr) const;

	bool bHasInitVariables;
};
