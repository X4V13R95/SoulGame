/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */


#include "SoulCore/SoulActor.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "SoulCosmeticData.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "SoulGameBlueprintFunctionLibrary.h"
#include "SoulGameNativeTags.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Player/HunterPlayerState.h"

DEFINE_LOG_CATEGORY(LogSoulActor);

ASoulActor::ASoulActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere Radius"));
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Overlap);
	
	SetRootComponent(SphereComponent);
	
	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("Soul Cosmetic Data"));
	NiagaraComponent->SetupAttachment(RootComponent);
	
	SoulState = ESoulState::Pure;
	ApplyNiagaraCosmetics();
}

void ASoulActor::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASoulActor, SoulState);
	DOREPLIFETIME(ASoulActor, PickupPolicy);
}

void ASoulActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// If this is NOT a dedicated server build, and we are running as a listen server hide souls that cannot be perceived.
#if !UE_SERVER
	if (!HasAuthority())
	{
		return;
	}
	
	if (!IsValid(GetGameInstance()))
	{
		return;
	}

	const AController* LocalPlayerController = GetGameInstance()->GetFirstLocalPlayerController();
	if (!IsValid(LocalPlayerController))
	{
		return;
	}
	
	if (!USoulGameBlueprintFunctionLibrary::CanPerceiveSoul(this, LocalPlayerController->GetPawn()))
	{
		NiagaraComponent->SetVisibility(false);
		return;
	}
	
	NiagaraComponent->SetVisibility(true);
#endif
}

void ASoulActor::GetSoulState(ESoulState& CurrentSoulState) const
{
	CurrentSoulState = SoulState;
}

void ASoulActor::SetSoulState(const ESoulState NewSoulState)
{
	if (!HasAuthority())
	{
		return;
	}

	SoulState = NewSoulState;
	ApplyNiagaraCosmetics();
}

void ASoulActor::ActivateCapturedFX_Implementation() const
{
	if (!IsValid(GetWorld()))
	{
		return;
	}

	FTimerHandle Tmp;
	GetWorld()->GetTimerManager().SetTimer(
		Tmp,
		[NC = NiagaraComponent, PN = PointAttractionForceParamName, PC = PointAttractionForceWhenCaptured]()
		{
			if (IsValid(NC))
			{
				NC->SetVariableFloat(PN, PC);
				NC->Deactivate();
			}
		},
		0.50f,
		false
	);
}

USphereComponent* ASoulActor::GetSphereComponent() const
{
	return SphereComponent;
}

bool ASoulActor::IsCapturedAndPendingDestroy() const
{
	return bIsCapturedAndPendingDestroy;
}

AActor* ASoulActor::GetCaptor() const
{
	return CaptorActor;
}

USoundBase* ASoulActor::GetPickupSound_Implementation() const
{
	return PickupSound;
}

void ASoulActor::SetPickupPolicy_Implementation(const EPickupPolicy NewPickupPolicy)
{
	if (!HasAuthority())
	{
		return;
	}

	PickupPolicy = NewPickupPolicy;
}

EPickupPolicy ASoulActor::GetPickupPolicy_Implementation() const
{
	return PickupPolicy;
}

void ASoulActor::PickItem_Implementation(AController* Picker)
{
	if (!IsValid(Picker)
		|| !HasAuthority()
		|| !USoulGameBlueprintFunctionLibrary::CanPerceiveSoul(this, Picker->GetPawn())
		|| bIsCapturedAndPendingDestroy)
	{
		return;
	}
	
	bool bIsCaptorOverlappingSoul = false;
	TArray<AActor*> OverlappingActors;
	SphereComponent->GetOverlappingActors(OverlappingActors, ACharacter::StaticClass());
	for (AActor* Actor : OverlappingActors)
	{
		if (const ACharacter* OverlappingCharacter = Cast<ACharacter>(Actor))
		{
			if (OverlappingCharacter->GetController() == Picker)
			{
				bIsCaptorOverlappingSoul = true;
				break;
			}
		}
	}

	if (!bIsCaptorOverlappingSoul)
	{
		return;
	}
	
	AHunterPlayerState* HunterPlayerState = Picker->GetPlayerState<AHunterPlayerState>();
	if (!HunterPlayerState)
	{
		return;
	}

	const int32 Delta = SoulState == ESoulState::Pure ? 1 : SoulState == ESoulState::Frost ? 2 : 3;
	
	HunterPlayerState->AddSoul(SoulState, Delta);
	CaptorActor = Picker->GetPawn();
	ActivateCapturedFX();
	bIsCapturedAndPendingDestroy = true;
	FTimerHandle DestroySoulTimerHandle;
	BroadcastOnItemPicked(this, CaptorActor);
	
	GetWorld()->GetTimerManager().SetTimer(
	DestroySoulTimerHandle,
	FTimerDelegate::CreateWeakLambda(
		this,
		[this]()
		{
			Destroy();
		}),
	SoulDestroyDelay,
	false
);
	
}

void ASoulActor::BroadcastOnItemPicked_Implementation(AActor* PickedActor, AActor* Picker)
{
	OnItemPicked.Broadcast(PickedActor, Picker);
	if (const APawn* PickerPawn = Cast<APawn>(Picker))
	{
		if (PickerPawn->IsLocallyControlled())
		{
			UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
		}
	}
}

void ASoulActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &ASoulActor::OnSoulOverlapped);
	}
	else if (PickupPolicy == EPickupPolicy::AutoPickup && IsValid(GetWorld()))
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &ASoulActor::TryAutoPickUpSoul);
	}
}

void ASoulActor::OnRep_SoulState() const
{
	ApplyNiagaraCosmetics();
}

void ASoulActor::ApplyNiagaraCosmetics() const
{
	if (!IsValid(NiagaraCosmeticData))
	{
		return;
	}

	const auto SystemToSet = NiagaraCosmeticData->GetSoulCosmeticData(SoulState);
	USoulGameBlueprintFunctionLibrary::ApplyNiagaraSystemToComponent(NiagaraComponent, SystemToSet);
}

void ASoulActor::OnSoulOverlapped(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (PickupPolicy == EPickupPolicy::AutoPickup)
	{
		auto OverlappingPawn = Cast<APawn>(OtherActor);
		if (!OverlappingPawn)
		{
			return;
		}

		auto Controller = OverlappingPawn->GetController();
		if (!Controller)
		{
			return;
		}

		const auto Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OtherActor);
		if (IsValid(Asc))
			Asc->TryActivateAbilitiesByTag(FGameplayTagContainer(SoulGame_Abilities_PickItem));
	}
}

void ASoulActor::TryAutoPickUpSoul()
{
	if (PickupPolicy != EPickupPolicy::AutoPickup)
	{
		return;
	}
	
	TArray<AActor*> OverlappingActors;
	const TSubclassOf<APawn> Filter;
	SphereComponent->GetOverlappingActors(OverlappingActors, Filter);

	for (const auto Actor : OverlappingActors)
	{
		if (const APawn* Pawn = Cast<APawn>(Actor))
		{
			const auto Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Actor);
			if (IsValid(Asc))
				Asc->TryActivateAbilitiesByTag(FGameplayTagContainer(SoulGame_Abilities_PickItem));
			break;
		}
	}
}
