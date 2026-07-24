# UE 5.7 Pixel Streaming 本机验证

## 已核实的 UE 5.7 C++ API

后续 `AircraftVideoStreamer` 适配层只能使用下列 UE 5.7 `PixelStreaming` 模块的公开 API：

- Render Target 输入：`PixelStreamingVideoInputRenderTarget.h` 中的
  `FPixelStreamingVideoInputRenderTarget::Create(UTextureRenderTarget2D* Target)`。
- 创建命名 streamer：`IPixelStreamingModule.h` 中的
  `IPixelStreamingModule::Get()`，以及
  `TSharedPtr<IPixelStreamingStreamer> CreateStreamer(const FString& StreamerId)`。
- 绑定输入和 signalling URL：`IPixelStreamingStreamer.h` 中的
  `SetVideoInput(TSharedPtr<FPixelStreamingVideoInput> Input)` 和
  `SetSignallingServerURL(const FString& InSignallingServerURL)`。
- 控制单个 streamer：`IPixelStreamingStreamer::StartStreaming()` 与
  `IPixelStreamingStreamer::StopStreaming()`。

模块级的 `IPixelStreamingModule::StartStreaming()` 和 `StopStreaming()` 会控制所有
streamer；飞机适配层应使用上述单个 streamer 的方法。

## 获取并启动官方基础设施

`D:\epic\UE_5.7\Engine\Plugins\Media\PixelStreaming\Resources\WebServers` 当前只包含
`get_ps_servers.bat` / `.sh` 下载脚本，不包含可直接运行的
`SignallingWebServer`。使用与引擎匹配的官方仓库及 `UE5.7` 分支：

```powershell
git clone --branch UE5.7 https://github.com/EpicGamesExt/PixelStreamingInfrastructure.git D:\PixelStreamingInfrastructure
Set-Location D:\PixelStreamingInfrastructure
.\SignallingWebServer\platform_scripts\cmd\start.bat
```

本机默认 `player_port=80` 常因权限失败（`EACCES`）。若失败，可把
`SignallingWebServer\config.json` 中 `player_port` 改为 `8080`，并把
`https_redirect` 设为 `false`，然后直接启动：

```powershell
Set-Location D:\PixelStreamingInfrastructure\SignallingWebServer
.\platform_scripts\cmd\node\node.exe .\dist\index.js --serve --player_port=8080 --streamer_port=8888 --http_root="$PWD\www" --public_ip=127.0.0.1 --log_config
```

首次执行官方 `start.bat` 需要网络访问、`curl` 和 Windows 自带的 `tar`。脚本会在
`platform_scripts\cmd\node` 缺失时，下载并使用仓库 `NODE_VERSION` 指定的 Node.js
`v22.14.0`，并安装依赖和生成所需构建产物；不要求预先安装系统 Node.js 或 npm。Git
仅用于上述 `git clone` 获取 infrastructure 仓库。

离线部署前，应在联网环境运行一次同版本 `UE5.7` 仓库的 `start.bat`，然后随部署内容
预置脚本会下载或生成的 `platform_scripts\cmd\node`、`platform_scripts\cmd\coturn`、
根目录依赖，以及 `Common\dist`、`Signalling\dist`、`SignallingWebServer\dist` 和
前端输出目录 `SignallingWebServer\www`。否则脚本会尝试下载 Node 或 CoTURN、安装依赖
或重新构建，离线环境将无法完成首次启动。

## 启动应用

推流信令地址/端口可在设置面板「机载相机」中配置（默认 `127.0.0.1:8888`，保存为
`ws://<地址>:<端口>`）。确认官方 SignallingWebServer 已启动后，直接开 Editor /
Standalone 即可；无需再传 `-PixelStreamingURL`。

可选运维覆盖（命令行优先于设置面板）：

```powershell
& D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe D:\script\UnrealProject\cesium_dis_open\.worktrees\aircraft-camera-webrtc\cesium_dis.uproject -PixelStreamingURL=ws://127.0.0.1:8888
```

启动已打包的 Standalone 可执行文件时同样可省略参数，或按需覆盖：

```powershell
& <打包输出中的 cesium_dis.exe> -PixelStreamingURL=ws://127.0.0.1:8888
```

