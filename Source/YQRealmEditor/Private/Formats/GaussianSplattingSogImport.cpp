// SPDX-License-Identifier: Apache-2.0
// SOG layout and dequantization are based on PlayCanvas's MIT-licensed splat-transform readers.

#include "Formats/GaussianSplattingImport.h"
#include "GaussianSplattingEditorLog.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

THIRD_PARTY_INCLUDES_START
#include <webp/decode.h>
#include <libzip/zip.h>
THIRD_PARTY_INCLUDES_END

namespace YQRealm::Import
{
namespace
{
constexpr int32 MaxManifestBytes = 1024 * 1024;
constexpr int32 MaxWebpBytes = 256 * 1024 * 1024;
constexpr int64 MaxImagePixels = 32 * 1024 * 1024;
using FObj = TSharedPtr<FJsonObject>;

FObj ObjectField(const FObj& Object, const TCHAR* Name)
{
    const FObj* Value = nullptr;
    return Object && Object->TryGetObjectField(Name, Value) ? *Value : nullptr;
}

bool NumberArray(const FObj& Object, const TCHAR* Name, TArrayView<float> Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    if (!Object || !Object->TryGetArrayField(Name, Values) || Values->Num() != Out.Num())
    {
        return false;
    }
    for (int32 I = 0; I < Out.Num(); ++I)
    {
        double Value;
        if (!(*Values)[I] || !(*Values)[I]->TryGetNumber(Value) || !FMath::IsFinite(float(Value)))
        {
            return false;
        }
        Out[I] = float(Value);
    }
    return true;
}

bool IntField(const FObj& Object, const TCHAR* Name, int32& Out, int32 Min, int32 Max)
{
    double Value;
    if (!Object || !Object->TryGetNumberField(Name, Value) || !(Value >= Min && Value <= Max) || Value != int32(Value))
    {
        return false;
    }
    Out = int32(Value);
    return true;
}

FObj ReadJson(const TArray<uint8>& Bytes)
{
    FString Json;
    FFileHelper::BufferToString(Json, Bytes.GetData(), Bytes.Num());
    FObj Root;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root);
    return Root;
}

bool HasSogFields(const FObj& Root)
{
    return ObjectField(Root, TEXT("means")) && ObjectField(Root, TEXT("scales")) &&
        ObjectField(Root, TEXT("quats")) && ObjectField(Root, TEXT("sh0"));
}

bool LoadSidecar(const FString& Filename, int32 MaxBytes, TArray<uint8>& Out)
{
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Filename, FILEREAD_Silent));
    const int64 Size = File ? File->TotalSize() : 0;
    if (Size <= 0 || Size > MaxBytes)
    {
        return false;
    }
    Out.SetNumUninitialized(int32(Size));
    File->Serialize(Out.GetData(), Size);
    return !File->IsError();
}

struct FZipDeleter
{
    void operator()(zip_t* Zip) const { zip_discard(Zip); }
};

struct FSogFiles
{
    FString Directory;
    TUniquePtr<zip_t, FZipDeleter> Zip;

    bool Open(const FString& Filename)
    {
        if (FPaths::GetExtension(Filename).Equals(TEXT("json"), ESearchCase::IgnoreCase))
        {
            Directory = FPaths::GetPath(Filename);
            return true;
        }
#if PLATFORM_WINDOWS
        // The libzip Windows UTF-16 API preserves Unicode model paths.
        zip_source_t* Source = zip_source_win32w_create(*Filename, 0, -1, nullptr);
        if (!Source)
        {
            return false;
        }
        Zip.Reset(zip_open_from_source(Source, ZIP_RDONLY, nullptr));
        if (!Zip)
        {
            zip_source_free(Source);
        }
#else
        Zip.Reset(zip_open(TCHAR_TO_UTF8(*Filename), ZIP_RDONLY, nullptr));
#endif
        return bool(Zip);
    }

