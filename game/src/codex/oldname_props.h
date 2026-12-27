// 旧名字 立绘代码块：12 组道具与图标（旧旗、选择之徽、字盘、静默钟、镜子、工牌、怀表、钟舌）。
// 全部 192x192 透明底，用同一套像素光栅器绘制。旧旗与选择之徽均为虚构设计。
#pragma once

#include "oldname_character.h"

inline void roundRect(Canvas& c, int x0, int y0, int x1, int y1, int r, RGBA col) {
    rect(c, x0 + r, y0, x1 - r, y1, col);
    rect(c, x0, y0 + r, x1, y1 - r, col);
    for (int i = 0; i <= r; ++i)
        for (int j = 0; j <= r; ++j)
            if ((i - r) * (i - r) + (j - r) * (j - r) <= r * r) {
                c.blend(x0 + i, y0 + j, col);
                c.blend(x1 - i, y0 + j, col);
                c.blend(x0 + i, y1 - j, col);
                c.blend(x1 - i, y1 - j, col);
            }
}

inline void dashH(Canvas& c, int x0, int x1, int y, RGBA col, int on = 3, int off = 3, int thick = 1) {
    for (int x = x0; x <= x1; ++x) {
        int k = (x - x0) % (on + off);
        if (k < on)
            for (int t = 0; t < thick; ++t) c.blend(x, y + t, col);
    }
}

inline void dashV(Canvas& c, int x, int y0, int y1, RGBA col, int on = 3, int off = 3, int thick = 1) {
    for (int y = y0; y <= y1; ++y) {
        int k = (y - y0) % (on + off);
        if (k < on)
            for (int t = 0; t < thick; ++t) c.blend(x + t, y, col);
    }
}

// 齿轮：内空外齿，供旧旗中心使用。
inline void drawGear(Canvas& c, double cx, double cy, double rIn, double rOut, int teeth, RGBA col, RGBA hi, RGBA sh) {
    int R = int(std::ceil(rOut + 9));
    for (int y = int(cy) - R; y <= int(cy) + R; ++y) {
        for (int x = int(cx) - R; x <= int(cx) + R; ++x) {
            double dx = x - cx, dy = y - cy;
            double r = std::sqrt(dx * dx + dy * dy);
            double a = std::atan2(dy, dx);
            double tooth = std::cos(a * teeth);
            double lim = rOut + (tooth > 0.05 ? 5.0 : 0.0);
            if (r > lim || r < rIn) continue;
            RGBA cc = col;
            double lit = (dx + dy) / (r + 0.001);
            if (r > lim - 1.8 || r < rIn + 1.6) cc = sh;
            else if (lit < -0.35) cc = hi;
            else if (lit > 0.35) cc = mixc(col, sh, 0.55);
            c.blend(x, y, cc);
        }
    }
}

// 锤子与镰刀，交叉放在齿轮里。不是任何现实徽记的照搬。
inline void drawHammerSickle(Canvas& c, double cx, double cy, RGBA gold, RGBA hi, RGBA sh, RGBA edge) {
    // 锤柄。
    line(c, int(cx - 14), int(cy + 15), int(cx + 9), int(cy - 10), edge, 7);
    line(c, int(cx - 14), int(cy + 15), int(cx + 9), int(cy - 10), gold, 4);
    line(c, int(cx - 13), int(cy + 13), int(cx + 8), int(cy - 9), hi, 1);
    // 锤头。
    line(c, int(cx + 3), int(cy - 16), int(cx + 16), int(cy - 6), edge, 10);
    line(c, int(cx + 3), int(cy - 16), int(cx + 16), int(cy - 6), gold, 7);
    line(c, int(cx + 4), int(cy - 16), int(cx + 12), int(cy - 10), hi, 2);
    line(c, int(cx + 12), int(cy - 9), int(cx + 16), int(cy - 6), sh, 2);
    // 镰刀：弯月刃与短柄。
    std::vector<Pt> arc, arc2;
    for (int deg = 196; deg <= 344; deg += 6) {
        double a = deg * 3.14159265 / 180.0;
        arc.push_back(Pt{int(cx - 1 + 15 * std::cos(a)), int(cy - 2 + 15 * std::sin(a))});
        arc2.push_back(Pt{int(cx - 1 + 12 * std::cos(a)), int(cy - 1 + 12 * std::sin(a))});
    }
    polyline(c, arc, edge, 7);
    polyline(c, arc, gold, 4);
    for (size_t i = 0; i + 1 < arc2.size(); ++i) line(c, arc2[i].x, arc2[i].y, arc2[i + 1].x, arc2[i + 1].y, sh, 1);
    for (size_t i = 2; i + 2 < arc.size(); ++i) line(c, arc[i].x - 1, arc[i].y - 1, arc[i + 1].x - 1, arc[i + 1].y - 1, hi, 1);
    // 镰刀柄，斜向左下。
    line(c, int(cx - 15), int(cy - 5), int(cx - 21), int(cy + 11), edge, 7);
    line(c, int(cx - 15), int(cy - 5), int(cx - 21), int(cy + 11), gold, 4);
    line(c, int(cx - 16), int(cy - 4), int(cx - 21), int(cy + 9), hi, 1);
    // 交叉点的一颗铆钉。
    ellipse(c, cx - 2, cy + 2, 2.6, 2.6, edge);
    ellipse(c, cx - 2, cy + 2, 1.6, 1.6, hi);
}

