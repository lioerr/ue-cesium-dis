# 飞机挂载相机、预览、拍照与 WebRTC 设计

日期：2026-07-24  
状态：已实现（预览与 WebRTC 代码已落地；自动化已通过；浏览器端手工验收待确认）  
方案：共享机载相机运行时 + UE Pixel Streaming

## 1. 目标

为每架飞机实体提供可独立启用的挂载相机。相机可通过配置放置在飞机任意相对位置与朝向；默认相对变换位于机腹并向下俯视。其世界位置与朝向由飞机当前 Cesium 地理位置、飞机完整姿态和该可配置相对变换共同决定。飞机产生的俯仰、滚转、偏航和移动必须同步反映在画面中。

同一相机渲染结果在首期服务于：

1. 左侧飞机详情面板顶部的实时画面预览；
2. 浏览器订阅的低延迟 WebRTC 视频流。

已有 HTTP 离屏拍照服务保持原状，但本期不改造为按飞机 ID 拍摄；共享 RenderTarget 架构应为后续接入保留边界。

配置分为全局默认值和每机覆盖值。每架飞机独立控制“相机视角”开关；未覆盖的字段继承全局默认值。

## 2. 范围与非目标

### 范围

- 飞机详情面板的开关、预览与每机配置入口；
- 设置面板的全局相机默认配置；
- 任意飞机相对位置与旋转（默认机腹向下）；
- 分辨率、画幅、内参和 UE 可映射画面效果；
- 浏览器通过 Pixel Streaming/WebRTC 订阅单架飞机的视频；
- 多机资源上限、失效处理和日志。

### 非目标

- 音频流；
- 浏览器反控飞机或相机；
- 相机畸变模型、去畸变或 OpenCV；
- 按飞机 ID 获取静态照片及现有 `POST /capture` 接口改造；
- 公网暴露、鉴权、TURN 基础设施部署策略；
- 任意数量飞机无限制常驻渲染或编码。



## 3. 技术选型


| 能力          | 选型                                                    | 原因                                                                                  |
| ----------- | ----------------------------------------------------- | ----------------------------------------------------------------------------------- |
| 地理挂载        | `UCesiumGlobeAnchorComponent`                         | 与现有 Cesium 世界坐标和椭球姿态保持一致。                                                           |
| Cesium 瓦片细节 | `ACesiumCameraManager`                                | 为机载视锥注册附加相机，驱动目标区域 LOD。                                                             |
| 画面渲染        | `USceneCaptureComponent2D` + `UTextureRenderTarget2D` | 可配置后处理并可直接显示、读回静帧及作为流媒体输入。                                                          |
| 浏览器传输       | UE Pixel Streaming 插件                                 | 复用官方信令、WebRTC 和硬件编码；RenderTarget 通过 `FPixelStreamingVideoInputRenderTarget` 提供视频输入。 |


Cesium 相机管理器只影响瓦片 LOD，不输出可显示图像。因此它必须与 UE `SceneCapture2D` 并用，不能替代渲染相机。

## 4. 数据模型



### 4.1 全局默认配置

新增 `UCesiumDISAircraftCameraSettings`（Developer Settings，写入 `DefaultGame.ini`）：

- `DefaultEnabled`：新实体是否默认启用；
- `RelativeLocation`：相对飞机根组件的 X/Y/Z 米偏移，默认位于机腹下方；
- `RelativeRotation`：Pitch/Yaw/Roll，默认朝下俯视；
- `Width`、`Height`、`FrameRate`；
- `SensorWidthMm`、`SensorHeightMm`，用于画幅/传感器尺寸；
- FOV 模式：由 `Fx/Fy` 推导或直接指定水平 FOV；
- `Fx`、`Fy`、`Cx`、`Cy`；
- `CaptureSource`、曝光、色调映射、抗锯齿、后处理开关及可安全映射至 `SceneCapture2D` 的参数；
- 视频 `BitrateKbps`、编码帧率及资源上限。

