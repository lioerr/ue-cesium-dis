# 实体视觉映射补全 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 补全第二阶段实体视觉映射，使不同 DIS EntityType 能正确显示对应的 StaticMesh 或 SkeletalMesh 模型。

**Architecture:** 移除 `ActorClass` 和 `RuntimeGlbPath` 死字段，在映射结构和 Actor 中新增 SkeletalMesh 支持。采用双组件方案：Actor 同时挂载 `UStaticMeshComponent` 和 `USkeletalMeshComponent`，根据映射类型激活对应组件。默认目录从 5 条扩展到 12 条，覆盖所有已知 EntityType 的可用资产。

**Tech Stack:** Unreal Engine 5 C++, GRILL DIS Plugin (DISRuntime), Cesium for Unreal, Slate UI, Unreal Automation Tests

---

## File Structure

| 文件 | 操作 | 职责 |
| --- | --- | --- |
| `Source/cesium_dis/DIS/CesiumDISVisualProfile.h` | 修改 | 移除 RuntimeGlbPath，新增 SkeletalMesh 字段 |
| `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h` | 修改 | 移除 ActorClass/RuntimeGlbPath，新增 SkeletalMesh 字段 |
| `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp` | 修改 | 更新 ResolveFromMappings 和 ValidateMappings |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.h` | 修改 | 新增 SkeletalMeshComponent 声明 |
| `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp` | 修改 | 新增组件创建和 ApplyVisualProfile 双组件逻辑 |
| `Source/cesium_dis/DIS/CesiumDISEntityCatalog.h` | 修改 | 无接口变更 |
| `Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp` | 修改 | 移除 MakeActorMapping，新增 MakeSkeletalMeshMapping，扩展默认目录到 12 条 |
| `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp` | 修改 | 更新测试覆盖 SkeletalMesh |
| `Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp` | 修改 | 更新测试覆盖 12 条映射 |

---

## Task 1: 更新 FCesiumDISVisualProfile 结构

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISVisualProfile.h`

- [ ] **Step 1: 修改 FCesiumDISVisualProfile 结构体**

将 `Source/cesium_dis/DIS/CesiumDISVisualProfile.h` 中的 `FCesiumDISVisualProfile` 结构体做以下变更：

移除 `RuntimeGlbPath` 字段，新增 `SkeletalMesh` 字段。需要在文件顶部添加 `#include "Engine/SkeletalMesh.h"` 前向声明或包含。

变更后的完整文件内容：

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "PDUMasterInclude.h"
#include "CesiumDISVisualProfile.generated.h"

UENUM(BlueprintType)
enum class ECesiumDISMovementMode : uint8
{
	RawPDU UMETA(DisplayName = "Raw PDU"),
	DeadReckoning UMETA(DisplayName = "Dead Reckoning"),
	DeadReckoningSmoothed UMETA(DisplayName = "Dead Reckoning Smoothed")
};

USTRUCT(BlueprintType)
struct FCesiumDISVisualProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FString Marking = TEXT("*");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityTypeFilter;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<UStaticMesh> StaticMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TObjectPtr<USkeletalMesh> SkeletalMesh = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	bool bOverrideForceColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (EditCondition = "bOverrideForceColor"))
	FColor ForceColorOverride = FColor::White;

	static bool IsDefaultEntityType(const FEntityType& EntityType)
	{
		return EntityType.EntityKind == 0
			&& EntityType.Domain == 0
			&& EntityType.Country == 0
			&& EntityType.Category == 0
			&& EntityType.Subcategory == 0
			&& EntityType.Specific == 0
			&& EntityType.Extra == 0;
	}

	bool Matches(const FEntityStatePDU& Pdu) const
	{
		const FString TrimmedMarking = Pdu.Marking.TrimStartAndEnd();
		const bool bMarkingMatches = Marking == TEXT("*") || Marking.Equals(TrimmedMarking, ESearchCase::IgnoreCase);
		const bool bEntityTypeMatches = IsDefaultEntityType(EntityTypeFilter) || EntityTypeFilter == Pdu.EntityType;
		return bMarkingMatches && bEntityTypeMatches;
	}
};
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISVisualProfile.h
git commit -m "refactor: remove RuntimeGlbPath, add SkeletalMesh to VisualProfile"
```

---

## Task 2: 更新 FCesiumDISEntityTypeVisualMapping 结构

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h`

