// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "CommonRotatorDirectional.h"
#include "CommonTimerSpinner.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCommonTimerRotatedDelegate, int32, Seconds, FText, FormattedTimer);

/**
 * 
 */
UCLASS(HideCategories=(BaseBehavior), Abstract)
class COMMONUIEXTENSION_API UCommonTimerSpinner : public UCommonRotatorDirectional
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintCallable)
	void InitTimer();

	UFUNCTION(BlueprintPure)
	FORCEINLINE int32 GetSeconds() const { return Secs; }
	
	UFUNCTION(BlueprintCallable)
	void SetSeconds(const int32 Seconds);
	
	UPROPERTY(BlueprintAssignable)
	FOnCommonTimerRotatedDelegate OnCommonTimerRotated;
	
protected:
	virtual void ShiftTextDownInternal(bool bFromNavigation) override;
	virtual void ShiftTextUpInternal(bool bFromNavigation) override;
	
	UPROPERTY(EditAnywhere, meta = (ClampMin = 1, DisplayName = "Seconds"))
	int32 Secs;
	
	UPROPERTY(BlueprintReadWrite)
	bool bModifyMins;
	
private:
	FText GetFormattedTimer(const float Seconds) const;
};
