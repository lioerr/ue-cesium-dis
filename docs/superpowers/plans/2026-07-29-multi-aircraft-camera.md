# 多槽位机载相机 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 用统一、可编辑的全局相机槽位配置，为每架空中 DIS 实体提供多个相对挂载相机；仅选中且开启相机视角的飞机采集并推流，详情面板以横向 Tab 预览。

**Architecture:** `UCesiumDISSettings` 保存有序的全局槽位定义，`ACesiumDISEntityActor` 持有由该定义创建的运行时相机组件、总开关与当前 Tab。`UCesiumDISAircraftCameraService` 只协调实体选择、槽位启停、配额和统一释放；每个 `UCesiumDISAircraftCameraComponent` 继续独立维护 Capture、RenderTarget、Cesium LOD 和一路 Streamer。

**Tech Stack:** Unreal Engine 5.7、C++、Slate、Cesium for Unreal、Pixel Streaming、UE Automation Tests。

---

## 文件结构

| 文件 | 责任 |
| --- | --- |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h/.cpp` | 定义全局槽位、全局资源设置、槽位状态和纯校验/排序函数。 |
| `Source/cesium_dis/DIS/Core/CesiumDISSettings.h`、`Config/DefaultGame.ini` | 持久化全局槽位数组与资源上限。 |
| `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h/.cpp` | 保存飞机级开关、当前 Tab 和相机组件数组，并拥有其生命周期。 |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.h/.cpp` | 按选中实体启停 Actor 槽位、分配配额、重建和统一清理。 |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h/.cpp` | 管理选择切换、详情面板相机窗口和全局设置热应用。 |
| `Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h`、`SCesiumDISMainMenu.h/.cpp` | 编辑全局相机槽位列表并支持新增、删除和排序。 |
| `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp` | 相机槽位、配额、Actor 状态和生命周期自动化测试。 |
| `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp`、`CesiumDISMainMenuSettingsTests.cpp` | 默认配置及菜单编辑缓冲的测试。 |

**不改动：** `CesiumDISAircraftVideoStreamer.*`、`DIS/Capture/*`、`CesiumDISCameraRigComponent.*` 和 Pixel Streaming 构建依赖。现有单路 Streamer 由每个槽位组件复用。

## 前置约定

- 飞机判定固定为最新 PDU 的 `EntityType.Domain == 2`，不依赖 `ACesiumDISAirEntity`。
- 槽位仅用 Actor 根组件的相对位置和相对旋转，不支持 Socket。
- 槽位 ID 使用 `FGuid`，新增时生成，排序时不变；Streamer ID 使用 `aircraft-<site>-<application>-<entity>-<slot-guid>`。
- Actor 销毁后，`bCameraViewEnabled` 和 `ActiveCameraTabIndex` 不恢复。
- UI 仅在总开关开启时显示相机窗口；总开关关闭、取消选择、切换选择或隐藏详情面板时，前一架飞机全部槽位停止。

### Task 1: 定义可持久化的全局槽位配置

**Files:**
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h:15-201`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.cpp:1-149`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h:42,57,97`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.cpp:32`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp:19-341`

- [ ] **Step 1: 写槽位清洗、唯一 ID 和排序保持 ID 的失败测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraSlotSanitizeTest,
    "cesium_dis.DIS.AircraftCamera.SlotSanitize",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSlotSanitizeTest::RunTest(const FString&)
{
    FCesiumDISAircraftCameraGlobalSettings Settings;
    FCesiumDISAircraftCameraSlotDefinition Slot;
    Slot.SlotId.Invalidate();
    Slot.DisplayName = TEXT("");
    Slot.Width = 127;
    Slot.Height = 5001;
    Slot.FrameRate = 100.0f;
    Settings.CameraSlots = { Slot, Slot };
    Settings.Sanitize();

    TestEqual(TEXT("Width is even and clamped"), Settings.CameraSlots[0].Width, 128);
    TestEqual(TEXT("Height is even and clamped"), Settings.CameraSlots[0].Height, 4096);
    TestEqual(TEXT("FPS is clamped"), Settings.CameraSlots[0].FrameRate, 60.0f);
    TestTrue(TEXT("First slot receives ID"), Settings.CameraSlots[0].SlotId.IsValid());
    TestTrue(TEXT("Duplicate slot receives a different ID"),
        Settings.CameraSlots[0].SlotId != Settings.CameraSlots[1].SlotId);
    TestFalse(TEXT("Empty display name is generated"), Settings.CameraSlots[0].DisplayName.IsEmpty());
    return true;
}
```

- [ ] **Step 2: 运行机载相机测试，确认新类型尚不存在**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: 编译失败，提示 `FCesiumDISAircraftCameraGlobalSettings` 或 `FCesiumDISAircraftCameraSlotDefinition` 未定义。

- [ ] **Step 3: 实现全局设置与槽位定义，保留组件实际需要的画面字段**

在 `CesiumDISAircraftCameraTypes.h` 中以以下结构替换单一 `FCesiumDISAircraftCameraSettings` 的配置职责；删除实体级 Overrides 与 `Merge` 的调用方，不保留每实体覆盖入口：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISAircraftCameraSlotDefinition
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Config) FGuid SlotId;
    UPROPERTY(EditAnywhere, Config) FString DisplayName;
    UPROPERTY(EditAnywhere, Config) FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);
    UPROPERTY(EditAnywhere, Config) FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);
    UPROPERTY(EditAnywhere, Config) FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, Config) int32 Width = 1280;
    UPROPERTY(EditAnywhere, Config) int32 Height = 720;
    UPROPERTY(EditAnywhere, Config) int32 FrameRate = 30;
    UPROPERTY(EditAnywhere, Config) float HorizontalFovDegrees = 70.0f;
    UPROPERTY(EditAnywhere, Config) int32 BitrateKbps = 4000;

    void Sanitize(int32 SlotIndex);
};

USTRUCT(BlueprintType)
struct FCesiumDISAircraftCameraGlobalSettings
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Config) int32 MaxActiveCameras = 4;
    UPROPERTY(EditAnywhere, Config) int32 MaxStreamSubscribers = 8;
    UPROPERTY(EditAnywhere, Config) FString SignallingAddress = TEXT("127.0.0.1");
    UPROPERTY(EditAnywhere, Config) int32 SignallingPort = 8888;
    UPROPERTY(EditAnywhere, Config) TArray<FCesiumDISAircraftCameraSlotDefinition> CameraSlots;

    void Sanitize();
};

UENUM()
enum class ECesiumDISAircraftCameraSlotStatus : uint8
{
    Inactive,
    Active,
    SkippedQuota,
    StartFailed
};
```

在 `.cpp` 中将尺寸限制为 `[64,4096]` 后向上取偶数，FPS 限制为 `[1,60]`，FOV 限制为 `[5,170]`，码率限制为 `[250,50000]`，最大活跃数限制为 `[1,16]`，最大订阅数限制为 `[1,64]`。`Sanitize()` 遍历数组，调用 `Slot.Sanitize(Index)`，并对空或重复的 `SlotId` 重新生成 `FGuid::NewGuid()`。

同时将组件的配置接口和存储字段从 `FCesiumDISAircraftCameraConfig` 改为 `FCesiumDISAircraftCameraSlotDefinition`：

```cpp
void ApplyConfiguration(const FCesiumDISAircraftCameraSlotDefinition& InConfiguration);
const FCesiumDISAircraftCameraSlotDefinition& GetConfiguration() const { return Configuration; }

FCesiumDISAircraftCameraSlotDefinition Configuration;
```

删除 `FCesiumDISAircraftCameraOverrides`、`FCesiumDISAircraftCameraConfig` 及其 `Merge` 实现；保留 `FCesiumDISAircraftCameraDemand`。这使每个组件直接使用所属槽位的统一配置，而不保留实体级覆盖路径。

- [ ] **Step 4: 运行测试并确认槽位配置通过**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: `cesium_dis.DIS.AircraftCamera.SlotSanitize` PASS，既有纯配置测试同步改为全局设置和第一个槽位断言。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.cpp Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: define global aircraft camera slots"
```

### Task 2: 将槽位数组接入项目设置与默认配置

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISSettings.h:161-163`
- Modify: `Config/DefaultGame.ini:40`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp:20-45`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISMainMenuSettingsTests.cpp:6-71`

- [ ] **Step 1: 写设置默认值失败测试**

```cpp
const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
TestTrue(TEXT("At least one global slot exists"), Settings->AircraftCamera.CameraSlots.Num() > 0);
const FCesiumDISAircraftCameraSlotDefinition& Slot = Settings->AircraftCamera.CameraSlots[0];
TestTrue(TEXT("Default slot has stable ID"), Slot.SlotId.IsValid());
TestEqual(TEXT("Default slot width"), Slot.Width, 1280);
TestEqual(TEXT("Default slot height"), Slot.Height, 720);
TestEqual(TEXT("Default max active cameras"), Settings->AircraftCamera.MaxActiveCameras, 4);
```

- [ ] **Step 2: 运行设置测试，确认旧单槽字段测试失败**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.Settings; Quit"
```

Expected: 旧的 `AircraftCamera.Width`、`Height` 等断言不能编译，证明未继续使用单槽设置模型。

- [ ] **Step 3: 改为全局设置字段并提供一条迁移后的默认槽位**

在 `UCesiumDISSettings` 使用：

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Aircraft Camera")
FCesiumDISAircraftCameraGlobalSettings AircraftCamera;
```

在 `DefaultGame.ini` 的 `[/Script/cesium_dis.CesiumDISSettings]` 节写入一个具名默认槽位和资源上限：

```ini
AircraftCamera=(MaxActiveCameras=4,MaxStreamSubscribers=8,SignallingAddress="127.0.0.1",SignallingPort=8888,CameraSlots=((SlotId=(A=1,B=2,C=3,D=4),DisplayName="机腹相机",RelativeLocationMeters=(X=0.000000,Y=0.000000,Z=-2.000000),RelativeRotation=(Pitch=90.000000,Yaw=0.000000,Roll=0.000000),CameraLocalAxisCorrection=(Pitch=0.000000,Yaw=0.000000,Roll=0.000000),Width=1280,Height=720,FrameRate=30.000000,HorizontalFovDegrees=70.000000,BitrateKbps=4000)))
```

更新 `FCesiumDISMainMenuSettings` 为包含相同 `FCesiumDISAircraftCameraGlobalSettings AircraftCamera`，并使其 `Sanitize()` 调用 `AircraftCamera.Sanitize()`。

- [ ] **Step 4: 运行设置与菜单设置测试**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.Settings; Automation RunTests cesium_dis.DIS.MainMenu; Quit"
```

Expected: 默认槽位、菜单缓冲清洗及既有无关设置测试全部 PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/Core/CesiumDISSettings.h Config/DefaultGame.ini Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp Source/cesium_dis/Private/Tests/CesiumDISMainMenuSettingsTests.cpp
git commit -m "feat: persist global aircraft camera slots"
```

### Task 3: 让飞机 Actor 拥有多槽运行时状态

**Files:**
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h:147-197,268`
- Modify: `Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp:155-162`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写 Actor 总开关、Tab 裁剪和槽位停止的失败测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraActorTabStateTest,
    "cesium_dis.DIS.AircraftCamera.ActorTabState",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraActorTabStateTest::RunTest(const FString&)
{
    ACesiumDISEntityActor* Entity = NewObject<ACesiumDISEntityActor>();
    Entity->SetCameraViewEnabled(true);
    Entity->SetActiveCameraTabIndex(99);
    TestTrue(TEXT("Actor stores camera-view switch"), Entity->IsCameraViewEnabled());
    TestEqual(TEXT("Empty slots clamp tab to zero"), Entity->GetActiveCameraTabIndex(), 0);
    return true;
}
```

- [ ] **Step 2: 运行测试，确认 Actor API 不存在**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: 编译失败，提示 `SetCameraViewEnabled`、`SetActiveCameraTabIndex` 和查询方法未定义。

- [ ] **Step 3: 在 Actor 中添加运行时数组与幂等释放接口**

在 `CesiumDISEntityActor.h` 前置声明 `UCesiumDISAircraftCameraComponent` 与 `UTextureRenderTarget2D`，并新增：

```cpp
struct FCesiumDISAircraftCameraSlotRuntime
{
    FGuid SlotId;
    TObjectPtr<UCesiumDISAircraftCameraComponent> Component = nullptr;
    ECesiumDISAircraftCameraSlotStatus Status = ECesiumDISAircraftCameraSlotStatus::Inactive;
    FString LastError;
};

void SetCameraViewEnabled(bool bEnabled);
bool IsCameraViewEnabled() const { return bCameraViewEnabled; }
void SetActiveCameraTabIndex(int32 InIndex);
int32 GetActiveCameraTabIndex() const { return ActiveCameraTabIndex; }
int32 GetCameraSlotCount() const { return CameraSlots.Num(); }
UTextureRenderTarget2D* GetCameraSlotRenderTarget(int32 SlotIndex) const;
void RebuildCameraSlots(const FCesiumDISAircraftCameraGlobalSettings& Settings);
void StopAllCameraSlots();
void DestroyCameraSlots();
```

使用以下私有字段：

```cpp
bool bCameraViewEnabled = false;
int32 ActiveCameraTabIndex = 0;
TArray<FCesiumDISAircraftCameraSlotRuntime> CameraSlots;
```

`RebuildCameraSlots` 先调用 `DestroyCameraSlots()`，再对每个定义执行 `NewObject<UCesiumDISAircraftCameraComponent>(this)`、`AddInstanceComponent`、`RegisterComponent` 和 `ApplyConfiguration(SlotDefinition)`。每次创建将 `StreamerId` 设为实体 ID 加槽位 GUID。`SetActiveCameraTabIndex` 使用 `FMath::Clamp(InIndex, 0, FMath::Max(0, CameraSlots.Num() - 1))`。`EndPlay` 在 `Manager->UnregisterEntity(EntityID)` 之前调用 `DestroyCameraSlots()`，保证组件不访问已注销的 Actor。

- [ ] **Step 4: 运行 Actor 状态和原有相机测试**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: `ActorTabState` PASS；现有组件生命周期测试仍 PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.h Source/cesium_dis/DIS/Entity/CesiumDISEntityActor.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: store camera slots on aircraft actors"
```

### Task 4: 重构相机服务为选中实体与配额协调器

**Files:**
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.h:27-106`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.cpp:14-154`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写选择切换、配额和重复停止的失败测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraQuotaTest,
    "cesium_dis.DIS.AircraftCamera.MaxActiveQuota",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraQuotaTest::RunTest(const FString&)
{
    TArray<ECesiumDISAircraftCameraSlotStatus> Statuses =
        UCesiumDISAircraftCameraService::BuildQuotaStatuses(3, 2);
    TestEqual(TEXT("First slot starts"), Statuses[0], ECesiumDISAircraftCameraSlotStatus::Active);
    TestEqual(TEXT("Second slot starts"), Statuses[1], ECesiumDISAircraftCameraSlotStatus::Active);
    TestEqual(TEXT("Third slot is skipped"), Statuses[2], ECesiumDISAircraftCameraSlotStatus::SkippedQuota);
    return true;
}
```

- [ ] **Step 2: 运行测试，确认服务尚未暴露配额 API**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: 编译失败，提示 `BuildQuotaStatuses` 未定义。

- [ ] **Step 3: 用弱 Actor 记录替换单相机记录，并实现唯一启用路径**

将 `FCesiumDISAircraftCameraRecord::Camera` 与 `Overrides` 替换为：

```cpp
struct FCesiumDISAircraftCameraRecord
{
    TWeakObjectPtr<ACesiumDISEntityActor> Entity;
};
```

服务公开以下接口：

```cpp
void RegisterEntity(const FEntityID& EntityID, ACesiumDISEntityActor* Entity);
void UnregisterEntity(const FEntityID& EntityID);
void SetSelectedEntity(const FEntityID& EntityID);
void ClearSelectedEntity();
void SetCameraViewEnabled(const FEntityID& EntityID, bool bEnabled);
void SetActiveTabIndex(const FEntityID& EntityID, int32 TabIndex);
UTextureRenderTarget2D* GetRenderTarget(const FEntityID& EntityID, int32 TabIndex) const;
ECesiumDISAircraftCameraSlotStatus GetSlotStatus(const FEntityID& EntityID, int32 TabIndex) const;
void StopEntityCameras(const FEntityID& EntityID);
void RebuildAllEntitiesFromGlobalSettings();
static TArray<ECesiumDISAircraftCameraSlotStatus> BuildQuotaStatuses(int32 SlotCount, int32 MaxActiveCameras);
```

`SetSelectedEntity` 必须先对旧 `SelectedEntityID` 调用 `StopEntityCameras`，再记录新 ID；只有新 Actor 的 `bCameraViewEnabled` 为真时才执行启动。`SetCameraViewEnabled` 拒绝非选中实体的开启请求：将其 Actor 状态置为 false 后返回。启动按全局数组顺序分配 `BuildQuotaStatuses`；`Active` 槽位调用 `Component->SetCameraEnabled(true)` 与 `SetPreviewRequested(true)`，`SkippedQuota` 槽位调用两者的 `false`。`StopEntityCameras` 对所有组件调用 `SetPreviewRequested(false)`、`SetStreamSubscriberCount(0)`、`SetCameraEnabled(false)`，并将状态设为 `Inactive`；多次调用必须安全。

- [ ] **Step 4: 运行配额、停止幂等及 Domain 路由测试**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: `MaxActiveQuota`、既有 `Domain`、组件生命周期测试全部 PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.h Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: coordinate selected aircraft camera slots"
```

### Task 5: 修改 DemoManager 选择流和详情面板 Tab

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h:251-254,296-298,351-354`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp:951-977,2089-2118,2121-2380,2568-2583`

- [ ] **Step 1: 为 Tab 标题与可见性抽取纯辅助函数并写失败测试**

在 `CesiumDISAircraftCameraTypes.h` 声明并测试：

```cpp
FString MakeAircraftCameraTabLabel(const FCesiumDISAircraftCameraSlotDefinition& Slot, int32 Index);
bool ShouldShowAircraftCameraWindow(bool bIsAircraft, bool bCameraViewEnabled);
```

测试断言：名称为 `左翼` 的槽位返回 `左翼`；空名称的第 2 项返回 `相机 3`；非飞机或总开关关闭时 `ShouldShowAircraftCameraWindow` 返回 `false`。

- [ ] **Step 2: 运行测试，确认辅助函数不存在**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: 编译失败，提示上述两个辅助函数未定义。

- [ ] **Step 3: 接入选择切换，并将详情相机区块改为按需 Tab**

在选择新实体的位置调用：

```cpp
AircraftCameraService->SetSelectedEntity(SelectedEntityID);
```

在 `UnregisterEntity`、`HideSelectedEntityPanel` 和 `EndPlay` 中调用：

```cpp
AircraftCameraService->ClearSelectedEntity();
```

删除 `ShowSelectedEntityPanel` 中“选中飞机即 `RequestAircraftCameraPreview(PanelEntityId)`”的调用。将现有 L2233–2379 单槽区块提取为 `BuildAircraftCameraSection`，其中总开关使用：

```cpp
.OnCheckStateChanged_Lambda([WeakCameraService, PanelEntityId](ECheckBoxState State)
{
    if (WeakCameraService.IsValid())
    {
        WeakCameraService->SetCameraViewEnabled(
            PanelEntityId, State == ECheckBoxState::Checked);
    }
})
```

相机窗口容器使用：

```cpp
.Visibility_Lambda([WeakCameraService, PanelEntityId]()
{
    const ACesiumDISEntityActor* Entity = WeakCameraService.IsValid()
        ? WeakCameraService->FindEntity(PanelEntityId) : nullptr;
    return Entity && Entity->IsCameraViewEnabled()
        ? EVisibility::Visible : EVisibility::Collapsed;
})
```

在容器内按 `GetCameraSlotCount()` 构建 `SHorizontalBox` Tab 按钮；按钮调用 `SetActiveTabIndex(PanelEntityId, SlotIndex)`。`SImage` 的 Brush lambda 使用 `GetRenderTarget(PanelEntityId, Entity->GetActiveCameraTabIndex())`。状态为 `SkippedQuota` 时显示“因并发上限未启动”，状态为 `StartFailed` 时显示槽位错误文本，其余无 RenderTarget 时显示“等待相机画面”。

- [ ] **Step 4: PIE 手工验证详情交互**

1. 选中飞机，不开启总开关，确认无相机窗口和流媒体启动日志。
2. 开启总开关，确认窗口和全部槽位 Tab 出现。
3. 切换 Tab，确认只变更预览画面，其他槽位不断流。
4. 选中另一架飞机或取消选择，确认前一架所有槽位停止，窗口隐藏。
5. 选中地面实体，确认不显示相机入口。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: add tabbed aircraft camera previews"
```

### Task 6: 在主菜单实现槽位增删排序与热重建

**Files:**
- Modify: `Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.h:52,93-107`
- Modify: `Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.cpp:383-388,585-679,859-935`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp:1095-1130`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISMainMenuSettingsTests.cpp`

- [ ] **Step 1: 写菜单缓冲新增、删除与移动的失败测试**

```cpp
FCesiumDISMainMenuSettings Settings;
Settings.AircraftCamera.CameraSlots = {
    FCesiumDISAircraftCameraSlotDefinition(),
    FCesiumDISAircraftCameraSlotDefinition()
};
Settings.AircraftCamera.Sanitize();
const FGuid FirstId = Settings.AircraftCamera.CameraSlots[0].SlotId;
Settings.MoveAircraftCameraSlot(0, 1);
TestEqual(TEXT("Moved slot retains ID"), Settings.AircraftCamera.CameraSlots[1].SlotId, FirstId);
Settings.RemoveAircraftCameraSlot(1);
TestEqual(TEXT("Remove reduces count"), Settings.AircraftCamera.CameraSlots.Num(), 1);
```

- [ ] **Step 2: 运行菜单设置测试，确认编辑 API 不存在**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.MainMenu; Quit"
```

Expected: 编译失败，提示 `MoveAircraftCameraSlot` 和 `RemoveAircraftCameraSlot` 未定义。

- [ ] **Step 3: 实现编辑缓冲 API、列表 UI 和保存后安全重建**

在 `FCesiumDISMainMenuSettings` 添加：

```cpp
void AddAircraftCameraSlot();
bool RemoveAircraftCameraSlot(int32 Index);
bool MoveAircraftCameraSlot(int32 FromIndex, int32 ToIndex);
```

`AddAircraftCameraSlot` 创建新 GUID、默认名 `相机 <Num+1>`；`Remove` 仅在索引有效时删除；`Move` 使用 `TArray::Swap` 并保留槽位 ID。

将 `BuildAircraftCameraList()` 替换为 `BuildAircraftCameraSlotList()`：为每个槽位建立可编辑名称、位置 XYZ、旋转 Pitch/Yaw/Roll、FOV、宽高、FPS、码率编辑器，并在同一行提供“上移”“下移”“删除”按钮；列表末尾提供“新增相机”按钮。按钮先修改 `PendingSettings`，再调用列表重建函数。

`OnConfirmClicked` 必须运行：

```cpp
PendingSettings.AircraftCamera.Sanitize();
OnConfirm.ExecuteIfBound(PendingSettings);
```

`ACesiumDISDemoManager::HandleMainMenuConfirm` 写回 `GetMutableDefault<UCesiumDISSettings>()->AircraftCamera`、调用 `SaveConfig()`，然后调用：

```cpp
AircraftCameraService->RebuildAllEntitiesFromGlobalSettings();
```

重建前服务停止全部实体槽位；重建后只恢复当前选中且原先开关为真的 Actor，并把其 Tab 索引裁剪至新数组范围。

- [ ] **Step 4: 手工验证配置持久化和热更新**

1. 新增三个槽位，分别设置名称和不同相对位置。
2. 上移、下移和删除其中一个，点击确认后重新打开菜单，确认顺序未变。
3. 重启 Editor，确认 `DefaultGame.ini` 仍保存相同数组和顺序。
4. 当前选中并开启的飞机在保存后重建为新槽位数，当前 Tab 不越界。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.h Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.cpp Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp Source/cesium_dis/Private/Tests/CesiumDISMainMenuSettingsTests.cpp
git commit -m "feat: edit global aircraft camera slots"
```

### Task 7: 完成释放回归与端到端验证

**Files:**
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`
- Modify: `docs/Testing_Checklist.md`

- [ ] **Step 1: 写停止幂等、单槽失败隔离和全局重建的失败测试**

```cpp
TestTrue(TEXT("First stop succeeds"), Service->StopEntityCameras(EntityId));
TestTrue(TEXT("Second stop is idempotent"), Service->StopEntityCameras(EntityId));
TestEqual(TEXT("All slots become inactive"),
    Service->CountSlotsWithStatus(EntityId, ECesiumDISAircraftCameraSlotStatus::Active), 0);
```

为一条故意无效的槽位配置断言其状态为 `StartFailed`，同时同一飞机另一条有效槽位仍为 `Active`；对 `RebuildAllEntitiesFromGlobalSettings()` 断言已开启飞机恢复到配额允许的 Active 槽位，且 Tab 被裁剪。

- [ ] **Step 2: 运行测试，确认缺失的状态查询或返回值失败**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit"
```

Expected: 编译失败，提示 `CountSlotsWithStatus` 或测试所需状态查询未定义。

- [ ] **Step 3: 补齐最小状态查询和统一释放实现**

为服务添加：

```cpp
bool StopEntityCameras(const FEntityID& EntityID);
int32 CountSlotsWithStatus(
    const FEntityID& EntityID,
    ECesiumDISAircraftCameraSlotStatus Status) const;
```

确保 `UnregisterEntity`、`ClearSelectedEntity`、`ReleaseAll`、Actor `EndPlay` 和菜单热重建都使用 `StopEntityCameras`，而不是单独销毁 `SceneCapture`、Streamer 或 RenderTarget。仅 `Actor::DestroyCameraSlots` 在该方法完成后销毁组件。各 Slate lambda 通过 `TWeakObjectPtr` 获取服务与 Actor，获取失败时返回 `Collapsed`、`nullptr` 或空文本。

- [ ] **Step 4: 执行全套自动化和 PIE 回归**

Run:

```powershell
& "D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -unattended -nop4 -nosplash -nullrhi `
  -ExecCmds="Automation RunTests cesium_dis.DIS; Quit"
```

Expected: `cesium_dis.DIS` 全部 PASS。随后在 PIE 执行：开启多槽位飞机、切换 Tab、切换飞机、删除飞机、停止接收、切换关卡、结束 PIE；每一步确认无崩溃、无残留视频流和无残留 Cesium LOD 相机。

- [ ] **Step 5: 更新验收清单并提交**

在 `docs/Testing_Checklist.md` 增加“多槽位机载相机”小节，逐项记录：默认隐藏、总开关、Tab 切换、选中飞机独占推流、并发上限、槽位失败隔离、热更新、Actor 销毁和 PIE 退出。然后执行：

```powershell
git add Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp docs/Testing_Checklist.md
git commit -m "test: cover multi-slot aircraft camera lifecycle"
```

## 计划自检

- 规格覆盖：全局有序槽位与持久化（Task 1、2、6）；Actor 存储开关/Tab（Task 3）；仅选中且启用飞机采集（Task 4、5）；横向 Tab 与按需窗口（Task 5）；配额与单槽失败隔离（Task 4、7）；安全热更新与销毁（Task 6、7）。
- 非目标未进入任务：Actor 重建恢复、Socket、每机配置覆盖、HTTP 截图、浏览器反控和未选中飞机后台流均没有实现步骤。
- 类型一致性：`FCesiumDISAircraftCameraSlotDefinition`、`FCesiumDISAircraftCameraGlobalSettings`、`ECesiumDISAircraftCameraSlotStatus`、`bCameraViewEnabled`、`ActiveCameraTabIndex` 在所有任务中使用同一命名。
- 可执行性：每项代码改动均给出目标类型、接口或流程；每项测试步骤均包含可直接运行的命令。
