/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "AbilityListenerObject.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class USoulGameAbilitySystem;
struct FGameplayAbilitySpec;

/** Ability (tag, timeRemainingSeconds) - time is server-synced/authority-provided. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(
	FOnAbilityGivenSignature,
	const FGameplayTag&, AbilityTag,
	const FGameplayAbilitySpec&, AbilitySpec,
	float, TimeRemainingSeconds
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnAbilityRemovedSignature,
	const FGameplayTag&, AbilityTag
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnAbilityActivatedSignature,
	const FGameplayTag&, AbilityTag
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnAbilityDeactivatedSignature,
	const FGameplayTag&, AbilityTag
);

/**
 * Listener UObject that bridges native ASC callbacks to Blueprint/UI.
 *
 * Important:
 * - Delegates are NOT auto-removed by Unreal; this object unbinds in StopListening/BeginDestroy.
 * - Safe to call StartListening/StopListening multiple times.
 */
UCLASS(BlueprintType)
class SOULGAME_API UAbilityListenerObject : public UObject
{
	GENERATED_BODY()

public:
	/** Assign the ASC to observe (does not bind delegates). */
	UFUNCTION(BlueprintCallable)
	void Setup(UAbilitySystemComponent* AbilitySystemComponent);

	/** Bind callbacks. */
	UFUNCTION(BlueprintCallable)
	void StartListening();

	/** Unbind callbacks (safe to call multiple times). */
	UFUNCTION(BlueprintCallable)
	void StopListening();

	virtual void BeginDestroy() override;

	/** Ability granted (tag, timeRemaining). */
	UPROPERTY(BlueprintAssignable)
	FOnAbilityGivenSignature OnAbilityGiven;

	/** Ability removed (tag). */
	UPROPERTY(BlueprintAssignable)
	FOnAbilityRemovedSignature OnAbilityRemoved;

	/** Ability activated (tag). */
	UPROPERTY(BlueprintAssignable)
	FOnAbilityActivatedSignature OnAbilityActivated;

	/** Ability ended/deactivated (tag). */
	UPROPERTY(BlueprintAssignable)
	FOnAbilityDeactivatedSignature OnAbilityDeactivated;

private:
	/** Observed ASC (weak, to avoid keeping it alive). */
	TWeakObjectPtr<USoulGameAbilitySystem> ObservedASC;
	
	void HandleAbilityGiven(FGameplayAbilitySpec& Spec, float TimeRemaining) const;
	void HandleAbilityRemoved(FGameplayAbilitySpec& Spec) const;
	void HandleAbilityActivated(UGameplayAbility* Ability) const;
	void HandleAbilityDeactivated(UGameplayAbility* Ability) const;
	void HandleAbilityFailed(const UGameplayAbility* Ability, const FGameplayTagContainer& TagContainer) const;
};
