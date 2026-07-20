#if WITH_DEV_AUTOMATION_TESTS

#include "CesiumDISCaptureMath.h"
#include "CesiumDISCaptureTypes.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureFovTest,
	"cesium_dis.DIS.Capture.HorizontalFovFromFx",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureFovTest::RunTest(const FString& Parameters)
{
	// width=640, fx=640/(2*tan(30°)) → hfov=60°
	const double Fx = 640.0 / (2.0 * FMath::Tan(FMath::DegreesToRadians(30.0)));
	const float HFov = FCesiumDISCaptureMath::HorizontalFovDegrees(640, Fx);
	TestTrue(TEXT("HFOV ~ 60 deg"), FMath::IsNearlyEqual(HFov, 60.f, 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureMergeDefaultsTest,
	"cesium_dis.DIS.Capture.MergeDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureMergeDefaultsTest::RunTest(const FString& Parameters)
{
	FCesiumDISCaptureRequest Partial;
	Partial.bHasLat = true;
	Partial.Lat = 10.0;
	Partial.bHasLon = true;
	Partial.Lon = 20.0;
	Partial.bHasAlt = true;
	Partial.Alt = 30.0;
	Partial.bHasQuat = true;
	Partial.Quat = FQuat::Identity;

	FString Error;
	FCesiumDISCaptureRequest Merged;
	TestTrue(TEXT("Merge ok"), FCesiumDISCaptureMath::MergeWithDefaults(Partial, Merged, Error));
	TestEqual(TEXT("Default width"), Merged.Width, 640);
	TestEqual(TEXT("Default height"), Merged.Height, 480);
	TestEqual(TEXT("Default format PNG"), static_cast<int32>(Merged.Format), static_cast<int32>(ECesiumDISCaptureImageFormat::Png));
	TestTrue(TEXT("Default fx"), FMath::IsNearlyEqual(Merged.Fx, FCesiumDISCaptureDefaults::Fx, 1e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureEnuToEsuTest,
	"cesium_dis.DIS.Capture.EnuQuatToEsuRotator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureEnuToEsuTest::RunTest(const FString& Parameters)
{
	const FRotator Esu = FCesiumDISCaptureMath::EnuQuatToEsuRotator(FQuat::Identity);
	const FVector NorthInEnu(0, 1, 0);
	const FVector Mapped = Esu.RotateVector(NorthInEnu);
	const FVector EsuY = FCesiumDISCaptureMath::EnuVectorToEsu(FVector(0, 1, 0));
	TestTrue(TEXT("North → South"), EsuY.Equals(FVector(0, -1, 0), 1e-4f));
	TestTrue(TEXT("East unchanged"), FCesiumDISCaptureMath::EnuVectorToEsu(FVector(1, 0, 0)).Equals(FVector(1, 0, 0), 1e-4f));
	TestTrue(TEXT("Up unchanged"), FCesiumDISCaptureMath::EnuVectorToEsu(FVector(0, 0, 1)).Equals(FVector(0, 0, 1), 1e-4f));
	TestTrue(TEXT("Rotator maps North to South"), Mapped.Equals(FVector(0, -1, 0), 1e-4f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureParseFormatTest,
	"cesium_dis.DIS.Capture.ParseFormat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureParseFormatTest::RunTest(const FString& Parameters)
{
	ECesiumDISCaptureImageFormat Format = ECesiumDISCaptureImageFormat::Png;
	TestTrue(TEXT("Parse png"), FCesiumDISCaptureMath::ParseFormat(TEXT("png"), Format));
	TestEqual(TEXT("PNG enum"), static_cast<int32>(Format), static_cast<int32>(ECesiumDISCaptureImageFormat::Png));
	TestTrue(TEXT("Parse jpg"), FCesiumDISCaptureMath::ParseFormat(TEXT("jpg"), Format));
	TestEqual(TEXT("JPEG enum"), static_cast<int32>(Format), static_cast<int32>(ECesiumDISCaptureImageFormat::Jpeg));
	TestFalse(TEXT("Reject unknown"), FCesiumDISCaptureMath::ParseFormat(TEXT("webp"), Format));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCesiumDISCaptureMergeDefaultsMissingFieldTest,
	"cesium_dis.DIS.Capture.MergeDefaultsMissingField",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISCaptureMergeDefaultsMissingFieldTest::RunTest(const FString& Parameters)
{
	FCesiumDISCaptureRequest Partial;
	Partial.bHasLat = true;
	Partial.Lat = 10.0;
	Partial.bHasLon = true;
	Partial.Lon = 20.0;
	Partial.bHasAlt = true;
	Partial.Alt = 30.0;

	FString Error;
	FCesiumDISCaptureRequest Merged;
	TestFalse(TEXT("Missing quat rejected"), FCesiumDISCaptureMath::MergeWithDefaults(Partial, Merged, Error));
	TestEqual(TEXT("Error message"), Error, TEXT("missing lat/lon/alt/quat"));
	return true;
}

#endif
