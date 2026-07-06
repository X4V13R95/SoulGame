// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemGlobals.h"
#include "SoulGameAbilitySystemGlobals.generated.h"

/**
 * 
 */
UCLASS()
class SOULGAME_API USoulGameAbilitySystemGlobals : public UAbilitySystemGlobals
{
	GENERATED_BODY()
	
public:
	virtual FGameplayEffectContext* AllocGameplayEffectContext() const override;
};
