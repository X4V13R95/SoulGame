#include "AI/BTTask_ActivateAbilitiesByTag.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BTFunctionLibrary.h"

UBTTask_ActivateAbilitiesByTag::UBTTask_ActivateAbilitiesByTag()
{
	NodeName = "AI Activate Abilities By Tag";
}

EBTNodeResult::Type UBTTask_ActivateAbilitiesByTag::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController)
	{
		return EBTNodeResult::Failed;
	}
	
	if (bSendGameplayEvent)
	{
		const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
		if (!BB)
		{
			return EBTNodeResult::Failed;
		}
		
		FGameplayEventData EvtData;
		EvtData.Target = Cast<AActor>(BB->GetValueAsObject(PayloadTargetActorKey.SelectedKeyName));
	
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(AIController, EventTag, EvtData);
		return EBTNodeResult::Succeeded;
	}
	
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(AIController);
	
	if (!ASC)
	{
		return EBTNodeResult::Failed;
	}

	return ASC->TryActivateAbilitiesByTag(AbilityTags) ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
}