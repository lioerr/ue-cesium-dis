// 包含对应的头文件
#include "SCesiumDISMainMenu.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISUserConfigSaveGame.h"

// 包含 DIS 样式头文件，用于获取 UI 颜色常量
#include "CesiumDISStyle.h"
// 包含引擎头文件
#include "Engine/Engine.h"
// 包含游戏视口客户端头文件
#include "Engine/GameViewportClient.h"
// 包含核心样式头文件
#include "Styling/CoreStyle.h"
// 包含 Slate 按钮控件头文件
#include "Widgets/Input/SButton.h"
// 包含 Slate 可编辑文本控件头文件
#include "Widgets/Input/SEditableText.h"
// 包含 Slate 背景模糊控件头文件
#include "Widgets/Layout/SBackgroundBlur.h"
// 包含 Slate 边框布局控件头文件
#include "Widgets/Layout/SBorder.h"
// 包含 Slate 盒子布局控件头文件
#include "Widgets/Layout/SBox.h"
// 包含 Slate 滚动盒子控件头文件
#include "Widgets/Layout/SScrollBox.h"
// 包含 Slate 盒子面板控件头文件
#include "Widgets/SBoxPanel.h"
// 包含 Slate 覆盖层控件头文件
#include "Widgets/SOverlay.h"
// 包含 Slate 文本块控件头文件
#include "Widgets/Text/STextBlock.h"

// 匿名命名空间：主菜单私有辅助类和函数
namespace CesiumDISMainMenuPrivate
{
	/**
	 * 全屏输入阻挡器
	 * 继承自 SBorder，消费所有鼠标输入，防止透明/空白区域的鼠标事件传递到 Cesium 场景
	 */
	class SMainMenuInputBlocker : public SBorder
	{
	public:
		// Slate 宏：开始声明参数
		SLATE_BEGIN_ARGS(SMainMenuInputBlocker) {}
			SLATE_DEFAULT_SLOT(FArguments, Content)  // 默认插槽：允许子内容
		SLATE_END_ARGS()

		// 构建控件
		void Construct(const FArguments& InArgs)
		{
			SBorder::Construct(
				SBorder::FArguments()
				.BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))  // 无边框画刷
				.Padding(0.f)
				[
					InArgs._Content.Widget  // 子内容控件
				]);
		}

		// 鼠标按下事件：返回 Handled 拦截事件
		virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		// 鼠标抬起事件：返回 Handled 拦截事件
		virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		// 鼠标移动事件：返回 Handled 拦截事件
		virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}

		// 鼠标滚轮事件：返回 Handled 拦截事件
		virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override
		{
			return FReply::Handled();
		}
	};

	/**
	 * 角落枚举
	 * 用于标识四个装饰角的位置
	 */
	enum class ECorner
	{
		TopLeft,      // 左上角
		TopRight,     // 右上角
		BottomLeft,   // 左下角
		BottomRight   // 右下角
	};

	/**
	 * 解析布局度量值
	 * 根据视口大小计算内容宽度和垂直内边距
	 * @param OutContentWidth - 输出：内容宽度（像素）
	 * @param OutVerticalPadding - 输出：垂直内边距（像素）
	 */
	static void ResolveLayoutMetrics(float& OutContentWidth, float& OutVerticalPadding)
	{
		// 默认内容宽度为最大宽度
		OutContentWidth = CesiumDISStyle::MainMenuContentMaxWidth;
		// 默认垂直内边距
		OutVerticalPadding = 80.f;

		// 如果引擎和视口存在
		if (GEngine && GEngine->GameViewport)
		{
			// 获取视口大小
			FVector2D ViewportSize(0.f, 0.f);
			GEngine->GameViewport->GetViewportSize(ViewportSize);
			// 根据视口宽度计算内容宽度
			if (ViewportSize.X > 0.f)
			{
				OutContentWidth = FMath::Min(
					ViewportSize.X * CesiumDISStyle::MainMenuContentWidthFraction,  // 视口宽度的88%
					CesiumDISStyle::MainMenuContentMaxWidth);                       // 不超过最大宽度1280
			}
			// 根据视口高度计算垂直内边距
			if (ViewportSize.Y > 0.f)
			{
				OutVerticalPadding = FMath::Max(80.f, ViewportSize.Y * 0.10f);  // 至少80像素，最多视口高度的10%
			}
		}
	}

	/**
	 * 创建角落装饰线（L形线条）
	 * @param Corner - 角落位置
	 * @return 返回包含L形装饰线的控件
	 */
	static TSharedRef<SWidget> MakeCornerOrnament(ECorner Corner)
	{
		// 装饰线颜色（使用副标题色，降低透明度）
		const FLinearColor LineColor(
			CesiumDISStyle::MainMenuEyebrow.R,
			CesiumDISStyle::MainMenuEyebrow.G,
			CesiumDISStyle::MainMenuEyebrow.B,
			0.22f);

		// 判断是否为顶部角落
		const bool bTop = (Corner == ECorner::TopLeft || Corner == ECorner::TopRight);
		// 判断是否为左侧角落
		const bool bLeft = (Corner == ECorner::TopLeft || Corner == ECorner::BottomLeft);

		// 创建48x48像素的盒子，包含水平线和垂直线
		return SNew(SBox)
			.WidthOverride(48.f)
			.HeightOverride(48.f)
			[
				SNew(SOverlay)

				// 水平线（顶部或底部）
				+ SOverlay::Slot()
				.HAlign(HAlign_Fill)
				.VAlign(bTop ? VAlign_Top : VAlign_Bottom)
				[
					SNew(SBox)
					.HeightOverride(1.f)  // 1像素高
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(LineColor)
						.Padding(0.f)
					]
				]

				// 垂直线（左侧或右侧）
				+ SOverlay::Slot()
				.HAlign(bLeft ? HAlign_Left : HAlign_Right)
				.VAlign(VAlign_Fill)
				[
					SNew(SBox)
					.WidthOverride(1.f)  // 1像素宽
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(LineColor)
						.Padding(0.f)
					]
				]
			];
	}

	/**
	 * 创建带悬停效果的行边框
	 * 鼠标悬停时显示浅色背景
	 * @param Content - 行内容控件
	 * @return 返回带悬停效果的边框控件
	 */
	static TSharedRef<SBorder> MakeHoverRowBorder(TSharedRef<SWidget> Content)
	{
		// 创建边框
		const TSharedRef<SBorder> RowBorder =
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor::Transparent)  // 默认透明
			.Padding(FMargin(20.f, 18.f))
			[
				Content
			];

		// 设置动态背景色：悬停时显示浅色，否则透明
		RowBorder->SetBorderBackgroundColor(TAttribute<FSlateColor>::Create([RowBorder]()
		{
			return FSlateColor(RowBorder->IsHovered()
				? CesiumDISStyle::MainMenuRowHover  // 悬停色
				: FLinearColor::Transparent);       // 透明
		}));

		return RowBorder;
	}
}

