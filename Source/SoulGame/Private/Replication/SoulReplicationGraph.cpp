/* Copyright (c) 2025 X4V13R95
 * Released under the MIT License.
 */

#include "Replication/SoulReplicationGraph.h"

#include "EngineUtils.h"
#include "SoulGameBlueprintFunctionLibrary.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerState.h"
#include "SoulCore/Soul.h"

const FVector2D USoulReplicationGraph::Bias(-5000.f, -5000.f);

void USoulReplicationGraphNode_Souls::AddSoulActor(const FNewReplicatedActorInfo& ActorInfo)
{
	if (ActorInfo.Actor)
	{
		SoulActorList.ConditionalAdd(ActorInfo.Actor);
	}
}

void USoulReplicationGraphNode_Souls::RemoveSoulActor(const FNewReplicatedActorInfo& ActorInfo)
{
	if (ActorInfo.Actor)
	{
		SoulActorList.RemoveFast(ActorInfo.Actor);
	}
}

void USoulReplicationGraphNode_AlwaysRelevant_ForConnection::ResetGameWorldState()
{
	ReplicationActorList.Reset();
	AlwaysRelevantStreamingLevelsNeedingReplication.Empty();
}

void USoulReplicationGraphNode_AlwaysRelevant_ForConnection::GatherActorListsForConnection(const FConnectionGatherActorListParameters& Params)
{
	USoulReplicationGraph* SoulReplicationGraph = CastChecked<USoulReplicationGraph>(GetOuter());

	ReplicationActorList.Reset();

	for (const FNetViewer& CurViewer : Params.Viewers)
	{
		ReplicationActorList.ConditionalAdd(CurViewer.InViewer);
		ReplicationActorList.ConditionalAdd(CurViewer.ViewTarget);

		if (APlayerController* PC = Cast<APlayerController>(CurViewer.InViewer))
		{
			// Replicate the owning PlayerState only every other frame.
			// The connection index is used to stagger updates across clients,
			// reducing bandwidth spikes while ensuring each connection still
			// receives frequent updates for its own PlayerState.
			const bool bReplicatePS = (Params.ConnectionManager.ConnectionOrderNum % 2) == (Params.ReplicationFrameNum % 2);
			if (bReplicatePS)
			{
				// Always replicate the owning PlayerState through this node.
				// Remote PlayerStates are handled separately by
				// USoulReplicationGraphNode_PlayerStateFrequencyLimiter.
				if (APlayerState* PS = PC->PlayerState)
				{
					if (!bInitializedPlayerState)
					{
						bInitializedPlayerState = true;
						// Override the default replication period for the owning
						// PlayerState so it can be considered every frame once
						// it enters the replication graph.
						FConnectionReplicationActorInfo& ConnectionActorInfo = Params.ConnectionManager.ActorInfoMap.FindOrAdd(PS);
						ConnectionActorInfo.ReplicationPeriodFrame = 1;
					}

					ReplicationActorList.ConditionalAdd(PS);
				}
			}

			FCachedAlwaysRelevantActorInfo& LastData = PastRelevantActorMap.FindOrAdd(CurViewer.Connection);

			if (ACharacter* Pawn = Cast<ACharacter>(PC->GetPawn()))
			{
				UpdateCachedRelevantActor(Params, Pawn, LastData.LastViewer);

				if (Pawn != CurViewer.ViewTarget)
				{
					ReplicationActorList.ConditionalAdd(Pawn);
				}
			}

			if (ACharacter* ViewTargetPawn = Cast<ACharacter>(CurViewer.ViewTarget))
			{
				UpdateCachedRelevantActor(Params, ViewTargetPawn, LastData.LastViewTarget);
			}
		}
	}

	CleanupCachedRelevantActors(PastRelevantActorMap);

	// Gather always-relevant actors that belong to streaming levels visible to this connection.
	// Each connection tracks the streaming levels it has reported as visible, and only receives
	// the always-relevant actor lists associated with those levels.
	FPerConnectionActorInfoMap& ConnectionActorInfoMap = Params.ConnectionManager.ActorInfoMap;
	
	TMap<FName, FActorRepListRefView>& AlwaysRelevantStreamingLevelActors = SoulReplicationGraph->AlwaysRelevantStreamingLevelActors;

	for (int32 Idx=AlwaysRelevantStreamingLevelsNeedingReplication.Num()-1; Idx >= 0; --Idx)
	{
		const FName& StreamingLevel = AlwaysRelevantStreamingLevelsNeedingReplication[Idx];

		FActorRepListRefView* Ptr = AlwaysRelevantStreamingLevelActors.Find(StreamingLevel);
		if (Ptr == nullptr)
		{
			UE_LOG(LogReplicationGraph, Log, TEXT("CLIENTSTREAMING Removing %s from AlwaysRelevantStreamingLevelActors because FActorRepListRefView is null. %s "), *StreamingLevel.ToString(),  *Params.ConnectionManager.GetName());
			AlwaysRelevantStreamingLevelsNeedingReplication.RemoveAtSwap(Idx, EAllowShrinking::No);
			continue;
		}

		FActorRepListRefView& RepList = *Ptr;

		if (RepList.Num() > 0)
		{
			bool bAllDormant = true;
			for (FActorRepListType Actor : RepList)
			{
				FConnectionReplicationActorInfo& ConnectionActorInfo = ConnectionActorInfoMap.FindOrAdd(Actor);
				if (ConnectionActorInfo.bDormantOnConnection == false)
				{
					bAllDormant = false;
					break;
				}
			}

			if (bAllDormant)
			{
				UE_LOG(LogReplicationGraph, Log, TEXT("CLIENTSTREAMING All AlwaysRelevant Actors Dormant on StreamingLevel %s for %s. Removing list."), *StreamingLevel.ToString(), *Params.ConnectionManager.GetName());
				AlwaysRelevantStreamingLevelsNeedingReplication.RemoveAtSwap(Idx, EAllowShrinking::No);
			}
			else
			{
				UE_LOG(LogReplicationGraph, Log, TEXT("CLIENTSTREAMING Adding always Actors on StreamingLevel %s for %s because it has at least one non dormant actor"), *StreamingLevel.ToString(), *Params.ConnectionManager.GetName());
				Params.OutGatheredReplicationLists.AddReplicationActorList(RepList);
			}
		}
		else
		{
			UE_LOG(LogReplicationGraph, Warning, TEXT("USoulReplicationGraphNode_AlwaysRelevant_ForConnection::GatherActorListsForConnection - empty RepList %s"), *Params.ConnectionManager.GetName());
		}

	}

	Params.OutGatheredReplicationLists.AddReplicationActorList(ReplicationActorList);
}

