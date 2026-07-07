# DIS Example C++ Migration Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a maintainable C++ migration path from `DISForUnrealExample-ue5` into `cesium_dis_open` without importing the example Blueprint runtime as the core implementation.

**Architecture:** Keep the current Cesium + GRILL DIS C++ receive/display pipeline, but split `ACesiumDISDemoManager` into settings, network, routing, visual mapping, entity receive, and camera-view responsibilities. The first implementation slice must make defaults, socket lifecycle, PDU filtering, and visual mapping testable before adding richer viewer modes, labels, icons, trails, or sending roles.

**Tech Stack:** Unreal Engine 5.7 C++, GRILL `DISRuntime`, CesiumRuntime, Slate, DeveloperSettings, GameInstanceSubsystems, Unreal Automation Tests.

---

## Current Findings From Updated Guide

- `docs/DISForUnrealExample_Cpp_Migration_Guide.md` now explicitly warns that the reference project is not a directly portable authority: its README, `.uproject`, plugin state, duplicate config sections, and asset naming disagree.
- Current project already has a stronger C++ baseline, but `ACesiumDISDemoManager` still owns networking, PDU callbacks, entity registry, Slate UI, camera input, and visual profile resolution.
- `Config/DefaultGame.ini` currently conflicts with C++ defaults: GRILL `ExerciseID=0` and `AutoReceivePort=3000`, while C++ uses `ExerciseID=1` and `UDPPort=3001`.
- `DISClassMappings` are present only as GRILL config data and HUD display metadata; they are not yet used to choose current project meshes or actor classes.
- Empty files `Source/cesium_dis/DIS/UDPSocketReceiver.*`, `Source/cesium_dis/DIS/DISPduParser.*`, and `Source/cesium_dis/DIS/DISTypes.h` can mislead future work toward a custom DIS parser even though the project uses GRILL.
- The UI input issue reported by the user is related to direct `GameAndUI` / `GameOnly` switching and panel hit testing inside `ACesiumDISDemoManager`; it should be solved as part of an input routing and panel-boundary cleanup rather than adding ad-hoc widget hacks.

## File Structure

### New Files

- `Source/cesium_dis/DIS/CesiumDISSettings.h`: `UDeveloperSettings` and settings structs for receive/send defaults, movement, entity timeout, and startup behavior.
- `Source/cesium_dis/DIS/CesiumDISNetworkTypes.h`: pure C++ status/result structs and helpers that can be tested without opening sockets.
- `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.h`: `UGameInstanceSubsystem` API for receive socket lifecycle and status.
- `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.cpp`: GRILL `UUDPSubsystem` integration, open/close/restart receive socket, effective-setting logging.
- `Source/cesium_dis/DIS/CesiumDISPduRouter.h`: router delegates and filter helpers for Entity State, Entity State Update, and Remove Entity PDUs.
- `Source/cesium_dis/DIS/CesiumDISPduRouter.cpp`: binds/unbinds GRILL `UPDUProcessor`, applies Exercise/Site/Application filtering, broadcasts project events.
- `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`: `UDeveloperSettings` mapping DIS `FEntityType` to current project visual profiles.
- `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`: exact/wildcard mapping resolution, duplicate validation, fallback profile creation.
- `Source/cesium_dis/DIS/CesiumDISCameraTypes.h`: `ECesiumDISEntityViewMode` and view-mode text helpers.
- `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`: camera rig API for DirectView, LocalOrbit, WorldOrbit, and FreeFlying transitions.
- `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`: camera input handling and view target restoration logic.
- `Source/cesium_dis/DIS/CesiumDISReceiveComponent.h`: per-entity PDU state, dead reckoning, jump rejection, and HUD source data.
- `Source/cesium_dis/DIS/CesiumDISReceiveComponent.cpp`: implementation moved out of `ACesiumDISEntityActor` after the network/visual slices are stable.
- `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`: default settings and config consistency tests.
- `Source/cesium_dis/Private/Tests/CesiumDISNetworkTypesTests.cpp`: socket status/result helper tests.
- `Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp`: PDU filtering and remove-key tests.
- `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`: exact match, wildcard match, fallback, duplicate validation tests.
- `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`: view mode text and selected-entity invalidation tests.

### Modified Files

- `Config/DefaultGame.ini`: keep only the active `[/Script/DISRuntime.DISRuntimeSettings]` section for GRILL compatibility, align effective defaults with current C++ settings, and add `[/Script/cesium_dis.CesiumDISSettings]` plus `[/Script/cesium_dis.CesiumDISEntityVisualSettings]` sections.
- `Source/cesium_dis/cesium_dis.Build.cs`: add `DeveloperSettings` if required by UE module resolution.
- `Source/cesium_dis/DIS/CesiumDISDemoManager.h`: remove direct GRILL subsystem ownership after subsystem/router migration; keep demo entry, UI, entity registry, selected entity, and high-level commands.
- `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`: initialize from `UCesiumDISSettings`, call `UCesiumDISNetworkSubsystem`, subscribe to `UCesiumDISPduRouter`, resolve visuals through `UCesiumDISEntityVisualSettings`, and reduce direct input handling.
- `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`: replace `ToString()` based default entity-type checks with explicit helper functions.
- `Source/cesium_dis/DIS/CesiumDISEntityActor.h`: add camera view mode hooks, expose selected/destroyed state hooks, and in Task 10 delegate PDU movement to `UCesiumDISReceiveComponent`.
- `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`: keep visual application and Cesium anchoring initially; in Task 10 move PDU state/dead reckoning into receive component.
- `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`: add network status fields from subsystem, including `bReceiveSocketOpen`, receive address, port, and error text.
- `Source/cesium_dis/DIS/CesiumDISEntityHudData.h`: add latitude/longitude/height/distance fields only when implementing the visual enhancement phase.
- `Source/cesium_dis/DIS/UDPSocketReceiver.h`, `Source/cesium_dis/DIS/UDPSocketReceiver.cpp`, `Source/cesium_dis/DIS/DISPduParser.h`, `Source/cesium_dis/DIS/DISPduParser.cpp`, `Source/cesium_dis/DIS/DISTypes.h`: delete these empty files or replace them with short deprecation comments in the cleanup task.

### Out-Of-Scope Files

