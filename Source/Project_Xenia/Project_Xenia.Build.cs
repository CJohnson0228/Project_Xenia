// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Project_Xenia : ModuleRules
{
	public Project_Xenia(ReadOnlyTargetRules Target) : base(Target)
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

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Project_Xenia",
			"Project_Xenia/Variant_Platforming",
			"Project_Xenia/Variant_Platforming/Animation",
			"Project_Xenia/Variant_Combat",
			"Project_Xenia/Variant_Combat/AI",
			"Project_Xenia/Variant_Combat/Animation",
			"Project_Xenia/Variant_Combat/Gameplay",
			"Project_Xenia/Variant_Combat/Interfaces",
			"Project_Xenia/Variant_Combat/UI",
			"Project_Xenia/Variant_SideScrolling",
			"Project_Xenia/Variant_SideScrolling/AI",
			"Project_Xenia/Variant_SideScrolling/Gameplay",
			"Project_Xenia/Variant_SideScrolling/Interfaces",
			"Project_Xenia/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
