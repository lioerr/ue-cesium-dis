# 飞机挂载相机与 WebRTC 视频 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为每架飞机提供独立可开关、任意相对挂载的 UE SceneCapture2D 视角，并在详情面板预览和浏览器通过 WebRTC 实时观看。

**Architecture:** 当前 GRILL 路由将实体生成成 `ACesiumDISEntityActor`，因此 `UCesiumDISAircraftCameraService` 以 `FEntityID` 管理每架 `EntityType.Domain == 2` 飞机的开关、覆盖和按需 `UCesiumDISAircraftCameraComponent`。组件附着到基础实体根节点，维护 RenderTarget 与 Cesium LOD 附加相机，并将同一 RenderTarget 提供给 Slate 预览和 Pixel Streaming Streamer。全局默认值来自 `UCesiumDISSettings`；拍照 HTTP 保持原状，不在本计划修改。

**Tech Stack:** Unreal Engine 5.7、Cesium for Unreal (`UCesiumGlobeAnchorComponent` / `ACesiumCameraManager`)、`USceneCaptureComponent2D`、Slate、UE Pixel Streaming / WebRTC、UE Automation Tests。

---

## 文件结构

| 文件 | 责任 |
| --- | --- |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h` | 相机默认值、每机覆盖值、已合并配置、状态与纯校验声明。 |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.cpp` | 覆盖合并、参数边界和 FOV/安装变换纯函数。 |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h/.cpp` | 按需 SceneCapture、RenderTarget、Cesium LOD 相机和预览/流需求仲裁。 |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h/.cpp` | Pixel Streaming 的版本隔离适配器；从 RenderTarget 建立/关闭命名 Streamer。 |
| `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.h/.cpp` | 以 `FEntityID` 管理飞机相机记录、动态组件、覆盖配置和实体注销。 |
| `Source/cesium_dis/DIS/Core/CesiumDISSettings.h` | `AircraftCamera` 全局默认配置。 |
| `Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h`、`SCesiumDISMainMenu.h/.cpp` | 设置页相机参数编辑和字段级输入清洗。 |
| `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h/.cpp` | 选中飞机详情预览、开关、服务注册/注销及设置应用。 |
| `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp` | 相机纯函数、配置合并和资源状态自动化测试。 |
| `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp` | 新默认值测试。 |
| `cesium_dis.uproject`、`Source/cesium_dis/cesium_dis.Build.cs` | 启用 Pixel Streaming 并声明编译依赖。 |
| `Config/DefaultGame.ini` | 明确相机默认值和资源上限。 |
| `tools/pixel-streaming/README.md` | 官方信令服务启动、浏览器订阅和本机验收命令。 |

## 前置约定

- 仅最新 PDU 的 `EntityType.Domain == 2` 实体支持本功能；地面实体不显示开关或预览。不能假设 GRILL 会生成 `ACesiumDISAirEntity`。
- UE 单位为厘米，设置面板的相对位置以米输入；保存时转换为厘米，UI 显示时转换回米。
- 默认配置：`RelativeLocationMeters=(0,0,-2)`，`RelativeRotation=(90,0,0)`；实际模型轴差异统一由 `CameraLocalAxisCorrection` 处理，不在 UI 中散落魔数。
- 首期固定为一架飞机一个命名 Streamer（`aircraft-<site>-<application>-<entity>`），每个 Streamer 可有多个浏览器订阅者。
- 本期不调用或重构 `DIS/Capture/CesiumDISCaptureService.*`、`POST /capture` 或 ImageWrapper 编码链路。

### Task 1: 验证并接入 UE 5.7 Pixel Streaming 插件

**Files:**
- Modify: `cesium_dis.uproject:13-45`
- Modify: `Source/cesium_dis/cesium_dis.Build.cs:12-37`
- Create: `tools/pixel-streaming/README.md`

- [ ] **Step 1: 在 UE 安装目录确认模块 API**