- `Source/cesium_dis/DIS/CesiumDISSenderComponent.*`: planned only after receive/display, mapping, and camera viewer are stable.
- `Source/cesium_dis/DIS/CesiumDISWorldSettings.*`: planned only after DIS receive/display migration because Cesium Ion/TMS configuration is not on the critical path for entity binding.
- JSBSim or vehicle Pawn files: explicitly out of scope until a separate sender/role spec exists.

---

## Task 1: Lock Effective Defaults

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISSettings.h`
- Modify: `Config/DefaultGame.ini`
- Modify: `Source/cesium_dis/cesium_dis.Build.cs`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`

- [ ] **Step 1: Add failing default settings test**

Create `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISSettings.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISSettingsDefaultsTest, "cesium_dis.DIS.Settings.Defaults", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISSettingsDefaultsTest::RunTest(const FString& Parameters)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	TestNotNull(TEXT("Settings object exists"), Settings);
	TestEqual(TEXT("Receive address defaults to all interfaces"), Settings->Receive.ReceiveAddress, FString(TEXT("0.0.0.0")));
	TestEqual(TEXT("Receive port defaults to reference sender port"), Settings->Receive.ReceivePort, 3001);
	TestEqual(TEXT("Exercise ID defaults to active demo exercise"), static_cast<int32>(Settings->Receive.ExerciseID), 1);
	TestFalse(TEXT("Auto connect receive is disabled; demo UI/subsystem controls socket"), Settings->Receive.bAutoConnectReceive);
	TestTrue(TEXT("Loopback receive is enabled for local DIS testing"), Settings->Receive.bAllowLoopback);
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Settings.Defaults; Quit"
```

Expected: compile fails because `CesiumDISSettings.h` does not exist.

- [ ] **Step 3: Add settings type**

Create `Source/cesium_dis/DIS/CesiumDISSettings.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CesiumDISVisualProfile.h"
#include "CesiumDISSettings.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISReceiveSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAutoConnectReceive = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	FString ReceiveAddress = TEXT("0.0.0.0");

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 ReceivePort = 3001;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bAllowLoopback = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Receive")
	bool bReceiveMulticast = false;
};

USTRUCT(BlueprintType)
struct FCesiumDISSendSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "65535"))
	uint16 SiteID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "0", ClampMax = "65535"))
	uint16 ApplicationID = 1;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send")
	bool bAutoConnectSend = false;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send")
	FString SendAddress = TEXT("127.0.0.1");

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Send", meta = (ClampMin = "1024", ClampMax = "65535"))
	int32 SendPort = 3001;
};

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS"))
class CESIUM_DIS_API UCesiumDISSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Receive")
	FCesiumDISReceiveSettings Receive;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Send")
	FCesiumDISSendSettings Send;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Entity", meta = (ClampMin = "1.0"))
	float EntityTimeoutSeconds = 30.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Movement")
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
};
```

- [ ] **Step 4: Add DeveloperSettings dependency if build requires it**

Modify `Source/cesium_dis/cesium_dis.Build.cs` dependency list to include `DeveloperSettings`:

```csharp
"DeveloperSettings",
```

- [ ] **Step 5: Align INI defaults**

Modify `Config/DefaultGame.ini` so the active GRILL section and current project settings agree:

```ini
[/Script/DISRuntime.DISRuntimeSettings]
ExerciseID=1
SiteID=0
ApplicationID=0
AutoConnectSend=False
AutoSendIPAddress=127.0.0.1
AutoSendPort=3001
AutoConnectReceive=False
AutoReceiveIPAddress=0.0.0.0
AutoReceivePort=3001

[/Script/cesium_dis.CesiumDISSettings]
Receive=(ExerciseID=1,bAutoConnectReceive=False,ReceiveAddress="0.0.0.0",ReceivePort=3001,bAllowLoopback=True,bReceiveMulticast=False)
Send=(ExerciseID=1,SiteID=1,ApplicationID=1,bAutoConnectSend=False,SendAddress="127.0.0.1",SendPort=3001)
EntityTimeoutSeconds=30.000000
MovementMode=DeadReckoningSmoothed
```

Keep existing `+DISClassMappings=` entries under `[/Script/DISRuntime.DISRuntimeSettings]`.

- [ ] **Step 6: Run settings test**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Settings.Defaults; Quit"
```

Expected: `Result={成功}`.

- [ ] **Step 7: Build editor target**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: `Result: Succeeded`. If Live Coding blocks the build, close the editor or press `Ctrl+Alt+F11` and rerun.

---

## Task 2: Move Socket Lifecycle To Network Subsystem

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISNetworkTypes.h`
- Create: `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.h`
- Create: `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISNetworkTypesTests.cpp`

- [ ] **Step 1: Write failing network type test**

Create `Source/cesium_dis/Private/Tests/CesiumDISNetworkTypesTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISNetworkTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISNetworkStatusTest, "cesium_dis.DIS.Network.StatusHelpers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISNetworkStatusTest::RunTest(const FString& Parameters)
{
	FCesiumDISReceiveSocketStatus Status;
	TestFalse(TEXT("Default status is closed"), Status.IsListening());
	Status.ReceiveSocketID = 7;
	Status.Address = TEXT("0.0.0.0");
	Status.Port = 3001;
	TestTrue(TEXT("Non-negative socket id means listening"), Status.IsListening());
	TestEqual(TEXT("Endpoint text includes address and port"), Status.GetEndpointText(), FString(TEXT("0.0.0.0:3001")));
	Status.ReceiveSocketID = INDEX_NONE;
	Status.LastError = TEXT("Failed to listen");
	TestFalse(TEXT("INDEX_NONE means closed"), Status.IsListening());
	TestEqual(TEXT("Error text is preserved"), Status.LastError, FString(TEXT("Failed to listen")));
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Network.StatusHelpers; Quit"
```

Expected: compile fails because `CesiumDISNetworkTypes.h` does not exist.

- [ ] **Step 3: Add network status type**

Create `Source/cesium_dis/DIS/CesiumDISNetworkTypes.h`:

```cpp
#pragma once

#include "CoreMinimal.h"

struct FCesiumDISReceiveSocketStatus
{
	int32 ReceiveSocketID = INDEX_NONE;
	FString Address = TEXT("0.0.0.0");
	int32 Port = 3001;
	FString LastError;

	bool IsListening() const
	{
		return ReceiveSocketID != INDEX_NONE;
	}

	FString GetEndpointText() const
	{
		return FString::Printf(TEXT("%s:%d"), *Address, Port);
	}
};
```

- [ ] **Step 4: Add network subsystem API**

