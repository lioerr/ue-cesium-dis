#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISEntityHudData.h"
#include "CesiumDISStyle.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCesiumDISEntityHudDataFormattingTest, "cesium_dis.DIS.EntityHudData.Formatting", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEntityHudDataFormattingTest::RunTest(const FString& Parameters)
{
	FEntityStatePDU Pdu;
	Pdu.EntityID.Site = 1;
	Pdu.EntityID.Application = 2;
	Pdu.EntityID.Entity = 300;
	Pdu.ForceID = EForceID::Friendly;
	Pdu.Marking = TEXT("F22-DEMO-01");
	Pdu.EntityLinearVelocity = FVector(100.0, 0.0, 0.0);
	Pdu.EntityOrientation.Yaw = FMath::DegreesToRadians(90.0f);
	Pdu.EntityOrientation.Pitch = FMath::DegreesToRadians(2.0f);
	Pdu.EntityOrientation.Roll = FMath::DegreesToRadians(-5.0f);

	const FCesiumDISEntityHudData HudData = FCesiumDISEntityHudData::FromEntityState(Pdu, 0.25f, ECesiumDISMovementMode::DeadReckoningSmoothed);

	TestEqual(TEXT("DIS id is formatted as Site:Application:Entity"), HudData.DisIdText, FString(TEXT("1:2:300")));
	TestEqual(TEXT("Friendly force text is Chinese"), HudData.ForceText, FString(TEXT("友方")));

	// Test ForceID 4/5/6 mapping (extended friendly/hostile/neutral)
	FEntityStatePDU Pdu2 = Pdu;
	Pdu2.ForceID = static_cast<EForceID>(4);
	TestEqual(TEXT("ForceID 4 maps to friendly"), CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu2.ForceID)), FString(TEXT("友方")));
	Pdu2.ForceID = static_cast<EForceID>(5);
	TestEqual(TEXT("ForceID 5 maps to hostile"), CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu2.ForceID)), FString(TEXT("敌方")));
	Pdu2.ForceID = static_cast<EForceID>(6);
	TestEqual(TEXT("ForceID 6 maps to neutral"), CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu2.ForceID)), FString(TEXT("中立")));
	Pdu2.ForceID = static_cast<EForceID>(0);
	TestEqual(TEXT("ForceID 0 maps to unknown"), CesiumDISStyle::GetForceText(static_cast<uint8>(Pdu2.ForceID)), FString(TEXT("未知")));
	TestEqual(TEXT("Movement mode text is Chinese"), HudData.MovementModeText, FString(TEXT("航位推算平滑")));
	TestEqual(TEXT("Marking is preserved"), HudData.Marking, FString(TEXT("F22-DEMO-01")));
	TestTrue(TEXT("Speed is derived from velocity length"), FMath::IsNearlyEqual(HudData.SpeedMetersPerSecond, 100.0f));
	TestTrue(TEXT("Heading is converted to degrees"), FMath::IsNearlyEqual(HudData.HeadingDegrees, 90.0f));

	return true;
}

#endif
