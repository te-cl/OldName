// 旧名字 立绘代码块：正、侧、背三视图与镜面/舞台背景的合成。
#pragma once

#include "oldname_body.h"
#include "oldname_face.h"

// ---------- 背景 ----------

inline void drawRedStage(Canvas& c) {
    // 集会舞台：深红幕布、竖向褶皱、头顶一束暖光。没有星、徽、绶带。
    for (int y = 0; y < c.h; ++y) {
        for (int x = 0; x < c.w; ++x) {
            double dx = x - 64.0, dy = y - 30.0;
            bool inside = false;
            if (y >= 30) inside = (x >= 8 && x <= 120);
            else inside = (dx * dx / (56.0 * 56.0) + (y - 30.0) * (y - 30.0) / (30.0 * 30.0) <= 1.0);
            if (!inside) continue;
            double pleat = 0.5 + 0.5 * std::sin(x * 0.62 + std::sin(y * 0.03) * 0.8);
            RGBA base = mixc(rgb(0x6E141B), rgb(0xA2282C), pleat * 0.75);
            double gx = x - 64.0, gy = y - 58.0;
            double glow = std::max(0.0, 1.0 - std::sqrt(gx * gx + gy * gy) / 64.0);
            base = mixc(base, rgb(0xD0563E), glow * 0.55);
            // 边缘压暗。
            double edge = std::min(std::min(x - 8, 120 - x), 14) / 14.0;
            if (y >= 30) base = mixc(rgb(0x3E0C12), base, std::clamp(edge, 0.0, 1.0));
            c.blend(x, y, base);
        }
    }
    // 幕布底边与金线。
    for (int x = 12; x <= 116; ++x) {
        c.blend(x, 151, rgb(0x3E0C12));
        c.blend(x, 152, rgb(0xC8A052));
        c.blend(x, 153, rgb(0x8A6A2E));
    }
    // 舞台灯的光尘。
    for (int k = 0; k < 26; ++k) {
        int px = 22 + (k * 37 + 11) % 84;
        int py = 18 + (k * 53 + 7) % 108;
        c.blend(px, py, fade(rgb(0xF0C98A), 70 + (k % 3) * 24));
    }
}

inline void drawMirrorFrame(Canvas& c) {
    // 旧木框：外沿深、框面暖、内侧倒角，四角有磨损。
    int x0 = 10, y0 = 4, x1 = 118, y1 = 156;
    frameRect(c, x0 - 1, y0 - 1, x1 + 1, y1 + 1, rgb(0x231810), 1);
    frameRect(c, x0, y0, x1, y1, rgb(0x5A3A22), 6);
    frameRect(c, x0 + 1, y0 + 1, x1 - 1, y1 - 1, rgb(0x7A5232), 1);
    frameRect(c, x0 + 5, y0 + 5, x1 - 5, y1 - 5, rgb(0x3A2416), 2);
    frameRect(c, x0 + 7, y0 + 7, x1 - 7, y1 - 7, rgb(0x2A1A10), 1);
    // 木纹与磨损。
    for (int k = 0; k < 12; ++k) {
        int yy = y0 + 2 + (k * 13) % 9;
        line(c, x0 + 8 + (k * 7) % 20, yy, x0 + 26 + (k * 11) % 30, yy + (k % 2), rgb(0x8A6040), 1);
    }
    speckle(c, x0, y0, x1, y0 + 5, rgb(0x3A2416), 120, 1201);
    speckle(c, x0, y1 - 5, x1, y1, rgb(0x3A2416), 120, 1202);
    // 框底中间的暗槽，镜背夹层从这里塞进过东西。
    rect(c, 58, y1 - 4, 70, y1 - 2, rgb(0x1E130C));
    rect(c, 58, y1 - 5, 70, y1 - 5, rgb(0x8A6040));
    rect(c, 62, y1 - 4, 65, y1 - 3, rgb(0x9A7A4A));
}

inline void drawMirrorBackdrop(Canvas& c, const Character& ch, const Canvas& layer) {
    const int gx0 = 17, gy0 = 11, gx1 = 111, gy1 = 151;
    // 镜面：旧玻璃的灰蓝，带两道斜光。
    for (int y = gy0; y <= gy1; ++y) {
        for (int x = gx0; x <= gx1; ++x) {
            double t = (x - gx0) / double(gx1 - gx0);
            RGBA col = mixc(rgb(0x59646E), rgb(0x87929A), 0.35 + 0.45 * t);
            col = mixc(col, rgb(0x6F7A82), 0.3 * (1.0 - std::abs(y - 80.0) / 80.0));
            c.blend(x, y, col);
        }
    }
    // 玻璃上的斜向反光。
    for (int k = 0; k < 3; ++k) {
        for (int y = gy0; y <= gy1; ++y) {
            int x = 36 + k * 22 + (y - gy0) * 2 / 5;
            if (x >= gx0 && x <= gx1) {
                c.blend(x, y, fade(rgb(0xE6EEF2), 36));
                c.blend(x + 1, y, fade(rgb(0xE6EEF2), 22));
            }
        }
    }
    // 把人物层裁进镜面。
    for (int y = gy0; y <= gy1; ++y)
        for (int x = gx0; x <= gx1; ++x) c.blend(x, y, layer.at(x, y));
    // 镜面内侧的压边。
    for (int x = gx0; x <= gx1; ++x) {
        c.blend(x, gy0, fade(rgb(0x1E2428), 150));
        c.blend(x, gy1, fade(rgb(0x1E2428), 150));
    }
    for (int y = gy0; y <= gy1; ++y) {
        c.blend(gx0, y, fade(rgb(0x1E2428), 150));
        c.blend(gx1, y, fade(rgb(0x1E2428), 150));
    }
    if (ch.mirrorCrack) {
        // 右上角一道细裂纹。
        std::vector<Pt> crack = {{106, 13}, {100, 24}, {103, 34}, {95, 46}, {97, 56}};
        polyline(c, crack, rgb(0x2A3036), 1);
        polyline(c, {{100, 24}, {91, 28}, {86, 37}}, rgb(0x2A3036), 1);
        polyline(c, {{103, 34}, {109, 40}}, rgb(0x2A3036), 1);
        polyline(c, {{106, 13}, {100, 24}, {103, 34}, {95, 46}}, fade(rgb(0xE8EFF2), 150), 1);
    }
    // 镜面污点。
    speckle(c, gx0, gy0, gx1, gy1, fade(rgb(0x2E3438), 60), 28, 1211, false);
    drawMirrorFrame(c);
}

inline void drawEmptyMirror(Canvas& c) {
    // 12E 的空镜：只画旧木框与空镜面，不照别人和过去。
    const int gx0 = 17, gy0 = 11, gx1 = 111, gy1 = 151;
    for (int y = gy0; y <= gy1; ++y) {
        for (int x = gx0; x <= gx1; ++x) {
            double t = (x - gx0) / double(gx1 - gx0);
            RGBA col = mixc(rgb(0x59646E), rgb(0x87929A), 0.35 + 0.45 * t);
            col = mixc(col, rgb(0x6F7A82), 0.3 * (1.0 - std::abs(y - 80.0) / 80.0));
            c.blend(x, y, col);
        }
    }
    for (int k = 0; k < 3; ++k) {
        for (int y = gy0; y <= gy1; ++y) {
            int x = 36 + k * 22 + (y - gy0) * 2 / 5;
            if (x >= gx0 && x <= gx1) {
                c.blend(x, y, fade(rgb(0xE6EEF2), 36));
                c.blend(x + 1, y, fade(rgb(0xE6EEF2), 22));
            }
        }
    }
    // 空镜里只有一点灰蓝的雾，没有倒影，没有过去。
    ellipse(c, 64, 82, 22, 30, fade(rgb(0x3E4850), 70));
    ellipse(c, 58, 74, 10, 16, fade(rgb(0x9AA6AC), 55));
    for (int x = gx0; x <= gx1; ++x) {
        c.blend(x, gy0, fade(rgb(0x1E2428), 150));
        c.blend(x, gy1, fade(rgb(0x1E2428), 150));
    }
    for (int y = gy0; y <= gy1; ++y) {
        c.blend(gx0, y, fade(rgb(0x1E2428), 150));
        c.blend(gx1, y, fade(rgb(0x1E2428), 150));
    }
    std::vector<Pt> crack = {{106, 13}, {100, 24}, {103, 34}, {95, 46}, {97, 56}};
    polyline(c, crack, rgb(0x2A3036), 1);
    polyline(c, {{100, 24}, {91, 28}, {86, 37}}, rgb(0x2A3036), 1);
    polyline(c, {{106, 13}, {100, 24}, {103, 34}, {95, 46}}, fade(rgb(0xE8EFF2), 150), 1);
    speckle(c, gx0, gy0, gx1, gy1, fade(rgb(0x2E3438), 60), 28, 1211, false);
    drawMirrorFrame(c);
}

// ---------- 正视图 ----------

inline void drawCharacterFront(Canvas& c, const Character& ch, Expr e) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    Mood m = moodFor(e);
    m.headDy += ch.hunch;
    m.shoulderDy += ch.hunch;
    int armR = m.armR >= 0 ? m.armR : ch.armR;
    int armL = m.armL >= 0 ? m.armL : ch.armL;

    drawHairBackFront(c, ch);
    drawLegsFront(c, ch);
    drawNeck(c, ch, m);
    drawOutfitFront(c, ch, m);

    // 领口、胸口配饰。
    if (ch.scarf) {
        if (ch.outfit == OUT_NAVY_SUIT) drawScarf(c, ch, rgb(0xA8393A), rgb(0x7A2328), rgb(0xD96A60));
        else drawScarf(c, ch, rgb(0x8A7A96), rgb(0x5E5270), rgb(0xB8AAC8));
    }
    if (ch.pocketWatch) drawPocketWatch(c, ch);
    if (ch.blankBadge) drawBlankBadge(c, ch, b.cx + 7, b.shoulderY + 12);
    if (ch.idBadge) drawIDBadge(c, ch, b.cx + 7, b.shoulderY + 11, false, ch.lanyard);
    if (ch.chestRoundBadge) drawRoundBadge(c, ch, b.cx + 12, b.shoulderY + 17);
    if (ch.lapelCheck) drawLapelCheck(c, ch, b.cx + 8, b.shoulderY + 13);
    if (ch.bag) {
        // 帆布包带斜过胸前。
        std::vector<Pt> strap = {{b.cx + 13, b.shoulderY - 2}, {b.cx + 2, b.shoulderY + 12}, {b.cx - 15, b.hipY - 4}};
        polyline(c, strap, p.line, 5);
        polyline(c, strap, p.propB, 3);
        polyline(c, strap, p.propBSh, 1);
    }

    int handRx = 0, handRy = 0, handLx = 0, handLy = 0;
    drawArmFront(c, ch, -1, armR, m, handRx, handRy);
    drawArmFront(c, ch, +1, armL, m, handLx, handLy);

    // 帆布包本体垂在观者左侧胯旁。
    if (ch.bag) drawBagFront(c, ch);
    // 手持道具。
    drawPropsFront(c, ch, m, e);
    // 蒸汽要盖在道具上、头之前。
    // 头部。
    drawHeadFront(c, ch, e, m);
    if (ch.shoulderAsh) drawShoulderAsh(c, ch);
}

