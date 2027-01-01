# 《旧名字》Android 版

Android 版是 C++ 原生工程，由 Android NDK 编译 `liboldname.so`，Java 层负责窗口、输入与音频桥接。可安装 APK 见 GitHub Releases，当前版本 `0.2.33`（`versionCode` 233，minSdk 21，targetSdk 34）。

## 工程结构

- `native/`：C++ 平台层。`android_main.cpp` 提供 JNI 接口、文本数据与点阵字体的轻量解包、画布像素转换与音频桥；`on_font_android.cpp` 为 Unifont 点阵字体的软件渲染；`CMakeLists.txt` 直接编译 `game/src/` 下的同一套引擎源码。
- `app/src/com/oldname/vn/MainActivity.java`：入口 Activity，持有普通 View、初始化线程与 30fps 主线程帧循环，View 用 Canvas 把 480×270 位图等比绘制到屏幕，处理触屏与返回键。
- `app/src/com/oldname/vn/NativeBridge.java`：JNI 声明，全部同步方法在类锁内执行。
- `app/src/com/oldname/vn/NativeAudio.java`：MediaPlayer 通过 AssetFileDescriptor 直接播放 APK 内未压缩的 MP3 配乐；音效用静态模式 AudioTrack 每次重建并写入整段 PCM；无配乐包缺少资产时自动静音。
- `app/src/com/oldname/vn/UpdateHelper.java`、`ApkProvider.java`：多来源并行检查更新、下载 APK 到应用私有目录并通过 content:// 调起系统安装器。
- `app/AndroidManifest.xml`：应用清单；只申请联网（检查更新与下载 APK）与安装未知应用两项权限，不读写外部存储，`sensorLandscape` 横屏，支持平板与分屏；内含 `ApkProvider` 把已下载安装包交给系统安装器。
- `native/font16.bin`：由 Unifont 16 点阵字模裁出的点阵数据，覆盖 ASCII、CJK 统一表意文字、标点与常用符号，构建时放入 `assets/data/`。

## 适配与行为

- 画布固定 480×270，按视图尺寸等比缩放并居中，手机、平板与不同宽高比屏幕不变形。画面由 View 的 Canvas 绘制，不使用 SurfaceView 与 ANativeWindow。
- 首次启动只把 `assets/data/` 的文本数据、`font16.bin` 与版本标记解包到应用私有目录（不足 1 MB），按版本标记跳过重复解包；MP3 保留在 APK 内以 STORED 方式存放并由 MediaPlayer 直接播放。
- 启动时显示“正在载入”提示，首帧渲染后隐藏；载入失败时在载入页显示原因。
- 无配乐版本通过 `python build_apk.py --no-music` 生成，文件名带 `-nomusic`，不含 `assets/data/music/`。
- 点击屏幕推进剧情或触发选项。剧情界面底部有触屏控制条，含自动、快进、回顾、更多四个按钮（108×24）；自动点按开关且句间不停顿，快进按住生效、松开即停；更多面板提供存档、读档、设置、章节、返回主菜单（带确认框）与继续游戏。
- 界面切换带约 150ms 交叉淡入；主菜单为两列按钮（每行 2 个、按顺序横向填充，奇数时末项居中），更多面板为加大按钮，字号不变。设置页点整行循环切换数值，不显示箭头。
- 存档、读档、章节、结局、回顾、说明、设置界面的右上角都有“返回”按钮（统一位置）；回顾、解谜选项与结局宣言可用手指上下拖动滚动。
- 启动后在主菜单后台检查更新一次，有新版本在左上角提示；“设置 → 检查更新”可下载 APK 并安装新版本（首次需允许本应用安装未知应用）。
- 返回键在游戏内发送 Esc，在标题页连续两次退出。
- 首次启动按固定清单逐个复制 `assets/data` 下的 8 个运行时文件，不依赖资产目录枚举；复制失败时载入页显示原因。
- 切到后台时暂停配乐，返回时恢复；配乐播放状态由 MediaPlayer 维护。
- 存档位于应用私有目录 `save/`，卸载应用会一并清除。

## 注意

- APK 为内部测试签名，未上架应用商店。
