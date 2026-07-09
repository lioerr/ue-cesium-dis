#include "DISVisualizationManager.h"

#include "DISSmoothEntityActor.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "PDUProcessor.h"
#include "UDPSubsystem.h"

ADISVisualizationManager::ADISVisualizationManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ADISVisualizationManager::BeginPlay()
{
	Super::BeginPlay();

	UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("DISVisualizationManager: no GameInstance; cannot initialize GRILL DIS subsystems"));
		return;
	}

	UdpSubsystem = GameInstance->GetSubsystem<UUDPSubsystem>();
	PduProcessor = GameInstance->GetSubsystem<UPDUProcessor>();
	if (!UdpSubsystem || !PduProcessor)
	{
		UE_LOG(LogTemp, Error, TEXT("DISVisualizationManager: GRILL DIS UDP/PDU subsystem unavailable"));
		return;
	}

	PduProcessor->OnEntityStatePDUProcessed.AddDynamic(this, &ADISVisualizationManager::HandleEntityStatePdu);

	FReceiveSocketSettings SocketSettings;
	SocketSettings.bAllowLoopback = true;
	SocketSettings.bReceiveDataOnGameThread = true;
	SocketSettings.SocketDescription = TEXT("cesium_dis_grill_receive_socket");

	if (UdpSubsystem->OpenReceiveSocket(SocketSettings, ReceiveSocketID, TEXT("0.0.0.0"), UDPPort))
	{
		UE_LOG(LogTemp, Log, TEXT("DISVisualizationManager: GRILL DIS listening for Entity State PDUs on UDP %d"), UDPPort);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::Green, FString::Printf(TEXT("GRILL DIS UDP监听已启动: %d"), UDPPort));
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("DISVisualizationManager: failed to listen on UDP %d"), UDPPort);
	}
}

void ADISVisualizationManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PduProcessor)
	{
		PduProcessor->OnEntityStatePDUProcessed.RemoveDynamic(this, &ADISVisualizationManager::HandleEntityStatePdu);
	}

	if (UdpSubsystem && ReceiveSocketID != INDEX_NONE)
	{
		UdpSubsystem->CloseReceiveSocket(ReceiveSocketID);
		ReceiveSocketID = INDEX_NONE;
	}

	for (const TPair<FEntityID, ADISSmoothEntityActor*>& Pair : EntityActors)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}

	EntityActors.Empty();
	LastUpdateTimes.Empty();
	Super::EndPlay(EndPlayReason);
}

void ADISVisualizationManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	RemoveStaleEntities();
}

void ADISVisualizationManager::HandleEntityStatePdu(FEntityStatePDU Pdu)
{
	const FEntityID EntityKey = Pdu.EntityID;
	ADISSmoothEntityActor* EntityActor = EntityActors.FindRef(EntityKey);

	if (!IsValid(EntityActor))
	{
		const TSubclassOf<ADISSmoothEntityActor> SpawnClass = EntityActorClass.Get() ? EntityActorClass : TSubclassOf<ADISSmoothEntityActor>(ADISSmoothEntityActor::StaticClass());
		EntityActor = GetWorld()->SpawnActor<ADISSmoothEntityActor>(SpawnClass, FVector::ZeroVector, FRotator::ZeroRotator);
		if (!EntityActor)
		{
			return;
		}

		EntityActor->InitializeFromPdu(Pdu);
		EntityActors.Add(EntityKey, EntityActor);
		UE_LOG(LogTemp, Log, TEXT("DISVisualizationManager: spawned entity %d:%d:%d marking=%s"), Pdu.EntityID.Site, Pdu.EntityID.Application, Pdu.EntityID.Entity, *Pdu.Marking);
	}
	else
	{
		EntityActor->ApplyEntityStateUpdate(Pdu);
	}

	LastUpdateTimes.Add(EntityKey, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f);
}

void ADISVisualizationManager::RemoveStaleEntities()
{
	if (!GetWorld())
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	TArray<FEntityID> StaleKeys;
	for (const TPair<FEntityID, float>& Pair : LastUpdateTimes)
	{
		if (Now - Pair.Value > EntityTimeoutSeconds)
		{
			StaleKeys.Add(Pair.Key);
		}
	}

	for (const FEntityID& Key : StaleKeys)
	{
		if (ADISSmoothEntityActor* Actor = EntityActors.FindRef(Key); IsValid(Actor))
		{
			Actor->Destroy();
		}
		EntityActors.Remove(Key);
		LastUpdateTimes.Remove(Key);
	}
}