// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "AbilityGranterData.generated.h"

enum class ESoulState : uint8;
class UGameplayEffect;

USTRUCT(BlueprintType)
struct FAbilityGrantData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ESoulState AbilityPerceptionType{};
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> AbilityToGrantEffect{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FGameplayTag DurationSetByCallerTag{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MinSecondsDurationMagnitude{};
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float MaxSecondsDurationMagnitude{};
};

DECLARE_LOG_CATEGORY_EXTERN(LogAbilityGranterData, Log, All);

/**
 * 
 */
UCLASS(BlueprintType)
class SOULGAME_API UAbilityGranterData : public UDataAsset
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure)
	void GetAbilityToGrantData(ESoulState AbilityPerceptionType, FAbilityGrantData& Data);
	
private:
	UPROPERTY(EditDefaultsOnly)
	TArray<FAbilityGrantData> AbilityGranterData;
};
