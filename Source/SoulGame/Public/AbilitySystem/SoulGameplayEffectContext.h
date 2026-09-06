#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "SoulGameplayEffectContext.generated.h"

USTRUCT(BlueprintType)
struct FSoulGameplayEffectContext : public FGameplayEffectContext
{
	GENERATED_BODY()

public:

	virtual UScriptStruct* GetScriptStruct() const override
	{
		return StaticStruct();
	}

	virtual FSoulGameplayEffectContext* Duplicate() const override
	{
		FSoulGameplayEffectContext* NewContext = new FSoulGameplayEffectContext();
		*NewContext = *this;

		if (GetHitResult())
		{
			NewContext->AddHitResult(*GetHitResult(), true);
		}

		return NewContext;
	}

	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess) override;

	void SetAimTargetLocation(const FVector_NetQuantize& InAimTargetLocation)
	{
		AimTargetLocation = InAimTargetLocation;
	}

	const FVector_NetQuantize& GetAimTargetLocation() const
	{
		return AimTargetLocation;
	}

protected:

	UPROPERTY()
	FVector_NetQuantize AimTargetLocation = FVector_NetQuantize::ZeroVector;
};

template<>
struct TStructOpsTypeTraits<FSoulGameplayEffectContext>
	: public TStructOpsTypeTraitsBase2<FSoulGameplayEffectContext>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};