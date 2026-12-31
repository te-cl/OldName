#include "onfont_android.h"
#include <cstring>
#include <cstdio>
#include <vector>

// font16.bin 格式：
//   char magic[4] = "ONF1"; uint32 count;
//   每条 40 字节：uint32 codepoint; uint32 width(8|16); uint8 rows[32]（16 行，每行 2 字节大端，bit15 为最左）
namespace onfont_android {
namespace {

struct Glyph {
    unsigned int cp;
    unsigned int width;
    unsigned char rows[32];
};

static std::vector<Glyph> g_glyphs;
static bool g_loaded = false;

static const Glyph* find_glyph(unsigned int cp) {
    size_t lo = 0, hi = g_glyphs.size();
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (g_glyphs[mid].cp < cp) lo = mid + 1;
        else hi = mid;
    }
    if (lo < g_glyphs.size() && g_glyphs[lo].cp == cp) return &g_glyphs[lo];
    return 0;
}

static const Glyph* glyph_or_fallback(unsigned int cp) {
    const Glyph* g = find_glyph(cp);
    if (g) return g;
    g = find_glyph('?');
    if (g) return g;
    return g_glyphs.empty() ? 0 : &g_glyphs[0];
}

static bool row_bit(const Glyph* g, int row, int col) {
    unsigned int v = ((unsigned int)g->rows[row * 2] << 8) | (unsigned int)g->rows[row * 2 + 1];
    return (v & (1u << (15 - col))) != 0;
}

// 把 16 点阵字模缩放到 height 像素高。大于等于 16 时最近邻放大，小于 16 时按区域覆盖率阈值取样。
static void draw_glyph_px(Surface& s, int x, int y, const Glyph* g, int height, int gw, DWORD col) {
    if (!g || !s.px) return;
    int src_w = g->width == 8 ? 8 : 16;
    for (int dy = 0; dy < height; ++dy) {
        int ty = y + dy;
        if (ty < 0 || ty >= s.h) continue;
        int sy0 = dy * 16 / height;
        int sy1 = (dy + 1) * 16 / height;
        if (sy1 <= sy0) sy1 = sy0 + 1;
        for (int dx = 0; dx < gw; ++dx) {
            int tx = x + dx;
            if (tx < 0 || tx >= s.w) continue;
            int sx0 = dx * src_w / gw;
            int sx1 = (dx + 1) * src_w / gw;
            if (sx1 <= sx0) sx1 = sx0 + 1;
            int on = 0, total = 0;
            for (int sy = sy0; sy < sy1 && sy < 16; ++sy) {
                for (int sx = sx0; sx < sx1 && sx < src_w; ++sx) {
                    ++total;
                    if (row_bit(g, sy, sx)) ++on;
                }
            }
            if (total <= 0) continue;
            // 覆盖率超过 36% 即点亮，保证 12px 与 10px 字号下细笔画不丢。
            if (on * 100 >= total * 36) s.px[(size_t)ty * s.w + tx] = col;
        }
    }
}

static int glyph_advance(const std::wstring& text) {
    (void)text;
    return 0;
}

}  // namespace

bool load_from_file(const char* path) {
    g_glyphs.clear();
    g_loaded = false;
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char magic[4];
    unsigned int count = 0;
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "ONF1", 4) != 0) { fclose(f); return false; }
    if (fread(&count, 4, 1, f) != 1 || count == 0 || count > 200000u) { fclose(f); return false; }
    g_glyphs.resize(count);
    for (unsigned int i = 0; i < count; ++i) {
        unsigned char buf[40];
        if (fread(buf, 1, 40, f) != 40) { g_glyphs.clear(); fclose(f); return false; }
        Glyph& g = g_glyphs[i];
        memcpy(&g.cp, buf, 4);
        memcpy(&g.width, buf + 4, 4);
        memcpy(g.rows, buf + 8, 32);
    }
    fclose(f);
    g_loaded = true;
    return true;
}

void init() {
    if (g_loaded) return;
    std::string p = join_path(data_dir(), "font16.bin");
    if (load_from_file(p.c_str())) return;
    load_from_file("font16.bin");
}

void shutdown() {
    g_glyphs.clear();
    g_loaded = false;
}

static int char_advance(unsigned int cp, int height) {
    if (cp == ' ') return (height + 1) / 2;
    const Glyph* g = glyph_or_fallback(cp);
    if (!g) return height;
    return g->width == 8 ? (height + 1) / 2 : height;
}

int text_width(const std::wstring& text, int height) {
    int w = 0;
    for (size_t i = 0; i < text.size(); ++i) w += char_advance((unsigned int)text[i], height);
    return w;
}

void draw_text(Surface& s, int x, int y, const std::wstring& text, DWORD col, int height, bool shadow) {
    if (!s.px || text.empty()) return;
    if (!g_loaded) init();
    int cx = x;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned int cp = (unsigned int)text[i];
        if (cp == '\n' || cp == '\r') { cx = x; y += height; continue; }
        int adv = char_advance(cp, height);
        if (cp != ' ') {
            const Glyph* g = glyph_or_fallback(cp);
            if (g) {
                int gw = g->width == 8 ? (height + 1) / 2 : height;
                if (shadow) draw_glyph_px(s, cx + 1, y + 1, g, height, gw, RGB(6, 8, 8));
                draw_glyph_px(s, cx, y, g, height, gw, col);
            }
        }
        cx += adv;
    }
}

int draw_wrapped(Surface& s, int x, int y, int maxw, const std::wstring& text,
                 int reveal, DWORD col, int height, int lineh, int maxlines) {
    if (!s.px) return 0;
    if (!g_loaded) init();
    int cx = x, cy = y, line = 0, drawn = 0;
    for (size_t i = 0; i < text.size() && line < maxlines; ++i) {
        unsigned int cp = (unsigned int)text[i];
        if (cp == '\n') { cx = x; cy += lineh; ++line; continue; }
        int adv = char_advance(cp, height);
        if (cx + adv > x + maxw) {
            cx = x; cy += lineh; ++line;
            if (line >= maxlines) break;
        }
        if (drawn < reveal) {
            if (cp != ' ') {
                const Glyph* g = glyph_or_fallback(cp);
                if (g) {
                    int gw = g->width == 8 ? (height + 1) / 2 : height;
                    draw_glyph_px(s, cx + 1, cy + 1, g, height, gw, RGB(6, 8, 8));
                    draw_glyph_px(s, cx, cy, g, height, gw, col);
                }
            }
            ++drawn;
        }
        cx += adv;
    }
    return cy + lineh;
}

}  // namespace onfont_android
