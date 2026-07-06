// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "SoulGameUILayer.generated.h"

class UOverlay;
class UCommonActivatableWidgetStack;
enum class ESoulGameStacks : uint8;
class UCommonActivatableWidget;
class USoulGameWidgetStacks;
/**
 * 
 */

UCLASS(Abstract)
class SOULGAME_API USoulGameUILayer : public UCommonUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable, meta = (GameplayTagFilter = "UI.Stack"))
	void RegisterStack(const FGameplayTag StackTag, UCommonActivatableWidgetStack* StackToRegister);
	
	UFUNCTION(BlueprintCallable, meta = (DeterminesOutputType = "WidgetClass", GameplayTagFilter = "UI.Stack"))
	UCommonActivatableWidget* AddWidgetToStack(const FGameplayTag StackTag, TSubclassOf<UCommonActivatableWidget> WidgetClass);

	UFUNCTION(BlueprintCallable, meta = (GameplayTagFilter = "UI.Stack"))
	void RemoveWidgetFromStack(const FGameplayTag StackTag, UCommonActivatableWidget* WidgetToRemove);

	UFUNCTION(BlueprintCallable, meta = (GameplayTagFilter = "UI.Stack"))
	void ClearStack(const FGameplayTag StackTagToClear);
	
	UFUNCTION(BlueprintPure, meta = (GameplayTagFilter = "UI.Stack"))
	int32 GetNumWidgetsInStack(const FGameplayTag StackTag) const;
	
private:
	TMap<FGameplayTag, TWeakObjectPtr<UCommonActivatableWidgetStack>> Stacks;
	
};