- [ ] **Step 1: 修改 FCesiumDISEntityTypeVisualMapping 结构体**

移除 `ActorClass` 和 `RuntimeGlbPath` 字段，新增 `SkeletalMesh` 字段。移除 `class ACesiumDISEntityActor` 前向声明（不再需要）。

变更后的完整文件内容：

```cpp
#pragma once

#include "CoreMinimal.h"
#include "CesiumDISVisualProfile.h"
#include "Engine/DeveloperSettings.h"
#include "Engine/SkeletalMesh.h"
#include "CesiumDISEntityVisualSettings.generated.h"

USTRUCT(BlueprintType)
struct FCesiumDISEntityTypeVisualMapping
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FEntityType EntityType;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual", meta = (ClampMin = "0.001"))
	float Scale = 1.0f;

	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Cesium DIS|Visual")
	FVector LabelOffset = FVector(0.0, 0.0, 220.0);
};

UCLASS(Config = Game, DefaultConfig, BlueprintType, meta = (DisplayName = "Cesium DIS Entity Visuals"))
class CESIUM_DIS_API UCesiumDISEntityVisualSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	bool bUseDefaultEntityCatalog = true;

	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cesium DIS|Visual")
	TArray<FCesiumDISEntityTypeVisualMapping> EntityTypeMappings;

	UFUNCTION(BlueprintPure, Category = "Cesium DIS|Visual")
	static bool ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile);

	static void ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings);

	bool ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const;
};
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.h
git commit -m "refactor: remove ActorClass/RuntimeGlbPath, add SkeletalMesh to VisualMapping"
```

---

## Task 3: 更新 ResolveFromMappings 和 ValidateMappings 实现

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp`

- [ ] **Step 1: 更新 ResolveFromMappings 加载 SkeletalMesh**

在 `ResolveFromMappings` 函数中，匹配到映射后同时加载 StaticMesh 和 SkeletalMesh。

变更后的完整文件内容：

```cpp
#include "CesiumDISEntityVisualSettings.h"

#include "CesiumDISEntityCatalog.h"
#include "Misc/PackageName.h"

namespace
{
bool DoesSoftObjectPackageExist(const FSoftObjectPath& ObjectPath)
{
	return ObjectPath.IsValid() && FPackageName::DoesPackageExist(ObjectPath.GetLongPackageName());
}
}

bool UCesiumDISEntityVisualSettings::ResolveFromMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile)
{
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		if (Mapping.EntityType == Pdu.EntityType)
		{
			OutProfile.Marking = TEXT("*");
			OutProfile.EntityTypeFilter = Mapping.EntityType;
			OutProfile.StaticMesh = Mapping.StaticMesh.LoadSynchronous();
			OutProfile.SkeletalMesh = Mapping.SkeletalMesh.LoadSynchronous();
			OutProfile.Scale = Mapping.Scale;
			OutProfile.LabelOffset = Mapping.LabelOffset;
			return true;
		}
	}

	return false;
}

bool UCesiumDISEntityVisualSettings::ResolveVisualProfile(const FEntityStatePDU& Pdu, FCesiumDISVisualProfile& OutProfile) const
{
	if (ResolveFromMappings(EntityTypeMappings, Pdu, OutProfile))
	{
		return true;
	}

	return bUseDefaultEntityCatalog && ResolveFromMappings(FCesiumDISEntityCatalog::MakeDefaultMappings(), Pdu, OutProfile);
}

