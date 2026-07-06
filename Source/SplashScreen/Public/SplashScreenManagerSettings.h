// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Engine/DeveloperSettings.h"
#include "SplashScreenManagerSettings.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Common Splash Screen"))
class SPLASHSCREEN_API USplashScreenManagerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category="Startup Splash")
	TSoftClassPtr<UUserWidget> StartupSplashWidgetClass;

	UPROPERTY(Config, EditAnywhere, Category="Startup Splash")
	int32 StartupSplashZOrder = 20000;

	UPROPERTY(Config, EditAnywhere, Category="Startup Splash")
	bool bShowSplashScreenInPIE = false;
};
