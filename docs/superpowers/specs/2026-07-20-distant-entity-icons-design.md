# 远距实体图标 / 近距模型切换设计

日期：2026-07-20  
状态：待审阅  

## 1. 背景与目标

自由飞行时，远处实体的 3D 模型过小、过密，不便辨认。需要：

- **拉远超过阈值**：隐藏 3D 模型，显示屏幕空间图标（由 SVG 导入的 Texture2D）
- **拉近低于阈值，或进入 Focus**：显示 3D 模型，隐藏图标
- **文字标签**：保持现有行为（`bShowLabels`、Focus 时隐藏），与图标独立叠加
- **适用范围**：所有 DIS 实体
- **配置**：Settings / Options 可动态开关与改阈值；视觉映射可按实体类型指定图标

## 2. 非目标

- 运行时直接解析 SVG 文件（导入期烘焙为 Texture2D）
- 参考项目式「仅标签换图标、模型始终显示」
- 尾迹 / 特效随距离切换（本期不改）

## 3. 行为规则

| 条件 | 3D Mesh | Icon Widget | Label Widget |
|------|---------|-------------|--------------|
| `bShowIcons == false` | 显示 | 隐藏 | 现有规则 |
| Focus 模式 | **强制显示** | 隐藏 | 现有（Focus 隐藏） |
| 距离 ≥ 阈值 且非 Focus | 隐藏 | 显示 | 现有规则 |
| 距离 < 阈值 且非 Focus | 显示 | 隐藏 | 现有规则 |

距离定义：实体世界位置到玩家相机位置的欧氏距离（cm→m）。  
滞回：进入图标态用 `Threshold`，回到模型态用 `Threshold * 0.9`，减少边界抖动。

## 4. 配置

### 4.1 `FCesiumDISVisualizationSettings`

| 字段 | 类型 | 默认 | 说明 |
|------|------|------|------|
| `bShowIcons` | bool | true | 总开关 |
| `IconDistanceThresholdMeters` | float | 1000 | 切换距离（米），Clamp 10–1e6 |
| `DefaultEntityIcon` | SoftObjectPtr\<UTexture2D\> | 可选 | 未映射类型时的默认图标 |

`bShowLabels` / Trails 保持不变。

### 4.2 `FCesiumDISVisualProfile`

新增：

| 字段 | 类型 | 说明 |
|------|------|------|
| `EntityIcon` | SoftObjectPtr\<UTexture2D\> | 该类型远距图标；空则用 DefaultEntityIcon |

### 4.3 Options 面板（运行时可改）

- 勾选：显示远距图标  
- 数值框：图标切换距离（米）  
- 应用后写入 `UCesiumDISSettings` 并 `SaveConfig()`，广播到已有实体

## 5. 组件与代码改动

### 5.1 `ACesiumDISEntityActor`

- 新增 `IconWidgetComponent`（`EWidgetSpace::Screen`）+ 简易 Icon Widget（`UImage`）
- 扩展 `SetVisualizationOptions`：传入 `bShowIcons`、阈值（米）
- 新增 `UpdateDistantVisuals()`（可与 `UpdateLabel` 同频或 10Hz 节流）：
  - 计算相机距离
  - 按第 3 节规则切换 Mesh / SkeletalMesh / Icon 可见性
  - Focus 优先于距离

### 5.2 DemoManager

- BeginPlay / Options 应用时，把 Visualization 设置下发到所有 `EntityActors`
- Options UI 增加 Icons 相关控件

### 5.3 资源

- Content 下提供一张默认飞机/实体图标 Texture2D（可由 SVG 导入）
- 类型专用图标在 `UCesiumDISEntityVisualSettings` 映射中配置

## 6. 验收

1. 默认开启图标；远于 1000m 见图标不见模型，标签仍可按开关显示  
2. 靠近后模型出现、图标消失；边界附近无明显闪烁（滞回）  
3. Focus 某实体：该实体始终模型，无图标  
4. Options 改阈值 / 关图标后立即对已存在实体生效，且写入 ini  
5. 映射了 `EntityIcon` 的类型显示对应贴图，未映射用默认图  

## 7. 风险与缓解

| 风险 | 缓解 |
|------|------|
| 实体很多时每帧算距离 | 节流到 ~10Hz；仅更新可见性变化时 SetVisibility |
| Soft 贴图未加载 | 异步 Load；未就绪时仅隐藏模型不闪空图，或短暂保留模型 |
| 与现有 Label 缩放冲突 | Icon 独立组件与独立缩放（可选固定屏幕像素） |
