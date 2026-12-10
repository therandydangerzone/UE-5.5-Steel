// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class First5_5Target : TargetRules
{
	public First5_5Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("First5_5");


        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            // Allows us to add custom arguments without breaking the shared engine environment
            bOverrideBuildEnvironment = true;

            // Explicitly add your custom warning suppression to the target build string
            AdditionalCompilerArguments += " /wd4668";
        }
    }
}
