/* Copyright (c) 2025 X4V13R95
* Released under the MIT License.
 */

#pragma once

#include "CoreMinimal.h"
#include "ReplicationGraph.h"
#include "SoulReplicationGraph.generated.h"

UENUM(BlueprintType)
enum class ESoulReplicationRoute : uint8
{
	NotRouted,
	AlwaysRelevant,
	Soul,
	DynamicGrid,
	StaticGrid
};

USTRUCT(BlueprintType)
struct FSoulReplicationRouteDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config)
	TSoftClassPtr<AActor> ObjectClass{};

	UPROPERTY(EditAnywhere, Config)
	ESoulReplicationRoute Route{};
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Soul Game Replication Graph Route Overrides"))
class SOULGAME_API USoulReplicationGraphRouteOverrides : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Route Overrides")
	TArray<FSoulReplicationRouteDefinition> ReplicationGraphRouteOverrides;
};

UCLASS()
class USoulReplicationGraphNode_Souls : public UReplicationGraphNode
{
	GENERATED_BODY()

public:
	// UReplicationGraphNode
	virtual void GatherActorListsForConnection(const FConnectionGatherActorListParameters& Params) override;
	virtual void NotifyAddNetworkActor(const FNewReplicatedActorInfo& Actor) override {}
	virtual bool NotifyRemoveNetworkActor(const FNewReplicatedActorInfo& ActorInfo, bool bWarnIfNotFound = true) override { return false; }
	virtual void NotifyResetAllNetworkActors() override { SoulActorList.Reset(); }
	
	void AddSoulActor(const FNewReplicatedActorInfo& ActorInfo);
	void RemoveSoulActor(const FNewReplicatedActorInfo& ActorInfo);

private:
	FActorRepListRefView SoulActorList;
	
	FActorRepListRefView ReplicationActorList;
};


UCLASS()
class USoulReplicationGraphNode_AlwaysRelevant_ForConnection : public UReplicationGraphNode_AlwaysRelevant_ForConnection
{
	GENERATED_BODY()

public:
	virtual void NotifyAddNetworkActor(const FNewReplicatedActorInfo& Actor) override { }
	virtual bool NotifyRemoveNetworkActor(const FNewReplicatedActorInfo& ActorInfo, bool bWarnIfNotFound=true) override { return false; }
	virtual void NotifyResetAllNetworkActors() override { }

	virtual void GatherActorListsForConnection(const FConnectionGatherActorListParameters& Params) override;

	virtual void LogNode(FReplicationGraphDebugInfo& DebugInfo, const FString& NodeName) const override;

	void OnClientLevelVisibilityAdd(FName LevelName, UWorld* StreamingWorld);
	void OnClientLevelVisibilityRemove(FName LevelName);

	void ResetGameWorldState();

private:
	TArray<FName, TInlineAllocator<64> > AlwaysRelevantStreamingLevelsNeedingReplication;

	bool bInitializedPlayerState = false;
};

UCLASS()
class USoulReplicationGraphNode_PlayerStateFrequencyLimiter : public UReplicationGraphNode
{
	GENERATED_BODY()

	USoulReplicationGraphNode_PlayerStateFrequencyLimiter();

public:
	virtual void NotifyAddNetworkActor(const FNewReplicatedActorInfo& Actor) override { }
	virtual bool NotifyRemoveNetworkActor(const FNewReplicatedActorInfo& ActorInfo, bool bWarnIfNotFound=true) override { return false; }
	virtual bool NotifyActorRenamed(const FRenamedReplicatedActorInfo& Actor, bool bWarnIfNotFound=true) override { return false; }

	virtual void GatherActorListsForConnection(const FConnectionGatherActorListParameters& Params) override;

	virtual void PrepareForReplication() override;

	virtual void LogNode(FReplicationGraphDebugInfo& DebugInfo, const FString& NodeName) const override;

	/** How many actors we want to return to the replication driver per frame. Will not suppress ForceNetUpdate. */
	int32 TargetActorsPerFrame = 2;

private:
	
	TArray<FActorRepListRefView> ReplicationActorLists;
	FActorRepListRefView ForceNetUpdateReplicationActorList;
};

/**
 * 
 */
UCLASS()
class SOULGAME_API USoulReplicationGraph : public UReplicationGraph
{
	GENERATED_BODY()
	
public:
	static constexpr float CellSize = 10000.f;
	static const FVector2D Bias;

    virtual void RouteAddNetworkActorToNodes(const FNewReplicatedActorInfo& ActorInfo, FGlobalActorReplicationInfo& GlobalInfo) override;
    virtual void RouteRemoveNetworkActorToNodes(const FNewReplicatedActorInfo& ActorInfo) override;
	virtual void ResetGameWorldState() override;
	
	void RegisterClassRepRoute(UClass* Class);
	void ForceClassRepRoute(UClass* Class, const ESoulReplicationRoute& ForcedRoute);
	
	ESoulReplicationRoute GetClassDefaultReplicationRoute(UClass* Class);
	
	UPROPERTY()
    TObjectPtr<UReplicationGraphNode_GridSpatialization2D> GridNode = nullptr;

    UPROPERTY()
    TObjectPtr<UReplicationGraphNode_ActorList> AlwaysRelevantNode = nullptr;

	FActorRepListRefView Souls;
	
	TMap<FObjectKey, ESoulReplicationRoute> ClassToRoute;
	TMap<FName, FActorRepListRefView> AlwaysRelevantStreamingLevelActors;
	
protected:
	// UReplicationGraph class
	virtual void InitGlobalActorClassSettings() override;
	virtual void InitGlobalGraphNodes() override;
	virtual void InitConnectionGraphNodes(UNetReplicationGraphConnection* RepGraphConnection) override;
};
