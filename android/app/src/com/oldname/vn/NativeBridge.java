package com.oldname.vn;

import android.content.res.AssetManager;

/**
 * C++ 引擎的原生接口。所有方法都在类锁内执行，初始化、渲染与触摸互不交叉。
 */
public final class NativeBridge {
    static {
        System.loadLibrary("oldname");
    }

    private NativeBridge() {}

    /** 初始化引擎，返回 0 表示成功。 */
    public static synchronized native int nativeInit(AssetManager assets, String filesDir);
    /** 渲染一帧并写入 ARGB 像素数组，返回 0 表示成功。 */
    public static synchronized native int nativeFrame(int[] argb);
    /** 触摸点使用游戏画布坐标，范围 0 到 479、0 到 269。 */
    public static synchronized native void nativeTouch(int x, int y);
    /** 按下时记录起点，供后续拖动换算位移。 */
    public static synchronized native void nativeDragStart(int x, int y);
    /** 手指抬起或取消：结束按住快进。 */
    public static synchronized native void nativeRelease();
    /** 拖动滚动，坐标为当前手指位置。 */
    public static synchronized native void nativeDrag(int x, int y);
    public static synchronized native int nativeBack();
    public static synchronized native void nativePause();
    public static synchronized native void nativeResume();
    public static synchronized native void nativeDestroy();
}
