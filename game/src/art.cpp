#include "vn.h"
#ifndef _WIN32
#include "onfont_android.h"
#endif
#include <cstring>

namespace {

const BYTE BAYER[4][4] = {
    { 0, 8, 2, 10 },
    { 12, 4, 14, 6 },
    { 3, 11, 1, 9 },
    { 15, 7, 13, 5 }
};

inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

inline DWORD mixc(DWORD a, DWORD b, int t) {
    if (t < 0) t = 0;
    if (t > 255) t = 255;
    int r = (int)vn_r(a) + ((int)vn_r(b) - (int)vn_r(a)) * t / 255;
    int g = (int)vn_g(a) + ((int)vn_g(b) - (int)vn_g(a)) * t / 255;
    int bl = (int)vn_b(a) + ((int)vn_b(b) - (int)vn_b(a)) * t / 255;
    return RGB(r, g, bl);
}

inline DWORD dim(DWORD c, int t) { return mixc(c, RGB(4, 6, 6), 255 - t); }

inline void px(Surface& s, int x, int y, DWORD c) {
    if (x < 0 || y < 0 || x >= s.w || y >= s.h) return;
    s.px[y * s.w + x] = c;
}

void bar(Surface& s, int x, int y, int w, int h, DWORD c) {
    if (w <= 0 || h <= 0) return;
    int x0 = clampi(x, 0, s.w), y0 = clampi(y, 0, s.h);
    int x1 = clampi(x + w, 0, s.w), y1 = clampi(y + h, 0, s.h);
    for (int yy = y0; yy < y1; ++yy) {
        DWORD* row = s.px + yy * s.w;
        for (int xx = x0; xx < x1; ++xx) row[xx] = c;
    }
}

void frame(Surface& s, int x, int y, int w, int h, DWORD c) {
    bar(s, x, y, w, 1, c);
    bar(s, x, y + h - 1, w, 1, c);
    bar(s, x, y, 1, h, c);
    bar(s, x + w - 1, y, 1, h, c);
}

void hline(Surface& s, int x, int y, int w, DWORD c) { bar(s, x, y, w, 1, c); }
void vline(Surface& s, int x, int y, int h, DWORD c) { bar(s, x, y, 1, h, c); }

void bline(Surface& s, int x0, int y0, int x1, int y1, DWORD c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        px(s, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void bayer_fill(Surface& s, int x, int y, int w, int h, DWORD a, DWORD b, int level) {
    for (int yy = 0; yy < h; ++yy) {
        for (int xx = 0; xx < w; ++xx) {
            int th = BAYER[(y + yy) & 3][(x + xx) & 3];
            px(s, x + xx, y + yy, th < level ? b : a);
        }
    }
}

// 竖向渐变，八级色阶 + 有序抖动
void grad_v(Surface& s, int x, int y, int w, int h, DWORD top, DWORD bot) {
    if (h <= 0) return;
    for (int yy = 0; yy < h; ++yy) {
        int t = yy * 255 / (h - 1 > 0 ? h - 1 : 1);
        DWORD rowc = mixc(top, bot, t);
        for (int xx = 0; xx < w; ++xx) {
            int th = BAYER[(y + yy) & 3][(x + xx) & 3];
            if (th == 0) px(s, x + xx, y + yy, rowc);
            else if (th < 4) px(s, x + xx, y + yy, mixc(rowc, bot, 24));
            else px(s, x + xx, y + yy, mixc(rowc, top, 16));
        }
    }
}

void grad_h(Surface& s, int x, int y, int w, int h, DWORD left, DWORD right) {
    for (int xx = 0; xx < w; ++xx) {
        int t = xx * 255 / (w > 1 ? w - 1 : 1);
        DWORD c = mixc(left, right, t);
        for (int yy = 0; yy < h; ++yy) px(s, x + xx, y + yy, c);
    }
}

void glow(Surface& s, int cx, int cy, int r, DWORD c, int strength) {
    for (int y = cy - r; y <= cy + r; ++y) {
        for (int x = cx - r; x <= cx + r; ++x) {
            int dx = x - cx, dy = y - cy;
            int d2 = dx * dx + dy * dy;
            if (d2 > r * r) continue;
            int th = BAYER[y & 3][x & 3];
            int fall = 255 - (int)(sqrt((double)d2) * 255 / (r + 1));
            if (fall * strength / 255 > th) {
                px(s, x, y, mixc(s.px[clampi(y, 0, s.h - 1) * s.w + clampi(x, 0, s.w - 1)], c, fall * strength / 255));
            }
        }
    }
}

struct Palette {
    DWORD ink;      // 最暗
    DWORD deep;     // 暗部
    DWORD iron;     // 铁
    DWORD stone;    // 水泥
    DWORD dust;     // 灰
    DWORD bone;     // 亮
    DWORD sodium;   // 钠灯
    DWORD red;      // 警示
    DWORD green;    // 冷绿
    DWORD cyan;     // 广播
};

Palette P;

void init_palette() {
    P.ink = RGB(6, 9, 9);
    P.deep = RGB(13, 19, 20);
    P.iron = RGB(28, 36, 37);
    P.stone = RGB(55, 62, 57);
    P.dust = RGB(104, 107, 94);
    P.bone = RGB(190, 186, 166);
    P.sodium = RGB(224, 154, 74);
    P.red = RGB(178, 58, 44);
    P.green = RGB(122, 160, 128);
    P.cyan = RGB(112, 190, 184);
}

void city_row(Surface& s, int base_y, DWORD c, int seed, int maxh) {
    int x = 0;
    int k = 0;
    while (x < s.w) {
        int w = 18 + (k * 37 + seed * 13) % 34;
        int h = 16 + (k * 53 + seed * 29) % maxh;
        bar(s, x, base_y - h, w, h, c);
        // 少量亮窗
        for (int wy = base_y - h + 4; wy < base_y - 3; wy += 5) {
            for (int wx = x + 3; wx < x + w - 3; wx += 5) {
                if (((wx * 7 + wy * 13 + seed) % 17) == 0) {
                    px(s, wx, wy, RGB(190, 138, 78));
                    px(s, wx + 1, wy, RGB(160, 112, 62));
                } else if (((wx * 5 + wy * 11 + seed) % 13) == 0) {
                    px(s, wx, wy, RGB(66, 88, 86));
                }
            }
        }
        // 屋顶的水箱、烟囱
        if ((k + seed) % 3 == 0) {
            bar(s, x + w / 3, base_y - h - 5, 3, 5, c);
        }
        if ((k + seed) % 5 == 1) {
            bar(s, x + w / 2, base_y - h - 11, 2, 11, c);
        }
        x += w + 2;
        ++k;
    }
}

void windows(Surface& s, int x, int y, int w, int h, int cols, int rows, DWORD lit, DWORD dark, int seed) {
    int cw = w / cols;
    int ch = h / rows;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int wx = x + c * cw + cw / 4;
            int wy = y + r * ch + ch / 4;
            int ww = cw / 2;
            int wh = ch / 2;
            if (ww < 2) ww = 2;
            if (wh < 2) wh = 2;
            bool on = ((r * 31 + c * 17 + seed * 7) % 11) == 0;
            bar(s, wx, wy, ww, wh, on ? lit : dark);
        }
    }
}

// 人物剪影。type 0 普通，1 CHR，2 ZJX，3 LSZ，4 士兵，5 老邓，6 灰人
void figure(Surface& s, int x, int ground, int h, DWORD body, DWORD accent, int type) {
    int w = h / 3;
    if (w < 4) w = 4;
    int head = h / 6;
    if (head < 3) head = 3;
    int cx = x;
    // 腿
    bar(s, cx - w / 3, ground - h / 3, 2, h / 3, body);
    bar(s, cx + w / 3 - 2, ground - h / 3, 2, h / 3, body);
    // 身体
    for (int yy = 0; yy < h / 2; ++yy) {
        int half = w / 2 - yy * w / (h + 1);
        bar(s, cx - half, ground - h / 3 - yy, half * 2, 1, body);
    }
    // 头
    int hy = ground - h + head / 2;
    bar(s, cx - head / 2, hy, head, head, body);
    // 特征
    if (type == 1) {
        bar(s, cx - head / 2 - 2, hy + 1, 2, head + 2, body); // 低马尾
        bar(s, cx - head / 2 - 4, hy + head, 5, 2, accent);    // 耳机
    } else if (type == 2) {
        bar(s, cx - head / 2 - 2, hy - 1, head + 4, 3, body);  // 雨衣帽
        bar(s, cx - 2, hy + head, 3, 1, accent);               // 铜哨
    } else if (type == 3) {
        bar(s, cx - head / 2 - 2, hy - 2, head + 4, 2, body);  // 帽子
        bar(s, cx - w / 2 + 1, ground - h / 3 - h / 4, 3, 2, accent); // 白手套
        bar(s, cx + w / 2 - 4, ground - h / 3 - h / 4, 3, 2, accent);
    } else if (type == 4) {
        bar(s, cx - head / 2 - 1, hy - 1, head + 2, 2, body);  // 帽檐
    } else if (type == 5) {
        bar(s, cx - head / 2 - 3, hy, head + 6, 2, body);      // 驼背
    }
}

void lamp_post(Surface& s, int x, int ground, int h, DWORD pole, DWORD light) {
    vline(s, x, ground - h, h, pole);
    hline(s, x, ground - h, 5, pole);
    bar(s, x + 4, ground - h, 3, 3, light);
    glow(s, x + 5, ground - h + 2, 12, light, 90);
    // 光锥
    for (int yy = 0; yy < 26; ++yy) {
        int half = 2 + yy / 2;
        for (int xx = -half; xx <= half; ++xx) {
            if (BAYER[(ground + yy) & 3][(x + xx) & 3] < 5)
                px(s, x + xx, ground - h + 3 + yy, mixc(light, P.deep, 170));
        }
    }
}

void dust(Surface& s, DWORD t, int n, int alpha, int seed) {
    for (int i = 0; i < n; ++i) {
        int base_x = (i * 73 + seed * 31) % VN_W;
        int base_y = (i * 41 + seed * 17) % VN_H;
        int x = base_x + (int)((t / 90 + i * 7) % 24) - 12;
        int y = base_y + (int)((t / 140 + i * 5) % 18) - 9;
        if (x < 0) x += VN_W;
        if (y < 0) y += VN_H;
        DWORD c = mixc(P.bone, P.deep, 255 - alpha);
        px(s, x % VN_W, y % VN_H, c);
    }
}

void smoke(Surface& s, int x, int y, DWORD t, DWORD c) {
    for (int i = 0; i < 12; ++i) {
        int yy = y - i * 4;
        int xx = x + (int)(sin((t / 900.0) + i * 0.7) * (4 + i));
        int r = 3 + i / 2;
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx)
                if (dx * dx + dy * dy <= r * r && BAYER[(yy + dy) & 3][(xx + dx) & 3] < 4)
                    px(s, xx + dx, yy + dy, c);
    }
}

