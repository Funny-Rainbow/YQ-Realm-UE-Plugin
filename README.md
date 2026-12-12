<img src="Resources/Logo.png" alt="YuanQee.AI 元企科技" width="240">

# YQ Realm · 凝境空间 UE 插件

目前支持 Unreal Engine 5.9.0、Windows 64 位、DirectX 12（Shader Model 6）。macOS、Linux 和移动平台尚未适配。

1. 使用预编译 ZIP：将包内的 `YQRealm` 文件夹解压到项目的 `Plugins/`，无需自行编译插件。使用源码：将仓库放入项目的 `Plugins/YQ-Realm-UE-Plugin/`，由项目构建流程编译。
2. 启动项目，在 **Edit → Plugins** 中启用 **YQ Realm**，然后重启编辑器。
3. 将已生成的 3DGS 文件拖入内容浏览器，再把 **3D Gaussian Splat** 资产拖到关卡。可以在关卡中调整位置、旋转、缩放、颜色和裁剪区域。

| 格式 | 支持范围 |
| --- | --- |
| PLY | 标准小端二进制 3DGS PLY。 |
| SPLAT | Antimatter15 无头、每点 32 字节的原版。格式本身只有基础颜色，不含随视角变化的球谐颜色。 |
| SPZ | Niantic v1（半精度坐标）、v2 和 v3（gzip），以及 v4（Zstandard）。使用标准 RUB 坐标，导入时转到与 PLY 一致的 RDF；不应用厂商扩展、地理坐标或自定义坐标声明。 |
| SOG | PlayCanvas v1（含没有 `version` 的旧版）、v2、v3。支持打包的 `.sog` 和分文件的 `meta.json`；分文件导入时，保持元数据及其引用的无损 WebP 在同一目录。只导入显示所需数据。 |

球谐显示最高三阶；SPZ 或 SOG 的四阶资产可导入，显示时保留到三阶。插件提供展示和基础编辑。

SDR 下默认启用 **Preserve source colors in SDR**，保留模型本身的亮度和颜色，并与已经过 UE 调色的场景合成。模型仍会被场景里的不透明物体遮挡。需要让模型跟随场景曝光和调色时，可在项目设置的 **YQRealm Settings** 关闭此项，或运行 `r.YQRealm.PreserveSplatColors 0`。HDR 或启用高斯深度写入时使用场景颜色路径。产品展示建议将屏幕百分比设为 100%，以免内部渲染分辨率降低时损失细节。

渲染器会对亚像素高斯做抗锯齿：扩大采样范围时按面积降低不透明度，避免拉远相机后，小点变成过亮的斑点。

本项目遵守 [Apache 2.0](LICENSE)。第三方许可见 [NOTICES](NOTICES)。
