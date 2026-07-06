/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */


#include "AbilitySystem/Tasks/AbilityTask_AttributeZero.h"

#include "AbilitySystemComponent.h"
#include "SoulGameBlueprintFunctionLibrary.h"

UAbilityTask_AttributeZero* UAbilityTask_AttributeZero::CreateOnAttributeZero(
	UGameplayAbility* OwningAbility, const FGameplayTag AttributeTagToWatch)
{
	UAbilityTask_AttributeZero* MyObj = NewAbilityTask<UAbilityTask_AttributeZero>(OwningAbility);
	MyObj->AttributeTag = AttributeTagToWatch;
	return MyObj;
}

void UAbilityTask_AttributeZero::Activate()
{
	FGameplayAttribute Attribute;
	USoulGameBlueprintFunctionLibrary::GetGameplayAttributeFromTag(AbilitySystemComponent.Get(), AttributeTag, Attribute);
	OnAttributeZeroDelegateHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &UAbilityTask_AttributeZero::AttributeZero);
}


void UAbilityTask_AttributeZero::OnDestroy(bool bInOwnerFinished)
{
	FGameplayAttribute Attribute;
	USoulGameBlueprintFunctionLibrary::GetGameplayAttributeFromTag(AbilitySystemComponent.Get(), AttributeTag, Attribute);

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).Remove(OnAttributeZeroDelegateHandle);

	Super::OnDestroy(bInOwnerFinished);
}


void UAbilityTask_AttributeZero::AttributeZero(const FOnAttributeChangeData& Data)
{
	if (Data.NewValue == 0)
	{
		OnWatchedAttributeIsZero.Broadcast();
		EndTask();
	}
}


