/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */


#include "SoulCosmeticData.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY(LogSoulCosmeticData);

UNiagaraSystem* USoulCosmeticData::GetSoulCosmeticData(ESoulState State) const
{
	if (CosmeticData.IsEmpty())
	{
		UE_LOG(LogSoulCosmeticData, Warning,
			TEXT("SoulCosmeticData asset '%s' has an empty SoulCosmeticData map."),
			*GetName());
		return nullptr;
	}

	UNiagaraSystem* const* Found = CosmeticData.Find(State);
	if (!Found || !IsValid(*Found))
	{
		UE_LOG(LogSoulCosmeticData, Warning,
			TEXT("No valid NiagaraSystem for SoulState '%d' in asset '%s'."),
			static_cast<uint8>(State),
			*GetName());
		return nullptr;
	}

	return *Found;
}
