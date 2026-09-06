// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Sound/DialogueTypes.h"
#include "SubtitlesData.generated.h"

class UDialogueWave;

USTRUCT(BlueprintType)
struct FTimeSegment
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle", meta = (GetOptions = "TimedSubtitles.SubtitlesData.GetAvailableCultureNames"))
	FName CultureName{};
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle")
	float StartTime{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle")
	float EndTime{};
};

USTRUCT(BlueprintType)
struct FTimedSubtitleSegment
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle", meta = (MultiLine = true))
	FText Text{};	
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle")
	TArray<FTimeSegment> TimeSegmentsByCulture{};
};

USTRUCT(BlueprintType)
struct FSubtitledDialogue
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TSoftObjectPtr<UDialogueWave> DialogueWave{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bUseDialogueWaveSubtitles{};
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle", meta = (EditCondition = "bUseDialogueWaveSubtitles", EditConditionHides))
	FDialogueContext DialogueContext{};
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Subtitle", meta = (EditCondition = "!bUseDialogueWaveSubtitles", EditConditionHides))
	TArray<FTimedSubtitleSegment> SubtitleSegments{};
};

/**
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class TIMEDSUBTITLES_API USubtitlesData : public UDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FSubtitledDialogue> TimedSubtitledDialogues;
	
	UFUNCTION(BlueprintPure, Category = "Subtitles")
	bool GetTimedSubtitleSegmentForDialogue(
		const UDialogueWave* DialogueWave,
		float PlaybackTime,
		FTimedSubtitleSegment& OutSubtitleSegment) const;
	
#if WITH_EDITOR
	UFUNCTION()
	static TArray<FString> GetAvailableCultureNames();
#endif
};