// 12A 旧旗：深红底、中心金色齿轮、齿轮中交叉锤镰、下方初升太阳；无五角星、建筑、麦穗、绶带。
inline void iconFlag(Canvas& c) {
    // 旗杆与杆顶。
    rect(c, 26, 30, 33, 180, rgb(0x2A1C12));
    rect(c, 27, 30, 31, 180, rgb(0x7A5232));
    rect(c, 27, 30, 28, 180, rgb(0xA87A4C));
    for (int y = 44; y < 176; y += 24) rect(c, 27, y, 31, y + 1, rgb(0x5A3A22));
    ellipse(c, 29, 25, 8, 8, rgb(0x2A1C12));
    ellipse(c, 29, 25, 6.4, 6.4, rgb(0xD9A441));
    ellipse(c, 27, 23, 2.6, 2.6, rgb(0xF8E0A0));
    ellipse(c, 29, 25, 3.0, 3.0, rgb(0x9C7026));
    rect(c, 27, 34, 31, 38, rgb(0x9C7026));

    // 旗面：旧被面一样的深红布，略有起伏。
    std::vector<Pt> cloth = {{36, 40}, {176, 44}, {178, 146}, {36, 150}};
    poly(c, cloth, rgb(0x6E141B));
    std::vector<Pt> inner = {{39, 43}, {173, 47}, {175, 143}, {39, 147}};
    poly(c, inner, rgb(0x8E1F24));
    // 被面拼缝与深浅。
    for (int k = 0; k < 4; ++k) {
        int y = 58 + k * 24;
        line(c, 38, y, 174, y + 2, rgb(0x7A181E), 2);
        line(c, 38, y + 2, 174, y + 4, rgb(0xA22A2E), 1);
    }
    for (int k = 0; k < 3; ++k) {
        int x = 70 + k * 34;
        line(c, x, 42, x + 1, 146, rgb(0x7A181E), 1);
        line(c, x + 2, 42, x + 3, 146, rgb(0xA22A2E), 1);
    }
    // 布面的旧色斑与褶皱阴影。
    ellipse(c, 152, 64, 17, 24, fade(rgb(0x6E141B), 70));
    ellipse(c, 58, 128, 18, 16, fade(rgb(0x6E141B), 70));
    ellipse(c, 100, 96, 42, 38, fade(rgb(0x9E262A), 80));
    speckle(c, 40, 44, 173, 146, fade(rgb(0x5E1016), 110), 55, 2001);
    speckle(c, 40, 44, 173, 146, fade(rgb(0xC4604A), 80), 18, 2002);
    // 四周针脚。
    dashH(c, 43, 171, 47, rgb(0xE8C98A), 4, 3);
    dashH(c, 43, 171, 143, rgb(0xE8C98A), 4, 3);
    dashV(c, 42, 51, 139, rgb(0xE8C98A), 4, 3);
    dashV(c, 172, 51, 139, rgb(0xE8C98A), 4, 3);

    // 中心齿轮与锤镰。
    drawGear(c, 104, 82, 19, 27, 10, rgb(0xD9A441), rgb(0xF6D37A), rgb(0x9C7026));
    ellipseRing(c, 104, 82, 18.4, 18.4, 1.4, rgb(0x7A541E));
    drawHammerSickle(c, 104, 83, rgb(0xD9A441), rgb(0xF8DC8E), rgb(0x9C7026), rgb(0x5E3E14));

    // 初升太阳：半圆与光芒。
    double sx = 104, sy = 126;
    for (int y = int(sy) - 16; y <= int(sy) + 2; ++y) {
        for (int x = int(sx) - 18; x <= int(sx) + 18; ++x) {
            double dx = x - sx, dy = y - sy;
            if (dx * dx + dy * dy <= 15 * 15 && y <= sy + 1) {
                RGBA col = (y < sy - 6) ? rgb(0xF2C45A) : rgb(0xD9A441);
                c.blend(x, y, col);
            }
        }
    }
    for (int k = 0; k < 9; ++k) {
        double a = (14.0 + k * 19.0) * 3.14159265 / 180.0;
        int x0 = int(sx + 18 * std::cos(a)), y0 = int(sy - 1 - 18 * std::sin(a));
        int x1 = int(sx + 25 * std::cos(a)), y1 = int(sy - 1 - 25 * std::sin(a));
        line(c, x0, y0, x1, y1, rgb(0xF2C45A), 2);
    }
    line(c, 88, 126, 120, 126, rgb(0x7A541E), 2);

    // 旗角绣“赤旌”，底边绣名字的针脚。
    drawText(c, 140, 125, "赤旌", rgb(0xF2D890), 1);
    for (int k = 0; k < 8; ++k) {
        int x = 44 + k * 8;
        line(c, x, 139, x + 4, 139, rgb(0xE8C98A), 1);
        line(c, x + 1, 140, x + 4, 140, rgb(0xB98A4A), 1);
    }
    // 旗面高光：斜向折痕。
    for (int k = 0; k < 3; ++k) {
        int x = 58 + k * 38;
        line(c, x, 52, x - 8, 138, fade(rgb(0xF0D8A0), 40), 2);
    }
}

