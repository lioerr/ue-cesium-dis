// 包含对应的头文件
#include "SCesiumDISMainMenu.h"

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
	Settings = InArgs._InitialSettings;
	// 是否已进入仿真
	bHasEnteredSimulation = InArgs._bHasEnteredSimulation;
	// 确认回调
	OnConfirm = InArgs._OnConfirm;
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
									BuildAircraftCameraList()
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
				BuildEditableValue(ListenAddressEdit, Settings.ListenAddress))
		]
		// 监听端口
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("监听端口")),
				BuildEditableValue(UDPPortEdit, FString::FromInt(Settings.UDPPort)))
		]
		// 演习编号
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("演习编号")),
				BuildEditableValue(ExerciseIDEdit, FString::FromInt(Settings.ExerciseID)))
		]
		// 实体超时时间
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("实体超时")),
				BuildEditableValue(TimeoutEdit, FString::SanitizeFloat(Settings.EntityTimeoutSeconds)))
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
				BuildEditableValue(OrbitEdit, FString::SanitizeFloat(Settings.OrbitSensitivity)))
		]
		// 缩放灵敏度
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(
				FText::FromString(TEXT("缩放灵敏度")),
				BuildEditableValue(ZoomEdit, FString::SanitizeFloat(Settings.ZoomSensitivity)))
		];
}

// 构建机载相机设置列表
TSharedRef<SWidget> SCesiumDISMainMenu::BuildAircraftCameraList()
{
	// 获取机载相机设置引用
	const FCesiumDISAircraftCameraSettings& Camera = Settings.AircraftCamera;
	return SNew(SVerticalBox)
		// 相对位置 X
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("相对位置 X（米）")),
				BuildEditableValue(AircraftLocationXEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.X)))
		]
		// 相对位置 Y
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("相对位置 Y（米）")),
				BuildEditableValue(AircraftLocationYEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.Y)))
		]
		// 相对位置 Z
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("相对位置 Z（米）")),
				BuildEditableValue(AircraftLocationZEdit, FString::SanitizeFloat(Camera.RelativeLocationMeters.Z)))
		]
		// 俯仰角
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("俯仰角 Pitch")),
				BuildEditableValue(AircraftPitchEdit, FString::SanitizeFloat(Camera.RelativeRotation.Pitch)))
		]
		// 偏航角
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("偏航角 Yaw")),
				BuildEditableValue(AircraftYawEdit, FString::SanitizeFloat(Camera.RelativeRotation.Yaw)))
		]
		// 横滚角
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("横滚角 Roll")),
				BuildEditableValue(AircraftRollEdit, FString::SanitizeFloat(Camera.RelativeRotation.Roll)))
		]
		// 画面宽度
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("画面宽度")),
				BuildEditableValue(AircraftWidthEdit, FString::FromInt(Camera.Width)))
		]
		// 画面高度
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("画面高度")),
				BuildEditableValue(AircraftHeightEdit, FString::FromInt(Camera.Height)))
		]
		// 帧率
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("帧率")),
				BuildEditableValue(AircraftFrameRateEdit, FString::FromInt(Camera.FrameRate)))
		]
		// 水平视场角
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("水平视场角")),
				BuildEditableValue(AircraftFovEdit, FString::SanitizeFloat(Camera.HorizontalFovDegrees)))
		]
		// 码率
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("码率（Kbps）")),
				BuildEditableValue(AircraftBitrateEdit, FString::FromInt(Camera.BitrateKbps)))
		]
		// 最大启用相机数
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("最大启用相机数")),
				BuildEditableValue(AircraftMaxActiveEdit, FString::FromInt(Camera.MaxActiveCameras)))
		]
		// 最大流订阅数
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("最大流订阅数")),
				BuildEditableValue(AircraftMaxSubscribersEdit, FString::FromInt(Camera.MaxStreamSubscribers)))
		]
		// 信令地址
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("信令地址")),
				BuildEditableValue(AircraftSignallingAddressEdit, Camera.SignallingAddress))
		]
		// 信令端口
		+ SVerticalBox::Slot().AutoHeight()
		[
			BuildSettingsRow(FText::FromString(TEXT("信令端口")),
				BuildEditableValue(AircraftSignallingPortEdit, FString::FromInt(Camera.SignallingPort)))
		];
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
			return FText::FromString(Settings.bShowIcons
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
				FCesiumDISMainMenuSettings::MovementModeDisplayText(Settings.MovementMode) + TEXT("  ›"));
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
				BuildEditableValue(IconDistanceEdit, FString::SanitizeFloat(Settings.IconDistanceThresholdMeters)))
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
	Invalidate(EInvalidateWidgetReason::Layout | EInvalidateWidgetReason::Paint);  // 触发重新布局和重绘
	return FReply::Handled();
}