在 `Engine/Plugins/Media/PixelStreaming/Source/PixelStreaming/Public/` 中确认下列头文件和符号可用：

```cpp
#include "IPixelStreamingModule.h"
#include "IPixelStreamingStreamer.h"
#include "PixelStreamingVideoInputRenderTarget.h"

TSharedPtr<IPixelStreamingStreamer> Streamer =
    IPixelStreamingModule::Get().CreateStreamer(StreamerId);
Streamer->SetVideoInput(
    MakeShared<FPixelStreamingVideoInputRenderTarget>(RenderTarget));
```

记录实际的 UE 5.7 include 路径和 `CreateStreamer` / `SetVideoInput` 签名；若命名不同，只在即将创建的 `CesiumDISAircraftVideoStreamer.cpp` 中适配，禁止把 Pixel Streaming API 泄漏到实体或 UI 文件。

- [ ] **Step 2: 启用插件并声明模块依赖**

在 `.uproject` 的 `Plugins` 数组加入：

```json
{
  "Name": "PixelStreaming",
  "Enabled": true
}
```

在 `cesium_dis.Build.cs` 的 `PublicDependencyModuleNames` 中加入：

```csharp
"PixelStreaming",
"PixelStreamingUtils"
```

若 UE 5.7 没有 `PixelStreamingUtils`，仅保留实际存在的模块，并将适配器中不需要的 include 删除；不要改用第三方 WebRTC 库。

- [ ] **Step 3: 生成工程文件并编译最小模块**

运行：

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" `
  cesium_disEditor Win64 Development `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" -WaitMutex
```

预期：构建成功，或只出现本地已有的非本任务警告。若 Pixel Streaming API 不可用，停止在此任务，不创建伪造 API；将 Task 7 的适配器改为目标引擎实际公开 API 后再继续。

- [ ] **Step 4: 写明本机信令服务与浏览器验收步骤**

创建 `tools/pixel-streaming/README.md`，包含以下可执行信息：

```markdown
# Aircraft Camera Pixel Streaming

1. 从 UE 5.7 的 Pixel Streaming Infrastructure 目录启动官方 SignallingWebServer。
2. 启动 Editor 或 Standalone，并把 `-PixelStreamingURL=ws://127.0.0.1:8888` 传给进程。
3. 在浏览器打开官方前端；选择或在 URL 查询参数中传入 `StreamerId=aircraft-<site>-<application>-<entity>`。
4. 选中并开启对应飞机相机，确认浏览器播放该 Streamer 的视频。
```

- [ ] **Step 5: Commit**

```powershell
git add cesium_dis.uproject Source/cesium_dis/cesium_dis.Build.cs tools/pixel-streaming/README.md
git commit -m "build: enable pixel streaming for aircraft cameras"
```

### Task 2: 用测试先定义相机配置、覆盖规则与安装数学

**Files:**
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h`
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.cpp`
- Create: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写失败的纯函数测试**

在测试文件增加以下测试：默认配置合并、字段级覆盖、非法数值清洗、水平 FOV 和相对安装变换。

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraMergeTest,
    "cesium_dis.DIS.AircraftCamera.MergeOverrides",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraMergeTest::RunTest(const FString&)
{
    FCesiumDISAircraftCameraSettings Defaults;
    Defaults.Width = 1280;
    Defaults.Height = 720;
    Defaults.RelativeLocationMeters = FVector(0.0, 0.0, -2.0);

    FCesiumDISAircraftCameraOverrides Overrides;
    Overrides.bOverrideWidth = true;
    Overrides.Width = 1920;

    const FCesiumDISAircraftCameraConfig Merged =
        FCesiumDISAircraftCameraConfig::Merge(Defaults, Overrides);
    TestEqual(TEXT("Override width wins"), Merged.Width, 1920);
    TestEqual(TEXT("Unspecified height inherits"), Merged.Height, 720);
    TestEqual(TEXT("Mount offset inherits"), Merged.RelativeLocationMeters.Z, -2.0);
    return true;
}
```