void USoulReplicationGraphNode_AlwaysRelevant_ForConnection::OnClientLevelVisibilityAdd(FName LevelName, UWorld* StreamingWorld)
{
	UE_LOG(LogReplicationGraph, Display, TEXT("CLIENTSTREAMING ::OnClientLevelVisibilityAdd - %s"), *LevelName.ToString());
	AlwaysRelevantStreamingLevelsNeedingReplication.Add(LevelName);
}

void USoulReplicationGraphNode_AlwaysRelevant_ForConnection::OnClientLevelVisibilityRemove(FName LevelName)
{
	UE_LOG(LogReplicationGraph, Display, TEXT("CLIENTSTREAMING ::OnClientLevelVisibilityRemove - %s"), *LevelName.ToString());
	AlwaysRelevantStreamingLevelsNeedingReplication.Remove(LevelName);
}

void USoulReplicationGraphNode_AlwaysRelevant_ForConnection::LogNode(FReplicationGraphDebugInfo& DebugInfo, const FString& NodeName) const
{
	DebugInfo.Log(NodeName);
	DebugInfo.PushIndent();
	LogActorRepList(DebugInfo, NodeName, ReplicationActorList);

	for (const FName& LevelName : AlwaysRelevantStreamingLevelsNeedingReplication)
	{
		USoulReplicationGraph* SoulReplicationGraph = CastChecked<USoulReplicationGraph>(GetOuter());
		if (FActorRepListRefView* RepList = SoulReplicationGraph->AlwaysRelevantStreamingLevelActors.Find(LevelName))
		{
			LogActorRepList(DebugInfo, FString::Printf(TEXT("AlwaysRelevant StreamingLevel List: %s"), *LevelName.ToString()), *RepList);
		}
	}

	DebugInfo.PopIndent();
}

