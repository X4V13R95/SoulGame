// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AbilitiesDataConfig.generated.h"

struct FGameplayTag;
class UAbilityConfig;
/**
 * 
 */
UCLASS(BlueprintType)
class SOULGAME_API UAbilitiesDataConfig : public UDataAsset
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="Abilities")
	const UAbilityConfig* FindByTag(const FGameplayTag Tag) const;
	
private:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Abilities", Instanced, meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<UAbilityConfig>> Abilities;
};
