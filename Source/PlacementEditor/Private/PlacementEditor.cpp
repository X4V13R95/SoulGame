#include "PlacementEditor.h"
#include "PlacementEditorSettings.h"

#include "IPlacementModeModule.h"
#include "ActorFactories/ActorFactoryBlueprint.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"

#define LOCTEXT_NAMESPACE "FPlacementEditorModule"

static FString GetSvgPath(const FFilePath& FilePath)
{
	return FPaths::ConvertRelativePathToFull(FilePath.FilePath);
}

static FName GetCategoryIconBrushName(const FName CategoryName)
{
	return FName(*FString::Printf(
		TEXT("PlacementEditor.Category.%s.Icon"),
		*CategoryName.ToString()
	));
}

static FName GetItemIconBrushName(const int32 Index)
{
	return FName(*FString::Printf(
		TEXT("PlacementEditor.Item.%d.Icon"),
		Index
	));
}

static FName GetItemThumbnailBrushName(const int32 Index)
{
	return FName(*FString::Printf(
		TEXT("PlacementEditor.Item.%d.Thumbnail"),
		Index
	));
}

void FPlacementEditorModule::DefineStyle()
{
	StyleSet = MakeShared<FSlateStyleSet>("PlacementEditorStyle");

	const UPlacementEditorSettings* Settings = GetDefault<UPlacementEditorSettings>();

	for (const FPlacementCategorySettings& Category : Settings->Categories)
	{
		const FString IconPath = GetSvgPath(Category.IconSvg);

		if (!IconPath.IsEmpty() && FPaths::FileExists(IconPath))
		{
			StyleSet->Set(
				GetCategoryIconBrushName(Category.CategoryName),
				new FSlateVectorImageBrush(IconPath, FVector2D(16.f, 16.f))
			);
		}
	}

	for (int32 Index = 0; Index < Settings->PlaceableItems.Num(); ++Index)
	{
		const FPlaceableItemInfo& Item = Settings->PlaceableItems[Index];

		const FString IconPath = GetSvgPath(Item.IconSvg);
		const FString ThumbnailPath = GetSvgPath(Item.ThumbnailSvg);

		if (!IconPath.IsEmpty() && FPaths::FileExists(IconPath))
		{
			StyleSet->Set(
				GetItemIconBrushName(Index),
				new FSlateVectorImageBrush(IconPath, FVector2D(16.f, 16.f))
			);
		}

		if (!ThumbnailPath.IsEmpty() && FPaths::FileExists(ThumbnailPath))
		{
			StyleSet->Set(
				GetItemThumbnailBrushName(Index),
				new FSlateVectorImageBrush(ThumbnailPath, FVector2D(64.f, 64.f))
			);
		}
	}

	FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
}

void FPlacementEditorModule::StartupModule()
{
	DefineStyle();

	IPlacementModeModule& PlacementModeModule = IPlacementModeModule::Get();
	const UPlacementEditorSettings* Settings = GetDefault<UPlacementEditorSettings>();

	for (const FPlacementCategorySettings& Category : Settings->Categories)
	{
		if (Category.CategoryName.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("Placement category skipped because CategoryName is None."));
			continue;
		}

		const FString UniqueHandle = FString::Printf(
			TEXT("PMM_%s"),
			*Category.CategoryName.ToString()
		);

		const FPlacementCategoryInfo CategoryInfo(
			Category.DisplayName,
			FSlateIcon(
				"PlacementEditorStyle",
				GetCategoryIconBrushName(Category.CategoryName)
			),
			Category.CategoryName,
			*UniqueHandle,
			Category.SortOrder
		);

		PlacementModeModule.RegisterPlacementCategory(CategoryInfo);
		
		RegisteredCategoryNames.AddUnique(Category.CategoryName);
	}

	for (int32 Index = 0; Index < Settings->PlaceableItems.Num(); ++Index)
	{
		const FPlaceableItemInfo& ItemInfo = Settings->PlaceableItems[Index];

		if (ItemInfo.CategoryName.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("Placeable item at index %d skipped because CategoryName is None."), Index);
			continue;
		}

		UClass* LoadedClass = ItemInfo.ActorClass.LoadSynchronous();

		if (!LoadedClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to load placeable item at index %d."), Index);
			continue;
		}

		PlacementModeModule.RegisterPlaceableItem(
			ItemInfo.CategoryName,
			MakeShared<FPlaceableItem>(
				UActorFactoryBlueprint::StaticClass(),
				FAssetData(LoadedClass),
				GetItemThumbnailBrushName(Index),
				GetItemIconBrushName(Index),
				TOptional<FLinearColor>(),
				TOptional<int32>(),
				ItemInfo.DisplayName
			)
		);
	}
	
	FPropertyEditorModule& PropertyModule =
	FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

	PropertyModule.RegisterCustomClassLayout(
		"PlacementEditorSettings",
		FOnGetDetailCustomizationInstance::CreateStatic(
			&FPlacementEditorSettingsCustomization::MakeInstance
		)
	);

	PropertyModule.NotifyCustomizationModuleChanged();
}

void FPlacementEditorModule::ShutdownModule()
{
	if (IPlacementModeModule::IsAvailable())
	{
		IPlacementModeModule& PlacementModeModule = IPlacementModeModule::Get();

		for (const FName& CategoryName : RegisteredCategoryNames)
		{
			if (!CategoryName.IsNone())
			{
				PlacementModeModule.UnregisterPlacementCategory(CategoryName);
			}
		}

		RegisteredCategoryNames.Empty();
	}

	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		StyleSet.Reset();
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FPlacementEditorModule, PlacementEditor)