- [ ] **Step 2: 运行测试并确认失败**

运行：

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -ExecCmds="Automation RunTests cesium_dis.DIS.AircraftCamera; Quit" -unattended -nop4
```

预期：编译失败，提示 `CesiumDISAircraftCameraTypes.h` 不存在。

- [ ] **Step 3: 实现配置类型与纯函数**

定义下面的稳定接口；覆盖结构对每个可覆盖字段均使用 `bOverride<Field>` + 值，避免 UPROPERTY 不支持的 `TOptional` 序列化问题：

```cpp
USTRUCT(BlueprintType)
struct FCesiumDISAircraftCameraSettings {
    GENERATED_BODY()
    FVector RelativeLocationMeters = FVector(0.0, 0.0, -2.0);
    FRotator RelativeRotation = FRotator(90.0, 0.0, 0.0);
    FRotator CameraLocalAxisCorrection = FRotator::ZeroRotator;
    int32 Width = 1280;
    int32 Height = 720;
    float FrameRate = 30.0f;
    float HorizontalFovDegrees = 70.0f;
    int32 BitrateKbps = 4000;
    int32 MaxActiveCameras = 4;
    int32 MaxStreamSubscribers = 8;
    void Sanitize();
};

USTRUCT(BlueprintType)
struct FCesiumDISAircraftCameraConfig : public FCesiumDISAircraftCameraSettings {
    GENERATED_BODY()
    static FCesiumDISAircraftCameraConfig Merge(
        const FCesiumDISAircraftCameraSettings& Defaults,
        const FCesiumDISAircraftCameraOverrides& Overrides);
    static FTransform MakeMountedTransform(
        const FTransform& AircraftTransform,
        const FCesiumDISAircraftCameraConfig& Config);
};
```

`Sanitize` 必须夹紧：宽高 `[64,4096]`、FPS `[1,60]`、FOV `[5,170]`、码率 `[250,50000]`、最大活跃相机 `[1,16]`、订阅数 `[1,64]`；宽高统一为偶数。`MakeMountedTransform` 必须以 `AircraftTransform * RelativeTransform` 组合，位置使用米到厘米转换。

- [ ] **Step 4: 运行自动化测试并确认通过**

重复 Step 2 命令。

预期：`cesium_dis.DIS.AircraftCamera.*` 全部 PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraTypes.* Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: add aircraft camera configuration math"
```

### Task 3: 将全局默认相机配置接入项目设置

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISSettings.h:3-108`
- Modify: `Config/DefaultGame.ini:33-40`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp:1-48`

- [ ] **Step 1: 写失败的设置默认值测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraSettingsDefaultsTest,
    "cesium_dis.DIS.Settings.AircraftCameraDefaults",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraSettingsDefaultsTest::RunTest(const FString&)
{
    const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
    TestEqual(TEXT("Camera width"), Settings->AircraftCamera.Width, 1280);
    TestEqual(TEXT("Camera height"), Settings->AircraftCamera.Height, 720);
    TestEqual(TEXT("Camera mount defaults below aircraft"), Settings->AircraftCamera.RelativeLocationMeters.Z, -2.0);
    TestEqual(TEXT("Camera FPS"), Settings->AircraftCamera.FrameRate, 30.0f);
    return true;
}
```

- [ ] **Step 2: 运行设置测试确认失败**

运行：

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -ExecCmds="Automation RunTests cesium_dis.DIS.Settings; Quit" -unattended -nop4
```

预期：编译失败，提示 `UCesiumDISSettings::AircraftCamera` 不存在。

- [ ] **Step 3: 添加设置字段和 ini 默认值**

在 `UCesiumDISSettings` 中添加：

```cpp
UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Aircraft Camera")
FCesiumDISAircraftCameraSettings AircraftCamera;
```

