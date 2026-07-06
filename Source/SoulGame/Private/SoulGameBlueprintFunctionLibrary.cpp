/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#include "SoulGameBlueprintFunctionLibrary.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AdvancedSessionsLibrary.h"
#include "BlueprintDataDefinitions.h"
#include "AbilitySystem/AttributeListenerObject.h"
#include "GameplayAbilitySpec.h"
#include "HunterGameInstance.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ShaderPipelineCache.h"
#include "SoulGameStringConstants.h"
#include "AbilitySystem/AbilityListenerObject.h"
#include "AbilitySystem/SoulGameAbilitySystem.h"
#include "AbilitySystem/SoulGameAttributeSet.h"
#include "AbilitySystem/SoulGameplayEffectContext.h"
#include "AbilitySystem/Abilities/PerceiveSoulAbility.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Player/HunterHUD.h"
#include "Player/HunterPlayerState.h"
#include "Replication/SoulReplicationGraph.h"
#include "Components/Widget.h"
#include "Player/HunterGameMode.h"
#include "SoulCore/Soul.h"
#include "SoulGame/BuildInfo.h"
#include "Sound/DialogueWave.h"

#ifndef SOULGAME_BUILD_INFO_GENERATED
#error BuildInfo.h was not generated. Run Scripts/UpdateBuildId.py before building.
#endif

DEFINE_LOG_CATEGORY(LogSoulGameBlueprintFunctionLibrary)

void USoulGameBlueprintFunctionLibrary::GetActiveAbilities(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& TagFilter, TArray<UGameplayAbility*>& ActiveAbilities)
{
	if (!AbilitySystemComponent)
	{
		return;
	}

	for (const FGameplayAbilitySpec& AbilitySpec :  AbilitySystemComponent->GetActivatableAbilities())
	{
		const bool bMatchesTag =
		TagFilter.IsEmpty() ||
		AbilitySpec.Ability->GetAssetTags().HasAny(TagFilter);

		if (bMatchesTag && AbilitySpec.IsActive())
		{
			ActiveAbilities.Add(AbilitySpec.Ability);
		}
	}
}

bool USoulGameBlueprintFunctionLibrary::CanPerceiveSoul(AActor* SoulToPerceive, AActor* Viewer)
{
	if (!IsValid(SoulToPerceive))
	{
		return false;
	}

	const TScriptInterface<ISoul> SoulInterface = SoulToPerceive;

	if (!SoulInterface || !IsValid(SoulInterface.GetObject()))
	{
		return false;
	}
	
	ESoulState CurrentSoulState;
	SoulInterface->GetSoulState(CurrentSoulState);
	
	if (CurrentSoulState == ESoulState::Pure)
	{
		return true;
	}
		
	UAbilitySystemComponent* Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Viewer);
	TArray<UGameplayAbility*> ActiveAbilities;
	GetActiveAbilities(Asc, FGameplayTagContainer(), ActiveAbilities);
	
	for (const auto ActiveAbility : ActiveAbilities)
	{
		if (!ActiveAbility->IsA<UPerceiveSoulAbility>()) continue;
		
		if (CastChecked<UPerceiveSoulAbility>(ActiveAbility)->GetPerceptibleSoul() == CurrentSoulState)
		{
			return true;
		}
	}

	if (SoulInterface->IsCapturedAndPendingDestroy() && SoulInterface->GetCaptor() == Viewer)
	{
		return true;
	}

	return false;
}

void USoulGameBlueprintFunctionLibrary::ToggleAbilities(UAbilitySystemComponent* AbilitySystemComponent,
	const FGameplayTagContainer& AbilitiesToToggleTagsFilter)
{
	if (!AbilitySystemComponent || AbilitiesToToggleTagsFilter.IsEmpty())
	{
		return;
	}

	for (FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!Spec.Ability)
		{
			continue;
		}

		const bool bMatchesTags =
			AbilitiesToToggleTagsFilter.IsEmpty() || Spec.Ability->GetAssetTags().HasAny(AbilitiesToToggleTagsFilter);

		if (!bMatchesTags)
		{
			continue;
		}

		if (Spec.IsActive())
		{
			AbilitySystemComponent->CancelAbilityHandle(Spec.Handle);
		}
		else
		{
			AbilitySystemComponent->TryActivateAbility(Spec.Handle);
		}
	}
}

void USoulGameBlueprintFunctionLibrary::CancelAbilities(UAbilitySystemComponent* AbilitySystemComponent,
	const FGameplayTagContainer& AbilitiesToCancelTagsFilter)
{
	if (!AbilitySystemComponent || AbilitiesToCancelTagsFilter.IsEmpty())
	{
		return;
	}

	for (FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!Spec.Ability)
		{
			continue;
		}

		const bool bMatchesTags =
			AbilitiesToCancelTagsFilter.IsEmpty() || Spec.Ability->GetAssetTags().HasAny(AbilitiesToCancelTagsFilter);

		if (!bMatchesTags)
		{
			continue;
		}

		if (Spec.IsActive())
		{
			AbilitySystemComponent->CancelAbilityHandle(Spec.Handle);
		}

	}
}