    bool Read(const FString& Name, int32 MaxBytes, TArray<uint8>& Out) const
    {
        // PlayCanvas writes the WebP files next to meta.json. Do not follow paths outside this directory.
        if (Name.IsEmpty() || Name == TEXT(".") || Name == TEXT("..") || Name.Contains(TEXT("/")) ||
            Name.Contains(TEXT("\\")) || Name.Contains(TEXT(":")) || FCString::Strlen(*Name) != Name.Len())
        {
            return false;
        }
        if (!Zip)
        {
            return LoadSidecar(FPaths::Combine(Directory, Name), MaxBytes, Out);
        }
        zip_stat_t Stat;
        zip_stat_init(&Stat);
        if (zip_stat(Zip.Get(), TCHAR_TO_UTF8(*Name), ZIP_FL_ENC_GUESS, &Stat) != 0 ||
            !(Stat.valid & ZIP_STAT_SIZE) || Stat.size == 0 || Stat.size > uint64(MaxBytes))
        {
            return false;
        }
        zip_file_t* Entry = zip_fopen_index(Zip.Get(), Stat.index, 0);
        if (!Entry)
        {
            return false;
        }
        Out.SetNumUninitialized(int32(Stat.size));
        const zip_int64_t ReadBytes = zip_fread(Entry, Out.GetData(), Stat.size);
        uint8 End;
        const bool bComplete = ReadBytes == int64(Stat.size) && zip_fread(Entry, &End, 1) == 0;
        return zip_fclose(Entry) == 0 && bComplete;
    }
};

struct FSogImage
{
    TArray<uint8> Pixels;
    int32 Width = 0;
    int32 Height = 0;

    int64 NumPixels() const { return int64(Width) * Height; }
    const uint8* At(int64 Index) const { return Pixels.GetData() + 4 * Index; }

    bool Read(const FSogFiles& Files, const FObj& Section, int32 Index, int32 MinPixels)
    {
        const TArray<TSharedPtr<FJsonValue>>* Names = nullptr;
        FString Name;
        TArray<uint8> Encoded;
        if (!Section || !Section->TryGetArrayField(TEXT("files"), Names) || !Names->IsValidIndex(Index) ||
            !(*Names)[Index] || !(*Names)[Index]->TryGetString(Name) ||
            !FPaths::GetExtension(Name).Equals(TEXT("webp"), ESearchCase::IgnoreCase) ||
            !Files.Read(Name, MaxWebpBytes, Encoded))
        {
            return false;
        }
        WebPBitstreamFeatures Features{};
        if (WebPGetFeatures(Encoded.GetData(), Encoded.Num(), &Features) != VP8_STATUS_OK ||
            Features.has_animation || Features.format != 2)
        {
            return false;
        }
        Width = Features.width;
        Height = Features.height;
        if (Width <= 0 || Height <= 0 || NumPixels() < MinPixels || NumPixels() > MaxImagePixels)
        {
            return false;
        }
        Pixels.SetNumUninitialized(int32(NumPixels() * 4));
        return WebPDecodeRGBAInto(Encoded.GetData(), Encoded.Num(), Pixels.GetData(), Pixels.Num(), Width * 4) != nullptr;
    }
};

struct FSogQuantization
{
    float Min[4]{};
    float Max[4]{};
    float Codebook[256]{};
    bool bUseCodebook = false;

    bool ReadRange(const FObj& Object, int32 Channels)
    {
        return NumberArray(Object, TEXT("mins"), MakeArrayView(Min, Channels)) &&
            NumberArray(Object, TEXT("maxs"), MakeArrayView(Max, Channels));
    }

    bool Read(const FObj& Object, int32 Version, int32 Channels)
    {
        bUseCodebook = Version >= 2;
        return bUseCodebook ? NumberArray(Object, TEXT("codebook"), MakeArrayView(Codebook)) :
            ReadRange(Object, Channels);
    }

    float Decode(uint8 Byte, int32 Channel) const
    {
        return bUseCodebook ? Codebook[Byte] : FMath::Lerp(Min[Channel], Max[Channel], Byte / 255.0f);
    }

    FVector3f DecodeRgb(const uint8* Bytes) const
    {
        return FVector3f(Decode(Bytes[0], 0), Decode(Bytes[1], 1), Decode(Bytes[2], 2));
    }
};