void UCesiumDISEntityVisualSettings::ValidateMappings(const TArray<FCesiumDISEntityTypeVisualMapping>& Mappings, TArray<FString>& OutWarnings)
{
	TSet<FString> SeenEntityTypes;
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const FString EntityTypeKey = Mapping.EntityType.ToString();
		if (SeenEntityTypes.Contains(EntityTypeKey))
		{
			OutWarnings.Add(FString::Printf(TEXT("Duplicate EntityType visual mapping: %s"), *EntityTypeKey));
		}
		SeenEntityTypes.Add(EntityTypeKey);

		if (Mapping.StaticMesh.IsNull() && Mapping.SkeletalMesh.IsNull())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has no static or skeletal mesh: %s"), *EntityTypeKey));
		}

		const FSoftObjectPath StaticMeshPath = Mapping.StaticMesh.ToSoftObjectPath();
		if (!Mapping.StaticMesh.IsNull() && !StaticMeshPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid static mesh path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.StaticMesh.IsNull() && !DoesSoftObjectPackageExist(StaticMeshPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved static mesh: %s -> %s"), *EntityTypeKey, *Mapping.StaticMesh.ToString()));
		}

		const FSoftObjectPath SkeletalMeshPath = Mapping.SkeletalMesh.ToSoftObjectPath();
		if (!Mapping.SkeletalMesh.IsNull() && !SkeletalMeshPath.IsValid())
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has invalid skeletal mesh path: %s"), *EntityTypeKey));
		}
		else if (!Mapping.SkeletalMesh.IsNull() && !DoesSoftObjectPackageExist(SkeletalMeshPath))
		{
			OutWarnings.Add(FString::Printf(TEXT("Visual mapping has unresolved skeletal mesh: %s -> %s"), *EntityTypeKey, *Mapping.SkeletalMesh.ToString()));
		}
	}
}
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityVisualSettings.cpp
git commit -m "feat: load SkeletalMesh in ResolveFromMappings, update ValidateMappings"
```

---

## Task 4: 更新 ACesiumDISEntityActor 支持双 Mesh 组件

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.h`
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityActor.cpp`

- [ ] **Step 1: 在头文件中新增 SkeletalMesh 组件声明**

在 `CesiumDISEntityActor.h` 中，添加 `#include "Components/SkeletalMeshComponent.h"` 到 include 区域（实际上只需要前向声明 `class USkeletalMeshComponent`，因为头文件中用 `TObjectPtr` 指针）。

在现有 `Mesh` 组件声明之后，添加 `SkeletalMesh` 组件声明。

在头文件的 `protected` 组件区域，在 `TObjectPtr<UStaticMeshComponent> Mesh;` 之后添加：

```cpp
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;
```

需要在前向声明区域添加 `class USkeletalMeshComponent;`。

具体操作：在 `CesiumDISEntityActor.h` 的前向声明区（`class UStaticMeshComponent;` 之后），添加：

```cpp
class USkeletalMeshComponent;
```

在 `protected` 组件区，`Mesh` 声明之后添加 `SkeletalMesh` 声明。最终该区域应为：

```cpp
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumGlobeAnchorComponent> GlobeAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISReceiveComponent> ReceiveComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCesiumDISTrailComponent> TrailComponent;
```

- [ ] **Step 2: 在 cpp 中创建 SkeletalMesh 组件并更新 ApplyVisualProfile**

在 `CesiumDISEntityActor.cpp` 中：

1. 添加 `#include "Components/SkeletalMeshComponent.h"` 到 include 区域
2. 在构造函数中创建 SkeletalMesh 组件
3. 重写 `ApplyVisualProfile()` 实现双组件切换

构造函数中，在 `Mesh` 创建之后、`Label` 创建之前，添加 SkeletalMesh 组件创建：

```cpp
	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(Root);
	SkeletalMesh->SetVisibility(false);
```

`ApplyVisualProfile()` 替换为：

```cpp
void ACesiumDISEntityActor::ApplyVisualProfile()
{
	const bool bHasStatic = VisualProfile.StaticMesh != nullptr;
	const bool bHasSkeletal = VisualProfile.SkeletalMesh != nullptr;

	if (bHasStatic && Mesh)
	{
		Mesh->SetStaticMesh(VisualProfile.StaticMesh);
		Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else if (bHasSkeletal && SkeletalMesh)
	{
		SkeletalMesh->SetSkeletalMeshAsset(VisualProfile.SkeletalMesh);
		SkeletalMesh->SetVisibility(true);
		if (Mesh) Mesh->SetVisibility(false);
		bUsingFallbackVisual = false;
	}
	else
	{
		if (Mesh) Mesh->SetVisibility(true);
		if (SkeletalMesh) SkeletalMesh->SetVisibility(false);
		bUsingFallbackVisual = true;
	}

	if (Mesh)
	{
		Mesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
	}

	if (SkeletalMesh)
	{
		SkeletalMesh->SetRelativeScale3D(FVector(VisualProfile.Scale));
	}

	if (Label)
	{
		Label->SetRelativeLocation(VisualProfile.LabelOffset);
	}
}
```

