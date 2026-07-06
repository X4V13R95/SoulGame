// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "WaitForHunterGameStateAsyncAction.generated.h"

class AHunterGameState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnHunterGameStateReady,
	AHunterGameState*,
	GameState);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
	FOnHunterGameStateWaitTimedOut);

UCLASS()
class SOULGAME_API UWaitForHunterGameStateAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FOnHunterGameStateReady OnReady;

	UPROPERTY(BlueprintAssignable)
	FOnHunterGameStateWaitTimedOut OnTimedOut;

	UFUNCTION(
		BlueprintCallable,
		meta = (
			BlueprintInternalUseOnly = "true",
			WorldContext = "WorldContextObject",
			DisplayName = "Wait For Hunter Game State"
		)
	)
	static UWaitForHunterGameStateAsyncAction* WaitForHunterGameState(
		UObject* WorldContextObject,
		float TimeoutSeconds = 5.0f,
		float CheckInterval = 0.1f
	);

	virtual void Activate() override;

private:

	void CheckGameState();

	void ClearTimer();

	void Timeout();

	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	FTimerHandle TimerHandle;

	float TimeoutSeconds = 5.0f;

	float CheckInterval = 0.1f;

	float ElapsedSeconds = 0.0f;
};