// 构建主菜单控件
void SCesiumDISMainMenu::Construct(const FArguments& InArgs)
{
	// 从参数中读取初始设置
	PendingSettings = InArgs._InitialSettings;
	// 是否已进入仿真
	bHasEnteredSimulation = InArgs._bHasEnteredSimulation;
	// 确认回调
	OnConfirm = InArgs._OnConfirm;
	OnClose = InArgs._OnClose;
	Repository = InArgs._Repository;
	RefreshPendingMaps();
	// 默认激活网络分类
	ActiveCategory = ECesiumDISMainMenuCategory::Network;

	// 解析布局度量值
	float ContentWidth = CesiumDISStyle::MainMenuContentMaxWidth;
	float VerticalPadding = 80.f;
	CesiumDISMainMenuPrivate::ResolveLayoutMetrics(ContentWidth, VerticalPadding);

	// 构建主菜单完整 UI 结构
	ChildSlot
	.HAlign(HAlign_Fill)   // 水平填充
	.VAlign(VAlign_Fill)   // 垂直填充
	[
		// 输入阻挡器：防止鼠标事件穿透到场景
		SNew(CesiumDISMainMenuPrivate::SMainMenuInputBlocker)
		[
			SNew(SOverlay)

			// 第1层：背景模糊 + 遮罩
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SBackgroundBlur)
				.BlurStrength(CesiumDISStyle::MainMenuBlurStrength)  // 背景模糊强度
				[
					SNew(SBorder)
					.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
					.BorderBackgroundColor(CesiumDISStyle::MainMenuOverlay)  // 遮罩颜色
					.Padding(0.f)
				]
			]

			// 第2层：四个角落装饰线
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::TopLeft)
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::TopRight)
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::BottomLeft)
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(36.f))
			[
				CesiumDISMainMenuPrivate::MakeCornerOrnament(CesiumDISMainMenuPrivate::ECorner::BottomRight)
			]

			// 第3层：主内容区域
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)   // 水平居中
			.VAlign(VAlign_Fill)     // 垂直填充
			.Padding(FMargin(0.f, VerticalPadding, 0.f, VerticalPadding))
			[
				SNew(SBox)
				.WidthOverride(ContentWidth)  // 限制内容宽度
				[
					SNew(SVerticalBox)

					// 副标题 "CESIUM DIS"
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(8.f, 0.f, 0.f, 8.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("CESIUM DIS")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuEyebrow)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					]

					// 主标题 "作战指挥"
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(4.f, 0.f, 0.f, 48.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("作战指挥")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 42))  // 粗体，42号字
					]

					// 分类标签栏
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 0.f, 0.f, 40.f))
					[
						BuildCategoryBar()
					]

					// 设置列表区域（根据当前分类显示不同列表）
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					.VAlign(VAlign_Fill)
					[
						SNew(SOverlay)

						// 网络设置列表
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Network)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildNetworkList()
								]
							]
						]

						// 相机设置列表
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Camera)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildCameraList()
								]
							]
						]

						// 可视化设置列表
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Visual)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildVisualList()
								]
							]
						]

						// 机载相机设置列表
						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::AircraftCamera)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildAircraftCameraSlotList()
								]
							]
						]

						+ SOverlay::Slot()
						[
							SNew(SBox)
							.Visibility(this, &SCesiumDISMainMenu::GetListVisibility, ECesiumDISMainMenuCategory::Maps)
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()
								[
									BuildMapsList()
								]
							]
						]
					]

					// 确认按钮
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 48.f, 0.f, 0.f))
					[
						SNew(SButton)
						.Visibility(this, &SCesiumDISMainMenu::GetSimulationActionVisibility)
						.ButtonStyle(FCoreStyle::Get(), "NoBorder")  // 无边框按钮
						.ContentPadding(FMargin(0.f, 4.f))
						.OnClicked(this, &SCesiumDISMainMenu::OnConfirmClicked)
						.Cursor(EMouseCursor::Hand)  // 手型光标
						[
							SNew(STextBlock)
							.Text(this, &SCesiumDISMainMenu::GetConfirmText)
							.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))  // 粗体，28号字
						]
					]

					// 警告文本（仅在有警告时显示）
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 12.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(this, &SCesiumDISMainMenu::GetWarningText)
						.Visibility(this, &SCesiumDISMainMenu::GetWarningVisibility)
						.ColorAndOpacity(CesiumDISStyle::WarningRed)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
						.AutoWrapText(true)  // 自动换行
					]

					// 底部提示 "ESC 关闭"
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Left)
					.Padding(FMargin(4.f, 14.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("ESC  关闭")))
						.ColorAndOpacity(CesiumDISStyle::MainMenuHint)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					]
				]
			]
		]
	];
}

