/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */


#include "AbilitySystem/SoulGameAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "SoulGameNativeTags.h"
#include "Net/UnrealNetwork.h"

USoulGameAttributeSet::USoulGameAttributeSet()
	: MaxPerception(PerceptionDefaultMaxValue),
      Perception(0.f),
	  MaxResistance(ResistanceDefaultMaxValue),
	  Resistance(ResistanceDefaultMaxValue)
{
	TagToAttributeMap.Add(SoulGame_Attributes_MaxPerception, GetMaxPerceptionAttribute());
	TagToAttributeMap.Add(SoulGame_Attributes_Perception, GetPerceptionAttribute());
	TagToAttributeMap.Add(SoulGame_Attributes_MaxResistance, GetMaxResistanceAttribute());
	TagToAttributeMap.Add(SoulGame_Attributes_Resistance, GetResistanceAttribute());
}

void USoulGameAttributeSet::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(USoulGameAttributeSet, Perception, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USoulGameAttributeSet, MaxPerception, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USoulGameAttributeSet, Resistance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USoulGameAttributeSet, MaxResistance, COND_None, REPNOTIFY_Always);
}

void USoulGameAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	if (Attribute == GetPerceptionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxPerception());
	}
	else if (Attribute == GetMaxPerceptionAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, NewValue);
	}

	if (Attribute == GetResistanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxResistance());
	}
	else if (Attribute == GetMaxResistanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, NewValue);
	}
}

void USoulGameAttributeSet::PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	if (Data.EvaluatedData.Attribute == GetPerceptionAttribute())
	{
		SetPerception(FMath::Clamp(GetPerception(), 0.f, GetMaxPerception()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxPerceptionAttribute())
	{
		SetMaxPerception(FMath::Clamp(GetPerception(), 0.f, Data.EvaluatedData.Magnitude));
	}

	if (Data.EvaluatedData.Attribute == GetResistanceAttribute())
	{
		SetResistance(FMath::Clamp(GetResistance(), 0.f, GetMaxResistance()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxResistanceAttribute())
	{
		SetMaxResistance(FMath::Clamp(GetResistance(), 0.f, Data.EvaluatedData.Magnitude));
	}
}

void USoulGameAttributeSet::OnRep_Perception(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USoulGameAttributeSet, Perception, OldValue);
}

void USoulGameAttributeSet::OnRep_MaxPerception(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USoulGameAttributeSet, MaxPerception, OldValue);
}

void USoulGameAttributeSet::OnRep_Resistance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USoulGameAttributeSet, Resistance, OldValue);
}

void USoulGameAttributeSet::OnRep_MaxResistance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USoulGameAttributeSet, MaxResistance, OldValue);
}
