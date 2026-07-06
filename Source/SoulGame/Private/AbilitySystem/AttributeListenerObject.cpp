/* Copyright (c) 2025 X4V13R95
* Released under the MIT License.
 */

#include "AbilitySystem/AttributeListenerObject.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/SoulGameAttributeSet.h"
#include "GameplayEffectTypes.h" 

void UAttributeListenerObject::Setup(UAbilitySystemComponent* AbilitySystemComponent)
{
	StopListening();
	ObservedASC = AbilitySystemComponent;
}

void UAttributeListenerObject::StartListening()
{
	// Prevent duplicate bindings if called multiple times.
	StopListening();

	UAbilitySystemComponent* ASC = ObservedASC.Get();
	if (!IsValid(ASC))
	{
		return;
	}

	const USoulGameAttributeSet* AttrSet = Cast<USoulGameAttributeSet>(
		ASC->GetAttributeSet(USoulGameAttributeSet::StaticClass()));

	if (!AttrSet)
	{
		return;
	}

	for (const auto& MappedAttribute : AttrSet->GetAttributeMap())
	{
		const FGameplayTag AttributeTag = MappedAttribute.Key;
		const FGameplayAttribute Attribute = MappedAttribute.Value;

		const TWeakObjectPtr WeakThis(this);

		const FDelegateHandle Handle =
			ASC->GetGameplayAttributeValueChangeDelegate(Attribute)
			.AddLambda([WeakThis, AttributeTag](const FOnAttributeChangeData& Data)
			{
				if (!WeakThis.IsValid())
				{
					return;
				}

				WeakThis->OnAttributeChanged.Broadcast(AttributeTag, Data.NewValue);
			});

		AttributeBindings.Add({ AttributeTag, Attribute, Handle });
		
		OnAttributeChanged.Broadcast(AttributeTag, Attribute.GetNumericValue(AttrSet));
	}
}

void UAttributeListenerObject::StopListening()
{
	UAbilitySystemComponent* ASC = ObservedASC.Get();
	if (IsValid(ASC))
	{
		for (const FAttributeDelegateBinding& Binding : AttributeBindings)
		{
			ASC->GetGameplayAttributeValueChangeDelegate(Binding.Attribute).Remove(Binding.Handle);
		}
	}

	AttributeBindings.Empty();
}

void UAttributeListenerObject::BeginDestroy()
{
	StopListening();
	Super::BeginDestroy();
}