void USoulGameBlueprintFunctionLibrary::GetGameplayAttributeFromTag(const UAbilitySystemComponent* AbilitySystem,
	const FGameplayTag AttributeTag, FGameplayAttribute& Attribute)
{
	const USoulGameAttributeSet* AttrSet = Cast<USoulGameAttributeSet>(
		AbilitySystem->GetAttributeSet(USoulGameAttributeSet::StaticClass()));

	for (const auto& MappedAttribute : AttrSet->GetAttributeMap())
	{
		if (MappedAttribute.Key.MatchesTagExact(AttributeTag))
		{
			Attribute = MappedAttribute.Value;
		}
	}
}

UAttributeListenerObject* USoulGameBlueprintFunctionLibrary::CreateAttributeListener(UObject* Outer,
	UAbilitySystemComponent* AbilitySystem)
{
	if (!Outer || !IsValid(AbilitySystem))
	{
		return nullptr;
	}

	UAttributeListenerObject* Listener = NewObject<UAttributeListenerObject>(Outer);
	if (Listener)
	{
		Listener->Setup(AbilitySystem);
	}
	return Listener;
}

UAbilityListenerObject* USoulGameBlueprintFunctionLibrary::CreateAbilityListener(UObject* Outer,
	UAbilitySystemComponent* AbilitySystem)
{
	if (!Outer || !IsValid(AbilitySystem))
	{
		return nullptr;
	}

	UAbilityListenerObject* Listener = NewObject<UAbilityListenerObject>(Outer);
	if (Listener)
	{
		Listener->Setup(AbilitySystem);
	}
	return Listener;

}

void USoulGameBlueprintFunctionLibrary::ApplyNiagaraSystemToComponent(UNiagaraComponent* TargetComponent,
	UNiagaraSystem* SystemToUse)
{
	if (!IsValid(TargetComponent))
	{
		return;
	}

	if (!IsValid(SystemToUse))
	{
		return;
	}

	if (TargetComponent->GetAsset() == SystemToUse)
	{
		return;
	}

	TargetComponent->SetAsset(SystemToUse);

	TargetComponent->DeactivateImmediate();
	TargetComponent->Activate(true);
}

void USoulGameBlueprintFunctionLibrary::GetAllGrantedAbilitiesTags(const UAbilitySystemComponent* AbilitySystem,
	FGameplayTagContainer& AbilitiesTags)
{
	AbilitiesTags.Reset();
	if (!IsValid(AbilitySystem)) return;

	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		if (IsValid(Spec.Ability))
		{
			AbilitiesTags.AddTagFast(Spec.Ability->GetAssetTags().First());
		}
	}
}

bool USoulGameBlueprintFunctionLibrary::CanApplyAttributeModifiers(const UAbilitySystemComponent* AbilitySystem,
                                                                   const FGameplayEffectSpecHandle& SpecHandle, const float Level,
                                                                   const FGameplayEffectContextHandle& EffectContext)
{
	if (!SpecHandle.IsValid() || !AbilitySystem)
	{
		return false;
	}
	
	SpecHandle.Data.Get()->CalculateModifierMagnitudes();
	
	for(int32 ModIdx = 0; ModIdx < SpecHandle.Data.Get()->Modifiers.Num(); ++ModIdx)
	{
		const FGameplayModifierInfo& ModDef = SpecHandle.Data.Get()->Def->Modifiers[ModIdx];
		const FModifierSpec& ModSpec = SpecHandle.Data.Get()->Modifiers[ModIdx];
	
		// It only makes sense to check additive operators
		if (ModDef.ModifierOp == EGameplayModOp::Additive)
		{
			if (!ModDef.Attribute.IsValid())
			{
				continue;
			}
			const UAttributeSet* Set = AbilitySystem->GetAttributeSet(USoulGameAttributeSet::StaticClass());
			const float CurrentValue = ModDef.Attribute.GetNumericValueChecked(Set);
			const float CostValue = ModSpec.GetEvaluatedMagnitude();

			if (CurrentValue + CostValue < 0.f)
			{
				return false;
			}
		}
	}
	return true;
}

float USoulGameBlueprintFunctionLibrary::GetTotalRemainingForAbility(const FGameplayTag AbilityTag,
	const AController* RequestingPlayer)
{
	if (!IsValid(RequestingPlayer) || !AbilityTag.IsValid())
	{
		return 0.f;
	}

	USoulGameAbilitySystem* SGASC = Cast<USoulGameAbilitySystem>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(RequestingPlayer->GetPawn()));
	if (!IsValid(SGASC))
	{
		UE_LOG(LogSoulGameBlueprintFunctionLibrary, Warning, TEXT("Invalid SoulGameAbilitySystem cannot get time remaining."));
		return 0.f;
	}

	return SGASC->GetTotalRemainingForAbilityTag(AbilityTag);
}

FText USoulGameBlueprintFunctionLibrary::GetFormattedTimer(const float Seconds)
{
	const float ClampedSeconds = FMath::Max(0.f, Seconds);

	const int32 TotalSeconds = FMath::FloorToInt(ClampedSeconds);
	const int32 Mins = TotalSeconds / 60;
	const int32 SecondsFromMins = TotalSeconds % 60;

	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Mins, SecondsFromMins));
}

