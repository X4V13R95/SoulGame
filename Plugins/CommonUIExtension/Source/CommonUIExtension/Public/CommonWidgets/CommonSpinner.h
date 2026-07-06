// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "CommonRotatorDirectional.h"
#include "CommonSpinner.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpinnerChangedDelegate, int32, NewValue);

/**
 * 
 */
UCLASS(HideCategories=(BaseBehavior), Abstract)
class COMMONUIEXTENSION_API UCommonSpinner : public UCommonRotatorDirectional
{
	GENERATED_BODY()
	
public:
	virtual bool Initialize() override;
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE int32 GetMinSpinnerValue() const { return MinSpinnerValue; }
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE int32 GetMaxSpinnerValue() const { return MaxSpinnerValue; }
	
	UFUNCTION(BlueprintCallable)
	void SetMinSpinnerValue(const int32 NewMinSpinnerValue);
	
	UFUNCTION(BlueprintCallable)
	void SetMaxSpinnerValue(const int32 NewMaxSpinnerValue);
	
	UFUNCTION(BlueprintPure)
	int32 GetSelectedValue() const;
	
	UFUNCTION(BlueprintCallable, Category="Spinner Behavior")
	void PopulateSpinner();
	
	UFUNCTION(BlueprintCallable, Category = "Spinner Behavior")
	void SetSelectedValue(int32 InValue);
	
	UPROPERTY(BlueprintAssignable)
	FOnSpinnerChangedDelegate OnSpinnerChanged;
	
protected:
	void Rotated(int32 Value, bool bUserInitiated);
	
	UPROPERTY(EditAnywhere)
	int32 MinSpinnerValue;
	
	UPROPERTY(EditAnywhere)
	int32 MaxSpinnerValue;
	
};
