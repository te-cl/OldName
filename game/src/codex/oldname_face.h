// 旧名字 立绘代码块：头、脸、眼、眉、嘴、头发与表情差分。
// 顺序：脸型 → 头发（刘海）→ 眉/眼/鼻/嘴 → 特殊标记 → 眼镜与头饰 → 泪/汗/怒气。
#pragma once

#include "oldname_style.h"

inline void P(Canvas& c, std::initializer_list<Pt> pts, RGBA col) {
    poly(c, std::vector<Pt>(pts), col);
}

// 只给已有像素上色，用于阴影、烟灰、面粉，不会在透明处留下色块。
inline void tintExisting(Canvas& c, int x0, int y0, int x1, int y1, RGBA col, bool checker = false) {
    for (int y = std::max(0, y0); y <= std::min(c.h - 1, y1); ++y) {
        for (int x = std::max(0, x0); x <= std::min(c.w - 1, x1); ++x) {
            if (c.at(x, y).a < 120) continue;
            if (checker && ((x + y) & 1)) continue;
            c.blend(x, y, col);
        }
    }
}

inline void drawEar(Canvas& c, int x, int y, const Pal& p) {
    ellipse(c, x, y + 2, 2.9, 4.4, p.skin);
    ellipse(c, x, y + 2.5, 1.4, 2.6, p.skinSh);
}

// 二次元脸型：上宽下收，下巴略尖。四种轮廓供不同年龄与气质。
inline void fillFaceShape(Canvas& c, int cx, int cy, int rx, int ry, FaceShape shape, RGBA col) {
    std::vector<std::pair<double, double>> half = {{0.0, -1.0}, {0.62, -0.92}, {0.94, -0.48}, {1.0, 0.03}};
    if (shape == FACE_ROUND) {
        half.insert(half.end(), {{0.96, 0.44}, {0.78, 0.8}, {0.42, 0.98}, {0.0, 1.04}});
    } else if (shape == FACE_ANGULAR) {
        half.insert(half.end(), {{0.94, 0.46}, {0.74, 0.82}, {0.4, 0.98}, {0.0, 1.02}});
    } else if (shape == FACE_GAUNT) {
        half.insert(half.end(), {{0.86, 0.4}, {0.62, 0.82}, {0.28, 0.98}, {0.0, 1.0}});
    } else {
        half.insert(half.end(), {{0.9, 0.54}, {0.68, 0.86}, {0.32, 1.0}, {0.0, 1.02}});
    }
    std::vector<Pt> pts;
    for (const auto& q : half) pts.push_back(Pt{cx + int(std::lround(q.first * rx)), cy + int(std::lround(q.second * ry))});
    for (int i = int(half.size()) - 2; i >= 1; --i)
        pts.push_back(Pt{cx - int(std::lround(half[i].first * rx)), cy + int(std::lround(half[i].second * ry))});
    poly(c, pts, col);
}

// 眼睛。open、瞳孔大小、注视方向、闭眼形态全部由 Mood 控制。
inline void drawEye(Canvas& c, const Character& ch, int ex, int ey, int side, const Mood& m, bool milky) {
    const Face& f = ch.face;
    const Pal& p = ch.pal;
    const double rx = f.eyeW / 2.0;
    const double ry = f.eyeH / 2.0;

    if (m.happyClosed || m.sadClosed) {
        int dir = m.happyClosed ? -1 : 1;
        for (int dx = -int(rx); dx <= int(rx); ++dx) {
            double t = double(dx) / (rx + 0.5);
            int y = ey + 1 + int(std::lround(dir * 2.4 * (1.0 - t * t)));
            rect(c, ex + dx, y, ex + dx, y + 1, p.line);
        }
        // 眼尾上挑的一笔，闭眼时也保留角色的眼型。
        int wing = f.eyeStyle == 1 ? 4 : (f.female ? 3 : 2);
        line(c, ex + side * int(rx), ey + (dir < 0 ? 0 : 2), ex + side * (int(rx) + wing), ey + (dir < 0 ? -2 : 3), p.line, 2);
        if (m.happyClosed && f.female) {
            line(c, ex - side * int(rx), ey + 2, ex - side * (int(rx) + 1), ey + 3, p.line, 1);
        }
        return;
    }
    if (m.wince) {
        // 吃痛时两眼挤成向内的尖角。
        line(c, ex + side * 4, ey - 3, ex - side * 2, ey, p.line, 2);
        line(c, ex + side * 4, ey + 3, ex - side * 2, ey, p.line, 2);
        return;
    }

    double open = m.eyeOpen;
    if (f.eyeStyle == 3) open = std::min(open, 0.66);  // 垂眼：上眼睑常压着
    if (f.eyeStyle == 1) open = std::min(open, 0.92);
    int top = ey - int(std::lround(ry * open));
    int bottom = ey + int(std::lround(ry)) + 1;

    // 眼白。外眼角用暖灰压一点，避免死白。
    ellipse(c, ex, ey + 0.3, rx, ry + 0.45, p.sclera, top, bottom);
    tintExisting(c, ex - int(rx), top, ex + int(rx), top + 1, mixc(p.skinSh, p.sclera, 0.5), true);

    double is = m.irisScale;
    double irx = (f.eyeStyle == 1 ? 2.1 : 2.7) * (f.eyeH / 9.0) * is;
    double iry = (f.eyeStyle == 1 ? 3.0 : 3.4) * (f.eyeH / 9.0) * is;
    if (f.eyeStyle == 2) irx *= 0.86;
    double ix = ex + m.gaze + (f.eyeStyle == 1 ? side * 0.5 : 0.0);
    double iy = ey + 1.0;
    RGBA irisC = p.iris;
    if (milky) irisC = mixc(p.iris, rgb(0xE9EAE4), 0.86);
    else if (m.dull) irisC = mixc(p.iris, rgb(0x6D6A70), 0.55);
    ellipse(c, ix, iy, irx, iry, irisC, top + 1, ey + int(ry) + 1);
    if (!milky && !m.dull) ellipse(c, ix, iy + 1.4, irx * 0.62, iry * 0.45, p.irisHi, top + 2, ey + int(ry));
    RGBA pup = milky ? mixc(rgb(0xE2E3DD), p.iris, 0.22) : darken(irisC, 0.62);
    ellipse(c, ix, iy + 0.6, std::max(1.0, irx * 0.44), std::max(1.2, iry * 0.52), pup, top + 1, ey + int(ry) + 1);

    if (!m.dull && !milky) {
        int hy = std::max(top + 2, ey - 2);
        rect(c, int(ix) - 2, hy, int(ix) - 1, hy + 1, rgb(0xFFFFFF));
        if (m.sparkle) {
            rect(c, int(ix) + 1, ey + 1, int(ix) + 2, ey + 2, rgb(0xFFFFFF));
            rect(c, int(ix) - 3, hy - 1, int(ix) - 3, hy - 1, rgb(0xFFFFFF));
            rect(c, int(ix) - 1, hy - 2, int(ix) - 1, hy - 2, rgb(0xFFFFFF));
        }
    } else if (milky) {
        rect(c, int(ix) - 1, std::max(top + 2, ey - 1), int(ix), std::max(top + 2, ey - 1), rgb(0xFFFFFF));
        // 白翳：一层雾状反光。
        tintExisting(c, int(ix - irx), ey - 1, int(ix + irx), ey + 2, fade(rgb(0xF2F2EC), 120));
    } else if (m.dull) {
        rect(c, int(ix) - 1, std::max(top + 2, ey), int(ix) - 1, std::max(top + 2, ey), fade(rgb(0xDDD8D0), 150));
    }

    // 上眼睑。睁眼时顺着眼球弧线，半睁时压成近水平的一道。
    if (open >= 0.9) {
        for (int dx = -int(rx) - 1; dx <= int(rx) + 1; ++dx) {
            double t = double(dx) / (rx + 1.0);
            if (std::abs(t) > 1.0) continue;
            int y = ey - int(std::lround((ry + 0.8) * std::sqrt(std::max(0.0, 1.0 - t * t))));
            rect(c, ex + dx, y - 1, ex + dx, y, p.line);
        }
    } else {
        for (int dx = -int(rx) - 1; dx <= int(rx) + 1; ++dx) {
            double t = double(dx) / (rx + 1.0);
            if (std::abs(t) > 1.0) continue;
            int y = top + int(std::lround(1.6 * t * t));
            rect(c, ex + dx, y - 1, ex + dx, y, p.line);
        }
    }
    int wing = f.eyeStyle == 1 ? 4 : (f.eyeStyle == 2 ? 2 : (f.female ? 3 : 2));
    int ox = ex + side * (int(rx) + 1);
    int oy = ey - (open >= 0.9 ? 1 : 0);
    line(c, ox, oy, ox + side * (wing + 1), oy - 2, p.line, 2);
    if (f.female) {
        int lx = ex + side * (int(rx) - 1);
        line(c, lx, bottom - 1, lx + side * 2, bottom - 2, p.line, 1);
    }
    if (f.female || m.sparkle) {
        // 双眼皮的一道浅线，女性角色更明显。
        int ly = ey - int(std::lround(ry * open)) - 3;
        line(c, ex - int(rx) + 2, ly, ex + int(rx) - 2, ly, fade(mixc(p.skinSh, p.line, 0.35), 140), 1);
    }
}

