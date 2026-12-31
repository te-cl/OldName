#ifndef KZ_VN_H
#define KZ_VN_H

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cstdint>
#include <cstddef>
typedef uint32_t DWORD;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t COLORREF;
typedef int32_t LONG;
typedef int BOOL;
typedef void* HWND;
typedef void* HDC;
typedef void* HBITMAP;
typedef void* HGDIOBJ;
typedef void* HFONT;
typedef void* HBRUSH;
typedef void* HRGN;
typedef unsigned int UINT;
// 与 Win32 虚拟键值保持一致，供触屏与返回键复用同一套输入处理。
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_F11 0x7A
#endif
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>

#ifndef UNICODE
#define UNICODE
#endif

// 画布像素按 BMP/GDI 的原生顺序存：0x00RRGGBB。
// Windows 的 RGB 宏是 0x00BBGGRR，这里换掉，文字绘制时再转回 COLORREF。
#undef RGB
#define RGB(r, g, b) ((DWORD)(((BYTE)(r) << 16) | ((BYTE)(g) << 8) | (BYTE)(b)))
inline int vn_r(DWORD c) { return (int)((c >> 16) & 0xFF); }
inline int vn_g(DWORD c) { return (int)((c >> 8) & 0xFF); }
inline int vn_b(DWORD c) { return (int)(c & 0xFF); }
#ifdef _WIN32
inline COLORREF vn_ref(DWORD c) {
    return (COLORREF)(((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF));
}
#endif

const int VN_W = 480;
const int VN_H = 270;
const int VN_SAVE_SLOTS = 200;
const int VN_SAVE_PER_PAGE = 20;
const int VN_SAVE_PAGES = 10;

// ---------- 小工具 ----------
std::wstring u8_to_w(const std::string& s);
std::string w_to_u8(const std::wstring& s);
std::string read_file(const char* path);
bool file_exists(const char* path);
std::string exe_dir();
std::string data_dir();
std::string save_dir();
void set_data_dir(const std::string& dir);
void set_save_dir(const std::string& dir);
bool ensure_dir(const std::string& path);
bool write_file_atomic(const std::string& path, const std::string& data);
std::string join_path(const std::string& a, const std::string& b);
DWORD now_ms();
uint64_t file_mtime_ms(const char* path);
std::string local_time_text();
std::vector<std::string> split(const std::string& s, char sep);

// ---------- 画布 ----------
struct Surface {
    int w;
    int h;
    DWORD* px;
#ifdef _WIN32
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
#endif
    Surface();
    ~Surface();
    void create(int width, int height);
    void destroy();
    void clear(DWORD c);
    void blit_from(const Surface& src, int dx, int dy);
    void save_bmp(const char* path) const;
};

// ---------- 美术 ----------
enum FontId { FONT_SMALL = 0, FONT_TINY, FONT_TITLE, FONT_BIG, FONT_COUNT };

namespace art {
    void init();
    void shutdown();
    void render_scene(Surface& s, const std::string& key);
    void render_bg_to(Surface& s, const std::string& key);
    void render_weather(Surface& s, const std::string& key, DWORD t, bool battle);
    void battle_overlay(Surface& s, DWORD t, bool active);
    void draw_text(Surface& s, int x, int y, const std::wstring& text,
                   COLORREF col, FontId font = FONT_SMALL, bool shadow = true);
    void draw_portrait(Surface& s, int x, int y, const std::string& speaker,
                       const std::string& emote, bool dim);
    void draw_text8(Surface& s, int x, int y, const std::wstring& text,
                    COLORREF col, FontId font = FONT_SMALL, bool shadow = true);
    int text_width(Surface& s, const std::wstring& text, FontId font = FONT_SMALL);
    int draw_wrapped(Surface& s, int x, int y, int maxw, const std::wstring& text,
                     int reveal, COLORREF col, FontId font, int lineh, int maxlines);
    void panel(Surface& s, int x, int y, int w, int h, DWORD fill, DWORD border);
    void fade(Surface& s, DWORD alpha);
    void flash(Surface& s, DWORD alpha);
    void gray(Surface& s, DWORD alpha);
    void scanlines(Surface& s, DWORD alpha);
    void vignette(Surface& s, DWORD alpha);
    void glitch(Surface& s, DWORD elapsed, DWORD duration, DWORD seed);
    void tap_effect(Surface& s, DWORD elapsed);
    void split_tint(Surface& s, DWORD alpha);
    void set_split(bool on);
    void reset_tint();
}

// ---------- 剧本 ----------
struct Command {
    std::string op;
    std::vector<std::wstring> args;
    int line_no;
    Command() : line_no(0) {}
};

struct Script {
    std::vector<Command> cmds;
    std::map<std::string, int> labels;
    std::map<std::string, int> chapters;
    std::string title;
    std::string subtitle;
    std::string version;
    bool load(const std::string& path);
    int find_label(const std::string& name) const;
    bool validate(std::string& err) const;
};

// ---------- 音频 ----------
namespace audio {
    void init();
    void shutdown();
    void set_mood(const std::string& mood);
    void sfx(const std::string& name);
    void set_volume(int v);
    int volume();
    void set_music_volume(int v);
    void set_sfx_volume(int v);
    int music_volume();
    int sfx_volume();
    std::string current();
    void tick();
    std::string status();
    void set_app_paused(bool paused);
}

#endif
