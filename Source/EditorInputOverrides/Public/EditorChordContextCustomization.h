#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class FBindingContext;
class FUICommandInfo;

class FEditorChordContextCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance();

	virtual void CustomizeHeader(
		TSharedRef<IPropertyHandle> StructPropertyHandle,
		FDetailWidgetRow& HeaderRow,
		IPropertyTypeCustomizationUtils& CustomizationUtils
	) override;

	virtual void CustomizeChildren(
		TSharedRef<IPropertyHandle> StructPropertyHandle,
		IDetailChildrenBuilder& ChildBuilder,
		IPropertyTypeCustomizationUtils& CustomizationUtils
	) override;

private:
	void RefreshContexts();
	void RefreshCommands();

	FName GetCurrentContextName() const;
	FName GetCurrentCommandName() const;

	TSharedRef<SWidget> MakeContextComboWidget(TSharedPtr<FName> Item) const;
	TSharedRef<SWidget> MakeCommandComboWidget(TSharedPtr<FName> Item) const;

	FText GetSelectedContextText() const;
	FText GetSelectedCommandText() const;

	void OnContextSelected(TSharedPtr<FName> SelectedItem, ESelectInfo::Type SelectInfo);
	void OnCommandSelected(TSharedPtr<FName> SelectedItem, ESelectInfo::Type SelectInfo);

private:
	TSharedPtr<IPropertyHandle> ChordContextNameHandle;
	TSharedPtr<IPropertyHandle> ChordCommandNameHandle;

	TArray<TSharedPtr<FName>> AvailableContexts;
	TArray<TSharedPtr<FName>> AvailableCommands;

	TSharedPtr<SComboBox<TSharedPtr<FName>>> ContextComboBox;
	TSharedPtr<SComboBox<TSharedPtr<FName>>> CommandComboBox;
};