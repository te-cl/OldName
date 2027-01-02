# 旧名字

当前版本：0.2.41（内部测试版）。含AI生成内容。

## 关于本作

《旧名字》是一部第一人称像素风中文视觉小说，共十八章、六十一个结局与十五道解谜。故事发生在虚构的完美民主共和国，围绕被抹去的旧国名、八枚铅字与一口静默钟展开。作品提供 Windows 与 Android 两个版本。

## 下载与安装

请访问 [https://github.com/te-cl/OldName/releases/tag/v0.2.41](https://github.com/te-cl/OldName/releases/tag/v0.2.41) 按设备下载安装包。安装步骤、操作说明与常见问题见 [`内测说明.md`](内测说明.md)。首次运行如出现系统安全提示，按该说明处理。各版本更新记录见 [`CHANGELOG.md`](CHANGELOG.md)。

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

请从 GitHub Releases 下载 `OldName-0.2.41-setup.exe` 或 `OldName-0.2.41-win32.zip` 运行。免安装包完整解压后双击 `OldName.exe` 或 `start.bat`，`data/` 必须与 `OldName.exe` 位于同一层目录，不可仅复制可执行文件。

存档默认写入 `%APPDATA%\OldName\save`，该目录不可写时回退至 `OldName.exe` 同目录的 `save/`。

## 编译 Windows 引擎源码

需要 32 位 MinGW（`g++` 与 `windres`）。在 `game/` 目录执行 `build.bat` 可编译 `game/src/` 下的引擎源码；可通过环境变量 `MINGW_BIN` 指定工具链的 bin 目录。编译选项固定为 32 位、`_WIN32_WINNT=0x0501`、静态链接 libgcc 与 libstdc++。

编译引擎前需先备好 `game/data/` 运行数据（仓库已收录 `story.rt` 等数据文件与 `music/` 下的 15 首配乐）。安装包使用 NSIS 脚本 `installer/OldName.nsi` 生成。

## 0.2.41 内部测试版发布包

GitHub Releases 的 [`v0.2.41`](https://github.com/te-cl/OldName/releases/tag/v0.2.41) 附带以下六个下载包（含两个无配乐版本，缺少 MP3 时自动静音降级）与一个供程序更新页使用的差量更新包；安装说明见 [`内测说明.md`](内测说明.md)：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `OldName-0.2.41-setup.exe` | 103,483,640 字节 | `3e16567047d83ee14934969e8f4234558e85ca47bca10a7401024c8b5f545bfc` |
| `OldName-0.2.41-nomusic-setup.exe` | 925,600 字节 | `776d8b2b8ac21af3e5293c02306a7d1e139edc384b0c07350d4478ff64895a36` |
| `OldName-0.2.41-win32.zip` | 104,555,698 字节 | `60131241f607d02561bcd63d2828aee12cd4dee56deca452e67faf6e64feff93` |
| `OldName-0.2.41-nomusic-win32.zip` | 1,318,388 字节 | `c02a26baec66281a8b07f58895696b3b3e2fdacf553d991be89eb2dc308b7cc5` |
| `OldName-0.2.41.apk` | 114,133,429 字节 | `e8d78a18be06813d89fc24446651d190ead748654ca108eded04ccc2c3227e63` |
| `OldName-0.2.41-nomusic.apk` | 10,896,780 字节 | `c2dcdebd9246d8bc72dad9de2069d4af55384ed5f73b5c9f7c8ff284a444d616` |
| `OldName-0.2.41-delta.zip` | 1,562,532 字节 | `76dbd8f0ec705039d1a284969b58abbdbe423b932d56e6f4d0d41f11c3dcf238` |

## 许可

剧本、世界、人物、立绘、界面与文档为本作原创。程序源码采用 GNU AGPL-3.0，仓库根目录的 `LICENSE` 为许可全文，变更记录见 `CHANGELOG.md`。

本版本为内部测试版，仓库同步收录 15 首配乐录音，仅供内部测试与试听。录音权利属于原演奏者与发行方。公开发行或商用前，须为录音取得相应授权，或替换为自录、CC0 或明确许可的录音。第三方组件、配乐来源与许可状态见 [`THIRD_PARTY.md`](THIRD_PARTY.md)。

第九章半的十段引文来自马克思、恩格斯、列宁、斯大林、毛泽东的著作；旧 17 章题记沿用虚构作者署名。旧旗与选择之徽为虚构设计，不影射任何现实标志。

## 仓库说明

- 构建产物与中间目录不纳入版本控制：`dist/`、`installer/staging/`、`installer/nsis/`、`game/build/`、`game/work/` 等。
- 本仓库保存项目源码、剧本、数据与美术资源；可直接运行的安装包与压缩包见 GitHub Releases。
