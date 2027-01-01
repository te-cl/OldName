package com.oldname.vn;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;

import java.io.BufferedInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.ArrayList;
import java.util.List;

/**
 * 安卓版更新检查与安装包下载。网络在 Java 后台线程完成，原生层通过 JNI 轮询状态。
 * 检查同时向多个来源发请求，谁先返回可用的新版本就用谁，避免单个域名连不上或限流时长时间等待。
 */
public final class UpdateHelper {
    private static final int CONNECT_TIMEOUT_MS = 4000;
    private static final int READ_TIMEOUT_MS = 7000;
    private static final String REPO = "https://github.com/te-cl/OldName";

    private static Context appCtx;

    private static final Object lock = new Object();
    private static int checkState = 0;        // 0 空闲 1 进行中 2 成功 3 失败
    private static String rTag = "", rHtml = "", rAssetName = "", rAssetUrl = "", rAssetSha = "", rNote = "";
    private static String checkCurrent = "";
    private static int attemptLeft = 0;

    private static int downloadState = 0;     // 0 空闲 1 进行中 2 完成 3 失败
    private static long downGot = 0, downTotal = 0;
    private static String downError = "";

    private UpdateHelper() {}

    public static void attach(Context ctx) {
        if (ctx != null) appCtx = ctx.getApplicationContext();
    }

    // ===================== 检查更新 =====================
    public static void checkAsync(String currentVersion) {
        synchronized (lock) {
            if (checkState == 1) return;
            checkState = 1;
            rTag = ""; rHtml = ""; rAssetName = ""; rAssetUrl = ""; rAssetSha = ""; rNote = "";
            checkCurrent = currentVersion == null ? "" : currentVersion;
            attemptLeft = 4;
        }
        final String[] urls = {
            "https://raw.githubusercontent.com/te-cl/OldName/main/latest.json",
            "https://cdn.jsdelivr.net/gh/te-cl/OldName@main/latest.json",
            "https://api.github.com/repos/te-cl/OldName/releases?per_page=5",
            "https://github.com/te-cl/OldName/releases.atom"
        };
        for (int i = 0; i < urls.length; ++i) {
            final int idx = i;
            Thread t = new Thread(new Runnable() {
                @Override public void run() { attempt(idx, urls[idx]); }
            }, "OldNameUpdate" + i);
            t.setDaemon(true);
            t.start();
        }
    }

    private static final class Res {
        String tag = "", html = "", asset = "", assetUrl = "", sha = "", note = "";
    }

    private static void attempt(int kind, String url) {
        Res r = new Res();
        boolean ok = fetch(url, kind, r);
        if (ok && !checkCurrent.isEmpty() && compareVersion(r.tag, checkCurrent) < 0) {
            ok = false;
            r.note = "镜像返回的是旧版本";
        }
        // REST 与 atom 不带校验值，补拉一次 latest.json 取同一版本的 SHA256；拿不到就不允许下载。
        if (ok && r.sha.isEmpty() && kind != 0) {
            Res lj = new Res();
            boolean got = fetch("https://raw.githubusercontent.com/te-cl/OldName/main/latest.json", 0, lj) ||
                          fetch("https://cdn.jsdelivr.net/gh/te-cl/OldName@main/latest.json", 0, lj);
            if (got && lj.tag.equals(r.tag)) {
                r.sha = lj.sha;
                if (r.assetUrl.isEmpty()) { r.assetUrl = lj.assetUrl; r.asset = lj.asset; }
            }
        }
        if (!ok && (r.note == null || r.note.isEmpty())) r.note = "网络不可用";
        synchronized (lock) {
            if (ok) {
                if (checkState == 1) {
                    rTag = r.tag; rHtml = r.html; rAssetName = r.asset; rAssetUrl = r.assetUrl;
                    rAssetSha = r.sha == null ? "" : r.sha;
                    rNote = "";
                    checkState = 2;
                }
            } else if (rNote.isEmpty()) {
                rNote = r.note;
            }
            attemptLeft--;
            if (attemptLeft <= 0 && checkState == 1) {
                checkState = 3;
                if (rNote.isEmpty()) rNote = "网络不可用";
            }
        }
    }

