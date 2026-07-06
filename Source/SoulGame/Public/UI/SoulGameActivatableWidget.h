// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "SoulGameActivatableWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract)
class SOULGAME_API USoulGameActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	
protected:
	void HandleEscapeAction();
	void HandleTutorialAction();
	void ToggleTutorialWidget();
	
	FORCEINLINE bool IsTutorialWidgetActive() const { return IsValid(TutorialControlsWidget.Get()); };
	
	UPROPERTY(EditAnywhere, Category="Main Menu Settings")
	TSubclassOf<UCommonActivatableWidget> MainMenuWidgetClass;
	UPROPERTY(EditAnywhere, Category="Main Menu Settings", meta = (Categories = "UI.Stack"))
	FGameplayTag MainMenuTargetStackTag;
	
	UPROPERTY(EditAnywhere, Category="Tutorial Controls Settings")
	TSubclassOf<UCommonActivatableWidget> TutorialControlsWidgetClass;
	UPROPERTY(EditAnywhere, Category="Tutorial Controls Settings", meta = (Categories = "UI.Stack"))
	FGameplayTag TutorialControlsTargetStackTag;
	
private:
	TWeakObjectPtr<UCommonActivatableWidget> TutorialControlsWidget;
	double LastTutorialToggleTime = -DBL_MAX;
	
	float TutorialToggleCooldown = 0.25f;
};
