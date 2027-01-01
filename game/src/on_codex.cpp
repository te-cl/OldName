// 立绘：直接包含 art/codex 的 C++ 绘制代码（已复制到 src/codex），
// 运行时把 renderFrontPortrait 的 Canvas 缓存成 RGBA 缓冲，再 alpha 合成到 GDI Surface。
// 不读取任何 PNG/JPG 立绘。
#include "on.h"
// Windows 头里的 near/far 宏会撞上 codex 里的变量名；codex 本身不依赖它们。
#undef near
#undef far
#include "codex/char_01_zhoujibai.h"
#include "codex/char_02_guxingye.h"
#include "codex/char_03_bailu.h"
#include "codex/char_04_xiazhi.h"
#include "codex/char_05_xiayu.h"
#include "codex/char_06_qinshouye.h"
#include "codex/char_07_lanjiashu.h"
#include "codex/char_08_keci.h"
#include "codex/char_09_lihong.h"
#include "codex/char_10_zhaochunhua.h"
#include "codex/char_11_faceless.h"

namespace {

std::vector<CharDef>& all_defs() {
    static std::vector<CharDef> defs;
    if (defs.empty()) {
        defs.push_back(def_01A()); defs.push_back(def_01B()); defs.push_back(def_01C());
        defs.push_back(def_01D()); defs.push_back(def_01E()); defs.push_back(def_01F());
        defs.push_back(def_01G()); defs.push_back(def_02()); defs.push_back(def_03());
        defs.push_back(def_04()); defs.push_back(def_05()); defs.push_back(def_06());
        defs.push_back(def_07A()); defs.push_back(def_07B()); defs.push_back(def_08());
        defs.push_back(def_09()); defs.push_back(def_10()); defs.push_back(def_11A());
        defs.push_back(def_11B()); defs.push_back(def_11C());
    }
    return defs;
}

const CharDef* find_def(const std::string& id) {
    std::vector<CharDef>& defs = all_defs();
    for (size_t i = 0; i < defs.size(); ++i) if (id == defs[i].id) return &defs[i];
    return 0;
}

struct PortraitCache {
    std::string key;
    int w, h;
    std::vector<unsigned char> rgba;
    PortraitCache() : w(0), h(0) {}
};

std::deque<PortraitCache> g_cache;

const PortraitCache* get_portrait(const std::string& role, const std::string& codex, const std::string& special,
                                  const std::string& emote, bool mirror, std::string& out_key) {
    std::string id = codex;
    if (id.empty()) return 0;
    // 主角：普通过场不画全身；只有镜中才画 01B/01F/01G。
    bool main_role = (role == "我" || role == "周既白" || codex == "01B");
    std::vector<std::string> sp;
    if (!special.empty()) sp = on_split(special, '/');
    if (main_role) {
        if (!mirror) return 0;
        if (emote == "无面" || emote == "空镜" || emote == "麻木" || emote == "恐惧") {
            id = sp.size() > 0 ? sp[0] : "01F";
        } else if (emote == "扭曲") {
            id = sp.size() > 1 ? sp[1] : "01G";
        } else {
            id = codex;
        }
    } else if (role == "蓝嘉树" || codex == "07A") {
        if (emote == "扭曲") id = sp.size() > 0 ? sp[0] : "07B";
        else id = "07A";
    } else if (role == "无面工人" || codex == "11A") {
        if (emote == "中年" || emote == "11B") id = sp.size() > 0 ? sp[0] : "11B";
        else if (emote == "老年" || emote == "11C") id = sp.size() > 1 ? sp[1] : "11C";
        else id = "11A";
    }
    out_key = role + "\x1f" + codex + "\x1f" + special + "\x1f" + emote + (mirror ? "\x1fM" : "") + "\x1f" + id;
    for (size_t i = 0; i < g_cache.size(); ++i) if (g_cache[i].key == out_key) return &g_cache[i];

    const CharDef* def = find_def(id);
    if (!def) return 0;
    Expr expr = def->neutral;
    for (int i = 0; i < def->exprCount; ++i) {
        if (emote == def->exprs[i].name) { expr = def->exprs[i].expr; break; }
    }
    // 空镜：01F 的 E_FAINT 会画空镜；无面用 E_FACELESS。
    Character ch = def->make(expr);
    Canvas c = renderFrontPortrait(ch, expr);
    PortraitCache pc;
    pc.key = out_key;
    pc.w = c.w; pc.h = c.h;
    pc.rgba = c.p;
    if (g_cache.size() >= 64) g_cache.pop_front();
    g_cache.push_back(pc);
    return &g_cache.back();
}

}  // namespace

