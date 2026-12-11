# YQ Realm · 凝境空间 UE 插件

适配目标为 Unreal Engine 5.9、Windows 64 位、DirectX 12（Shader Model 6）。

1. 将仓库放入项目的 `Plugins/YQ-Realm-UE-Plugin/`，使用 Visual Studio 2022 17.14 的 C++ 工具链、Windows SDK 10.0.26100 和 .NET Framework 4.8 SDK 编译。
2. 启动项目，在 **Edit → Plugins** 中启用 **YQ Realm**，然后重启编辑器。
3. 将已生成的 3DGS `.ply` 导入内容浏览器，再把 **3D Gaussian Splat** 资产拖到关卡。可以在关卡中调整位置、旋转、缩放、颜色和裁剪区域。

支持标准小端二进制 3DGS PLY，含位置、颜色、不透明度、缩放和旋转字段。本插件只处理已生成的 Gaussian Splat 资产，无重建或训练功能。

基于 [YaGS](https://github.com/yandex/yags/tree/31838d17534e3a787febf0a09c6f466be210bb48)，源代码使用 [Apache 2.0](LICENSE)。上游作者和声明见 [AUTHORS](AUTHORS) 和 [NOTICES](NOTICES)。Apache 2.0 许可证不授予元企 Logo 的商标使用权。
