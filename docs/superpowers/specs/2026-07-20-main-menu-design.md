# 主机风格全屏主菜单设计规格

日期：2026-07-20  
状态：已实现（待 PIE 验收）  
方案：C（独立 Slate 主菜单模块 + Manager 编排）

## 1. 背景与目标

当前 Options 为居中半透明弹层，字段全部堆在一页，层次不清，且不像游戏主菜单。需要：

- **启动即加载 Cesium**：地球全屏运行，不被菜单挤占视口
- **全屏主机风格主菜单**：毛玻璃覆盖在地球之上；内容宽、居中、无面板描边
- **顶部分类切换**：网络接收 / 相机控制 / 可视化；设置为左标签右数值的主机式设置行
- **进入仿真**：关闭主菜单，应用设置并开始 DIS 接收；再显示现有作战 UI
- **ESC**：仿真中打开/关闭主菜单
- **功能对齐**：字段与操作与现有 Options 一致（不增业务能力）

视觉参考：已确认的主机风格预览（Cormorant 大标题、稀疏分类文字、设置行、文字型「进入仿真 →」）。

## 2. 非目标

- 重做 Status / Entities / 选中详情面板视觉
- UMG 主菜单或双 UI 体系混用
- 多级钻取栈、关于页、退出游戏
- 保留旧居中 Options 面板（退役）
- 复杂粒子/视频背景；首版以 `SBackgroundBlur` + 暗色叠加达到毛玻璃感

## 3. 架构

```
ACesiumDISDemoManager
  - 生命周期、DIS 网络、设置落盘到成员变量
  - ShowMainMenu / HideMainMenu
  - HandleMainMenuConfirm(Settings)
  - ESC 绑定（替代 ToggleOptions / O）

SCesiumDISMainMenu                    // 全屏壳
  ├── 毛玻璃层（SBackgroundBlur + 暗色遮罩）
  ├── 标题区（CESIUM DIS / 作战指挥）
  ├── SCesiumDISMainMenuCategoryBar   // 网络 | 相机 | 可视化
  ├── 设置列表（按分类切换可见）
  │     └── SCesiumDISSettingsRow     // 左标签 | 右数值/切换
  └── 底部 CTA（进入仿真 / 返回仿真）

CesiumDISStyle                        // 扩展主菜单色与字号常量
```

新建文件（建议路径）：

| 文件 | 职责 |
|------|------|
| `Source/cesium_dis/DIS/UI/SCesiumDISMainMenu.h/.cpp` | 全屏主菜单 |
| `Source/cesium_dis/DIS/UI/SCesiumDISSettingsRow.h/.cpp` | 单行设置（可内联在 MainMenu 文件若过短） |
| `Source/cesium_dis/DIS/UI/CesiumDISMainMenuTypes.h` | `FCesiumDISMainMenuSettings`、分类枚举 |
| `CesiumDISStyle.h/.cpp` | 追加 MainMenu 相关常量 |

`SCesiumDISSettingsRow` 若实现很短，允许与 `SCesiumDISMainMenu` 同文件，避免过度拆分。

## 4. UI 结构与视觉

### 4.1 布局

- 地球：关卡内 Cesium 全屏，布局不变
- 覆盖层：视口 100% 的 Viewport Widget，ZOrder 高于作战面板（打开时）
- 内容：宽度约视口 88%（上限可约 1280px 逻辑宽）、水平居中；无描边、无卡片盒
- 毛玻璃：`SBackgroundBlur`（BlurStrength 可调，目标观感接近预览）+ 半透明深色 `SBorder`/`SOverlay` 叠层；四角可有极淡 L 形饰线（非面板边界）

### 4.2 信息架构

| 分类 | 行 | 控件类型 |
|------|-----|----------|
| 网络接收 | 监听地址 | 可编辑文本 |
| | 监听端口 | 可编辑文本（整数） |
| | 演习编号 | 可编辑文本（整数） |
| | 实体超时 | 可编辑文本（秒） |
| 相机控制 | 环绕旋转灵敏度 | 可编辑文本（float） |
| | 缩放灵敏度 | 可编辑文本（float） |
| 可视化 | 远距显示图标 | 点击切换 开启/关闭 |
| | 图标切换距离 | 可编辑文本（米） |
| | 运动模式 | 点击循环：航位推算平滑 → 航位推算 → 原始 PDU |

### 4.3 交互表现

- 分类：文字按钮，选中项琥珀色 + 底部细线；切换时列表切换（可选短淡入）
- 设置行：悬停整行浅高亮；右值琥珀色；可编辑时聚焦选中文本
- CTA：大号衬线/展示风文字「进入仿真 →」或「返回仿真 →」，非绿色实心按钮块
- 底部提示：`ESC  关闭`（仅仿真中有意义时显示，或始终显示）

## 5. 状态与流程

### 5.1 状态

| 状态 | 含义 |
|------|------|
| `MainMenuVisible` | 全屏主菜单显示 |
| `MainMenuHidden` | 仿真进行中，主菜单关闭 |

标志位建议：`bHasEnteredSimulation`（是否至少成功进入过一次）。

### 5.2 BeginPlay

