#include "CesiumDISStartupCoordinator.h"
#include "DIS/Maps/CesiumDISMapConfigRepository.h"
#include "DIS/Maps/CesiumDISMapSessionSubsystem.h"
#include "DIS/Maps/CesiumDISMapRuntime.h"
#include "DIS/Maps/CesiumDISMapTypes.h"
#include "DIS/Capture/CesiumDISCaptureHttpSubsystem.h"
#include "DIS/UI/SCesiumDISMapSelection.h"
#include "DIS/UI/SCesiumDISCameraWarmupOverlay.h"
#include "DIS/Style/CesiumDISStyle.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Widgets/SWidget.h"
#include "Widgets/SSlateWidget.h"
#include "GameFramework/PlayerController.h"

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
			return Ctrl.IsValid() && Ctrl->GetStatus().IsReady();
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
	TSharedPtr<SCesiumDISMapSelection> SelectionWidget =
		SNew(SCesiumDISMapSelection)
		.Repository(Repository)
		.OnOpenSettings_Lambda([]()
		{
			// TODO: 打开设置面板
		})
		.OnLaunchGame_Lambda([this](const FGuid& MapId)
		{
			if (UWorld* World = GetWorld())
			{
				if (auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>())
				{
					Subsystem->SetRepository(Repository.ToSharedRef());
					FString Error;
					Subsystem->BeginLaunch(MapId, ECesiumDISLaunchMode::Game, Error);
				}
			}
			UGameplayStatics::OpenLevel(this, TEXT("/Game/Main"));
		})
		.OnLaunchCamera_Lambda([this](const FGuid& MapId)
		{
			if (UWorld* World = GetWorld())
			{
				if (auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>())
				{
					Subsystem->SetRepository(Repository.ToSharedRef());
					FString Error;
					Subsystem->BeginLaunch(MapId, ECesiumDISLaunchMode::Camera, Error);
				}
			}
			UGameplayStatics::OpenLevel(this, TEXT("/Game/CameraMode"));
		});

	SelectionWidget->RefreshMapList();

	// 显示 UI
	if (PC->GetSlateOperations().IsValid())
	{
		// 使用 SlateWidget 添加到视口
	}
}

void ACesiumDISStartupCoordinator::HandleGameMode()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>();
	if (!Subsystem)
	{
		ReturnToSelection();
		return;
	}

	FCesiumDISMapLaunchRequest Request;
	if (!Subsystem->ConsumeLaunchRequest(Request) || Request.Mode != ECesiumDISLaunchMode::Game)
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
	if (!MapRuntime || !MapRuntime->InitializeFromProfile(*Profile, FString()))
	{
		ReturnToSelection();
		return;
	}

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

	auto* Subsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISMapSessionSubsystem>();
	if (!Subsystem)
	{
		ReturnToSelection();
		return;
	}

	FCesiumDISMapLaunchRequest Request;
	if (!Subsystem->ConsumeLaunchRequest(Request) || Request.Mode != ECesiumDISLaunchMode::Camera)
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
	FString Error;
	if (!MapRuntime || !MapRuntime->InitializeFromProfile(*Profile, Error))
	{
		ReturnToSelection();
		return;
	}

	// 构建运行时参数
	FCesiumDISMapRuntimeSpec Spec;
	if (!MakeRuntimeSpec(*Profile, Spec, Error))
	{
		ReturnToSelection();
		return;
	}

	// 创建预热控制器
	WarmupController = MakeShared<FCesiumDISMapWarmupController>();

	FCesiumDISWarmupCallbacks Callbacks;
	Callbacks.GetLoadProgress = [this]()
	{
		return MapRuntime && MapRuntime->GetTileset() ? MapRuntime->GetTileset()->GetLoadProgress() : 0.0f;
	};
	Callbacks.CaptureView = [](int32) {};
	Callbacks.IsTileActivityChanged = []() { return false; };

	WarmupController->Start(Spec, Profile->Warmup, Callbacks);

	// 注册就绪提供者
	auto ReadinessProvider = MakeShared<FWarmupReadinessProvider>();
	ReadinessProvider->WeakController = WarmupController;
	ReadinessProvider->MapId = Profile->Id.ToString();
	ReadinessProvider->MapName = Profile->DisplayName;

	if (auto* HttpSubsystem = World->GetGameInstance()->GetSubsystem<UCesiumDISCaptureHttpSubsystem>())
	{
		HttpSubsystem->SetReadinessProvider(ReadinessProvider);
	}
}

void ACesiumDISStartupCoordinator::ReturnToSelection()
{
	UGameplayStatics::OpenLevel(this, TEXT("/Game/MapSelection"));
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
