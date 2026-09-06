// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "CommonWidgets/CommonSpinner.h"

#include "CommonTextBlock.h"
#include "Misc/DefaultValueHelper.h"

bool UCommonSpinner::Initialize()
{
	const bool bInit = Super::Initialize();
	OnRotatedEvent.AddUObject(this, &ThisClass::Rotated);
	
	return bInit;
}

void UCommonSpinner::SetMinSpinnerValue(const int32 NewMinSpinnerValue)
{
	MinSpinnerValue = NewMinSpinnerValue;
	PopulateSpinner();
}

void UCommonSpinner::SetMaxSpinnerValue(const int32 NewMaxSpinnerValue)
{
	MaxSpinnerValue = NewMaxSpinnerValue;
	PopulateSpinner();
}

int32 UCommonSpinner::GetSelectedValue() const
{
	int32 Value;
	FDefaultValueHelper::ParseInt(MyText->GetText().ToString(), Value);
	
	return Value;
}

void UCommonSpinner::PopulateSpinner()
{
	TArray<FText> Labels;
	for (int i = MinSpinnerValue; i <= MaxSpinnerValue; i++)
	{
		Labels.Add(FText::AsNumber(i));
	}
	
	PopulateTextLabels(Labels);
}

void UCommonSpinner::SetSelectedValue(const int32 InValue)
{
	const int32 ClampedValue = FMath::Clamp(InValue, MinSpinnerValue, MaxSpinnerValue);
	const int32 Index = ClampedValue - MinSpinnerValue;

	SetSelectedIndex(Index);
}

void UCommonSpinner::Rotated(int32 Value, bool bUserInitiated)
{
	OnSpinnerChanged.Broadcast(Value + MinSpinnerValue);
}