在 `DefaultGame.ini` 的 `[ /Script/cesium_dis.CesiumDISSettings ]` 节写入完整默认值，而非依赖 C++ 隐式默认值：

```ini
AircraftCamera=(RelativeLocationMeters=(X=0.000000,Y=0.000000,Z=-2.000000),RelativeRotation=(Pitch=90.000000,Yaw=0.000000,Roll=0.000000),CameraLocalAxisCorrection=(Pitch=0.000000,Yaw=0.000000,Roll=0.000000),Width=1280,Height=720,FrameRate=30.000000,HorizontalFovDegrees=70.000000,BitrateKbps=4000,MaxActiveCameras=4,MaxStreamSubscribers=8)
```

- [ ] **Step 4: 运行设置测试确认通过**

重复 Step 2 命令。

预期：`cesium_dis.DIS.Settings.*` PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/Core/CesiumDISSettings.h Config/DefaultGame.ini Source/cesium_dis/Private/Tests/CesiumDISSettingsTests.cpp
git commit -m "feat: add aircraft camera defaults"
```

### Task 4: 实现按需相机组件与 Cesium LOD 注册

**Files:**
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h`
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.cpp`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写需求仲裁状态测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraDemandTest,
    "cesium_dis.DIS.AircraftCamera.DemandState",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraDemandTest::RunTest(const FString&)
{
    FCesiumDISAircraftCameraDemand Demand;
    TestFalse(TEXT("Initially inactive"), Demand.IsActive());
    Demand.SetPreviewRequested(true);
    TestTrue(TEXT("Preview activates capture"), Demand.IsActive());
    Demand.SetPreviewRequested(false);
    Demand.SetStreamSubscriberCount(1);
    TestTrue(TEXT("Subscriber activates capture"), Demand.IsActive());
    Demand.SetStreamSubscriberCount(0);
    TestFalse(TEXT("No consumers deactivates capture"), Demand.IsActive());
    return true;
}
```

- [ ] **Step 2: 运行相机测试确认失败**

运行 Task 2 Step 2 的 Automation 命令。

预期：编译失败，提示 `FCesiumDISAircraftCameraDemand` 不存在。

- [ ] **Step 3: 实现组件和明确的生命周期接口**

组件必须公开以下接口：

```cpp
UCLASS(ClassGroup=(CesiumDIS), meta=(BlueprintSpawnableComponent))
class CESIUM_DIS_API UCesiumDISAircraftCameraComponent : public UActorComponent {
    GENERATED_BODY()
public:
    void ApplyConfiguration(const FCesiumDISAircraftCameraConfig& InConfig);
    void SetCameraEnabled(bool bEnabled);
    void SetPreviewRequested(bool bRequested);
    void SetStreamSubscriberCount(int32 InCount);
    bool IsCaptureActive() const;
    UTextureRenderTarget2D* GetRenderTarget() const;
    FString GetStreamerId() const;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void EnsureCaptureResources();
    void ReleaseCaptureResources();
    void UpdateMountedPoseAndCesiumLod();
    void UpdateActivation();
};
```

`EnsureCaptureResources` 用 `NewObject<USceneCaptureComponent2D>(GetOwner())` 创建并注册 Capture，调用 `AttachToComponent(OwnerRoot, FAttachmentTransformRules::KeepRelativeTransform)`，并设置合并配置的相对位置、旋转、FOV、`SCS_FinalColorLDR`、`bCaptureEveryFrame=true`。RenderTarget 使用 `PF_B8G8R8A8`，仅在尺寸变化时重建。

每次激活及组件 Tick 中调用 `UpdateMountedPoseAndCesiumLod`：首先验证 `ACesiumCameraManager::UseSceneCapturesInLevel` 是否已启用；启用时让 Cesium 自动扫描该 `SceneCapture2D`，不再重复调用已弃用的 `AddCamera`/`UpdateCamera`。若项目 Cesium 版本无法自动发现该 Capture，则仅通过当前公开的 `AdditionalCameras` API 注册 `FCesiumCamera(FVector2D(Width, Height), Location, Rotation, HFov)`；释放时使用匹配的公开 API 移除。无论路径如何，释放阶段都必须注销 Capture 组件并清空纹理。

