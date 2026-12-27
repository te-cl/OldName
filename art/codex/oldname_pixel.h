// 旧名字 立绘代码块：最小软件光栅器。
// 所有立绘、三视图与道具都由这里的像素操作绘制；运行时不读取参考 PNG。
// 依赖：oldname_glyphs.h（12 像素点阵字形表）。
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "oldname_glyphs.h"

struct RGBA {
    uint8_t r = 0, g = 0, b = 0, a = 0;
};

inline RGBA rgb(uint32_t hex) {
    return RGBA{uint8_t((hex >> 16) & 0xFF), uint8_t((hex >> 8) & 0xFF), uint8_t(hex & 0xFF), 255};
}
inline RGBA rgba(int r, int g, int b, int a = 255) {
    return RGBA{uint8_t(std::clamp(r, 0, 255)), uint8_t(std::clamp(g, 0, 255)), uint8_t(std::clamp(b, 0, 255)), uint8_t(std::clamp(a, 0, 255))};
}
inline RGBA fade(RGBA c, int alpha) {
    c.a = uint8_t(std::clamp(alpha, 0, 255));
    return c;
}
// t=0 取 a，t=1 取 b。
inline RGBA mixc(RGBA a, RGBA b, double t) {
    t = std::clamp(t, 0.0, 1.0);
    return rgba(int(a.r + (b.r - a.r) * t), int(a.g + (b.g - a.g) * t), int(a.b + (b.b - a.b) * t),
                int(a.a + (b.a - a.a) * t));
}
// f<1 压暗，f>1 提亮，保留透明度。
inline RGBA shade(RGBA c, double f) {
    return rgba(int(c.r * f), int(c.g * f), int(c.b * f), c.a);
}
inline RGBA lighten(RGBA c, double t) {
    return mixc(c, rgba(255, 255, 255, c.a), t);
}
inline RGBA darken(RGBA c, double t) {
    return mixc(c, rgba(18, 14, 22, c.a), t);
}
inline uint32_t toHex(RGBA c) {
    return (uint32_t(c.r) << 16) | (uint32_t(c.g) << 8) | uint32_t(c.b);
}
inline std::string hexText(RGBA c) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", c.r, c.g, c.b);
    return std::string(buf);
}

struct Pt {
    int x = 0, y = 0;
};

// 离屏 RGBA 画布。坐标原点在左上角，y 向下。
struct Canvas {
    int w = 0, h = 0;
    std::vector<uint8_t> p;

    Canvas() = default;
    Canvas(int w_, int h_) : w(w_), h(h_), p(size_t(w_) * size_t(h_) * 4, 0) {}

    void clear(RGBA c = RGBA{0, 0, 0, 0}) {
        std::fill(p.begin(), p.end(), 0);
        if (c.a == 0) return;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) blend(x, y, c);
    }

    // 标准 alpha 合成；不透明像素直接覆盖。
    void blend(int x, int y, RGBA c) {
        if (x < 0 || y < 0 || x >= w || y >= h || c.a == 0) return;
        size_t i = (size_t(y) * w + x) * 4;
        if (c.a == 255) {
            p[i] = c.r; p[i + 1] = c.g; p[i + 2] = c.b; p[i + 3] = 255;
            return;
        }
        int da = p[i + 3];
        int sa = c.a;
        int oa = sa + da * (255 - sa) / 255;
        if (oa <= 0) return;
        int outR = (c.r * sa + int(p[i]) * da * (255 - sa) / 255) / oa;
        int outG = (c.g * sa + int(p[i + 1]) * da * (255 - sa) / 255) / oa;
        int outB = (c.b * sa + int(p[i + 2]) * da * (255 - sa) / 255) / oa;
        p[i] = uint8_t(outR); p[i + 1] = uint8_t(outG); p[i + 2] = uint8_t(outB); p[i + 3] = uint8_t(oa);
    }

    RGBA at(int x, int y) const {
        if (x < 0 || y < 0 || x >= w || y >= h) return RGBA{0, 0, 0, 0};
        size_t i = (size_t(y) * w + x) * 4;
        return RGBA{p[i], p[i + 1], p[i + 2], p[i + 3]};
    }

    void composite(const Canvas& src, int ox = 0, int oy = 0) {
        for (int y = 0; y < src.h; ++y)
            for (int x = 0; x < src.w; ++x) blend(ox + x, oy + y, src.at(x, y));
    }

    // 32 位未压缩 TGA，左上原点，供 Pillow 转为 PNG。文件名需为 ASCII。
    bool saveTGA(const std::string& path) const {
        FILE* f = std::fopen(path.c_str(), "wb");
        if (!f) return false;
        uint8_t hdr[18] = {};
        hdr[2] = 2;
        hdr[12] = uint8_t(w & 0xFF); hdr[13] = uint8_t(w >> 8);
        hdr[14] = uint8_t(h & 0xFF); hdr[15] = uint8_t(h >> 8);
        hdr[16] = 32;
        hdr[17] = 0x28;  // top-left origin + 8 alpha bits
        std::fwrite(hdr, 1, 18, f);
        std::vector<uint8_t> row(size_t(w) * 4);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                RGBA c = at(x, y);
                row[size_t(x) * 4 + 0] = c.b;
                row[size_t(x) * 4 + 1] = c.g;
                row[size_t(x) * 4 + 2] = c.r;
                row[size_t(x) * 4 + 3] = c.a;
            }
            std::fwrite(row.data(), 1, row.size(), f);
        }
        std::fclose(f);
        return true;
    }
};

