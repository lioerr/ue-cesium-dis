# 运行时 HTTP 离屏拍照服务设计

日期：2026-07-20  
状态：已实现（PIE/Standalone 已验收）  
方案：A（GameInstance 子系统 + SceneCapture2D + UE HttpServer）

## 1. 背景与目标

游戏运行后提供本地 HTTP 服务：根据入参设置虚拟相机位姿与内参近似，用 UE 离屏渲染返回对应照片。调用方只需 HTTP，不依赖 OpenCV。

成功标准：

- PIE / 运行中可 `POST /capture` 拿到图片二进制
- 入参：经纬高 + 相对 ENU 的四元数
- 可选覆盖分辨率、内参、输出格式
- 不移动玩家主相机

参考相机默认值（来自调用方标定样例，仅作默认内参/分辨率，不引入 OpenCV）：

| 参数 | 默认值 |
|------|--------|
| fx / fy | 1242.1626064277 / 1114.17905697451 |
| cx / cy | 317.427065242113 / 246.693924281846 |
| width / height | 640 / 480 |

样例中的畸变系数、`R_cb` / `t_cb` **首版不使用**。

## 2. 非目标

- OpenCV 或任何第三方图像库
- 畸变加/去畸变后处理
- 机体安装外参 `R_cb` / `t_cb`
- HTTP 鉴权、HTTPS、非本机绑定
- 批量连拍、WebSocket、异步任务队列（超出单请求串行）
- 精确复现非中心主点（`cx/cy` 偏离中心时的成像偏移）

## 3. 架构

```
UCesiumDISCaptureHttpSubsystem (GameInstanceSubsystem)
  ├─ 启动/停止 UE HttpServer（可配置端口）
  ├─ 路由：POST /capture
  └─ 将请求投递到游戏线程并等待结果

UCesiumDISCaptureService（子系统内服务，或独立 UObject）
  ├─ 解析/合并默认参数
  ├─ LLA → Unreal（Cesium Georeference）
  ├─ ENU 四元数 → UE 相机旋转
  ├─ 内参 → FOV / 宽高比
  ├─ SceneCaptureComponent2D → RenderTarget
  └─ IImageWrapper 编码 PNG/JPEG

ACesiumDISCaptureCameraActor（世界中隐藏的捕获 Actor，按需生成）
  └─ USceneCaptureComponent2D + UTextureRenderTarget2D
```

生命周期：

- 子系统在世界开始 Play 后轮询/监听，直到找到 `ACesiumGeoreference` 再启动 HTTP；启动前请求返回 503
- 世界结束或子系统 `Deinitialize` 时停止监听并释放捕获资源
- 捕获全程不改变玩家 `PlayerController` / ViewTarget

模块依赖（`cesium_dis.Build.cs` 增量）：`HTTPServer`、`ImageWrapper`；读 RenderTarget 时按需加 `RHI`/`RenderCore`。已有 `CesiumRuntime` / `GeoReferencing` 继续使用。

## 4. HTTP API

**监听**：默认 `http://127.0.0.1:8787`（仅本机）

**接口**：`POST /capture`  
`Content-Type: application/json`

### 4.1 最小请求

```json
{
  "lat": 39.9,
  "lon": 116.4,
  "alt": 500.0,
  "quat": { "w": 1.0, "x": 0.0, "y": 0.0, "z": 0.0 }
}
```

| 字段 | 单位/约定 |
|------|-----------|
| `lat` / `lon` | 度 |
| `alt` | 米，椭球高（与 Cesium LLH 一致） |
| `quat` | 相对当地 **ENU** 的相机姿态，顺序 **`w,x,y,z`** |

### 4.2 可选覆盖

| 字段 | 默认 | 说明 |
|------|------|------|
| `width` / `height` | 640 / 480 | 输出与 RT 分辨率 |
| `fx` / `fy` / `cx` / `cy` | 样例值 | 内参；FOV 由焦距与宽高推算 |
| `format` | `"png"` | `"png"` 或 `"jpeg"` |
| `jpegQuality` | 90 | 仅 jpeg，Clamp 1–100 |

