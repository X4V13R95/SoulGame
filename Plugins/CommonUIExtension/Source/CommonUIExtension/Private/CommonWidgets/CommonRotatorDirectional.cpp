// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "CommonWidgets/CommonRotatorDirectional.h"
#include "CommonTextBlock.h"

DEFINE_LOG_CATEGORY(LogCommonRotatorDirectional);

/////////////////////////////////////////////////////
// UCommonRotator
UCommonRotatorDirectional::UCommonRotatorDirectional(const FObjectInitializer& ObjectInitializer)
{
	SetIsFocusable(true);
}

bool UCommonRotatorDirectional::Initialize()
{
	if (Super::Initialize())
	{
		OnNavigation.BindUObject(this, &UCommonRotatorDirectional::HandleNavigation);

		return true;
	}

	return false;
}

FNavigationReply UCommonRotatorDirectional::NativeOnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply)
{
	switch (Direction)
	{
	case ECommonRotatorDirection::UpDown:
		switch (InNavigationEvent.GetNavigationType())
		{
			case EUINavigation::Up:
			case EUINavigation::Down:
					return FNavigationReply::Custom(OnNavigation);
			default:
					return InDefaultReply;
		}

	case ECommonRotatorDirection::LeftRight:
		switch (InNavigationEvent.GetNavigationType())
		{
			case EUINavigation::Left:
			case EUINavigation::Right:
					return FNavigationReply::Custom(OnNavigation);
			default:
					return InDefaultReply;
		}
	}

	return InDefaultReply;
}

TSharedPtr<SWidget> UCommonRotatorDirectional::HandleNavigation(EUINavigation UINavigation)
{
	if (UINavigation == EUINavigation::Up && Direction == ECommonRotatorDirection::UpDown)
	{
		ShiftTextUpInternal(true);
	}
	else if (UINavigation == EUINavigation::Down && Direction == ECommonRotatorDirection::UpDown)
	{
		ShiftTextDownInternal(true);
	}
	
	else if (UINavigation == EUINavigation::Left && Direction == ECommonRotatorDirection::LeftRight)
	{
		ShiftTextDownInternal(true);
	}
	else if (UINavigation == EUINavigation::Right && Direction == ECommonRotatorDirection::LeftRight)
	{
		ShiftTextUpInternal(true);
	}

	return nullptr;
}

void UCommonRotatorDirectional::PopulateTextLabels(TArray<FText> Labels)
{
	TextLabels = Labels;
	SelectedIndex = 0;

	BP_OnOptionsPopulated(TextLabels.Num());
}

FText UCommonRotatorDirectional::GetSelectedText() const
{
	return MyText->GetText();
}

void UCommonRotatorDirectional::SetRotatorDirection(ECommonRotatorDirection NewDirection)
{
	Direction = NewDirection;
	RotatorDirectionChanged(Direction);
}

void UCommonRotatorDirectional::SetSelectedIndex(const int32 InIndex)
{
	if (TextLabels.IsValidIndex(InIndex))
	{
		SelectedIndex = InIndex;
		MyText->SetText(TextLabels[SelectedIndex]);

		BP_OnOptionSelected(SelectedIndex);
	}
	else
	{
		UE_LOG(LogCommonRotatorDirectional, Warning, TEXT("Trying to set CommonRotator to an out of bounds index: %i"), InIndex);
	}
}

void UCommonRotatorDirectional::ShiftTextUp()
{
	ShiftTextUpInternal(false);
}

void UCommonRotatorDirectional::ShiftTextUpInternal(bool bFromNavigation)
{
	if (IsInteractionEnabled())
	{
		if (SelectedIndex >= TextLabels.Num() - 1)
		{
			SelectedIndex = 0;
		}
		else
		{
			SelectedIndex++;
		}

		if (TextLabels.IsValidIndex(SelectedIndex))
		{
			SetSelectedIndex(SelectedIndex);

			if (OnRotatedWithDirection.IsBound())
			{
				OnRotatedWithDirection.Broadcast(SelectedIndex, Direction == ECommonRotatorDirection::UpDown ? ERotatorDirections::Up : ERotatorDirections::Right);
			}

			OnRotatedEvent.Broadcast(SelectedIndex, bFromNavigation);
		}
	}
}

void UCommonRotatorDirectional::ShiftTextDown()
{
	ShiftTextDownInternal(false);
}

void UCommonRotatorDirectional::ShiftTextDownInternal(bool bFromNavigation)
{
	if (IsInteractionEnabled())
	{
		if (SelectedIndex <= 0)
		{
			SelectedIndex = TextLabels.Num() - 1;
		}
		else
		{
			SelectedIndex--;
		}

		if (TextLabels.IsValidIndex(SelectedIndex))
		{
			SetSelectedIndex(SelectedIndex);

			if (OnRotatedWithDirection.IsBound())
			{
				OnRotatedWithDirection.Broadcast(SelectedIndex, Direction == ECommonRotatorDirection::UpDown ? ERotatorDirections::Down : ERotatorDirections::Left);
			}

			OnRotatedEvent.Broadcast(SelectedIndex, bFromNavigation);
		}
	}
}

