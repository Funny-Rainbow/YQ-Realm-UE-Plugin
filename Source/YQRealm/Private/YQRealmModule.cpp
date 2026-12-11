// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "YQRealmModule.h"

#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "ShaderCore.h"

#define LOCTEXT_NAMESPACE UE_MODULE_NAME

void FYQRealmModule::StartupModule()
{
    FString PluginBaseDir = IPluginManager::Get().FindPlugin(TEXT(UE_PLUGIN_NAME))->GetBaseDir();
    FString PluginShaderSourceDir = FPaths::Combine(PluginBaseDir, TEXT("Shaders"));
    AddShaderSourceDirectoryMapping(TEXT("/Plugin/" UE_PLUGIN_NAME), PluginShaderSourceDir);
}

void FYQRealmModule::ShutdownModule()
{
}

IMPLEMENT_MODULE(
    FYQRealmModule, YQRealm
)

#undef LOCTEXT_NAMESPACE
