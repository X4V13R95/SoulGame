#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "GameFramework/Character.h"
#include "AbilityTask_WaitGroundStateChanged.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGroundStateLandedDelegate, const FHitResult&, Hit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGroundStateChangedDelegate);

UCLASS()
class SOULGAME_API UAbilityTask_WaitGroundStateChanged : public UAbilityTask
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FGroundStateLandedDelegate OnLanded;

	UPROPERTY(BlueprintAssignable)
	FGroundStateChangedDelegate OnLeftGround;
	
	UPROPERTY(BlueprintAssignable)
	FGroundStateChangedDelegate OnTraverse;

	UFUNCTION(BlueprintCallable, Category="Ability|Tasks", meta=(HidePin="OwningAbility", DefaultToSelf="OwningAbility", BlueprintInternalUseOnly="true", DisplayName = "Watch Ground State"))
	static UAbilityTask_WaitGroundStateChanged* WaitGroundStateChanged(UGameplayAbility* OwningAbility);

	virtual void Activate() override;
	virtual void OnDestroy(bool bInOwnerFinished) override;

private:

	UPROPERTY()
	TObjectPtr<ACharacter> Character;

	UFUNCTION()
	void HandleLanded(const FHitResult& Hit);

	UFUNCTION()
	void HandleMovementModeChanged(ACharacter* ChangedCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode);
};