// ----- 场景 -----

void scene_black(Surface& s) {
    s.clear(RGB(5, 7, 7));
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w; ++x)
            if (BAYER[y & 3][x & 3] == 0) px(s, x, y, RGB(8, 11, 11));
}

void scene_title(Surface& s) {
    grad_v(s, 0, 0, s.w, 190, RGB(14, 22, 30), RGB(118, 72, 50));
    // 天边余晖
    for (int y = 96; y < 188; ++y) {
        int a = (y - 96) * 4;
        if (a > 150) a = 150;
        for (int x = 220; x < 480; ++x) {
            if (BAYER[y & 3][x & 3] < a / 12)
                px(s, x, y, mixc(RGB(118, 72, 50), RGB(226, 146, 82), a));
        }
    }
    glow(s, 384, 150, 70, RGB(230, 150, 86), 40);
    // 远山
    for (int x = 0; x < s.w; ++x) {
        int h = 10 + (int)(sin(x * 0.014) * 8) + (int)(sin(x * 0.033 + 2) * 5);
        bar(s, x, 168 - h, 1, h + 10, RGB(34, 40, 40));
    }
    city_row(s, 198, RGB(28, 36, 35), 3, 58);
    city_row(s, 214, RGB(18, 25, 25), 7, 36);
    // 烟囱
    bar(s, 360, 112, 8, 98, RGB(24, 30, 29));
    bar(s, 358, 108, 12, 5, RGB(24, 30, 29));
    smoke(s, 364, 104, 0, RGB(56, 50, 44));
    // 钟楼
    bar(s, 70, 100, 48, 108, RGB(32, 38, 36));
    bar(s, 76, 92, 36, 9, RGB(32, 38, 36));
    bar(s, 92, 72, 4, 21, RGB(32, 38, 36));
    // 钟面
    for (int y = -11; y <= 11; ++y)
        for (int x = -11; x <= 11; ++x)
            if (x * x + y * y <= 121) px(s, 94 + x, 118 + y, RGB(112, 104, 78));
    for (int a = 0; a < 360; a += 30) {
        int x = 94 + (int)(cos(a * 3.14159 / 180) * 9);
        int y = 118 + (int)(sin(a * 3.14159 / 180) * 9);
        px(s, x, y, RGB(48, 44, 36));
    }
    bar(s, 94, 111, 1, 7, RGB(30, 30, 26));
    bar(s, 94, 118, 5, 1, RGB(30, 30, 26));
    // 地面
    bar(s, 0, 212, s.w, 58, RGB(13, 17, 16));
    for (int x = 0; x < s.w; x += 17) {
        int h = 6 + (x * 7) % 20;
        bar(s, x, 212 - h, 1, h, RGB(18, 23, 22));
    }
    // 铁轨
    hline(s, 0, 246, s.w, RGB(66, 62, 50));
    hline(s, 0, 248, s.w, RGB(48, 46, 38));
    for (int x = 0; x < s.w; x += 12) vline(s, x, 244, 8, RGB(38, 38, 32));
}

void scene_road(Surface& s) {
    grad_v(s, 0, 0, s.w, 156, RGB(12, 18, 21), RGB(94, 58, 43));
    glow(s, 380, 150, 60, RGB(206, 122, 66), 55);
    // 山
    for (int x = 0; x < s.w; ++x) {
        int h = 12 + (int)(sin(x * 0.017) * 10) + (int)(sin(x * 0.041 + 2) * 6);
        bar(s, x, 142 - h, 1, h + 14, RGB(24, 27, 27));
    }
    // 远处烟囱
    for (int i = 0; i < 4; ++i) {
        int x = 300 + i * 34;
        bar(s, x, 96, 6, 52, RGB(18, 23, 23));
        smoke(s, x + 3, 94, 0, RGB(36, 34, 31));
    }
    // 地面
    bar(s, 0, 156, s.w, 114, RGB(28, 30, 26));
    bayer_fill(s, 0, 156, s.w, 114, RGB(28, 30, 26), RGB(20, 23, 21), 6);
    // 路
    for (int y = 156; y < 270; ++y) {
        int t = y - 156;
        int half = 26 + t * 2;
        int cx = 245;
        bar(s, cx - half, y, half * 2, 1, RGB(48, 47, 40));
    }
    // 路中虚线
    for (int y = 176; y < 270; y += 18) {
        int t = y - 156;
        int half = 26 + t * 2;
        bar(s, 245 - 1, y, 2, 8, RGB(128, 120, 96));
    }
    // 左侧铁丝网
    for (int x = 20; x < 200; x += 26) {
        vline(s, x, 128, 42, RGB(40, 40, 36));
        bline(s, x, 132, x + 26, 140, RGB(34, 35, 32));
        bline(s, x, 142, x + 26, 132, RGB(34, 35, 32));
    }
    // 烧掉的装甲车
    bar(s, 48, 196, 58, 18, RGB(26, 28, 26));
    bar(s, 56, 184, 34, 14, RGB(30, 31, 28));
    bar(s, 62, 176, 26, 8, RGB(24, 26, 24));
    bline(s, 58, 176, 30, 158, RGB(26, 28, 26));
    bar(s, 48, 214, 10, 8, RGB(16, 18, 17));
    bar(s, 86, 214, 10, 8, RGB(16, 18, 17));
    // 卡车
    bar(s, 318, 196, 82, 30, RGB(33, 35, 31));
    bar(s, 330, 176, 48, 22, RGB(38, 39, 34));
    bar(s, 338, 182, 20, 12, RGB(22, 27, 28));
    bar(s, 320, 226, 14, 12, RGB(13, 15, 14));
    bar(s, 380, 226, 14, 12, RGB(13, 15, 14));
    // 两个人影
    figure(s, 280, 246, 40, RGB(26, 30, 29), P.green, 1);
    figure(s, 302, 248, 42, RGB(40, 38, 30), P.sodium, 2);
    dust(s, 0, 20, 30, 2);
}

void scene_gate(Surface& s) {
    grad_v(s, 0, 0, s.w, 150, RGB(18, 25, 27), RGB(78, 62, 50));
    glow(s, 390, 120, 80, RGB(210, 146, 82), 35);
    // 围墙
    bar(s, 0, 74, s.w, 126, RGB(58, 60, 51));
    bayer_fill(s, 0, 74, s.w, 126, RGB(58, 60, 51), RGB(44, 47, 41), 7);
    for (int y = 82; y < 200; y += 9) hline(s, 0, y, s.w, RGB(48, 51, 44));
    for (int y = 82; y < 200; y += 9)
        for (int x = (y / 9) % 2 ? 0 : 12; x < s.w; x += 24) vline(s, x, y, 9, RGB(48, 51, 44));
    // 墙顶
    bar(s, 0, 68, s.w, 8, RGB(38, 42, 37));
    // 门洞
    bar(s, 168, 90, 130, 112, RGB(18, 22, 22));
    grad_v(s, 176, 96, 116, 104, RGB(24, 30, 29), RGB(46, 44, 36));
    // 门洞里的远端
    bar(s, 206, 108, 54, 74, RGB(52, 50, 40));
    bar(s, 216, 116, 34, 56, RGB(68, 62, 48));
    // 标语
    art::draw_text(s, 24, 104, u8_to_w("一切为了前线"), RGB(148, 56, 40), FONT_SMALL, false);
    // 岗亭
    bar(s, 326, 106, 112, 92, RGB(42, 46, 40));
    bar(s, 320, 98, 124, 9, RGB(30, 34, 30));
    bar(s, 338, 116, 38, 30, RGB(96, 92, 66));
    for (int i = 0; i < 6; ++i) bline(s, 338 + i * 6, 116, 344 + i * 6, 146, RGB(34, 38, 34));
    // 岗亭里的灯
    glow(s, 396, 150, 34, RGB(224, 166, 92), 45);
    // 门岗
    figure(s, 398, 198, 40, RGB(48, 52, 48), RGB(170, 168, 148), 4);
    bar(s, 390, 174, 7, 3, RGB(150, 142, 112));
    // 栏杆
    bar(s, 168, 190, 158, 2, RGB(132, 118, 82));
    bar(s, 168, 198, 158, 2, RGB(78, 68, 50));
    for (int x = 176; x < 326; x += 18) vline(s, x, 190, 16, RGB(104, 92, 66));
    // 红白杆
    for (int i = 0; i < 8; ++i) {
        bar(s, 170 + i * 19, 186, 10, 5, (i % 2) ? RGB(150, 58, 44) : RGB(170, 162, 132));
    }
    // 检查站地面
    bar(s, 0, 198, s.w, 72, RGB(46, 47, 39));
    bayer_fill(s, 0, 198, s.w, 72, RGB(46, 47, 39), RGB(36, 38, 32), 7);
    // 两个人
    figure(s, 206, 252, 62, RGB(38, 50, 44), P.green, 1);
    figure(s, 250, 256, 66, RGB(88, 72, 44), P.sodium, 2);
    // 灯
    lamp_post(s, 446, 198, 38, RGB(36, 40, 36), P.sodium);
    // 地上的纸
    for (int i = 0; i < 5; ++i) {
        bar(s, 80 + i * 23, 244 + (i % 3) * 6, 5, 3, RGB(120, 112, 88));
    }
    dust(s, 0, 18, 26, 4);
}

void scene_tunnel(Surface& s) {
    s.clear(RGB(9, 13, 14));
    // 透视墙
    for (int y = 0; y < 190; ++y) {
        int t = y;
        int inset = 90 - t / 3;
        if (inset < 0) inset = 0;
        bar(s, 0, y, inset, 1, RGB(24, 29, 29));
        bar(s, s.w - inset, y, inset, 1, RGB(24, 29, 29));
    }
    // 顶
    for (int i = 0; i < 40; ++i) {
        int y = 4 + i * 2;
        int inset = 80 - i;
        hline(s, inset, y, s.w - inset * 2, RGB(18, 23, 23));
    }
    // 尽头
    bar(s, 150, 60, 180, 130, RGB(12, 16, 17));
    // 铁闸门
    bar(s, 178, 76, 124, 110, RGB(36, 42, 41));
    for (int x = 184; x < 300; x += 12) vline(s, x, 80, 102, RGB(20, 25, 25));
    for (int y = 86; y < 180; y += 16) hline(s, 180, y, 120, RGB(28, 34, 33));
    bar(s, 172, 72, 136, 5, RGB(52, 58, 54));
    // 地面
    bar(s, 0, 190, s.w, 80, RGB(20, 24, 23));
    for (int y = 190; y < 270; y += 6) hline(s, 0, y, s.w, RGB(16, 20, 19));
    // 灰贴片
    bayer_fill(s, 184, 202, 116, 40, RGB(66, 68, 64), RGB(38, 40, 38), 9);
    frame(s, 184, 202, 116, 40, RGB(84, 86, 80));
    // 水
    bar(s, 0, 250, s.w, 20, RGB(14, 20, 20));
    // 灯
    bar(s, 120, 34, 8, 3, RGB(178, 138, 82));
    glow(s, 124, 36, 22, RGB(210, 150, 80), 60);
    dust(s, 0, 14, 22, 7);
}

