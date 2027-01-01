package com.oldname.vn;

import android.app.Activity;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.TextView;

/**
 * 《旧名字》Android 原生版。
 * 引擎在 480x270 画布上绘制 ARGB 像素，普通 View 把画布等比绘制到屏幕。
 * 不使用 SurfaceView 与 ANativeWindow，画面与界面文字都在同一窗口层，避免独立 Surface 造成的黑屏。
 */
public class MainActivity extends Activity {
    static final int VN_W = 480;
    static final int VN_H = 270;
    private GameView view;
    private TextView loadingView;
    private Thread initThread;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private volatile boolean running = false;
    private volatile boolean ready = false;
    private volatile boolean paused = false;
    private long lastBack = 0L;

    private final class GameView extends View {
        final int[] pixels = new int[VN_W * VN_H];
        final Bitmap bitmap = Bitmap.createBitmap(VN_W, VN_H, Bitmap.Config.ARGB_8888);
        final Paint paint = new Paint();
        final Rect dst = new Rect();
        float downX = 0f, downY = 0f, lastDragY = 0f;
        boolean hasFrame = false;
        boolean dragging = false;

        GameView(Context ctx) {
            super(ctx);
            setFocusable(true);
            setFocusableInTouchMode(true);
            paint.setFilterBitmap(false);
            paint.setAntiAlias(false);
            paint.setDither(false);
        }

        @Override
        protected void onSizeChanged(int w, int h, int oldw, int oldh) {
            super.onSizeChanged(w, h, oldw, oldh);
            if (w <= 0 || h <= 0) return;
            int dw = w, dh = (int) ((long) w * VN_H / VN_W);
            if (dh > h) {
                dh = h;
                dw = (int) ((long) h * VN_W / VN_H);
            }
            int ox = (w - dw) / 2, oy = (h - dh) / 2;
            dst.set(ox, oy, ox + dw, oy + dh);
        }

        void step() {
            if (!ready) return;
            int r;
            try {
                r = NativeBridge.nativeFrame(pixels);
            } catch (Throwable t) {
                android.util.Log.e("OldName", "nativeFrame failed", t);
                return;
            }
            if (r != 0) return;
            bitmap.setPixels(pixels, 0, VN_W, 0, 0, VN_W, VN_H);
            hasFrame = true;
            invalidate();
            if (loadingView != null && loadingView.getVisibility() == View.VISIBLE) {
                loadingView.setVisibility(View.GONE);
            }
        }

        @Override
        protected void onDraw(Canvas canvas) {
            canvas.drawColor(Color.BLACK);
            if (!hasFrame || dst.isEmpty()) return;
            canvas.drawBitmap(bitmap, null, dst, paint);
        }

        private int mapX(float x) {
            int vx = (int) ((x - dst.left) * VN_W / dst.width());
            if (vx < 0) vx = 0;
            if (vx >= VN_W) vx = VN_W - 1;
            return vx;
        }

        private int mapY(float y) {
            int vy = (int) ((y - dst.top) * VN_H / dst.height());
            if (vy < 0) vy = 0;
            if (vy >= VN_H) vy = VN_H - 1;
            return vy;
        }

        private boolean mapped() {
            return hasFrame && dst.width() > 0 && dst.height() > 0;
        }

        private void sendTouch(float x, float y) {
            if (!mapped()) return;
            try {
                NativeBridge.nativeTouch(mapX(x), mapY(y));
            } catch (Throwable t) {
                android.util.Log.e("OldName", "nativeTouch failed", t);
            }
        }

        private void releasePress() {
            if (!mapped()) return;
            try {
                NativeBridge.nativeRelease();
            } catch (Throwable t) {
                android.util.Log.e("OldName", "nativeRelease failed", t);
            }
        }

        private void sendDrag(float x, float y) {
            if (!mapped()) return;
            try {
                NativeBridge.nativeDrag(mapX(x), mapY(y));
            } catch (Throwable t) {
                android.util.Log.e("OldName", "nativeDrag failed", t);
            }
        }

