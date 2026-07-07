#include "CesiumDISNetworkSubsystem.h"

#include "Engine/GameInstance.h"
#include "UDPSubsystem.h"

void UCesiumDISNetworkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UdpSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UUDPSubsystem>() : nullptr;
}

void UCesiumDISNetworkSubsystem::Deinitialize()
{
	StopReceive();
	UdpSubsystem = nullptr;
	Super::Deinitialize();
}

bool UCesiumDISNetworkSubsystem::StartReceive(const FCesiumDISReceiveSettings& Settings)
{
	ReceiveStatus.Address = Settings.ReceiveAddress;
	ReceiveStatus.Port = Settings.ReceivePort;
	ReceiveStatus.LastError.Empty();

	if (ReceiveStatus.IsListening())
	{
		return true;
	}

	if (!UdpSubsystem)
	{
		ReceiveStatus.LastError = TEXT("GRILL UDP subsystem is unavailable");
		return false;
	}

	FReceiveSocketSettings SocketSettings;
	SocketSettings.bAllowLoopback = Settings.bAllowLoopback;
	SocketSettings.bReceiveDataOnGameThread = true;
	SocketSettings.SocketDescription = TEXT("cesium_dis_receive_socket");

	int32 NewSocketID = INDEX_NONE;
	if (!UdpSubsystem->OpenReceiveSocket(SocketSettings, NewSocketID, Settings.ReceiveAddress, Settings.ReceivePort))
	{
		ReceiveStatus.ReceiveSocketID = INDEX_NONE;
		ReceiveStatus.LastError = FString::Printf(TEXT("Failed to listen on %s:%d"), *Settings.ReceiveAddress, Settings.ReceivePort);
		return false;
	}

	ReceiveStatus.ReceiveSocketID = NewSocketID;
	UE_LOG(LogTemp, Log, TEXT("Cesium DIS receive socket listening on %s:%d ExerciseID=%d"), *Settings.ReceiveAddress, Settings.ReceivePort, Settings.ExerciseID);
	return true;
}

void UCesiumDISNetworkSubsystem::StopReceive()
{
	if (UdpSubsystem && ReceiveStatus.IsListening())
	{
		UdpSubsystem->CloseReceiveSocket(ReceiveStatus.ReceiveSocketID);
	}
	ReceiveStatus.ReceiveSocketID = INDEX_NONE;
}

bool UCesiumDISNetworkSubsystem::RestartReceive(const FCesiumDISReceiveSettings& Settings)
{
	StopReceive();
	return StartReceive(Settings);
}
