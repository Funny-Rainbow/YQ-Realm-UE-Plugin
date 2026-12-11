// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "AssetDefinition_GaussianSplatting.h"
#include "GaussianSplattingAsset.h"

FText UAssetDefinition_GaussianSplatting::GetAssetDisplayName() const
{
    return NSLOCTEXT("YQRealm", "SplatAssetName", "3D Gaussian Splat");
}

FText UAssetDefinition_GaussianSplatting::GetAssetDescription(const FAssetData& AssetData) const
{
    if (auto Asset = Cast<UGaussianSplattingAsset>(AssetData.GetAsset()))
    {
        return FText::FromString(Asset->GetDescription());
    }
    return FText::GetEmpty();
}

FLinearColor UAssetDefinition_GaussianSplatting::GetAssetColor() const
{
    return FColor::Purple;
}

TSoftClassPtr<UObject> UAssetDefinition_GaussianSplatting::GetAssetClass() const
{
    return UGaussianSplattingAsset::StaticClass();
}

TConstArrayView<FAssetCategoryPath> UAssetDefinition_GaussianSplatting::GetAssetCategories() const
{
    static const FAssetCategoryPath AssetCategories[] = {
        FText::FromName("Gaussian Splatting"),
    };
    return MakeConstArrayView(AssetCategories);
}