inline Canvas renderFrontPortrait(const Character& ch, Expr e) {
    if (ch.emptyMirror) {
        Canvas m(128, 160);
        drawEmptyMirror(m);
        return m;
    }
    Canvas layer(128, 160);
    drawCharacterFront(layer, ch, e);
    outline(layer, ch.pal.line);
    Canvas out(128, 160);
    if (ch.backdrop == BG_MIRROR) {
        drawMirrorBackdrop(out, ch, layer);
        return out;
    }
    if (ch.backdrop == BG_RED_STAGE) drawRedStage(out);
    out.composite(layer, 0, 0);
    return out;
}

// ---------- 侧视图（朝右，简化版） ----------

inline void drawSideHairBack(Canvas& c, const Character& ch, int hx, int hy) {
    const Pal& p = ch.pal;
    const Body& b = ch.body;
    switch (ch.hair) {
        case HAIR_LONG_STRAIGHT: {
            P(c, {{hx - 12, hy - 8}, {hx + 4, hy - 10}, {hx + 8, hy + 8}, {hx + 6, b.hipY + 6}, {hx - 2, b.hipY + 14},
                  {hx - 16, b.hipY + 12}, {hx - 24, b.hipY + 2}, {hx - 26, b.hipY - 14}, {hx - 22, hy + 10}}, p.hairSh);
            P(c, {{hx - 11, hy - 7}, {hx + 3, hy - 9}, {hx + 6, hy + 8}, {hx + 4, b.hipY + 4}, {hx - 3, b.hipY + 11},
                  {hx - 15, b.hipY + 9}, {hx - 22, b.hipY}, {hx - 24, b.hipY - 14}, {hx - 20, hy + 10}}, p.hair);
            line(c, hx - 18, hy + 14, hx - 24, b.hipY, p.hairHi, 2);
            line(c, hx - 10, hy + 16, hx - 14, b.hipY + 4, p.hairSh, 2);
            break;
        }
        case HAIR_BOB_TWINS: {
            ellipse(c, hx - 4, hy + 4, 12, 12, p.hairSh);
            ellipse(c, hx - 4, hy + 3, 11, 11, p.hair);
            // 一条垂在背后的双马尾。
            line(c, hx - 12, hy + 2, hx - 18, hy + 18, p.line, 11);
            line(c, hx - 18, hy + 18, hx - 19, hy + 28, p.line, 9);
            line(c, hx - 12, hy + 2, hx - 18, hy + 18, p.hair, 9);
            line(c, hx - 18, hy + 18, hx - 19, hy + 28, p.hair, 7);
            ellipse(c, hx - 19, hy + 29, 3.8, 4.2, p.line);
            ellipse(c, hx - 19, hy + 29, 3.0, 3.4, p.hair);
            line(c, hx - 16, hy + 8, hx - 18, hy + 22, p.hairSh, 2);
            ellipse(c, hx - 12, hy + 2, 4.2, 3.2, p.line);
            ellipse(c, hx - 12, hy + 2, 3.4, 2.4, p.accent);
            break;
        }
        case HAIR_FLUFFY:
            ellipse(c, hx - 8, hy + 0, 9, 10, p.hairSh);
            ellipse(c, hx - 9, hy - 2, 8, 9, p.hair);
            ellipse(c, hx - 12, hy + 5, 5, 6, p.hair);
            break;
        case HAIR_GREY_WAVY:
            ellipse(c, hx - 9, hy + 2, 8, 10, p.hairSh);
            ellipse(c, hx - 10, hy + 1, 7, 9, p.hair);
            line(c, hx - 15, hy + 6, hx - 13, hy + 13, p.hairSh, 2);
            break;
        case HAIR_OLD_WISPY:
            ellipse(c, hx - 10, hy + 3, 6.5, 9, p.hair);
            ellipse(c, hx - 8, hy + 8, 5, 5, p.hairSh);
            line(c, hx - 15, hy - 2, hx - 13, hy + 8, p.hair, 2);
            break;
        default:
            ellipse(c, hx - 8, hy + 3, 7, 8, p.hairSh);
            ellipse(c, hx - 8, hy + 2, 6, 7, p.hair);
            break;
    }
}

inline void drawSideFace(Canvas& c, const Character& ch, int hx, int hy) {
    const Face& f = ch.face;
    const Pal& p = ch.pal;
    int rx = ch.body.faceRx, ry = ch.body.faceRy;
    int ey = hy + f.eyeY;
    int mouthY = hy + int(std::lround(ry * 0.62));
    // 耳朵。
    ellipse(c, hx - 5, hy + 2, 3.0, 4.6, p.skin);
    ellipse(c, hx - 5, hy + 2.5, 1.5, 2.8, p.skinSh);
    // 侧脸轮廓：额头、鼻梁、鼻尖、嘴唇、下巴。
    std::vector<Pt> profile = {
        {hx - 4, hy - ry}, {hx + 5, hy - ry - 1}, {hx + 10, hy - ry + 3}, {hx + 12, hy - 4},
        {hx + 12, hy + 1}, {hx + 15, hy + 3}, {hx + 13, hy + 5}, {hx + 12, hy + 6},
        {hx + 13, hy + 8}, {hx + 10, hy + 10}, {hx + 7, hy + ry}, {hx, hy + ry + 1},
        {hx - 6, hy + ry - 2}, {hx - 10, hy + 4}, {hx - 10, hy - 4}};
    poly(c, profile, p.skin);
    // 后侧暗部与下颌阴影。
    P(c, {{hx - 8, hy - 4}, {hx - 4, hy - ry + 2}, {hx - 2, hy + ry - 2}, {hx - 8, hy + 2}}, fade(p.skinSh, 160));
    P(c, {{hx + 2, hy + ry - 2}, {hx + 8, hy + ry - 1}, {hx + 7, hy + ry + 1}, {hx + 1, hy + ry + 1}}, fade(p.skinSh, 140));
    // 腮红。
    int blush = std::max(f.baseBlush, 1);
    if (!ch.blankFace) ellipse(c, hx + 4, ey + 5, 3.2, 2.0, fade(p.blush, 90));

    // 眼睛：侧面只露一只。
    if (!ch.blankFace) {
        bool milky = f.whiteEye;
        double open = f.eyeStyle == 3 ? 0.68 : 0.95;
        bool twist = ch.twistedFace;
        int ex = hx + 7;
        if (twist) {
            // 扭曲的侧脸：一只窄眼与错位的笑。
            line(c, ex - 5, ey - 2, ex + 5, ey - 3, p.line, 2);
            P(c, {{ex - 4, ey}, {ex + 4, ey - 2}, {ex + 5, ey}, {ex + 3, ey + 2}, {ex - 3, ey + 1}}, p.sclera);
            ellipse(c, ex + 1, ey, 1.8, 1.8, rgb(0x5A4A32));
            rect(c, ex, ey - 1, ex + 1, ey - 1, rgb(0xFFFFFF));
        } else {
            ellipse(c, ex, ey, 3.0, 3.8 * open + 0.6, p.sclera);
            ellipse(c, ex + 1, ey + 0.6, 2.0, 2.8 * f.eyeH / 9.0, milky ? mixc(p.iris, rgb(0xE9EAE4), 0.86) : p.iris);
            ellipse(c, ex + 1, ey + 0.8, 1.1, 1.6, milky ? rgb(0xD8D8D0) : darken(p.iris, 0.6));
            if (!milky) rect(c, ex, ey - 1, ex + 1, ey - 1, rgb(0xFFFFFF));
            else tintExisting(c, ex, ey - 2, ex + 3, ey + 2, fade(rgb(0xF2F2EC), 120));
            // 上眼睑与眼尾。
            line(c, ex - 4, ey - 3, ex + 3, ey - 4, p.line, 2);
            line(c, ex + 3, ey - 4, ex + 6, ey - 6, p.line, 2);
        }
        // 眉毛。
        int by = ey - 7 + (ch.twistedFace ? 0 : 0);
        line(c, ex - 5, by + (twist ? 1 : 0), ex + 3, by - 2, p.brow, f.browThick);
        // 嘴。
        if (twist) {
            // 咧到耳根的笑与层叠牙齿。
            P(c, {{hx + 4, mouthY - 1}, {hx + 13, mouthY - 3}, {hx + 15, mouthY + 1}, {hx + 11, mouthY + 4}, {hx + 4, mouthY + 3}}, p.line);
            rect(c, hx + 5, mouthY, hx + 13, mouthY + 1, p.teeth);
            for (int tx = hx + 6; tx <= hx + 12; tx += 2) rect(c, tx, mouthY, tx, mouthY + 2, p.line);
            rect(c, hx + 6, mouthY + 3, hx + 11, mouthY + 3, p.teeth);
        } else if (moodFor(E_SMILE).mouth && (ch.outfit == OUT_NAVY_BESPOKE || ch.outfit == OUT_NAVY_SUIT || ch.outfit == OUT_CARDIGAN_STUDENT)) {
            line(c, hx + 9, mouthY, hx + 12, mouthY - 1, p.mouth, 2);
        } else {
            line(c, hx + 9, mouthY + 1, hx + 12, mouthY, p.mouth, 2);
        }
        // 鼻子与眉骨旧疤、白翳、笑纹。
        if (f.scarBrow) {
            line(c, hx + 8, ey - 8, hx + 12, ey - 3, rgb(0xE8C4B2), 2);
            line(c, hx + 9, ey - 7, hx + 11, ey - 4, rgb(0xC99383), 1);
        }
        if (f.mole) rect(c, hx + 11, mouthY + 2, hx + 12, mouthY + 3, rgb(0x4A3428));
        if (f.smileLines || f.old) {
            line(c, hx + 8, mouthY - 2, hx + 10, mouthY + 3, fade(darken(p.skinSh, 0.4), 170), 1);
            line(c, hx + 12, ey - 2, hx + 14, ey - 3, fade(darken(p.skinSh, 0.4), 150), 1);
        }
        if (f.freckles) {
            rect(c, hx + 5, ey + 4, hx + 5, ey + 4, rgb(0xBD8262));
            rect(c, hx + 8, ey + 3, hx + 8, ey + 3, rgb(0xBD8262));
            rect(c, hx + 3, ey + 3, hx + 3, ey + 3, rgb(0xBD8262));
        }
        // 眼镜：侧面一片镜片加镜腿。
        if (f.glassesThin) {
            RGBA metal = mixc(p.trimSh, p.line, 0.45);
            frameRect(c, ex - 6, ey - 6, ex + 6, ey + 6, metal, 1);
            line(c, ex - 6, ey - 2, hx - 8, ey - 2, metal, 1);
            for (int k = 0; k < 3; ++k) line(c, ex - 3 + k, ey - 3 + k, ex - 1 + k, ey - 1 + k, fade(rgb(0xFFFFFF), 160), 1);
        } else if (f.glassesRound) {
            ellipseRing(c, ex, ey + 1, 6.4, 6.6, 1.7, p.trimSh);
            ellipseRing(c, ex, ey + 1, 5.6, 5.8, 1.4, p.trim);
            line(c, ex - 7, ey - 2, hx - 9, ey - 2, p.trimSh, 2);
            for (int k = 0; k < 3; ++k) line(c, ex - 3 + k, ey - 2 + k, ex - 1 + k, ey + k, fade(rgb(0xFFFFFF), 150), 1);
        }
    } else {
        // 无面工人：侧脸也没有五官，只保留耳朵与脸颊的色块。
        ellipse(c, hx + 4, ey + 5, 3.2, 2.0, fade(p.blush, 70));
    }
}

