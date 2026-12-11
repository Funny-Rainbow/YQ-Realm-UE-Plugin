// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

using UnrealBuildTool;
using System.IO;

public class YQRealm : ModuleRules
{
    public YQRealm(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "RHI",
            "RenderCore",
            "Engine",
            "DeveloperSettings",
        });

        PrivateDependencyModuleNames.AddRange(new string[] {
            "CoreUObject",
            "Renderer",
            "Projects",
            "GeometryCore",
        });

        PrivateIncludePaths.Add(Path.Combine(GetModuleDirectory("Renderer"), "Internal"));
    }
}
