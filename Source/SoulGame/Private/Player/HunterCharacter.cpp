/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#include "Player/HunterCharacter.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/SoulGameAbilitySystem.h"
#include "AbilitySystem/SoulGameAttributeSet.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/HunterPlayerState.h"
#include "SoulCore/Trap.h"

AHunterCharacter::AHunterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystemComponent = CreateDefaultSubobject<USoulGameAbilitySystem>(TEXT("Soul Game ASC"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<USoulGameAttributeSet>(TEXT("Attributes"));
}

UAbilitySystemComponent* AHunterCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AHunterCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	const UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (!IsValid(MovementComponent))
	{
		return;
	}

	const EMovementMode NewMovementMode = MovementComponent->MovementMode;
	if (NewMovementMode == MOVE_Falling)
	{
		if (UWorld* World = GetWorld())
		{
			FTimerManager& TimerManager = World->GetTimerManager();
			if (TimerManager.IsTimerActive(LandedTimerHandle) && GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1,
					4.f,
					FColor::Yellow,
					FString::Printf(
						TEXT("Hunter secure position save canceled for '%s': falling again with %.2fs remaining."),
						*GetNameSafe(this),
						TimerManager.GetTimerRemaining(LandedTimerHandle)
					)
				);
			}

			World->GetTimerManager().ClearTimer(LandedTimerHandle);
			AirStartTime = World->GetTimeSeconds();
		}
	}
	else
	{
		AirStartTime = -1.f;

		if (PrevMovementMode == MOVE_Falling && NewMovementMode == MOVE_Flying)
		{
			HandleGameplayLanded();
		}
	}

}

void AHunterCharacter::SaveLastSecurePosition() const
{
	if (!HasAuthority())
	{
		return;
	}

	if (IsOverlappingTrap())
	{
		return;
	}
	
	AHunterPlayerState* HunterPlayerState = GetPlayerState<AHunterPlayerState>();
	if (!IsValid(HunterPlayerState))
	{
		return;
	}

	HunterPlayerState->SetLastValidTransformForRespawn(GetActorTransform());
	if (GEngine)
	{
		const FVector SavedLocation = GetActorLocation();
		GEngine->AddOnScreenDebugMessage(
			-1,
			4.f,
			FColor::Orange,
			FString::Printf(
				TEXT("Hunter secure position saved for '%s' at X=%.0f Y=%.0f Z=%.0f."),
				*GetNameSafe(this),
				SavedLocation.X,
				SavedLocation.Y,
				SavedLocation.Z
			)
		);
	}
}

bool AHunterCharacter::IsOverlappingTrap() const
{
	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);
	
	for (const AActor* OverlappingActor : OverlappingActors)
	{
		if (IsValid(OverlappingActor) && OverlappingActor->GetClass()->ImplementsInterface(UTrap::StaticClass()))
		{
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(
					-1,
					4.f,
					FColor::Red,
					FString::Printf(
						TEXT("Hunter secure position NOT saved: '%s' is overlapping trap '%s'."),
						*GetNameSafe(this),
						*GetNameSafe(OverlappingActor)
					)
				);
			}
			return true;
		}
	}

	return false;
}

void AHunterCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			-1,
			4.f,
			FColor::Green,
			FString::Printf(
				TEXT("Hunter landed: scheduling secure position save in %.2fs."),
				SecurePositionSaveDelay
			)
		);
	}
	HandleGameplayLanded();
}

void AHunterCharacter::HandleGameplayLanded()
{
	if (!HasAuthority())
	{
		return;
	}
	
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	World->GetTimerManager().ClearTimer(LandedTimerHandle);

	FTimerDelegate TimerDelegate;
	TimerDelegate.BindWeakLambda(this, [this]()
	{
		SaveLastSecurePosition();
	});

	World->GetTimerManager().SetTimer(
		LandedTimerHandle,
		TimerDelegate,
		SecurePositionSaveDelay,
		false
	);
}

void AHunterCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	ControllerChanged();
}

