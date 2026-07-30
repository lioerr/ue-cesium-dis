// 包含对应的头文件，该头文件中定义了 ACesiumDISDemoManager 类
#include "CesiumDISDemoManager.h"

// 包含飞机相机服务头文件，用于飞机相机预览功能
#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"
#include "DIS/AircraftCamera/CesiumDISAircraftCameraTypes.h"
// 包含相机控制组件头文件，用于环绕、缩放等相机操作
#include "CesiumDISCameraRigComponent.h"
// 包含相机类型定义头文件，包含视角模式枚举等
#include "CesiumDISCameraTypes.h"
// 包含网络子系统头文件，用于 DIS UDP 网络通信
#include "CesiumDISNetworkSubsystem.h"
// 包含 DIS 全局设置头文件，用于读取项目设置中的配置
#include "CesiumDISSettings.h"
// 包含 Cesium 3D 瓦片集头文件，用于操作地形和影像瓦片
#include "Cesium3DTileset.h"
// 包含 Cesium 地球锚点组件头文件，用于经纬高坐标转换
#include "CesiumGlobeAnchorComponent.h"
// 包含 Cesium 高度采样结果头文件，用于异步查询地形高度
#include "CesiumSampleHeightResult.h"
// 包含 DIS 游戏管理器头文件（来自 GRILL DIS 插件）
#include "DISGameManager.h"
// 包含地理参考系统头文件（来自 GRILL DIS 插件），用于坐标转换
#include "GeoReferencingSystem.h"
// 包含游戏静态函数库头文件，用于获取 Actor 等通用操作
#include "Kismet/GameplayStatics.h"
// 包含实体视觉设置头文件，用于实体类型到视觉资源的映射
#include "CesiumDISEntityVisualSettings.h"
// 包含 DIS 实体 Actor 头文件
#include "CesiumDISEntityActor.h"
// 包含 DIS 空中实体头文件
#include "CesiumDISAirEntity.h"
// 包含 DIS 地面实体头文件
#include "CesiumDISLandEntity.h"
// 包含 DIS 样式头文件，定义 UI 颜色和样式
#include "CesiumDISStyle.h"
// 包含主菜单 Slate 控件头文件
#include "SCesiumDISMainMenu.h"
// 包含基础组件头文件，用于操作碰撞设置
#include "Components/PrimitiveComponent.h"
// 包含游戏实例头文件，用于获取子系统
#include "Engine/GameInstance.h"
// 包含游戏视口客户端头文件，用于添加/移除 Slate UI 控件
#include "Engine/GameViewportClient.h"
// 包含世界头文件
#include "Engine/World.h"
// 包含 Slate 应用头文件，用于全局 Slate 操作
#include "Framework/Application/SlateApplication.h"
// 包含浮空 Pawn 移动组件头文件，用于禁用 DynamicPawn 的自动移动
#include "GameFramework/FloatingPawnMovement.h"
// 包含玩家控制器头文件，用于输入处理
#include "GameFramework/PlayerController.h"
// 包含弹簧臂组件头文件
#include "GameFramework/SpringArmComponent.h"
// 包含输入组件头文件，用于绑定键盘快捷键
#include "Components/InputComponent.h"
// 包含 DIS 类别枚举映射头文件（来自 GRILL DIS 插件）
#include "DISClassEnumMappings.h"
// 包含输入核心类型头文件
#include "InputCoreTypes.h"
// 包含 PDU 处理器头文件（来自 GRILL DIS 插件）
#include "PDUProcessor.h"
// 包含 Slate 按钮控件头文件
#include "Widgets/Input/SButton.h"
// 包含 Slate 复选框控件头文件
#include "Widgets/Input/SCheckBox.h"
// 包含 Slate 图像控件头文件
#include "Widgets/Images/SImage.h"
// 包含 Slate 边框布局控件头文件
#include "Widgets/Layout/SBorder.h"
// 包含 Slate 盒子布局控件头文件
#include "Widgets/Layout/SBox.h"
// 包含 Slate 滚动盒子控件头文件
#include "Widgets/Layout/SScrollBox.h"
// 包含 Slate 均匀网格面板控件头文件
#include "Widgets/Layout/SUniformGridPanel.h"
// 包含 Slate 盒子面板控件头文件（水平/垂直）
#include "Widgets/SBoxPanel.h"
// 包含 Slate 覆盖层控件头文件
#include "Widgets/SOverlay.h"
// 包含 Slate 文本块控件头文件
#include "Widgets/Text/STextBlock.h"
// 包含 Slate 列表视图控件头文件
#include "Widgets/Views/SListView.h"
// 包含纹理渲染目标头文件，用于飞机相机预览画面
#include "Engine/TextureRenderTarget2D.h"
// 包含核心样式头文件，用于获取默认字体等
#include "Styling/CoreStyle.h"
// 包含 Slate 笔刷头文件，用于 UI 背景和图像绘制
#include "Styling/SlateBrush.h"
// 包含 Slate 表格行控件头文件
#include "Widgets/Views/STableRow.h"
// 包含 Slate 表格视图基类头文件
#include "Widgets/Views/STableViewBase.h"

// 匿名命名空间，其中的类和函数仅在当前编译单元可见
namespace
{
/**
 * 输入阻挡器控件
 * 继承自 SBorder，用于在 UI 面板背景上拦截鼠标输入
 * 防止鼠标点击穿透到游戏世界中
 */
class SCesiumDISInputBlocker : public SBorder
{
public:
	// 构造函数，初始化背景笔刷为黑色
	SCesiumDISInputBlocker()
		: BackgroundBrush(FLinearColor::Black)
	{
	}

	// Slate 宏：开始声明参数
	SLATE_BEGIN_ARGS(SCesiumDISInputBlocker) {}
	// Slate 默认插槽：允许子内容
	SLATE_DEFAULT_SLOT(FArguments, Content)
	// Slate 参数：背景颜色
	SLATE_ARGUMENT(FLinearColor, BackgroundColor)
	// Slate 参数：内边距
	SLATE_ARGUMENT(FMargin, Padding)
	// Slate 宏：结束声明参数
	SLATE_END_ARGS()

	// 构建控件函数
	void Construct(const FArguments& InArgs)
	{
		// 根据传入的背景颜色创建画刷
		BackgroundBrush = FSlateColorBrush(InArgs._BackgroundColor);
		// 调用父类 SBorder 的构建函数，设置边框图像和内边距
		SBorder::Construct(SBorder::FArguments()
			.BorderImage(&BackgroundBrush)       // 设置背景画刷
			.Padding(InArgs._Padding)             // 设置内边距
			[
				InArgs._Content.Widget            // 设置子内容控件
			]);
	}

	// 鼠标按下事件：返回 Handled 表示已处理，阻止事件继续传播
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	// 鼠标抬起事件：返回 Handled 阻止传播
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	// 鼠标移动事件：返回 Handled 阻止传播
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }
	// 鼠标滚轮事件：返回 Handled 阻止传播
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override { return FReply::Handled(); }

private:
	// 背景画刷（纯色画刷），用于绘制面板背景
	FSlateColorBrush BackgroundBrush;
};

/** 辅助函数：构建选中实体面板中的键值对详情行 */
static TSharedRef<SWidget> MakeDetailRow(
	const FString& Label,                                          // 标签文本（如"速度"）
	const FText& Value,                                            // 值文本
	const FLinearColor& ValueColor = CesiumDISStyle::TacticalGreen) // 值的颜色，默认为战术绿色
{
	// 创建一个水平盒子，左边放标签，右边放值
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)  // 左侧标签：自动宽度，垂直居中
		  .Padding(FMargin(0.0f, 2.0f, 12.0f, 2.0f))                // 内边距：左0 上2 右12 下2
		  [
			  SNew(SBox).WidthOverride(110.0f)                      // 固定宽度110像素的盒子
			  [
				  SNew(STextBlock)                                   // 标签文本块
				  .Text(FText::FromString(Label))                   // 设置标签文本
				  .ColorAndOpacity(CesiumDISStyle::DimText)         // 暗色文字颜色
				  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 11)) // 等宽字体，大小11
			  ]
		  ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center) // 右侧值：填充剩余宽度，垂直居中
		  [
			  SNew(STextBlock)                                       // 值文本块
			  .Text(Value)                                           // 设置值文本
			  .ColorAndOpacity(ValueColor)                          // 设置值颜色
			  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))    // 等宽字体，大小12
		  ];
}

/** 辅助函数：构建带 Lambda 值生产器的键值对详情行（值在每次刷新时动态计算） */
template<typename LambdaType>
static TSharedRef<SWidget> MakeDetailRow_Lambda(
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis,                 // DemoManager 的弱引用
	const FString& Label,                                           // 标签文本
	LambdaType ValueProducer,                                       // 值生产器 Lambda（返回 FText）
	const FLinearColor& ValueColor = CesiumDISStyle::TacticalGreen) // 值颜色
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		  .Padding(FMargin(0.0f, 2.0f, 12.0f, 2.0f))
		  [
			  SNew(SBox).WidthOverride(110.0f)
			  [
				  SNew(STextBlock)
				  .Text(FText::FromString(Label))
				  .ColorAndOpacity(CesiumDISStyle::DimText)
				  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			  ]
		  ]
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		  [
			  SNew(STextBlock)
			  .Text_Lambda([WeakThis, ValueProducer]()               // 使用 Lambda 动态生成文本
			  {
				  // 检查弱引用是否有效
				  if (!WeakThis.IsValid()) return FText::GetEmpty();
				  // 调用值生产器获取文本
				  return ValueProducer(WeakThis.Get());
			  })
			  .ColorAndOpacity(ValueColor)
			  .Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		  ];
}

/** 辅助函数：构建战术风格按钮（带彩色文字） */
static TSharedRef<SButton> MakeTacticalButton(
	const FString& InText,          // 按钮文字
	const FLinearColor& InTextColor, // 文字颜色
	FOnClicked InOnClicked)          // 点击回调
{
	return SNew(SButton)
		.ButtonColorAndOpacity(FLinearColor(0.08f, 0.1f, 0.07f, 0.9f)) // 按钮背景色：深绿半透明
		.ForegroundColor(InTextColor)                                   // 前景色（文字颜色）
		.ContentPadding(FMargin(10.0f, 4.0f))                           // 内容内边距
		.OnClicked(InOnClicked)                                         // 绑定点击回调
		[
			SNew(STextBlock)                                            // 按钮内的文本块
			.Text(FText::FromString(InText))                            // 设置按钮文字
			.ColorAndOpacity(InTextColor)                               // 文字颜色
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))         // 等宽字体，大小11
		];
}
} // 匿名命名空间结束

// 构造函数：初始化组件和默认值
ACesiumDISDemoManager::ACesiumDISDemoManager()
{
	// 启用 Tick，每帧更新
	PrimaryActorTick.bCanEverTick = true;
	// 设置 Tick 组为 PostUpdateWork，在 DynamicPawn/FloatingPawnMovement 之后运行
	// 这样我们可以在自由飞行模式中接管移动控制
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	// 创建相机控制组件（默认子对象）
	CameraRig = CreateDefaultSubobject<UCesiumDISCameraRigComponent>(TEXT("CesiumDISCameraRig"));
}