- [ ] **Step 3: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityActor.h Source/cesium_dis/DIS/CesiumDISEntityActor.cpp
git commit -m "feat: add SkeletalMeshComponent to EntityActor, dual-mesh switching in ApplyVisualProfile"
```

---

## Task 5: 更新默认目录填充 12 条映射

**Files:**
- Modify: `Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp`

- [ ] **Step 1: 替换 CesiumDISEntityCatalog.cpp 完整内容**

移除 `MakeActorMapping` 函数，新增 `MakeSkeletalMeshMapping` 函数，将 `MakeDefaultMappings()` 从 5 条扩展到 12 条。

变更后的完整文件内容：

```cpp
#include "CesiumDISEntityCatalog.h"

namespace
{
FEntityType MakeEntityType(uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory, uint8 Specific = 0, uint8 Extra = 0)
{
	FEntityType EntityType;
	EntityType.EntityKind = Kind;
	EntityType.Domain = Domain;
	EntityType.Country = Country;
	EntityType.Category = Category;
	EntityType.Subcategory = Subcategory;
	EntityType.Specific = Specific;
	EntityType.Extra = Extra;
	return EntityType;
}

FCesiumDISEntityTypeVisualMapping MakeStaticMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}

FCesiumDISEntityTypeVisualMapping MakeSkeletalMeshMapping(const FEntityType& EntityType, const TCHAR* MeshPath, float Scale, const FVector& LabelOffset)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType = EntityType;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(MeshPath));
	Mapping.Scale = Scale;
	Mapping.LabelOffset = LabelOffset;
	return Mapping;
}
}

TArray<FCesiumDISEntityTypeVisualMapping> FCesiumDISEntityCatalog::MakeDefaultMappings()
{
	TArray<FCesiumDISEntityTypeVisualMapping> Mappings;

	// Air entities (LabelOffset Z = 420 for aircraft)
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 2, 4), TEXT("/Game/Aircrafts/A10/Meshes/Warthog.Warthog"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 20, 1, 4), TEXT("/Game/Aircrafts/AH64/SK_West_Heli_AH64D.SK_West_Heli_AH64D"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 1), TEXT("/Game/Aircrafts/C130/Meshes/SM_DFA_Models_Gunship1.SM_DFA_Models_Gunship1"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 2, 225, 4, 9), TEXT("/Game/Aircrafts/C17/C-17.C-17"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 5), TEXT("/Game/Aircrafts/F15C/Meshes/sk_F15c.sk_F15c"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 3), TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 1, 9, 3), TEXT("/Game/Aircrafts/F18/SK_West_Fighter_F18C.SK_West_Fighter_F18C"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 2), TEXT("/Game/Aircrafts/Mig29/meshes/sk_Jet.sk_Jet"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 225, 50, 34), TEXT("/Game/Aircrafts/MQ9/SkeletalMeshes/MQ9.MQ9"), 1.0f, FVector(0.0, 0.0, 420.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(1, 2, 222, 1, 20), TEXT("/Game/Aircrafts/SU33/Meshes/SK_SU_33_D_Flanker.SK_SU_33_D_Flanker"), 1.0f, FVector(0.0, 0.0, 420.0)));

	// Ground entities (LabelOffset Z = 300 for ground vehicles)
	Mappings.Add(MakeStaticMeshMapping(MakeEntityType(1, 1, 222, 28, 6, 2), TEXT("/Game/GroundUnits/SA-6/SA-6.SA-6"), 1.0f, FVector(0.0, 0.0, 300.0)));
	Mappings.Add(MakeSkeletalMeshMapping(MakeEntityType(3, 1, 225, 4, 0), TEXT("/Game/GroundUnits/M-1973/Meshes/SK_East_SPG_2S3Akatsia.SK_East_SPG_2S3Akatsia"), 1.0f, FVector(0.0, 0.0, 300.0)));

	return Mappings;
}
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/DIS/CesiumDISEntityCatalog.cpp
git commit -m "feat: expand default entity catalog to 12 mappings with SkeletalMesh support"
```

---

## Task 6: 更新 VisualSettings 测试

**Files:**
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp`

