// 包含对应的头文件
#include "CesiumDISCaptureService.h"

// 包含 Cesium 相机头文件
#include "CesiumCamera.h"
// 包含 Cesium 相机管理器头文件
#include "CesiumCameraManager.h"
// 包含截图相机 Actor 头文件
#include "CesiumDISCaptureCameraActor.h"
// 包含截图数学工具头文件
#include "CesiumDISCaptureMath.h"
// 包含 Cesium 地理参考头文件
#include "CesiumGeoreference.h"
// 包含 Cesium 地球锚点组件头文件
#include "CesiumGlobeAnchorComponent.h"
// 包含纹理渲染目标头文件
#include "Engine/TextureRenderTarget2D.h"
// 包含世界头文件
#include "Engine/World.h"
// 包含 Pawn 基类头文件
#include "GameFramework/Pawn.h"
// 包含玩家控制器头文件
#include "GameFramework/PlayerController.h"
// 包含图像包装器接口头文件
#include "IImageWrapper.h"
// 包含图像包装器模块头文件
#include "IImageWrapperModule.h"
// 包含模块管理器头文件
#include "Modules/ModuleManager.h"
// 包含渲染线程头文件
#include "RenderingThread.h"
// 包含纹理资源头文件
#include "TextureResource.h"

// 解析 Cesium 地理参考 Actor
ACesiumGeoreference* UCesiumDISCaptureService::ResolveGeoreference(UWorld* World) const
{
	return ACesiumGeoreference::GetDefaultGeoreference(World);
}

// 确保截图相机 Actor 已创建
bool UCesiumDISCaptureService::EnsureCaptureActor(UWorld* World, FString& OutError)
{
	// 如果 Actor 无效或世界不匹配，重新创建
	if (!IsValid(CaptureActor) || CaptureActor->GetWorld() != World)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.ObjectFlags |= RF_Transient;  // 标记为临时（不保存到关卡）
		CaptureActor = World->SpawnActor<ACesiumDISCaptureCameraActor>(SpawnParams);
		CesiumCameraId = INDEX_NONE;  // 重置 Cesium 相机 ID
	}

	// 检查是否创建成功
	if (!IsValid(CaptureActor))
	{
		OutError = TEXT("failed to spawn capture actor");
		return false;
	}
	return true;
}

// 更新 Cesium LOD 相机
void UCesiumDISCaptureService::UpdateCesiumLodCamera(UWorld* World, float HorizontalFovDegrees)
{
	// 获取 Cesium 相机管理器
	ACesiumCameraManager* CameraManager = ACesiumCameraManager::GetDefaultCameraManager(World);
	if (!CameraManager || !IsValid(CaptureActor))
	{
		return;
	}

	// 创建 Cesium LOD 相机参数
	const FCesiumCamera LodCamera(
		FVector2D(static_cast<double>(LastMerged.Width), static_cast<double>(LastMerged.Height)),  // 分辨率
		CaptureActor->GetActorLocation(),        // 位置
		CaptureActor->GetActorRotation(),        // 旋转
		static_cast<double>(HorizontalFovDegrees));  // 视场角

	// 更新或添加相机
	if (CesiumCameraId == INDEX_NONE || !CameraManager->UpdateCamera(CesiumCameraId, LodCamera))
	{
		CesiumCameraId = CameraManager->AddCamera(LodCamera);
	}
}