// 静态方法：获取当前世界中的 DemoManager 实例
ACesiumDISDemoManager* ACesiumDISDemoManager::Get(UObject* worldContextObject)
{
	// 从世界上下文对象获取 World
	if (UWorld* World = GEngine->GetWorldFromContextObject(worldContextObject, EGetWorldErrorMode::LogAndReturnNull))
	{
		// 查找场景中所有的 ACesiumDISDemoManager Actor
		TArray<AActor*> Actors;
		UGameplayStatics::GetAllActorsOfClass(World, ACesiumDISDemoManager::StaticClass(), Actors);
		// 如果只有一个实例，直接返回
		if (Actors.Num() == 1)
		{
			return Cast<ACesiumDISDemoManager>(Actors[0]);
		}
	}
	// 未找到或找到多个则返回空
	return nullptr;
}

// 游戏开始时调用
void ACesiumDISDemoManager::BeginPlay()
{
	// 调用父类 BeginPlay
	Super::BeginPlay();

	// 本地地形物理 LOD 非常粗糙，会在视觉地面以上数十公里处形成看不见的"天花板/地板"
	// 关闭物理网格，使自由相机能够到达地表
	// 同时在 Tick 中禁用动态速度，这样不会将 MaxSpeed 置零
	DisableTilesetPhysicsMeshes();

	// 获取游戏实例并从中获取网络子系统和 PDU 处理器
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		// 获取网络子系统（负责 UDP 网络通信）
		NetworkSubsystem = GameInstance->GetSubsystem<UCesiumDISNetworkSubsystem>();
		// 获取 PDU 处理器（负责解析 DIS PDU 数据）
		PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
	}

	// 从项目设置中读取默认配置
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	if (Settings)
	{
		// 读取监听地址
		ListenAddress = Settings->Receive.ReceiveAddress;
		// 读取 UDP 端口
		UDPPort = Settings->Receive.ReceivePort;
		// 读取演习 ID
		ExerciseID = Settings->Receive.ExerciseID;
		// 读取实体超时时间
		EntityTimeoutSeconds = Settings->EntityTimeoutSeconds;
		// 读取运动模式
		MovementMode = Settings->MovementMode;
		// 读取是否自动连接
		bStartListeningOnBeginPlay = Settings->Receive.bAutoConnectReceive;
		// 读取相机环绕灵敏度
		CurrentOrbitSensitivity = Settings->Camera.OrbitRotationSensitivity;
		// 读取相机缩放灵敏度
		CurrentZoomSensitivity = Settings->Camera.ZoomSensitivity;
		// 读取是否显示图标
		bShowIcons = Settings->Visualization.bShowIcons;
		// 读取图标显示距离阈值
		IconDistanceThresholdMeters = Settings->Visualization.IconDistanceThresholdMeters;
	}

	// 创建飞机相机服务对象（用于跟随飞机实体的相机预览）
	AircraftCameraService = NewObject<UCesiumDISAircraftCameraService>(this);

	// 如果场景中没有地理参考系统 Actor，则创建一个
	// GRILL 的 ADISGameManager::BeginPlay 和 UDISReceiveComponent::BeginPlay
	// 都会调用 AGeoReferencingSystem::GetGeoReferencingSystem() 来查找此 Actor
	if (!AGeoReferencingSystem::GetGeoReferencingSystem(GetWorld()))
	{
		// 创建 Actor 生成参数
		FActorSpawnParameters GeoSpawnParams;
		// 设置碰撞处理方式为始终生成（忽略碰撞）
		GeoSpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		// 在原点生成地理参考系统 Actor
		AGeoReferencingSystem* GeoRef = GetWorld()->SpawnActor<AGeoReferencingSystem>(
			AGeoReferencingSystem::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, GeoSpawnParams);
		if (GeoRef)
		{
			// 设置 Actor 标签
			GeoRef->SetActorLabel(TEXT("DIS_GeoReferencingSystem"));
		}
	}

	// 使用延迟生成方式创建 GRILL 的 ADISGameManager
	// 关键：ADISGameManager::BeginPlay() 会处理 DISClassEnum 来构建
	// WildcardMappings 和 DISClassMappings。如果使用普通 SpawnActor，
	// BeginPlay 会在我们设置 DISClassEnum 之前运行，导致映射为空
	FTransform GameManagerTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	DISGameManager = Cast<ADISGameManager>(
		GetWorld()->SpawnActorDeferred<ADISGameManager>(
			ADISGameManager::StaticClass(), GameManagerTransform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn));

	if (DISGameManager)
	{
		// 设置 DIS 演习 ID
		DISGameManager->ExerciseID = ExerciseID;
		// 设置站点 ID 为 0
		DISGameManager->SiteID = 0;
		// 设置应用 ID 为 0
		DISGameManager->ApplicationID = 0;
		// AutoConnectReceiveAddresses 是 protected 的且默认为 false
		// 这正是我们需要的（Socket 由 NetworkSubsystem 管理）

		// 在 C++ 中创建通配符 DISClassEnumMappings（所有实体类型 -> ACesiumDISEntityActor）
		// 必须在 FinishSpawningActor 之前设置，以便 BeginPlay 能处理它
		UDISClassEnumMappings* EnumMappings = NewObject<UDISClassEnumMappings>(DISGameManager);
		// 创建通配符映射结构
		FDISClassEnumStruct WildcardMapping;
		// 设置 DIS 实体类为 ACesiumDISEntityActor（通配符：匹配所有实体类型）
		WildcardMapping.DISEntity = ACesiumDISEntityActor::StaticClass();
		// 创建通配符实体类型（所有字段都不指定具体值，即匹配所有）
		FEntityType WildcardType;
		WildcardType.bUseSpecific_EntityKind = false;   // 不指定实体种类
		WildcardType.bUseSpecific_Domain = false;       // 不指定域（空/陆/海）
		WildcardType.bUseSpecific_Country = false;      //不指定国家
		WildcardType.bUseSpecific_Category = false;     // 不指定类别
		WildcardType.bUseSpecific_Subcategory = false;  // 不指定子类别
		WildcardType.bUseSpecific_Specific = false;     // 不指定具体类型
		WildcardType.bUseSpecific_Extra = false;        // 不指定额外类型
		// 将通配符类型添加到映射的关联枚举数组中
		WildcardMapping.AssociatedDISEnumerations.Add(WildcardType);
		// 将通配符映射添加到枚举映射数组中
		EnumMappings->DISClassEnumArray.Add(WildcardMapping);
		// 将枚举映射设置到 DISGameManager 上
		DISGameManager->DISClassEnum = EnumMappings;

		// 完成生成 - 这会触发 BeginPlay，此时 DISClassEnum 已设置好
		UGameplayStatics::FinishSpawningActor(DISGameManager, GameManagerTransform);
	}

	// 验证实体视觉映射设置
	if (const UCesiumDISEntityVisualSettings* VisualSettings = GetDefault<UCesiumDISEntityVisualSettings>())
	{
		// 存储映射验证的警告信息
		TArray<FString> MappingWarnings;
		// 验证实体类型映射
		UCesiumDISEntityVisualSettings::ValidateMappings(VisualSettings->EntityTypeMappings, MappingWarnings);
		// 输出映射数量日志
		UE_LOG(LogTemp, Log, TEXT("Cesium DIS visual mappings: %d"), VisualSettings->EntityTypeMappings.Num());
		// 输出每个映射警告
		for (const FString& MappingWarning : MappingWarnings)
		{
			UE_LOG(LogTemp, Warning, TEXT("Cesium DIS visual mapping: %s"), *MappingWarning);
		}
	}

	// 如果设置为 BeginPlay 时自动监听，则启动监听
	if (bStartListeningOnBeginPlay)
	{
		StartListening();
	}

	// 如果设置为 BeginPlay 时显示主菜单，则显示
	if (bShowMainMenuOnBeginPlay)
	{
		ShowMainMenu();
	}

	// 绑定键盘快捷键
	BindKeyboardShortcuts();
}

// 绑定键盘快捷键
void ACesiumDISDemoManager::BindKeyboardShortcuts()
{
	// 获取第一玩家控制器
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	// 如果控制器或输入组件无效则返回
	if (!PC || !PC->InputComponent)
	{
		return;
	}

	// 绑定"自由视角"快捷键（N 键）
	PC->InputComponent->BindAction(TEXT("FreeView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFreeViewShortcut);
	// 绑定"下一个直接视角"快捷键（M 键，循环切换实体）
	PC->InputComponent->BindAction(TEXT("NextDirectView"), IE_Pressed, this, &ACesiumDISDemoManager::HandleNextDirectViewShortcut);
	// 绑定"切换选项菜单"快捷键（O 键）
	PC->InputComponent->BindAction(TEXT("ToggleOptions"), IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleMainMenu);
	// 绑定"聚焦"快捷键（F 键）
	PC->InputComponent->BindAction(TEXT("Focus"), IE_Pressed, this, &ACesiumDISDemoManager::HandleFocusShortcut);
	// 绑定 ESC 键切换主菜单显示/隐藏
	PC->InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ACesiumDISDemoManager::HandleToggleMainMenu);
}

// 自由视角快捷键处理
void ACesiumDISDemoManager::HandleFreeViewShortcut()
{
	// 调用自由视角按钮点击处理
	HandleFreeViewClicked();
}

// 下一个实体快捷键处理
void ACesiumDISDemoManager::HandleNextDirectViewShortcut()
{
	// 调用选择下一个实体按钮点击处理
	HandleSelectNextEntityClicked();
}

// 聚焦快捷键处理
void ACesiumDISDemoManager::HandleFocusShortcut()
{
	// 调用聚焦选中实体按钮点击处理
	HandleFocusSelectedEntityClicked();
}

// 游戏结束时调用，清理资源
void ACesiumDISDemoManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 销毁实体列表面板
	DestroyEntitiesPanel();
	// 隐藏主菜单
	HideMainMenu();
	// 销毁状态面板
	DestroyStatusPanel();
	// 停止网络监听
	StopListening();
	// 清除所有实体
	ClearEntities();
	// 清除飞机相机选中实体
	if (AircraftCameraService)
	{
		AircraftCameraService->ClearSelectedEntity();
	}
	// 如果飞机相机服务存在，释放所有资源
	if (AircraftCameraService)
	{
		AircraftCameraService->ReleaseAll();
		AircraftCameraService = nullptr;
	}
	// 调用父类 EndPlay
	Super::EndPlay(EndPlayReason);
}

// 关闭 Cesium 瓦片集的物理网格
void ACesiumDISDemoManager::DisableTilesetPhysicsMeshes()
{
	// 如果没有 World 则返回
	if (!GetWorld())
	{
		return;
	}

	// 获取场景中所有的 Cesium 3D 瓦片集 Actor
	TArray<AActor*> TilesetActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACesium3DTileset::StaticClass(), TilesetActors);
	// 遍历每个瓦片集
	for (AActor* Actor : TilesetActors)
	{
		ACesium3DTileset* Tileset = Cast<ACesium3DTileset>(Actor);
		if (!Tileset)
		{
			continue;
		}

		// 停止生成粗糙 LOD 物理网格（避免数十公里处的隐形地板）
		if (Tileset->GetCreatePhysicsMeshes())
		{
			Tileset->SetCreatePhysicsMeshes(false);
		}

		// Cesium 会在新显示的瓦片上重新启用 QueryAndPhysics 碰撞
		// Actor 级别的标志可以一次性关闭所有组件碰撞，无需遍历每个基础组件
		Tileset->SetActorEnableCollision(false);
	}

	// 如果有瓦片集被处理，标记物理已关闭
	if (TilesetActors.Num() > 0)
	{
		bTilesetPhysicsDisabled = true;
	}
}