inline void rect(Canvas& c, int x0, int y0, int x1, int y1, RGBA col) {
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) c.blend(x, y, col);
}

inline void frameRect(Canvas& c, int x0, int y0, int x1, int y1, RGBA col, int thick = 1) {
    for (int t = 0; t < thick; ++t) {
        rect(c, x0 + t, y0 + t, x1 - t, y0 + t, col);
        rect(c, x0 + t, y1 - t, x1 - t, y1 - t, col);
        rect(c, x0 + t, y0 + t, x0 + t, y1 - t, col);
        rect(c, x1 - t, y0 + t, x1 - t, y1 - t, col);
    }
}

// 椭圆填充；y0/y1 可限定只画某几行，用于眼睑遮挡。
inline void ellipse(Canvas& c, double cx, double cy, double rx, double ry, RGBA col, int clipY0 = -100000, int clipY1 = 100000) {
    if (rx <= 0 || ry <= 0) return;
    int x0 = int(std::floor(cx - rx)), x1 = int(std::ceil(cx + rx));
    int y0 = int(std::floor(cy - ry)), y1 = int(std::ceil(cy + ry));
    for (int y = std::max(y0, clipY0); y <= std::min(y1, clipY1); ++y) {
        for (int x = x0; x <= x1; ++x) {
            double dx = (x - cx) / rx, dy = (y - cy) / ry;
            if (dx * dx + dy * dy <= 1.0) c.blend(x, y, col);
        }
    }
}

// 椭圆环，用于齿轮、镜框、钟面细纹。
inline void ellipseRing(Canvas& c, double cx, double cy, double rx, double ry, double thick, RGBA col) {
    int x0 = int(std::floor(cx - rx - thick)), x1 = int(std::ceil(cx + rx + thick));
    int y0 = int(std::floor(cy - ry - thick)), y1 = int(std::ceil(cy + ry + thick));
    double rx2 = rx + thick, ry2 = ry + thick;
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            double dx = (x - cx) / rx, dy = (y - cy) / ry;
            double dx2 = (x - cx) / rx2, dy2 = (y - cy) / ry2;
            if (dx * dx + dy * dy <= 1.0 && dx2 * dx2 + dy2 * dy2 > 1.0) c.blend(x, y, col);
        }
    }
}

