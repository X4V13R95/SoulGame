# 🏆 Steam Dedicated Server Session Creation Fix

## 📖 Context

While testing Steam dedicated server session creation in Unreal Engine 5.6, the Steam GameServer API initialized correctly and the server successfully logged on to Steam.

The server logs showed that Steam authentication and SteamSockets were working:

```text
LogSteamSocketsAPI: Gameserver logged on to Steam
LogSteamSocketsAPI: AuthStatus: OK
````

However, Unreal Engine failed to complete the online session creation task:

```text
LogOnline: Warning: STEAM: Unexpected GSPolicyResponse callback
OSS: Async task 'FOnlineAsyncTaskSteamCreateServer bWasSuccessful: 0' failed
Dedicated Server: Failed to create session.
```

## 🔍 Root Cause

The issue was caused by the Steam GameServer connected callback not updating the OnlineSubsystemSteam session state.

`FOnlineAsyncTaskSteamCreateServer::Tick()` waits for all of the following conditions:

```cpp
SessionInt->bSteamworksGameServerConnected
SessionInt->GameServerSteamId->IsValid()
SessionInt->bPolicyResponseReceived
```

The `GSPolicyResponse` callback was received correctly and set:

```cpp
SessionInt->bPolicyResponseReceived = true;
```

However, these values remained unset:

```cpp
SessionInt->bSteamworksGameServerConnected = false;
SessionInt->GameServerSteamId = nullptr;
```

Additional logging confirmed the problem:

```text
LogOnline: Unexpected GSPolicyResponse callback
LogTemp: Connected=0 SteamIdPtrValid=0 SteamIdValid=0 PolicyReceived=1
LogBlueprintUserMessages: Dedicated Server:  Failed to create session.
```

The Steam GameServer connected callback was being received by `SocketSubsystemSteam`, but `OnlineSubsystemSteam` did not have a corresponding `OnSteamServersConnectedGS` callback to update the session interface state.

## 🛠️ How to fix

>[!IMPORTANT]
>This fix requires an Unreal Engine source build because it modifies OnlineSubsystemSteam.
>A GameServer connected callback was added to `FOnlineAsyncTaskManagerSteam`.
>
>If you do not want to follow the manual steps below, you can copy this repository's `Engine` folder contents into the `Engine` folder of your Unreal Engine source build.

### 📄 OnlineAsyncTaskManagerSteam.h

Add the missing GameServer callback near the other GameServer callbacks:

```cpp
STEAM_GAMESERVER_CALLBACK(FOnlineAsyncTaskManagerSteam, OnSteamServersConnectedGS, SteamServersConnected_t, OnSteamServersConnectedGSCallback);
```

Initialize it in the constructor:

```cpp
OnSteamServersConnectedGSCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersConnectedGS),
```

Example placement:

```cpp
FOnlineAsyncTaskManagerSteam(class FOnlineSubsystemSteam* InOnlineSubsystem) :
	OnSteamServersConnectedCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersConnected),
	OnSteamServersDisconnectedCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersDisconnected),
	OnSteamServersConnectedGSCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersConnectedGS),
	OnSteamServersDisconnectedGSCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersDisconnectedGS),
	OnSteamServersConnectFailureGSCallback(this, &FOnlineAsyncTaskManagerSteam::OnSteamServersConnectFailureGS),
	OnPolicyResponseGSCallback(this, &FOnlineAsyncTaskManagerSteam::OnPolicyResponseGS),
	SteamSubsystem(InOnlineSubsystem)
{
}
```

### 📄 OnlineAsyncTaskManagerSteam.cpp

Add the missing callback implementation:

```cpp
void FOnlineAsyncTaskManagerSteam::OnSteamServersConnectedGS(SteamServersConnected_t* CallbackData)
{
	FOnlineSessionSteamPtr SessionInt =
		StaticCastSharedPtr<FOnlineSessionSteam>(SteamSubsystem->GetSessionInterface());

	if (SessionInt.IsValid())
	{
		SessionInt->bSteamworksGameServerConnected = true;
		SessionInt->GameServerSteamId =
			FUniqueNetIdSteam::Create(SteamGameServer()->GetSteamID());

		UE_LOG_ONLINE(
			Log,
			TEXT("Steam GameServer connected GS. SteamId=%s"),
			*SessionInt->GameServerSteamId->ToDebugString()
		);
	}

	SteamSubsystem->TriggerOnSteamServerLoginCompletedDelegates(true);
}
```

> [!IMPORTANT]
>
> In addition to the engine changes described above, the dedicated server executable must be distributed together with the Steam runtime libraries.
>
> The following files are required next to the dedicated server executable:
>
> ```text
> steam_appid.txt        (containing: your_appid)
> steam_api64.dll
> steamclient64.dll
> tier0_s64.dll
> vstdlib_s64.dll
> ```
>
> Without these files, the Steam GameServer API may fail to initialize correctly, producing logs similar to:
>
> ```text
> Steam Dedicated Server API failed to initialize.
> STEAM: [AppId: 0] Game Server API initialized 0
> STEAM: Failed to initialize Steam
> ```
>
> These files must be located in the same directory as the dedicated server executable (`Binaries\Win64\SoulGameServer.exe`) or otherwise be discoverable through the system search path.
>
> SoulGame adds these runtime dependencies automatically from `SoulGame.Build.cs`: `steam_appid.txt` is generated from `UE_PROJECT_STEAMPRODUCTNAME`, `steam_api64.dll` is copied from the Unreal Engine Steamworks runtime, and the remaining Steam DLLs are copied from the local Steam installation.

> [!NOTE]
> Make sure the required UDP ports are open on the server firewall and router/NAT.
> At minimum, open:
> * the Unreal Engine game port, usually 7777/UDP unless changed with -port=...;
> * the Steam query port, usually 27015/UDP unless changed with -QueryPort=.... \
> Example:
>  ```text
> SoulGameServer.exe -port=7777 -QueryPort=27015
> ```
> If these ports are blocked, the server may start correctly and log on to Steam, but clients may fail to discover or join it.

> [!WARNING]
>
> Steam dedicated server discovery through `FindSessions()` may work **only in packaged Client/Game builds**.
>
> When running the game from **Unreal Editor** (PIE or Standalone), the search may fail to find dedicated servers even if:
>
> * the server is correctly published to the Steam master server;
> * the server appears in Steam server queries;
> * `ServerRules` are downloaded successfully;
> * joining through `open steam.<SteamId>:<Port>` works correctly.
>
> The reason is that `UE_PROJECT_STEAMPRODUCTNAME`, `UE_PROJECT_STEAMGAMEDIR`, and `UE_PROJECT_STEAMGAMEDESC` are compile-time definitions that are configured in:
>
> ```csharp
> SoulGame.Target.cs
> SoulGameClient.Target.cs
> SoulGameServer.Target.cs
> ```
>
> but **not** in:
>
> ```csharp
> SoulGameEditor.Target.cs
> ```
>
> As a consequence, the editor may search Steam servers using different values for `AppId` or `GameDir`, causing the dedicated server to be filtered out before it reaches the final search results.
>
> Packaged Client/Game builds use the correct target definitions and therefore discover the server correctly.

## 👥 Steam dedicated server player count

Steam dedicated server search results were also reporting `0` current players even when clients were connected.

The root cause is in `OnlineSubsystemSteam`: Steam server browser data uses `gameserveritem_t::m_nPlayers`, while Unreal's Steam session implementation was not maintaining and republishing `NumOpenPublicConnections` / `NumOpenPrivateConnections` when players were registered or unregistered. The Steam server rule keys for total/open connection counts were also present in the engine source but commented out.

The engine fix updates `FOnlineSessionSteam::RegisterPlayers()` and `FOnlineSessionSteam::UnregisterPlayers()` so they mirror `OnlineSubsystemNull` connection-count behavior. When the session is an advertised dedicated server host, the code queues `FOnlineAsyncTaskSteamUpdateServer(..., true, Session->SessionSettings)` to refresh the published Steam server rules.

`OnlineSessionAsyncServerSteam.cpp` now publishes and reads these Steam server rule keys:

```text
NUMPUBCONN
NUMPRIVCONN
NUMOPENPUBCONN
NUMOPENPRIVCONN
```

### Modified engine code

`OnlineSessionInterfaceSteam.cpp` - `FOnlineSessionSteam::RegisterPlayers()`:

```cpp
bool bNeedsOnlineDataRefresh = false;

