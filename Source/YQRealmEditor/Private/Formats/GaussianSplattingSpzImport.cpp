// SPDX-License-Identifier: Apache-2.0
// SPZ layout and dequantization are based on Niantic Spatial's MIT-licensed SPZ specification and reader.

#include "Formats/GaussianSplattingImport.h"
#include "GaussianSplattingEditorLog.h"
#include "Math/Float16.h"
#include "Misc/FileHelper.h"

THIRD_PARTY_INCLUDES_START
#include <zlib.h>
#include <zstd.h>
THIRD_PARTY_INCLUDES_END

namespace YQRealm::Import
{
namespace
{
constexpr uint32 SpzMagic = 0x5053474E; // NGSP
constexpr int32 LegacyHeaderSize = 16;
constexpr int32 ZstdHeaderSize = 32;
constexpr int32 StreamCount = 6;

struct FSpzLayout
{
    int32 Version = 0;
    int32 Count = 0;
    int32 Degree = 0;
    int32 FractionalBits = 0;
    uint8 Flags = 0;
    int32 Strides[StreamCount]{};
    int64 Sizes[StreamCount]{};
    const uint8* Data[StreamCount]{};

    bool Parse(const uint8* Header, bool bGzip, FString& Error)
    {
        const uint32 V = ReadU32(Header + 4);
        if (ReadU32(Header) != SpzMagic || (bGzip ? (V < 1 || V > 3) : V != 4))
        {
            return Fail(Error, TEXT("Unsupported SPZ version or invalid NGSP header."));
        }
        const uint32 N = ReadU32(Header + 8);
        Version = int32(V);
        Degree = Header[12];
        FractionalBits = Header[13];
        Flags = Header[14];
        if (!ValidCount(N) || Degree > 4 || (Version != 1 && FractionalBits > 24))
        {
            return Fail(Error, TEXT("Invalid SPZ point count, SH degree, or position precision."));
        }
        Count = int32(N);
        Strides[0] = Version == 1 ? 6 : 9;
        Strides[1] = 1;
        Strides[2] = Strides[3] = 3;
        Strides[4] = Version < 3 ? 3 : 4;
        Strides[5] = SHCount(Degree) * 3;
        for (int32 I = 0; I < StreamCount; ++I)
        {
            Sizes[I] = int64(Count) * Strides[I];
        }
        return true;
    }
};

bool ReadGzip(TArray<uint8>& File, FSpzLayout& Layout, TArray<uint8>& Decoded, FString& Error)
{
    z_stream Z{};
    Z.next_in = File.GetData();
    Z.avail_in = File.Num();
    if (inflateInit2(&Z, MAX_WBITS + 16) != Z_OK)
    {
        return Fail(Error, TEXT("Could not initialize SPZ gzip decoder."));
    }
    const bool bRead = [&]()
    {
        uint8 Header[LegacyHeaderSize];
        Z.next_out = Header;
        Z.avail_out = sizeof(Header);
        if (inflate(&Z, Z_NO_FLUSH) != Z_OK || Z.avail_out != 0)
        {
            return Fail(Error, TEXT("Could not read SPZ gzip header."));
        }
        if (!Layout.Parse(Header, true, Error))
        {
            return false;
        }
        int64 Total = 0;
        for (const int64 Size : Layout.Sizes)
        {
            Total += Size;
        }
        if (Total >= MAX_int32 || Total > int64(File.Num()) * 1024)
        {
            return Fail(Error, TEXT("SPZ gzip payload exceeds the supported size."));
        }
        Decoded.SetNumUninitialized(int32(Total));
        Z.next_out = Decoded.GetData();
        Z.avail_out = uint32(Total);
        int32 Status = inflate(&Z, Z_NO_FLUSH);
        if ((Status != Z_OK && Status != Z_STREAM_END) || Z.avail_out != 0)
        {
            return Fail(Error, TEXT("Truncated or corrupt SPZ gzip payload."));
        }
        // Finish the member so zlib validates the CRC. Discard optional legacy extension bytes.
        int64 ExtraBytes = 0;
        uint8 Scratch[4096];
        while (Status == Z_OK)
        {
            Z.next_out = Scratch;
            Z.avail_out = sizeof(Scratch);
            Status = inflate(&Z, Z_NO_FLUSH);
            ExtraBytes += sizeof(Scratch) - Z.avail_out;
            if ((ExtraBytes != 0 && !(Layout.Flags & 2)) || ExtraBytes > 16 * 1024 * 1024)
            {
                return Fail(Error, TEXT("Unexpected or oversized SPZ gzip extension data."));
            }
        }
        if (Status != Z_STREAM_END || Z.avail_in != 0)
        {
            return Fail(Error, TEXT("Invalid SPZ gzip checksum or trailing data."));
        }
        const uint8* Cursor = Decoded.GetData();
        for (int32 I = 0; I < StreamCount; ++I)
        {
            Layout.Data[I] = Cursor;
            Cursor += Layout.Sizes[I];
        }
        return true;
    }();
    inflateEnd(&Z);
    return bRead;
}

bool ReadZstd(const TArray<uint8>& File, FSpzLayout& Layout, TArray<uint8> (&Decoded)[StreamCount], FString& Error)
{
    if (File.Num() < ZstdHeaderSize)
    {
        return Fail(Error, TEXT("Truncated SPZ v4 header."));
    }
    const uint8* Header = File.GetData();
    if (!Layout.Parse(Header, false, Error))
    {
        return false;
    }
    const int32 N = Header[15];
    const uint32 Toc = ReadU32(Header + 16);
    const uint64 FileSize = uint64(File.Num());
    uint64 Offset = uint64(Toc) + uint64(N) * 16;
    if (N != (Layout.Degree == 0 ? 5 : 6) || Toc < ZstdHeaderSize || Offset > FileSize ||
        (Toc > ZstdHeaderSize && !(Layout.Flags & 2)) || uint64(Layout.Count) * 9 > FileSize * 1024)
    {
        return Fail(Error, TEXT("Invalid SPZ v4 table of contents."));
    }
    for (int32 I = 0; I < N; ++I)
    {
        const uint8* Entry = Header + Toc + I * 16;
        const uint64 Compressed = ReadU64(Entry);
        const uint64 Uncompressed = ReadU64(Entry + 8);
        if (Compressed == 0 || Compressed > FileSize - Offset || Uncompressed != uint64(Layout.Sizes[I]) ||
            Uncompressed >= MAX_int32)
        {
            return Fail(Error, TEXT("Invalid SPZ v4 stream size."));
        }
        const uint8* Source = Header + Offset;
        const size_t FrameSize = ZSTD_findFrameCompressedSize(Source, size_t(Compressed));
        if (ZSTD_isError(FrameSize) || (FrameSize != Compressed && (I != N - 1 || !(Layout.Flags & 2))))
        {
            return Fail(Error, TEXT("Corrupt SPZ v4 Zstandard frame."));
        }
        Decoded[I].SetNumUninitialized(int32(Uncompressed));
        const size_t Size = ZSTD_decompress(Decoded[I].GetData(), size_t(Uncompressed), Source, FrameSize);
        if (ZSTD_isError(Size) || Size != Uncompressed)
        {
            return Fail(Error, TEXT("Could not decompress SPZ v4 attribute stream."));
        }
        Layout.Data[I] = Decoded[I].GetData();
        Offset += Compressed;
    }
    return Offset == FileSize || Fail(Error, TEXT("Unexpected bytes after the SPZ v4 streams."));
}

float ReadPosition(const uint8* P, int32 Version, float Scale)
{
    if (Version == 1)
    {
        FFloat16 Half;
        Half.Encoded = uint16(P[0]) | (uint16(P[1]) << 8);
        return Half.GetFloat();
    }
    const int32 Bits = int32(ReadU24(P));
    return float(Bits >= 0x800000 ? Bits - 0x1000000 : Bits) * Scale;
}

FQuat4f ReadQuaternion(const uint8* P, int32 Version)
{
    float Q[4]{};
    int32 Missing = 3;
    if (Version < 3)
    {
        for (int32 C = 0; C < 3; ++C)
        {
            Q[C] = P[C] / 127.5f - 1.0f;
        }
    }
    else
    {
        uint32 Packed = ReadU32(P);
        Missing = int32(Packed >> 30);
        for (int32 C = 3; C >= 0; --C)
        {
            if (C != Missing)
            {
                Q[C] = float(Packed & 511) * (0.70710678118f / 511.0f) * ((Packed & 512) ? -1.0f : 1.0f);
                Packed >>= 10;
            }
        }
    }
    Q[Missing] = FMath::Sqrt(FMath::Max(0.0f, 1.0f - FMath::Square(Q[0]) -
        FMath::Square(Q[1]) - FMath::Square(Q[2]) - FMath::Square(Q[3])));
    // Default SPZ RUB to the same RDF model space used by PLY (180 degrees about X).
    return FQuat4f(Q[0], -Q[1], -Q[2], Q[3]);
}
}

bool ReadSpz(const FString& Filename, FGaussianSplats& Splats, int32& Degree, FString& Error)
{
    TArray<uint8> File;
    if (!FFileHelper::LoadFileToArray(File, *Filename) || File.Num() < 2)
    {
        return Fail(Error, TEXT("Could not read SPZ file."));
    }
    FSpzLayout Layout;
    TArray<uint8> Legacy;
    TArray<uint8> Streams[StreamCount];
    const bool bGzip = File[0] == 0x1f && File[1] == 0x8b;
    if (!(bGzip ? ReadGzip(File, Layout, Legacy, Error) : ReadZstd(File, Layout, Streams, Error)))
    {
        return false;
    }
    File.Empty();
    if (Layout.Flags & 2)
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("SPZ vendor extensions are ignored; using standard RUB axes."));
    }
    Degree = FMath::Min(Layout.Degree, GMaxSHOrder - 1);
    if (Degree != Layout.Degree)
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("SPZ SH degree %d reduced to %d."), Layout.Degree, Degree);
    }
    // Parity of each real SH basis function under (x, y, z) -> (x, -y, -z).
    constexpr float SHSign[] = {-1, -1, 1, -1, 1, 1, -1, 1, -1, 1, -1, -1, 1, -1, 1};
    const int32 NumSH = SHCount(Degree);
    const int32 PositionBytes = Layout.Strides[0] / 3;
    const float PositionScale = 1.0f / float(1u << (Layout.Version == 1 ? 0 : Layout.FractionalBits));
    Splats.SetNumUninitialized(Layout.Count);
    for (int32 I = 0; I < Layout.Count; ++I)
    {
        const uint8* P = Layout.Data[0] + int64(I) * Layout.Strides[0];
        const FVector3f Position(ReadPosition(P, Layout.Version, PositionScale),
            -ReadPosition(P + PositionBytes, Layout.Version, PositionScale),
            -ReadPosition(P + 2 * PositionBytes, Layout.Version, PositionScale));
        const FVector3f Scale = ExpScale(RgbBytes(Layout.Data[3] + I * 3) * (255.0f / 16.0f) - FVector3f(10.0f));
        const FVector3f Dc = (RgbBytes(Layout.Data[2] + I * 3) - FVector3f(0.5f)) / 0.15f;
        const FQuat4f Quat = ReadQuaternion(Layout.Data[4] + int64(I) * Layout.Strides[4], Layout.Version);
        FGaussianSplat& Splat = Splats[I];
        if (!SetSplat(Splat, Position, Quat, Scale, DcToColor(Dc), Layout.Data[1][I] / 255.0f))
        {
            return Fail(Error, TEXT("SPZ contains a non-finite splat."));
        }
        for (int32 C = 0; C < NumSH; ++C)
        {
            const uint8* Sh = Layout.Data[5] + int64(I) * Layout.Strides[5] + C * 3;
            Splat.SH[C] = FVector3f(Sh[0] - 128.f, Sh[1] - 128.f, Sh[2] - 128.f) *
                (GSHCoeffData[C + 1] * SHSign[C] / 128.0f);
        }
    }
    return true;
}
} // namespace YQRealm::Import
