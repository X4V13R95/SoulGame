// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "UI/SoulGameUILayer.h"
#include "Input/CommonUIInputTypes.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "CommonActivatableWidget.h"

void USoulGameUILayer::RegisterStack(const FGameplayTag StackTag, UCommonActivatableWidgetStack* StackToRegister)
{
	Stacks.Add(StackTag, StackToRegister);
}

UCommonActivatableWidget* USoulGameUILayer::AddWidgetToStack(const FGameplayTag StackTag, TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	if (!StackTag.IsValid())
	{
		return nullptr;
	}

	TWeakObjectPtr<UCommonActivatableWidgetStack>* FoundStack = Stacks.Find(StackTag);

	if (!FoundStack)
	{
		return nullptr;
	}

	UCommonActivatableWidgetStack* StackPtr = FoundStack->Get();

	if (!IsValid(StackPtr) || !IsValid(WidgetClass))
	{
		return nullptr;
	}

	return StackPtr->AddWidget(WidgetClass);
}

void USoulGameUILayer::RemoveWidgetFromStack(const FGameplayTag StackTag, UCommonActivatableWidget* WidgetToRemove)
{
	if (!StackTag.IsValid() || !IsValid(WidgetToRemove))
	{
		return;
	}

	TWeakObjectPtr<UCommonActivatableWidgetStack>* FoundStack = Stacks.Find(StackTag);

	if (!FoundStack)
	{
		return;
	}

	UCommonActivatableWidgetStack* StackPtr = FoundStack->Get();

	if (!IsValid(StackPtr))
	{
		return;
	}

	return StackPtr->RemoveWidget(*WidgetToRemove);
}

void USoulGameUILayer::ClearStack(const FGameplayTag StackTag)
{
	if (!StackTag.IsValid())
	{
		return;
	}

	TWeakObjectPtr<UCommonActivatableWidgetStack>* FoundStack = Stacks.Find(StackTag);

	if (!FoundStack)
	{
		return;
	}

	UCommonActivatableWidgetStack* StackPtr = FoundStack->Get();

	if (!IsValid(StackPtr))
	{
		return;
	}
	
	TArray<UCommonActivatableWidget*> WidgetsToRemove;

	for (UCommonActivatableWidget* Widget : StackPtr->GetWidgetList())
	{
		if (IsValid(Widget))
		{
			WidgetsToRemove.Add(Widget);
		}
	}

	for (UCommonActivatableWidget* Widget : WidgetsToRemove)
	{
		StackPtr->RemoveWidget(*Widget);
	}
}

int32 USoulGameUILayer::GetNumWidgetsInStack(const FGameplayTag StackTag) const
{
	if (!StackTag.IsValid())
	{
		return 0;
	}

	const TWeakObjectPtr<UCommonActivatableWidgetStack>* FoundStack = Stacks.Find(StackTag);

	if (!FoundStack)
	{
		return 0;
	}

	const UCommonActivatableWidgetStack* StackPtr = FoundStack->Get();

	if (!IsValid(StackPtr))
	{
		return 0;
	}
	
	if (!IsValid(StackPtr))
	{
		return 0;
	}
	
	return StackPtr->GetNumWidgets();
}



