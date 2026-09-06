// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "SplashScreenManagerSubsystem.generated.h"

class SWidget;

DECLARE_LOG_CATEGORY_EXTERN(LogSplashScreenManager, Log, All);

UCLASS()
class SPLASHSCREEN_API USplashScreenManagerSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category="Splash Screen")
	UUserWidget* ShowStartupSplashScreenOnce(bool bPlaySplashActionImmediately);

	UFUNCTION(BlueprintPure, Category="Splash Screen")
	FORCEINLINE bool HasShownStartupSplashScreen() const { return bStartupSplashScreenShown; }

	UFUNCTION(BlueprintPure, Category="Splash Screen")
	FORCEINLINE UUserWidget* GetStartupSplashScreenWidget() const { return StartupSplashWidget; }

	//~FTickableObjectBase interface
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	//~End of FTickableObjectBase interface
	
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category="Splash Screen")
	void RemoveSplashScreenFromGameViewPort();
	
private:
	bool TryShowStartupSplashScreen();
	
	UPROPERTY()
	TObjectPtr<UUserWidget> StartupSplashWidget;

	TSharedPtr<SWidget> StartupSplashSlateWidget;
	
	bool bStartupSplashScreenRequested = false;
	bool bStartupSplashScreenShown = false;
	bool bPlaySplashActionWhenShown = false;
};
