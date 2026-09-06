// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "LoadingScreenManagerSubsystem.h"

#include "LoadingScreenSettings.h"
#include "LoadingStatusInterface.h"
#include "PreLoadScreenManager.h"
#include "ShaderPipelineCache.h"
#include "Blueprint/UserWidget.h"
#include "HAL/ThreadHeartBeat.h"
#include "Widgets/Images/SThrobber.h"
#include "GameFramework/GameStateBase.h"
#define LOCTEXT_NAMESPACE "LoadingScreen"

DEFINE_LOG_CATEGORY(LogLoadingScreenManager);

namespace LoadingScreenCVars
{
	// CVars
	static float HoldLoadingScreenAdditionalSecs = 2.0f;
	static FAutoConsoleVariableRef CVarHoldLoadingScreenUpAtLeastThisLongInSecs(
		TEXT("CommonLoadingScreen.HoldLoadingScreenAdditionalSecs"),
		HoldLoadingScreenAdditionalSecs,
		TEXT("How long to hold the loading screen up after other loading finishes (in seconds) to try to give texture streaming a chance to avoid blurriness"),
		ECVF_Default | ECVF_Preview);
}

void ULoadingScreenManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	FCoreUObjectDelegates::PreLoadMapWithContext.AddUObject(this, &ThisClass::HandlePreLoadMap);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ThisClass::HandlePostLoadMap);
}

void ULoadingScreenManagerSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMapWithContext.RemoveAll(this);
	FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);

	Super::Deinitialize();
}

void ULoadingScreenManagerSubsystem::Tick(float DeltaTime)
{
	UpdateLoadingScreen();
}

ETickableTickType ULoadingScreenManagerSubsystem::GetTickableTickType() const
{
	if (IsTemplate())
	{
		return ETickableTickType::Never;
	}
	return ETickableTickType::Conditional;
}

bool ULoadingScreenManagerSubsystem::IsTickable() const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI || !GI->GetGameViewportClient())
	{
		return false;
	}

	//Tick only if we are loading, don't tick when loading screen is hidden (loading complete)
	return ShouldTickLoadingScreenManager();
}

TStatId ULoadingScreenManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULoadingScreenManagerSubsystem, STATGROUP_Tickables);
}

UWorld* ULoadingScreenManagerSubsystem::GetTickableGameObjectWorld() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetWorld() : nullptr;
}

void ULoadingScreenManagerSubsystem::RegisterLoadingObject(TScriptInterface<ILoadingStatusInterface> ObjectToRegister)
{
	if (!IsValid(ObjectToRegister.GetObject()))
	{
		UE_LOG(LogLoadingScreenManager, Warning, TEXT("ObjectToRegister is not valid and cannot be registered."));
		return;
	}
	
	LoadingObjects.AddUnique(ObjectToRegister);
	UpdateLoadingScreen();
}

void ULoadingScreenManagerSubsystem::UnregisterLoadingObject(TScriptInterface<ILoadingStatusInterface> ObjectToUnregister)
{
	LoadingObjects.Remove(ObjectToUnregister);
}

bool ULoadingScreenManagerSubsystem::IsGameLoading() const
{
	return bIsCurrentlyLoading;
}

float ULoadingScreenManagerSubsystem::GetLoadingScreenAdditionalSeconds() const
{
	const ULoadingScreenSettings* Settings = GetDefault<ULoadingScreenSettings>();
	return Settings->HoldLoadingScreenAdditionalSecs;
}

void ULoadingScreenManagerSubsystem::SetLoadingScreenTextReason(const FText& Reason, const UObject* OwnerObject)
{
	if (LoadingScreenReason.EqualTo(Reason))
	{
		return;
	}
	
	LoadingScreenReason = Reason;
	OnLoadingScreenTextReasonChanged.Broadcast(LoadingScreenReason, OwnerObject);
}

