// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Portal.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UPortal : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class SOULGAME_API IPortal
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void ActivatePortal();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	void DeactivatePortal();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool IsPortalActive();
	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	bool AutoActivatePortal();
};
