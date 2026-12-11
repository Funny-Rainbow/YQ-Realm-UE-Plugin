// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "GaussianSplattingFwd.h"

#include "GameFramework/Actor.h"

#include "GaussianSplattingActor.generated.h"

UCLASS(ComponentWrapperClass)
class YQREALM_API AGaussianSplattingActor final : public AActor
{
    GENERATED_BODY()

public:
    AGaussianSplattingActor();

    UPROPERTY(
        Category = "GaussianSplatting", VisibleAnywhere, BlueprintReadOnly, meta = (ShowInnerProperties, Instanced)
    )
    TObjectPtr<UGaussianSplattingComponent> GaussianSplattingComponent;
};