UGameplayAbility* USoulGameBlueprintFunctionLibrary::GetAbilityFromTag(UAbilitySystemComponent* AbilitySystem,
	const FGameplayTag AbilityTag)
{
	if (!AbilitySystem || !AbilityTag.IsValid())
	{
		return nullptr;
	}

	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		if (Spec.Ability && Spec.Ability->GetAssetTags().HasTagExact(AbilityTag))
		{
			return Spec.Ability;
		}
	}
	return nullptr;
}

float USoulGameBlueprintFunctionLibrary::GetRemainingRespawnTimer(const AController* Player)
{
	if (!IsValid(Player))
	{
		return 0.f;
	}
	const AHunterPlayerState* PlayerState = Player->GetPlayerState<AHunterPlayerState>();
	
	if (!IsValid(PlayerState) || PlayerState->GetRespawnAvailableAtServerTime() < 0.f)
	{
		return 0.f;
	}

	const auto World = Player->GetWorld();
	if (!World)
	{
		return 0.f;
	}

	const auto GameState = World->GetGameState();
	if (!GameState)
	{
		return 0.f;
	}
	
	const float ServerNow =
		GameState->GetServerWorldTimeSeconds();

	const float RoundTripTimeCompensation = Player->HasAuthority()
		? 0.f
		: FMath::Max(0.f, PlayerState->GetPingInMilliseconds() * 0.001f * 0.5f);

	return FMath::Max(
		PlayerState->GetRespawnAvailableAtServerTime() - (ServerNow + RoundTripTimeCompensation),
		0.f
	);
}

void USoulGameBlueprintFunctionLibrary::GetActivatableAbilitiesWithClass(UAbilitySystemComponent* AbilitySystem,
	const TSubclassOf<UGameplayAbility> AbilityClass, FGameplayTagContainer& AbilitiesTags)
{
	AbilitiesTags.Reset();

	if (!AbilitySystem)
	{
		return;
	}

	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		if (!Spec.Ability)
		{
			continue;
		}
		
		if (!Spec.Ability->IsA(AbilityClass))
		{
			continue;
		}

		AbilitiesTags.AddTag(Spec.Ability->GetAssetTags().First());
		
	}
}

void USoulGameBlueprintFunctionLibrary::GetAbilityClassFromSpec(const FGameplayAbilitySpec& AbilitySpec,
	TSubclassOf<UGameplayAbility>& AbilityClass)
{
	if (!IsValid(AbilitySpec.Ability))
	{
		return;
	}
	
	AbilityClass = AbilitySpec.Ability->GetClass();
	
}

UGameplayAbility* USoulGameBlueprintFunctionLibrary::GetAbilityFromSpec(const FGameplayAbilitySpec& AbilitySpec)
{
	return AbilitySpec.Ability;
}

void USoulGameBlueprintFunctionLibrary::GetAbilitySpecFromTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag AbilityTag, FGameplayAbilitySpecHandle& OutAbilitySpec
)
{
	if (!AbilityTag.IsValid() || !IsValid(AbilitySystemComponent))
	{
		return;
	}

	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!Spec.Ability)
		{
			continue;
		}
		
		if (Spec.Ability->GetAssetTags().HasTagExact(AbilityTag))
		{
			OutAbilitySpec = Spec.Handle;
			return;
		}
	}
	
}

TArray<FCapturedSoulCount> USoulGameBlueprintFunctionLibrary::NormalizeAndOrderBySoulState(
	const TArray<FCapturedSoulCount>& InArray)
{
	TMap<ESoulState, int32> SoulCountMap;

	for (const FCapturedSoulCount& Entry : InArray)
	{
		SoulCountMap.FindOrAdd(Entry.SoulState) += Entry.Count;
	}
	
	TArray<FCapturedSoulCount> Result;

	constexpr int32 MaxEnumValue = static_cast<int32>(ESoulState::MAX);

	for (int32 i = 0; i < MaxEnumValue; ++i)
	{
		ESoulState State = static_cast<ESoulState>(i);

		FCapturedSoulCount NewEntry;
		NewEntry.SoulState = State;
		NewEntry.Count = SoulCountMap.Contains(State)
			? SoulCountMap[State]
			: 0;

		Result.Add(NewEntry);
	}

	return Result;
}

void USoulGameBlueprintFunctionLibrary::GetTop3AvatarClasses(const UObject* WorldContextObject,
	AHunterPlayerState*& FirstPlacePlayer, AHunterPlayerState*& SecondPlacePlayer,
	AHunterPlayerState*& ThirdPlacePlayer)
{
	FirstPlacePlayer = nullptr;
	SecondPlacePlayer = nullptr;
	ThirdPlacePlayer = nullptr;

	if (!IsValid(WorldContextObject))
	{
		return;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return;
	}

	TArray<AHunterPlayerState*> HunterPlayerStates;
	HunterPlayerStates.Reserve(GS->PlayerArray.Num());

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (AHunterPlayerState* HunterPS = Cast<AHunterPlayerState>(PS))
		{
			HunterPlayerStates.Add(HunterPS);
		}
	}

	if (HunterPlayerStates.Num() == 0)
	{
		return;
	}

	// Sort ranking:
	// 1) TotalPoints desc
	// 2) Deaths asc
	// 3) PlayerId asc
	HunterPlayerStates.Sort([](const AHunterPlayerState& A, const AHunterPlayerState& B)
	{
		FPlayerScoreData ScoreA;
		FPlayerScoreData ScoreB;
		A.GetPlayerScore(ScoreA);
		B.GetPlayerScore(ScoreB);

		if (ScoreA.TotalPoints != ScoreB.TotalPoints)
		{
			return ScoreA.TotalPoints > ScoreB.TotalPoints;
		}

		if (ScoreA.Deaths != ScoreB.Deaths)
		{
			return ScoreA.Deaths < ScoreB.Deaths;
		}

		return A.GetPlayerId() < B.GetPlayerId();
	});

	if (HunterPlayerStates.IsValidIndex(0) && IsValid(HunterPlayerStates[0]))
	{
		FirstPlacePlayer = HunterPlayerStates[0];
	}
	if (HunterPlayerStates.IsValidIndex(1) && IsValid(HunterPlayerStates[1]))
	{
		SecondPlacePlayer = HunterPlayerStates[1];
	}
	if (HunterPlayerStates.IsValidIndex(2) && IsValid(HunterPlayerStates[2]))
	{
		ThirdPlacePlayer = HunterPlayerStates[2];
	}
}

