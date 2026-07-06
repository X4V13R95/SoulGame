// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "LoadingStatusInterface.h"
#include "GameFramework/HUD.h"
#include "HunterHUD.generated.h"

class USoulGameUILayer;
class AHunterPlayerState;
/**
 * 
 */
UCLASS()
class SOULGAME_API AHunterHUD : public AHUD
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent)
	void OnOwningPlayerStateReplicated(AHunterPlayerState* HunterPlayerState);
	
	FORCEINLINE USoulGameUILayer* GetSoulGameUILayer() const { return SoulGameUILayer; }
	
protected:
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintImplementableEvent)
	void OnStackManagerAddedToViewport(USoulGameUILayer* UILayer);
	
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<USoulGameUILayer> UILayerWidgetClass;
	
	UPROPERTY()
	TObjectPtr<USoulGameUILayer> SoulGameUILayer;
};