Create `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CesiumDISNetworkTypes.h"
#include "CesiumDISSettings.h"
#include "CesiumDISNetworkSubsystem.generated.h"

class UUDPSubsystem;

UCLASS()
class CESIUM_DIS_API UCesiumDISNetworkSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	bool StartReceive(const FCesiumDISReceiveSettings& Settings);

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	void StopReceive();

	UFUNCTION(BlueprintCallable, Category = "Cesium DIS|Network")
	bool RestartReceive(const FCesiumDISReceiveSettings& Settings);

	const FCesiumDISReceiveSocketStatus& GetReceiveStatus() const { return ReceiveStatus; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UUDPSubsystem> UdpSubsystem = nullptr;

	FCesiumDISReceiveSocketStatus ReceiveStatus;
};
```

- [ ] **Step 5: Implement GRILL socket lifecycle**

Create `Source/cesium_dis/DIS/CesiumDISNetworkSubsystem.cpp`:

```cpp
#include "CesiumDISNetworkSubsystem.h"

#include "Engine/GameInstance.h"
#include "UDPSubsystem.h"

void UCesiumDISNetworkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UdpSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UUDPSubsystem>() : nullptr;
}

void UCesiumDISNetworkSubsystem::Deinitialize()
{
	StopReceive();
	UdpSubsystem = nullptr;
	Super::Deinitialize();
}

bool UCesiumDISNetworkSubsystem::StartReceive(const FCesiumDISReceiveSettings& Settings)
{
	ReceiveStatus.Address = Settings.ReceiveAddress;
	ReceiveStatus.Port = Settings.ReceivePort;
	ReceiveStatus.LastError.Empty();

	if (ReceiveStatus.IsListening())
	{
		return true;
	}

	if (!UdpSubsystem)
	{
		ReceiveStatus.LastError = TEXT("GRILL UDP subsystem is unavailable");
		return false;
	}

	FReceiveSocketSettings SocketSettings;
	SocketSettings.bAllowLoopback = Settings.bAllowLoopback;
	SocketSettings.bReceiveDataOnGameThread = true;
	SocketSettings.SocketDescription = TEXT("cesium_dis_receive_socket");

	int32 NewSocketID = INDEX_NONE;
	if (!UdpSubsystem->OpenReceiveSocket(SocketSettings, NewSocketID, Settings.ReceiveAddress, Settings.ReceivePort))
	{
		ReceiveStatus.ReceiveSocketID = INDEX_NONE;
		ReceiveStatus.LastError = FString::Printf(TEXT("Failed to listen on %s:%d"), *Settings.ReceiveAddress, Settings.ReceivePort);
		return false;
	}

	ReceiveStatus.ReceiveSocketID = NewSocketID;
	UE_LOG(LogTemp, Log, TEXT("Cesium DIS receive socket listening on %s:%d ExerciseID=%d"), *Settings.ReceiveAddress, Settings.ReceivePort, Settings.ExerciseID);
	return true;
}

void UCesiumDISNetworkSubsystem::StopReceive()
{
	if (UdpSubsystem && ReceiveStatus.IsListening())
	{
		UdpSubsystem->CloseReceiveSocket(ReceiveStatus.ReceiveSocketID);
	}
	ReceiveStatus.ReceiveSocketID = INDEX_NONE;
}

bool UCesiumDISNetworkSubsystem::RestartReceive(const FCesiumDISReceiveSettings& Settings)
{
	StopReceive();
	return StartReceive(Settings);
}
```

- [ ] **Step 6: Wire DemoManager to subsystem**

Modify `Source/cesium_dis/DIS/CesiumDISDemoManager.h`:

```cpp
class UCesiumDISNetworkSubsystem;
```

Replace `UUDPSubsystem` member with:

```cpp
UPROPERTY(Transient)
TObjectPtr<UCesiumDISNetworkSubsystem> NetworkSubsystem = nullptr;
```

Remove `ReceiveSocketID` and use `NetworkSubsystem->GetReceiveStatus()` for status.

- [ ] **Step 7: Update DemoManager BeginPlay and socket methods**

Modify `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`:

```cpp
#include "CesiumDISNetworkSubsystem.h"
#include "CesiumDISSettings.h"
```

In `BeginPlay`, replace direct `UUDPSubsystem` lookup with:

```cpp
if (UGameInstance* GameInstance = GetGameInstance())
{
	NetworkSubsystem = GameInstance->GetSubsystem<UCesiumDISNetworkSubsystem>();
	PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
}

const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
if (Settings)
{
	ListenAddress = Settings->Receive.ReceiveAddress;
	UDPPort = Settings->Receive.ReceivePort;
	ExerciseID = Settings->Receive.ExerciseID;
	EntityTimeoutSeconds = Settings->EntityTimeoutSeconds;
	MovementMode = Settings->MovementMode;
	bStartListeningOnBeginPlay = Settings->Receive.bAutoConnectReceive;
}
```

Replace `StartListening` body:

```cpp
bool ACesiumDISDemoManager::StartListening()
{
	if (!NetworkSubsystem)
	{
		SetWarning(TEXT("Cesium DIS network subsystem is unavailable"));
		return false;
	}

	FCesiumDISReceiveSettings Settings;
	Settings.ReceiveAddress = ListenAddress;
	Settings.ReceivePort = UDPPort;
	Settings.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
	Settings.bAllowLoopback = true;

	const bool bStarted = NetworkSubsystem->StartReceive(Settings);
	SetWarning(NetworkSubsystem->GetReceiveStatus().LastError);
	return bStarted;
}
```

Replace `StopListening` body:

```cpp
void ACesiumDISDemoManager::StopListening()
{
	if (NetworkSubsystem)
	{
		NetworkSubsystem->StopReceive();
	}
}
```

- [ ] **Step 8: Update status snapshot**

Modify `Source/cesium_dis/DIS/CesiumDISStatusTypes.h`:

```cpp
UPROPERTY(BlueprintReadOnly, Category = "Cesium DIS|Status")
bool bReceiveSocketOpen = false;
```

In `GetStatusSnapshot`, set listening from subsystem:

```cpp
if (NetworkSubsystem)
{
	const FCesiumDISReceiveSocketStatus& ReceiveStatus = NetworkSubsystem->GetReceiveStatus();
	Snapshot.bListening = ReceiveStatus.IsListening();
	Snapshot.bReceiveSocketOpen = ReceiveStatus.IsListening();
	Snapshot.ListenAddress = ReceiveStatus.Address;
	Snapshot.ListenPort = ReceiveStatus.Port;
	if (!ReceiveStatus.LastError.IsEmpty())
	{
		Snapshot.LastWarning = ReceiveStatus.LastError;
	}
}
```

