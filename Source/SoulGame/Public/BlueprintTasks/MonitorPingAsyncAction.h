// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "MonitorPingAsyncAction.generated.h"

/**
 * 
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPingThresholdEvent, float, PingMs);

UCLASS(meta=(ExposedAsyncProxy="AsyncTask"))
class SOULGAME_API UMonitorPingAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FOnPingThresholdEvent OnPingExceeded;

	UPROPERTY(BlueprintAssignable)
	FOnPingThresholdEvent OnPingRecovered;

	UFUNCTION(BlueprintCallable, meta = (
		BlueprintInternalUseOnly = "true",
		WorldContext = "WorldContextObject",
		DisplayName = "Monitor Ping Threshold"
	))
	static UMonitorPingAsyncAction* MonitorPingThreshold(
		UObject* WorldContextObject,
		APlayerController* PlayerController,
		float PingThresholdMs,
		float CheckInterval = 1.0f
	);

	virtual void Activate() override;

	UFUNCTION(BlueprintCallable)
	void StopMonitoring();

private:
	void CheckPing();

	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	UPROPERTY()
	TObjectPtr<APlayerController> PlayerController;

	FTimerHandle TimerHandle;

	float PingThresholdMs = 100.0f;
	float CheckInterval = 1.0f;

	bool bWasAboveThreshold = false;
};