#pragma once

#include "CoreMinimal.h"

struct FCesiumDISReceiveSocketStatus
{
	int32 ReceiveSocketID = INDEX_NONE;
	FString Address = TEXT("0.0.0.0");
	int32 Port = 3001;
	FString LastError;

	bool IsListening() const
	{
		return ReceiveSocketID != INDEX_NONE;
	}

	FString GetEndpointText() const
	{
		return FString::Printf(TEXT("%s:%d"), *Address, Port);
	}
};
