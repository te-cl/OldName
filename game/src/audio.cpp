#include "vn.h"
#ifdef _WIN32
#include <mmsystem.h>
#endif
#include <cstring>

#ifndef _WIN32
extern "C" {
void on_android_bgm_play(const char* path, int vol);
void on_android_bgm_stop();
void on_android_bgm_volume(int vol);
void on_android_bgm_pause();
void on_android_bgm_resume();
int on_android_bgm_playing();
void on_android_sfx_play(const short* pcm, int samples, int rate, int vol);
}
#endif

// 配乐：Windows 用 MCI mpegvideo 播放 data/music/Txx.mp3，没有 MP3 解码器时静默降级；
// Android 通过 JNI 交给 MediaPlayer。音效由程序合成，两边共用同一套合成代码。
namespace audio {

#ifdef _WIN32
static bool g_mci_open = false;
static std::string g_mood = "none";
static DWORD g_mci_check = 0;
static int g_music_vol = 70;
static int g_sfx_vol = 70;

static HWAVEOUT g_sfx_dev = 0;
static WAVEHDR g_sfx_hdr;
static std::vector<short> g_sfx_buf;
static bool g_sfx_prepared = false;
static unsigned int g_seed = 0x9e3779b9u;

static float noise() {
    g_seed = g_seed * 1664525u + 1013904223u;
    return ((g_seed >> 8) & 0xFFFF) / 32768.0f - 1.0f;
}

static void close_mci() {
    if (g_mci_open) {
        mciSendStringW(L"stop onmusic", NULL, 0, NULL);
        mciSendStringW(L"close onmusic", NULL, 0, NULL);
    }
    g_mci_open = false;
}

static bool open_mci(const std::string& path) {
    close_mci();
    std::wstring wpath = u8_to_w(path);
    std::wstring cmd = L"open \"" + wpath + L"\" type mpegvideo alias onmusic";
    if (mciSendStringW(cmd.c_str(), NULL, 0, NULL) != 0) return false;
    g_mci_open = true;
    wchar_t vol[64];
    wsprintfW(vol, L"setaudio onmusic volume to %d", g_music_vol * 10);
    mciSendStringW(vol, NULL, 0, NULL);
    if (mciSendStringW(L"play onmusic", NULL, 0, NULL) != 0) { close_mci(); return false; }
    g_mci_check = GetTickCount();
    return true;
}

#else
static std::string g_mood = "none";
static int g_music_vol = 70;
static int g_sfx_vol = 70;
static bool g_paused = false;
static unsigned int g_seed = 0x9e3779b9u;
static std::vector<short> g_sfx_buf;
#endif

#ifndef _WIN32
static float noise() {
    g_seed = g_seed * 1664525u + 1013904223u;
    return ((g_seed >> 8) & 0xFFFF) / 32768.0f - 1.0f;
}
#endif

static std::string canon_mood(const std::string& in) {
    std::string m = in;
    while (!m.empty() && (unsigned char)m.front() <= ' ') m.erase(m.begin());
    while (!m.empty() && (unsigned char)m.back() <= ' ') m.pop_back();
    if (m.size() == 3 && (m[0] == 'T' || m[0] == 't') && m[1] >= '0' && m[1] <= '9' && m[2] >= '0' && m[2] <= '9') {
        m[0] = 'T';
    } else if (m.size() == 2 && m[0] >= '0' && m[0] <= '9' && m[1] >= '0' && m[1] <= '9') {
        m = "T" + m;
    }
    return m;
}

#ifdef _WIN32
void init() {
    g_mood = "none";
    g_sfx_buf.clear();
    g_sfx_prepared = false;
}

void shutdown() {
    close_mci();
    if (g_sfx_dev) {
        waveOutReset(g_sfx_dev);
        if (g_sfx_prepared) { waveOutUnprepareHeader(g_sfx_dev, &g_sfx_hdr, sizeof(g_sfx_hdr)); g_sfx_prepared = false; }
        waveOutClose(g_sfx_dev);
        g_sfx_dev = 0;
    }
    g_sfx_buf.clear();
}

void set_mood(const std::string& mood_in) {
    std::string mood = canon_mood(mood_in);
    if (mood == "none" || mood == "NONE") mood = "none";
    if (mood == g_mood) return;
    close_mci();
    g_mood = mood;
    if (mood == "none") return;
    std::string path = join_path(join_path(data_dir(), "music"), mood + ".mp3");
    if (file_exists(path.c_str())) {
        if (!open_mci(path)) {
            // 没有 MP3 解码器：保持静音，但记住曲目名，不反复重试。
        }
    }
}

void set_volume(int v) { set_music_volume(v); }
int volume() { return g_music_vol; }
void set_music_volume(int v) {
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_music_vol = v;
    if (g_mci_open) {
        wchar_t cmd[64];
        wsprintfW(cmd, L"setaudio onmusic volume to %d", g_music_vol * 10);
        mciSendStringW(cmd, NULL, 0, NULL);
    }
}
int music_volume() { return g_music_vol; }
void set_sfx_volume(int v) {
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_sfx_vol = v;
    if (g_sfx_dev) {
        DWORD vol = (DWORD)((g_sfx_vol * 0xFFFF / 100) | ((g_sfx_vol * 0xFFFF / 100) << 16));
        waveOutSetVolume(g_sfx_dev, vol);
    }
}
int sfx_volume() { return g_sfx_vol; }
std::string current() { return g_mood; }

void tick() {
    if (!g_mci_open) return;
    DWORD now = GetTickCount();
    if (now - g_mci_check < 700) return;
    g_mci_check = now;
    wchar_t buf[64];
    buf[0] = 0;
    if (mciSendStringW(L"status onmusic mode", buf, 63, NULL) != 0) { close_mci(); return; }
    if (wcscmp(buf, L"stopped") == 0) {
        mciSendStringW(L"seek onmusic to start", NULL, 0, NULL);
        mciSendStringW(L"play onmusic", NULL, 0, NULL);
    }
}

std::string status() {
    if (g_mci_open) {
        wchar_t buf[64];
        buf[0] = 0;
        mciSendStringW(L"status onmusic mode", buf, 63, NULL);
        return std::string("mci:") + w_to_u8(buf);
    }
    if (g_mood != "none") return "silent:" + g_mood;
    return "none";
}

void set_app_paused(bool p) { (void)p; }
#else
void init() {
    g_mood = "none";
    g_paused = false;
    g_sfx_buf.clear();
    on_android_bgm_stop();
}

void shutdown() {
    on_android_bgm_stop();
    g_mood = "none";
    g_sfx_buf.clear();
}

void set_mood(const std::string& mood_in) {
    std::string mood = canon_mood(mood_in);
    if (mood == "none" || mood == "NONE") mood = "none";
    if (mood == g_mood) return;
    on_android_bgm_stop();
    g_mood = mood;
    if (mood == "none") return;
    std::string path = join_path(join_path(data_dir(), "music"), mood + ".mp3");
    if (file_exists(path.c_str()) && !g_paused) on_android_bgm_play(path.c_str(), g_music_vol);
}

void set_music_volume(int v);
void set_volume(int v) { set_music_volume(v); }
int volume() { return g_music_vol; }
void set_music_volume(int v) {
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_music_vol = v;
    on_android_bgm_volume(g_music_vol);
}
int music_volume() { return g_music_vol; }
void set_sfx_volume(int v) {
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    g_sfx_vol = v;
}
int sfx_volume() { return g_sfx_vol; }
std::string current() { return g_mood; }

void tick() {
    if (g_paused || g_mood == "none") return;
    static DWORD last_check = 0;
    DWORD now = now_ms();
    if (now - last_check < 1500) return;
    last_check = now;
    if (!on_android_bgm_playing()) {
        std::string path = join_path(join_path(data_dir(), "music"), g_mood + ".mp3");
        if (file_exists(path.c_str())) on_android_bgm_play(path.c_str(), g_music_vol);
    }
}

std::string status() {
    if (g_mood == "none") return "none";
    return std::string("android:") + g_mood;
}

void set_app_paused(bool p) {
    g_paused = p;
    if (p) {
        on_android_bgm_pause();
    } else {
        on_android_bgm_resume();
    }
}
#endif

// ---------- 音效合成 ----------
struct SfxSpec { int kind; int ms; };
static SfxSpec sfx_spec(const std::string& n) {
    if (n == "粉笔") return SfxSpec{0, 70};
    if (n == "上课铃") return SfxSpec{2, 600};
    if (n == "下课铃") return SfxSpec{2, 520};
    if (n == "吊扇") return SfxSpec{9, 500};
    if (n == "蝉") return SfxSpec{16, 700};
    if (n == "雨") return SfxSpec{18, 800};
    if (n == "雷") return SfxSpec{17, 950};
    if (n == "翻纸") return SfxSpec{1, 180};
    if (n == "笔尖") return SfxSpec{0, 80};
    if (n == "手机震动") return SfxSpec{6, 450};
    if (n == "消息提示") return SfxSpec{3, 300};
    if (n == "电话拨号") return SfxSpec{19, 500};
    if (n == "电视新闻") return SfxSpec{7, 450};
    if (n == "公共屏广告") return SfxSpec{3, 350};
    if (n == "铅字落盘") return SfxSpec{8, 170};
    if (n == "脚步") return SfxSpec{4, 160};
    if (n == "铁门") return SfxSpec{4, 380};
    if (n == "铁链") return SfxSpec{8, 320};
    if (n == "机器") return SfxSpec{9, 550};
    if (n == "汽笛") return SfxSpec{13, 700};
    if (n == "电梯") return SfxSpec{9, 400};
    if (n == "电梯到站") return SfxSpec{3, 320};
    if (n == "枪声") return SfxSpec{10, 260};
    if (n == "玻璃碎") return SfxSpec{11, 360};
    if (n == "心跳") return SfxSpec{12, 520};
    if (n == "钟声") return SfxSpec{2, 820};
    if (n == "针线") return SfxSpec{0, 90};
    if (n == "印刷机") return SfxSpec{9, 650};
    if (n == "打火机") return SfxSpec{0, 110};
    if (n == "杯碟") return SfxSpec{8, 180};
    if (n == "车门") return SfxSpec{4, 260};
    if (n == "发动机") return SfxSpec{9, 700};
    if (n == "水声") return SfxSpec{15, 550};
    if (n == "人群") return SfxSpec{14, 700};
    if (n == "喇叭") return SfxSpec{13, 520};
    if (n == "警报") return SfxSpec{5, 800};
    if (n == "快门") return SfxSpec{0, 70};
    // 英文/未知名称按类别宽松匹配
    if (n == "gun" || n == "shot") return SfxSpec{10, 260};
    if (n == "alarm") return SfxSpec{5, 800};
    if (n == "click" || n == "pen") return SfxSpec{0, 70};
    if (n == "tape") return SfxSpec{9, 400};
    if (n == "drip") return SfxSpec{15, 120};
    return SfxSpec{0, 70};
}

static void synth_sfx(int kind, int ms) {
    const int rate = 22050;
    int n = rate * ms / 1000;
    if (n < 64) n = 64;
    g_sfx_buf.resize(n);
    float lp = 0.0f, bp = 0.0f;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / rate;
        float u = (float)i / n;
        float env = 1.0f;
        float v = 0.0f;
        switch (kind) {
        case 0:
            env = expf(-t * 38.0f);
            v = sinf(6.2831853f * 1500.0f * t) * 0.45f * env;
            break;
        case 1: {
            lp += 0.35f * (noise() - lp);
            env = (1.0f - u) * (1.0f - u);
            v = lp * 0.8f * env;
            break;
        }
        case 2: {
            env = expf(-t * (kind == 2 ? 3.2f : 3.2f));
            v = (sinf(6.2831853f * 880.0f * t) + 0.45f * sinf(6.2831853f * 1320.0f * t) +
                 0.22f * sinf(6.2831853f * 2640.0f * t)) * 0.33f * env;
            break;
        }
        case 3: {
            float f = (u < 0.5f) ? 660.0f : 990.0f;
            env = expf(-fmodf(t, 0.15f) * 12.0f);
            v = sinf(6.2831853f * f * t) * 0.4f * env * (u > 0.92f ? (1.0f - u) / 0.08f : 1.0f);
            break;
        }
        case 4: {
            env = expf(-t * 12.0f);
            lp += 0.2f * (noise() - lp);
            v = (sinf(6.2831853f * 76.0f * t) * 0.5f + lp * 0.35f) * env;
            break;
        }
        case 5: {
            float f = ((int)(t * 3.0f) % 2) ? 880.0f : 660.0f;
            env = (u > 0.9f) ? (1.0f - u) / 0.1f : 1.0f;
            v = sinf(6.2831853f * f * t) * 0.32f * env;
            break;
        }
        case 6: {
            float pulse = ((int)(t * 14.0f) % 2) ? 1.0f : 0.0f;
            env = (u > 0.9f) ? (1.0f - u) / 0.1f : 1.0f;
            v = sinf(6.2831853f * 58.0f * t) * 0.55f * pulse * env;
            break;
        }
        case 7: {
            float hp = noise() - lp;
            lp += 0.3f * (noise() - lp);
            env = 0.4f + 0.6f * ((int)(t * 25.0f) % 2);
            v = hp * 0.25f * env * (1.0f - u * 0.6f);
            break;
        }
        case 8: {
            env = expf(-t * 9.0f);
            v = (sinf(6.2831853f * 1900.0f * t) + 0.5f * sinf(6.2831853f * 2730.0f * t) +
                 0.3f * sinf(6.2831853f * 4100.0f * t)) * 0.26f * env;
            break;
        }
        case 9: {
            float pulse = 0.6f + 0.4f * sinf(6.2831853f * 2.2f * t);
            lp += 0.12f * (noise() - lp);
            env = (u > 0.85f) ? (1.0f - u) / 0.15f : 1.0f;
            v = (sinf(6.2831853f * 92.0f * t) * 0.32f + lp * 0.3f) * pulse * env;
            break;
        }
        case 10: {
            env = expf(-t * 18.0f);
            lp += 0.5f * (noise() - lp);
            v = (lp * 0.9f + sinf(6.2831853f * 62.0f * t) * 0.6f) * env;
            break;
        }
        case 11: {
            env = expf(-t * 10.0f);
            float burst = ((int)(t * 55.0f) % 3 == 0) ? 1.0f : 0.25f;
            v = (sinf(6.2831853f * 3200.0f * t) + 0.6f * sinf(6.2831853f * 4700.0f * t) + noise() * 0.4f) * 0.24f * env * burst;
            break;
        }
        case 12: {
            float tt = fmodf(t, 0.26f);
            env = expf(-tt * 22.0f);
            v = sinf(6.2831853f * 58.0f * tt) * 0.62f * env;
            break;
        }
        case 13: {
            float a = u < 0.1f ? u / 0.1f : (u > 0.85f ? (1.0f - u) / 0.15f : 1.0f);
            v = (sinf(6.2831853f * 300.0f * t) * 0.35f + sinf(6.2831853f * 420.0f * t) * 0.22f) * a;
            break;
        }
        case 14: {
            lp += 0.08f * (noise() - lp);
            bp += 0.02f * (noise() - bp);
            env = (u > 0.8f) ? (1.0f - u) / 0.2f : (u < 0.1f ? u / 0.1f : 1.0f);
            v = (bp * 1.5f + lp * 0.8f) * (0.7f + 0.3f * sinf(6.2831853f * 3.1f * t)) * 0.35f * env;
            break;
        }
        case 15: {
            lp += 0.2f * (noise() - lp);
            env = (u > 0.8f) ? (1.0f - u) / 0.2f : 1.0f;
            v = (lp * 0.6f + sinf(6.2831853f * (300.0f + 200.0f * sinf(t * 17.0f)) * t) * 0.14f) * env;
            break;
        }
        case 16: {
            env = (u > 0.85f) ? (1.0f - u) / 0.15f : (u < 0.08f ? u / 0.08f : 1.0f);
            v = sinf(6.2831853f * 4200.0f * t) * (0.55f + 0.45f * sinf(6.2831853f * 43.0f * t)) * 0.16f * env;
            break;
        }
        case 17: {
            env = expf(-t * 3.0f);
            lp += 0.04f * (noise() - lp);
            bp += 0.35f * (lp - bp);
            v = bp * 2.2f * env;
            break;
        }
        case 18: {
            lp += 0.4f * (noise() - lp);
            env = (u > 0.85f) ? (1.0f - u) / 0.15f : (u < 0.05f ? u / 0.05f : 1.0f);
            v = lp * 0.35f * env;
            break;
        }
        case 19: {
            float f = ((int)(t * 8.0f) % 2) ? 480.0f : 440.0f;
            env = (u > 0.9f) ? (1.0f - u) / 0.1f : 1.0f;
            v = sinf(6.2831853f * f * t) * 0.28f * env;
            break;
        }
        default: {
            env = expf(-t * 8.0f);
            v = sinf(6.2831853f * 760.0f * t) * 0.3f * env;
            break;
        }
        }
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        g_sfx_buf[i] = (short)(v * 30000.0f);
    }
}