void scene_street(Surface& s) {
    grad_v(s, 0, 0, s.w, 120, RGB(11, 16, 18), RGB(40, 40, 36));
    // 左右楼
    for (int side = 0; side < 2; ++side) {
        int x0 = side == 0 ? 0 : 326;
        int dir = side == 0 ? 1 : -1;
        for (int i = 0; i < 3; ++i) {
            int bx = x0 + dir * 0;
            int w = 62 - i * 4;
            int h = 120 - i * 12;
            int by = 132 + i * 16;
            bar(s, bx, by - h, w, h, RGB(28, 32, 30));
            windows(s, bx + 5, by - h + 8, w - 10, h - 16, 3, 4,
                    RGB(150, 112, 62), RGB(16, 20, 19), i + side);
            if (side == 0) x0 += 52;
            else x0 -= 52;
        }
    }
    // 街面
    bar(s, 0, 190, s.w, 80, RGB(33, 34, 29));
    for (int y = 190; y < 270; y += 9) hline(s, 0, y, s.w, RGB(27, 29, 25));
    // 路灯
    lamp_post(s, 92, 200, 52, RGB(26, 29, 27), P.sodium);
    lamp_post(s, 382, 200, 52, RGB(26, 29, 27), P.sodium);
    // 晾衣绳
    for (int i = 0; i < 2; ++i) {
        int y = 74 + i * 9;
        for (int x = 20; x < 460; x += 8) {
            int yy = y + (int)(sin(x * 0.05 + i) * 3);
            px(s, x, yy, RGB(50, 50, 44));
        }
    }
    // 门牌
    bar(s, 226, 170, 18, 24, RGB(22, 25, 23));
    bar(s, 228, 164, 8, 6, RGB(94, 72, 38));
    bar(s, 240, 164, 8, 6, RGB(94, 72, 38));
    // 扫地的人
    figure(s, 128, 236, 38, RGB(36, 46, 50), RGB(120, 130, 120), 5);
    bline(s, 122, 220, 106, 246, RGB(60, 50, 34));
    // 贴片
    bayer_fill(s, 300, 232, 38, 12, RGB(68, 70, 64), RGB(40, 42, 38), 8);
    dust(s, 0, 18, 26, 9);
}

void scene_house(Surface& s) {
    s.clear(RGB(18, 19, 17));
    // 墙
    bar(s, 0, 40, s.w, 170, RGB(44, 42, 35));
    bayer_fill(s, 0, 40, s.w, 170, RGB(44, 42, 35), RGB(34, 33, 28), 8);
    // 地板
    bar(s, 0, 208, s.w, 62, RGB(30, 27, 22));
    for (int y = 210; y < 270; y += 7) hline(s, 0, y, s.w, RGB(24, 22, 18));
    for (int x = 0; x < s.w; x += 40) bline(s, x, 270, x + 20, 208, RGB(25, 23, 19));
    // 三扇门
    int dx[3] = { 56, 206, 356 };
    for (int i = 0; i < 3; ++i) {
        bar(s, dx[i], 92, 66, 126, RGB(26, 27, 23));
        bar(s, dx[i] + 4, 98, 58, 114, RGB(34, 34, 28));
        frame(s, dx[i], 92, 66, 126, RGB(58, 54, 44));
        bar(s, dx[i] + 52, 150, 3, 3, RGB(120, 100, 60));
        if (i == 1) {
            // 身高刻痕
            for (int k = 0; k < 7; ++k) hline(s, dx[i] + 12, 196 - k * 11, 8, RGB(140, 124, 92));
        }
        if (i == 2) {
            // 棉袄
            bar(s, dx[i] + 26, 140, 14, 22, RGB(74, 48, 38));
            bar(s, dx[i] + 28, 136, 10, 6, RGB(60, 40, 32));
            bar(s, dx[i] + 26, 162, 4, 12, RGB(60, 40, 32));
            bar(s, dx[i] + 36, 162, 4, 12, RGB(60, 40, 32));
            bar(s, dx[i] + 32, 134, 1, 6, RGB(150, 140, 110));
        }
    }
    // 吊灯
    vline(s, 240, 0, 30, RGB(40, 40, 34));
    bar(s, 232, 30, 16, 5, RGB(60, 56, 44));
    glow(s, 240, 44, 50, RGB(214, 158, 82), 55);
    dust(s, 0, 12, 20, 11);
}

void scene_registry(Surface& s) {
    s.clear(RGB(14, 16, 15));
    // 后墙
    bar(s, 0, 30, s.w, 180, RGB(32, 34, 30));
    bayer_fill(s, 0, 30, s.w, 180, RGB(32, 34, 30), RGB(25, 27, 24), 8);
    // 窗
    bar(s, 330, 54, 110, 86, RGB(64, 56, 42));
    frame(s, 330, 54, 110, 86, RGB(22, 25, 23));
    for (int i = 1; i < 4; ++i) vline(s, 330 + i * 27, 54, 86, RGB(22, 25, 23));
    for (int i = 1; i < 3; ++i) hline(s, 330, 54 + i * 28, 110, RGB(22, 25, 23));
    // 窗外暮色
    for (int y = 56; y < 138; ++y)
        for (int x = 332; x < 438; ++x)
            if (BAYER[y & 3][x & 3] < 3) px(s, x, y, RGB(92, 68, 46));
    // 铁柜
    for (int i = 0; i < 3; ++i) {
        int x = 16 + i * 56;
        bar(s, x, 62, 50, 140, RGB(28, 33, 32));
        for (int j = 0; j < 4; ++j) {
            frame(s, x + 4, 70 + j * 32, 42, 26, RGB(40, 46, 44));
            bar(s, x + 22, 82 + j * 32, 6, 2, RGB(110, 100, 76));
        }
    }
    // 桌
    bar(s, 160, 150, 170, 8, RGB(46, 40, 30));
    bar(s, 170, 158, 6, 40, RGB(34, 30, 24));
    bar(s, 312, 158, 6, 40, RGB(34, 30, 24));
    // 台灯
    bar(s, 300, 130, 2, 20, RGB(30, 30, 26));
    bar(s, 288, 126, 26, 6, RGB(56, 50, 38));
    glow(s, 300, 140, 40, RGB(230, 176, 96), 70);
    // 名册
    bar(s, 196, 142, 58, 9, RGB(112, 102, 78));
    bar(s, 198, 141, 54, 2, RGB(140, 128, 96));
    // 地面
    bar(s, 0, 210, s.w, 60, RGB(21, 23, 21));
    dust(s, 0, 22, 28, 13);
}

void press_machine(Surface& s, int x, int ground, int h, DWORD body, bool red) {
    int w = h * 2 / 3;
    if (w < 22) w = 22;
    // 底座
    bar(s, x - 2, ground - 6, w + 4, 6, RGB(38, 42, 38));
    // 机身
    bar(s, x + 4, ground - h + 10, w - 8, h - 16, body);
    frame(s, x + 4, ground - h + 10, w - 8, h - 16, RGB(26, 30, 28));
    // 立柱
    bar(s, x, ground - h, 8, h - 4, RGB(58, 64, 58));
    bar(s, x - 2, ground - h - 3, 12, 4, RGB(70, 76, 68));
    // 横臂
    bar(s, x, ground - h, w, 7, RGB(58, 64, 58));
    frame(s, x, ground - h, w, 7, RGB(26, 30, 28));
    // 冲头
    bar(s, x + w / 2 - 4, ground - h + 7, 8, 14, RGB(70, 76, 68));
    bar(s, x + w / 2 - 7, ground - h + 19, 14, 6, RGB(82, 88, 78));
    // 飞轮
    int cx = x + w - 3;
    int cy = ground - h / 2 - 2;
    for (int y = -6; y <= 6; ++y)
        for (int xx = -6; xx <= 6; ++xx) {
            int d = xx * xx + y * y;
            if (d <= 36 && d >= 16) px(s, cx + xx, cy + y, RGB(64, 70, 62));
        }
    // 控制盒
    bar(s, x + 2, ground - 22, 8, 14, RGB(34, 38, 34));
    bar(s, x + 4, ground - 20, 4, 3, red ? RGB(220, 66, 48) : RGB(72, 132, 82));
    // 顶部红灯
    if (red) {
        bar(s, x + w - 12, ground - h - 8, 5, 4, RGB(226, 66, 48));
        glow(s, x + w - 10, ground - h - 6, 24, RGB(226, 66, 48), 60);
    }
}

void scene_workshop(Surface& s) {
    s.clear(RGB(16, 21, 20));
    // 顶棚桁架
    for (int i = 0; i < 4; ++i) {
        int y = 10 + i * 10;
        hline(s, 0, y, s.w, RGB(38, 44, 41));
        for (int x = 0; x < s.w; x += 24) bline(s, x, y, x + 12, y + 8, RGB(32, 38, 36));
    }
    // 后墙与高窗
    bar(s, 0, 48, s.w, 120, RGB(36, 42, 40));
    for (int i = 0; i < 6; ++i) {
        int x = 30 + i * 76;
        bar(s, x, 56, 46, 26, RGB(74, 66, 50));
        frame(s, x, 56, 46, 26, RGB(28, 32, 30));
        vline(s, x + 23, 56, 26, RGB(28, 32, 30));
    }
    // 吊灯
    for (int i = 0; i < 4; ++i) {
        int x = 50 + i * 120;
        vline(s, x, 36, 14, RGB(44, 46, 40));
        bar(s, x - 5, 50, 11, 3, RGB(206, 164, 100));
        glow(s, x, 56, 28, RGB(206, 152, 88), 32);
    }
    // 后排机器
    for (int i = 0; i < 6; ++i) {
        press_machine(s, 16 + i * 76, 132, 46, RGB(56, 62, 56), i == 5);
    }
    // 前排机器
    for (int i = 0; i < 5; ++i) {
        press_machine(s, 8 + i * 94, 184, 64, RGB(70, 76, 68), i == 4);
    }
    // 传送带
    bar(s, 0, 174, s.w, 6, RGB(58, 62, 52));
    for (int i = 0; i < 14; ++i) {
        bar(s, 20 + i * 32, 168, 14, 7, RGB(126, 104, 62));
        bar(s, 22 + i * 32, 166, 10, 2, RGB(156, 130, 76));
    }
    // 工人
    for (int i = 0; i < 5; ++i) {
        figure(s, 46 + i * 92, 190, 38, RGB(50, 56, 50), RGB(96, 100, 86), 0);
    }
    // 地面
    bar(s, 0, 196, s.w, 74, RGB(36, 39, 34));
    for (int x = 0; x < s.w; x += 30) bline(s, x, 270, x + 10, 196, RGB(42, 45, 39));
    dust(s, 0, 26, 28, 17);
}

