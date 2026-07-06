// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "EditorInputOverridesSettings.h"

bool FEditorChordOverride::Apply()
{
	if (bOverrideApplied)
	{
		return false;
	}

	const TSharedPtr<FUICommandInfo> Cmd =
		FInputBindingManager::Get().FindCommandInContext(
			ChordContext.ChordContextName,
			ChordContext.ChordCommandName
		);

	if (!Cmd.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Command not found. Context=%s Command=%s"),
			*ChordContext.ChordContextName.ToString(),
			*ChordContext.ChordCommandName.ToString());

		return false;
	}

	CommandInfo = Cmd;

	const TSharedRef<const FInputChord> ActiveChordRef =
		Cmd->GetActiveChord(EMultipleKeyBindingIndex::Primary);

	OriginalChord = *ActiveChordRef;
	bHasOriginalChord = true;

	Cmd->SetActiveChord(GetOverrideChord(), EMultipleKeyBindingIndex::Primary);

	FInputBindingManager::Get().NotifyActiveChordChanged(
		*Cmd,
		EMultipleKeyBindingIndex::Primary
	);

	bOverrideApplied = true;
	return true;
}

void FEditorChordOverride::Restore()
{
	const TSharedPtr<FUICommandInfo> Cmd = CommandInfo.Pin();

	if (!bOverrideApplied || !bHasOriginalChord || !Cmd.IsValid())
	{
		return;
	}

	Cmd->SetActiveChord(OriginalChord, EMultipleKeyBindingIndex::Primary);

	FInputBindingManager::Get().NotifyActiveChordChanged(
		*Cmd,
		EMultipleKeyBindingIndex::Primary
	);

	bOverrideApplied = false;
	bHasOriginalChord = false;
	CommandInfo.Reset();
}
