// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LoadingStatusInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class ULoadingStatusInterface : public UInterface
{
	GENERATED_BODY()
};

class LOADINGSCREEN_API ILoadingStatusInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent)
	bool IsLoading(FText& Reason) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	bool ShouldReuseLogLineWhenDisplayLoadingReason() const;
};