inline void drawSideHairFront(Canvas& c, const Character& ch, int hx, int hy) {
    const Pal& p = ch.pal;
    int rx = ch.body.faceRx, ry = ch.body.faceRy;
    switch (ch.hair) {
        case HAIR_SHORT_MESSY: {
            ellipse(c, hx - 2, hy - ry + 3, rx + 2.5, 11, p.hairSh);
            ellipse(c, hx + 0, hy - ry + 2, rx + 2, 10.5, p.hair);
            P(c, {{hx + 6, hy - ry + 1}, {hx + 12, hy - 7}, {hx + 13, hy - 2}, {hx + 10, hy - 1}, {hx + 8, hy - 6}}, p.hair);
            P(c, {{hx + 8, hy - 9}, {hx + 14, hy - 4}, {hx + 13, hy + 1}, {hx + 10, hy - 3}, {hx + 6, hy - 8}}, p.hair);
            P(c, {{hx - 4, hy - ry - 4}, {hx + 0, hy - ry - 9}, {hx + 4, hy - ry - 4}}, p.hair);
            P(c, {{hx + 2, hy - ry - 5}, {hx + 7, hy - ry - 9}, {hx + 8, hy - ry - 3}}, p.hair);
            P(c, {{hx + 2, hy - 8}, {hx + 4, hy - 8}, {hx + 3, hy + 5}, {hx + 1, hy + 3}}, p.hair);
            P(c, {{hx - 6, hy - ry + 1}, {hx - 1, hy - ry - 4}, {hx + 5, hy - ry - 4}, {hx + 6, hy - ry - 1}, {hx - 2, hy - ry - 1}}, p.hairHi);
            break;
        }
        case HAIR_FLUFFY: {
            ellipse(c, hx - 2, hy - ry + 3, rx + 4, 13, p.hairSh);
            ellipse(c, hx + 0, hy - ry + 2, rx + 3.4, 12, p.hair);
            ellipse(c, hx - 6, hy - ry - 1, 7, 6.5, p.hair);
            ellipse(c, hx + 5, hy - ry, 6, 6.5, p.hair);
            ellipse(c, hx - 9, hy - 2, 5, 7, p.hair);
            line(c, hx + 1, hy - ry - 7, hx + 4, hy - ry - 11, p.line, 4);
            line(c, hx + 4, hy - ry - 11, hx + 8, hy - ry - 8, p.line, 4);
            line(c, hx + 1, hy - ry - 7, hx + 4, hy - ry - 11, p.hair, 2);
            line(c, hx + 4, hy - ry - 11, hx + 8, hy - ry - 8, p.hair, 2);
            P(c, {{hx + 6, hy - ry + 1}, {hx + 13, hy - 6}, {hx + 13, hy - 1}, {hx + 10, hy - 2}, {hx + 8, hy - 6}}, p.hair);
            P(c, {{hx + 7, hy - 8}, {hx + 13, hy - 3}, {hx + 12, hy + 3}, {hx + 9, hy - 2}}, p.hair);
            ellipse(c, hx - 10, hy + 3, 4.2, 7, p.hair);
            P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 5}, {hx + 3, hy - ry - 5}, {hx + 5, hy - ry - 3}, {hx - 4, hy - ry - 2}}, p.hairHi);
            break;
        }
        case HAIR_LONG_STRAIGHT: {
            ellipse(c, hx - 1, hy - ry + 4, rx + 3, 12, p.hairSh);
            ellipse(c, hx + 0, hy - ry + 3, rx + 2.4, 11.5, p.hair);
            P(c, {{hx - 2, hy - ry - 4}, {hx + 8, hy - ry - 3}, {hx + 14, hy - 6}, {hx + 13, hy + 0}, {hx + 10, hy - 3}, {hx + 5, hy - 6}, {hx - 1, hy - 8}}, p.hair);
            // 垂在胸前的侧发。
            P(c, {{hx + 10, hy - 4}, {hx + 13, hy - 2}, {hx + 15, hy + 22}, {hx + 12, hy + 40}, {hx + 9, hy + 38}, {hx + 9, hy + 14}}, p.hair);
            line(c, hx + 12, hy + 6, hx + 13, hy + 32, p.hairHi, 2);
            P(c, {{hx + 6, hy - ry + 0}, {hx + 11, hy - 5}, {hx + 12, hy - 1}, {hx + 8, hy - 4}}, p.hairSh);
            P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 5}, {hx + 3, hy - ry - 5}, {hx + 5, hy - ry - 3}, {hx - 4, hy - ry - 2}}, p.hairHi);
            break;
        }
        case HAIR_BOB_TWINS: {
            ellipse(c, hx - 2, hy - ry + 3, rx + 3.5, 12, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 2, rx + 3, 11.5, p.hair);
            ellipse(c, hx - 8, hy + 3, 6, 9, p.hair);
            P(c, {{hx - 6, hy - 4}, {hx - 13, hy + 8}, {hx - 12, hy + 14}, {hx - 6, hy + 8}, {hx - 2, hy + 0}}, p.hair);
            P(c, {{hx + 6, hy - ry + 1}, {hx + 13, hy - 6}, {hx + 13, hy - 1}, {hx + 10, hy - 2}, {hx + 8, hy - 6}}, p.hair);
            P(c, {{hx + 7, hy - 8}, {hx + 13, hy - 3}, {hx + 13, hy + 2}, {hx + 9, hy - 2}}, p.hair);
            P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 5}, {hx + 3, hy - ry - 5}, {hx + 5, hy - ry - 3}, {hx - 4, hy - ry - 2}}, p.hairHi);
            break;
        }
        case HAIR_SHORT_SPIKY: {
            ellipse(c, hx - 2, hy - ry + 3, rx + 2.5, 10, p.hairSh);
            ellipse(c, hx, hy - ry + 3, rx + 2, 9.5, p.hair);
            P(c, {{hx - 8, hy - ry + 4}, {hx - 6, hy - ry - 4}, {hx - 1, hy - ry - 9}, {hx + 3, hy - ry - 3}, {hx + 7, hy - ry - 8}, {hx + 12, hy - ry - 2}, {hx + 13, hy - ry + 4}}, p.hair);
            P(c, {{hx + 9, hy - 9}, {hx + 14, hy - 4}, {hx + 13, hy + 1}, {hx + 10, hy - 2}, {hx + 8, hy - 7}}, p.hair);
            P(c, {{hx + 10, hy - ry + 0}, {hx + 15, hy - ry + 6}, {hx + 12, hy - ry + 6}}, p.hair);
            P(c, {{hx - 5, hy - ry - 1}, {hx - 2, hy - ry - 5}, {hx + 4, hy - ry - 4}, {hx + 5, hy - ry - 2}, {hx - 2, hy - ry - 1}}, p.hairHi);
            break;
        }
        case HAIR_OLD_WISPY: {
            ellipse(c, hx - 7, hy - 5, 6, 8, p.hairSh);
            ellipse(c, hx - 7, hy - 6, 5, 7, p.hair);
            ellipse(c, hx - 3, hy - ry, 6, 4.5, p.hair);
            ellipse(c, hx - 9, hy + 5, 4, 6, p.hair);
            line(c, hx - 12, hy - 3, hx - 11, hy + 8, p.hair, 2);
            line(c, hx - 5, hy - ry - 4, hx, hy - ry - 8, p.hair, 2);
            line(c, hx + 3, hy - ry - 1, hx + 8, hy - ry - 5, p.hair, 2);
            P(c, {{hx + 5, hy - ry + 1}, {hx + 9, hy - ry + 5}, {hx + 10, hy - ry + 9}, {hx + 5, hy - ry + 6}}, p.hair);
            ellipse(c, hx - 8, hy - 8, 3, 4.4, p.hairHi);
            break;
        }
        case HAIR_SILVER_SWEPT: {
            ellipse(c, hx - 2, hy - ry + 4, rx + 3, 10.5, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 3, rx + 2.5, 10, p.hair);
            // 向后梳的银发。
            P(c, {{hx - 2, hy - ry - 4}, {hx + 8, hy - ry - 5}, {hx + 14, hy - 6}, {hx + 14, hy - 1}, {hx + 10, hy - 3}, {hx + 5, hy - 7}, {hx - 1, hy - 8}}, p.hair);
            P(c, {{hx - 6, hy - ry + 0}, {hx - 12, hy - 6}, {hx - 14, hy + 0}, {hx - 11, hy - 2}, {hx - 7, hy - 5}}, p.hair);
            line(c, hx - 4, hy - ry - 2, hx + 7, hy - ry - 3, p.hairHi, 2);
            line(c, hx - 5, hy - ry + 1, hx - 10, hy - 4, p.hairSh, 1);
            if (ch.twistedFace) {
                line(c, hx - 4, hy - ry + 1, hx - 6, hy - 3, p.hair, 2);
                line(c, hx + 9, hy - ry + 1, hx + 11, hy + 2, p.hairSh, 2);
            }
            break;
        }
        case HAIR_GREY_WAVY: {
            ellipse(c, hx - 2, hy - ry + 3, rx + 4, 12.5, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 2, rx + 3.4, 12, p.hair);
            ellipse(c, hx - 9, hy - 3, 5.4, 8.6, p.hair);
            ellipse(c, hx - 11, hy + 5, 4.6, 6.4, p.hair);
            P(c, {{hx + 6, hy - ry + 1}, {hx + 13, hy - 6}, {hx + 13, hy - 1}, {hx + 10, hy - 2}, {hx + 8, hy - 6}}, p.hair);
            P(c, {{hx + 7, hy - 8}, {hx + 13, hy - 2}, {hx + 12, hy + 4}, {hx + 9, hy - 1}}, p.hair);
            line(c, hx - 12, hy + 2, hx - 12, hy + 9, p.hairSh, 2);
            P(c, {{hx - 8, hy - ry - 1}, {hx - 4, hy - ry - 5}, {hx + 3, hy - ry - 5}, {hx + 5, hy - ry - 3}, {hx - 4, hy - ry - 2}}, p.hairHi);
            break;
        }
        case HAIR_HARD_CROP: {
            ellipse(c, hx - 2, hy - ry + 4, rx + 2.4, 9.5, p.hairSh);
            P(c, {{hx - 8, hy - ry + 7}, {hx - 7, hy - ry - 1}, {hx - 2, hy - ry - 4}, {hx + 5, hy - ry - 5}, {hx + 11, hy - ry - 2}, {hx + 13, hy - ry + 3}, {hx + 13, hy - 3}, {hx + 9, hy - 8}, {hx + 2, hy - 9}, {hx - 4, hy - 8}, {hx - 7, hy - 3}}, p.hair);
            P(c, {{hx + 7, hy - 9}, {hx + 13, hy - 4}, {hx + 13, hy + 0}, {hx + 9, hy - 3}}, p.hair);
            P(c, {{hx - 6, hy - ry - 0}, {hx - 2, hy - ry - 4}, {hx + 5, hy - ry - 4}, {hx + 6, hy - ry - 2}, {hx - 2, hy - ry - 1}}, p.hairHi);
            break;
        }
        case HAIR_BUN: {
            ellipse(c, hx - 3, hy - ry + 4, rx + 2.4, 11, p.hairSh);
            ellipse(c, hx - 2, hy - ry + 3, rx + 2, 10.5, p.hair);
            // 后脑的发髻。
            ellipse(c, hx - 9, hy - ry - 7, 7.8, 6.8, p.line);
            ellipse(c, hx - 9, hy - ry - 7, 6.8, 5.8, p.hair);
            ellipse(c, hx - 11, hy - ry - 9, 3.2, 2.6, p.hairHi);
            line(c, hx - 17, hy - ry - 5, hx + 2, hy - ry - 10, rgb(0x7A4A2E), 3);
            ellipse(c, hx + 2, hy - ry - 10, 2.0, 2.0, p.trim);
            P(c, {{hx - 4, hy - ry + 0}, {hx + 2, hy - ry - 4}, {hx + 8, hy - ry - 1}, {hx + 5, hy - ry + 2}, {hx - 2, hy - ry + 2}}, p.hairHi);
            line(c, hx + 2, hy - ry + 1, hx + 4, hy - ry + 6, p.hairSh, 1);
            break;
        }
        case HAIR_WORKER_SHORT:
        case HAIR_WORKER_MID:
        case HAIR_WORKER_OLD: {
            bool old = ch.hair == HAIR_WORKER_OLD;
            ellipse(c, hx - 2, hy - ry + 3, rx + 2.4, old ? 9 : 10.5, p.hairSh);
            ellipse(c, hx - 1, hy - ry + 2, rx + 2, old ? 8.4 : 10, p.hair);
            if (old) {
                ellipse(c, hx - 6, hy - 4, 5.4, 7.4, p.hair);
                ellipse(c, hx + 2, hy - ry - 1, 6, 4.4, p.hair);
                line(c, hx - 2, hy - ry - 5, hx + 5, hy - ry - 6, p.hair, 2);
                line(c, hx - 11, hy - 2, hx - 9, hy + 9, p.hair, 2);
            } else {
                P(c, {{hx - 8, hy - ry + 5}, {hx - 6, hy - ry - 3}, {hx - 1, hy - ry - 8}, {hx + 4, hy - ry - 3}, {hx + 9, hy - ry - 6}, {hx + 13, hy - ry - 1}, {hx + 13, hy - ry + 5}}, p.hair);
                P(c, {{hx + 7, hy - 9}, {hx + 13, hy - 4}, {hx + 13, hy + 0}, {hx + 9, hy - 3}}, p.hair);
                P(c, {{hx - 6, hy - ry - 0}, {hx - 2, hy - ry - 4}, {hx + 4, hy - ry - 4}, {hx + 5, hy - ry - 2}, {hx - 2, hy - ry - 1}}, p.hairHi);
            }
            break;
        }
        default:
            break;
    }
    if (ch.face.gardenia) drawGardenia(c, ch, hx + 12, hy - 7);
    if (ch.face.earringPencil) drawPencilEarring(c, ch, hx - 3, hy + 7);
}

