// 包含对应的头文件
#include "CesiumDISEntityLabelWidget.h"
// 包含 DIS 样式头文件
#include "CesiumDISStyle.h"
// 包含边框控件头文件
#include "Components/Border.h"
// 包含文本块控件头文件
#include "Components/TextBlock.h"
// 包含控件树头文件
#include "Blueprint/WidgetTree.h"
// 包含字体测量头文件
#include "Fonts/FontMeasure.h"
// 包含 Slate 应用头文件
#include "Framework/Application/SlateApplication.h"

// 构造函数
UCesiumDISEntityLabelWidget::UCesiumDISEntityLabelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

// 重建控件
TSharedRef<SWidget> UCesiumDISEntityLabelWidget::RebuildWidget()
{
	// 在 Super 之前构建 UMG 控件树，确保首次 Slate 处理时已有根控件
	// 如果仅在 NativeConstruct 中构建，控件会保持空白直到重建
	EnsureWidgetTree();
	return Super::RebuildWidget();
}

// 控件初始化
void UCesiumDISEntityLabelWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTree();  // 确保控件树已创建
	if (LabelTextBlock)
	{
		LabelTextBlock->SetText(FText::FromString(LabelText));  // 设置文本
	}
	ApplyForceColor();  // 应用势力颜色
}

// 确保控件树已创建
void UCesiumDISEntityLabelWidget::EnsureWidgetTree()
{
	// 如果控件树不存在则创建
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("LabelWidgetTree"));
	}

	// 如果控件已存在且已设置根控件，则跳过
	if (BackgroundBorder && LabelTextBlock && WidgetTree->RootWidget == BackgroundBorder)
	{
		return;
	}

	// 创建背景边框
	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BackgroundBorder"));
	BackgroundBorder->SetPadding(FMargin(LabelPaddingH, LabelPaddingV, LabelPaddingH, LabelPaddingV));  // 内边距
	BackgroundBorder->SetHorizontalAlignment(HAlign_Fill);   // 水平填充
	BackgroundBorder->SetVerticalAlignment(VAlign_Fill);     // 垂直填充
	BackgroundBorder->Background.DrawAs = ESlateBrushDrawType::NoDrawType;  // 不绘制背景画刷
	BackgroundBorder->Background.Margin = FMargin(0.0f);     // 无边距

	// 创建文本块
	LabelTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LabelTextBlock"));
	LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::White);                    // 白色文字
	LabelTextBlock->SetFont(FSlateFontInfo(FCoreStyle::GetDefaultFont(), 12, FName("Bold")));  // 粗体12号字
	LabelTextBlock->SetJustification(ETextJustify::Center);                       // 居中对齐
	LabelTextBlock->SetAutoWrapText(false);                                       // 不自动换行
	LabelTextBlock->SetShadowOffset(FVector2D(2.0f, 2.0f));                      // 阴影偏移
	LabelTextBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.9f));  // 黑色阴影
	LabelTextBlock->SetText(FText::FromString(LabelText));                        // 设置文本

	// 将文本块添加到边框中
	BackgroundBorder->AddChild(LabelTextBlock);
	// 设置根控件
	WidgetTree->RootWidget = BackgroundBorder;
	// 应用势力颜色
	ApplyForceColor();
}

// 设置标签文本
void UCesiumDISEntityLabelWidget::SetLabelText(const FString& Text)
{
	LabelText = Text;
	if (LabelTextBlock)
	{
		LabelTextBlock->SetText(FText::FromString(Text));
	}
}

// 设置势力 ID
void UCesiumDISEntityLabelWidget::SetForceID(uint8 InForceID)
{
	ForceIDRaw = InForceID;
	ApplyForceColor();  // 应用势力颜色
}

// 应用势力颜色
void UCesiumDISEntityLabelWidget::ApplyForceColor()
{
	if (!LabelTextBlock)
	{
		return;
	}
	// 根据势力 ID 设置文字颜色
	LabelTextBlock->SetColorAndOpacity(CesiumDISStyle::GetForceTextColor(ForceIDRaw));
}

// 获取期望的标签尺寸
FVector2D UCesiumDISEntityLabelWidget::GetDesiredLabelSize() const
{
	// 使用粗体12号字体
	const FSlateFontInfo FontInfo = FCoreStyle::GetDefaultFontStyle("Bold", 12);

	// 默认文本尺寸
	FVector2D TextSize(60.0f, 14.0f);

	// 使用字体测量服务计算实际文本尺寸
	if (FSlateApplication::IsInitialized())
	{
		TSharedPtr<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		if (FontMeasure.IsValid())
		{
			TextSize = FontMeasure->Measure(FStringView(*LabelText), FontInfo);
		}
	}

	// 计算最终尺寸（文本尺寸 + 内边距），限制在合理范围内
	const float DesiredWidth = FMath::Clamp(TextSize.X + LabelPaddingH * 2.0f, 10.0f, 400.0f);  // 宽度10~400
	const float DesiredHeight = FMath::Max(TextSize.Y + LabelPaddingV * 2.0f, 12.0f);            // 高度至少12

	return FVector2D(DesiredWidth, DesiredHeight);
}
