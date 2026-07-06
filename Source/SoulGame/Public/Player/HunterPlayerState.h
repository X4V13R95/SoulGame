// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "SoulCore/Soul.h"
#include "HunterPlayerState.generated.h"

class AHunterCharacter;

USTRUCT(BlueprintType)
struct FCapturedSoulCount
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ESoulState SoulState{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Count{};
};

USTRUCT(BlueprintType)
struct FPlayerScoreData
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString PlayerName;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 TotalPoints{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FCapturedSoulCount> CapturedSouls{};

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 Deaths{};
};


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerScoreChangedSignature, const FPlayerScoreData&, NewScoreData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRespawnTimeUpdatedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReadyToPlayReplicated, const bool, bReady);
/**
 * 
 */
UCLASS()
class SOULGAME_API AHunterPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	DECLARE_EVENT_OneParam(AHunterPlayerState, FOnAssignedMannyColorReplicatedSignature, const FLinearColor&);
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	
	void AddSoul(ESoulState State, int32 Delta = 1);
	void PlayerDead();

	virtual void OnRep_PlayerName() override;
	
	FORCEINLINE const FTransform& GetLastValidTransformForRespawn() const { return LastValidTransformForRespawn; }
	FORCEINLINE void SetLastValidTransformForRespawn(const FTransform& NewTransform) { LastValidTransformForRespawn = NewTransform; }
	FORCEINLINE float GetRespawnAvailableAtServerTime() const { return RespawnAvailableAtServerTime; }

	UFUNCTION(BlueprintPure)
	FORCEINLINE bool GetIsReadyToPlay() const { return bReadyToPlay; }
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE void GetPlayerScore(FPlayerScoreData& CurrentPlayerScore) const { CurrentPlayerScore = PlayerScore; }

	UFUNCTION(BlueprintPure)
	FORCEINLINE TSubclassOf<AHunterCharacter> GetAvatarClass() const { return AvatarClass; }
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE FLinearColor GetAssignedMannyColor() const { return AssignedMannyColor; }
	
	FORCEINLINE bool GetAssignedMannyColorReplicated() const { return bAssignedMannyColorReplicated; }

	FOnAssignedMannyColorReplicatedSignature& OnAssignedMannyColorReplicated() { return OnAssignedMannyColorReplicatedEvent; }
	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetAvatarClass(const TSubclassOf<AHunterCharacter>& NewAvatarClass);
	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly)
	void SetMannyColor(const FLinearColor& MannyColorToAssign);
	
	void SetReadyToPlay(const bool bInReadyToPlay);
	
	UPROPERTY(BlueprintAssignable)
	FOnPlayerScoreChangedSignature OnPlayerScoreChanged;
	
	UPROPERTY(BlueprintAssignable)
	FOnRespawnTimeUpdatedSignature OnRespawnTimeUpdated;
	
	UPROPERTY(BlueprintAssignable)
	FOnReadyToPlayReplicated OnReadyToPlayReplicated;

protected:
	virtual void CopyProperties(APlayerState* PlayerState) override;
	
private:
	UFUNCTION()
	void OnRep_PlayerScore() const;
	
	UFUNCTION()
	void OnRep_ReadyToPlay();
	
	UFUNCTION()
	void OnRep_AssignedMannyColor();
	
	UFUNCTION()
	void OnRep_RespawnAvailableAtServerTime() const;
	
	void StartRespawnTimer();
	
	UPROPERTY(ReplicatedUsing = OnRep_PlayerScore)
	FPlayerScoreData PlayerScore;

	FTransform LastValidTransformForRespawn;
	
	UPROPERTY(ReplicatedUsing = OnRep_RespawnAvailableAtServerTime)
	float RespawnAvailableAtServerTime = -1.f;
	
	UPROPERTY(Replicated)
	TSubclassOf<AHunterCharacter> AvatarClass;
	
	UPROPERTY(ReplicatedUsing=OnRep_ReadyToPlay)
	bool bReadyToPlay;
	
	UPROPERTY(ReplicatedUsing = OnRep_AssignedMannyColor)
	FLinearColor AssignedMannyColor = FLinearColor(0, 0, 0);
	
	bool bAssignedMannyColorReplicated = false;

	FOnAssignedMannyColorReplicatedSignature OnAssignedMannyColorReplicatedEvent;
};
