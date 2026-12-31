// Android 原生入口：JNI 生命周期、资源解包、软件呈现与音频桥。
// 引擎本体（game/src）不引入任何 Android 头文件，平台差异集中在这里。
#include <jni.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "on.h"

#define LOG_TAG "OldName"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static JavaVM* g_vm = NULL;
static Game* g_game = NULL;
static Surface g_frame;
static ANativeWindow* g_window = NULL;
static int g_win_w = 0, g_win_h = 0;       // SurfaceView 尺寸
static int g_view_ox = 0, g_view_oy = 0, g_view_dw = 0, g_view_dh = 0; // 最近一次呈现的画面区域
static std::string g_root_dir;

// NativeAudio 的类引用与方法 ID 在 JNI_OnLoad 里按加载类的 ClassLoader 解析并缓存；
// 原生线程 AttachCurrentThread 后直接 FindClass 可能找不到应用类。
static jclass g_audio_cls = NULL;
static jmethodID g_m_play = NULL, g_m_stop = NULL, g_m_vol = NULL, g_m_pause = NULL, g_m_resume = NULL, g_m_playing = NULL, g_m_sfx = NULL;

static JNIEnv* jenv() {
    if (!g_vm) return NULL;
    JNIEnv* env = NULL;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&env, NULL) != JNI_OK) return NULL;
    }
    return env;
}

static bool copy_asset_file(AAssetManager* mgr, const std::string& asset_path, const std::string& dst_path) {
    AAsset* a = AAssetManager_open(mgr, asset_path.c_str(), AASSET_MODE_STREAMING);
    if (!a) return false;
    ensure_dir(dst_path.substr(0, dst_path.find_last_of('/')));
    FILE* out = fopen(dst_path.c_str(), "wb");
    if (!out) { AAsset_close(a); return false; }
    char buf[65536];
    int n;
    while ((n = AAsset_read(a, buf, sizeof(buf))) > 0) fwrite(buf, 1, (size_t)n, out);
    fclose(out);
    AAsset_close(a);
    return true;
}

static void extract_dir(AAssetManager* mgr, const std::string& asset_dir, const std::string& dst_dir) {
    AAssetDir* d = AAssetManager_openDir(mgr, asset_dir.c_str());
    if (!d) return;
    const char* name;
    while ((name = AAssetDir_getNextFileName(d)) != NULL) {
        std::string ap = asset_dir + "/" + name;
        std::string dp = dst_dir + "/" + name;
        AAsset* test = AAssetManager_open(mgr, ap.c_str(), AASSET_MODE_STREAMING);
        if (test) {
            AAsset_close(test);
            copy_asset_file(mgr, ap, dp);
        } else {
            ensure_dir(dp);
            extract_dir(mgr, ap, dp);
        }
    }
    AAssetDir_close(d);
}

static std::string read_small_file(const std::string& path) {
    std::string s = read_file(path.c_str());
    return s;
}

static void write_marker(const std::string& path, const std::string& text) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
}

// 把 assets/data 解包到应用私有目录。版本标记一致且 story.rt 存在时跳过，后续启动直接复用。
static bool extract_assets(JNIEnv* env, jobject asset_mgr_obj, const std::string& files_dir) {
    AAssetManager* mgr = AAssetManager_fromJava(env, asset_mgr_obj);
    if (!mgr) return false;
    std::string data_dst = join_path(files_dir, "data");
    std::string marker_path = join_path(data_dst, ".data_ver");
    std::string want = read_file(join_path(data_dst, "version.tag").c_str());
    std::string have = read_file(marker_path.c_str());
    if (!want.empty() && want == have && file_exists(join_path(data_dst, "story.rt").c_str())) return true;
    ensure_dir(data_dst);
    // 只解包不足 1MB 的文本数据与点阵字体。配乐以未压缩资产形式留在 APK 内，
    // 由 MediaPlayer 通过 AssetFileDescriptor 直接播放，避免首次启动复制上百 MB 造成黑屏。
    extract_dir(mgr, "data", data_dst);
    // 首次解包后 version.tag 才存在，此时再读取并写入版本标记，避免每次启动重复解包。
    want = read_file(join_path(data_dst, "version.tag").c_str());
    if (!want.empty()) write_marker(marker_path, want);
    return file_exists(join_path(data_dst, "story.rt").c_str());
}

