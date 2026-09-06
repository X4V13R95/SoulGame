// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#pragma once

#include "CoreMinimal.h"
#include "HunterGameState.h"
#include "GameFramework/GameMode.h"
#include "HunterGameMode.generated.h"

class AHunterPlayerState;
DECLARE_LOG_CATEGORY_EXTERN(LogHunterGameMode, Log, All);

/**
 * 
 */
UCLASS()
class SOULGAME_API AHunterGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	AHunterGameMode();
	virtual void PreInitializeComponents() override;
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* ExitingController) override;
	
	virtual void HandleSeamlessTravelPlayer(AController*& C) override;
	
	virtual bool ReadyToStartMatch_Implementation() override;
	virtual bool ReadyToEndMatch_Implementation() override;
	
	//Respawn the player at his last valid transform after RespawnDelaySeconds
	UFUNCTION(BlueprintCallable)
	void ScheduleRespawn(AController* PlayerToRespawn);

	//Respawn the player at his last valid transform
	UFUNCTION(BlueprintCallable)
	void Respawn(AController* PlayerToRespawn);

	UFUNCTION(BlueprintCallable)
	void LeaveMap(const bool bTravelAbsolute = false);
	
	bool GetCommandlineMatchSettings(FMatchSettings& CommandlineSettings) const;
	
	void SpawnAllItems() const;
	void ActivateTraps() const;
	void ActivatePortals() const;
	
	void SetPlayerReady(AController* Controller, bool bReady);
	
	FORCEINLINE float GetRespawnDelaySeconds() const { return RespawnDelaySeconds; }
	FORCEINLINE int32 GetNumPublicConnectionsFromCommandline() const { return NumPublicConnectionsFromCommmandline; }
	FORCEINLINE FMatchSettings GetMatchSettings() const { return MatchSettings; }
	
	UFUNCTION(BlueprintPure)
	FORCEINLINE FString GetServerLocationFromCommandLine() const { return ServerLocation; }
	
protected:
	virtual void HandleMatchHasStarted() override;
	virtual void HandleMatchIsWaitingToStart() override;
	virtual void HandleMatchHasEnded() override;
	virtual void HandleLeavingMap() override;
	
	bool CanModifyPlayerReadyCount(const AHunterPlayerState* PlayerState, const bool bReady) const;
	
	UFUNCTION(BlueprintNativeEvent)
	void HandleMatchTimerStopped();
	
	UPROPERTY(EditDefaultsOnly)
	bool bTravelToMainMenuAfterMatch;

	UPROPERTY(EditDefaultsOnly)
	//Do not override match settings defined by the user but use the ones defines in the blueprint.
	bool bUseUserDefinedMatchSettingsIfAvailable;
	
	//Allows command-line arguments to override match settings on dedicated servers.
	UPROPERTY(EditDefaultsOnly)
	bool bDedicatedServerOverrideMatchSettingsFromCommandLine;
	
	// If true, the last remaining player is returned to the main menu even while the match is still in the WaitingToStart state.
	UPROPERTY(EditDefaultsOnly)
	bool bDisconnectLastPlayerEvenIfWeAreWaitingToStart;
	
	/**
	 * Controls match start behavior based on player readiness.
	 *
	 * - The countdown starts when at least one player is ready.
	 * - The countdown is stopped and reset when no players are ready.
	 * - The match starts immediately when all connected players are ready.
	 *
	 * When disabled, the match start countdown runs normally regardless of player readiness.
	 */
	UPROPERTY(EditDefaultsOnly)
	bool bUseReadySystemForMatchStart;
	
	UPROPERTY(EditDefaultsOnly, meta = (EditCondition = "!bTravelToMainMenuAfterMatch", EditConditionHides))
	TSoftObjectPtr<UWorld> LevelToTravelAfterLeaveMap;
	
	TSoftObjectPtr<UWorld> DefaultLobbyLevel;
	
	UPROPERTY(EditDefaultsOnly, Category="Respawn")
	float RespawnDelaySeconds = 2.5f;
	
private:
	void DedicatedServerParseMatchSettingsFromCommandLine();
	
	UFUNCTION(BlueprintPure = false)
	void RemainingPlayersReturnToMenuWithMessage(const FText& InMessage) const;
	
	void TryStartPreMatchTimer();
	void LogExitingPlayerName(AController* ExitingController) const;
	void SetCanToggleReadyStatus(bool bCanToggle) const;
	
	template<typename TValueType>
	void LogCommandLineOverride(const TCHAR* SettingName, const TValueType& Value);
	
	bool AreAllPlayersReady() const;
	
	TWeakObjectPtr<AHunterGameState> HunterGameState;
	
	FMatchSettings MatchSettings;
	FMatchSettings CommandLineMatchSettings;
	
	bool bCommandlineMatchSettingsSet = false;
	bool bAbsolute = false;
	
	int32 NumPublicConnectionsFromCommmandline;
	
	int32 NumPlayersReady;
	
	FString ServerLocation;
};
