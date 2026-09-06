// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "WaitForAbilitySystemComponentAsyncAction.generated.h"

class UAbilitySystemComponent;
class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilitySystemComponentReady, UAbilitySystemComponent*, AbilitySystemComponent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAbilitySystemComponentWaitTimedOut);

UCLASS()
class SOULGAME_API UWaitForAbilitySystemComponentAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FOnAbilitySystemComponentReady OnReady;

	UPROPERTY(BlueprintAssignable)
	FOnAbilitySystemComponentWaitTimedOut OnTimedOut;

	UFUNCTION(BlueprintCallable, meta = (
		BlueprintInternalUseOnly = "true",
		WorldContext = "WorldContextObject",
		DisplayName = "Wait For Ability System Component"
	))
	static UWaitForAbilitySystemComponentAsyncAction* WaitForAbilitySystemComponent(
		UObject* WorldContextObject,
		AActor* AbilitySystemOwner,
		float TimeoutSeconds = 5.0f,
		float CheckInterval = 0.1f
	);

	virtual void Activate() override;

private:
	void CheckAbilitySystemComponent();
	void ClearTimer();
	void Timeout();

	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	UPROPERTY()
	TObjectPtr<AActor> AbilitySystemOwner;

	FTimerHandle TimerHandle;

	float TimeoutSeconds = 5.0f;
	float CheckInterval = 0.1f;
	float ElapsedSeconds = 0.0f;
};
