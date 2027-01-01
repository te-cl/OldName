#include "on_update.h"

#ifdef __ANDROID__

#include <jni.h>
#include <cstring>
#include <string>

// 安卓版更新：网络与安装都在 Java 层（UpdateHelper）完成，这里只做 JNI 桥接与状态轮询。
extern "C" void on_update_android_bind(JNIEnv* env, JavaVM* vm);

namespace upd {
namespace {

JavaVM* g_vm = nullptr;
jclass g_cls = nullptr;
jmethodID m_checkAsync = nullptr, m_getCheckState = nullptr;
jmethodID m_resultTag = nullptr, m_resultHtml = nullptr, m_resultAssetName = nullptr,
          m_resultAssetUrl = nullptr, m_resultSha = nullptr, m_resultNote = nullptr;
jmethodID m_downloadAsync = nullptr, m_getDownloadState = nullptr, m_getDownloadGot = nullptr,
          m_getDownloadTotal = nullptr, m_getDownloadError = nullptr;
jmethodID m_downloadDir = nullptr, m_installApk = nullptr, m_openUrl = nullptr;

JNIEnv* env() {
    if (!g_vm) return nullptr;
    JNIEnv* e = nullptr;
    if (g_vm->GetEnv((void**)&e, JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    }
    return e;
}

std::string callStr(jmethodID m) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m) return std::string();
    jstring js = (jstring)e->CallStaticObjectMethod(g_cls, m);
    if (e->ExceptionCheck()) { e->ExceptionClear(); if (js) e->DeleteLocalRef(js); return std::string(); }
    std::string out;
    if (js) {
        const char* c = e->GetStringUTFChars(js, nullptr);
        if (c) { out = c; e->ReleaseStringUTFChars(js, c); }
        e->DeleteLocalRef(js);
    }
    return out;
}

void ver_nums(const std::string& v, int out[4]) {
    for (int i = 0; i < 4; ++i) out[i] = 0;
    size_t p = 0;
    if (p < v.size() && (v[p] == 'v' || v[p] == 'V')) ++p;
    int idx = 0;
    while (p < v.size() && idx < 4) {
        int n = 0;
        bool any = false;
        while (p < v.size() && v[p] >= '0' && v[p] <= '9') {
            if (n < 100000) n = n * 10 + (v[p] - '0');
            ++p;
            any = true;
        }
        if (!any) break;
        out[idx++] = n;
        if (p < v.size() && v[p] == '.') ++p;
        else break;
    }
}

}  // namespace

void init() {}
void shutdown() {}

bool check_async(const std::string& current_version) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m_checkAsync) return false;
    jstring js = e->NewStringUTF(current_version.c_str());
    e->CallStaticVoidMethod(g_cls, m_checkAsync, js);
    if (js) e->DeleteLocalRef(js);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return false; }
    return true;
}

int check_poll(Result& out) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m_getCheckState) return 0;
    int st = (int)e->CallStaticIntMethod(g_cls, m_getCheckState);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return 0; }
    if (st == 2 || st == 3) {
        out = Result();
        out.tag = callStr(m_resultTag);
        out.html_url = callStr(m_resultHtml);
        out.asset_name = callStr(m_resultAssetName);
        out.asset_url = callStr(m_resultAssetUrl);
        out.asset_sha256 = callStr(m_resultSha);
        out.note = callStr(m_resultNote);
    }
    return st;
}

bool download_async(const std::string& url, const std::string& save_path, long long expect_size,
                    const std::string& expected_sha256) {
    (void)expect_size;
    JNIEnv* e = env();
    if (!e || !g_cls || !m_downloadAsync) return false;
    jstring ju = e->NewStringUTF(url.c_str());
    jstring jp = e->NewStringUTF(save_path.c_str());
    jstring js = e->NewStringUTF(expected_sha256.c_str());
    e->CallStaticVoidMethod(g_cls, m_downloadAsync, ju, jp, js);
    if (ju) e->DeleteLocalRef(ju);
    if (jp) e->DeleteLocalRef(jp);
    if (js) e->DeleteLocalRef(js);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return false; }
    return true;
}