- [ ] **Step 1: 替换测试文件完整内容**

更新现有测试以覆盖 SkeletalMesh 解析和校验，移除 ActorClass/RuntimeGlbPath 相关测试。

变更后的完整文件内容：

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityVisualSettings.h"
#include "DIS/CesiumDISVisualProfile.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISVisualProfileMatchingTest, "cesium_dis.DIS.VisualProfile.Matching", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISVisualProfileMatchingTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("F16-DEMO");
	Pdu.EntityType.EntityKind = 1;
	Pdu.EntityType.Domain = 2;
	Pdu.EntityType.Country = 225;
	Pdu.EntityType.Category = 1;
	Pdu.EntityType.Subcategory = 3;

	FCesiumDISVisualProfile WildcardProfile;
	WildcardProfile.Marking = TEXT("*");
	TestTrue(TEXT("Wildcard marking and default EntityType match"), WildcardProfile.Matches(Pdu));

	FCesiumDISVisualProfile EntityTypeProfile;
	EntityTypeProfile.Marking = TEXT("*");
	EntityTypeProfile.EntityTypeFilter = Pdu.EntityType;
	TestTrue(TEXT("Exact EntityType matches"), EntityTypeProfile.Matches(Pdu));

	EntityTypeProfile.EntityTypeFilter.Subcategory = 4;
	TestFalse(TEXT("Different EntityType does not match"), EntityTypeProfile.Matches(Pdu));

	FCesiumDISVisualProfile MarkingProfile;
	MarkingProfile.Marking = TEXT("f16-demo");
	TestTrue(TEXT("Marking match is case insensitive"), MarkingProfile.Matches(Pdu));

	FCesiumDISVisualProfile SpecificMarkingDefaultEntity;
	SpecificMarkingDefaultEntity.Marking = TEXT("F16-DEMO");
	TestTrue(TEXT("Specific marking with default EntityType matches by marking"), SpecificMarkingDefaultEntity.Matches(Pdu));

	SpecificMarkingDefaultEntity.Marking = TEXT("OTHER");
	TestFalse(TEXT("Different marking with default EntityType does not match"), SpecificMarkingDefaultEntity.Matches(Pdu));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsResolveTest, "cesium_dis.DIS.VisualSettings.Resolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.Scale = 2.5f;
	Mapping.LabelOffset = FVector(0.0, 0.0, 500.0);

	FEntityStatePDU Pdu;
	Pdu.Marking = TEXT("VIPER-1");
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Exact EntityType mapping resolves"), bMatched);
	TestEqual(TEXT("Scale copied to profile"), Profile.Scale, 2.5f);
	TestEqual(TEXT("Label offset copied to profile"), Profile.LabelOffset, FVector(0.0, 0.0, 500.0));

	Pdu.EntityType.Subcategory = 99;
	TestFalse(TEXT("Unmatched EntityType returns false"), UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsSkeletalResolveTest, "cesium_dis.DIS.VisualSettings.SkeletalResolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsSkeletalResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet")));

	FEntityStatePDU Pdu;
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Skeletal mesh mapping resolves"), bMatched);
	TestNotNull(TEXT("SkeletalMesh loaded into profile"), Profile.SkeletalMesh);
	TestNull(TEXT("StaticMesh is null when only skeletal is set"), Profile.StaticMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsBothMeshResolveTest, "cesium_dis.DIS.VisualSettings.BothMeshResolve", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsBothMeshResolveTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.EntityType.Country = 225;
	Mapping.EntityType.Category = 1;
	Mapping.EntityType.Subcategory = 3;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Aircrafts/F16/meshes/sk_Jet.sk_Jet")));

	FEntityStatePDU Pdu;
	Pdu.EntityType = Mapping.EntityType;

	FCesiumDISVisualProfile Profile;
	const bool bMatched = UCesiumDISEntityVisualSettings::ResolveFromMappings({ Mapping }, Pdu, Profile);
	TestTrue(TEXT("Both mesh mapping resolves"), bMatched);
	TestNotNull(TEXT("StaticMesh loaded into profile"), Profile.StaticMesh);
	TestNotNull(TEXT("SkeletalMesh loaded into profile"), Profile.SkeletalMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsValidationTest, "cesium_dis.DIS.VisualSettings.Validation", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsValidationTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping First;
	First.EntityType.EntityKind = 1;
	First.EntityType.Domain = 2;
	First.EntityType.Country = 225;
	First.EntityType.Category = 1;

	FCesiumDISEntityTypeVisualMapping Duplicate = First;
	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ First, Duplicate }, Warnings);

	TestTrue(TEXT("Duplicate EntityType mapping emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("Duplicate EntityType"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsMissingSoftReferenceTest, "cesium_dis.DIS.VisualSettings.MissingSoftReference", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsMissingSoftReferenceTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.StaticMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/DoesNotExist/MissingMesh.MissingMesh")));

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Missing soft static mesh reference emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("unresolved static mesh"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsMissingSkeletalSoftReferenceTest, "cesium_dis.DIS.VisualSettings.MissingSkeletalSoftReference", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsMissingSkeletalSoftReferenceTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;
	Mapping.SkeletalMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/DoesNotExist/MissingSkelMesh.MissingSkelMesh")));

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Missing soft skeletal mesh reference emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("unresolved skeletal mesh"));
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityVisualSettingsNoMeshWarningTest, "cesium_dis.DIS.VisualSettings.NoMeshWarning", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityVisualSettingsNoMeshWarningTest::RunTest(const FString& Parameters)
{
	FCesiumDISEntityTypeVisualMapping Mapping;
	Mapping.EntityType.EntityKind = 1;
	Mapping.EntityType.Domain = 2;

	TArray<FString> Warnings;
	UCesiumDISEntityVisualSettings::ValidateMappings({ Mapping }, Warnings);

	TestTrue(TEXT("Mapping with no mesh emits warning"), Warnings.ContainsByPredicate([](const FString& Warning)
	{
		return Warning.Contains(TEXT("no static or skeletal mesh"));
	}));
	return true;
}