配置数值需在加载和 UI 提交时校验：分辨率、FOV、焦距、JPEG 质量、FPS、码率和偏移均有明确最小值/最大值。非法值不应用，并向 UI 返回字段级错误。

### 4.2 每机覆盖配置

当前 GRILL DIS 运行时通过通配符生成 `ACesiumDISEntityActor`，不会稳定生成 `ACesiumDISAirEntity`。因此新增 `UCesiumDISAircraftCameraService`，以 `FEntityID` 为键维护飞机相机记录：

- `bCameraEnabled`；
- `FCesiumDISAircraftCameraOverrides`：字段级可选覆盖；
- `FCesiumDISAircraftCameraRuntime`：非持久化运行时句柄及需求计数。

服务仅接受最新 PDU 的 `EntityType.Domain == 2`（Air）实体。合并规则为“每机已设置字段覆盖全局同名字段，否则使用全局值”。每机可执行“使用默认值”“保存覆盖”“恢复默认值”。实体注销时，DemoManager 必须通知服务关闭该记录的预览和流媒体资源。

## 5. 相对挂载与渲染

每个活跃相机由服务为对应基础实体创建一个运行时 SceneCapture 组件（或等价的瞬态运行时 Actor），其组成如下：

```text
AircraftCameraRuntime
  ├─ UCesiumGlobeAnchorComponent
  ├─ USceneCaptureComponent2D
  ├─ UTextureRenderTarget2D
  ├─ Cesium CameraManager camera ID
  └─ Pixel Streaming streamer（存在订阅时）
```

每帧先取得飞机的最新地理锚点/世界变换，再应用相对安装变换：

```text
CameraWorldTransform = AircraftWorldTransform × RelativeCameraTransform
```

相机相对变换可将相机置于飞机任意位置和朝向；默认相对旋转将 UE 相机正前方指向机腹下方。实现时要以一个固定样例校准飞机模型轴与 UE 相机轴的差异，并将该轴置换封装为单独的纯函数和自动化测试。

`SceneCapture2D` 更新后，以实际宽高和水平 FOV 更新 `ACesiumCameraManager` 中的附加相机，确保所见区域的 Cesium 瓦片按机载画面需求加载。

## 6. 需求仲裁与资源生命周期

每机相机维护两个独立需求源：

- `PreviewDemand`：详情预览可见；
- `StreamDemand`：至少一个 WebRTC 订阅者。

任一需求存在时，运行时确保 Actor、RenderTarget、Cesium LOD 相机和必要的 Capture 更新可用。全部需求归零时停止逐帧 Capture；可按短暂空闲超时销毁 RenderTarget/Actor 以减少频繁切换产生的抖动。视频编码器仅在 `StreamDemand` 非零时启动。

项目设置提供最大活跃相机数、最大视频订阅数、最大分辨率、最大 FPS 和最大码率。资源不足时，拒绝新的预览/流订阅并返回原因，不能静默降低既有视频质量。

## 7. UI 行为



### 7.1 飞机详情面板

- 仅飞机实体展示“相机视角”开关；
- 开启时，在详情头部上方显示实时画面组件、飞机标识和渲染状态；
- 配置变更即时应用；分辨率、画幅或 CaptureSource 改变时以原子方式重建 RenderTarget，并在预览中显示重建状态；
- 视频/渲染不可用时保留面板并显示可操作的错误信息，而不是空白区域。

当前工程中该预览应显示 Unreal RenderTarget。若实际详情面板位于外部 CesiumJS 网页，网页不再单独渲染第二套 Cesium 场景，而应订阅第 9 节的同一 WebRTC 视频流。

### 7.2 设置面板

- 为相机添加独立分类；
- 以全局默认值编辑器展示全部配置项；
- 每机详情提供覆盖编辑器及继承/恢复动作；
- 需要重建或重连的变更给出明确提示。



## 8. 静帧 HTTP API（后续阶段）

保留现有 `POST /capture` 的既有行为，本期不改变其接口、配置或执行链路。