void USoulGameBlueprintFunctionLibrary::GetAllPlayerScores(const UObject* WorldContextObject,
	TArray<FPlayerScoreData>& PlayerScores)
{
	PlayerScores.Reset();

	if (!IsValid(WorldContextObject))
	{
		return;
	}

	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World)
	{
		return;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return;
	}

	TArray<AHunterPlayerState*> HunterPlayerStates;
	HunterPlayerStates.Reserve(GS->PlayerArray.Num());

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (AHunterPlayerState* HunterPS = Cast<AHunterPlayerState>(PS))
		{
			HunterPlayerStates.Add(HunterPS);
		}
	}

	HunterPlayerStates.Sort([](const AHunterPlayerState& A, const AHunterPlayerState& B)
	{
		FPlayerScoreData ScoreA;
		FPlayerScoreData ScoreB;
		A.GetPlayerScore(ScoreA);
		B.GetPlayerScore(ScoreB);

		if (ScoreA.TotalPoints != ScoreB.TotalPoints)
		{
			return ScoreA.TotalPoints > ScoreB.TotalPoints;
		}

		if (ScoreA.Deaths != ScoreB.Deaths)
		{
			return ScoreA.Deaths < ScoreB.Deaths;
		}

		return A.GetPlayerId() < B.GetPlayerId();
	});

	PlayerScores.Reserve(HunterPlayerStates.Num());

	for (const AHunterPlayerState* HunterPS : HunterPlayerStates)
	{
		if (!IsValid(HunterPS))
		{
			continue;
		}

		FPlayerScoreData ScoreData;
		HunterPS->GetPlayerScore(ScoreData);
		PlayerScores.Add(ScoreData);
	}

}

float USoulGameBlueprintFunctionLibrary::ReplicationGraphCellSize()
{
	return USoulReplicationGraph::CellSize;
}

FVector2D USoulGameBlueprintFunctionLibrary::ReplicationGraphGridBias()
{
	return USoulReplicationGraph::Bias;
}

void USoulGameBlueprintFunctionLibrary::DrawReplicationGraphDebugGrid(const UObject* WorldContextObject, const float DrawTime, const float GridZ, const float CellSize, const FVector2D& SpatialBias)
{
	if (!IsValid(WorldContextObject))
	{
		return;
	}
	
	UWorld* World = WorldContextObject->GetWorld();
	if (!World || CellSize <= 0.f)
	{
		return;
	}
	
	constexpr float HalfExtentX = 50000.f; // 500m
	constexpr float HalfExtentY = 50000.f; // 500m

	constexpr float FullExtentX = HalfExtentX * 2.f;
	constexpr float FullExtentY = HalfExtentY * 2.f;
	
	const int32 NumCellsX = FMath::CeilToInt(FullExtentX / CellSize);
	const int32 NumCellsY = FMath::CeilToInt(FullExtentY / CellSize);

	const float StartX = SpatialBias.X - HalfExtentX;
	const float StartY = SpatialBias.Y - HalfExtentY;

	for (int32 XIndex = 0; XIndex <= NumCellsX; ++XIndex)
	{
		const float X = StartX + XIndex * CellSize;

		const FVector LineStart(X, StartY, GridZ);
		const FVector LineEnd  (X, StartY + FullExtentY, GridZ);

		const bool bIsCenterLine = FMath::IsNearlyZero(X - SpatialBias.X, KINDA_SMALL_NUMBER);
		const float Thickness = bIsCenterLine ? 18.f : 11.f;

		DrawDebugLine(World, LineStart, LineEnd, FColor::Green, false, DrawTime, 0, Thickness);
	}

	for (int32 YIndex = 0; YIndex <= NumCellsY; ++YIndex)
	{
		const float Y = StartY + YIndex * CellSize;

		const FVector LineStart(StartX, Y, GridZ);
		const FVector LineEnd  (StartX + FullExtentX, Y, GridZ);

		const bool bIsCenterLine = FMath::IsNearlyZero(Y - SpatialBias.Y, KINDA_SMALL_NUMBER);
		const float Thickness = bIsCenterLine ? 14.f : 11.f;

		DrawDebugLine(World, LineStart, LineEnd, FColor::Green, false, DrawTime, 0, Thickness);
	}
	
	{
		const float AxisLen = CellSize * 0.5f;

		const FVector Center(SpatialBias.X, SpatialBias.Y, GridZ);

		DrawDebugLine(World,
			Center + FVector(-AxisLen, 0.f, 0.f),
			Center + FVector(+AxisLen, 0.f, 0.f),
			FColor::Red, false, DrawTime, 0, 13.f);

		DrawDebugLine(World,
			Center + FVector(0.f, -AxisLen, 0.f),
			Center + FVector(0.f, +AxisLen, 0.f),
			FColor::Red, false, DrawTime, 0, 13.f);
	}
}

