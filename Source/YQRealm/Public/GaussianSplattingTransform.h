// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "CoreMinimal.h"
#include "Matrix3x4.h"

namespace YQRealm
{

inline constexpr float GGaussianSplatScale = 4.0f * UE_SQRT_2;

}  // namespace YQRealm

#pragma pack(push, 1)

struct YQREALM_API FGaussianSplattingTransform
{
    decltype(FMatrix3x4::M) Transform;  // Rotation * Translation
    FVector3f Scale;

    void Set(const FMatrix44f& InTransform, const FVector3f& InScale);

    FQuat4f GetRotation() const;
    FVector3f GetTranslation() const;
};

static_assert(std::is_standard_layout_v<FGaussianSplattingTransform>);
static_assert(std::is_trivially_copyable_v<FGaussianSplattingTransform>);

#pragma pack(pop)
