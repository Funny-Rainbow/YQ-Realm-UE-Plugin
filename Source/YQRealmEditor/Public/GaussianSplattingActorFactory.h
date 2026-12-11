// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "ActorFactories/ActorFactory.h"
#include "GaussianSplattingActorFactory.generated.h"

UCLASS()
class YQREALMEDITOR_API UGaussianSplattingActorFactory final : public UActorFactory
{
    GENERATED_BODY()

public:
    UGaussianSplattingActorFactory();

    using UActorFactory::SpawnActor;

    bool CanCreateActorFrom(const FAssetData& AssetData, FText& OutErrorMsg) override;

    void PostSpawnActor(UObject* Asset, AActor* NewActor) override;

    UObject* GetAssetFromActorInstance(AActor* ActorInstance) override;
};