// 配置自由飞行模式的 Pawn
void ACesiumDISDemoManager::ConfigureFreeFlightPawn(APawn* Pawn)
{
	// 如果 Pawn 无效则返回
	if (!Pawn)
	{
		return;
	}

	// 关闭 Pawn 的碰撞
	Pawn->SetActorEnableCollision(false);

	// 关键：FloatingPawnMovement 总是会对世界几何体进行碰撞检测
	// 粗糙的 Cesium 物理仍会阻挡下降，除非完全禁用它并用
	// AddActorWorldOffset(bSweep=false) 手动驱动位移
	if (UFloatingPawnMovement* Movement = Pawn->FindComponentByClass<UFloatingPawnMovement>())
	{
		// 立即停止移动
		Movement->StopMovementImmediately();
		// 停用移动组件
		Movement->Deactivate();
		// 禁用组件 Tick
		Movement->SetComponentTickEnabled(false);
		// 永久禁用 Tick
		Movement->PrimaryComponentTick.bCanEverTick = false;
	}

	// 如果尚未调整过 Pawn 碰撞
	if (!bPawnCollisionAdjusted)
	{
		// 获取所有基础组件
		TArray<UPrimitiveComponent*> PrimitiveComponents;
		Pawn->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		// 遍历每个基础组件
		for (UPrimitiveComponent* PrimComp : PrimitiveComponents)
		{
			// 完全禁用碰撞
			PrimComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			// 对所有通道的碰撞响应设置为忽略
			PrimComp->SetCollisionResponseToAllChannels(ECR_Ignore);
		}

		// DynamicPawn 蓝图：当地形 LOD 物理/追踪不可靠时，需要手动模式
		// 通过反射查找并关闭 bEnableDynamicSpeed 属性
		if (FBoolProperty* EnableDynamicSpeedProp =
				FindFProperty<FBoolProperty>(Pawn->GetClass(), TEXT("bEnableDynamicSpeed")))
		{
			EnableDynamicSpeedProp->SetPropertyValue_InContainer(Pawn, false);
		}

		// 输出日志：自由飞行手动移动已启用
		UE_LOG(LogTemp, Warning,
			TEXT("CesiumDIS: free-flight manual move enabled on %s (no collision sweep)"),
			*Pawn->GetName());
	}
}

// 应用手动自由飞行移动
void ACesiumDISDemoManager::ApplyManualFreeFlightMovement(float DeltaTime)
{
	// 如果 DeltaTime 无效则返回
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	// 聚焦模式使用实体相机；不驱动自由 Pawn
	if (CameraRig && CameraRig->GetViewMode() != ECesiumDISEntityViewMode::FreeFlying)
	{
		return;
	}

	// 获取玩家控制器
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}

	// 获取当前操控的 Pawn
	APawn* Pawn = PC->GetPawn();
	if (!Pawn)
	{
		return;
	}

	// 配置自由飞行 Pawn（禁用碰撞和移动组件）
	ConfigureFreeFlightPawn(Pawn);
	// 标记碰撞已调整
	bPawnCollisionAdjusted = true;

	// 鼠标滚轮调整自由飞行速度（DynamicPawn 通常会做此操作）
	const float WheelDelta = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
	if (!FMath::IsNearlyZero(WheelDelta))
	{
		// 向上滚加速 1.25 倍，向下滚减速 0.8 倍
		const float Factor = WheelDelta > 0.0f ? 1.25f : 0.8f;
		// 限制速度在 1000~50000000 厘米/秒之间
		FreeFlightSpeed = FMath::Clamp(FreeFlightSpeed * Factor, 1000.0f, 50000000.0f);
	}

	// 获取移动输入向量
	FVector InputVector = Pawn->ConsumeMovementInputVector();
	// 如果输入向量几乎为零（可能被 FloatingPawnMovement 或 UI 消费了）
	if (InputVector.IsNearlyZero())
	{
		// 手动检查 WASD QE 按键状态
		const FRotationMatrix ViewMatrix(Pawn->GetViewRotation());
		if (PC->IsInputKeyDown(EKeys::W))  // W 键：前进
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::X);
		}
		if (PC->IsInputKeyDown(EKeys::S))  // S 键：后退
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::X);
		}
		if (PC->IsInputKeyDown(EKeys::D))  // D 键：右移
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::Y);
		}
		if (PC->IsInputKeyDown(EKeys::A))  // A 键：左移
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::Y);
		}
		if (PC->IsInputKeyDown(EKeys::E) || PC->IsInputKeyDown(EKeys::SpaceBar))  // E/空格：上升
		{
			InputVector += ViewMatrix.GetScaledAxis(EAxis::Z);
		}
		if (PC->IsInputKeyDown(EKeys::Q) || PC->IsInputKeyDown(EKeys::LeftControl))  // Q/Ctrl：下降
		{
			InputVector -= ViewMatrix.GetScaledAxis(EAxis::Z);
		}
	}

	// 如果有有效输入
	if (!InputVector.IsNearlyZero())
	{
		// 计算位移向量：归一化输入 * 速度 * 时间
		const FVector Delta = InputVector.GetClampedToMaxSize(1.0f) * FreeFlightSpeed * DeltaTime;
		// bSweep=false：忽略粗糙的 Cesium 物理 LOD（会在数十公里处阻挡）
		Pawn->AddActorWorldOffset(Delta, false, nullptr, ETeleportType::None);
	}

	// 通过 Cesium 高度采样进行精确的地面限制（不使用物理网格）
	TerrainSampleRetrySeconds += DeltaTime;
	// 每 0.15 秒采样一次地形高度
	if (!bTerrainSamplePending && TerrainSampleRetrySeconds >= 0.15f)
	{
		TerrainSampleRetrySeconds = 0.0f;
		RequestTerrainHeightSample(Pawn);
	}
	// 将 Pawn 限制在地形以上
	ClampPawnAboveTerrain(Pawn);
}

// 请求异步采样地形高度
void ACesiumDISDemoManager::RequestTerrainHeightSample(APawn* Pawn)
{
	// 如果 Pawn 无效、World 无效或已有采样在进行中则返回
	if (!Pawn || !GetWorld() || bTerrainSamplePending)
	{
		return;
	}

	// 获取 Pawn 上的 Cesium 地球锚点组件
	UCesiumGlobeAnchorComponent* GlobeAnchor =
		Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>();
	if (!GlobeAnchor)
	{
		return;
	}

	// 查找场景中的第一个 Cesium 瓦片集
	TArray<AActor*> TilesetActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACesium3DTileset::StaticClass(), TilesetActors);
	ACesium3DTileset* Tileset = nullptr;
	for (AActor* Actor : TilesetActors)
	{
		Tileset = Cast<ACesium3DTileset>(Actor);
		if (Tileset)
		{
			break;
		}
	}
	if (!Tileset)
	{
		return;
	}

	// 获取 Pawn 的经纬度高度
	const FVector LongitudeLatitudeHeight = GlobeAnchor->GetLongitudeLatitudeHeight();
	// 创建采样位置数组
	TArray<FVector> SamplePositions;
	SamplePositions.Add(LongitudeLatitudeHeight);

	// 标记采样正在进行
	bTerrainSamplePending = true;
	// 创建弱引用避免回调时对象已销毁
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	// 发起异步高度采样请求
	Tileset->SampleHeightMostDetailed(
		SamplePositions,
		FCesiumSampleHeightMostDetailedCallback::CreateLambda(
			[WeakThis](
				ACesium3DTileset*,                              // 瓦片集（未使用）
				const TArray<FCesiumSampleHeightResult>& Results, // 采样结果数组
				const TArray<FString>&)                          // 错误信息数组（未使用）
			{
				// 检查弱引用是否有效
				if (!WeakThis.IsValid())
				{
					return;
				}

				// 标记采样完成
				WeakThis->bTerrainSamplePending = false;
				// 如果采样成功
				if (Results.Num() > 0 && Results[0].SampleSuccess)
				{
					// 缓存地形高度（米）
					WeakThis->CachedTerrainHeightMeters = Results[0].LongitudeLatitudeHeight.Z;
					// 标记已有缓存高度
					WeakThis->bHasCachedTerrainHeight = true;
				}
			}));
}

// 将 Pawn 限制在地形以上
void ACesiumDISDemoManager::ClampPawnAboveTerrain(APawn* Pawn)
{
	// 如果 Pawn 无效或没有缓存的地形高度则返回
	if (!Pawn || !bHasCachedTerrainHeight)
	{
		return;
	}

	// 获取地球锚点组件
	UCesiumGlobeAnchorComponent* GlobeAnchor =
		Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>();
	if (!GlobeAnchor)
	{
		return;
	}

	// 获取当前经纬高
	FVector LongitudeLatitudeHeight = GlobeAnchor->GetLongitudeLatitudeHeight();
	// 计算最小允许高度 = 地形高度 + 最小离地间隙
	const double MinAllowedHeight =
		static_cast<double>(CachedTerrainHeightMeters + MinTerrainClearanceMeters);
	// 如果当前高度已大于等于最小允许高度，无需调整
	if (LongitudeLatitudeHeight.Z >= MinAllowedHeight)
	{
		return;
	}

	// 将高度设置为最小允许高度
	LongitudeLatitudeHeight.Z = MinAllowedHeight;
	// 移动 Pawn 到新位置
	GlobeAnchor->MoveToLongitudeLatitudeHeight(LongitudeLatitudeHeight);
}

// 每帧更新
void ACesiumDISDemoManager::Tick(float DeltaTime)
{
	// 调用父类 Tick
	Super::Tick(DeltaTime);
	// 刷新实体列表项数据
	RefreshEntityListItems();

	// 重新断言瓦片集碰撞关闭：流式加载的瓦片会调用 SetCollisionEnabled(QueryAndPhysics)
	TilesetPhysicsRetrySeconds += DeltaTime;
	if (!bTilesetPhysicsDisabled || TilesetPhysicsRetrySeconds >= 0.5f)
	{
		TilesetPhysicsRetrySeconds = 0.0f;
		DisableTilesetPhysicsMeshes();
	}

	// 应用手动自由飞行移动
	ApplyManualFreeFlightMovement(DeltaTime);

	// 处理聚焦模式的鼠标输入
	// 在自由飞行模式下，Cesium DynamicPawn 处理视角；我们在上面处理位移
	if (CameraRig)
	{
		// 获取当前视角模式
		const ECesiumDISEntityViewMode Mode = CameraRig->GetViewMode();
		// 仅在聚焦模式下处理鼠标输入
		if (Mode == ECesiumDISEntityViewMode::Focus)
		{
			APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
			// 获取选中的实体 Actor
			ACesiumDISEntityActor* EntityActor = bHasSelectedEntity ? EntityActors.FindRef(SelectedEntityID) : nullptr;
			if (PlayerController && EntityActor)
			{
				// 获取鼠标移动增量
				float MouseX = 0.0f;
				float MouseY = 0.0f;
				PlayerController->GetInputMouseDelta(MouseX, MouseY);
				// 左键按下时旋转环绕相机
				if (PlayerController->IsInputKeyDown(EKeys::LeftMouseButton))
				{
					EntityActor->AddCameraOrbitInput(MouseX, MouseY);
				}

				// 鼠标滚轮缩放
				const float WheelDelta = PlayerController->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
				if (!FMath::IsNearlyZero(WheelDelta))
				{
					EntityActor->AddCameraZoomInput(-WheelDelta);
				}
			}
		}
	}
}

