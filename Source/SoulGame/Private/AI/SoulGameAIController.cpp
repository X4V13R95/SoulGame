// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AI/SoulGameAIController.h"

#include "AbilitySystemBlueprintLibrary.h"


UAbilitySystemComponent* ASoulGameAIController::GetAbilitySystemComponent() const
{
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn());
}

void ASoulGameAIController::BeginPlay()
{
	Super::BeginPlay();
	
	RunBehaviorTree(BehaviorTreeToRun);
}