FQuat4f ReadSogQuaternion(const uint8* Bytes, int32 Version)
{
    if (Version == 3)
    {
        const FVector3f V = (FVector3f(Bytes[0], Bytes[1], Bytes[2]) - FVector3f(128.0f)) / 127.0f;
        const float Radius = V.Size();
        const float HalfPi = 0.5f * UE_PI;
        const float Angle = Radius * HalfPi;
        const FVector3f XYZ = V * (Radius > 1e-8f ? FMath::Sin(Angle) / Radius : HalfPi);
        return FQuat4f(XYZ.X, XYZ.Y, XYZ.Z, FMath::Cos(Angle));
    }
    if (Bytes[3] < 252)
    {
        return FQuat4f::Identity;
    }
    float Q[4]{}; // WXYZ
    const int32 Omitted = Bytes[3] - 252;
    float Sum = 0;
    for (int32 I = 0, C = 0; I < 4; ++I)
    {
        if (I != Omitted)
        {
            Q[I] = (Bytes[C++] / 127.5f - 1.0f) * 0.70710678118f;
            Sum += FMath::Square(Q[I]);
        }
    }
    Q[Omitted] = FMath::Sqrt(FMath::Max(0.0f, 1.0f - Sum));
    return FQuat4f(Q[1], Q[2], Q[3], Q[0]);
}

float UndoPositionLog(float Encoded)
{
    const float Magnitude = FMath::Exp(FMath::Abs(Encoded)) - 1.0f;
    return Encoded < 0.0f ? -Magnitude : Magnitude;
}
}

bool IsSogManifest(const FString& Filename)
{
    TArray<uint8> Bytes;
    return LoadSidecar(Filename, MaxManifestBytes, Bytes) && HasSogFields(ReadJson(Bytes));
}

