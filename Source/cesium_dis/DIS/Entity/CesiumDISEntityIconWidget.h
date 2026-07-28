// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含用户控件基类头文件
#include "Blueprint/UserWidget.h"
// 包含生成的反射代码头文件
#include "CesiumDISEntityIconWidget.generated.h"

// 前置声明：图片控件
class UImage;
// 前置声明：边框控件
class UBorder;
// 前置声明：2D 纹理
class UTexture2D;

/** 屏幕空间远距实体图标控件（使用导入的 SVG 或 PNG 纹理） */
UCLASS()
class CESIUM_DIS_API UCesiumDISEntityIconWidget : public UUserWidget
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	UCesiumDISEntityIconWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/**
	 * 设置图标纹理
	 * @param Texture - 图标纹理资源
	 */
	void SetIconTexture(UTexture2D* Texture);

	/**
	 * 设置势力 ID（用于设置图标颜色）
	 * @param InForceID - 势力 ID（0-255）
	 */
	void SetForceID(uint8 InForceID);

	// 获取期望的图标尺寸
	FVector2D GetDesiredIconSize() const { return FVector2D(32.0f, 32.0f); }

protected:
	// 重建控件
	virtual TSharedRef<SWidget> RebuildWidget() override;
	// 控件初始化
	virtual void NativeConstruct() override;

private:
	// 确保控件树已创建
	void EnsureWidgetTree();
	// 应用外观（颜色等）
	void ApplyAppearance();

	// 背景边框控件
	UPROPERTY()
	TObjectPtr<UBorder> BackgroundBorder;

	// 图标图片控件
	UPROPERTY()
	TObjectPtr<UImage> IconImage;

	// 图标纹理资源
	UPROPERTY()
	TObjectPtr<UTexture2D> IconTexture;

	// 原始势力 ID
	uint8 ForceIDRaw = 0;
};
