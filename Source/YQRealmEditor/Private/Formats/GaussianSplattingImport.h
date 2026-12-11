// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "GaussianSplat.h"

namespace YQRealm::Import
{

bool ReadSplat(const FString& Filename, FGaussianSplats& Splats, FString& Error);
bool ReadSpz(const FString& Filename, FGaussianSplats& Splats, int32& Degree, FString& Error);
bool ReadSog(const FString& Filename, FGaussianSplats& Splats, int32& Degree, FString& Error);
bool IsSogManifest(const FString& Filename);

inline bool Fail(FString& Error, const TCHAR* Message)
{
    Error = Message;
    return false;
}

inline bool ValidCount(uint64 Count)
{
    return Count >= 4 && Count <= uint64(GChunkLen);
}

inline uint32 ReadU32(const uint8* Bytes)
{
    return uint32(Bytes[0]) | (uint32(Bytes[1]) << 8) | (uint32(Bytes[2]) << 16) | (uint32(Bytes[3]) << 24);
}

inline uint32 ReadU24(const uint8* Bytes)
{
    return uint32(Bytes[0]) | (uint32(Bytes[1]) << 8) | (uint32(Bytes[2]) << 16);
}

inline uint64 ReadU64(const uint8* Bytes)
{
    return uint64(ReadU32(Bytes)) | (uint64(ReadU32(Bytes + 4)) << 32);
}

inline FVector3f RgbBytes(const uint8* Bytes)
{
    return FVector3f(Bytes[0], Bytes[1], Bytes[2]) * (1.0f / 255.0f);
}

inline FVector3f DcToColor(const FVector3f& Dc)
{
    return FVector3f(0.5f) + GSHCoeffData[0] * Dc;
}

inline FVector3f ExpScale(const FVector3f& Scale)
{
    return FVector3f(FMath::Exp(Scale.X), FMath::Exp(Scale.Y), FMath::Exp(Scale.Z));
}

inline bool SetSplat(
    FGaussianSplat& Splat, const FVector3f& Position, FQuat4f Quat, const FVector3f& LinearScale,
    const FVector3f& Color, float Opacity
)
{
    const FVector3f Scale = GGaussianSplatScale * LinearScale;
    if (Position.ContainsNaN() || Scale.ContainsNaN() || Scale.GetMin() <= 0.0f ||
        Color.ContainsNaN() || !FMath::IsFinite(Opacity))
    {
        return false;
    }
    Quat.Normalize();
    Splat = {};
    const FTransform3f Transform(Quat, Position, FVector3f::OneVector);
    Splat.Transform.Set(Transform.ToMatrixNoScale(), Scale);
    Splat.AlbedoColor = Color;
    Splat.AlbedoAlpha = Opacity;
    return true;
}

inline int32 SHCount(int32 Degree)
{
    return Degree * (Degree + 2);
}

} // namespace YQRealm::Import