bool on_codex_draw(Surface& dst, int x, int y, const std::string& role, const std::string& codex,
                   const std::string& special, const std::string& emote, bool mirror, bool dim) {
    std::string key;
    const PortraitCache* pc = get_portrait(role, codex, special, emote, mirror, key);
    if (!pc || pc->rgba.empty() || !dst.px || !dst.w || !dst.h) return false;
    int w = pc->w, h = pc->h;
    int f = dim ? 58 : 100;
    const unsigned char* src = &pc->rgba[0];
    for (int yy = 0; yy < h; ++yy) {
        int ty = y + yy;
        if (ty < 0 || ty >= dst.h) continue;
        for (int xx = 0; xx < w; ++xx) {
            int tx = x + xx;
            if (tx < 0 || tx >= dst.w) continue;
            const unsigned char* p = src + ((size_t)yy * w + xx) * 4;
            int a = p[3];
            if (a == 0) continue;
            DWORD d = dst.px[(size_t)ty * dst.w + tx];
            int dr = vn_r(d), dg = vn_g(d), db = vn_b(d);
            int sr = p[0] * f / 100, sg = p[1] * f / 100, sb = p[2] * f / 100;
            int rr = (sr * a + dr * (255 - a)) / 255;
            int gg = (sg * a + dg * (255 - a)) / 255;
            int bb = (sb * a + db * (255 - a)) / 255;
            dst.px[(size_t)ty * dst.w + tx] = RGB(rr, gg, bb);
        }
    }
    return true;
}

// 把同一位立绘按最近邻缩放进目标矩形（保持 128:160 比例并居中）。
// 标题页左侧的旧镜只有 76×106 的镜面，原生 128×160 的立绘需要缩放才能整个映进去。
bool on_codex_draw_rect(Surface& dst, int x, int y, int w, int h, const std::string& role, const std::string& codex,
                        const std::string& special, const std::string& emote, bool mirror, bool dim) {
    if (w <= 0 || h <= 0 || !dst.px || !dst.w || !dst.h) return false;
    std::string key;
    const PortraitCache* pc = get_portrait(role, codex, special, emote, mirror, key);
    if (!pc || pc->rgba.empty()) return false;
    int sw = pc->w, sh = pc->h;
    if (sw <= 0 || sh <= 0) return false;
    int dw = w, dh = (int)((long long)w * sh / sw);
    if (dh > h) { dh = h; dw = (int)((long long)h * sw / sh); }
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    int ox = x + (w - dw) / 2, oy = y + (h - dh) / 2;
    int f = dim ? 58 : 100;
    const unsigned char* src = &pc->rgba[0];
    for (int yy = 0; yy < dh; ++yy) {
        int ty = oy + yy;
        if (ty < 0 || ty >= dst.h) continue;
        int sy = (int)((long long)yy * sh / dh);
        if (sy >= sh) sy = sh - 1;
        for (int xx = 0; xx < dw; ++xx) {
            int tx = ox + xx;
            if (tx < 0 || tx >= dst.w) continue;
            int sx = (int)((long long)xx * sw / dw);
            if (sx >= sw) sx = sw - 1;
            const unsigned char* p = src + ((size_t)sy * sw + sx) * 4;
            int a = p[3];
            if (a == 0) continue;
            DWORD d = dst.px[(size_t)ty * dst.w + tx];
            int dr = vn_r(d), dg = vn_g(d), db = vn_b(d);
            int sr = p[0] * f / 100, sg = p[1] * f / 100, sb = p[2] * f / 100;
            int rr = (sr * a + dr * (255 - a)) / 255;
            int gg = (sg * a + dg * (255 - a)) / 255;
            int bb = (sb * a + db * (255 - a)) / 255;
            dst.px[(size_t)ty * dst.w + tx] = RGB(rr, gg, bb);
        }
    }
    return true;
}

// 血渍形状（128×160 立绘坐标）：(cx, cy, rx, ry, r, g, b, alpha)
struct BloodStain { int cx, cy, rx, ry, r, g, b, a; };
static const BloodStain kBloodStains[] = {
    {72, 46, 7, 9, 118, 18, 22, 218},     // 左脸血渍
    {74, 56, 3, 6, 124, 20, 24, 210},     // 下颌血痕
    {58, 33, 6, 3, 124, 20, 24, 170},     // 额发血点
    {60, 80, 13, 18, 116, 16, 20, 222},   // 灰卫衣前襟浸透
    {69, 95, 12, 15, 124, 20, 24, 212},   // 胸口血泊
    {57, 92, 7, 14, 92, 11, 15, 170},     // 深血积块
    {64, 108, 22, 10, 104, 14, 18, 165},  // 夹克下摆血晕
    {86, 74, 7, 16, 110, 16, 20, 205},    // 右肩右袖
    {89, 96, 5, 12, 98, 14, 18, 190},     // 右袖下段
    {38, 96, 6, 14, 114, 18, 22, 205},    // 左袖
    {36, 112, 5, 4, 130, 22, 26, 225},    // 左手血
    {89, 112, 5, 4, 130, 22, 26, 225},    // 右手血
    {58, 128, 5, 18, 104, 14, 18, 198},   // 左裤腿血痕
    {71, 134, 4, 16, 110, 16, 20, 198},   // 右裤腿血痕
    {53, 146, 4, 7, 96, 13, 16, 175},     // 左鞋血
    {73, 147, 4, 7, 96, 13, 16, 175},     // 右鞋血
};

