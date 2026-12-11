// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "GaussianSplattingAssetFactory.generated.h"

UCLASS()
class YQREALMEDITOR_API UGaussianSplattingAssetFactory final : public UFactory
{
    GENERATED_UCLASS_BODY()

    bool FactoryCanImport(const FString& Filename) override;

    UObject* FactoryCreateFile(
        UClass* InClass,
        UObject* InParent,
        FName InName,
        EObjectFlags Flags,
        const FString& Filename,
        const TCHAR* Parms,
        FFeedbackContext* Warn,
        bool& bOutOperationCanceled
    ) override;
};
