// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "CommonWidgets/CommonTimerSpinner.h"

void UCommonTimerSpinner::InitTimer()
{
	TArray<FText> Labels;
	
	Labels.Add(GetFormattedTimer(Secs));
	
	PopulateTextLabels(Labels);
	SelectedIndex = 0;
	SetSelectedIndex(SelectedIndex);
}

void UCommonTimerSpinner::SetSeconds(const int32 Seconds)
{
	Secs = Seconds;
	InitTimer();
}

void UCommonTimerSpinner::ShiftTextDownInternal(bool bFromNavigation)
{
	if (!bModifyMins)
	{
		--Secs;
	}
	else
	{
		Secs = FMath::Max(1, Secs - 60);
	}
	InitTimer();
	
	if (TextLabels.IsValidIndex(SelectedIndex))
	{
		if (OnRotatedWithDirection.IsBound())
		{
			OnRotatedWithDirection.Broadcast(SelectedIndex, Direction == ECommonRotatorDirection::UpDown ? ERotatorDirections::Down : ERotatorDirections::Left);
		}
		if (OnCommonTimerRotated.IsBound())
		{
			OnCommonTimerRotated.Broadcast(Secs, GetFormattedTimer(Secs));
		}

		OnRotatedEvent.Broadcast(SelectedIndex, bFromNavigation);
	}
}

void UCommonTimerSpinner::ShiftTextUpInternal(bool bFromNavigation)
{
	if (!bModifyMins)
	{
		++Secs;
	}
	else
	{
		Secs += 60;
	}
	InitTimer();
	if (TextLabels.IsValidIndex(SelectedIndex))
	{
		if (OnRotatedWithDirection.IsBound())
		{
			OnRotatedWithDirection.Broadcast(SelectedIndex, Direction == ECommonRotatorDirection::UpDown ? ERotatorDirections::Up : ERotatorDirections::Right);
		}
		if (OnCommonTimerRotated.IsBound())
		{
			OnCommonTimerRotated.Broadcast(Secs, GetFormattedTimer(Secs));
		}

		OnRotatedEvent.Broadcast(SelectedIndex, bFromNavigation);
	}
}

FText UCommonTimerSpinner::GetFormattedTimer(const float Seconds) const
{
	const float ClampedSeconds = FMath::Max(0.f, Seconds);

	const int32 TotalSeconds = FMath::FloorToInt(ClampedSeconds);
	const int32 Mins = TotalSeconds / 60;
	const int32 SecondsFromMins = TotalSeconds % 60;

	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Mins, SecondsFromMins));
}
