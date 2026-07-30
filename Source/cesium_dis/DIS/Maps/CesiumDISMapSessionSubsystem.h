#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CesiumDISMapSessionSubsystem.generated.h"

/** 启动模式 */
UENUM(BlueprintType)
enum class ECesiumDISLaunchMode : uint8
{
	Game   UMETA(DisplayName = "游戏模式"),
	Camera UMETA(DisplayName = "相机模式")
};

/** 关卡切换间传递的启动请求 */
USTRUCT(BlueprintType)
struct CESIUM_DIS_API FCesiumDISMapLaunchRequest
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Map Session")
	FGuid MapId;

	UPROPERTY(BlueprintReadWrite, Category = "Map Session")
	ECesiumDISLaunchMode Mode = ECesiumDISLaunchMode::Game;
};

class FCesiumDISMapConfigRepository;

/**
 * 会话子系统：在关卡切换间传递地图启动请求。
 * 仅存储 ID 和模式，不持有世界 actor 或可变配置副本。
 */
UCLASS()
class CESIUM_DIS_API UCesiumDISMapSessionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * 开始启动请求：验证地图有效性后存储请求。
	 * 需要先设置 Repository 才能进行验证。
	 * @param MapId 要启动的地图 ID
	 * @param Mode 启动模式
	 * @param Error 中文错误信息
	 * @return 成功返回 true
	 */
	bool BeginLaunch(const FGuid& MapId, ECesiumDISLaunchMode Mode, FString& Error);

	/**
	 * 消费启动请求：返回并清除待处理请求。
	 * @param OutRequest 输出请求
	 * @return 有待处理请求返回 true
	 */
	bool ConsumeLaunchRequest(FCesiumDISMapLaunchRequest& OutRequest);

	/** 清除待处理请求 */
	void ClearLaunchRequest();

	/** 是否有待处理请求 */
	bool HasLaunchRequest() const { return bHasPendingRequest; }

	/** 设置仓库引用（由协调器在初始化时设置） */
	void SetRepository(TSharedRef<FCesiumDISMapConfigRepository> InRepository) { Repository = InRepository; }

private:
	FCesiumDISMapLaunchRequest PendingRequest;
	bool bHasPendingRequest = false;

	TSharedPtr<FCesiumDISMapConfigRepository> Repository;
};
