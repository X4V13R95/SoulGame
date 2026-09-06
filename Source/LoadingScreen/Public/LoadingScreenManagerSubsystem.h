// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LoadingScreenManagerSubsystem.generated.h"

class ILoadingStatusInterface;
/**
 * 
 */

DECLARE_LOG_CATEGORY_EXTERN(LogLoadingScreenManager, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLoadingScreenTextReasonChangedDelegate, const FText&, NewReason, const UObject*, OwnerObject);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLoadingStatusChangedDelegate, bool, bIsLoading);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLoadingProgressChangedDelegate, float, Progress);

class FLoadingScreenInputPreProcessor : public IInputProcessor
{
public:
	FLoadingScreenInputPreProcessor() { }
	virtual ~FLoadingScreenInputPreProcessor() { }

	bool CanEatInput() const
	{
		return !GIsEditor;
	}

	//~IInputProcess interface
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override { }

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return CanEatInput(); }
	virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return CanEatInput(); }
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override { return CanEatInput(); }
	virtual bool HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return CanEatInput(); }
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return CanEatInput(); }
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return CanEatInput(); }
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return CanEatInput(); }
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override { return CanEatInput(); }
	virtual bool HandleMotionDetectedEvent(FSlateApplication& SlateApp, const FMotionEvent& MotionEvent) override { return CanEatInput(); }
	//~End of IInputProcess interface
};

UCLASS()
class LOADINGSCREEN_API ULoadingScreenManagerSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	//~FTickableObjectBase interface
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	//~End of FTickableObjectBase interface
	
	UFUNCTION(BlueprintCallable, Category = LoadingScreenManager)
	void RegisterLoadingObject(TScriptInterface<ILoadingStatusInterface> ObjectToRegister);
	
	UFUNCTION(BlueprintCallable, Category = LoadingScreenManager)
	void UnregisterLoadingObject(TScriptInterface<ILoadingStatusInterface> ObjectToUnregister);
	
	UFUNCTION(BlueprintPure)
	bool IsGameLoading() const;
	
	UFUNCTION(BlueprintPure)
	float GetLoadingScreenAdditionalSeconds() const;
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE float GetLoadingProgress() const { return Progress; }
	
	UPROPERTY(BlueprintAssignable)
	FOnLoadingScreenTextReasonChangedDelegate OnLoadingScreenTextReasonChanged;
	
	UPROPERTY(BlueprintAssignable)
	FOnLoadingStatusChangedDelegate OnLoadingStatusChanged;
	
	UPROPERTY(BlueprintAssignable)
	FOnLoadingProgressChangedDelegate OnLoadingProgressChanged;
	
protected:
	void SetLoadingScreenTextReason(const FText& Reason, const UObject* OwnerObject = nullptr);
	void SetLoadingStatus(bool bNewIsLoading);
	
private:
	bool ShouldTickLoadingScreenManager() const;

	void HandlePreLoadMap(const FWorldContext& WorldContext, const FString& MapName);
	void HandlePostLoadMap(UWorld* World);
	
	bool IsNeededLoadingScreen();
	void UpdateLoadingScreen();
	
	void ShowLoadingScreen();
	void HideLoadingScreen();
	
	void RemoveWidgetFromViewport();
	
	void StartBlockingInput();
	void StopBlockingInput();
	
	bool IsShowingInitialLoadingScreen() const;
	void ChangePerformanceSettings(bool bEnablingLoadingScreen);
	
	void SetLoadingProgress(float NewProgress);
	
	float ComputeLoadingProgress();
	bool AreAllLoadingObjectsReady() const;
	
	TSharedPtr<IInputProcessor> InputPreProcessor;
	TSharedPtr<SWidget> LoadingScreenWidget;
	TArray<TWeakInterfacePtr<ILoadingStatusInterface>> LoadingObjects;
	bool bCurrentlyInLoadMap = false;
	bool bIsCurrentlyLoading = false;
	bool bCurrentlyShowingLoadingScreen = false;
	FText LoadingScreenReason;
	float LoadingScreenAllowedToHideTime = -1.0;
	bool bWaitingForHoldTime = false;
	float Progress = 0.f;
};