#include "BlueprintTasks/OnAssignedMannyColorReceivedAsyncAction.h"

#include "Player/HunterPlayerState.h"

UOnAssignedMannyColorReceivedAsyncAction* UOnAssignedMannyColorReceivedAsyncAction::OnAssignedMannyColorReceived(
	AHunterPlayerState* InHunterPlayerState)
{
	UOnAssignedMannyColorReceivedAsyncAction* Action = NewObject<UOnAssignedMannyColorReceivedAsyncAction>();
	Action->HunterPlayerState = InHunterPlayerState;
	return Action;
}

void UOnAssignedMannyColorReceivedAsyncAction::Activate()
{
	if (!IsValid(HunterPlayerState))
	{
		SetReadyToDestroy();
		return;
	}

	RegisterWithGameInstance(HunterPlayerState);

	if (HunterPlayerState->GetAssignedMannyColorReplicated())
	{
		Complete(HunterPlayerState->GetAssignedMannyColor());
		return;
	}

	AssignedMannyColorReplicatedHandle = HunterPlayerState->OnAssignedMannyColorReplicated().AddUObject(
		this,
		&UOnAssignedMannyColorReceivedAsyncAction::HandleAssignedMannyColorReplicated
	);
}

void UOnAssignedMannyColorReceivedAsyncAction::BeginDestroy()
{
	UnbindFromPlayerState();
	Super::BeginDestroy();
}

void UOnAssignedMannyColorReceivedAsyncAction::HandleAssignedMannyColorReplicated(const FLinearColor& AssignedMannyColor)
{
	Complete(AssignedMannyColor);
}

void UOnAssignedMannyColorReceivedAsyncAction::Complete(const FLinearColor& AssignedMannyColor)
{
	UnbindFromPlayerState();
	OnReceived.Broadcast(AssignedMannyColor);
	SetReadyToDestroy();
}

void UOnAssignedMannyColorReceivedAsyncAction::UnbindFromPlayerState()
{
	if (AssignedMannyColorReplicatedHandle.IsValid() && IsValid(HunterPlayerState))
	{
		HunterPlayerState->OnAssignedMannyColorReplicated().Remove(AssignedMannyColorReplicatedHandle);
	}

	AssignedMannyColorReplicatedHandle.Reset();
}