// 将渲染目标编码为图像字节
bool UCesiumDISCaptureService::EncodeRenderTarget(
	UTextureRenderTarget2D* RT,
	ECesiumDISCaptureImageFormat Format,
	int32 JpegQuality,
	TArray<uint8>& OutBytes,
	FString& OutContentType,
	FString& OutError) const
{
	// 检查渲染目标
	if (!RT)
	{
		OutError = TEXT("render target unavailable");
		return false;
	}

	// 从渲染目标读取像素数据
	FTextureRenderTargetResource* Resource = RT->GameThread_GetRenderTargetResource();
	TArray<FColor> Pixels;
	if (!Resource || !Resource->ReadPixels(Pixels))
	{
		OutError = TEXT("failed to read render target pixels");
		return false;
	}

	// 加载图像包装器模块
	IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	// 确定图像格式
	const EImageFormat ImageFormat = (Format == ECesiumDISCaptureImageFormat::Png) ? EImageFormat::PNG : EImageFormat::JPEG;
	TSharedPtr<IImageWrapper> Wrapper = ImageWrapperModule.CreateImageWrapper(ImageFormat);
	if (!Wrapper.IsValid())
	{
		OutError = TEXT("failed to create image wrapper");
		return false;
	}

	// 将 FColor 数组转换为 RGBA 原始字节
	TArray<uint8> Raw;
	Raw.SetNumUninitialized(Pixels.Num() * 4);  // 每像素4字节
	for (int32 Index = 0; Index < Pixels.Num(); ++Index)
	{
		Raw[Index * 4 + 0] = Pixels[Index].R;  // 红色通道
		Raw[Index * 4 + 1] = Pixels[Index].G;  // 绿色通道
		Raw[Index * 4 + 2] = Pixels[Index].B;  // 蓝色通道
		Raw[Index * 4 + 3] = Pixels[Index].A;  // Alpha 通道
	}

	// 设置原始图像数据
	if (!Wrapper->SetRaw(Raw.GetData(), Raw.Num(), RT->SizeX, RT->SizeY, ERGBFormat::RGBA, 8))
	{
		OutError = TEXT("failed to set raw image data");
		return false;
	}

	// 压缩图像
	const TArray64<uint8> Compressed = (Format == ECesiumDISCaptureImageFormat::Jpeg)
		? Wrapper->GetCompressed(JpegQuality)  // JPEG 需要指定质量
		: Wrapper->GetCompressed();            // PNG 无损压缩
	if (Compressed.Num() == 0)
	{
		OutError = TEXT("failed to compress image");
		return false;
	}

	// 输出压缩后的字节
	OutBytes.Append(Compressed.GetData(), Compressed.Num());
	// 设置内容类型
	OutContentType = (Format == ECesiumDISCaptureImageFormat::Png) ? TEXT("image/png") : TEXT("image/jpeg");
	return true;
}

