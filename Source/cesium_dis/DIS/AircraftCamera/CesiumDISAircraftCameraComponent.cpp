#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"

#include "CesiumCameraManager.h"
#include "CesiumDISSettings.h"
// 包含场景捕获组件 2D 头文件
#include "Components/SceneCaptureComponent2D.h"
// 包含场景组件头文件
#include "Components/SceneComponent.h"
// 包含场景捕获 2D Actor 头文件
#include "Engine/SceneCapture2D.h"
// 包含纹理渲染目标头文件
#include "Engine/TextureRenderTarget2D.h"
// 包含引擎工具头文件
#include "EngineUtils.h"

// 定义日志分类
DEFINE_LOG_CATEGORY_STATIC(LogCesiumDISAircraftCamera, Log, All);

// 构造函数
UCesiumDISAircraftCameraComponent::UCesiumDISAircraftCameraComponent()
{
	// 禁用 Tick（不需要每帧更新）
	PrimaryComponentTick.bCanEverTick = false;
	// 生成唯一的流媒体 ID
	StreamerId = FString::Printf(
		TEXT("AircraftCamera-%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
}

// 应用相机配置
void UCesiumDISAircraftCameraComponent::ApplyConfiguration(const FCesiumDISAircraftCameraSlotDefinition& InConfiguration)
{
	StopVideoStreamer();               // 停止当前的视频流
	bVideoStreamerStartFailed = false;  // 重置失败标志
	Configuration = InConfiguration;    // 保存配置
	Configuration.Sanitize(0);
	UpdateCaptureState();               // 更新捕获状态
}

// 设置相机是否启用
void UCesiumDISAircraftCameraComponent::SetCameraEnabled(bool bEnabled)
{
	// 如果状态变化，重置失败标志
	if (bCameraEnabled != bEnabled)
	{
		bVideoStreamerStartFailed = false;
	}
	bCameraEnabled = bEnabled;
	UpdateCaptureState();
}

// 设置流媒体 ID
void UCesiumDISAircraftCameraComponent::SetStreamerId(const FString& InStreamerId)
{
	// 如果 ID 相同则跳过
	if (StreamerId == InStreamerId) { return; }
	StopVideoStreamer();               // 停止当前视频流
	bVideoStreamerStartFailed = false;
	StreamerId = InStreamerId;          // 设置新 ID
	UpdateCaptureState();
}

// 设置预览请求状态
void UCesiumDISAircraftCameraComponent::SetPreviewRequested(bool bRequested)
{
	Demand.SetPreviewRequested(bRequested);
	UpdateCaptureState();
}

// 设置流订阅者数量
void UCesiumDISAircraftCameraComponent::SetStreamSubscriberCount(int32 Count)
{
	Demand.SetStreamSubscriberCount(Count);
	UpdateCaptureState();
}

// 查询捕获是否处于活跃状态
bool UCesiumDISAircraftCameraComponent::IsCaptureActive() const
{
	// 需要：已启用 + 需求活跃 + 场景捕获存在 + 渲染目标存在
	return bCameraEnabled && Demand.IsActive() && SceneCapture && RenderTarget;
}

// 游戏结束回调
void UCesiumDISAircraftCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopVideoStreamer();
	ReleaseCaptureResources();
	Super::EndPlay(EndPlayReason);
}

// 组件销毁回调
void UCesiumDISAircraftCameraComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	StopVideoStreamer();
	ReleaseCaptureResources();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

// 更新捕获状态（根据需求和配置决定是否捕获）
void UCesiumDISAircraftCameraComponent::UpdateCaptureState()
{
	// 如果相机未启用，释放所有资源
	if (!bCameraEnabled)
	{
		StopVideoStreamer();
		bReportedMissingAttachment = false;
		ReleaseCaptureResources();
		return;
	}

	// 如果需求活跃（有预览或订阅者），创建并激活捕获资源
	if (Demand.IsActive())
	{
		EnsureCaptureResources();
		EnsureVideoStreamer();
		return;
	}

	// 需求不活跃：保持渲染目标注册到 Pixel Streaming 以便发现，
	// 但不运行 SceneCapture 直到有预览或玩家请求
	bReportedMissingAttachment = false;
	if (EnsureRenderTarget() && EnsureVideoStreamer())
	{
		ReleaseCaptureResources(false);  // 保留渲染目标
		return;
	}
	ReleaseCaptureResources();
}

// 确保捕获资源已创建
void UCesiumDISAircraftCameraComponent::EnsureCaptureResources()
{
	// 获取 Owner Actor 和根组件
	AActor* Owner = GetOwner();
	USceneComponent* OwnerRoot = Owner ? Owner->GetRootComponent() : nullptr;
	if (!OwnerRoot)
	{
		// 报告缺少根组件（仅一次）
		if (!bReportedMissingAttachment)
		{
			bReportedMissingAttachment = true;
			UE_LOG(LogCesiumDISAircraftCamera, Warning,
				TEXT("Aircraft camera '%s' cannot create a scene capture because its owner has no root component."),
				*GetNameSafe(Owner));
		}
		return;
	}
	bReportedMissingAttachment = false;

	// 如果场景捕获组件不存在，创建场景捕获代理 Actor
	if (!SceneCapture)
	{
		UWorld* World = Owner->GetWorld();
		if (!World)
		{
			UE_LOG(LogCesiumDISAircraftCamera, Warning,
				TEXT("Aircraft camera '%s' cannot create its SceneCapture2D proxy because its owner has no world."),
				*GetNameSafe(Owner));
			return;
		}

		// 生成 SceneCapture2D Actor
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = Owner;
		SpawnParameters.ObjectFlags |= RF_Transient;  // 临时对象
		CaptureProxyActor = World->SpawnActor<ASceneCapture2D>(
			ASceneCapture2D::StaticClass(), FTransform::Identity, SpawnParameters);
		if (!CaptureProxyActor)
		{
			UE_LOG(LogCesiumDISAircraftCamera, Warning,
				TEXT("Aircraft camera '%s' failed to create its SceneCapture2D proxy."), *GetNameSafe(Owner));
			return;
		}

		// 附加到 Owner 的根组件
		CaptureProxyActor->AttachToComponent(OwnerRoot, FAttachmentTransformRules::KeepRelativeTransform);
		SceneCapture = CaptureProxyActor->GetCaptureComponent2D();
	}

	// 确保渲染目标存在
	if (!EnsureRenderTarget()) { return; }

	// 应用捕获设置并注册 Cesium LOD
	ApplyCaptureSettings();
	RegisterCesiumLodCapture();
}

// 确保渲染目标存在且尺寸正确
bool UCesiumDISAircraftCameraComponent::EnsureRenderTarget()
{
	// 如果渲染目标存在且尺寸匹配，跳过
	if (RenderTarget && RenderTarget->SizeX == Configuration.Width && RenderTarget->SizeY == Configuration.Height)
	{
		return true;
	}

	// 停止视频流并释放旧渲染目标
	StopVideoStreamer();
	ReleaseRenderTarget();
	// 创建新渲染目标
	RenderTarget = NewObject<UTextureRenderTarget2D>(this, NAME_None, RF_Transient);
	if (!RenderTarget)
	{
		UE_LOG(LogCesiumDISAircraftCamera, Warning,
			TEXT("Aircraft camera '%s' failed to allocate its render target."), *GetName());
		return false;
	}

	// 初始化渲染目标（BGRA8 格式）
	RenderTarget->InitCustomFormat(Configuration.Width, Configuration.Height, PF_B8G8R8A8, false);
	RenderTarget->UpdateResourceImmediate(true);  // 立即更新资源
	return true;
}

// 确保视频流媒体已创建并启动
bool UCesiumDISAircraftCameraComponent::EnsureVideoStreamer()
{
	// 检查渲染目标
	if (!RenderTarget) { return false; }
	// 如果之前启动失败，不重试
	if (bVideoStreamerStartFailed) { return false; }

	// 创建视频流媒体对象（如果不存在）
	if (!VideoStreamer)
	{
		VideoStreamer = MakeUnique<FCesiumDISAircraftVideoStreamer>(StreamerId);
		// 设置订阅者数量变化回调
		TWeakObjectPtr<UCesiumDISAircraftCameraComponent> WeakThis(this);
		VideoStreamer->SetSubscriberCountChanged(
			[WeakThis](int32 Count)
			{
				if (WeakThis.IsValid()) { WeakThis->HandleSubscriberCountChanged(Count); }
			});
	}

	const UCesiumDISSettings* GlobalSettings = GetDefault<UCesiumDISSettings>();
	const FCesiumDISAircraftCameraGlobalSettings& Global =
		GlobalSettings ? GlobalSettings->AircraftCamera : FCesiumDISAircraftCameraGlobalSettings();

	VideoStreamer->SetMaxSubscribers(Global.MaxStreamSubscribers);
	if (VideoStreamer->IsStreaming()) { return true; }

	FString Error;
	const bool bStarted = VideoStreamer->Start(
		RenderTarget,
		Configuration.FrameRate,
		Configuration.BitrateKbps,
		Global.MakeSignallingServerURL(),
		Error);
	bVideoStreamerStartFailed = !bStarted;
	return bStarted;
}

// 停止视频流媒体
void UCesiumDISAircraftCameraComponent::StopVideoStreamer()
{
	if (!VideoStreamer)
	{
		Demand.SetStreamSubscriberCount(0);
		return;
	}

	bStoppingVideoStreamer = true;     // 标记正在停止（防止回调中再次更新状态）
	VideoStreamer->Stop();              // 停止推流
	Demand.SetStreamSubscriberCount(0); // 重置订阅者数量
	bStoppingVideoStreamer = false;
	VideoStreamer.Reset();              // 销毁流媒体对象
}

// 处理订阅者数量变化
void UCesiumDISAircraftCameraComponent::HandleSubscriberCountChanged(int32 Count)
{
	Demand.SetStreamSubscriberCount(Count);
	// 如果不是正在停止视频流，更新捕获状态
	if (!bStoppingVideoStreamer)
	{
		UpdateCaptureState();
	}
}

// 应用捕获设置（位置、旋转、视场角等）
void UCesiumDISAircraftCameraComponent::ApplyCaptureSettings()
{
	if (!SceneCapture || !RenderTarget) { return; }

	// 设置相对位置（米转厘米）
	SceneCapture->SetRelativeLocation(Configuration.RelativeLocationMeters * 100.0);
	// 设置相对旋转（轴修正 * 相对旋转）
	SceneCapture->SetRelativeRotation(
		(Configuration.CameraLocalAxisCorrection.Quaternion() * Configuration.RelativeRotation.Quaternion())
			.GetNormalized().Rotator());
	// 设置视场角
	SceneCapture->FOVAngle = Configuration.HorizontalFovDegrees;
	// 设置捕获源为最终 LDR 颜色
	SceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	// 启用每帧捕获
	SceneCapture->bCaptureEveryFrame = true;
	// 设置渲染目标
	SceneCapture->TextureTarget = RenderTarget;
}

// 释放捕获资源
void UCesiumDISAircraftCameraComponent::ReleaseCaptureResources(bool bReleaseRenderTarget)
{
	// 停止场景捕获
	if (SceneCapture)
	{
		SceneCapture->bCaptureEveryFrame = false;
		SceneCapture->TextureTarget = nullptr;
		SceneCapture->Deactivate();
	}

	// 释放渲染目标
	if (bReleaseRenderTarget) { ReleaseRenderTarget(); }

	// 注销 Cesium LOD 捕获
	UnregisterCesiumLodCapture();
	bReportedMissingCameraManager = false;

	// 销毁捕获代理 Actor
	if (CaptureProxyActor)
	{
		CaptureProxyActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		CaptureProxyActor->Destroy();
		CaptureProxyActor = nullptr;
	}
	SceneCapture = nullptr;
}

// 释放渲染目标
void UCesiumDISAircraftCameraComponent::ReleaseRenderTarget()
{
	// 清除场景捕获的纹理目标引用
	if (SceneCapture && SceneCapture->TextureTarget == RenderTarget)
	{
		SceneCapture->TextureTarget = nullptr;
	}
	// 释放渲染目标资源
	if (RenderTarget)
	{
		RenderTarget->ReleaseResource();
		RenderTarget = nullptr;
	}
}

// 注册 Cesium LOD 捕获相机
void UCesiumDISAircraftCameraComponent::RegisterCesiumLodCapture()
{
	if (!CaptureProxyActor) { return; }

	// 查找所有 Cesium 相机管理器并注册
	ACesiumCameraManager::GetDefaultCameraManager(this);
	bool bFoundCameraManager = false;
	for (TActorIterator<ACesiumCameraManager> It(GetWorld()); It; ++It)
	{
		bFoundCameraManager = true;
		ACesiumCameraManager* CameraManager = *It;
		CameraManager->SceneCaptures.AddUnique(CaptureProxyActor);       // 注册到管理器
		RegisteredCameraManagers.AddUnique(CameraManager);               // 记录已注册的管理器
	}

	if (bFoundCameraManager)
	{
		bReportedMissingCameraManager = false;
	}
	else if (!bReportedMissingCameraManager)
	{
		// 报告缺少相机管理器（仅一次）
		bReportedMissingCameraManager = true;
		UE_LOG(LogCesiumDISAircraftCamera, Warning,
			TEXT("Aircraft camera '%s' could not locate a Cesium camera manager for LOD registration."), *GetName());
	}
}

// 注销 Cesium LOD 捕获相机
void UCesiumDISAircraftCameraComponent::UnregisterCesiumLodCapture()
{
	// 从所有已注册的相机管理器中移除
	for (const TWeakObjectPtr<ACesiumCameraManager>& CameraManager : RegisteredCameraManagers)
	{
		if (CameraManager.IsValid() && CaptureProxyActor)
		{
			CameraManager->SceneCaptures.Remove(CaptureProxyActor);
		}
	}
	RegisteredCameraManagers.Reset();
}