USoulReplicationGraphNode_PlayerStateFrequencyLimiter::USoulReplicationGraphNode_PlayerStateFrequencyLimiter()
{
	bRequiresPrepareForReplicationCall = true;
}

void USoulReplicationGraphNode_PlayerStateFrequencyLimiter::PrepareForReplication()
{
	ReplicationActorLists.Reset();
	ForceNetUpdateReplicationActorList.Reset();

	ReplicationActorLists.AddDefaulted();
	FActorRepListRefView* CurrentList = &ReplicationActorLists[0];
	
	for (TActorIterator<APlayerState> It(GetWorld()); It; ++It)
	{
		APlayerState* PS = *It;
		if (IsActorValidForReplicationGather(PS) == false)
		{
			continue;
		}

		if (CurrentList->Num() >= TargetActorsPerFrame)
		{
			ReplicationActorLists.AddDefaulted();
			CurrentList = &ReplicationActorLists.Last(); 
		}
		
		CurrentList->Add(PS);
	}	
}

void USoulReplicationGraphNode_PlayerStateFrequencyLimiter::GatherActorListsForConnection(const FConnectionGatherActorListParameters& Params)
{
	const int32 ListIdx = Params.ReplicationFrameNum % ReplicationActorLists.Num();
	Params.OutGatheredReplicationLists.AddReplicationActorList(ReplicationActorLists[ListIdx]);

	if (ForceNetUpdateReplicationActorList.Num() > 0)
	{
		Params.OutGatheredReplicationLists.AddReplicationActorList(ForceNetUpdateReplicationActorList);
	}	
}

void USoulReplicationGraphNode_PlayerStateFrequencyLimiter::LogNode(FReplicationGraphDebugInfo& DebugInfo, const FString& NodeName) const
{
	DebugInfo.Log(NodeName);
	DebugInfo.PushIndent();	

	int32 i=0;
	for (const FActorRepListRefView& List : ReplicationActorLists)
	{
		LogActorRepList(DebugInfo, FString::Printf(TEXT("Bucket[%d]"), i++), List);
	}

	DebugInfo.PopIndent();
}

void USoulReplicationGraph::InitGlobalActorClassSettings()
{
	Super::InitGlobalActorClassSettings();
	
	const USoulReplicationGraphRouteOverrides* Settings = GetDefault<USoulReplicationGraphRouteOverrides>();
	
	GlobalActorReplicationInfoMap.SetInitClassInfoFunc(
		[this, Settings](UClass* Class, FClassReplicationInfo& Info) -> bool
		{
			AActor* CDO = Class ? Class->GetDefaultObject<AActor>() : nullptr;
			if (!CDO || !CDO->GetIsReplicated())
			{
				return false;
			}
			
			RegisterClassRepRoute(Class);

			const FSoulReplicationRouteDefinition* Override =
			Settings->ReplicationGraphRouteOverrides.FindByPredicate(
				[Class](const FSoulReplicationRouteDefinition& Item)
				{
					return Item.ObjectClass.Get() == Class;
				});
			
			if (Override)
			{
				ForceClassRepRoute(Override->ObjectClass.Get(), Override->Route);
			}
			
			
			Info.SetCullDistanceSquared(CDO->GetNetCullDistanceSquared());
			
			const float UpdateFrequency = FMath::Max(CDO->GetNetUpdateFrequency(), 1.f);
			const int32 Frames = FMath::Max(1, FMath::RoundToInt(GEngine->GetMaxFPS() / UpdateFrequency));
			Info.ReplicationPeriodFrame = Frames;
			
			return true;
		});
}


void USoulReplicationGraphNode_Souls::GatherActorListsForConnection(
	const FConnectionGatherActorListParameters& Params)
{
	ReplicationActorList.Reset();

	AActor* Player = nullptr;
	for (const FNetViewer& Viewer : Params.Viewers)
	{
		if (Viewer.ViewTarget && Viewer.ViewTarget->IsA<ACharacter>())
		{
			Player = Viewer.ViewTarget;
			break;
		}
	}

	if (!IsValid(Player))
	{
		return;
	}

	USoulReplicationGraph* SoulReplicationGraph = CastChecked<USoulReplicationGraph>(GetOuter());

	for (int32 i = SoulReplicationGraph->Souls.Num() - 1; i >= 0; --i)
	{
		AActor* Soul = SoulReplicationGraph->Souls[i];

		if (!IsValid(Soul))
		{
			SoulReplicationGraph->Souls.RemoveAtSwap(i);
			continue;
		}

		if (!IsActorValidForReplicationGather(Soul))
		{
			continue;
		}

		if (USoulGameBlueprintFunctionLibrary::CanPerceiveSoul(Soul, Player))
		{
			ReplicationActorList.ConditionalAdd(Soul);
		}
	}

	if (ReplicationActorList.Num() > 0)
	{
		Params.OutGatheredReplicationLists.AddReplicationActorList(ReplicationActorList);
	}
}

