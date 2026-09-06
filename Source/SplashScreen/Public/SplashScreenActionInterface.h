// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SplashScreenActionInterface.generated.h"

UINTERFACE(BlueprintType)
class SPLASHSCREEN_API USplashScreenActionInterface : public UInterface
{
	GENERATED_BODY()
};

class SPLASHSCREEN_API ISplashScreenActionInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category="Splash Screen")
	void PlaySplashAction();
};