void USoulGameBlueprintFunctionLibrary::ClampSpellCastTargetAroundShoulder(
	const FVector& DesiredTarget,
	const FVector& ShoulderLocation,
	const FRotator& RootRotation,
	const bool bIsRightHand,
	FVector& OutHandTargetLocation,
	FVector& OutJointTargetLocation,
	const float MinForwardDistanceFromShoulder,
	const float HeightOffsetWhenBehind,
	const float MaxArmLength,
	const float MinArmLength,
	const float JointOutwardOffset,
	const float JointForwardOffset,
	const float JointUpOffset,
	const float UnderChinForwardOffset,
	const float UnderChinUpOffset,
	const float UnderChinSideOffset)
{
	const FRotationMatrix RootMatrix(RootRotation);

	const FVector Forward = RootMatrix.GetUnitAxis(EAxis::X).GetSafeNormal();
	const FVector Right   = RootMatrix.GetUnitAxis(EAxis::Y).GetSafeNormal();
	const FVector Up      = RootMatrix.GetUnitAxis(EAxis::Z).GetSafeNormal();

	const FVector ToTarget = DesiredTarget - ShoulderLocation;

	float ForwardAmount = FVector::DotProduct(ToTarget, Forward);
	float RightAmount   = FVector::DotProduct(ToTarget, Right);
	float UpAmount      = FVector::DotProduct(ToTarget, Up);

	// Mai dietro la spalla
	ForwardAmount = FMath::Clamp(ForwardAmount, MinForwardDistanceFromShoulder, 150.f);

	// Clamp verticale
	UpAmount = FMath::Clamp(UpAmount, -60.f, 80.f);

	// Clamp laterale
	if (bIsRightHand)
	{
		RightAmount = FMath::Clamp(RightAmount, 0.f, 80.f);
	}
	else
	{
		RightAmount = FMath::Clamp(RightAmount, -80.f, 0.f);
	}

	const FVector ToTarget2D = FVector(ToTarget.X, ToTarget.Y, 0.f).GetSafeNormal();
	const FVector Forward2D  = FVector(Forward.X, Forward.Y, 0.f).GetSafeNormal();
	const FVector Right2D    = FVector(Right.X, Right.Y, 0.f).GetSafeNormal();

	float ForwardDot = 1.f;
	float SideDot = 0.f;

	if (!ToTarget2D.IsNearlyZero() && !Forward2D.IsNearlyZero())
	{
		ForwardDot = FVector::DotProduct(ToTarget2D, Forward2D);
		SideDot    = FVector::DotProduct(ToTarget2D, Right2D);

		// Se il target è dietro, alza la mano sopra la spalla
		if (ForwardDot < 0.f)
		{
			UpAmount = HeightOffsetWhenBehind;
		}
	}

	FVector FinalHandTarget =
		ShoulderLocation +
		Forward * ForwardAmount +
		Right   * RightAmount +
		Up      * UpAmount;

	// Clamp lunghezza braccio
	FVector ShoulderToFinal = FinalHandTarget - ShoulderLocation;
	const float Distance = ShoulderToFinal.Length();

	if (Distance > KINDA_SMALL_NUMBER)
	{
		const float ClampedDistance = FMath::Clamp(Distance, MinArmLength, MaxArmLength);
		FinalHandTarget = ShoulderLocation + ShoulderToFinal.GetSafeNormal() * ClampedDistance;
	}
	else if (MinArmLength > 0.f)
	{
		FinalHandTarget = ShoulderLocation + Forward * MinArmLength;
	}

	OutHandTargetLocation = FinalHandTarget;

	const FVector ArmDir = (OutHandTargetLocation - ShoulderLocation).GetSafeNormal();
	const float SideSign = bIsRightHand ? 1.f : -1.f;
	const FVector BodySide = Right * SideSign;

	// Joint normale (gomito esterno)
	FVector NormalElbowDir = FVector::CrossProduct(ArmDir, BodySide).GetSafeNormal();
	if (NormalElbowDir.IsNearlyZero())
	{
		NormalElbowDir = BodySide;
	}

	const FVector NormalJointTarget =
		ShoulderLocation +
		NormalElbowDir * JointOutwardOffset +
		ArmDir         * JointForwardOffset +
		Up             * JointUpOffset;

	// Joint speciale "sotto il mento"
	const FVector UnderChinJointTarget =
		ShoulderLocation +
		Forward * UnderChinForwardOffset +
		Up      * UnderChinUpOffset +
		Right   * (UnderChinSideOffset * SideSign);

	// Attivalo solo quando il target è dietro E sul lato della mano
	bool bCorrectSide =
		bIsRightHand ? (SideDot > 0.f) : (SideDot < 0.f);

	float BehindAlpha = 0.f;
	if (bCorrectSide)
	{
		// ForwardDot:
		//  0   = di lato
		// -1   = completamente dietro
		// vogliamo blendare progressivamente da lato -> dietro
		BehindAlpha = FMath::GetMappedRangeValueClamped(
			FVector2D(0.f, -1.f),
			FVector2D(0.f, 1.f),
			ForwardDot);
	}

	OutJointTargetLocation = FMath::Lerp(NormalJointTarget, UnderChinJointTarget, BehindAlpha);
}