// 图标开关切换回调
FReply SCesiumDISMainMenu::OnToggleIcons()
{
	Settings.bShowIcons = !Settings.bShowIcons;  // 切换图标显示状态
	Invalidate(EInvalidateWidgetReason::Paint);   // 触发重绘
	return FReply::Handled();
}

// 运动模式循环切换回调
FReply SCesiumDISMainMenu::OnCycleMovement()
{
	Settings.MovementMode = FCesiumDISMainMenuSettings::CycleMovementMode(Settings.MovementMode);  // 循环切换
	Invalidate(EInvalidateWidgetReason::Paint);  // 触发重绘
	return FReply::Handled();
}

// 确认按钮点击回调
FReply SCesiumDISMainMenu::OnConfirmClicked()
{
	// 从各编辑框中读取用户输入的值
	if (ListenAddressEdit.IsValid())
	{
		Settings.ListenAddress = ListenAddressEdit->GetText().ToString();
	}
	if (UDPPortEdit.IsValid())
	{
		Settings.UDPPort = FCString::Atoi(*UDPPortEdit->GetText().ToString());
	}
	if (ExerciseIDEdit.IsValid())
	{
		Settings.ExerciseID = FCString::Atoi(*ExerciseIDEdit->GetText().ToString());
	}
	if (TimeoutEdit.IsValid())
	{
		Settings.EntityTimeoutSeconds = FCString::Atof(*TimeoutEdit->GetText().ToString());
	}
	if (OrbitEdit.IsValid())
	{
		Settings.OrbitSensitivity = FCString::Atof(*OrbitEdit->GetText().ToString());
	}
	if (ZoomEdit.IsValid())
	{
		Settings.ZoomSensitivity = FCString::Atof(*ZoomEdit->GetText().ToString());
	}
	if (IconDistanceEdit.IsValid())
	{
		Settings.IconDistanceThresholdMeters = FCString::Atof(*IconDistanceEdit->GetText().ToString());
	}
	// 机载相机设置
	if (AircraftLocationXEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.X =
			FCString::Atof(*AircraftLocationXEdit->GetText().ToString());
	}
	if (AircraftLocationYEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.Y =
			FCString::Atof(*AircraftLocationYEdit->GetText().ToString());
	}
	if (AircraftLocationZEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeLocationMeters.Z =
			FCString::Atof(*AircraftLocationZEdit->GetText().ToString());
	}
	if (AircraftPitchEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Pitch =
			FCString::Atof(*AircraftPitchEdit->GetText().ToString());
	}
	if (AircraftYawEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Yaw =
			FCString::Atof(*AircraftYawEdit->GetText().ToString());
	}
	if (AircraftRollEdit.IsValid())
	{
		Settings.AircraftCamera.RelativeRotation.Roll =
			FCString::Atof(*AircraftRollEdit->GetText().ToString());
	}
	if (AircraftWidthEdit.IsValid())
	{
		Settings.AircraftCamera.Width = FCString::Atoi(*AircraftWidthEdit->GetText().ToString());
	}
	if (AircraftHeightEdit.IsValid())
	{
		Settings.AircraftCamera.Height = FCString::Atoi(*AircraftHeightEdit->GetText().ToString());
	}
	if (AircraftFrameRateEdit.IsValid())
	{
		Settings.AircraftCamera.FrameRate =
			FCString::Atoi(*AircraftFrameRateEdit->GetText().ToString());
	}
	if (AircraftFovEdit.IsValid())
	{
		Settings.AircraftCamera.HorizontalFovDegrees =
			FCString::Atof(*AircraftFovEdit->GetText().ToString());
	}
	if (AircraftBitrateEdit.IsValid())
	{
		Settings.AircraftCamera.BitrateKbps =
			FCString::Atoi(*AircraftBitrateEdit->GetText().ToString());
	}
	if (AircraftMaxActiveEdit.IsValid())
	{
		Settings.AircraftCamera.MaxActiveCameras =
			FCString::Atoi(*AircraftMaxActiveEdit->GetText().ToString());
	}
	if (AircraftMaxSubscribersEdit.IsValid())
	{
		Settings.AircraftCamera.MaxStreamSubscribers =
			FCString::Atoi(*AircraftMaxSubscribersEdit->GetText().ToString());
	}
	if (AircraftSignallingAddressEdit.IsValid())
	{
		Settings.AircraftCamera.SignallingAddress =
			AircraftSignallingAddressEdit->GetText().ToString();
	}
	if (AircraftSignallingPortEdit.IsValid())
	{
		Settings.AircraftCamera.SignallingPort =
			FCString::Atoi(*AircraftSignallingPortEdit->GetText().ToString());
	}

	// 数据清理和校验
	Settings.AircraftCamera.Sanitize();  // 清理机载相机设置
	Settings.Sanitize();                  // 清理主菜单设置
	// 执行确认回调
	OnConfirm.ExecuteIfBound(Settings);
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
