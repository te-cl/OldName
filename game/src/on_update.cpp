#include "vn.h"

#ifdef _WIN32

#include "on_update.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <shellapi.h>

#ifndef WINAPI
#define WINAPI __stdcall
#endif

namespace upd {

// ===================== WinINet 动态加载 =====================
// 不静态链接 wininet：没有 wininet.dll 的老系统上程序仍能启动，只是更新功能报错。
typedef void* HINET;
typedef HINET(WINAPI* PFN_InternetOpenA)(LPCSTR, DWORD, LPCSTR, LPCSTR, DWORD);
typedef HINET(WINAPI* PFN_InternetOpenUrlA)(HINET, LPCSTR, LPCSTR, DWORD, DWORD, DWORD_PTR);
typedef BOOL(WINAPI* PFN_InternetReadFile)(HINET, LPVOID, DWORD, LPDWORD);
typedef BOOL(WINAPI* PFN_InternetCloseHandle)(HINET);
typedef BOOL(WINAPI* PFN_InternetSetOptionA)(HINET, DWORD, LPVOID, DWORD);
typedef BOOL(WINAPI* PFN_HttpQueryInfoA)(HINET, DWORD, LPVOID, LPDWORD, LPDWORD);

struct WinInetApi {
    HMODULE mod;
    PFN_InternetOpenA open;
    PFN_InternetOpenUrlA open_url;
    PFN_InternetReadFile read_file;
    PFN_InternetCloseHandle close_handle;
    PFN_InternetSetOptionA set_option;
    PFN_HttpQueryInfoA query_info;
    bool tried;
    bool ok;
    WinInetApi() : mod(0), open(0), open_url(0), read_file(0), close_handle(0), set_option(0), query_info(0), tried(false), ok(false) {}
};

static WinInetApi g_inet;

static bool load_inet() {
    if (g_inet.tried) return g_inet.ok;
    g_inet.tried = true;
    HMODULE m = LoadLibraryA("wininet.dll");
    if (!m) return false;
    g_inet.open = (PFN_InternetOpenA)GetProcAddress(m, "InternetOpenA");
    g_inet.open_url = (PFN_InternetOpenUrlA)GetProcAddress(m, "InternetOpenUrlA");
    g_inet.read_file = (PFN_InternetReadFile)GetProcAddress(m, "InternetReadFile");
    g_inet.close_handle = (PFN_InternetCloseHandle)GetProcAddress(m, "InternetCloseHandle");
    g_inet.set_option = (PFN_InternetSetOptionA)GetProcAddress(m, "InternetSetOptionA");
    // 可选：用来读取 Content-Length 作为下载进度分母，老系统缺少该导出时退回不显示百分比。
    g_inet.query_info = (PFN_HttpQueryInfoA)GetProcAddress(m, "HttpQueryInfoA");
    g_inet.mod = m;
    g_inet.ok = g_inet.open && g_inet.open_url && g_inet.read_file && g_inet.close_handle && g_inet.set_option;
    return g_inet.ok;
}

// ===================== 线程同步与任务状态 =====================
static CRITICAL_SECTION g_cs;
static bool g_cs_ready = false;

struct CheckState {
    volatile LONG state;  // 0 空闲，1 进行中，2 成功，3 失败
    Result result;
    Result fallback;      // jsDelivr 兜底来源的结果（缓存可能滞后，只在三个实时来源都失败后采用）
    bool fallback_done;
    bool fallback_ok;
    unsigned generation;
};
static CheckState g_check = {0};
static std::string g_best_note;      // 全部来源都失败时展示其中一条原因
static volatile LONG g_attempts_left = 0;

struct DownState {
    volatile LONG state;  // 0 空闲，1 进行中，2 完成，3 失败
    long long got;
    long long total;
    std::string err;
    std::string expect_sha;  // 期望的 SHA256，空表示缺少校验值
    unsigned generation;
};
static DownState g_down = {0};
static volatile LONG g_down_cancel = 0;

static void lock() { if (g_cs_ready) EnterCriticalSection(&g_cs); }
static void unlock() { if (g_cs_ready) LeaveCriticalSection(&g_cs); }

void init() {
    if (!g_cs_ready) {
        InitializeCriticalSection(&g_cs);
        g_cs_ready = true;
    }
    g_inet.tried = false;
    g_inet.ok = false;
    g_inet.query_info = 0;
}

void shutdown() {
    // 任务线程随进程结束，由系统回收；这里只把状态复位，避免退出瞬间再启动新任务。
    g_down_cancel = 1;
    InterlockedExchange(&g_check.state, 0);
    InterlockedExchange(&g_down.state, 0);
}

// ===================== 版本号 =====================
static void ver_nums(const std::string& v, int out[4]) {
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

int compare_version(const std::string& a, const std::string& b) {
    int x[4], y[4];
    ver_nums(a, x);
    ver_nums(b, y);
    for (int i = 0; i < 4; ++i) {
        if (x[i] != y[i]) return x[i] > y[i] ? 1 : -1;
    }
    return 0;
}

// ===================== SHA-256 =====================
// 安装包下载完成后按 latest.json 里的校验值核对，避免镜像缓存旧包或传输损坏。
struct Sha256 {
    unsigned int s[8];
    unsigned long long len;
    unsigned char buf[64];
    size_t n;
    Sha256() {
        s[0] = 0x6a09e667u; s[1] = 0xbb67ae85u; s[2] = 0x3c6ef372u; s[3] = 0xa54ff53au;
        s[4] = 0x510e527fu; s[5] = 0x9b05688cu; s[6] = 0x1f83d9abu; s[7] = 0x5be0cd19u;
        len = 0; n = 0;
    }
    static unsigned int ror(unsigned int x, int k) { return (x >> k) | (x << (32 - k)); }
    void transform(const unsigned char* p) {
        static const unsigned int K[64] = {
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
        };
        unsigned int w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = ((unsigned int)p[i * 4] << 24) | ((unsigned int)p[i * 4 + 1] << 16) |
                   ((unsigned int)p[i * 4 + 2] << 8) | (unsigned int)p[i * 4 + 3];
        }
        for (int i = 16; i < 64; ++i) {
            unsigned int s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
            unsigned int s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        unsigned int a = s[0], b = s[1], c = s[2], d = s[3], e = s[4], f = s[5], g = s[6], h = s[7];
        for (int i = 0; i < 64; ++i) {
            unsigned int S1 = ror(e, 6) ^ ror(e, 11) ^ ror(e, 25);
            unsigned int ch = (e & f) ^ (~e & g);
            unsigned int t1 = h + S1 + ch + K[i] + w[i];
            unsigned int S0 = ror(a, 2) ^ ror(a, 13) ^ ror(a, 22);
            unsigned int maj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int t2 = S0 + maj;
            h = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        s[0] += a; s[1] += b; s[2] += c; s[3] += d; s[4] += e; s[5] += f; s[6] += g; s[7] += h;
    }
    void update(const unsigned char* p, size_t l) {
        len += (unsigned long long)l * 8;
        while (l > 0) {
            size_t take = 64 - n;
            if (take > l) take = l;
            memcpy(buf + n, p, take);
            n += take; p += take; l -= take;
            if (n == 64) { transform(buf); n = 0; }
        }
    }
    std::string hex() {
        unsigned long long bits = len;
        unsigned char pad = 0x80;
        update(&pad, 1);
        unsigned char zero = 0;
        while (n != 56) update(&zero, 1);
        unsigned char lb[8];
        for (int i = 0; i < 8; ++i) lb[i] = (unsigned char)((bits >> (56 - i * 8)) & 0xFF);
        len -= 64;  // 补位时追加的 0x80 与零字节不计入消息长度
        update(lb, 8);
        static const char* hx = "0123456789abcdef";
        std::string out;
        for (int i = 0; i < 8; ++i) {
            for (int k = 7; k >= 0; --k) out += hx[(s[i] >> (k * 4)) & 0xF];
        }
        return out;
    }
};

std::string file_sha256(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return std::string();
    Sha256 ctx;
    unsigned char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) ctx.update(buf, n);
    fclose(f);
    return ctx.hex();
}

// ===================== JSON 取值 =====================
static bool json_after(const std::string& body, size_t from, const char* key, size_t& pos, std::string& out) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = body.find(pat, from);
    if (p == std::string::npos) return false;
    p += pat.size();
    while (p < body.size() && (body[p] == ' ' || body[p] == '\t' || body[p] == '\r' || body[p] == '\n')) ++p;
    if (p >= body.size() || body[p] != '"') return false;
    ++p;
    std::string v;
    while (p < body.size()) {
        char c = body[p++];
        if (c == '\\' && p < body.size()) {
            char e = body[p++];
            if (e == 'n') v += '\n';
            else if (e == 't') v += '\t';
            else if (e == 'r') v += '\r';
            else if (e == 'u') {
                for (int k = 0; k < 4 && p < body.size(); ++k) ++p;
                v += '?';
            } else v += e;
        } else if (c == '"') {
            break;
        } else {
            v += c;
        }
    }
    pos = p;
    out = v;
    return true;
}

// 资产数组里每个对象先出现 name，再出现 browser_download_url；往前找最近的 name 即可配对。
static bool json_asset_before(const std::string& body, size_t url_pos, std::string& name) {
    size_t np = body.rfind("\"name\":\"", url_pos);
    if (np == std::string::npos) return false;
    if (url_pos - np > 1400) return false;
    size_t p = np + 8;
    std::string v;
    while (p < body.size() && body[p] != '"') {
        if (body[p] == '\\' && p + 1 < body.size()) ++p;
        v += body[p++];
    }
    name = v;
    return true;
}

bool parse_latest_release(const std::string& body, Result& out) {
    out = Result();
    // 接口返回的是 releases 数组，按发布时间倒序。取第一个非草稿版本；
    // 注意预发布版本不会出现在 /releases/latest 里，所以这里用列表接口。
    size_t t = 0;
    while (true) {
        size_t p = body.find("\"tag_name\":", t);
        if (p == std::string::npos) { out.note = "未找到版本号"; return false; }
        size_t next = body.find("\"tag_name\":", p + 11);
        size_t wend = next == std::string::npos ? body.size() : next;
        std::string win = body.substr(p, wend - p);
        if (win.find("\"draft\":true") != std::string::npos) {
            if (next == std::string::npos) { out.note = "未找到可用的发布版本"; return false; }
            t = next;
            continue;
        }
        size_t pos = 0;
        if (!json_after(win, 0, "tag_name", pos, out.tag) || out.tag.empty()) {
            out.note = "未找到版本号";
            return false;
        }
        // 发布页地址直接按标签拼出来，避免解析到相邻发布对象的字段。
        out.html_url = std::string("https://github.com/te-cl/OldName/releases/tag/") + out.tag;
        // 资产：优先 OldName-<版本>-setup.exe，排除无配乐包；其次任意 exe。
        const char* key = "\"browser_download_url\":\"";
        size_t ap = 0;
        std::string fallback_name, fallback_url;
        while ((ap = win.find(key, ap)) != std::string::npos) {
            size_t v = ap + strlen(key);
            std::string url;
            while (v < win.size() && win[v] != '"') {
                if (win[v] == '\\' && v + 1 < win.size()) ++v;
                url += win[v++];
            }
            ap = v + 1;
            std::string name;
            if (!json_asset_before(win, v, name)) continue;
            bool is_exe = name.size() > 4 && name.compare(name.size() - 4, 4, ".exe") == 0;
            if (!is_exe) continue;
            bool nomusic = name.find("nomusic") != std::string::npos;
            bool setup = name.find("setup") != std::string::npos;
            if (setup && !nomusic) {
                out.asset_name = name;
                out.asset_url = url;
                return true;
            }
            if (fallback_url.empty()) {
                fallback_name = name;
                fallback_url = url;
            }
        }
        if (!fallback_url.empty()) {
            out.asset_name = fallback_name;
            out.asset_url = fallback_url;
        }
        return true;
    }
}

// 解析 releases.atom。GitHub 的 REST 接口对未登录请求按 IP 限流（每小时 60 次），
// 限流时返回 403 与说明文本，前端只会看到“未找到版本号”。atom 订阅不受限流影响，
// 每条 entry 的正文里带资产链接，优先用它，REST 仅作兜底。
bool parse_release_atom(const std::string& xml, Result& out) {
    out = Result();
    size_t e0 = xml.find("<entry>");
    if (e0 == std::string::npos) { out.note = "发布页没有可用的版本记录"; return false; }
    size_t e1 = xml.find("</entry>", e0);
    std::string ent = xml.substr(e0, e1 == std::string::npos ? std::string::npos : e1 - e0);

    // 标签取自 <id>tag:github.com,2008:Repository/<id>/<tag></id> 的末段。
    size_t id0 = ent.find("<id>");
    size_t id1 = id0 == std::string::npos ? std::string::npos : ent.find("</id>", id0);
    if (id1 == std::string::npos) { out.note = "未找到版本号"; return false; }
    std::string id = ent.substr(id0 + 4, id1 - id0 - 4);
    size_t sl = id.rfind('/');
    std::string tag = sl == std::string::npos ? std::string() : id.substr(sl + 1);
    while (!tag.empty() && (tag[tag.size() - 1] == ' ' || tag[tag.size() - 1] == '\r' || tag[tag.size() - 1] == '\n')) tag.erase(tag.size() - 1);
    if (tag.empty()) { out.note = "未找到版本号"; return false; }
    out.tag = tag;
    out.html_url = "https://github.com/te-cl/OldName/releases/tag/" + tag;

    // 资产链接在正文 HTML 里（属性被转义成 &quot;），URL 遇到引号、& 或标签就结束。
    const std::string key = "https://github.com/te-cl/OldName/releases/download/";
    size_t p = 0;
    std::string fb_name, fb_url;
    while ((p = ent.find(key, p)) != std::string::npos) {
        size_t v = p;
        while (v < ent.size()) {
            char c = ent[v];
            if (c == '"' || c == '&' || c == '<' || c == ' ' || c == '\r' || c == '\n') break;
            ++v;
        }
        std::string url = ent.substr(p, v - p);
        p = v;
        size_t sl2 = url.rfind('/');
        if (sl2 == std::string::npos) continue;
        std::string name = url.substr(sl2 + 1);
        if (name.size() < 5 || name.compare(name.size() - 4, 4, ".exe") != 0) continue;
        bool nomusic = name.find("nomusic") != std::string::npos;
        bool setup = name.find("setup") != std::string::npos;
        if (setup && !nomusic) { out.asset_name = name; out.asset_url = url; return true; }
        if (fb_url.empty()) { fb_name = name; fb_url = url; }
    }
    // 正文里没有安装包链接时（例如发布说明未列出下载表），按资产命名规则拼出地址。
    std::string ver = tag;
    if (!ver.empty() && (ver[0] == 'v' || ver[0] == 'V')) ver = ver.substr(1);
    if (!ver.empty()) {
        out.asset_name = "OldName-" + ver + "-setup.exe";
        out.asset_url = key + tag + "/" + out.asset_name;
        return true;
    }
    out.note = "未找到安装包";
    return false;
}

// 解析仓库根目录随版本更新的 latest.json。CDN 镜像（raw / jsDelivr）都读这个文件，
// 字段少、解析简单，也不受 GitHub REST 接口每小时 60 次的限流影响。
bool parse_latest_json(const std::string& json, Result& out) {
    out = Result();
    size_t pos = 0;
    if (!json_after(json, 0, "tag", pos, out.tag) || out.tag.empty()) { out.note = "更新信息缺少版本号"; return false; }
    std::string hu;
    if (json_after(json, 0, "html_url", pos, hu) && !hu.empty()) out.html_url = hu;
    else out.html_url = "https://github.com/te-cl/OldName/releases/tag/" + out.tag;
    std::string url;
    if (json_after(json, 0, "windows_setup", pos, url) && !url.empty()) {
        out.asset_url = url;
        size_t sl = url.rfind('/');
        out.asset_name = (sl == std::string::npos) ? url : url.substr(sl + 1);
        std::string sha;
        if (json_after(json, 0, "windows_setup_sha256", pos, sha)) out.asset_sha256 = sha;
    }
    // 差量更新包（Windows 优先使用；缺失时退回完整安装包）
    std::string durl, dsha;
    if (json_after(json, 0, "windows_delta", pos, durl) && !durl.empty() &&
        json_after(json, 0, "windows_delta_sha256", pos, dsha) && !dsha.empty()) {
        out.delta_url = durl;
        out.delta_sha256 = dsha;
        size_t dp = json.find("\"windows_delta_size\"");
        if (dp != std::string::npos) {
            size_t c = json.find(':', dp);
            if (c != std::string::npos) {
                long long v = 0;
                bool any = false;
                for (size_t k = c + 1; k < json.size() && json[k] >= '0' && json[k] <= '9'; ++k) {
                    v = v * 10 + (json[k] - '0');
                    any = true;
                }
                if (any) out.delta_size = v;
            }
        }
    }
    if (!out.asset_url.empty()) return true;
    std::string ver = out.tag;
    if (!ver.empty() && (ver[0] == 'v' || ver[0] == 'V')) ver = ver.substr(1);
    if (ver.empty()) { out.note = "更新信息缺少安装包地址"; return false; }
    out.asset_name = "OldName-" + ver + "-setup.exe";
    out.asset_url = "https://github.com/te-cl/OldName/releases/download/" + out.tag + "/" + out.asset_name;
    return true;
}

// ===================== HTTP 读取 =====================
static std::string temp_dir() {
    char buf[MAX_PATH + 4];
    DWORD n = GetTempPathA(MAX_PATH, buf);
    if (n == 0 || n > MAX_PATH) return ".";
    std::string s(buf, n);
    while (s.size() > 1 && (s[s.size() - 1] == '\\' || s[s.size() - 1] == '/')) s.erase(s.size() - 1);
    return s;
}

static bool read_whole_file(const std::string& path, std::string& out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    out.clear();
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    fclose(f);
    return true;
}

// curl.exe 兜底：Win7 的 WinINet 默认不启用 TLS 1.2，Win10 1803 起自带 curl，用它抢救一手。
// 下载进度回报：curl 子进程写文件期间按输出文件大小更新已下载字节数。
static void down_progress_cb(void* ctx, long long got) {
    (void)ctx;
    lock();
    if (got > g_down.got) g_down.got = got;
    unlock();
}

static bool curl_get(const std::string& url, const std::string& out_file, std::string& err,
                     int connect_timeout = 10, int max_time = 25,
                     void (*on_progress)(void*, long long) = 0, void* prog_ctx = 0) {
    char opt[80];
    sprintf(opt, "--connect-timeout %d --max-time %d", connect_timeout, max_time);
    std::string cmdline = std::string("curl.exe -L -s -S ") + opt + " -A \"OldName-Updater\" -o \"" + out_file + "\" \"" + url + "\"";
    std::string mutable_cmd(cmdline);
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, &mutable_cmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        err = "curl 不可用";
        return false;
    }
    const DWORD deadline = (DWORD)(max_time + 3) * 1000;
    bool finished = false;
    for (DWORD waited = 0; waited <= deadline; waited += 200) {
        DWORD wr = WaitForSingleObject(pi.hProcess, 200);
        if (wr == WAIT_OBJECT_0) { finished = true; break; }
        if (on_progress) {
            WIN32_FILE_ATTRIBUTE_DATA fa;
            if (GetFileAttributesExA(out_file.c_str(), GetFileExInfoStandard, &fa)) {
                long long sz = ((long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
                on_progress(prog_ctx, sz);
            }
        }
    }
    if (!finished) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        err = "curl 超时";
        return false;
    }
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (code != 0) {
        err = "curl 退出码 " + std::to_string((int)code);
        return false;
    }
    return true;
}

static bool http_get_small(const std::string& url, std::string& body, std::string& err, DWORD timeout_ms = 5000) {
    body.clear();
    if (load_inet()) {
        HINET h = g_inet.open("OldName-Updater", 0, NULL, NULL, 0);
        if (h) {
            DWORD to = timeout_ms;
            g_inet.set_option(h, 2, &to, sizeof(to));  // INTERNET_OPTION_CONNECT_TIMEOUT
            g_inet.set_option(h, 5, &to, sizeof(to));  // INTERNET_OPTION_SEND_TIMEOUT
            g_inet.set_option(h, 6, &to, sizeof(to));  // INTERNET_OPTION_RECEIVE_TIMEOUT
            HINET hu = g_inet.open_url(h, url.c_str(), NULL, 0, 0x80000000u | 0x04000000u, 0);
            if (hu) {
                char buf[4096];
                DWORD n = 0;
                bool ok = true;
                for (;;) {
                    if (!g_inet.read_file(hu, buf, sizeof(buf), &n)) { ok = false; break; }
                    if (n == 0) break;
                    body.append(buf, n);
                    if (body.size() > 4u * 1024u * 1024u) { ok = false; break; }
                }
                g_inet.close_handle(hu);
                g_inet.close_handle(h);
                if (ok && !body.empty()) return true;
                err = "读取中断";
            } else {
                DWORD e = GetLastError();
                g_inet.close_handle(h);
                err = "连接失败（" + std::to_string((int)e) + "）";
            }
        } else {
            err = "无法初始化网络";
        }
    } else {
        err = "缺少 wininet.dll";
    }
    // 兜底走 curl.exe
    std::string tmp = temp_dir() + "\\oldname_update_get.tmp";
    DeleteFileA(tmp.c_str());
    std::string cerr;
    if (curl_get(url, tmp, cerr)) {
        std::string b;
        if (read_whole_file(tmp, b) && !b.empty()) {
            DeleteFileA(tmp.c_str());
            body = b;
            return true;
        }
    }
    DeleteFileA(tmp.c_str());
    return false;
}

// 单个来源：先试系统自带的 curl.exe（超时短、TLS 新、走系统代理），
// 没有 curl 的老系统再用 WinINet；失败快速返回，不阻塞其余来源。
static bool fetch_quick(const std::string& url, std::string& body, std::string& err) {
    body.clear();
    std::string tmp = temp_dir() + "\\oldname_upd_" + std::to_string((int)GetCurrentThreadId()) + ".tmp";
    DeleteFileA(tmp.c_str());
    std::string cerr;
    bool curl_ran = curl_get(url, tmp, cerr, 4, 8);
    if (curl_ran) {
        std::string b;
        bool ok = read_whole_file(tmp, b) && !b.empty();
        DeleteFileA(tmp.c_str());
        if (ok) { body = b; return true; }
        err = "返回内容为空";
        return false;
    }
    DeleteFileA(tmp.c_str());
    if (cerr != "curl 不可用") { err = cerr; return false; }
    return http_get_small(url, body, err, 4000);
}

struct CheckJob { std::string url; int kind; std::string current; bool fallback; };  // kind 0 latest.json 1 REST 2 atom

static DWORD WINAPI check_attempt(LPVOID param) {
    CheckJob* job = (CheckJob*)param;
    Result r;
    std::string body, err;
    bool ok = fetch_quick(job->url, body, err);
    if (ok) {
        if (job->kind == 0) ok = parse_latest_json(body, r);
        else if (job->kind == 1) ok = parse_latest_release(body, r);
        else ok = parse_release_atom(body, r);
    }
    // CDN 可能缓存旧版本文件：比当前版本还旧的应答丢弃，等其它来源
    if (ok && !job->current.empty() && compare_version(r.tag, job->current) < 0) {
        ok = false;
        r = Result();
        r.note = "镜像返回的是旧版本";
    }
    // REST 与 atom 不带差量包/校验值，补拉一次 latest.json 取同一版本的附加字段；拿不到就不允许下载。
    if (ok && r.asset_sha256.empty() && job->kind != 0) {
        std::string jb, je;
        if (fetch_quick("https://raw.githubusercontent.com/te-cl/OldName/main/latest.json", jb, je)) {
            Result lj;
            if (parse_latest_json(jb, lj) && lj.tag == r.tag) {
                r.asset_sha256 = lj.asset_sha256;
                if (r.asset_url.empty()) { r.asset_url = lj.asset_url; r.asset_name = lj.asset_name; }
                if (r.delta_url.empty()) { r.delta_url = lj.delta_url; r.delta_sha256 = lj.delta_sha256; r.delta_size = lj.delta_size; }
            }
        }
    }
    if (!ok && r.note.empty()) r.note = err.empty() ? "网络不可用" : err;

    lock();
    if (job->fallback) {
        // jsDelivr 兜底线程：只记录结果；三个实时来源都失败后才由这里或最后一个实时来源收尾。
        if (ok) g_check.fallback = r;
        g_check.fallback_ok = ok;
        g_check.fallback_done = true;
        if (g_check.state == 1 && g_attempts_left == 0) {
            g_check.result = ok ? r : Result();
            if (!ok) g_check.result.note = g_best_note.empty() ? (r.note.empty() ? "网络不可用" : r.note) : g_best_note;
            InterlockedExchange(&g_check.state, ok ? 2 : 3);
        }
        unlock();
        delete job;
        return 0;
    }
    if (ok) {
        if (g_check.state == 1) {
            g_check.result = r;
            InterlockedExchange(&g_check.state, 2);
        }
    } else if (g_best_note.empty()) {
        g_best_note = r.note;
    }
    LONG left = InterlockedDecrement(&g_attempts_left);
    if (left == 0 && g_check.state == 1 && g_check.fallback_done) {
        if (g_check.fallback_ok) {
            g_check.result = g_check.fallback;
            InterlockedExchange(&g_check.state, 2);
        } else {
            g_check.result = Result();
            g_check.result.note = g_best_note.empty() ? "网络不可用" : g_best_note;
            InterlockedExchange(&g_check.state, 3);
        }
    }
    unlock();
    delete job;
    return 0;
}

bool check_async(const std::string& current_version) {
    if (!g_cs_ready) init();
    // 正在检查时直接复用；上一轮已结束时重新发起
    LONG prev = InterlockedCompareExchange(&g_check.state, 1, 0);
    if (prev == 1) return false;
    if (prev != 0) InterlockedExchange(&g_check.state, 1);
    lock();
    g_check.result = Result();
    g_check.fallback = Result();
    g_check.fallback_done = false;
    g_check.fallback_ok = false;
    g_best_note.clear();
    g_attempts_left = 3;
    unlock();

    // 三个实时来源竞速：raw 上的 latest.json、REST 列表接口、releases.atom，谁先给出有效结果用谁。
    // jsDelivr 的 @main 分支缓存可能滞后很久（实测曾返回数个版本之前的 latest.json，
    // 让已检查出“已是最新”而主菜单不提示新版本），所以只作兜底，不参与竞速。
    struct Src { const char* url; int kind; bool fallback; };
    static const Src kSrc[4] = {
        { "https://raw.githubusercontent.com/te-cl/OldName/main/latest.json", 0, false },
        { "https://api.github.com/repos/te-cl/OldName/releases?per_page=5", 1, false },
        { "https://github.com/te-cl/OldName/releases.atom", 2, false },
        { "https://cdn.jsdelivr.net/gh/te-cl/OldName@main/latest.json", 0, true }
    };
    for (int i = 0; i < 4; ++i) {
        CheckJob* job = new CheckJob();
        job->url = kSrc[i].url;
        job->kind = kSrc[i].kind;
        job->fallback = kSrc[i].fallback;
        job->current = current_version;
        HANDLE th = CreateThread(NULL, 0, check_attempt, job, 0, NULL);
        if (th) { CloseHandle(th); continue; }
        bool fb = job->fallback;
        delete job;
        if (fb) {
            lock();
            g_check.fallback_done = true;
            g_check.fallback_ok = false;
            unlock();
        } else if (InterlockedDecrement(&g_attempts_left) == 0) {
            lock();
            if (g_check.state == 1) {
                if (g_check.fallback_done && g_check.fallback_ok) {
                    g_check.result = g_check.fallback;
                    InterlockedExchange(&g_check.state, 2);
                } else {
                    g_check.result = Result();
                    g_check.result.note = "无法创建网络线程";
                    InterlockedExchange(&g_check.state, 3);
                }
            }
            unlock();
        }
    }
    return true;
}

int check_poll(Result& out) {
    int s = (int)g_check.state;
    if (s == 2 || s == 3) {
        lock();
        out = g_check.result;
        unlock();
        return s;
    }
    if (s == 1) return 1;
    return 0;
}

// 下载到文件，边下边把进度写进 g_down.got。
static DWORD WINAPI download_thread(LPVOID param) {
    std::string url = *(std::string*)param;
    delete (std::string*)param;
    std::string err;
    long long total = 0;
    bool ok = false;
    if (load_inet()) {
        HINET h = g_inet.open("OldName-Updater", 0, NULL, NULL, 0);
        if (h) {
            DWORD to = 8000;
            g_inet.set_option(h, 2, &to, sizeof(to));
            g_inet.set_option(h, 5, &to, sizeof(to));
            g_inet.set_option(h, 6, &to, sizeof(to));
            HINET hu = g_inet.open_url(h, url.c_str(), NULL, 0, 0x80000000u | 0x04000000u, 0);
            if (hu) {
                // 进度条的分母来自响应头 Content-Length；拿不到就保持 0，由界面显示不确定进度。
                if (g_inet.query_info) {
                    char cl[48];
                    DWORD cblen = sizeof(cl), cidx = 0;
                    if (g_inet.query_info(hu, 5 /*HTTP_QUERY_CONTENT_LENGTH*/, cl, &cblen, &cidx)) {
                        long long sz = 0;
                        bool any = false;
                        for (DWORD i = 0; i < cblen && cl[i] >= '0' && cl[i] <= '9'; ++i) {
                            sz = sz * 10 + (cl[i] - '0');
                            any = true;
                        }
                        if (any && sz > 0) {
                            lock();
                            g_down.total = sz;
                            unlock();
                        }
                    }
                }
                lock();
                std::string path = g_down.err;  // 下载前把目标路径暂存在 err 字段里传递
                unlock();
                FILE* f = fopen(path.c_str(), "wb");
                if (!f) {
                    err = "无法写入临时文件";
                } else {
                    char buf[16384];
                    DWORD n = 0;
                    ok = true;
                    for (;;) {
                        if (!g_inet.read_file(hu, buf, sizeof(buf), &n)) { ok = false; err = "下载中断"; break; }
                        if (n == 0) break;
                        if (fwrite(buf, 1, n, f) != n) { ok = false; err = "写入失败"; break; }
                        total += (long long)n;
                        lock();
                        g_down.got = total;
                        unlock();
                        if (g_down_cancel) { ok = false; err = "已取消"; break; }
                    }
                    fclose(f);
                }
                g_inet.close_handle(hu);
            } else {
                DWORD e = GetLastError();
                err = "连接失败（" + std::to_string((int)e) + "）";
            }
            g_inet.close_handle(h);
        } else {
            err = "无法初始化网络";
        }
    } else {
        err = "缺少 wininet.dll";
    }
    if (!ok) {
        // curl 兜底：直接下到目标文件，完成后按文件大小回填进度
        lock();
        std::string path = g_down.err;
        unlock();
        std::string cerr;
        DeleteFileA(path.c_str());
        if (curl_get(url, path, cerr, 10, 900, down_progress_cb, 0)) {
            WIN32_FILE_ATTRIBUTE_DATA fa;
            long long sz = 0;
            if (GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &fa)) {
                sz = ((long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
            }
            if (sz > 0) {
                ok = true;
                err.clear();
                total = sz;
                lock();
                g_down.got = sz;
                unlock();
            }
        } else if (err.empty()) {
            err = cerr;
        }
    }
    if (ok) {
        lock();
        std::string path = g_down.err;  // 仍暂存着目标路径
        std::string want = g_down.expect_sha;
        unlock();
        if (want.empty()) {
            ok = false;
            err = "缺少校验值，无法校验安装包";
        } else {
            std::string got = file_sha256(path);
            bool same = got.size() == want.size();
            for (size_t i = 0; same && i < got.size(); ++i) {
                char a = got[i], b = want[i];
                if (a >= 'A' && a <= 'F') a = (char)(a - 'A' + 'a');
                if (b >= 'A' && b <= 'F') b = (char)(b - 'A' + 'a');
                if (a != b) same = false;
            }
            if (!same) {
                ok = false;
                DeleteFileA(path.c_str());
                err = "SHA256 校验失败，安装包可能不完整";
            }
        }
    }
    lock();
    g_down.total = total;
    g_down.got = total;
    g_down.err = ok ? "" : (err.empty() ? "下载失败" : err);
    unlock();
    InterlockedExchange(&g_down.state, ok ? 2 : 3);
    return 0;
}

bool download_async(const std::string& url, const std::string& save_path, long long expect_size,
                    const std::string& expected_sha256) {
    if (!g_cs_ready) init();
    if (InterlockedExchange(&g_down.state, 1) == 1) return false;  // 已有任务在跑
    g_down_cancel = 0;
    lock();
    g_down.got = 0;
    g_down.total = expect_size;
    g_down.err = save_path;  // 临时借用 err 字段存目标路径
    g_down.expect_sha = expected_sha256;
    unlock();
    std::string* purl = new std::string(url);
    HANDLE th = CreateThread(NULL, 0, download_thread, purl, 0, NULL);
    if (th) {
        CloseHandle(th);
        return true;
    }
    delete purl;
    lock();
    g_down.err = "无法创建下载线程";
    unlock();
    InterlockedExchange(&g_down.state, 3);
    return false;
}

int download_poll(long long& got, long long& total, std::string& err) {
    int s = (int)g_down.state;
    lock();
    got = g_down.got;
    total = g_down.total;
    if (s == 3) err = g_down.err;
    unlock();
    return s;
}

void download_cancel() { g_down_cancel = 1; }

std::string download_dir() { return temp_dir(); }

// ===================== 差量更新包 =====================
// 差量包是不压缩的 zip（stored）：target.txt（目标版本）、manifest.txt（新版本全部运行文件
// 的 SHA256 清单）、files/<相对路径>（自上一版本起有变化的文件）。只替换与本机哈希不一致
// 的文件，不运行安装程序；正在使用的 OldName.exe 由退出后运行的批处理替换并重启。
static unsigned zip_u16(const std::string& b, size_t p) {
    return (unsigned)(unsigned char)b[p] | ((unsigned)(unsigned char)b[p + 1] << 8);
}
static unsigned long long zip_u32(const std::string& b, size_t p) {
    return (unsigned long long)(unsigned char)b[p] | ((unsigned long long)(unsigned char)b[p + 1] << 8) |
           ((unsigned long long)(unsigned char)b[p + 2] << 16) | ((unsigned long long)(unsigned char)b[p + 3] << 24);
}
static bool zip_read_stored(const std::string& zip, std::map<std::string, std::string>& out) {
    out.clear();
    if (zip.size() < 22) return false;
    size_t eocd = std::string::npos;
    size_t low = zip.size() > 65557 ? zip.size() - 65557 : 0;
    for (size_t p = zip.size() - 22; ; --p) {
        if (zip_u32(zip, p) == 0x06054b50ull) { eocd = p; break; }
        if (p == low) break;
    }
    if (eocd == std::string::npos) return false;
    unsigned count = zip_u16(zip, eocd + 10);
    unsigned long long off = zip_u32(zip, eocd + 16);
    if (off >= zip.size()) return false;
    size_t p = (size_t)off;
    for (unsigned i = 0; i < count; ++i) {
        if (p + 46 > zip.size() || zip_u32(zip, p) != 0x02014b50ull) return false;
        unsigned method = zip_u16(zip, p + 10);
        unsigned long long csize = zip_u32(zip, p + 20);
        unsigned long long usize = zip_u32(zip, p + 24);
        size_t nlen = zip_u16(zip, p + 28), elen = zip_u16(zip, p + 30), clen = zip_u16(zip, p + 32);
        unsigned long long lho = zip_u32(zip, p + 42);
        if (p + 46 + nlen > zip.size()) return false;
        std::string name = zip.substr(p + 46, nlen);
        p += 46 + nlen + elen + clen;
        if (method != 0 || csize != usize) return false;  // 只接受 stored 条目
        if (lho + 30 > zip.size() || zip_u32(zip, (size_t)lho) != 0x04034b50ull) return false;
        size_t ln = zip_u16(zip, (size_t)lho + 26), le = zip_u16(zip, (size_t)lho + 28);
        size_t data = (size_t)lho + 30 + ln + le;
        if (data + csize > zip.size()) return false;
        out[name] = zip.substr(data, (size_t)csize);
    }
    return true;
}
static std::string bytes_sha256(const std::string& b) {
    Sha256 c;
    if (!b.empty()) c.update((const unsigned char*)b.data(), b.size());
    return c.hex();
}
static bool same_hex_ci(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'F') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'F') y = (char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}
// 清单与 zip 内的路径是 UTF-8；Windows 的 ANSI 文件接口按系统代码页解释，中文文件名要先转码。
static std::string utf8_to_ansi(const std::string& s) {
    if (s.empty()) return s;
    int wn = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    if (wn <= 0) return s;
    std::wstring w((size_t)wn, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], wn);
    int an = WideCharToMultiByte(CP_ACP, 0, w.c_str(), wn, NULL, 0, NULL, NULL);
    if (an <= 0) return s;
    std::string a((size_t)an, '\0');
    WideCharToMultiByte(CP_ACP, 0, w.c_str(), wn, &a[0], an, NULL, NULL);
    return a;
}
static void ensure_parent_dirs(const std::string& path) {
    for (size_t i = 1; i < path.size(); ++i) {
        if (path[i] == '\\' || path[i] == '/') {
            std::string d = path.substr(0, i);
            if (!d.empty()) CreateDirectoryA(d.c_str(), NULL);
        }
    }
}
static bool write_file_bytes(const std::string& path, const std::string& data) {
    ensure_parent_dirs(path);
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = data.empty() || fwrite(data.data(), 1, data.size(), f) == data.size();
    if (fclose(f) != 0) ok = false;
    return ok;
}
static std::string path_dir(const std::string& path) {
    size_t p = path.find_last_of("\\/");
    return p == std::string::npos ? std::string(".") : path.substr(0, p);
}
static std::string path_leaf(const std::string& path) {
    size_t p = path.find_last_of("\\/");
    return p == std::string::npos ? path : path.substr(p + 1);
}

