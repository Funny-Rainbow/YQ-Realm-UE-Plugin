// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "GaussianSplattingAssetFactory.h"

#include "GaussianSplattingAsset.h"
#include "GaussianSplattingCommon.h"
#include "GaussianSplattingEditorLog.h"
#include "Formats/GaussianSplattingImport.h"
#include "Misc/Paths.h"
#include "PLY/GaussianSplattingPLYReader.h"

UGaussianSplattingAssetFactory::UGaussianSplattingAssetFactory(const FObjectInitializer& ObjectInitializer)
    : Super{ObjectInitializer}
{
    SupportedClass = UGaussianSplattingAsset::StaticClass();
    Formats.Add(TEXT("ply;3D Gaussian Splat PLY"));
    Formats.Add(TEXT("splat;Antimatter15 Gaussian Splat"));
    Formats.Add(TEXT("spz;Niantic SPZ Gaussian Splat"));
    Formats.Add(TEXT("sog;PlayCanvas SOG Gaussian Splat"));
    Formats.Add(TEXT("json;PlayCanvas SOG manifest"));
    bEditorImport = true;
    // Recognized SOG manifests must take precedence over the generic DataTable JSON factory.
    ImportPriority = DefaultImportPriority + 1;
}

bool UGaussianSplattingAssetFactory::FactoryCanImport(const FString& Filename)
{
    const FString Ext = FPaths::GetExtension(Filename).ToLower();
    if (Ext == TEXT("json"))
    {
        return YQRealm::Import::IsSogManifest(Filename);
    }
    return Ext == TEXT("ply") || Ext == TEXT("splat") || Ext == TEXT("spz") || Ext == TEXT("sog");
}

UObject* UGaussianSplattingAssetFactory::FactoryCreateFile(
    UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, const FString& Filename,
    const TCHAR* Parms, FFeedbackContext* Warn, bool& bOutOperationCanceled
)
{
    bOutOperationCanceled = false;
    const FString Ext = FPaths::GetExtension(Filename).ToLower();
    FGaussianSplats Splats;
    int32 MaxSHDegree = 0;
    FString Error;
    bool bRead = false;
    if (Ext == TEXT("ply"))
    {
        MaxSHDegree = YQRealm::GMaxSHOrder - 1;
        bRead = YQRealm::ReadPLY(Filename, Splats, MaxSHDegree);
        Error = TEXT("Invalid or unsupported Gaussian Splat PLY.");
    }
    else if (Ext == TEXT("splat"))
    {
        bRead = YQRealm::Import::ReadSplat(Filename, Splats, Error);
    }
    else if (Ext == TEXT("spz"))
    {
        bRead = YQRealm::Import::ReadSpz(Filename, Splats, MaxSHDegree, Error);
    }
    else if (Ext == TEXT("sog") || (Ext == TEXT("json") && YQRealm::Import::IsSogManifest(Filename)))
    {
        bRead = YQRealm::Import::ReadSog(Filename, Splats, MaxSHDegree, Error);
    }
    else
    {
        return nullptr;
    }
    if (!bRead || Splats.IsEmpty() || MaxSHDegree < 0)
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("Could not import Gaussian Splat '%s': %s"), *Filename, *Error);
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
