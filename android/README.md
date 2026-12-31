# 《旧名字》Android 版

Android 版是 C++ 原生工程，由 Android NDK 编译 `liboldname.so`，Java 层只负责窗口、输入与音频桥接，不再使用 WebView。可安装 APK 见 GitHub Releases，当前版本 `0.2.21`（`versionCode` 221，minSdk 21，targetSdk 34）。

## 工程结构

- `native/`：C++ 平台层。`android_main.cpp` 提供 JNI 接口、assets 数据解包、Surface 等比软件呈现与音频桥；`on_font_android.cpp` 为 Unifont 点阵字体的软件渲染；`CMakeLists.txt` 直接编译 `game/src/` 下的同一套引擎源码。
- `app/src/com/oldname/vn/MainActivity.java`：入口 Activity，持有 SurfaceView、初始化线程与 30fps 渲染线程，处理触屏与返回键。
- `app/src/com/oldname/vn/NativeBridge.java`：JNI 声明，全部同步方法在类锁内执行。
- `app/src/com/oldname/vn/NativeAudio.java`：MediaPlayer 播放配乐，AudioTrack 播放程序合成音效。
- `app/AndroidManifest.xml`：应用清单；不申请网络与存储权限，`sensorLandscape` 横屏，支持平板与分屏。
- `native/font16.bin`：由 Unifont 16 点阵字模裁出的点阵数据，覆盖 ASCII、CJK 统一表意文字、标点与常用符号，构建时放入 `assets/data/`。

## 适配与行为

- 画布固定 480×270，按 Surface 尺寸等比缩放并居中，手机、平板与不同宽高比屏幕不变形。
- 首次启动把 `assets/data/` 解包到应用私有目录，按版本标记跳过重复解包。
- 点击屏幕推进剧情或触发选项，返回键在游戏内发送 Esc，在标题页连续两次退出。
- 切到后台时暂停配乐，返回时恢复；配乐播放状态由 MediaPlayer 维护。
- 存档位于应用私有目录 `save/`，卸载应用会一并清除。

## 注意

- APK 为内部测试签名，未上架应用商店。
