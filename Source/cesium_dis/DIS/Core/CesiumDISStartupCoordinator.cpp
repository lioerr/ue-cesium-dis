#include "CesiumDISStartupCoordinator.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISMapSessionSubsystem.h"
#include "DIS/Maps/CesiumDISMapRuntime.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "Cesium3DTileset.h"
#include "CesiumGeoreference.h"
#include "CesiumGlobeAnchorComponent.h"
#include "CesiumOriginShiftComponent.h"
#include "CesiumSunSky.h"
#include "EngineUtils.h"
#include "DIS/Capture/CesiumDISCaptureHttpSubsystem.h"
#include "DIS/UI/SCesiumDISMapSelection.h"
#include "DIS/UI/SCesiumDISMainMenu.h"
#include "CesiumDISStyle.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Widgets/SWeakWidget.h"
#include "Widgets/SWidget.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/MovementComponent.h"
#include "Engine/Engine.h"

namespace
{
	/** 就绪提供者包装：将预热控制器状态暴露给 HTTP 子系统 */
	class FWarmupReadinessProvider : public ICesiumDISCaptureReadinessProvider
	{
	public:
		TWeakPtr<FCesiumDISMapWarmupController> WeakController;
		FString Mode = TEXT("camera");
		FString MapId;
		FString MapName;

		virtual bool IsCaptureReady() const override
		{
			auto Ctrl = WeakController.Pin();
			// 无预热控制器时始终就绪（截图请求通过 Settle 机制等待瓦片）
			if (!Ctrl.IsValid()) { return true; }
			return Ctrl->GetStatus().IsReady();
		}
		virtual FString GetMode() const override { return Mode; }
		virtual FString GetMapId() const override { return MapId; }
		virtual FString GetMapName() const override { return MapName; }
		virtual FString GetStage() const override
		{
			auto Ctrl = WeakController.Pin();
			return Ctrl.IsValid() ? Ctrl->GetStatus().Stage : TEXT("未知");
		}
		virtual float GetProgress() const override
		{
			auto Ctrl = WeakController.Pin();
			return Ctrl.IsValid() ? Ctrl->GetStatus().Progress : 0.0f;
		}
		virtual FString GetMessage() const override
		{
			auto Ctrl = WeakController.Pin();
			return Ctrl.IsValid() ? Ctrl->GetStatus().ErrorMessage : FString();
		}
	};
}

ACesiumDISStartupCoordinator::ACesiumDISStartupCoordinator()
{
	PrimaryActorTick.bCanEverTick = true;
	bInitialized = false;
}

ECesiumDISStartupAction ACesiumDISStartupCoordinator::ResolveStartupAction(
	const FString& LevelName,
	bool bHasLaunchRequest,
	ECesiumDISLaunchMode LaunchMode)
{
	if (LevelName.Contains(TEXT("MapSelection")))
	{
		return ECesiumDISStartupAction::ShowSelection;
	}
	if (LevelName.Contains(TEXT("Main")) && bHasLaunchRequest && LaunchMode == ECesiumDISLaunchMode::Game)
	{
		return ECesiumDISStartupAction::StartGame;
	}
	if (LevelName.Contains(TEXT("CameraMode")) && bHasLaunchRequest && LaunchMode == ECesiumDISLaunchMode::Camera)
	{
		return ECesiumDISStartupAction::StartCamera;
	}
	return ECesiumDISStartupAction::ReturnToSelection;
}

void ACesiumDISStartupCoordinator::BeginPlay()
{
	Super::BeginPlay();

	if (bInitialized)
	{
		return;
	}
	bInitialized = true;

	// 初始化仓库
	Repository = MakeShared<FCesiumDISMapConfigRepository>();
	FString Error;
	Repository->Load(Error);

	const FString LevelName = GetCurrentLevelName();

	if (LevelName.Contains(TEXT("MapSelection")))
	{
		HandleSelectionLevel();
	}
	else if (LevelName.Contains(TEXT("Main")))
	{
		HandleGameMode();
	}
	else if (LevelName.Contains(TEXT("CameraMode")))
	{
		HandleCameraMode();
	}
}