inline void drawBrow(Canvas& c, const Character& ch, int ex, int ey, int side, const Mood& m) {
    const Face& f = ch.face;
    const Pal& p = ch.pal;
    int bw = f.eyeW / 2 + 2;
    int asym = side == -1 ? m.browAsymL : m.browAsymR;
    int baseY = ey - int(std::lround(f.eyeH / 2.0)) - 3 + m.browRaise - asym;
    // 眉毛落在刘海下沿的皮肤上；若被头发盖住，表情就读不出来。
    int innerX = ex - side * (bw - 1);
    int outerX = ex + side * (bw + 1);
    int innerY = baseY + m.browTilt * 2;
    int outerY = baseY - m.browTilt - (f.eyeStyle == 1 ? 1 : 0);
    int midX = ex + side * 1;
    int midY = (innerY + outerY) / 2 - (f.female ? 2 : 1);
    std::vector<Pt> pts = {{innerX, innerY}, {midX, midY}, {outerX, outerY}};
    // 眉下垫一条肤色，让眉毛压在刘海前也能读出来，像刘海间露出的眉骨。
    polyline(c, pts, p.skin, f.browThick + 2);
    polyline(c, pts, p.brow, f.browThick);
    if (f.old) {
        // 老人的眉毛松散，向外多一笔。
        line(c, outerX, outerY, outerX + side * 2, outerY + 2, p.brow, 1);
    }
}

inline void drawMouth(Canvas& c, int mx, int my, int w, const Character& ch, const Mood& m) {
    const Pal& p = ch.pal;
    const Face& f = ch.face;
    RGBA dark = p.mouth;
    RGBA cavity = darken(p.mouth, 0.58);
    RGBA tongue = rgb(0xC4605C);
    auto curve = [&](std::initializer_list<Pt> pts, int th) { polyline(c, std::vector<Pt>(pts), dark, th); };
    switch (m.mouth) {
        case M_LINE:
            curve({{mx - w / 2 + 1, my + 1}, {mx - w / 4, my + 1}, {mx + w / 4, my + 1}, {mx + w / 2 - 1, my + 1}}, 2);
            break;
        case M_SOFT_SMILE:
            curve({{mx - w / 2, my - 1}, {mx - w / 4, my + 2}, {mx + w / 4, my + 2}, {mx + w / 2, my - 1}}, 2);
            break;
        case M_SMILE:
            curve({{mx - w / 2, my - 2}, {mx - w / 3, my + 1}, {mx - 1, my + 3}, {mx + w / 3, my + 1}, {mx + w / 2, my - 2}}, 2);
            if (f.fang) {
                rect(c, mx + w / 2 - 5, my, mx + w / 2 - 4, my + 2, p.teeth);
                rect(c, mx + w / 2 - 5, my + 3, mx + w / 2 - 4, my + 3, dark);
            }
            break;
        case M_SMILE_OPEN: {
            ellipse(c, mx, my + 2, w / 2.0 + 2.6, 4.4, dark);
            ellipse(c, mx, my + 2, w / 2.0 + 1.4, 3.4, cavity);
            rect(c, mx - w / 2, my, mx + w / 2, my + 1, p.teeth);
            ellipse(c, mx, my + 4, w / 4.0 + 1, 1.6, tongue);
            if (f.fang) {
                rect(c, mx + w / 2 - 4, my, mx + w / 2 - 3, my + 2, p.teeth);
                rect(c, mx + w / 2 - 3, my + 3, mx + w / 2 - 2, my + 3, dark);
            }
            curve({{mx - w / 2 - 2, my - 1}, {mx - w / 2 - 3, my - 2}}, 2);
            curve({{mx + w / 2 + 2, my - 1}, {mx + w / 2 + 3, my - 2}}, 2);
            break;
        }
        case M_OPEN: {
            ellipse(c, mx, my + 2, std::max(3.0, w / 2.0 - 1.0), 3.6, dark);
            ellipse(c, mx, my + 2, std::max(2.0, w / 2.0 - 2.0), 2.7, cavity);
            ellipse(c, mx, my + 3.8, 1.8, 1.2, tongue);
            break;
        }
        case M_SHOUT: {
            ellipse(c, mx, my + 2, w / 2.0 + 4.0, 5.4, dark);
            ellipse(c, mx, my + 2, w / 2.0 + 2.8, 4.2, cavity);
            rect(c, mx - w / 2 - 1, my, mx + w / 2 + 1, my + 1, p.teeth);
            if (f.bigTeeth) {
                for (int tx = mx - w / 2; tx <= mx + w / 2; tx += 3) rect(c, tx, my, tx, my + 2, dark);
                rect(c, mx - w / 2 - 1, my + 3, mx + w / 2 + 1, my + 3, dark);
                rect(c, mx - w / 2, my + 4, mx + w / 2, my + 5, p.teeth);
                for (int tx = mx - w / 2 + 2; tx <= mx + w / 2; tx += 3) rect(c, tx, my + 4, tx, my + 5, dark);
            } else {
                ellipse(c, mx, my + 4, w / 4.0 + 1.6, 2.0, tongue);
            }
            curve({{mx - w / 2 - 5, my - 1}, {mx - w / 2 - 4, my - 3}}, 2);
            curve({{mx + w / 2 + 5, my - 1}, {mx + w / 2 + 4, my - 3}}, 2);
            break;
        }
        case M_GRIN: {
            int gw = w / 2 + 4;
            ellipse(c, mx, my + 2, gw + 1.0, 4.8, dark);
            ellipse(c, mx, my + 2, gw, 4.0, cavity);
            rect(c, mx - gw + 2, my, mx + gw - 2, my + 1, p.teeth);
            for (int tx = mx - gw + 4; tx <= mx + gw - 4; tx += 4) rect(c, tx, my, tx, my + 2, dark);
            rect(c, mx - gw + 1, my + 3, mx + gw - 1, my + 3, dark);
            rect(c, mx - gw + 2, my + 4, mx + gw - 2, my + 5, p.teeth);
            for (int tx = mx - gw + 5; tx <= mx + gw - 5; tx += 4) rect(c, tx, my + 4, tx, my + 5, dark);
            curve({{mx - gw - 1, my}, {mx - gw - 2, my - 2}}, 2);
            curve({{mx + gw + 1, my}, {mx + gw + 2, my - 2}}, 2);
            break;
        }
        case M_FROWN:
            curve({{mx - w / 2, my + 2}, {mx - w / 4, my}, {mx + w / 4, my}, {mx + w / 2, my + 2}}, 2);
            break;
        case M_WAVY: {
            std::vector<Pt> pts;
            for (int i = 0; i <= w; i += 2) pts.push_back(Pt{mx - w / 2 + i, my + 1 + ((i / 2) % 2 ? 1 : -1)});
            polyline(c, pts, dark, 2);
            break;
        }
        case M_POUT:
            curve({{mx - 4, my + 2}, {mx - 2, my}, {mx + 1, my}, {mx + 4, my + 2}}, 2);
            rect(c, mx - 2, my + 3, mx + 2, my + 3, mixc(p.blush, p.skin, 0.4));
            break;
        case M_SMIRK:
            curve({{mx - w / 2 - 1, my + 2}, {mx - 2, my + 1}, {mx + w / 4, my - 1}, {mx + w / 2 + 1, my - 2}}, 2);
            curve({{mx + w / 2 + 1, my - 2}, {mx + w / 2 + 2, my - 1}}, 1);
            break;
        case M_CRY: {
            ellipse(c, mx, my + 2, w / 2.0 + 2.6, 4.6, dark);
            ellipse(c, mx, my + 2, w / 2.0 + 1.4, 3.5, cavity);
            rect(c, mx - w / 2, my, mx + w / 2, my + 1, p.teeth);
            ellipse(c, mx, my + 4, w / 4.0 + 1.2, 1.7, tongue);
            break;
        }
        case M_TINY_O:
            ellipse(c, mx, my + 2, 2.7, 3.0, dark);
            ellipse(c, mx, my + 2, 1.7, 2.0, cavity);
            break;
        case M_GRIT: {
            int gw = w / 2 + 2;
            rect(c, mx - gw - 1, my - 1, mx + gw + 1, my + 3, dark);
            rect(c, mx - gw, my, mx + gw, my + 3, p.teeth);
            for (int tx = mx - gw + 3; tx <= mx + gw - 2; tx += 3) rect(c, tx, my, tx, my + 3, dark);
            rect(c, mx - gw, my + 1, mx + gw, my + 1, fade(dark, 120));
            break;
        }
        case M_DROOP:
            curve({{mx - w / 2, my + 1}, {mx - w / 4, my + 2}, {mx + w / 4, my + 2}, {mx + w / 2, my + 1}}, 2);
            break;
        default:
            break;
    }
}

inline void drawGlasses(Canvas& c, const Character& ch, int hx, int hy) {
    const Face& f = ch.face;
    const Pal& p = ch.pal;
    int ey = hy + f.eyeY;
    int exL = hx - f.eyeGap;
    int exR = hx + f.eyeGap;
    if (f.glassesThin) {
        RGBA metal = mixc(p.trimSh, p.line, 0.45);
        RGBA glint = fade(rgb(0xFFFFFF), 170);
        for (int s = -1; s <= 1; s += 2) {
            int ex = s < 0 ? exL : exR;
            int x0 = ex - 6, x1 = ex + 6, y0 = ey - 6, y1 = ey + 6;
            frameRect(c, x0, y0, x1, y1, metal, 1);
            // 圆角：削掉四角，让细框不方。
            rect(c, x0, y0, x0, y0, RGBA{0, 0, 0, 0});
            rect(c, x1, y0, x1, y0, RGBA{0, 0, 0, 0});
            rect(c, x0, y1, x0, y1, RGBA{0, 0, 0, 0});
            rect(c, x1, y1, x1, y1, RGBA{0, 0, 0, 0});
            for (int k = 0; k < 4; ++k) line(c, ex - 4 + k, ey - 4 + k, ex - 2 + k, ey - 2 + k, glint, 1);
            line(c, x0 + (s < 0 ? 0 : 0), y0 + 4, hx + s * (f.eyeGap + 8), ey - 2, metal, 1);
            line(c, ex + (s < 0 ? -6 : 6), ey - 2, hx + s * (f.eyeGap + 8), ey - 2, metal, 1);
        }
        line(c, exL + 6, ey - 2, exR - 6, ey - 2, metal, 1);
        rect(c, hx, ey - 3, hx, ey - 2, metal);
    } else if (f.glassesRound) {
        RGBA metal = p.trim;
        RGBA metalSh = p.trimSh;
        for (int s = -1; s <= 1; s += 2) {
            int ex = s < 0 ? exL : exR;
            ellipseRing(c, ex, ey + 1, 6.4, 6.6, 1.6, metalSh);
            ellipseRing(c, ex, ey + 1, 5.6, 5.8, 1.4, metal);
            // 镜片上的斜向高光。
            for (int k = 0; k < 4; ++k) line(c, ex - 4 + k, ey - 2 + k, ex - 2 + k, ey + k, fade(rgb(0xFFFFFF), 150), 1);
            line(c, ex + s * 8, ey - 2, hx + s * (f.eyeGap + 8), ey - 2, metalSh, 2);
        }
        line(c, exL + 7, ey - 2, exR - 7, ey - 2, metal, 2);
        rect(c, hx - 1, ey - 3, hx + 1, ey - 2, metalSh);
        // 镜腿接到耳朵。
        line(c, exL - 8, ey - 2, hx - f.eyeGap - 12, ey - 2, metalSh, 1);
    }
}

