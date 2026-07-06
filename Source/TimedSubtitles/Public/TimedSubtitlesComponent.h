#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SubtitlesData.h"
#include "TimedSubtitlesComponent.generated.h"

class UDialogueWave;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnTimedSubtitleChanged,
	const FTimedSubtitleSegment&,
	SubtitleSegment);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTimedSubtitleCleared);

UCLASS(ClassGroup=(Audio), meta=(BlueprintSpawnableComponent))
class TIMEDSUBTITLES_API UTimedSubtitlesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTimedSubtitlesComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timed Subtitles")
	TObjectPtr<USubtitlesData> SubtitlesData;

	UPROPERTY(BlueprintAssignable, Category = "Timed Subtitles")
	FOnTimedSubtitleChanged OnSubtitleChanged;

	UPROPERTY(BlueprintAssignable, Category = "Timed Subtitles")
	FOnTimedSubtitleCleared OnSubtitleCleared;

	UFUNCTION(BlueprintCallable, Category = "Timed Subtitles")
	void StartSubtitles(UDialogueWave* DialogueWave, float StartTime = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "Timed Subtitles")
	void StopSubtitles();

	UFUNCTION(BlueprintCallable, Category = "Timed Subtitles")
	void SetPlaybackTime(float NewPlaybackTime);

	UFUNCTION(BlueprintPure, Category = "Timed Subtitles")
	float GetPlaybackTime() const;

	UFUNCTION(BlueprintPure, Category = "Timed Subtitles")
	bool GetCurrentSubtitleSegment(FTimedSubtitleSegment& OutSubtitleSegment) const;

	UFUNCTION(BlueprintPure, Category = "Timed Subtitles")
	bool GetSubtitleSegmentAtTime(
		const UDialogueWave* DialogueWave,
		float PlaybackTime,
		FTimedSubtitleSegment& OutSubtitleSegment) const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void TickComponent(
		float DeltaTime,
		ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateCurrentSubtitle();

	static bool AreSubtitleSegmentsEqual(
		const FTimedSubtitleSegment& A,
		const FTimedSubtitleSegment& B);

	UPROPERTY(Transient)
	TObjectPtr<UDialogueWave> ActiveDialogueWave;

	UPROPERTY(Transient)
	FTimedSubtitleSegment CurrentSubtitleSegment;

	float CurrentPlaybackTime = 0.0f;

	bool bIsPlayingSubtitles = false;

	bool bHasCurrentSubtitle = false;
};