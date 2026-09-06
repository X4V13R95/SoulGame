#include "TimedSubtitlesComponent.h"

#include "TimedSubtitlesSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/DialogueWave.h"

UTimedSubtitlesComponent::UTimedSubtitlesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UTimedSubtitlesComponent::BeginPlay()
{
	Super::BeginPlay();

	SetComponentTickEnabled(false);
}

void UTimedSubtitlesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopSubtitles();

	Super::EndPlay(EndPlayReason);
}

void UTimedSubtitlesComponent::StartSubtitles(UDialogueWave* DialogueWave, const float StartTime)
{
	const auto GameInstance = UGameplayStatics::GetGameInstance(this);
	if (!GameInstance)
	{
		return;
	}

	const UTimedSubtitlesSubsystem* TimedSubtitlesSubsystem = GameInstance->GetSubsystem<UTimedSubtitlesSubsystem>();
	if (!TimedSubtitlesSubsystem || !TimedSubtitlesSubsystem->AreTimedSubtitlesEnabled())
	{
		return;
	}
	
	ActiveDialogueWave = DialogueWave;
	CurrentPlaybackTime = FMath::Max(0.0f, StartTime);
	CurrentSubtitleSegment = FTimedSubtitleSegment{};
	bHasCurrentSubtitle = false;
	bIsPlayingSubtitles = IsValid(DialogueWave);

	SetComponentTickEnabled(bIsPlayingSubtitles);

	UpdateCurrentSubtitle();
}

void UTimedSubtitlesComponent::StopSubtitles()
{
	const bool bHadSubtitle = bHasCurrentSubtitle;

	ActiveDialogueWave = nullptr;
	CurrentPlaybackTime = 0.0f;
	CurrentSubtitleSegment = FTimedSubtitleSegment{};
	bHasCurrentSubtitle = false;
	bIsPlayingSubtitles = false;

	SetComponentTickEnabled(false);

	if (bHadSubtitle)
	{
		OnSubtitleCleared.Broadcast();
	}
}

void UTimedSubtitlesComponent::SetPlaybackTime(const float NewPlaybackTime)
{
	CurrentPlaybackTime = FMath::Max(0.0f, NewPlaybackTime);

	if (bIsPlayingSubtitles)
	{
		UpdateCurrentSubtitle();
	}
}

float UTimedSubtitlesComponent::GetPlaybackTime() const
{
	return CurrentPlaybackTime;
}

bool UTimedSubtitlesComponent::GetCurrentSubtitleSegment(FTimedSubtitleSegment& OutSubtitleSegment) const
{
	if (!bHasCurrentSubtitle)
	{
		OutSubtitleSegment = FTimedSubtitleSegment{};
		return false;
	}

	OutSubtitleSegment = CurrentSubtitleSegment;
	return true;
}

bool UTimedSubtitlesComponent::GetSubtitleSegmentAtTime(
	const UDialogueWave* DialogueWave,
	const float PlaybackTime,
	FTimedSubtitleSegment& OutSubtitleSegment) const
{
	OutSubtitleSegment = FTimedSubtitleSegment{};

	if (!IsValid(SubtitlesData))
	{
		return false;
	}

	return SubtitlesData->GetTimedSubtitleSegmentForDialogue(
		DialogueWave,
		PlaybackTime,
		OutSubtitleSegment);
}

void UTimedSubtitlesComponent::TickComponent(
	const float DeltaTime,
	const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bIsPlayingSubtitles || !IsValid(ActiveDialogueWave))
	{
		return;
	}

	CurrentPlaybackTime += DeltaTime;

	UpdateCurrentSubtitle();
}

void UTimedSubtitlesComponent::UpdateCurrentSubtitle()
{
	FTimedSubtitleSegment NewSubtitleSegment;

	const bool bHasSubtitle = GetSubtitleSegmentAtTime(
		ActiveDialogueWave,
		CurrentPlaybackTime,
		NewSubtitleSegment);

	if (!bHasSubtitle)
	{
		if (bHasCurrentSubtitle)
		{
			CurrentSubtitleSegment = FTimedSubtitleSegment{};
			bHasCurrentSubtitle = false;
			OnSubtitleCleared.Broadcast();
		}

		return;
	}

	if (bHasCurrentSubtitle && AreSubtitleSegmentsEqual(CurrentSubtitleSegment, NewSubtitleSegment))
	{
		return;
	}

	CurrentSubtitleSegment = NewSubtitleSegment;
	bHasCurrentSubtitle = true;

	OnSubtitleChanged.Broadcast(CurrentSubtitleSegment);
}

bool UTimedSubtitlesComponent::AreSubtitleSegmentsEqual(
	const FTimedSubtitleSegment& A,
	const FTimedSubtitleSegment& B)
{
	if (!A.Text.EqualTo(B.Text))
	{
		return false;
	}

	if (A.TimeSegmentsByCulture.Num() != B.TimeSegmentsByCulture.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < A.TimeSegmentsByCulture.Num(); ++Index)
	{
		const FTimeSegment& TimeA = A.TimeSegmentsByCulture[Index];
		const FTimeSegment& TimeB = B.TimeSegmentsByCulture[Index];

		if (TimeA.CultureName != TimeB.CultureName ||
			!FMath::IsNearlyEqual(TimeA.StartTime, TimeB.StartTime) ||
			!FMath::IsNearlyEqual(TimeA.EndTime, TimeB.EndTime))
		{
			return false;
		}
	}

	return true;
}
