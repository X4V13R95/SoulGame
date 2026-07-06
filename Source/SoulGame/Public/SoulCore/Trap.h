// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Trap.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UTrap : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class SOULGAME_API ITrap
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ActivateTrap();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void DeactivateTrap();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	const bool AutoActivateTrap() const;
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	const bool IsTrapActivated() const;
};
