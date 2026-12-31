package com.oldname.vn;

import android.app.Activity;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * 《旧名字》Android 原生版。
 * 画面由 C++ 引擎在 480x270 画布上绘制后等比放大到 SurfaceView；
 * 不申请网络与存储权限，文本数据首次启动时解包到应用私有目录，配乐直接读取 APK 资产。
 */
public class MainActivity extends Activity implements SurfaceHolder.Callback {
    private GameView view;
    private TextView loadingView;
    private Thread initThread;
    private Thread renderThread;
    private volatile boolean running = false;
    private volatile boolean ready = false;
    private volatile boolean hasSurface = false;
    private volatile boolean firstFrameShown = false;
    private long lastBack = 0L;
    private float downX = 0f, downY = 0f;

    private final class GameView extends SurfaceView {
        GameView(android.content.Context ctx) {
            super(ctx);
            setBackgroundColor(0xFF05070A);
            getHolder().addCallback(MainActivity.this);
            setFocusable(true);
            setFocusableInTouchMode(true);
        }

        @Override
        public boolean onTouchEvent(MotionEvent ev) {
            if (!ready) return true;
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    downX = ev.getX();
                    downY = ev.getY();
                    return true;
                case MotionEvent.ACTION_UP: {
                    float dx = ev.getX() - downX;
                    float dy = ev.getY() - downY;
                    if (dx * dx + dy * dy < 1600f) {
                        NativeBridge.nativeTouch((int) ev.getX(), (int) ev.getY());
                    }
                    return true;
                }
                default:
                    return true;
            }
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        NativeAudio.attach(this);

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF05070A);
        view = new GameView(this);
        root.addView(view, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        loadingView = new TextView(this);
        loadingView.setText("旧名字\n正在载入");
        loadingView.setTextColor(0xFFE6D8BA);
        loadingView.setTextSize(20f);
        loadingView.setGravity(Gravity.CENTER);
        loadingView.setBackgroundColor(0xFF05070A);
        root.addView(loadingView, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        setContentView(root);
        applyImmersive();

        running = true;
        initThread = new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    NativeBridge.nativeInit(getAssets(), getFilesDir().getAbsolutePath());
                } catch (Throwable t) {
                    android.util.Log.e("OldName", "nativeInit failed", t);
                    showLoadError("载入失败，请重新打开应用。");
                }
                ready = true;
            }
        }, "OldNameInit");
        initThread.start();

        renderThread = new Thread(new Runnable() {
            @Override
            public void run() {
                while (running) {
                    long start = SystemClock.uptimeMillis();
                    if (ready && hasSurface) {
                        try {
                            NativeBridge.nativeFrame();
                            if (!firstFrameShown) {
                                firstFrameShown = true;
                                runOnUiThread(new Runnable() {
                                    @Override
                                    public void run() {
                                        if (loadingView != null) loadingView.setVisibility(View.GONE);
                                    }
                                });
                            }
                        } catch (Throwable t) {
                            android.util.Log.e("OldName", "frame failed", t);
                        }
                    }
                    long spent = SystemClock.uptimeMillis() - start;
                    long wait = 33 - spent;
                    if (wait > 0) {
                        try { Thread.sleep(wait); } catch (InterruptedException ignored) {}
                    } else {
                        Thread.yield();
                    }
                }
            }
        }, "OldNameRender");
        renderThread.start();
    }

    private void showLoadError(final String msg) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (loadingView != null) {
                    loadingView.setText("旧名字\n" + msg);
                    loadingView.setVisibility(View.VISIBLE);
                }
            }
        });
    }

    private void applyImmersive() {
        if (Build.VERSION.SDK_INT >= 19) {
            View dv = getWindow().getDecorView();
            dv.setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY);
        }
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) applyImmersive();
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        hasSurface = true;
        NativeBridge.nativeSetSurface(holder.getSurface());
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        NativeBridge.nativeResize(width, height);
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        hasSurface = false;
        NativeBridge.nativeSetSurface(null);
    }

    @Override
    public void onBackPressed() {
        long now = SystemClock.uptimeMillis();
        int handled = 1;
        if (ready) {
            try { handled = NativeBridge.nativeBack(); } catch (Throwable ignored) { handled = 1; }
        }
        if (handled == 0) {
            if (now - lastBack < 1500L) {
                finish();
                return;
            }
            lastBack = now;
        } else {
            lastBack = 0L;
        }
    }

    @Override
    protected void onPause() {
        NativeBridge.nativePause();
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        applyImmersive();
        NativeBridge.nativeResume();
    }

    @Override
    protected void onDestroy() {
        running = false;
        if (renderThread != null) {
            try { renderThread.join(500); } catch (InterruptedException ignored) {}
            renderThread = null;
        }
        if (initThread != null) {
            try { initThread.join(1500); } catch (InterruptedException ignored) {}
            initThread = null;
        }
        try { NativeBridge.nativeDestroy(); } catch (Throwable ignored) {}
        super.onDestroy();
    }
}
