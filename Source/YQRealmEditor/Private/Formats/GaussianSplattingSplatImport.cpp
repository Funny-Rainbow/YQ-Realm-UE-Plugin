// SPDX-License-Identifier: Apache-2.0

#include "Formats/GaussianSplattingImport.h"
#include "HAL/PlatformFileManager.h"

namespace YQRealm::Import
{
namespace
{
float ReadFloat(const uint8* Bytes)
{
    const uint32 Bits = ReadU32(Bytes);
    float Value;
    FMemory::Memcpy(&Value, &Bits, sizeof(Value));
    return Value;
}
}

bool ReadSplat(const FString& Filename, FGaussianSplats& Splats, FString& Error)
{
    // Antimatter15's original headerless format: XYZ, linear scale, RGBA, WXYZ.
    constexpr int32 RecordSize = 32;
    constexpr int32 BatchSize = 4096;
    TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Filename));
    const int64 Size = File ? File->Size() : 0;
    if (Size <= 0 || Size % RecordSize != 0 || !ValidCount(Size / RecordSize))
    {
        return Fail(Error, TEXT("Expected complete 32-byte SPLAT records and a supported point count."));
    }

    const int64 Count = Size / RecordSize;
    Splats.SetNumUninitialized(Count);
    TArray<uint8> Buffer;
    Buffer.SetNumUninitialized(BatchSize * RecordSize);
    for (int64 Start = 0; Start < Count; Start += BatchSize)
    {
        const int32 Batch = int32(FMath::Min<int64>(Count - Start, BatchSize));
        if (!File->Read(Buffer.GetData(), Batch * RecordSize))
        {
            return Fail(Error, TEXT("Truncated SPLAT payload."));
        }
        for (int32 I = 0; I < Batch; ++I)
        {
            const uint8* P = Buffer.GetData() + I * RecordSize;
            const FVector3f Position(ReadFloat(P), ReadFloat(P + 4), ReadFloat(P + 8));
            const FVector3f Scale(ReadFloat(P + 12), ReadFloat(P + 16), ReadFloat(P + 20));
            const FQuat4f Quat(P[29] - 128.f, P[30] - 128.f, P[31] - 128.f, P[28] - 128.f);
            if (!SetSplat(Splats[Start + I], Position, Quat, Scale, RgbBytes(P + 24), P[27] / 255.0f))
            {
                return Fail(Error, TEXT("SPLAT contains a non-finite position or invalid scale."));
            }
        }
    }
    return true;
}
} // namespace YQRealm::Import
