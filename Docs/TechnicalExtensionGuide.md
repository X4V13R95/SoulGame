# Soul Game - Technical Extension Guide

This guide explains the gameplay architecture of Soul Game and the recommended paths for extending it, with a focus on adding new offensive abilities and new collectible items.

The project is an Unreal Engine multiplayer prototype built around:

- Gameplay Ability System (GAS) for abilities, costs, cooldowns, temporary effects, grants, and attributes.
- A custom Replication Graph that only replicates relevant actors to each connection.
- Blueprint gameplay layered on top of a compact C++ gameplay foundation.
- Common UI for HUD, menus, and gameplay widgets.
- Advanced Sessions / Steam support for multiplayer sessions.

## Project Map

Main modules:

- `Source/SoulGame`: runtime game module. Contains gameplay, GAS, player framework, core interfaces, UI helpers, and the replication graph.
- `Source/LoadingScreen`: runtime loading screen module.
- `Source/TimedSubtitles`: runtime timed subtitles module.
- `Source/EditorInputOverrides`: editor input override module.
- `Source/PlacementEditor`: editor placement tools loaded after engine init.

Important asset folders:

- `Content/SoulGame/Blueprints/Abilities`: Gameplay Ability Blueprints, offensive abilities, perception abilities, and ability configs.
- `Content/SoulGame/Blueprints/GameplayEffect`: Gameplay Effects for costs, cooldowns, temporary grants, and attribute restoration.
- `Content/SoulGame/Blueprints/Souls`: soul actors, spawners, and DataAssets for cosmetics/grants.
- `Content/SoulGame/Input`: Enhanced Input Actions and Mapping Contexts.
- `Content/SoulGame/Blueprints/UserWidget`: HUD, ability widgets, score, timer, and respawn UI.
- `Content/SoulGame/Blueprints/Traps`: traps and trap activators.
- `Config/DefaultGameplayTags.ini`: configured gameplay tags.
- `Config/DefaultGame.ini`: Common Input settings, cooked maps, AbilitySystemGlobals, and Replication Graph route overrides.

## Runtime Architecture

### Player And Ability System

`AHunterCharacter` creates the gameplay ASC and attributes directly:

- `USoulGameAbilitySystem`: replicated Ability System Component.
- `USoulGameAttributeSet`: replicated attribute set.

Key files:

- `Source/SoulGame/Public/Player/HunterCharacter.h`
- `Source/SoulGame/Private/Player/HunterCharacter.cpp`
- `Source/SoulGame/Public/AbilitySystem/SoulGameAbilitySystem.h`
- `Source/SoulGame/Private/AbilitySystem/SoulGameAbilitySystem.cpp`
- `Source/SoulGame/Public/AbilitySystem/SoulGameAttributeSet.h`
- `Source/SoulGame/Private/AbilitySystem/SoulGameAttributeSet.cpp`

`AHunterCharacter` initializes `AbilityActorInfo` in `BeginPlay`. The ASC uses `Mixed` replication mode, which fits multiplayer gameplay where the owning client receives richer effect data than non-owners.

Current attributes:

- `Perception`
- `MaxPerception`
- `Resistance`
- `MaxResistance`

Native tags for those attributes live in:

- `Source/SoulGame/Public/SoulGameNativeTags.h`
- `Source/SoulGame/Private/SoulGameNativeTags.cpp`

### Abilities

Gameplay abilities should derive from `UHunterGameplayAbility`.

Key files:

- `Source/SoulGame/Public/AbilitySystem/Abilities/HunterGameplayAbility.h`
- `Source/SoulGame/Private/AbilitySystem/Abilities/HunterGameplayAbility.cpp`

`UHunterGameplayAbility` adds three important features over `UGameplayAbility`:

- `K2_InitAbilityVariables`: a Blueprint event called once on first activation.
- `TryCommitAbility`: Blueprint-callable helper that applies cost and cooldown together.
- `TryCommitAbilityCost` / `TryCommitAbilityCooldown`: separate helpers for isolated cost or cooldown commits.

Costs and cooldowns use Gameplay Effects with `SetByCaller` magnitudes. Costs are applied as negative values. Before applying a cost, the code calls `CanApplyAttributeModifiers` to prevent attributes from going below zero.

### Ability Configuration

Shared ability configuration uses:

- `UAbilitiesDataConfig`
- `UAbilityConfig`

Key files:

- `Source/SoulGame/Public/AbilitiesDataConfig.h`
- `Source/SoulGame/Private/AbilitiesDataConfig.cpp`
- `Source/SoulGame/Public/AbilitySystem/Abilities/Config/AbilityConfig.h`

Existing assets:

- `Content/SoulGame/Blueprints/Abilities/Offensive/DA_AbilitiesConfig.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/Configs/AC_RepulsionOrb.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/Configs/AC_RepulsionShield.uasset`

Each `UAbilityConfig` contains:

- UI material for the ability.
- Ability tag.
- Cost Gameplay Effect.
- Cooldown Gameplay Effect.

### Gameplay Tags

Tags are defined both natively and in config.

Native tags:

- `SoulGame.Abilities.PickItem`
- `SoulGame.Attributes.MaxPerception`
- `SoulGame.Attributes.Perception`
- `SoulGame.Attributes.MaxResistance`
- `SoulGame.Attributes.Resistance`
- `SoulGame.SetByCaller.TimeInAir`
- main UI tags.

Configured tags include:

- `SoulGame.Abilities.RepulsionOrb`
- `SoulGame.Abilities.RepulsionShield`
- `SoulGame.Abilities.Perceive.*`
- `SoulGame.Cooldowns.*`
- `SoulGame.SetByCaller.*`
- `GameplayCue.*`
- `UI.Stack.*`

When adding a new ability, add every required tag to `Config/DefaultGameplayTags.ini`, or define it as a native tag if C++ will reference it often.

## Souls And Pickups

The soul/pickup system is interface-driven:

- `ISoul`: exposes soul state, sphere component, captor, and captured/pending-destroy state.
- `IPickableItem`: exposes `PickItem`, `SetPickupPolicy`, `GetPickupPolicy`, and `GetPickupSound`.
- `IItemSpawner`: exposes `RespawnItem`.

Key files:

- `Source/SoulGame/Public/SoulCore/Soul.h`
- `Source/SoulGame/Public/SoulCore/PickableItem.h`
- `Source/SoulGame/Public/SoulCore/ItemSpawner.h`
- `Source/SoulGame/Public/SoulCore/SoulActor.h`
- `Source/SoulGame/Private/SoulCore/SoulActor.cpp`

`ASoulActor` implements both `ISoul` and `IPickableItem`.

Soul pickup flow:

1. A spawner or level places a `BP_Soul`.
2. The actor has a `SoulState`: `Pure`, `Frost`, or `Ember`.
3. In `AutoPickup`, server-side overlap activates the ASC ability tagged `SoulGame.Abilities.PickItem`.
4. `PickItem` runs only on authority.
5. `PickItem` validates controller, perception, overlap, and not-already-captured state.
6. The server updates `AHunterPlayerState::AddSoul`.
7. `BroadcastOnItemPicked` is multicast.
8. The soul plays captured FX and is destroyed after `SoulDestroyDelay`.

Important multiplayer rule: pickup is server-authoritative. Never trust a client request without re-checking authority, overlap/range, and gameplay rules on the server.

## Perception And Replication Graph

Souls are not merely hidden client-side. The custom Replication Graph routes actors implementing `USoul` to `USoulReplicationGraphNode_Souls`.

Key files:

- `Source/SoulGame/Public/Replication/SoulReplicationGraph.h`
- `Source/SoulGame/Private/Replication/SoulReplicationGraph.cpp`

Each connection receives only souls for which `USoulGameBlueprintFunctionLibrary::CanPerceiveSoul` returns true.

Current rules:

- `Pure`: always perceivable.
- `Frost` / `Ember`: perceivable only if the viewer has an active `UPerceiveSoulAbility` whose `PerceptibleSoul` matches the soul state.
- Captured and pending-destroy soul: remains perceivable to the captor.

Key files:

- `Source/SoulGame/Public/AbilitySystem/Abilities/PerceiveSoulAbility.h`
- `Source/SoulGame/Private/SoulGameBlueprintFunctionLibrary.cpp`

If you add a new invisible soul type, update the enum, perception rules, cosmetics, score/UI, and any related grant data.

## Score And Match State

`AHunterPlayerState` replicates score, captured souls, deaths, avatar class, and respawn timer.

Key files:

- `Source/SoulGame/Public/Player/HunterPlayerState.h`
- `Source/SoulGame/Private/Player/HunterPlayerState.cpp`

`AHunterGameState` owns match settings, the synchronized server-time game timer, and connected player list.

