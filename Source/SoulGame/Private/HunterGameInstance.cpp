// Copyright (c) 2025 X4V13R95 Released under the MIT License.


#include "HunterGameInstance.h"

#include "SoulGameMatchSettingsUtils.h"
#include "SoulGameStringConstants.h"

void UHunterGameInstance::Init()
{
	Super::Init();
	
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(
			this,
			&UHunterGameInstance::HandleNetworkFailure
		);
	}
}

void UHunterGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType,
	const FString& ErrorString)
{
	
	switch (FailureType)
	{
	case ENetworkFailure::ConnectionLost:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"ConnectionLost",
			"Connection to the host was lost.");
		break;

	case ENetworkFailure::ConnectionTimeout:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"ConnectionTimeout",
			"Connection to the host timed out.");
		break;

	case ENetworkFailure::PendingConnectionFailure:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"PendingConnectionFailure",
			"Failed to establish a connection to the host.");
		break;

	case ENetworkFailure::FailureReceived:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"FailureReceived",
			"The server reported a network error.");
		break;

	case ENetworkFailure::NetGuidMismatch:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"NetGuidMismatch",
			"Network version mismatch detected.");
		break;

	case ENetworkFailure::NetChecksumMismatch:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"NetChecksumMismatch",
			"Game content mismatch detected.");
		break;

	default:
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"UnknownNetworkFailure",
			"A network error occurred.");
		break;
	}
	
	if (ErrorString.Equals(ERROR_SERVER_FULL))
	{
		ReturnToMainMenuReason = NSLOCTEXT(
			"HunterGameInstance",
			"ServerFull",
			"Cannot join the session. Server is full.");
	}
	
	if (bPlayerManuallyReturnToMenu)
	{
		ReturnToMainMenuReason = FText::GetEmpty();

		if (UWorld* CurrentWorld = GetWorld(); CurrentWorld && !ResetManualReturnToMenuHandle.IsValid())
		{
			CurrentWorld->GetTimerManager().SetTimer(
				ResetManualReturnToMenuHandle,
				[this]
				{
					bPlayerManuallyReturnToMenu = false;
					ResetManualReturnToMenuHandle.Invalidate();
				},
				2.0f,
				false);
		}
	}
}

bool UHunterGameInstance::GetMatchSettings(FEditableMatchSettings& OutMatchSettings) const
{
	if (!MatchSettings.bAreSet)
	{
		return false;
	}
	
	OutMatchSettings = MatchSettings;
	
	return true;
}

void UHunterGameInstance::SetMatchSettings(const FEditableMatchSettings& NewMatchSettings)
{
	MatchSettings = NewMatchSettings;
	SoulGame::MatchSettingsUtils::Normalize(MatchSettings);
	MatchSettings.bAreSet = true;
	NumPublicConnections = SoulGame::MatchSettingsUtils::ClampPublicConnections(NumPublicConnections);
}