// 开始监听 DIS 网络
bool ACesiumDISDemoManager::StartListening()
{
	// 如果网络子系统不可用，设置警告并返回失败
	if (!NetworkSubsystem)
	{
		SetWarning(TEXT("Cesium DIS 网络子系统不可用"));
		return false;
	}

	// 构建接收设置
	FCesiumDISReceiveSettings Settings;
	Settings.ReceiveAddress = ListenAddress;                                    // 监听地址
	Settings.ReceivePort = UDPPort;                                             // 监听端口
	Settings.ExerciseID = static_cast<uint8>(FMath::Clamp(ExerciseID, 0, 255)); // 演习 ID（限制 0~255）
	Settings.bAllowLoopback = true;                                             // 允许回环

	// 启动接收
	const bool bStarted = NetworkSubsystem->StartReceive(Settings);
	// 更新警告信息
	SetWarning(NetworkSubsystem->GetReceiveStatus().LastError);
	return bStarted;
}

// 停止监听 DIS 网络
void ACesiumDISDemoManager::StopListening()
{
	if (NetworkSubsystem)
	{
		NetworkSubsystem->StopReceive();
	}
}

// 清除所有实体 Actor
void ACesiumDISDemoManager::ClearEntities()
{
	// 遍历所有实体 Actor 并销毁
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}

	// 清空映射表
	EntityActors.Empty();
}

// 获取当前 DIS 仿真状态快照
FCesiumDISStatusSnapshot ACesiumDISDemoManager::GetStatusSnapshot() const
{
	// 创建状态快照
	FCesiumDISStatusSnapshot Snapshot;
	Snapshot.ListenAddress = ListenAddress;            // 监听地址
	Snapshot.ListenPort = UDPPort;                     // 监听端口
	Snapshot.TrackedEntityCount = EntityActors.Num();  // 跟踪的实体数量
	Snapshot.MovementMode = MovementMode;              // 运动模式
	Snapshot.LastWarning = LastWarning;                // 最近的警告
	// 如果网络子系统存在
	if (NetworkSubsystem)
	{
		// 获取接收状态
		const FCesiumDISReceiveSocketStatus& ReceiveStatus = NetworkSubsystem->GetReceiveStatus();
		Snapshot.bListening = ReceiveStatus.IsListening();  // 是否正在监听
		Snapshot.ListenAddress = ReceiveStatus.Address;      // 实际监听地址
		Snapshot.ListenPort = ReceiveStatus.Port;            // 实际监听端口
		// 如果有错误信息
		if (!ReceiveStatus.LastError.IsEmpty())
		{
			Snapshot.LastWarning = ReceiveStatus.LastError;
		}
	}

	// 如果之前收到过 PDU
	if (LastPduWorldTime >= 0.0f && GetWorld())
	{
		// 计算距上次收到 PDU 的秒数
		Snapshot.SecondsSinceLastPdu = GetWorld()->GetTimeSeconds() - LastPduWorldTime;
	}

	return Snapshot;
}

// 注册实体到管理器
void ACesiumDISDemoManager::RegisterEntity(FEntityID ID, ACesiumDISEntityActor* Actor)
{
	// 将实体 ID 和 Actor 添加到映射表
	EntityActors.Add(ID, Actor);

	// 将当前运动模式和相机灵敏度应用到新实体
	if (Actor)
	{
		// 设置环绕灵敏度
		Actor->OrbitRotationSensitivity = CurrentOrbitSensitivity;
		// 设置缩放灵敏度
		Actor->ZoomSensitivity = CurrentZoomSensitivity;
		// 设置可视化选项（标签、轨迹、图标等）
		Actor->SetVisualizationOptions(
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.bShowLabels : true,
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.bShowTrails : false,
			GetDefault<UCesiumDISSettings>() ? GetDefault<UCesiumDISSettings>()->Visualization.MaxTrailPointsPerEntity : 120,
			bShowIcons,
			IconDistanceThresholdMeters);
		// 如果飞机相机服务存在，注册实体
		if (AircraftCameraService)
		{
			AircraftCameraService->RegisterEntity(ID, Actor);
		}
	}
	// 将运动模式应用到所有实体
	ApplyMovementModeToEntities();
}

// 注销实体
void ACesiumDISDemoManager::UnregisterEntity(FEntityID ID)
{
	// 如果飞机相机服务存在，注销实体
	if (AircraftCameraService)
	{
		AircraftCameraService->UnregisterEntity(ID);
	}
	// 从映射表中移除
	EntityActors.Remove(ID);
	// 清除飞机相机选中实体（如果注销的是当前选中的实体）
	if (bHasSelectedEntity && ID == SelectedEntityID && AircraftCameraService)
	{
		AircraftCameraService->ClearSelectedEntity();
	}
	// 如果注销的是当前选中的实体
	if (bHasSelectedEntity && ID == SelectedEntityID)
	{
		// 取消选中状态
		bHasSelectedEntity = false;
		// 恢复自由视角
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
		}
		// 隐藏选中实体详情面板
		HideSelectedEntityPanel();
		// 清除列表选择
		if (EntityListViewWidget.IsValid())
		{
			EntityListViewWidget->ClearSelection();
		}
	}
}

// 通知收到 PDU
void ACesiumDISDemoManager::NotifyPduReceived()
{
	// 更新最后收到 PDU 的世界时间
	LastPduWorldTime = GetWorld() ? GetWorld()->GetTimeSeconds() : LastPduWorldTime;
}

// 将运动模式应用到所有实体
void ACesiumDISDemoManager::ApplyMovementModeToEntities()
{
	// 遍历所有实体
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (!Pair.Value)
		{
			continue;
		}

		// 同步 Actor 的运动模式，以便 HandleReceivedEntityState 知道
		// 是应用原始 PDU 数据还是交给 OnDeadReckoningUpdate 处理
		Pair.Value->MovementMode = MovementMode;

		// 获取 GRILL DIS 接收组件
		if (UDISReceiveComponent* Comp = Pair.Value->GetGrDISReceiveComponent())
		{
			// 是否启用航位推算（非原始 PDU 模式时启用）
			Comp->PerformDeadReckoning = (MovementMode != ECesiumDISMovementMode::RawPDU);
			// 是否启用航位推算平滑（仅在平滑模式下启用）
			Comp->PerformDeadReckoningSmoothing = (MovementMode == ECesiumDISMovementMode::DeadReckoningSmoothed);
		}
	}
}

// 设置警告信息
void ACesiumDISDemoManager::SetWarning(const FString& Warning)
{
	// 存储警告信息
	LastWarning = Warning;
	// 如果警告非空，输出日志
	if (!Warning.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("CesiumDISDemoManager: %s"), *Warning);
	}
}

// 显示主菜单
void ACesiumDISDemoManager::ShowMainMenu()
{
	// 如果主菜单已存在或没有 World 则返回
	if (MainMenuWidget.IsValid() || !GetWorld())
	{
		return;
	}

	// 获取游戏视口客户端
	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	// 创建弱引用
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	// 创建主菜单控件
	MainMenuWidget = SNew(SCesiumDISMainMenu)
		.InitialSettings(MakeMainMenuSettings())                               // 设置初始配置
		.bHasEnteredSimulation(bHasEnteredSimulation)                           // 设置是否已进入仿真
		.OnConfirm_Lambda([WeakThis](const FCesiumDISMainMenuSettings& Settings) // 绑定确认回调
		{
			if (WeakThis.IsValid())
			{
				WeakThis->HandleMainMenuConfirm(Settings);
			}
		});

	// 将主菜单添加到视口（ZOrder=250，在最上层）
	ViewportClient->AddViewportWidgetContent(MainMenuWidget.ToSharedRef(), 250);
	// 启用 UI 输入模式
	EnableUiInputMode();
}

// 隐藏主菜单
void ACesiumDISDemoManager::HideMainMenu()
{
	// 如果主菜单无效或没有 World
	if (!MainMenuWidget.IsValid() || !GetWorld())
	{
		// 重置主菜单指针
		MainMenuWidget.Reset();
		return;
	}

	// 从视口移除主菜单控件
	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		ViewportClient->RemoveViewportWidgetContent(MainMenuWidget.ToSharedRef());
	}
	// 重置主菜单指针
	MainMenuWidget.Reset();
}

// 从当前配置生成主菜单设置数据
FCesiumDISMainMenuSettings ACesiumDISDemoManager::MakeMainMenuSettings() const
{
	FCesiumDISMainMenuSettings Settings;
	Settings.ListenAddress = ListenAddress;                // 监听地址
	Settings.UDPPort = UDPPort;                            // UDP 端口
	Settings.ExerciseID = ExerciseID;                      // 演习 ID
	Settings.EntityTimeoutSeconds = EntityTimeoutSeconds;  // 实体超时时间
	Settings.OrbitSensitivity = CurrentOrbitSensitivity;   // 环绕灵敏度
	Settings.ZoomSensitivity = CurrentZoomSensitivity;     // 缩放灵敏度
	Settings.bShowIcons = bShowIcons;                      // 是否显示图标
	Settings.IconDistanceThresholdMeters = IconDistanceThresholdMeters; // 图标距离阈值
	Settings.MovementMode = MovementMode;                  // 运动模式
	// 从项目设置读取飞机相机配置
	if (const UCesiumDISSettings* Defaults = GetDefault<UCesiumDISSettings>())
	{
		Settings.AircraftCamera = Defaults->AircraftCamera;
	}
	return Settings;
}

