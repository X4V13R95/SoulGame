#include "AbilitySystem/Tasks/AbilityTask_WaitGroundStateChanged.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

UAbilityTask_WaitGroundStateChanged* UAbilityTask_WaitGroundStateChanged::WaitGroundStateChanged(
	UGameplayAbility* OwningAbility)
{
	return NewAbilityTask<UAbilityTask_WaitGroundStateChanged>(OwningAbility);
}

void UAbilityTask_WaitGroundStateChanged::Activate()
{
	Super::Activate();

	if (!Ability)
	{
		EndTask();
		return;
	}

	Character = Cast<ACharacter>(GetAvatarActor());
	if (!Character)
	{
		EndTask();
		return;
	}

	Character->LandedDelegate.AddDynamic(this, &UAbilityTask_WaitGroundStateChanged::HandleLanded);
	Character->MovementModeChangedDelegate.AddDynamic(this, &UAbilityTask_WaitGroundStateChanged::HandleMovementModeChanged);
}

void UAbilityTask_WaitGroundStateChanged::HandleLanded(const FHitResult& Hit)
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnLanded.Broadcast(Hit);
	}
}

void UAbilityTask_WaitGroundStateChanged::HandleMovementModeChanged(
	ACharacter* ChangedCharacter,
	EMovementMode PrevMovementMode,
	uint8 PreviousCustomMode)
{
	if (!ChangedCharacter)
	{
		return;
	}

	const UCharacterMovementComponent* MoveComp = ChangedCharacter->GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (MoveComp->MovementMode == MOVE_Falling)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnLeftGround.Broadcast();
		}
	}
	else if (MoveComp->MovementMode == MOVE_Flying)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnTraverse.Broadcast();
		}
	}
}

void UAbilityTask_WaitGroundStateChanged::OnDestroy(bool bInOwnerFinished)
{
	if (Character)
	{
		Character->LandedDelegate.RemoveDynamic(this, &UAbilityTask_WaitGroundStateChanged::HandleLanded);
		Character->MovementModeChangedDelegate.RemoveDynamic(this, &UAbilityTask_WaitGroundStateChanged::HandleMovementModeChanged);
	}

	Super::OnDestroy(bInOwnerFinished);
}