void scene_power(Surface& s) {
    s.clear(RGB(12, 15, 15));
    bar(s, 0, 40, s.w, 170, RGB(30, 33, 30));
    // 左右配电柜
    for (int side = 0; side < 2; ++side) {
        int x = side == 0 ? 26 : 334;
        bar(s, x, 66, 120, 150, RGB(24, 30, 29));
        frame(s, x, 66, 120, 150, RGB(46, 52, 48));
        // 仪表
        for (int i = 0; i < 3; ++i) {
            int gx = x + 18 + i * 36;
            bar(s, gx, 82, 22, 16, RGB(14, 18, 17));
            frame(s, gx, 82, 22, 16, RGB(40, 46, 42));
            bar(s, gx + 10, 88, 1, 6, RGB(180, 60, 44));
        }
        // 闸刀
        bar(s, x + 20, 126, 78, 6, RGB(40, 36, 28));
        bar(s, x + 24, 132, 5, 24, RGB(78, 64, 44));
        bar(s, x + 50, 132, 5, 24, RGB(78, 64, 44));
        bar(s, x + 76, 132, 5, 24, RGB(78, 64, 44));
        // 指示灯
        bar(s, x + 92, 72, 5, 5, RGB(70, 140, 80));
        bar(s, x + 102, 72, 5, 5, RGB(160, 50, 40));
    }
    // 中间生产线
    bar(s, 180, 120, 120, 96, RGB(16, 20, 19));
    for (int i = 0; i < 4; ++i) hline(s, 180, 130 + i * 20, 120, RGB(24, 28, 26));
    // 地面
    bar(s, 0, 220, s.w, 50, RGB(20, 22, 19));
    // 电缆
    for (int i = 0; i < 3; ++i)
        for (int x = 0; x < 480; x += 4) {
            int y = 56 + i * 3 + (int)(sin(x * 0.03 + i) * 3);
            px(s, x, y, RGB(30, 30, 26));
        }
    dust(s, 0, 12, 20, 19);
}

void scene_belt(Surface& s) {
    s.clear(RGB(11, 14, 14));
    bar(s, 0, 50, s.w, 150, RGB(26, 29, 26));
    // 传送带斜向
    for (int i = 0; i < 120; ++i) {
        int x = 20 + i * 4;
        int y = 200 - i;
        bar(s, x, y, 6, 18, RGB(38, 41, 37));
    }
    // 带面
    for (int y = 150; y < 190; ++y) {
        int x0 = 40 + (y - 150) * 2;
        bar(s, x0, y, 400, 1, RGB(46, 48, 43));
    }
    // 零件
    for (int i = 0; i < 26; ++i) {
        int x = 60 + i * 15;
        int y = 176 - i * 3 + (i % 3);
        bar(s, x, y, 7, 5, RGB(126, 98, 50));
        bar(s, x + 1, y - 2, 5, 2, RGB(150, 120, 64));
    }
    // 工牌
    bar(s, 250, 158, 12, 8, RGB(150, 128, 70));
    bar(s, 252, 160, 8, 4, RGB(70, 58, 32));
    // 料斗
    bar(s, 390, 80, 70, 90, RGB(30, 33, 30));
    frame(s, 390, 80, 70, 90, RGB(48, 52, 46));
    for (int i = 0; i < 20; ++i) {
        bar(s, 396 + (i * 13) % 56, 160 - (i * 7) % 50, 6, 4, RGB(112, 88, 46));
    }
    // 红灯
    bar(s, 428, 64, 8, 6, RGB(220, 64, 46));
    glow(s, 432, 66, 30, RGB(220, 64, 46), 60);
    // 地面
    bar(s, 0, 220, s.w, 50, RGB(18, 20, 18));
    dust(s, 0, 14, 24, 23);
}

void scene_fork(Surface& s) {
    s.clear(RGB(13, 16, 16));
    // 墙
    bar(s, 0, 40, s.w, 180, RGB(34, 37, 33));
    bayer_fill(s, 0, 40, s.w, 180, RGB(34, 37, 33), RGB(27, 30, 27), 8);
    // 左：向下的楼梯
    bar(s, 40, 120, 96, 100, RGB(14, 18, 18));
    for (int i = 0; i < 6; ++i) {
        bar(s, 48 + i * 4, 130 + i * 14, 80 - i * 8, 8, RGB(46, 48, 42));
    }
    // 右：侧门
    bar(s, 340, 92, 84, 130, RGB(25, 28, 25));
    frame(s, 340, 92, 84, 130, RGB(52, 55, 47));
    bar(s, 414, 154, 3, 3, RGB(120, 100, 60));
    // 中线
    vline(s, 240, 40, 230, RGB(22, 25, 23));
    // 墙上的影子
    figure(s, 236, 178, 52, RGB(52, 56, 52), RGB(52, 56, 52), 1);
    // 地面
    bar(s, 0, 220, s.w, 50, RGB(24, 25, 21));
    // 灯
    lamp_post(s, 200, 220, 60, RGB(22, 26, 24), RGB(170, 120, 66));
    dust(s, 0, 16, 24, 29);
}

void scene_pipe(Surface& s) {
    s.clear(RGB(8, 11, 12));
    // 拱顶
    for (int y = 0; y < 140; ++y) {
        int inset = 40 - y / 5;
        if (inset < 0) inset = 0;
        bar(s, 0, y, inset, 1, RGB(18, 23, 23));
        bar(s, s.w - inset, y, inset, 1, RGB(18, 23, 23));
    }
    // 墙壁
    for (int x = 0; x < 480; ++x) {
        int h = 130 + (int)(sin(x * 0.02) * 8);
        bar(s, x, 0, 1, h, RGB(20, 25, 25));
    }
    // 管道
    for (int i = 0; i < 3; ++i) {
        int y = 34 + i * 9;
        for (int x = 20; x < 460; ++x) {
            int yy = y + (int)(sin(x * 0.03 + i) * 2);
            px(s, x, yy, RGB(34, 38, 35));
        }
    }
    // 地面水
    bar(s, 0, 176, s.w, 94, RGB(12, 18, 19));
    for (int y = 180; y < 270; y += 7) {
        hline(s, 0, y, s.w, RGB(16, 22, 22));
    }
    // 水光
    for (int i = 0; i < 40; ++i) {
        int x = (i * 53) % 480;
        int y = 200 + (i * 29) % 60;
        hline(s, x, y, 8 + i % 14, RGB(34, 46, 46));
    }
    // 闸门
    for (int i = 0; i < 2; ++i) {
        int x = 160 + i * 90;
        bar(s, x, 100, 8, 90, RGB(38, 44, 41));
        bar(s, x - 6, 100, 20, 4, RGB(52, 58, 52));
    }
    // 手电光锥
    for (int y = 120; y < 250; ++y) {
        int half = (y - 120) / 2 + 4;
        for (int x = 0; x < half; ++x) {
            if (BAYER[y & 3][x & 3] < 4)
                px(s, 30 + x, y, RGB(70, 74, 60));
        }
    }
    // 滴水
    for (int i = 0; i < 6; ++i) {
        int x = 60 + i * 70;
        vline(s, x, 40, 30 + i * 4, RGB(44, 56, 56));
    }
    dust(s, 0, 10, 18, 31);
}

void scene_outpost(Surface& s) {
    s.clear(RGB(11, 14, 14));
    bar(s, 0, 34, s.w, 180, RGB(28, 31, 28));
    // 窗
    bar(s, 360, 54, 84, 58, RGB(54, 58, 50));
    frame(s, 360, 54, 84, 58, RGB(18, 21, 20));
    for (int i = 1; i < 3; ++i) vline(s, 360 + i * 28, 54, 58, RGB(18, 21, 20));
    // 床铺两排
    for (int row = 0; row < 2; ++row) {
        int y = 130 + row * 46;
        for (int i = 0; i < 4; ++i) {
            int x = 20 + i * 116;
            bar(s, x, y, 96, 8, RGB(60, 62, 52));
            bar(s, x + 4, y + 8, 4, 28, RGB(40, 42, 36));
            bar(s, x + 88, y + 8, 4, 28, RGB(40, 42, 36));
            bar(s, x + 8, y - 12, 26, 12, RGB(78, 78, 66));
            bar(s, x + 40, y - 10, 40, 10, RGB(54, 56, 48));
        }
    }
    // 值班表
    bar(s, 40, 52, 100, 60, RGB(48, 46, 38));
    frame(s, 40, 52, 100, 60, RGB(24, 26, 22));
    for (int i = 0; i < 8; ++i) hline(s, 44, 58 + i * 7, 92, RGB(34, 34, 28));
    // 信
    bar(s, 218, 118, 16, 10, RGB(170, 158, 126));
    // 地面
    bar(s, 0, 214, s.w, 56, RGB(22, 23, 19));
    dust(s, 0, 10, 18, 37);
}

void train_windows(Surface& s, int x0, int x1, int y, int h, bool lit) {
    for (int i = 0; i < 5; ++i) {
        int x = x0 + i * ((x1 - x0) / 5);
        int w = (x1 - x0) / 5 - 8;
        bar(s, x, y, w, h, lit ? RGB(86, 74, 54) : RGB(58, 60, 52));
        frame(s, x, y, w, h, RGB(28, 32, 30));
        // 玻璃反光
        for (int k = 0; k < 3; ++k) {
            bline(s, x + 3 + k * 3, y + 2, x + 9 + k * 3, y + h - 3, RGB(68, 68, 56));
        }
        // 坐着的灰人：肩、头、膝
        int cx = x + w / 2;
        bar(s, cx - 9, y + h - 22, 18, 6, RGB(38, 40, 36));
        bar(s, cx - 6, y + h - 34, 12, 16, RGB(42, 44, 40));
        bar(s, cx - 4, y + h - 39, 8, 7, RGB(52, 54, 48));
        bar(s, cx - 5, y + h - 38, 10, 2, RGB(34, 36, 32));
        bar(s, cx - 11, y + h - 14, 22, 5, RGB(34, 36, 32));
    }
}

