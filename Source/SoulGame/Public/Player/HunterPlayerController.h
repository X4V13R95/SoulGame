// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerController.h"
#include "HunterPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class SOULGAME_API AHunterPlayerController : public APlayerController, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	virtual void OnUnPossess() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void OnRep_PlayerState() override;
	virtual void ClientReturnToMainMenuWithTextReason_Implementation(const FText& ReturnReason) override;
	virtual void SetInputMode(const FInputModeDataBase& InData) override;
	
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void ServerChangeViewTarget(const float BlendTime, const EViewTargetBlendFunction BlendFunction);
	
	UFUNCTION(BlueprintCallable, Server, Reliable)
	void ServerSetPlayerReady(const bool bReady);
	
	//Returns the return to main menu reason and deletes it.
	UFUNCTION(BlueprintPure = false)
	void DispatchReturnToMainMenuReason(FText& OutReason) const;
	
	bool bIsTutorialWidgetInactive = false;
	
protected:
	UPROPERTY(EditDefaultsOnly)
	bool bCanOnlySpectateSelf = false;
	
private:
	FText LastReturnToMainMenuReason;
};