void USoulReplicationGraph::InitGlobalGraphNodes()
{
	Super::InitGlobalGraphNodes();

	GridNode = CreateNewNode<UReplicationGraphNode_GridSpatialization2D>();
	
	GridNode->CellSize = CellSize;
	GridNode->SpatialBias = Bias;

	AddGlobalGraphNode(GridNode);
	
	AlwaysRelevantNode = CreateNewNode<UReplicationGraphNode_ActorList>();
	AddGlobalGraphNode(AlwaysRelevantNode);
	
	USoulReplicationGraphNode_PlayerStateFrequencyLimiter* PlayerStateNode = CreateNewNode<USoulReplicationGraphNode_PlayerStateFrequencyLimiter>();
	AddGlobalGraphNode(PlayerStateNode);
	
}

void USoulReplicationGraph::InitConnectionGraphNodes(UNetReplicationGraphConnection* RepGraphConnection)
{
	Super::InitConnectionGraphNodes(RepGraphConnection);
	USoulReplicationGraphNode_AlwaysRelevant_ForConnection* AlwaysRelevantForConnectionNode =
	CreateNewNode<USoulReplicationGraphNode_AlwaysRelevant_ForConnection>();
	
	RepGraphConnection->OnClientVisibleLevelNameAdd.AddUObject(AlwaysRelevantForConnectionNode, &USoulReplicationGraphNode_AlwaysRelevant_ForConnection::OnClientLevelVisibilityAdd);
	RepGraphConnection->OnClientVisibleLevelNameRemove.AddUObject(AlwaysRelevantForConnectionNode, &USoulReplicationGraphNode_AlwaysRelevant_ForConnection::OnClientLevelVisibilityRemove);
	
	AddConnectionGraphNode(AlwaysRelevantForConnectionNode, RepGraphConnection);

	USoulReplicationGraphNode_Souls* SoulActorPerConnNode = CreateNewNode<USoulReplicationGraphNode_Souls>();
	AddConnectionGraphNode(SoulActorPerConnNode, RepGraphConnection);
}

void USoulReplicationGraph::RouteAddNetworkActorToNodes(const FNewReplicatedActorInfo& ActorInfo,
                                                        FGlobalActorReplicationInfo& GlobalInfo)
{
	const ESoulReplicationRoute* Route = ClassToRoute.Find(FObjectKey(ActorInfo.Class));
	if (!Route)
	{
		return;
	}
	switch (*Route)
	{
		case ESoulReplicationRoute::AlwaysRelevant:
			if (AlwaysRelevantNode)
			{
				if (ActorInfo.StreamingLevelName == NAME_None)
				{
					AlwaysRelevantNode->NotifyAddNetworkActor(ActorInfo);
				}
				else
				{
					FActorRepListRefView& RepList = AlwaysRelevantStreamingLevelActors.FindOrAdd(ActorInfo.StreamingLevelName);
					RepList.ConditionalAdd(ActorInfo.Actor);
				}
				
			}
			break;

		case ESoulReplicationRoute::Soul:
			Souls.ConditionalAdd(ActorInfo.Actor);
			break;

		case ESoulReplicationRoute::DynamicGrid:
			if (GridNode)
			{
				GridNode->AddActor_Dynamic(ActorInfo, GlobalInfo);
			}
			break;
		
		case ESoulReplicationRoute::StaticGrid:
			if (GridNode)
			{
				GridNode->AddActor_Static(ActorInfo, GlobalInfo);
			}
			break;

		case ESoulReplicationRoute::NotRouted:
		default:
			break;
	}
}