#ifdef _WIN32
static bool open_sfx_dev() {
    if (g_sfx_dev) return true;
    WAVEFORMATEX wf;
    ZeroMemory(&wf, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 1;
    wf.nSamplesPerSec = 22050;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 2;
    wf.nAvgBytesPerSec = 22050 * 2;
    if (waveOutOpen(&g_sfx_dev, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { g_sfx_dev = 0; return false; }
    DWORD vol = (DWORD)((g_sfx_vol * 0xFFFF / 100) | ((g_sfx_vol * 0xFFFF / 100) << 16));
    waveOutSetVolume(g_sfx_dev, vol);
    return true;
}

void sfx(const std::string& name) {
    if (g_sfx_vol <= 0 || name.empty()) return;
    if (!open_sfx_dev()) return;
    SfxSpec sp = sfx_spec(name);
    synth_sfx(sp.kind, sp.ms);
    waveOutReset(g_sfx_dev);
    if (g_sfx_prepared) { waveOutUnprepareHeader(g_sfx_dev, &g_sfx_hdr, sizeof(g_sfx_hdr)); g_sfx_prepared = false; }
    ZeroMemory(&g_sfx_hdr, sizeof(g_sfx_hdr));
    g_sfx_hdr.lpData = (LPSTR)&g_sfx_buf[0];
    g_sfx_hdr.dwBufferLength = (DWORD)(g_sfx_buf.size() * sizeof(short));
    if (waveOutPrepareHeader(g_sfx_dev, &g_sfx_hdr, sizeof(g_sfx_hdr)) != MMSYSERR_NOERROR) return;
    g_sfx_prepared = true;
    waveOutWrite(g_sfx_dev, &g_sfx_hdr, sizeof(g_sfx_hdr));
}
#else
void sfx(const std::string& name) {
    if (g_sfx_vol <= 0 || name.empty() || g_paused) return;
    SfxSpec sp = sfx_spec(name);
    synth_sfx(sp.kind, sp.ms);
    on_android_sfx_play(&g_sfx_buf[0], (int)g_sfx_buf.size(), 22050, g_sfx_vol);
}
#endif

}  // namespace audio
