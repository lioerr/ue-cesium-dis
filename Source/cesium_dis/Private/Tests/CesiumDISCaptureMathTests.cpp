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
	FCesiumDISEsuQuatToRotatorTest,
	"cesium_dis.DIS.Capture.EsuQuatToRotator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCesiumDISEsuQuatToRotatorTest::RunTest(const FString& Parameters)
{
	// heading 0（正北）：ESU 中 forward = -Y（北），rotator Yaw = -90
	const FRotator North = FCesiumDISCaptureMath::EsuQuatToRotator(FRotator(0.f, -90.f, 0.f).Quaternion());
	TestTrue(TEXT("North yaw -90"), FMath::IsNearlyEqual(North.Yaw, -90.f, 0.05f));
	TestTrue(TEXT("North forward"), North.Vector().Equals(FVector(0, -1, 0), 1e-3f));
	// heading 90、pitch -60（朝东下倾）：forward = (0.5, 0, -sqrt(3)/2)
	const FRotator Oblique = FCesiumDISCaptureMath::EsuQuatToRotator(FRotator(-60.f, 0.f, 0.f).Quaternion());
	TestTrue(TEXT("Oblique forward east-down"),
		Oblique.Vector().Equals(FVector(0.5f, 0.f, -0.8660254f), 1e-3f));
	// 垂直向下（nadir）
	const FRotator Nadir = FCesiumDISCaptureMath::EsuQuatToRotator(FRotator(-90.f, -90.f, 0.f).Quaternion());
	TestTrue(TEXT("Nadir forward down"), Nadir.Vector().Equals(FVector(0, 0, -1), 1e-3f));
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