- [ ] **Step 9: Run network tests and build**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Network.StatusHelpers; Quit"
```

Expected: `Result={成功}`.

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: `Result: Succeeded`.

---

## Task 3: Add PDU Router And Filtering Tests

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISPduRouter.h`
- Create: `Source/cesium_dis/DIS/CesiumDISPduRouter.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp`

- [ ] **Step 1: Write failing filter tests**

Create `Source/cesium_dis/Private/Tests/CesiumDISPduRouterTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISPduRouter.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISPduRouterFilterTest, "cesium_dis.DIS.PduRouter.Filtering", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISPduRouterFilterTest::RunTest(const FString& Parameters)
{
	FCesiumDISPduFilter Filter;
	Filter.ExerciseID = 1;
	Filter.bFilterSiteID = false;
	Filter.bFilterApplicationID = false;

	FEntityStatePDU Pdu;
	Pdu.ExerciseID = 1;
	Pdu.EntityID.Site = 10;
	Pdu.EntityID.Application = 20;
	Pdu.EntityID.Entity = 30;
	TestTrue(TEXT("Matching exercise passes"), Filter.Accepts(Pdu));

	Pdu.ExerciseID = 2;
	TestFalse(TEXT("Different exercise is rejected"), Filter.Accepts(Pdu));

	Pdu.ExerciseID = 1;
	Filter.bFilterSiteID = true;
	Filter.SiteID = 11;
	TestFalse(TEXT("Site filter rejects mismatched site"), Filter.Accepts(Pdu));

	Filter.SiteID = 10;
	Filter.bFilterApplicationID = true;
	Filter.ApplicationID = 21;
	TestFalse(TEXT("Application filter rejects mismatched application"), Filter.Accepts(Pdu));

	Filter.ApplicationID = 20;
	TestTrue(TEXT("All enabled filters match"), Filter.Accepts(Pdu));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISPduRouterRemoveKeyTest, "cesium_dis.DIS.PduRouter.RemoveEntityKey", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISPduRouterRemoveKeyTest::RunTest(const FString& Parameters)
{
	FRemoveEntityPDU RemovePdu;
	RemovePdu.ReceivingEntityID.Site = 1;
	RemovePdu.ReceivingEntityID.Application = 2;
	RemovePdu.ReceivingEntityID.Entity = 3;

	const FEntityID Key = FCesiumDISPduFilter::GetRemoveEntityKey(RemovePdu);
	TestEqual(TEXT("Remove Entity uses ReceivingEntityID as current manager key"), Key.Entity, static_cast<uint16>(3));
	return true;
}

#endif
```

- [ ] **Step 2: Run test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.PduRouter; Quit"
```

Expected: compile fails because `CesiumDISPduRouter.h` does not exist.

- [ ] **Step 3: Add filter and router API**

Create `Source/cesium_dis/DIS/CesiumDISPduRouter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "PDUMasterInclude.h"
#include "UObject/Object.h"
#include "CesiumDISPduRouter.generated.h"

class UPDUProcessor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISEntityStatePduEvent, FEntityStatePDU, Pdu);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISEntityStateUpdatePduEvent, FEntityStateUpdatePDU, Pdu);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCesiumDISRemoveEntityPduEvent, FRemoveEntityPDU, Pdu);

USTRUCT(BlueprintType)
struct FCesiumDISPduFilter
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU", meta = (ClampMin = "0", ClampMax = "255"))
	uint8 ExerciseID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	bool bFilterSiteID = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	uint16 SiteID = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	bool bFilterApplicationID = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|PDU")
	uint16 ApplicationID = 0;

	bool Accepts(const FEntityStatePDU& Pdu) const
	{
		return Pdu.ExerciseID == ExerciseID
			&& (!bFilterSiteID || Pdu.EntityID.Site == SiteID)
			&& (!bFilterApplicationID || Pdu.EntityID.Application == ApplicationID);
	}

	bool Accepts(const FEntityStateUpdatePDU& Pdu) const
	{
		return Pdu.ExerciseID == ExerciseID
			&& (!bFilterSiteID || Pdu.EntityID.Site == SiteID)
			&& (!bFilterApplicationID || Pdu.EntityID.Application == ApplicationID);
	}

	static FEntityID GetRemoveEntityKey(const FRemoveEntityPDU& Pdu)
	{
		return Pdu.ReceivingEntityID;
	}
};

UCLASS()
class CESIUM_DIS_API UCesiumDISPduRouter : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISEntityStatePduEvent OnEntityState;

	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISEntityStateUpdatePduEvent OnEntityStateUpdate;

	UPROPERTY(BlueprintAssignable, Category = "Cesium DIS|PDU")
	FCesiumDISRemoveEntityPduEvent OnRemoveEntity;

	void Bind(UPDUProcessor* InProcessor, const FCesiumDISPduFilter& InFilter);
	void Unbind();
	void SetFilter(const FCesiumDISPduFilter& InFilter) { Filter = InFilter; }

private:
	UFUNCTION()
	void HandleEntityStatePDU(FEntityStatePDU Pdu);

	UFUNCTION()
	void HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu);

	UFUNCTION()
	void HandleRemoveEntityPDU(FRemoveEntityPDU Pdu);

	UPROPERTY(Transient)
	TObjectPtr<UPDUProcessor> Processor = nullptr;

	FCesiumDISPduFilter Filter;
};
```

- [ ] **Step 4: Implement router binding**

Create `Source/cesium_dis/DIS/CesiumDISPduRouter.cpp`:

```cpp
#include "CesiumDISPduRouter.h"

#include "PDUProcessor.h"

void UCesiumDISPduRouter::Bind(UPDUProcessor* InProcessor, const FCesiumDISPduFilter& InFilter)
{
	Unbind();
	Processor = InProcessor;
	Filter = InFilter;
	if (!Processor)
	{
		return;
	}
	Processor->OnEntityStatePDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleEntityStatePDU);
	Processor->OnEntityStateUpdatePDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleEntityStateUpdatePDU);
	Processor->OnRemoveEntityPDUProcessed.AddDynamic(this, &UCesiumDISPduRouter::HandleRemoveEntityPDU);
}

