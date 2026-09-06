#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GameplayTagContainer.h"
#include "BTTask_ActivateAbilitiesByTag.generated.h"

UCLASS()
class SOULGAME_API UBTTask_ActivateAbilitiesByTag : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_ActivateAbilitiesByTag();
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
	UPROPERTY(EditAnywhere, Category="Send a gameplay event instead")
	bool bSendGameplayEvent;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Abilities to activate Tags", meta = (EditCondition="!bSendGameplayEvent", EditConditionHides))
	FGameplayTagContainer AbilityTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Event Params", meta = (EditCondition="bSendGameplayEvent", EditConditionHides))
	FGameplayTag EventTag;
	
	// The actor retrieved from the blackboard that will be assigned to GameplayEventData.Target and sent to the triggered ability/event.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Event Params", meta = (EditCondition="bSendGameplayEvent", EditConditionHides))
	FBlackboardKeySelector PayloadTargetActorKey;
};