void USoulGameBlueprintFunctionLibrary::MakeSessionExtraSettings(const UObject* WorldContextObject, const FString DedicatedServerLocation, TArray<FSessionPropertyKeyPair>& ExtraSettings)
{
	ExtraSettings.Reset();

	ExtraSettings.Add(
	UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(
		TEXT("GameId"),
		SOULGAME_GAME_ID));

	ExtraSettings.Add(
		UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(
			TEXT("BuildId"),
			SOULGAME_GIT_COMMIT));
	
	if (!WorldContextObject)
	{
		return;
	}

	const UHunterGameInstance* GameInstance = Cast<UHunterGameInstance>(UGameplayStatics::GetGameInstance(WorldContextObject));
	if (!GameInstance)
	{
		return;
	}

	if (const APlayerController* Controller = UGameplayStatics::GetPlayerController(WorldContextObject, 0))
	{
		if (const APlayerState* PlayerState = Controller->GetPlayerState<APlayerState>())
		{
			ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("SessionName"), PlayerState->GetPlayerName()));
		}
	}
	
	FEditableMatchSettings EditableMatchSettings;
	
	if (IsRunningDedicatedServer())
	{
		FString ValidatedLocation = DedicatedServerLocation.ToUpper();

		if (ValidatedLocation.Len() != 2)
		{
			UE_LOG(
				LogSoulGameBlueprintFunctionLibrary,
				Warning,
				TEXT("Invalid ServerLocation '%s'. Expected a 2-letter location code (e.g. IT, EU, US). Using 'ND' instead."),
				*DedicatedServerLocation);

			ValidatedLocation = TEXT("ND");
		}

		const FString SessionName = FString::Printf(
		TEXT("Server #%s-%02d%02d%02d"),
		*ValidatedLocation,
		FDateTime::UtcNow().GetHour(),
		FDateTime::UtcNow().GetMinute(),
		FDateTime::UtcNow().GetSecond());

		ExtraSettings.Add(
			UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("SN"), SessionName));
	}
	else
	{
		const UWorld* World = WorldContextObject->GetWorld();
		
		if (const APlayerController* PC = World->GetFirstPlayerController(); IsValid(World))
		{
			if (const APlayerState* PS = PC->GetPlayerState<APlayerState>())
			{
				ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("SN"), PS->GetPlayerName()));
			}
		}
	}
	
	auto ApplyMatchSettings = [](const FMatchSettings& SourceSettings, FEditableMatchSettings& TargetSettings)
	{
		TargetSettings.MatchTimeInSeconds = SourceSettings.MatchTimeInSeconds;
		TargetSettings.ItemRespawnDelayMinSeconds = SourceSettings.ItemRespawnDelayMinSeconds;
		TargetSettings.ItemRespawnDelayMaxSeconds = SourceSettings.ItemRespawnDelayMaxSeconds;
		TargetSettings.PointsLostAfterDeath = SourceSettings.PointsLostAfterDeath;
		TargetSettings.ItemsPickupPolicy = SourceSettings.ItemsPickupPolicy;
		TargetSettings.bAreSet = true;
	};

	if (!IsRunningDedicatedServer())
	{
		GameInstance->GetMatchSettings(EditableMatchSettings);
		UE_LOG(LogSoulGameBlueprintFunctionLibrary, Log, TEXT("Match Settings set from game instance."));
	}
	else
	{
		const AHunterGameMode* GameMode = Cast<AHunterGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
		if (!IsValid(GameMode))
		{
			GameInstance->GetMatchSettings(EditableMatchSettings);
			UE_LOG(LogSoulGameBlueprintFunctionLibrary, Log, TEXT("Dedicated server: Match Settings set from game instance."));
		}
		else
		{
			FMatchSettings CommandLineMatchSettings;
			if (GameMode->GetCommandlineMatchSettings(CommandLineMatchSettings))
			{
				ApplyMatchSettings(CommandLineMatchSettings, EditableMatchSettings);
				UE_LOG(LogSoulGameBlueprintFunctionLibrary, Log, TEXT("Dedicated server: Session Match Settings set from command line."));
			}
			else
			{
				ApplyMatchSettings(GameMode->GetMatchSettings(), EditableMatchSettings);
				UE_LOG(LogSoulGameBlueprintFunctionLibrary, Log, TEXT("Dedicated server: Session Match Settings set from game mode."));
			}
		}
	}
	
	if (!EditableMatchSettings.bAreSet)
	{
		ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("MT"), "10:00"));
		ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("RMin"), "01:00"));
		ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("RMax"), "02:00"));
		ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("PLD"), "2"));
		ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("IPP"), "A"));

		return;
	}
	
	ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("MT"), GetFormattedTimer(EditableMatchSettings.MatchTimeInSeconds).ToString()));
	ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("RMin"), GetFormattedTimer(EditableMatchSettings.ItemRespawnDelayMinSeconds).ToString()));
	ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("RMax"), GetFormattedTimer(EditableMatchSettings.ItemRespawnDelayMaxSeconds).ToString()));
	ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("PLD"), FString::FromInt(EditableMatchSettings.PointsLostAfterDeath)));

	const FString PickupPolicyString =
		EditableMatchSettings.ItemsPickupPolicy == EPickupPolicy::AutoPickup
		? TEXT("A")
		: TEXT("M");

	ExtraSettings.Add(UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(TEXT("IPP"), PickupPolicyString));
}

