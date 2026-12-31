#include "vn.h"
#include <cstring>
#include <ctime>
#ifdef _WIN32
#include <shlobj.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <cerrno>
#endif

// ---------- 文本编码 ----------
// Windows 的 wchar_t 是 UTF-16；Android/Linux 的 wchar_t 是 UTF-32。
#ifdef _WIN32
std::wstring u8_to_w(const std::string& s) {
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0);
    if (n <= 0) n = MultiByteToWideChar(CP_ACP, 0, s.data(), (int)s.size(), 0, 0);
    if (n <= 0) return std::wstring();
    std::wstring out;
    out.resize(n);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], n);
    return out;
}

std::string w_to_u8(const std::wstring& s) {
    if (s.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0, 0, 0);
    if (n <= 0) return std::string();
    std::string out;
    out.resize(n);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], n, 0, 0);
    return out;
}
#else
std::wstring u8_to_w(const std::string& s) {
    std::wstring out;
    size_t i = 0, n = s.size();
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        unsigned int cp = 0xFFFD;
        size_t len = 1;
        if (c < 0x80) { cp = c; len = 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < n) { cp = ((c & 0x1F) << 6) | ((unsigned char)s[i + 1] & 0x3F); len = 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < n) { cp = ((c & 0x0F) << 12) | (((unsigned char)s[i + 1] & 0x3F) << 6) | ((unsigned char)s[i + 2] & 0x3F); len = 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < n) { cp = ((c & 0x07) << 18) | (((unsigned char)s[i + 1] & 0x3F) << 12) | (((unsigned char)s[i + 2] & 0x3F) << 6) | ((unsigned char)s[i + 3] & 0x3F); len = 4; }
        out.push_back((wchar_t)cp);
        i += len;
    }
    return out;
}

