// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayModMagnitudeCalculation.h"
#include "MMC_TraversalCost.generated.h"

/**
 * 
 */
UCLASS()
class SOULGAME_API UMMC_TraversalCost : public UGameplayModMagnitudeCalculation
{
	GENERATED_BODY()

	public:
	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;

};