void USoulGameBlueprintFunctionLibrary::MakeSessionSearchSettings(TArray<FSessionsSearchSetting>& SearchSettings)
{
	SearchSettings.Reset();

	auto AddStringSearchSetting = [&SearchSettings](const FName Key, const FString& Value)
	{
		FSessionsSearchSetting Setting;
		Setting.PropertyKeyPair =
			UAdvancedSessionsLibrary::MakeLiteralSessionPropertyString(Key, Value);

		Setting.ComparisonOp = EOnlineComparisonOpRedux::Equals;
		SearchSettings.Add(MoveTemp(Setting));
	};

	AddStringSearchSetting(TEXT("GameId"), SOULGAME_GAME_ID);
	AddStringSearchSetting(TEXT("BuildId"), SOULGAME_GIT_COMMIT);
}

int32 USoulGameBlueprintFunctionLibrary::GetNumPublicConnectionsFromCommandline(const UObject* WorldContextObject)
{
	AHunterGameMode* GameMode = Cast<AHunterGameMode>(UGameplayStatics::GetGameMode(WorldContextObject));
	if (!GameMode)
	{
		return 0;
	}
	
	return GameMode->GetNumPublicConnectionsFromCommandline();
}

float USoulGameBlueprintFunctionLibrary::ConvertTimeStringToSeconds(const FString& InTime, bool& bSuccess)
{
	bSuccess = false;

	if (InTime.IsEmpty())
	{
		return 0;
	}

	FString MinutesStr, SecondsStr;
	
	if (!InTime.Split(TEXT(":"), &MinutesStr, &SecondsStr))
	{
		return 0;
	}
	
	MinutesStr = MinutesStr.TrimStartAndEnd();
	SecondsStr = SecondsStr.TrimStartAndEnd();
	
	if (!MinutesStr.IsNumeric() || !SecondsStr.IsNumeric())
	{
		return 0;
	}

	int32 Minutes = FCString::Atoi(*MinutesStr);
	int32 Seconds = FCString::Atoi(*SecondsStr);

	if (Seconds < 0 || Seconds >= 60 || Minutes < 0)
	{
		return 0;
	}

	bSuccess = true;
	return Minutes * 60 + Seconds;
}

int32 USoulGameBlueprintFunctionLibrary::StringToInt(const FString& InString, bool& bSuccess)
{
	bSuccess = false;

	if (InString.IsEmpty())
	{
		return 0;
	}

	FString Trimmed = InString.TrimStartAndEnd();

	if (Trimmed.IsEmpty())
	{
		return 0;
	}
	
	for (int32 i = 0; i < Trimmed.Len(); i++)
	{
		if (!FChar::IsDigit(Trimmed[i]))
		{
			return 0;
		}
	}

	int32 Result = FCString::Atoi(*Trimmed);

	bSuccess = true;
	return Result;
}

USoulGameUILayer* USoulGameBlueprintFunctionLibrary::GetLocalUILayer(const UObject* WorldContextObject)
{
	if (UKismetSystemLibrary::IsDedicatedServer(WorldContextObject))
	{
		return nullptr;
	}
	
	if (!WorldContextObject)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(WorldContextObject, 0);
	if (!PC)
	{
		return nullptr;
	}

	if (const auto HUD = Cast<AHunterHUD>(PC->GetHUD()))
	{
		return HUD->GetSoulGameUILayer();
	}
	
	return nullptr;
}

FVector2D USoulGameBlueprintFunctionLibrary::GetWidgetViewportPosition(UWidget* Widget)
{
	if (!Widget) return FVector2D::ZeroVector;

	FGeometry Geometry = Widget->GetCachedGeometry();
	
	FVector2D AbsolutePos = Geometry.LocalToAbsolute(FVector2D::ZeroVector);

	FVector2D PixelPos;
	FVector2D ViewportPos;

	USlateBlueprintLibrary::AbsoluteToViewport(
		Widget->GetWorld(),
		AbsolutePos,
		PixelPos,
		ViewportPos
	);

	return ViewportPos;
}

FString USoulGameBlueprintFunctionLibrary::Conv_MatchSettingsToString(const FEditableMatchSettings& InMatchSettings)
{
	const UEnum* PickupPolicyEnum = StaticEnum<EPickupPolicy>();

	const FString PickupPolicyString = PickupPolicyEnum
		? PickupPolicyEnum->GetNameStringByValue(static_cast<int64>(InMatchSettings.ItemsPickupPolicy))
		: FString::Printf(TEXT("Unknown (%d)"), static_cast<int32>(InMatchSettings.ItemsPickupPolicy));

	return FString::Printf(
		TEXT(
			"MatchTimeInSeconds: %.2f\n"
			"ItemRespawnDelayMinSeconds: %.2f\n"
			"ItemRespawnDelayMaxSeconds: %.2f\n"
			"PointsLostAfterDeath: %d\n"
			"ItemsPickupPolicy: %s\n"
			"bAreSet: %s"
		),
		InMatchSettings.MatchTimeInSeconds,
		InMatchSettings.ItemRespawnDelayMinSeconds,
		InMatchSettings.ItemRespawnDelayMaxSeconds,
		InMatchSettings.PointsLostAfterDeath,
		*PickupPolicyString,
		InMatchSettings.bAreSet ? TEXT("true") : TEXT("true")
	);
}