static void present(Surface& s) {
    if (!g_window) return;
    int ww = g_win_w, wh = g_win_h;
    if (ww <= 0 || wh <= 0) {
        ww = ANativeWindow_getWidth(g_window);
        wh = ANativeWindow_getHeight(g_window);
    }
    if (ww <= 0 || wh <= 0) return;
    ANativeWindow_setBuffersGeometry(g_window, ww, wh, WINDOW_FORMAT_RGBA_8888);
    ANativeWindow_Buffer buf;
    if (ANativeWindow_lock(g_window, &buf, NULL) != 0) return;
    uint32_t* dst = (uint32_t*)buf.bits;
    int bw = buf.width, bh = buf.height, stride = buf.stride;
    if (!dst || bw <= 0 || bh <= 0) { ANativeWindow_unlockAndPost(g_window); return; }

    // 等比缩放铺满可用区域并居中，手机与平板不同宽高比下不变形。
    int dw = bw, dh = (int)((long long)bw * VN_H / VN_W);
    if (dh > bh) { dh = bh; dw = (int)((long long)bh * VN_W / VN_H); }
    if (dw > bw) dw = bw;
    if (dh > bh) dh = bh;
    int ox = (bw - dw) / 2, oy = (bh - dh) / 2;
    g_view_ox = ox; g_view_oy = oy; g_view_dw = dw; g_view_dh = dh;

    for (int y = 0; y < bh; ++y) {
        uint32_t* row = dst + (size_t)y * stride;
        if (y < oy || y >= oy + dh) {
            for (int x = 0; x < bw; ++x) row[x] = 0xFF000000u;
            continue;
        }
        int sy = (int)((long long)(y - oy) * VN_H / dh);
        if (sy >= VN_H) sy = VN_H - 1;
        const DWORD* src = s.px + (size_t)sy * s.w;
        for (int x = 0; x < bw; ++x) {
            if (x < ox || x >= ox + dw) { row[x] = 0xFF000000u; continue; }
            int sx = (int)((long long)(x - ox) * VN_W / dw);
            if (sx >= VN_W) sx = VN_W - 1;
            DWORD c = src[sx];
            row[x] = 0xFF000000u | ((c & 0xFFu) << 16) | (c & 0xFF00u) | ((c >> 16) & 0xFFu);
        }
    }
    ANativeWindow_unlockAndPost(g_window);
}

// ===================== 音频桥（由 audio.cpp 的非 Windows 分支调用） =====================
static jclass audio_class(JNIEnv* env) {
    if (g_audio_cls) return g_audio_cls;
    jclass cls = env->FindClass("com/oldname/vn/NativeAudio");
    if (!cls) { env->ExceptionClear(); return NULL; }
    return cls;
}