- [ ] **Step 4: 运行相机测试确认通过**

重复 Task 2 Step 2 命令。

预期：纯需求状态和配置数学测试 PASS；该任务不要求世界渲染自动化。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.* Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: add on-demand aircraft capture component"
```

### Task 5: 用服务将相机动态绑定到 Domain=2 实体

**Files:**
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.h`
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.cpp`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h:102-203`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp:687-722`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写 Domain 路由和服务记录测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftCameraServiceRoutingTest,
    "cesium_dis.DIS.AircraftCamera.DomainRouting",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftCameraServiceRoutingTest::RunTest(const FString&)
{
    FEntityStatePDU AirPdu;
    AirPdu.EntityType.Domain = 2;
    FEntityStatePDU LandPdu;
    LandPdu.EntityType.Domain = 1;
    TestTrue(TEXT("Air domain is eligible"),
        UCesiumDISAircraftCameraService::IsAircraftPdu(AirPdu));
    TestFalse(TEXT("Land domain is ineligible"),
        UCesiumDISAircraftCameraService::IsAircraftPdu(LandPdu));
    return true;
}
```

- [ ] **Step 2: 运行相机测试确认失败**

运行 Task 2 Step 2 命令。

预期：编译失败，提示 `UCesiumDISAircraftCameraService` 不存在。

- [ ] **Step 3: 实现每机记录、动态组件和注销方法**

```cpp
UCLASS()
class CESIUM_DIS_API UCesiumDISAircraftCameraService : public UObject {
    GENERATED_BODY()
public:
    static bool IsAircraftPdu(const FEntityStatePDU& Pdu);
    void RegisterEntity(ACesiumDISEntityActor* Entity);
    void UnregisterEntity(const FEntityID& EntityId);
    bool IsCameraEnabled(const FEntityID& EntityId) const;
    void SetCameraEnabled(const FEntityID& EntityId, bool bEnabled);
    void SetPreviewRequested(const FEntityID& EntityId, bool bRequested);
    UTextureRenderTarget2D* GetRenderTarget(const FEntityID& EntityId) const;
};
```

`RegisterEntity` 仅在该实体的最新 PDU Domain 为 2 时新增记录，并以 `NewObject<UCesiumDISAircraftCameraComponent>(Entity)` 创建、注册及附着到实体根节点。`SetCameraEnabled` 和每机覆盖更新都通过 `FCesiumDISAircraftCameraConfig::Merge(GetDefault<UCesiumDISSettings>()->AircraftCamera, Overrides)` 应用配置。`UnregisterEntity` 必须先清零预览/订阅需求，注销动态组件，再删除记录。

在 `ACesiumDISDemoManager::RegisterEntity` 和 `UnregisterEntity` 中调用该服务；服务由 DemoManager 在 `BeginPlay` 创建，在 `EndPlay` 统一清理。禁止修改 GRILL 的通配符实体路由，也禁止要求运行时实体必须是 `ACesiumDISAirEntity`。

- [ ] **Step 4: 运行自动化测试确认通过**

重复 Task 2 Step 2 命令。

