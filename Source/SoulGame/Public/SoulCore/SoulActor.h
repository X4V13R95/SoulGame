/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "PickableItem.h"
#include "Soul.h"
#include "SoulCosmeticData.h"
#include "GameFramework/Actor.h"
#include "SoulActor.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSoulActor, Log, All);

class USoulCosmeticData;
class UNiagaraComponent;

UCLASS()
class SOULGAME_API ASoulActor : public AActor, public ISoul, public IPickableItem
{
	GENERATED_BODY()

public:
	ASoulActor();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaTime) override;
	
	virtual void GetSoulState(ESoulState& CurrentSoulState) const override;
	virtual void SetSoulState(const ESoulState NewSoulState) override;
	virtual USphereComponent* GetSphereComponent() const override;
	virtual bool IsCapturedAndPendingDestroy() const override;
	virtual AActor* GetCaptor() const override;
	virtual USoundBase* GetPickupSound_Implementation() const override;

	virtual void SetPickupPolicy_Implementation(const EPickupPolicy NewPickupPolicy) override;
	virtual EPickupPolicy GetPickupPolicy_Implementation() const override;
	virtual void PickItem_Implementation(AController* Picker) override;

	UFUNCTION(NetMulticast, Reliable)
	void BroadcastOnItemPicked(AActor* PickedActor, AActor* Picker);
	
	UPROPERTY(BlueprintAssignable)
	FOnItemPicked OnItemPicked;
	
protected:
	virtual void BeginPlay() override;
	
	UFUNCTION()
	void OnRep_SoulState() const;

	UFUNCTION(BlueprintCallable)
	void ApplyNiagaraCosmetics() const;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UNiagaraComponent> NiagaraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USphereComponent> SphereComponent;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere, ReplicatedUsing = OnRep_SoulState, meta = (ExposeOnSpawn = "true"))
	ESoulState SoulState;

	UPROPERTY(EditDefaultsOnly)
	float SoulDestroyDelay = 3.f;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Replicated, meta = (ExposeOnSpawn = "true"))
	EPickupPolicy PickupPolicy;
	
private:
	UFUNCTION(NetMulticast, Reliable)
	void ActivateCapturedFX() const;

	UFUNCTION()
	void OnSoulOverlapped(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult & SweepResult);
	
	void TryAutoPickUpSoul();

	UPROPERTY(EditDefaultsOnly)
	TObjectPtr<USoundBase> PickupSound;
	
	UPROPERTY(EditDefaultsOnly, Category="Must be set")
	TObjectPtr<USoulCosmeticData> NiagaraCosmeticData;

	UPROPERTY(EditDefaultsOnly, Category="Must be set")
	FName PointAttractionForceParamName;

	UPROPERTY(EditDefaultsOnly, Category="Must be set")
	float PointAttractionForceWhenCaptured;
	
	bool bIsCapturedAndPendingDestroy = false;

	UPROPERTY()
	AActor* CaptorActor;
};