// 准备视图（定位相机并注册 Cesium LOD 相机）
bool UCesiumDISCaptureService::PrepareView(UWorld* World, const FCesiumDISCaptureRequest& Request, FString& OutError)
{
	check(IsInGameThread());  // 必须在游戏线程执行

	// 检查世界
	if (!World) { OutError = TEXT("world unavailable"); return false; }

	// 合并请求与默认值
	FCesiumDISCaptureRequest Merged;
	if (!FCesiumDISCaptureMath::MergeWithDefaults(Request, Merged, OutError)) { return false; }

	// 检查地理参考
	if (!ResolveGeoreference(World)) { OutError = TEXT("georeference unavailable"); return false; }

	// 确保截图 Actor 已创建
	if (!EnsureCaptureActor(World, OutError)) { return false; }

	// 获取地球锚点组件
	UCesiumGlobeAnchorComponent* GlobeAnchor = CaptureActor->GetGlobeAnchor();
	if (!GlobeAnchor) { OutError = TEXT("globe anchor unavailable"); return false; }

	// 使用经纬高定位相机
	GlobeAnchor->MoveToLongitudeLatitudeHeight(FVector(Merged.Lon, Merged.Lat, Merged.Alt));

	// 设置 ESU 旋转（请求四元数即相对本地 ESU 的姿态，直接使用）
	const FRotator EsuRot = FCesiumDISCaptureMath::EsuQuatToRotator(Merged.Quat);
	GlobeAnchor->SetEastSouthUpRotation(EsuRot.Quaternion());

	// 计算水平视场角并设置捕获参数
	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(Merged.Width, Merged.Fx);
	CaptureActor->EnsureRenderTarget(Merged.Width, Merged.Height);  // 确保渲染目标尺寸正确
	CaptureActor->SetCapturePose(CaptureActor->GetActorLocation(), CaptureActor->GetActorRotation(), HFov);  // 设置捕获姿态
	CaptureActor->SetStreamingCaptureEnabled(true);  // 启用流式捕获

	// 保存合并后的请求并更新 Cesium LOD 相机
	LastMerged = Merged;
	UpdateCesiumLodCamera(World, HFov);

	// 将玩家 Pawn 也移到截图位置，确保 Cesium 瓦片加载
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			if (UCesiumGlobeAnchorComponent* PawnAnchor = Pawn->FindComponentByClass<UCesiumGlobeAnchorComponent>())
			{
				// 如果 Pawn 有地球锚点，使用经纬高移动
				PawnAnchor->MoveToLongitudeLatitudeHeight(FVector(Merged.Lon, Merged.Lat, Merged.Alt));
				PawnAnchor->SetEastSouthUpRotation(EsuRot.Quaternion());
			}
			else
			{
				// 否则直接设置位置和旋转
				Pawn->SetActorLocationAndRotation(
					CaptureActor->GetActorLocation(), CaptureActor->GetActorRotation(),
					false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("Capture HTTP: prepared %dx%d fov=%.2f at LLH=(%.6f,%.6f,%.2f) unreal=(%.1f,%.1f,%.1f) cesiumCam=%d"),
		Merged.Width, Merged.Height, HFov, Merged.Lat, Merged.Lon, Merged.Alt,
		CaptureActor->GetActorLocation().X, CaptureActor->GetActorLocation().Y, CaptureActor->GetActorLocation().Z,
		CesiumCameraId);
	return true;
}

// 捕获帧（CaptureScene + 编码图像）
FCesiumDISCaptureResult UCesiumDISCaptureService::CaptureFrame(UWorld* World, const FCesiumDISCaptureRequest& Request)
{
	check(IsInGameThread());  // 必须在游戏线程执行

	FCesiumDISCaptureResult Result;
	FString Error;

	// 检查截图 Actor
	if (!World || !IsValid(CaptureActor) || CaptureActor->GetWorld() != World)
	{
		Result.HttpStatus = 500;
		Result.Error = TEXT("capture actor not prepared");
		return Result;
	}

	// 合并请求
	FCesiumDISCaptureRequest Merged;
	if (!FCesiumDISCaptureMath::MergeWithDefaults(Request, Merged, Error))
	{
		Result.HttpStatus = 400;
		Result.Error = Error;
		return Result;
	}

	// 更新 Cesium LOD 相机
	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(Merged.Width, Merged.Fx);
	UpdateCesiumLodCamera(World, HFov);

	// 禁用流式捕获，执行单次捕获
	CaptureActor->SetStreamingCaptureEnabled(false);
	CaptureActor->CaptureNow();           // 捕获场景
	FlushRenderingCommands();              // 刷新渲染命令（确保捕获完成）

	// 编码渲染目标为图像
	UTextureRenderTarget2D* RenderTarget = CaptureActor->GetRenderTarget();
	if (!EncodeRenderTarget(RenderTarget, Merged.Format, Merged.JpegQuality, Result.ImageBytes, Result.ContentType, Result.Error))
	{
		UE_LOG(LogTemp, Error, TEXT("Capture HTTP: encode failed: %s"), *Result.Error);
		Result.HttpStatus = 500;
		return Result;
	}

	UE_LOG(LogTemp, Log, TEXT("Capture HTTP: success bytes=%d type=%s"), Result.ImageBytes.Num(), *Result.ContentType);
	Result.bSuccess = true;
	Result.HttpStatus = 200;
	return Result;
}

// 一次性截图（准备视图 + 捕获帧）
FCesiumDISCaptureResult UCesiumDISCaptureService::Capture(UWorld* World, const FCesiumDISCaptureRequest& Request)
{
	FCesiumDISCaptureResult Result;
	FString Error;
	// 先准备视图
	if (!PrepareView(World, Request, Error))
	{
		Result.bSuccess = false;
		// 根据错误确定 HTTP 状态码
		Result.HttpStatus = Error.Contains(TEXT("georeference")) ? 503
			: (Error.Contains(TEXT("lat")) || Error.Contains(TEXT("lon")) || Error.Contains(TEXT("quat"))
				|| Error.Contains(TEXT("width")) || Error.Contains(TEXT("height")) || Error.Contains(TEXT("fx"))) ? 400 : 500;
		Result.Error = Error;
		return Result;
	}
	// 然后捕获帧
	return CaptureFrame(World, Request);
}
