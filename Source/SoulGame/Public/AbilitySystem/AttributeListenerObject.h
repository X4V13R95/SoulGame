/* Copyright (c) 2025 X4V13R95
* Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "AttributeListenerObject.generated.h"

class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnAttributeValueChangedSignature,
	const FGameplayTag&, AttributeTag,
	float, NewValue
);

/**
 * Lightweight listener that forwards GAS attribute changes to Blueprints/UI.
 *
 * - Deterministic unbinding via stored FDelegateHandle per-attribute.
 * - Lambdas capture a weak pointer to this UObject for safety.
 */
UCLASS(BlueprintType)
class SOULGAME_API UAttributeListenerObject : public UObject
{
	GENERATED_BODY()

public:
	/** Assign the ASC to observe (does not bind delegates). */
	UFUNCTION(BlueprintCallable)
	void Setup(UAbilitySystemComponent* AbilitySystemComponent);

	/** Bind attribute change delegates and emit initial values once. */
	UFUNCTION(BlueprintCallable)
	void StartListening();

	/** Unbind any previously bound delegates. Safe to call multiple times. */
	UFUNCTION(BlueprintCallable)
	void StopListening();

	virtual void BeginDestroy() override;

	/** Broadcasts (AttributeTag, NewValue). */
	UPROPERTY(BlueprintAssignable)
	FOnAttributeValueChangedSignature OnAttributeChanged;

private:
	/** A single binding between an attribute delegate and its handle. */
	struct FAttributeDelegateBinding
	{
		FGameplayTag AttributeTag;
		FGameplayAttribute Attribute;
		FDelegateHandle Handle;
	};

	/** Observed ASC (weak, to avoid keeping it alive). */
	TWeakObjectPtr<UAbilitySystemComponent> ObservedASC;

	/** All active bindings, so we can remove them deterministically. */
	TArray<FAttributeDelegateBinding> AttributeBindings;
};