#endif
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/Private/Tests/CesiumDISEntityVisualSettingsTests.cpp
git commit -m "test: update VisualSettings tests for SkeletalMesh support"
```

---

## Task 7: 更新 EntityCatalog 测试

**Files:**
- Modify: `Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp`

- [ ] **Step 1: 替换测试文件完整内容**

更新测试以验证 12 条映射、无重复 EntityType、每条映射至少有一个 mesh、移除 Soldier 映射。

变更后的完整文件内容：

```cpp
#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISEntityCatalog.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogDefaultsTest, "cesium_dis.DIS.EntityCatalog.DefaultMappings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogDefaultsTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();
	TestEqual(TEXT("Default catalog contains 12 mappings"), Mappings.Num(), 12);

	auto ContainsType = [&Mappings](uint8 Kind, uint8 Domain, uint16 Country, uint8 Category, uint8 Subcategory, uint8 Specific = 0, uint8 Extra = 0) -> bool
	{
		return Mappings.ContainsByPredicate([&](const FCesiumDISEntityTypeVisualMapping& Mapping)
		{
			return Mapping.EntityType.EntityKind == Kind
				&& Mapping.EntityType.Domain == Domain
				&& Mapping.EntityType.Country == Country
				&& Mapping.EntityType.Category == Category
				&& Mapping.EntityType.Subcategory == Subcategory
				&& Mapping.EntityType.Specific == Specific
				&& Mapping.EntityType.Extra == Extra;
		});
	};

	TestTrue(TEXT("A10 EntityType exists"), ContainsType(1, 2, 225, 2, 4));
	TestTrue(TEXT("AH64 EntityType exists"), ContainsType(1, 2, 225, 20, 1, 4));
	TestTrue(TEXT("C130 EntityType exists"), ContainsType(1, 2, 225, 4, 1));
	TestTrue(TEXT("C17 EntityType exists"), ContainsType(1, 2, 225, 4, 9));
	TestTrue(TEXT("F15 EntityType exists"), ContainsType(1, 2, 225, 1, 5));
	TestTrue(TEXT("F16 EntityType exists"), ContainsType(1, 2, 225, 1, 3));
	TestTrue(TEXT("F18 EntityType exists"), ContainsType(1, 2, 225, 1, 9, 3));
	TestTrue(TEXT("MiG29 EntityType exists"), ContainsType(1, 2, 222, 1, 2));
	TestTrue(TEXT("MQ9 EntityType exists"), ContainsType(1, 2, 225, 50, 34));
	TestTrue(TEXT("SU33 EntityType exists"), ContainsType(1, 2, 222, 1, 20));
	TestTrue(TEXT("SA6 EntityType exists"), ContainsType(1, 1, 222, 28, 6, 2));
	TestTrue(TEXT("M1973 EntityType exists"), ContainsType(3, 1, 225, 4, 0));

	TestFalse(TEXT("Soldier EntityType removed"), ContainsType(3, 1, 222, 19, 0));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogNoDuplicatesTest, "cesium_dis.DIS.EntityCatalog.NoDuplicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogNoDuplicatesTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	TSet<FString> SeenEntityTypes;
	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const FString Key = Mapping.EntityType.ToString();
		TestFalse(TEXT("No duplicate EntityType in default catalog: %s"), SeenEntityTypes.Contains(Key));
		SeenEntityTypes.Add(Key);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogAllHaveMeshTest, "cesium_dis.DIS.EntityCatalog.AllHaveMesh", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogAllHaveMeshTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const bool bHasMesh = !Mapping.StaticMesh.IsNull() || !Mapping.SkeletalMesh.IsNull();
		TestTrue(TEXT("Every default mapping has a static or skeletal mesh"), bHasMesh);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityCatalogAllNonZeroEntityTypeTest, "cesium_dis.DIS.EntityCatalog.AllNonZeroEntityType", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityCatalogAllNonZeroEntityTypeTest::RunTest(const FString& Parameters)
{
	const TArray<FCesiumDISEntityTypeVisualMapping> Mappings = FCesiumDISEntityCatalog::MakeDefaultMappings();

	for (const FCesiumDISEntityTypeVisualMapping& Mapping : Mappings)
	{
		const bool bIsAllZero = Mapping.EntityType.EntityKind == 0
			&& Mapping.EntityType.Domain == 0
			&& Mapping.EntityType.Country == 0
			&& Mapping.EntityType.Category == 0
			&& Mapping.EntityType.Subcategory == 0
			&& Mapping.EntityType.Specific == 0
			&& Mapping.EntityType.Extra == 0;
		TestFalse(TEXT("No all-zero EntityType in default catalog"), bIsAllZero);
	}
	return true;
}