void ULoadingScreenManagerSubsystem::SetLoadingStatus(const bool bNewIsLoading)
{
	if (bIsCurrentlyLoading == bNewIsLoading)
	{
		return;
	}

	bIsCurrentlyLoading = bNewIsLoading;
	OnLoadingStatusChanged.Broadcast(bIsCurrentlyLoading);
}

bool ULoadingScreenManagerSubsystem::ShouldTickLoadingScreenManager() const
{
	if (IsTemplate())
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance || !GameInstance->GetGameViewportClient())
	{
		return false;
	}

	// If we are already showing/loading/finalizing, keep ticking.
	if (bCurrentlyShowingLoadingScreen || bIsCurrentlyLoading || bWaitingForHoldTime || bCurrentlyInLoadMap)
	{
		return true;
	}

	const FWorldContext* Context = GameInstance->GetWorldContext();
	if (!Context)
	{
		return true;
	}

	UWorld* World = Context->World();
	if (!World)
	{
		return true;
	}

	if (!Context->TravelURL.IsEmpty())
	{
		return true;
	}

	if (Context->PendingNetGame != nullptr)
	{
		return true;
	}

	if (World->IsInSeamlessTravel())
	{
		return true;
	}

	if (!World->HasBegunPlay())
	{
		return true;
	}

	if (World->GetGameState<AGameStateBase>() == nullptr)
	{
		return true;
	}

	return false;
}

float ULoadingScreenManagerSubsystem::ComputeLoadingProgress()
{
	float TotalProgress = 0.0f;

	const UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return TotalProgress;
	}

	TotalProgress += 0.10f;

	const FWorldContext* Context = GI->GetWorldContext();
	if (!Context)
	{
		return TotalProgress;
	}

	TotalProgress += 0.10f;

	UWorld* World = Context->World();
	if (!World)
	{
		return TotalProgress;
	}

	TotalProgress += 0.10f;

	if (World->GetGameState<AGameStateBase>())
	{
		TotalProgress += 0.10f;
	}

	if (!bCurrentlyInLoadMap)
	{
		TotalProgress += 0.10f;
	}

	if (Context->TravelURL.IsEmpty())
	{
		TotalProgress += 0.10f;
	}

	if (Context->PendingNetGame == nullptr)
	{
		TotalProgress += 0.10f;
	}

	if (World->HasBegunPlay() && !World->IsInSeamlessTravel())
	{
		TotalProgress += 0.10f;
	}

	// Custom objects range: +10%
	if (AreAllLoadingObjectsReady())
	{
		TotalProgress += 0.10f;
	}

	// Finalizing range: +10%
	if (bWaitingForHoldTime)
	{
		const double Now = FPlatformTime::Seconds();
		const double HoldDuration = GetLoadingScreenAdditionalSeconds();

		if (HoldDuration > 0.0)
		{
			const double Remaining = LoadingScreenAllowedToHideTime - Now;
			const double Completed = 1.0 - FMath::Clamp(Remaining / HoldDuration, 0.0, 1.0);

			TotalProgress += 0.10f * Completed;
		}
	}
	else if (!IsNeededLoadingScreen())
	{
		TotalProgress += 0.10f;
	}

	return FMath::Clamp(TotalProgress, 0.0f, 1.0f);
}

bool ULoadingScreenManagerSubsystem::AreAllLoadingObjectsReady() const
{
	for (const auto& LoadingObject : LoadingObjects)
	{
		UObject* Object = LoadingObject.GetObject();

		if (!IsValid(Object))
		{
			continue;
		}

		FText Reason;

		if (ILoadingStatusInterface::Execute_IsLoading(Object, Reason))
		{
			return false;
		}
	}

	return true;
}