// 12B 选择之徽：白底、蓝圆、金色对勾。虚构的官方标志，不似任何现实标志。
inline void iconChoice(Canvas& c) {
    // 衬底与投影。
    roundRect(c, 20, 28, 178, 174, 14, fade(rgb(0x2A2018), 70));
    roundRect(c, 16, 22, 174, 168, 14, rgb(0x2A2018));
    roundRect(c, 18, 24, 172, 166, 12, rgb(0xF2EFE6));
    // 布的纹理与折痕。
    for (int k = 0; k < 18; ++k) {
        int y = 30 + k * 8;
        line(c, 24, y, 166, y + (k % 2 ? 1 : -1), fade(rgb(0xCFC8B8), 90), 1);
    }
    speckle(c, 22, 28, 168, 162, fade(rgb(0xD8D2C2), 130), 60, 2011);
    speckle(c, 22, 28, 168, 162, fade(rgb(0xFFFFFF), 140), 45, 2012);
    // 蓝圆。
    ellipse(c, 96, 96, 60, 60, rgb(0x1E4078));
    ellipse(c, 96, 96, 58, 58, rgb(0x2E5FA3));
    ellipseRing(c, 96, 96, 50, 50, 1.6, fade(rgb(0x8FB4E8), 160));
    ellipse(c, 86, 82, 44, 42, fade(rgb(0x4A7CC0), 90));
    // 金色对勾。
    std::vector<Pt> chk = {{64, 98}, {88, 124}, {136, 64}};
    polyline(c, chk, rgb(0x5E4214), 15);
    polyline(c, chk, rgb(0xD9A441), 11);
    polyline(c, {{65, 97}, {88, 122}}, rgb(0xF8DC8E), 3);
    polyline(c, {{146, 50}, {158, 42}}, rgb(0xF8DC8E), 2);
    polyline(c, {{144, 56}, {153, 58}}, rgb(0xF8DC8E), 2);
    // 四角的小圆钉。
    for (int sx = 0; sx < 2; ++sx)
        for (int sy = 0; sy < 2; ++sy) {
            int px = sx ? 162 : 30, py = sy ? 154 : 38;
            ellipse(c, px, py, 3.0, 3.0, rgb(0x9C7026));
            ellipse(c, px - 0.5, py - 0.5, 1.8, 1.8, rgb(0xE8C070));
        }
    // 底边细线，像票证的防伪边。
    for (int x = 34; x <= 158; x += 8) {
        rect(c, x, 160, x + 3, 161, rgb(0xB8B0A0));
        rect(c, x + 4, 160, x + 5, 161, rgb(0x8A8272));
    }
}

