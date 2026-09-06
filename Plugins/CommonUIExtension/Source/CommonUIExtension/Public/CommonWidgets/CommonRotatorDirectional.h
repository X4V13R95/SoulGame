// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CommonButtonBase.h"
#include "Input/NavigationReply.h"
#include "CommonRotatorDirectional.generated.h"

class UCommonTextBlock;

UENUM(BlueprintType)
enum class ERotatorDirections : uint8
{
	Up,
	Down,
	Left,
	Right
};

UENUM(BlueprintType)
enum class ECommonRotatorDirection : uint8
{
	UpDown,
	LeftRight
};

DECLARE_LOG_CATEGORY_EXTERN(LogCommonRotatorDirectional, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRotatedWithDirection, int32, Value, ERotatorDirections, RotatorDir);

/**
* A button that can rotate between given text labels.
*/
UCLASS(Abstract)
class COMMONUIEXTENSION_API UCommonRotatorDirectional : public UCommonButtonBase
{
	GENERATED_UCLASS_BODY()

public:

	virtual bool Initialize() override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply);

	/** Handle and use controller navigation to rotate text */
	FNavigationDelegate OnNavigation;
	TSharedPtr<SWidget> HandleNavigation(EUINavigation UINavigation);

	/** Set the array of texts available */
	UFUNCTION(BlueprintCallable, Category = BaseBehavior)
	void PopulateTextLabels(TArray<FText> Labels);

	/** Gets the current text value of the slider. */
	UFUNCTION(BlueprintCallable, Category = BaseBehavior)
	FText GetSelectedText() const;

	UFUNCTION(BlueprintCallable, Category = "Behavior")
	virtual void SetRotatorDirection(ECommonRotatorDirection NewDirection);
	
	/** Sets the current value of the slider. */
	UFUNCTION(BlueprintCallable, Category = "Behavior")
	virtual void SetSelectedIndex(int32 InIndex);

	/** Gets the current selected index */
	UFUNCTION(BlueprintCallable, Category = "Behavior")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	/** Shift the current text left. */
	UFUNCTION(BlueprintCallable, Category = "Behavior")
	void ShiftTextUp();

	/** Shift the current text right. */
	UFUNCTION(BlueprintCallable, Category = "Behavior")
	void ShiftTextDown();

	UFUNCTION(BlueprintImplementableEvent)
	void RotatorDirectionChanged(ECommonRotatorDirection NewDirection);

	/** Called when the Selected state of this button changes. Provides the direction of rotation. */
	UPROPERTY(BlueprintAssignable, Category = BaseBehavior)
	FOnRotatedWithDirection OnRotatedWithDirection;

	DECLARE_EVENT_TwoParams(UCommonRotator, FRotationEvent, int32 /*Value*/, bool /*bUserInitiated*/);
	FRotationEvent OnRotatedEvent;

protected:
	virtual void ShiftTextUpInternal(bool bFromNavigation);
	virtual void ShiftTextDownInternal(bool bFromNavigation);
	
	UFUNCTION(BlueprintImplementableEvent, Category = Events, meta = (DisplayName = "On Options Populated"))
	void BP_OnOptionsPopulated(int32 Count);

	UFUNCTION(BlueprintImplementableEvent, Category = Events, meta = (DisplayName = "On Options Selected"))
	void BP_OnOptionSelected(int32 Index);
	
	/** The displayed text */
	UPROPERTY(BlueprintReadOnly, Category = CommonRotatorVertical, Meta = (BindWidget))
	TObjectPtr<UCommonTextBlock> MyText;

	// Holds the array of display texts
	TArray<FText> TextLabels;

	/** The index of the current text item */
	int32 SelectedIndex;
	
	ECommonRotatorDirection Direction;
};