void UCesiumDISPduRouter::Unbind()
{
	if (Processor)
	{
		Processor->OnEntityStatePDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleEntityStatePDU);
		Processor->OnEntityStateUpdatePDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleEntityStateUpdatePDU);
		Processor->OnRemoveEntityPDUProcessed.RemoveDynamic(this, &UCesiumDISPduRouter::HandleRemoveEntityPDU);
	}
	Processor = nullptr;
}

void UCesiumDISPduRouter::HandleEntityStatePDU(FEntityStatePDU Pdu)
{
	if (Filter.Accepts(Pdu))
	{
		OnEntityState.Broadcast(Pdu);
	}
}

void UCesiumDISPduRouter::HandleEntityStateUpdatePDU(FEntityStateUpdatePDU Pdu)
{
	if (Filter.Accepts(Pdu))
	{
		OnEntityStateUpdate.Broadcast(Pdu);
	}
}

void UCesiumDISPduRouter::HandleRemoveEntityPDU(FRemoveEntityPDU Pdu)
{
	OnRemoveEntity.Broadcast(Pdu);
}
```

- [ ] **Step 5: Wire DemoManager through router**

Modify `Source/cesium_dis/DIS/CesiumDISDemoManager.h`:

```cpp
class UCesiumDISPduRouter;
```

Add member:

```cpp
UPROPERTY(Transient)
TObjectPtr<UCesiumDISPduRouter> PduRouter = nullptr;
```

In `BeginPlay`, after `PduProcessor` lookup:

```cpp
PduRouter = NewObject<UCesiumDISPduRouter>(this);
FCesiumDISPduFilter Filter;
Filter.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
PduRouter->OnEntityState.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStatePDU);
PduRouter->OnEntityStateUpdate.AddDynamic(this, &ACesiumDISDemoManager::HandleEntityStateUpdatePDU);
PduRouter->OnRemoveEntity.AddDynamic(this, &ACesiumDISDemoManager::HandleRemoveEntityPDU);
PduRouter->Bind(PduProcessor, Filter);
```

Remove direct `PduProcessor->On...AddDynamic` calls.

In `EndPlay`, replace direct `PduProcessor->On...RemoveDynamic` calls with:

```cpp
if (PduRouter)
{
	PduRouter->Unbind();
}
```

- [ ] **Step 6: Remove duplicate ExerciseID checks from handlers**

In `ACesiumDISDemoManager::HandleEntityStatePDU` and `HandleEntityStateUpdatePDU`, remove the leading `if (Pdu.ExerciseID != ExerciseID) return;` blocks because router owns filtering.

- [ ] **Step 7: Update router filter when options change**

In `ApplyOptionsPanelValues`, after `ExerciseID` is parsed, add:

```cpp
if (PduRouter)
{
	FCesiumDISPduFilter Filter;
	Filter.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255));
	PduRouter->SetFilter(Filter);
}
```

- [ ] **Step 8: Run router tests and existing tests**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.PduRouter; Quit"
```

Expected: `Result={成功}`.

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.StateConverter; Automation RunTests cesium_dis.DIS.EntityHudData; Quit"
```

Expected: all existing tests still pass.

---

## Task 4: Replace String-Based EntityType Matching

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`

- [ ] **Step 1: Add failing profile matching tests**

Create or extend `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISVisualProfile.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualProfileMatchingTest, "cesium_dis.DIS.VisualProfile.Matching", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualProfileMatchingTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("F16-DEMO");
	Pdu.EntityType.EntityKind = 1;
	Pdu.EntityType.Domain = 2;
	Pdu.EntityType.Country = 225;
	Pdu.EntityType.Category = 1;
	Pdu.EntityType.Subcategory = 3;

	FCesiumDISVisualProfile WildcardProfile;
	WildcardProfile.Marking = TEXT("*");
	TestTrue(TEXT("Wildcard marking and default EntityType match"), WildcardProfile.Matches(Pdu));

	FCesiumDISVisualProfile EntityTypeProfile;
	EntityTypeProfile.Marking = TEXT("*");
	EntityTypeProfile.EntityTypeFilter = Pdu.EntityType;
	TestTrue(TEXT("Exact EntityType matches"), EntityTypeProfile.Matches(Pdu));

	EntityTypeProfile.EntityTypeFilter.Subcategory = 4;
	TestFalse(TEXT("Different EntityType does not match"), EntityTypeProfile.Matches(Pdu));

	FCesiumDISVisualProfile MarkingProfile;
	MarkingProfile.Marking = TEXT("f16-demo");
	TestTrue(TEXT("Marking match is case insensitive"), MarkingProfile.Matches(Pdu));
	return true;
}

#endif
```

- [ ] **Step 2: Run profile test**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualProfile.Matching; Quit"
```

Expected before implementation: may pass today by string comparison, but this test protects behavior during refactor.

- [ ] **Step 3: Replace `ToString()` matching helper**

Modify `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`:

```cpp
static bool IsDefaultEntityType(const FEntityType& EntityType)
{
	return EntityType.EntityKind == 0
		&& EntityType.Domain == 0
		&& EntityType.Country == 0
		&& EntityType.Category == 0
		&& EntityType.Subcategory == 0
		&& EntityType.Specific == 0
		&& EntityType.Extra == 0;
}

bool Matches(const FEntityStatePDU& Pdu) const
{
	const FString TrimmedMarking = Pdu.Marking.TrimStartAndEnd();
	const bool bMarkingMatches = Marking == TEXT("*") || Marking.Equals(TrimmedMarking, ESearchCase::IgnoreCase);
	const bool bEntityTypeMatches = IsDefaultEntityType(EntityTypeFilter) || EntityTypeFilter == Pdu.EntityType;
	return bMarkingMatches && bEntityTypeMatches;
}
```

- [ ] **Step 4: Run visual profile test**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualProfile.Matching; Quit"
```

Expected: `Result={成功}`.

---

## Task 5: Add C++ Visual Mapping Settings

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`
- Create: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Modify: `Config/DefaultGame.ini`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`

- [ ] **Step 1: Add failing visual settings tests**