    private static boolean fetch(String url, int kind, Res out) {
        HttpURLConnection conn = null;
        try {
            conn = (HttpURLConnection) new URL(url).openConnection();
            conn.setConnectTimeout(CONNECT_TIMEOUT_MS);
            conn.setReadTimeout(READ_TIMEOUT_MS);
            conn.setInstanceFollowRedirects(true);
            conn.setRequestProperty("User-Agent", "OldName-Updater");
            conn.setRequestProperty("Accept-Encoding", "identity");
            int code = conn.getResponseCode();
            if (code != 200) {
                out.note = "HTTP " + code;
                return false;
            }
            InputStream in = new BufferedInputStream(conn.getInputStream(), 16384);
            ByteArrayOutputStream bos = new ByteArrayOutputStream();
            byte[] buf = new byte[8192];
            int n;
            while ((n = in.read(buf)) > 0) {
                bos.write(buf, 0, n);
                if (bos.size() > 2 * 1024 * 1024) break;
            }
            in.close();
            String body = new String(bos.toByteArray(), "UTF-8");
            if (kind == 0) return parseLatestJson(body, out);
            if (kind == 1) return parseApi(body, out);
            return parseAtom(body, out);
        } catch (Throwable t) {
            String m = t.getMessage();
            out.note = (m == null || m.isEmpty()) ? "连接失败" : ("连接失败 " + m);
            return false;
        } finally {
            if (conn != null) try { conn.disconnect(); } catch (Throwable ignored) {}
        }
    }

    private static String jstr(String body, String key) {
        String pat = "\"" + key + "\"";
        int i = body.indexOf(pat);
        if (i < 0) return "";
        int p = i + pat.length();
        while (p < body.length() && (body.charAt(p) == ' ' || body.charAt(p) == '\t' || body.charAt(p) == '\r' || body.charAt(p) == '\n')) ++p;
        if (p >= body.length() || body.charAt(p) != ':') return "";
        ++p;
        while (p < body.length() && (body.charAt(p) == ' ' || body.charAt(p) == '\t' || body.charAt(p) == '\r' || body.charAt(p) == '\n')) ++p;
        if (p >= body.length() || body.charAt(p) != '"') return "";
        ++p;
        StringBuilder sb = new StringBuilder();
        while (p < body.length()) {
            char c = body.charAt(p++);
            if (c == '\\' && p < body.length()) {
                char e = body.charAt(p++);
                if (e == 'n') sb.append('\n');
                else if (e == 't') sb.append('\t');
                else if (e == 'r') sb.append('\r');
                else if (e == 'u' && p + 4 <= body.length()) { sb.append('?'); p += 4; }
                else sb.append(e);
            } else if (c == '"') break;
            else sb.append(c);
        }
        return sb.toString();
    }

    private static String fileNameOf(String url) {
        int sl = url.lastIndexOf('/');
        return sl < 0 ? url : url.substring(sl + 1);
    }

    private static String apkUrlForTag(String tag) {
        String ver = tag;
        if (!ver.isEmpty() && (ver.charAt(0) == 'v' || ver.charAt(0) == 'V')) ver = ver.substring(1);
        return REPO + "/releases/download/" + tag + "/OldName-" + ver + ".apk";
    }

    private static boolean fillApk(String tag, Res out) {
        out.html = REPO + "/releases/tag/" + tag;
        if (out.assetUrl == null || out.assetUrl.isEmpty()) out.assetUrl = apkUrlForTag(tag);
        out.asset = fileNameOf(out.assetUrl);
        return true;
    }

    private static boolean parseLatestJson(String body, Res out) {
        out.tag = jstr(body, "tag");
        if (out.tag.isEmpty()) { out.note = "更新信息缺少版本号"; return false; }
        String hu = jstr(body, "html_url");
        out.html = hu.isEmpty() ? (REPO + "/releases/tag/" + out.tag) : hu;
        String apk = jstr(body, "android_apk");
        if (!apk.isEmpty()) {
            out.assetUrl = apk;
            out.asset = fileNameOf(apk);
            out.sha = jstr(body, "android_apk_sha256").toLowerCase();
            return true;
        }
        return fillApk(out.tag, out);
    }

    private static boolean parseApi(String body, Res out) {
        int from = 0;
        while (true) {
            int p = body.indexOf("\"tag_name\":", from);
            if (p < 0) { out.note = "未找到版本号"; return false; }
            int next = body.indexOf("\"tag_name\":", p + 11);
            String win = body.substring(p, next < 0 ? body.length() : next);
            if (win.contains("\"draft\":true")) {
                if (next < 0) { out.note = "未找到可用的发布版本"; return false; }
                from = next;
                continue;
            }
            String tag = jstr(win, "tag_name");
            if (tag.isEmpty()) { out.note = "未找到版本号"; return false; }
            out.tag = tag;
            return fillApk(tag, out);
        }
    }

