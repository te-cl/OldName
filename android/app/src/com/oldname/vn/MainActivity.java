package com.oldname.vn;

import android.app.Activity;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

/**
 * 《旧名字》Android WebView 壳。
 *
 * 页面、剧本、立绘与配乐全部在 assets/www 里，不访问网络，不申请权限。
 * 返回键先交给页面：标题页直接退出，游戏内发送 Esc 开关菜单；连续按两次也会退出。
 */
public class MainActivity extends Activity {
    // aapt2 的 -A 把 app/assets/www 的内容放在 assets/ 根下（不是 assets/www/）
    private static final String START_URL = "file:///android_asset/index.html";
    private WebView web;
    private long lastBack = 0L;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                WindowManager.LayoutParams.FLAG_FULLSCREEN);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().setStatusBarColor(0xFF040506);
        if (Build.VERSION.SDK_INT >= 21) {
            getWindow().setNavigationBarColor(0xFF040506);
        }

        web = new WebView(this);
        web.setBackgroundColor(0xFF040506);
        web.setLongClickable(false);
        web.setHapticFeedbackEnabled(false);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER);

        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setAllowFileAccess(true);
        s.setAllowContentAccess(false);
        // 页面从 file:///android_asset/www 载入，剧本与立绘走相对路径
        s.setAllowFileAccessFromFileURLs(true);
        s.setAllowUniversalAccessFromFileURLs(false);
        s.setJavaScriptCanOpenWindowsAutomatically(false);
        s.setSupportMultipleWindows(false);
        s.setSupportZoom(false);
        s.setBuiltInZoomControls(false);
        s.setDisplayZoomControls(false);
        s.setTextZoom(100);
        s.setUseWideViewPort(true);
        s.setLoadWithOverviewMode(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setCacheMode(WebSettings.LOAD_NO_CACHE);
        try { s.setOffscreenPreRaster(false); } catch (Throwable ignored) {}
        try { WebView.setWebContentsDebuggingEnabled(false); } catch (Throwable ignored) {}

        web.setWebChromeClient(new WebChromeClient());
        web.setWebViewClient(new LocalClient());
        // 返回键在标题页时需要真正退出 Activity；用一个小桥接对象通知原生层。
        web.addJavascriptInterface(new Bridge(this), "OldNameBridge");

        setContentView(web);
        web.loadUrl(START_URL);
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
        if (now - lastBack < 1500L) { // 连续两次：退出
            finish();
            return;
        }
        lastBack = now;
        if (web == null) { finish(); return; }
        // 标题页直接退出；其他画面发 Esc 开关菜单（结局页与题记卡不响应 Esc，再按一次退出）
        web.evaluateJavascript(
                "(function(){var st=document.getElementById('stage');" +
                "if(st && st.dataset.screen==='title'){if(window.OldNameBridge){window.OldNameBridge.exit();}return 'title';}" +
                "try{document.dispatchEvent(new KeyboardEvent('keydown',{key:'Escape',bubbles:true,cancelable:true}));}catch(e){}" +
                "return 'game';})()",
                null);
    }

    @Override
    protected void onPause() {
        if (web != null) {
            // 切到后台前把当前画面写进自动存档；结局与题记卡不存
            try {
                web.evaluateJavascript(
                        "(function(){try{if(window.OldName&&window.OldName.dev&&window.OldName.dev.autoSave){window.OldName.dev.autoSave();}}catch(e){}})()",
                        null);
            } catch (Throwable ignored) {}
            web.onPause();
        }
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (web != null) web.onResume();
        applyImmersive();
    }

    @Override
    protected void onDestroy() {
        if (web != null) {
            try {
                web.loadUrl("about:blank");
                web.stopLoading();
                web.destroy();
            } catch (Throwable ignored) {}
            web = null;
        }
        super.onDestroy();
    }

    /** 只放行 assets 内的页面，离线包不跳外部链接。 */
    private static final class LocalClient extends WebViewClient {
        @Override
        public boolean shouldOverrideUrlLoading(WebView view, String url) {
            return url == null || !url.startsWith("file:///android_asset/");
        }
    }

    /** JS 桥：标题页按返回键时退出。只暴露 exit 一个动作。 */
    private static final class Bridge {
        private final MainActivity activity;

        Bridge(MainActivity activity) { this.activity = activity; }

        @JavascriptInterface
        public void exit() {
            activity.runOnUiThread(new ExitTask(activity));
        }
    }

    private static final class ExitTask implements Runnable {
        private final MainActivity activity;

        ExitTask(MainActivity activity) { this.activity = activity; }

        @Override
        public void run() { activity.finish(); }
    }
}
