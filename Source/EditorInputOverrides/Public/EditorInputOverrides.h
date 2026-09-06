#pragma once

#include "CoreMinimal.h"
#include "EditorInputOverrides/EditorInputOverridesSettings.h"

//Temporarily overrides editor input chords during PIE/SIE sessions.

class FEditorInputOverridesModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void OnBeginPIE(bool bIsSimulating);
	void OnEndPIE(bool bIsSimulating);
	
	FDelegateHandle BeginPIEHandle;
	FDelegateHandle EndPIEHandle;
	
	void ApplyChordOverridesForTiming(EEditorChordOverrideTiming Timing);
	void RestoreChordOverridesForTiming(EEditorChordOverrideTiming Timing);

	TArray<FEditorChordOverride> ActiveOverrides;
};
