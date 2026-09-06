// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilitiesDataConfig.h"
#include "GameplayTagContainer.h"
#include "AbilitySystem/Abilities/Config/AbilityConfig.h"

const UAbilityConfig* UAbilitiesDataConfig::FindByTag(const FGameplayTag Tag) const
{
	if (!Tag.IsValid())
	{
		return nullptr;
	}

	for (const UAbilityConfig* Config : Abilities)
	{
		if (IsValid(Config) && Config->AbilityTag.MatchesTagExact(Tag))
		{
			return Config;
		}
	}
	return nullptr;

}
