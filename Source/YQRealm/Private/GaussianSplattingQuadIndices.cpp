// Copyright 2026 YANDEX LLC
// SPDX-License-Identifier: Apache-2.0
// Modified for YQ Realm UE Plugin.

#include "GaussianSplattingQuadIndices.h"
#include "RHIResourceUtils.h"
#include "GaussianSplattingCommon.h"

namespace YQRealm
{

TGlobalResource<FGaussianSplattingQuadIndices> GQuadIndices;

}  // namespace YQRealm

void FGaussianSplattingQuadIndices::InitRHI(FRHICommandListBase& CmdList)
{
    const uint16 QuadIndexData[] = { 0, 1, 2, 3, 2, 1 };
    static_assert(GetNum(QuadIndexData) == 3 * YQRealm::GTriangleCountPerQuad);
    IndexBufferRHI = UE::RHIResourceUtils::CreateIndexBufferFromArray(
        CmdList,
        TEXT(UE_MODULE_NAME ".QuadIndices"),
        EBufferUsageFlags::Static | EBufferUsageFlags::ShaderResource,
        MakeConstArrayView(QuadIndexData)
    );
    auto ShaderResourceViewDesc =
        FRHIViewDesc::CreateBufferSRV().SetFormat(PF_R16_UINT).SetTypeFromBuffer(IndexBufferRHI);
    ShaderResourceViewRHI = CmdList.CreateShaderResourceView(IndexBufferRHI, ShaderResourceViewDesc);
}

void FGaussianSplattingQuadIndices::ReleaseRHI()
{
    ShaderResourceViewRHI.SafeRelease();
    FIndexBuffer::ReleaseRHI();
}
