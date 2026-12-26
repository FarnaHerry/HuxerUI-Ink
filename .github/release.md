[在线体验](https://farnaherry.github.io/HuxerUI-Ink/) · [直接打开画室](https://farnaherry.github.io/HuxerUI-Ink/preview/)

## 0.1.1 更新

- 图标库从 12 枚扩展到 [8 类共 64 枚 SVG 图标](https://farnaherry.github.io/HuxerUI-Ink/#icons)。支持分类搜索、六档尺寸、朱砂配色和放大预览。在详情中可复制 C++ 名称和 SVG 源码，支持文件导出的平台还可保存 SVG。
- 图标页按可见区域加载按钮，减少快速滚动和悬停时的重复绘制。
- 进度条加入干笔笔触，树形控件加入纸纹、淡墨选中背景和朱砂标记。
- 适配 HuxerUI 0.9.7，修复在 Linux Wayland 下通过 mcpp 启动示例时任务栏图标缺失的问题。

## 运行 Ink Preview

| 平台 | 运行方式 |
| --- | --- |
| Windows x86_64 | 完整解压 ZIP，运行 `example_ink.exe`，保留同目录的资源文件夹。 |
| Linux x86_64 | 解压 tar.gz 后运行 `Ink-Preview/AppRun`。需要 GTK 4.14+、libsoup 3 和兼容的 C++ 运行库。 |
| Android arm64-v8a / x86_64 | 安装自签名示例 APK。每次发布使用独立证书，如遇签名冲突需先卸载旧示例。 |
| Web | 解压 ZIP，在该目录运行 `python3 -m http.server 8000`，用浏览器打开 `http://localhost:8000/`。 |

macOS 和 iOS 为可选构建，成功后追加到本页。macOS 提供 Apple Silicon 应用，未经公证。iOS 提供 Apple Silicon 模拟器使用的 .app，无真机签名。