void ACesiumDISStartupCoordinator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (WarmupController.IsValid())
	{
		WarmupController->Tick(DeltaSeconds);
	}
}

void ACesiumDISStartupCoordinator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveViewportWidget();
	Super::EndPlay(EndPlayReason);

	// 清理预热
	if (WarmupController.IsValid())
	{
		WarmupController->Cancel();
		WarmupController.Reset();
	}

	// 清理运行时
	if (MapRuntime)
	{
		MapRuntime->Shutdown();
		MapRuntime = nullptr;
	}

	// 清理就绪提供者
	if (UWorld* World = GetWorld())
	{
		if (auto* HttpSubsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISCaptureHttpSubsystem>())
		{
			HttpSubsystem->ClearReadinessProvider();
		}
	}
}

void ACesiumDISStartupCoordinator::HandleSelectionLevel()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	// 创建地图选择 UI
	SelectionWidget =
		SNew(SCesiumDISMapSelection)
		.Repository(Repository)
		.OnOpenSettings_Lambda([this]() { OpenSelectionSettings(); })
		.OnLaunchGame_Lambda([this](const FGuid& MapId)
		{
			if (UWorld* World = GetWorld())
			{
				if (auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>())
				{
					Subsystem->SetRepository(Repository.ToSharedRef());
					FString Error;
					if (Subsystem->BeginLaunch(MapId, ECesiumDISLaunchMode::Game, Error))
					{
						UGameplayStatics::OpenLevel(this, TEXT("/Game/Main"));
					}
				}
			}
		})
		.OnLaunchCamera_Lambda([this](const FGuid& MapId)
		{
			if (UWorld* World = GetWorld())
			{
				if (auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>())
				{
					Subsystem->SetRepository(Repository.ToSharedRef());
					FString Error;
					if (Subsystem->BeginLaunch(MapId, ECesiumDISLaunchMode::Camera, Error))
					{
						UGameplayStatics::OpenLevel(this, TEXT("/Game/CameraMode"));
					}
				}
			}
		});

	SelectionWidget->RefreshMapList();

	// 显示 UI 到视口
	ShowViewportWidget(SelectionWidget.ToSharedRef(), 0);
}

void ACesiumDISStartupCoordinator::OpenSelectionSettings()
{
	ShowViewportWidget(
		SNew(SCesiumDISMainMenu)
		.Repository(Repository)
		.InitialSettings(FCesiumDISMainMenuSettings())
		.bHasEnteredSimulation(false)
		.OnClose_Lambda([this]() { HandleSelectionLevel(); }),
		1000);
}

void ACesiumDISStartupCoordinator::HandleGameMode()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FCesiumDISMapLaunchRequest Request;
	auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>();
	const bool bHasLaunchRequest = Subsystem && Subsystem->ConsumeLaunchRequest(Request);
	if (ResolveStartupAction(GetCurrentLevelName(), bHasLaunchRequest, Request.Mode) != ECesiumDISStartupAction::StartGame)
	{
		ReturnToSelection();
		return;
	}

	// 查找地图配置
	const TArray<FCesiumDISMapProfile>& Maps = Repository->GetMaps();
	const FCesiumDISMapProfile* Profile = Maps.FindByPredicate(
		[&Request](const FCesiumDISMapProfile& M) { return M.Id == Request.MapId; });

	if (!Profile)
	{
		ReturnToSelection();
		return;
	}

	// 创建地图运行时
	MapRuntime = World->SpawnActor<ACesiumDISMapRuntime>(ACesiumDISMapRuntime::StaticClass());
	FString InitError;
	if (!MapRuntime || !MapRuntime->InitializeFromProfile(*Profile, InitError))
	{
		ReturnToSelection();
		return;
	}

	FCesiumDISMapRuntimeSpec Spec;
	if (!MakeRuntimeSpec(*Profile, Spec, InitError))
	{
		ReturnToSelection();
		return;
	}
	PositionPlayerAtMapCenter(Spec.Coverage);

	// 游戏模式：现有 DIS/HUD 流程继续运行
	// DemoManager 会自动初始化
}

