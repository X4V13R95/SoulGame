// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "CooldownTagChanged.generated.h"

struct FGameplayEffectRemovalInfo;
struct FActiveGameplayEffectHandle;
struct FGameplayEffectSpec;
class UAbilitySystemComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRepulsionShieldStatusChanged);

/**
 * 
 */
UCLASS(BlueprintType, meta = (ExposedAsyncProxy = "AsyncTask"))
class SOULGAME_API UCooldownTagChanged : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UCooldownTagChanged* WatchCooldownTag(UAbilitySystemComponent* TargetAbilitySystem, const FGameplayTag CooldownTagToWatch);
	
	UFUNCTION(BlueprintCallable)
	void EndTask();
	
	UPROPERTY(BlueprintAssignable)
	FOnRepulsionShieldStatusChanged OnCooldownTagAdded;
	
	UPROPERTY(BlueprintAssignable)
	FOnRepulsionShieldStatusChanged OnCooldownTagRemoved;

private:
	void CooldownTagChanged(const FGameplayTag ChangedTag, int32 Count) const;
	TWeakObjectPtr<UAbilitySystemComponent> SourceAbilitySystem;
	FGameplayTag SourceTagToWatch;
};
