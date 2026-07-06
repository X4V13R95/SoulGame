/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "SoulGameAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 
 */
UCLASS()
class SOULGAME_API USoulGameAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

	constexpr static float PerceptionDefaultMaxValue = 100.f;
	constexpr static float ResistanceDefaultMaxValue = 100.f;
	
public:
	USoulGameAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
	
	UPROPERTY(BlueprintReadOnly, Category = "Attributes", ReplicatedUsing = OnRep_MaxPerception)
	FGameplayAttributeData MaxPerception;
	ATTRIBUTE_ACCESSORS(USoulGameAttributeSet, MaxPerception)
	
	UPROPERTY(BlueprintReadOnly, Category = "Attributes", ReplicatedUsing = OnRep_Perception)
	FGameplayAttributeData Perception;
	ATTRIBUTE_ACCESSORS(USoulGameAttributeSet, Perception)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes", ReplicatedUsing = OnRep_MaxResistance)
	FGameplayAttributeData MaxResistance;
	ATTRIBUTE_ACCESSORS(USoulGameAttributeSet, MaxResistance)

	UPROPERTY(BlueprintReadOnly, Category = "Attributes", ReplicatedUsing = OnRep_Resistance)
	FGameplayAttributeData Resistance;
	ATTRIBUTE_ACCESSORS(USoulGameAttributeSet, Resistance)

	UFUNCTION()
	virtual void OnRep_Perception(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaxPerception(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_Resistance(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaxResistance(const FGameplayAttributeData& OldValue);

	FORCEINLINE const TMap<FGameplayTag, FGameplayAttribute>& GetAttributeMap() const { return TagToAttributeMap; };
	
private:
	TMap<FGameplayTag, FGameplayAttribute> TagToAttributeMap;
};