bool ULoadingScreenManagerSubsystem::IsNeededLoadingScreen()
{
	const UGameInstance* LocalGameInstance = GetGameInstance();
	if (!LocalGameInstance)
	{
		return false;
	}
	
	const FWorldContext* Context = LocalGameInstance->GetWorldContext();
	if (Context == nullptr)
	{
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextContext" ,"Loading Context..."));
		return true;
	}

	UWorld* World = Context->World();
	if (World == nullptr)
	{
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextWorld" ,"Loading World..."));
		return true;
	}

	AGameStateBase* GameState = World->GetGameState<AGameStateBase>();
	if (GameState == nullptr)
	{
		// The game state has not yet replicated.
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextGameState" ,"Loading Game State..."));
		return true;
	}

	if (bCurrentlyInLoadMap)
	{
		// Show a loading screen if we are in LoadMap
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextMap" ,"Loading Map..."));
		return true;
	}

	if (!Context->TravelURL.IsEmpty())
	{
		// Show a loading screen when pending travel
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextTravel" ,"Traveling to another map..."));
		return true;
	}

	if (Context->PendingNetGame != nullptr)
	{
		// Connecting to another server
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextServer" ,"Connecting to Server..."));
		return true;
	}

	if (!World->HasBegunPlay())
	{
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextWorldWait" ,"Waiting for World..."));
		return true;
	}

	if (World->IsInSeamlessTravel())
	{
		// Show a loading screen during seamless travel
		SetLoadingScreenTextReason(LOCTEXT("LoadingTextTravel" ,"Traveling to another map..."));
		return true;
	}
	
	for (auto& LoadingObject : LoadingObjects)
	{
		if (FText Reason; IsValid(LoadingObject.GetObject()) && ILoadingStatusInterface::Execute_IsLoading(LoadingObject.GetObject(), Reason))
		{
			SetLoadingScreenTextReason(Reason, LoadingObject.GetObject());
			return true;
		}
	}
	
	return false;
}

void ULoadingScreenManagerSubsystem::UpdateLoadingScreen()
{
	if (IsRunningDedicatedServer())
	{
		return;
	}
	const ULoadingScreenSettings* Settings = GetDefault<ULoadingScreenSettings>();

	const bool bNeedsLoadingScreen = IsNeededLoadingScreen();

	if (bNeedsLoadingScreen)
	{
		// Reset hold timer while something is still loading
		bWaitingForHoldTime = false;
		LoadingScreenAllowedToHideTime = -1.0;

		FThreadHeartBeat::Get().MonitorCheckpointStart(
			GetFName(),
			Settings->LoadingScreenHeartbeatHangDuration
		);

		SetLoadingProgress(ComputeLoadingProgress());
		ShowLoadingScreen();
		return;
	}

	// Nothing is loading anymore, but loading screen is currently visible.
	if (bCurrentlyShowingLoadingScreen)
	{
		const bool bShouldApplyHoldTime =
			Settings->HoldLoadingScreenAdditionalSecs > 0.0f
#if WITH_EDITOR
			&& (!GIsEditor || Settings->ForceTickLoadingScreenEvenInEditor)
#endif
			;

		if (bShouldApplyHoldTime)
		{
			SetLoadingProgress(ComputeLoadingProgress());
			if (!bWaitingForHoldTime)
			{
				bWaitingForHoldTime = true;
				LoadingScreenAllowedToHideTime =
					FPlatformTime::Seconds() + Settings->HoldLoadingScreenAdditionalSecs;

				SetLoadingScreenTextReason(LOCTEXT("LoadingTextFinalizing", "Finalizing..."));
			}

			if (FPlatformTime::Seconds() < LoadingScreenAllowedToHideTime)
			{
				return;
			}
		}
	}

	bWaitingForHoldTime = false;
	LoadingScreenAllowedToHideTime = -1.0;

	HideLoadingScreen();
	FThreadHeartBeat::Get().MonitorCheckpointEnd(GetFName());
}

