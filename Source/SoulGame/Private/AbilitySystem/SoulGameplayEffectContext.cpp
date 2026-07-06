#include "AbilitySystem/SoulGameplayEffectContext.h"

bool FSoulGameplayEffectContext::NetSerialize(
	FArchive& Ar,
	UPackageMap* Map,
	bool& bOutSuccess)
{
	uint16 RepBits = 0;

	if (Ar.IsSaving())
	{
		if (bReplicateInstigator && Instigator.IsValid())
		{
			RepBits |= 1 << 0;
		}

		if (bReplicateEffectCauser && EffectCauser.IsValid())
		{
			RepBits |= 1 << 1;
		}

		if (AbilityCDO.IsValid())
		{
			RepBits |= 1 << 2;
		}

		if (bReplicateSourceObject && SourceObject.IsValid())
		{
			RepBits |= 1 << 3;
		}

		if (Actors.Num() > 0)
		{
			RepBits |= 1 << 4;
		}

		if (HitResult.IsValid())
		{
			RepBits |= 1 << 5;
		}

		if (bHasWorldOrigin)
		{
			RepBits |= 1 << 6;
		}

		if (!AimTargetLocation.Equals(FVector_NetQuantize::ZeroVector))
		{
			RepBits |= 1 << 7;
		}
	}

	Ar.SerializeBits(&RepBits, 8);

	if (RepBits & (1 << 0))
	{
		Ar << Instigator;
	}

	if (RepBits & (1 << 1))
	{
		Ar << EffectCauser;
	}

	if (RepBits & (1 << 2))
	{
		Ar << AbilityCDO;
	}

	if (RepBits & (1 << 3))
	{
		Ar << SourceObject;
	}

	if (RepBits & (1 << 4))
	{
		SafeNetSerializeTArray_Default<31>(Ar, Actors);
	}

	if (RepBits & (1 << 5))
	{
		if (Ar.IsLoading() && !HitResult.IsValid())
		{
			HitResult = MakeShared<FHitResult>();
		}

		HitResult->NetSerialize(Ar, Map, bOutSuccess);
	}

	if (RepBits & (1 << 6))
	{
		Ar << WorldOrigin;
		bHasWorldOrigin = true;
	}
	else
	{
		bHasWorldOrigin = false;
	}

	if (RepBits & (1 << 7))
	{
		Ar << AimTargetLocation;
	}
	else if (Ar.IsLoading())
	{
		AimTargetLocation = FVector_NetQuantize::ZeroVector;
	}

	if (Ar.IsLoading())
	{
		AddInstigator(Instigator.Get(), EffectCauser.Get());
	}

	bOutSuccess = true;
	return true;
}