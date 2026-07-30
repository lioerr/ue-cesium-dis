#include "CesiumDISMapSessionSubsystem.h"
#include "CesiumDISMapConfigRepository.h"

bool UCesiumDISMapSessionSubsystem::BeginLaunch(const FGuid& MapId, ECesiumDISLaunchMode Mode, FString& Error)
{
	Error.Reset();

	// 如果设置了仓库，通过仓库验证地图
	if (Repository.IsValid())
	{
		const TArray<FCesiumDISMapProfile>& Maps = Repository->GetMaps();

		const FCesiumDISMapProfile* Found = Maps.FindByPredicate(
			[&MapId](const FCesiumDISMapProfile& M) { return M.Id == MapId; });

		if (!Found)
		{
			Error = TEXT("未找到指定的地图 ID");
			return false;
		}

		if (!Found->bEnabled)
		{
			Error = TEXT("该地图已被禁用");
			return false;
		}
	}

	// 存储请求（最新请求替换之前的请求）
	PendingRequest.MapId = MapId;
	PendingRequest.Mode = Mode;
	bHasPendingRequest = true;

	return true;
}

bool UCesiumDISMapSessionSubsystem::ConsumeLaunchRequest(FCesiumDISMapLaunchRequest& OutRequest)
{
	if (!bHasPendingRequest)
	{
		return false;
	}

	OutRequest = PendingRequest;
	bHasPendingRequest = false;
	PendingRequest = FCesiumDISMapLaunchRequest();
	return true;
}

void UCesiumDISMapSessionSubsystem::ClearLaunchRequest()
{
	bHasPendingRequest = false;
	PendingRequest = FCesiumDISMapLaunchRequest();
}
