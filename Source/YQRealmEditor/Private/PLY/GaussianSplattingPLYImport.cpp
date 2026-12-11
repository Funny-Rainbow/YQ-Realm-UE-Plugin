// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "GaussianSplattingPLYImport.h"

#include "GaussianSplattingCommon.h"

namespace YQRealm
{

FGaussianSplat ConvertGaussianSplat(
    const FGaussianSplatPLY& InGaussianSplat, const TArray<float>& SH
)
{
    FGaussianSplat GaussianSplat = {};
    {
        FVector3f Scale = {
            FMath::Exp(InGaussianSplat.Scale.X),
            FMath::Exp(InGaussianSplat.Scale.Y),
            FMath::Exp(InGaussianSplat.Scale.Z),
        };
        FTransform3f Transform{
            InGaussianSplat.GetOrientation(),
            InGaussianSplat.Position,
            /* Scale */ FVector3f::OneVector,
        };
        GaussianSplat.Transform.Set(Transform.ToMatrixNoScale(), YQRealm::GGaussianSplatScale * Scale);
    }
    GaussianSplat.Normal = InGaussianSplat.Normal.GetSafeNormal();
    GaussianSplat.AlbedoColor = YQRealm::GSHCoeffData[0] * InGaussianSplat.Color + 0.5f;
    GaussianSplat.AlbedoAlpha = YQRealm::Sigmoid(InGaussianSplat.Opacity);
    GaussianSplat.SetSH(SH);
    return GaussianSplat;
}

}  // namespace YQRealm
