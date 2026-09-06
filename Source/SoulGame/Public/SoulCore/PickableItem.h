// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PickableItem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnItemPicked, AActor*, PickedActor, AActor*, Picker);

UENUM(BlueprintType)
enum class EPickupPolicy : uint8
{
	AutoPickup,
	ManualPickup,
};

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UPickableItem : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class SOULGAME_API IPickableItem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void PickItem(AController* Picker);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void SetPickupPolicy(const EPickupPolicy NewPickupPolicy);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	EPickupPolicy GetPickupPolicy() const;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	USoundBase* GetPickupSound() const;
};