FString USoulGameBlueprintFunctionLibrary::Conv_SessionSettingsArrayToString(
	const TArray<FSessionPropertyKeyPair>& InSettings)
{
	FString Result;

	for (const FSessionPropertyKeyPair& Setting : InSettings)
	{
		FString ValueString = Setting.Data.ToString();

		Result += FString::Printf(
			TEXT("%s = %s\n"),
			*Setting.Key.ToString(),
			*ValueString
		);
	}

	return Result;
}

FVector_NetQuantize USoulGameBlueprintFunctionLibrary::Conv_VectorToVectorNetQuantize(const FVector& InVector)
{
	return FVector_NetQuantize(InVector);
}

FString USoulGameBlueprintFunctionLibrary::GetSettingsSaveSlotName()
{
	return SETTINGS_SAVE_SLOT_NAME;
}

void USoulGameBlueprintFunctionLibrary::ReturnToMainMenuWithTextReason(APlayerController* InController,
	const FText& ReturnReason)
{
	if (IsValid(InController))
	{
		InController->ClientReturnToMainMenuWithTextReason(ReturnReason);
	}
}

float USoulGameBlueprintFunctionLibrary::GetDialogueWaveDurationForContext(const UDialogueWave* DialogueWave, const FDialogueContext& DialogueContext)
{
	if (!IsValid(DialogueWave))
	{
		return 0.0f;
	}

	const USoundBase* Sound = DialogueWave->GetWaveFromContext(DialogueContext);
	return IsValid(Sound) ? Sound->GetDuration() : 0.0f;
}

bool USoulGameBlueprintFunctionLibrary::IsShippingBuild()
{
#if UE_BUILD_SHIPPING
	return true;
#else
	return false;
#endif
}

int32 USoulGameBlueprintFunctionLibrary::GetRemainingShaderPrecompile()
{
	return FShaderPipelineCache::NumPrecompilesRemaining();
}

bool USoulGameBlueprintFunctionLibrary::AreShaderPrecompileComplete()
{
	return FShaderPipelineCache::NumPrecompilesRemaining() <= 0;
}

void USoulGameBlueprintFunctionLibrary::GetCrosshairAimTarget(UObject* WorldContextObject, FVector& OutAimTargetLocation, const float TraceDistance)
{
	if (!IsValid(WorldContextObject))
	{
		return;
	}
	
	UWorld* World = WorldContextObject->GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	
	
	const APlayerController* PC = World->GetFirstPlayerController();
	if (!IsValid(PC))
	{
		return;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PC->GetViewportSize(ViewportX, ViewportY);

	FVector CameraLocation;
	FVector CameraDirection;

	const bool bDeprojected = PC->DeprojectScreenPositionToWorld(
		ViewportX * 0.5f,
		ViewportY * 0.5f,
		CameraLocation,
		CameraDirection
	);

	if (!bDeprojected)
	{
		return;
	}

	const FVector TraceStart = CameraLocation;
	const FVector TraceEnd = TraceStart + CameraDirection * TraceDistance;

	FHitResult PawnHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(PC->GetPawn());
	Params.bTraceComplex = true;
	
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	
	const bool bHitPawn = World->LineTraceSingleByObjectType(
		PawnHit,
		TraceStart,
		TraceEnd,
		ObjectParams,
		Params
	);

	if (bHitPawn)
	{
		OutAimTargetLocation = PawnHit.ImpactPoint;
		return;
	}

	FHitResult VisibilityHit;
	const bool bHitVisibility = World->LineTraceSingleByChannel(
		VisibilityHit,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		Params
	);

	OutAimTargetLocation = bHitVisibility ? VisibilityHit.ImpactPoint : TraceEnd;
}

void USoulGameBlueprintFunctionLibrary::SetEffectContextAimTargetLocation(
	FGameplayEffectContextHandle& EffectContextHandle, const FVector_NetQuantize& AimTargetLocation)
{
	if (FSoulGameplayEffectContext* SoulContext =
		static_cast<FSoulGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		SoulContext->SetAimTargetLocation(AimTargetLocation);
	}
}

void USoulGameBlueprintFunctionLibrary::GetEffectContextAimTargetLocation(
	const FGameplayEffectContextHandle& EffectContextHandle, FVector_NetQuantize& AimTargetLocation)
{
	AimTargetLocation = FVector_NetQuantize::ZeroVector;

	if (const FSoulGameplayEffectContext* SoulContext =
		static_cast<const FSoulGameplayEffectContext*>(EffectContextHandle.Get()))
	{
		AimTargetLocation = SoulContext->GetAimTargetLocation();
	}
}

bool USoulGameBlueprintFunctionLibrary::BP_IsRunningClientOnly()
{
	return IsRunningClientOnly();
}