    private static boolean parseAtom(String body, Res out) {
        int e0 = body.indexOf("<entry>");
        if (e0 < 0) { out.note = "发布页没有可用的版本记录"; return false; }
        int e1 = body.indexOf("</entry>", e0);
        String ent = body.substring(e0, e1 < 0 ? body.length() : e1);
        int id0 = ent.indexOf("<id>");
        int id1 = id0 < 0 ? -1 : ent.indexOf("</id>", id0);
        if (id1 < 0) { out.note = "未找到版本号"; return false; }
        String id = ent.substring(id0 + 4, id1).trim();
        int sl = id.lastIndexOf('/');
        String tag = sl < 0 ? "" : id.substring(sl + 1).trim();
        if (tag.isEmpty()) { out.note = "未找到版本号"; return false; }
        out.tag = tag;
        out.html = REPO + "/releases/tag/" + tag;
        String key = REPO + "/releases/download/";
        int p = 0;
        String fbName = "", fbUrl = "";
        while ((p = ent.indexOf(key, p)) >= 0) {
            int v = p;
            while (v < ent.length()) {
                char c = ent.charAt(v);
                if (c == '"' || c == '&' || c == '<' || c == ' ' || c == '\r' || c == '\n') break;
                ++v;
            }
            String url = ent.substring(p, v);
            p = v;
            String name = fileNameOf(url);
            if (!name.endsWith(".apk")) continue;
            if (!name.contains("nomusic")) { out.assetUrl = url; out.asset = name; return true; }
            if (fbUrl.isEmpty()) { fbName = name; fbUrl = url; }
        }
        if (!fbUrl.isEmpty()) { out.assetUrl = fbUrl; out.asset = fbName; return true; }
        return fillApk(tag, out);
    }

    private static void verNums(String v, int[] out) {
        for (int i = 0; i < out.length; ++i) out[i] = 0;
        int p = 0;
        if (!v.isEmpty() && (v.charAt(0) == 'v' || v.charAt(0) == 'V')) ++p;
        int idx = 0;
        while (p < v.length() && idx < out.length) {
            int n = 0; boolean any = false;
            while (p < v.length() && v.charAt(p) >= '0' && v.charAt(p) <= '9') {
                if (n < 100000) n = n * 10 + (v.charAt(p) - '0');
                ++p; any = true;
            }
            if (!any) break;
            out[idx++] = n;
            if (p < v.length() && v.charAt(p) == '.') ++p;
            else break;
        }
    }

    private static int compareVersion(String a, String b) {
        int[] x = new int[4], y = new int[4];
        verNums(a, x); verNums(b, y);
        for (int i = 0; i < 4; ++i) if (x[i] != y[i]) return x[i] > y[i] ? 1 : -1;
        return 0;
    }

    public static int getCheckState() { synchronized (lock) { return checkState; } }
    public static String getResultTag() { synchronized (lock) { return rTag; } }
    public static String getResultHtmlUrl() { synchronized (lock) { return rHtml; } }
    public static String getResultAssetName() { synchronized (lock) { return rAssetName; } }
    public static String getResultAssetUrl() { synchronized (lock) { return rAssetUrl; } }
    public static String getResultSha256() { synchronized (lock) { return rAssetSha; } }
    public static String getResultNote() { synchronized (lock) { return rNote; } }

    // ===================== 下载安装包 =====================
    public static String downloadDir() {
        Context ctx = appCtx;
        if (ctx == null) return "";
        File d = new File(ctx.getFilesDir(), "update");
        if (!d.exists()) d.mkdirs();
        return d.getAbsolutePath();
    }

    public static void downloadAsync(final String url, final String path, final String expectedSha) {
        synchronized (lock) {
            if (downloadState == 1) return;
            downloadState = 1;
            downGot = 0; downTotal = 0; downError = "";
        }
        Thread t = new Thread(new Runnable() {
            @Override public void run() { doDownload(url, path, expectedSha == null ? "" : expectedSha); }
        }, "OldNameDownload");
        t.setDaemon(true);
        t.start();
    }