void scene_station(Surface& s) {
    grad_v(s, 0, 0, s.w, 140, RGB(16, 23, 26), RGB(58, 58, 50));
    // 顶棚
    for (int i = 0; i < 4; ++i) {
        int y = 20 + i * 10;
        hline(s, 0, y, s.w, RGB(36, 42, 40));
        for (int x = 0; x < s.w; x += 60) bline(s, x, y, x + 30, y + 8, RGB(30, 36, 34));
    }
    // 吊灯
    for (int i = 0; i < 3; ++i) {
        int x = 90 + i * 150;
        vline(s, x, 24, 14, RGB(40, 42, 36));
        bar(s, x - 4, 38, 9, 3, RGB(190, 150, 90));
        glow(s, x, 44, 26, RGB(210, 156, 90), 45);
    }
    // 火车
    bar(s, 20, 84, 440, 94, RGB(54, 58, 52));
    bar(s, 20, 80, 440, 6, RGB(36, 40, 36));
    for (int y = 90; y < 176; y += 10) hline(s, 24, y, 432, RGB(48, 52, 46));
    train_windows(s, 32, 448, 96, 54, true);
    // 车门
    bar(s, 250, 90, 28, 86, RGB(38, 42, 38));
    frame(s, 250, 90, 28, 86, RGB(60, 64, 56));
    bar(s, 262, 128, 4, 8, RGB(150, 132, 88));
    // 站台
    bar(s, 0, 174, s.w, 96, RGB(54, 53, 44));
    for (int y = 178; y < 270; y += 10) hline(s, 0, y, s.w, RGB(44, 44, 38));
    // 黄色安全线
    for (int x = 0; x < s.w; x += 8) bar(s, x, 178, 5, 2, RGB(176, 142, 70));
    // 水洼
    for (int i = 0; i < 3; ++i) {
        int x = 40 + i * 140;
        bar(s, x, 214 + i * 8, 46, 3, RGB(64, 70, 66));
        bar(s, x + 6, 212 + i * 8, 30, 1, RGB(86, 92, 84));
    }
    // 长椅
    bar(s, 330, 196, 90, 6, RGB(58, 50, 38));
    bar(s, 336, 202, 4, 22, RGB(40, 36, 28));
    bar(s, 410, 202, 4, 22, RGB(40, 36, 28));
    // 钟
    bar(s, 222, 10, 36, 28, RGB(28, 32, 30));
    for (int y = -11; y <= 11; ++y)
        for (int x = -11; x <= 11; ++x)
            if (x * x + y * y <= 121) px(s, 240 + x, 26 + y, RGB(122, 112, 84));
    bar(s, 240, 19, 1, 8, RGB(40, 38, 30));
    bar(s, 240, 26, 5, 1, RGB(40, 38, 30));
    // 漏水
    for (int i = 0; i < 5; ++i) {
        int x = 90 + i * 80;
        vline(s, x, 60, 80 + i * 10, RGB(56, 64, 58));
    }
    bar(s, 0, 250, s.w, 20, RGB(34, 38, 34));
    dust(s, 0, 14, 20, 41);
}

void scene_station_night(Surface& s) {
    scene_station(s);
    // 压暗
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w; ++x)
            s.px[y * s.w + x] = dim(s.px[y * s.w + x], 150);
    // 站台尽头的老人
    figure(s, 430, 220, 34, RGB(36, 38, 32), RGB(120, 110, 80), 5);
    bar(s, 420, 198, 8, 4, RGB(40, 40, 32));
    glow(s, 424, 200, 26, RGB(210, 160, 90), 55);
    // 灯
    bar(s, 424, 186, 3, 10, RGB(60, 54, 40));
}

void scene_concourse(Surface& s) {
    s.clear(RGB(11, 14, 14));
    // 后墙
    grad_v(s, 0, 30, s.w, 170, RGB(30, 34, 31), RGB(18, 22, 21));
    // 柱子
    for (int i = 0; i < 4; ++i) {
        int x = 20 + i * 128;
        bar(s, x, 30, 26, 180, RGB(42, 45, 40));
        bar(s, x + 3, 30, 3, 180, RGB(56, 58, 50));
        bar(s, x + 18, 30, 4, 180, RGB(28, 31, 28));
        bar(s, x - 4, 26, 34, 6, RGB(50, 52, 46));
    }
    // 地面
    bar(s, 0, 200, s.w, 70, RGB(30, 31, 27));
    for (int y = 204; y < 270; y += 12) hline(s, 0, y, s.w, RGB(26, 28, 24));
    for (int x = 0; x < 480; x += 34) vline(s, x, 200, 70, RGB(24, 26, 22));
    // 逆光
    glow(s, 240, 130, 90, RGB(120, 110, 78), 25);
    // 值班主任
    figure(s, 240, 208, 66, RGB(24, 28, 28), RGB(220, 222, 214), 3);
    // 帽檐
    bar(s, 232, 148, 18, 3, RGB(20, 24, 24));
    // 白手套
    bar(s, 228, 184, 4, 4, RGB(226, 228, 220));
    bar(s, 248, 184, 4, 4, RGB(226, 228, 220));
    // 长椅
    bar(s, 40, 190, 80, 5, RGB(36, 34, 28));
    bar(s, 330, 190, 100, 5, RGB(36, 34, 28));
    dust(s, 0, 14, 22, 43);
}

void scene_booth(Surface& s) {
    s.clear(RGB(13, 15, 13));
    bar(s, 0, 40, s.w, 180, RGB(34, 34, 28));
    // 门
    bar(s, 16, 60, 64, 150, RGB(22, 24, 21));
    frame(s, 16, 60, 64, 150, RGB(48, 46, 38));
    // 桌子
    bar(s, 120, 150, 220, 8, RGB(50, 42, 30));
    bar(s, 130, 158, 6, 54, RGB(34, 30, 24));
    bar(s, 324, 158, 6, 54, RGB(34, 30, 24));
    // 磁带机
    bar(s, 176, 106, 92, 44, RGB(38, 42, 40));
    for (int i = 0; i < 2; ++i) {
        int cx = 198 + i * 48;
        for (int y = -12; y <= 12; ++y)
            for (int x = -12; x <= 12; ++x)
                if (x * x + y * y <= 144 && (x * x + y * y >= 90))
                    px(s, cx + x, 128 + y, RGB(90, 88, 72));
        bar(s, cx - 1, 128, 2, 2, RGB(30, 32, 30));
    }
    // 灯
    bar(s, 150, 92, 3, 20, RGB(30, 30, 26));
    bar(s, 136, 88, 30, 5, RGB(58, 52, 40));
    glow(s, 150, 104, 44, RGB(226, 172, 96), 60);
    // 纸
    bar(s, 262, 138, 40, 14, RGB(160, 148, 116));
    for (int i = 0; i < 4; ++i) hline(s, 266, 141 + i * 3, 32, RGB(90, 82, 62));
    // 老邓
    figure(s, 390, 210, 42, RGB(40, 42, 34), RGB(120, 110, 80), 5);
    // 地面
    bar(s, 0, 212, s.w, 58, RGB(22, 23, 20));
    dust(s, 0, 12, 18, 47);
}

void scene_lobby(Surface& s) {
    s.clear(RGB(12, 15, 15));
    grad_v(s, 0, 30, s.w, 170, RGB(34, 36, 32), RGB(18, 22, 21));
    // 楼梯
    for (int i = 0; i < 8; ++i) {
        bar(s, 190 + i * 3, 170 - i * 8, 100 - i * 6, 8, RGB(40, 42, 36));
    }
    // 柱子
    for (int i = 0; i < 5; ++i) {
        int x = 10 + i * 116;
        bar(s, x, 24, 22, 186, RGB(40, 43, 38));
        bar(s, x + 3, 24, 3, 186, RGB(56, 58, 50));
        bar(s, x - 3, 20, 28, 5, RGB(48, 50, 44));
    }
    // 地面
    bar(s, 0, 206, s.w, 64, RGB(26, 27, 24));
    for (int x = 0; x < 480; x += 28)
        for (int y = 208; y < 270; y += 14)
            if (((x / 28) + (y / 14)) % 2 == 0) bar(s, x, y, 28, 14, RGB(30, 31, 27));
    // 值夜者
    for (int i = 0; i < 3; ++i) {
        figure(s, 70 + i * 20, 210, 40, RGB(34, 38, 37), RGB(80, 84, 76), 4);
        figure(s, 370 + i * 20, 210, 40, RGB(34, 38, 37), RGB(80, 84, 76), 4);
    }
    dust(s, 0, 12, 18, 53);
}

void scene_archive(Surface& s) {
    s.clear(RGB(11, 14, 14));
    // 窗缝
    bar(s, 300, 40, 150, 30, RGB(60, 54, 40));
    frame(s, 300, 40, 150, 30, RGB(22, 25, 22));
    // 光柱
    for (int y = 70; y < 220; ++y) {
        int half = 10 + (y - 70) / 3;
        for (int x = 320; x < 320 + half; ++x) {
            if (BAYER[y & 3][x & 3] < 3) px(s, x, y, RGB(58, 56, 44));
        }
    }
    // 铁柜
    for (int i = 0; i < 4; ++i) {
        int x = 10 + i * 62;
        bar(s, x, 58, 56, 160, RGB(26, 30, 29));
        for (int j = 0; j < 5; ++j) {
            frame(s, x + 3, 64 + j * 30, 50, 26, RGB(38, 42, 39));
            bar(s, x + 24, 76 + j * 30, 8, 2, RGB(100, 92, 70));
        }
    }
    // 桌
    bar(s, 260, 180, 180, 8, RGB(44, 38, 28));
    bar(s, 270, 188, 6, 40, RGB(32, 28, 22));
    bar(s, 424, 188, 6, 40, RGB(32, 28, 22));
    // 文件
    bar(s, 300, 168, 60, 12, RGB(130, 120, 92));
    bar(s, 306, 164, 48, 5, RGB(150, 138, 104));
    // 地面
    bar(s, 0, 218, s.w, 52, RGB(20, 22, 20));
    dust(s, 0, 18, 26, 59);
}

void scene_gatehouse(Surface& s) {
    s.clear(RGB(13, 14, 12));
    bar(s, 0, 40, s.w, 190, RGB(36, 34, 27));
    // 门
    bar(s, 20, 58, 58, 170, RGB(24, 25, 21));
    frame(s, 20, 58, 58, 170, RGB(52, 48, 38));
    // 桌
    bar(s, 120, 154, 230, 8, RGB(52, 42, 30));
    bar(s, 132, 162, 6, 50, RGB(34, 30, 24));
    bar(s, 332, 162, 6, 50, RGB(34, 30, 24));
    // 灯
    bar(s, 250, 92, 3, 22, RGB(30, 30, 26));
    bar(s, 234, 88, 32, 5, RGB(60, 54, 40));
    glow(s, 250, 106, 46, RGB(226, 176, 100), 62);
    // 老邓
    figure(s, 300, 206, 44, RGB(42, 44, 36), RGB(124, 112, 82), 5);
    // 纸
    bar(s, 190, 140, 44, 16, RGB(158, 146, 114));
    for (int i = 0; i < 4; ++i) hline(s, 194, 143 + i * 3, 36, RGB(88, 80, 60));
    // 地面
    bar(s, 0, 212, s.w, 58, RGB(22, 23, 20));
    dust(s, 0, 12, 20, 61);
}

