This directory contains the public decoder headers and a Win64 static library
built from the [libwebp 1.6.0 release source](https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz).
The source archive SHA-256 is
`e4ab7009bf0629fd11982d4c2aa83964cf244cffba7347ecd39019a9e38c4564`.

To rebuild with Visual Studio 2022 and CMake, extract the archive and run:

```powershell
cmake -S libwebp-1.6.0 -B webp-win64 -G "Visual Studio 17 2022" -A x64 -DBUILD_SHARED_LIBS=OFF -DWEBP_USE_THREAD=OFF -DWEBP_BUILD_ANIM_UTILS=OFF -DWEBP_BUILD_CWEBP=OFF -DWEBP_BUILD_DWEBP=OFF -DWEBP_BUILD_GIF2WEBP=OFF -DWEBP_BUILD_IMG2WEBP=OFF -DWEBP_BUILD_VWEBP=OFF -DWEBP_BUILD_WEBPINFO=OFF -DWEBP_BUILD_WEBPMUX=OFF -DWEBP_BUILD_EXTRAS=OFF
cmake --build webp-win64 --config Release --target webpdecoder
```

Copy `webp-win64/Release/libwebpdecoder.lib` to `Win64/`. Only the editor
module links the decoder; imported UE assets do not require it at runtime.