inline void drawSideOutfit(Canvas& c, const Character& ch, int cx, int sy, int wy, int hipY, int hemy) {
    const Pal& p = ch.pal;
    // 身体侧面的外轮廓：后肩、前胸、腰、胯、下摆。
    std::vector<Pt> torso = {{cx - 12, sy + 3}, {cx - 7, sy - 3}, {cx + 4, sy - 3}, {cx + 10, sy + 2}, {cx + 12, sy + 10},
                             {cx + 9, wy}, {cx + 11, hipY}, {cx + 12, hemy}, {cx - 12, hemy}, {cx - 12, hipY}, {cx - 11, wy}, {cx - 13, sy + 10}};
    poly(c, torso, p.outfit);
    // 侧面暗部在后背。
    P(c, {{cx - 12, sy + 4}, {cx - 6, sy + 2}, {cx - 8, wy}, {cx - 12, hemy}, {cx - 12, hipY}}, fade(p.outfitSh, 210));
    P(c, {{cx + 5, sy + 2}, {cx + 10, sy + 4}, {cx + 9, wy - 2}, {cx + 8, hemy - 2}, {cx + 11, hemy - 1}, {cx + 12, hemy - 1}}, fade(p.outfitHi, 120));
    // 领口与门襟。
    switch (ch.outfit) {
        case OUT_SCHOOL_UNIFORM:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 7, sy + 4}}, p.inner);
            line(c, cx + 7, sy + 4, cx + 8, hemy - 2, p.outfitSh, 2);
            line(c, cx + 9, sy + 6, cx + 9, sy + 12, p.trim, 2);
            // 校徽在侧面胸口。
            P(c, {{cx + 6, sy + 13}, {cx + 11, sy + 12}, {cx + 11, sy + 18}, {cx + 6, sy + 19}}, p.trimSh);
            P(c, {{cx + 7, sy + 14}, {cx + 10, sy + 13}, {cx + 10, sy + 17}, {cx + 7, sy + 18}}, rgb(0xF2EFE6));
            break;
        case OUT_HOODIE_JACKET:
            // 帽子堆在后颈。
            P(c, {{cx - 10, sy - 5}, {cx - 18, sy + 1}, {cx - 16, sy + 9}, {cx - 6, sy + 6}, {cx + 2, sy + 1}}, p.inner);
            line(c, cx - 12, sy - 2, cx - 17, sy + 3, p.innerSh, 2);
            P(c, {{cx + 4, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 6}}, p.inner);
            line(c, cx + 8, sy + 5, cx + 9, hemy - 2, p.outfitSh, 2);
            line(c, cx - 2, sy + 2, cx - 2, sy + 12, p.innerSh, 2);
            break;
        case OUT_WORK_BLUE:
        case OUT_WORKER_BLUE:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 5}}, p.outfitSh);
            line(c, cx + 8, sy + 4, cx + 9, hemy - 2, p.outfitSh, 2);
            rect(c, cx - 5, wy - 4, cx + 10, wy - 2, rgb(0xB6BCC2));
            rect(c, cx - 5, wy - 2, cx + 10, wy - 1, rgb(0x8D959C));
            if (ch.openFront) {
                P(c, {{cx + 5, sy + 1}, {cx + 10, sy + 4}, {cx + 9, hemy - 2}, {cx + 4, hemy - 2}}, p.inner);
                line(c, cx + 7, sy + 5, cx + 7, hemy - 2, p.innerSh, 1);
            }
            break;
        case OUT_SUIT_BORROWED:
        case OUT_NAVY_SUIT:
        case OUT_NAVY_BESPOKE:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 12}}, p.inner);
            if (ch.outfit != OUT_NAVY_SUIT && ch.outfit != OUT_NAVY_BESPOKE) {
                P(c, {{cx + 7, sy + 2}, {cx + 9, sy + 2}, {cx + 10, wy - 2}, {cx + 8, wy - 2}}, p.accent);
            }
            // 翻领侧面。
            P(c, {{cx + 6, sy}, {cx + 11, sy + 5}, {cx + 9, sy + 14}, {cx + 5, sy + 8}}, p.outfitSh);
            line(c, cx + 6, sy, cx + 11, sy + 5, p.line, 1);
            ellipse(c, cx + 7, wy - 5, 1.8, 1.8, p.trimSh);
            ellipse(c, cx + 7, wy + 2, 1.8, 1.8, p.trimSh);
            if (ch.outfit == OUT_NAVY_BESPOKE || ch.outfit == OUT_NAVY_SUIT) {
                P(c, {{cx + 3, sy + 14}, {cx + 8, sy + 13}, {cx + 8, sy + 17}, {cx + 3, sy + 18}}, p.inner);
            }
            break;
        case OUT_DARK_WORK_RED:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 5}}, p.outfitSh);
            line(c, cx + 8, sy + 4, cx + 9, hemy - 2, p.outfitSh, 2);
            rect(c, cx - 5, wy - 1, cx + 10, wy + 2, p.shoe);
            rect(c, cx + 4, wy - 1, cx + 9, wy + 2, p.trimSh);
            break;
        case OUT_CARDIGAN_STUDENT:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 7, sy + 5}}, p.inner);
            P(c, {{cx + 7, sy + 2}, {cx + 9, sy + 2}, {cx + 8, wy + 2}, {cx + 6, wy + 2}}, rgb(0x2E3E5C));
            line(c, cx + 8, sy + 5, cx + 9, hemy - 2, p.outfitSh, 1);
            for (int k = 0; k < 3; ++k) ellipse(c, cx + 10, sy + 14 + k * 12, 1.8, 1.8, p.trim);
            rect(c, cx - 12, hemy - 5, cx + 12, hemy, p.outfitSh);
            for (int x = cx - 9; x < cx + 10; x += 4) rect(c, x, hemy - 4, x, hemy - 1, p.outfit);
            break;
        case OUT_CARDIGAN_APRON:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 4}}, p.inner);
            // 侧面围裙。
            P(c, {{cx + 2, sy + 8}, {cx + 11, sy + 8}, {cx + 13, hemy + 6}, {cx + 3, hemy + 6}}, rgb(0xEADFC6));
            P(c, {{cx + 8, sy + 9}, {cx + 11, sy + 9}, {cx + 12, hemy + 5}, {cx + 9, hemy + 5}}, rgb(0xC9BA9A));
            line(c, cx + 2, sy + 8, cx + 3, hemy + 6, rgb(0xB9AA8A), 2);
            line(c, cx + 3, wy - 2, cx - 11, wy - 2, rgb(0xB9AA8A), 2);
            speckle(c, cx + 2, sy + 10, cx + 12, hemy + 4, rgb(0xD98C86), 70, 1301);
            speckle(c, cx + 2, sy + 10, cx + 12, hemy + 4, rgb(0x6E9AB8), 60, 1302);
            break;
        case OUT_OLD_WORK_JACKET:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 5}}, p.inner);
            P(c, {{cx + 5, sy - 4}, {cx + 9, sy - 1}, {cx + 8, sy + 4}, {cx + 4, sy + 2}}, p.outfitSh);
            for (int k = 0; k < 4; ++k) ellipse(c, cx + 8, sy + 10 + k * 10, 1.9, 1.9, rgb(0x8A7A58));
            rect(c, cx - 12, hemy - 4, cx + 12, hemy, p.outfitSh);
            break;
        case OUT_TWEED_SCARF:
            P(c, {{cx + 3, sy + 8}, {cx + 10, sy + 12}, {cx + 11, sy + 26}, {cx + 3, sy + 24}}, rgb(0x8A7A96));
            P(c, {{cx + 4, sy + 10}, {cx + 6, sy + 10}, {cx + 7, sy + 23}, {cx + 4, sy + 23}}, rgb(0x5E5270));
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 6}}, p.inner);
            P(c, {{cx + 6, sy}, {cx + 11, sy + 5}, {cx + 9, sy + 14}, {cx + 5, sy + 8}}, p.outfitSh);
            line(c, cx + 6, sy, cx + 11, sy + 5, p.line, 1);
            speckle(c, cx - 12, sy, cx + 12, hemy, fade(rgb(0xE0C88E), 130), 80, 1311);
            speckle(c, cx - 12, sy, cx + 12, hemy, fade(rgb(0x5C4C34), 150), 100, 1312);
            rect(c, cx - 12, hemy - 4, cx + 12, hemy, p.outfitSh);
            break;
        case OUT_STAND_COLLAR:
            P(c, {{cx - 2, sy - 8}, {cx + 8, sy - 8}, {cx + 9, sy - 1}, {cx - 1, sy + 1}}, p.outfitSh);
            P(c, {{cx - 1, sy - 7}, {cx + 7, sy - 7}, {cx + 8, sy - 2}, {cx - 1, sy - 1}}, p.outfit);
            line(c, cx + 7, sy - 3, cx + 8, hemy - 2, p.line, 1);
            for (int k = 0; k < 4; ++k) ellipse(c, cx + 8, sy + 9 + k * 10, 2.0, 2.0, p.trim);
            rect(c, cx - 10, wy - 2, cx + 10, wy + 2, p.shoe);
            rect(c, cx + 4, wy - 2, cx + 10, wy + 2, p.trimSh);
            rect(c, cx - 12, hemy - 4, cx + 12, hemy, p.outfitSh);
            break;
        case OUT_BLOUSE_APRON:
            P(c, {{cx + 5, sy - 4}, {cx + 10, sy + 1}, {cx + 8, sy + 4}}, p.inner);
            P(c, {{cx + 2, sy + 8}, {cx + 11, sy + 8}, {cx + 13, hemy + 6}, {cx + 3, hemy + 6}}, rgb(0xE6D8BC));
            P(c, {{cx + 8, sy + 9}, {cx + 11, sy + 9}, {cx + 12, hemy + 5}, {cx + 9, hemy + 5}}, rgb(0xB7A582));
            line(c, cx + 2, sy + 8, cx + 3, hemy + 6, rgb(0xB7A582), 2);
            line(c, cx + 3, wy - 2, cx - 11, wy - 2, rgb(0xB7A582), 2);
            speckle(c, cx + 2, sy + 10, cx + 12, hemy + 4, rgb(0xFFFDF4), 110, 1321);
            break;
        default:
            break;
    }
    if (ch.idBadge) drawIDBadge(c, ch, cx + 6, sy + 11, false, false);
    if (ch.blankBadge) drawBlankBadge(c, ch, cx + 5, sy + 12);
    if (ch.chestRoundBadge) {
        // 侧面只露半个圆章。
        ellipse(c, cx + 9, sy + 17, 5.6, 6.0, p.line);
        ellipse(c, cx + 9, sy + 17, 4.6, 5.0, p.trim);
        ellipse(c, cx + 9, sy + 17, 3.4, 3.8, rgb(0x7E1D22));
        ellipse(c, cx + 9, sy + 16, 2.0, 2.0, rgb(0xEBCB86));
    }
    if (ch.lapelCheck) drawLapelCheck(c, ch, cx + 6, sy + 12);
    if (ch.pocketWatch) {
        polyline(c, {{cx + 5, sy + 2}, {cx + 9, sy + 9}, {cx + 8, sy + 15}}, p.trim, 2);
        ellipse(c, cx + 8, sy + 19, 4.0, 4.0, p.line);
        ellipse(c, cx + 8, sy + 19, 3.2, 3.2, p.trim);
        ellipse(c, cx + 8, sy + 19, 2.2, 2.2, rgb(0xF2EDDC));
    }
}

