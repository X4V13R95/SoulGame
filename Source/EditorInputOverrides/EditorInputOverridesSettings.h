// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EditorInputOverridesSettings.generated.h"

USTRUCT(BlueprintType)
struct FEditorChordContext
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, config)
	FName ChordContextName;
	
	UPROPERTY(EditAnywhere, config)
	FName ChordCommandName;
};

USTRUCT(BlueprintType)
struct FChordKeyOverrides
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, config)
	FKey NewInputKey;
	
	UPROPERTY(EditAnywhere, config)
	bool bShift{};
	
	UPROPERTY(EditAnywhere, config)
	bool bCtrl{};
	
	UPROPERTY(EditAnywhere, config)
	bool bAlt{};
	
	UPROPERTY(EditAnywhere, config)
	bool bCmd{};
};

UENUM(BlueprintType)
enum class EEditorChordOverrideTiming : uint8
{
	OnPIEStarted		UMETA(DisplayName = "On PIE Start"),
	OnPIEEnded			UMETA(DisplayName = "On PIE End"),

	OnSIEStarted		UMETA(DisplayName = "On SIE Start"),
	OnSIEEnded			UMETA(DisplayName = "On SIE End"),

	OnAnySessionStarted UMETA(DisplayName = "On PIE/SIE Start"),
	OnAnySessionEnded	UMETA(DisplayName = "On PIE/SIE End"),
};

USTRUCT(BlueprintType)
struct FEditorChordOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, config)
	FEditorChordContext ChordContext;
	
	UPROPERTY(EditAnywhere, config)
	FChordKeyOverrides OverrideDefinition;
	
	UPROPERTY(EditAnywhere, config)
	EEditorChordOverrideTiming ChordOverrideTiming{};
	
	bool Apply();
	void Restore();

private:
	TWeakPtr<FUICommandInfo> CommandInfo;

	FInputChord OriginalChord;
	bool bHasOriginalChord = false;
	bool bOverrideApplied = false;

	FInputChord GetOverrideChord() const
	{
		return FInputChord(
			OverrideDefinition.NewInputKey,
			OverrideDefinition.bShift,
			OverrideDefinition.bCtrl,
			OverrideDefinition.bAlt,
			OverrideDefinition.bCmd
		);
	}
};

/**
 * 
 */
UCLASS(config=Editor, defaultconfig, meta=(DisplayName="Editor Input Chord Overrides"))
class EDITORINPUTOVERRIDES_API UEditorInputOverridesSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, config)
	TArray<FEditorChordOverride> ChordKeysOverrides;
};
