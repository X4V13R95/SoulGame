// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "HunterGameState.generated.h"

struct FPlayerScoreData;
enum class EPickupPolicy : uint8;
DECLARE_LOG_CATEGORY_EXTERN(LogHunterGameState, Log, All);

USTRUCT(BlueprintType)
struct FMatchSettings
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	TMap<FName, FText> MatchStateNameToDisplayText{};
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float PreMatchTimeInSeconds = 15.f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 1.f))
	float MatchTimeInSeconds = 600.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float PostMatchTimeInSeconds = 5.f;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float ItemRespawnDelayMinSeconds = 60.f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, meta = (ClampMin = 0.f))
	float ItemRespawnDelayMaxSeconds = 120.f;
	
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	int32 PointsLostAfterDeath = 2;

	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly)
	EPickupPolicy ItemsPickupPolicy{};
};

USTRUCT(BlueprintType)
struct FPlayerInfo
{
	GENERATED_BODY()
	
	UPROPERTY(BlueprintReadOnly)
	FString PlayerName{};
	
	UPROPERTY(BlueprintReadOnly)
	int32 PlayerId{};

	UPROPERTY(BlueprintReadOnly)
	bool bIsReady{};
	
	bool operator==(const FPlayerInfo& Other) const
	{
		return PlayerId == Other.PlayerId;
	}
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameTimerStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGameTimerStopped);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMatchStateChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameTimerPausedChanged, bool, bIsPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlayerAdded, const FString&, PlayerName, const int32, PlayerId, const bool, bIsReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPlayerRemoved, const FString&, PlayerName, const int32, PlayerId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnConnectedPlayersReplicated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPlayerReadyStatusChanged, const FString&, PlayerName, const int32, PlayerId, const bool, bIsReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCanToggleReadyStatusChanged, const bool, bCanBeToggled);

/**
 * GameState owning a server-authoritative, client-synchronized game timer.
 *
 * Design:
 * - The server sets an absolute EndTime timestamp using ServerWorldTimeSeconds.
 * - Clients compute RemainingTime = EndTime - GetServerWorldTimeSeconds().
 * - Only timestamps and state are replicated (never ticking values).
 *
 * This guarantees:
 * - No drift between clients
 * - No bandwidth waste
 * - Stable UI timers even under latency
 */
UCLASS()
class SOULGAME_API AHunterGameState : public AGameState
{
	GENERATED_BODY()

public:
	AHunterGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_MatchState() override;

	/** Get match settings */
	UFUNCTION(BlueprintPure, Category = "Match Settings")
	FORCEINLINE FMatchSettings GetMatchSettings() const { return MatchSettings; }

	void SetMatchSettings(const FMatchSettings& NewMatchSettings);
	
	/** Starts or restarts the countdown timer (server only). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Game Timer")
	void StartGameTimer(float InDurationSeconds);

	/** Stops and resets the timer (server only). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Game Timer")
	void StopGameTimer();

	/** Pauses or resumes the timer (server only). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Game Timer")
	void SetGameTimerPaused(bool bPause);

	/** Returns true if the timer is active (running or paused). */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	bool IsGameTimerActive() const { return bTimerActive; }

	/** Returns true if the timer is currently paused. */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	bool IsGameTimerPaused() const { return bTimerPaused; }

	/** Initial timer duration set at start. */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	float GetGameTimerDuration() const { return TimerDurationSeconds; }

	/** Remaining seconds (clamped to >= 0). */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	float GetGameTimerRemainingSeconds() const;

	/** Elapsed seconds since start (clamped to 0...Duration). */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	float GetGameTimerElapsedSeconds() const;

	/**
	 * Normalized progress [0..1]
	 * 0 = just started, 1 = finished.
	 * Returns 0 if timer is not active.
	 */
	UFUNCTION(BlueprintPure, Category="Game Timer")
	float GetGameTimerProgress01() const;
	