// 扫描线多边形填充（奇偶规则）。点按顺序给出。
inline void poly(Canvas& c, const std::vector<Pt>& pts, RGBA col) {
    if (pts.size() < 3) return;
    int minY = pts[0].y, maxY = pts[0].y;
    for (const Pt& p : pts) {
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    minY = std::max(minY, 0);
    maxY = std::min(maxY, c.h - 1);
    for (int y = minY; y <= maxY; ++y) {
        std::vector<double> xs;
        for (size_t i = 0; i < pts.size(); ++i) {
            const Pt& a = pts[i];
            const Pt& b = pts[(i + 1) % pts.size()];
            if (a.y == b.y) continue;
            if ((y >= a.y && y < b.y) || (y >= b.y && y < a.y)) {
                double t = double(y - a.y) / double(b.y - a.y);
                xs.push_back(a.x + (b.x - a.x) * t);
            }
        }
        std::sort(xs.begin(), xs.end());
        for (size_t k = 0; k + 1 < xs.size(); k += 2) {
            int xa = int(std::ceil(xs[k] - 0.0001));
            int xb = int(std::floor(xs[k + 1] + 0.0001));
            for (int x = std::max(xa, 0); x <= std::min(xb, c.w - 1); ++x) c.blend(x, y, col);
        }
    }
}

inline void line(Canvas& c, int x0, int y0, int x1, int y1, RGBA col, int thick = 1) {
    int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    int half = thick / 2;
    while (true) {
        for (int oy = -half; oy <= thick - 1 - half; ++oy)
            for (int ox = -half; ox <= thick - 1 - half; ++ox) c.blend(x0 + ox, y0 + oy, col);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

inline void polyline(Canvas& c, const std::vector<Pt>& pts, RGBA col, int thick = 1) {
    for (size_t i = 0; i + 1 < pts.size(); ++i) line(c, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, col, thick);
}

// 在区域里按固定种子撒点，只落在已有像素上。做粗花呢、旧被面、面粉、纸灰的颗粒。
inline void speckle(Canvas& c, int x0, int y0, int x1, int y1, RGBA col, int permille, uint32_t seed, bool onlyOpaque = true) {
    uint32_t s = seed * 2654435761u + 17u;
    for (int y = std::max(0, y0); y <= std::min(c.h - 1, y1); ++y) {
        for (int x = std::max(0, x0); x <= std::min(c.w - 1, x1); ++x) {
            s = s * 1664525u + 1013904223u;
            if (int((s >> 16) % 1000) >= permille) continue;
            if (onlyOpaque && c.at(x, y).a < 128) continue;
            c.blend(x, y, col);
        }
    }
}

// 给整个画布加 1 像素深色轮廓。只描透明像素，不覆盖已有线稿。
inline void outline(Canvas& c, RGBA col, bool diagonal = false) {
    Canvas src = c;
    for (int y = 0; y < c.h; ++y) {
        for (int x = 0; x < c.w; ++x) {
            if (src.at(x, y).a >= 100) continue;
            bool near = src.at(x - 1, y).a >= 100 || src.at(x + 1, y).a >= 100 || src.at(x, y - 1).a >= 100 || src.at(x, y + 1).a >= 100;
            if (!near && diagonal) {
                near = src.at(x - 1, y - 1).a >= 100 || src.at(x + 1, y - 1).a >= 100 || src.at(x - 1, y + 1).a >= 100 || src.at(x + 1, y + 1).a >= 100;
            }
            if (near) c.blend(x, y, col);
        }
    }
}

// 画一条抖动过渡带（发丝阴影或布料暗部用）。只作用在不透明像素。
inline void ditherRect(Canvas& c, int x0, int y0, int x1, int y1, RGBA col, int phase = 0) {
    for (int y = std::max(0, y0); y <= std::min(c.h - 1, y1); ++y) {
        for (int x = std::max(0, x0); x <= std::min(c.w - 1, x1); ++x) {
            if (c.at(x, y).a < 128) continue;
            if (((x + y + phase) & 1) == 0) c.blend(x, y, col);
        }
    }
}

// ---------- 点阵文字 ----------

inline const BitmapGlyph* findGlyph(const std::string& utf8) {
    for (int i = 0; i < kGlyphCount; ++i)
        if (utf8 == kGlyphs[i].utf8) return &kGlyphs[i];
    return nullptr;
}

inline std::vector<std::string> splitUtf8(const std::string& s) {
    std::vector<std::string> out;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char b = (unsigned char)s[i];
        size_t n = 1;
        if ((b & 0xE0) == 0xC0) n = 2;
        else if ((b & 0xF0) == 0xE0) n = 3;
        else if ((b & 0xF8) == 0xF0) n = 4;
        if (i + n > s.size()) n = 1;
        out.push_back(s.substr(i, n));
        i += n;
    }
    return out;
}

inline int textWidth(const std::string& s, int scale = 1) {
    int w = 0;
    for (const std::string& ch : splitUtf8(s)) {
        const BitmapGlyph* g = findGlyph(ch);
        w += (g ? g->w : 4) * scale + scale;
    }
    return w > 0 ? w - scale : 0;
}

// 点阵字：x,y 为左上角。找不到的字按 4 像素空格处理。
inline void drawText(Canvas& c, int x, int y, const std::string& s, RGBA col, int scale = 1) {
    int cx = x;
    for (const std::string& ch : splitUtf8(s)) {
        const BitmapGlyph* g = findGlyph(ch);
        if (!g) { cx += 4 * scale + scale; continue; }
        for (int gy = 0; gy < g->h; ++gy) {
            uint16_t row = g->rows[gy];
            for (int gx = 0; gx < g->w; ++gx) {
                if (row & (1u << gx)) {
                    for (int sy = 0; sy < scale; ++sy)
                        for (int sx = 0; sx < scale; ++sx) c.blend(cx + gx * scale + sx, y + gy * scale + sy, col);
                }
            }
        }
        cx += g->w * scale + scale;
    }
}

// 居中绘制文字。
inline void drawTextCentered(Canvas& c, int cx, int y, const std::string& s, RGBA col, int scale = 1) {
    drawText(c, cx - textWidth(s, scale) / 2, y, s, col, scale);
}
