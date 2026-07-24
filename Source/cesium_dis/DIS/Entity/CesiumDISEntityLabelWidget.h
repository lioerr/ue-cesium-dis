#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CesiumDISEntityLabelWidget.generated.h"

class UBorder;
class UTextBlock;

/** Padding applied to the label border (left, top, right, bottom). */
constexpr float LabelPaddingH = 1.0f;
constexpr float LabelPaddingV = 1.0f;

/**
 * Pure C++ UUserWidget for 3D entity labels.
 * Displays entity marking text with faction-colored text on a semi-transparent black background.
 * Auto-sizes to fit text content. Designed for use with UWidgetComponent in EWidgetSpace::Screen mode.
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISEntityLabelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCesiumDISEntityLabelWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void SetLabelText(const FString& Text);
	void SetForceID(uint8 InForceID);

	/** Returns the desired widget size based on current text content and padding. */
	FVector2D GetDesiredLabelSize() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void EnsureWidgetTree();
	void ApplyForceColor();

	UPROPERTY()
	TObjectPtr<UBorder> BackgroundBorder;

	UPROPERTY()
	TObjectPtr<UTextBlock> LabelTextBlock;

	FString LabelText;
	uint8 ForceIDRaw = 0;
};