// 处理主菜单确认事件
void ACesiumDISDemoManager::HandleMainMenuConfirm(const FCesiumDISMainMenuSettings& InSettings)
{
	// 复制设置并进行数据清理
	FCesiumDISMainMenuSettings Settings = InSettings;
	Settings.Sanitize();

	// 应用设置到管理器
	ListenAddress = Settings.ListenAddress;
	UDPPort = Settings.UDPPort;
	ExerciseID = Settings.ExerciseID;
	EntityTimeoutSeconds = Settings.EntityTimeoutSeconds;
	CurrentOrbitSensitivity = Settings.OrbitSensitivity;
	CurrentZoomSensitivity = Settings.ZoomSensitivity;
	bShowIcons = Settings.bShowIcons;
	IconDistanceThresholdMeters = Settings.IconDistanceThresholdMeters;
	MovementMode = Settings.MovementMode;

	// 将飞机相机设置保存到项目配置
	if (UCesiumDISSettings* Defaults = GetMutableDefault<UCesiumDISSettings>())
	{
		Defaults->AircraftCamera = Settings.AircraftCamera;
		Defaults->SaveConfig();
	}
	// 应用飞机相机全局默认值到所有实体
	if (AircraftCameraService)
	{
		AircraftCameraService->RebuildAllEntitiesFromGlobalSettings();
	}

	// 应用灵敏度值到所有实体和项目设置
	ApplySensitivityValues();
	// 应用可视化设置到所有实体
	ApplyVisualizationSettingsToEntities();
	// 应用运动模式到所有实体
	ApplyMovementModeToEntities();
	// 更新 DISGameManager 的演习 ID
	if (DISGameManager)
	{
		DISGameManager->ExerciseID = ExerciseID;
	}

	// 如果当前未在监听
	if (!GetStatusSnapshot().bListening)
	{
		// 尝试启动监听
		if (!StartListening())
		{
			// 监听失败，在主菜单上显示警告
			if (MainMenuWidget.IsValid())
			{
				FString DisplayWarning = TEXT("监听失败，请检查地址与端口");
				if (!LastWarning.IsEmpty())
				{
					if (LastWarning.Contains(TEXT("Failed to listen")))
					{
						DisplayWarning = FString::Printf(TEXT("监听失败：无法在 %s:%d 上启动"), *ListenAddress, UDPPort);
					}
					else if (LastWarning.Contains(TEXT("unavailable")) || LastWarning.Contains(TEXT("不可用")))
					{
						DisplayWarning = TEXT("监听失败：网络子系统不可用");
					}
					else
					{
						DisplayWarning = FString::Printf(TEXT("监听失败：%s"), *LastWarning);
					}
				}
				MainMenuWidget->SetWarningText(DisplayWarning);
			}
			return;
		}
	}

	// 标记已进入仿真模式
	bHasEnteredSimulation = true;
	// 隐藏主菜单
	HideMainMenu();
	// 创建战斗 HUD（状态面板 + 实体列表面板）
	EnsureCombatHudCreated();
	// 应用游戏和 UI 共存输入模式
	ApplyGameAndUIInputMode();
}

// 确保战斗 HUD 已创建
void ACesiumDISDemoManager::EnsureCombatHudCreated()
{
	CreateStatusPanel();   // 创建状态面板
	CreateEntitiesPanel(); // 创建实体列表面板
}

// 处理切换主菜单快捷键
void ACesiumDISDemoManager::HandleToggleMainMenu()
{
	// 如果主菜单已显示
	if (MainMenuWidget.IsValid())
	{
		// 如果尚未进入仿真，不允许关闭
		if (!bHasEnteredSimulation)
		{
			return;
		}
		// 隐藏主菜单
		HideMainMenu();
		return;
	}

	// 如果尚未进入仿真，不允许显示
	if (!bHasEnteredSimulation)
	{
		return;
	}

	// 显示主菜单
	ShowMainMenu();
}

// 处理"选择下一个实体"按钮点击
FReply ACesiumDISDemoManager::HandleSelectNextEntityClicked()
{
	// 获取所有实体 ID
	TArray<FEntityID> Keys;
	EntityActors.GenerateKeyArray(Keys);
	// 如果没有实体
	if (Keys.Num() == 0)
	{
		bHasSelectedEntity = false;
		return FReply::Handled();
	}

	// 按站点、应用、实体号排序
	Keys.Sort([](const FEntityID& Left, const FEntityID& Right)
	{
		if (Left.Site != Right.Site)
		{
			return Left.Site < Right.Site;
		}
		if (Left.Application != Right.Application)
		{
			return Left.Application < Right.Application;
		}
		return Left.Entity < Right.Entity;
	});

	// 查找当前选中实体的索引
	int32 CurrentIndex = INDEX_NONE;
	if (bHasSelectedEntity)
	{
		Keys.Find(SelectedEntityID, CurrentIndex);
	}
	// 取消选中上一个实体
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* PrevActor = EntityActors.FindRef(SelectedEntityID))
		{
			PrevActor->SetSelected(false);
		}
	}

	// 选择下一个实体（循环）
	SelectedEntityID = Keys[(CurrentIndex + 1) % Keys.Num()];
	bHasSelectedEntity = true;

	// 选中新实体
	if (ACesiumDISEntityActor* NewActor = EntityActors.FindRef(SelectedEntityID))
	{
		NewActor->SetSelected(true);
	}

	// 仅显示详情面板，不聚焦相机（聚焦需通过聚焦按钮）
	ShowSelectedEntityPanel();

	return FReply::Handled();
}

// 处理"自由视角"按钮点击
FReply ACesiumDISDemoManager::HandleFreeViewClicked()
{
	// 获取玩家控制器
	if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		// 恢复自由视角
		if (CameraRig)
		{
			CameraRig->RestoreFreeView(PlayerController);
		}
	}
	// 恢复游戏输入模式
	RestoreGameInputMode();
	return FReply::Handled();
}

// 处理"聚焦选中实体"按钮点击
FReply ACesiumDISDemoManager::HandleFocusSelectedEntityClicked()
{
	// 如果没有选中的实体，不自动选择；用户必须先双击
	if (!bHasSelectedEntity)
	{
		return FReply::Handled();
	}

	// 获取选中实体 Actor
	if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
	{
		bHasSelectedEntity = true;
		// 显示实体详情面板
		ShowSelectedEntityPanel();

		// 获取玩家控制器
		if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
		{
			// 设置相机为聚焦模式
			if (CameraRig)
			{
				CameraRig->SetViewMode(PC, EntityActor, ECesiumDISEntityViewMode::Focus);
			}
		}
		// 启用 UI 输入模式
		EnableUiInputMode();
	}
	return FReply::Handled();
}

// 处理"取消选中实体"按钮点击
FReply ACesiumDISDemoManager::HandleDeselectEntityClicked()
{
	// 取消选中当前实体
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			EntityActor->SetSelected(false);
		}
	}
	// 清除选中状态
	bHasSelectedEntity = false;
	// 恢复自由视角
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	// 恢复游戏输入模式
	RestoreGameInputMode();
	// 隐藏选中实体详情面板
	HideSelectedEntityPanel();

	// 清除列表视图内部选择，使重新选择同一项可以生效
	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->ClearSelection();
	}

	return FReply::Handled();
}

// 处理"停止接收"按钮点击
FReply ACesiumDISDemoManager::HandleStopListeningClicked()
{
	StopListening();
	return FReply::Handled();
}

// 处理"清除实体"按钮点击
FReply ACesiumDISDemoManager::HandleClearEntitiesClicked()
{
	// 取消所有实体的选中状态
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			Pair.Value->SetSelected(false);
		}
	}
	// 清除所有实体
	ClearEntities();
	// 清除选中状态
	bHasSelectedEntity = false;
	// 恢复自由视角
	if (CameraRig)
	{
		CameraRig->RestoreFreeView(GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
	}
	// 隐藏详情面板
	HideSelectedEntityPanel();
	// 清除列表选择
	if (EntityListViewWidget.IsValid())
	{
		EntityListViewWidget->ClearSelection();
	}
	return FReply::Handled();
}

// 应用相机灵敏度值到所有实体和项目设置
void ACesiumDISDemoManager::ApplySensitivityValues()
{
	// 遍历所有实体
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			// 设置环绕灵敏度
			Pair.Value->OrbitRotationSensitivity = CurrentOrbitSensitivity;
			// 设置缩放灵敏度
			Pair.Value->ZoomSensitivity = CurrentZoomSensitivity;
		}
	}

	// 保存到项目设置
	if (UCesiumDISSettings* Settings = GetMutableDefault<UCesiumDISSettings>())
	{
		Settings->Camera.OrbitRotationSensitivity = CurrentOrbitSensitivity;
		Settings->Camera.ZoomSensitivity = CurrentZoomSensitivity;
		Settings->SaveConfig();
	}
}

// 应用可视化设置到所有实体
void ACesiumDISDemoManager::ApplyVisualizationSettingsToEntities()
{
	// 读取项目设置中的默认值
	const UCesiumDISSettings* Defaults = GetDefault<UCesiumDISSettings>();
	const bool bLabels = Defaults ? Defaults->Visualization.bShowLabels : true;          // 是否显示标签
	const bool bTrails = Defaults ? Defaults->Visualization.bShowTrails : false;         // 是否显示轨迹
	const int32 MaxTrailPoints = Defaults ? Defaults->Visualization.MaxTrailPointsPerEntity : 120; // 最大轨迹点数

	// 遍历所有实体
	for (const TPair<FEntityID, TObjectPtr<ACesiumDISEntityActor>>& Pair : EntityActors)
	{
		if (Pair.Value)
		{
			// 设置可视化选项
			Pair.Value->SetVisualizationOptions(
				bLabels, bTrails, MaxTrailPoints, bShowIcons, IconDistanceThresholdMeters);
		}
	}

	// 保存图标设置到项目设置
	if (UCesiumDISSettings* Settings = GetMutableDefault<UCesiumDISSettings>())
	{
		Settings->Visualization.bShowIcons = bShowIcons;
		Settings->Visualization.IconDistanceThresholdMeters = IconDistanceThresholdMeters;
		Settings->SaveConfig();
	}
}

// 创建状态面板 UI
void ACesiumDISDemoManager::CreateStatusPanel()
{
	// 如果不显示状态面板、面板已存在或没有 World 则返回
	if (!bShowStatusPanel || StatusPanelWidget.IsValid() || !GetWorld())
	{
		return;
	}

	// 获取视口客户端
	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	// 创建弱引用
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	TWeakObjectPtr<UCesiumDISCameraRigComponent> WeakCameraRig(CameraRig);
	// 状态文本生成 Lambda
	auto MakeStatusText = [WeakThis, WeakCameraRig]() -> FText
	{
		// 检查弱引用有效性
		if (!WeakThis.IsValid())
		{
			return FText::FromString(TEXT("Cesium DIS: manager unavailable"));
		}

		// 获取状态快照
		const FCesiumDISStatusSnapshot Status = WeakThis->GetStatusSnapshot();

		// 获取当前视角模式文本
		FString ViewModeText = TEXT("自由");
		if (Status.TrackedEntityCount > 0 && WeakCameraRig.IsValid() && WeakCameraRig->GetTrackedEntity())
		{
			const ECesiumDISEntityViewMode CurrentMode = WeakCameraRig->GetViewMode();
			switch (CurrentMode)
			{
			case ECesiumDISEntityViewMode::Focus:
				ViewModeText = TEXT("聚焦");  // 聚焦模式
				break;
			default:
				ViewModeText = TEXT("自由");  // 自由模式
				break;
			}
		}

		// 返回格式化的状态文本
		return FText::FromString(FString::Printf(
			TEXT("CESIUM DIS | %s | %d 单位 | %s | 快捷键: N=自由视角 M=下一个 F=聚焦 O=设置"),
			Status.bListening ? TEXT("监听中") : TEXT("已停止"),  // 监听状态
			Status.TrackedEntityCount,                            // 实体数量
			*ViewModeText                                         // 视角模式
		));
	};

	// 构建状态面板控件（覆盖层 + 边框 + 输入阻挡器 + 文本块）
	StatusPanelWidget =
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)    // 左对齐
		.VAlign(VAlign_Top)     // 顶部对齐
		.Padding(FMargin(1.0f, 1.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))  // 白色画刷作为边框
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)     // 面板边框颜色
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)                        // 输入阻挡器
					.BackgroundColor(CesiumDISStyle::PanelDark)          // 深色背景
					[
						SNew(SBox)
						.Padding(16.0f, 6.0f, 20.0f, 6.0f)              // 内边距
						[
							SNew(STextBlock)                            // 状态文本块
							.Text_Lambda(MakeStatusText)                // 动态文本
							.ColorAndOpacity(CesiumDISStyle::StatusText) // 状态文本颜色
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12)) // 等宽字体
						]
					]
				]
			];

	// 添加到视口（ZOrder=100）
	ViewportClient->AddViewportWidgetContent(StatusPanelWidget.ToSharedRef(), 100);
	// 启用 UI 输入模式
	EnableUiInputMode();
}

