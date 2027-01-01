# 《旧名字》第三方组件与素材声明

本文件适用于当前源码、Windows 原生版、Android 版、安装包与压缩包。游戏内不显示下列真实曲名、演奏者与来源名，这些信息只出现在许可与来源文档中。

## 一、项目自有内容

剧本、章节、对话、结局、人物、世界观、旧旗、选择之徽、旧国徽章、道具、立绘、背景、界面、程序图标、音效合成、小说与说明文档由本项目创作。第三方素材与工具只在下文列出。剧本、美术、界面与文档未采用开源许可证；程序源码采用 GNU AGPL-3.0，全文见仓库根目录 `LICENSE`。

旧旗、选择之徽与旧国徽章都是虚构设计，不对应任何现实国家、政党、组织或标志。角色、国家、政党、企业与事件均为虚构。

## 二、文本引用

### 1. 第九章半《革命》的十枪引文

`script/ch09_5_revolution.vns` 的十页 `@gunquote` 引用马克思、恩格斯、列宁、斯大林、毛泽东著作的短句。逐条列出如下。

| 页 | 作者与篇名 | 引文 |
|---|---|---|
| 1 | 马克思、恩格斯《共产党宣言》 | 共产党人不屑于隐瞒自己的观点和意图。他们公开宣布：他们的目的只有用暴力推翻全部现存的社会制度才能达到。 |
| 2 | 马克思《资本论》第一卷 | 资本来到世间，从头到脚，每个毛孔都滴着血和肮脏的东西。 |
| 3 | 恩格斯《反杜林论》 | 暴力在历史中还起着另一种作用，革命的作用；暴力，用马克思的话说，是每一个孕育着新社会的旧社会的助产婆；它是社会运动借以为自己开辟道路并摧毁僵化的垂死的政治形式的工具。 |
| 4 | 马克思《〈黑格尔法哲学批判〉导言》 | 批判的武器当然不能代替武器的批判，物质力量只能用物质力量来摧毁；但是理论一经掌握群众，也会变成物质力量。 |
| 5 | 列宁《社会民主党在民主革命中的两种策略》 | 革命是被压迫者和被剥削者的盛大节日。人民群众在任何时候都不能够像在革命时期这样以新社会制度的积极创造者的身份出现。 |
| 6 | 列宁《国家与革命》 | 国家是阶级统治的机关，是一个阶级压迫另一个阶级的机关。 |
| 7 | 斯大林《论列宁主义基础》第三部分《理论》，转引自毛泽东《实践论》 | 理论若不和革命实践联系起来，就会变成无对象的理论，同样，实践若不以革命理论为指南，就会变成盲目的实践。 |
| 8 | 毛泽东《湖南农民运动考察报告》 | 革命不是请客吃饭，不是做文章，不是绘画绣花，不能那样雅致，那样从容不迫，文质彬彬，那样温良恭俭让。革命是暴动，是一个阶级推翻一个阶级的暴烈的行动。 |
| 9 | 毛泽东《战争和战略问题》 | 每个共产党员都应懂得这个真理：枪杆子里面出政权。 |
| 10 | 毛泽东《为人民服务》 | 人总是要死的，但死的意义有不同。……为人民利益而死，就比泰山还重。 |

这些引文只用于虚构人物的处境与叙事，供读者辨认其依据，不表示项目对原作者、原文或译文的版权主张。马克思、恩格斯、列宁、斯大林逝世已超过五十年，其著作在多数法域已进入公有领域；毛泽东逝世于 1976 年，不同法域的保护期可能延续到 2026 年底或更久，中文译文和特定版本还可能涉及译者、编辑或出版者的权利。其余章节的题记同样引用了经典著作的句子，并沿用“马尔科斯、安格斯、冽寧、斯塔林、教员”等虚构署名，这些题记的原文权利问题与上表同类。

公开出版、上架、商用或大规模发行前，请按目标法域核对每一条引文与所用译文版本的引用权限；如权利未清，应取得许可，或删减、改写为不依赖该版本的表达，并同步更新 `script/ch09_5_revolution.vns` 与相关文档。

