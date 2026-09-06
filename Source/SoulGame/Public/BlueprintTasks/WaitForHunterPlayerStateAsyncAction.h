#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "WaitForHunterPlayerStateAsyncAction.generated.h"

class AHunterPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHunterPlayerStateReady, AHunterPlayerState*, PlayerState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHunterPlayerStateWaitTimedOut);

UCLASS()
class SOULGAME_API UWaitForHunterPlayerStateAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FOnHunterPlayerStateReady OnReady;

	UPROPERTY(BlueprintAssignable)
	FOnHunterPlayerStateWaitTimedOut OnTimedOut;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, meta = (
		BlueprintInternalUseOnly = "true",
		WorldContext = "WorldContextObject",
		DisplayName = "Wait For Local Hunter Player State"
	))
	static UWaitForHunterPlayerStateAsyncAction* WaitForHunterPlayerState(
		UObject* WorldContextObject,
		float TimeoutSeconds = 5.0f,
		float CheckInterval = 0.1f
	);

	virtual void Activate() override;

private:
	void CheckPlayerState();
	void ClearTimer();
	void Timeout();

	UPROPERTY()
	TObjectPtr<UObject> WorldContextObject;

	FTimerHandle TimerHandle;

	float TimeoutSeconds = 5.0f;
	float CheckInterval = 0.1f;
	float ElapsedSeconds = 0.0f;
};