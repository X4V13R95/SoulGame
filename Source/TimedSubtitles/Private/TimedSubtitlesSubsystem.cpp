// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "TimedSubtitlesSubsystem.h"
#include "Engine/Engine.h"

DEFINE_LOG_CATEGORY(LogTimedSubtitlesSubsystem)

void UTimedSubtitlesSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	

	if (GEngine && GEngine->bSubtitlesEnabled)
	{
		bRuntimeTimedSubtitlesEnabled = false;
		UE_LOG(LogTimedSubtitlesSubsystem, Warning, TEXT("Timed Subtitles disabled. Unreal Engine built-in subtitles are currently enabled. Disable the built-in subtitle system from project settings to use Timed Subtitles."))
	}
}

void UTimedSubtitlesSubsystem::SetTimedSubtitlesEnabled(bool bEnabled)
{
	if (GEngine && GEngine->bSubtitlesEnabled)
	{
		bRuntimeTimedSubtitlesEnabled = false;
		UE_LOG(LogTimedSubtitlesSubsystem, Warning, TEXT("Failed to enable Timed Subtitles. Unreal Engine built-in subtitles are currently enabled. Disable the built-in subtitle system from project settings before enabling Timed Subtitles."))
		
#if WITH_EDITOR 
		FMessageLog("PIE").Warning(FText::FromString("Failed to enable Timed Subtitles. Unreal Engine built-in subtitles are currently enabled. Disable the built-in subtitle system from project settings before enabling Timed Subtitles."));
#endif
		return;
	}
	
	bRuntimeTimedSubtitlesEnabled = bEnabled;
	
}

bool UTimedSubtitlesSubsystem::AreTimedSubtitlesEnabled() const
{
	return bRuntimeTimedSubtitlesEnabled;
}