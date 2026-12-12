// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RPGMechanicsSandbox : ModuleRules
{
	public RPGMechanicsSandbox(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"Niagara",
			"UMG",
			"Slate",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks", "GameplayAbilities"
		});

		PrivateDependencyModuleNames.Add( "RPGRules" );

		PublicIncludePaths.AddRange(new string[] {
			"RPGMechanicsSandbox",
			"RPGMechanicsSandbox/Variant_Strategy",
			"RPGMechanicsSandbox/Variant_Strategy/UI",
			"RPGMechanicsSandbox/Variant_TwinStick",
			"RPGMechanicsSandbox/Variant_TwinStick/AI",
			"RPGMechanicsSandbox/Variant_TwinStick/Gameplay",
			"RPGMechanicsSandbox/Variant_TwinStick/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