inline void drawGardenia(Canvas& c, const Character& ch, int gx, int gy) {
    // 栀子花发饰：五瓣白花、金蕊、两片叶。
    P(c, {{gx - 8, gy + 5}, {gx - 4, gy + 2}, {gx - 1, gy + 4}, {gx - 4, gy + 7}}, rgb(0x5F7E50));
    P(c, {{gx + 6, gy + 5}, {gx + 9, gy + 2}, {gx + 8, gy + 7}, {gx + 4, gy + 7}}, rgb(0x506E44));
    const Pt centers[5] = {{gx, gy - 4}, {gx - 4, gy - 1}, {gx - 2, gy + 3}, {gx + 2, gy + 3}, {gx + 4, gy - 1}};
    for (const Pt& q : centers) {
        ellipse(c, q.x, q.y, 3.3, 3.0, rgb(0xDCD6C6));
        ellipse(c, q.x - 0.4, q.y - 0.4, 2.7, 2.4, rgb(0xFCF9F1));
    }
    ellipse(c, gx, gy, 2.0, 2.0, rgb(0xE8B84B));
    rect(c, gx - 1, gy - 1, gx, gy - 1, rgb(0xF8DC8C));
    (void)ch;
}

inline void drawPencilEarring(Canvas& c, const Character& ch, int ex, int ey) {
    (void)ch;
    rect(c, ex, ey, ex + 3, ey + 1, rgb(0x9A9A9A));
    rect(c, ex, ey + 2, ex + 3, ey + 5, rgb(0xC2413B));
    rect(c, ex + 1, ey + 2, ex + 1, ey + 5, rgb(0xE46B60));
    rect(c, ex, ey + 6, ex + 3, ey + 6, rgb(0xE7C58D));
    rect(c, ex + 1, ey + 7, ex + 2, ey + 8, rgb(0x3A3030));
}

// 前视图里垂在身体后面的头发：长发、双马尾、后脑轮廓。
inline void drawHairBackFront(Canvas& c, const Character& ch) {
    const Pal& p = ch.pal;
    const Body& b = ch.body;
    int hx = b.cx, hy = b.headCy;
    int rx = b.faceRx, ry = b.faceRy;
    switch (ch.hair) {
        case HAIR_LONG_STRAIGHT: {
            // 长发从后脑垂到腰下，两侧露在身体外。
            std::vector<Pt> mass = {
                {hx - rx - 7, hy - 8}, {hx + rx + 7, hy - 8}, {hx + rx + 11, hy + 20},
                {hx + 31, b.hipY + 2}, {hx + 29, b.hipY + 14}, {hx + 14, b.hipY + 18},
                {hx, b.hipY + 12}, {hx - 14, b.hipY + 18}, {hx - 29, b.hipY + 14},
                {hx - 31, b.hipY + 2}, {hx - rx - 11, hy + 20}};
            poly(c, mass, p.hairSh);
            std::vector<Pt> inner = {
                {hx - rx - 7, hy - 8}, {hx + rx + 7, hy - 8}, {hx + rx + 10, hy + 20},
                {hx + 28, b.hipY + 1}, {hx + 26, b.hipY + 11}, {hx + 12, b.hipY + 14},
                {hx, b.hipY + 9}, {hx - 12, b.hipY + 14}, {hx - 26, b.hipY + 11},
                {hx - 28, b.hipY + 1}, {hx - rx - 10, hy + 20}};
            poly(c, inner, p.hair);
            for (int i = 1; i <= 4; ++i) {
                int x = hx - rx - 2 + i * 5;
                line(c, x, hy + 6, x - 2, b.hipY + 8, p.hairSh, 1);
            }
            for (int i = 1; i <= 4; ++i) {
                int x = hx + rx + 2 - i * 5;
                line(c, x, hy + 8, x + 2, b.hipY + 8, p.hairSh, 1);
            }
            // 冰蓝高光落在两侧发束上。
            line(c, hx - rx - 8, hy + 14, hx - 24, b.hipY, p.hairHi, 2);
            line(c, hx + rx + 8, hy + 14, hx + 24, b.hipY, p.hairHi, 2);
            line(c, hx - rx - 6, hy + 30, hx - 21, b.hipY + 6, mixc(p.hairHi, rgb(0x8FB8FF), 0.5), 1);
            break;
        }
        case HAIR_BOB_TWINS: {
            ellipse(c, hx, hy + 4, rx + 7, 13, p.hairSh);
            ellipse(c, hx, hy + 3, rx + 6, 12, p.hair);
            for (int s = -1; s <= 1; s += 2) {
                int tx = hx + s * (rx + 6);
                // 双马尾：外翻的粗发束。
                line(c, tx, hy + 2, tx + s * 6, hy + 18, p.line, 11);
                line(c, tx + s * 6, hy + 18, tx + s * 8, hy + 28, p.line, 9);
                line(c, tx, hy + 2, tx + s * 6, hy + 18, p.hair, 9);
                line(c, tx + s * 6, hy + 18, tx + s * 8, hy + 28, p.hair, 7);
                ellipse(c, tx + s * 8, hy + 29, 3.8, 4.2, p.line);
                ellipse(c, tx + s * 8, hy + 29, 3.0, 3.4, p.hair);
                line(c, tx + s * 2, hy + 8, tx + s * 5, hy + 22, p.hairSh, 2);
                line(c, tx + s * 1, hy + 6, tx + s * 4, hy + 18, p.hairHi, 1);
                // 发绳蝴蝶结。
                ellipse(c, tx, hy + 2, 4.2, 3.2, p.line);
                ellipse(c, tx, hy + 2, 3.4, 2.4, p.accent);
                ellipse(c, tx + s * 4, hy + 0, 2.4, 2.0, p.accent);
                rect(c, tx - 1, hy + 1, tx + 1, hy + 3, p.accentSh);
            }
            break;
        }
        case HAIR_FLUFFY:
            ellipse(c, hx, hy + 8, rx + 4, 5, p.hairSh);
            ellipse(c, hx, hy + 7, rx + 3, 4, p.hair);
            ellipse(c, hx - rx - 3, hy + 4, 4, 6, p.hair);
            ellipse(c, hx + rx + 3, hy + 4, 4, 6, p.hair);
            break;
        case HAIR_GREY_WAVY:
            ellipse(c, hx - rx - 4, hy + 5, 4.5, 7.5, p.hair);
            ellipse(c, hx + rx + 4, hy + 5, 4.5, 7.5, p.hair);
            ellipse(c, hx, hy + 9, rx + 2, 4, p.hairSh);
            break;
        case HAIR_OLD_WISPY:
            ellipse(c, hx - rx - 4, hy + 6, 4.2, 7, p.hair);
            ellipse(c, hx + rx + 4, hy + 6, 4.2, 7, p.hair);
            ellipse(c, hx, hy + 10, rx + 1, 4, p.hairSh);
            break;
        default:
            // 短发在后颈留一点发脚。
            ellipse(c, hx, hy + 8, rx + 1, 5, p.hairSh);
            ellipse(c, hx, hy + 7, rx, 4, p.hair);
            break;
    }
}