// 12C 字盘：木格 5x5，旧铅字，磨损边角。
inline void iconTray(Canvas& c) {
    roundRect(c, 12, 14, 180, 180, 8, rgb(0x1E1610));
    roundRect(c, 14, 12, 178, 178, 8, rgb(0x7A5232));
    roundRect(c, 17, 15, 175, 175, 6, rgb(0x6A4428));
    roundRect(c, 22, 20, 170, 170, 3, rgb(0x2A2018));
    // 木框高光与磨损。
    line(c, 20, 17, 172, 17, rgb(0xA87A4C), 2);
    line(c, 18, 20, 18, 170, rgb(0x9A6E42), 2);
    line(c, 24, 173, 168, 173, rgb(0x4A2E1A), 2);
    speckle(c, 16, 14, 176, 176, fade(rgb(0x3A2416), 130), 50, 2021);
    speckle(c, 16, 14, 176, 176, fade(rgb(0xC89A62), 90), 25, 2022);

    const char* chars[25] = {
        "赤", "旌", "劳", "动", "者",
        "共", "和", "国", "工", "人",
        "民", "新", "字", "名", "旧",
        "日", "月", "山", "水", "火",
        "木", "金", "土", "天", "地",
    };
    // 25 个铅字格。
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            int x = 24 + col * 29, y = 24 + row * 29;
            int w = 26, h = 26;
            // 字格阴影与铅块。
            rect(c, x, y, x + w, y + h, rgb(0x14100E));
            rect(c, x + 1, y + 1, x + w - 1, y + h - 1, rgb(0x5A5E66));
            rect(c, x + 2, y + 2, x + w - 2, y + h - 2, rgb(0x747A84));
            rect(c, x + 3, y + 3, x + w - 3, y + h - 3, rgb(0x4A4E56));
            // 斜切高光与边角磨损。
            line(c, x + 3, y + 4, x + 3, y + h - 5, rgb(0x9AA0A8), 1);
            line(c, x + 4, y + 3, x + w - 6, y + 3, rgb(0x8A9098), 1);
            line(c, x + 5, y + h - 4, x + w - 4, y + h - 4, rgb(0x2E3238), 1);
            rect(c, x + w - 4, y + 5, x + w - 4, y + h - 5, rgb(0x33373E));
            // 凸起的铅字。
            const char* g = chars[row * 5 + col];
            int tw = textWidth(g, 1);
            drawText(c, x + (w - tw) / 2, y + 7, g, rgb(0x3A3E46), 1);
            drawText(c, x + (w - tw) / 2 - 1, y + 6, g, rgb(0xE8DFC4), 1);
            // 个别字块缺角或沾墨。
            if ((row * 5 + col) == 3 || (row * 5 + col) == 10) {
                P(c, {{x + 1, y + 1}, {x + 6, y + 1}, {x + 1, y + 6}}, rgb(0x1E1A18));
            }
            if ((row * 5 + col) == 7 || (row * 5 + col) == 18) {
                speckle(c, x + 2, y + 2, x + w - 2, y + h - 2, fade(rgb(0x1E1A18), 150), 180, 2030 + row * 5 + col);
            }
        }
    }
    // 框角的小铜钉。
    for (int k = 0; k < 4; ++k) {
        int px = (k % 2) ? 166 : 26, py = (k / 2) ? 166 : 26;
        ellipse(c, px, py, 2.4, 2.4, rgb(0x9C7026));
        ellipse(c, px - 0.5, py - 0.5, 1.3, 1.3, rgb(0xE8C070));
    }
}