预期：`cesium_dis.DIS.AircraftCamera.*` PASS。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraService.* Source/cesium_dis/DIS/Core/CesiumDISDemoManager.* Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: manage cameras for routed air entities"
```

### Task 6: 在详情面板加入预览和每机开关

**Files:**
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h:102-203`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp:79-156,1640-1873`

- [ ] **Step 1: 为仅飞机可见性与预览需求写可测试辅助函数**

在 `UCesiumDISAircraftCameraService` 添加静态纯辅助函数：

```cpp
static bool IsAircraftPdu(const FEntityStatePDU& Pdu)
{
    return Pdu.EntityType.Domain == 2;
}
```

并在 `CesiumDISAircraftCameraTests.cpp` 验证 Domain=1 返回 false、Domain=2 返回 true。

- [ ] **Step 2: 运行测试确认失败**

运行 Task 2 Step 2 命令。

预期：链接或编译失败，提示辅助函数不存在。

- [ ] **Step 3: 在选中详情面板构建预览块**

在 `ShowSelectedEntityPanel` 的标题之后、普通详情行之前插入条件块。对选中实体的 PDU Domain=2，捕获其 `FEntityID`，再通过相机服务查询状态：

```cpp
SNew(SCheckBox)
.IsChecked_Lambda([WeakService, EntityId] {
    return WeakService.IsValid() && WeakService->IsCameraEnabled(EntityId)
        ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
})
.OnCheckStateChanged_Lambda([WeakService, EntityId](ECheckBoxState State) {
    if (WeakService.IsValid()) {
        WeakService->SetCameraEnabled(EntityId, State == ECheckBoxState::Checked);
    }
})
[
    SNew(STextBlock).Text(FText::FromString(TEXT("相机视角")))
]
```

开关为真时，创建 `SImage`，其 `FSlateBrush` 的资源对象绑定至 `AircraftCameraService->GetRenderTarget(EntityId)`；无 RT 时显示“等待相机画面”。详情面板显示期间调用 `SetPreviewRequested(EntityId, true)`，在 `HideSelectedEntityPanel`、选中切换、取消选中、实体注销和 `EndPlay` 中对旧飞机调用 `SetPreviewRequested(EntityId, false)`。

预览应位于 `SelectedEntityPanelWidget` 顶部并显示尺寸/FOV/Streamer ID 摘要；面板关闭后不得继续触发逐帧 Capture。

- [ ] **Step 4: 手工 PIE 验收**

1. 运行 PIE，双击选择一架飞机；
2. 确认详情面板出现“相机视角”开关；
3. 开启后预览显示机体相对挂载视角；
4. 让飞机滚转和俯仰，确认预览随机体姿态旋转；
5. 取消选择或关闭开关，确认日志显示 Capture 资源释放；
6. 选择地面实体，确认不显示相机块。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/Core/CesiumDISDemoManager.h Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: show aircraft camera preview in details panel"
```

### Task 7: 在设置面板暴露全局默认相机参数

**Files:**
- Modify: `Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h:6-58`
- Modify: `Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.h:7-54`
- Modify: `Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.cpp:157-670`
- Modify: `Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp:803-1088`

- [ ] **Step 1: 为 UI 传输设置添加清洗测试**

在 `CesiumDISAircraftCameraTests.cpp` 测试：

```cpp
FCesiumDISAircraftCameraSettings Settings;
Settings.Width = 127;
Settings.Height = 5001;
Settings.FrameRate = 200.0f;
Settings.Sanitize();
TestEqual(TEXT("Width clamps and becomes even"), Settings.Width, 128);
TestEqual(TEXT("Height clamps and becomes even"), Settings.Height, 4096);
TestEqual(TEXT("FPS clamps"), Settings.FrameRate, 60.0f);
```

- [ ] **Step 2: 运行测试确认失败**

运行 Task 2 Step 2 命令。

预期：若 `Sanitize` 已实现，测试直接 PASS；否则补齐 Task 2 的清洗实现后才能继续。

- [ ] **Step 3: 扩展菜单数据和 Slate 编辑器**

在 `FCesiumDISMainMenuSettings` 中加入：

```cpp
FCesiumDISAircraftCameraSettings AircraftCamera;
```

在 `SCesiumDISMainMenu` 新增“机载相机”分类；增加相对位置 X/Y/Z（米）、相对旋转 Pitch/Yaw/Roll、宽/高、FPS、水平 FOV、码率、最大活跃相机和最大订阅数的 `SEditableText`。在 `OnConfirmClicked` 使用 `FCString::Atof`/`Atoi` 回写后调用 `Settings.AircraftCamera.Sanitize()`。

