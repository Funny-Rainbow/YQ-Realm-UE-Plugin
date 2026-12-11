// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "CoreMinimal.h"
#include "GaussianSplat.h"

namespace YQRealm
{

bool ReadPLY(const FString& Filename, FGaussianSplats& GaussianSplatData, int32& MaxSHDegree);

}  // namespace YQRealm