void USoulReplicationGraph::RouteRemoveNetworkActorToNodes(const FNewReplicatedActorInfo& ActorInfo)
{
	const ESoulReplicationRoute* Route = ClassToRoute.Find(FObjectKey(ActorInfo.Class));
	if (!Route)
	{
		return;
	}
	
	switch (*Route)
	{
		case ESoulReplicationRoute::AlwaysRelevant:
			if (AlwaysRelevantNode)
			{
				if (ActorInfo.StreamingLevelName == NAME_None)
				{
					AlwaysRelevantNode->NotifyRemoveNetworkActor(ActorInfo);
				}
				else
				{
					FActorRepListRefView& RepList = AlwaysRelevantStreamingLevelActors.FindChecked(ActorInfo.StreamingLevelName);
					if (RepList.RemoveFast(ActorInfo.Actor) == false)
					{
						UE_LOG(LogReplicationGraph, Warning, TEXT("Actor %s was not found in AlwaysRelevantStreamingLevelActors list. LevelName: %s"), *GetActorRepListTypeDebugString(ActorInfo.Actor), *ActorInfo.StreamingLevelName.ToString());
					}				
				}

				SetActorDestructionInfoToIgnoreDistanceCulling(ActorInfo.GetActor());
			}
			break;

		case ESoulReplicationRoute::Soul:
			Souls.RemoveFast(ActorInfo.Actor);
			break;

		case ESoulReplicationRoute::DynamicGrid:
			if (GridNode)
			{
				GridNode->RemoveActor_Dynamic(ActorInfo);
			}
			break;
		
		case ESoulReplicationRoute::StaticGrid:
			if (GridNode)
			{
				GridNode->RemoveActor_Static(ActorInfo);
			}
			break;

		case ESoulReplicationRoute::NotRouted:
		default:
			break;
	}
	
}

void USoulReplicationGraph::ResetGameWorldState()
{
	Super::ResetGameWorldState();

	AlwaysRelevantStreamingLevelActors.Empty();

	for (UNetReplicationGraphConnection* ConnManager : Connections)
	{
		for (UReplicationGraphNode* ConnectionNode : ConnManager->GetConnectionGraphNodes())
		{
			if (USoulReplicationGraphNode_AlwaysRelevant_ForConnection* AlwaysRelevantConnectionNode = Cast<USoulReplicationGraphNode_AlwaysRelevant_ForConnection>(ConnectionNode))
			{
				AlwaysRelevantConnectionNode->ResetGameWorldState();
			}
		}
	}

	for (UNetReplicationGraphConnection* ConnManager : PendingConnections)
	{
		for (UReplicationGraphNode* ConnectionNode : ConnManager->GetConnectionGraphNodes())
		{
			if (USoulReplicationGraphNode_AlwaysRelevant_ForConnection* AlwaysRelevantConnectionNode = Cast<USoulReplicationGraphNode_AlwaysRelevant_ForConnection>(ConnectionNode))
			{
				AlwaysRelevantConnectionNode->ResetGameWorldState();
			}
		}
	}
}

void USoulReplicationGraph::RegisterClassRepRoute(UClass* Class)
{
	ESoulReplicationRoute RepRoute = GetClassDefaultReplicationRoute(Class);
	ClassToRoute.Emplace(FObjectKey(Class), RepRoute);
}

void USoulReplicationGraph::ForceClassRepRoute(UClass* Class, const ESoulReplicationRoute& ForcedRoute)
{
	if (!Class)
	{
		return;
	}
	
	ClassToRoute.Emplace(FObjectKey(Class), ForcedRoute);
}

ESoulReplicationRoute USoulReplicationGraph::GetClassDefaultReplicationRoute(UClass* Class)
{
	if (!Class)
	{
		return ESoulReplicationRoute::NotRouted;
	}
	
	if (Class->ImplementsInterface(USoul::StaticClass()))
	{
		return ESoulReplicationRoute::Soul;
	}
	
	AActor* ActorCDO = Cast<AActor>(Class->GetDefaultObject());
	
	if (!ActorCDO || !ActorCDO->GetIsReplicated())
	{
		return ESoulReplicationRoute::NotRouted;
	}
	
	if (ActorCDO->bAlwaysRelevant && !ActorCDO->bOnlyRelevantToOwner)
	{
		return ESoulReplicationRoute::AlwaysRelevant;
	}
	
	return ESoulReplicationRoute::DynamicGrid;
}
