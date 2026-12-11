// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class YQREALM_API FYQRealmModule final : public IModuleInterface
{
    void StartupModule() override;
    void ShutdownModule() override;
};
