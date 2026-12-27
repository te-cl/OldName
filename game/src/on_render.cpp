#include "on.h"
#include "art_oldname.h"
#include <cmath>
#include <cstdio>

// ===================== 基础绘制 =====================
namespace {

std::wstring W(const char* s) { return u8_to_w(s); }

inline void px(Surface& s, int x, int y, DWORD c) {
    if (x >= 0 && y >= 0 && x < s.w && y < s.h) s.px[(size_t)y * s.w + x] = c;
}
inline void blendpx(Surface& s, int x, int y, DWORD c, int a) {
    if (a <= 0 || x < 0 || y < 0 || x >= s.w || y >= s.h) return;
    if (a > 255) a = 255;
    DWORD d = s.px[(size_t)y * s.w + x];
    int r = (vn_r(c) * a + vn_r(d) * (255 - a)) / 255;
    int g = (vn_g(c) * a + vn_g(d) * (255 - a)) / 255;
    int b = (vn_b(c) * a + vn_b(d) * (255 - a)) / 255;
    s.px[(size_t)y * s.w + x] = RGB(r, g, b);
}
void fill(Surface& s, int x, int y, int w, int h, DWORD c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s.w) w = s.w - x;
    if (y + h > s.h) h = s.h - y;
    for (int yy = 0; yy < h; ++yy) {
        DWORD* row = s.px + (size_t)(y + yy) * s.w + x;
        for (int xx = 0; xx < w; ++xx) row[xx] = c;
    }
}
void fill_a(Surface& s, int x, int y, int w, int h, DWORD c, int a) {
    if (a <= 0) return;
    for (int yy = 0; yy < h; ++yy) {
        int ty = y + yy;
        if (ty < 0 || ty >= s.h) continue;
        for (int xx = 0; xx < w; ++xx) {
            int tx = x + xx;
            if (tx < 0 || tx >= s.w) continue;
            blendpx(s, tx, ty, c, a);
        }
    }
}
void frame(Surface& s, int x, int y, int w, int h, DWORD c) {
    fill(s, x, y, w, 1, c); fill(s, x, y + h - 1, w, 1, c);
    fill(s, x, y, 1, h, c); fill(s, x + w - 1, y, 1, h, c);
}
void hline(Surface& s, int x, int y, int w, DWORD c) { fill(s, x, y, w, 1, c); }
void vline(Surface& s, int x, int y, int h, DWORD c) { fill(s, x, y, 1, h, c); }
void disc(Surface& s, int cx, int cy, int r, DWORD c, int a = 255) {
    for (int y = -r; y <= r; ++y) {
        for (int x = -r; x <= r; ++x) {
            if (x * x + y * y <= r * r) {
                if (a >= 255) px(s, cx + x, cy + y, c);
                else blendpx(s, cx + x, cy + y, c, a);
            }
        }
    }
}
void vgrad(Surface& s, int x, int y, int w, int h, DWORD top, DWORD bot) {
    for (int i = 0; i < h; ++i) {
        int t = h <= 1 ? 0 : i * 255 / (h - 1);
        DWORD c = RGB((vn_r(top) * (255 - t) + vn_r(bot) * t) / 255,
                      (vn_g(top) * (255 - t) + vn_g(bot) * t) / 255,
                      (vn_b(top) * (255 - t) + vn_b(bot) * t) / 255);
        fill(s, x, y + i, w, 1, c);
    }
}
void text8(Surface& s, int x, int y, const std::string& t, DWORD col, FontId f = FONT_SMALL, bool sh = true) {
    if (t.empty()) return;
    art::draw_text(s, x, y, u8_to_w(t), col, f, sh);
}
std::wstring clipw(Surface& s, const std::wstring& t, FontId f, int maxw) {
    if (t.empty()) return t;
    if (art::text_width(s, t, f) <= maxw) return t;
    std::wstring out = t;
    const wchar_t* ell = L"…";
    while (!out.empty() && art::text_width(s, out + ell, f) > maxw) out.erase(out.size() - 1);
    return out + ell;
}
std::wstring clip8(Surface& s, const std::string& t, FontId f, int maxw) {
    return clipw(s, u8_to_w(t), f, maxw);
}
int tw8(Surface& s, const std::string& t, FontId f = FONT_SMALL) {
    if (t.empty()) return 0;
    return art::text_width(s, u8_to_w(t), f);
}
void text_center(Surface& s, int cx, int y, const std::string& t, DWORD col, FontId f = FONT_SMALL, bool sh = true) {
    int w = tw8(s, t, f);
    text8(s, cx - w / 2, y, t, col, f, sh);
}
void text_right(Surface& s, int rx, int y, const std::string& t, DWORD col, FontId f = FONT_SMALL, bool sh = true) {
    int w = tw8(s, t, f);
    text8(s, rx - w, y, t, col, f, sh);
}

// 在已排版的页里绘制当前可见字符。reveal<0 表示整页显示。
void draw_page(Surface& s, const OnTextLayout& lay, int page, int x, int y, int lineh, int reveal, DWORD col, FontId font) {
    if (page < 0 || page >= lay.pages()) return;
    int f = lay.page_first[page];
    int n = lay.page_count[page];
    int ps = lay.line_start[f];
    for (int i = 0; i < n; ++i) {
        int li = f + i;
        int len = lay.line_len[li];
        int show = len;
        if (reveal >= 0) {
            int v = ps + reveal - lay.line_start[li];
            if (v < 0) v = 0;
            if (v > len) v = len;
            show = v;
        }
        if (show > 0) art::draw_text(s, x, y + i * lineh, lay.lines[li].substr(0, show), col, font, true);
    }
}

bool is_closing_punct(wchar_t ch) {
    switch (ch) {
    case L'，': case L'。': case L'！': case L'？': case L'；': case L'：': case L'、':
    case L'”': case L'’': case L'）': case L'》': case L'】': case L'…':
        return true;
    default: return false;
    }
}

void draw_backdrop(Surface& s, DWORD now) {
    (void)now;
    vgrad(s, 0, 0, 480, 270, RGB(7, 9, 13), RGB(19, 15, 18));
    // 低对比度斜纹，避免纯色呆板
    for (int i = -270; i < 480; i += 24) {
        for (int y = 0; y < 270; ++y) {
            int x = i + y;
            if (x >= 0 && x < 480 && ((y + x) & 1) == 0) blendpx(s, x, y, RGB(80, 70, 62), 10);
        }
    }
    // 底部暗红余温
    for (int y = 210; y < 270; ++y) fill_a(s, 0, y, 480, 1, RGB(70, 24, 20), (y - 210) * 2);
}

// ===================== 枪声题记的纸面与血迹 =====================
// 全部用固定种子的伪随机生成，保证每次截图/重绘一致，也不依赖外部图片。
struct GqRng {
    unsigned int s;
    explicit GqRng(unsigned int seed) : s(seed ? seed : 1u) {}
    unsigned int next() { s = s * 1664525u + 1013904223u; return s >> 8; }
    int range(int lo, int hi) { return hi <= lo ? lo : lo + (int)(next() % (unsigned int)(hi - lo + 1)); }
};

// 字和出处的位置留白；血迹只允许落在边角与边缘。
bool gq_blood_safe(int x, int y) {
    if (x < 0 || y < 0 || x >= 480 || y >= 270) return false;
    if (x >= 40 && x <= 440 && y >= 64 && y <= 200) return false;   // 引文正文
    if (x >= 52 && x <= 456 && y >= 214 && y <= 246) return false;  // 出处
    return true;
}

void gq_blood_disc(Surface& s, int cx, int cy, int r, int a, DWORD col) {
    for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
        int d = x * x + y * y;
        if (d > r * r) continue;
        if (!gq_blood_safe(cx + x, cy + y)) continue;
        int aa = a;
        if (r >= 3 && d > (r - 1) * (r - 1)) aa = a * 3 / 4;
        blendpx(s, cx + x, cy + y, col, aa);
    }
}

void gq_blood_blot(Surface& s, int cx, int cy, int r, int drops, unsigned int seed) {
    GqRng rng(seed);
    for (int k = 0; k < 8; ++k) {
        int ox = rng.range(-r / 2, r / 2), oy = rng.range(-r / 2, r / 2);
        int rr = rng.range(r / 2 + 1, r);
        gq_blood_disc(s, cx + ox, cy + oy, rr, rng.range(150, 205), RGB(110, 13, 18));
    }
    gq_blood_disc(s, cx, cy, r / 2, 120, RGB(58, 5, 10));
    for (int k = 0; k < drops; ++k) {
        double ang = (double)rng.range(0, 359) * 3.14159265 / 180.0;
        int dist = r + rng.range(1, r + 14);
        int dx = cx + (int)(cos(ang) * dist);
        int dy = cy + (int)(sin(ang) * dist * 0.8);
        int rr = rng.range(1, 3);
        gq_blood_disc(s, dx, dy, rr, rng.range(140, 215), RGB(104, 12, 17));
        if (rr >= 2 && (rng.next() % 3) == 0) {
            int tx = dx + (int)(cos(ang) * rng.range(3, 7));
            int ty = dy + (int)(sin(ang) * rng.range(2, 5));
            gq_blood_disc(s, (dx + tx) / 2, (dy + ty) / 2, 1, rng.range(110, 180), RGB(104, 12, 17));
            gq_blood_disc(s, tx, ty, 1, rng.range(110, 180), RGB(104, 12, 17));
        }
    }
}

void gq_blood_drip(Surface& s, int x, int y0, int len, int w, int a) {
    for (int y = 0; y < len; ++y) {
        int wob = (y / 11) & 1;
        for (int k = 0; k < w; ++k) {
            int bx = x + wob + k;
            if (!gq_blood_safe(bx, y0 + y)) continue;
            blendpx(s, bx, y0 + y, RGB(108, 12, 17), a);
        }
    }
    gq_blood_disc(s, x + w / 2, y0 + len, w / 2 + 1, a, RGB(100, 10, 15));
}

void gq_paper(Surface& s) {
    fill(s, 0, 0, 480, 270, RGB(247, 244, 237));
    GqRng rng(0x9E3779B9u);
    // 细小斑点与纤维，避免纯白像空白屏。
    for (int i = 0; i < 2600; ++i) {
        int x = rng.range(0, 479), y = rng.range(0, 269);
        int t = rng.range(-9, 7);
        DWORD c = s.px[(size_t)y * 480 + x];
        int r = vn_r(c) + t, g = vn_g(c) + t, b = vn_b(c) + t - 1;
        if (r < 0) r = 0; else if (r > 255) r = 255;
        if (g < 0) g = 0; else if (g > 255) g = 255;
        if (b < 0) b = 0; else if (b > 255) b = 255;
        s.px[(size_t)y * 480 + x] = RGB(r, g, b);
    }
    for (int y = 4; y < 270; y += 9) {
        int a = 5 + (y / 9 % 3) * 2;
        for (int x = (y / 9) % 3; x < 480; x += 3) blendpx(s, x, y, RGB(176, 164, 148), a);
    }
    // 四边轻微压暗，中心仍是近白。
    for (int i = 0; i < 22; ++i) {
        int a = (22 - i) * 2;
        fill_a(s, 0, i, 480, 1, RGB(150, 132, 112), a);
        fill_a(s, 0, 269 - i, 480, 1, RGB(150, 132, 112), a);
    }
    for (int i = 0; i < 14; ++i) {
        int a = (14 - i) * 2;
        fill_a(s, i, 0, 1, 270, RGB(150, 132, 112), a);
        fill_a(s, 479 - i, 0, 1, 270, RGB(150, 132, 112), a);
    }
}