#endif
```

- [ ] **Step 2: Commit**

```bash
git add Source/cesium_dis/Private/Tests/CesiumDISEntityCatalogTests.cpp
git commit -m "test: update EntityCatalog tests for 12 mappings, no duplicates, all have mesh"
```

---

## Task 8: 编译验证和最终提交

- [ ] **Step 1: 编译项目**

在 Unreal Editor 中编译项目，或通过命令行编译：

```bash
# 通过 UnrealBuildTool 编译 (Windows)
# 路径根据实际 UE 安装位置调整
```

Expected: 编译成功，无错误

- [ ] **Step 2: 运行自动化测试**

在 Unreal Editor 中打开 Session Frontend → Automation 标签页，运行 `cesium_dis.DIS` 分组下的所有测试。

Expected: 所有测试通过

- [ ] **Step 3: 验证 DefaultGame.ini 无需修改**

确认 `Config/DefaultGame.ini` 中 `[/Script/cesium_dis.CesiumDISEntityVisualSettings]` 段保持 `bUseDefaultEntityCatalog=True`，`EntityTypeMappings` 为空。

- [ ] **Step 4: 最终 commit（如有编译修复）**

```bash
git add -A
git commit -m "fix: compilation fixes for entity visual mapping completion"
```

如果编译一次通过则跳过此步。