Key files:

- `Source/SoulGame/Public/Player/HunterGameState.h`
- `Source/SoulGame/Private/Player/HunterGameState.cpp`

For pickups that award points, `AHunterPlayerState` is the natural place to update score. For pickups that apply buffs, grant abilities, restore attributes, or trigger timed effects, prefer GAS.

## Adding A New Offensive Ability

Use `GA_RepulsionOrb` and `GA_RepulsionShield` as reference implementations.

Reference assets:

- `Content/SoulGame/Blueprints/Abilities/Offensive/GA_OffensiveAbility.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/RepulsionOrb/GA_RepulsionOrb.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/RepulsionShield/GA_RepulsionShield.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/DA_AbilitiesConfig.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/Configs/AC_RepulsionOrb.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/Configs/AC_RepulsionShield.uasset`

### 1. Define Gameplay Tags

Add tags to `Config/DefaultGameplayTags.ini`:

```ini
+GameplayTagList=(Tag="SoulGame.Abilities.NewAbilityName",DevComment="")
+GameplayTagList=(Tag="SoulGame.Cooldowns.NewAbilityName",DevComment="")
+GameplayTagList=(Tag="SoulGame.SetByCaller.NewAbilityNameCost",DevComment="")
+GameplayTagList=(Tag="SoulGame.SetByCaller.Cooldowns.NewAbilityName",DevComment="")
```

If the ability uses Gameplay Cues:

```ini
+GameplayTagList=(Tag="GameplayCue.NewAbilityName",DevComment="")
```

### 2. Create Gameplay Effects

Create at least:

- `GE_NewAbilityNameCost`
- `GE_NewAbilityNameCooldown`

For the cost effect:

- add an Additive modifier on the consumed attribute, for example `Resistance`;
- use `SetByCaller` magnitude;
- use the tag `SoulGame.SetByCaller.NewAbilityNameCost`.

For the cooldown effect:

- set a duration;
- use `SetByCaller` if cooldown duration must be configured at runtime;
- add the granted tag `SoulGame.Cooldowns.NewAbilityName`.

`UHunterGameplayAbility::CanApplyAbilityCooldown` checks the cooldown effect granted tags. If the ASC already has any of those tags, activation is blocked.

### 3. Create Ability Config

Create a `UAbilityConfig` asset under:

```text
Content/SoulGame/Blueprints/Abilities/Offensive/Configs
```

Fill:

- `AbilityTag = SoulGame.Abilities.NewAbilityName`
- `AbilityCost = GE_NewAbilityNameCost`
- `AbilityCooldown = GE_NewAbilityNameCooldown`
- `UserInterfaceMaterial = ability icon/UI material`

Then add this config to:

```text
Content/SoulGame/Blueprints/Abilities/Offensive/DA_AbilitiesConfig.uasset
```

### 4. Create The Gameplay Ability

Create a Gameplay Ability Blueprint derived from `UHunterGameplayAbility` or from the existing offensive Blueprint base.

Recommended settings:

- assign Asset Tag `SoulGame.Abilities.NewAbilityName`;
- configure trigger/input consistently with other abilities;
- in `K2_InitAbilityVariables`, read `DA_AbilitiesConfig` with `FindByTag`;
- store cost, cooldown, UI material, and GE classes in local variables;
- on activation, call `TryCommitAbility` before spawning projectiles, applying forces, or starting irreversible gameplay.

Recommended activation flow:

```text
ActivateAbility
  -> InitAbilityVariables is called automatically by UHunterGameplayAbility
  -> calculate aim/target if needed
  -> TryCommitAbility(CostGE, CostSetByCallerTag, CostValue, CooldownGE, CooldownSetByCallerTag, CooldownValue)
  -> if false: EndAbility
  -> execute server-authoritative gameplay
  -> trigger GameplayCue/FX/SFX cosmetic feedback
  -> EndAbility, unless the ability is channelled or toggled
```

### 5. Add Input

Existing input assets:

- `Content/SoulGame/Input/Actions/IA_RepulsionOrb.uasset`
- `Content/SoulGame/Input/Actions/IA_RepulsionShield.uasset`
- `Content/SoulGame/Input/IMC_SoulHunterActions.uasset`

For a new ability:

1. Create `IA_NewAbilityName`.
2. Add it to `IMC_SoulHunterActions`.
3. In the character/controller Blueprint that binds orb/shield, add the new binding.
4. The binding should call `TryActivateAbilityByTag`, `ToggleAbilities`, or the equivalent local pattern with the new ability tag.

### 6. Add UI

Existing UI assets:

- `Content/SoulGame/Blueprints/UserWidget/WBP_OffensiveAbility.uasset`
- `Content/SoulGame/Blueprints/UserWidget/WBP_OffensiveAbilities.uasset`
- `Content/SoulGame/Blueprints/UserWidget/WBP_AbilityUI.uasset`
- `Content/SoulGame/Blueprints/UserWidget/Textures/T_RepulsionOrb.uasset`
- `Content/SoulGame/Blueprints/UserWidget/Materials/M_RepulsionOrb.uasset`

To display the new ability:

- add an icon/material to the new `UAbilityConfig`;
- ensure the widget reads the ability list or add a new slot to the existing container;
- if the widget uses `UAbilityListenerObject` or `UCooldownTagChanged`, wire it to the new ability/cooldown tags.

### 7. Replication

If the ability spawns replicated actors such as projectiles:

- set `bReplicates = true` on the Blueprint/class;
- decide whether it should be `DynamicGrid`, `StaticGrid`, or `AlwaysRelevant`;
- by default, replicated actors that are not always relevant are routed to `DynamicGrid`;
- if explicit routing is required, add an override in `Config/DefaultGame.ini` under `[/Script/SoulGame.SoulReplicationGraphRouteOverrides]`.

Example:

```ini
+ReplicationGraphRouteOverrides=(ObjectClass="/Game/SoulGame/Blueprints/Abilities/Offensive/NewAbility/BP_NewProjectile.BP_NewProjectile_C",Route=DynamicGrid)
```

### Offensive Ability Checklist

- Ability tag added.
- Cooldown tag added.
- Cost SetByCaller tag added.
- Cooldown SetByCaller tag added, if used.
- Cost Gameplay Effect created and configured.
- Cooldown Gameplay Effect created with the correct Granted Tag.
- `UAbilityConfig` created.
- `DA_AbilitiesConfig` updated.
- Gameplay Ability created with the correct Asset Tag.
- Input Action and Mapping Context updated.
- UI updated.
- Spawned actors replicate correctly.
- Tested in Listen Server or Dedicated Server with at least two clients.

## Adding A New Collectible Item

There are two main paths.

1. Soul-like collectible: points, perception, score, and respawn.
2. Generic collectible: buff, temporary ability grant, heal/restore, key, objective item, or power-up.

### Path A: Add A New Soul Type

Use this when the pickup should participate in the existing soul, score, perception, and Replication Graph filtering systems.

Steps:

1. Extend `ESoulState` in `Source/SoulGame/Public/SoulCore/Soul.h`.
2. Update `USoulGameBlueprintFunctionLibrary::CanPerceiveSoul` to define when the new state is visible.
3. Update `AHunterPlayerState::AddSoul` if the new type has different score value.
4. Update `USoulGameBlueprintFunctionLibrary::NormalizeAndOrderBySoulState` if score/UI ordering must include the new state.
5. Update the soul cosmetic DataAsset:
   `Content/SoulGame/Blueprints/Souls/DA_SoulCosmeticData.uasset`.
6. Update score/objective widgets if they explicitly display `Pure/Frost/Ember`.
7. Update grant data if the new soul type grants abilities:
   `Content/SoulGame/Blueprints/Souls/DA_AbilityGrantData.uasset`.

Important: every class implementing `USoul` is automatically routed to the special Replication Graph soul node. This is correct for hidden/perceivable pickups, but it is not appropriate for always-visible generic pickups.

### Path B: Add A Generic Pickup

Use this for non-soul objects: buffs, energy, ammo, keys, power-ups, or objective items.

Recommended approach:

1. Create a new C++ class or Blueprint Actor.
2. Implement `IPickableItem`.
3. Add a collision sphere/box configured for overlap.
4. Replicate the actor if it must exist in multiplayer.
5. On overlap or manual input, activate a pickup ability or send a server-side request.
6. Implement `PickItem_Implementation` with authority checks and validation.
7. Apply a Gameplay Effect to the picker ASC, grant an ability, or update PlayerState/GameState.
8. Multicast only cosmetic/audio feedback if needed.
9. Destroy or deactivate the actor and notify the spawner.

Suggested C++ skeleton:

```cpp
UCLASS()
class SOULGAME_API APickupExample : public AActor, public IPickableItem
{
	GENERATED_BODY()

public:
	APickupExample();

	virtual void PickItem_Implementation(AController* Picker) override;
	virtual void SetPickupPolicy_Implementation(EPickupPolicy NewPickupPolicy) override;
	virtual EPickupPolicy GetPickupPolicy_Implementation() const override;
	virtual USoundBase* GetPickupSound_Implementation() const override;

private:
	UPROPERTY(EditDefaultsOnly)
	EPickupPolicy PickupPolicy = EPickupPolicy::AutoPickup;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UGameplayEffect> EffectToApply;
};
```

Recommended `PickItem` logic:

```text
if no authority: return
if Picker invalid: return
if pawn is not overlapping pickup: return
if already picked: return
get ASC from Picker pawn
apply GameplayEffect, grant ability, or update score
broadcast cosmetic pickup event
destroy or schedule respawn
```

### Spawning And Respawn

`IItemSpawner` exposes `RespawnItem`.

Relevant assets:

- `Content/SoulGame/Blueprints/Souls/BP_SoulSpawner.uasset`
- `Content/SoulGame/Blueprints/Souls/BP_PerceptionAbilityGrantSpawner.uasset`

Match settings relevant to pickup respawn are in `AHunterGameState::FMatchSettings`:

- `ItemRespawnDelayMinSeconds`
- `ItemRespawnDelayMaxSeconds`
- `ItemsPickupPolicy`

If the new pickup respawns:

- let the spawner own spawn/despawn server-side;
- notify the spawner when the pickup is collected;
- use min/max delay from `HunterGameState` if it should follow match settings.

### Collectible Checklist

- Chosen whether the item is `ISoul` or only `IPickableItem`.
- Collision configured as overlap.
- Pickup policy supported: auto and/or manual.
- `PickItem` runs only on the server.
- Overlap or distance validation exists.
- Gameplay effect, grant, or score update is applied server-side.
- Audio/FX are multicast or owner-local as appropriate.
- Spawner updated if respawn is needed.
- Replication Graph route considered: `ISoul` for perception-filtered objects, normal replicated actor for everything else.
- UI/score/objectives updated if the pickup changes displayed information.

## Adding A New Perception Ability

Use this path when a new ability should reveal souls or other perception-filtered pickups.

Reference assets:

- `Content/SoulGame/Blueprints/Abilities/SoulPerception/GA_PerceiveBase.uasset`
- `Content/SoulGame/Blueprints/Abilities/SoulPerception/GA_PerceiveFrost.uasset`
- `Content/SoulGame/Blueprints/Abilities/SoulPerception/GA_PerceiveEmber.uasset`
- `Content/SoulGame/Blueprints/GameplayEffect/GE_GrantFrostPerception.uasset`
- `Content/SoulGame/Blueprints/GameplayEffect/GE_GrantEmberPerception.uasset`

Steps:

1. If needed, extend `ESoulState`.
2. Create a new GA derived from `UPerceiveSoulAbility`.
3. Set `PerceptibleSoul` to the state this ability reveals.
4. Add tag `SoulGame.Abilities.Perceive.NewName`.
5. Create a temporary-grant Gameplay Effect that grants the GA.
6. If the grant comes from a pickup, update `DA_AbilityGrantData`.
7. Update UI/tutorials if needed.

The Replication Graph will automatically use `CanPerceiveSoul`, so multiplayer visibility changes as soon as the ability is active on the ASC.

## Adding A New Attribute

Steps:

1. Add `FGameplayAttributeData` to `USoulGameAttributeSet`.
2. Add `ATTRIBUTE_ACCESSORS`.
3. Add replication in `GetLifetimeReplicatedProps`.
4. Add `OnRep_NewAttribute`.
5. Add clamp behavior in `PreAttributeChange` and `PostGameplayEffectExecute`.
6. Add a native or configured Gameplay Tag for the attribute.
7. Register the tag in `TagToAttributeMap`.
8. Update widgets/listeners if the attribute should appear in HUD.

`USoulGameBlueprintFunctionLibrary::GetGameplayAttributeFromTag` depends on `TagToAttributeMap`. Without that mapping, Blueprints cannot resolve the new attribute by tag.

## Gameplay Cues, FX, And Audio

Existing assets:

- `Content/SoulGame/Blueprints/GameplayCues/GC_ActivateAbilityFX.uasset`
- `Content/SoulGame/Blueprints/GameplayCues/GC_DeactivateFX.uasset`
- `Content/SoulGame/Blueprints/GameplayCues/GC_RepulsionShield.uasset`
- `Content/SoulGame/Blueprints/Abilities/Offensive/RepulsionOrb/GC_RepulsionOrb.uasset`
- `Content/SoulGame/FX/NS_RepulsionOrb.uasset`
- `Content/SoulGame/FX/NS_RepulsionShield.uasset`

Rule of thumb:

- deterministic gameplay, damage, force application, and scoring should be server-side;
- animations, Niagara, camera shake, and local audio can be cosmetic via cues or multicast;
- do not represent gameplay-relevant state only through client-side FX.

## UI And Listeners

The project includes C++ helpers for GAS-driven UI:

- `UAttributeListenerObject`
- `UAbilityListenerObject`
- `UCooldownTagChanged`

Key files:

- `Source/SoulGame/Public/AbilitySystem/AttributeListenerObject.h`
- `Source/SoulGame/Public/AbilitySystem/AbilityListenerObject.h`
- `Source/SoulGame/Public/AbilitySystem/AsyncTasks/CooldownTagChanged.h`

Use them when a widget needs to react to:

- attribute value changes;
- ability granted/removed;
- ability activated/deactivated;
- cooldown tag added/removed.

For Common UI stack management, see:

- `USoulGameUILayer`
- `USoulGameActivatableWidget`

## Multiplayer Rules To Preserve

1. The client may request; the server decides.
2. Every pickup must validate authority and overlap/range.
3. Every ability cost should go through GAS, not client-owned variables.
4. Every replicated actor needs a reasonable Replication Graph route.
5. Do not use `ISoul` for always-visible objects, because they will enter the perception-filtered replication path.
6. For temporary ability grants, prefer Gameplay Effects with Granted Abilities.
7. For UI timers, use synchronized server time from `GameState` or the existing helpers.
8. Always test in Listen Server and, when possible, Dedicated Server.

## Manual Test Plans

For a new offensive ability:

- Start two clients.
- Verify input activates the GA only when cost and cooldown allow it.
- Verify cooldown blocks repeated activation.
- Verify cost cannot push attributes below zero.
- Verify projectiles/zones/forces are visible and effective for other clients.
- Verify a client cannot get gameplay effects without server authority.

For a new pickup:

- Verify auto pickup and manual pickup, if both are supported.
- Verify simultaneous pickup attempts from two clients.
- Verify respawn and min/max delay.
- Verify the pickup cannot be collected out of range.
- Verify score/buffs replicate.
- Verify behavior when the player dies or respawns near the pickup.

For new souls/perception:

- A client without the ability does not receive the hidden soul.
- A client with the active ability receives and sees the soul.
- When the ability ends, the soul stops being replicated/visible.
- Pickup updates score only once.

## Quick Reference

- Base ability: `Source/SoulGame/Public/AbilitySystem/Abilities/HunterGameplayAbility.h`
- Perception ability: `Source/SoulGame/Public/AbilitySystem/Abilities/PerceiveSoulAbility.h`
- Ability config asset: `Source/SoulGame/Public/AbilitiesDataConfig.h`
- Single ability config: `Source/SoulGame/Public/AbilitySystem/Abilities/Config/AbilityConfig.h`
- Custom ASC: `Source/SoulGame/Public/AbilitySystem/SoulGameAbilitySystem.h`
- AttributeSet: `Source/SoulGame/Public/AbilitySystem/SoulGameAttributeSet.h`
- Blueprint/GAS utilities: `Source/SoulGame/Public/SoulGameBlueprintFunctionLibrary.h`
- Native tags: `Source/SoulGame/Public/SoulGameNativeTags.h`
- Player character: `Source/SoulGame/Public/Player/HunterCharacter.h`
- Player state/score: `Source/SoulGame/Public/Player/HunterPlayerState.h`
- Game state/match settings: `Source/SoulGame/Public/Player/HunterGameState.h`
- Soul interface: `Source/SoulGame/Public/SoulCore/Soul.h`
- Pickable interface: `Source/SoulGame/Public/SoulCore/PickableItem.h`
- Soul actor: `Source/SoulGame/Public/SoulCore/SoulActor.h`
- Replication Graph: `Source/SoulGame/Public/Replication/SoulReplicationGraph.h`