### 2. 其他文本

旧旗、选择之徽、角色名、组织名、作品内书名与专名都是本项目的虚构内容；其余章节题记的署名是虚构的。`novella/novella.md` 是修订前版本的中篇小说，其中的引用与题记按原设计保留，公开出版前应重新核对并同步新版剧情。

## 三、字体与字形

Windows 原生版运行时通过 GDI 使用系统自带宋体 SimSun，不随包分发字体文件；系统没有宋体时由 Windows 字体回退处理。

Android 版不依赖系统字体，使用 `android/native/font16.bin` 点阵字模，覆盖 ASCII、CJK 统一表意文字、标点与常用符号，共 22471 个字形，16 像素高。字模取自 GNU Unifont 18.0.02，只保存 1 bit 点阵位图，不包含字体文件。GNU Unifont 采用 SIL Open Font License 1.1，或以 GPLv2 及以后版本并附字体嵌入例外的方式提供，见 https://unifoundry.com/unifont/ 与 https://openfontlicense.org/ 。

源码里另有两组点阵字形。

- `art/codex/oldname_glyphs.h` 与 `game/src/codex/oldname_glyphs.h`：166 个 12 像素点阵字形，采样自 Noto Sans CJK SC，采用 SIL Open Font License 1.1。只保存 1 bit 点位，不包含字体文件。Noto Sans CJK SC 来自 Google 与 Adobe，许可文本见 https://openfontlicense.org/ 。该文件用于立绘代码中的小字与拼版标签。
- `game/src/art_oldname.cpp` 的 `CN_GLYPHS`：207 个 15×15 点阵汉字，由 SimSun 14px 采样后二值化，用于程序背景里的站牌、店招、站台标语等。它们只以点阵位图形式嵌在源码与程序中，不包含字体文件。SimSun 是微软 Windows 的系统字体，其字体许可对字形位图的再分发可能有额外限制。当前仅作内部开发与测试使用；公开发行前请先核对许可，或把这 207 个字替换为 Noto Sans CJK SC 等 OFL 字体的点阵，再重新生成 `game/src/art_oldname.cpp`。

`art/` 下的参考 PNG、三视图、表情表与道具表由代码导出，拼版标签使用 Noto Sans CJK SC 或系统回退字体，通过 Pillow 渲染。运行时两个平台都由 C++ 代码绘制立绘与背景，不加载这些 PNG；相关字体文件不在发行包中。

## 四、图像、界面与音效

角色立绘、背景、旧旗、选择之徽、道具、动画、界面与程序图标由本项目代码绘制或使用本项目自有资源。运行包不加载 PNG 或 JPG，没有使用第三方图像、纹理、图标或照片素材。

37 个音效由程序按类别合成，不含外部录音或采样；清单见 `data/sfx.json` 与 `game/data/sfx.rt`。

## 五、配乐与录音

15 首配乐位于 `game/data/music/T01.mp3` 至 `T15.mp3`，Windows 版与 Android 版使用同一组文件。仓库同步收录这 15 首录音，仅供内部测试与试听。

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

### 录音许可状态

词曲进入公有领域，不等于录音可以自由使用。上表录音的版权属于原演奏者与发行方。yinyueku.cn 说明其资源来自第三方搜索引擎与网络公开资源，仅供个人学习与试听交流，不能用于商业用途。项目不主张对录音拥有权利，目前按内部开发、验收与试听范围使用。

公开发行、上架、商用或大规模分发前，必须向录音权利方取得许可，或把文件替换为自录、CC0 或明确许可的录音，并同步更新 `data/music.json`、`data/music.rt` 与 `game/data/music/`。T15 只用于全部 10 个主要结局，失败结局不播放；这一播放规则属于剧情设计，不改变录音权利状态。

## 六、构建工具

这些工具只在构建机上使用，不随运行包、安装包或 APK 分发；安装程序内嵌的 NSIS 运行时存根除外。

