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

启动 Editor 时传入 signalling URL：

```powershell
& D:\epic\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe D:\script\UnrealProject\cesium_dis_open\.worktrees\aircraft-camera-webrtc\cesium_dis.uproject -PixelStreamingURL=ws://127.0.0.1:8888
```

启动已打包的 Standalone 可执行文件时传入相同参数：

```powershell
& <打包输出中的 cesium_dis.exe> -PixelStreamingURL=ws://127.0.0.1:8888
```

## 每飞机 Streamer ID 与浏览器验证

每架飞机的 ID 固定为：

```text
aircraft-<site>-<application>-<entity>
```

启动 SignallingWebServer，再启动带有上述参数的应用。用浏览器打开该官方
SignallingWebServer 所服务的参考前端（默认 player port 为 `80`，即
`http://127.0.0.1/`；若启动输出或配置修改了端口，以其显示的地址为准），选择或连接
目标 streamer。验证浏览器出现该飞机 Render Target 的实时画面，并在服务器日志中确认
streamer 与 player 的连接。这里不依赖未核实的 URL query 参数。

## 官方来源

- https://github.com/EpicGamesExt/PixelStreamingInfrastructure/tree/UE5.7
- https://github.com/EpicGamesExt/PixelStreamingInfrastructure/blob/UE5.7/SignallingWebServer/README.md