inline void drawSideLegs(Canvas& c, const Character& ch, int cx, int hipY, int footY) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int legW = b.legHalf * 2 - 1;
    int top = b.skirt ? b.skirtY - 4 : hipY - 5;
    for (int k = 0; k < 2; ++k) {
        int lx = cx + (k == 0 ? -4 : 3);
        RGBA col = p.pants;
        P(c, {{lx - legW / 2, top}, {lx + legW / 2, top}, {lx + legW / 2 - 1, footY - 5}, {lx - legW / 2 + 1, footY - 5}}, col);
        P(c, {{lx + legW / 2 - 3, top + 2}, {lx + legW / 2 - 1, top + 2}, {lx + legW / 2 - 2, footY - 6}, {lx + legW / 2 - 4, footY - 6}}, fade(p.pantsSh, 210));
        // 鞋尖朝右。
        P(c, {{lx - legW / 2 - 1, footY - 5}, {lx + legW / 2 + 2, footY - 5}, {lx + legW / 2 + 6, footY - 3}, {lx + legW / 2 + 6, footY}, {lx - legW / 2, footY}, {lx - legW / 2 - 1, footY - 2}}, p.shoe);
        rect(c, lx - legW / 2, footY - 5, lx + legW / 2 + 2, footY - 4, lighten(p.shoe, 0.22));
        rect(c, lx - legW / 2 - 1, footY - 1, lx + legW / 2 + 6, footY, p.shoeSh);
        line(c, lx + legW / 2 + 2, footY - 3, lx + legW / 2 + 5, footY - 2, lighten(p.shoe, 0.4), 1);
    }
    if (b.skirt) {
        P(c, {{cx - 10, b.waistY - 1}, {cx + 9, b.waistY - 1}, {cx + 14, b.skirtY}, {cx - 14, b.skirtY}}, p.pants);
        for (int k = -2; k <= 2; ++k) line(c, cx + k * 4, b.waistY + 2, cx + k * 5, b.skirtY - 1, p.pantsSh, 1);
        rect(c, cx - 14, b.skirtY - 1, cx + 14, b.skirtY, p.pantsSh);
    }
}