// 销毁状态面板
void ACesiumDISDemoManager::DestroyStatusPanel()
{
	// 如果面板无效或没有 World
	if (!StatusPanelWidget.IsValid() || !GetWorld())
	{
		StatusPanelWidget.Reset();
		return;
	}

	// 从视口移除面板
	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		ViewportClient->RemoveViewportWidgetContent(StatusPanelWidget.ToSharedRef());
	}
	// 重置指针
	StatusPanelWidget.Reset();
}

// 创建实体列表面板 UI
void ACesiumDISDemoManager::CreateEntitiesPanel()
{
	// 如果面板已存在或没有 World 则返回
	if (EntitiesPanelWidget.IsValid() || !GetWorld())
	{
		return;
	}

	// 获取视口客户端
	UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport();
	if (!ViewportClient)
	{
		return;
	}

	// 构建实体列表面板控件（右下角，包含标题、列表视图、按钮组）
	EntitiesPanelWidget =
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)    // 右对齐
		.VAlign(VAlign_Bottom)   // 底部对齐
		.Padding(18.0f)
		[
			SNew(SBox)
			.WidthOverride(470.0f)  // 固定宽度 470 像素
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					.Padding(12.0f)
					[
						SNew(SVerticalBox)
						// 标题行
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("DIS 实体列表")))  // 标题文本
							.ColorAndOpacity(CesiumDISStyle::TacticalGreen)  // 战术绿色
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)) // 粗体，大小15
						]
						// 列表视图行
						+ SVerticalBox::Slot().FillHeight(1.0f).MaxHeight(300.0f)  // 最大高度300
						[
							// 创建实体列表视图
							SAssignNew(EntityListViewWidget, SListView<TSharedPtr<FEntityListItemData>>)
							.ListItemsSource(&EntityListItems)  // 数据源
							// 行生成回调
							.OnGenerateRow(SListView<TSharedPtr<FEntityListItemData>>::FOnGenerateRow::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> Item, const TSharedRef<STableViewBase>& OwnerTable) -> TSharedRef<ITableRow>
								{
									return HandleGenerateEntityListRow(Item, OwnerTable);
								}))
							// 选中变化回调
							.OnSelectionChanged(SListView<TSharedPtr<FEntityListItemData>>::FOnSelectionChanged::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo)
								{
									HandleEntityListSelectionChanged(NewSelection, SelectInfo);
								}))
							// 双击回调
							.OnMouseButtonDoubleClick(SListView<TSharedPtr<FEntityListItemData>>::FOnMouseButtonDoubleClick::CreateLambda(
								[this](TSharedPtr<FEntityListItemData> Item)
								{
									HandleEntityListDoubleClicked(Item);
								}))
							.SelectionMode(ESelectionMode::Single)  // 单选模式
							.IsEnabled(true)                         // 启用
						]
						// 按钮组行
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 0.0f)
						[
							// 均匀网格面板（2列3行）
							SNew(SUniformGridPanel).SlotPadding(4.0f)
							// 第0行第0列：选择下一个 (M)
							+ SUniformGridPanel::Slot(0, 0)
							[
								MakeTacticalButton(TEXT("选择下一个 (M)"), CesiumDISStyle::TacticalGreen,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleSelectNextEntityClicked))
							]
							// 第0行第1列：聚焦单位 (F)
							+ SUniformGridPanel::Slot(1, 0)
							[
								MakeTacticalButton(TEXT("聚焦单位 (F)"), CesiumDISStyle::Amber,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleFocusSelectedEntityClicked))
							]
							// 第1行第0列：自由视角 (N)
							+ SUniformGridPanel::Slot(0, 1)
							[
								MakeTacticalButton(TEXT("自由视角 (N)"), CesiumDISStyle::DimText,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleFreeViewClicked))
							]
							// 第1行第1列：取消选中
							+ SUniformGridPanel::Slot(1, 1)
							[
								MakeTacticalButton(TEXT("取消选中"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleDeselectEntityClicked))
							]
							// 第2行第0列：停止接收
							+ SUniformGridPanel::Slot(0, 2)
							[
								MakeTacticalButton(TEXT("停止接收"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleStopListeningClicked))
							]
							// 第2行第1列：清除实体
							+ SUniformGridPanel::Slot(1, 2)
							[
								MakeTacticalButton(TEXT("清除实体"), CesiumDISStyle::WarningRed,
									FOnClicked::CreateUObject(this, &ACesiumDISDemoManager::HandleClearEntitiesClicked))
							]
						]
					]
				]
			]
		];

	// 添加到视口（ZOrder=90）
	ViewportClient->AddViewportWidgetContent(EntitiesPanelWidget.ToSharedRef(), 90);
	// 启用 UI 输入模式
	EnableUiInputMode();
}

// 应用游戏和 UI 共存输入模式
void ACesiumDISDemoManager::ApplyGameAndUIInputMode()
{
	// 获取玩家控制器
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	// 创建游戏+UI 输入模式
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);               // 捕获鼠标时不隐藏光标
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); // 不锁定鼠标到视口
	PlayerController->SetInputMode(InputMode);                  // 设置输入模式
	PlayerController->bShowMouseCursor = true;                  // 显示鼠标光标
	PlayerController->bEnableClickEvents = true;                // 启用点击事件
	PlayerController->bEnableMouseOverEvents = true;            // 启用悬停事件
}

// 启用 UI 输入模式（实际调用 ApplyGameAndUIInputMode）
void ACesiumDISDemoManager::EnableUiInputMode()
{
	ApplyGameAndUIInputMode();
}

// 恢复游戏输入模式
void ACesiumDISDemoManager::RestoreGameInputMode()
{
	// 检查是否有任何 HUD 面板可见
	const bool bAnyHudPanelVisible =
		MainMenuWidget.IsValid()
		|| StatusPanelWidget.IsValid()
		|| EntitiesPanelWidget.IsValid()
		|| SelectedEntityPanelWidget.IsValid();
	// 如果有面板可见，保持游戏+UI 模式
	if (bAnyHudPanelVisible)
	{
		ApplyGameAndUIInputMode();
		return;
	}

	// 获取玩家控制器
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	// 切换到仅游戏输入模式
	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->bShowMouseCursor = false;  // 隐藏鼠标光标
}

// 销毁实体列表面板和选中实体面板
void ACesiumDISDemoManager::DestroyEntitiesPanel()
{
	if (!GetWorld())
	{
		EntitiesPanelWidget.Reset();
		SelectedEntityPanelWidget.Reset();
		return;
	}

	// 从视口移除面板
	if (UGameViewportClient* ViewportClient = GetWorld()->GetGameViewport())
	{
		if (EntitiesPanelWidget.IsValid())
		{
			ViewportClient->RemoveViewportWidgetContent(EntitiesPanelWidget.ToSharedRef());
		}
		if (SelectedEntityPanelWidget.IsValid())
		{
			ViewportClient->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
	}

	// 重置指针
	EntitiesPanelWidget.Reset();
	SelectedEntityPanelWidget.Reset();
}

// 获取选中实体的 HUD 显示数据
FCesiumDISEntityHudData ACesiumDISDemoManager::GetSelectedEntityHudData() const
{
	// 如果有选中的实体
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			// 获取当前时间
			const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
			// 获取 HUD 数据
			FCesiumDISEntityHudData Data = EntityActor->GetHudData(Now);
			// 获取最近的实体状态 PDU
			const FEntityStatePDU& Pdu = EntityActor->GetMostRecentEntityStatePdu();
			// 解析映射类名（如果使用回退视觉则为"未映射"）
			Data.MappedClassName = EntityActor->IsUsingFallbackVisual() ? TEXT("未映射") : ResolveMappedClassName(Pdu.EntityType);
			return Data;
		}
	}

	// 未选中任何实体时返回空数据（不自动选择第一个实体）
	return FCesiumDISEntityHudData();
}

// 解析 DIS 实体类型映射到的 UE 类名
FString ACesiumDISDemoManager::ResolveMappedClassName(const FEntityType& EntityType) const
{
	// 同步加载 DIS 类别枚举映射资源
	UDISClassEnumMappings* MappingAsset = DISClassEnumMappings.LoadSynchronous();
	if (!MappingAsset)
	{
		return TEXT("未映射");
	}

	// 第一轮：尝试精确匹配（无通配符）
	for (const FDISClassEnumStruct& Mapping : MappingAsset->DISClassEnumArray)
	{
		for (const FEntityType& Candidate : Mapping.AssociatedDISEnumerations)
		{
			// 如果候选类型没有通配符且与实体类型完全匹配
			if (!Candidate.HasWildcards() && Candidate == EntityType)
			{
				// 返回友好名称（如果有）或资源名
				return !Mapping.FriendlyName.IsEmpty() ? Mapping.FriendlyName : Mapping.DISEntity.GetAssetName();
			}
		}
	}

	// 第二轮：尝试通配符匹配
	for (const FDISClassEnumStruct& Mapping : MappingAsset->DISClassEnumArray)
	{
		for (const FEntityType& Candidate : Mapping.AssociatedDISEnumerations)
		{
			FEntityType FilledCandidate = Candidate;
			// 如果候选类型有通配符，填充后与实体类型比较
			if (Candidate.HasWildcards() && FilledCandidate.FillWildcards(EntityType) == EntityType)
			{
				return !Mapping.FriendlyName.IsEmpty() ? Mapping.FriendlyName : Mapping.DISEntity.GetAssetName();
			}
		}
	}

	// 未找到匹配
	return TEXT("未映射");
}

