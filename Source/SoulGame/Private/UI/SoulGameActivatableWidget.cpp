// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "UI/SoulGameActivatableWidget.h"

#include "SoulGameBlueprintFunctionLibrary.h"
#include "Input/CommonUIInputTypes.h"
#include "SoulGameNativeTags.h"
#include "Player/HunterPlayerController.h"
#include "UI/SoulGameUILayer.h"

void USoulGameActivatableWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	RegisterUIActionBinding(FBindUIActionArgs(FUIActionTag::ConvertChecked(UI_Action_ToggleMenu), false, FSimpleDelegate::CreateUObject(this, &ThisClass::HandleEscapeAction)));
	RegisterUIActionBinding(FBindUIActionArgs(FUIActionTag::ConvertChecked(UI_Action_ToggleTutorial), false, FSimpleDelegate::CreateUObject(this, &ThisClass::HandleTutorialAction)));
}

void USoulGameActivatableWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	
	AHunterPlayerController* HunterPlayer = Cast<AHunterPlayerController>(GetOwningPlayer());
	if (!IsValid(HunterPlayer))
	{
		return;
	}
	
	const bool bShouldBeVisible = !HunterPlayer->bIsTutorialWidgetInactive;
	
	if (IsTutorialWidgetActive() != bShouldBeVisible)
	{
		ToggleTutorialWidget();
	}
}

void USoulGameActivatableWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	
	if (IsTutorialWidgetActive())
	{
		ToggleTutorialWidget();
	}
}

void USoulGameActivatableWidget::HandleEscapeAction()
{
	if (!IsValid(MainMenuWidgetClass))
	{
		return;
	}
	
	auto UILayer = USoulGameBlueprintFunctionLibrary::GetLocalUILayer(this);
	if (!IsValid(UILayer))
	{
		return;
	}
	
	UILayer->AddWidgetToStack(MainMenuTargetStackTag, MainMenuWidgetClass);
	
}

void USoulGameActivatableWidget::HandleTutorialAction()
{
	if (!IsValid(TutorialControlsWidgetClass))
	{
		return;
	}

	AHunterPlayerController* HunterPlayer = Cast<AHunterPlayerController>(GetOwningPlayer());
	if (!IsValid(HunterPlayer))
	{
		return;
	}
	
	HunterPlayer->bIsTutorialWidgetInactive = !HunterPlayer->bIsTutorialWidgetInactive;
	
	ToggleTutorialWidget();
}

void USoulGameActivatableWidget::ToggleTutorialWidget()
{
	// Guarded against re-entrant toggle requests while CommonUI is still processing
	// widget activation/deactivation. Rapid calls may leave the stack in an
	// inconsistent state and cause the widget to reopen immediately after closing.
	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	const double CurrentTime = World->GetTimeSeconds();

	if (CurrentTime - LastTutorialToggleTime < TutorialToggleCooldown)
	{
		return;
	}

	LastTutorialToggleTime = CurrentTime;

	auto UILayer = USoulGameBlueprintFunctionLibrary::GetLocalUILayer(this);
	if (!IsValid(UILayer))
	{
		return;
	}

	if (!IsValid(TutorialControlsWidget.Get()))
	{
		TutorialControlsWidget = UILayer->AddWidgetToStack(
			TutorialControlsTargetStackTag,
			TutorialControlsWidgetClass);
	}
	else
	{
		TutorialControlsWidget->DeactivateWidget();
		TutorialControlsWidget = nullptr;
	}
}