void ULoadingScreenManagerSubsystem::ShowLoadingScreen()
{
	if (bCurrentlyShowingLoadingScreen || IsRunningDedicatedServer())
	{
		return;
	}

	// Unable to show loading screen if the engine is still loading with its loading screen.
	if (FPreLoadScreenManager::Get() && FPreLoadScreenManager::Get()->HasActivePreLoadScreenType(EPreLoadScreenTypes::EngineLoadingScreen))
	{
		return;
	}

	//TimeLoadingScreenShown = FPlatformTime::Seconds();

	bCurrentlyShowingLoadingScreen = true;
	
	const ULoadingScreenSettings* Settings = GetDefault<ULoadingScreenSettings>();
	
	if (!IsShowingInitialLoadingScreen())
	{
		UGameInstance* LocalGameInstance = GetGameInstance();
		if (!LocalGameInstance)
		{
			bCurrentlyShowingLoadingScreen = false;
			return;
		}

		UGameViewportClient* GameViewportClient = LocalGameInstance->GetGameViewportClient();
		if (!IsValid(GameViewportClient))
		{
			UE_LOG(LogLoadingScreenManager, Error, TEXT("GameViewportClient is not valid."));
			bCurrentlyShowingLoadingScreen = false;
			return;
		}

		// Eat input while the loading screen is displayed
		StartBlockingInput();

		SetLoadingStatus(true);

		// Create the loading screen widget
		TSubclassOf<UUserWidget> LoadingScreenWidgetClass = Settings->LoadingScreenWidget.TryLoadClass<UUserWidget>();
		UUserWidget* UserWidget = LoadingScreenWidgetClass
			? UUserWidget::CreateWidgetInstance(*LocalGameInstance, LoadingScreenWidgetClass, NAME_None)
			: nullptr;
		if (UserWidget)
		{
			LoadingScreenWidget = UserWidget->TakeWidget();
		}
		else
		{
			UE_LOG(LogLoadingScreenManager, Error, TEXT("Failed to load the loading screen widget %s, falling back to placeholder."), *Settings->LoadingScreenWidget.ToString());
			LoadingScreenWidget = SNew(SThrobber);
		}

		// Add to the viewport at a high ZOrder to make sure it is on top of most things
		GameViewportClient->AddViewportWidgetContent(LoadingScreenWidget.ToSharedRef(), Settings->LoadingScreenZOrder);

		ChangePerformanceSettings(/*bEnableLoadingScreen=*/ true);
		if (!GIsEditor || Settings->ForceTickLoadingScreenEvenInEditor)
		{
			// Tick Slate to make sure the loading screen is displayed immediately
			FSlateApplication::Get().Tick();
		}
	}
}

void ULoadingScreenManagerSubsystem::HideLoadingScreen()
{
	if (!bCurrentlyShowingLoadingScreen)
	{
		return;
	}

	StopBlockingInput();
	
	if (!IsShowingInitialLoadingScreen())
	{
		GEngine->ForceGarbageCollection(true);

		RemoveWidgetFromViewport();
	
		ChangePerformanceSettings(/*bEnableLoadingScreen=*/ false);

		// Let observers know that the loading screen is done
		SetLoadingStatus(false);
	}

	//const double LoadingScreenDuration = FPlatformTime::Seconds() - TimeLoadingScreenShown;
	//UE_LOG(LogLoadingScreen, Log, TEXT("LoadingScreen was visible for %.2fs"), LoadingScreenDuration);

	bCurrentlyShowingLoadingScreen = false;
}

void ULoadingScreenManagerSubsystem::RemoveWidgetFromViewport()
{
	UGameInstance* LocalGameInstance = GetGameInstance();
	if (LoadingScreenWidget.IsValid() && LocalGameInstance)
	{
		if (UGameViewportClient* GameViewportClient = LocalGameInstance->GetGameViewportClient())
		{
			GameViewportClient->RemoveViewportWidgetContent(LoadingScreenWidget.ToSharedRef());
		}
		LoadingScreenWidget.Reset();
	}
}