// 12D 静默钟：青铜色合金钟，90 道细纹，钟面刻旧国名八个字的位置，钟舌是“国”字铅块。
inline void iconBell(Canvas& c) {
    RGBA bronze = rgb(0x7A6A54), hi = rgb(0xB8A47E), sh = rgb(0x4E4234), edge = rgb(0x231C14);
    // 顶部木梁与吊环。
    rect(c, 12, 12, 180, 26, edge);
    rect(c, 14, 14, 178, 24, rgb(0x5A3A22));
    rect(c, 14, 14, 178, 16, rgb(0x8A6040));
    for (int x = 24; x < 176; x += 22) rect(c, x, 17, x + 1, 23, rgb(0x3A2416));
    ellipse(c, 96, 38, 12, 12, edge);
    ellipse(c, 96, 38, 9.4, 9.4, hi);
    ellipse(c, 96, 38, 6.2, 6.2, edge);
    ellipse(c, 96, 38, 4.6, 4.6, rgb(0x2A2018));
    rect(c, 92, 26, 100, 34, sh);
    rect(c, 93, 27, 99, 33, bronze);

    // 钟体：肩窄、下摆宽、钟唇外翻。
    std::vector<Pt> bell = {
        {80, 48}, {112, 48}, {122, 58}, {134, 84}, {146, 112}, {152, 128}, {156, 136},
        {156, 148}, {146, 152}, {46, 152}, {36, 148}, {36, 136}, {40, 128}, {46, 112},
        {58, 84}, {70, 58}};
    poly(c, bell, bronze);
    // 钟体受光：左侧亮、右侧暗。
    P(c, {{80, 50}, {96, 50}, {82, 86}, {68, 126}, {52, 138}, {60, 90}}, fade(hi, 130));
    P(c, {{112, 50}, {124, 60}, {146, 112}, {154, 138}, {140, 150}, {132, 110}, {116, 70}}, fade(sh, 190));
    P(c, {{46, 138}, {146, 138}, {154, 148}, {40, 148}}, fade(sh, 180));
    line(c, 78, 54, 96, 54, hi, 2);
    // 钟肩的凸环。
    line(c, 74, 58, 118, 58, edge, 2);
    line(c, 74, 60, 118, 60, bronze, 2);
    line(c, 74, 59, 118, 59, hi, 1);
    // 90 道细纹：正面可见 45 道，沿钟体曲线从肩到钟唇。
    for (int k = -22; k <= 22; ++k) {
        double a = (k / 22.0) * 1.35;
        double sa = std::sin(a);
        double xTop = 96 + sa * 20;
        double xBot = 96 + sa * 52;
        int yTop = 68, yBot = 132;
        for (int y = yTop; y <= yBot; ++y) {
            double t = double(y - yTop) / double(yBot - yTop);
            double x = xTop + (xBot - xTop) * t;
            int xi = int(std::lround(x));
            if (c.at(xi, y).a > 0) c.blend(xi, y, fade(edge, 130));
            if (c.at(xi + 1, y).a > 0 && (k % 3 == 0)) c.blend(xi + 1, y, fade(hi, 70));
        }
    }
    // 旧国名八个字的铭牌。
    roundRect(c, 40, 105, 152, 124, 3, edge);
    roundRect(c, 42, 107, 150, 122, 2, mixc(bronze, sh, 0.5));
    drawText(c, 45, 108, "赤旌劳动者共和国", rgb(0x1E1812), 1);
    drawText(c, 44, 107, "赤旌劳动者共和国", rgb(0xE8D4A0), 1);
    // 钟唇与铆钉。
    rect(c, 36, 136, 156, 140, edge);
    rect(c, 38, 137, 154, 139, hi);
    for (int x = 48; x <= 144; x += 16) {
        ellipse(c, x, 145, 2.0, 2.0, edge);
        ellipse(c, x - 0.4, 145, 1.2, 1.2, hi);
    }
    rect(c, 46, 150, 146, 152, sh);
    // 钟舌：国字铅块，从钟唇下露出。
    rect(c, 84, 150, 108, 170, edge);
    rect(c, 86, 150, 106, 168, rgb(0x5A5E66));
    rect(c, 86, 150, 106, 152, rgb(0x8A8E96));
    drawTextCentered(c, 96, 154, "国", rgb(0xE8DFC4), 1);
    // 铜绿与磨损。
    speckle(c, 46, 62, 146, 134, fade(rgb(0x5E8A70), 80), 45, 2041);
    speckle(c, 46, 62, 146, 134, fade(rgb(0x2A2218), 90), 40, 2042);
    ellipse(c, 66, 96, 8, 14, fade(rgb(0xD8C8A0), 40));
}

