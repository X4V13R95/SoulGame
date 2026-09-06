// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "AbilityGranterData.h"

DEFINE_LOG_CATEGORY(LogAbilityGranterData);

void UAbilityGranterData::GetAbilityToGrantData(
	ESoulState AbilityPerceptionType,
	FAbilityGrantData& Data
)
{
	Data = FAbilityGrantData();

	if (AbilityGranterData.IsEmpty())
	{
		UE_LOG(
			LogAbilityGranterData,
			Warning,
			TEXT("AbilityGranterData asset '%s' has an empty AbilityGranterData array."),
			*GetName()
		);
		return;
	}

	for (const FAbilityGrantData& Entry : AbilityGranterData)
	{
		if (Entry.AbilityPerceptionType == AbilityPerceptionType)
		{
			Data = Entry;

			UE_LOG(
				LogAbilityGranterData,
				Verbose,
				TEXT("AbilityGrantData resolved for SoulState '%d' in asset '%s'."),
				static_cast<uint8>(AbilityPerceptionType),
				*GetName()
			);
			return;
		}
	}

	UE_LOG(
		LogAbilityGranterData,
		Warning,
		TEXT("No AbilityGrantData found for SoulState '%d' in asset '%s'."),
		static_cast<uint8>(AbilityPerceptionType),
		*GetName()
	);
}