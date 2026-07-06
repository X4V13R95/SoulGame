// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "SoulGameAbilitySystem.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGiveAbilitySignature, FGameplayAbilitySpec& /*Spec*/, float /*TimeRemaining*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnRemoveAbilitySignature, FGameplayAbilitySpec&)

UCLASS(ClassGroup=(SoulGame), meta=(BlueprintSpawnableComponent))
class SOULGAME_API USoulGameAbilitySystem : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	FOnGiveAbilitySignature OnAbilityGiven;
	FOnRemoveAbilitySignature OnAbilityRemoved;
	
	float GetTotalRemainingForAbilityTag(const FGameplayTag AbilityTag);

protected:
	virtual void OnGiveAbility(FGameplayAbilitySpec& AbilitySpec) override;
	virtual void OnRemoveAbility(FGameplayAbilitySpec& AbilitySpec) override;

	UFUNCTION(NetMulticast, Reliable)
	void BroadcastAbilityGiven(FGameplayAbilitySpec AbilitySpec, const float ServerTimeRemaining, const float ServerWorldTimeAtSend);

	UFUNCTION(NetMulticast, Reliable)
	void BroadcastAbilityRemoved(FGameplayAbilitySpec AbilitySpec);

private:
	bool TryGetGrantingGEDuration(
		const FGameplayAbilitySpec& AbilitySpec,
		float& OutDuration,
		float& OutTimeRemaining
	) const;

	float CompensateServerTimeRemaining(float ServerTimeRemaining, float ServerWorldTimeAtSend) const;
};
