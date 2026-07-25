// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class VectorMath : ModuleRules
{
	public VectorMath(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "SlateCore" });

		PublicIncludePaths.AddRange(new string[] {
			"VectorMath",
			"VectorMath/VectorMathDemos/Framework",
			"VectorMath/VectorMathDemos/DotProduct",
			"VectorMath/Variant_Platforming",
			"VectorMath/Variant_Platforming/Animation",
			"VectorMath/Variant_Combat",
			"VectorMath/Variant_Combat/AI",
			"VectorMath/Variant_Combat/Animation",
			"VectorMath/Variant_Combat/Gameplay",
			"VectorMath/Variant_Combat/Interfaces",
			"VectorMath/Variant_Combat/UI",
			"VectorMath/Variant_SideScrolling",
			"VectorMath/Variant_SideScrolling/AI",
			"VectorMath/Variant_SideScrolling/Gameplay",
			"VectorMath/Variant_SideScrolling/Interfaces",
			"VectorMath/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
