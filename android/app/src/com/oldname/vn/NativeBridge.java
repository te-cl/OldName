package com.oldname.vn;

import android.content.res.AssetManager;
import android.view.Surface;

/**
 * C++ 引擎的原生接口。所有方法都在类锁内执行，触摸、返回键与渲染线程互不交叉。
 */
public final class NativeBridge {
    static {
        System.loadLibrary("oldname");
    }

    private NativeBridge() {}

    public static synchronized native void nativeInit(AssetManager assets, String filesDir);
    public static synchronized native void nativeSetSurface(Surface surface);
    public static synchronized native void nativeResize(int w, int h);
    public static synchronized native void nativeFrame();
    public static synchronized native void nativeTouch(int x, int y);
    public static synchronized native int nativeBack();
    public static synchronized native void nativePause();
    public static synchronized native void nativeResume();
    public static synchronized native void nativeDestroy();
}
