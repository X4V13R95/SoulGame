// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SoulCore/PickableItem.h"
#include "HunterGameInstance.generated.h"

struct FMatchSettings;

USTRUCT(BlueprintType)
struct FEditableMatchSettings
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 1.f))
	float MatchTimeInSeconds = 600.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float ItemRespawnDelayMinSeconds = 60.f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float ItemRespawnDelayMaxSeconds = 120.f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	int32 PointsLostAfterDeath = 2;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	EPickupPolicy ItemsPickupPolicy{};

	UPROPERTY(BlueprintReadOnly)
	bool bAreSet{};
};

/**
 * 
 */
UCLASS()
class SOULGAME_API UHunterGameInstance : public UGameInstance
{
	GENERATED_BODY()
	
public:
	virtual void Init() override;
	
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
	
	UFUNCTION(BlueprintPure)
	bool GetMatchSettings(FEditableMatchSettings& OutMatchSettings) const;
	
	UFUNCTION(BlueprintCallable)
	void SetMatchSettings (const FEditableMatchSettings& NewMatchSettings);

	FText ReturnToMainMenuReason;
	
	UPROPERTY(BlueprintReadWrite)
	bool bPlayerManuallyReturnToMenu = false;
	
	UPROPERTY(BlueprintReadWrite)
	int32 NumPublicConnections = 100;
	
private:
	FTimerHandle ResetManualReturnToMenuHandle;
	
	UPROPERTY()
	FEditableMatchSettings MatchSettings;
};
