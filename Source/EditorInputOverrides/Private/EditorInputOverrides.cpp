#include "EditorInputOverrides.h"

#include "EditorChordContextCustomization.h"

#include "Framework/Commands/InputBindingManager.h"
#include "Framework/Commands/UICommandInfo.h"
#include "Framework/Commands/InputChord.h"

#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"

IMPLEMENT_MODULE(FEditorInputOverridesModule, EditorInputOverrides);

void FEditorInputOverridesModule::StartupModule()
{
	BeginPIEHandle = FEditorDelegates::BeginPIE.AddRaw(this, &FEditorInputOverridesModule::OnBeginPIE);
	EndPIEHandle = FEditorDelegates::EndPIE.AddRaw(this, &FEditorInputOverridesModule::OnEndPIE);
	
	FPropertyEditorModule& PropertyEditorModule =
		FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));

	PropertyEditorModule.RegisterCustomPropertyTypeLayout(
		TEXT("EditorChordContext"),
		FOnGetPropertyTypeCustomizationInstance::CreateStatic(
			&FEditorChordContextCustomization::MakeInstance
		)
	);

	PropertyEditorModule.NotifyCustomizationModuleChanged();
}

void FEditorInputOverridesModule::OnBeginPIE(bool bIsSimulating)
{
	ApplyChordOverridesForTiming(
		bIsSimulating
			? EEditorChordOverrideTiming::OnSIEStarted
			: EEditorChordOverrideTiming::OnPIEStarted
	);

	ApplyChordOverridesForTiming(EEditorChordOverrideTiming::OnAnySessionStarted);
}

void FEditorInputOverridesModule::OnEndPIE(bool bIsSimulating)
{
	RestoreChordOverridesForTiming(
		bIsSimulating
			? EEditorChordOverrideTiming::OnSIEStarted
			: EEditorChordOverrideTiming::OnPIEStarted
	);

	RestoreChordOverridesForTiming(EEditorChordOverrideTiming::OnAnySessionStarted);

	ApplyChordOverridesForTiming(
		bIsSimulating
			? EEditorChordOverrideTiming::OnSIEEnded
			: EEditorChordOverrideTiming::OnPIEEnded
	);

	ApplyChordOverridesForTiming(EEditorChordOverrideTiming::OnAnySessionEnded);
}

void FEditorInputOverridesModule::ApplyChordOverridesForTiming(EEditorChordOverrideTiming Timing)
{
	const UEditorInputOverridesSettings* Settings = GetDefault<UEditorInputOverridesSettings>();
	if (!Settings)
	{
		return;
	}

	for (const FEditorChordOverride& Config : Settings->ChordKeysOverrides)
	{
		if (Config.ChordOverrideTiming != Timing)
		{
			continue;
		}

		FEditorChordOverride RuntimeOverride = Config;

		if (RuntimeOverride.Apply())
		{
			ActiveOverrides.Add(RuntimeOverride);
		}
	}
}

void FEditorInputOverridesModule::RestoreChordOverridesForTiming(EEditorChordOverrideTiming Timing)
{
	for (int32 Index = ActiveOverrides.Num() - 1; Index >= 0; --Index)
	{
		if (ActiveOverrides[Index].ChordOverrideTiming != Timing)
		{
			continue;
		}

		ActiveOverrides[Index].Restore();
		ActiveOverrides.RemoveAt(Index);
	}
}

void FEditorInputOverridesModule::ShutdownModule()
{
	if (BeginPIEHandle.IsValid())
	{
		FEditorDelegates::BeginPIE.Remove(BeginPIEHandle);
		BeginPIEHandle.Reset();
	}

	if (EndPIEHandle.IsValid())
	{
		FEditorDelegates::EndPIE.Remove(EndPIEHandle);
		EndPIEHandle.Reset();
	}
	
	if (FModuleManager::Get().IsModuleLoaded(TEXT("PropertyEditor")))
	{
		FPropertyEditorModule& PropertyEditorModule =
			FModuleManager::GetModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));

		PropertyEditorModule.UnregisterCustomPropertyTypeLayout(TEXT("EditorChordContext"));
	}
}