// 生成实体列表行控件
TSharedRef<ITableRow> ACesiumDISDemoManager::HandleGenerateEntityListRow(
	TSharedPtr<FEntityListItemData> Item,                      // 列表项数据
	const TSharedRef<STableViewBase>& OwnerTable)              // 所属表格视图
{
	// 创建表格行
	return SNew(STableRow<TSharedPtr<FEntityListItemData>>, OwnerTable)
		.Style(FAppStyle::Get(), "TableView.Row")  // 行样式
		[
			SNew(SBorder)
			// 边框图像：选中时显示白色画刷，未选中时无画刷
			.BorderImage_Lambda([Item]()
			{
				return Item->bIsSelected
					? FCoreStyle::Get().GetBrush("WhiteBrush")
					: FCoreStyle::Get().GetBrush("NoBrush");
			})
			// 边框背景色：选中时琥珀色半透明，未选中时透明
			.BorderBackgroundColor_Lambda([Item]()
			{
				return Item->bIsSelected
					? FLinearColor(0.85f, 0.65f, 0.20f, 0.15f)
					: FLinearColor::Transparent;
			})
			.Padding(FMargin(0.0f, 1.0f))
			[
				SNew(SHorizontalBox)
				// 左侧势力颜色条
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(4.0f)  // 4像素宽的颜色条
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(CesiumDISStyle::GetForceColor(Item->ForceIDRaw)) // 势力颜色
					]
				]
				// 右侧内容区
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				.Padding(FMargin(6.0f, 2.0f, 4.0f, 2.0f))
				[
					SNew(SVerticalBox)
					// 第一行：标记、DIS ID、速度、运动模式、更新时间
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Item]()
						{
							// 格式化文本：> 标记(16字符) DIS ID(12字符) 速度 运动模式 更新时间
							return FText::FromString(FString::Printf(
								TEXT("%s %-16s %-12s %7.1f m/s  %-8s  %5.1fs"),
								Item->bIsSelected ? TEXT(">") : TEXT(" "),  // 选中标记
								*Item->Marking.Left(16),                     // 实体标记（截断16字符）
								*Item->DisIdText,                            // DIS ID 文本
								Item->SpeedMps,                              // 速度（米/秒）
								*Item->MovementModeText,                     // 运动模式文本
								Item->SecondsSinceUpdate));                  // 距上次更新秒数
						})
						// 颜色：选中时琥珀色，未选中时按势力颜色
						.ColorAndOpacity_Lambda([Item]()
						{
							return Item->bIsSelected
								? FSlateColor(CesiumDISStyle::Amber)
								: FSlateColor(CesiumDISStyle::GetForceTextColor(Item->ForceIDRaw));
						})
						.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))  // 等宽字体
					]
					// 第二行：映射资源名、实体类型
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([Item]()
						{
							// 格式化：映射类名 | 实体类型文本
							return FText::FromString(FString::Printf(
								TEXT("  %s  |  %s"),
								*Item->MappedClassName,    // 映射的 UE 类名
								*Item->EntityTypeText));   // 实体类型文本
						})
						.ColorAndOpacity(CesiumDISStyle::DimText)  // 暗色文字
						.Font(FCoreStyle::GetDefaultFontStyle("Mono", 10))  // 等宽字体，大小10
					]
				]
			]
		];
}

// 实体列表选中项变化回调（单击）
void ACesiumDISDemoManager::HandleEntityListSelectionChanged(TSharedPtr<FEntityListItemData> NewSelection, ESelectInfo::Type SelectInfo)
{
	// 单击只更新视觉高亮；实际选择在双击时发生
	if (!NewSelection.IsValid())
	{
		return;
	}

	// 如果是程序直接设置的选中（非用户操作），忽略
	if (SelectInfo == ESelectInfo::Direct)
	{
		return;
	}

	// 仅更新视觉高亮，不设置 bHasSelectedEntity
	for (auto& Item : EntityListItems)
	{
		Item->bIsSelected = Item.IsValid() && Item->EntityID == NewSelection->EntityID;
	}
}

// 实体列表双击回调
void ACesiumDISDemoManager::HandleEntityListDoubleClicked(TSharedPtr<FEntityListItemData> Item)
{
	if (!Item.IsValid())
	{
		return;
	}

	// 取消选中上一个实体
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* PrevActor = EntityActors.FindRef(SelectedEntityID))
		{
			PrevActor->SetSelected(false);
		}
	}

	// 设置新的选中实体
	SelectedEntityID = Item->EntityID;
	bHasSelectedEntity = true;

	// 选中新实体
	if (ACesiumDISEntityActor* NewActor = EntityActors.FindRef(SelectedEntityID))
	{
		NewActor->SetSelected(true);
	}

	// 更新所有列表项的高亮状态
	for (auto& ListItem : EntityListItems)
	{
		ListItem->bIsSelected = ListItem->EntityID == Item->EntityID;
	}

	// 仅显示详情面板，不聚焦相机（聚焦需通过聚焦按钮）
	ShowSelectedEntityPanel();
	// 启用 UI 输入模式
	EnableUiInputMode();
}

// 刷新实体列表项数据
void ACesiumDISDemoManager::RefreshEntityListItems()
{
	// 构建当前实体键集合
	TSet<FString> CurrentKeySet;
	for (const auto& Pair : EntityActors)
	{
		// 键格式："站点:应用:实体号"
		CurrentKeySet.Add(FString::Printf(TEXT("%d:%d:%d"),
			Pair.Key.Site, Pair.Key.Application, Pair.Key.Entity));
	}

	// 检测实体列表是否发生变化
	bool bListChanged = (CurrentKeySet.Num() != LastEntityKeySet.Num()) || (EntityListItems.Num() != EntityActors.Num());
	if (!bListChanged)
	{
		for (const FString& Key : CurrentKeySet)
		{
			if (!LastEntityKeySet.Contains(Key))
			{
				bListChanged = true;
				break;
			}
		}
	}

	// 如果列表未变化，仅更新现有项的数据
	if (!bListChanged)
	{
		const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		// 遍历所有实体
		for (const auto& Pair : EntityActors)
		{
			// 查找对应的列表项
			for (auto& Item : EntityListItems)
			{
				if (Item->EntityID == Pair.Key)
				{
					// 获取最新的 HUD 数据
					FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
					const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
					Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);
					// 更新列表项数据
					Item->Marking = Data.Marking;                                    // 标记
					Item->DisIdText = Data.DisIdText;                                // DIS ID 文本
					Item->SpeedMps = Data.SpeedMetersPerSecond;                      // 速度
					Item->MovementModeText = Data.MovementModeText;                  // 运动模式文本
					Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;              // 距上次更新秒数
					Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName; // 映射类名
					Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);              // 势力 ID
					Item->ForceText = Data.ForceText;                                // 势力文本
					Item->EntityTypeText = Data.EntityTypeText;                      // 实体类型文本
					Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID; // 是否选中
					break;
				}
			}
		}
		return;
	}

	// 列表发生变化，重建所有列表项
	LastEntityKeySet = CurrentKeySet;
	EntityListItems.Empty();

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	// 遍历所有实体创建新的列表项
	for (const auto& Pair : EntityActors)
	{
		if (!IsValid(Pair.Value)) continue;

		// 获取 HUD 数据
		FCesiumDISEntityHudData Data = Pair.Value->GetHudData(Now);
		const FEntityStatePDU& Pdu = Pair.Value->GetMostRecentEntityStatePdu();
		Data.MappedClassName = ResolveMappedClassName(Pdu.EntityType);

		// 创建新的列表项
		auto Item = MakeShared<FEntityListItemData>();
		Item->EntityID = Pair.Key;                                                  // 实体 ID
		Item->Marking = Data.Marking;                                               // 标记
		Item->DisIdText = Data.DisIdText;                                           // DIS ID 文本
		Item->SpeedMps = Data.SpeedMetersPerSecond;                                 // 速度
		Item->MovementModeText = Data.MovementModeText;                             // 运动模式文本
		Item->SecondsSinceUpdate = Data.SecondsSinceUpdate;                         // 距上次更新秒数
		Item->MappedClassName = Pair.Value->IsUsingFallbackVisual() ? TEXT("未映射") : Data.MappedClassName; // 映射类名
		Item->ForceIDRaw = static_cast<uint8>(Pdu.ForceID);                         // 势力 ID
		Item->ForceText = Data.ForceText;                                           // 势力文本
		Item->EntityTypeText = Data.EntityTypeText;                                 // 实体类型文本
		Item->bIsSelected = bHasSelectedEntity && Pair.Key == SelectedEntityID;    // 是否选中
		EntityListItems.Add(Item);
	}

	// 如果列表视图有效
	if (EntityListViewWidget.IsValid())
	{
		// 请求列表刷新
		EntityListViewWidget->RequestListRefresh();

		// 同步列表视图选择与内部选中实体
		if (bHasSelectedEntity)
		{
			for (const auto& Item : EntityListItems)
			{
				if (Item->EntityID == SelectedEntityID)
				{
					EntityListViewWidget->SetSelection(Item, ESelectInfo::Direct);
					break;
				}
			}
		}
	}
}

// 显示选中实体详情面板
void ACesiumDISDemoManager::ShowSelectedEntityPanel()
{
	if (!GetWorld())
	{
		return;
	}

	// 每次选择变化时重建面板，确保实体 ID 绑定和预览需求正确
	if (SelectedEntityPanelWidget.IsValid())
	{
		HideSelectedEntityPanel();
	}

	// 创建弱引用
	TWeakObjectPtr<ACesiumDISDemoManager> WeakThis(this);
	TWeakObjectPtr<UCesiumDISAircraftCameraService> WeakCameraService(AircraftCameraService);

	// 判断是否为飞机实体（需要显示相机区段）
	bool bShowAircraftCamera = false;
	FEntityID PanelEntityId = SelectedEntityID;
	if (bHasSelectedEntity)
	{
		if (ACesiumDISEntityActor* EntityActor = EntityActors.FindRef(SelectedEntityID))
		{
			bShowAircraftCamera = UCesiumDISAircraftCameraService::IsAircraftPdu(
				EntityActor->GetMostRecentEntityStatePdu());
		}
	}

	// 通知服务当前选中实体
	if (AircraftCameraService)
	{
		if (bHasSelectedEntity)
		{
			AircraftCameraService->SetSelectedEntity(PanelEntityId);
		}
		else
		{
			AircraftCameraService->ClearSelectedEntity();
		}
	}

	// 构建详情面板的垂直盒子容器
	TSharedRef<SVerticalBox> DetailsBox = SNew(SVerticalBox)
		// 标题行：势力颜色条 + "选中单位详情"标题
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(4.0f)  // 4像素宽的势力颜色条
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					// 动态获取势力颜色
					.BorderBackgroundColor_Lambda([WeakThis]()
					{
						if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
						return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
					})
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(8.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("选中单位详情")))  // 标题文本
				.ColorAndOpacity(CesiumDISStyle::TacticalGreen)  // 战术绿色
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)) // 粗体
			]
		]
		// 势力文本 + 标记文本行
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock)
				// 动态获取势力文本
				.Text_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return FText::FromString(TEXT(""));
					return FText::FromString(WeakThis->GetSelectedEntityHudData().ForceText);
				})
				// 动态获取势力颜色
				.ColorAndOpacity_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
					return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
				})
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(12.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(STextBlock)
				// 动态获取标记文本
				.Text_Lambda([WeakThis]()
				{
					if (!WeakThis.IsValid()) return FText::FromString(TEXT(""));
					return FText::FromString(WeakThis->GetSelectedEntityHudData().Marking);
				})
				.ColorAndOpacity(FLinearColor::White)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 13))
			]
		];

	// 如果是飞机实体，添加相机区段
	if (bShowAircraftCamera)
	{
		DetailsBox->AddSlot()
		.AutoHeight()
		.Padding(0.0f, 0.0f, 0.0f, 8.0f)
		[
			BuildAircraftCameraSection(PanelEntityId, WeakCameraService)
		];
	}

	// 分隔线
	DetailsBox->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.1f, 0.16f, 0.12f, 0.8f))  // 深绿色分隔线
		.Padding(0.0f)
		[
			SNew(SBox).HeightOverride(1.0f)  // 1像素高
		]
	];

	// 相机模式详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow(TEXT("相机模式"),
			FText::FromString(CameraRig ? CesiumDISEntityViewModeToText(CameraRig->GetViewMode()) : TEXT("自由视角")))
	];

	// DIS ID 详情行（使用 Lambda 动态获取值）
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("DIS ID")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				return FText::FromString(WeakThis->GetSelectedEntityHudData().DisIdText);
			})
			.ColorAndOpacity(CesiumDISStyle::TacticalGreen)
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];

	// 阵营详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("阵营")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			// 动态获取阵营文本
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				const uint8 FID = WeakThis->GetSelectedEntityHudData().ForceIDRaw;
				return FText::FromString(FString::Printf(TEXT("%s (ForceID=%d)"), *CesiumDISStyle::GetForceText(FID), FID));
			})
			// 动态获取阵营颜色
			.ColorAndOpacity_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return CesiumDISStyle::ForceUnknown;
				return CesiumDISStyle::GetForceColor(WeakThis->GetSelectedEntityHudData().ForceIDRaw);
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];

	// 实体类型详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("实体类型"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EntityTypeText); })
	];
	// 映射资源详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("映射资源"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().MappedClassName); })
	];
	// 速度详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("速度"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(FString::Printf(TEXT("%.1f m/s"), M->GetSelectedEntityHudData().SpeedMetersPerSecond)); })
	];
	// 航向/俯仰/横滚详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("航向/俯仰/横滚"),
			[](ACesiumDISDemoManager* M) {
				const auto D = M->GetSelectedEntityHudData();
				return FText::FromString(FString::Printf(TEXT("%.1f / %.1f / %.1f deg"), D.HeadingDegrees, D.PitchDegrees, D.RollDegrees));
			})
	];
	// 经纬高详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("经纬高"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().LlaSummaryText); })
	];
	// ECEF 坐标详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		MakeDetailRow_Lambda(WeakThis, TEXT("ECEF"),
			[](ACesiumDISDemoManager* M) { return FText::FromString(M->GetSelectedEntityHudData().EcefSummaryText); })
	];
	// 最后 PDU 时间详情行
	DetailsBox->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0, 2, 12, 2)
		[
			SNew(SBox).WidthOverride(110.0f)
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("最后PDU")))
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.0f)
		[
			SNew(STextBlock)
			// 动态获取距上次 PDU 的时间
			.Text_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return FText::GetEmpty();
				return FText::FromString(FString::Printf(TEXT("%.2fs 前"), WeakThis->GetSelectedEntityHudData().SecondsSinceUpdate));
			})
			// 超过5秒显示红色警告，否则显示绿色
			.ColorAndOpacity_Lambda([WeakThis]()
			{
				if (!WeakThis.IsValid()) return CesiumDISStyle::TacticalGreen;
				return WeakThis->GetSelectedEntityHudData().SecondsSinceUpdate > 5.0f
					? CesiumDISStyle::WarningRed
					: CesiumDISStyle::TacticalGreen;
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
		]
	];

	// 构建选中实体面板的完整控件（左下角）
	SelectedEntityPanelWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)    // 左对齐
		.VAlign(VAlign_Bottom)  // 底部对齐
		.Padding(18.0f)
		[
			SNew(SBox)
			.WidthOverride(560.0f)  // 固定宽度 560
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(CesiumDISStyle::PanelBorder)
				.Padding(1.0f)
				[
					SNew(SCesiumDISInputBlocker)
					.BackgroundColor(CesiumDISStyle::PanelDark)
					.Padding(12.0f)
					[
						DetailsBox  // 详情内容
					]
				]
			]
		];

	// 添加到视口（ZOrder=90）
	if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
	{
		VC->AddViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef(), 90);
	}
	// 启用 UI 输入模式
	EnableUiInputMode();
}