// 设置是否已进入仿真状态
void SCesiumDISMainMenu::SetHasEnteredSimulation(bool bEntered)
{
	bHasEnteredSimulation = bEntered;
	Invalidate(EInvalidateWidgetReason::Paint);  // 触发重绘
}

// 设置警告文本
void SCesiumDISMainMenu::SetWarningText(const FString& InWarning)
{
	WarningText = InWarning;
	Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);  // 触发布局和重绘
}

// 构建分类标签栏
TSharedRef<SWidget> SCesiumDISMainMenu::BuildCategoryBar()
{
	auto MakeCategoryButton = [this](const FText& Label, ECesiumDISMainMenuCategory Category) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked(this, &SCesiumDISMainMenu::OnCategoryClicked, Category)
			.Cursor(EMouseCursor::Hand)
			[
				SNew(STextBlock)
				.Text(Label)
				.ColorAndOpacity_Lambda([this, Category]()
				{
					return ActiveCategory == Category
						? CesiumDISStyle::MainMenuCategoryOn
						: CesiumDISStyle::MainMenuCategoryDim;
				})
			];
	};

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f)[MakeCategoryButton(FText::FromString(TEXT("网络接收")), ECesiumDISMainMenuCategory::Network)]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f)[MakeCategoryButton(FText::FromString(TEXT("相机控制")), ECesiumDISMainMenuCategory::Camera)]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f)[MakeCategoryButton(FText::FromString(TEXT("可视化")), ECesiumDISMainMenuCategory::Visual)]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f)[MakeCategoryButton(FText::FromString(TEXT("机载相机")), ECesiumDISMainMenuCategory::AircraftCamera)]
		+ SHorizontalBox::Slot().AutoWidth()[MakeCategoryButton(FText::FromString(TEXT("地图")), ECesiumDISMainMenuCategory::Maps)];

#if 0
	// Lambda：创建分类按钮
	auto MakeCategoryButton = [this](const FText& Label, ECesiumDISMainMenuCategory Cat) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")  // 无边框按钮
			.ContentPadding(FMargin(0.f, 4.f, 0.f, 8.f))
			.OnClicked(this, &SCesiumDISMainMenu::OnCategoryClicked, Cat)
			.Cursor(EMouseCursor::Hand)
			[
				SNew(SVerticalBox)

				// 分类文字
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
					// 选中时亮色，未选中时暗色
					.ColorAndOpacity_Lambda([this, Cat]()
					{
						return FSlateColor(ActiveCategory == Cat
							? CesiumDISStyle::MainMenuCategoryOn
							: CesiumDISStyle::MainMenuCategoryDim);
					})
				]

				// 下划线（选中时显示琥珀色）
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.f, 8.f, 0.f, 0.f))
				[
					SNew(SBox)
					.HeightOverride(1.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						// 选中时显示琥珀色下划线，否则透明
						.BorderBackgroundColor_Lambda([this, Cat]()
						{
							return ActiveCategory == Cat
								? CesiumDISStyle::Amber
								: FLinearColor(0.f, 0.f, 0.f, 0.f);
						})
					]
				]
			];
	};

	// 水平排列四个分类按钮
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("网络接收")), ECesiumDISMainMenuCategory::Network)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("相机控制")), ECesiumDISMainMenuCategory::Camera)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 64.f, 0.f))
		[
			MakeCategoryButton(FText::FromString(TEXT("可视化")), ECesiumDISMainMenuCategory::Visual)
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			MakeCategoryButton(FText::FromString(TEXT("机载相机")), ECesiumDISMainMenuCategory::AircraftCamera)
		];
#endif
}

// 构建网络设置列表
TSharedRef<SWidget> SCesiumDISMainMenu::BuildNetworkList()
{
	return SNew(SVerticalBox)
		// 监听地址
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("监听地址")),
				BuildEditableValue(ListenAddressEdit, PendingSettings.ListenAddress))
		]
		// 监听端口
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("监听端口")),
				BuildEditableValue(UDPPortEdit, FString::FromInt(PendingSettings.UDPPort)))
		]
		// 演习编号
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("演习编号")),
				BuildEditableValue(ExerciseIDEdit, FString::FromInt(PendingSettings.ExerciseID)))
		]
		// 实体超时时间
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("实体超时")),
				BuildEditableValue(TimeoutEdit, FString::SanitizeFloat(PendingSettings.EntityTimeoutSeconds)))
		];
}

