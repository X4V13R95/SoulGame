// Copyright (c) 2025 X4V13R95 Released under the MIT License.

#include "AbilitySystem/SoulGameAbilitySystem.h"
#include "GameFramework/GameStateBase.h"


float USoulGameAbilitySystem::GetTotalRemainingForAbilityTag(const FGameplayTag AbilityTag)
{
	if (!AbilityTag.IsValid())
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.f;
	}

	const float Now = World->GetTimeSeconds();

	TSet<FGameplayAbilitySpecHandle> MatchingAbilityHandles;

	{
		FScopedAbilityListLock AbilityListLock(*this);

		for (const FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
		{
			const UGameplayAbility* AbilityCDO = Spec.Ability;
			if (!AbilityCDO)
			{
				continue;
			}

			if (AbilityCDO->GetAssetTags().HasTagExact(AbilityTag))
			{
				MatchingAbilityHandles.Add(Spec.Handle);
			}
		}
	}

	if (MatchingAbilityHandles.Num() == 0)
	{
		return 0.f;
	}

	float MaxRemainingTime = 0.f;
	bool bFoundMatchingEffect = false;

	for (const FActiveGameplayEffectHandle& GEHandle : GetActiveEffects(FGameplayEffectQuery()))
	{
		const FActiveGameplayEffect* ActiveGE = GetActiveGameplayEffect(GEHandle);
		if (!ActiveGE)
		{
			continue;
		}

		bool bMatchesGrantedAbility = false;
		for (const FGameplayAbilitySpecHandle& GrantedHandle : ActiveGE->GrantedAbilityHandles)
		{
			if (MatchingAbilityHandles.Contains(GrantedHandle))
			{
				bMatchesGrantedAbility = true;
				break;
			}
		}

		if (!bMatchesGrantedAbility)
		{
			continue;
		}

		bFoundMatchingEffect = true;

		const float RemainingTime = ActiveGE->GetTimeRemaining(Now);

		if (RemainingTime < 0.f)
		{
			return -1.f;
		}

		MaxRemainingTime = FMath::Max(MaxRemainingTime, RemainingTime);
	}

	return bFoundMatchingEffect ? MaxRemainingTime : 0.f;
}

void USoulGameAbilitySystem::OnGiveAbility(FGameplayAbilitySpec& AbilitySpec)
{
	Super::OnGiveAbility(AbilitySpec);
	if (!IsValid(GetAvatarActor()) || !GetAvatarActor()->HasAuthority())
	{
		return;
	}
	
	float Duration = 0.f;
	float TimeRemaining = 0.f;
	
	const bool bFromTimedGE = TryGetGrantingGEDuration(AbilitySpec, Duration, TimeRemaining);

	const float ServerWorldTimeAtSend = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	
	const float ServerTimeRemaining = bFromTimedGE ? TimeRemaining : 0.f;

	BroadcastAbilityGiven(AbilitySpec, ServerTimeRemaining, ServerWorldTimeAtSend);

}

void USoulGameAbilitySystem::OnRemoveAbility(FGameplayAbilitySpec& AbilitySpec)
{
	Super::OnRemoveAbility(AbilitySpec);
	if (!IsValid(GetAvatarActor()) || !GetAvatarActor()->HasAuthority())
	{
		return;
	}
	
	BroadcastAbilityRemoved(AbilitySpec);
}

bool USoulGameAbilitySystem::TryGetGrantingGEDuration(const FGameplayAbilitySpec& AbilitySpec, float& OutDuration,
	float& OutTimeRemaining) const
{
	OutDuration = 0.f;
	OutTimeRemaining = 0.f;
	
	if (!AbilitySpec.Handle.IsValid())
	{
		return false;
	}
	
	for (const FActiveGameplayEffectHandle& H : GetActiveEffects(FGameplayEffectQuery()))
	{
		const FActiveGameplayEffect* ActiveGameplayEffect = GetActiveGameplayEffect(H);
		if (!ActiveGameplayEffect)
		{
			continue;
		}
		
		if (ActiveGameplayEffect->GrantedAbilityHandles.Contains(AbilitySpec.Handle))
		{
			OutDuration = ActiveGameplayEffect->GetDuration();
			const UWorld* World = GetWorld();
			OutTimeRemaining = ActiveGameplayEffect->GetTimeRemaining(World ? World->GetTimeSeconds() : 0.f);
			return true;
		}
	}

	return false;
}

float USoulGameAbilitySystem::CompensateServerTimeRemaining(const float ServerTimeRemaining, const float ServerWorldTimeAtSend) const
{
	if (ServerTimeRemaining < 0.f)
	{
		return ServerTimeRemaining;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return ServerTimeRemaining;
	}
	
	const AGameStateBase* GS = World->GetGameState();
	if (GS)
	{
		const float ServerNow = GS->GetServerWorldTimeSeconds();
		const float ElapsedOnServerClock = FMath::Max(0.f, ServerNow - ServerWorldTimeAtSend);
		return FMath::Max(0.f, ServerTimeRemaining - ElapsedOnServerClock);
	}
	
	return ServerTimeRemaining;
}

void USoulGameAbilitySystem::BroadcastAbilityGiven_Implementation(
	FGameplayAbilitySpec AbilitySpec,
	const float ServerTimeRemaining,
	const float ServerWorldTimeAtSend
)
{
	const float CompensatedRemaining = CompensateServerTimeRemaining(ServerTimeRemaining, ServerWorldTimeAtSend);
	OnAbilityGiven.Broadcast(AbilitySpec, CompensatedRemaining);
}

void USoulGameAbilitySystem::BroadcastAbilityRemoved_Implementation(FGameplayAbilitySpec AbilitySpec)
{
	OnAbilityRemoved.Broadcast(AbilitySpec);
}