std::string w_to_u8(const std::wstring& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned int cp = (unsigned int)s[i];
        if (cp < 0x80) out.push_back((char)cp);
        else if (cp < 0x800) {
            out.push_back((char)(0xC0 | (cp >> 6)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back((char)(0xE0 | (cp >> 12)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            out.push_back((char)(0xF0 | (cp >> 18)));
            out.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}
#endif

std::string read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return std::string();
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return std::string(); }
    std::string out;
    out.resize((size_t)n);
    if (n > 0) {
        size_t got = fread(&out[0], 1, (size_t)n, f);
        out.resize(got);
    }
    fclose(f);
    if (out.size() >= 3 && (unsigned char)out[0] == 0xEF &&
        (unsigned char)out[1] == 0xBB && (unsigned char)out[2] == 0xBF) {
        out.erase(0, 3);
    }
    return out;
}

bool file_exists(const char* path) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    if (stat(path, &st) != 0) return false;
    return S_ISREG(st.st_mode);
#endif
}

std::string exe_dir() {
#ifdef _WIN32
    char buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameA(NULL, buf, sizeof(buf));
    if (n == 0) return ".";
    std::string s(buf, n);
    size_t p = s.find_last_of("\\/");
    if (p != std::string::npos) s = s.substr(0, p);
    return s;
#else
    return ".";
#endif
}

std::string join_path(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    char c = a[a.size() - 1];
    if (c == '\\' || c == '/') return a + b;
#ifdef _WIN32
    return a + "\\" + b;
#else
    return a + "/" + b;
#endif
}

static std::string g_data_override;
static std::string g_save_override;

void set_data_dir(const std::string& dir) { g_data_override = dir; }
void set_save_dir(const std::string& dir) { g_save_override = dir; }

std::string data_dir() {
    if (!g_data_override.empty()) return g_data_override;
    std::string p = join_path(exe_dir(), "data");
    if (file_exists(join_path(p, "story.rt").c_str())) return p;
#ifdef _WIN32
    p = join_path(exe_dir(), "..\\data");
#else
    p = join_path(exe_dir(), "../data");
#endif
    if (file_exists(join_path(p, "story.rt").c_str())) return p;
    return join_path(exe_dir(), "data");
}

bool ensure_dir(const std::string& p) {
    if (p.empty()) return false;
#ifdef _WIN32
    std::string cur;
    for (size_t i = 0; i < p.size(); ++i) {
        char c = p[i];
        cur += c;
        if (c == '\\' || c == '/') {
            if (cur.size() > 3 && cur[cur.size() - 2] != ':') {
                std::string t = cur.substr(0, cur.size() - 1);
                CreateDirectoryA(t.c_str(), NULL);
            }
        }
    }
    if (CreateDirectoryA(p.c_str(), NULL)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
#else
    std::string cur;
    for (size_t i = 0; i <= p.size(); ++i) {
        if (i == p.size() || p[i] == '/') {
            if (!cur.empty()) {
                if (mkdir(cur.c_str(), 0755) != 0 && errno != EEXIST) {
                    struct stat st;
                    if (stat(cur.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) return false;
                }
            }
            if (i < p.size()) cur += '/';
        } else {
            cur += p[i];
        }
    }
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

bool write_file_atomic(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    size_t n = fwrite(data.data(), 1, data.size(), f);
    fflush(f);
    fclose(f);
    if (n != data.size()) { remove(tmp.c_str()); return false; }
#ifdef _WIN32
    if (MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileA(path.c_str());
    if (MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileA(tmp.c_str());
    return false;
#else
    if (rename(tmp.c_str(), path.c_str()) == 0) return true;
    remove(path.c_str());
    if (rename(tmp.c_str(), path.c_str()) == 0) return true;
    remove(tmp.c_str());
    return false;
#endif
}

static bool make_dir(const std::string& p) {
    if (p.empty()) return false;
#ifdef _WIN32
    if (CreateDirectoryA(p.c_str(), NULL)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
#else
    if (mkdir(p.c_str(), 0755) == 0) return true;
    struct stat st;
    return errno == EEXIST && stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

static bool dir_writable(const std::string& p) {
    std::string test = join_path(p, ".write_test");
    FILE* f = fopen(test.c_str(), "wb");
    if (!f) return false;
    fclose(f);
    remove(test.c_str());
    return true;
}

std::string save_dir() {
    if (!g_save_override.empty()) {
        ensure_dir(g_save_override);
        return g_save_override;
    }
#ifdef _WIN32
    char path[MAX_PATH];
    path[0] = 0;
    if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, path)) && path[0]) {
        std::string dir = join_path(path, "OldName");
        ensure_dir(dir);
        std::string sdir = join_path(dir, "save");
        ensure_dir(sdir);
        if (dir_writable(sdir)) return sdir;
    }
    std::string dir = join_path(exe_dir(), "save");
    ensure_dir(dir);
    return dir;
#else
    std::string dir = join_path(exe_dir(), "save");
    ensure_dir(dir);
    return dir;
#endif
}

DWORD now_ms() {
#ifdef _WIN32
    return GetTickCount();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (DWORD)((uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL);
#endif
}

uint64_t file_mtime_ms(const char* path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA fd;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fd)) return 0;
    uint64_t ft = ((uint64_t)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime;
    return ft / 10000ULL; // 100ns -> ms
#else
    struct stat st;
    if (stat(path, &st) != 0) return 0;
#if defined(__ANDROID__) || defined(__linux__)
    return (uint64_t)st.st_mtim.tv_sec * 1000ULL + (uint64_t)st.st_mtim.tv_nsec / 1000000ULL;
#else
    return (uint64_t)st.st_mtime * 1000ULL;
#endif
#endif
}

std::string local_time_text() {
    time_t t = time(NULL);
    struct tm tmv;
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[64];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
    return buf;
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    for (;;) {
        size_t p = s.find(sep, start);
        if (p == std::string::npos) {
            out.push_back(s.substr(start));
            break;
        }
        out.push_back(s.substr(start, p - start));
        start = p + 1;
    }
    return out;
}

// ---------- Surface ----------
#ifdef _WIN32
Surface::Surface() : w(0), h(0), px(0), dc(0), bmp(0), old(0) {}

Surface::~Surface() { destroy(); }

void Surface::create(int width, int height) {
    destroy();
    w = width;
    h = height;
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    dc = CreateCompatibleDC(NULL);
    void* bits = 0;
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    px = (DWORD*)bits;
    old = SelectObject(dc, bmp);
    SetBkMode(dc, TRANSPARENT);
    clear(0);
}

void Surface::destroy() {
    if (dc) {
        if (old) SelectObject(dc, old);
        if (bmp) DeleteObject(bmp);
        DeleteDC(dc);
    }
    dc = 0; bmp = 0; old = 0; px = 0; w = h = 0;
}
#else
Surface::Surface() : w(0), h(0), px(0) {}

Surface::~Surface() { destroy(); }

void Surface::create(int width, int height) {
    destroy();
    w = width;
    h = height;
    px = (DWORD*)malloc((size_t)w * (size_t)h * sizeof(DWORD));
    clear(0);
}

void Surface::destroy() {
    if (px) free(px);
    px = 0; w = h = 0;
}
#endif

void Surface::clear(DWORD c) {
    if (!px) return;
    for (int i = 0; i < w * h; ++i) px[i] = c;
}

void Surface::blit_from(const Surface& src, int dx, int dy) {
    if (!px || !src.px) return;
    for (int y = 0; y < src.h; ++y) {
        int ty = y + dy;
        if (ty < 0 || ty >= h) continue;
        for (int x = 0; x < src.w; ++x) {
            int tx = x + dx;
            if (tx < 0 || tx >= w) continue;
            px[ty * w + tx] = src.px[y * src.w + x];
        }
    }
}

void Surface::save_bmp(const char* path) const {
    if (!px) return;
    FILE* f = fopen(path, "wb");
    if (!f) return;
    unsigned char fh[14] = {0};
    unsigned int imgsz = (unsigned int)(w * h * 4);
    unsigned int off = 14 + 40;
    unsigned int fsz = off + imgsz;
    fh[0] = 'B'; fh[1] = 'M';
    memcpy(fh + 2, &fsz, 4);
    memcpy(fh + 10, &off, 4);
    unsigned char bi[40] = {0};
    unsigned int hs = 40;
    int bw = w, bh = -h;
    unsigned short planes = 1, bpp = 32;
    unsigned int comp = 0;
    memcpy(bi + 0, &hs, 4);
    memcpy(bi + 4, &bw, 4);
    memcpy(bi + 8, &bh, 4);
    memcpy(bi + 12, &planes, 2);
    memcpy(bi + 14, &bpp, 2);
    memcpy(bi + 16, &comp, 4);
    memcpy(bi + 20, &imgsz, 4);
    fwrite(fh, 1, 14, f);
    fwrite(bi, 1, 40, f);
    fwrite(px, 1, imgsz, f);
    fclose(f);
}