void gq_blood(Surface& s) {
    gq_blood_blot(s, 20, 18, 18, 26, 0xA11CE01u);
    gq_blood_blot(s, 462, 26, 15, 20, 0xB0B0022u);
    gq_blood_blot(s, 20, 252, 16, 22, 0xC0FFEE3u);
    gq_blood_blot(s, 462, 257, 11, 14, 0xD00D004u);
    // 边缘零散斑点，避开中间的引文正文与右下出处。
    gq_blood_blot(s, 8, 146, 6, 9, 0xE0E0005u);
    gq_blood_blot(s, 474, 128, 6, 9, 0xF0F0006u);
    gq_blood_blot(s, 124, 9, 4, 8, 0x1234007u);
    gq_blood_blot(s, 352, 10, 4, 8, 0x2345008u);
    gq_blood_blot(s, 398, 15, 3, 6, 0x3456009u);
    gq_blood_blot(s, 112, 262, 4, 7, 0x456700Au);
    gq_blood_blot(s, 330, 261, 4, 7, 0x678900Cu);
    // 从血块往下淌的细痕。
    gq_blood_drip(s, 12, 30, 30, 2, 150);
    gq_blood_drip(s, 21, 32, 22, 2, 165);
    gq_blood_drip(s, 31, 28, 18, 1, 130);
    gq_blood_drip(s, 6, 24, 16, 1, 120);
    gq_blood_drip(s, 454, 34, 26, 2, 150);
    gq_blood_drip(s, 466, 36, 16, 1, 130);
    gq_blood_drip(s, 472, 32, 20, 1, 120);
}

std::string fmt_time(int ms) {
    if (ms < 0) ms = 0;
    int s = ms / 1000;
    char b[32];
    sprintf(b, "%02d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    return b;
}

}  // namespace

// ===================== 排版 =====================
void on_layout_build(Surface& s, const std::wstring& text, FontId font, int maxw, int maxlines, OnTextLayout& out) {
    out.clear();
    if (text.empty() || maxw <= 0) return;
    std::map<wchar_t, int> wcache;
    std::vector<std::wstring> lines;
    std::vector<int> lstart, llen;
    std::wstring cur;
    int curW = 0, curStart = 0, vis = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        wchar_t ch = text[i];
        if (ch == L'\r') continue;
        if (ch == L'\n') {
            lines.push_back(cur); lstart.push_back(curStart); llen.push_back((int)cur.size());
            cur.clear(); curW = 0; curStart = vis;
            continue;
        }
        int cw;
        std::map<wchar_t, int>::iterator it = wcache.find(ch);
        if (it != wcache.end()) cw = it->second;
        else {
            wchar_t buf[2] = {ch, 0};
            SIZE sz;
            HGDIOBJ old = 0;
            // 用 art::text_width 逐字测量（内部切换字体，成本可接受）
            cw = art::text_width(s, std::wstring(buf, 1), font);
            (void)old; (void)sz;
            wcache[ch] = cw;
        }
        bool noStart = is_closing_punct(ch);
        if (!cur.empty() && curW + cw > maxw && !noStart) {
            lines.push_back(cur); lstart.push_back(curStart); llen.push_back((int)cur.size());
            cur.clear(); curW = 0; curStart = vis;
        }
        cur.push_back(ch);
        curW += cw;
        ++vis;
    }
    if (!cur.empty() || lines.empty()) {
        lines.push_back(cur); lstart.push_back(curStart); llen.push_back((int)cur.size());
    }
    out.lines = lines;
    out.line_start = lstart;
    out.line_len = llen;
    int total = (int)lines.size();
    if (maxlines < 1) maxlines = 1;
    for (int f = 0; f < total; f += maxlines) {
        int n = total - f < maxlines ? total - f : maxlines;
        // 去掉页尾空行
        while (n > 1 && out.line_len[f + n - 1] == 0) --n;
        out.page_first.push_back(f);
        out.page_count.push_back(n);
        int cs = out.line_start[f];
        int ce = out.line_start[f + n - 1] + out.line_len[f + n - 1];
        out.page_chars.push_back(ce - cs);
    }
}

// ===================== 命中测试 =====================
int on_hit_title(int x, int y) {
    if (x < 140 || x > 340) return -1;
    for (int i = 0; i < ON_TITLE_COUNT; ++i) {
        int row = ON_TITLE_Y + i * ON_TITLE_STEP;
        if (y >= row - 2 && y <= row + 14) return i;
    }
    return -1;
}
int on_hit_menu(int x, int y) {
    if (x < 148 || x > 332) return -1;
    for (int i = 0; i < ON_MENU_COUNT; ++i) {
        int row = ON_MENU_Y + i * ON_MENU_STEP;
        if (y >= row - 3 && y <= row + 18) return i;
    }
    return -1;
}
int on_hit_choice(int x, int y, int n) {
    if (x < 40 || x > 440) return -1;
    if (y < 122) return -1;
    int i = (y - 122) / 24;
    if (i < 0 || i >= n) return -1;
    if (i >= 5) return -1;
    return i;
}
int on_hit_puzzle(int, int, int) { return -1; }
int on_hit_slot(int x, int y, int& col, int& row) {
    if (y < ON_GRID_Y || y >= ON_GRID_Y + 4 * ON_GRID_DY) return -1;
    int c = (x - ON_GRID_X) / ON_GRID_DX;
    int r = (y - ON_GRID_Y) / ON_GRID_DY;
    if (c < 0 || c > 4 || r < 0 || r > 3) return -1;
    int cx = ON_GRID_X + c * ON_GRID_DX, cy = ON_GRID_Y + r * ON_GRID_DY;
    if (x >= cx + ON_GRID_W || y >= cy + ON_GRID_H) return -1;
    col = c; row = r;
    return r * 5 + c;
}
bool on_hit_page_prev(int x, int y) {
    return x >= 20 && x <= 92 && y >= ON_PAGE_BTN_Y && y <= ON_PAGE_BTN_Y + ON_PAGE_BTN_H;
}
bool on_hit_page_next(int x, int y) {
    return x >= 388 && x <= 460 && y >= ON_PAGE_BTN_Y && y <= ON_PAGE_BTN_Y + ON_PAGE_BTN_H;
}
int on_hit_settings(int x, int y) {
    if (x < 70 || x > 412) return -1;
    for (int i = 0; i < ON_SETTINGS_COUNT; ++i) {
        int row = 40 + i * 24;
        if (y >= row - 4 && y <= row + 18) return i;
    }
    return -1;
}
int on_hit_result(int x, int y) {
    if (y < 186 || y > 218) return -1;
    if (x >= 96 && x <= 222) return 0;
    if (x >= 258 && x <= 384) return 1;
    return -1;
}
int on_hit_chapter(int x, int y, int n) {
    if (y < 38 || y >= 38 + 9 * 23) return -1;
    int col = (x - 28) / 224;
    int row = (y - 38) / 23;
    if (col < 0 || col > 1 || row < 0 || row > 8) return -1;
    int idx = col * 9 + row;
    if (idx >= n) return -1;
    return idx;
}

// ===================== 渲染主体 =====================
struct OnRender {
    static int count_unlocked(const Game& g);
    static void draw(Game& g, Surface& s);
    static void draw_title(Game& g, Surface& s);
    static void draw_disclaimer(Game& g, Surface& s);
    static void draw_chapter(Game& g, Surface& s);
    static void draw_epigraph(Game& g, Surface& s);
    static void draw_gunquote(Game& g, Surface& s);
    static void draw_ending_card(Game& g, Surface& s);
    static void draw_story(Game& g, Surface& s);
    static void draw_upper(Game& g, Surface& s);
    static void draw_lower(Game& g, Surface& s);
    static void draw_anim(Game& g, Surface& s);
    static void draw_choice(Game& g, Surface& s);
    static void draw_puzzle(Game& g, Surface& s);
    static void draw_menu(Game& g, Surface& s);
    static void draw_save(Game& g, Surface& s);
    static void draw_load(Game& g, Surface& s);
    static void draw_grid(Game& g, Surface& s, bool saving);
    static void draw_settings(Game& g, Surface& s);
    static void draw_endings(Game& g, Surface& s);
    static void draw_help(Game& g, Surface& s);
    static void draw_chapters(Game& g, Surface& s);
    static void draw_ending_result(Game& g, Surface& s);
    static void draw_backlog(Game& g, Surface& s);
    static void draw_error(Game& g, Surface& s);
    static void draw_toast(Game& g, Surface& s);
};

int OnRender::count_unlocked(const Game& g) {
    int c = 0;
    for (size_t i = 0; i < g.data_.endings.size(); ++i) if (g.unlocked_.count(g.data_.endings[i].id)) ++c;
    return c;
}

void Game::render(Surface& s) { OnRender::draw(*this, s); }

void OnRender::draw(Game& g, Surface& s) {
    Surface& f = g.frame_;
    if (!f.px) return;
    f.clear(RGB(0, 0, 0));
    switch (g.screen_) {
    case SCR_TITLE: draw_title(g, f); break;
    case SCR_DISCLAIMER: draw_disclaimer(g, f); break;
    case SCR_CHAPTER: draw_chapter(g, f); break;
    case SCR_EPIGRAPH: draw_epigraph(g, f); break;
    case SCR_ENDING_CARD: draw_ending_card(g, f); break;
    case SCR_STORY: draw_story(g, f); break;
    case SCR_MENU: draw_story(g, f); fill_a(f, 0, 0, 480, 270, RGB(3, 4, 6), 140); draw_menu(g, f); break;
    case SCR_BACKLOG: draw_story(g, f); fill_a(f, 0, 0, 480, 270, RGB(3, 4, 6), 190); draw_backlog(g, f); break;
    case SCR_CHOICE: draw_story(g, f); draw_choice(g, f); break;
    case SCR_PUZZLE: draw_story(g, f); draw_puzzle(g, f); break;
    case SCR_SAVE: draw_backdrop(f, g.now_); draw_save(g, f); break;
    case SCR_LOAD: draw_backdrop(f, g.now_); draw_load(g, f); break;
    case SCR_SETTINGS: draw_backdrop(f, g.now_); draw_settings(g, f); break;
    case SCR_ENDINGS: draw_backdrop(f, g.now_); draw_endings(g, f); break;
    case SCR_HELP: draw_backdrop(f, g.now_); draw_help(g, f); break;
    case SCR_CHAPTERS: draw_backdrop(f, g.now_); draw_chapters(g, f); break;
    case SCR_ENDING_RESULT: draw_ending_result(g, f); break;
    case SCR_ERROR: draw_error(g, f); break;
    default: draw_backdrop(f, g.now_); break;
    }
    if (!g.toast_.empty() && (int)(g.now_ - (DWORD)g.toast_until_) < 0) draw_toast(g, f);

    // 合成到输出：先黑底，再贴图（带抖动偏移）
    s.clear(RGB(0, 0, 0));
    int dx = 0, dy = 0;
    if (g.shake_dur_ > 0 && g.set_shake_) {
        DWORD el = g.now_ - g.shake_start_;
        if (el < g.shake_dur_) {
            int amp = g.shake_amp_ * 2;
            dx = (int)(sin(el * 0.09) * amp);
            dy = (int)(cos(el * 0.13) * amp * 0.7);
        }
    }
    for (int y = 0; y < 270; ++y) {
        int sy = y - dy;
        if (sy < 0 || sy >= 270) continue;
        for (int x = 0; x < 480; ++x) {
            int sx = x - dx;
            if (sx < 0 || sx >= 480) continue;
            s.px[(size_t)y * 480 + x] = f.px[(size_t)sy * 480 + sx];
        }
    }
    int ba = g.black_alpha_;
    if (g.fade_active_) {
        DWORD el = g.now_ - g.fade_start_;
        int a;
        if (g.fade_dur_ == 0) a = g.fade_to_;
        else {
            double t = (double)el / (double)g.fade_dur_;
            if (t < 0) t = 0;
            if (t > 1) t = 1;
            a = (int)(g.fade_from_ + (g.fade_to_ - g.fade_from_) * t);
        }
        ba = a;
    }
    if (ba > 0) fill_a(s, 0, 0, 480, 270, RGB(0, 0, 0), ba);
    if (g.flash_dur_ > 0) {
        DWORD el = g.now_ - g.flash_start_;
        if (el < g.flash_dur_) {
            int a = (int)(185.0 * (1.0 - (double)el / (double)g.flash_dur_));
            if (a > 0) fill_a(s, 0, 0, 480, 270, RGB(252, 246, 234), a);
        }
    }
}