// 前视图的刘海与侧发。画在脸之后、五官之前，所以眉毛可以压在刘海上看清表情。
inline void drawHairFront(Canvas& c, const Character& ch, int hx, int hy) {
    const Pal& p = ch.pal;
    const int rx = ch.body.faceRx, ry = ch.body.faceRy;
    switch (ch.hair) {
        case HAIR_SHORT_MESSY: {
            ellipse(c, hx, hy - ry + 3, rx + 4.5, 12, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 2, rx + 4, 11.5, p.hair);
            // 头顶翘起的两撮。
            P(c, {{hx - 10, hy - ry - 4}, {hx - 7, hy - ry - 10}, {hx - 4, hy - ry - 5}}, p.hair);
            P(c, {{hx + 1, hy - ry - 6}, {hx + 5, hy - ry - 11}, {hx + 8, hy - ry - 5}}, p.hair);
            P(c, {{hx - 2, hy - ry - 6}, {hx + 0, hy - ry - 11}, {hx + 3, hy - ry - 7}}, p.hair);
            // 鬓角。
            P(c, {{hx - rx - 3, hy - 6}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 6}, {hx - rx - 3, hy + 4}}, p.hair);
            P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 3, hy - 6}, {hx + rx + 3, hy + 4}, {hx + rx, hy + 6}}, p.hair);
            // 刘海：左长、中长、右短，略微不对称。
            P(c, {{hx - 12, hy - 9}, {hx - 8, hy - 4}, {hx - 11, hy + 3}, {hx - 14, hy - 2}, {hx - 14, hy - 8}}, p.hair);
            P(c, {{hx - 10, hy - 12}, {hx - 7, hy - 5}, {hx - 8, hy - 2}, {hx - 4, hy - 8}, {hx - 5, hy - 14}}, p.hair);
            P(c, {{hx - 6, hy - 13}, {hx - 3, hy - 6}, {hx - 1, hy - 2}, {hx + 2, hy - 8}, {hx + 2, hy - 15}}, p.hair);
            P(c, {{hx + 2, hy - 14}, {hx + 5, hy - 7}, {hx + 8, hy - 3}, {hx + 9, hy - 9}, {hx + 8, hy - 14}}, p.hair);
            P(c, {{hx + 9, hy - 12}, {hx + 12, hy - 5}, {hx + 13, hy + 1}, {hx + 14, hy - 6}, {hx + 13, hy - 13}}, p.hair);
            // 压暗右侧，提亮左上方。
            P(c, {{hx + 6, hy - ry - 5}, {hx + rx + 5, hy - ry + 3}, {hx + rx + 4, hy - 2}, {hx + 8, hy - 7}}, p.hairSh);
            P(c, {{hx - 10, hy - ry - 2}, {hx - 6, hy - ry - 7}, {hx + 2, hy - ry - 7}, {hx + 4, hy - ry - 5}, {hx - 5, hy - ry - 3}}, p.hairHi);
            line(c, hx - 6, hy - ry - 1, hx - 8, hy - 6, p.hairSh, 1);
            line(c, hx + 2, hy - ry - 1, hx + 4, hy - 7, p.hairSh, 1);
            if (ch.silverStreak) {
                P(c, {{hx + 7, hy - ry - 4}, {hx + 11, hy - ry - 2}, {hx + 11, hy - 2}, {hx + 8, hy - 5}}, rgb(0xD9DCE2));
                line(c, hx + 9, hy - ry - 1, hx + 10, hy - 5, rgb(0xF4F5F7), 1);
            }
            break;
        }
        case HAIR_FLUFFY: {
            ellipse(c, hx, hy - ry + 3, rx + 6.5, 13.5, p.hairSh);
            ellipse(c, hx - 8, hy - ry - 1, 7, 6.5, p.hair);
            ellipse(c, hx + 7, hy - ry, 7, 7, p.hair);
            ellipse(c, hx, hy - ry + 3, rx + 6, 13, p.hair);
            ellipse(c, hx - rx - 5, hy - 4, 4.5, 7, p.hair);
            ellipse(c, hx + rx + 5, hy - 4, 4.5, 7, p.hair);
            // 呆毛。
            line(c, hx + 2, hy - ry - 7, hx + 5, hy - ry - 12, p.line, 4);
            line(c, hx + 5, hy - ry - 12, hx + 9, hy - ry - 9, p.line, 4);
            line(c, hx + 2, hy - ry - 7, hx + 5, hy - ry - 12, p.hair, 2);
            line(c, hx + 5, hy - ry - 12, hx + 9, hy - ry - 9, p.hair, 2);
            // 圆钝的刘海。
            ellipse(c, hx - 7, hy - 10, 5.2, 6.2, p.hair);
            ellipse(c, hx - 1, hy - 9, 5.0, 7.0, p.hair);
            ellipse(c, hx + 6, hy - 10, 5.2, 6.2, p.hair);
            P(c, {{hx - 11, hy - 9}, {hx - 9, hy - 4}, {hx - 5, hy - 6}, {hx - 4, hy - 11}}, p.hair);
            P(c, {{hx - 4, hy - 8}, {hx - 2, hy - 3}, {hx + 2, hy - 4}, {hx + 4, hy - 9}}, p.hair);
            P(c, {{hx + 4, hy - 9}, {hx + 7, hy - 4}, {hx + 10, hy - 5}, {hx + 11, hy - 10}}, p.hair);
            // 两侧外翘的发梢。
            P(c, {{hx - rx - 8, hy + 1}, {hx - rx - 4, hy + 1}, {hx - rx - 3, hy + 9}, {hx - rx - 8, hy + 6}}, p.hair);
            P(c, {{hx + rx + 8, hy + 1}, {hx + rx + 4, hy + 1}, {hx + rx + 3, hy + 9}, {hx + rx + 8, hy + 6}}, p.hair);
            // 高光。
            P(c, {{hx - 11, hy - ry - 1}, {hx - 7, hy - ry - 6}, {hx + 1, hy - ry - 7}, {hx + 3, hy - ry - 5}, {hx - 6, hy - ry - 2}}, p.hairHi);
            ellipse(c, hx + 9, hy - ry - 2, 2.6, 2.0, p.hairHi);
            ellipse(c, hx - 12, hy - 7, 2.4, 3.0, p.hairSh);
            ellipse(c, hx + 12, hy - 6, 2.4, 3.4, p.hairSh);
            break;
        }
        case HAIR_LONG_STRAIGHT: {
            ellipse(c, hx, hy - ry + 4, rx + 5, 13, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 3, rx + 4.5, 12.5, p.hair);
            // 偏分：右侧一大片刘海扫过额头。
            P(c, {{hx - 4, hy - ry - 5}, {hx + 4, hy - ry - 5}, {hx + rx + 4, hy - 8}, {hx + rx + 5, hy + 2}, {hx + rx + 1, hy - 1}, {hx + 6, hy - 6}, {hx + 1, hy - 9}, {hx - 5, hy - 11}}, p.hair);
            P(c, {{hx - 4, hy - ry - 4}, {hx - rx - 2, hy - 9}, {hx - rx - 2, hy + 2}, {hx - rx, hy - 2}, {hx - 6, hy - 9}}, p.hair);
            // 垂在胸前的两束长发。
            P(c, {{hx - rx - 3, hy - 4}, {hx - rx - 1, hy - 6}, {hx - rx - 2, hy + 18}, {hx - rx - 5, hy + 40}, {hx - rx - 9, hy + 39}, {hx - rx - 7, hy + 14}}, p.hair);
            P(c, {{hx + rx + 1, hy - 6}, {hx + rx + 3, hy - 4}, {hx + rx + 7, hy + 14}, {hx + rx + 9, hy + 38}, {hx + rx + 5, hy + 41}, {hx + rx + 2, hy + 18}}, p.hair);
            // 鬓边细发。
            P(c, {{hx - rx - 4, hy - 6}, {hx - rx - 2, hy - 8}, {hx - rx - 3, hy + 10}, {hx - rx - 6, hy + 8}}, p.hair);
            P(c, {{hx + rx + 2, hy - 8}, {hx + rx + 4, hy - 6}, {hx + rx + 6, hy + 8}, {hx + rx + 3, hy + 10}}, p.hair);
            // 高光：顺着头顶扫下来的冰蓝。
            P(c, {{hx - 9, hy - ry - 1}, {hx - 5, hy - ry - 6}, {hx + 4, hy - ry - 6}, {hx + 6, hy - ry - 4}, {hx - 4, hy - ry - 2}}, p.hairHi);
            line(c, hx - rx - 6, hy + 16, hx - rx - 4, hy + 34, mixc(p.hairHi, rgb(0x8FB8FF), 0.45), 2);
            line(c, hx + rx + 5, hy + 14, hx + rx + 7, hy + 34, p.hairHi, 1);
            P(c, {{hx + 7, hy - ry - 3}, {hx + rx + 3, hy - 8}, {hx + rx + 2, hy - 2}, {hx + 9, hy - 7}}, p.hairSh);
            P(c, {{hx + rx + 4, hy + 12}, {hx + rx + 7, hy + 26}, {hx + rx + 8, hy + 36}, {hx + rx + 6, hy + 30}}, p.hairSh);
            break;
        }
        case HAIR_BOB_TWINS: {
            ellipse(c, hx, hy - ry + 3, rx + 6, 13, p.hairSh);
            ellipse(c, hx, hy - ry + 2, rx + 5.2, 12, p.hair);
            // 波波头的两侧，包到下颌。
            P(c, {{hx - rx - 4, hy - 7}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 8}, {hx - rx - 3, hy + 12}, {hx - rx - 6, hy + 7}}, p.hair);
            P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 4, hy - 7}, {hx + rx + 6, hy + 7}, {hx + rx + 3, hy + 12}, {hx + rx, hy + 8}}, p.hair);
            // 参差的可爱刘海，中间留一点缝。
            P(c, {{hx - 11, hy - 11}, {hx - 7, hy - 4}, {hx - 5, hy - 10}, {hx - 6, hy - 14}}, p.hair);
            P(c, {{hx - 6, hy - 13}, {hx - 2, hy - 5}, {hx + 0, hy - 13}}, p.hair);
            P(c, {{hx + 1, hy - 13}, {hx + 4, hy - 5}, {hx + 6, hy - 13}}, p.hair);
            P(c, {{hx + 6, hy - 13}, {hx + 9, hy - 5}, {hx + 12, hy - 10}, {hx + 12, hy - 14}}, p.hair);
            P(c, {{hx - 3, hy - 8}, {hx - 1, hy - 5}, {hx + 1, hy - 9}}, p.hairHi);
            // 高光与压暗。
            P(c, {{hx - 10, hy - ry - 1}, {hx - 6, hy - ry - 6}, {hx + 3, hy - ry - 6}, {hx + 5, hy - ry - 4}, {hx - 5, hy - ry - 2}}, p.hairHi);
            P(c, {{hx + 7, hy - ry - 3}, {hx + rx + 4, hy - 7}, {hx + rx + 5, hy + 4}, {hx + 9, hy - 6}}, p.hairSh);
            ellipse(c, hx + rx + 6, hy + 8, 2.2, 3.2, p.hairSh);
            break;
        }
        case HAIR_SHORT_SPIKY: {
            ellipse(c, hx, hy - ry + 3, rx + 4.5, 11, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 3, rx + 4, 10.5, p.hair);
            // 短而硬的发峰。
            P(c, {{hx - rx - 4, hy - ry + 5}, {hx - rx - 2, hy - ry - 4}, {hx - 7, hy - ry - 9}, {hx - 4, hy - ry - 3}, {hx - 1, hy - ry - 11}, {hx + 3, hy - ry - 4}, {hx + 8, hy - ry - 9}, {hx + rx + 2, hy - ry - 2}, {hx + rx + 4, hy - ry + 5}}, p.hair);
            // 鬓角与短刘海。
            P(c, {{hx - rx - 3, hy - 6}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 5}, {hx - rx - 3, hy + 3}}, p.hair);
            P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 3, hy - 6}, {hx + rx + 3, hy + 3}, {hx + rx, hy + 5}}, p.hair);
            P(c, {{hx - 11, hy - 10}, {hx - 8, hy - 4}, {hx - 5, hy - 9}}, p.hair);
            P(c, {{hx - 6, hy - 11}, {hx - 2, hy - 4}, {hx + 2, hy - 10}}, p.hair);
            P(c, {{hx + 2, hy - 10}, {hx + 6, hy - 4}, {hx + 9, hy - 10}}, p.hair);
            P(c, {{hx + 8, hy - 10}, {hx + 12, hy - 4}, {hx + 13, hy - 9}}, p.hair);
            P(c, {{hx - 9, hy - ry - 1}, {hx - 5, hy - ry - 6}, {hx + 3, hy - ry - 5}, {hx + 4, hy - ry - 3}, {hx - 4, hy - ry - 2}}, p.hairHi);
            P(c, {{hx + 7, hy - ry - 4}, {hx + rx + 3, hy - ry + 3}, {hx + rx + 3, hy - 1}, {hx + 8, hy - 6}}, p.hairSh);
            break;
        }
        case HAIR_OLD_WISPY: {
            // 旧棉絮一样的白发：头顶稀疏，两鬓蓬松，露出额头。
            ellipse(c, hx - rx - 4, hy - 6, 6, 9, p.hairSh);
            ellipse(c, hx + rx + 4, hy - 6, 6, 9, p.hairSh);
            ellipse(c, hx - 6, hy - ry - 1, 7.5, 5, p.hair);
            ellipse(c, hx + 6, hy - ry - 1, 7.5, 5, p.hair);
            ellipse(c, hx - 1, hy - ry - 3, 6, 4, p.hair);
            ellipse(c, hx - rx - 4, hy - 7, 5, 8, p.hair);
            ellipse(c, hx + rx + 4, hy - 7, 5, 8, p.hair);
            // 细碎的发丝。
            line(c, hx - 11, hy - ry - 4, hx - 5, hy - ry - 8, p.hair, 2);
            line(c, hx - 3, hy - ry - 6, hx + 3, hy - ry - 9, p.hair, 2);
            line(c, hx + 4, hy - ry - 5, hx + 2, hy - ry - 9, p.hair, 2);
            line(c, hx - rx - 7, hy - 3, hx - rx - 6, hy + 7, p.hair, 2);
            line(c, hx - rx - 4, hy - 2, hx - rx - 4, hy + 9, p.hairSh, 2);
            line(c, hx + rx + 6, hy - 2, hx + rx + 7, hy + 7, p.hair, 2);
            line(c, hx + rx + 4, hy - 1, hx + rx + 3, hy + 9, p.hairSh, 2);
            // 额前飘着的一缕。
            P(c, {{hx - 8, hy - 12}, {hx - 2, hy - 14}, {hx + 2, hy - 12}, {hx - 1, hy - 10}, {hx - 6, hy - 9}}, p.hair);
            line(c, hx - 8, hy - ry - 1, hx - 2, hy - ry - 4, rgb(0xFFFFFF), 1);
            ellipse(c, hx - rx - 5, hy - 8, 3, 5, p.hairHi);
            ellipse(c, hx + rx + 5, hy - 8, 2.6, 4.4, p.hairHi);
            break;
        }
        case HAIR_SILVER_SWEPT: {
            ellipse(c, hx, hy - ry + 4, rx + 5, 11, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 3, rx + 4.5, 10.5, p.hair);
            // 偏分后梳的银发，额头露出。
            P(c, {{hx - 6, hy - ry - 5}, {hx + 2, hy - ry - 7}, {hx + rx + 4, hy - 7}, {hx + rx + 5, hy - 2}, {hx + rx + 2, hy - 2}, {hx + 6, hy - 8}, {hx - 2, hy - 9}}, p.hair);
            P(c, {{hx - 6, hy - ry - 5}, {hx - rx - 3, hy - 7}, {hx - rx - 4, hy + 0}, {hx - rx - 2, hy - 5}, {hx - 8, hy - 10}}, p.hair);
            P(c, {{hx - rx - 2, hy - 5}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 5}, {hx - rx - 2, hy + 3}}, p.hairSh);
            P(c, {{hx + rx + 1, hy - 6}, {hx + rx + 3, hy - 5}, {hx + rx + 2, hy + 4}, {hx + rx, hy + 5}}, p.hairSh);
            // 梳理的线条与高光。
            line(c, hx - 5, hy - ry - 2, hx + 5, hy - ry - 4, p.hairHi, 2);
            line(c, hx - 3, hy - ry + 0, hx + 8, hy - ry - 2, p.hairHi, 1);
            line(c, hx - 4, hy - ry + 0, hx - 8, hy - 7, p.hairSh, 1);
            line(c, hx + 3, hy - ry - 1, hx + 9, hy - 5, p.hairSh, 1);
            P(c, {{hx + 8, hy - ry - 3}, {hx + rx + 3, hy - 6}, {hx + rx + 3, hy - 2}, {hx + 10, hy - 7}}, p.hairSh);
            if (ch.twistedFace) {
                line(c, hx - 6, hy - ry, hx - 8, hy - 2, p.hair, 2);
                line(c, hx + 8, hy - ry, hx + 11, hy + 1, p.hairSh, 2);
            }
            break;
        }
        case HAIR_GREY_WAVY: {
            ellipse(c, hx, hy - ry + 3, rx + 7, 13, p.hairSh);
            ellipse(c, hx, hy - ry + 2, rx + 6, 12, p.hair);
            // 两侧微卷的发团。
            ellipse(c, hx - rx - 5, hy - 5, 5.2, 8, p.hair);
            ellipse(c, hx + rx + 5, hy - 5, 5.2, 8, p.hair);
            P(c, {{hx - rx - 8, hy + 1}, {hx - rx - 4, hy + 3}, {hx - rx - 3, hy + 10}, {hx - rx - 7, hy + 8}}, p.hair);
            P(c, {{hx + rx + 8, hy + 1}, {hx + rx + 4, hy + 3}, {hx + rx + 3, hy + 10}, {hx + rx + 7, hy + 8}}, p.hair);
            // 波浪形刘海。
            ellipse(c, hx - 7, hy - 10, 5.6, 6.4, p.hair);
            ellipse(c, hx, hy - 9, 5.4, 6.8, p.hair);
            ellipse(c, hx + 7, hy - 10, 5.6, 6.4, p.hair);
            P(c, {{hx - 12, hy - 9}, {hx - 9, hy - 4}, {hx - 5, hy - 6}, {hx - 4, hy - 11}}, p.hair);
            P(c, {{hx - 4, hy - 8}, {hx - 2, hy - 3}, {hx + 2, hy - 4}, {hx + 4, hy - 9}}, p.hair);
            P(c, {{hx + 4, hy - 9}, {hx + 7, hy - 4}, {hx + 11, hy - 5}, {hx + 12, hy - 10}}, p.hair);
            // 卷曲的发梢与高光。
            line(c, hx - rx - 6, hy + 2, hx - rx - 7, hy + 7, p.hairSh, 2);
            line(c, hx + rx + 6, hy + 2, hx + rx + 7, hy + 7, p.hairSh, 2);
            P(c, {{hx - 11, hy - ry - 1}, {hx - 6, hy - ry - 6}, {hx + 3, hy - ry - 6}, {hx + 5, hy - ry - 4}, {hx - 5, hy - ry - 2}}, p.hairHi);
            ellipse(c, hx + 10, hy - ry - 1, 2.8, 2.2, p.hairHi);
            ellipse(c, hx - 13, hy - 4, 2.4, 3.4, p.hairSh);
            break;
        }
        case HAIR_HARD_CROP: {
            ellipse(c, hx, hy - ry + 4, rx + 4.5, 10, p.hairSh);
            // 平顶短硬发，前额发际线压得低。
            P(c, {{hx - rx - 4, hy - ry + 6}, {hx - rx - 3, hy - ry - 1}, {hx - rx + 2, hy - ry - 4}, {hx - 4, hy - ry - 6}, {hx + 2, hy - ry - 5}, {hx + 7, hy - ry - 6}, {hx + rx - 1, hy - ry - 3}, {hx + rx + 3, hy - ry - 1}, {hx + rx + 4, hy - ry + 7}, {hx + rx + 4, hy - 4}, {hx + 9, hy - 8}, {hx + 4, hy - 9}, {hx - 2, hy - 9}, {hx - 8, hy - 8}, {hx - rx - 4, hy - 4}}, p.hair);
            // 几撮短刘海。
            P(c, {{hx - 11, hy - 10}, {hx - 8, hy - 4}, {hx - 6, hy - 9}}, p.hair);
            P(c, {{hx - 5, hy - 10}, {hx - 1, hy - 4}, {hx + 2, hy - 10}}, p.hair);
            P(c, {{hx + 3, hy - 10}, {hx + 7, hy - 4}, {hx + 9, hy - 10}}, p.hair);
            P(c, {{hx - rx - 3, hy - 6}, {hx - rx - 1, hy - 7}, {hx - rx, hy + 4}, {hx - rx - 3, hy + 3}}, p.hair);
            P(c, {{hx + rx + 1, hy - 7}, {hx + rx + 3, hy - 6}, {hx + rx + 3, hy + 3}, {hx + rx, hy + 4}}, p.hair);
            P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 4}, {hx + 4, hy - ry - 4}, {hx + 6, hy - ry - 2}, {hx - 3, hy - ry - 1}}, p.hairHi);
            P(c, {{hx + 7, hy - ry - 3}, {hx + rx + 2, hy - ry + 2}, {hx + rx + 2, hy - 2}, {hx + 9, hy - 7}}, p.hairSh);
            // 两鬓一点灰。
            speckle(c, hx - rx - 2, hy - 7, hx - rx + 1, hy - 1, rgb(0x9A948C), 220, 91);
            speckle(c, hx + rx - 1, hy - 7, hx + rx + 2, hy - 1, rgb(0x9A948C), 220, 92);
            break;
        }
        case HAIR_BUN: {
            // 向后梳的头发，发髻在头顶偏后，额头露出来。
            ellipse(c, hx, hy - ry - 2, rx + 4.5, 8.6, p.hairSh);
            ellipse(c, hx, hy - ry - 3, rx + 4.2, 8.0, p.hair);
            P(c, {{hx - rx - 4, hy - ry + 6}, {hx - rx - 1, hy - ry + 5}, {hx - rx - 1, hy + 4}, {hx - rx - 3, hy + 2}, {hx - rx - 5, hy - 6}}, p.hair);
            P(c, {{hx + rx + 1, hy - ry + 5}, {hx + rx + 4, hy - ry + 6}, {hx + rx + 5, hy - 6}, {hx + rx + 3, hy + 2}, {hx + rx + 1, hy + 4}}, p.hair);
            P(c, {{hx - rx - 3, hy - 7}, {hx - rx - 1, hy - 8}, {hx - rx - 1, hy + 4}, {hx - rx - 3, hy + 2}}, p.hair);
            P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 3, hy - 7}, {hx + rx + 3, hy + 2}, {hx + rx + 1, hy + 4}}, p.hair);
            // 发髻。
            ellipse(c, hx + 1, hy - ry - 9, 8.4, 7.2, p.line);
            ellipse(c, hx + 1, hy - ry - 9, 7.4, 6.2, p.hair);
            ellipse(c, hx - 1, hy - ry - 11, 4.2, 3.2, p.hairHi);
            line(c, hx - 3, hy - ry - 7, hx + 4, hy - ry - 11, p.hairSh, 2);
            // 发簪。
            line(c, hx - 8, hy - ry - 7, hx + 11, hy - ry - 12, rgb(0x7A4A2E), 3);
            ellipse(c, hx + 11, hy - ry - 12, 2.2, 2.2, p.trim);
            ellipse(c, hx - 8, hy - ry - 7, 1.8, 1.8, rgb(0xE8D8B8));
            // 中分与鬓边碎发。
            line(c, hx, hy - ry + 1, hx, hy - ry + 5, p.hairSh, 1);
            line(c, hx - rx - 4, hy - 4, hx - rx - 5, hy + 5, p.hair, 2);
            line(c, hx + rx + 4, hy - 4, hx + rx + 5, hy + 5, p.hair, 2);
            line(c, hx - rx - 6, hy + 3, hx - rx - 7, hy + 9, p.hairSh, 2);
            line(c, hx + rx + 6, hy + 3, hx + rx + 7, hy + 9, p.hairSh, 2);
            // 两鬓灰丝。
            speckle(c, hx - rx - 3, hy - 7, hx - rx + 1, hy + 1, rgb(0xB9B0A2), 280, 71);
            speckle(c, hx + rx - 1, hy - 7, hx + rx + 3, hy + 1, rgb(0xB9B0A2), 280, 72);
            P(c, {{hx - 9, hy - ry - 1}, {hx - 5, hy - ry - 5}, {hx + 1, hy - ry - 5}, {hx + 2, hy - ry - 3}, {hx - 5, hy - ry - 2}}, p.hairHi);
            break;
        }
        case HAIR_WORKER_SHORT:
        case HAIR_WORKER_MID:
        case HAIR_WORKER_OLD: {
            bool old = ch.hair == HAIR_WORKER_OLD;
            ellipse(c, hx, hy - ry + 3, rx + 4.5, old ? 10 : 11.5, p.hairSh);
            ellipse(c, hx, hy - ry + 2, rx + 4, old ? 9 : 11, p.hair);
            if (old) {
                ellipse(c, hx - 7, hy - ry - 2, 6, 4.6, p.hair);
                ellipse(c, hx + 7, hy - ry - 2, 6, 4.6, p.hair);
                line(c, hx - 8, hy - ry - 5, hx - 2, hy - ry - 8, p.hair, 2);
                line(c, hx + 2, hy - ry - 6, hx + 7, hy - ry - 8, p.hair, 2);
                P(c, {{hx - rx - 3, hy - 6}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 5}, {hx - rx - 3, hy + 3}}, p.hair);
                P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 3, hy - 6}, {hx + rx + 3, hy + 3}, {hx + rx, hy + 5}}, p.hair);
                line(c, hx - rx - 5, hy - 3, hx - rx - 5, hy + 6, p.hair, 2);
                line(c, hx + rx + 5, hy - 3, hx + rx + 5, hy + 6, p.hair, 2);
                P(c, {{hx - 7, hy - 9}, {hx - 3, hy - 4}, {hx - 1, hy - 9}}, p.hair);
                P(c, {{hx + 2, hy - 9}, {hx + 6, hy - 4}, {hx + 8, hy - 9}}, p.hair);
            } else {
                P(c, {{hx - rx - 3, hy - 7}, {hx - rx - 1, hy - 8}, {hx - rx, hy + 5}, {hx - rx - 3, hy + 3}}, p.hair);
                P(c, {{hx + rx + 1, hy - 8}, {hx + rx + 3, hy - 7}, {hx + rx + 3, hy + 3}, {hx + rx, hy + 5}}, p.hair);
                P(c, {{hx - 11, hy - 10}, {hx - 8, hy - 4}, {hx - 5, hy - 9}}, p.hair);
                P(c, {{hx - 5, hy - 11}, {hx - 1, hy - 4}, {hx + 2, hy - 10}}, p.hair);
                P(c, {{hx + 3, hy - 10}, {hx + 7, hy - 4}, {hx + 9, hy - 10}}, p.hair);
                P(c, {{hx + 8, hy - 10}, {hx + 12, hy - 4}, {hx + 13, hy - 9}}, p.hair);
                P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 5}, {hx + 3, hy - ry - 4}, {hx + 4, hy - ry - 2}, {hx - 4, hy - ry - 1}}, p.hairHi);
                P(c, {{hx + 7, hy - ry - 3}, {hx + rx + 3, hy - ry + 3}, {hx + rx + 3, hy - 1}, {hx + 8, hy - 6}}, p.hairSh);
            }
            break;
        }
        default:
            break;
    }
}

