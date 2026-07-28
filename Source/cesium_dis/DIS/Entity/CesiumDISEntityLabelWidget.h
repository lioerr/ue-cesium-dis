// 头文件保护宏，防止头文件被重复包含
#pragma once

// 包含虚幻引擎核心最小依赖头文件
#include "CoreMinimal.h"
// 包含用户控件基类头文件
#include "Blueprint/UserWidget.h"
// 包含生成的反射代码头文件
#include "CesiumDISEntityLabelWidget.generated.h"

// 前置声明：边框控件
class UBorder;
// 前置声明：文本块控件
class UTextBlock;

/** 标签边框内边距常量（水平方向，像素） */
constexpr float LabelPaddingH = 1.0f;
/** 标签边框内边距常量（垂直方向，像素） */
constexpr float LabelPaddingV = 1.0f;

/**
 * 3D 实体标签控件（纯 C++ UUserWidget）
 * 在实体上方显示标记文本，使用势力颜色的文字和半透明黑色背景
 * 自动调整大小以适应文本内容
 * 设计用于 UWidgetComponent 的 EWidgetSpace::Screen 模式
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISEntityLabelWidget : public UUserWidget
{
	// 生成反射代码宏
	GENERATED_BODY()

public:
	// 构造函数
	UCesiumDISEntityLabelWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/**
	 * 设置标签文本
	 * @param Text - 标签文本内容
	 */
	void SetLabelText(const FString& Text);

	/**
	 * 设置势力 ID（用于设置文本颜色）
	 * @param InForceID - 势力 ID（0-255）
	 */
	void SetForceID(uint8 InForceID);

	/** 返回基于当前文本内容和内边距的期望控件尺寸 */
	FVector2D GetDesiredLabelSize() const;

protected:
	// 重建控件
	virtual TSharedRef<SWidget> RebuildWidget() override;
	// 控件初始化
	virtual void NativeConstruct() override;

private:
	// 确保控件树已创建
	void EnsureWidgetTree();
	// 应用势力颜色
	void ApplyForceColor();

	// 背景边框控件
	UPROPERTY()
	TObjectPtr<UBorder> BackgroundBorder;

	// 标签文本块控件
	UPROPERTY()
	TObjectPtr<UTextBlock> LabelTextBlock;

	// 标签文本内容
	FString LabelText;
	// 原始势力 ID
	uint8 ForceIDRaw = 0;
};