void scene_corridor(Surface& s) {
    s.clear(RGB(9, 12, 12));
    // 透视管道
    for (int y = 0; y < 180; ++y) {
        int inset = 100 - y / 2;
        if (inset < 0) inset = 0;
        bar(s, 0, y, inset, 1, RGB(22, 27, 26));
        bar(s, s.w - inset, y, inset, 1, RGB(22, 27, 26));
    }
    // 顶
    for (int i = 0; i < 50; ++i) {
        int y = 2 + i * 2;
        int inset = 90 - i;
        hline(s, inset, y, s.w - inset * 2, RGB(18, 23, 22));
    }
    // 灯
    for (int i = 0; i < 4; ++i) {
        int x = 150 - i * 8;
        int y = 60 + i * 34;
        bar(s, x, y, 6, 3, RGB(190, 140, 78));
        glow(s, x + 3, y + 2, 18, RGB(210, 150, 80), 55);
    }
    // 铁门
    bar(s, 186, 78, 108, 108, RGB(36, 40, 37));
    for (int x = 192; x < 290; x += 10) vline(s, x, 82, 100, RGB(22, 26, 24));
    // 地面
    bar(s, 0, 186, s.w, 84, RGB(20, 23, 21));
    for (int y = 190; y < 270; y += 6) hline(s, 0, y, s.w, RGB(16, 19, 18));
    dust(s, 0, 10, 16, 67);
}

void substation_base(Surface& s, bool dimmed) {
    s.clear(RGB(10, 12, 12));
    bar(s, 0, 30, s.w, 200, RGB(26, 30, 29));
    // 开关柜
    for (int i = 0; i < 6; ++i) {
        int x = 8 + i * 78;
        bar(s, x, 44, 70, 180, RGB(22, 27, 26));
        frame(s, x, 44, 70, 180, RGB(40, 46, 42));
        for (int r = 0; r < 5; ++r) {
            for (int c = 0; c < 3; ++c) {
                int on = !dimmed || (i + r + c) % 3 == 0;
                bar(s, x + 10 + c * 18, 58 + r * 26, 10, 6, on ? RGB(206, 54, 40) : RGB(40, 30, 26));
            }
        }
    }
    // 总闸
    bar(s, 170, 80, 140, 80, RGB(30, 34, 31));
    bar(s, 180, 170, 120, 10, RGB(60, 54, 40));
    bar(s, 184, 140, 6, 34, RGB(90, 70, 44));
    // 地面
    bar(s, 0, 230, s.w, 40, RGB(18, 20, 18));
}

void scene_substation(Surface& s) {
    substation_base(s, false);
    figure(s, 240, 214, 62, RGB(22, 26, 26), RGB(224, 226, 218), 3);
    bar(s, 232, 156, 18, 3, RGB(18, 22, 22));
    bar(s, 228, 192, 4, 4, RGB(228, 230, 222));
    bar(s, 248, 192, 4, 4, RGB(228, 230, 222));
    dust(s, 0, 10, 16, 71);
}

void scene_substation_dim(Surface& s) {
    substation_base(s, true);
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w; ++x)
            s.px[y * s.w + x] = dim(s.px[y * s.w + x], 160);
    // 帽子
    bar(s, 232, 196, 18, 5, RGB(34, 36, 32));
    bar(s, 236, 192, 10, 4, RGB(34, 36, 32));
}

void scene_ledger(Surface& s) {
    s.clear(RGB(24, 23, 18));
    // 窗
    bar(s, 292, 24, 180, 100, RGB(178, 112, 62));
    frame(s, 292, 24, 180, 100, RGB(40, 38, 30));
    for (int i = 1; i < 3; ++i) vline(s, 292 + i * 60, 24, 100, RGB(40, 38, 30));
    for (int i = 1; i < 2; ++i) hline(s, 292, 24 + i * 50, 180, RGB(40, 38, 30));
    // 墙
    bar(s, 0, 124, s.w, 146, RGB(54, 50, 40));
    for (int y = 128; y < 270; y += 12) hline(s, 0, y, s.w, RGB(46, 43, 35));
    // 桌子
    bar(s, 0, 174, s.w, 12, RGB(92, 72, 46));
    bar(s, 0, 186, s.w, 4, RGB(64, 50, 32));
    bar(s, 20, 190, 8, 80, RGB(56, 42, 28));
    bar(s, 452, 190, 8, 80, RGB(56, 42, 28));
    // 登记簿
    bar(s, 80, 140, 264, 40, RGB(170, 156, 118));
    bar(s, 86, 136, 252, 10, RGB(196, 180, 138));
    // 表格线
    for (int i = 0; i < 6; ++i) hline(s, 92, 146 + i * 6, 240, RGB(120, 108, 82));
    for (int i = 0; i < 9; ++i) vline(s, 96 + i * 30, 146, 28, RGB(120, 108, 82));
    // 字迹
    for (int i = 0; i < 3; ++i) {
        bar(s, 102 + i * 30, 150, 8, 2, RGB(60, 52, 38));
    }
    // 笔
    bline(s, 352, 136, 388, 118, RGB(48, 44, 38));
    bar(s, 386, 116, 6, 4, RGB(206, 176, 112));
    // 光
    glow(s, 380, 72, 54, RGB(240, 168, 96), 45);
    dust(s, 0, 18, 26, 73);
}

void scene_dawn(Surface& s) {
    grad_v(s, 0, 0, s.w, 176, RGB(38, 50, 64), RGB(236, 170, 108));
    glow(s, 320, 158, 90, RGB(255, 208, 150), 55);
    // 山
    for (int x = 0; x < s.w; ++x) {
        int h = 18 + (int)(sin(x * 0.012) * 11) + (int)(sin(x * 0.03 + 1) * 6);
        bar(s, x, 152 - h, 1, h + 24, RGB(44, 52, 54));
    }
    // 围墙与门
    bar(s, 0, 150, s.w, 84, RGB(58, 58, 48));
    for (int y = 154; y < 226; y += 8) hline(s, 0, y, s.w, RGB(48, 48, 40));
    bar(s, 154, 116, 172, 108, RGB(34, 40, 38));
    bar(s, 166, 124, 148, 100, RGB(24, 30, 29));
    // 门洞外的路
    for (int y = 160; y < 270; ++y) {
        int t = y - 160;
        int half = 44 + t;
        bar(s, 240 - half, y, half * 2, 1, RGB(108, 90, 66));
    }
    for (int y = 166; y < 262; y += 9) {
        int t = y - 160;
        int half = 44 + t;
        hline(s, 240 - half + 10, y, half * 2 - 20, RGB(94, 78, 58));
    }
    // 门框
    bar(s, 154, 116, 8, 108, RGB(26, 30, 28));
    bar(s, 318, 116, 8, 108, RGB(26, 30, 28));
    // 两个人
    figure(s, 208, 246, 58, RGB(40, 52, 44), P.green, 1);
    figure(s, 268, 250, 62, RGB(92, 78, 50), P.sodium, 2);
    // 土
    bar(s, 0, 250, s.w, 20, RGB(86, 70, 50));
    dust(s, 0, 14, 18, 79);
}

void scene_split(Surface& s) {
    scene_dawn(s);
    // 一半压暗
    for (int y = 0; y < s.h; ++y)
        for (int x = 0; x < s.w / 2; ++x)
            s.px[y * s.w + x] = dim(s.px[y * s.w + x], 120);
    vline(s, s.w / 2, 0, s.h, RGB(200, 170, 120));
    // 分开的两个人
    figure(s, 150, 240, 46, RGB(30, 38, 34), P.green, 1);
    figure(s, 320, 242, 48, RGB(50, 44, 32), P.sodium, 2);
}

// ---------- 人物立绘 ----------
struct Pen {
    Surface& s;
    int ox, oy;
    Pen(Surface& ss, int x, int y) : s(ss), ox(x), oy(y) {}
    void rect(int x, int y, int w, int h, DWORD c) { bar(s, ox + x, oy + y, w, h, c); }
    void pix(int x, int y, DWORD c) { px(s, ox + x, oy + y, c); }
    void ln(int x0, int y0, int x1, int y1, DWORD c) { bline(s, ox + x0, oy + y0, ox + x1, oy + y1, c); }
};

struct Dimmer {
    bool d;
    DWORD operator()(DWORD c) const { return d ? mixc(c, RGB(8, 10, 9), 120) : c; }
};

void portrait_face(Pen& p, const std::string& e, DWORD ink, DWORD skin2) {
    int ey = 27;
    if (e == "pain") {
        p.rect(47, ey + 2, 6, 1, ink);
        p.rect(67, ey + 2, 6, 1, ink);
        p.rect(47, 21, 6, 1, ink);
        p.rect(67, 21, 6, 1, ink);
        p.rect(55, 39, 7, 2, ink);
    } else if (e == "joke") {
        p.rect(47, ey, 5, 2, ink);
        p.rect(68, ey, 5, 2, ink);
        p.rect(47, 20, 6, 1, ink);
        p.rect(67, 22, 6, 1, ink);
        p.rect(54, 39, 9, 1, ink);
        p.rect(63, 38, 1, 1, ink);
    } else if (e == "uneasy") {
        p.rect(47, ey, 5, 3, ink);
        p.rect(68, ey, 5, 3, ink);
        p.rect(46, 21, 6, 1, ink);
        p.rect(67, 19, 6, 1, ink);
        p.rect(56, 39, 5, 2, ink);
    } else if (e == "cold" || e == "tense" || e == "archive") {
        p.rect(47, ey + 1, 6, 1, ink);
        p.rect(67, ey + 1, 6, 1, ink);
        p.rect(47, 22, 6, 1, ink);
        p.rect(67, 22, 6, 1, ink);
        p.rect(55, 39, 6, 1, ink);
    } else if (e == "dry") {
        p.rect(47, ey + 1, 6, 1, ink);
        p.rect(67, ey + 1, 6, 1, ink);
        p.rect(47, 22, 6, 1, ink);
        p.rect(67, 22, 6, 1, ink);
        p.rect(55, 39, 5, 1, ink);
    } else if (e == "quiet") {
        p.rect(47, ey + 2, 5, 1, ink);
        p.rect(68, ey + 2, 5, 1, ink);
        p.rect(47, 22, 5, 1, ink);
        p.rect(68, 22, 5, 1, ink);
        p.rect(56, 39, 4, 1, ink);
    } else if (e == "gentle" || e == "warm") {
        p.rect(47, ey + 1, 5, 1, ink);
        p.rect(68, ey + 1, 5, 1, ink);
        p.rect(47, 22, 5, 1, ink);
        p.rect(68, 22, 5, 1, ink);
        p.rect(53, 39, 9, 1, ink);
        p.rect(52, 38, 1, 1, ink);
        p.rect(62, 38, 1, 1, ink);
    } else {
        p.rect(47, ey, 5, 3, ink);
        p.rect(68, ey, 5, 3, ink);
        p.rect(47, 22, 6, 1, ink);
        p.rect(67, 22, 6, 1, ink);
        p.rect(55, 39, 6, 1, ink);
    }
    p.rect(59, 31, 2, 3, skin2);
}

