// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "PlacementEditorSettings.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

#define LOCTEXT_NAMESPACE "PlacementEditorSettingsCustomization"

TSharedRef<IDetailCustomization> FPlacementEditorSettingsCustomization::MakeInstance()
{
	return MakeShared<FPlacementEditorSettingsCustomization>();
}

void FPlacementEditorSettingsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	IDetailCategoryBuilder& PlacementCategory =
		DetailBuilder.EditCategory("Placement");

	PlacementCategory.AddCustomRow(FText::GetEmpty())
	.WholeRowContent()
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(10.f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(0.f, 0.f, 8.f, 0.f)
			.VAlign(VAlign_Center)
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("Icons.WarningWithColor"))
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(LOCTEXT(
					"RestartWarning",
					"Restart the editor to fully apply Placement Editor changes."
				))
				.AutoWrapText(true)
			]
		]
	];
}

void UPlacementEditorSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	if (PropertyName == GET_MEMBER_NAME_CHECKED(UPlacementEditorSettings, Categories) ||
		PropertyName == GET_MEMBER_NAME_CHECKED(UPlacementEditorSettings, PlaceableItems))
	{
		FNotificationInfo Info(
			NSLOCTEXT(
				"PlacementEditorSettings",
				"RestartEditorRequired",
				"Restart the editor to apply Placement Editor changes."
			)
		);

		Info.ExpireDuration = 5.0f;
		Info.bUseSuccessFailIcons = true;

		FSlateNotificationManager::Get().AddNotification(Info);
	}
}

#undef LOCTEXT_NAMESPACE