// 立绘坐标 (xx, yy) 处的血渍颜色；未覆盖返回 false。
static bool blood_stain_at(int xx, int yy, int& br, int& bg, int& bb, int& ba) {
    const int ns = (int)(sizeof(kBloodStains) / sizeof(kBloodStains[0]));
    br = bg = bb = ba = 0;
    int cnt = 0;
    for (int k = 0; k < ns; ++k) {
        const BloodStain& st = kBloodStains[k];
        double dx = (double)(xx - st.cx) / (double)st.rx;
        double dy = (double)(yy - st.cy) / (double)st.ry;
        // 边缘做点状扰动，像泼上去的血而不是圆饼。
        double wob = ((int)(((xx * 31 + yy * 17 + k * 13) % 7) - 3)) * 0.06;
        if (dx * dx + dy * dy <= 1.0 + wob) { br = st.r; bg = st.g; bb = st.b; ba = st.a; cnt++; }
    }
    // 几道顺着布料滴下的血道。
    if (cnt == 0) {
        if ((xx == 62 || xx == 63) && yy >= 96 && yy <= 119) { br = 118; bg = 18; bb = 22; ba = 205; }
        else if (xx == 69 && yy >= 104 && yy <= 117) { br = 124; bg = 20; bb = 24; ba = 195; }
        else if ((xx == 55 || xx == 72) && yy >= 118 && yy <= 140) { br = 110; bg = 16; bb = 20; ba = 195; }
        else if (xx == 75 && yy >= 50 && yy <= 64) { br = 126; bg = 20; bb = 24; ba = 200; }
    }
    return ba > 0;
}

static void blood_blend(Surface& dst, int tx, int ty, int br, int bg, int bb, int ba) {
    DWORD d = dst.px[(size_t)ty * dst.w + tx];
    int dr = vn_r(d), dg = vn_g(d), db = vn_b(d);
    int rr = (br * ba + dr * (255 - ba)) / 255;
    int gg = (bg * ba + dg * (255 - ba)) / 255;
    int bb2 = (bb * ba + db * (255 - ba)) / 255;
    dst.px[(size_t)ty * dst.w + tx] = RGB(rr, gg, bb2);
}

// 在原立绘上叠加血渍：只在原图不透明像素上混色，不重画人物。
bool on_codex_blood_overlay(Surface& dst, int x, int y, const std::string& role, const std::string& codex,
                            const std::string& special, const std::string& emote, bool mirror) {
    std::string key;
    const PortraitCache* pc = get_portrait(role, codex, special, emote, mirror, key);
    if (!pc || pc->rgba.empty() || !dst.px || !dst.w || !dst.h) return false;
    int w = pc->w, h = pc->h;
    const unsigned char* src = &pc->rgba[0];
    for (int yy = 0; yy < h; ++yy) {
        int ty = y + yy;
        if (ty < 0 || ty >= dst.h) continue;
        for (int xx = 0; xx < w; ++xx) {
            const unsigned char* p = src + ((size_t)yy * w + xx) * 4;
            if (p[3] < 40) continue;  // 透明处（镜面底）不画
            int tx = x + xx;
            if (tx < 0 || tx >= dst.w) continue;
            int br = 0, bg = 0, bb = 0, ba = 0;
            if (blood_stain_at(xx, yy, br, bg, bb, ba)) blood_blend(dst, tx, ty, br, bg, bb, ba);
        }
    }
    return true;
}

// 与 on_codex_draw_rect 相同的缩放与居中，把血渍一起缩放后叠到目标矩形里。标题页小镜框用。
bool on_codex_blood_overlay_rect(Surface& dst, int x, int y, int w, int h, const std::string& role, const std::string& codex,
                                 const std::string& special, const std::string& emote, bool mirror) {
    std::string key;
    const PortraitCache* pc = get_portrait(role, codex, special, emote, mirror, key);
    if (!pc || pc->rgba.empty() || !dst.px || !dst.w || !dst.h) return false;
    int sw = pc->w, sh = pc->h;
    if (sw <= 0 || sh <= 0 || w <= 0 || h <= 0) return false;
    int dw = w, dh = (int)((long long)w * sh / sw);
    if (dh > h) { dh = h; dw = (int)((long long)h * sw / sh); }
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    int ox = x + (w - dw) / 2, oy = y + (h - dh) / 2;
    const unsigned char* src = &pc->rgba[0];
    for (int yy = 0; yy < dh; ++yy) {
        int ty = oy + yy;
        if (ty < 0 || ty >= dst.h) continue;
        int sy = (int)((long long)yy * sh / dh);
        if (sy >= sh) sy = sh - 1;
        for (int xx = 0; xx < dw; ++xx) {
            int tx = ox + xx;
            if (tx < 0 || tx >= dst.w) continue;
            int sx = (int)((long long)xx * sw / dw);
            if (sx >= sw) sx = sw - 1;
            const unsigned char* p = src + ((size_t)sy * sw + sx) * 4;
            if (p[3] < 40) continue;
            int br = 0, bg = 0, bb = 0, ba = 0;
            if (blood_stain_at(sx, sy, br, bg, bb, ba)) blood_blend(dst, tx, ty, br, bg, bb, ba);
        }
    }
    return true;
}
