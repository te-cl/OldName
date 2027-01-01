# 旧名字

当前版本：0.2.35（内部测试版）。含AI生成内容。

## 关于本作

《旧名字》是一部第一人称像素风中文视觉小说，共十八章、六十一个结局与十五道解谜。故事发生在虚构的完美民主共和国，围绕被抹去的旧国名、八枚铅字与一口静默钟展开。作品提供 Windows 与 Android 两个版本。

## 下载与安装

请访问 [https://github.com/te-cl/OldName/releases/tag/v0.2.35](https://github.com/te-cl/OldName/releases/tag/v0.2.35) 按设备下载安装包。安装步骤、操作说明与常见问题见 [`内测说明.md`](内测说明.md)。首次运行如出现系统安全提示，按该说明处理。各版本更新记录见 [`CHANGELOG.md`](CHANGELOG.md)。

## 内容与玩法

- 18 章正文，10 个主要结局与 51 个分支结局，共 61 个结局。
- 15 道解谜，答对后把线索写入剧情变量。
- 双文本框呈现口是心非，画面内另有手机、电视、公共屏与广播面板。
- 36 个程序绘制背景、16 个代码动画、15 首配乐、37 个合成音效。
- 300 个手动存档位与 1 个自动存档，结局统计跨存档保留。
- Windows 与 Android 均为 C++ 原生引擎。Windows 版为 32 位 Win32/GDI 静态构建，兼容 Windows XP SP3 及以上；Android 版由 NDK 编译，支持触屏与手机、平板等比适配。两版都会在启动后后台检查新版本并在主菜单提示，设置页可手动下载安装更新。

## 目录

| 路径 | 内容 |
|---|---|
| `script/` | VNScript 剧本，18 个章节文件、`be.vns`、`endings.vns` |
| `data/` | 章节、结局、角色、背景、配乐、音效、变量与界面数据 |
| `art/` | C++ 立绘代码、参考图、三视图、表情表与图标 |
| `game/` | Windows 原生引擎源码 `src/`、运行数据 `data/` 与 `build.bat` |
| `android/` | Android 原生工程，`native/` 为 C++ 入口与软渲染点阵字体，`app/` 为 Java 壳与资源 |
| `installer/` | Windows 安装包脚本与说明文件 |
| `novella/` | 中篇小说 Markdown |

## 运行 Windows 原生版

请从 GitHub Releases 下载 `OldName-0.2.35-setup.exe` 或 `OldName-0.2.35-win32.zip` 运行。免安装包完整解压后双击 `OldName.exe` 或 `start.bat`，`data/` 必须与 `OldName.exe` 位于同一层目录，不可仅复制可执行文件。

存档默认写入 `%APPDATA%\OldName\save`，该目录不可写时回退至 `OldName.exe` 同目录的 `save/`。

## 编译 Windows 引擎源码

需要 32 位 MinGW（`g++` 与 `windres`）。在 `game/` 目录执行 `build.bat` 可编译 `game/src/` 下的引擎源码；可通过环境变量 `MINGW_BIN` 指定工具链的 bin 目录。编译选项固定为 32 位、`_WIN32_WINNT=0x0501`、静态链接 libgcc 与 libstdc++。

编译引擎前需先备好 `game/data/` 运行数据（仓库已收录 `story.rt` 等数据文件与 `music/` 下的 15 首配乐）。安装包使用 NSIS 脚本 `installer/OldName.nsi` 生成。

## 0.2.35 内部测试版发布包

GitHub Releases 的 [`v0.2.35`](https://github.com/te-cl/OldName/releases/tag/v0.2.35) 附带以下六个下载包（含两个无配乐版本，缺少 MP3 时自动静音降级）与一个供程序更新页使用的差量更新包；安装说明见 [`内测说明.md`](内测说明.md)：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `OldName-0.2.35-setup.exe` | 103,484,128 字节 | `264da97527badf94695d1bfe1bdc8263ea0af5a3cddd94fcbcd3d4c149443552` |
| `OldName-0.2.35-nomusic-setup.exe` | 924,752 字节 | `ecb6319596d460406b7dfaa32bea0e9701c2c9f9653bef4a1dfba92990792b56` |
| `OldName-0.2.35-win32.zip` | 104,553,832 字节 | `f53fe99605edd168be1272b0b9f7548b0b05065504eaeb189c9f6d738d46e007` |
| `OldName-0.2.35-nomusic-win32.zip` | 1,316,522 字节 | `8ec96b30e5328f572292c7b191e6841603073081eaa229bc7fc4e9e1e1f766e2` |
| `OldName-0.2.35.apk` | 114,129,333 字节 | `1461dd52198020a29af4da9540be4b44ae3e4672805c58eb0e762c40a4e3f572` |
| `OldName-0.2.35-nomusic.apk` | 10,888,588 字节 | `85014049b66a5c3268b2f65c02daf5bc4b0b28661c4edad7eb33f9fdc241cf02` |
| `OldName-0.2.35-delta.zip` | 1,557,916 字节 | `de31ee299b13977f2d54787c826219b88b24c87e31c0252775191b456d56fd18` |

## 许可

剧本、世界、人物、立绘、界面与文档为本作原创。程序源码采用 GNU AGPL-3.0，仓库根目录的 `LICENSE` 为许可全文，变更记录见 `CHANGELOG.md`。

本版本为内部测试版，仓库同步收录 15 首配乐录音，仅供内部测试与试听。录音权利属于原演奏者与发行方。公开发行或商用前，须为录音取得相应授权，或替换为自录、CC0 或明确许可的录音。第三方组件、配乐来源与许可状态见 [`THIRD_PARTY.md`](THIRD_PARTY.md)。

第九章半的十段引文来自马克思、恩格斯、列宁、斯大林、毛泽东的著作；旧 17 章题记沿用虚构作者署名。旧旗与选择之徽为虚构设计，不影射任何现实标志。

## 仓库说明

- 构建产物与中间目录不纳入版本控制：`dist/`、`installer/staging/`、`installer/nsis/`、`game/build/`、`game/work/` 等。
- 本仓库保存项目源码、剧本、数据与美术资源；可直接运行的安装包与压缩包见 GitHub Releases。