void OnRender::draw_toast(Game& g, Surface& s) {
    int w = art::text_width(s, g.toast_, FONT_SMALL) + 24;
    if (w > 460) w = 460;
    int x = (480 - w) / 2;
    fill_a(s, x, 4, w, 22, RGB(12, 12, 16), 238);
    frame(s, x, 4, w, 22, RGB(190, 150, 84));
    std::wstring t = clipw(s, g.toast_, FONT_SMALL, w - 16);
    art::draw_text(s, x + (w - art::text_width(s, t, FONT_SMALL)) / 2, 9, t, RGB(248, 224, 168), FONT_SMALL, true);
}

void OnRender::draw_title(Game& g, Surface& s) {
    // 夜空与城市
    vgrad(s, 0, 0, 480, 270, RGB(6, 9, 14), RGB(24, 14, 15));
    for (int i = 0; i < 26; ++i) {
        int x = (i * 97 + 13) % 480, y = 14 + (i * 53) % 90;
        blendpx(s, x, y, RGB(180, 170, 150), 60 + (i * 17) % 70);
    }
    // 远楼
    for (int i = 0; i < 22; ++i) {
        int w = 12 + (i * 7) % 18;
        int h = 30 + (i * 29) % 78;
        int x = i * 23 - 6;
        int y = 238 - h;
        fill_a(s, x, y, w, h, RGB(10, 13, 19), 240);
        for (int wy = y + 6; wy < 234; wy += 9) {
            for (int wx = x + 3; wx < x + w - 3; wx += 7) {
                if (((wx * 7 + wy * 13 + i * 31) % 11) < 3) fill_a(s, wx, wy, 2, 3, RGB(196, 160, 92), 150);
            }
        }
    }
    fill(s, 0, 236, 480, 34, RGB(7, 9, 12));
    // 雨
    for (int i = 0; i < 70; ++i) {
        int x = (i * 43 + (int)(g.now_ / 9)) % 520 - 20;
        int y = (i * 67 + (int)(g.now_ / 4)) % 280 - 10;
        blendpx(s, x, y, RGB(140, 160, 180), 46);
        blendpx(s, x, y + 1, RGB(140, 160, 180), 36);
        blendpx(s, x + 1, y + 2, RGB(140, 160, 180), 26);
    }
    // 左侧旧镜，右侧旧旗
    oldname_art::draw_mirror_frame(s, 28, 46, 92, 122, g.now_);
    {
        // 镜中是此刻的主角：状态每次进入标题随机，只照现在，不映别人。
        // 镜面内沿与 mirror_frame_impl 一致（w=92，框边 8px）。
        const int gx = 28 + 8, gy = 46 + 8, gw = 92 - 16, gh = 122 - 16, pad = 2;
        on_codex_draw_rect(s, gx + pad, gy + pad, gw - pad * 2, gh - pad * 2,
                           "我", g.role_codex("我"), g.role_special("我"), g.title_mirror_emote_, true, false);
    }
    fill(s, 366, 34, 3, 206, RGB(62, 54, 40));
    oldname_art::draw_oldflag(s, 369, 40, 96, 64, g.now_);
    // 标题
    std::string title = "旧名字";
    std::wstring wt = u8_to_w(title);
    int tw = art::text_width(s, wt, FONT_BIG);
    int tx = (480 - tw) / 2;
    art::draw_text(s, tx + 3, 37, wt, RGB(54, 18, 18), FONT_BIG, false);
    art::draw_text(s, tx + 1, 35, wt, RGB(60, 22, 20), FONT_BIG, false);
    art::draw_text(s, tx, 34, wt, RGB(244, 233, 210), FONT_BIG, true);
    fill(s, 172, 92, 136, 1, RGB(150, 44, 36));
    fill(s, 200, 94, 80, 1, RGB(196, 160, 92));

    static const char* items[ON_TITLE_COUNT] = {"开始游戏", "继续游戏", "读档", "章节", "结局", "设置", "说明", "退出"};
    for (int i = 0; i < ON_TITLE_COUNT; ++i) {
        int y = ON_TITLE_Y + i * ON_TITLE_STEP;
        bool dis = (i == 1 && !g.has_continue_);
        bool sel = (g.title_sel_ == i);
        DWORD col = dis ? RGB(84, 82, 78) : (sel ? RGB(255, 226, 168) : RGB(206, 197, 178));
        std::wstring it = u8_to_w(items[i]);
        int w = art::text_width(s, it, FONT_SMALL);
        int x = 240 - w / 2;
        if (sel && !dis) {
            fill(s, x - 16, y + 4, 6, 6, RGB(196, 66, 52));
            fill(s, x - 14, y + 2, 2, 10, RGB(240, 208, 140));
            fill(s, 240 - 64, y + 16, 128, 1, RGB(92, 54, 40));
        }
        art::draw_text(s, x, y, it, col, FONT_SMALL, true);
    }
}

void OnRender::draw_disclaimer(Game& g, Surface& s) {
    fill(s, 0, 0, 480, 270, RGB(0, 0, 0));
    OnTextLayout lay;
    on_layout_build(s, g.disc_text_, FONT_SMALL, 380, 10, lay);
    int n = (int)lay.lines.size();
    int total = n * 24;
    int y0 = (270 - total) / 2 - 12;
    for (int i = 0; i < n; ++i) {
        int w = art::text_width(s, lay.lines[i], FONT_SMALL);
        art::draw_text(s, (480 - w) / 2, y0 + i * 24, lay.lines[i], RGB(238, 232, 218), FONT_SMALL, true);
    }
    fill(s, 220, y0 + total + 10, 40, 1, RGB(90, 82, 68));
}

void OnRender::draw_chapter(Game& g, Surface& s) {
    fill(s, 0, 0, 480, 270, RGB(0, 0, 0));
    if (!g.chapter_number_.empty()) text_center(s, 240, 74, g.chapter_number_, RGB(196, 160, 96), FONT_SMALL, true);
    {
        OnTextLayout lay;
        on_layout_build(s, u8_to_w(g.chapter_title_), FONT_TITLE, 400, 2, lay);
        int n = (int)lay.lines.size();
        int y0 = 98;
        for (int i = 0; i < n; ++i) {
            int w = art::text_width(s, lay.lines[i], FONT_TITLE);
            art::draw_text(s, (480 - w) / 2, y0 + i * 28, lay.lines[i], RGB(242, 234, 216), FONT_TITLE, true);
        }
        if (n <= 1) {
            fill(s, 182, 136, 116, 1, RGB(120, 54, 42));
            fill(s, 206, 138, 68, 1, RGB(190, 154, 92));
            text_center(s, 240, 150, g.time_label_, RGB(140, 132, 116), FONT_TINY, false);
        }
    }
}

void OnRender::draw_epigraph(Game& g, Surface& s) {
    if (g.gunquote_) { draw_gunquote(g, s); return; }
    fill(s, 0, 0, 480, 270, RGB(0, 0, 0));
    if (!g.chapter_number_.empty()) {
        std::string top = g.chapter_number_ + "  " + g.chapter_title_;
        {
            std::wstring ct = clip8(s, top, FONT_TINY, 430);
            int cw = art::text_width(s, ct, FONT_TINY);
            art::draw_text(s, 240 - cw / 2, 22, ct, RGB(110, 104, 92), FONT_TINY, false);
        }
    }
    OnTextLayout lay;
    on_layout_build(s, g.epigraph_quote_, FONT_SMALL, 396, 8, lay);
    int n = (int)lay.lines.size();
    int lineh = 21;
    int total = n * lineh;
    int y0 = 88 - total / 2;
    if (y0 < 44) y0 = 44;
    for (int i = 0; i < n; ++i) {
        int w = art::text_width(s, lay.lines[i], FONT_SMALL);
        art::draw_text(s, (480 - w) / 2, y0 + i * lineh, lay.lines[i], RGB(238, 232, 218), FONT_SMALL, true);
    }
    int sy = y0 + total + 18;
    if (sy > 196) sy = 196;
    if (!g.epigraph_source_.empty()) {
        std::wstring src = clipw(s, g.epigraph_source_, FONT_TINY, 380);
        int w = art::text_width(s, src, FONT_TINY);
        art::draw_text(s, 420 - w, sy, src, RGB(184, 166, 132), FONT_TINY, true);
    }
    fill(s, 220, 222, 40, 1, RGB(80, 74, 62));
}

// 白底黑字的枪声题记：黑字居中，出处右下，深红血迹只落边角。
void OnRender::draw_gunquote(Game& g, Surface& s) {
    gq_paper(s);
    gq_blood(s);

    FontId font = g.epigraph_font_;
    const OnTextLayout& lay = g.epigraph_layout_;
    int pages = lay.pages();
    int page = g.gunquote_page_;
    if (page < 0) page = 0;
    if (pages > 0 && page >= pages) page = pages - 1;
    int lineh = (font == FONT_SMALL) ? 26 : 20;
    int top = 46, bottom = 206;
    if (pages > 0) {
        int n = lay.page_count[page];
        int total = (n - 1) * lineh;
        int y0 = top + (bottom - top - total) / 2 - 4;
        int first = lay.page_first[page];
        for (int i = 0; i < n; ++i) {
            const std::wstring& ln = lay.lines[first + i];
            int w = art::text_width(s, ln, font);
            int x = (480 - w) / 2;
            if (x < 26) x = 26;
            art::draw_text(s, x, y0 + i * lineh, ln, RGB(22, 20, 18), font, false);
        }
    }

    if (!g.epigraph_source_.empty()) {
        std::wstring src = clipw(s, g.epigraph_source_, FONT_TINY, 390);
        int w = art::text_width(s, src, FONT_TINY);
        int sx = 446 - w, sy = 230;
        fill(s, 446 - 26, sy - 6, 26, 1, RGB(132, 36, 30));
        art::draw_text(s, sx, sy, src, RGB(58, 44, 38), FONT_TINY, false);
    }
    if (pages > 1) {
        char b[32];
        sprintf(b, "%d / %d", page + 1, pages);
        text8(s, 58, 250, b, RGB(126, 106, 92), FONT_TINY, false);
    }
}

void OnRender::draw_ending_card(Game& g, Surface& s) {
    fill(s, 0, 0, 480, 270, RGB(0, 0, 0));
    std::string kind = (g.ending_kind_ == 1) ? "分支结局" : "主要结局";
    text_center(s, 240, 82, kind, RGB(196, 160, 96), FONT_SMALL, true);
    {
        OnTextLayout lay;
        on_layout_build(s, u8_to_w(g.ending_title_), FONT_TITLE, 400, 2, lay);
        int n = (int)lay.lines.size();
        for (int i = 0; i < n; ++i) {
            int w = art::text_width(s, lay.lines[i], FONT_TITLE);
            art::draw_text(s, (480 - w) / 2, 110 + i * 28, lay.lines[i], RGB(244, 236, 218), FONT_TITLE, true);
        }
    }
    fill(s, 190, 158, 100, 1, g.ending_kind_ == 1 ? RGB(110, 50, 42) : RGB(176, 140, 76));
}