// 扭曲的脸：不是怪物，是同一张脸像纸一样折叠，笑容错位，牙齿层叠。
inline void drawTwistedFeatures(Canvas& c, const Character& ch, int hx, int hy, const Mood& m, Expr e) {
    const Pal& p = ch.pal;
    const Face& f = ch.face;
    int rx = ch.body.faceRx, ry = ch.body.faceRy;
    int ey = hy + f.eyeY;
    // 右侧脸被拉长、折叠，叠出一层错位的皮肉。
    P(c, {{hx + 2, hy + 2}, {hx + rx + 2, hy - 2}, {hx + rx + 4, hy + ry + 2}, {hx + rx - 2, hy + ry + 6}, {hx + 4, hy + ry + 2}}, p.skinSh);
    P(c, {{hx - rx + 1, hy + 1}, {hx - rx - 1, hy + 4}, {hx - 6, hy + ry + 2}, {hx + 2, hy + ry + 4}, {hx + rx + 1, hy + ry + 1}, {hx + rx - 4, hy + 2}}, fade(rgb(0x8A5E4C), 70));
    // 折痕：斜着穿过面颊。
    line(c, hx - rx + 3, hy - 3, hx + rx - 1, hy + 1, fade(darken(p.skinSh, 0.55), 190), 2);
    line(c, hx - rx + 2, hy + 4, hx + rx + 1, hy + 7, fade(darken(p.skinSh, 0.55), 200), 2);
    line(c, hx - 5, hy + 7, hx + rx - 2, hy + ry + 1, p.line, 1);
    line(c, hx + rx - 4, hy - 1, hx + rx + 2, hy + 5, fade(darken(p.skinSh, 0.5), 180), 2);

    // 眼睛变窄，像投币口；左右高低错开。
    bool fear = e == E_TWIST_FEAR || e == E_FEAR;
    bool angry = e == E_TWIST_ANGRY || e == E_ANGRY;
    int eyeY[2] = {ey - 1, ey + 2};
    int xs[2] = {hx - f.eyeGap - 1, hx + f.eyeGap + 2};
    for (int i = 0; i < 2; ++i) {
        int ex = xs[i], yy = eyeY[i], s = i == 0 ? -1 : 1;
        if (fear) {
            // 恐惧时缝隙睁大一点，露出小块眼白和缩小的瞳孔。
            ellipse(c, ex, yy, 5.0, 4.2, p.sclera);
            ellipse(c, ex + s, yy, 2.2, 2.6, rgb(0x4A4A54));
            ellipse(c, ex + s, yy + 0.4, 1.1, 1.4, rgb(0x16151A));
            rect(c, ex - 1, yy - 2, ex, yy - 1, rgb(0xFFFFFF));
            line(c, ex - 6, yy - 4, ex + 6, yy - 5, p.line, 2);
            line(c, ex + s * 6, yy - 5, ex + s * 9, yy - 7, p.line, 2);
        } else {
            // 投币口一样的窄眼，眼白只剩一条亮缝。
            P(c, {{ex - 6, yy - 1}, {ex + 5, yy - 3}, {ex + 7, yy - 1}, {ex + 5, yy + 2}, {ex - 5, yy + 2}}, p.line);
            P(c, {{ex - 4, yy}, {ex + 4, yy - 2}, {ex + 5, yy}, {ex + 3, yy + 1}, {ex - 3, yy + 1}}, p.sclera);
            ellipse(c, ex + 1, yy, 2.0, 2.1, s == 0 ? rgb(0x5A4A32) : rgb(0x5A4A32));
            rect(c, ex + 1, yy - 1, ex + 2, yy - 1, rgb(0xFFFFFF));
            line(c, ex - 7, yy - 5, ex + 6, yy - 7, p.line, 2);
            line(c, ex + s * 6, yy - 6, ex + s * 9, yy - 8, p.line, 2);
        }
    }
    // 眉毛一高一低。
    int by = ey - 7;
    int tilt = angry ? 2 : (fear ? -2 : 1);
    line(c, hx - f.eyeGap - 6, by + tilt * 2 - 2, hx - f.eyeGap + 3, by - tilt - 1, p.brow, 2);
    line(c, hx + f.eyeGap - 3, by - tilt - 3, hx + f.eyeGap + 7, by + tilt - 4, p.brow, 2);
    // 鼻子拉长。
    line(c, hx + 2, hy + 5, hx + 4, hy + 8, p.line, 1);
    // 嘴：太宽，一边高一边低，牙齿叠成好几层。
    int my = hy + int(std::lround(ry * 0.62));
    if (fear) {
        ellipse(c, hx + 2, my + 2, 6.0, 4.0, p.line);
        ellipse(c, hx + 2, my + 2, 4.8, 2.8, darken(p.mouth, 0.7));
        rect(c, hx - 2, my, hx + 5, my + 1, p.teeth);
        for (int tx = hx - 1; tx <= hx + 4; tx += 2) rect(c, tx, my, tx, my + 1, p.line);
        rect(c, hx - 1, my + 3, hx + 5, my + 4, p.teeth);
        for (int tx = hx; tx <= hx + 4; tx += 2) rect(c, tx, my + 3, tx, my + 4, p.line);
    } else if (angry) {
        P(c, {{hx - 10, my + 1}, {hx - 2, my - 1}, {hx + 12, my + 1}, {hx + 10, my + 6}, {hx + 1, my + 7}, {hx - 8, my + 5}}, p.line);
        P(c, {{hx - 8, my + 1}, {hx + 10, my + 1}, {hx + 9, my + 5}, {hx - 6, my + 4}}, rgb(0x3A1A1C));
        rect(c, hx - 7, my + 1, hx + 9, my + 2, p.teeth);
        for (int tx = hx - 5; tx <= hx + 8; tx += 3) rect(c, tx, my + 1, tx, my + 3, p.line);
        rect(c, hx - 6, my + 4, hx + 8, my + 5, p.teeth);
        for (int tx = hx - 3; tx <= hx + 7; tx += 3) rect(c, tx, my + 4, tx, my + 5, p.line);
    } else {
        P(c, {{hx - 11, my - 1}, {hx - 3, my - 2}, {hx + 13, my - 4}, {hx + 10, my + 3}, {hx + 2, my + 5}, {hx - 8, my + 3}}, p.line);
        P(c, {{hx - 9, my}, {hx + 11, my - 2}, {hx + 8, my + 3}, {hx - 6, my + 2}}, rgb(0x3A1A1C));
        // 三层牙：上排、错位的中排、下排。
        rect(c, hx - 9, my, hx + 10, my + 1, p.teeth);
        for (int tx = hx - 7; tx <= hx + 9; tx += 3) rect(c, tx, my, tx, my + 2, p.line);
        rect(c, hx - 7, my + 2, hx + 11, my + 3, p.teeth);
        for (int tx = hx - 5; tx <= hx + 10; tx += 3) rect(c, tx, my + 2, tx, my + 4, p.line);
        rect(c, hx - 5, my + 4, hx + 8, my + 5, p.teeth);
        for (int tx = hx - 3; tx <= hx + 7; tx += 3) rect(c, tx, my + 4, tx, my + 5, p.line);
        line(c, hx - 12, my - 4, hx - 9, my - 1, p.line, 2);
        line(c, hx + 14, my - 5, hx + 11, my - 3, p.line, 2);
    }
    // 嘴角的法令纹被笑容扯开。
    line(c, hx - 11, my - 4, hx - 13, my + 2, fade(darken(p.skinSh, 0.5), 200), 2);
    line(c, hx + 13, my - 5, hx + 14, my + 1, fade(darken(p.skinSh, 0.5), 200), 2);
    if (m.sweat) {
        ellipse(c, hx + rx + 5, hy - 9, 2.0, 3.2, rgb(0xBFE2EE));
        rect(c, hx + rx + 4, hy - 9, hx + rx + 4, hy - 8, rgb(0xFFFFFF));
    }
    if (m.vein) {
        for (int k = 0; k < 2; ++k) {
            line(c, hx + 10 + k * 3, hy - 14, hx + 13 + k * 3, hy - 10, rgb(0xB53A36), 2);
            line(c, hx + 13 + k * 3, hy - 14, hx + 10 + k * 3, hy - 10, rgb(0xB53A36), 2);
        }
    }
}

