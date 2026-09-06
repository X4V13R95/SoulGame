// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "SplashScreenManagerSubsystem.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "SplashScreenActionInterface.h"
#include "SplashScreenManagerSettings.h"

DEFINE_LOG_CATEGORY(LogSplashScreenManager);

void USplashScreenManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	StartupSplashWidget = nullptr;
	StartupSplashSlateWidget.Reset();
	bStartupSplashScreenShown = false;
	bStartupSplashScreenRequested = false;
	bPlaySplashActionWhenShown = false;
}

void USplashScreenManagerSubsystem::Deinitialize()
{
	RemoveSplashScreenFromGameViewPort();

	StartupSplashWidget = nullptr;
	StartupSplashSlateWidget.Reset();
	bStartupSplashScreenShown = false;
	bStartupSplashScreenRequested = false;
	bPlaySplashActionWhenShown = false;

	Super::Deinitialize();
}

UUserWidget* USplashScreenManagerSubsystem::ShowStartupSplashScreenOnce(const bool bPlaySplashActionImmediately)
{
	if (bStartupSplashScreenShown)
	{
		return StartupSplashWidget;
	}
	
	if (IsValid(StartupSplashWidget))
	{
		return StartupSplashWidget;
	}

	bStartupSplashScreenRequested = true;
	
	// Preserve an earlier request to play the action while waiting for the viewport to become available.
	bPlaySplashActionWhenShown = bPlaySplashActionWhenShown || bPlaySplashActionImmediately;
	
	return TryShowStartupSplashScreen() ? StartupSplashWidget : nullptr;
}

bool USplashScreenManagerSubsystem::TryShowStartupSplashScreen()
{
	if (IsValid(StartupSplashWidget))
	{
		return true;
	}

	if (!bStartupSplashScreenRequested)
	{
		return false;
	}

	if (IsRunningDedicatedServer())
	{
		return false;
	}

	const USplashScreenManagerSettings* Settings = GetDefault<USplashScreenManagerSettings>();
	if (!IsValid(Settings))
	{
		UE_LOG(LogSplashScreenManager, Warning, TEXT("Splash screen manager settings are invalid."));
		bStartupSplashScreenRequested = false;
		bPlaySplashActionWhenShown = false;
		return false;
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (!IsValid(GameInstance))
	{
		UE_LOG(LogSplashScreenManager, Warning, TEXT("Cannot show startup splash screen because game instance is invalid."));
		return false;
	}

	if (const UWorld* World = GameInstance->GetWorld(); IsValid(World) && !Settings->bShowSplashScreenInPIE && World->WorldType == EWorldType::PIE)
	{
		bStartupSplashScreenRequested = false;
		bPlaySplashActionWhenShown = false;
		return false;
	}

	const TSubclassOf<UUserWidget> WidgetClass = Settings->StartupSplashWidgetClass.LoadSynchronous();
	if (!IsValid(WidgetClass))
	{
		UE_LOG(LogSplashScreenManager, Warning, TEXT("Startup splash widget class is invalid."));
		bStartupSplashScreenRequested = false;
		bPlaySplashActionWhenShown = false;
		return false;
	}

	UGameViewportClient* GameViewportClient = GameInstance->GetGameViewportClient();
	if (!IsValid(GameViewportClient))
	{
		return false;
	}

	StartupSplashWidget = UUserWidget::CreateWidgetInstance(*GameInstance, WidgetClass, NAME_None);
	if (!IsValid(StartupSplashWidget))
	{
		UE_LOG(LogSplashScreenManager, Warning, TEXT("Failed to create startup splash widget."));
		bStartupSplashScreenRequested = false;
		bPlaySplashActionWhenShown = false;
		return false;
	}

	StartupSplashSlateWidget = StartupSplashWidget->TakeWidget();
	GameViewportClient->AddViewportWidgetContent(StartupSplashSlateWidget.ToSharedRef(), Settings->StartupSplashZOrder);
	bStartupSplashScreenShown = true;
	bStartupSplashScreenRequested = false;

	if (bPlaySplashActionWhenShown)
	{
		if (StartupSplashWidget->GetClass()->ImplementsInterface(USplashScreenActionInterface::StaticClass()))
		{
			ISplashScreenActionInterface::Execute_PlaySplashAction(StartupSplashWidget);
		}
		else
		{
			UE_LOG(
				LogSplashScreenManager,
				Warning,
				TEXT("Startup splash widget %s does not implement SplashScreenActionInterface."),
				*GetNameSafe(StartupSplashWidget));
		}
	}
	bPlaySplashActionWhenShown = false;

	return true;
}

void USplashScreenManagerSubsystem::Tick(float DeltaTime)
{
	TryShowStartupSplashScreen();
}

ETickableTickType USplashScreenManagerSubsystem::GetTickableTickType() const
{
	if (IsTemplate())
	{
		return ETickableTickType::Never;
	}

	return ETickableTickType::Conditional;
}

bool USplashScreenManagerSubsystem::IsTickable() const
{
	return bStartupSplashScreenRequested && !bStartupSplashScreenShown;
}

TStatId USplashScreenManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USplashScreenManagerSubsystem, STATGROUP_Tickables);
}

UWorld* USplashScreenManagerSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetWorld() : nullptr;
}

void USplashScreenManagerSubsystem::RemoveSplashScreenFromGameViewPort()
{
	bStartupSplashScreenRequested = false;
	bPlaySplashActionWhenShown = false;
	
	UGameInstance* GameInstance = GetGameInstance();
	if (!StartupSplashSlateWidget.IsValid() || !IsValid(GameInstance))
	{
		return;
	}

	if (UGameViewportClient* GameViewportClient = GameInstance->GetGameViewportClient())
	{
		GameViewportClient->RemoveViewportWidgetContent(StartupSplashSlateWidget.ToSharedRef());
	}

	StartupSplashSlateWidget.Reset();
}