int delta_apply(const std::string& zip_path, const std::string& dest_dir, const std::string& expect_version,
                std::string& err) {
    err.clear();
    std::string zip;
    if (!read_whole_file(zip_path, zip)) { err = "无法读取更新包"; return -1; }
    std::map<std::string, std::string> ent;
    if (!zip_read_stored(zip, ent)) { err = "更新包格式错误"; return -1; }
    std::map<std::string, std::string>::const_iterator itT = ent.find("target.txt");
    if (itT == ent.end()) { err = "更新包缺少版本信息"; return -1; }
    std::string target = itT->second;
    while (!target.empty() && (target[target.size() - 1] == '\r' || target[target.size() - 1] == '\n' ||
                               target[target.size() - 1] == ' ')) target.erase(target.size() - 1);
    if (!expect_version.empty() && target != expect_version) { err = "更新包与发布版本不一致"; return -1; }
    std::map<std::string, std::string>::const_iterator itM = ent.find("manifest.txt");
    if (itM == ent.end()) { err = "更新包缺少文件清单"; return -1; }
    std::string dir = dest_dir;
    while (dir.size() > 1 && (dir[dir.size() - 1] == '\\' || dir[dir.size() - 1] == '/')) dir.erase(dir.size() - 1);
    // 逐项比对本机文件：已一致跳过；不一致且差量包里有新文件才替换；两者都不是说明版本太旧。
    std::vector<std::pair<std::string, std::string> > need;  // 相对路径, 新哈希
    const std::string& man = itM->second;
    size_t pos = 0;
    while (pos < man.size()) {
        size_t eol = man.find('\n', pos);
        std::string line = man.substr(pos, eol == std::string::npos ? std::string::npos : eol - pos);
        pos = eol == std::string::npos ? man.size() : eol + 1;
        while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == ' ')) line.erase(line.size() - 1);
        if (line.size() < 67) continue;
        std::string sha = line.substr(0, 64);
        std::string rel = line.substr(66);  // 哈希后跟两个空格
        if (rel.empty()) continue;
        std::string dest = dir + "/" + utf8_to_ansi(rel);
        if (same_hex_ci(file_sha256(dest), sha)) continue;
        std::map<std::string, std::string>::const_iterator f = ent.find("files/" + rel);
        if (f == ent.end()) {
            err = "本机版本过旧，差量包不适用";
            return -2;
        }
        if (!same_hex_ci(bytes_sha256(f->second), sha)) { err = "更新包内容校验失败"; return -1; }
        need.push_back(std::make_pair(rel, sha));
    }
    // 先写新内容到 *.new，全部成功后再改名覆盖，减少中途失败留下的半套文件。
    bool exe_staged = false;
    std::string exe_name;
    for (size_t i = 0; i < need.size(); ++i) {
        const std::string& rel = need[i].first;
        std::map<std::string, std::string>::const_iterator f = ent.find("files/" + rel);
        std::string leaf = path_leaf(rel);
        std::string dest = dir + "/" + utf8_to_ansi(rel);
        if (leaf == "OldName.exe") {
            // 正在运行的 exe 不能直接覆盖，先写成 .new，由退出后的批处理替换。
            exe_staged = true;
            exe_name = dir + "\\" + leaf;
            DeleteFileA((exe_name + ".new").c_str());
            if (!write_file_bytes(exe_name + ".new", f->second)) { err = "写入失败：" + rel; return -1; }
            continue;
        }
        std::string tmp = dest + ".new";
        DeleteFileA(tmp.c_str());
        if (!write_file_bytes(tmp, f->second)) { err = "写入失败：" + rel; return -1; }
        if (!MoveFileExA(tmp.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            err = "替换失败：" + rel;
            return -1;
        }
    }
    // 结束后由批处理替换正在运行的 exe（若已暂存）并重新启动游戏。
    std::string script = temp_dir() + "\\oldname_apply_update.cmd";
    std::string exe_path = exe_staged ? exe_name : (dir + "\\OldName.exe");
    std::string exe_new = exe_path + ".new";
    std::string bat;
    bat += "@echo off\r\n";
    bat += "for /l %%i in (1,1,240) do (\r\n";
    bat += "  if exist \"" + exe_new + "\" move /y \"" + exe_new + "\" \"" + exe_path + "\" >nul 2>nul\r\n";
    bat += "  if not exist \"" + exe_new + "\" goto run\r\n";
    bat += "  ping -n 2 127.0.0.1 >nul\r\n";
    bat += ")\r\n";
    bat += "exit /b\r\n";
    bat += ":run\r\n";
    bat += "ping -n 2 127.0.0.1 >nul\r\n";
    bat += "start \"\" \"" + exe_path + "\"\r\n";
    bat += "del \"%~f0\" >nul 2>nul\r\n";
    if (!write_file_bytes(script, bat)) { err = "无法写入重启脚本"; return -1; }
    std::string cmd = "cmd.exe /c \"" + script + "\"";
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    if (!CreateProcessA(NULL, &cmd[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        err = "无法启动重启脚本";
        return -1;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}

int run_installer(const std::string& path) {
    HINSTANCE r = ShellExecuteA(NULL, "open", path.c_str(), NULL, NULL, SW_SHOWNORMAL);
    return ((INT_PTR)r > 32) ? 0 : -1;
}

bool open_url(const std::string& url) {
    HINSTANCE r = ShellExecuteA(NULL, "open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
    return (INT_PTR)r > 32;
}

void reveal_file(const std::string& path) {
    std::string arg = "/select,\"" + path + "\"";
    ShellExecuteA(NULL, "open", "explorer.exe", arg.c_str(), NULL, SW_SHOWNORMAL);
}

}  // namespace upd

#endif  // _WIN32
