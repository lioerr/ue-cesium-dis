#if WITH_DEV_AUTOMATION_TESTS

#include "DIS/CesiumDISNetworkTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISNetworkStatusTest, "cesium_dis.DIS.Network.StatusHelpers", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISNetworkStatusTest::RunTest(const FString& Parameters)
{
	FCesiumDISReceiveSocketStatus Status;
	TestFalse(TEXT("Default status is closed"), Status.IsListening());
	Status.ReceiveSocketID = 7;
	Status.Address = TEXT("0.0.0.0");
	Status.Port = 3001;
	TestTrue(TEXT("Non-negative socket id means listening"), Status.IsListening());
	TestEqual(TEXT("Endpoint text includes address and port"), Status.GetEndpointText(), FString(TEXT("0.0.0.0:3001")));
	Status.ReceiveSocketID = INDEX_NONE;
	Status.LastError = TEXT("Failed to listen");
	TestFalse(TEXT("INDEX_NONE means closed"), Status.IsListening());
	TestEqual(TEXT("Error text is preserved"), Status.LastError, FString(TEXT("Failed to listen")));
	return true;
}

#endif