void OnRender::draw_story(Game& g, Surface& s) {
    std::string key = g.bg_.empty() ? "BG00" : g.bg_;
    oldname_art::draw_bg(s, key, g.now_);
    // 立绘
    for (size_t i = 0; i < g.cast_.size(); ++i) {
        const Game::CastMember& m = g.cast_[i];
        int x = (m.pos == "left") ? 40 : (m.pos == "right" ? 312 : 176);
        bool dim = !g.speaker_.empty() && g.speaker_ != m.role;
        std::string em = m.emote;
        if (em.empty()) {
            const OnChar* c = g.find_char(m.role);
            if (c && !c->exprs.empty()) em = c->exprs[0];
        }
        on_codex_draw(s, x, 70, m.role, g.role_codex(m.role), g.role_special(m.role), em, false, dim);
    }
    // 镜中主角
    if (!g.mirror_role_.empty()) {
        bool blood_mirror = (g.mirror_emote_ == "血污");
        std::string em = blood_mirror ? "疲惫" : g.mirror_emote_;
        oldname_art::draw_mirror_frame(s, 158, 34, 164, 184, g.now_);
        on_codex_draw(s, 176, 46, "我", g.role_codex("我"), g.role_special("我"), em, true, false);
        if (blood_mirror) {
            // 在原立绘上叠血渍，不重画人物。
            on_codex_blood_overlay(s, 176, 46, "我", g.role_codex("我"), g.role_special("我"), "疲惫", true);
        }
    }
    if (!g.anim_.empty() && g.now_ - g.anim_start_ < g.anim_dur_) draw_anim(g, s);
    if (g.upper_.active && !g.upper_.text.empty()) draw_upper(g, s);
    if (g.lower_.active && !g.lower_.text.empty()) draw_lower(g, s);
}

void OnRender::draw_upper(Game& g, Surface& s) {
    const OnTextLayout& lay = g.upper_.layout;
    int p = g.upper_.page;
    if (p < 0 || p >= lay.pages()) return;
    int n = lay.page_count[p];
    int x = 8, y = 4, w = 464;
    int h = n * 14 + 14;
    fill_a(s, x, y, w, h, RGB(7, 14, 24), 210);
    frame(s, x, y, w, h, RGB(54, 72, 94));
    fill(s, x, y, 2, h, RGB(198, 160, 96));
    text8(s, x + 9, y + 5, "想", RGB(214, 176, 104), FONT_SMALL, true);
    int reveal = g.active_upper_ ? g.cur_reveal() : -1;
    draw_page(s, lay, p, x + 30, y + 6, 14, reveal, RGB(244, 236, 220), FONT_SMALL);
}

void OnRender::draw_lower(Game& g, Surface& s) {
    std::string kind = g.lower_kind_.empty() ? "narr" : g.lower_kind_;
    int reveal = g.active_upper_ ? -1 : g.cur_reveal();
    std::string nm = (kind == "say") ? g.display_name(g.lower_speaker_) : "";
    if (kind == "narr" || kind == "say" || kind == "think") {
        int bx = 12, by = 182, bw = 456, bh = 86;
        fill_a(s, bx, by, bw, bh, RGB(8, 10, 15), 218);
        frame(s, bx, by, bw, bh, RGB(68, 60, 48));
        fill(s, bx + 1, by + 1, bw - 2, 1, RGB(128, 108, 76));
        int ty;
        if (!nm.empty()) {
            fill(s, 26, by + 7, 3, 11, g.lower_color_);
            art::draw_text(s, 34, by + 5, clip8(s, nm, FONT_SMALL, 200), g.lower_color_, FONT_SMALL, true);
            ty = by + 22;
        } else {
            ty = by + 8;
        }
        // @time 角落标识
        if (!g.time_label_.empty()) {
            int tw = tw8(s, g.time_label_, FONT_TINY);
            text8(s, bx + bw - 10 - tw, by + 6, g.time_label_, RGB(138, 130, 112), FONT_TINY, false);
        }
        draw_page(s, g.lower_.layout, g.lower_.page, 26, ty, 16, reveal, g.lower_color_, FONT_SMALL);
        return;
    }
    // 手机 / 电视 / 公共屏 / 广播：不同边框、底色、图标、频道色
    int bx = 28, by = 178, bw = 424, bh = 92;
    DWORD edge = RGB(44, 143, 122), bgc = RGB(6, 20, 20), textc = RGB(210, 240, 230);
    std::string label = "手机";
    int tx = 52, maxw = 380, ty = by + 24;
    if (kind == "phone") {
        edge = RGB(52, 150, 128); bgc = RGB(5, 21, 20); textc = RGB(212, 240, 230); label = "手机";
        bx = 28; by = 178; bw = 424; bh = 92; tx = 52; maxw = 380; ty = by + 24;
        fill_a(s, bx, by, bw, bh, bgc, 228);
        frame(s, bx, by, bw, bh, edge);
        frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(24, 74, 66));
        // 手机图标
        frame(s, 40, by + 5, 10, 15, RGB(143, 214, 194));
        fill(s, 42, by + 7, 6, 9, RGB(60, 150, 132));
        fill(s, 43, by + 17, 4, 1, RGB(143, 214, 194));
        text8(s, 58, by + 5, label, RGB(143, 214, 194), FONT_SMALL, true);
    } else if (kind == "tv") {
        edge = RGB(74, 106, 152); bgc = RGB(8, 15, 28); textc = RGB(216, 231, 248); label = "电视";
        fill_a(s, bx, by, bw, bh, bgc, 230);
        frame(s, bx, by, bw, bh, edge);
        frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(32, 48, 72));
        // 电视图标 + 天线
        frame(s, 40, by + 8, 15, 10, RGB(169, 200, 232));
        fill(s, 43, by + 11, 9, 4, RGB(90, 124, 164));
        hline(s, 43, by + 8, 1, RGB(169, 200, 232));
        hline(s, 48, by + 5, 1, RGB(169, 200, 232));
        vline(s, 43, by + 5, 3, RGB(169, 200, 232));
        vline(s, 48, by + 4, 4, RGB(169, 200, 232));
        text8(s, 62, by + 5, label, RGB(169, 200, 232), FONT_SMALL, true);
        for (int yy = by + 22; yy < by + bh - 4; yy += 3) fill_a(s, bx + 4, yy, bw - 8, 1, RGB(30, 46, 70), 60);
    } else if (kind == "screen") {
        edge = RGB(62, 112, 168); bgc = RGB(6, 15, 24); textc = RGB(216, 231, 248); label = "公共屏";
        bx = 18; by = 174; bw = 444; bh = 96; maxw = 396; tx = 42; ty = by + 25;
        fill_a(s, bx, by, bw, bh, bgc, 232);
        frame(s, bx, by, bw, bh, edge);
        frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(24, 42, 62));
        fill(s, 30, by + 7, 18, 11, RGB(40, 80, 118));
        frame(s, 30, by + 7, 18, 11, RGB(169, 200, 232));
        for (int k = 0; k < 3; ++k) vline(s, 34 + k * 5, by + 10, 5, RGB(169, 200, 232));
        text8(s, 54, by + 5, label, RGB(169, 200, 232), FONT_SMALL, true);
        for (int yy = by + 24; yy < by + bh - 2; yy += 4) fill_a(s, bx + 4, yy, bw - 8, 1, RGB(26, 46, 72), 55);
    } else {  // radio
        edge = RGB(112, 114, 118); bgc = RGB(20, 21, 23); textc = RGB(230, 230, 226); label = "广播";
        bx = 40; by = 182; bw = 400; bh = 84; maxw = 360; tx = 58; ty = by + 24;
        fill_a(s, bx, by, bw, bh, bgc, 232);
        frame(s, bx, by, bw, bh, edge);
        frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(50, 52, 56));
        // 声波条
        for (int k = 0; k < 5; ++k) {
            int hh = 4 + ((k * 5 + (int)(g.now_ / 160)) % 5) * 2;
            vline(s, 52 + k * 4, by + 10 - hh / 2, hh, RGB(196, 196, 196));
        }
        text8(s, 78, by + 5, label, RGB(196, 196, 196), FONT_SMALL, true);
    }
    // 频道名 + 联系人
    if (kind != "radio") {
        if (kind == "phone") {
            int lw = tw8(s, label, FONT_SMALL);
            std::wstring cnm = clipw(s, u8_to_w(g.display_name(g.lower_speaker_)), FONT_SMALL, 220);
            if (!cnm.empty()) art::draw_text(s, 58 + lw + 10, by + 5, cnm, RGB(240, 248, 244), FONT_SMALL, true);
        } else if (kind == "tv") {
            int lw = tw8(s, label, FONT_SMALL);
            std::wstring cnm = clipw(s, u8_to_w(g.display_name(g.lower_speaker_)), FONT_SMALL, 220);
            if (!cnm.empty()) art::draw_text(s, 62 + lw + 10, by + 5, cnm, RGB(236, 242, 250), FONT_SMALL, true);
        } else {
            int lw = tw8(s, label, FONT_SMALL);
            std::wstring cnm = clipw(s, u8_to_w(g.display_name(g.lower_speaker_)), FONT_SMALL, 220);
            if (!cnm.empty()) art::draw_text(s, 54 + lw + 10, by + 5, cnm, RGB(236, 242, 250), FONT_SMALL, true);
        }
    } else {
        int lw = tw8(s, label, FONT_SMALL);
        std::wstring cnm = clipw(s, u8_to_w(g.display_name(g.lower_speaker_)), FONT_SMALL, 200);
        if (!cnm.empty()) art::draw_text(s, 78 + lw + 10, by + 5, cnm, RGB(232, 232, 228), FONT_SMALL, true);
    }
    if (!g.time_label_.empty()) {
        int tw = tw8(s, g.time_label_, FONT_TINY);
        text8(s, bx + bw - 10 - tw, by + 6, g.time_label_, RGB(138, 130, 112), FONT_TINY, false);
    }
    draw_page(s, g.lower_.layout, g.lower_.page, tx, ty, 16, reveal, textc, FONT_SMALL);
}