1. Cesium 已在关卡（既有）
2. `bStartListeningOnBeginPlay` 保持 **false**（接收由进入仿真触发）
3. 显示主菜单：新属性 `bShowMainMenuOnBeginPlay`（默认 true）替换 `bShowOptionsPanelOnBeginPlay`；旧 Options 创建路径删除
4. **不**在此时创建 Status / Entities；进入仿真成功后再 `CreateStatusPanel` / `CreateEntitiesPanel`（若已存在则跳过）

### 5.3 进入仿真 / 返回仿真

`HandleMainMenuConfirm(Settings)`：

1. 校验并写入 Manager 成员（地址、端口、演习、超时、灵敏度、图标开关与距离、运动模式）
2. `ApplySensitivityValues` / `ApplyVisualizationSettingsToEntities` / `ApplyMovementModeToEntities`（与现逻辑对齐）
3. 若当前未监听：`StartListening()`；失败则 **保持菜单打开** 并 `SetWarning`，不进入 Hidden
4. 成功：`HideMainMenu`，`bHasEnteredSimulation = true`，确保作战 UI 已创建，输入模式适合自由飞 + UI 面板

### 5.4 ESC

| 场景 | 行为 |
|------|------|
| 菜单可见且 `!bHasEnteredSimulation` | 不关闭（必须先进入仿真） |
| 菜单隐藏且已进仿真 | `ShowMainMenu`，CTA =「返回仿真」 |
| 菜单可见且已进仿真 | `HideMainMenu`（等同返回，不强制重启接收） |

### 5.5 快捷键

- 绑定 **Escape** 与原 **O / ToggleOptions** 到同一 `HandleToggleMainMenu`（行为见上表）

## 6. 数据接口

```cpp
UENUM()
enum class ECesiumDISMainMenuCategory : uint8
{
	Network,
	Camera,
	Visual
};

struct FCesiumDISMainMenuSettings
{
	FString ListenAddress;
	int32 UDPPort = 3001;
	int32 ExerciseID = 1;
	float EntityTimeoutSeconds = 30.f;
	float OrbitSensitivity = 1.f;
	float ZoomSensitivity = 1.f;
	bool bShowIcons = true;
	float IconDistanceThresholdMeters = 50000.f;
	ECesiumDISMovementMode MovementMode = ECesiumDISMovementMode::DeadReckoningSmoothed;
};
```

菜单构造时从 Manager 当前值填充；确认时整包回传。首版不要求「改一行即时写回」；灵敏度等在 Confirm 时统一 Apply（与现 Options「关面板才 Apply」可略改进为 Confirm 时 Apply，打开菜单期间改值仅本地）。

## 7. Manager 改造要点

- 删除 / 停用 `CreateOptionsPanel` 居中弹层实现；Widget 指针改为 `MainMenuWidget`
- `HandleHideOptionsClicked` 等改为主菜单 Hide/Confirm
- 输入：菜单显示时 `EnableUiInputMode` + 全屏点击拦截（复用或简化 `SCesiumDISInputBlocker`）
- 作战面板 ZOrder 低于主菜单，避免 ESC 打开时被挡住操作

## 8. 测试要点

- 启动：地球可见 + 主菜单覆盖；未自动开始接收
- 改网络参数 → 进入仿真 → 监听成功；菜单关闭；Status/Entities 出现
- 可视化/相机项进入后生效（图标距离、灵敏度、运动模式）
- ESC 开关菜单；未进入前 ESC 不关掉菜单
- 返回仿真不重复破坏已有连接（已监听则只关菜单）
- 监听失败：菜单仍在，有警告
- 无面板描边；内容大致宽居中；分类切换正确

## 9. 实现备注（Slate）

- UE 5.7：`SBackgroundBlur` 实现毛玻璃；若效果不足，可加半透明纯色层，不强求与浏览器 `backdrop-filter` 像素级一致
- 字体：优先项目已有字体（如 Proxima / 现有中文字体）；展示标题可用较大字号 + 字距；不强制引入新字体资产，若缺衬线可用 Bold 大号替代并在实现计划中注明
- 中文文案与现 Options 一致

## 10. 成功标准

- 观感接近已确认主机风格预览（全屏覆盖、无边、宽内容、分类 + 设置行、文字 CTA）
- 功能不丢失现 Options 能力
- Manager 不再内嵌大段 Options 布局代码；主菜单可独立迭代

## 11. 实现备注

代码已在 `feature/main-menu` 落地，相关提交：

| Commit | 说明 |
|--------|------|
| `2febfd0` | feat: add main menu settings types and style tokens |
| `4bfa31a` | fix: align main menu movement mode cycle with DemoManager |
| `9791c2f` | feat: add host-style SCesiumDISMainMenu slate widget |
| `4ac25b9` | fix: use hover SBorder for editable main menu settings rows |
| `3f9b35a` | feat: wire fullscreen main menu into DemoManager |
| `24ba28b` | fix: restore stop/clear controls on combat HUD after Options removal |
| `686af20` | polish: main menu visual fidelity pass |

**PIE 验收（待人工）：** Agent 无法交互式跑完整 PIE。请在 `Content/Main.umap` 按规格 §8 / 计划 Task 5 清单逐项验收（启动毛玻璃、进入仿真、ESC 规则、设置生效、监听失败警告等）。