Extend `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsResolveTest, "cesium_dis.DIS.VisualSettings.Resolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.Scale = 2.5f;
	Mapping.LabelOffset = FVector(0.0, 0.0, 500.0);

	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("VIPER-1");
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Exact EntityType mapping resolves"), bMatched);
	TestEqual(TEXT("Scale copied to profile"), Profile.Scale, 2.5f);
	TestEqual(TEXT("Label offset copied to profile"), Profile.LabelOffset, FVector(0.0, 0.0, 500.0));

	Pdu.EntityType.Subcategory = 99;
	TestFalse(TEXT("Unmatched EntityType returns false"), UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile));
	return true;
}
```

- [ ] **Step 2: Run visual settings test to verify it fails**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings.Resolve; Quit"
```

Expected: compile fails because visual settings types do not exist.

- [ ] **Step 3: Add visual settings declarations**

Create `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CesiumDISVisualProfile.h"
#include "CesiumDISEntityVisualSettings.generated.h"

class ACesiumDISEntityActor;

USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityType;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftClassPtr<ACesiumDISEntityActor> ActorClass;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString RuntimeGlbPath;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);
};

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS Entity Visuals"))
class CESIUM_DIS_API UCesiumDISEntityVisualSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISEntityTypeVisualMapping> EntityTypeMappings;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Visual")
	static bool ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile);

	bool ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const;
};
```

- [ ] **Step 4: Implement exact mapping resolution**

Create `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`:

```cpp
#include "CesiumDISEntityVisualSettings.h"

bool UCesiumDISEntityVisualSettings::ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile)
{
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		if (Mapping.EntityType == Pdu.EntityType)
		{
			OutProfile.Marking = TEXT("*");
			OutProfile.EntityTypeFilter = Mapping.EntityType;
			OutProfile.StaticMesh = Mapping.StaticMesh.LoadSynchronous();
			OutProfile.RuntimeGlbPath = Mapping.RuntimeGlbPath;
			OutProfile.Scale = Mapping.Scale;
			OutProfile.LabelOffset = Mapping.LabelOffset;
			return true;
		}
	}
	return false;
}

bool UCesiumDISEntityVisualSettings::ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const
{
	return ResolveFromMappings(EntityTypeMappings, Pdu, OutProfile);
}
```

- [ ] **Step 5: Use visual settings before actor-local profiles**

Modify `ACesiumDISDemoManager::ResolveVisualProfile`:

```cpp
if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
{
	FCesiumDISVisualProfile SettingsProfile;
	if (VisualSettings->ResolveVisualProfile(Pdu, SettingsProfile))
	{
		return SettingsProfile;
	}
}
```

Then keep existing `VisualProfiles` loop and default cone fallback.

- [ ] **Step 6: Add initial settings section**

Append to `Config/DefaultGame.ini`:

```ini
[/Script/cesium_dis.CesiumDISEntityVisualSettings]
; EntityTypeMappings should point to current-project meshes, not reference Blueprint class paths.
```

- [ ] **Step 7: Run visual mapping tests and build**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings; Automation RunTests cesium_dis.DIS.VisualProfile; Quit"
```

Expected: `Result={成功}` for both test groups.

---

## Task 6: Validate And Report Visual Mapping Coverage

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`

- [ ] **Step 1: Add failing duplicate validation test**

Extend visual settings tests:

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsValidationTest, "cesium_dis.DIS.VisualSettings.Validation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsValidationTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping First;
	First.EntityType.EntityKind = 1;
	First.EntityType.Domain = 2;
	First.EntityType.Country = 225;
	First.EntityType.Category = 1;

	FCesiumDISEntityTypeVisualMapping Duplicate = First;
	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ First, Duplicate }, Warnings);

	TestTrue(TEXT("Duplicate EntityType mapping emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("Duplicate EntityType"));
	}));
	return true;
}
```

- [ ] **Step 2: Add validation API**

Modify `CesiumDISEntityVisualSettings.h`:

```cpp
static void ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings);
```

- [ ] **Step 3: Implement duplicate and empty asset warnings**

Modify `CesiumDISEntityVisualSettings.cpp`:

```cpp
void UCesiumDISEntityVisualSettings::ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings)
{
	TSet<FString> SeenEntityTypes;
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const FString EntityTypeKey = Mapping.EntityType.ToString();
		if (SeenEntityTypes.Contains(EntityTypeKey))
		{
			OutWarnings.Add(FString::Printf(TEXT("Duplicate EntityType visual mapping: %s"), *EntityTypeKey));
		}
		SeenEntityTypes.Add(EntityTypeKey);

		if (Mapping.StaticMesh.IsNull() && Mapping.RuntimeGlbPath.IsEmpty() && Mapping.ActorClass.IsNull())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has no mesh, GLB, or actor class: %s"), *EntityTypeKey));
		}
	}
}
```

- [ ] **Step 4: Log validation once in DemoManager**

In `BeginPlay`, after settings initialization:

```cpp
if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
{
	TArray<FString> MappingWarnings;
	UCesiumDISEntityVisualSettings::ValidateMappings(VisualSettings->EntityTypeMappings, MappingWarnings);
	UE_LOG(LogTemp, Log, TEXT("Cesium DIS visual mappings: %d"), VisualSettings->EntityTypeMappings.Num());
	for (const FString& MappingWarning : MappingWarnings)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cesium DIS visual mapping: %s"), *MappingWarning);
	}
}
```

- [ ] **Step 5: Run validation test**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.VisualSettings.Validation; Quit"
```

Expected: `Result={成功}`.

---

## Task 7: Fix Panel Input Boundaries And UI Mode Ownership

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Create in a follow-up input-router task: `Source/cesium_dis/DIS/CesiumDISInputRouterComponent.h`
- Create in a follow-up input-router task: `Source/cesium_dis/DIS/CesiumDISInputRouterComponent.cpp`

- [ ] **Step 1: Preserve cursor while HUD panels are visible**

Modify `RestoreGameInputMode` so it does not blindly hide the cursor when entity/status panels are visible:

```cpp
const bool bAnyHudPanelVisible = StatusPanelWidget.IsValid() || EntitiesPanelWidget.IsValid() || SelectedEntityPanelWidget.IsValid();
if (bAnyHudPanelVisible)
{
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);
	PlayerController->bShowMouseCursor = true;
	PlayerController->bEnableClickEvents = true;
	PlayerController->bEnableMouseOverEvents = true;
	return;
}