inline void drawSideArm(Canvas& c, const Character& ch, int cx, int sy, int handY, bool holdForward) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int armW = b.armW;
    int sx = cx - 1, sy0 = sy + 4;
    int ex = cx + 2, ey = b.waistY - 4;
    int wx = cx + 4, wy = handY - 5;
    int hx = cx + 5, hy = handY;
    if (holdForward) {
        ex = cx + 7;
        ey = b.waistY - 2;
        wx = cx + 14;
        wy = b.waistY + 1;
        hx = cx + 18;
        hy = b.waistY + 2;
    }
    bool rolled = ch.rolledSleeves || b.rolledSleeves;
    bool cover = ch.outfit == OUT_BLOUSE_APRON;
    RGBA col = p.outfit;
    // 肩头。
    ellipse(c, sx, sy0, armW / 2.0 + 2, armW / 2.0 + 1, p.line);
    ellipse(c, sx, sy0, armW / 2.0 + 1, armW / 2.0, col);
    if (rolled) {
        int mx = (sx + ex) / 2, my = (sy0 + ey) / 2;
        line(c, sx, sy0, mx, my, p.line, armW + 2);
        line(c, sx, sy0, mx, my, col, armW);
        line(c, mx, my, ex, ey, p.line, armW + 2);
        line(c, mx, my, ex, ey, col, armW);
        line(c, mx + 1, my, ex + 1, ey, lighten(col, 0.2), 2);
        int fx0 = (mx + ex) / 2 + 1, fy0 = (my + ey) / 2 + 1;
        line(c, fx0, fy0, wx, wy, p.line, armW - 1);
        line(c, fx0, fy0, wx, wy, p.skin, armW - 3);
    } else if (cover) {
        line(c, sx, sy0, ex, ey, p.line, armW + 2);
        line(c, sx, sy0, ex, ey, col, armW);
        ellipse(c, ex, ey, armW / 2.0 + 1.6, armW / 2.0 + 1.6, p.line);
        ellipse(c, ex, ey, armW / 2.0 + 0.6, armW / 2.0 + 0.6, rgb(0x6E7E86));
        line(c, ex, ey, wx, wy, p.line, armW + 2);
        line(c, ex, ey, wx, wy, rgb(0x6E7E86), armW);
        line(c, ex, ey, wx, wy, rgb(0x8E9EA4), 2);
        speckle(c, ex - 5, ey - 5, wx + 5, wy + 2, rgb(0xE0D6C0), 150, 1401);
    } else {
        line(c, sx, sy0, ex, ey, p.line, armW + 2);
        line(c, sx, sy0, ex, ey, col, armW);
        line(c, ex, ey, wx, wy, p.line, armW + 2);
        line(c, ex, ey, wx, wy, col, armW);
        line(c, sx + 1, sy0 + 2, ex + 1, ey - 2, lighten(col, 0.18), 2);
        line(c, ex - 2, ey + 1, wx - 1, wy - 1, fade(p.outfitSh, 200), 2);
        // 袖口。
        line(c, wx - 1, wy - 2, wx + 1, wy, p.line, armW + 2);
        if (ch.outfit == OUT_SUIT_BORROWED || ch.outfit == OUT_NAVY_SUIT || ch.outfit == OUT_NAVY_BESPOKE)
            line(c, wx - 2, wy - 2, wx, wy, p.inner, armW);
        else
            line(c, wx - 2, wy - 2, wx, wy, p.outfitSh, armW);
    }
    // 手：侧面简化为手掌加手指；夏屿缺小指。
    bool missing = ch.outfit == OUT_WORK_BLUE && ch.face.scarBrow;
    ellipse(c, hx, hy, 4.8, 4.4, p.line);
    ellipse(c, hx, hy, 4.0, 3.6, p.skin);
    if (missing) {
        // 只有三根手指与一个圆滑残端。
        for (int k = 0; k < 3; ++k) {
            int fx = hx - 2 + k * 2 + 1;
            line(c, fx, hy + 2, fx + 1, hy + 6, p.line, 2);
            line(c, fx, hy + 2, fx + 1, hy + 5, p.skin, 1);
        }
        ellipse(c, hx - 4, hy + 3, 2.0, 2.0, p.line);
        ellipse(c, hx - 4, hy + 3, 1.3, 1.3, p.skin);
        rect(c, hx - 4, hy + 2, hx - 3, hy + 2, rgb(0xEBC7B6));
    } else {
        for (int k = 0; k < 3; ++k) {
            int fx = hx - 2 + k * 2;
            line(c, fx, hy + 2, fx, hy + 5, p.line, 2);
            line(c, fx, hy + 2, fx, hy + 4, p.skin, 1);
        }
    }
    if (ch.face.inkFingers || (ch.inkRightHand)) rect(c, hx, hy + 4, hx + 2, hy + 6, rgb(0x3A3A46));
    if (ch.inkLeftHand) rect(c, hx - 2, hy + 4, hx, hy + 6, rgb(0x35507A));
    if (ch.flourHands) speckle(c, hx - 5, hy - 4, hx + 5, hy + 6, rgb(0xFFFDF6), 220, 1402);
    // 红袖标与红布条在右臂（侧对观者的一侧）。
    if (ch.armband || ch.armbandCloth) {
        int bx = (sx + ex) / 2 + 1, by = (sy0 + ey) / 2 - 1;
        if (ch.armband) {
            ellipse(c, bx, by, armW / 2.0 + 2.4, 4.2, p.line);
            ellipse(c, bx, by, armW / 2.0 + 1.6, 3.4, p.accent);
            line(c, bx - 5, by - 2, bx + 6, by - 2, p.trim, 1);
            line(c, bx - 5, by + 2, bx + 6, by + 2, p.trimSh, 1);
        } else {
            ellipse(c, bx, by, armW / 2.0 + 2.2, 3.8, p.line);
            ellipse(c, bx, by, armW / 2.0 + 1.4, 3.0, p.accent);
            line(c, bx + 2, by + 2, bx + 8, by + 10, p.line, 4);
            line(c, bx + 2, by + 2, bx + 8, by + 10, p.accent, 2);
        }
    }
    (void)hy;
}

inline Canvas renderSide(const Character& ch) {
    Canvas c(128, 160);
    if (ch.backdrop == BG_RED_STAGE) drawRedStage(c);
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx;
    bool stoop = b.stoop || ch.hunch > 0;
    int hx = cx + (stoop ? 4 : 0);
    int hy = b.headCy + (stoop ? 3 : 0) + ch.hunch;
    int sy = b.shoulderY + (stoop ? 2 : 0);
    int wy = b.waistY;

    drawSideHairBack(c, ch, hx, hy);
    drawSideLegs(c, ch, cx, b.hipY, b.footY);
    // 脖子。
    rect(c, hx - 5, hy + b.faceRy - 3, hx + 4, sy + 3, p.skin);
    tintExisting(c, hx - 5, hy + b.faceRy - 3, hx + 4, hy + b.faceRy, fade(p.skinSh, 160));
    drawSideOutfit(c, ch, cx, sy, wy, b.hipY, b.hemY);
    bool hold = (ch.propR == PROP_BOOK || ch.propR == PROP_MUG || ch.propL == PROP_MAGNIFIER || ch.propL == PROP_FOLDER);
    if (ch.hair == HAIR_OLD_WISPY || ch.hair == HAIR_GREY_WAVY || ch.hair == HAIR_BUN) hold = hold && ch.propR != PROP_NONE;
    drawSideArm(c, ch, cx, sy, b.handY, hold);
    // 侧面道具。
    if (ch.bag) {
        drawBagFront(c, ch);
    }
    if (ch.outfit == OUT_NAVY_BESPOKE || ch.outfit == OUT_NAVY_SUIT) {
        // 侧面也能看见领针与红丝巾。
        if (ch.lapelCheck) drawLapelCheck(c, ch, cx + 6, sy + 11);
        if (ch.outfit == OUT_NAVY_SUIT) drawScarf(c, ch, rgb(0xA8393A), rgb(0x7A2328), rgb(0xD96A60));
    }
    if (ch.propL == PROP_WRENCH) drawWrenchProp(c, ch, cx + 15, b.handY - 2);
    if (ch.propL == PROP_MAGNIFIER) drawMagnifierProp(c, ch, cx + 18, wy - 8);
    if (ch.propR == PROP_BOOK || ch.propL == PROP_BOOK) drawBookProp(c, ch, cx + 15, wy - 2, 13, 19, ch.outfit == OUT_TWEED_SCARF);
    if (ch.propL == PROP_STEAMER) drawSteamerProp(c, ch, cx + 12, wy + 4);
    if (ch.propL == PROP_HARDHAT) drawHardHatProp(c, ch, cx + 17, b.handY + 2);
    if (ch.propR == PROP_MUG) drawMugProp(c, ch, cx + 17, b.handY + 3);
    if (ch.propL == PROP_FOLDER) drawFolderProp(c, ch, cx + 16, b.handY + 2);
    if (ch.propR == PROP_THERMOS) drawThermosProp(c, ch, cx + 16, b.handY + 3);
    // 头。
    drawSideHairFront(c, ch, hx, hy);
    drawSideFace(c, ch, hx, hy);
    // 侧面的头饰：花与发簪由发丝函数处理，这里补鬓角与眼镜的镜腿。
    drawSideHairFront(c, ch, hx, hy);
    if (ch.face.gardenia) drawGardenia(c, ch, hx + 12, hy - 7);
    if (ch.backdrop == BG_MIRROR) {}
    outline(c, p.line);
    return c;
}

// ---------- 背视图（简化版） ----------

