[在线体验](https://farnaherry.github.io/HuxerUI-Ink/) · [直接打开画室](https://farnaherry.github.io/HuxerUI-Ink/preview/)

本次发布提供 HuxerUI 水墨主题的交互示例。可以在画室里调墨、题款、落印，切换明暗配色，也可以浏览基础控件、进阶控件、浮层和 8 类共 64 枚 SVG 图标。

| 平台 | 运行方式 |
| --- | --- |
| Windows x86_64 | 完整解压 ZIP，运行 `example_ink.exe`，保留同目录的资源文件夹。 |
| Linux x86_64 | 解压 tar.gz 后运行 `Ink-Preview/AppRun`。需要 GTK 4.14+、libsoup 3 和兼容的 C++ 运行库。 |
| Android arm64-v8a / x86_64 | 安装自签名示例 APK。每次发布使用独立证书，如遇签名冲突需先卸载旧示例。 |
| Web | 解压 ZIP，在该目录运行 `python3 -m http.server 8000`，用浏览器打开 `http://localhost:8000/`。 |

macOS 和 iOS 为可选构建，成功后追加到本页。macOS 提供 Apple Silicon 应用，未经公证。iOS 提供 Apple Silicon 模拟器使用的 .app，无真机签名。
