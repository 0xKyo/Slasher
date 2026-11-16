// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Slasher : ModuleRules
{
	public Slasher(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"UMG", "Slate", "SlateCore", "Niagara", "AIModule"
		});

		// Sources are grouped in subfolders; keep #include "SlasherHero.h" working without paths.
		foreach (string Dir in new string[] { "Core", "Characters", "World", "Settings", "UI" })
		{
			PublicIncludePaths.Add(System.IO.Path.Combine(ModuleDirectory, Dir));
		}

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