PlayerController->SetInputMode(FInputModeGameOnly());
PlayerController->bShowMouseCursor = false;
```

- [ ] **Step 2: Ensure only visible panel rectangles block pointer input**

In `CreateEntitiesPanel`, keep root `SOverlay` transparent and put `SCesiumDISInputBlocker` only inside fixed-size bottom-right and bottom-left `SBox` panel slots. Do not wrap the full-screen root with `SCesiumDISInputBlocker`.

- [ ] **Step 3: Make HUD panel background widgets handle mouse down/up/wheel**

Ensure both the entity list panel and selected detail panel content root are `SCesiumDISInputBlocker`, not plain `SBorder`, so clicking blank space inside those panels does not fall through to Cesium map input.

- [ ] **Step 4: Keep modal options panel as full-screen blocker**

Keep `CreateOptionsPanel` full-screen blocker behavior, because the startup options dialog is modal and should prevent map interaction until hidden or capture starts.

- [ ] **Step 5: Manual PIE validation**

Run the editor manually and verify:

- Click blank space inside right-bottom entity list: cursor remains visible and map does not consume the click.
- Click blank space inside left-bottom selected detail: cursor remains visible and map does not consume the click.
- Click outside those fixed panel bounds: Cesium map can receive intended camera input.
- Hide options panel: HUD panels still preserve cursor while visible.
- Click `Open DIS Options`: modal options panel blocks the map.

---

## Task 8: Add Explicit Entity Viewer Modes

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISCameraTypes.h`
- Create: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`
- Create: `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISDemoManager.cpp`
- Test: `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`

- [ ] **Step 1: Add camera mode text test**

Create `Source/cesium_dis/Private/Tests/CesiumDISCameraModeTests.cpp`:

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISCameraTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISCameraModeTextTest, "cesium_dis.DIS.Camera.ModeText", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCameraModeTextTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Free flying text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::FreeFlying), FString(TEXT("自由飞行")));
	TestEqual(TEXT("Direct view text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::DirectView), FString(TEXT("直接视角")));
	TestEqual(TEXT("Local orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::LocalOrbit), FString(TEXT("本地环绕")));
	TestEqual(TEXT("World orbit text"), CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode::WorldOrbit), FString(TEXT("世界环绕")));
	return true;
}

#endif
```

- [ ] **Step 2: Add camera mode type**

Create `Source/cesium_dis/DIS/CesiumDISCameraTypes.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISCameraTypes.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISEntityViewMode : uint8
{
	FreeFlying UMETA(DisplayName = "Free Flying"),
	DirectView UMETA(DisplayName = "Direct View"),
	LocalOrbit UMETA(DisplayName = "Orbital View - Local"),
	WorldOrbit UMETA(DisplayName = "Orbital View - World")
};

static FString CesiumDISEntityViewModeToText(ECesiumDISEntityViewMode Mode)
{
	switch (Mode)
	{
	case ECesiumDISEntityViewMode::FreeFlying:
		return TEXT("自由飞行");
	case ECesiumDISEntityViewMode::DirectView:
		return TEXT("直接视角");
	case ECesiumDISEntityViewMode::LocalOrbit:
		return TEXT("本地环绕");
	case ECesiumDISEntityViewMode::WorldOrbit:
		return TEXT("世界环绕");
	}
	return TEXT("未知视角");
}
```

- [ ] **Step 3: Add camera rig component skeleton**

Create `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CesiumDISCameraTypes.h"
#include "CesiumDISCameraRigComponent.generated.h"

class ACesiumDISEntityActor;

UCLASS(ClassGroup = (CesiumDIS), meta = (BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode);
	void RestoreFreeView(APlayerController* PlayerController);
	ECesiumDISEntityViewMode GetViewMode() const { return ViewMode; }

private:
	ECesiumDISEntityViewMode ViewMode = ECesiumDISEntityViewMode::FreeFlying;
	TWeakObjectPtr<AActor> PreviousViewTarget;
};
```

- [ ] **Step 4: Implement minimal rig behavior**

Create `Source/cesium_dis/DIS/CesiumDISCameraRigComponent.cpp`:

```cpp
#include "CesiumDISCameraRigComponent.h"

#include "CesiumDISEntityActor.h"
#include "GameFramework/PlayerController.h"

void UCesiumDISCameraRigComponent::SetViewMode(APlayerController* PlayerController, ACesiumDISEntityActor* EntityActor, ECesiumDISEntityViewMode NewMode)
{
	if (!PlayerController || !EntityActor)
	{
		return;
	}

	if (ViewMode == ECesiumDISEntityViewMode::FreeFlying)
	{
		PreviousViewTarget = PlayerController->GetViewTarget();
	}

	ViewMode = NewMode;
	PlayerController->SetViewTargetWithBlend(EntityActor, 0.35f);
}

void UCesiumDISCameraRigComponent::RestoreFreeView(APlayerController* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	if (PreviousViewTarget.IsValid())
	{
		PlayerController->SetViewTargetWithBlend(PreviousViewTarget.Get(), 0.35f);
	}
	ViewMode = ECesiumDISEntityViewMode::FreeFlying;
}
```

- [ ] **Step 5: Replace boolean lock state in DemoManager**

Add component/member to `ACesiumDISDemoManager` and replace `bCameraLockedToSelectedEntity` / `PreviousViewTarget` usage with `UCesiumDISCameraRigComponent`. Keep existing UI buttons, but route lock to `LocalOrbit`, free view to `FreeFlying`, and focus to a non-locking `SetViewTargetWithBlend` or `DirectView` as appropriate.

