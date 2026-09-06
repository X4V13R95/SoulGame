#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "OnAssignedMannyColorReceivedAsyncAction.generated.h"

class AHunterPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAssignedMannyColorReceived, const FLinearColor&, AssignedMannyColor);

UCLASS()
class SOULGAME_API UOnAssignedMannyColorReceivedAsyncAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable)
	FOnAssignedMannyColorReceived OnReceived;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, meta = (
		BlueprintInternalUseOnly = "true",
		DisplayName = "On Assigned Manny Color Received"
	))
	static UOnAssignedMannyColorReceivedAsyncAction* OnAssignedMannyColorReceived(
		AHunterPlayerState* HunterPlayerState
	);

	virtual void Activate() override;
	virtual void BeginDestroy() override;

private:
	void HandleAssignedMannyColorReplicated(const FLinearColor& AssignedMannyColor);
	void Complete(const FLinearColor& AssignedMannyColor);
	void UnbindFromPlayerState();

	UPROPERTY()
	TObjectPtr<AHunterPlayerState> HunterPlayerState;

	FDelegateHandle AssignedMannyColorReplicatedHandle;
};
