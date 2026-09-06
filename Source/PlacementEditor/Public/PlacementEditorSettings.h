#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"
#include "Engine/DeveloperSettings.h"
#include "PlacementEditorSettings.generated.h"

USTRUCT(BlueprintType)
struct FPlacementCategorySettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, Category="Category")
	FName CategoryName;

	UPROPERTY(EditAnywhere, Config, Category="Category")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Config, Category="Category", meta=(FilePathFilter="SVG files (*.svg)|*.svg"))
	FFilePath IconSvg;

	UPROPERTY(EditAnywhere, Config, Category="Category")
	int32 SortOrder = 25;
};

USTRUCT(BlueprintType)
struct FPlaceableItemInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, Category="Placeable")
	TSoftClassPtr<AActor> ActorClass;

	UPROPERTY(EditAnywhere, Config, Category="Placeable")
	FText DisplayName;

	UPROPERTY(EditAnywhere, Config, Category="Placeable", meta=(GetOptions="GetCategoryOptions"))
	FName CategoryName;

	UPROPERTY(EditAnywhere, Config, Category="Icon", meta=(FilePathFilter="SVG files (*.svg)|*.svg"))
	FFilePath ThumbnailSvg;

	UPROPERTY(EditAnywhere, Config, Category="Icon", meta=(FilePathFilter="SVG files (*.svg)|*.svg"))
	FFilePath IconSvg;
};

class FPlacementEditorSettingsCustomization : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};

UCLASS(Config=Editor, DefaultConfig, meta=(DisplayName="Placement Editor"))
class PLACEMENTEDITOR_API UPlacementEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, Category="Placement")
	TArray<FPlacementCategorySettings> Categories;

	UPROPERTY(EditAnywhere, Config, Category="Placement")
	TArray<FPlaceableItemInfo> PlaceableItems;
	
	UFUNCTION()
	TArray<FName> GetCategoryOptions() const
	{
		TArray<FName> Options;

		for (const FPlacementCategorySettings& Category : Categories)
		{
			if (!Category.CategoryName.IsNone())
			{
				Options.Add(Category.CategoryName);
			}
		}

		return Options;
	}
	
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
};