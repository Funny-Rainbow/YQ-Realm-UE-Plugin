// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#pragma once

#include "RenderResource.h"
#include "RHIResources.h"

class FGaussianSplattingQuadIndices : public FIndexBuffer
{
public:
    using FIndexBuffer::FIndexBuffer;

    FShaderResourceViewRHIRef ShaderResourceViewRHI;

private:
    void InitRHI(FRHICommandListBase& CmdList) final;
    void ReleaseRHI() final;
};

namespace YQRealm
{

extern TGlobalResource<FGaussianSplattingQuadIndices> GQuadIndices;

}  // namespace YQRealm
