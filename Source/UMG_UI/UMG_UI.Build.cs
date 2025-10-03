// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class UMG_UI : ModuleRules
{
	public UMG_UI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"UMG",
			"ModelViewViewModel",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"ToolMenus",
			"Json"
		});
	}
}