// ...

Session->RegisteredPlayers.Add(PlayerId);

// update number of open connections
if (Session->NumOpenPublicConnections > 0)
{
	Session->NumOpenPublicConnections--;
	bNeedsOnlineDataRefresh = true;
}
else if (Session->NumOpenPrivateConnections > 0)
{
	Session->NumOpenPrivateConnections--;
	bNeedsOnlineDataRefresh = true;
}

// ...

if (bNeedsOnlineDataRefresh && SessionInfo->SessionType == ESteamSession::AdvertisedSessionHost)
{
	SteamSubsystem->QueueAsyncTask(new FOnlineAsyncTaskSteamUpdateServer(SteamSubsystem, SessionName, true, Session->SessionSettings));
}
```

`OnlineSessionInterfaceSteam.cpp` - `FOnlineSessionSteam::UnregisterPlayers()`:

```cpp
bool bNeedsOnlineDataRefresh = false;

// ...

Session->RegisteredPlayers.RemoveAtSwap(RegistrantIndex);
UnregisterVoice(*PlayerId);

// update number of open connections
if (Session->NumOpenPublicConnections < Session->SessionSettings.NumPublicConnections)
{
	Session->NumOpenPublicConnections++;
	bNeedsOnlineDataRefresh = true;
}
else if (Session->NumOpenPrivateConnections < Session->SessionSettings.NumPrivateConnections)
{
	Session->NumOpenPrivateConnections++;
	bNeedsOnlineDataRefresh = true;
}

