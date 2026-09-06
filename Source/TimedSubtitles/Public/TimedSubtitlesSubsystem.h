// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimedSubtitlesSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogTimedSubtitlesSubsystem, Log, All);

/**
 * 
 */
UCLASS()
class TIMEDSUBTITLES_API UTimedSubtitlesSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable)
	void SetTimedSubtitlesEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure)
	bool AreTimedSubtitlesEnabled() const;

private:
	bool bRuntimeTimedSubtitlesEnabled = true;
};