// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RPGRules : ModuleRules
{
	public RPGRules(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.Add( "Core" );
	}
}
