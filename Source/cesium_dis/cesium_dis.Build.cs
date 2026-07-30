// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.IO;

public class cesium_dis : ModuleRules
{
	public cesium_dis(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings",
			"InputCore",
			"EnhancedInput",
			"Sockets",
			"Networking",
			"UMG",
			"Slate",
			"SlateCore",
			"Json",
			"JsonUtilities",
			"CesiumRuntime",
			"DISRuntime",
			"GeoReferencing",
			"ProceduralMeshComponent",
			"Niagara",
			"HTTPServer",
			"ImageWrapper",
			"RenderCore",
			"Niagara",
			"XmlParser"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"PixelStreaming",
			"PixelCapture",
			"RHI"
		});

		PublicIncludePaths.Add(ModuleDirectory);
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Core"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Entity"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Network"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Camera"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "UI"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Utils"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "AircraftCamera"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Capture"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "DIS", "Maps"));

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