## 浏览器订阅契约

本功能以 UE 5.7（安装目录 `D:\epic\UE_5.7`）为目标版本。每架飞机的 Streamer ID
固定为：

```text
aircraft-<site>-<application>-<entity>
```

例如 DIS 实体 `site=0, application=0, entity=1` 对应
`aircraft-0-0-1`。订阅关系为：

- 一个浏览器会话只订阅一个 `StreamerId`；
- 一个 `StreamerId` 唯一标识一架飞机的命名 streamer；
- 如需同时查看多架飞机，应分别打开多个浏览器会话，并为每个会话指定不同的
  `StreamerId`。

UE 5.7 官方 Pixel Streaming frontend 的 URL 参数名是区分大小写的 `StreamerId`
（已按 `PixelStreamingInfrastructure` 的 `UE5.7` 分支
`Frontend/library/src/Config/Config.ts` 核实）。本机若将 `player_port` 设为 `8080`，
订阅示例为：

```text
http://127.0.0.1:8080/?StreamerId=aircraft-0-0-1
```

默认官方配置 `player_port=80` 时可用：

```text
http://127.0.0.1/?StreamerId=aircraft-0-0-1
```

若 signalling server 以其他 frontend 端口启动，则使用：

```text
http://127.0.0.1:<frontend-port>/?StreamerId=aircraft-0-0-1
```

注意：`8888` 是 UE Streamer 的 WebSocket 信令端口（`ws://127.0.0.1:8888`），
不要在浏览器地址栏打开它。

先按“获取并启动官方基础设施”中的 `start.bat` 命令启动
SignallingWebServer，再按“启动应用”中的命令启动 Editor 或已打包程序。浏览器连接后，
应同时在画面和 signalling server 日志中核对目标 Streamer ID，避免误订阅其他飞机。

UE 5.7 的 Pixel Streaming 编码适配器中，目标码率控制是进程全局设置，并非每个
streamer 独立设置。因此当前每机 `BitrateKbps` 最终会影响同一 UE 进程中的其他
streamer；部署时应统一码率策略，不应把它视为严格的每机隔离配置。

## 验收清单

自动化回归（`Automation RunTests cesium_dis.DIS`）已验证：

- [x] 默认机腹挂载参数及非法值回退；
- [x] 自定义相对位置/旋转与飞机世界变换组合；
- [x] 飞机 Pitch/Roll/Yaw 会进入挂载相机姿态组合；
- [x] Preview demand 清除后释放 Render Target、SceneCapture 与 Cesium 注册；
- [x] Streamer ID 格式和视频输入不可用时拒绝启动；
- [x] 相机配置合并、范围校验与组件启用/禁用生命周期。

以下仍需操作员在 PIE/浏览器中手工确认：

- [ ] 飞机详情中“相机视角”开关只对飞机显示，且开关能正确显示/隐藏预览；
- [ ] 默认机腹视角的实际画面方向正确；
- [ ] 修改自定义相对位置和旋转后，实际预览立即匹配；
- [ ] 飞机俯仰、滚转变化时，实际预览与机体同步；
- [ ] 修改相机设置、重启 Editor 后，设置持久化结果正确；
- [ ] 关闭详情预览、关闭相机、删除实体或停止 PIE 后，无遗留预览资源；
- [ ] 使用 `?StreamerId=...` 订阅时，浏览器 WebRTC 视频来自目标飞机；
- [ ] 浏览器断连后，最后一个订阅者对应的编码与相机资源被回收；
- [ ] 两架飞机同时预览/订阅时，画面、Streamer ID 和资源生命周期互不串扰；
- [ ] Pixel Streaming 插件或 signalling server 不可用时，本地预览仍可用，视频失败有
  明确日志/状态。

当前状态：代码自动化已通过；完整的 PIE 实际画面和浏览器 WebRTC 清单尚待人工验收，
不应据此文档宣称端到端 WebRTC 已完成手工验证。

## 官方来源

- https://github.com/EpicGamesExt/PixelStreamingInfrastructure/tree/UE5.7
- https://github.com/EpicGamesExt/PixelStreamingInfrastructure/blob/UE5.7/SignallingWebServer/README.md