// 12E 镜子：旧木框，空镜面；只照主角自己或空白，不照过去与别人。
inline void iconMirror(Canvas& c) {
    // 外框。
    roundRect(c, 14, 8, 178, 184, 14, rgb(0x1E140E));
    roundRect(c, 17, 11, 175, 181, 12, rgb(0x6A4428));
    roundRect(c, 20, 14, 172, 178, 10, rgb(0x5A3A22));
    // 木纹与雕花角。
    for (int k = 0; k < 9; ++k) {
        int y = 22 + k * 18;
        line(c, 22, y, 50, y + 2, rgb(0x8A6040), 1);
        line(c, 142, y + 1, 170, y, rgb(0x7A5232), 1);
    }
    for (int k = 0; k < 4; ++k) {
        int px = (k % 2) ? 166 : 26, py = (k / 2) ? 172 : 20;
        ellipse(c, px, py, 5.0, 5.0, rgb(0x3A2416));
        ellipse(c, px, py, 3.2, 3.2, rgb(0x9A6E42));
        ellipse(c, px - 0.8, py - 0.8, 1.4, 1.4, rgb(0xD9B07A));
    }
    // 玻璃：灰蓝、斜光、空无一物。
    roundRect(c, 30, 26, 162, 166, 6, rgb(0x2A2018));
    for (int y = 28; y <= 164; ++y) {
        for (int x = 32; x <= 160; ++x) {
            double t = (x - 32) / 128.0;
            RGBA col = mixc(rgb(0x55606A), rgb(0x88939B), 0.35 + 0.45 * t);
            col = mixc(col, rgb(0x6A757D), 0.32 * (1.0 - std::abs(y - 96.0) / 70.0));
            c.blend(x, y, col);
        }
    }
    for (int k = 0; k < 3; ++k) {
        for (int y = 28; y <= 164; ++y) {
            int x = 48 + k * 30 + (y - 28) * 2 / 5;
            if (x >= 32 && x <= 160) {
                c.blend(x, y, fade(rgb(0xE6EEF2), 34));
                c.blend(x + 1, y, fade(rgb(0xE6EEF2), 20));
            }
        }
    }
    // 空镜：一片雾与一点冷光，没有倒影。
    ellipse(c, 96, 98, 34, 44, fade(rgb(0x3A444C), 70));
    ellipse(c, 86, 86, 14, 22, fade(rgb(0xA0ACB2), 55));
    // 裂纹。
    std::vector<Pt> crack = {{152, 32}, {140, 52}, {144, 68}, {128, 88}, {132, 104}};
    polyline(c, crack, rgb(0x2A3036), 2);
    polyline(c, {{140, 52}, {122, 58}, {112, 72}}, rgb(0x2A3036), 2);
    polyline(c, {{144, 68}, {158, 78}}, rgb(0x2A3036), 1);
    polyline(c, {{152, 32}, {140, 52}, {144, 68}, {128, 88}}, fade(rgb(0xE8EFF2), 140), 1);
    // 污点与旧边。
    speckle(c, 32, 28, 160, 164, fade(rgb(0x2E3438), 55), 26, 2051, false);
    for (int x = 32; x <= 160; ++x) {
        c.blend(x, 27, fade(rgb(0x1E2428), 150));
        c.blend(x, 165, fade(rgb(0x1E2428), 150));
    }
    // 框底夹层暗槽。
    rect(c, 84, 175, 108, 178, rgb(0x1E130C));
    rect(c, 84, 174, 108, 174, rgb(0x9A7A4A));
    rect(c, 92, 175, 99, 177, rgb(0x7A5A32));
}

// 12F 工牌：恒光机电，塑料毛边，照片磨掉，姓名与工号可替换。
inline void iconBadge(Canvas& c) {
    // 挂绳。
    polyline(c, {{52, 6}, {64, 22}, {82, 34}}, rgb(0x2A3E5E), 9);
    polyline(c, {{140, 6}, {128, 22}, {110, 34}}, rgb(0x2A3E5E), 9);
    polyline(c, {{52, 6}, {64, 22}, {82, 34}}, rgb(0x3E5878), 5);
    polyline(c, {{140, 6}, {128, 22}, {110, 34}}, rgb(0x3E5878), 5);
    polyline(c, {{53, 7}, {65, 22}}, rgb(0x7A94B4), 1);
    polyline(c, {{139, 7}, {127, 22}}, rgb(0x7A94B4), 1);
    // 金属夹。
    roundRect(c, 82, 30, 110, 44, 3, rgb(0x1E1A18));
    roundRect(c, 84, 32, 108, 42, 2, rgb(0x9AA0A8));
    rect(c, 86, 33, 106, 35, rgb(0xDEE2E6));
    ellipse(c, 96, 38, 3.0, 3.0, rgb(0x5A5E66));
    // 卡套与卡。
    roundRect(c, 36, 42, 160, 186, 10, rgb(0x1C1A1C));
    roundRect(c, 38, 44, 158, 184, 9, rgb(0xE8E4D8));
    roundRect(c, 40, 46, 156, 182, 8, rgb(0xF4F0E4));
    // 蓝色抬头。
    roundRect(c, 42, 48, 154, 86, 6, rgb(0x2E5A8C));
    rect(c, 42, 60, 154, 86, rgb(0x2E5A8C));
    rect(c, 42, 48, 154, 51, rgb(0x5A86B8));
    rect(c, 42, 83, 154, 86, rgb(0x1E3E66));
    drawTextCentered(c, 98, 54, "恒光机电", rgb(0xF6F2E6), 2);
    // 照片框：照片被磨掉，只剩一个模糊的轮廓。
    roundRect(c, 48, 96, 102, 154, 3, rgb(0x2A2622));
    roundRect(c, 50, 98, 100, 152, 2, rgb(0xB8B2A4));
    ellipse(c, 75, 116, 11, 13, rgb(0xA8A296));
    P(c, {{56, 148}, {60, 132}, {75, 126}, {90, 132}, {94, 148}}, rgb(0xA8A296));
    speckle(c, 50, 98, 100, 152, rgb(0xF0ECE0), 380, 2061);
    for (int k = 0; k < 5; ++k) line(c, 52 + k * 8, 102 + k * 7, 64 + k * 8, 112 + k * 7, fade(rgb(0xF6F3EA), 170), 1);
    rect(c, 50, 150, 100, 152, rgb(0xC9C3B6));
    // 姓名与工号。
    drawText(c, 108, 98, "姓名", rgb(0x6E6A60), 1);
    line(c, 108, 115, 148, 115, rgb(0x8A8478), 2);
    drawText(c, 108, 124, "工号", rgb(0x6E6A60), 1);
    drawText(c, 108, 140, "0417", rgb(0x3A3630), 1);
    // 塑料毛边与反光。
    line(c, 44, 48, 44, 180, rgb(0xFFFFFF), 2);
    line(c, 42, 48, 152, 48, rgb(0xFFFFFF), 1);
    line(c, 154, 60, 154, 178, fade(rgb(0x9A9488), 120), 1);
    P(c, {{152, 174}, {158, 180}, {150, 182}}, rgb(0xD8D2C4));
    P(c, {{146, 44}, {154, 48}, {154, 44}}, rgb(0xD8D2C4));
    rect(c, 44, 172, 50, 174, rgb(0xC9C2B4));
}

