// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilitySystem/SoulGameAbilitySystemGlobals.h"

#include "AbilitySystem/SoulGameplayEffectContext.h"

FGameplayEffectContext* USoulGameAbilitySystemGlobals::AllocGameplayEffectContext() const
{
	return new FSoulGameplayEffectContext();
}
