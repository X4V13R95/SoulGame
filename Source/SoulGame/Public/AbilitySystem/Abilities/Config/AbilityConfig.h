// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Object.h"
#include "AbilityConfig.generated.h"

class UGameplayEffect;
/**
 * 
 */
UCLASS(BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class SOULGAME_API UAbilityConfig : public UObject
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Common")
	TObjectPtr<UMaterialInterface> UserInterfaceMaterial;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Common")
	FGameplayTag AbilityTag;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Common")
	TSubclassOf<UGameplayEffect> AbilityCost;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Common")
	TSubclassOf<UGameplayEffect> AbilityCooldown;
};