void AHunterCharacter::FellOutOfWorld(const class UDamageType& dmgType)
{
	if (bRepositionAvatarWhenFallsOutOfWorld)
	{
		if (const AHunterPlayerState* HunterPS = GetPlayerState<AHunterPlayerState>())
		{
			if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
			{
				MovementComponent->StopMovementImmediately();
			}

			SetActorTransform(
				HunterPS->GetLastValidTransformForRespawn(),
				false,
				nullptr,
				ETeleportType::TeleportPhysics
			);
			return;
		}
	}
	
	if (bDiedByKillZ)
	{
		return;
	}
	bDiedByKillZ = true;
	
	if (DestroyDelay <= 0.f)
	{
		if (AHunterPlayerState* HunterPlayerState = GetPlayerState<AHunterPlayerState>())
		{
			HunterPlayerState->PlayerDead();
		}
		Super::FellOutOfWorld(dmgType);
	}
	else
	{
		UWorld* World = GetWorld();
		if (!IsValid(World))
		{
			Super::FellOutOfWorld(dmgType);
			return;
		}

		FTimerDelegate TimerDelegate;
		TimerDelegate.BindWeakLambda(this, [this]()
		{
			if (AHunterPlayerState* HunterPlayerState = GetPlayerState<AHunterPlayerState>())
			{
				HunterPlayerState->PlayerDead();
			}

			Destroy();
		});

		World->GetTimerManager().SetTimer(
			DestroyDelayTimerHandle,
			TimerDelegate,
			DestroyDelay,
			false
		);
	}
	
	BroadcastFellOutOfWorld();
}

void AHunterCharacter::OnPlayerStateChanged(APlayerState* NewPlayerState, APlayerState* OldPlayerState)
{
	Super::OnPlayerStateChanged(NewPlayerState, OldPlayerState);
	OnReceivedNewPlayerState(Cast<AHunterPlayerState>(NewPlayerState));
}

void AHunterCharacter::BeginPlay()
{
	Super::BeginPlay();

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	
}

void AHunterCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	SaveLastSecurePosition();
}

void AHunterCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LandedTimerHandle);
		World->GetTimerManager().ClearTimer(DestroyDelayTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

/*
 * Override the default APawn::GetViewRotation() implementation.
 * For locally controlled pawns, use the controller's ControlRotation.
 * For remote pawns, return BaseAimRotation, which is replicated and provides
 * a consistent view direction across the network.
 *
 * This is especially important when spectating other players. The default
 * implementation relies on spectator-specific logic that can fail to provide
 * the correct view rotation on dedicated servers, whereas BaseAimRotation
 * remains consistent for spectating.
 *
 * This override is also required because the SpringArmComponent uses
 * APawn::GetViewRotation() when bUsePawnControlRotation is enabled to compute
 * its target rotation. Returning BaseAimRotation for remote pawns ensures the
 * Spring Arm receives the correct replicated view rotation.
 *
 * For this reason, the Gameplay Camera component was removed from the CBP_SandboxCharacter in
 * favor of the default camera system. This implementation has only been
 * validated with the default camera setup and has not been tested with the
 * Gameplay Camera component.
 */
FRotator AHunterCharacter::GetViewRotation() const
{
	if (IsLocallyControlled() && IsValid(GetController()))
	{
		return GetController()->GetControlRotation();
	}
	
	const FRotator BaseAimRotation = GetBaseAimRotation();
	const UWorld* World = GetWorld();
	const double CurrentTime = IsValid(World) ? World->GetTimeSeconds() : 0.0;

	if (!bHasSmoothedBaseAimRotation || BaseAimRotationInterpolationSpeed <= 0.f)
	{
		SmoothedBaseAimRotation = BaseAimRotation;
		bHasSmoothedBaseAimRotation = true;
		LastBaseAimRotationInterpolationTime = CurrentTime;
		return SmoothedBaseAimRotation;
	}

	const float DeltaSeconds = LastBaseAimRotationInterpolationTime >= 0.0
		? static_cast<float>(FMath::Max(0.0, CurrentTime - LastBaseAimRotationInterpolationTime))
		: 0.f;

	LastBaseAimRotationInterpolationTime = CurrentTime;

	if (DeltaSeconds > 0.f)
	{
		SmoothedBaseAimRotation = FMath::RInterpTo(
			SmoothedBaseAimRotation,
			BaseAimRotation,
			DeltaSeconds,
			BaseAimRotationInterpolationSpeed
		);
	}

	return SmoothedBaseAimRotation;
}

float AHunterCharacter::GetTimeInAir() const
{
	const UWorld* World = GetWorld();
	if (AirStartTime < 0.f || !IsValid(World))
	{
		return 0.f;
	}

	return World->GetTimeSeconds() - AirStartTime;
}

void AHunterCharacter::BroadcastFellOutOfWorld_Implementation()
{
	PlayerFellToDeath();
}

