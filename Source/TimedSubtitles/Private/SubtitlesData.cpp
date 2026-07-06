// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "SubtitlesData.h"

#include "Internationalization/Culture.h"
#include "Sound/DialogueWave.h"

bool USubtitlesData::GetTimedSubtitleSegmentForDialogue(
	const UDialogueWave* DialogueWave,
	const float PlaybackTime,
	FTimedSubtitleSegment& OutSubtitleSegment) const
{
	OutSubtitleSegment = FTimedSubtitleSegment{};

	if (!IsValid(DialogueWave))
	{
		return false;
	}

	const FSubtitledDialogue* MatchingDialogue = nullptr;

	for (const FSubtitledDialogue& Entry : TimedSubtitledDialogues)
	{
		if (Entry.DialogueWave == DialogueWave)
		{
			MatchingDialogue = &Entry;
			break;
		}
	}

	if (!MatchingDialogue)
	{
		return false;
	}

	if (MatchingDialogue->bUseDialogueWaveSubtitles)
	{
		const FText LocalizedText = DialogueWave->GetLocalizedSubtitle(MatchingDialogue->DialogueContext);

		if (LocalizedText.IsEmpty())
		{
			return false;
		}

		OutSubtitleSegment.Text = LocalizedText;
		return true;
	}

	const FCulturePtr CurrentCulture = FInternationalization::Get().GetCurrentLanguage();

	const FString CurrentCultureName =
		CurrentCulture.IsValid() ? CurrentCulture->GetName() : FString{};

	const FString CurrentLanguageCode =
		CurrentCulture.IsValid() ? CurrentCulture->GetTwoLetterISOLanguageName() : FString{};
	
	for (const FTimedSubtitleSegment& Segment : MatchingDialogue->SubtitleSegments)
	{
		for (const FTimeSegment& TimeSegment : Segment.TimeSegmentsByCulture)
		{
			const FString SegmentCultureName = TimeSegment.CultureName.ToString();

			const bool bCultureMatches =
				SegmentCultureName.Equals(CurrentCultureName, ESearchCase::IgnoreCase) ||
				SegmentCultureName.Equals(CurrentLanguageCode, ESearchCase::IgnoreCase);

			if (bCultureMatches &&
				PlaybackTime >= TimeSegment.StartTime &&
				PlaybackTime < TimeSegment.EndTime)
			{
				OutSubtitleSegment = Segment;

				OutSubtitleSegment.TimeSegmentsByCulture.Reset();
				OutSubtitleSegment.TimeSegmentsByCulture.Add(TimeSegment);

				return true;
			}
		}
	}

	return false;
}
#if WITH_EDITOR
TArray<FString> USubtitlesData::GetAvailableCultureNames()
{
	TArray<FString> CultureNames = FTextLocalizationManager::Get().GetLocalizedCultureNames(ELocalizationLoadFlags::Game);

	CultureNames.Sort();

	return CultureNames;
}
#endif