// 无面与“脸回来”的过渡。11 的无面工人用 0/1/2 三档。
inline void drawFacelessFeatures(Canvas& c, const Character& ch, int hx, int hy, const Mood& m, Expr e) {
    const Pal& p = ch.pal;
    const Face& f = ch.face;
    int ey = hy + f.eyeY;
    int exL = hx - f.eyeGap, exR = hx + f.eyeGap;
    int my = hy + int(std::lround(ch.body.faceRy * 0.62));
    // 无论有没有五官，脸都保留一点人味：脸颊的暖色与耳下的阴影。
    ellipse(c, hx - f.eyeGap - 2, ey + 6, 3.4, 2.0, fade(p.blush, 80));
    ellipse(c, hx + f.eyeGap + 2, ey + 6, 3.4, 2.0, fade(p.blush, 80));
    if (ch.faceReturn <= 0 && e != E_FAINT && e != E_RETURN) return;
    RGBA faint = fade(p.line, 120);
    RGBA soft = fade(mixc(p.line, p.skin, 0.25), 170);
    if (ch.faceReturn == 1 || e == E_FAINT) {
        // 听到名字的瞬间：眉与眼的位置浮出很淡的痕迹。
        line(c, exL - 4, ey - 6, exL + 3, ey - 6, faint, 1);
        line(c, exR - 3, ey - 6, exR + 4, ey - 6, faint, 1);
        line(c, exL - 4, ey + 1, exL + 3, ey + 1, faint, 2);
        line(c, exR - 3, ey + 1, exR + 4, ey + 1, faint, 2);
        return;
    }
    // 名字回来：简单的五官，仍比常人扁平，像刚印上去的铅字。
    for (int s = -1; s <= 1; s += 2) {
        int ex = s < 0 ? exL : exR;
        ellipse(c, ex, ey + 1, 2.4, 3.2, soft);
        ellipse(c, ex, ey + 1, 1.5, 2.2, fade(p.iris, 200));
        rect(c, ex - 1, ey - 1, ex - 1, ey - 1, rgb(0xFFFFFF));
        line(c, ex - 4, ey - 6, ex + 4, ey - 6 + (s < 0 ? 1 : -1) * 0 + 0, fade(p.brow, 190), 2);
    }
    line(c, hx - 3, my, hx - 1, my + 1, soft, 2);
    line(c, hx - 1, my + 1, hx + 2, my + 1, soft, 2);
    line(c, hx + 2, my + 1, hx + 4, my, soft, 2);
    if (m.sweat) {
        ellipse(c, hx + ch.body.faceRx + 5, hy - 9, 2.0, 3.2, rgb(0xBFE2EE));
    }
}