        @Override
        public boolean onTouchEvent(MotionEvent ev) {
            switch (ev.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    downX = ev.getX();
                    downY = ev.getY();
                    lastDragY = ev.getY();
                    dragging = false;
                    if (mapped()) {
                        try {
                            NativeBridge.nativeDragStart(mapX(ev.getX()), mapY(ev.getY()));
                        } catch (Throwable t) {
                            android.util.Log.e("OldName", "nativeDragStart failed", t);
                        }
                    }
                    return true;
                case MotionEvent.ACTION_MOVE: {
                    // 纵向拖动超过阈值才认定为滚动，避免轻点被当成拖动。
                    if (!dragging) {
                        float total = Math.abs(ev.getY() - downY);
                        if (total > 24f) {
                            dragging = true;
                            lastDragY = ev.getY();
                            sendDrag(ev.getX(), ev.getY());
                        }
                    } else if (Math.abs(ev.getY() - lastDragY) >= 4f) {
                        lastDragY = ev.getY();
                        sendDrag(ev.getX(), ev.getY());
                    }
                    return true;
                }
                case MotionEvent.ACTION_UP: {
                    releasePress();
                    if (!dragging) {
                        float dx = ev.getX() - downX;
                        float dy = ev.getY() - downY;
                        if (dx * dx + dy * dy < 2500f) sendTouch(ev.getX(), ev.getY());
                    }
                    dragging = false;
                    return true;
                }
                case MotionEvent.ACTION_CANCEL:
                    releasePress();
                    dragging = false;
                    return true;
                default:
                    return true;
            }
        }
    }

    private final Runnable frameLoop = new Runnable() {
        @Override
        public void run() {
            if (!running || paused) return;
            long start = SystemClock.uptimeMillis();
            if (view != null) view.step();
            long spent = SystemClock.uptimeMillis() - start;
            long wait = 33 - spent;
            if (wait < 2) wait = 2;
            handler.postDelayed(this, wait);
        }
    };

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
        try {
            NativeAudio.attach(this);
        } catch (Throwable t) {
            android.util.Log.e("OldName", "audio attach failed", t);
        }

        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(0xFF05070A);
        view = new GameView(this);
        root.addView(view, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));

        loadingView = new TextView(this);
        loadingView.setText("旧名字\n正在载入");
        loadingView.setTextColor(0xFFE6D8BA);
        loadingView.setTextSize(20f);
        loadingView.setGravity(android.view.Gravity.CENTER);
        loadingView.setBackgroundColor(0xFF05070A);
        root.addView(loadingView, new FrameLayout.LayoutParams(
                FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT));
        setContentView(root);
        applyImmersive();

        running = true;
        initThread = new Thread(new Runnable() {
            @Override
            public void run() {
                String msg = null;
                try {
                    int r = NativeBridge.nativeInit(getAssets(), getFilesDir().getAbsolutePath());
                    if (r != 0) msg = "载入失败，请重新打开应用。";
                } catch (Throwable t) {
                    android.util.Log.e("OldName", "nativeInit failed", t);
                    msg = "载入失败，请确认设备为 64 位或 32 位 ARM、x86_64 架构。";
                }
                if (msg == null) {
                    ready = true;
                } else {
                    showLoadError(msg);
                }
                handler.post(frameLoop);
            }
        }, "OldNameInit");
        initThread.start();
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
        paused = true;
        handler.removeCallbacks(frameLoop);
        try { NativeBridge.nativePause(); } catch (Throwable ignored) {}
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        paused = false;
        applyImmersive();
        try { NativeBridge.nativeResume(); } catch (Throwable ignored) {}
        if (running) handler.post(frameLoop);
    }

    @Override
    protected void onDestroy() {
        running = false;
        handler.removeCallbacks(frameLoop);
        if (initThread != null) {
            try { initThread.join(1500); } catch (InterruptedException ignored) {}
            initThread = null;
        }
        try { NativeBridge.nativeDestroy(); } catch (Throwable ignored) {}
        super.onDestroy();
    }
}
