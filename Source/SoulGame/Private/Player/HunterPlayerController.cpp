// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "Player/HunterPlayerController.h"
#include "Player/HunterPlayerState.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "HunterGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Player/HunterGameMode.h"
#include "Player/HunterHUD.h"

void AHunterPlayerController::OnUnPossess()
{
	Super::OnUnPossess();
	bAutoManageActiveCameraTarget = false;
	
	if (!HasAuthority()) return;
	
	ServerChangeViewTarget(0.25, VTBlend_Cubic);
}

void AHunterPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	bAutoManageActiveCameraTarget = true;
	
	if (!HasAuthority()) return;
	
	SetViewTarget(InPawn);

}

UAbilitySystemComponent* AHunterPlayerController::GetAbilitySystemComponent() const
{
	if (GetPawn())
	{
		return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn());
	}

	return nullptr;
}

void AHunterPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	AHunterHUD* HunterHud = GetHUD<AHunterHUD>();
	if (!IsValid(HunterHud))
	{
		return;
	}

	GetWorldTimerManager().SetTimerForNextTick(
		FTimerDelegate::CreateWeakLambda(this, [this, HunterHud]()
		{
			if (!IsValid(HunterHud))
			{
				return;
			}

			HunterHud->OnOwningPlayerStateReplicated(
				GetPlayerState<AHunterPlayerState>());
		})
	);
}

void AHunterPlayerController::ClientReturnToMainMenuWithTextReason_Implementation(const FText& ReturnReason)
{
	Super::ClientReturnToMainMenuWithTextReason_Implementation(ReturnReason);
	auto HunterGS = Cast<UHunterGameInstance>(GetGameInstance());
	if (!IsValid(HunterGS))
	{
		return;
	}
	HunterGS->ReturnToMainMenuReason = ReturnReason;
}

void AHunterPlayerController::SetInputMode(const FInputModeDataBase& InData)
{
#if WITH_EDITOR 
	FMessageLog("PIE").Warning(
	FText::FromString(
		TEXT("Do not call SetInputMode directly on the PlayerController. Input mode is managed by CommonUI through UCommonUIActionRouterBase. Direct calls can desync the PlayerController from CommonUI's active input configuration.")
	)
);
#endif
	Super::SetInputMode(InData);
	
}

void AHunterPlayerController::ServerSetPlayerReady_Implementation(const bool bReady)
{
	AHunterGameMode* GM = GetWorld()->GetAuthGameMode<AHunterGameMode>();

	if (!GM)
	{
		return;
	}

	GM->SetPlayerReady(this, bReady);
}

void AHunterPlayerController::DispatchReturnToMainMenuReason(FText& OutReason) const
{
	auto HunterGS = Cast<UHunterGameInstance>(GetGameInstance());
	if (!IsValid(HunterGS))
	{
		return;
	}
	
	OutReason = HunterGS->ReturnToMainMenuReason;
	
	HunterGS->ReturnToMainMenuReason = FText::GetEmpty();
}

void AHunterPlayerController::ServerChangeViewTarget_Implementation(const float BlendTime, const EViewTargetBlendFunction BlendFunction)
{
	if (!IsValid(GetWorld()) || bCanOnlySpectateSelf)
	{
		return;
	}

	//If player is alive cannot see other players
	if (GetPawn())
	{
		return;
	}
		
	AActor* ActorToSpectate = nullptr;
	bool bFoundViewTarget = false;
	int32 CurrentIndex = 0;
	
	while (!bFoundViewTarget)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), CurrentIndex);
		if (IsValid(PC))
		{
			if (PC->GetViewTarget() != GetViewTarget())
			{
				ActorToSpectate = PC->GetViewTarget();
				bFoundViewTarget = true;
			}
		}
		else
		{
			// Fallback ActorToSpectate remains null. No players to spectate, no action will be taken.
			bFoundViewTarget = true;
		}
		++CurrentIndex;
	}
	
	if (!IsValid(ActorToSpectate)) return;
	
	const float ClampedBlendTime = FMath::Clamp(BlendTime, 0.f, 5.f);
	SetViewTargetWithBlend(
		ActorToSpectate,
		ClampedBlendTime,
		BlendFunction
	);
}