inline void drawBackHair(Canvas& c, const Character& ch, int hx, int hy) {
    const Pal& p = ch.pal;
    const Body& b = ch.body;
    switch (ch.hair) {
        case HAIR_LONG_STRAIGHT: {
            // 长发盖住整个后背。
            P(c, {{hx - 16, hy - 6}, {hx + 16, hy - 6}, {hx + 22, hy + 24}, {hx + 27, b.hipY + 8}, {hx + 18, b.hipY + 16},
                  {hx, b.hipY + 18}, {hx - 18, b.hipY + 16}, {hx - 27, b.hipY + 8}, {hx - 22, hy + 24}}, p.hairSh);
            P(c, {{hx - 15, hy - 6}, {hx + 15, hy - 6}, {hx + 20, hy + 24}, {hx + 24, b.hipY + 7}, {hx + 16, b.hipY + 13},
                  {hx, b.hipY + 15}, {hx - 16, b.hipY + 13}, {hx - 24, b.hipY + 7}, {hx - 20, hy + 24}}, p.hair);
            for (int k = -2; k <= 2; ++k) {
                line(c, hx + k * 7, hy + 2, hx + k * 10, b.hipY + 12, k % 2 ? p.hairSh : p.hairHi, 2);
            }
            line(c, hx - 14, hy + 12, hx - 21, b.hipY + 2, p.hairHi, 2);
            line(c, hx + 14, hy + 12, hx + 21, b.hipY + 2, p.hairHi, 2);
            break;
        }
        case HAIR_BOB_TWINS: {
            ellipse(c, hx, hy + 2, 17, 15, p.hairSh);
            ellipse(c, hx, hy + 1, 16, 14, p.hair);
            for (int s = -1; s <= 1; s += 2) {
                int tx = hx + s * 19;
                line(c, tx, hy + 2, tx + s * 5, hy + 18, p.line, 11);
                line(c, tx + s * 5, hy + 18, tx + s * 7, hy + 28, p.line, 9);
                line(c, tx, hy + 2, tx + s * 5, hy + 18, p.hair, 9);
                line(c, tx + s * 5, hy + 18, tx + s * 7, hy + 28, p.hair, 7);
                ellipse(c, tx + s * 7, hy + 29, 3.8, 4.2, p.line);
                ellipse(c, tx + s * 7, hy + 29, 3.0, 3.4, p.hair);
                line(c, tx + s * 2, hy + 8, tx + s * 4, hy + 22, p.hairSh, 2);
                ellipse(c, tx, hy + 2, 4.2, 3.2, p.line);
                ellipse(c, tx, hy + 2, 3.4, 2.4, p.accent);
            }
            ellipse(c, hx, hy - 7, 8, 5, p.hairHi);
            break;
        }
        case HAIR_FLUFFY: {
            ellipse(c, hx, hy, 19, 16, p.hairSh);
            ellipse(c, hx, hy - 1, 18, 15, p.hair);
            ellipse(c, hx - 11, hy - 12, 8, 7, p.hair);
            ellipse(c, hx + 10, hy - 11, 8, 7, p.hair);
            ellipse(c, hx - 5, hy - 4, 8, 6, p.hairHi);
            ellipse(c, hx + 9, hy + 4, 5, 6, p.hairSh);
            break;
        }
        case HAIR_OLD_WISPY: {
            ellipse(c, hx, hy - 1, 16, 13, p.hairSh);
            ellipse(c, hx, hy - 2, 15, 12, p.hair);
            ellipse(c, hx - 11, hy - 10, 6, 5, p.hair);
            ellipse(c, hx + 11, hy - 10, 6, 5, p.hair);
            ellipse(c, hx, hy + 8, 11, 6, p.hair);
            line(c, hx - 6, hy - 14, hx - 2, hy - 17, p.hair, 2);
            line(c, hx + 3, hy - 15, hx + 8, hy - 17, p.hair, 2);
            line(c, hx - 14, hy - 2, hx - 16, hy + 8, p.hair, 2);
            line(c, hx + 14, hy - 2, hx + 16, hy + 8, p.hair, 2);
            ellipse(c, hx - 5, hy - 4, 7, 4, p.hairHi);
            break;
        }
        case HAIR_SILVER_SWEPT: {
            ellipse(c, hx, hy + 0, 16, 14, p.hairSh);
            ellipse(c, hx, hy - 1, 15, 13, p.hair);
            P(c, {{hx - 9, hy - 14}, {hx + 2, hy - 17}, {hx + 12, hy - 11}, {hx + 15, hy + 1}, {hx + 9, hy - 4}, {hx + 1, hy - 9}, {hx - 7, hy - 8}}, p.hair);
            line(c, hx - 9, hy - 9, hx + 8, hy - 11, p.hairHi, 2);
            line(c, hx - 4, hy - 4, hx + 8, hy - 5, p.hairHi, 1);
            line(c, hx + 10, hy - 8, hx + 13, hy + 1, p.hairSh, 2);
            break;
        }
        case HAIR_GREY_WAVY: {
            ellipse(c, hx, hy, 18, 15, p.hairSh);
            ellipse(c, hx, hy - 1, 17, 14, p.hair);
            ellipse(c, hx - 12, hy - 8, 6.5, 7, p.hair);
            ellipse(c, hx + 12, hy - 8, 6.5, 7, p.hair);
            ellipse(c, hx - 15, hy + 4, 5, 7, p.hair);
            ellipse(c, hx + 15, hy + 4, 5, 7, p.hair);
            line(c, hx - 12, hy + 2, hx - 14, hy + 9, p.hairSh, 2);
            line(c, hx + 12, hy + 2, hx + 14, hy + 9, p.hairSh, 2);
            ellipse(c, hx - 5, hy - 6, 7, 5, p.hairHi);
            break;
        }
        case HAIR_HARD_CROP: {
            ellipse(c, hx, hy, 16, 12, p.hairSh);
            P(c, {{hx - 15, hy - 2}, {hx - 13, hy - 11}, {hx - 6, hy - 15}, {hx + 4, hy - 15}, {hx + 12, hy - 12}, {hx + 15, hy - 2}, {hx + 13, hy + 7}, {hx - 13, hy + 7}}, p.hair);
            line(c, hx - 10, hy - 10, hx + 9, hy - 11, p.hairHi, 2);
            ellipse(c, hx, hy + 8, 12, 5, p.hairSh);
            break;
        }
        case HAIR_BUN: {
            ellipse(c, hx, hy + 0, 15, 14, p.hairSh);
            ellipse(c, hx, hy - 1, 14, 13, p.hair);
            ellipse(c, hx, hy - 18, 9, 8, p.line);
            ellipse(c, hx, hy - 18, 8, 7, p.hair);
            ellipse(c, hx - 2, hy - 21, 3.5, 2.8, p.hairHi);
            line(c, hx - 9, hy - 14, hx + 9, hy - 20, rgb(0x7A4A2E), 3);
            ellipse(c, hx + 9, hy - 20, 2.0, 2.0, p.trim);
            // 颈后的碎发。
            line(c, hx - 7, hy + 12, hx - 8, hy + 18, p.hair, 2);
            line(c, hx + 7, hy + 12, hx + 8, hy + 18, p.hair, 2);
            ellipse(c, hx, hy + 9, 10, 4, p.hairSh);
            break;
        }
        case HAIR_SHORT_MESSY: {
            ellipse(c, hx, hy + 1, 16, 14, p.hairSh);
            ellipse(c, hx, hy, 15, 13, p.hair);
            P(c, {{hx - 8, hy - 11}, {hx - 4, hy - 15}, {hx, hy - 11}}, p.hair);
            P(c, {{hx + 4, hy - 12}, {hx + 9, hy - 16}, {hx + 11, hy - 10}}, p.hair);
            P(c, {{hx - 13, hy + 6}, {hx - 10, hy + 13}, {hx - 4, hy + 16}, {hx - 2, hy + 8}}, p.hairSh);
            P(c, {{hx + 13, hy + 6}, {hx + 10, hy + 13}, {hx + 4, hy + 16}, {hx + 2, hy + 8}}, p.hairSh);
            line(c, hx - 8, hy - 6, hx + 4, hy - 8, p.hairHi, 2);
            line(c, hx + 1, hy - 2, hx + 8, hy + 4, p.hairSh, 2);
            break;
        }
        case HAIR_SHORT_SPIKY: {
            ellipse(c, hx, hy + 1, 16, 13, p.hairSh);
            P(c, {{hx - 16, hy + 4}, {hx - 13, hy - 6}, {hx - 8, hy - 12}, {hx - 4, hy - 8}, {hx + 1, hy - 15}, {hx + 5, hy - 9}, {hx + 11, hy - 13}, {hx + 14, hy - 5}, {hx + 16, hy + 4}, {hx + 12, hy + 12}, {hx - 12, hy + 12}}, p.hair);
            line(c, hx - 9, hy - 7, hx + 6, hy - 8, p.hairHi, 2);
            ellipse(c, hx, hy + 10, 12, 4, p.hairSh);
            break;
        }
        case HAIR_WORKER_SHORT:
        case HAIR_WORKER_MID:
        case HAIR_WORKER_OLD: {
            bool old = ch.hair == HAIR_WORKER_OLD;
            ellipse(c, hx, hy + 1, old ? 15 : 16, old ? 12 : 14, p.hairSh);
            ellipse(c, hx, hy, old ? 14 : 15, old ? 11 : 13, p.hair);
            if (old) {
                line(c, hx - 9, hy - 10, hx - 4, hy - 13, p.hair, 2);
                line(c, hx + 4, hy - 12, hx + 9, hy - 13, p.hair, 2);
                ellipse(c, hx, hy + 9, 10, 4, p.hairSh);
            } else {
                P(c, {{hx - 10, hy - 12}, {hx - 5, hy - 17}, {hx - 1, hy - 11}, {hx + 4, hy - 16}, {hx + 9, hy - 11}}, p.hair);
                line(c, hx - 9, hy - 6, hx + 5, hy - 8, p.hairHi, 2);
                ellipse(c, hx, hy + 10, 11, 4, p.hairSh);
            }
            break;
        }
        default:
            ellipse(c, hx, hy, 15, 13, p.hair);
            break;
    }
}

