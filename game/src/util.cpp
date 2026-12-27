#include "vn.h"
#include <shlobj.h>
#include <cstring>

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

std::string read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return std::string();
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return std::string(); }
    std::string out;
    out.resize((size_t)n);
    if (n > 0) fread(&out[0], 1, (size_t)n, f);
    fclose(f);
    if (out.size() >= 3 && (unsigned char)out[0] == 0xEF &&
        (unsigned char)out[1] == 0xBB && (unsigned char)out[2] == 0xBF) {
        out.erase(0, 3);
    }
    return out;
}

bool file_exists(const char* path) {
    DWORD a = GetFileAttributesA(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

std::string exe_dir() {
    char buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameA(NULL, buf, sizeof(buf));
    if (n == 0) return ".";
    std::string s(buf, n);
    size_t p = s.find_last_of("\\/");
    if (p != std::string::npos) s = s.substr(0, p);
    return s;
}

std::string join_path(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    char c = a[a.size() - 1];
    if (c == '\\' || c == '/') return a + b;
    return a + "\\" + b;
}

static std::string g_data_override;
static std::string g_save_override;

void set_data_dir(const std::string& dir) { g_data_override = dir; }
void set_save_dir(const std::string& dir) { g_save_override = dir; }

std::string data_dir() {
    if (!g_data_override.empty()) return g_data_override;
    std::string p = join_path(exe_dir(), "data");
    if (file_exists(join_path(p, "story.rt").c_str())) return p;
    p = join_path(exe_dir(), "..\\data");
    if (file_exists(join_path(p, "story.rt").c_str())) return p;
    return join_path(exe_dir(), "data");
}

bool ensure_dir(const std::string& p) {
    if (p.empty()) return false;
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
}

bool write_file_atomic(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    size_t n = fwrite(data.data(), 1, data.size(), f);
    fclose(f);
    if (n != data.size()) { DeleteFileA(tmp.c_str()); return false; }
    if (MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileA(path.c_str());
    if (MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileA(tmp.c_str());
    return false;
}

static bool make_dir(const std::string& p) {
    if (p.empty()) return false;
    if (CreateDirectoryA(p.c_str(), NULL)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
}

static bool dir_writable(const std::string& p) {
    std::string test = join_path(p, ".write_test");
    FILE* f = fopen(test.c_str(), "wb");
    if (!f) return false;
    fclose(f);
    DeleteFileA(test.c_str());
    return true;
}

std::string save_dir() {
    if (!g_save_override.empty()) {
        ensure_dir(g_save_override);
        return g_save_override;
    }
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
}

DWORD now_ms() {
    return GetTickCount();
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
    BITMAPFILEHEADER fh;
    ZeroMemory(&fh, sizeof(fh));
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(BITMAPINFOHEADER);
    DWORD imgsz = (DWORD)(w * h * 4);
    fh.bfSize = fh.bfOffBits + imgsz;
    BITMAPINFOHEADER bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = w;
    bi.biHeight = -h;
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = imgsz;
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fwrite(&fh, 1, sizeof(fh), f);
    fwrite(&bi, 1, sizeof(bi), f);
    fwrite(px, 1, imgsz, f);
    fclose(f);
}