// ===================== 动画覆盖层 =====================
void OnRender::draw_anim(Game& g, Surface& s) {
    std::string k = g.anim_;
    DWORD el = g.now_ - g.anim_start_;
    DWORD dur = g.anim_dur_ ? g.anim_dur_ : 1500;
    if (dur < 1) dur = 1;
    double t = (double)el / (double)dur;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    int a = (int)(255.0 * (t < 0.15 ? t / 0.15 : (t > 0.85 ? (1.0 - t) / 0.15 : 1.0)));
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    if (k == "A01") {
        // 雨中的临镜市
        fill_a(s, 0, 0, 480, 270, RGB(26, 40, 62), 70 * a / 255);
        for (int i = 0; i < 90; ++i) {
            int x = (i * 53 + (int)(el * 1.3)) % 500 - 10;
            int y = (i * 71 + (int)(el * 3.4)) % 290 - 10;
            blendpx(s, x, y, RGB(170, 196, 220), 120 * a / 255);
            blendpx(s, x, y + 1, RGB(170, 196, 220), 90 * a / 255);
            blendpx(s, x - 1, y + 2, RGB(170, 196, 220), 60 * a / 255);
        }
        for (int i = 0; i < 14; ++i) fill_a(s, 20 + i * 33, 60 + (i * 17) % 40, 4, 4, RGB(220, 176, 92), a);
    } else if (k == "A02") {
        // 镜面：冷色扫描、横向错位条、裂纹
        fill_a(s, 0, 0, 480, 270, RGB(18, 34, 52), 60 * a / 255);
        for (int i = 0; i < 8; ++i) {
            int y = 24 + i * 28 + (int)(sin(el * 0.006 + i) * 6);
            int w = 60 + (i * 47) % 200;
            fill_a(s, (i & 1) ? 0 : 480 - w, y, w, 3, RGB(150, 200, 230), 80 * a / 255);
        }
        // 镜框区域高光
        frame(s, 162, 38, 156, 176, RGB(170, 196, 214));
        hline(s, 176, 46, 128, RGB(190, 214, 230));
        // 裂纹
        for (int i = 0; i < 5; ++i) {
            int x0 = 240, y0 = 96 + i * 6;
            int x1 = 240 + (i - 2) * 22, y1 = 130 + i * 8;
            for (int q = 0; q <= 20; ++q) blendpx(s, x0 + (x1 - x0) * q / 20, y0 + (y1 - y0) * q / 20, RGB(220, 236, 244), 130 * a / 255);
        }
    } else if (k == "A03") {
        // 旧试卷与教室闪回：暖色、闪白、粉笔灰
        fill_a(s, 0, 0, 480, 270, RGB(120, 92, 52), 56 * a / 255 + (int)(28 * a / 255 * sin(el * 0.02)));
        for (int i = 0; i < 28; ++i) {
            int x = (i * 61 + (int)(el / 7)) % 480;
            int y = 30 + (i * 37 + (int)(el / 12)) % 210;
            blendpx(s, x, y, RGB(250, 240, 210), 140 * a / 255);
        }
        for (int i = 0; i < 6; ++i) fill_a(s, 90, 60 + i * 22, 300 - i * 18, 1, RGB(70, 54, 34), 110 * a / 255);
        fill_a(s, 120, 48, 60, 8, RGB(250, 248, 236), 110 * a / 255);
    } else if (k == "A04") {
        // 红榜张贴
        fill_a(s, 86, 44, 308, 150, RGB(112, 22, 20), 200 * a / 255);
        frame(s, 86, 44, 308, 150, RGB(210, 180, 140));
        text_center(s, 240, 56, "红榜", RGB(244, 228, 190), FONT_TITLE, true);
        for (int i = 0; i < 6; ++i) {
            int w = 200 - (i * 17) % 60;
            fill_a(s, 104 + (i % 2) * 46, 96 + i * 15, w, 3, RGB(238, 214, 180), 160 * a / 255);
            fill_a(s, 104 + (i % 2) * 46 + w + 16, 96 + i * 15, 24, 3, RGB(238, 214, 180), 130 * a / 255);
        }
    } else if (k == "A05") {
        // 牧场的新生：简笔卡通
        fill_a(s, 0, 150, 480, 90, RGB(52, 96, 54), 200 * a / 255);
        fill_a(s, 300, 70, 120, 90, RGB(130, 40, 34), 210 * a / 255);
        fill(s, 300, 70, 120, 14, RGB(84, 26, 22));
        fill_a(s, 348, 122, 26, 38, RGB(30, 20, 18), 210 * a / 255);
        for (int i = 0; i < 16; ++i) fill_a(s, 20 + i * 28, 196, 4, 26, RGB(170, 140, 92), 180 * a / 255);
        fill_a(s, 16, 198, 448, 3, RGB(170, 140, 92), 180 * a / 255);
        for (int i = 0; i < 7; ++i) {
            int x = 50 + i * 52, y = 176 - (i % 2) * 8 + (int)(sin(el * 0.006 + i) * 2);
            disc(s, x, y, 11, RGB(240, 236, 224), 230 * a / 255);
            disc(s, x + 12, y - 6, 6, RGB(54, 48, 42), 230 * a / 255);
            fill_a(s, x - 8, y + 10, 3, 10, RGB(40, 36, 30), 220 * a / 255);
            fill_a(s, x + 5, y + 10, 3, 10, RGB(40, 36, 30), 220 * a / 255);
        }
        text_center(s, 240, 124, "牧场的新规矩", RGB(250, 236, 190), FONT_SMALL, true);
    } else if (k == "A06") {
        // 工厂流水线
        fill_a(s, 0, 204, 480, 14, RGB(40, 44, 52), 230 * a / 255);
        for (int i = 0; i < 16; ++i) fill_a(s, (i * 30 + (int)(el / 18)) % 480, 206, 14, 3, RGB(150, 140, 100), 200 * a / 255);
        for (int i = 0; i < 6; ++i) {
            int x = (i * 92 + (int)(el / 7)) % 520 - 30;
            fill_a(s, x, 184, 26, 20, RGB(120, 96, 62), 220 * a / 255);
            frame(s, x, 184, 26, 20, RGB(210, 180, 120));
        }
        for (int i = 0; i < 2; ++i) {
            int cx = 120 + i * 240, cy = 120;
            disc(s, cx, cy, 34, RGB(58, 60, 66), 200 * a / 255);
            disc(s, cx, cy, 22, RGB(90, 92, 100), 220 * a / 255);
            for (int q = 0; q < 8; ++q) {
                double ang = el * 0.003 + q * 0.785;
                fill_a(s, cx + (int)(cos(ang) * 30) - 2, cy + (int)(sin(ang) * 30) - 2, 4, 4, RGB(170, 160, 120), 220 * a / 255);
            }
        }
        fill_a(s, 372, 84, 8, 8, RGB(220, 70, 50), 150 + 100 * (int)(sin(el * 0.02) > 0 ? 1 : 0));
    } else if (k == "A07") {
        // 夜班公交车窗
        fill_a(s, 0, 0, 480, 270, RGB(8, 14, 24), 120 * a / 255);
        for (int i = 0; i < 3; ++i) {
            int x = 34 + i * 142, y = 46, w = 126, h = 118;
            fill_a(s, x, y, w, h, RGB(14, 24, 38), 220 * a / 255);
            frame(s, x, y, w, h, RGB(150, 142, 120));
            for (int q = 0; q < 5; ++q) {
                int lx = x + 4 + ((q * 37 + (int)(el / 6)) % (w - 20));
                fill_a(s, lx, y + 20 + q * 18, 16, 3, q % 2 ? RGB(230, 190, 100) : RGB(120, 160, 210), 150 * a / 255);
            }
        }
        for (int i = 0; i < 40; ++i) {
            int x = (i * 59 + (int)(el / 5)) % 480, y = (i * 31 + (int)(el / 2)) % 270;
            blendpx(s, x, y, RGB(170, 190, 220), 70 * a / 255);
        }
    } else if (k == "A08") {
        // 玻璃电梯
        fill_a(s, 150, 0, 180, 270, RGB(30, 52, 78), 120 * a / 255);
        for (int i = 0; i < 8; ++i) {
            int x = 40 + i * 58;
            int hh = 50 + (i * 37) % 100;
            int y = ((i * 31 + (int)(el / 9)) % 180) + 40;
            fill_a(s, x, y, 24, hh, RGB(160, 190, 220), 50 * a / 255);
        }
        for (int i = 0; i < 5; ++i) {
            int y = 60 + i * 36 + (int)(el / 4) % 36;
            fill_a(s, 160, y, 160, 2, RGB(190, 214, 234), 120 * a / 255);
        }
        frame(s, 150, 20, 180, 236, RGB(190, 208, 220));
        vline(s, 240, 20, 236, RGB(190, 208, 220));
        text_center(s, 240, 126, "↑", RGB(220, 230, 240), FONT_TITLE, true);
    } else if (k == "A09") {
        // 路演数据
        fill_a(s, 54, 40, 372, 190, RGB(10, 14, 22), 216 * a / 255);
        frame(s, 54, 40, 372, 190, RGB(150, 130, 90));
        text_center(s, 240, 52, "估值", RGB(232, 208, 150), FONT_SMALL, true);
        for (int i = 0; i < 7; ++i) {
            int hh = 20 + (i * 23 + (int)(el / 14)) % 90;
            fill_a(s, 90 + i * 44, 200 - hh, 26, hh, i % 3 == 0 ? RGB(196, 160, 92) : RGB(110, 130, 150), 210 * a / 255);
        }
        fill_a(s, 330, 70, 64, 3, RGB(210, 180, 120), 200 * a / 255);
        fill_a(s, 330, 82, 48, 3, RGB(210, 180, 120), 160 * a / 255);
    } else if (k == "A10") {
        // 选举席位环形
        fill_a(s, 100, 26, 280, 210, RGB(8, 12, 20), 210 * a / 255);
        for (int i = 0; i < 300; ++i) {
            double ang = i * 0.02094 + el * 0.0008;
            int x = 240 + (int)(cos(ang) * 92);
            int y = 128 + (int)(sin(ang) * 92);
            int grp = i * 10 / 300;
            DWORD c = (grp == 0) ? RGB(196, 66, 52) : (grp == 1 ? RGB(90, 130, 190) : (grp == 2 ? RGB(190, 160, 90) : RGB(120, 120, 126)));
            int lit = ((i * 7 + (int)(el / 90)) % 10) < 6;
            if (lit) fill_a(s, x, y, 2, 2, c, 230 * a / 255);
        }
        text_center(s, 240, 122, "300", RGB(238, 230, 210), FONT_TITLE, true);
    } else if (k == "A11") {
        // 公共屏新闻/广告
        fill_a(s, 90, 40, 300, 180, RGB(6, 10, 16), 236 * a / 255);
        frame(s, 90, 40, 300, 180, RGB(170, 160, 142));
        bool news = ((el / 900) % 2) == 0;
        text_center(s, 240, 52, news ? "新闻" : "广告", RGB(210, 226, 246), FONT_SMALL, true);
        if (news) {
            for (int i = 0; i < 5; ++i) fill_a(s, 112, 86 + i * 18, 240 - (i * 29) % 80, 3, RGB(190, 208, 228), 170 * a / 255);
            disc(s, 350, 74, 10, RGB(200, 160, 120), 220 * a / 255);
        } else {
            static const DWORD bars[7] = {RGB(210, 200, 190), RGB(210, 200, 60), RGB(60, 200, 200), RGB(60, 190, 70), RGB(200, 60, 200), RGB(200, 60, 60), RGB(60, 70, 200)};
            for (int i = 0; i < 7; ++i) fill_a(s, 110 + i * 36, 86, 34, 86, bars[i], 190 * a / 255);
        }
        for (int yy = 42; yy < 218; yy += 3) fill_a(s, 92, yy, 296, 1, RGB(0, 0, 0), 40 * a / 255);
        for (int i = 0; i < 40; ++i) {
            int x = 92 + (int)((i * 73 + el * 0.21) / 1) % 296;
            int y = 42 + (i * 41 + (int)(el * 0.13)) % 176;
            blendpx(s, x, y, RGB(240, 240, 240), 120 * a / 255);
        }
    } else if (k == "A12") {
        // 静默钟与安悦片
        fill_a(s, 0, 0, 480, 270, RGB(16, 16, 20), 110 * a / 255);
        disc(s, 240, 118, 78, RGB(48, 42, 32), 200 * a / 255);
        disc(s, 240, 118, 68, RGB(118, 102, 70), 230 * a / 255);
        disc(s, 240, 118, 60, RGB(30, 28, 24), 240 * a / 255);
        for (int i = 0; i < 90; ++i) {
            double ang = i * 0.069813;
            int r0 = 54, r1 = (i % 5 == 0) ? 44 : 49;
            int x0 = 240 + (int)(cos(ang) * r0), y0 = 118 + (int)(sin(ang) * r0);
            int x1 = 240 + (int)(cos(ang) * r1), y1 = 118 + (int)(sin(ang) * r1);
            for (int q = 0; q <= 6; ++q) blendpx(s, x0 + (x1 - x0) * q / 6, y0 + (y1 - y0) * q / 6, RGB(190, 170, 120), 200 * a / 255);
        }
        for (int i = 1; i <= 3; ++i) {
            int r = 84 + i * 9 + (int)(el / 20) % 9;
            for (int q = 0; q < 90; ++q) {
                double ang = -1.1 + q * 0.024;
                blendpx(s, 240 + (int)(cos(ang) * r), 118 + (int)(sin(ang) * r), RGB(210, 190, 140), (100 - i * 20) * a / 255);
            }
        }
        fill_a(s, 420, 52, 34, 16, RGB(230, 226, 214), 220 * a / 255);
        fill_a(s, 420, 72, 34, 16, RGB(214, 208, 194), 200 * a / 255);
        text_center(s, 240, 232, "静默钟", RGB(214, 196, 150), FONT_SMALL, true);
    } else if (k == "A13") {
        // 人群与旧旗
        fill_a(s, 0, 0, 480, 270, RGB(46, 12, 12), 60 * a / 255);
        fill(s, 144, 34, 4, 180, RGB(120, 100, 64));
        oldname_art::draw_oldflag(s, 148, 40, 156, 104, g.now_);
        for (int i = 0; i < 13; ++i) {
            int x = 20 + i * 36, y = 204 + (i % 3) * 4 + (int)(sin(el * 0.004 + i) * 2);
            disc(s, x, y, 9, RGB(16, 12, 12), 235 * a / 255);
            fill_a(s, x - 11, y + 8, 22, 46, RGB(16, 12, 12), 235 * a / 255);
        }
        for (int i = 0; i < 4; ++i) {
            int x = (i % 2) ? 460 - i * 8 : 10 + i * 8;
            fill_a(s, x, 80 + i * 26, 8, 8, (i % 2) ? RGB(220, 60, 50) : RGB(80, 140, 220), (120 + 90 * (int)(sin(el * 0.01 + i) > 0)) * a / 255);
        }
    } else if (k == "A14") {
        // 十年转场
        fill_a(s, 0, 0, 480, 270, RGB(0, 0, 0), 235 * a / 255);
        int aa = a * 255 / 255;
        if (t > 0.15 && t < 0.9) {
            text_center(s, 240, 104, "十年后", RGB(240, 230, 208), FONT_TITLE, true);
            fill(s, 214, 138, 52, 1, RGB(140, 50, 40));
            for (int i = 0; i < 12; ++i) fill_a(s, 60 + i * 32, 170 + (i * 13) % 26, 18, 40, RGB(16, 16, 20), 240);
        }
        (void)aa;
    } else if (k == "A15") {
        // 结局：日出、旧旗、城市
        fill_a(s, 0, 120, 480, 150, RGB(110, 52, 32), 90 * a / 255);
        disc(s, 240, 198, 60, RGB(230, 172, 92), 100 * a / 255);
        for (int i = 0; i < 10; ++i) fill_a(s, 40 + i * 44, 190 - (i * 9) % 40, 26, 80, RGB(12, 12, 16), 200 * a / 255);
        oldname_art::draw_oldflag(s, 204, 56, 104, 70, g.now_);
        fill(s, 200, 48, 3, 150, RGB(140, 116, 76));
        for (int i = 0; i < 24; ++i) {
            double ang = 3.14159 + i * 0.13;
            blendpx(s, 240 + (int)(cos(ang) * (110 + (el / 20) % 40)), 198 + (int)(sin(ang) * 70), RGB(240, 200, 140), 70 * a / 255);
        }
    } else if (k == "A16") {
        // 织脑AI历史推演：三格屏幕并列
        fill_a(s, 0, 0, 480, 270, RGB(4, 8, 14), 120 * a / 255);
        const char* labs[3] = {"甲", "乙", "丙"};
        for (int i = 0; i < 3; ++i) {
            int x = 28 + i * 146, y = 44, w = 132, h = 146;
            fill_a(s, x, y, w, h, RGB(10, 18, 28), 232 * a / 255);
            frame(s, x, y, w, h, RGB(130, 160, 190));
            text_center(s, x + w / 2, y + 5, labs[i], RGB(220, 230, 240), FONT_SMALL, true);
            // 每一格里的画面差异：档案、雨、炉火
            if (i == 0) {
                for (int q = 0; q < 4; ++q) fill_a(s, x + 16, y + 34 + q * 18, 100 - q * 12, 3, RGB(190, 180, 150), 170 * a / 255);
                fill_a(s, x + 30, y + 106, 40, 24, RGB(120, 100, 70), 200 * a / 255);
            } else if (i == 1) {
                for (int q = 0; q < 30; ++q) {
                    int rx = x + 8 + (q * 29 + (int)(el / 3)) % (w - 14);
                    int ry = y + 28 + (q * 47 + (int)(el / 2)) % (h - 36);
                    blendpx(s, rx, ry, RGB(170, 196, 220), 150 * a / 255);
                }
                fill_a(s, x + 40, y + 96, 14, 34, RGB(80, 90, 100), 220 * a / 255);
            } else {
                fill_a(s, x + 44, y + 84, 40, 44, RGB(160, 70, 40), 210 * a / 255);
                disc(s, x + 64, y + 92, 16, RGB(230, 150, 70), 200 * a / 255);
                fill_a(s, x + 48, y + 118, 32, 6, RGB(110, 52, 30), 220 * a / 255);
            }
            for (int q = 0; q < 14; ++q) {
                int rx = x + 6 + (q * 43 + (int)(el / 4)) % (w - 12);
                int ry = y + 26 + (q * 31 + (int)(el / 3)) % (h - 30);
                blendpx(s, rx, ry, RGB(230, 236, 244), 130 * a / 255);
            }
        }
        hline(s, 60, 214, 360, RGB(130, 150, 170));
        for (int i = 0; i < 3; ++i) vline(s, 94 + i * 146, 190, 24, RGB(130, 150, 170));
        text_center(s, 240, 226, "织脑AI历史推演", RGB(200, 214, 230), FONT_SMALL, true);
        for (int q = 0; q < 70; ++q) {
            int rx = (q * 71 + (int)(el / 2)) % 480, ry = (q * 37 + (int)(el / 3)) % 270;
            blendpx(s, rx, ry, RGB(240, 240, 240), 100 * a / 255);
        }
    } else {
        fill_a(s, 0, 0, 480, 270, RGB(90, 70, 40), 50 * a / 255);
    }
}

