#include "vn.h"

#ifdef _WIN32

#include "on_update.h"
#include <cstdio>
#include <cstring>
#include <string>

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

struct WinInetApi {
    HMODULE mod;
    PFN_InternetOpenA open;
    PFN_InternetOpenUrlA open_url;
    PFN_InternetReadFile read_file;
    PFN_InternetCloseHandle close_handle;
    PFN_InternetSetOptionA set_option;
    bool tried;
    bool ok;
    WinInetApi() : mod(0), open(0), open_url(0), read_file(0), close_handle(0), set_option(0), tried(false), ok(false) {}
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
    unsigned generation;
};
static CheckState g_check = {0};

struct DownState {
    volatile LONG state;  // 0 空闲，1 进行中，2 完成，3 失败
    long long got;
    long long total;
    std::string err;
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
static bool curl_get(const std::string& url, const std::string& out_file, std::string& err) {
    std::string cmdline = "curl.exe -L -s -S --max-time 25 -A \"OldName-Updater\" -o \"" + out_file + "\" \"" + url + "\"";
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
    DWORD wr = WaitForSingleObject(pi.hProcess, 30000);
    if (wr != WAIT_OBJECT_0) {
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

static bool http_get_small(const std::string& url, std::string& body, std::string& err) {
    body.clear();
    if (load_inet()) {
        HINET h = g_inet.open("OldName-Updater", 0, NULL, NULL, 0);
        if (h) {
            DWORD to = 5000;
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

static DWORD WINAPI check_thread(LPVOID) {
    Result r;
    std::string body, err;
    bool ok = false;
    if (http_get_small("https://github.com/te-cl/OldName/releases.atom", body, err)) {
        ok = parse_release_atom(body, r);
    }
    if (!ok) {
        // 兜底走 REST 接口；限流时 403 正文里有 rate limit 字样，指明原因而不是报“未找到版本号”。
        Result r2;
        std::string body2, err2;
        bool ok2 = false;
        if (http_get_small("https://api.github.com/repos/te-cl/OldName/releases?per_page=5", body2, err2)) {
            if (body2.find("rate limit") != std::string::npos) {
                r2.note = "GitHub 接口限流，请稍后再试";
            } else {
                ok2 = parse_latest_release(body2, r2);
            }
        } else if (r2.note.empty()) {
            r2.note = err2;
        }
        if (ok2) {
            r = r2;
            ok = true;
        } else {
            std::string n = r2.note.empty() ? r.note : r2.note;
            if (n.empty()) n = err.empty() ? (err2.empty() ? "网络不可用" : err2) : err;
            r = Result();
            r.note = n;
        }
    }
    lock();
    g_check.result = r;
    unlock();
    InterlockedExchange(&g_check.state, ok ? 2 : 3);
    return 0;
}

bool check_async() {
    if (!g_cs_ready) init();
    if (InterlockedCompareExchange(&g_check.state, 1, 0) != 0) {
        // 已有任务；若上一轮已结束则重新开跑
        LONG s = g_check.state;
        if (s == 1) return false;
        InterlockedExchange(&g_check.state, 1);
    }
    HANDLE th = CreateThread(NULL, 0, check_thread, NULL, 0, NULL);
    if (th) {
        CloseHandle(th);
        return true;
    }
    InterlockedExchange(&g_check.state, 3);
    lock();
    g_check.result.note = "无法创建网络线程";
    unlock();
    return false;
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
            DWORD to = 15000;
            g_inet.set_option(h, 2, &to, sizeof(to));
            g_inet.set_option(h, 5, &to, sizeof(to));
            g_inet.set_option(h, 6, &to, sizeof(to));
            HINET hu = g_inet.open_url(h, url.c_str(), NULL, 0, 0x80000000u | 0x04000000u, 0);
            if (hu) {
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
        if (curl_get(url, path, cerr)) {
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
    lock();
    g_down.total = total;
    g_down.got = total;
    g_down.err = ok ? "" : (err.empty() ? "下载失败" : err);
    unlock();
    InterlockedExchange(&g_down.state, ok ? 2 : 3);
    return 0;
}

bool download_async(const std::string& url, const std::string& save_path, long long expect_size) {
    if (!g_cs_ready) init();
    if (InterlockedExchange(&g_down.state, 1) == 1) return false;  // 已有任务在跑
    g_down_cancel = 0;
    lock();
    g_down.got = 0;
    g_down.total = expect_size;
    g_down.err = save_path;  // 临时借用 err 字段存目标路径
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

}  // namespace upd

#endif  // _WIN32
