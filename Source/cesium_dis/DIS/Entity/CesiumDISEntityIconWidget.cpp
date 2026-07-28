// 包含对应的头文件
#include "CesiumDISEntityIconWidget.h"

// 包含 DIS 样式头文件
#include "CesiumDISStyle.h"
// 包含控件树头文件
#include "Blueprint/WidgetTree.h"
// 包含边框控件头文件
#include "Components/Border.h"
// 包含图片控件头文件
#include "Components/Image.h"
// 包含 2D 纹理头文件
#include "Engine/Texture2D.h"

// 构造函数
UCesiumDISEntityIconWidget::UCesiumDISEntityIconWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

// 重建控件
TSharedRef<SWidget> UCesiumDISEntityIconWidget::RebuildWidget()
{
	EnsureWidgetTree();  // 确保控件树已创建
	return Super::RebuildWidget();
}

// 控件初始化
void UCesiumDISEntityIconWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureWidgetTree();   // 确保控件树已创建
	ApplyAppearance();    // 应用外观
}

// 确保控件树已创建
void UCesiumDISEntityIconWidget::EnsureWidgetTree()
{
	// 如果控件树不存在则创建
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("IconWidgetTree"));
	}

	// 如果控件已存在且已设置根控件，则跳过
	if (BackgroundBorder && IconImage && WidgetTree->RootWidget == BackgroundBorder)
	{
		return;
	}

	// 创建背景边框
	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("IconBackground"));
	BackgroundBorder->SetPadding(FMargin(2.0f));                   // 内边距2像素
	BackgroundBorder->SetHorizontalAlignment(HAlign_Fill);          // 水平填充
	BackgroundBorder->SetVerticalAlignment(VAlign_Fill);            // 垂直填充

	// 创建图标图片
	IconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("IconImage"));
	IconImage->SetDesiredSizeOverride(FVector2D(28.0f, 28.0f));    // 期望尺寸28x28像素

	// 将图片添加到边框中
	BackgroundBorder->AddChild(IconImage);
	// 设置根控件
	WidgetTree->RootWidget = BackgroundBorder;
	// 应用外观
	ApplyAppearance();
}

// 设置图标纹理
void UCesiumDISEntityIconWidget::SetIconTexture(UTexture2D* Texture)
{
	IconTexture = Texture;
	ApplyAppearance();  // 更新外观
}

// 设置势力 ID
void UCesiumDISEntityIconWidget::SetForceID(uint8 InForceID)
{
	ForceIDRaw = InForceID;
	ApplyAppearance();  // 更新外观
}

// 应用外观（背景色和图标颜色）
void UCesiumDISEntityIconWidget::ApplyAppearance()
{
	// 检查控件是否就绪
	if (!BackgroundBorder || !IconImage)
	{
		return;
	}

	// 获取势力文字颜色
	const FLinearColor ForceColor = CesiumDISStyle::GetForceTextColor(ForceIDRaw);
	// 设置半透明黑色背景
	BackgroundBorder->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.55f));

	if (IconTexture)
	{
		// 如果有图标纹理，使用纹理并叠加势力颜色
		IconImage->SetBrushFromTexture(IconTexture, true);
		IconImage->SetColorAndOpacity(ForceColor);
		IconImage->SetVisibility(ESlateVisibility::Visible);
	}
	else
	{
		// 如果没有纹理，使用纯色方块作为图标
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;       // 矩形绘制
		Brush.TintColor = FSlateColor(ForceColor);     // 势力颜色
		Brush.ImageSize = FVector2D(28.0f, 28.0f);     // 尺寸
		IconImage->SetBrush(Brush);
		IconImage->SetVisibility(ESlateVisibility::Visible);
	}
}
