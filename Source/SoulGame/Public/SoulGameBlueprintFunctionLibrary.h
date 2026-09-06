/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Player/HunterPlayerState.h"
#include "SoulGameBlueprintFunctionLibrary.generated.h"

class AHunterPlayerState;
struct FDialogueContext;
class UDialogueWave;
struct FSessionPropertyKeyPair;
struct FEditableMatchSettings;
class USoulGameUILayer;
struct FGameplayAbilitySpecHandle;
struct FGameplayAbilitySpec;
class UNiagaraSystem;
struct FGameplayEffectSpecHandle;
struct FGameplayEffectContextHandle;
class UGameplayEffect;
struct FNiagaraSystemParamsConfig;
class UNiagaraComponent;
class UAbilityListenerObject;
class UAttributeListenerObject;
struct FGameplayAttribute;
class ISoul;
struct FGameplayTagContainer;
class UGameplayAbility;
struct FGameplayTag;
class UAbilitySystemComponent;
class UCommonButtonBase;
/**
 * 
 */

DECLARE_LOG_CATEGORY_EXTERN(LogSoulGameBlueprintFunctionLibrary, Log, All);

UCLASS()
class SOULGAME_API USoulGameBlueprintFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetActiveAbilities(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& TagFilter, TArray<UGameplayAbility*>& ActiveAbilities);

	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static bool CanPerceiveSoul(AActor* SoulToPerceive, AActor* Viewer);

	UFUNCTION(BlueprintCallable, Category = "SoulGameFunctionLibrary")
	static void ToggleAbilities(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& AbilitiesToToggleTagsFilter);

	UFUNCTION(BlueprintCallable, Category = "SoulGameFunctionLibrary")
	static void CancelAbilities(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTagContainer& AbilitiesToCancelTagsFilter);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetGameplayAttributeFromTag(const UAbilitySystemComponent* AbilitySystem, const FGameplayTag AttributeTag, FGameplayAttribute& Attribute);

	UFUNCTION(BlueprintCallable, Category = "SoulGameFunctionLibrary", meta = (DefaultToSelf = "Outer"))
	static UAttributeListenerObject* CreateAttributeListener(UObject* Outer, UAbilitySystemComponent* AbilitySystem);

	UFUNCTION(BlueprintCallable, Category = "SoulGameFunctionLibrary", meta = (DefaultToSelf = "Outer"))
	static UAbilityListenerObject* CreateAbilityListener(UObject* Outer, UAbilitySystemComponent* AbilitySystem);

	UFUNCTION(BlueprintCallable, Category = "SoulGameFunctionLibrary")
	static void ApplyNiagaraSystemToComponent(UNiagaraComponent* TargetComponent, UNiagaraSystem* SystemToUse);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetAllGrantedAbilitiesTags(
	const UAbilitySystemComponent* AbilitySystem,
	FGameplayTagContainer& AbilitiesTags);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static bool CanApplyAttributeModifiers(const UAbilitySystemComponent* AbilitySystem,
    	 const FGameplayEffectSpecHandle& SpecHandle, const float Level, const FGameplayEffectContextHandle& EffectContext);

	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static float GetTotalRemainingForAbility(const FGameplayTag AbilityTag, const AController* RequestingPlayer);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Conversion")
	static FText GetFormattedTimer(float Seconds);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static UGameplayAbility* GetAbilityFromTag(UAbilitySystemComponent* AbilitySystem, const FGameplayTag AbilityTag);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static float GetRemainingRespawnTimer(const AController* Player);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetActivatableAbilitiesWithClass(UAbilitySystemComponent* AbilitySystem, TSubclassOf<UGameplayAbility> AbilityClass,FGameplayTagContainer& AbilitiesTags);

	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetAbilityClassFromSpec(const FGameplayAbilitySpec& AbilitySpec, TSubclassOf<UGameplayAbility>& AbilityClass);
	
	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary")
	static UGameplayAbility* GetAbilityFromSpec(const FGameplayAbilitySpec& AbilitySpec);
	
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "SoulGameFunctionLibrary")
	static void GetAbilitySpecFromTag(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayTag AbilityTag, FGameplayAbilitySpecHandle& OutAbilitySpec);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary")
	static TArray<FCapturedSoulCount> NormalizeAndOrderBySoulState(const TArray<FCapturedSoulCount>& InArray);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary", meta=(WorldContext="WorldContextObject"))
	static void GetTop3AvatarClasses(const UObject* WorldContextObject,
	AHunterPlayerState*& FirstPlacePlayer, AHunterPlayerState*& SecondPlacePlayer,
	AHunterPlayerState*& ThirdPlacePlayer);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary", meta=(WorldContext="WorldContextObject"))
	static void GetAllPlayerScores(const UObject* WorldContextObject, TArray<FPlayerScoreData>& PlayerScores);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|ReplicationGraph")
	static float ReplicationGraphCellSize();

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|ReplicationGraph")
	static FVector2D ReplicationGraphGridBias();
	
	UFUNCTION(BlueprintCallable, Category="SoulGameFunctionLibrary|ReplicationGraph|Debug", meta=(WorldContext="WorldContextObject"))
	static void DrawReplicationGraphDebugGrid(const UObject* WorldContextObject, const float DrawTime, UPARAM(meta=(DisplayName="Grid Draw Height")) const float GridZ, const float CellSize, const FVector2D& SpatialBias);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Animation", meta = (AdvancedDisplay = "MinForwardDistanceFromShoulder, HeightOffsetWhenBehind, MaxArmLength, MinArmLength, JointOutwardOffset, JointForwardOffset, JointUpOffset, UnderChinForwardOffset, UnderChinUpOffset, UnderChinSideOffset"))
	static void ClampSpellCastTargetAroundShoulder(
		const FVector& DesiredTarget,
		const FVector& ShoulderLocation,
		const FRotator& RootRotation,
		bool bIsRightHand,
		FVector& OutHandTargetLocation,
		FVector& OutJointTargetLocation,
		float MinForwardDistanceFromShoulder = 20.f,
		float HeightOffsetWhenBehind = 30.f,
		float MaxArmLength = 75.f,
		float MinArmLength = 0.f,
		float JointOutwardOffset = 35.f,
		float JointForwardOffset = 5.f,
		float JointUpOffset = 0.f,
		float UnderChinForwardOffset = 20.f,
		float UnderChinUpOffset = 35.f,
		float UnderChinSideOffset = 10.f
	);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|SessionSettings", meta=(WorldContext="WorldContextObject", AdvancedDisplay="DedicatedServerLocation"))
	static void MakeSessionExtraSettings(const UObject* WorldContextObject, const FString DedicatedServerLocation, TArray<FSessionPropertyKeyPair>& ExtraSettings);

	UFUNCTION(BlueprintPure, Category = "SoulGameFunctionLibrary|SessionSettings")
	static void MakeSessionSearchSettings(
		TArray<FSessionsSearchSetting>& SearchSettings);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|SessionSettings", meta=(WorldContext="WorldContextObject"))
	static int32 GetNumPublicConnectionsFromCommandline(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Conversion")
	static float ConvertTimeStringToSeconds(const FString& InTime, bool& bSuccess);

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Conversion")
	static int32 StringToInt(const FString& InString, bool& bSuccess);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|UI Utils", meta = (WorldContext="WorldContextObject"), BlueprintCosmetic)
	static USoulGameUILayer* GetLocalUILayer(const UObject* WorldContextObject);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|UI Utils")
	static FVector2D GetWidgetViewportPosition(UWidget* Widget);
	
	UFUNCTION(BlueprintPure, meta=(DisplayName = "To String (EditableMatchSettings)", CompactNodeTitle = "->", BlueprintAutocast), Category="Utilities|MatchSettings")
	static FString Conv_MatchSettingsToString(const FEditableMatchSettings& InMatchSettings);

	UFUNCTION(BlueprintPure, meta=(DisplayName = "To String (SessionPropertyKeyPair)", CompactNodeTitle = "->", BlueprintAutocast), Category="SoulGameFunctionLibrary|Conversions")
	static FString Conv_SessionSettingsArrayToString(const TArray<FSessionPropertyKeyPair>& InSettings);
	
	UFUNCTION(BlueprintPure,
	meta = (
		DisplayName = "To Vector Net Quantize",
		CompactNodeTitle = "->",
		BlueprintAutocast
	),
	Category = "SoulGameFunctionLibrary|Conversions")
	static FVector_NetQuantize Conv_VectorToVectorNetQuantize(const FVector& InVector);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|SaveGameSlotsStrings")
	static FString GetSettingsSaveSlotName();
	
	UFUNCTION(BlueprintCallable, Category="SoulGameFunctionLibrary|Utils")
	static void ReturnToMainMenuWithTextReason(APlayerController* InController, const FText& ReturnReason);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Subtitles")
	static float GetDialogueWaveDurationForContext(const UDialogueWave* DialogueWave, const FDialogueContext& DialogueContext);
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Conditions")
	static bool IsShippingBuild();
	
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Shaders")
	static int32 GetRemainingShaderPrecompile();

	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Shaders")
	static bool AreShaderPrecompileComplete();
	
	UFUNCTION(BlueprintPure, Category = "SoulGame|Spell", BlueprintCosmetic, meta = (WorldContext="WorldContextObject", AdvancedDisplay="TraceDistance", ReturnDisplayName = "bSuccess"))
	static void GetCrosshairAimTarget(UObject* WorldContextObject, FVector& OutAimTargetLocation, const float TraceDistance = 10000.f);
	
	UFUNCTION(BlueprintCallable, Category = "SoulGame|AbilitySystem")
	static void SetEffectContextAimTargetLocation(
		UPARAM(ref) FGameplayEffectContextHandle& EffectContextHandle,
		const FVector_NetQuantize& AimTargetLocation);

	UFUNCTION(BlueprintPure, Category = "SoulGame|AbilitySystem")
	static void GetEffectContextAimTargetLocation(
		const FGameplayEffectContextHandle& EffectContextHandle,
		FVector_NetQuantize& AimTargetLocation);
		
	/**
	 * Check to see if this executable was launched as a client only game process that should not load server data.
	 * This will be true for packaged builds with a Client target type which will define WITH_SERVER_CODE=0.
	 * An editor build can be launched with -clientonly to set this to true, but it will be false during single process PlayInEditor mode.
	 * This function should not be used for gameplay or networking purposes, check for NM_Client instead.
	 */
	UFUNCTION(BlueprintPure, Category="SoulGameFunctionLibrary|Conditions", DisplayName="Is Running Client Only")
	static bool BP_IsRunningClientOnly();
};