// ===================== 选择 =====================
void OnRender::draw_choice(Game& g, Surface& s) {
    fill_a(s, 0, 0, 480, 270, RGB(3, 4, 7), 150);
    int bx = 34, by = 80, bw = 412, bh = 182;
    fill_a(s, bx, by, bw, bh, RGB(12, 13, 19), 240);
    frame(s, bx, by, bw, bh, RGB(130, 108, 74));
    frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(60, 50, 36));
    fill(s, bx, by, bw, 2, RGB(190, 154, 92));
    OnTextLayout pl;
    on_layout_build(s, g.choice_prompt_, FONT_SMALL, 380, 2, pl);
    int pn = (int)pl.lines.size();
    if (pn > 2) pn = 2;
    for (int i = 0; i < pn; ++i) {
        art::draw_text(s, 52, 90 + i * 15, pl.lines[i], RGB(236, 226, 204), FONT_SMALL, true);
    }
    int n = (int)g.choice_opts_.size();
    if (n > 5) n = 5;
    for (int i = 0; i < n; ++i) {
        int y = 122 + i * 24;
        bool en = i < (int)g.choice_enabled_.size() && g.choice_enabled_[i];
        bool sel = (g.choice_sel_ == i);
        if (sel && en) {
            fill(s, 44, y, 392, 22, RGB(42, 33, 22));
            fill(s, 44, y, 3, 22, RGB(220, 182, 110));
        }
        fill(s, 50, y + 8, 6, 6, en ? (sel ? RGB(240, 208, 140) : RGB(120, 108, 86)) : RGB(54, 52, 48));
        DWORD col = !en ? RGB(98, 95, 88) : (sel ? RGB(255, 232, 174) : RGB(232, 224, 206));
        std::wstring t = clipw(s, g.choice_opts_[i].text, FONT_SMALL, 364);
        art::draw_text(s, 64, y + 5, t, col, FONT_SMALL, true);
    }
}

// ===================== 解谜 =====================
void OnRender::draw_puzzle(Game& g, Surface& s) {
    if (!g.pz_) return;
    fill_a(s, 0, 0, 480, 270, RGB(3, 4, 6), 120);
    int bx = 8, by = 6, bw = 464, bh = 258;
    fill_a(s, bx, by, bw, bh, RGB(11, 14, 20), 246);
    frame(s, bx, by, bw, bh, RGB(120, 94, 58));
    frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(56, 46, 34));
    fill(s, bx, by, bw, 2, RGB(180, 140, 80));
    text8(s, 22, 13, "解谜", RGB(214, 176, 104), FONT_TINY, true);
    text8(s, 58, 12, g.pz_->title, RGB(236, 226, 204), FONT_SMALL, true);
    text_right(s, 462, 14, g.pz_->id, RGB(120, 112, 96), FONT_TINY, false);

    if (g.pz_state_ == 0) {
        // 题面（10px 小字，最多 8 行，约 300 字）
        OnTextLayout pl;
        on_layout_build(s, g.replace_name(g.pz_->prompt), FONT_TINY, 436, 8, pl);
        int pn = (int)pl.lines.size();
        if (pn > 8) pn = 8;
        for (int i = 0; i < pn; ++i)
            art::draw_text(s, 22, 34 + i * 12, pl.lines[i], RGB(226, 220, 204), FONT_TINY, true);
        int n = (int)g.pz_->options.size();
        for (int i = 0; i < n && i < (int)g.pz_row_y_.size(); ++i) {
            int y = g.pz_row_y_[i], hh = g.pz_row_h_[i];
            bool sel = (g.pz_sel_ == i);
            if (sel) {
                fill(s, 20, y, 440, hh, RGB(40, 32, 22));
                fill(s, 20, y, 3, hh, RGB(220, 182, 110));
            }
            char lab[4];
            sprintf(lab, "%c", (char)('A' + i));
            text8(s, 30, y + 3, lab, sel ? RGB(250, 214, 140) : RGB(150, 132, 98), FONT_TINY, true);
            OnTextLayout ol;
            on_layout_build(s, g.replace_name(g.pz_->options[i]), FONT_TINY, 388, 2, ol);
            int on = (int)ol.lines.size();
            if (on > 2) on = 2;
            for (int q = 0; q < on; ++q)
                art::draw_text(s, 52, y + 3 + q * 12, ol.lines[q], sel ? RGB(255, 234, 184) : RGB(226, 220, 204), FONT_TINY, true);
        }
        return;
    }
    // 反馈页：答错 / 答对
    fill_a(s, bx + 2, by + 2, bw - 4, bh - 4, RGB(6, 8, 12), 190);
    int px2 = 46, py2 = 46, pw = 388, ph = 170;
    fill_a(s, px2, py2, pw, ph, RGB(14, 14, 20), 246);
    frame(s, px2, py2, pw, ph, g.pz_state_ == 2 ? RGB(96, 150, 104) : RGB(168, 84, 66));
    fill(s, px2, py2, pw, 2, g.pz_state_ == 2 ? RGB(160, 208, 160) : RGB(214, 120, 96));
    std::string head = g.pz_state_ == 2 ? "答对了" : "答错了";
    text8(s, px2 + 18, py2 + 10, head, g.pz_state_ == 2 ? RGB(180, 224, 160) : RGB(238, 150, 124), FONT_SMALL, true);
    OnTextLayout fl;
    std::wstring body;
    if (g.pz_state_ == 2) {
        body = g.replace_name(g.pz_->success);
    } else {
        body = g.replace_name(g.pz_->failure) + W("\n提示：") + g.replace_name(g.pz_->hint);
    }
    on_layout_build(s, body, FONT_SMALL, 352, 6, fl);
    int fn = (int)fl.lines.size();
    if (fn > 6) fn = 6;
    for (int i = 0; i < fn; ++i) {
        bool hint = g.pz_state_ != 2 && i > 0 && fl.lines[i].size() > 0 && fl.lines[i][0] == L'提';
        DWORD col = (g.pz_state_ == 2) ? RGB(232, 228, 210) : (i == 0 ? RGB(236, 168, 140) : RGB(232, 208, 150));
        art::draw_text(s, px2 + 18, py2 + 34 + i * 16, fl.lines[i], col, FONT_SMALL, true);
        (void)hint;
    }
    if (g.pz_state_ == 2) text_center(s, 240, py2 + ph - 20, "继续", RGB(166, 196, 150), FONT_TINY, false);
    else text_center(s, 240, py2 + ph - 20, "再试一次", RGB(218, 190, 140), FONT_TINY, false);
}