void render_portrait(Surface& s, int x, int y, const std::string& who, const std::string& emote, bool dim) {
    Pen p(s, x, y);
    Dimmer D;
    D.d = dim;
    DWORD skin = D(RGB(176, 166, 142));
    DWORD skin2 = D(RGB(126, 118, 98));
    DWORD ink = D(RGB(16, 18, 16));
    DWORD hair = D(RGB(34, 34, 30));
    DWORD shirt = D(RGB(206, 202, 186));
    DWORD coat = D(RGB(56, 70, 56));
    DWORD coat2 = D(RGB(74, 92, 74));
    DWORD accent = D(RGB(158, 198, 162));

    if (who == "ZJX") {
        coat = D(RGB(118, 92, 42));
        coat2 = D(RGB(146, 114, 54));
        accent = D(RGB(224, 188, 106));
    } else if (who == "LSZ") {
        coat = D(RGB(66, 70, 68));
        coat2 = D(RGB(92, 96, 92));
        accent = D(RGB(230, 232, 224));
        hair = D(RGB(46, 46, 42));
    } else if (who == "DYP") {
        coat = D(RGB(82, 76, 58));
        coat2 = D(RGB(104, 96, 72));
        accent = D(RGB(196, 140, 92));
    } else if (who == "LJX") {
        coat = D(RGB(84, 82, 68));
        coat2 = D(RGB(104, 100, 82));
        accent = D(RGB(198, 178, 136));
    }

    // 肩线和外套
    p.rect(26, 56, 68, 8, coat);
    p.rect(16, 64, 88, 8, coat);
    p.rect(8, 72, 104, 58, coat);
    p.rect(0, 94, 8, 36, coat2);
    p.rect(112, 94, 8, 36, coat2);
    p.rect(30, 72, 60, 58, coat2);
    // 脖子先画，头部盖住上沿，避免头颈分离
    p.rect(52, 38, 16, 22, skin2);

    if (who == "ZJX") {
        // 短发和刘海，不戴兜帽
        p.rect(42, 10, 36, 28, skin);
        p.rect(43, 38, 34, 6, skin);
        p.rect(46, 44, 28, 4, skin);
        p.rect(38, 26, 4, 6, skin);
        p.rect(78, 26, 4, 6, skin);
        p.rect(38, 0, 44, 10, hair);
        p.rect(36, 10, 7, 24, hair);
        p.rect(77, 10, 7, 24, hair);
        p.rect(42, 10, 36, 6, hair);
        p.rect(40, 14, 10, 5, hair);
        p.rect(70, 14, 10, 4, hair);
        p.rect(64, 12, 8, 3, hair);
        p.rect(56, 0, 9, 4, hair);
        p.ln(50, 52, 58, 72, accent);
        p.ln(70, 52, 62, 72, accent);
        p.rect(55, 72, 10, 5, accent);
        p.ln(24, 62, 86, 130, D(RGB(70, 54, 34)));
    } else if (who == "LSZ") {
        // 制服帽与白手套
        p.rect(42, 10, 36, 28, skin);
        p.rect(43, 38, 34, 6, skin);
        p.rect(46, 44, 28, 4, skin);
        p.rect(38, 0, 44, 9, coat2);
        p.rect(34, 9, 52, 4, coat);
        p.rect(32, 13, 56, 3, ink);
        p.rect(40, 18, 4, 20, hair);
        p.rect(76, 18, 4, 20, hair);
        p.rect(50, 56, 20, 18, shirt);
        p.rect(59, 58, 2, 18, ink);
        p.rect(8, 102, 10, 8, shirt);
        p.rect(102, 102, 10, 8, shirt);
        p.rect(38, 26, 4, 6, skin);
        p.rect(78, 26, 4, 6, skin);
    } else if (who == "DYP") {
        p.rect(42, 12, 36, 32, skin);
        p.rect(40, 0, 40, 8, coat2);
        p.rect(36, 8, 48, 3, ink);
        p.rect(44, 36, 32, 14, D(RGB(150, 146, 130)));
        p.rect(38, 26, 4, 6, skin2);
        p.rect(78, 26, 4, 6, skin2);
    } else if (who == "CHR") {
        p.rect(46, 6, 28, 4, skin);
        p.rect(42, 10, 36, 28, skin);
        p.rect(43, 38, 34, 6, skin);
        p.rect(46, 44, 28, 4, skin);
        p.rect(42, 30, 1, 8, skin2);
        p.rect(77, 30, 1, 8, skin2);
        p.rect(38, 26, 4, 6, skin);
        p.rect(78, 26, 4, 6, skin);
        // 低马尾
        p.rect(38, 0, 44, 10, hair);
        p.rect(36, 10, 6, 24, hair);
        p.rect(78, 10, 6, 24, hair);
        p.rect(42, 10, 36, 5, hair);
        p.rect(80, 16, 8, 40, hair);
        p.rect(84, 42, 6, 22, hair);
        // 耳机
        p.rect(38, 0, 44, 3, accent);
        p.rect(32, 24, 8, 14, accent);
        p.rect(80, 24, 8, 14, accent);
        // 胸前的两支笔
        p.rect(36, 76, 3, 15, D(RGB(178, 58, 46)));
        p.rect(40, 76, 3, 15, D(RGB(72, 106, 168)));
        // 登记夹
        p.rect(88, 94, 22, 28, D(RGB(138, 128, 98)));
        p.rect(91, 98, 16, 2, D(RGB(96, 88, 68)));
        p.rect(91, 104, 16, 2, D(RGB(96, 88, 68)));
        p.rect(91, 110, 16, 2, D(RGB(96, 88, 68)));
    } else {
        p.rect(46, 6, 28, 4, skin);
        p.rect(42, 10, 36, 28, skin);
        p.rect(43, 38, 34, 6, skin);
        p.rect(46, 44, 28, 4, skin);
        p.rect(42, 30, 1, 8, skin2);
        p.rect(77, 30, 1, 8, skin2);
        p.rect(38, 26, 4, 6, skin);
        p.rect(78, 26, 4, 6, skin);
        p.rect(38, 0, 44, 10, hair);
        p.rect(36, 10, 7, 24, hair);
        p.rect(77, 10, 7, 24, hair);
        p.rect(42, 10, 36, 6, hair);
        p.ln(26, 60, 86, 130, D(RGB(70, 58, 40)));
    }

    portrait_face(p, emote, ink, skin2);
}

} // namespace

