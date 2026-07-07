#pragma once

// Legacy prototype retained for existing maps. Prefer ACesiumDISEntityActor for GRILL-led dead reckoning and Cesium visualization.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDUMasterInclude.h"
#include "DISSmoothEntityActor.generated.h"

class UCesiumGlobeAnchorComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(BlueprintType)
class CESIUM_DIS_API ADISSmoothEntityActor : public AActor
{
	GENERATED_BODY()

public:
	ADISSmoothEntityActor();

	virtual void Tick(float DeltaTime) override;

	void InitializeFromPdu(const FEntityStatePDU& Pdu);
	void ApplyEntityStateUpdate(const FEntityStatePDU& Pdu);

	UFUNCTION(BlueprintPure, Category = "DIS")
	const FEntityID& GetEntityID() const { return EntityID; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS Smoothing", meta = (ClampMin = "0.0"))
	float PositionInterpSpeed = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS Smoothing", meta = (ClampMin = "0.0"))
	float RotationInterpSpeed = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DIS Smoothing", meta = (ClampMin = "0.0"))
	float MaxPredictionSeconds = 0.35f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UTextRenderComponent* Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UCesiumGlobeAnchorComponent* GlobeAnchor;

private:
	static FQuat MakeEastSouthUpRotation(const FEntityStatePDU& Pdu);
	void UpdateVisuals();
	FColor GetForceColor() const;

	FEntityID EntityID;
	FString Marking;
	EForceID ForceID = EForceID::Other;
	FVector DisplayEcef = FVector::ZeroVector;
	FVector LastPacketEcef = FVector::ZeroVector;
	FVector LastVelocity = FVector::ZeroVector;
	FQuat DisplayRotation = FQuat::Identity;
	FQuat TargetRotation = FQuat::Identity;
	float LastPacketWorldTime = 0.0f;
	bool bHasState = false;
};