后续阶段再新增：

```text
POST /aircraft/{entityId}/capture
```

该接口将从当前飞机相机读取已合并配置和当前姿态，输出与预览相同的画面。请求可临时覆盖 `width`、`height`、`format`、`jpegQuality`；覆盖仅作用于本请求，不能修改实体配置。接口将复用共享的 RenderTarget/编码层，不能复制一套相机位姿计算。

错误语义：

- `404`：飞机不存在或不是飞机实体；
- `409`：飞机相机未启用；
- `429`：该机静帧资源忙或超过资源上限；
- `503`：世界、Cesium 地理参考或相机渲染未就绪；
- `500`：渲染或编码失败。



## 9. WebRTC / Pixel Streaming

启用项目的 Pixel Streaming 插件和官方配套信令服务。每个有订阅的飞机获得一个命名 Streamer，视频输入为该飞机的 `UTextureRenderTarget2D`。浏览器通过信令服务创建指定 `entityId` 的会话；服务端验证该实体存在、启用相机且资源配额可用，再建立 SDP/ICE 协商。

浏览器客户端首期只播放视频轨并显示连接、缓冲和错误状态，不发送控制输入、不附带音频。订阅者断开后减少该 Streamer 的订阅计数；最后一个订阅者离开时停止编码并按第 6 节回收资源。

Pixel Streaming API 与插件目录随 Unreal 版本变化。实施开始时必须验证目标 UE 版本中 `FPixelStreamingVideoInputRenderTarget`、独立 Streamer 和信令协议的实际 API；如该版本不支持多 Streamer RenderTarget 输入，则将视频层隔离为适配器，并在不影响预览的前提下选择官方兼容接口。

## 10. 错误处理与安全边界

- 缺少 Cesium Georeference、无效实体、RenderTarget 创建失败和 Pixel Streaming 不可用均返回可识别错误；
- 详情预览不依赖 Pixel Streaming；视频服务失效只能影响视频订阅；
- 世界切换、PIE 结束、实体删除和开关关闭时，终止 Streamer、移除 Cesium 附加相机并释放 RenderTarget；
- 首期信令与 HTTP 服务默认仅绑定本机；暴露到局域网/公网、鉴权与 TURN 由后续部署任务处理。



## 11. 验收与测试



### 自动化

- 默认值/每机覆盖合并、范围校验与恢复默认值；
- 飞机姿态和相对安装变换组合，包括俯仰、滚转、偏航；
- 焦距/画幅/FOV 换算；
- 需求计数和资源状态转换；
- Pixel Streaming 适配器的无插件降级逻辑。



### 集成与手工验收

1. 启用一架有滚转和俯仰的飞机，确认预览随机体运动；分别验证默认机腹向下视角和自定义相对位置/旋转；
2. 修改位置、旋转、画幅、分辨率和画面效果，确认预览立即匹配；
3. 浏览器订阅该机 WebRTC 流，确认低延迟播放、断连后资源释放；
4. 两机同时预览/订阅，验证资源限制和实体间画面隔离；
5. 关闭相机、删除实体、切换世界与停止 PIE，确认无泄漏、无悬挂订阅、无遗留 Cesium LOD 相机；
6. 禁用或缺失 Pixel Streaming 环境，确认预览仍可用且视频返回明确错误。



## 12. 实施顺序

1. 提取现有捕获 Actor/服务中的共享相机、RenderTarget 和 Cesium LOD 管理能力；
2. 添加全局设置、每机覆盖配置、验证和纯数学测试；
3. 实现飞机挂载运行时、按需需求仲裁和清理逻辑；
4. 接入详情预览与设置 UI；
5. 启用/验证 Pixel Streaming，封装 RenderTarget 到 Streamer 的适配器和信令路由；
6. 接入浏览器播放页，完成端到端、资源限制和降级验收；
7. 后续阶段新增按飞机 ID 的静帧接口并完成兼容性回归。