// 12G 怀表：旧黄铜，内盖刻“望，留”。
inline void iconWatch(Canvas& c) {
    RGBA gold = rgb(0xC9A24A), hi = rgb(0xF6DC94), sh = rgb(0x8A6A2A), edge = rgb(0x2A1E12);
    // 表链：从表环向左上绕一圈。
    std::vector<Pt> chain = {{126, 28}, {104, 20}, {80, 22}, {58, 32}, {42, 48}, {32, 68}, {34, 88}};
    for (size_t i = 0; i + 1 < chain.size(); ++i) {
        int x0 = (chain[i].x + chain[i + 1].x) / 2, y0 = (chain[i].y + chain[i + 1].y) / 2;
        ellipse(c, x0, y0, 4.6, 3.4, edge);
        ellipse(c, x0, y0, 3.6, 2.4, gold);
        ellipse(c, x0 - 0.8, y0 - 0.8, 1.4, 0.9, hi);
    }
    // 表环与表冠。
    ellipse(c, 126, 34, 11, 11, edge);
    ellipse(c, 126, 34, 8.4, 8.4, gold);
    ellipse(c, 126, 34, 5.0, 5.0, rgb(0x2A2018));
    ellipse(c, 123, 31, 2.0, 2.0, hi);
    rect(c, 118, 44, 134, 56, edge);
    rect(c, 120, 45, 132, 55, gold);
    rect(c, 121, 46, 124, 54, hi);
    for (int x = 122; x <= 130; x += 3) line(c, x, 46, x, 54, sh, 1);
    // 打开的盖子：铰链在左，内盖刻“望，留”。
    ellipse(c, 44, 108, 34, 62, edge);
    ellipse(c, 44, 108, 31, 59, gold);
    ellipse(c, 42, 106, 27, 55, hi);
    ellipse(c, 44, 108, 25, 53, sh);
    ellipse(c, 46, 108, 21, 49, rgb(0xEFE4C8));
    ellipse(c, 46, 108, 18, 46, rgb(0xF8F1DC));
    drawTextCentered(c, 46, 100, "望，留", rgb(0x5A4030), 1);
    for (int k = 0; k < 3; ++k) line(c, 32, 120 + k * 4, 60, 120 + k * 4, fade(rgb(0xB8A888), 150), 1);
    // 表壳与表盘。
    ellipse(c, 128, 108, 64, 64, edge);
    ellipse(c, 128, 108, 60, 60, gold);
    ellipse(c, 124, 102, 56, 56, hi);
    ellipseRing(c, 128, 108, 53, 53, 3.0, sh);
    ellipse(c, 128, 108, 50, 50, rgb(0xF6EFD8));
    ellipse(c, 122, 100, 44, 44, rgb(0xFBF6E8));
    // 刻度：12 个主刻度加分钟点。
    for (int k = 0; k < 60; ++k) {
        double a = k * 6.0 * 3.14159265 / 180.0;
        double r0 = (k % 5 == 0) ? 38.0 : 42.0;
        int x0 = int(128 + r0 * std::sin(a)), y0 = int(108 - r0 * std::cos(a));
        int x1 = int(128 + 46 * std::sin(a)), y1 = int(108 - 46 * std::cos(a));
        line(c, x0, y0, x1, y1, (k % 5 == 0) ? rgb(0x3A3024) : rgb(0x8A7A5E), (k % 5 == 0) ? 2 : 1);
    }
    // 小秒盘。
    ellipse(c, 128, 136, 12, 12, sh);
    ellipse(c, 128, 136, 10, 10, rgb(0xF0E8D0));
    line(c, 128, 136, 128, 129, rgb(0x3A3024), 1);
    // 时针与分针：十点十分。
    line(c, 128, 108, 104, 92, rgb(0x2A241E), 4);
    line(c, 128, 108, 152, 88, rgb(0x2A241E), 3);
    line(c, 128, 108, 150, 90, rgb(0x5A4A34), 1);
    ellipse(c, 128, 108, 4.0, 4.0, edge);
    ellipse(c, 128, 108, 2.6, 2.6, gold);
    ellipse(c, 126, 106, 1.0, 1.0, hi);
    // 表壳高光与磨损。
    for (int k = 0; k < 6; ++k) line(c, 86 + k * 3, 62 + k * 2, 96 + k * 3, 56 + k * 2, fade(rgb(0xFFFFFF), 90), 1);
    speckle(c, 74, 56, 184, 164, fade(rgb(0x4A3420), 80), 35, 2071);
    speckle(c, 74, 56, 184, 164, fade(rgb(0xFFF2C8), 80), 30, 2072);
    // 铰链。
    rect(c, 88, 94, 98, 122, edge);
    rect(c, 90, 96, 96, 120, gold);
    for (int y = 100; y <= 116; y += 6) rect(c, 91, y, 95, y + 1, sh);
}