extern "C" {
void on_android_bgm_play(const char* path, int vol) {
    JNIEnv* env = jenv();
    if (!env) return;
    jclass cls = audio_class(env);
    if (!cls) return;
    jmethodID mid = g_m_play ? g_m_play : env->GetStaticMethodID(cls, "playBgm", "(Ljava/lang/String;I)V");
    if (mid) {
        jvalue args[2];
        args[0].l = env->NewStringUTF(path);
        args[1].i = vol;
        env->CallStaticVoidMethodA(cls, mid, args);
        env->DeleteLocalRef(args[0].l);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

void on_android_bgm_stop() {
    JNIEnv* env = jenv(); if (!env) return;
    jclass cls = audio_class(env); if (!cls) return;
    jmethodID mid = g_m_stop ? g_m_stop : env->GetStaticMethodID(cls, "stopBgm", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

void on_android_bgm_pause() {
    JNIEnv* env = jenv(); if (!env) return;
    jclass cls = audio_class(env); if (!cls) return;
    jmethodID mid = g_m_pause ? g_m_pause : env->GetStaticMethodID(cls, "pauseBgm", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

void on_android_bgm_resume() {
    JNIEnv* env = jenv(); if (!env) return;
    jclass cls = audio_class(env); if (!cls) return;
    jmethodID mid = g_m_resume ? g_m_resume : env->GetStaticMethodID(cls, "resumeBgm", "()V");
    if (mid) env->CallStaticVoidMethod(cls, mid);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

void on_android_bgm_volume(int vol) {
    JNIEnv* env = jenv(); if (!env) return;
    jclass cls = audio_class(env); if (!cls) return;
    jmethodID mid = g_m_vol ? g_m_vol : env->GetStaticMethodID(cls, "setBgmVolume", "(I)V");
    if (mid) { jvalue a[1]; a[0].i = vol; env->CallStaticVoidMethodA(cls, mid, a); }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

int on_android_bgm_playing() {
    JNIEnv* env = jenv(); if (!env) return 0;
    jclass cls = audio_class(env); if (!cls) return 0;
    jmethodID mid = g_m_playing ? g_m_playing : env->GetStaticMethodID(cls, "isBgmPlaying", "()Z");
    jboolean r = JNI_FALSE;
    if (mid) r = env->CallStaticBooleanMethod(cls, mid);
    if (env->ExceptionCheck()) { env->ExceptionClear(); r = JNI_FALSE; }
    if (!g_audio_cls) env->DeleteLocalRef(cls);
    return r == JNI_TRUE ? 1 : 0;
}

void on_android_sfx_play(const short* pcm, int samples, int rate, int vol) {
    JNIEnv* env = jenv(); if (!env || samples <= 0) return;
    jclass cls = audio_class(env); if (!cls) return;
    jmethodID mid = g_m_sfx ? g_m_sfx : env->GetStaticMethodID(cls, "sfx", "([SII)V");
    if (mid) {
        jshortArray arr = env->NewShortArray(samples);
        if (arr) {
            env->SetShortArrayRegion(arr, 0, samples, (const jshort*)pcm);
            jvalue args[3]; args[0].l = arr; args[1].i = rate; args[2].i = vol;
            env->CallStaticVoidMethodA(cls, mid, args);
            env->DeleteLocalRef(arr);
        }
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (!g_audio_cls) env->DeleteLocalRef(cls);
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved) {
    (void)reserved;
    g_vm = vm;
    JNIEnv* env = NULL;
    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) == JNI_OK && env) {
        jclass local = env->FindClass("com/oldname/vn/NativeAudio");
        if (local) {
            g_audio_cls = (jclass)env->NewGlobalRef(local);
            g_m_play = env->GetStaticMethodID(local, "playBgm", "(Ljava/lang/String;I)V");
            g_m_stop = env->GetStaticMethodID(local, "stopBgm", "()V");
            g_m_vol = env->GetStaticMethodID(local, "setBgmVolume", "(I)V");
            g_m_pause = env->GetStaticMethodID(local, "pauseBgm", "()V");
            g_m_resume = env->GetStaticMethodID(local, "resumeBgm", "()V");
            g_m_playing = env->GetStaticMethodID(local, "isBgmPlaying", "()Z");
            g_m_sfx = env->GetStaticMethodID(local, "sfx", "([SII)V");
            if (env->ExceptionCheck()) env->ExceptionClear();
            env->DeleteLocalRef(local);
        } else {
            env->ExceptionClear();
        }
    }
    return JNI_VERSION_1_6;
}

// ===================== NativeBridge =====================
JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeInit(JNIEnv* env, jclass, jobject asset_mgr, jstring files_dir) {
    if (g_game) return;
    const char* fd = env->GetStringUTFChars(files_dir, NULL);
    g_root_dir = fd ? fd : "";
    env->ReleaseStringUTFChars(files_dir, fd);
    ensure_dir(g_root_dir);
    bool ok = extract_assets(env, asset_mgr, g_root_dir);
    std::string data_path = join_path(g_root_dir, "data");
    set_data_dir(data_path);
    set_save_dir(join_path(g_root_dir, "save"));
    g_game = new Game();
    g_frame.create(VN_W, VN_H);
    g_game->init(NULL);
    LOGI("init done: assets_ok=%d data=%s", ok ? 1 : 0, data_path.c_str());
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeSetSurface(JNIEnv* env, jclass, jobject surface) {
    if (g_window) {
        ANativeWindow_release(g_window);
        g_window = NULL;
    }
    if (surface) {
        g_window = ANativeWindow_fromSurface(env, surface);
        if (g_window) {
            g_win_w = ANativeWindow_getWidth(g_window);
            g_win_h = ANativeWindow_getHeight(g_window);
        }
    }
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeResize(JNIEnv*, jclass, jint w, jint h) {
    g_win_w = w; g_win_h = h;
    if (g_window) ANativeWindow_setBuffersGeometry(g_window, w, h, WINDOW_FORMAT_RGBA_8888);
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeFrame(JNIEnv*, jclass) {
    if (!g_game) return;
    DWORD now = now_ms();
    g_game->tick(now);
    g_game->render(g_frame);
    present(g_frame);
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeTouch(JNIEnv*, jclass, jint x, jint y) {
    if (!g_game) return;
    int ww = g_win_w, wh = g_win_h;
    if (ww <= 0 || wh <= 0) return;
    if (g_view_dw <= 0 || g_view_dh <= 0) return;
    int vx = (int)((long long)(x - g_view_ox) * VN_W / g_view_dw);
    int vy = (int)((long long)(y - g_view_oy) * VN_H / g_view_dh);
    if (vx < 0) vx = 0;
    if (vy < 0) vy = 0;
    if (vx >= VN_W) vx = VN_W - 1;
    if (vy >= VN_H) vy = VN_H - 1;
    g_game->on_mouse(vx, vy, true, false);
}

JNIEXPORT jint JNICALL Java_com_oldname_vn_NativeBridge_nativeBack(JNIEnv*, jclass) {
    if (!g_game) return 1;
    if (g_game->at_title()) return 0;
    g_game->on_key(VK_ESCAPE, true);
    g_game->on_key(VK_ESCAPE, false);
    return 1;
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativePause(JNIEnv*, jclass) {
    audio::set_app_paused(true);
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeResume(JNIEnv*, jclass) {
    audio::set_app_paused(false);
}

JNIEXPORT void JNICALL Java_com_oldname_vn_NativeBridge_nativeDestroy(JNIEnv*, jclass) {
    if (g_game) {
        g_game->shutdown();
        delete g_game;
        g_game = NULL;
    }
    g_frame.destroy();
    if (g_window) { ANativeWindow_release(g_window); g_window = NULL; }
}
}  // extern "C"