int download_poll(long long& got, long long& total, std::string& err) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m_getDownloadState) return 0;
    int st = (int)e->CallStaticIntMethod(g_cls, m_getDownloadState);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return 0; }
    got = (long long)e->CallStaticLongMethod(g_cls, m_getDownloadGot);
    total = (long long)e->CallStaticLongMethod(g_cls, m_getDownloadTotal);
    if (e->ExceptionCheck()) e->ExceptionClear();
    if (st == 3) err = callStr(m_getDownloadError);
    return st;
}

void download_cancel() {}

int compare_version(const std::string& a, const std::string& b) {
    int x[4], y[4];
    ver_nums(a, x);
    ver_nums(b, y);
    for (int i = 0; i < 4; ++i) {
        if (x[i] != y[i]) return x[i] > y[i] ? 1 : -1;
    }
    return 0;
}

std::string download_dir() {
    return callStr(m_downloadDir);
}

int run_installer(const std::string& path) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m_installApk) return -1;
    jstring jp = e->NewStringUTF(path.c_str());
    int r = (int)e->CallStaticIntMethod(g_cls, m_installApk, jp);
    if (jp) e->DeleteLocalRef(jp);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return -1; }
    return r;
}

bool open_url(const std::string& url) {
    JNIEnv* e = env();
    if (!e || !g_cls || !m_openUrl) return false;
    jstring ju = e->NewStringUTF(url.c_str());
    bool ok = e->CallStaticBooleanMethod(g_cls, m_openUrl, ju) == JNI_TRUE;
    if (ju) e->DeleteLocalRef(ju);
    if (e->ExceptionCheck()) { e->ExceptionClear(); return false; }
    return ok;
}

void reveal_file(const std::string& path) { (void)path; }

}  // namespace upd

extern "C" void on_update_android_bind(JNIEnv* env, JavaVM* vm) {
    if (!env || !vm) return;
    upd::g_vm = vm;
    jclass local = env->FindClass("com/oldname/vn/UpdateHelper");
    if (!local) { env->ExceptionClear(); return; }
    upd::g_cls = (jclass)env->NewGlobalRef(local);
    upd::m_checkAsync = env->GetStaticMethodID(local, "checkAsync", "(Ljava/lang/String;)V");
    upd::m_getCheckState = env->GetStaticMethodID(local, "getCheckState", "()I");
    upd::m_resultTag = env->GetStaticMethodID(local, "getResultTag", "()Ljava/lang/String;");
    upd::m_resultHtml = env->GetStaticMethodID(local, "getResultHtmlUrl", "()Ljava/lang/String;");
    upd::m_resultAssetName = env->GetStaticMethodID(local, "getResultAssetName", "()Ljava/lang/String;");
    upd::m_resultAssetUrl = env->GetStaticMethodID(local, "getResultAssetUrl", "()Ljava/lang/String;");
    upd::m_resultSha = env->GetStaticMethodID(local, "getResultSha256", "()Ljava/lang/String;");
    upd::m_resultNote = env->GetStaticMethodID(local, "getResultNote", "()Ljava/lang/String;");
    upd::m_downloadAsync = env->GetStaticMethodID(local, "downloadAsync", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    upd::m_getDownloadState = env->GetStaticMethodID(local, "getDownloadState", "()I");
    upd::m_getDownloadGot = env->GetStaticMethodID(local, "getDownloadGot", "()J");
    upd::m_getDownloadTotal = env->GetStaticMethodID(local, "getDownloadTotal", "()J");
    upd::m_getDownloadError = env->GetStaticMethodID(local, "getDownloadError", "()Ljava/lang/String;");
    upd::m_downloadDir = env->GetStaticMethodID(local, "downloadDir", "()Ljava/lang/String;");
    upd::m_installApk = env->GetStaticMethodID(local, "installApk", "(Ljava/lang/String;)I");
    upd::m_openUrl = env->GetStaticMethodID(local, "openUrl", "(Ljava/lang/String;)Z");
    if (env->ExceptionCheck()) env->ExceptionClear();
    env->DeleteLocalRef(local);
}

#endif  // __ANDROID__
