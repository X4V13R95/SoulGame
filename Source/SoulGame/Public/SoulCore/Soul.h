/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Soul.generated.h"

class USphereComponent;

UENUM(BlueprintType)
enum class ESoulState : uint8
{
	/** 
	 * Type 0 Can be seen by anyone
	 */
	Pure,
	/** 
	 * Type A
	 */
	Frost,
	
	/** 
	 * Type B
	 */
	Ember,
	
	MAX
	
};

UINTERFACE(MinimalAPI, NotBlueprintable)
class USoul : public UInterface
{
	GENERATED_BODY()
};

class SOULGAME_API ISoul
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	virtual void GetSoulState(ESoulState& CurrentSoulState) const = 0;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	virtual void SetSoulState(const ESoulState NewSoulState) = 0;
	
	UFUNCTION(BlueprintCallable)
	virtual USphereComponent* GetSphereComponent() const = 0;

	virtual bool IsCapturedAndPendingDestroy() const = 0;

	virtual AActor* GetCaptor() const = 0;

};
