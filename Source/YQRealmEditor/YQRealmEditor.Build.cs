// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

using System.IO;
using UnrealBuildTool;

public class YQRealmEditor : ModuleRules
{
    public YQRealmEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
            "Core",
            "CoreUObject",
            "UnrealEd",
            "Engine",
            "AssetDefinition",
        });

        PrivateDependencyModuleNames.AddRange(new string[] {
            "YQRealm",
            "SlateCore",
            "Slate",
            "Json",
            "libzip",
            "zlib",
            "zstd",
        });

        string WebP = Path.Combine(PluginDirectory, "ThirdParty", "libwebp");
        PrivateIncludePaths.Add(Path.Combine(WebP, "include"));
        PublicAdditionalLibraries.Add(Path.Combine(WebP, "Win64", "libwebpdecoder.lib"));
    }
}