namespace art {

static Surface cache;
static std::string cache_key;
#ifdef _WIN32
static HFONT g_fonts[FONT_COUNT];
#endif
static const int kFontHeights[FONT_COUNT] = { 12, 10, 22, 46 };

void init() {
    init_palette();
#ifdef _WIN32
    HDC dc = GetDC(NULL);
    int weights[FONT_COUNT] = { FW_NORMAL, FW_NORMAL, FW_BOLD, FW_BOLD };
    for (int i = 0; i < FONT_COUNT; ++i) {
        g_fonts[i] = CreateFontW(-kFontHeights[i], 0, 0, 0, weights[i], FALSE, FALSE, FALSE,
                                 GB2312_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
                                 L"SimSun");
    }
    ReleaseDC(NULL, dc);
#else
    onfont_android::init();
#endif
    cache.create(VN_W, VN_H);
}

void shutdown() {
#ifdef _WIN32
    for (int i = 0; i < FONT_COUNT; ++i) {
        if (g_fonts[i]) DeleteObject(g_fonts[i]);
        g_fonts[i] = 0;
    }
#else
    onfont_android::shutdown();
#endif
    cache.destroy();
}

void draw_text(Surface& s, int x, int y, const std::wstring& text, COLORREF col, FontId font, bool shadow) {
#ifdef _WIN32
    if (text.empty() || !s.dc) return;
    HGDIOBJ old = SelectObject(s.dc, g_fonts[font]);
    SetTextColor(s.dc, vn_ref(col));
    if (shadow) {
        SetTextColor(s.dc, vn_ref(RGB(6, 8, 8)));
        TextOutW(s.dc, x + 1, y + 1, text.c_str(), (int)text.size());
        SetTextColor(s.dc, vn_ref(col));
    }
    TextOutW(s.dc, x, y, text.c_str(), (int)text.size());
    SelectObject(s.dc, old);
#else
    if (text.empty() || !s.px) return;
    onfont_android::draw_text(s, x, y, text, col, kFontHeights[font], shadow);
#endif
}

void draw_text8(Surface& s, int x, int y, const std::wstring& text, COLORREF col, FontId font, bool shadow) {
    draw_text(s, x, y, text, col, font, shadow);
}

int text_width(Surface& s, const std::wstring& text, FontId font) {
#ifdef _WIN32
    HGDIOBJ old = SelectObject(s.dc, g_fonts[font]);
    SIZE sz;
    sz.cx = 0;
    GetTextExtentPoint32W(s.dc, text.c_str(), (int)text.size(), &sz);
    SelectObject(s.dc, old);
    return sz.cx;
#else
    (void)s;
    return onfont_android::text_width(text, kFontHeights[font]);
#endif
}

int draw_wrapped(Surface& s, int x, int y, int maxw, const std::wstring& text,
                 int reveal, COLORREF col, FontId font, int lineh, int maxlines) {
#ifndef _WIN32
    if (!s.px) return 0;
    return onfont_android::draw_wrapped(s, x, y, maxw, text, reveal, col, kFontHeights[font], lineh, maxlines);
#else
    if (!s.dc) return 0;
    HGDIOBJ old = SelectObject(s.dc, g_fonts[font]);
    SetTextColor(s.dc, vn_ref(col));
    int cx = x, cy = y, line = 0, drawn = 0;
    for (size_t i = 0; i < text.size() && line < maxlines; ++i) {
        wchar_t ch = text[i];
        if (ch == L'\n') {
            cx = x; cy += lineh; ++line; continue;
        }
        wchar_t buf[2] = { ch, 0 };
        SIZE sz;
        GetTextExtentPoint32W(s.dc, buf, 1, &sz);
        if (cx + sz.cx > x + maxw) {
            cx = x; cy += lineh; ++line;
            if (line >= maxlines) break;
        }
        if (drawn < reveal) {
            SetTextColor(s.dc, vn_ref(RGB(6, 8, 8)));
            TextOutW(s.dc, cx + 1, cy + 1, buf, 1);
            SetTextColor(s.dc, vn_ref(col));
            TextOutW(s.dc, cx, cy, buf, 1);
            ++drawn;
        }
        cx += sz.cx;
    }
    SelectObject(s.dc, old);
    return cy + lineh;
#endif
}

void panel(Surface& s, int x, int y, int w, int h, DWORD fill, DWORD border) {
    bar(s, x, y, w, h, fill);
    frame(s, x, y, w, h, border);
    hline(s, x + 1, y + 1, w - 2, mixc(fill, RGB(190, 180, 150), 22));
}

void draw_portrait(Surface& s, int x, int y, const std::string& speaker,
                   const std::string& emote, bool dim) {
    render_portrait(s, x, y, speaker, emote, dim);
}

void render_scene(Surface& s, const std::string& key) {    if (key == "black") scene_black(s);
    else if (key == "title") scene_title(s);
    else if (key == "road") scene_road(s);
    else if (key == "gate") scene_gate(s);
    else if (key == "tunnel") scene_tunnel(s);
    else if (key == "street") scene_street(s);
    else if (key == "house") scene_house(s);
    else if (key == "registry") scene_registry(s);
    else if (key == "workshop") scene_workshop(s);
    else if (key == "power") scene_power(s);
    else if (key == "belt") scene_belt(s);
    else if (key == "fork") scene_fork(s);
    else if (key == "pipe") scene_pipe(s);
    else if (key == "outpost") scene_outpost(s);
    else if (key == "station") scene_station(s);
    else if (key == "station_night") scene_station_night(s);
    else if (key == "concourse") scene_concourse(s);
    else if (key == "booth") scene_booth(s);
    else if (key == "lobby") scene_lobby(s);
    else if (key == "archive") scene_archive(s);
    else if (key == "gatehouse") scene_gatehouse(s);
    else if (key == "corridor") scene_corridor(s);
    else if (key == "substation") scene_substation(s);
    else if (key == "substation_dim") scene_substation_dim(s);
    else if (key == "ledger") scene_ledger(s);
    else if (key == "dawn") scene_dawn(s);
    else if (key == "split") scene_split(s);
    else scene_black(s);
    // 统一抬一档中间调，避免低分辨率下整屏糊成黑
    if (key != "black") {
        for (int i = 0; i < s.w * s.h; ++i) {
            DWORD c = s.px[i];
            int r = vn_r(c) * 118 / 100 + 14;
            int g = vn_g(c) * 118 / 100 + 14;
            int b = vn_b(c) * 118 / 100 + 14;
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            s.px[i] = RGB(r, g, b);
        }
    }
}

void render_background(const std::string& key, DWORD t) {
    if (key != cache_key) {
        render_scene(cache, key);
        cache_key = key;
    }
    // 直接把缓存拷到屏幕，屏幕由 Game 提供
    // 这里通过全局指针不合适，改用 render 到调用方 Surface
    (void)t;
}

// 供 Game 调用的版本
static Surface g_bg;
static std::string g_bg_key;
static bool g_split = false;

void render_bg_to(Surface& s, const std::string& key) {
    if (key != g_bg_key || g_bg.w == 0) {
        if (g_bg.w == 0) g_bg.create(VN_W, VN_H);
        render_scene(g_bg, key);
        g_bg_key = key;
    }
    s.blit_from(g_bg, 0, 0);
}

static bool interior_key(const std::string& k) {
    return k == "house" || k == "registry" || k == "workshop" || k == "power" ||
           k == "pipe" || k == "outpost" || k == "booth" || k == "lobby" ||
           k == "archive" || k == "gatehouse" || k == "corridor" ||
           k == "substation" || k == "substation_dim" || k == "ledger" ||
           k == "tunnel";
}

void render_weather(Surface& s, const std::string& key, DWORD t, bool battle) {
    if (key == "black") return;
    // 浮尘
    int n = interior_key(key) ? 22 : 12;
    dust(s, t, n, interior_key(key) ? 34 : 22, (int)(key.size() * 7 + key[0]));
    // 烟
    if (key == "title") {
        smoke(s, 364, 110, t, RGB(44, 42, 38));
        smoke(s, 120, 130, t + 600, RGB(40, 38, 34));
    } else if (key == "road") {
        smoke(s, 302, 92, t, RGB(38, 36, 32));
        smoke(s, 336, 92, t + 400, RGB(34, 33, 30));
    } else if (key == "dawn" || key == "split") {
        smoke(s, 60, 120, t, RGB(56, 50, 40));
    }
    // 滴水
    if (key == "station" || key == "station_night" || key == "pipe") {
        for (int i = 0; i < 6; ++i) {
            int x = 70 + i * 67;
            int y = 62 + (int)((t / 12 + i * 40) % 150);
            vline(s, x, y, 4, RGB(58, 70, 68));
            if (y + 4 < 240 && BAYER[y & 3][x & 3] < 8) px(s, x, y + 4, RGB(50, 62, 60));
        }
    }
    // 红色警示灯的呼吸
    if (key == "workshop" || key == "substation" || key == "substation_dim") {
        int pulse = (int)((sin(t / 700.0) * 0.5 + 0.5) * 34) + 10;
        for (int y = 50; y < 210; ++y) {
            for (int x = 380; x < 470; ++x) {
                if (BAYER[y & 3][x & 3] < pulse / 8)
                    px(s, x, y, mixc(s.px[y * s.w + x], RGB(150, 40, 30), 26));
            }
        }
    }
    // 战斗余烬
    if (battle) {
        for (int i = 0; i < 14; ++i) {
            int x = (i * 97 + (int)(t / 23)) % VN_W;
            int y = 170 - (int)((t / 9 + i * 31) % 90);
            if (BAYER[y & 3][x & 3] < 6) px(s, x, y, RGB(180, 90, 46));
        }
    }
    if (g_split) split_tint(s, 34);
}

void battle_overlay(Surface& s, DWORD t, bool active) {
    if (!active) return;
    int cx = 240, cy = 150;
    DWORD col = RGB(180, 78, 56);
    // 四角括号
    hline(s, 10, 12, 16, col); vline(s, 10, 12, 10, col);
    hline(s, 454, 12, 16, col); vline(s, 469, 12, 10, col);
    hline(s, 10, 242, 16, col); vline(s, 10, 232, 10, col);
    hline(s, 454, 242, 16, col); vline(s, 469, 232, 10, col);
    // 准星
    hline(s, cx - 7, cy, 5, RGB(210, 120, 90));
    hline(s, cx + 3, cy, 5, RGB(210, 120, 90));
    vline(s, cx, cy - 7, 5, RGB(210, 120, 90));
    vline(s, cx, cy + 3, 5, RGB(210, 120, 90));
    px(s, cx, cy, RGB(240, 190, 150));
    // 弹匣刻度
    for (int i = 0; i < 12; ++i) {
        int x = 20 + i * 5;
        hline(s, x, 252, 3, i < 7 ? RGB(180, 90, 60) : RGB(70, 54, 46));
    }
    // 红色边缘
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            int dx = abs(x - 240), dy = abs(y - 135);
            if (dx > 200 || dy > 110) {
                int a = (dx - 200) + (dy - 110);
                if (a > 0 && BAYER[y & 3][x & 3] < a / 5)
                    px(s, x, y, mixc(s.px[y * s.w + x], RGB(120, 30, 24), 40));
            }
        }
    }
    art::draw_text(s, 20, 238, u8_to_w("交火"), RGB(190, 100, 70), FONT_TINY, true);
    (void)t;
}

void fade(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    if (alpha > 255) alpha = 255;
    for (int i = 0; i < s.w * s.h; ++i)
        s.px[i] = mixc(s.px[i], RGB(3, 5, 5), (int)alpha);
}

void flash(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    if (alpha > 255) alpha = 255;
    for (int i = 0; i < s.w * s.h; ++i)
        s.px[i] = mixc(s.px[i], RGB(240, 236, 216), (int)alpha);
}

void gray(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    if (alpha > 255) alpha = 255;
    for (int i = 0; i < s.w * s.h; ++i) {
        DWORD c = s.px[i];
        int g = (vn_r(c) * 30 + vn_g(c) * 59 + vn_b(c) * 11) / 100;
        s.px[i] = mixc(c, RGB(g, g, g), (int)alpha);
    }
}

void scanlines(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    for (int y = 0; y < s.h; y += 3) {
        for (int x = 0; x < s.w; ++x)
            s.px[y * s.w + x] = mixc(s.px[y * s.w + x], RGB(0, 0, 0), (int)alpha);
    }
}

void vignette(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    int cx = s.w / 2, cy = s.h / 2;
    int maxd = 310;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            int dx = x - cx, dy = y - cy;
            int d = (int)(sqrt((double)(dx * dx + dy * dy)) * 255 / maxd);
            if (d > 135) {
                int a = (d - 135) * (int)alpha / 120;
                s.px[y * s.w + x] = mixc(s.px[y * s.w + x], RGB(0, 0, 0), a);
            }
        }
    }
}

void glitch(Surface& s, DWORD elapsed, DWORD duration, DWORD seed) {
    if (elapsed > duration) return;
    static std::vector<DWORD> tmp;
    if ((int)tmp.size() < s.w) tmp.resize(s.w);
    int slices = 3 + (int)(elapsed / 40) % 4;
    for (int k = 0; k < slices; ++k) {
        int y0 = (int)((seed * 37 + k * 61 + elapsed / 7) % s.h);
        int h = 2 + (int)((seed + k * 13) % 7);
        int off = (int)((seed * 11 + k * 29 + elapsed / 5) % 13) - 6;
        for (int y = y0; y < y0 + h && y < s.h; ++y) {
            for (int x = 0; x < s.w; ++x) tmp[x] = s.px[y * s.w + x];
            for (int x = 0; x < s.w; ++x) {
                int sx = x + off;
                if (sx < 0) sx = 0;
                if (sx >= s.w) sx = s.w - 1;
                s.px[y * s.w + x] = tmp[sx];
            }
        }
    }
    for (int k = 0; k < 8; ++k) {
        int y = (int)((seed * 17 + k * 41 + elapsed / 9) % s.h);
        int x = (int)((seed * 23 + k * 53 + elapsed / 3) % s.w);
        int w = 10 + (k * 17) % 60;
        hline(s, x, y, w, (k % 2) ? RGB(150, 40, 34) : RGB(80, 150, 140));
    }
}

void tap_effect(Surface& s, DWORD elapsed) {
    if (elapsed < 220) {
        flash(s, 220 - (int)elapsed);
    } else if (elapsed < 2400) {
        glitch(s, elapsed, 2400, 77);
        gray(s, 40);
    }
}

void split_tint(Surface& s, DWORD alpha) {
    if (alpha == 0) return;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            if (x < s.w / 2) {
                if (BAYER[y & 3][x & 3] < (int)alpha / 10)
                    s.px[y * s.w + x] = mixc(s.px[y * s.w + x], RGB(30, 90, 64), 50);
            } else {
                if (BAYER[y & 3][x & 3] < (int)alpha / 10)
                    s.px[y * s.w + x] = mixc(s.px[y * s.w + x], RGB(150, 100, 40), 50);
            }
        }
    }
    vline(s, s.w / 2, 0, s.h, RGB(120, 110, 80));
}

void reset_tint() { g_split = false; }
void set_split(bool on) { g_split = on; }

} // namespace art

