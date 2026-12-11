// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "GaussianSplattingActor.h"

#include "GaussianSplattingCommon.h"
#include "GaussianSplattingComponent.h"
#include "GaussianSplattingSubsystem.h"

AGaussianSplattingActor::AGaussianSplattingActor()
{
    GaussianSplattingComponent = CreateDefaultSubobject<UGaussianSplattingComponent>(TEXT(UE_MODULE_NAME "Component"));
    RootComponent = GaussianSplattingComponent;
    AddActorLocalTransform(YQRealm::DefaultModelTransform);
}