// 构建相机设置列表
TSharedRef<SWidget> SCesiumDISMainMenu::BuildCameraList()
{
	return SNew(SVerticalBox)
		// 环绕旋转灵敏度
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("环绕旋转灵敏度")),
				BuildEditableValue(OrbitEdit, FString::SanitizeFloat(PendingSettings.OrbitSensitivity)))
		]
		// 缩放灵敏度
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("缩放灵敏度")),
				BuildEditableValue(ZoomEdit, FString::SanitizeFloat(PendingSettings.ZoomSensitivity)))
		];
}

// 构建机载相机槽位列表
TSharedRef<SWidget> SCesiumDISMainMenu::BuildAircraftCameraSlotList()
{
	const FCesiumDISAircraftCameraGlobalSettings& Global = PendingSettings.AircraftCamera;

	TSharedRef<SVerticalBox> Root = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("最大启用相机数")),
				BuildEditableValue(AircraftMaxActiveEdit, FString::FromInt(Global.MaxActiveCameras)))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("最大流订阅数")),
				BuildEditableValue(AircraftMaxSubscribersEdit, FString::FromInt(Global.MaxStreamSubscribers)))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("信令地址")),
				BuildEditableValue(AircraftSignallingAddressEdit, Global.SignallingAddress))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("信令端口")),
				BuildEditableValue(AircraftSignallingPortEdit, FString::FromInt(Global.SignallingPort)))
		];

	SAssignNew(AircraftCameraListContainer, SVerticalBox);
	Root->AddSlot().AutoHeight()
	[
		AircraftCameraListContainer.ToSharedRef()
	];

	RebuildAircraftCameraSlotList();

	Root->AddSlot().AutoHeight().Padding(FMargin(20.f, 12.f))
	[
		SNew(SButton)
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.ContentPadding(FMargin(0.f, 4.f))
		.OnClicked_Lambda([this]()
		{
			PendingSettings.AddAircraftCameraSlot();
			RebuildAircraftCameraSlotList();
			return FReply::Handled();
		})
		.Cursor(EMouseCursor::Hand)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("+ 新增相机")))
			.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
		]
	];

	return Root;
}

void SCesiumDISMainMenu::RebuildAircraftCameraSlotList()
{
	if (!AircraftCameraListContainer.IsValid())
	{
		return;
	}
	AircraftCameraListContainer->ClearChildren();

	TArray<FCesiumDISAircraftCameraSlotDefinition>& Slots = PendingSettings.AircraftCamera.CameraSlots;

	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const int32 SlotIndex = i;
		FCesiumDISAircraftCameraSlotDefinition& Slot = Slots[i];

		TSharedRef<SVerticalBox> SlotBox = SNew(SVerticalBox);

		// 槽位标题 + 操作按钮
		SlotBox->AddSlot().AutoHeight().Padding(FMargin(20.f, 12.f, 20.f, 4.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("── 相机 %d: %s ──"), i + 1, *Slot.DisplayName)))
				.ColorAndOpacity(CesiumDISStyle::MainMenuEyebrow)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(4.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.IsEnabled(i > 0)
				.OnClicked_Lambda([this, SlotIndex]()
				{
					PendingSettings.MoveAircraftCameraSlot(SlotIndex, SlotIndex - 1);
					RebuildAircraftCameraSlotList();
					return FReply::Handled();
				})
				.Cursor(EMouseCursor::Hand)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("上移")))
					.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(4.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.IsEnabled(i < Slots.Num() - 1)
				.OnClicked_Lambda([this, SlotIndex]()
				{
					PendingSettings.MoveAircraftCameraSlot(SlotIndex, SlotIndex + 1);
					RebuildAircraftCameraSlotList();
					return FReply::Handled();
				})
				.Cursor(EMouseCursor::Hand)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("下移")))
					.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(4.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.OnClicked_Lambda([this, SlotIndex]()
				{
					PendingSettings.RemoveAircraftCameraSlot(SlotIndex);
					RebuildAircraftCameraSlotList();
					return FReply::Handled();
				})
				.Cursor(EMouseCursor::Hand)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("删除")))
					.ColorAndOpacity(CesiumDISStyle::WarningRed)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
			]
		];

		// 使用 OnTextCommitted 直接写回 PendingSettings 的辅助 Lambda
		auto MakeSlotField = [this](const FText& Label, const FString& InitVal, TFunction<void(const FString&)> OnCommit) -> TSharedRef<SWidget>
		{
			TSharedPtr<SEditableText> Edit;
			TSharedRef<SWidget> EditWidget = SAssignNew(Edit, SEditableText)
				.Text(FText::FromString(InitVal))
				.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
				.Justification(ETextJustify::Right)
				.MinDesiredWidth(140.f)
				.SelectAllTextWhenFocused(true)
				.OnTextCommitted_Lambda([OnCommit](const FText& NewText, ETextCommit::Type)
				{
					OnCommit(NewText.ToString());
				});
			return BuildSettingsRow(Label, EditWidget);
		};

		#define SLOT_REF() PendingSettings.AircraftCamera.CameraSlots[SlotIndex]

		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("显示名称")), Slot.DisplayName,
				[this, SlotIndex](const FString& V) { SLOT_REF().DisplayName = V; })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("相对位置 X（米）")), FString::SanitizeFloat(Slot.RelativeLocationMeters.X),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeLocationMeters.X = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("相对位置 Y（米）")), FString::SanitizeFloat(Slot.RelativeLocationMeters.Y),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeLocationMeters.Y = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("相对位置 Z（米）")), FString::SanitizeFloat(Slot.RelativeLocationMeters.Z),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeLocationMeters.Z = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("俯仰角 Pitch")), FString::SanitizeFloat(Slot.RelativeRotation.Pitch),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeRotation.Pitch = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("偏航角 Yaw")), FString::SanitizeFloat(Slot.RelativeRotation.Yaw),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeRotation.Yaw = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("横滚角 Roll")), FString::SanitizeFloat(Slot.RelativeRotation.Roll),
				[this, SlotIndex](const FString& V) { SLOT_REF().RelativeRotation.Roll = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("水平视场角")), FString::SanitizeFloat(Slot.HorizontalFovDegrees),
				[this, SlotIndex](const FString& V) { SLOT_REF().HorizontalFovDegrees = FCString::Atof(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("画面宽度")), FString::FromInt(Slot.Width),
				[this, SlotIndex](const FString& V) { SLOT_REF().Width = FCString::Atoi(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("画面高度")), FString::FromInt(Slot.Height),
				[this, SlotIndex](const FString& V) { SLOT_REF().Height = FCString::Atoi(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("帧率")), FString::FromInt(Slot.FrameRate),
				[this, SlotIndex](const FString& V) { SLOT_REF().FrameRate = FCString::Atoi(*V); })
		];
		SlotBox->AddSlot().AutoHeight()
		[
			MakeSlotField(FText::FromString(TEXT("码率（Kbps）")), FString::FromInt(Slot.BitrateKbps),
				[this, SlotIndex](const FString& V) { SLOT_REF().BitrateKbps = FCString::Atoi(*V); })
		];

		#undef SLOT_REF

		AircraftCameraListContainer->AddSlot().AutoHeight()
		[
			SlotBox
		];
	}
}

