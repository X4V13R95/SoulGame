/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "AbilityTask_AttributeZero.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWatchedAttributeIsZeroSignature);

/**
 * 
 */
UCLASS()
class SOULGAME_API UAbilityTask_AttributeZero : public UAbilityTask
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", DisplayName = "OnAttributeZero", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UAbilityTask_AttributeZero* CreateOnAttributeZero(UGameplayAbility* OwningAbility, const FGameplayTag AttributeTagToWatch);

	virtual void Activate() override;

	UPROPERTY(BlueprintAssignable)
	FOnWatchedAttributeIsZeroSignature OnWatchedAttributeIsZero;

	virtual void OnDestroy(bool bInOwnerFinished) override;

private:
	FDelegateHandle OnAttributeZeroDelegateHandle;

	void AttributeZero(const FOnAttributeChangeData& Data);

	FGameplayTag AttributeTag;
};
