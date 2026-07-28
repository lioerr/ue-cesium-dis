// 包含对应的头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraService.h"

// 包含机载相机组件头文件
#include "DIS/AircraftCamera/CesiumDISAircraftCameraComponent.h"
// 包含 DIS 设置头文件
#include "CesiumDISSettings.h"
// 包含 DIS 实体 Actor 头文件
#include "CesiumDISEntityActor.h"
// 包含纹理渲染目标头文件
#include "Engine/TextureRenderTarget2D.h"

// 检查 PDU 是否为飞机类型
bool UCesiumDISAircraftCameraService::IsAircraftPdu(const FEntityStatePDU& Pdu)
{
	// Domain == 2 表示空中领域
	return Pdu.EntityType.Domain == 2;
}

// 注册实体（为实体创建机载相机）
void UCesiumDISAircraftCameraService::RegisterEntity(
	const FEntityID& EntityID,
	ACesiumDISEntityActor* Entity,
	const FCesiumDISAircraftCameraOverrides& Overrides)
{
	// 检查实体有效性和类型
	if (!IsValid(Entity) || !IsAircraftPdu(Entity->GetMostRecentEntityStatePdu()))
	{
		UnregisterEntity(EntityID);  // 非飞机类型则注销
		return;
	}

	// 获取或创建相机记录
	FCesiumDISAircraftCameraRecord& Record = CameraRecords.FindOrAdd(EntityID);
	Record.Overrides = Overrides;  // 保存参数覆盖

	// 如果相机组件不存在，创建并注册
	if (!IsValid(Record.Camera))
	{
		Record.Camera = NewObject<UCesiumDISAircraftCameraComponent>(Entity);
		Entity->AddInstanceComponent(Record.Camera);  // 添加为实例组件
		Record.Camera->RegisterComponent();            // 注册组件
	}

	// 设置唯一的流媒体 ID（格式：aircraft-站点-应用-实体）
	Record.Camera->SetStreamerId(FString::Printf(
		TEXT("aircraft-%d-%d-%d"), EntityID.Site, EntityID.Application, EntityID.Entity));
	// 应用合并后的配置
	Record.Camera->ApplyConfiguration(MakeConfiguration(Record.Overrides));
}

// 注销实体
void UCesiumDISAircraftCameraService::UnregisterEntity(const FEntityID& EntityID)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID))
	{
		if (IsValid(Record->Camera))
		{
			// 先清除需求，确保捕获/渲染目标/Cesium LOD 干净注销
			Record->Camera->SetPreviewRequested(false);
			Record->Camera->SetStreamSubscriberCount(0);
			Record->Camera->DestroyComponent();  // 销毁组件
		}
		CameraRecords.Remove(EntityID);  // 移除记录
	}
}

// 查询相机是否已启用
bool UCesiumDISAircraftCameraService::IsCameraEnabled(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) && Record->Camera->IsCameraEnabled();
}

// 设置相机是否启用
void UCesiumDISAircraftCameraService::SetCameraEnabled(const FEntityID& EntityID, bool bEnabled)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
		Record && IsValid(Record->Camera))
	{
		Record->Camera->SetCameraEnabled(bEnabled);
	}
}

// 设置预览请求状态
void UCesiumDISAircraftCameraService::SetPreviewRequested(const FEntityID& EntityID, bool bRequested)
{
	if (FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
		Record && IsValid(Record->Camera))
	{
		Record->Camera->SetPreviewRequested(bRequested);
	}
}

// 获取渲染目标
UTextureRenderTarget2D* UCesiumDISAircraftCameraService::GetRenderTarget(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetRenderTarget() : nullptr;
}

// 获取流媒体 ID
FString UCesiumDISAircraftCameraService::GetStreamerId(const FEntityID& EntityID) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	return Record && IsValid(Record->Camera) ? Record->Camera->GetStreamerId() : FString();
}

// 尝试获取配置
bool UCesiumDISAircraftCameraService::TryGetConfiguration(const FEntityID& EntityID, FCesiumDISAircraftCameraConfig& OutConfig) const
{
	const FCesiumDISAircraftCameraRecord* Record = CameraRecords.Find(EntityID);
	if (!Record || !IsValid(Record->Camera)) { return false; }
	OutConfig = Record->Camera->GetConfiguration();
	return true;
}

// 将全局默认设置应用到所有实体
void UCesiumDISAircraftCameraService::ApplyGlobalDefaultsToAll()
{
	for (TPair<FEntityID, FCesiumDISAircraftCameraRecord>& Pair : CameraRecords)
	{
		FCesiumDISAircraftCameraRecord& Record = Pair.Value;
		if (IsValid(Record.Camera))
		{
			Record.Camera->ApplyConfiguration(MakeConfiguration(Record.Overrides));
		}
	}
}

// 释放所有资源
void UCesiumDISAircraftCameraService::ReleaseAll()
{
	// 收集所有实体 ID
	TArray<FEntityID> EntityIDs;
	CameraRecords.GetKeys(EntityIDs);
	// 逐个注销
	for (const FEntityID& EntityID : EntityIDs)
	{
		UnregisterEntity(EntityID);
	}
}

// 根据参数覆盖生成最终配置
FCesiumDISAircraftCameraConfig UCesiumDISAircraftCameraService::MakeConfiguration(
	const FCesiumDISAircraftCameraOverrides& Overrides) const
{
	// 从设置中获取全局默认值
	const UCesiumDISSettings* Settings = GetDefault<UCesiumDISSettings>();
	const FCesiumDISAircraftCameraSettings Defaults =
		Settings ? Settings->AircraftCamera : FCesiumDISAircraftCameraSettings();
	// 合并默认值和覆盖
	return FCesiumDISAircraftCameraConfig::Merge(Defaults, Overrides);
}