`ACesiumDISDemoManager::MakeMainMenuSettings` 读取 `GetDefault<UCesiumDISSettings>()->AircraftCamera`；`HandleMainMenuConfirm` 写入 `GetMutableDefault<UCesiumDISSettings>()->AircraftCamera` 并 `SaveConfig()`，再遍历现有 `ACesiumDISAirEntity` 重新合并其覆盖值、应用配置。配置变更导致尺寸变化时由组件重建 RT；现有预览或订阅不应丢失需求计数。

- [ ] **Step 4: 手工设置验收**

1. 打开设置页并选择“机载相机”；
2. 修改相对位置、旋转、分辨率、FOV、FPS 和码率，点击确认；
3. 重新打开设置页，确认值从 `DefaultGame.ini` / 保存的 Config 读取；
4. 已开启的飞机预览应无重启游戏地应用新位置与画幅；
5. 输入 `width=127`、`fps=1000`，确认保存值分别为 `128` 和 `60`。

- [ ] **Step 5: Commit**

```powershell
git add Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.* Source/cesium_dis/DIS/Core/CesiumDISDemoManager.cpp Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: configure aircraft cameras from settings"
```

### Task 8: 用适配器把每机 RenderTarget 接入 WebRTC

**Files:**
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.h`
- Create: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.cpp`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h`
- Modify: `Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.cpp`
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp`

- [ ] **Step 1: 写无可用流媒体模块时的降级测试**

```cpp
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCesiumDISAircraftVideoAvailabilityTest,
    "cesium_dis.DIS.AircraftCamera.VideoAvailability",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISAircraftVideoAvailabilityTest::RunTest(const FString&)
{
    TestFalse(TEXT("Null render target cannot stream"),
        FCesiumDISAircraftVideoStreamer::CanStart(nullptr));
    return true;
}
```

- [ ] **Step 2: 运行测试确认失败**

运行 Task 2 Step 2 命令。

预期：编译失败，提示视频适配器不存在。

- [ ] **Step 3: 实现视频适配器，限制 Pixel Streaming 依赖边界**

适配器公开：

```cpp
class CESIUM_DIS_API FCesiumDISAircraftVideoStreamer {
public:
    explicit FCesiumDISAircraftVideoStreamer(FString InStreamerId);
    static bool CanStart(UTextureRenderTarget2D* RenderTarget);
    bool Start(UTextureRenderTarget2D* RenderTarget, int32 FrameRate, int32 BitrateKbps, FString& OutError);
    void Stop();
    bool IsStreaming() const;
};
```

`Start` 必须先检查 `FModuleManager::Get().IsModuleLoaded(TEXT("PixelStreaming"))`，再取得/创建 ID 对应 Streamer，设置 `FPixelStreamingVideoInputRenderTarget(RenderTarget)`，并设置配置的 FPS 和码率。`Stop` 必须移除视频输入、停止 Streamer 并释放共享指针。失败时只返回错误和日志，不影响 `SceneCapture2D` 或详情预览。

飞机相机开关开启时注册命名 Streamer，使官方信令服务可以发现对应 `StreamerId`，但不启动 `SceneCapture2D` 的逐帧渲染。Task 1 中确认的 Pixel Streaming 连接/断开委托必须在适配器内绑定：首个播放器连接时检查 `MaxStreamSubscribers` 并将组件的 `StreamSubscriberCount` 从 `0→1`，最后一个播放器断开时将其设为 `0`。组件据此启停逐帧 Capture；超限连接必须被关闭并输出包含 `entityId` 的日志。关闭飞机相机时注销 Streamer。这样浏览器可先发现 Streamer，同时无订阅时不渲染或编码。

- [ ] **Step 4: 运行自动化测试确认通过**

