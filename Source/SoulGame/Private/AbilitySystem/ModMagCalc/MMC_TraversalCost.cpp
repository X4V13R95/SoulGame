// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilitySystem/ModMagCalc/MMC_TraversalCost.h"
#include "SoulGameNativeTags.h"

float UMMC_TraversalCost::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	const float TimeInAir = Spec.GetSetByCallerMagnitude(
	   SoulGame_SetByCaller_TimeInAir,
	   false,
	   0.f
   );
	
	float Cost = pow(TimeInAir / 1.1f, 2.2f) * 70.f;
	Cost = FMath::Clamp(Cost, 0.f, 200.f) * -1;
	
	return Cost;
}
