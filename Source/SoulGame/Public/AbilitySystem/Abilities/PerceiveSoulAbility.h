/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "HunterGameplayAbility.h"
#include "Abilities/GameplayAbility.h"
#include "SoulCore/Soul.h"
#include "PerceiveSoulAbility.generated.h"

/**
 * 
 */
UCLASS()
class SOULGAME_API UPerceiveSoulAbility : public UHunterGameplayAbility
{
	GENERATED_BODY()

public:
	FORCEINLINE ESoulState GetPerceptibleSoul() const { return PerceptibleSoul; };
	
protected:
	UPROPERTY(BlueprintReadOnly, EditDefaultsOnly)
	ESoulState PerceptibleSoul;
};