### 4.3 响应

| 情况 | HTTP | Body |
|------|------|------|
| 成功 | 200 | 图片二进制；`Content-Type: image/png` 或 `image/jpeg` |
| 参数错误 | 400 | JSON `{"error":"..."}` |
| 忙（串行中） | 429 | JSON `{"error":"capture busy"}` |
| Georeference/世界未就绪 | 503 | JSON `{"error":"..."}` |
| 渲染/编码失败 | 500 | JSON `{"error":"..."}` |

并发：首版**串行**；已有进行中的 capture 时直接 429。

## 5. 位姿与内参转换

### 5.1 位置

`lon/lat/alt` → `ACesiumGeoreference`（或项目既有 Cesium 锚点 API）→ Unreal 世界位置，赋给捕获相机。

### 5.2 姿态

1. 在该地理点构造 ENU（东/北/天）相对 UE 世界的旋转 `R_enu_to_ue`
2. 请求四元数 `q_enu` 表示相机局部相对 ENU
3. `R_ue = R_enu_to_ue * R(q_enu)`
4. 相机局部轴与 UE 相机 Forward/Right/Up 对齐；若与调用方约定不一致，使用文档写死的固定轴置换（实现阶段用一次对照样例校准）

### 5.3 内参 → UE

- 水平 FOV：`hfov_rad = 2 * atan(width / (2 * fx))`，再转为度写入 SceneCapture
- 竖向完全由 RenderTarget 宽高比决定（不以 `fy` 单独设竖向 FOV）；请求可带 `fy` 但不影响成像
- `cx/cy`：UE 默认主点居中；偏离中心时首版**不偏移**，仅作已知限制（请求可带但不影响成像）
- 不使用畸变；不使用 `R_cb`/`t_cb`

### 5.4 捕获流程

1. 确保捕获 Actor / RT 存在且尺寸匹配请求
2. 设世界位姿与 FOV
3. `CaptureScene`（必要时等待 1 帧或短超时，减轻 Cesium 瓦片未加载导致的空图）
4. 读出 RT 像素 → `IImageWrapper` 编码
5. 在 HTTP 响应中写回二进制

线程：HTTP 回调线程只做 JSON 解析与排队；UObject / 渲染 / 读 RT 一律在游戏线程（或引擎允许的渲染读回路径），完成后再完成 HTTP 响应。

## 6. 配置

`UCesiumDISCaptureHttpSettings`（DeveloperSettings 或既有 Settings 扩展）：

| 字段 | 默认 | 说明 |
|------|------|------|
| `bEnableCaptureHttp` | true | 总开关 |
| `Port` | 8787 | 监听端口 |
| `bBindLocalhostOnly` | true | 仅 127.0.0.1 |

可落盘 `DefaultGame.ini`。

## 7. 错误处理

- 校验：必填字段、数值有限、分辨率正整数上限（例如单边 ≤ 4096）、format 枚举
- 无 Georeference → 503
- 捕获中 → 429
- 捕获/编码异常 → 500，日志带上下文（位姿摘要、分辨率、format）
- 子系统关闭时取消未完成请求并关闭 listener

## 8. 测试

- 自动化：内参→FOV、默认值合并、四元数/轴约定纯函数（若可无世界依赖）
- 手工：PIE 后用 curl / Invoke-WebRequest 调 `POST /capture`，检查 Content-Type 与文件可打开
- 回归：覆盖 `width/height/format`、非法 JSON、无 Georeference、并发第二请求应 429

## 9. 文件布局（预期）

```
Source/cesium_dis/DIS/Capture/
  CesiumDISCaptureHttpSubsystem.h/.cpp
  CesiumDISCaptureService.h/.cpp
  CesiumDISCaptureCameraActor.h/.cpp
  CesiumDISCaptureTypes.h
  CesiumDISCaptureMath.h/.cpp   // FOV / ENU 变换纯函数
```

具体类名可在实现计划中微调，边界保持：HTTP 子系统 / 捕获服务 / 数学 / 捕获 Actor。