void ACesiumDISStartupCoordinator::HandleCameraMode()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FCesiumDISMapLaunchRequest Request;
	auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>();
	const bool bHasLaunchRequest = Subsystem && Subsystem->ConsumeLaunchRequest(Request);
	if (ResolveStartupAction(GetCurrentLevelName(), bHasLaunchRequest, Request.Mode) != ECesiumDISStartupAction::StartCamera)
	{
		ReturnToSelection(FString::Printf(TEXT("相机模式启动验证失败 (bHasLaunchRequest=%d, Mode=%d)"),
			bHasLaunchRequest ? 1 : 0, static_cast<int32>(Request.Mode)));
		return;
	}

	// 查找地图配置
	const TArray<FCesiumDISMapProfile>& Maps = Repository->GetMaps();
	const FCesiumDISMapProfile* Profile = Maps.FindByPredicate(
		[&Request](const FCesiumDISMapProfile& M) { return M.Id == Request.MapId; });

	if (!Profile)
	{
		ReturnToSelection(FString::Printf(TEXT("未找到地图配置: %s"), *Request.MapId.ToString()));
		return;
	}

	// 销毁关卡中预放置的 Cesium3DTileset（避免与动态创建的冲突）
	for (TActorIterator<ACesium3DTileset> It(World); It; ++It)
	{
		UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] 销毁预放置的 Cesium3DTileset: %s"), *It->GetName());
		It->Destroy();
	}

	// 创建地图运行时（动态生成 Cesium3DTileset + 影像叠加层）
	MapRuntime = World->SpawnActor<ACesiumDISMapRuntime>(ACesiumDISMapRuntime::StaticClass());
	FString Error;
	if (!MapRuntime || !MapRuntime->InitializeFromProfile(*Profile, Error))
	{
		ReturnToSelection(FString::Printf(TEXT("地图运行时初始化失败: %s"), *Error));
		return;
	}

	// 构建运行时参数（获取覆盖范围）
	FCesiumDISMapRuntimeSpec Spec;
	if (!MakeRuntimeSpec(*Profile, Spec, Error))
	{
		ReturnToSelection(FString::Printf(TEXT("运行时参数构建失败: %s"), *Error));
		return;
	}

	// 定位相机到影像中心上方 10000m 俲视正下方
	PositionPlayerAtMapCenter(Spec.Coverage);

	// 彻底冻结 DynamicPawn：销毁移动组件 + 禁用 OriginShift + 停止 Tick
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			// 销毁 FloatingPawnMovement（DynamicPawn 的重力/惯性来源）
			if (UMovementComponent* Movement = Pawn->FindComponentByClass<UMovementComponent>())
			{
				Movement->DestroyComponent();
			}
			// 销毁 CesiumOriginShift（防止地球原点自动偏移）
			if (UActorComponent* OriginShift = Pawn->FindComponentByClass<UCesiumOriginShiftComponent>())
			{
				OriginShift->DestroyComponent();
			}
			// 禁用 Pawn 的 Tick，确保不会有任何更新
			Pawn->SetActorTickEnabled(false);
			UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] Pawn 已冻结（销毁移动组件 + 禁用Tick）"));
		}
	}

	// 确保太阳天空为北京时区白天
	for (TActorIterator<ACesiumSunSky> It(World); It; ++It)
	{
		It->TimeZone = 8.0;           // UTC+8 北京
		It->SolarTime = 12.0;         // 正午
		It->UseDaylightSavingTime = false;
		It->UpdateSun();
		UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] CesiumSunSky 已设置为北京时区正午"));
		break;
	}

	// 注册就绪提供者（立即就绪，截图请求通过 Settle 机制等待瓦片加载）
	auto ReadinessProvider = MakeShared<FWarmupReadinessProvider>();
	ReadinessProvider->WeakController = nullptr; // 无预热控制器
	ReadinessProvider->MapId = Profile->Id.ToString();
	ReadinessProvider->MapName = Profile->DisplayName;

	if (auto* HttpSubsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISCaptureHttpSubsystem>())
	{
		HttpSubsystem->SetReadinessProvider(ReadinessProvider);
	}

	UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] 相机模式就绪，等待截图请求"));
}