// 构建可视化设置列表
TSharedRef<SWidget> SCesiumDISMainMenu::BuildVisualList()
{
	// 图标开关值文本
	const TSharedRef<SWidget> IconsValue =
		SNew(STextBlock)
		.Justification(ETextJustify::Right)
		.MinDesiredWidth(140.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
		.Text_Lambda([this]()
		{
			// 显示"开启"或"关闭"
			return FText::FromString(PendingSettings.bShowIcons
				? TEXT("开启  ›")
				: TEXT("关闭  ›"));
		});

	// 运动模式值文本
	const TSharedRef<SWidget> MovementValue =
		SNew(STextBlock)
		.Justification(ETextJustify::Right)
		.MinDesiredWidth(140.f)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)
		.Text_Lambda([this]()
		{
			// 显示当前运动模式
			return FText::FromString(
				FCesiumDISMainMenuSettings::MovementModeDisplayText(PendingSettings.MovementMode) + TEXT("  ›"));
		});

	// Lambda：创建可切换行（点击切换值）
	auto MakeToggleRow = [](const FText& Label, TSharedRef<SWidget> Right, FOnClicked OnClicked) -> TSharedRef<SWidget>
	{
		// 行内容：左侧标签 + 右侧值
		const TSharedRef<SWidget> RowContent =
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(Label)
				.ColorAndOpacity(CesiumDISStyle::DimText)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				Right
			];

		// 包装为可点击按钮 + 悬停效果
		return SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(0.f)
			.OnClicked(OnClicked)
			.Cursor(EMouseCursor::Hand)
			[
				CesiumDISMainMenuPrivate::MakeHoverRowBorder(RowContent)
			];
	};

	return SNew(SVerticalBox)
		// 远距显示图标（可切换）
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(
				FText::FromString(TEXT("远距显示图标")),
				IconsValue,
				FOnClicked::CreateSP(this, &SCesiumDISMainMenu::OnToggleIcons))
		]
		// 图标切换距离
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("图标切换距离")),
				BuildEditableValue(IconDistanceEdit, FString::SanitizeFloat(PendingSettings.IconDistanceThresholdMeters)))
		]
		// 运动模式（可循环切换）
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeToggleRow(
				FText::FromString(TEXT("运动模式")),
				MovementValue,
				FOnClicked::CreateSP(this, &SCesiumDISMainMenu::OnCycleMovement))
		];
}

// 构建设置行（标签 + 右侧控件）
TSharedRef<SWidget> SCesiumDISMainMenu::BuildMapsList()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
		[
			SNew(SButton)
			.Text(FText::FromString(TEXT("新增地图")))
			.OnClicked(this, &SCesiumDISMainMenu::OnAddMapClicked)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(MapsListContainer, SVerticalBox)
		];
}