- [ ] **Step 6: Run camera tests and manual viewer validation**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.Camera; Quit"
```

Expected: `Result={成功}`.

Manual PIE validation:

- `FreeFlying` returns to the original viewer.
- `DirectView` follows the entity without orbit input.
- `LocalOrbit` orbits relative to entity rotation.
- `WorldOrbit` orbits without inheriting entity yaw.
- Destroying selected entity restores free view.

---

## Task 9: Clean Empty Custom DIS Parser Placeholders

**Files:**
- Delete or deprecate: `Source/cesium_dis/DIS/UDPSocketReceiver.h`
- Delete or deprecate: `Source/cesium_dis/DIS/UDPSocketReceiver.cpp`
- Delete or deprecate: `Source/cesium_dis/DIS/DISPduParser.h`
- Delete or deprecate: `Source/cesium_dis/DIS/DISPduParser.cpp`
- Delete or deprecate: `Source/cesium_dis/DIS/DISTypes.h`

- [ ] **Step 1: Confirm no includes exist**

Run:

```powershell
rg "UDPSocketReceiver|DISPduParser|DISTypes" "D:\script\UnrealProject\cesium_dis_open\Source\cesium_dis"
```

Expected: only the empty file paths appear or no code references appear.

- [ ] **Step 2: Delete empty parser files**

Use `apply_patch` to delete:

```text
Source/cesium_dis/DIS/UDPSocketReceiver.h
Source/cesium_dis/DIS/UDPSocketReceiver.cpp
Source/cesium_dis/DIS/DISPduParser.h
Source/cesium_dis/DIS/DISPduParser.cpp
Source/cesium_dis/DIS/DISTypes.h
```

- [ ] **Step 3: Build**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

Expected: `Result: Succeeded`.

---

## Task 10: Extract Per-Entity Receive State

**Files:**
- Create: `Source/cesium_dis/DIS/CesiumDISReceiveComponent.h`
- Create: `Source/cesium_dis/DIS/CesiumDISReceiveComponent.cpp`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Test: extend `Source/cesium_dis/Private/Tests/CesiumDISStateConverterTests.cpp`

- [ ] **Step 1: Add movement behavior characterization tests**

Extend state converter or add receive-component tests to verify:

```cpp
// RawPDU applies only incoming state.
// DeadReckoning advances from LastEntityStatePdu using DeltaTime.
// DeadReckoningSmoothed currently aliases GRILL dead reckoning plus jump rejection until custom smoothing is added.
```

If no world/component test harness is available, keep these as pure helper tests by extracting receive-state calculations into static helpers first.

- [ ] **Step 2: Create receive component API**

Create a component that owns `LastEntityStatePdu`, `SecondsSinceLastPdu`, `LastAppliedEcef`, `bHasAppliedState`, `bHasEntityState`, `MovementMode`, and `MaxSingleUpdateMeters`.

- [ ] **Step 3: Move dead reckoning tick from actor to component**

Move the current `ACesiumDISEntityActor::Tick` movement logic into `UCesiumDISReceiveComponent::TickComponent`, and let the actor expose an `ApplyResolvedEntityState` method for Cesium anchor updates.

- [ ] **Step 4: Keep behavior unchanged**

Do not introduce new interpolation in this task. Keep `DeadReckoningSmoothed` behavior equivalent to current behavior, and document the name mismatch in code comments or rename it in a separate breaking-change task.

- [ ] **Step 5: Run movement and build validation**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -unattended -nop4 -nosplash -nullrhi -ExecCmds="Automation RunTests cesium_dis.DIS.StateConverter; Quit"
```

Expected: `Result={成功}`.

---

## Task 11: Add Label, Distance, Height, Icon, And Trail Planning Gate

**Files:**
- Modify in this gated visual task: `Source/cesium_dis/DIS/CesiumDISEntityHudData.h`
- Modify in this gated visual task: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify in this gated visual task: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`
- Create in this gated visual task: `Source/cesium_dis/DIS/CesiumDISTrailComponent.h`
- Create in this gated visual task: `Source/cesium_dis/DIS/CesiumDISTrailComponent.cpp`

- [ ] **Step 1: Do not start this task until Tasks 1-10 pass**

This task depends on stable settings, routing, visual mapping, and camera modes.

- [ ] **Step 2: Add ECEF-first trail design**

Trail history must store ECEF positions, not Unreal world positions. Each draw/update converts from ECEF to current Cesium world coordinates so origin rebasing does not corrupt trails.

- [ ] **Step 3: Add feature toggles to settings**

Add booleans for `bShowLabels`, `bShowIcons`, and `bShowTrails` under settings or visual settings. Do not tie them to socket restart.

- [ ] **Step 4: Add performance limits**

Add max trail points per entity and max icon/widget entities before enabling by default.

---

## Task 12: Defer Sender Roles To Separate Spec

**Files:**
- No code changes in this plan.

- [ ] **Step 1: Keep sender work out of receive/display refactor**

Do not add `UCesiumDISSenderComponent`, `ACesiumDISLocalEntityActor`, `ACesiumDISGroundVehiclePawn`, or aircraft/JSBSim code in the same branch as this receive/display migration.

- [ ] **Step 2: Capture sender requirements separately**

Before implementation, inspect actual reference assets in the editor: `Stryker_DISSender.uasset`, `F16_DISSender.uasset`, and `AH64_StaticDISSender.uasset`. Confirm how they set EntityID, ExerciseID, SiteID, ApplicationID, send rate, ECEF transform, velocity, and orientation.

- [ ] **Step 3: Write a separate sender plan**

The separate plan should cover send socket lifecycle in `UCesiumDISNetworkSubsystem`, local entity transform-to-PDU conversion, Wireshark validation, and a second receiver validation.

---

## Verification Matrix

- Build: `& "D:\epic\UE_5.7\Engine\Build\BatchFiles\Build.bat" cesium_disEditor Win64 Development -Project="D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex`
- Settings tests: `Automation RunTests cesium_dis.DIS.Settings`
- Network tests: `Automation RunTests cesium_dis.DIS.Network`
- Router tests: `Automation RunTests cesium_dis.DIS.PduRouter`
- Visual tests: `Automation RunTests cesium_dis.DIS.Visual`
- Existing state tests: `Automation RunTests cesium_dis.DIS.StateConverter`
- Existing HUD tests: `Automation RunTests cesium_dis.DIS.EntityHudData`
- Manual PIE: startup options panel, right-bottom entity list click handling, left-bottom selected detail click handling, DIS receive on `0.0.0.0:3001`, ExerciseID `1`, entity spawn, fallback visual, selected entity camera lock/orbit/free view.

## Self-Review Notes

- Spec coverage: updated guide sections on network configuration, duplicate GRILL settings, visual mapping, entity viewer modes, UI/input risks, empty parser files, Cesium coordinate caveats, and sender scoping are all mapped to tasks.
- Intentional scoping: JSBSim, local Tank/Aircraft sending roles, Cesium Ion/TMS bootstrap, icons, and trails are outside the first stable receive/display C++ base.
- Completion scan: P0/P1 tasks include concrete file paths, code snippets, commands, and expected outcomes; visual enhancement and sender work are gated as separate units of work.
- Type consistency: settings use `UCesiumDISSettings`, networking uses `UCesiumDISNetworkSubsystem`, PDU filtering uses `UCesiumDISPduRouter`, visual mapping uses `UCesiumDISEntityVisualSettings`, and camera mode uses `ECesiumDISEntityViewMode` throughout.