// ===================== 游戏内菜单 =====================
void OnRender::draw_menu(Game& g, Surface& s) {
    std::vector<std::wstring> items;
    g.menu_items(items);
    int bx = 140, by = 32, bw = 200, bh = 202;
    fill_a(s, bx, by, bw, bh, RGB(12, 13, 18), 240);
    frame(s, bx, by, bw, bh, RGB(130, 108, 74));
    frame(s, bx + 1, by + 1, bw - 2, bh - 2, RGB(58, 48, 36));
    fill(s, bx, by, bw, 2, RGB(190, 154, 92));
    text_center(s, 240, by + 7, "菜单", RGB(214, 176, 104), FONT_TINY, false);
    for (int i = 0; i < (int)items.size(); ++i) {
        int y = ON_MENU_Y + i * ON_MENU_STEP;
        bool dis = (i == 1 && !(g.mode_ == MODE_STORY && !g.reading_mode_));
        bool sel = (g.menu_sel_ == i);
        if (sel && !dis) {
            fill(s, 152, y - 3, 176, 21, RGB(42, 33, 22));
            fill(s, 152, y - 3, 2, 21, RGB(220, 182, 110));
        }
        DWORD col = dis ? RGB(88, 86, 80) : (sel ? RGB(255, 232, 174) : RGB(226, 218, 200));
        int w = art::text_width(s, items[i], FONT_SMALL);
        art::draw_text(s, 240 - w / 2, y, items[i], col, FONT_SMALL, true);
    }
}

// ===================== 存档/读档 =====================
void OnRender::draw_grid(Game& g, Surface& s, bool saving) {
    // 编号必须跟随当前界面的页码：保存用 save_page_，读档用 load_page_。
    int page = saving ? g.save_page_ : g.load_page_;
    for (int c = 0; c < 20; ++c) {
        int col = c % 5, row = c / 5;
        int x = ON_GRID_X + col * ON_GRID_DX, y = ON_GRID_Y + row * ON_GRID_DY;
        bool sel = saving ? (g.save_sel_ == c) : (g.load_sel_ == c + 1);
        bool filled = c < (int)g.page_valid_.size() && g.page_valid_[c];
        DWORD fillc = sel ? RGB(40, 32, 22) : RGB(20, 22, 28);
        fill(s, x, y, ON_GRID_W, ON_GRID_H, fillc);
        frame(s, x, y, ON_GRID_W, ON_GRID_H, sel ? RGB(240, 204, 136) : RGB(58, 60, 66));
        if (sel) frame(s, x + 1, y + 1, ON_GRID_W - 2, ON_GRID_H - 2, RGB(120, 96, 56));
        if (!filled) {
            char buf[16];
            sprintf(buf, "%02d", page * 20 + c + 1);
            text8(s, x + 4, y + 3, buf, RGB(82, 80, 76), FONT_TINY, false);
            text_center(s, x + ON_GRID_W / 2, y + 16, "空", RGB(78, 76, 72), FONT_TINY, false);
            continue;
        }
        const OnSave& sv = g.page_saves_[c];
        char num[16];
        sprintf(num, "%02d", page * 20 + c + 1);
        text8(s, x + 4, y + 2, num, RGB(152, 132, 96), FONT_TINY, false);
        // 两行：第一行 序号 + 章节号 + 章节标题（过长用省略号）；
        // 第二行 时间标签 + MM-DD（日期完整显示，不再被截成省略号）。
        // 4 字章节号（第十一章）不加空格才放得下完整短标题；序章保留空格便于阅读。
        std::string title = sv.chapter_number;
        if (title == "序章") title += " ";
        title += sv.chapter_title;
        art::draw_text(s, x + 20, y + 2, clip8(s, title, FONT_TINY, ON_GRID_W - 24), RGB(236, 226, 204), FONT_TINY, true);
        std::string small = sv.time_label;
        if (sv.stamp.size() >= 10) {
            if (!small.empty()) small += " ";
            small += sv.stamp.substr(5, 5);
        }
        art::draw_text(s, x + 4, y + 16, clip8(s, small, FONT_TINY, ON_GRID_W - 8), RGB(120, 114, 100), FONT_TINY, false);
    }
}

void OnRender::draw_save(Game& g, Surface& s) {
    text8(s, 16, 8, "存档", RGB(230, 204, 148), FONT_SMALL, true);
    draw_grid(g, s, true);
    // 翻页按钮
    fill(s, 20, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(22, 24, 30));
    frame(s, 20, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(74, 68, 56));
    text_center(s, 56, ON_PAGE_BTN_Y + 4, "上一页", RGB(198, 188, 166), FONT_TINY, true);
    fill(s, 388, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(22, 24, 30));
    frame(s, 388, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(74, 68, 56));
    text_center(s, 424, ON_PAGE_BTN_Y + 4, "下一页", RGB(198, 188, 166), FONT_TINY, true);
    {
        char buf[40];
        sprintf(buf, "第 %d / 15 页", g.save_page_ + 1);
        text_center(s, 240, ON_PAGE_BTN_Y + 4, buf, RGB(222, 206, 172), FONT_SMALL, true);
    }
    if (g.confirm_slot_ >= 0) {
        fill_a(s, 0, 0, 480, 270, RGB(0, 0, 0), 140);
        fill_a(s, 140, 112, 200, 40, RGB(14, 15, 21), 246);
        frame(s, 140, 112, 200, 40, RGB(210, 168, 100));
        text_center(s, 240, 125, "覆盖这个存档？", RGB(246, 230, 198), FONT_SMALL, true);
    }
}

void OnRender::draw_load(Game& g, Surface& s) {
    text8(s, 16, 8, "读档", RGB(230, 204, 148), FONT_SMALL, true);
    if (!g.load_note_.empty()) text_right(s, 464, 9, w_to_u8(clip8(s, g.load_note_, FONT_TINY, 300)), RGB(236, 206, 140), FONT_TINY, true);
    // 自动存档条
    {
        int x = ON_GRID_X, y = ON_AUTO_Y, w = 5 * ON_GRID_DX - 2, h = ON_AUTO_H;
        bool sel = (g.load_sel_ == 0);
        fill(s, x, y, w, h, sel ? RGB(42, 33, 22) : RGB(20, 22, 28));
        frame(s, x, y, w, h, sel ? RGB(240, 204, 136) : RGB(70, 64, 52));
        if (sel) fill(s, x, y, 3, h, RGB(220, 182, 110));
        text8(s, x + 8, y + 4, "自动存档", sel ? RGB(255, 232, 174) : RGB(226, 218, 200), FONT_TINY, true);
        if (g.auto_valid_) {
            std::string s2 = g.auto_info_.chapter_number + " " + g.auto_info_.chapter_title;
            art::draw_text(s, x + 68, y + 4, clip8(s, s2, FONT_TINY, 250), RGB(214, 204, 184), FONT_TINY, true);
            std::string small = g.auto_info_.time_label;
            if (g.auto_info_.stamp.size() >= 16) {
                if (!small.empty()) small += " ";
                small += g.auto_info_.stamp.substr(5, 11);
            }
            text_right(s, x + w - 10, y + 4, small, RGB(150, 144, 130), FONT_TINY, false);
        } else {
            text8(s, x + 70, y + 4, "空", RGB(92, 90, 84), FONT_TINY, false);
        }
    }
    draw_grid(g, s, false);
    fill(s, 20, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(22, 24, 30));
    frame(s, 20, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(74, 68, 56));
    text_center(s, 56, ON_PAGE_BTN_Y + 4, "上一页", RGB(198, 188, 166), FONT_TINY, true);
    fill(s, 388, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(22, 24, 30));
    frame(s, 388, ON_PAGE_BTN_Y, 72, ON_PAGE_BTN_H, RGB(74, 68, 56));
    text_center(s, 424, ON_PAGE_BTN_Y + 4, "下一页", RGB(198, 188, 166), FONT_TINY, true);
    {
        char buf[40];
        sprintf(buf, "第 %d / 15 页", g.load_page_ + 1);
        text_center(s, 240, ON_PAGE_BTN_Y + 4, buf, RGB(222, 206, 172), FONT_SMALL, true);
    }
}

// ===================== 设置 =====================
void OnRender::draw_settings(Game& g, Surface& s) {
    text8(s, 20, 10, "设置", RGB(230, 204, 148), FONT_SMALL, true);
    int bx = 60, by = 30, bw = 360, bh = 222;
    fill_a(s, bx, by, bw, bh, RGB(12, 13, 19), 236);
    frame(s, bx, by, bw, bh, RGB(120, 100, 68));
    fill(s, bx, by, bw, 2, RGB(184, 146, 86));
    static const char* labels[ON_SETTINGS_COUNT] = {"显示模式", "文字速度", "自动速度", "音乐音量", "音效音量", "抖动", "闪光", "返回"};
    static const char* speed[5] = {"很慢", "慢", "标准", "快", "很快"};
    static const char* aspeed[3] = {"慢", "标准", "快"};
    for (int i = 0; i < ON_SETTINGS_COUNT; ++i) {
        int y = 40 + i * 24;
        bool sel = (g.settings_sel_ == i);
        if (sel) {
            fill(s, 74, y - 4, 332, 22, RGB(42, 33, 22));
            fill(s, 74, y - 4, 3, 22, RGB(220, 182, 110));
        }
        DWORD col = sel ? RGB(255, 232, 174) : RGB(226, 218, 200);
        text8(s, 92, y, labels[i], col, FONT_SMALL, true);
        if (i == SET_BACK) continue;
        std::string val;
        if (i == SET_FULLSCREEN) val = g.set_fullscreen_ ? "全屏" : "窗口";
        else if (i == SET_TEXTSPEED) val = std::to_string(g.set_text_speed_) + "  " + speed[(g.set_text_speed_ - 1 + 5) % 5];
        else if (i == SET_AUTOSPEED) val = aspeed[(g.set_auto_speed_ + 3) % 3];
        else if (i == SET_MUSIC) val = std::to_string(g.set_music_);
        else if (i == SET_SFX) val = std::to_string(g.set_sfx_);
        else if (i == SET_SHAKE) val = g.set_shake_ ? "开" : "关";
        else if (i == SET_FLASH) val = g.set_flash_ ? "开" : "关";
        // 值居中在 x=320 附近，两侧用绘制的三角
        int vw = tw8(s, val, FONT_SMALL);
        text8(s, 320 - vw / 2, y, val, col, FONT_SMALL, true);
        if (i == SET_TEXTSPEED || i == SET_AUTOSPEED || i == SET_MUSIC || i == SET_SFX) {
            int lx = 320 - vw / 2 - 20, rx = 320 + vw / 2 + 14;
            for (int q = 0; q < 4; ++q) {
                vline(s, lx + q, y + 2 + q, 8 - q * 2, sel ? RGB(220, 182, 110) : RGB(126, 118, 102));
                vline(s, rx + 3 - q, y + 2 + q, 8 - q * 2, sel ? RGB(220, 182, 110) : RGB(126, 118, 102));
            }
        }
    }
}

