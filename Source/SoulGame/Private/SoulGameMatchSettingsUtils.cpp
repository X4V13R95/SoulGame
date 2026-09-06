#include "SoulGameMatchSettingsUtils.h"

#include "HunterGameInstance.h"
#include "Player/HunterGameState.h"

namespace SoulGame::MatchSettingsUtils
{
	namespace
	{
		constexpr int32 MinPublicConnections = 1;
		constexpr int32 MaxPublicConnections = 100;
		constexpr float MaxMatchPhaseSeconds = 24.f * 60.f * 60.f;
		constexpr float MaxRespawnDelaySeconds = 60.f * 60.f;

		float ClampPhaseDuration(const float Value, const float MinValue)
		{
			return FMath::Clamp(Value, MinValue, MaxMatchPhaseSeconds);
		}

		void NormalizeSharedValues(float& ItemRespawnDelayMinSeconds, float& ItemRespawnDelayMaxSeconds, int32& PointsLostAfterDeath)
		{
			ItemRespawnDelayMinSeconds = FMath::Clamp(ItemRespawnDelayMinSeconds, 0.f, MaxRespawnDelaySeconds);
			ItemRespawnDelayMaxSeconds = FMath::Clamp(ItemRespawnDelayMaxSeconds, 0.f, MaxRespawnDelaySeconds);

			if (ItemRespawnDelayMinSeconds > ItemRespawnDelayMaxSeconds)
			{
				Swap(ItemRespawnDelayMinSeconds, ItemRespawnDelayMaxSeconds);
			}

			PointsLostAfterDeath = FMath::Max(0, PointsLostAfterDeath);
		}
	}

	int32 ClampPublicConnections(const int32 Value)
	{
		return FMath::Clamp(Value, MinPublicConnections, MaxPublicConnections);
	}

	void Normalize(FMatchSettings& InOutSettings)
	{
		InOutSettings.PreMatchTimeInSeconds = ClampPhaseDuration(InOutSettings.PreMatchTimeInSeconds, 0.f);
		InOutSettings.MatchTimeInSeconds = ClampPhaseDuration(InOutSettings.MatchTimeInSeconds, 1.f);
		InOutSettings.PostMatchTimeInSeconds = ClampPhaseDuration(InOutSettings.PostMatchTimeInSeconds, 0.f);
		NormalizeSharedValues(
			InOutSettings.ItemRespawnDelayMinSeconds,
			InOutSettings.ItemRespawnDelayMaxSeconds,
			InOutSettings.PointsLostAfterDeath);
	}

	void Normalize(FEditableMatchSettings& InOutSettings)
	{
		InOutSettings.MatchTimeInSeconds = ClampPhaseDuration(InOutSettings.MatchTimeInSeconds, 1.f);
		NormalizeSharedValues(
			InOutSettings.ItemRespawnDelayMinSeconds,
			InOutSettings.ItemRespawnDelayMaxSeconds,
			InOutSettings.PointsLostAfterDeath);
	}
}