void ACesiumDISStartupCoordinator::ReturnToSelection()
{
	RemoveViewportWidget();
	UGameplayStatics::OpenLevel(this, TEXT("/Game/MapSelection"));
}

void ACesiumDISStartupCoordinator::ReturnToSelection(const FString& Reason)
{
	UE_LOG(LogTemp, Warning, TEXT("[CesiumDIS] 返回地图选择: %s"), *Reason);
	ReturnToSelection();
}

void ACesiumDISStartupCoordinator::PositionPlayerAtMapCenter(const FCesiumDISGeoBounds& Bounds)
{
	UWorld* World = GetWorld();
	APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!World || !PlayerController || !Pawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CesiumDIS] 定位失败: World=%d, PC=%d, Pawn=%d"),
			World ? 1 : 0, PlayerController ? 1 : 0, Pawn ? 1 : 0);
		return;
	}

	const FVector LongitudeLatitudeHeight = ACesiumDISMapRuntime::GetInitialViewLongitudeLatitudeHeight(Bounds);
	UE_LOG(LogTemp, Log, TEXT("[CesiumDIS] 定位到地图中心: Lon=%.4f, Lat=%.4f, H=%.0f"),
		LongitudeLatitudeHeight.X, LongitudeLatitudeHeight.Y, LongitudeLatitudeHeight.Z);
	const FRotator LookDown(-90.0f, 0.0f, 0.0f);
	if (UCesiumGlobeAnchorComponent* GlobeAnchor = Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>())
	{
		GlobeAnchor->MoveToLongitudeLatitudeHeight(LongitudeLatitudeHeight);
		GlobeAnchor->SetEastSouthUpRotation(LookDown.Quaternion());
	}
	else if (ACesiumGeoreference* Georeference = ACesiumGeoreference::GetDefaultGeoreference(World))
	{
		Pawn->SetActorLocation(Georeference->TransformLongitudeLatitudeHeightPositionToUnreal(LongitudeLatitudeHeight));
		Pawn->SetActorRotation(LookDown);
	}
	PlayerController->SetControlRotation(LookDown);
}

void ACesiumDISStartupCoordinator::ShowViewportWidget(const TSharedRef<SWidget>& Widget, int32 ZOrder)
{
	RemoveViewportWidget();
	ViewportWidget = Widget;
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->AddViewportWidgetContent(ViewportWidget.ToSharedRef(), ZOrder);
	}
}

void ACesiumDISStartupCoordinator::RemoveViewportWidget()
{
	if (ViewportWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(ViewportWidget.ToSharedRef());
	}
	ViewportWidget.Reset();
	SelectionWidget.Reset();
}

void ACesiumDISStartupCoordinator::OnWarmupTick(float DeltaSeconds)
{
	if (WarmupController.IsValid())
	{
		WarmupController->Tick(DeltaSeconds);
	}
}

void ACesiumDISStartupCoordinator::OnWarmupCancel()
{
	if (WarmupController.IsValid())
	{
		WarmupController->Cancel();
	}
	ReturnToSelection();
}

FString ACesiumDISStartupCoordinator::GetCurrentLevelName() const
{
	if (const UWorld* World = GetWorld())
	{
		return World->GetMapName();
	}
	return FString();
}
