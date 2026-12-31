# 旧名字

当前版本：0.2.22（内部测试版）。含AI生成内容。

## 关于本作

《旧名字》是一部第一人称像素风中文视觉小说，共十八章、六十一个结局与十五道解谜。故事发生在虚构的完美民主共和国，围绕被抹去的旧国名、八枚铅字与一口静默钟展开。作品提供 Windows、Android 与离线网页三个版本。

## 下载与安装

请访问 [https://github.com/te-cl/OldName/releases/tag/v0.2.22](https://github.com/te-cl/OldName/releases/tag/v0.2.22) 按设备下载安装包。安装步骤、操作说明与常见问题见 [`内测说明.md`](内测说明.md)。首次运行如出现系统安全提示，按该说明处理。


## 内容与玩法

- 18 章正文，10 个主要结局与 51 个分支结局，共 61 个结局。
- 15 道解谜，答对后把线索写入剧情变量。
- 双文本框呈现口是心非，画面内另有手机、电视、公共屏与广播面板。
- 36 个程序绘制背景、16 个代码动画、15 首配乐、37 个合成音效。
- 300 个手动存档位与 1 个自动存档，结局统计跨存档保留。
- Windows 与 Android 均为 C++ 原生引擎。Windows 版为 32 位 Win32/GDI 静态构建，兼容 Windows XP SP3 及以上；Android 版由 NDK 编译，支持触屏与手机、平板等比适配；另提供离线网页版。

## 目录

| 路径 | 内容 |
|---|---|
| `script/` | VNScript 剧本，18 个章节文件、`be.vns`、`endings.vns` |
| `data/` | 章节、结局、角色、背景、配乐、音效、变量与界面数据 |
| `art/` | C++ 立绘代码、参考图、三视图、表情表与图标 |
| `game/` | Windows 原生引擎源码 `src/`、运行数据 `data/` 与 `build.bat` |
| `web/` | 浏览器离线运行时源码 |
| `android/` | Android 原生工程，`native/` 为 C++ 入口与软渲染点阵字体，`app/` 为 Java 壳与资源 |
| `installer/` | Windows 安装包脚本与说明文件 |
| `novella/` | 中篇小说 Markdown |

## 运行 Windows 原生版

请从 GitHub Releases 下载 `OldName-0.2.22-setup.exe` 或 `OldName-0.2.22-win32.zip` 运行。免安装包完整解压后双击 `OldName.exe` 或 `start.bat`，`data/` 必须与 `OldName.exe` 位于同一层目录，不可仅复制可执行文件。

存档默认写入 `%APPDATA%\OldName\save`，该目录不可写时回退至 `OldName.exe` 同目录的 `save/`。

## 编译 Windows 引擎源码

需要 32 位 MinGW（`g++` 与 `windres`）。在 `game/` 目录执行 `build.bat` 可编译 `game/src/` 下的引擎源码；可通过环境变量 `MINGW_BIN` 指定工具链的 bin 目录。编译选项固定为 32 位、`_WIN32_WINNT=0x0501`、静态链接 libgcc 与 libstdc++。

编译引擎前需先备好 `game/data/` 运行数据（仓库已收录 `story.rt` 等数据文件与 `music/` 下的 15 首配乐）。安装包使用 NSIS 脚本 `installer/OldName.nsi` 生成。

## 0.2.22 内部测试版发布包

GitHub Releases 的 [`v0.2.22`](https://github.com/te-cl/OldName/releases/tag/v0.2.22) 附带以下七个包（含三个无配乐版本，缺少 MP3 时自动静音降级）；安装说明见 [`内测说明.md`](内测说明.md)：

| 文件 | 大小 | SHA256 |
|---|---|---|
| `OldName-0.2.22-win32.zip` | 104,475,105 字节 | `b85f4f4135c7812a2cd672e5d3b377375f56de02d965a2fe52be59bad398e43c` |
| `OldName-0.2.22-setup.exe` | 103,427,208 字节 | `c774a88b54288f1fe2654f3d5ca546ef927026d57512866e79fc8f13f3f69849` |
| `OldName-0.2.22-nomusic-win32.zip` | 1,237,795 字节 | `bd4e6faf6ac807f65b879c2dd7cd77e66dd0927b60f94c607e22a189b89e99bd` |
| `OldName-0.2.22-html.zip` | 103,347,808 字节 | `aed354d7ea8da2e25bbdcc43b27b9a7f2b2fe56eea65a759e591a59c264d9c8d` |
| `OldName-0.2.22-html-nomusic.zip` | 1,148,080 字节 | `d5c339383b4eb505116068a04e8b52e0b86a40939115ebe9e50fc71afda22f4d` |
| `OldName-0.2.22.apk` | 113,711,541 字节 | `7f96ace652ff6e96a90ef08016ee050b79a3ce3a0be03d9b1329c8e86b7f615a` |
| `OldName-0.2.22-nomusic.apk` | 10,470,796 字节 | `5f6da646e0710165e54ea56bdb95dc745d4297383ae3505a45c4a52b2b7fdfb2` |

## 许可

剧本、世界、人物、立绘、界面与文档为本作原创。程序源码采用 GNU AGPL-3.0，仓库根目录的 `LICENSE` 为许可全文，变更记录见 `CHANGELOG.md`。

本版本为内部测试版，仓库同步收录 15 首配乐录音，仅供内部测试与试听。录音权利属于原演奏者与发行方。公开发行或商用前，须为录音取得相应授权，或替换为自录、CC0 或明确许可的录音。逐曲来源见 `web/THIRD_PARTY_MUSIC.md`。

第九章半的十段引文来自马克思、恩格斯、列宁、斯大林、毛泽东的著作；旧 17 章题记沿用虚构作者署名。旧旗与选择之徽为虚构设计，不影射任何现实标志。

## 仓库说明

- 构建产物与中间目录不纳入版本控制：`dist/`、`installer/staging/`、`installer/nsis/`、`game/build/`、`game/work/` 等。
- 本仓库保存项目源码、剧本、数据与美术资源；可直接运行的安装包与压缩包见 GitHub Releases。
