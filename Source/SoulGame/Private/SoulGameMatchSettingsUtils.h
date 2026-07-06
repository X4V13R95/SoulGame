#pragma once

#include "CoreMinimal.h"

struct FEditableMatchSettings;
struct FMatchSettings;

namespace SoulGame::MatchSettingsUtils
{
	int32 ClampPublicConnections(int32 Value);
	void Normalize(FMatchSettings& InOutSettings);
	void Normalize(FEditableMatchSettings& InOutSettings);
}
