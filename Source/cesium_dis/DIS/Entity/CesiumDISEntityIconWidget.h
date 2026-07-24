#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CesiumDISEntityIconWidget.generated.h"

class UImage;
class UBorder;
class UTexture2D;

/** Screen-space distant entity icon (Texture2D from imported SVG or PNG). */
UCLASS()
class CESIUM_DIS_API UCesiumDISEntityIconWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCesiumDISEntityIconWidget(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void SetIconTexture(UTexture2D* Texture);
	void SetForceID(uint8 InForceID);

	FVector2D GetDesiredIconSize() const { return FVector2D(32.0f, 32.0f); }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void EnsureWidgetTree();
	void ApplyAppearance();

	UPROPERTY()
	TObjectPtr<UBorder> BackgroundBorder;

	UPROPERTY()
	TObjectPtr<UImage> IconImage;

	UPROPERTY()
	TObjectPtr<UTexture2D> IconTexture;

	uint8 ForceIDRaw = 0;
};