// 12H 钟舌：放大的“国”字铅块。
inline void iconTongue(Canvas& c) {
    // 吊环。
    ellipse(c, 96, 30, 14, 14, rgb(0x1E1A18));
    ellipse(c, 96, 30, 11, 11, rgb(0x8A8E96));
    ellipse(c, 96, 30, 6.4, 6.4, rgb(0x2A2420));
    ellipse(c, 92, 26, 2.4, 2.4, rgb(0xE8ECF0));
    rect(c, 88, 40, 104, 52, rgb(0x1E1A18));
    rect(c, 90, 42, 102, 50, rgb(0x5A5E66));
    // 铅块：正面、顶面、右侧面。
    P(c, {{52, 64}, {136, 64}, {152, 48}, {68, 48}}, rgb(0x8A8E96));
    P(c, {{136, 64}, {152, 48}, {152, 148}, {136, 164}}, rgb(0x3A3E46));
    P(c, {{52, 64}, {136, 64}, {136, 164}, {52, 164}}, rgb(0x5A5E66));
    // 边缘高光与倒角。
    line(c, 52, 64, 136, 64, rgb(0xB8BCC4), 2);
    line(c, 52, 64, 52, 164, rgb(0xA0A4AC), 2);
    line(c, 136, 64, 136, 164, rgb(0x2E3238), 2);
    line(c, 52, 164, 136, 164, rgb(0x2A2E34), 3);
    P(c, {{138, 66}, {150, 51}, {150, 146}, {138, 160}}, fade(rgb(0x9A9EA6), 90));
    // 大“国”字：凸起的金色铅面。
    int gx = 96 - textWidth("国", 5) / 2;
    drawText(c, gx + 2, 84, "国", rgb(0x1E1C1A), 5);
    drawText(c, gx, 80, "国", rgb(0xD9C88E), 5);
    // 字面左上角的一小段高光，不重复画字。
    line(c, gx + 2, 82, gx + 22, 82, rgb(0xF4ECC8), 2);
    line(c, gx + 1, 84, gx + 1, 104, rgb(0xF4ECC8), 2);
    // 铸造的沙眼、划痕与墨水。
    speckle(c, 54, 66, 134, 162, fade(rgb(0x2E3238), 130), 55, 2081);
    speckle(c, 54, 66, 134, 162, fade(rgb(0xB8BCC4), 90), 35, 2082);
    line(c, 58, 146, 78, 142, fade(rgb(0x8A8E96), 130), 1);
    line(c, 118, 156, 130, 150, fade(rgb(0x2E3238), 150), 1);
    // 底边阴影。
    rect(c, 54, 162, 138, 168, fade(rgb(0x1E1A18), 90));
    speckle(c, 54, 162, 138, 168, fade(rgb(0x1E1A18), 120), 90, 2083);
    // 侧面刻痕与编号。
    line(c, 140, 78, 148, 72, rgb(0x1E1A18), 1);
    line(c, 140, 82, 148, 76, rgb(0x9A9EA6), 1);
}

inline void drawPropIcon(Canvas& c, int idx) {
    switch (idx) {
        case 0: iconFlag(c); break;
        case 1: iconChoice(c); break;
        case 2: iconTray(c); break;
        case 3: iconBell(c); break;
        case 4: iconMirror(c); break;
        case 5: iconBadge(c); break;
        case 6: iconWatch(c); break;
        case 7: iconTongue(c); break;
        default: break;
    }
}
