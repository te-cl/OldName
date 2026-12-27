# 《旧名字》Android 版

Android 版是 WebView 壳工程，复用 `web/` 的离线网页运行时。可安装 APK 见 GitHub Releases，当前版本 `0.2.01`（`versionCode` 201，minSdk 21，targetSdk 34）。

## 工程结构

- `app/src/com/oldname/vn/MainActivity.java`：入口 Activity，横屏 WebView 加载 `file:///android_asset/index.html`。
- `app/AndroidManifest.xml`：应用清单；无网络权限，无原生库；屏幕方向 `sensorLandscape`。
- `app/res/`：应用图标与字符串资源。
- 页面开启 JavaScript、DOM Storage 与 `file://` 读取，关闭缩放与长按选字，全屏沉浸。
- 返回键先交给页面：标题页退出，游戏内发送 `Esc`，连续按两次退出；切到后台前自动写存档，返回时恢复。
- APK 内网页数据与配乐位于 `assets/`，立绘使用 ASCII 文件名 `p_<状态>_<序号>.png`。

## 注意

- 网页存档依赖系统 WebView 的 DOM Storage；卸载应用会清除应用私有目录内的存档。
- APK 为内部测试签名，未上架应用商店。