bool ReadSog(const FString& Filename, FGaussianSplats& Splats, int32& Degree, FString& Error)
{
    FSogFiles Files;
    TArray<uint8> Manifest;
    if (!Files.Open(Filename) ||
        !(Files.Zip ? Files.Read(TEXT("meta.json"), MaxManifestBytes, Manifest) :
            LoadSidecar(Filename, MaxManifestBytes, Manifest)))
    {
        return Fail(Error, TEXT("Could not read SOG meta.json."));
    }
    const FObj Root = ReadJson(Manifest);
    if (!HasSogFields(Root))
    {
        return Fail(Error, TEXT("Not a SOG manifest."));
    }
    int32 Version = 1;
    if (Root->HasField(TEXT("version")) && !IntField(Root, TEXT("version"), Version, 1, 3))
    {
        return Fail(Error, TEXT("Unsupported SOG manifest version."));
    }
    const FObj Means = ObjectField(Root, TEXT("means"));
    const FObj ScaleSection = ObjectField(Root, TEXT("scales"));
    const FObj ColorSection = ObjectField(Root, TEXT("sh0"));
    int32 Count = 0;
    if (Version == 1)
    {
        const TArray<TSharedPtr<FJsonValue>>* Shape = nullptr;
        double Rows;
        if (!Means->TryGetArrayField(TEXT("shape"), Shape) || Shape->IsEmpty() || !(*Shape)[0] ||
            !(*Shape)[0]->TryGetNumber(Rows) || !(Rows >= 4 && Rows <= GChunkLen) || Rows != int32(Rows))
        {
            return Fail(Error, TEXT("Invalid legacy SOG means.shape."));
        }
        Count = int32(Rows);
    }
    else if (!IntField(Root, TEXT("count"), Count, 4, int32(GChunkLen)))
    {
        return Fail(Error, TEXT("Invalid SOG point count."));
    }

    FSogQuantization MeansQuant, ScaleQuant, ColorQuant;
    if (!MeansQuant.ReadRange(Means, 3) || !ScaleQuant.Read(ScaleSection, Version, 3) ||
        !ColorQuant.Read(ColorSection, Version, 4))
    {
        return Fail(Error, TEXT("Invalid SOG ranges or codebook."));
    }
    FSogImage Lo, Hi, Rot, Scale, Color;
    if (!Lo.Read(Files, Means, 0, Count) || !Hi.Read(Files, Means, 1, Count) ||
        !Rot.Read(Files, ObjectField(Root, TEXT("quats")), 0, Count) ||
        !Scale.Read(Files, ScaleSection, 0, Count) || !Color.Read(Files, ColorSection, 0, Count))
    {
        return Fail(Error, TEXT("Missing, corrupt, or incompatible SOG lossless WebP data."));
    }
    const FObj SHSection = ObjectField(Root, TEXT("shN"));
    FSogImage Centroids, Labels;
    FSogQuantization SHQuant;
    int32 StoredDegree = 0, StoredCoeffs = 0, PaletteCount = 0;
    if (Root->HasField(TEXT("shN")))
    {
        if (!Centroids.Read(Files, SHSection, 0, 1) || !Labels.Read(Files, SHSection, 1, Count))
        {
            return Fail(Error, TEXT("Invalid SOG SH textures."));
        }
        if (Version == 1)
        {
            StoredDegree = Centroids.Width == 192 ? 1 : Centroids.Width == 512 ? 2 : Centroids.Width == 960 ? 3 : 0;
            double Min, Max;
            if (!StoredDegree || !SHSection->TryGetNumberField(TEXT("mins"), Min) ||
                !SHSection->TryGetNumberField(TEXT("maxs"), Max) ||
                !FMath::IsFinite(float(Min)) || !FMath::IsFinite(float(Max)))
            {
                return Fail(Error, TEXT("Invalid legacy SOG SH palette."));
            }
            SHQuant.Min[0] = float(Min);
            SHQuant.Max[0] = float(Max);
            PaletteCount = FMath::Min(65536, Centroids.Height * 64);
        }
        else if (!IntField(SHSection, TEXT("bands"), StoredDegree, 1, Version == 3 ? 4 : 3) ||
            !IntField(SHSection, TEXT("count"), PaletteCount, 1, 65536) ||
            !SHQuant.Read(SHSection, Version, 1))
        {
            return Fail(Error, TEXT("Invalid SOG SH metadata."));
        }
        StoredCoeffs = SHCount(StoredDegree);
        if (Centroids.Width != 64 * StoredCoeffs || PaletteCount > Centroids.Height * 64)
        {
            return Fail(Error, TEXT("SOG SH palette does not match its metadata."));
        }
    }
    Degree = FMath::Min(StoredDegree, GMaxSHOrder - 1);
    if (Degree != StoredDegree)
    {
        UE_LOG(LogYQRealmEditor, Warning, TEXT("SOG SH degree %d reduced to %d."), StoredDegree, Degree);
    }

    const int32 Coeffs = SHCount(Degree);
    Splats.SetNumUninitialized(Count);
    for (int32 I = 0; I < Count; ++I)
    {
        const uint8* L = Lo.At(I);
        const uint8* H = Hi.At(I);
        FVector3f Pos;
        for (int32 C = 0; C < 3; ++C)
        {
            const float U = (int32(L[C]) | (int32(H[C]) << 8)) / 65535.f;
            Pos[C] = UndoPositionLog(FMath::Lerp(MeansQuant.Min[C], MeansQuant.Max[C], U));
        }
        const uint8* C0 = Color.At(I);
        const float Alpha = Version == 1 ? Sigmoid(ColorQuant.Decode(C0[3], 3)) :
            Version == 2 ? C0[3] / 255.0f : FMath::Square(C0[3] / 204.0f);
        FGaussianSplat& Splat = Splats[I];
        if (!SetSplat(Splat, Pos, ReadSogQuaternion(Rot.At(I), Version), ExpScale(ScaleQuant.DecodeRgb(Scale.At(I))),
            DcToColor(ColorQuant.DecodeRgb(C0)), Alpha))
        {
            return Fail(Error, TEXT("SOG contains a non-finite splat or invalid scale."));
        }
        if (Coeffs > 0)
        {
            const uint8* Label = Labels.At(I);
            const int32 Index = Label[0] | (int32(Label[1]) << 8);
            if (Index >= PaletteCount)
            {
                return Fail(Error, TEXT("SOG SH label is outside the palette."));
            }
            const int64 Base = (Index / 64) * int64(Centroids.Width) + (Index % 64) * StoredCoeffs;
            for (int32 C = 0; C < Coeffs; ++C)
            {
                const uint8* Sh = Centroids.At(Base + C);
                Splat.SH[C] = FVector3f(SHQuant.Decode(Sh[0], 0), SHQuant.Decode(Sh[1], 0),
                    SHQuant.Decode(Sh[2], 0)) * GSHCoeffData[C + 1];
                if (Splat.SH[C].ContainsNaN())
                {
                    return Fail(Error, TEXT("Invalid SOG SH coefficient."));
                }
            }
        }
    }
    return true;
}
} // namespace YQRealm::Import
