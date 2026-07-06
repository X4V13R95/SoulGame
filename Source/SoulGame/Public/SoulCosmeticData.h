/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SoulCosmeticData.generated.h"

class UNiagaraSystem;
DECLARE_LOG_CATEGORY_EXTERN(LogSoulCosmeticData, Log, All);

enum class ESoulState : uint8;

/**
 * 
 */
UCLASS(BlueprintType)
class SOULGAME_API USoulCosmeticData : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure)
	UNiagaraSystem* GetSoulCosmeticData(ESoulState State) const;

protected:
	UPROPERTY(EditDefaultsOnly)
	TMap<ESoulState, UNiagaraSystem*> CosmeticData;
	
};
