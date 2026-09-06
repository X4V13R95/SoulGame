/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "HunterCharacter.generated.h"

class AHunterPlayerState;
class UAttributeSet;
class UAbilitySystemComponent;

UCLASS()
class SOULGAME_API AHunterCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AHunterCharacter();
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual FRotator GetViewRotation() const override;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void NotifyControllerChanged() override;
	virtual void FellOutOfWorld(const class UDamageType& dmgType) override;
protected:
	virtual void OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState) override;
	
	UFUNCTION(BlueprintPure)
	float GetTimeInAir() const;

	UFUNCTION(NetMulticast, Reliable)
	void BroadcastFellOutOfWorld();
	
	UFUNCTION(BlueprintImplementableEvent)
	void ControllerChanged();
	
	UFUNCTION(BlueprintImplementableEvent)
	void PlayerFellToDeath();
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnReceivedNewPlayerState(AHunterPlayerState* NewPlayerState);
	
	UPROPERTY(EditDefaultsOnly, meta = (ClampMin = 0.0f))
	float DestroyDelay = 3.f;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UAttributeSet> AttributeSet;

	UPROPERTY(BlueprintReadOnly)
	bool bDiedByKillZ = false;
	
	UPROPERTY(BlueprintReadWrite)
	bool bRepositionAvatarWhenFallsOutOfWorld = false;
	
	UPROPERTY(EditDefaultsOnly, meta = (ClampMin = 0.1f))
	float SecurePositionSaveDelay = 1.f;
	
private:
	void HandleGameplayLanded();
	bool IsOverlappingTrap() const;
	void SaveLastSecurePosition() const;
	
	FTimerHandle LandedTimerHandle;
	FTimerHandle DestroyDelayTimerHandle;
	
	UPROPERTY()
	float AirStartTime = -1.f;

	UPROPERTY(EditDefaultsOnly, meta = (ClampMin = 0.0f))
	float BaseAimRotationInterpolationSpeed = 18.f;

	mutable bool bHasSmoothedBaseAimRotation = false;
	mutable FRotator SmoothedBaseAimRotation = FRotator::ZeroRotator;
	mutable double LastBaseAimRotationInterpolationTime = -1.0;
};