inline Canvas renderBack(const Character& ch) {
    Canvas c(128, 160);
    if (ch.backdrop == BG_RED_STAGE) drawRedStage(c);
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx;
    bool stoop = b.stoop || ch.hunch > 0;
    int hx = cx;
    int hy = b.headCy + (stoop ? 3 : 0) + ch.hunch;
    int sy = b.shoulderY + (stoop ? 2 : 0);
    int wy = b.waistY;
    // 腿与鞋后跟。
    drawLegsFront(c, ch);
    // 脖子。
    rect(c, hx - 5, hy + b.faceRy - 3, hx + 5, sy + 4, p.skin);
    tintExisting(c, hx - 5, hy + b.faceRy - 3, hx + 5, hy + b.faceRy + 1, fade(p.skinSh, 160));
    // 后背躯干。
    torsoBase(c, b, p.outfit);
    P(c, {{cx + 4, sy + 8}, {cx + b.shoulderHalf - 2, sy + 6}, {cx + b.waistHalf, wy}, {cx + b.hipHalf - 1, b.hipY},
          {cx + b.hipHalf - 2, b.hemY - 1}, {cx + 8, b.hemY - 1}, {cx + 9, wy + 2}}, fade(p.outfitSh, 210));
    P(c, {{cx - b.shoulderHalf + 4, sy + 3}, {cx - 9, sy + 2}, {cx - 8, sy + 9}, {cx - b.waistHalf + 2, wy - 3}}, fade(p.outfitHi, 120));
    // 背部服装细节。
    switch (ch.outfit) {
        case OUT_HOODIE_JACKET:
            P(c, {{cx - 14, sy - 5}, {cx + 14, sy - 5}, {cx + 12, sy + 8}, {cx, sy + 12}, {cx - 12, sy + 8}}, p.inner);
            P(c, {{cx - 11, sy - 3}, {cx + 11, sy - 3}, {cx + 9, sy + 6}, {cx, sy + 9}, {cx - 9, sy + 6}}, p.innerSh);
            line(c, cx - 8, sy - 2, cx - 6, sy + 6, p.inner, 2);
            line(c, cx + 8, sy - 2, cx + 6, sy + 6, p.inner, 2);
            line(c, cx, sy + 3, cx, sy + 18, p.outfitSh, 1);
            break;
        case OUT_WORK_BLUE:
        case OUT_WORKER_BLUE:
            rect(c, cx - 17, wy - 4, cx + 17, wy - 2, rgb(0xB6BCC2));
            rect(c, cx - 17, wy - 2, cx + 17, wy - 1, rgb(0x8D959C));
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            break;
        case OUT_SCHOOL_UNIFORM:
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            rect(c, cx - b.hipHalf + 1, b.hemY - 4, cx + b.hipHalf - 1, b.hemY, p.outfitSh);
            break;
        case OUT_SUIT_BORROWED:
        case OUT_NAVY_SUIT:
        case OUT_NAVY_BESPOKE:
            line(c, cx, sy + 2, cx, b.hemY - 7, p.outfitSh, 1);
            line(c, cx - 1, b.hemY - 7, cx - 1, b.hemY - 1, p.outfitSh, 1);
            line(c, cx + 1, b.hemY - 7, cx + 1, b.hemY - 1, p.outfitSh, 1);
            P(c, {{cx - 12, sy - 1}, {cx + 12, sy - 1}, {cx + 9, sy + 5}, {cx - 9, sy + 5}}, p.outfitSh);
            line(c, cx - 10, sy + 1, cx + 10, sy + 1, p.outfitHi, 1);
            break;
        case OUT_CARDIGAN_STUDENT:
            line(c, cx, sy + 2, cx, b.hemY - 5, p.outfitSh, 1);
            rect(c, cx - b.hipHalf, b.hemY - 5, cx + b.hipHalf, b.hemY, p.outfitSh);
            for (int x = cx - b.hipHalf + 3; x < cx + b.hipHalf - 2; x += 4) rect(c, x, b.hemY - 4, x, b.hemY - 1, p.outfit);
            // 开衫后领。
            P(c, {{cx - 8, sy - 3}, {cx + 8, sy - 3}, {cx + 6, sy + 2}, {cx - 6, sy + 2}}, p.outfitSh);
            break;
        case OUT_CARDIGAN_APRON:
            line(c, cx, sy + 2, cx, b.hemY - 4, p.outfitSh, 1);
            rect(c, cx - b.hipHalf, b.hemY - 4, cx + b.hipHalf, b.hemY, p.outfitSh);
            // 围裙在背后的蝴蝶结与系带。
            P(c, {{cx - 8, wy - 3}, {cx - 18, wy - 7}, {cx - 20, wy}, {cx - 10, wy + 2}}, p.line);
            P(c, {{cx - 8, wy - 3}, {cx - 18, wy - 7}, {cx - 20, wy}, {cx - 10, wy + 2}}, rgb(0xD8C8A6));
            P(c, {{cx + 8, wy - 3}, {cx + 18, wy - 7}, {cx + 20, wy}, {cx + 10, wy + 2}}, p.line);
            P(c, {{cx + 8, wy - 3}, {cx + 18, wy - 7}, {cx + 20, wy}, {cx + 10, wy + 2}}, rgb(0xD8C8A6));
            ellipse(c, cx, wy - 1, 4, 3.4, rgb(0xB9AA8A));
            line(c, cx - 5, wy + 2, cx - 10, wy + 12, rgb(0xC9BA9A), 3);
            line(c, cx + 5, wy + 2, cx + 10, wy + 12, rgb(0xC9BA9A), 3);
            break;
        case OUT_OLD_WORK_JACKET:
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            P(c, {{cx - 13, sy - 1}, {cx + 13, sy - 1}, {cx + 10, sy + 5}, {cx - 10, sy + 5}}, p.outfitSh);
            speckle(c, cx - 18, sy + 6, cx + 18, b.hemY - 2, fade(p.outfitHi, 120), 25, 1501);
            break;
        case OUT_TWEED_SCARF:
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            P(c, {{cx - 12, sy - 1}, {cx + 12, sy - 1}, {cx + 9, sy + 5}, {cx - 9, sy + 5}}, p.outfitSh);
            // 围巾一端垂在背后。
            P(c, {{cx - 9, sy - 2}, {cx + 1, sy - 1}, {cx + 2, sy + 22}, {cx - 7, sy + 21}}, rgb(0x8A7A96));
            P(c, {{cx - 6, sy + 2}, {cx - 3, sy + 2}, {cx - 2, sy + 20}, {cx - 5, sy + 20}}, rgb(0x5E5270));
            for (int k = 0; k < 5; ++k) line(c, cx - 7 + k * 2, sy + 22, cx - 8 + k * 2, sy + 26, rgb(0x5E5270), 1);
            speckle(c, cx - 18, sy, cx + 18, b.hemY, fade(rgb(0xE0C88E), 130), 80, 1511);
            speckle(c, cx - 18, sy, cx + 18, b.hemY, fade(rgb(0x5C4C34), 150), 100, 1512);
            break;
        case OUT_STAND_COLLAR:
            P(c, {{cx - 9, sy - 8}, {cx - 7, sy - 10}, {cx + 7, sy - 10}, {cx + 9, sy - 8}, {cx + 9, sy + 1}, {cx - 9, sy + 1}}, p.outfitSh);
            P(c, {{cx - 8, sy - 7}, {cx - 6, sy - 9}, {cx + 6, sy - 9}, {cx + 8, sy - 7}, {cx + 8, sy + 0}, {cx - 8, sy + 0}}, p.outfit);
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            rect(c, cx - 17, wy - 2, cx + 17, wy + 2, p.shoe);
            rect(c, cx - 4, wy - 2, cx + 4, wy + 2, p.trimSh);
            speckle(c, cx - 18, sy + 6, cx + 18, b.hemY - 2, fade(rgb(0x8A8468), 110), 25, 1521);
            break;
        case OUT_BLOUSE_APRON:
            line(c, cx, sy + 2, cx, b.hemY - 2, p.outfitSh, 1);
            P(c, {{cx - 8, wy - 3}, {cx - 18, wy - 7}, {cx - 20, wy}, {cx - 10, wy + 2}}, rgb(0xD8C8A6));
            P(c, {{cx + 8, wy - 3}, {cx + 18, wy - 7}, {cx + 20, wy}, {cx + 10, wy + 2}}, rgb(0xD8C8A6));
            ellipse(c, cx, wy - 1, 4, 3.4, rgb(0xB7A582));
            line(c, cx - 5, wy + 2, cx - 10, wy + 12, rgb(0xC9BA9A), 3);
            line(c, cx + 5, wy + 2, cx + 10, wy + 12, rgb(0xC9BA9A), 3);
            break;
        default:
            break;
    }
    // 背包、围裙带、长发的遮挡关系在手臂之后处理。
    // 手臂（背面）。角色右臂在观者右侧。
    int armW = b.armW;
    for (int s = -1; s <= 1; s += 2) {
        int sx = cx + s * (b.shoulderHalf - 2), sy0 = sy + 4;
        int ex = cx + s * (b.shoulderHalf + 2), ey = (sy + b.handY) / 2;
        int wx = cx + s * (b.shoulderHalf + 2), wy2 = b.handY - 5;
        int hx2 = cx + s * (b.shoulderHalf + 2), hy2 = b.handY;
        ellipse(c, sx, sy0, armW / 2.0 + 2, armW / 2.0 + 1, p.line);
        ellipse(c, sx, sy0, armW / 2.0 + 1, armW / 2.0, p.outfit);
        line(c, sx, sy0, ex, ey, p.line, armW + 2);
        line(c, sx, sy0, ex, ey, p.outfit, armW);
        line(c, ex, ey, wx, wy2, p.line, armW + 2);
        line(c, ex, ey, wx, wy2, p.outfit, armW);
        line(c, sx - s, sy0 + 2, ex - s, ey - 2, lighten(p.outfit, 0.15), 2);
        line(c, ex, ey, wx, wy2, fade(p.outfitSh, 200), 2);
        // 手背。
        ellipse(c, hx2, hy2, 4.6, 4.4, p.line);
        ellipse(c, hx2, hy2, 3.8, 3.6, p.skin);
        if (!(ch.bag && s < 0)) {
            // 袖口。
            line(c, wx - 1, wy2 - 2, wx + 1, wy2, p.outfitSh, armW + 1);
        }
        if (ch.armband || ch.armbandCloth) {
            // 背面时角色右臂在观者右侧（s=+1）。
            if (s == +1) {
                int bx = (sx + ex) / 2, by = (sy0 + ey) / 2;
                if (ch.armband) {
                    ellipse(c, bx, by, armW / 2.0 + 2.4, 4.2, p.line);
                    ellipse(c, bx, by, armW / 2.0 + 1.6, 3.4, p.accent);
                    line(c, bx - 5, by - 2, bx + 6, by - 2, p.trim, 1);
                } else {
                    ellipse(c, bx, by, armW / 2.0 + 2.2, 3.8, p.line);
                    ellipse(c, bx, by, armW / 2.0 + 1.4, 3.0, p.accent);
                    line(c, bx + 2, by + 2, bx + 8, by + 10, p.line, 4);
                    line(c, bx + 2, by + 2, bx + 8, by + 10, p.accent, 2);
                }
            }
        }
    }
    // 背包。
    if (ch.bag) {
        drawBagFront(c, ch);
    }
    // 头部：后脑勺的头发、耳朵、脖子。
    drawBackHair(c, ch, hx, hy);
    drawEar(c, hx - b.faceRx - 2, hy + 1, p);
    drawEar(c, hx + b.faceRx + 2, hy + 1, p);
    // 发丝盖住耳朵内侧。
    drawBackHair(c, ch, hx, hy);
    if (ch.face.gardenia) drawGardenia(c, ch, hx + b.faceRx + 5, hy - 8);
    if (ch.face.earringPencil) drawPencilEarring(c, ch, hx + b.faceRx + 2, hy + 6);
    // 手里提着的道具从背面露出来。
    if (ch.propL == PROP_HARDHAT) drawHardHatProp(c, ch, cx + b.shoulderHalf + 5, b.handY + 3);
    if (ch.propR == PROP_MUG) drawMugProp(c, ch, cx - b.shoulderHalf - 5, b.handY + 4);
    if (ch.propL == PROP_WRENCH) drawWrenchProp(c, ch, cx + b.shoulderHalf + 4, b.handY);
    outline(c, p.line);
    return c;
}

// 三视图：正、侧、背并排，每格 128x160。正面使用给定表情。
inline Canvas renderTurnaround(const Character& ch, Expr neutral) {
    Canvas out(384, 160);
    Canvas f = renderFrontPortrait(ch, neutral);
    Canvas s = renderSide(ch);
    Canvas b = renderBack(ch);
    out.composite(f, 0, 0);
    out.composite(s, 128, 0);
    out.composite(b, 256, 0);
    return out;
}