	UFUNCTION()
	void OnRep_ConnectedPlayers(const TArray<FPlayerInfo>& Old);
	
	UFUNCTION()
	void OnRep_CanToggleReadyStatus();
	
	UFUNCTION(NetMulticast, Reliable)
	void BroadcastPlayerReadyStatusChanged(const FString& PlayerName, const int32 PlayerId, bool bIsReady);
	
	void SetupMatchSettings();

	/** Events intended for HUD / UI reactions. */
	UPROPERTY(BlueprintAssignable, Category="Game Timer")
	FOnGameTimerStarted OnGameTimerStarted;

	UPROPERTY(BlueprintAssignable, Category="Game Timer")
	FOnGameTimerStopped OnGameTimerStopped;

	UPROPERTY(BlueprintAssignable, Category="Game Timer")
	FOnGameTimerPausedChanged OnGameTimerPausedChanged;

	UPROPERTY(BlueprintAssignable, Category="Match State")
	FOnMatchStateChanged OnMatchStateChanged;
	
	UPROPERTY(BlueprintAssignable, Category="Player Array")
	FOnPlayerAdded OnPlayerAdded;
	
	UPROPERTY(BlueprintAssignable, Category="Player Array")
	FOnPlayerRemoved OnPlayerRemoved;
	
	UPROPERTY(BlueprintAssignable, Category="Player Array")
	FOnConnectedPlayersReplicated OnConnectedPlayersReplicated;
	
	UPROPERTY(BlueprintAssignable, Category="Player Ready State")
	FOnPlayerReadyStatusChanged OnPlayerReadyStatusChanged;
	
	UPROPERTY(BlueprintAssignable, Category="Player Ready State")
	FOnCanToggleReadyStatusChanged OnCanToggleReadyStatusChanged;
	
	UPROPERTY(ReplicatedUsing=OnRep_ConnectedPlayers, BlueprintReadOnly)
	TArray<FPlayerInfo> ConnectedPlayers;
	
	UPROPERTY(ReplicatedUsing=OnRep_CanToggleReadyStatus, BlueprintReadOnly)
	bool bCanToggleReadyStatus = false;
	
protected:
	virtual void BeginPlay() override;
	
	/** Absolute server timestamp (ServerWorldTimeSeconds) when the timer ends. */
	UPROPERTY(ReplicatedUsing=OnRep_TimerEndTimeServer)
	float TimerEndTimeServer;

	/** Absolute server timestamp when the timer started (used for elapsed calculations). */
	UPROPERTY(Replicated)
	float TimerStartTimeServer;

	/** Initial duration of the timer. */
	UPROPERTY(Replicated)
	float TimerDurationSeconds;

	/** True if the timer is active (running or paused). */
	UPROPERTY(ReplicatedUsing=OnRep_TimerFlags)
	bool bTimerActive;

	/** True if the timer is currently paused. */
	UPROPERTY(ReplicatedUsing=OnRep_TimerFlags)
	bool bTimerPaused;

	/** Remaining seconds captured at the moment the timer was paused. */
	UPROPERTY(Replicated)
	float PausedRemainingSeconds;
	
	/** Replication callback for EndTime changes. */
	UFUNCTION()
	void OnRep_TimerEndTimeServer();

	/** Replication callback for Active / Paused flags. */
	UFUNCTION()
	void OnRep_TimerFlags();

private:
	void HandleGameTimerFinished();
	
	/** Utility: warns if a server-only function is called on a client. */
	void WarnNotAuthoritativeCall(const TCHAR* FuncName) const;

	/** Returns the authoritative server time (or client-synchronized estimate). */
	float GetNowServerTime() const;

	float GetLocalRoundTripTimeSeconds() const;

	UFUNCTION(NetMulticast, Reliable)
	void BroadcastTimerChanged(bool bStarted);
	
	FTimerHandle GameTimerEndHandle;
	
	UPROPERTY(EditDefaultsOnly)
	FMatchSettings MatchSettings;
};