// 构建飞机相机 UI 区段（复选框 + Tab 按钮 + 预览画面）
TSharedRef<SWidget> ACesiumDISDemoManager::BuildAircraftCameraSection(
	const FEntityID& PanelEntityId,
	TWeakObjectPtr<UCesiumDISAircraftCameraService> WeakCameraService)
{
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	const TArray<FCesiumDISAircraftCameraSlotDefinition>& SlotDefs =
		Settings ? Settings->AircraftCamera.CameraSlots : TArray<FCesiumDISAircraftCameraSlotDefinition>();

	TSharedPtr<FSlateBrush> PreviewBrush = MakeShared<FSlateBrush>();
	PreviewBrush->DrawAs = ESlateBrushDrawType::Image;

	// Tab 按钮行
	TSharedRef<SHorizontalBox> TabBar = SNew(SHorizontalBox);
	for (int32 i = 0; i < SlotDefs.Num(); ++i)
	{
		const FString TabLabel = MakeAircraftCameraTabLabel(SlotDefs[i], i);
		const int32 TabIndex = i;
		TabBar->AddSlot()
		.AutoWidth()
		.Padding(0.0f, 0.0f, 4.0f, 0.0f)
		[
			SNew(SButton)
			.ButtonColorAndOpacity_Lambda([WeakCameraService, PanelEntityId, TabIndex]()
			{
				if (!WeakCameraService.IsValid()) return FLinearColor(0.08f, 0.1f, 0.07f, 0.9f);
				ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
				const bool bActive = E && E->GetActiveCameraTabIndex() == TabIndex;
				return bActive
					? FLinearColor(0.15f, 0.25f, 0.12f, 1.0f)
					: FLinearColor(0.08f, 0.1f, 0.07f, 0.9f);
			})
			.OnClicked_Lambda([WeakCameraService, PanelEntityId, TabIndex]()
			{
				if (WeakCameraService.IsValid())
				{
					WeakCameraService->SetActiveTabIndex(PanelEntityId, TabIndex);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(TabLabel))
				.ColorAndOpacity_Lambda([WeakCameraService, PanelEntityId, TabIndex]()
				{
					if (!WeakCameraService.IsValid()) return FSlateColor(CesiumDISStyle::DimText);
					ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
					const bool bActive = E && E->GetActiveCameraTabIndex() == TabIndex;
					return bActive
						? FSlateColor(CesiumDISStyle::TacticalGreen)
						: FSlateColor(CesiumDISStyle::DimText);
				})
				.Font_Lambda([WeakCameraService, PanelEntityId, TabIndex]()
				{
					if (!WeakCameraService.IsValid()) return FCoreStyle::GetDefaultFontStyle("Mono", 11);
					ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
					const bool bActive = E && E->GetActiveCameraTabIndex() == TabIndex;
					return bActive
						? FCoreStyle::GetDefaultFontStyle("Bold", 11)
						: FCoreStyle::GetDefaultFontStyle("Mono", 11);
				})
			]
		];
	}

	return SNew(SVerticalBox)
		// 相机视角复选框
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([WeakCameraService, PanelEntityId]()
			{
				if (!WeakCameraService.IsValid()) return ECheckBoxState::Unchecked;
				ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
				return (E && E->IsCameraViewEnabled())
					? ECheckBoxState::Checked
					: ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakCameraService, PanelEntityId](ECheckBoxState State)
			{
				if (WeakCameraService.IsValid())
				{
					WeakCameraService->SetCameraViewEnabled(PanelEntityId, State == ECheckBoxState::Checked);
				}
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("相机视角")))
				.ColorAndOpacity(FLinearColor::White)
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 12))
			]
		]
		// 相机窗口容器（仅在飞机且已启用时可见）
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SVerticalBox)
			.Visibility_Lambda([WeakCameraService, PanelEntityId]()
			{
				if (!WeakCameraService.IsValid()) return EVisibility::Collapsed;
				ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
				return ShouldShowAircraftCameraWindow(true, E && E->IsCameraViewEnabled())
					? EVisibility::Visible
					: EVisibility::Collapsed;
			})
			// Tab 按钮行
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
			[
				TabBar
			]
			// 预览画面区域
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride(320.0f)
				.HeightOverride(180.0f)
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(FLinearColor(0.05f, 0.08f, 0.06f, 1.0f))
					.Padding(2.0f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()
						[
							SNew(SImage)
							.Visibility_Lambda([WeakCameraService, PanelEntityId]()
							{
								if (!WeakCameraService.IsValid()) return EVisibility::Collapsed;
								ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
								if (!E) return EVisibility::Collapsed;
								const int32 Tab = E->GetActiveCameraTabIndex();
								return WeakCameraService->GetRenderTarget(PanelEntityId, Tab) != nullptr
									? EVisibility::Visible
									: EVisibility::Collapsed;
							})
							.Image_Lambda([WeakCameraService, PanelEntityId, PreviewBrush]() -> const FSlateBrush*
							{
								if (!WeakCameraService.IsValid() || !PreviewBrush.IsValid())
								{
									return nullptr;
								}
								ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
								if (!E) return nullptr;
								const int32 Tab = E->GetActiveCameraTabIndex();
								UTextureRenderTarget2D* RT = WeakCameraService->GetRenderTarget(PanelEntityId, Tab);
								if (!RT) return nullptr;
								PreviewBrush->SetResourceObject(RT);
								PreviewBrush->ImageSize = FVector2D(
									static_cast<float>(RT->SizeX),
									static_cast<float>(RT->SizeY));
								return PreviewBrush.Get();
							})
						]
						+ SOverlay::Slot()
						.HAlign(HAlign_Center)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Visibility_Lambda([WeakCameraService, PanelEntityId]()
							{
								if (!WeakCameraService.IsValid()) return EVisibility::Visible;
								ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
								if (!E) return EVisibility::Visible;
								const int32 Tab = E->GetActiveCameraTabIndex();
								return WeakCameraService->GetRenderTarget(PanelEntityId, Tab) != nullptr
									? EVisibility::Collapsed
									: EVisibility::Visible;
							})
							.Text_Lambda([WeakCameraService, PanelEntityId]()
							{
								if (!WeakCameraService.IsValid())
								{
									return FText::FromString(TEXT("相机服务不可用"));
								}
								ACesiumDISEntityActor* E = WeakCameraService->FindEntity(PanelEntityId);
								if (!E) return FText::FromString(TEXT("实体不可用"));
								const int32 Tab = E->GetActiveCameraTabIndex();
								const ECesiumDISAircraftCameraSlotStatus Status =
									WeakCameraService->GetSlotStatus(PanelEntityId, Tab);
								if (Status == ECesiumDISAircraftCameraSlotStatus::SkippedQuota)
								{
									return FText::FromString(TEXT("因并发上限未启动"));
								}
								if (Status == ECesiumDISAircraftCameraSlotStatus::StartFailed)
								{
								FString SlotError = E->GetCameraSlotLastError(Tab);
								if (!SlotError.IsEmpty())
								{
									return FText::FromString(SlotError);
								}
									return FText::FromString(TEXT("相机启动失败"));
								}
								return FText::FromString(TEXT("等待相机画面"));
							})
							.ColorAndOpacity(CesiumDISStyle::DimText)
							.Font(FCoreStyle::GetDefaultFontStyle("Mono", 11))
						]
					]
				]
			]
		];
}

// 隐藏选中实体详情面板
void ACesiumDISDemoManager::HideSelectedEntityPanel()
{
	// 清除飞机相机选中实体
	if (AircraftCameraService)
	{
		AircraftCameraService->ClearSelectedEntity();
	}
	// 如果面板有效
	if (SelectedEntityPanelWidget.IsValid() && GetWorld())
	{
		// 从视口移除面板
		if (UGameViewportClient* VC = GetWorld()->GetGameViewport())
		{
			VC->RemoveViewportWidgetContent(SelectedEntityPanelWidget.ToSharedRef());
		}
		// 重置指针
		SelectedEntityPanelWidget.Reset();
	}
}