void SCesiumDISMainMenu::RebuildMapsList()
{
	if (!MapsListContainer.IsValid())
	{
		return;
	}
	MapsListContainer->ClearChildren();
	for (int32 Index = 0; Index < PendingMaps.Num(); ++Index)
	{
		const FCesiumDISMapProfile& Profile = PendingMaps[Index];
		const int32 PendingIndex = Index;
		TSharedRef<SVerticalBox> Card = SNew(SVerticalBox);
		Card->AddSlot().AutoHeight().Padding(0.f, 8.f, 0.f, 2.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Profile.Id.IsValid() ? Profile.DisplayName : TEXT("新地图")))
			.ColorAndOpacity(CesiumDISStyle::MainMenuTitle)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
		];

		auto AddField = [this, &Card, PendingIndex](const FText& Label, const FString& Initial, TFunction<void(FCesiumDISMapProfile&, const FString&)> Assign)
		{
			TSharedPtr<SEditableText> Edit;
			Card->AddSlot().AutoHeight()
			[
				BuildSettingsRow(Label, SAssignNew(Edit, SEditableText)
					.Text(FText::FromString(Initial))
					.MinDesiredWidth(260.f)
					.SelectAllTextWhenFocused(true)
					.OnTextChanged_Lambda([this, PendingIndex, Assign](const FText& Text)
					{
						if (PendingMaps.IsValidIndex(PendingIndex))
						{
							Assign(PendingMaps[PendingIndex], Text.ToString());
						}
					}))
			];
		};

		AddField(FText::FromString(TEXT("名称")), Profile.DisplayName, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.DisplayName = Value; });
		AddField(FText::FromString(TEXT("地形 layer.json")), Profile.TerrainLayerJson, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.TerrainLayerJson = Value; });

		Card->AddSlot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("影像来源")), SNew(SButton)
				.Text_Lambda([this, PendingIndex]()
				{
					return FText::FromString(PendingMaps[PendingIndex].ImagerySource == ECesiumDISMapImagerySource::Tms ? TEXT("TMS") : TEXT("WMTS"));
				})
				.OnClicked_Lambda([this, PendingIndex]()
				{
					PendingMaps[PendingIndex].ImagerySource = PendingMaps[PendingIndex].ImagerySource == ECesiumDISMapImagerySource::Tms
						? ECesiumDISMapImagerySource::Wmts : ECesiumDISMapImagerySource::Tms;
					RebuildMapsList();
					return FReply::Handled();
				}))
		];

		if (Profile.ImagerySource == ECesiumDISMapImagerySource::Tms)
		{
			AddField(FText::FromString(TEXT("TMS 元数据")), Profile.TmsMetadataPath, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.TmsMetadataPath = Value; });
		}
		else
		{
			AddField(FText::FromString(TEXT("WMTS 地址")), Profile.WmtsBaseUrl, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.WmtsBaseUrl = Value; });
			AddField(FText::FromString(TEXT("WMTS 图层")), Profile.WmtsLayer, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.WmtsLayer = Value; });
			AddField(FText::FromString(TEXT("WMTS 格式")), Profile.WmtsFormat, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.WmtsFormat = Value; });
			AddField(FText::FromString(TEXT("WMTS 矩阵集")), Profile.WmtsTileMatrixSetId, [](FCesiumDISMapProfile& Map, const FString& Value) { Map.WmtsTileMatrixSetId = Value; });
		}

		Card->AddSlot().AutoHeight().Padding(0.f, 6.f, 0.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[SNew(SButton).Text(FText::FromString(TEXT("保存"))).OnClicked(this, &SCesiumDISMainMenu::OnSavePendingMapClicked, PendingIndex)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[SNew(SButton).Text(FText::FromString(Profile.bEnabled ? TEXT("禁用") : TEXT("启用"))).OnClicked(this, &SCesiumDISMainMenu::OnToggleMapEnabledClicked, PendingIndex)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[SNew(SButton).Text(FText::FromString(TEXT("设为默认"))).OnClicked(this, &SCesiumDISMainMenu::OnSetDefaultMapClicked, PendingIndex)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[SNew(SButton).Text(FText::FromString(TEXT("上移"))).OnClicked(this, &SCesiumDISMainMenu::OnMoveMapClicked, PendingIndex, -1)]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[SNew(SButton).Text(FText::FromString(TEXT("下移"))).OnClicked(this, &SCesiumDISMainMenu::OnMoveMapClicked, PendingIndex, 1)]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString(TEXT("删除"))).OnClicked(this, &SCesiumDISMainMenu::OnRemoveMapClicked, PendingIndex)]
		];
		MapsListContainer->AddSlot().AutoHeight()[Card];
	}
}