    private static String sha256File(File f) throws Exception {
        java.security.MessageDigest md = java.security.MessageDigest.getInstance("SHA-256");
        InputStream in = new BufferedInputStream(new java.io.FileInputStream(f), 65536);
        try {
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0) md.update(buf, 0, n);
        } finally {
            in.close();
        }
        byte[] d = md.digest();
        StringBuilder sb = new StringBuilder();
        for (byte b : d) sb.append(String.format("%02x", b & 0xFF));
        return sb.toString();
    }

    private static void doDownload(String url, String path, String expectedSha) {
        HttpURLConnection conn = null;
        InputStream in = null;
        FileOutputStream out = null;
        try {
            conn = (HttpURLConnection) new URL(url).openConnection();
            conn.setConnectTimeout(8000);
            conn.setReadTimeout(20000);
            conn.setInstanceFollowRedirects(true);
            conn.setRequestProperty("User-Agent", "OldName-Updater");
            int code = conn.getResponseCode();
            if (code != 200) throw new IOException("HTTP " + code);
            long total = -1;
            String cl = conn.getHeaderField("Content-Length");
            if (cl != null) {
                try { total = Long.parseLong(cl.trim()); } catch (Throwable ignored) {}
            }
            synchronized (lock) { downTotal = total; }
            File f = new File(path);
            File dir = f.getParentFile();
            if (dir != null && !dir.exists()) dir.mkdirs();
            in = new BufferedInputStream(conn.getInputStream(), 65536);
            out = new FileOutputStream(f, false);
            byte[] buf = new byte[65536];
            long got = 0;
            int n;
            while ((n = in.read(buf)) > 0) {
                out.write(buf, 0, n);
                got += n;
                synchronized (lock) { downGot = got; }
            }
            out.flush();
            out.close();
            out = null;
            if (total > 0 && got != total) throw new IOException("下载不完整");
            File dst = new File(path);
            if (expectedSha.isEmpty()) {
                throw new IOException("缺少校验值，无法校验安装包");
            }
            String actual = sha256File(dst);
            if (!actual.equalsIgnoreCase(expectedSha)) {
                dst.delete();
                throw new IOException("SHA256 校验失败，安装包可能不完整");
            }
            synchronized (lock) {
                downGot = got;
                if (downTotal <= 0) downTotal = got;
                downError = "";
                downloadState = 2;
            }
        } catch (Throwable t) {
            if (out != null) try { out.close(); } catch (Throwable ignored) {}
            String m = t.getMessage();
            synchronized (lock) {
                downError = (m == null || m.isEmpty()) ? "下载失败" : m;
                downloadState = 3;
            }
        } finally {
            if (in != null) try { in.close(); } catch (Throwable ignored) {}
            if (conn != null) try { conn.disconnect(); } catch (Throwable ignored) {}
        }
    }

    public static int getDownloadState() { synchronized (lock) { return downloadState; } }
    public static long getDownloadGot() { synchronized (lock) { return downGot; } }
    public static long getDownloadTotal() { synchronized (lock) { return downTotal; } }
    public static String getDownloadError() { synchronized (lock) { return downError; } }

    // ===================== 安装与打开链接 =====================
    /** 调起系统安装界面：0 已发起，1 需要先允许安装未知应用（已打开设置页），-1 失败。 */
    public static int installApk(String path) {
        Context ctx = appCtx;
        if (ctx == null) return -1;
        try {
            File f = new File(path);
            if (!f.isFile() || f.length() <= 0) return -1;
            if (Build.VERSION.SDK_INT >= 26 && !ctx.getPackageManager().canRequestPackageInstalls()) {
                try {
                    Intent set = new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                            Uri.parse("package:" + ctx.getPackageName()));
                    set.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                    ctx.startActivity(set);
                    return 1;
                } catch (Throwable ignored) {
                    return -1;
                }
            }
            Uri uri = new Uri.Builder().scheme("content").authority(ApkProvider.AUTHORITY)
                    .appendPath(f.getName()).build();
            Intent it = new Intent(Intent.ACTION_VIEW);
            it.setDataAndType(uri, "application/vnd.android.package-archive");
            it.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_GRANT_READ_URI_PERMISSION);
            ctx.startActivity(it);
            return 0;
        } catch (Throwable t) {
            return -1;
        }
    }

    public static boolean openUrl(String url) {
        Context ctx = appCtx;
        if (ctx == null) return false;
        try {
            Intent it = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            it.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            ctx.startActivity(it);
            return true;
        } catch (Throwable t) {
            return false;
        }
    }
}
