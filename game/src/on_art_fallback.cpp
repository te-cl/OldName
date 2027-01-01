// art_oldname.cpp 尚未落盘时的占位实现。build.bat 只在 art_oldname.cpp 不存在时编译本文件。
// 正常构建不会包含它；落盘后请勿再使用占位图。
#include "on.h"

namespace oldname_art {

void init() {}

void draw_bg(Surface& s, const std::string& key, DWORD now) {
    (void)now;
    if (!s.px) return;
    int seed = 0;
    for (size_t i = 0; i < key.size(); ++i) seed = seed * 31 + (unsigned char)key[i];
    for (int y = 0; y < s.h; ++y) {
        int t = y * 255 / (s.h - 1);
        int r = 10 + (seed % 23) + t / 8;
        int g = 12 + (seed / 7 % 23) + t / 9;
        int b = 16 + (seed / 13 % 23) + t / 7;
        for (int x = 0; x < s.w; ++x) s.px[(size_t)y * s.w + x] = RGB(r, g, b);
    }
    // 简单的地平线剪影，保证占位也不是纯色
    for (int i = 0; i < 14; ++i) {
        int w = 18 + (i * 11 + seed) % 30;
        int h = 20 + (i * 17 + seed / 3) % 60;
        int x = (i * 37 + seed) % s.w;
        for (int y = s.h - 30 - h; y < s.h - 30 && y < s.h; ++y)
            for (int xx = x; xx < x + w && xx < s.w; ++xx)
                if (y >= 0) s.px[(size_t)y * s.w + xx] = RGB(8, 10, 14);
    }
}

void draw_mirror_frame(Surface& s, int x, int y, int w, int h, DWORD now) {
    (void)now;
    if (w < 4 || h < 4) return;
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            int tx = x + xx, ty = y + yy;
            if (tx < 0 || ty < 0 || tx >= s.w || ty >= s.h) continue;
            bool edge = (xx < 5 || yy < 5 || xx >= w - 5 || yy >= h - 5);
            s.px[(size_t)ty * s.w + tx] = edge ? RGB(86, 66, 44) : RGB(24, 32, 40);
        }
    }
}

void draw_mirror_frame_body(Surface& s, int x, int y, int w, int h) {
    draw_mirror_frame(s, x, y, w, h, 0);
}

void draw_mirror_glint(Surface& s, int x, int y, int w, int h, DWORD now) {
    (void)s; (void)x; (void)y; (void)w; (void)h; (void)now;
}

void draw_oldflag(Surface& s, int x, int y, int w, int h, DWORD now) {
    (void)now;
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            int tx = x + xx, ty = y + yy;
            if (tx < 0 || ty < 0 || tx >= s.w || ty >= s.h) continue;
            int wave = (int)(sin(xx * 0.12 + now * 0.004) * 2.0);
            int syy = ty + wave;
            if (syy < 0 || syy >= s.h) continue;
            s.px[(size_t)syy * s.w + tx] = RGB(126, 28, 24);
        }
    }
}

}  // namespace oldname_art