// ===================== 结局统计 =====================
void OnRender::draw_endings(Game& g, Surface& s) {
    text8(s, 16, 6, "结局统计", RGB(230, 204, 148), FONT_SMALL, true);
    {
        char buf[64];
        sprintf(buf, "已点亮 %d / %d", count_unlocked(g), (int)g.data_.endings.size());
        text_right(s, 464, 7, buf, RGB(214, 196, 160), FONT_SMALL, true);
    }
    int mainN = 0;
    for (size_t i = 0; i < g.data_.endings.size(); ++i) if (g.data_.endings[i].kind == "main") ++mainN;
    int total = (int)g.data_.endings.size();
    int mainRows = (mainN + 4) / 5;
    int beRows = (total - mainN + 4) / 5;
    int rows = mainRows + beRows;
    // 13 行（10 主 + 51 BE）时仍按 18px 行距排；更多结局时自动压一点行距，避免越出屏幕。
    int rowStep = 18;
    if (rows > 1) {
        int fit = 230 / (rows - 1);
        if (fit < rowStep) rowStep = fit;
    }
    for (int i = 0; i < total; ++i) {
        int row, col;
        if (i < mainN) { row = i / 5; col = i % 5; }
        else { row = mainRows + (i - mainN) / 5; col = (i - mainN) % 5; }
        int x = 20 + col * 90, y = 28 + row * rowStep;
        bool un = g.unlocked_.count(g.data_.endings[i].id) != 0;
        DWORD c = un ? (g.data_.endings[i].kind == "main" ? RGB(248, 216, 150) : RGB(210, 202, 186)) : RGB(86, 84, 78);
        std::wstring t = un ? u8_to_w(g.data_.endings[i].title) : W("未解锁");
        t = clipw(s, t, FONT_TINY, 88);
        art::draw_text(s, x + 2, y + 3, t, c, FONT_TINY, un);
        if (un) fill(s, x + 2, y + 14, 2, 2, g.data_.endings[i].kind == "main" ? RGB(222, 160, 84) : RGB(140, 130, 112));
    }
}

// ===================== 说明 =====================
static const char* kHelpTitle[ON_HELP_PAGES] = {"内容提示与操作", "存档与结局", "制作与许可", "世界观与说明"};
static const char* kHelpText[ON_HELP_PAGES] = {
    "内容提示\n\n本作含有自杀、暴力、政治迫害等虚构情节，可能引起不适。故事发生在完全架空的完美民主共和国，人物、机构、事件均为虚构。如感不适，请停止游玩。\n\n操作\n\nEnter、空格或鼠标左键推进；A 自动播放；按住 Ctrl 快进；Tab 或 L 回顾；Esc 打开菜单；F11 切换全屏；方向键选择，Enter 确定，数字键可直接选择选项。",
    "存档与章节\n\n手动存档 300 格，分 15 页，每次选择前自动存档一次，BE 触发后回到读档界面。章节可自由选择。直接进入的章节无法存档，可点亮结局。存档位于 %APPDATA%\\OldName\\save（不可写时退到程序目录 save），卸载不会删除。\n\n结局\n\n共 61 个结局，包括 10 个主要结局与 51 个分支结局。主菜单“结局”中已点亮显示标题，未解锁显示“未解锁”；统计跨存档保留。",
    "制作与许可\n\n《旧名字》v0.2.01。剧本、立绘、背景、界面与引擎为本项目原创。立绘与背景由 C++ 代码在运行时绘制，不加载外部图片。字体使用系统宋体 SimSun。配乐录音来源与许可状态见 THIRD_PARTY.md；音效由程序合成。当前录音仅用于内部开发与试听，公开发行前须取得授权或替换。程序为 32 位静态构建，不联网；游戏运行时不写注册表。\n\n使用与反馈\n\n如遇存档或显示问题，可先切换到窗口模式，或改读自动存档。存档文件保留在存档目录，不会因重装程序被删除。",
    "世界观\n\n完美民主共和国，旧称赤旌劳动者共和国。临镜市，铅字巷，铁炉街，蓝杉塔，恒光机电，微光智能，临镜七中。故事从二〇一七年六月的一次统选考开始。\n\n说明\n\n《旧名字》讲述一个关于名字、工牌、铅字与记忆的故事。请留意每一个名字。\n\n免责声明\n\n本故事纯属虚构，与现实中一切人物、团体、事件无关。如有雷同，纯属巧合。"
};

void OnRender::draw_help(Game& g, Surface& s) {
    text8(s, 18, 8, "说明", RGB(230, 204, 148), FONT_SMALL, true);
    char buf[32];
    sprintf(buf, "%d / %d", g.help_page_ + 1, ON_HELP_PAGES);
    text_right(s, 462, 9, buf, RGB(140, 132, 114), FONT_SMALL, true);
    int p = g.help_page_;
    if (p < 0) p = 0;
    if (p >= ON_HELP_PAGES) p = ON_HELP_PAGES - 1;
    fill_a(s, 18, 32, 444, 208, RGB(10, 12, 17), 220);
    frame(s, 18, 32, 444, 208, RGB(80, 70, 54));
    std::string body = std::string(kHelpTitle[p]) + "\n\n" + kHelpText[p];
    OnTextLayout lay;
    on_layout_build(s, u8_to_w(body), FONT_TINY, 412, 14, lay);
    int n = (int)lay.lines.size();
    if (n > 14) n = 14;
    for (int i = 0; i < n; ++i) {
        DWORD c = RGB(212, 206, 192);
        if (i == 0) c = RGB(240, 212, 156);
        art::draw_text(s, 32, 42 + i * 14, lay.lines[i], c, FONT_TINY, true);
    }
    text_center(s, 240, 250, "← → 翻页    Esc 返回", RGB(112, 106, 94), FONT_TINY, false);
}

// ===================== 章节阅读 =====================
void OnRender::draw_chapters(Game& g, Surface& s) {
    text8(s, 18, 8, "章节阅读", RGB(230, 204, 148), FONT_SMALL, true);
    int n = (int)g.data_.chapter_order.size();
    for (int i = 0; i < n && i < 18; ++i) {
        int col = i / 9, row = i % 9;
        int x = 28 + col * 224, y = 38 + row * 23;
        bool sel = (g.chapter_sel_ == i);
        if (sel) {
            fill(s, x - 6, y - 2, 212, 21, RGB(42, 33, 22));
            fill(s, x - 6, y - 2, 3, 21, RGB(220, 182, 110));
        }
        std::string id = g.data_.chapter_order[i];
        std::string label = id;
        std::map<std::string, int>::const_iterator it = g.data_.chapters.find(id);
        if (it != g.data_.chapters.end()) {
            const OnCmd& c = g.data_.cmds[it->second];
            if (c.args.size() > 2) label = c.args[1] + "  " + c.args[2];
            else if (c.args.size() > 1) label = c.args[1];
        }
        art::draw_text(s, x, y, clip8(s, label, FONT_SMALL, 206), sel ? RGB(255, 232, 174) : RGB(224, 216, 198), FONT_SMALL, true);
    }
    text_center(s, 240, 251, "章节可自由选择。直接进入的章节无法存档，可点亮结局。", RGB(168, 158, 138), FONT_TINY, false);
}

// ===================== 结局结果 =====================
void OnRender::draw_ending_result(Game& g, Surface& s) {
    draw_backdrop(s, g.now_);
    // 暖色晨光
    for (int y = 120; y < 270; ++y) fill_a(s, 0, y, 480, 1, RGB(120, 52, 32), (y - 120) / 3);
    oldname_art::draw_oldflag(s, 204, 86, 72, 48, g.now_);
    text_center(s, 240, 32, "主要结局", RGB(214, 176, 104), FONT_TINY, true);
    {
        OnTextLayout lay;
        on_layout_build(s, u8_to_w(g.ending_title_), FONT_TITLE, 400, 2, lay);
        int n = (int)lay.lines.size();
        for (int i = 0; i < n; ++i) {
            int w = art::text_width(s, lay.lines[i], FONT_TITLE);
            art::draw_text(s, (480 - w) / 2, 46 + i * 28, lay.lines[i], RGB(248, 238, 216), FONT_TITLE, true);
        }
    }
    {
        char buf[64];
        sprintf(buf, "已点亮 %d / %d", count_unlocked(g), (int)g.data_.endings.size());
        text_center(s, 240, 148, buf, RGB(230, 214, 180), FONT_SMALL, true);
    }
    for (int i = 0; i < 2; ++i) {
        int x = i == 0 ? 96 : 258, y = 186, w = 126, h = 32;
        bool sel = (g.ending_result_sel_ == i);
        fill(s, x, y, w, h, sel ? RGB(48, 36, 22) : RGB(16, 16, 22));
        frame(s, x, y, w, h, sel ? RGB(244, 208, 140) : RGB(90, 78, 58));
        if (sel) fill(s, x, y, 3, h, RGB(220, 182, 110));
        text_center(s, x + w / 2, y + 10, i == 0 ? "回到标题" : "结局统计", sel ? RGB(255, 236, 184) : RGB(214, 204, 186), FONT_SMALL, true);
    }
}

// ===================== 回顾 =====================
void OnRender::draw_backlog(Game& g, Surface& s) {
    text8(s, 20, 10, "回顾", RGB(230, 204, 148), FONT_SMALL, true);
    fill_a(s, 14, 34, 452, 222, RGB(8, 10, 14), 220);
    frame(s, 14, 34, 452, 222, RGB(78, 68, 54));
    std::vector<std::wstring> lines;
    std::vector<DWORD> cols;
    for (size_t i = 0; i < g.backlog_.size(); ++i) {
        const Game::BacklogItem& it = g.backlog_[i];
        std::wstring full;
        if (!it.name.empty()) full = it.name + L"  " + it.text;
        else full = it.text;
        OnTextLayout lay;
        on_layout_build(s, full, FONT_TINY, 420, 3, lay);
        for (size_t k = 0; k < lay.lines.size(); ++k) { lines.push_back(lay.lines[k]); cols.push_back(it.color); }
        lines.push_back(L""); cols.push_back(0);
    }
    int total = (int)lines.size();
    int visible = 15;
    int start = total - visible - g.backlog_scroll_;
    if (start < 0) start = 0;
    int y = 42;
    for (int i = start; i < total && i < start + visible; ++i) {
        if (!lines[i].empty()) art::draw_text(s, 28, y, lines[i], cols[i] ? cols[i] : RGB(220, 214, 200), FONT_TINY, true);
        y += 14;
    }
    if (total == 0) text_center(s, 240, 130, "还没有可回顾的台词。", RGB(140, 134, 120), FONT_SMALL, false);
}

// ===================== 错误 =====================
void OnRender::draw_error(Game& g, Surface& s) {
    fill(s, 0, 0, 480, 270, RGB(6, 7, 10));
    text_center(s, 240, 64, "旧名字", RGB(230, 204, 148), FONT_TITLE, true);
    text_center(s, 240, 104, "无法开始或继续", RGB(236, 220, 196), FONT_SMALL, true);
    OnTextLayout lay;
    std::string msg = g.error_msg_.empty() ? "找不到游戏数据。" : g.error_msg_;
    on_layout_build(s, u8_to_w(msg), FONT_SMALL, 380, 5, lay);
    int n = (int)lay.lines.size();
    if (n > 5) n = 5;
    for (int i = 0; i < n; ++i) {
        int w = art::text_width(s, lay.lines[i], FONT_SMALL);
        art::draw_text(s, (480 - w) / 2, 136 + i * 18, lay.lines[i], RGB(206, 198, 182), FONT_SMALL, true);
    }
    text_center(s, 240, 224, "请确认 OldName.exe 同目录存在 data 文件夹与 story.rt。", RGB(160, 152, 136), FONT_TINY, false);
    text_center(s, 240, 246, "Enter 回到标题", RGB(140, 132, 116), FONT_TINY, false);
}
