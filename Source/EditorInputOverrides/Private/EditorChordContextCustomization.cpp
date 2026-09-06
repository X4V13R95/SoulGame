#include "EditorChordContextCustomization.h"

#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "PropertyHandle.h"

#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandInfo.h"

#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<IPropertyTypeCustomization> FEditorChordContextCustomization::MakeInstance()
{
	return MakeShared<FEditorChordContextCustomization>();
}

void FEditorChordContextCustomization::CustomizeHeader(
	TSharedRef<IPropertyHandle> StructPropertyHandle,
	FDetailWidgetRow& HeaderRow,
	IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	HeaderRow
	.NameContent()
	[
		StructPropertyHandle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.MinDesiredWidth(500.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Select editor command binding")))
	];
}

void FEditorChordContextCustomization::CustomizeChildren(
	TSharedRef<IPropertyHandle> StructPropertyHandle,
	IDetailChildrenBuilder& ChildBuilder,
	IPropertyTypeCustomizationUtils& CustomizationUtils)
{
	ChordContextNameHandle = StructPropertyHandle->GetChildHandle(TEXT("ChordContextName"));
	ChordCommandNameHandle = StructPropertyHandle->GetChildHandle(TEXT("ChordCommandName"));

	RefreshContexts();
	RefreshCommands();

	ChildBuilder.AddCustomRow(FText::FromString(TEXT("Chord Context")))
	.NameContent()
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Chord Context")))
	]
	.ValueContent()
	.MinDesiredWidth(300.f)
	[
		SAssignNew(ContextComboBox, SComboBox<TSharedPtr<FName>>)
		.OptionsSource(&AvailableContexts)
		.OnGenerateWidget(this, &FEditorChordContextCustomization::MakeContextComboWidget)
		.OnSelectionChanged(this, &FEditorChordContextCustomization::OnContextSelected)
		[
			SNew(STextBlock)
			.Text(this, &FEditorChordContextCustomization::GetSelectedContextText)
		]
	];

	ChildBuilder.AddCustomRow(FText::FromString(TEXT("Chord Command")))
	.NameContent()
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Chord Command")))
	]
	.ValueContent()
	.MinDesiredWidth(300.f)
	[
		SAssignNew(CommandComboBox, SComboBox<TSharedPtr<FName>>)
		.OptionsSource(&AvailableCommands)
		.OnGenerateWidget(this, &FEditorChordContextCustomization::MakeCommandComboWidget)
		.OnSelectionChanged(this, &FEditorChordContextCustomization::OnCommandSelected)
		[
			SNew(STextBlock)
			.Text(this, &FEditorChordContextCustomization::GetSelectedCommandText)
		]
	];
}

void FEditorChordContextCustomization::RefreshContexts()
{
	AvailableContexts.Reset();

	TArray<TSharedPtr<FBindingContext>> Contexts;
	FInputBindingManager::Get().GetKnownInputContexts(Contexts);

	for (const TSharedPtr<FBindingContext>& Context : Contexts)
	{
		if (!Context.IsValid())
		{
			continue;
		}

		AvailableContexts.Add(MakeShared<FName>(Context->GetContextName()));
	}

	AvailableContexts.Sort([](const TSharedPtr<FName>& A, const TSharedPtr<FName>& B)
	{
		if (!A.IsValid() || !B.IsValid())
		{
			return false;
		}

		return A->LexicalLess(*B);
	});
}

void FEditorChordContextCustomization::RefreshCommands()
{
	AvailableCommands.Reset();

	const FName CurrentContextName = GetCurrentContextName();

	if (CurrentContextName.IsNone())
	{
		return;
	}

	TArray<TSharedPtr<FUICommandInfo>> Commands;
	FInputBindingManager::Get().GetCommandInfosFromContext(CurrentContextName, Commands);

	for (const TSharedPtr<FUICommandInfo>& Command : Commands)
	{
		if (!Command.IsValid())
		{
			continue;
		}

		AvailableCommands.Add(MakeShared<FName>(Command->GetCommandName()));
	}

	AvailableCommands.Sort([](const TSharedPtr<FName>& A, const TSharedPtr<FName>& B)
	{
		if (!A.IsValid() || !B.IsValid())
		{
			return false;
		}

		return A->LexicalLess(*B);
	});
}

FName FEditorChordContextCustomization::GetCurrentContextName() const
{
	if (!ChordContextNameHandle.IsValid())
	{
		return NAME_None;
	}

	FName CurrentValue;
	ChordContextNameHandle->GetValue(CurrentValue);
	return CurrentValue;
}

FName FEditorChordContextCustomization::GetCurrentCommandName() const
{
	if (!ChordCommandNameHandle.IsValid())
	{
		return NAME_None;
	}

	FName CurrentValue;
	ChordCommandNameHandle->GetValue(CurrentValue);
	return CurrentValue;
}

TSharedRef<SWidget> FEditorChordContextCustomization::MakeContextComboWidget(TSharedPtr<FName> Item) const
{
	return SNew(STextBlock)
		.Text(Item.IsValid() ? FText::FromName(*Item) : FText::FromString(TEXT("None")));
}

TSharedRef<SWidget> FEditorChordContextCustomization::MakeCommandComboWidget(TSharedPtr<FName> Item) const
{
	return SNew(STextBlock)
		.Text(Item.IsValid() ? FText::FromName(*Item) : FText::FromString(TEXT("None")));
}

FText FEditorChordContextCustomization::GetSelectedContextText() const
{
	const FName CurrentContextName = GetCurrentContextName();

	if (CurrentContextName.IsNone())
	{
		return FText::FromString(TEXT("Select Context"));
	}

	return FText::FromName(CurrentContextName);
}

FText FEditorChordContextCustomization::GetSelectedCommandText() const
{
	const FName CurrentCommandName = GetCurrentCommandName();

	if (CurrentCommandName.IsNone())
	{
		return FText::FromString(TEXT("Select Command"));
	}

	return FText::FromName(CurrentCommandName);
}

void FEditorChordContextCustomization::OnContextSelected(TSharedPtr<FName> SelectedItem, ESelectInfo::Type SelectInfo)
{
	if (!SelectedItem.IsValid() || !ChordContextNameHandle.IsValid())
	{
		return;
	}

	ChordContextNameHandle->SetValue(*SelectedItem);

	if (ChordCommandNameHandle.IsValid())
	{
		ChordCommandNameHandle->SetValue(NAME_None);
	}

	RefreshCommands();

	if (CommandComboBox.IsValid())
	{
		CommandComboBox->RefreshOptions();
	}
}

void FEditorChordContextCustomization::OnCommandSelected(TSharedPtr<FName> SelectedItem, ESelectInfo::Type SelectInfo)
{
	if (!SelectedItem.IsValid() || !ChordCommandNameHandle.IsValid())
	{
		return;
	}

	ChordCommandNameHandle->SetValue(*SelectedItem);
}