// ...

if (bNeedsOnlineDataRefresh && SessionInfo->SessionType == ESteamSession::AdvertisedSessionHost)
{
	SteamSubsystem->QueueAsyncTask(new FOnlineAsyncTaskSteamUpdateServer(SteamSubsystem, SessionName, true, Session->SessionSettings));
}
```

`OnlineSessionAsyncServerSteam.cpp` - `GetServerKeyValuePairsFromSessionSettings()`:

```cpp
KeyValuePairs.Add(STEAMKEY_NUMPUBLICCONNECTIONS, FString::FromInt(SessionSettings.NumPublicConnections));
KeyValuePairs.Add(STEAMKEY_NUMPRIVATECONNECTIONS, FString::FromInt(SessionSettings.NumPrivateConnections));
```

`OnlineSessionAsyncServerSteam.cpp` - `GetServerKeyValuePairsFromSession()`:

```cpp
KeyValuePairs.Add(STEAMKEY_NUMOPENPRIVATECONNECTIONS, FString::FromInt(Session->NumOpenPrivateConnections));
KeyValuePairs.Add(STEAMKEY_NUMOPENPUBLICCONNECTIONS, FString::FromInt(Session->NumOpenPublicConnections));
```

`OnlineSessionAsyncServerSteam.cpp` - `FPendingSearchResultSteam::FillSessionFromServerRules()`:

```cpp
if (FCStringAnsi::Stricmp(TCHAR_TO_ANSI(*It.Key()), STEAMKEY_NUMPUBLICCONNECTIONS) == 0)
{
	Session->SessionSettings.NumPublicConnections = FCString::Atoi(*It.Value());
}
else if (FCStringAnsi::Stricmp(TCHAR_TO_ANSI(*It.Key()), STEAMKEY_NUMPRIVATECONNECTIONS) == 0)
{
	Session->SessionSettings.NumPrivateConnections = FCString::Atoi(*It.Value());
}
else if (FCStringAnsi::Stricmp(TCHAR_TO_ANSI(*It.Key()), STEAMKEY_NUMOPENPRIVATECONNECTIONS) == 0)
{
	Session->NumOpenPrivateConnections = FCString::Atoi(*It.Value());
}
else if (FCStringAnsi::Stricmp(TCHAR_TO_ANSI(*It.Key()), STEAMKEY_NUMOPENPUBLICCONNECTIONS) == 0)
{
	Session->NumOpenPublicConnections = FCString::Atoi(*It.Value());
}
```

This makes session search results expose the Unreal-maintained open slot counts, so UI code that computes current players as `NumPublicConnections - NumOpenPublicConnections` stays correct even if Steam's native `m_nPlayers` value remains stale.


## ✅ Result

After applying the fix, Steam dedicated server session creation completed successfully:

```text
LogOnline: STEAM: Steam GameServer connected GS. SteamId=Server[...]
LogOnlineSession: Display: OSS: Session creation completed. Automatic start is turned on, starting session now.
LogBlueprintUserMessages: Dedicated Server: Session successfully created.
```

## 📝 Notes

This fix was tested with:

```ini
+NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="/Script/SteamSockets.SteamSocketsNetDriver",DriverClassNameFallback="/Script/OnlineSubsystemUtils.IpNetDriver")
```

This appears to be a missing bridge between the Steam GameServer connected callback and the OnlineSubsystemSteam session state when using Steam dedicated servers.