重复 Task 2 Step 2 命令。

预期：纯降级测试 PASS；Pixel Streaming 成功路径在 PIE 手工验证。

- [ ] **Step 5: 手工 WebRTC 验收**

1. 启动 Task 1 README 中的官方信令服务；
2. 以 `-PixelStreamingURL=ws://127.0.0.1:8888` 启动 Standalone；
3. 开启一架飞机相机，并请求其 Streamer；
4. 浏览器播放画面，确认延迟可接受、分辨率与 UE 预览一致；
5. 关闭最后一个浏览器连接，确认 Streamer 停止且预览仍可继续；
6. 关闭详情预览后确认 Capture 停止；
7. 同时订阅超过 `MaxStreamSubscribers` 时，确认新订阅被拒绝并记录实体 ID。

- [ ] **Step 6: Commit**

```powershell
git add Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftVideoStreamer.* Source/cesium_dis/DIS/AircraftCamera/CesiumDISAircraftCameraComponent.* Source/cesium_dis/Private/Tests/CesiumDISAircraftCameraTests.cpp
git commit -m "feat: stream aircraft render targets over webrtc"
```

### Task 9: 提供浏览器订阅入口和最终回归

**Files:**
- Modify: `tools/pixel-streaming/README.md`
- Modify: `docs/superpowers/specs/2026-07-24-aircraft-camera-design.md`

- [ ] **Step 1: 补充浏览器订阅契约**

在 README 明确单一浏览器会话对应一个 `StreamerId`，使用官方 Pixel Streaming 前端连接；可通过 URL：

```text
http://127.0.0.1:<frontend-port>/?StreamerId=aircraft-0-0-1
```

若 UE 5.7 官方前端使用不同 query key，README 必须填写经实际浏览器验证的键名和完整 URL，不保留占位符。

- [ ] **Step 2: 运行全套自动化回归**

运行：

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "D:\script\UnrealProject\cesium_dis_open\cesium_dis.uproject" `
  -ExecCmds="Automation RunTests cesium_dis.DIS; Quit" -unattended -nop4
```

预期：`cesium_dis.DIS` 全部 PASS。若仓库原有测试失败，记录测试名和现有/新增归属，禁止把无关失败标记为本功能完成。

- [ ] **Step 3: 执行最终手工验收清单**

依次完成：飞机详情开关、默认机腹视角、自定义相对位置/旋转、俯仰/横滚同步、设置持久化、详情预览释放、浏览器 WebRTC 播放、断连回收、多机隔离、Pixel Streaming 不可用时预览降级。将实际 UE 版本、GPU 编码器、信令服务命令和结果写入 README。

- [ ] **Step 4: 更新设计状态并提交**

将设计文档状态改为“已实现（预览与 WebRTC 已验收；按飞机拍照后续）”，然后执行：

```powershell
git add tools/pixel-streaming/README.md docs/superpowers/specs/2026-07-24-aircraft-camera-design.md
git commit -m "docs: document aircraft camera streaming setup"
```

## 计划自检

- 规格覆盖：任意相对挂载（Task 2/4/5/7）、每机开关（Task 5/6）、设置面板全量默认参数（Task 3/7）、详情预览（Task 6）、Cesium LOD（Task 4）、浏览器 WebRTC（Task 1/8/9）、按需资源回收与上限（Task 4/8/9）、不实现拍照（前置约定及 Task 9）均有对应任务。
- 占位符扫描：计划没有 `TBD`、`TODO` 或“适当处理”类模糊步骤；UE 5.7 API 名称差异在 Task 1 强制验证，并将差异隔离在适配器。
- 类型一致性：`FCesiumDISAircraftCameraSettings`、`FCesiumDISAircraftCameraOverrides`、`FCesiumDISAircraftCameraConfig`、`UCesiumDISAircraftCameraComponent` 和 `FCesiumDISAircraftVideoStreamer` 的定义与后续引用一致。