// 头部的全部绘制：耳、脸、头发、五官、标记、眼镜、头饰、泪汗。
inline void drawHeadFront(Canvas& c, const Character& ch, Expr e, const Mood& m) {
    const Pal& p = ch.pal;
    const Face& f = ch.face;
    const int hx = ch.body.cx + m.headDx;
    const int hy = ch.body.headCy + m.headDy;
    const int rx = ch.body.faceRx, ry = ch.body.faceRy;
    const int ey = hy + f.eyeY;
    const int mouthY = hy + int(std::lround(ry * 0.62));
    const int mw = f.mouthW + m.mouthW;

    // 耳朵。
    drawEar(c, hx - rx - 1, hy + 1, p);
    drawEar(c, hx + rx + 1, hy + 1, p);

    // 脸型与体积。
    fillFaceShape(c, hx, hy, rx, ry, f.shape, p.skin);
    // 右侧暗部沿轮廓扫一遍。
    for (int y = hy - ry + 3; y <= hy + ry; ++y) {
        int edge = -1;
        for (int x = hx; x <= hx + rx + 3; ++x) if (c.at(x, y).a > 128) edge = x;
        if (edge < 0) continue;
        int thick = (y < hy - 2) ? 1 : 2;
        for (int x = edge - thick; x <= edge; ++x) if (c.at(x, y).a > 128) c.blend(x, y, p.skinSh);
    }
    // 刘海下的投影。
    tintExisting(c, hx - rx, hy - ry, hx + rx, hy - ry + 6, fade(p.skinSh, 130), true);
    // 下巴与脖子交界。
    tintExisting(c, hx - rx + 3, hy + ry - 3, hx + rx - 3, hy + ry, fade(p.skinSh, 150));

    // 阴影带（恐惧、麻木、狼狈时压在眼窝上）。
    if (m.shadow) {
        for (int yy = ey - 7; yy <= ey + 4; ++yy)
            for (int xx = hx - rx + 1; xx <= hx + rx - 1; ++xx)
                if (c.at(xx, yy).a > 128) c.blend(xx, yy, fade(rgb(0x2A2630), 64));
    }

    // 腮红。
    int blush = std::max(f.baseBlush, m.blush);
    if (blush > 0 && !ch.blankFace) {
        int a = blush >= 2 ? 150 : 95;
        ellipse(c, hx - rx + 4, ey + 5, 3.8, 2.2, fade(p.blush, a));
        ellipse(c, hx + rx - 4, ey + 5, 3.8, 2.2, fade(p.blush, a));
        if (blush >= 2) {
            for (int k = 0; k < 3; ++k) {
                rect(c, hx - rx + 2 + k * 2, ey + 5, hx - rx + 3 + k * 2, ey + 5, fade(darken(p.blush, 0.25), 180));
                rect(c, hx + rx - 7 + k * 2, ey + 5, hx + rx - 6 + k * 2, ey + 5, fade(darken(p.blush, 0.25), 180));
            }
        }
    }

    // 头发（刘海覆盖额头）。
    drawHairFront(c, ch, hx, hy);

    if (ch.twistedFace) {
        drawTwistedFeatures(c, ch, hx, hy, m, e);
    } else if (ch.blankFace) {
        drawFacelessFeatures(c, ch, hx, hy, m, e);
        // 01F 的恐惧与麻木仍需汗珠，但脸上不出现五官。
        if (m.sweat) {
            ellipse(c, hx + rx + 5, hy - 9, 2.0, 3.2, rgb(0xBFE2EE));
            rect(c, hx + rx + 4, hy - 9, hx + rx + 4, hy - 8, rgb(0xFFFFFF));
        }
    } else {
        // 雀斑。
        if (f.freckles) {
            const int fx[] = {-7, -5, -3, 4, 6, 8, -1, 1};
            const int fy[] = {4, 5, 4, 4, 5, 4, 3, 3};
            for (int i = 0; i < 8; ++i) rect(c, hx + fx[i], ey + fy[i], hx + fx[i], ey + fy[i], rgb(0xBD8262));
        }
        // 眉毛、眼睛。
        drawBrow(c, ch, hx - f.eyeGap, ey, -1, m);
        drawBrow(c, ch, hx + f.eyeGap, ey, +1, m);
        drawEye(c, ch, hx - f.eyeGap, ey, -1, m, false);
        drawEye(c, ch, hx + f.eyeGap, ey, +1, m, f.whiteEye);
        // 鼻子。
        {
            int ny = hy + int(std::lround(ry * 0.42));
            RGBA nc = mixc(p.skinSh, p.line, (f.old || f.shape == FACE_ANGULAR) ? 0.42 : 0.25);
            line(c, hx, ny, hx + 1, ny + 1, nc, 1);
            if (f.old) line(c, hx + 1, ny + 1, hx + 2, ny + 1, nc, 1);
        }
        // 嘴。
        drawMouth(c, hx + (m.headDx ? 0 : 0), mouthY, mw, ch, m);

        // 嘴角小痣（白露）。
        if (f.mole) {
            int mx = hx + mw / 2 + 2;
            rect(c, mx, mouthY + 1, mx + 1, mouthY + 2, rgb(0x4A3428));
            rect(c, mx, mouthY + 1, mx, mouthY + 1, rgb(0x6A4A38));
        }
        // 眉骨旧疤（夏屿）。在左眉，即观者右侧。
        if (f.scarBrow) {
            line(c, hx + 7, ey - 8, hx + 12, ey - 2, rgb(0xE8C4B2), 2);
            line(c, hx + 8, ey - 7, hx + 11, ey - 3, rgb(0xC99383), 1);
            rect(c, hx + 9, ey - 6, hx + 11, ey - 5, p.skinSh);
        }
        // 胡茬（厉鸿）。
        if (f.stubble) {
            for (int yy = mouthY - 3; yy <= hy + ry - 1; ++yy)
                for (int xx = hx - rx + 4; xx <= hx + rx - 4; ++xx) {
                    if (c.at(xx, yy).a < 128) continue;
                    if (((xx * 7 + yy * 13) % 5) == 0) c.blend(xx, yy, fade(rgb(0x4A4650), 90));
                }
        }
    }

    // 皱纹、笑纹、烟灰、面粉、纸灰都画在头发之后，避免被刘海盖掉。
    if (!ch.blankFace) {
        if (f.wrinkles) {
            line(c, hx - 5, hy - ry + 4, hx + 4, hy - ry + 4, fade(darken(p.skinSh, 0.35), 200), 1);
            line(c, hx - 4, hy - ry + 7, hx + 3, hy - ry + 7, fade(darken(p.skinSh, 0.35), 200), 1);
            // 鱼尾纹。
            line(c, hx - rx - 2, ey - 2, hx - rx - 5, ey - 4, fade(darken(p.skinSh, 0.4), 190), 1);
            line(c, hx - rx - 2, ey + 1, hx - rx - 5, ey + 1, fade(darken(p.skinSh, 0.4), 190), 1);
            line(c, hx + rx + 2, ey - 2, hx + rx + 5, ey - 4, fade(darken(p.skinSh, 0.4), 190), 1);
            line(c, hx + rx + 2, ey + 1, hx + rx + 5, ey + 1, fade(darken(p.skinSh, 0.4), 190), 1);
            // 法令纹。
            line(c, hx - 5, hy + 6, hx - 8, hy + 11, fade(darken(p.skinSh, 0.45), 190), 1);
            line(c, hx + 5, hy + 6, hx + 8, hy + 11, fade(darken(p.skinSh, 0.45), 190), 1);
            // 老人斑。
            rect(c, hx - 9, hy + 2, hx - 8, hy + 2, fade(rgb(0x9A7058), 160));
            rect(c, hx + 6, hy - 2, hx + 7, hy - 1, fade(rgb(0x9A7058), 140));
            rect(c, hx + 2, hy + 12, hx + 3, hy + 12, fade(rgb(0x9A7058), 130));
        }
        if (f.smileLines) {
            line(c, hx - mw / 2 - 3, mouthY - 1, hx - mw / 2 - 4, mouthY + 2, fade(darken(p.skinSh, 0.4), 160), 1);
            line(c, hx + mw / 2 + 3, mouthY - 1, hx + mw / 2 + 4, mouthY + 2, fade(darken(p.skinSh, 0.4), 160), 1);
            line(c, hx - rx - 1, ey - 2, hx - rx - 3, ey - 3, fade(darken(p.skinSh, 0.35), 140), 1);
            line(c, hx + rx + 1, ey - 2, hx + rx + 3, ey - 3, fade(darken(p.skinSh, 0.35), 140), 1);
        }
        if (f.smooth) {
            // 保养得过分光滑的皮肤：额头与颧骨一点反光，像假面。
            tintExisting(c, hx - rx + 2, hy - ry + 3, hx - 1, hy - ry + 5, fade(rgb(0xFFFFFF), 60));
            ellipse(c, hx - rx + 4, ey + 4, 3.0, 1.6, fade(rgb(0xFFFFFF), 55));
            ellipse(c, hx + rx - 5, ey + 4, 2.6, 1.4, fade(rgb(0xFFFFFF), 45));
        }
        if (f.soot) {
            for (int k = 0; k < 5; ++k) {
                ellipse(c, hx - 9 + k * 2, ey + 7 + (k % 2), 2.2, 1.4, fade(rgb(0x4A464A), 95));
                ellipse(c, hx + 6 + (k % 3) * 2, ey + 8 + (k % 2), 1.8, 1.2, fade(rgb(0x4A464A), 80));
            }
            speckle(c, hx - rx, hy - ry + 8, hx + rx, hy + ry - 2, fade(rgb(0x39363A), 120), 60, 33);
        }
        if (f.flour) {
            ellipse(c, hx - 8, ey + 7, 3.4, 2.0, fade(rgb(0xFFFDF6), 130));
            speckle(c, hx - rx, hy - 4, hx + rx, hy + ry, fade(rgb(0xFFFDF6), 170), 45, 44);
        }
    }

    // 眼镜、花饰、耳钉。
    if (!ch.blankFace && !ch.twistedFace) {
        drawGlasses(c, ch, hx, hy);
    } else if (ch.twistedFace && f.glassesRound) {
        drawGlasses(c, ch, hx, hy);
    }
    if (f.gardenia) drawGardenia(c, ch, hx + rx + 2, hy - 9);
    if (f.earringPencil) drawPencilEarring(c, ch, hx + rx + 1, hy + 6);

    // 泪、汗、青筋。
    if (m.tears && !ch.blankFace) {
        for (int s = -1; s <= 1; s += 2) {
            int ex = hx + s * f.eyeGap;
            int x0 = ex + s * 3;
            for (int y = ey + 3; y <= ey + 11; ++y) {
                int xx = x0 + (y - ey - 3) / 4 * s;
                rect(c, xx, y, xx + 1, y, fade(rgb(0xBFE2EE), 230));
                if (((y - ey) % 3) == 0) rect(c, xx, y, xx, y, rgb(0xFFFFFF));
            }
            ellipse(c, x0 + s * 2, ey + 13, 2.0, 2.8, rgb(0xD5EEF6));
            rect(c, x0 + s * 2 - 1, ey + 12, x0 + s * 2 - 1, ey + 12, rgb(0xFFFFFF));
        }
    } else if (m.tearGlint && !ch.blankFace) {
        rect(c, hx - f.eyeGap + 3, ey + 5, hx - f.eyeGap + 4, ey + 5, fade(rgb(0xD5EEF6), 230));
        rect(c, hx + f.eyeGap - 4, ey + 5, hx + f.eyeGap - 3, ey + 5, fade(rgb(0xD5EEF6), 230));
    }
    if (m.sweat && !(ch.blankFace && m.sweat)) {
        ellipse(c, hx + rx + 5, hy - 9, 2.0, 3.2, rgb(0xBFE2EE));
        rect(c, hx + rx + 4, hy - 9, hx + rx + 4, hy - 8, rgb(0xFFFFFF));
        if (e == E_AWKWARD || e == E_HELPLESS) {
            ellipse(c, hx - rx - 5, hy - 4, 1.8, 2.8, rgb(0xBFE2EE));
            rect(c, hx - rx - 6, hy - 4, hx - rx - 6, hy - 3, rgb(0xFFFFFF));
        }
    }
    if (m.vein && !ch.twistedFace) {
        for (int k = 0; k < 2; ++k) {
            line(c, hx + 10 + k * 3, hy - 15, hx + 13 + k * 3, hy - 11, rgb(0xB53A36), 2);
            line(c, hx + 13 + k * 3, hy - 15, hx + 10 + k * 3, hy - 11, rgb(0xB53A36), 2);
        }
    }
}