void ULoadingScreenManagerSubsystem::StartBlockingInput()
{
	if (!InputPreProcessor.IsValid())
	{
		InputPreProcessor = MakeShareable<FLoadingScreenInputPreProcessor>(new FLoadingScreenInputPreProcessor());
		FSlateApplication::Get().RegisterInputPreProcessor(InputPreProcessor, 0);
	}
}

void ULoadingScreenManagerSubsystem::StopBlockingInput()
{
	if (InputPreProcessor.IsValid())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputPreProcessor);
		InputPreProcessor.Reset();
	}
}

bool ULoadingScreenManagerSubsystem::IsShowingInitialLoadingScreen() const
{
	FPreLoadScreenManager* PreLoadScreenManager = FPreLoadScreenManager::Get();
	return (PreLoadScreenManager != nullptr) && PreLoadScreenManager->HasValidActivePreLoadScreen();
}

void ULoadingScreenManagerSubsystem::ChangePerformanceSettings(bool bEnablingLoadingScreen)
{
	UGameInstance* LocalGameInstance = GetGameInstance();
	if (!LocalGameInstance)
	{
		return;
	}

	UGameViewportClient* GameViewportClient = LocalGameInstance->GetGameViewportClient();
	if (!GameViewportClient)
	{
		return;
	}

	FShaderPipelineCache::SetBatchMode(bEnablingLoadingScreen ? FShaderPipelineCache::BatchMode::Fast : FShaderPipelineCache::BatchMode::Background);

	// Don't bother drawing the 3D world while we're loading
	GameViewportClient->bDisableWorldRendering = bEnablingLoadingScreen;

	// Make sure to prioritize streaming in levels if the loading screen is up
	if (UWorld* ViewportWorld = GameViewportClient->GetWorld())
	{
		if (AWorldSettings* WorldSettings = ViewportWorld->GetWorldSettings(false, false))
		{
			WorldSettings->bHighPriorityLoadingLocal = bEnablingLoadingScreen;
		}
	}

	if (bEnablingLoadingScreen)
	{
		// Set a new hang detector timeout multiplier when the loading screen is visible.
		double HangDurationMultiplier;
		if (!GConfig || !GConfig->GetDouble(TEXT("Core.System"), TEXT("LoadingScreenHangDurationMultiplier"), /*out*/ HangDurationMultiplier, GEngineIni))
		{
			HangDurationMultiplier = 1.0;
		}
		FThreadHeartBeat::Get().SetDurationMultiplier(HangDurationMultiplier);

		// Do not report hitches while the loading screen is up
		FGameThreadHitchHeartBeat::Get().SuspendHeartBeat();
	}
	else
	{
		// Restore the hang detector timeout when we hide the loading screen
		FThreadHeartBeat::Get().SetDurationMultiplier(1.0);

		// Resume reporting hitches now that the loading screen is down
		FGameThreadHitchHeartBeat::Get().ResumeHeartBeat();
	}
}

void ULoadingScreenManagerSubsystem::SetLoadingProgress(float NewProgress)
{
	NewProgress = FMath::Clamp(NewProgress, 0.0f, 1.0f);

	if (FMath::IsNearlyEqual(Progress, NewProgress, 0.005f))
	{
		return;
	}

	Progress = NewProgress;
	OnLoadingProgressChanged.Broadcast(Progress);
}

void ULoadingScreenManagerSubsystem::HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName)
{
	//Empty loading objects from the old map if any.
	LoadingObjects.Reset();
	if (WorldContext.OwningGameInstance == GetGameInstance())
	{
		bCurrentlyInLoadMap = true;

		// Update the loading screen immediately if the engine is initialized
		if (GEngine->IsInitialized())
		{
			UpdateLoadingScreen();
		}
	}
}

void ULoadingScreenManagerSubsystem::HandlePostLoadMap(UWorld* World)
{
	if ((World != nullptr) && (World->GetGameInstance() == GetGameInstance()))
	{
		bCurrentlyInLoadMap = false;
	}
}

#undef LOCTEXT_NAMESPACE
