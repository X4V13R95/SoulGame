// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "Player/HunterHUD.h"
#include "Blueprint/UserWidget.h"
#include "UI/SoulGameUILayer.h"

void AHunterHUD::BeginPlay()
{
	Super::BeginPlay();
	
	if (!IsValid(UILayerWidgetClass))
	{
#if WITH_EDITOR 
		FMessageLog("PIE").Error(FText::FromString("Failed to create stack manager. Cannot show any UI component. Check your HUD class."));
#endif
		return;
	}
	
	SoulGameUILayer = Cast<USoulGameUILayer>(CreateWidget(GetOwningPlayerController(), UILayerWidgetClass));
	if (!IsValid(SoulGameUILayer))
	{
	#if WITH_EDITOR 
			FMessageLog("PIE").Error(FText::FromString("Stack manager is not of the correct type or failed to create. Check your HUD class."));
	#endif
		return;
	}
	
	SoulGameUILayer->AddToViewport(1000);
	OnStackManagerAddedToViewport(SoulGameUILayer);
}