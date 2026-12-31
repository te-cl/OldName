# 《旧名字》0.2.21 第三方组件与素材说明

本文件列出发行包中使用的第三方组件、字体、音频与工具，以及各自的许可状态。游戏画面、正文与结局不显示下列真实曲名、演奏者与来源名，这些信息只出现在许可与来源文档中。

## 运行环境与系统组件

`OldName.exe` 是 32 位 Windows 原生程序，只依赖 Windows 自带的系统库（GDI、user32、shell32、ole32、winmm 等），随包不分发任何第三方 DLL，不联网，不需要额外运行库。

程序由 MinGW-w64 工具链静态构建（GCC 15.3.0，i686，MSVCRT）。静态链入的 libstdc++ 与 libgcc 采用 GPLv3 或更新版本，并附 GCC Runtime Library Exception。按该例外，把运行库静态链接进本程序不要求公开本程序的源代码。MinGW-w64 的运行时与头文件按其公共领域或 Zope Public License 2.1 提供。工具链本身的许可证以 MinGW-w64 与 GCC 发行包中的 COPYING 文件为准。工具链没有打进任何发行包。

## 字体与字形

运行时通过 Windows GDI 使用操作系统自带的宋体（SimSun），不随包分发字体文件。系统没有宋体时由 Windows 字体回退处理，字形可能不同。

源码包与立绘代码中的 `art/codex/oldname_glyphs.h` 保留了 166 个 1-bit 点阵字形，采样自 Noto Sans CJK SC。Noto Sans CJK SC 采用 SIL Open Font License 1.1，允许使用、嵌入与再分发，许可文本见 https://openfontlicense.org/ 。该文件只在源码包中，字体文件本身没有随包分发。`art/` 中的参考 PNG 由代码导出，只作设计参考，不在运行包和安装包里。

## 图像与界面

角色立绘、背景、旧旗、选择之徽、道具、动画、界面与程序图标由本作原创代码绘制，或来自本项目自有资源。运行包不加载 PNG 或 JPG 立绘与背景，不包含参考图。没有使用第三方图像、纹理或图标素材。

## 音效

37 个音效由程序按类别合成，不含外部录音或采样。清单见 `data/sfx.rt` 与源码中的 `data/sfx.json`。

## 配乐

15 首配乐位于 `data/music/T01.mp3` 至 `T15.mp3`。词曲多为公有领域或传统曲目，录音版本由现代演奏者与发行方制作。当前录音仅用于内部测试与试听，公开发行或商用前须取得相应授权或替换为明确许可的录音。逐曲信息如下表，详细说明另见源码仓库的 `web/THIRD_PARTY_MUSIC.md`。

| 编号 | 游戏内曲名 | 原曲 | 词曲作者或来源 | 录音标注 |
|---|---|---|---|---|
| T01 | 铅字巷的雨 | Gymnopédie No.1 | Erik Satie | 录音来源标注 Erik Satie，演奏者未单独注明 |
| T02 | 粉笔与蝉 | Clair de Lune | Claude Debussy | Michael Silverman |
| T03 | 红榜 | Prelude in C minor BWV 847 | J.S. Bach | Maurizio Pollini |
| T04 | 牧场的新规矩 | Parade of the Wooden Soldiers | Leon Jessel | Arthur Fiedler / Boston Pops Orchestra |
| T05 | 工牌 | Solidarity Forever | Ralph Chaplin / traditional tune | Pete Seeger |
| T06 | 流水线 | Peer Gynt Suite No.1: In the Hall of the Mountain King | Edvard Grieg | Orquesta Sinfónica de Hamburgo / David Effron |
| T07 | 估值 | Prelude in C major BWV 846 | J.S. Bach | Maurizio Pollini |
| T08 | 财富觉醒 | Entry of the Gladiators | Julius Fučík | Philip Jones Ensemble |
| T09 | 玻璃塔 | Mars, the Bringer of War | Gustav Holst | London Symphony Orchestra / Malcolm Sargent |
| T10 | 镜面 | The Carnival of the Animals: VII. Aquarium | Camille Saint-Saëns | South German Philharmonic / Hanspeter Gmür |
| T11 | 旧字盘 | Cello Suite No.1 in G Major, BWV 1007: I. Prelude | J.S. Bach | Alexander Zagorinsky |
| T12 | 夜校 | Auld Lang Syne (Instrumental) | traditional / Robert Burns | Il Laboratorio del Ritmo |
| T13 | 还名 | The Red Flag | traditional tune (O Tannenbaum) / lyrics James Connolly | Great Rugby Songs |
| T14 | 长夜 | Prelude in E Minor, Op.28 No.4 | Frédéric Chopin | Peter Schmalfuss |
| T15 | 国际歌 | 国际歌（合唱） | Pierre De Geyter / Eugène Pottier | 中国人民解放军军乐团 / 广州乐团 |

T13 的备选录音没有打进发行包。T15 的词曲已进入公有领域，所用合唱录音仍有录音制作者权。

### 录音许可状态

词曲进入公有领域，不等于录音可以自由使用。上表录音的版权归原演奏者与发行方所有。yinyueku.cn 说明其资源来自第三方搜索引擎与网络公开资源，仅供个人学习与试听交流，不能用于商业用途。本发行包中的配乐按项目内部开发、验收与试听范围使用，项目不主张对录音拥有权利。

公开发行、上架、商用或大规模分发前，必须向录音权利方取得许可，或把这些文件换成自录、CC0 或明确许可的录音，并同步更新 `data/music.json`、`data/music.rt` 与本文件。只替换 `data/music/` 里的文件不会自动改变来源记录。

## 构建与打包工具

这些工具只在构建机上使用，不进入运行包与安装包，安装程序内嵌的 NSIS 运行时存根除外。

- NSIS 3.13，用于生成安装包 `OldName-0.2.21-setup.exe`。NSIS 主体、插件与脚本采用 zlib/libpng 许可，bzip2 模块采用 bzip2 许可，LZMA 模块采用 Common Public License 1.0。完整许可文本见 NSIS 发行包内的 `COPYING`，源码包保留了 `installer/NSIS_LICENSE.txt`。
- MinGW-w64 i686（GCC 15.3.0）与 GNU Binutils，用于编译与链接 exe。
- Python 3.11 及标准库，用于数据转换、打包与安装测试。Pillow 只在重新导出参考立绘时使用。Python 与 Pillow 没有打进任何发行包。

## 许可文本与源码获取

GPLv3、GCC Runtime Library Exception、ZPL 2.1、OFL 1.1、NSIS 的 zlib/libpng 与 CPL 1.0 原文可从各项目官网取得。按 GPLv3 与运行时例外静态链接的 libstdc++、libgcc 源码可从 GCC 发行包获取。本作自己的源码与构建脚本在源码包中提供。