FReply SCesiumDISMainMenu::OnAddMapClicked()
{
	PendingMaps.AddDefaulted();
	RebuildMapsList();
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnSavePendingMapClicked(int32 PendingIndex)
{
	if (!PendingMaps.IsValidIndex(PendingIndex)) return FReply::Handled();
	FString Error;
	bool bSaved = PendingMaps[PendingIndex].Id.IsValid()
		? UpdateMapProfile(PendingMaps[PendingIndex], Error)
		: AddMapProfile(PendingMaps[PendingIndex], Error);
	if (bSaved && !PersistMaps(Error)) bSaved = false;
	if (!bSaved) SetWarningText(Error);
	else { SetWarningText(TEXT("")); RebuildMapsList(); }
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnRemoveMapClicked(int32 PendingIndex)
{
	if (!PendingMaps.IsValidIndex(PendingIndex)) return FReply::Handled();
	FString Error;
	if (!PendingMaps[PendingIndex].Id.IsValid())
	{
		PendingMaps.RemoveAt(PendingIndex);
		RebuildMapsList();
		return FReply::Handled();
	}
	if (!RemoveMapProfile(PendingMaps[PendingIndex].Id, Error) || !PersistMaps(Error)) SetWarningText(Error);
	else RebuildMapsList();
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnMoveMapClicked(int32 PendingIndex, int32 Direction)
{
	FString Error;
	if (!MoveMapProfile(PendingIndex, PendingIndex + Direction, Error) || !PersistMaps(Error)) SetWarningText(Error);
	else RebuildMapsList();
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnToggleMapEnabledClicked(int32 PendingIndex)
{
	if (!PendingMaps.IsValidIndex(PendingIndex) || !PendingMaps[PendingIndex].Id.IsValid()) return FReply::Handled();
	FString Error;
	if (!SetMapEnabled(PendingMaps[PendingIndex].Id, !PendingMaps[PendingIndex].bEnabled, Error) || !PersistMaps(Error)) SetWarningText(Error);
	else RebuildMapsList();
	return FReply::Handled();
}

FReply SCesiumDISMainMenu::OnSetDefaultMapClicked(int32 PendingIndex)
{
	if (!PendingMaps.IsValidIndex(PendingIndex) || !PendingMaps[PendingIndex].Id.IsValid()) return FReply::Handled();
	FString Error;
	if (!SetDefaultMapProfile(PendingMaps[PendingIndex].Id, Error) || !PersistMaps(Error)) SetWarningText(Error);
	else RebuildMapsList();
	return FReply::Handled();
}

TSharedRef<SWidget> SCesiumDISMainMenu::BuildSettingsRow(const FText& Label, TSharedRef<SWidget> Right)
{
	// 行内容：左侧标签 + 右侧值
	const TSharedRef<SWidget> RowContent =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Label)
			.ColorAndOpacity(CesiumDISStyle::DimText)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			Right
		];

	// 包装为带悬停效果的行
	return CesiumDISMainMenuPrivate::MakeHoverRowBorder(RowContent);
}

// 构建可编辑文本值控件
TSharedRef<SWidget> SCesiumDISMainMenu::BuildEditableValue(TSharedPtr<SEditableText>& OutBox, const FString& Initial)
{
	return SAssignNew(OutBox, SEditableText)
		.Text(FText::FromString(Initial))                           // 初始文本
		.ColorAndOpacity(CesiumDISStyle::MainMenuValue)             // 文字颜色
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))       // 字体
		.Justification(ETextJustify::Right)                          // 右对齐
		.MinDesiredWidth(140.f)                                      // 最小宽度140像素
		.SelectAllTextWhenFocused(true);                             // 聚焦时全选文本
}

// 分类按钮点击回调
FReply SCesiumDISMainMenu::OnCategoryClicked(ECesiumDISMainMenuCategory Cat)
{
	ActiveCategory = Cat;  // 切换激活分类
	if (Cat == ECesiumDISMainMenuCategory::Maps)
	{
		RebuildMapsList();
	}
	Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);  // 触发重新布局和重绘
	return FReply::Handled();
}

// 图标开关切换回调
FReply SCesiumDISMainMenu::OnToggleIcons()
{
	PendingSettings.bShowIcons = !PendingSettings.bShowIcons;
	Invalidate(EInvalidateWidgetReason::Paint);   // 触发重绘
	return FReply::Handled();
}

// 运动模式循环切换回调
FReply SCesiumDISMainMenu::OnCycleMovement()
{
	PendingSettings.MovementMode = FCesiumDISMainMenuSettings::CycleMovementMode(PendingSettings.MovementMode);
	Invalidate(EInvalidateWidgetReason::Paint);  // 触发重绘
	return FReply::Handled();
}

// 确认按钮点击回调
FReply SCesiumDISMainMenu::OnConfirmClicked()
{
	// 从非动态编辑框读取用户输入（槽位字段已通过 OnTextCommitted 写回 PendingSettings）
	if (ListenAddressEdit.IsValid())
	{
		PendingSettings.ListenAddress = ListenAddressEdit->GetText().ToString();
	}
	if (UDPPortEdit.IsValid())
	{
		PendingSettings.UDPPort = FCString::Atoi(*UDPPortEdit->GetText().ToString());
	}
	if (ExerciseIDEdit.IsValid())
	{
		PendingSettings.ExerciseID = FCString::Atoi(*ExerciseIDEdit->GetText().ToString());
	}
	if (TimeoutEdit.IsValid())
	{
		PendingSettings.EntityTimeoutSeconds = FCString::Atof(*TimeoutEdit->GetText().ToString());
	}
	if (OrbitEdit.IsValid())
	{
		PendingSettings.OrbitSensitivity = FCString::Atof(*OrbitEdit->GetText().ToString());
	}
	if (ZoomEdit.IsValid())
	{
		PendingSettings.ZoomSensitivity = FCString::Atof(*ZoomEdit->GetText().ToString());
	}
	if (IconDistanceEdit.IsValid())
	{
		PendingSettings.IconDistanceThresholdMeters = FCString::Atof(*IconDistanceEdit->GetText().ToString());
	}
	if (AircraftMaxActiveEdit.IsValid())
	{
		PendingSettings.AircraftCamera.MaxActiveCameras =
			FCString::Atoi(*AircraftMaxActiveEdit->GetText().ToString());
	}
	if (AircraftMaxSubscribersEdit.IsValid())
	{
		PendingSettings.AircraftCamera.MaxStreamSubscribers =
			FCString::Atoi(*AircraftMaxSubscribersEdit->GetText().ToString());
	}
	if (AircraftSignallingAddressEdit.IsValid())
	{
		PendingSettings.AircraftCamera.SignallingAddress =
			AircraftSignallingAddressEdit->GetText().ToString();
	}
	if (AircraftSignallingPortEdit.IsValid())
	{
		PendingSettings.AircraftCamera.SignallingPort =
			FCString::Atoi(*AircraftSignallingPortEdit->GetText().ToString());
	}

	PendingSettings.AircraftCamera.Sanitize();
	PendingSettings.Sanitize();
	OnConfirm.ExecuteIfBound(PendingSettings);
	OnClose.ExecuteIfBound();
	return FReply::Handled();
}

