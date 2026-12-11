// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "GaussianSplattingAssetFactory.h"

#include "GaussianSplattingAsset.h"
#include "GaussianSplattingCommon.h"
#include "GaussianSplattingEditorLog.h"
#include "Misc/Paths.h"
#include "PLY/GaussianSplattingPLYReader.h"

UGaussianSplattingAssetFactory::UGaussianSplattingAssetFactory(const FObjectInitializer& ObjectInitializer)
    : Super{ObjectInitializer}
{
    SupportedClass = UGaussianSplattingAsset::StaticClass();
    Formats.Add(TEXT("ply;3D Gaussian Splat PLY"));
    bEditorImport = true;
    ImportPriority = 1;
}

UObject* UGaussianSplattingAssetFactory::FactoryCreateFile(
    UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, const FString& Filename,
    const TCHAR* Parms, FFeedbackContext* Warn, bool& bOutOperationCanceled
)
{
    bOutOperationCanceled = false;
    if (!FPaths::GetExtension(Filename).Equals(TEXT("ply"), ESearchCase::IgnoreCase))
    {
        return nullptr;
    }

    FGaussianSplats Splats;
    int32 MaxSHDegree = YQRealm::GMaxSHOrder - 1;
    if (!YQRealm::ReadPLY(Filename, Splats, MaxSHDegree) || Splats.IsEmpty() || MaxSHDegree < 0)
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("Could not import 3D Gaussian Splat PLY '%s'"), *Filename);
        return nullptr;
    }

    auto* Asset = NewObject<UGaussianSplattingAsset>(InParent, InClass, InName, Flags | RF_Transactional);
    if (!Asset->LoadData(MoveTemp(Splats), MaxSHDegree))
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("Could not load splat data from '%s'"), *Filename);
        return nullptr;
    }
    return Asset;
}