- MinGW-w64 GCC 15.3.0（winlibs，i686，MSVCRT）与 GNU Binutils，用于编译与链接 Windows 原生程序。静态链入的 libstdc++ 与 libgcc 采用 GPLv3 或更新版本，并附 GCC Runtime Library Exception；MinGW-w64 运行时与头文件按其公共领域或 Zope Public License 2.1 提供。工具链与许可证原文不在仓库内，许可证以对应发行包为准。
- NSIS 3.10，用于生成 Windows 安装包。NSIS 主体、插件与脚本采用 zlib/libpng 许可，bzip2 模块采用 bzip2 许可，LZMA 模块采用 Common Public License 1.0；完整许可见 NSIS 发行包内 `COPYING`。
- Python 3 与标准库，用于数据转换、打包、校验与参考图导出；Pillow 仅用于参考图与拼版。Python 与 Pillow 没有打进发行包。
- Android 版由 Android NDK 26.3 编译原生库，用 CMake 与 Ninja 驱动构建，Android SDK build-tools 34.0.0（aapt2、d8）、Android 平台 34 的 `android.jar` 与 JDK 17 完成打包与签名；Android SDK、NDK 与 JDK 按各自许可提供，均不进入 APK。APK 只含本项目自己的 Java 壳与 C++ 原生库，不打包第三方 Java 库。APK 使用本项目自建的内部测试签名，不是第三方证书。

## 七、公开发行前需要处理的事项

1. 15 首录音的授权或替换。当前只能内部试听，这是最明确的一项未清权利。
2. `game/src/art_oldname.cpp` 的 207 个 SimSun 点阵字形的再分发许可，或替换为 OFL 字体点阵。
3. 第九章半十枪引文与其余章节题记在目标法域的引用、译文版本与署名方式。十枪已使用真实作者与真实篇名；旧题记的虚构署名是原设计，是否保留应按发行要求决定。
4. `novella/novella.md` 仍是修订前版本；如公开出版，先决定是否同步新版剧情，并重新核对它的引文与题记。
5. Android 版内嵌的 GNU Unifont 点阵字模与 Noto Sans CJK SC 点阵字形都来自 OFL 字体，公开发布 APK 时应随包附上对应字体的版权声明与 OFL 许可文本。

## 八、逐项清单

| 类别 | 对象 | 许可或状态 |
|---|---|---|
| 系统组件 | Windows GDI、user32、shell32、ole32、winmm | Windows 自带，不随包分发 DLL |
| 字体 | SimSun 系统字体 | Windows 运行时由系统提供，不随包分发字体文件 |
| 字形数据 | `android/native/font16.bin` 22471 字 | GNU Unifont 18.0.02，SIL OFL 1.1 或 GPLv2+ 附字体嵌入例外 |
| 字形数据 | `art/codex/oldname_glyphs.h`、`game/src/codex/oldname_glyphs.h` 166 字 | Noto Sans CJK SC，SIL OFL 1.1 |
| 字形数据 | `game/src/art_oldname.cpp` 207 字 | SimSun 14px 采样，待复核或替换 |
| 参考图与拼版 | `art/` | 本项目代码导出；拼版标签用 Noto 或系统字体 |
| 图像与图标 | 背景、立绘、旧旗、界面、程序图标 | 本项目原创，无第三方图像 |
| 音效 | 37 个合成音效 | 程序合成，无外部采样 |
| 配乐 | T01 至 T15 录音 | yinyueku.cn 现成录音，内部试听，未清录音权 |
| 引文 | 第九章半十枪引文 | 真实作者与篇名，注明来源，按法域复核 |
| 题记 | 其余章节题记 | 虚构署名，原文引用问题待复核 |
| 构建工具 | MinGW-w64、GCC、Binutils | 仅构建机使用；静态运行库按 GPLv3 加运行时例外 |
| 安装工具 | NSIS 3.10 | 仅构建机使用；安装包内嵌存根按 NSIS 许可 |
| 开发语言 | Python、Pillow | 仅构建与校验使用，不进入发行包 |
| Android 工具 | Android NDK 26.3、build-tools 34.0.0、平台 34、JDK 17、CMake、Ninja | 仅构建机使用，不进入 APK |
| 签名 | Android 内部测试签名 | 本项目自建，不是第三方证书 |