// 获取确认按钮文本
FText SCesiumDISMainMenu::GetConfirmText() const
{
	// 已进入仿真显示"返回仿真"，首次显示"进入仿真"
	return FText::FromString(bHasEnteredSimulation
		? TEXT("返回仿真 →")
		: TEXT("进入仿真 →"));
}

// 获取警告文本
bool SCesiumDISMainMenu::ShouldShowSimulationAction(bool bHasSimulationHandler)
{
	return bHasSimulationHandler;
}

EVisibility SCesiumDISMainMenu::GetSimulationActionVisibility() const
{
	return ShouldShowSimulationAction(OnConfirm.IsBound()) ? EVisibility::Visible : EVisibility::Collapsed;
}

FText SCesiumDISMainMenu::GetWarningText() const
{
	return FText::FromString(WarningText);
}

// 获取指定分类列表的可见性
EVisibility SCesiumDISMainMenu::GetListVisibility(ECesiumDISMainMenuCategory Cat) const
{
	// 当前激活的分类可见，其他折叠
	return ActiveCategory == Cat ? EVisibility::Visible : EVisibility::Collapsed;
}

// 获取警告文本的可见性
EVisibility SCesiumDISMainMenu::GetWarningVisibility() const
{
	// 有警告文本时可见，否则折叠
	return WarningText.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
}

bool SCesiumDISMainMenu::PersistMaps(FString& OutError) const
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	return Repository->Save(OutError);
}

void SCesiumDISMainMenu::RefreshPendingMaps()
{
	PendingMaps.Reset();
	if (Repository.IsValid())
	{
		PendingMaps = Repository->GetMaps();
	}
}

bool SCesiumDISMainMenu::AddMapProfile(FCesiumDISMapProfile Profile, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	const bool bSucceeded = Repository->AddMap(MoveTemp(Profile), OutError);
	if (bSucceeded)
	{
		RefreshPendingMaps();
	}
	return bSucceeded;
}

bool SCesiumDISMainMenu::UpdateMapProfile(const FCesiumDISMapProfile& Profile, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	const bool bSucceeded = Repository->UpdateMap(Profile, OutError);
	if (bSucceeded)
	{
		RefreshPendingMaps();
	}
	return bSucceeded;
}

bool SCesiumDISMainMenu::RemoveMapProfile(const FGuid& MapId, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	const bool bSucceeded = Repository->RemoveMap(MapId, OutError);
	if (bSucceeded)
	{
		RefreshPendingMaps();
	}
	return bSucceeded;
}

bool SCesiumDISMainMenu::MoveMapProfile(int32 FromIndex, int32 ToIndex, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	if (!Repository->MoveMap(FromIndex, ToIndex))
	{
		OutError = TEXT("地图排序位置无效");
		return false;
	}
	RefreshPendingMaps();
	return true;
}

bool SCesiumDISMainMenu::SetMapEnabled(const FGuid& MapId, bool bEnabled, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	const TArray<FCesiumDISMapProfile>& Maps = Repository->GetMaps();
	const FCesiumDISMapProfile* Existing = Maps.FindByPredicate([MapId](const FCesiumDISMapProfile& Profile) { return Profile.Id == MapId; });
	if (!Existing)
	{
		OutError = TEXT("未找到地图");
		return false;
	}
	FCesiumDISMapProfile Updated = *Existing;
	Updated.bEnabled = bEnabled;
	if (!Repository->UpdateMap(Updated, OutError))
	{
		return false;
	}
	if (!bEnabled && Repository->GetDefaultMapId() == MapId)
	{
		const FCesiumDISMapProfile* Replacement = Repository->GetMaps().FindByPredicate([](const FCesiumDISMapProfile& Profile) { return Profile.bEnabled; });
		if (Replacement)
		{
			Repository->SetDefaultMap(Replacement->Id, OutError);
		}
		else if (UCesiumDISUserConfigSaveGame* SaveGame = Repository->GetSaveGame())
		{
			SaveGame->DefaultMapId.Invalidate();
		}
	}
	RefreshPendingMaps();
	return true;
}

bool SCesiumDISMainMenu::SetDefaultMapProfile(const FGuid& MapId, FString& OutError)
{
	if (!Repository.IsValid())
	{
		OutError = TEXT("地图配置仓库不可用");
		return false;
	}
	const bool bSucceeded = Repository->SetDefaultMap(MapId, OutError);
	if (bSucceeded)
	{
		RefreshPendingMaps();
	}
	return bSucceeded;
}
