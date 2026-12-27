// 旧名字 立绘代码块：脖颈、腿、服装、手臂、手、配饰与手持道具的前视图绘制。
#pragma once

#include "oldname_face.h"

inline int armCenterX(const Body& b, int side) { return b.cx + side * (b.shoulderHalf + 1); }

inline void drawNeck(Canvas& c, const Character& ch, const Mood& m) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int hx = b.cx + m.headDx;
    int top = b.headCy + b.faceRy + m.headDy - 5;
    int bottom = b.shoulderY + 4 + m.shoulderDy;
    int half = b.neckW / 2;
    for (int y = top; y <= bottom; ++y) {
        int hw = half + (y > bottom - 3 ? 1 : 0);
        rect(c, hx - hw, y, hx + hw, y, p.skin);
    }
    // 下巴投影。
    for (int y = top; y <= std::min(top + 4, bottom); ++y) {
        int a = 180 - (y - top) * 34;
        rect(c, hx - half, y, hx + half, y, fade(p.skinSh, a));
    }
    // 颈部右侧暗面。
    for (int y = top + 2; y <= bottom; ++y)
        for (int x = hx + half - 1; x <= hx + half; ++x) c.blend(x, y, fade(p.skinSh, 120));
}

inline void drawShoeFront(Canvas& c, int cx, int side, int footY, int halfW, RGBA shoe, RGBA shoeSh, RGBA lnCol) {
    int x0 = cx - halfW, x1 = cx + halfW;
    int y0 = footY - 5, y1 = footY;
    // 鞋尖向外的圆头。
    P(c, {{x0, y0 + 1}, {x0 - 1, y0 + 3}, {x0, y1}, {x1, y1}, {x1 + (side < 0 ? 1 : 0), y0 + 3}, {x1, y0 + 1}, {x0 + 2, y0}}, shoe);
    rect(c, x0, y0 + 1, x1, y0 + 1, lighten(shoe, 0.25));
    rect(c, x0, y1 - 1, x1, y1, shoeSh);
    rect(c, x0 + (side < 0 ? 0 : 1), y1, x1 - (side > 0 ? 0 : 1), y1, lnCol);
    line(c, x0 + 2, y0 + 2, x0 + 4, y0 + 2, lighten(shoe, 0.45), 1);
}

inline void drawLegsFront(Canvas& c, const Character& ch) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx;
    int legW = b.legHalf * 2;
    int legTop = b.skirt ? (b.skirtY - 4) : (b.hipY - 5);
    for (int side = -1; side <= 1; side += 2) {
        int lcx = cx + side * (b.legGap + b.legHalf);
        int top = legTop;
        int bottom = b.footY - 5;
        RGBA col = b.skirt ? p.pants : p.pants;
        // 裤腿或打底袜。
        P(c, {{lcx - legW / 2, top}, {lcx + legW / 2, top}, {lcx + legW / 2 - 1, bottom}, {lcx - legW / 2 + 1, bottom}}, col);
        // 内侧暗面与外侧高光。
        P(c, {{lcx + side * (legW / 2 - 3), top + 2}, {lcx + side * (legW / 2 - 1), top + 2}, {lcx + side * (legW / 2 - 2), bottom - 1}, {lcx + side * (legW / 2 - 4), bottom - 1}}, fade(p.pantsSh, 210));
        line(c, lcx - side * (legW / 2 - 2), top + 3, lcx - side * (legW / 2 - 3), bottom - 2, fade(lighten(col, 0.25), 130), 1);
        if (!b.skirt) {
            // 膝部折痕。
            line(c, lcx - 2, top + (bottom - top) / 2, lcx + 2, top + (bottom - top) / 2 + 1, fade(p.pantsSh, 180), 1);
        }
        drawShoeFront(c, lcx, side, b.footY, b.skirt ? b.legHalf : b.legHalf + 1, p.shoe, p.shoeSh, p.line);
    }
    if (b.skirt) {
        // 裙摆：过膝的深色百褶裙，不画短裙。
        int sy = b.waistY - 1;
        int ey = b.skirtY;
        int topW = b.waistHalf + 2;
        int botW = b.hipHalf + 7;
        P(c, {{cx - topW, sy}, {cx + topW, sy}, {cx + botW, ey}, {cx - botW, ey}}, p.pants);
        for (int k = -2; k <= 2; ++k) {
            line(c, cx + k * 5, sy + 3, cx + k * 7, ey - 1, p.pantsSh, 1);
        }
        rect(c, cx - botW, ey - 1, cx + botW, ey, p.pantsSh);
        line(c, cx - botW + 3, ey - 3, cx - botW + 3, ey - 1, fade(lighten(p.pants, 0.3), 150), 1);
    }
}

// 躯干底形：肩、腰、胯、下摆。
inline void torsoBase(Canvas& c, const Body& b, RGBA col) {
    int cx = b.cx, sy = b.shoulderY, wy = b.waistY, hy = b.hipY, hemy = b.hemY;
    P(c, {{cx - 7, sy - 4}, {cx - 12, sy - 3}, {cx - b.shoulderHalf + 2, sy}, {cx - b.shoulderHalf, sy + 5},
          {cx - b.waistHalf - 1, wy}, {cx - b.hipHalf, hy}, {cx - b.hipHalf, hemy}, {cx + b.hipHalf, hemy},
          {cx + b.hipHalf, hy}, {cx + b.waistHalf + 1, wy}, {cx + b.shoulderHalf, sy + 5},
          {cx + b.shoulderHalf - 2, sy}, {cx + 12, sy - 3}, {cx + 7, sy - 4}}, col);
}

inline void torsoShade(Canvas& c, const Character& ch) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx, sy = b.shoulderY, wy = b.waistY, hemy = b.hemY;
    // 右半身压暗，下摆压一层。
    P(c, {{cx + 4, sy + 8}, {cx + b.shoulderHalf - 2, sy + 6}, {cx + b.waistHalf, wy}, {cx + b.hipHalf - 1, b.hipY},
          {cx + b.hipHalf - 2, hemy - 1}, {cx + 8, hemy - 1}, {cx + 9, wy + 2}}, fade(p.outfitSh, 210));
    P(c, {{cx - b.shoulderHalf + 4, sy + 3}, {cx - 9, sy + 2}, {cx - 8, sy + 9}, {cx - b.waistHalf + 2, wy - 3}, {cx - b.waistHalf - 1, wy - 2}}, fade(p.outfitHi, 130));
    rect(c, cx - b.hipHalf, hemy - 1, cx + b.hipHalf, hemy, fade(p.outfitSh, 230));
}

inline void drawLapels(Canvas& c, const Character& ch, RGBA lip, RGBA lipHi, RGBA edge) {
    const Body& b = ch.body;
    int cx = b.cx, sy = b.shoulderY;
    // 左右翻领。
    P(c, {{cx - 8, sy - 2}, {cx - 16, sy + 3}, {cx - 12, sy + 15}, {cx - 4, sy + 6}, {cx - 5, sy + 1}}, lip);
    P(c, {{cx + 8, sy - 2}, {cx + 16, sy + 3}, {cx + 12, sy + 15}, {cx + 4, sy + 6}, {cx + 5, sy + 1}}, lip);
    line(c, cx - 8, sy - 1, cx - 16, sy + 3, edge, 1);
    line(c, cx + 8, sy - 1, cx + 16, sy + 3, edge, 1);
    line(c, cx - 12, sy + 13, cx - 6, sy + 5, lipHi, 1);
    line(c, cx + 12, sy + 13, cx + 6, sy + 5, lipHi, 1);
}

inline void drawScarf(Canvas& c, const Character& ch, RGBA col, RGBA sh, RGBA hi) {
    const Body& b = ch.body;
    int cx = b.cx, sy = b.shoulderY;
    if (ch.outfit == OUT_NAVY_SUIT) {
        // 红丝巾：在领口打一个小结，尾端压在西装前襟。
        P(c, {{cx - 9, sy - 2}, {cx + 9, sy - 2}, {cx + 7, sy + 5}, {cx - 7, sy + 5}}, col);
        P(c, {{cx - 3, sy + 3}, {cx + 1, sy + 3}, {cx + 4, sy + 14}, {cx - 1, sy + 15}}, col);
        P(c, {{cx + 2, sy + 3}, {cx + 6, sy + 3}, {cx + 9, sy + 11}, {cx + 4, sy + 13}}, sh);
        ellipse(c, cx + 1, sy + 4, 3.4, 3.0, sh);
        ellipse(c, cx + 1, sy + 4, 2.6, 2.2, col);
        rect(c, cx - 1, sy + 3, cx + 1, sy + 4, hi);
        line(c, cx - 3, sy + 6, cx + 3, sy + 7, sh, 1);
    } else {
        // 柯茨的围巾：绕颈两圈，一端垂到胸口。
        P(c, {{cx - 12, sy - 4}, {cx + 12, sy - 4}, {cx + 13, sy + 4}, {cx - 11, sy + 5}}, sh);
        P(c, {{cx - 11, sy - 3}, {cx + 11, sy - 3}, {cx + 11, sy + 2}, {cx - 10, sy + 3}}, col);
        P(c, {{cx - 12, sy + 1}, {cx - 2, sy + 2}, {cx - 4, sy + 10}, {cx - 13, sy + 8}}, col);
        P(c, {{cx - 8, sy + 8}, {cx - 1, sy + 9}, {cx - 2, sy + 25}, {cx - 9, sy + 24}}, col);
        P(c, {{cx - 7, sy + 10}, {cx - 4, sy + 10}, {cx - 5, sy + 23}, {cx - 8, sy + 23}}, sh);
        line(c, cx - 10, sy - 2, cx + 8, sy - 1, hi, 1);
        // 围巾流苏。
        for (int k = 0; k < 4; ++k) line(c, cx - 8 + k * 2, sy + 25, cx - 9 + k * 2, sy + 28, sh, 1);
    }
}

inline void drawBibApron(Canvas& c, const Character& ch, RGBA col, RGBA sh, RGBA hi, bool paints) {
    const Body& b = ch.body;
    int cx = b.cx, sy = b.shoulderY, wy = b.waistY, hemy = b.hemY;
    int topY = sy + 8;
    int botY = hemy + 8;
    RGBA ln = ch.pal.line;
    // 背带。
    line(c, cx - 7, topY, cx - 12, sy - 3, ln, 4);
    line(c, cx + 7, topY, cx + 12, sy - 3, ln, 4);
    line(c, cx - 7, topY, cx - 12, sy - 3, col, 2);
    line(c, cx + 7, topY, cx + 12, sy - 3, col, 2);
    // 围裙身。
    P(c, {{cx - 10, topY}, {cx + 10, topY}, {cx + 13, wy}, {cx + 15, botY}, {cx - 15, botY}, {cx - 13, wy}}, col);
    // 围裙右侧暗部。
    P(c, {{cx + 4, topY + 2}, {cx + 9, topY + 2}, {cx + 12, wy}, {cx + 13, botY - 1}, {cx + 6, botY - 1}, {cx + 6, wy}}, fade(sh, 190));
    line(c, cx - 10, topY, cx - 13, wy, sh, 1);
    line(c, cx + 10, topY, cx + 13, wy, sh, 1);
    // 腰带与系带。
    rect(c, cx - 14, wy - 2, cx + 14, wy + 1, sh);
    rect(c, cx - 14, wy - 2, cx + 14, wy - 2, hi);
    // 口袋。
    frameRect(c, cx - 7, wy + 5, cx + 7, wy + 14, sh, 1);
    rect(c, cx - 7, wy + 5, cx + 7, wy + 5, hi);
    if (paints) {
        // 画笔与颜料：围裙口袋里插着画笔，布面有洗不掉的色点。
        line(c, cx + 3, wy + 7, cx + 8, wy - 4, rgb(0x9A7448), 2);
        rect(c, cx + 7, wy - 6, cx + 9, wy - 4, rgb(0x3E4E68));
        speckle(c, cx - 13, topY + 2, cx + 13, botY - 2, rgb(0xD98C86), 26, 41);
        speckle(c, cx - 13, topY + 2, cx + 13, botY - 2, rgb(0x6E9AB8), 22, 42);
        speckle(c, cx - 13, topY + 2, cx + 13, botY - 2, rgb(0xE0BC6A), 18, 43);
    } else {
        // 早点摊的围裙：面粉、折进袋口的传单。
        speckle(c, cx - 13, topY + 2, cx + 13, botY - 2, rgb(0xFFFDF4), 55, 51);
        P(c, {{cx - 4, wy + 3}, {cx + 2, wy + 2}, {cx + 3, wy + 9}, {cx - 3, wy + 10}}, rgb(0xF4EFE0));
        line(c, cx - 3, wy + 5, cx + 1, wy + 5, rgb(0x9A8E78), 1);
        line(c, cx - 3, wy + 7, cx + 1, wy + 7, rgb(0x9A8E78), 1);
        line(c, cx - 3, wy + 9, cx + 0, wy + 9, rgb(0x9A8E78), 1);
    }
    // 下摆的布纹。
    line(c, cx - 14, botY - 2, cx + 14, botY - 2, sh, 1);
}

inline void drawOutfitFront(Canvas& c, const Character& ch, const Mood& m) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx, sy = b.shoulderY, wy = b.waistY, hemy = b.hemY;
    switch (ch.outfit) {
        case OUT_SCHOOL_UNIFORM: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 白衬衫领。
            P(c, {{cx - 7, sy - 5}, {cx - 1, sy + 2}, {cx - 6, sy + 4}}, p.inner);
            P(c, {{cx + 7, sy - 5}, {cx + 1, sy + 2}, {cx + 6, sy + 4}}, p.inner);
            // 拉链与立领。
            P(c, {{cx - 8, sy - 5}, {cx - 3, sy - 3}, {cx - 4, sy + 3}, {cx - 9, sy + 2}}, p.outfitSh);
            P(c, {{cx + 8, sy - 5}, {cx + 3, sy - 3}, {cx + 4, sy + 3}, {cx + 9, sy + 2}}, p.outfitSh);
            line(c, cx, sy + 3, cx, hemy - 2, p.outfitSh, 2);
            rect(c, cx - 2, sy + 8, cx - 2, sy + 11, p.trim);
            // 下摆罗纹。
            rect(c, cx - b.hipHalf + 1, hemy - 4, cx + b.hipHalf - 1, hemy, p.outfitSh);
            for (int x = cx - b.hipHalf + 3; x < cx + b.hipHalf - 2; x += 3) rect(c, x, hemy - 3, x, hemy - 1, fade(p.outfitHi, 120));
            // 左胸校徽：一本翻开的书。
            P(c, {{cx + 10, sy + 9}, {cx + 16, sy + 8}, {cx + 17, sy + 15}, {cx + 11, sy + 16}}, p.trimSh);
            P(c, {{cx + 11, sy + 10}, {cx + 15, sy + 9}, {cx + 16, sy + 14}, {cx + 12, sy + 15}}, rgb(0xF2EFE6));
            line(c, cx + 13, sy + 10, cx + 13, sy + 14, p.trimSh, 1);
            // 两侧斜插袋。
            line(c, cx - 12, wy + 5, cx - 8, wy + 11, p.outfitSh, 1);
            line(c, cx + 12, wy + 5, cx + 8, wy + 11, p.outfitSh, 1);
            break;
        }
        case OUT_HOODIE_JACKET: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 卫衣前片。
            P(c, {{cx - 8, sy - 2}, {cx + 8, sy - 2}, {cx + 11, wy + 8}, {cx + 11, hemy - 1}, {cx - 11, hemy - 1}, {cx - 11, wy + 8}}, p.inner);
            P(c, {{cx + 3, sy + 2}, {cx + 8, sy + 2}, {cx + 10, wy + 8}, {cx + 10, hemy - 2}, {cx + 5, hemy - 2}}, p.innerSh);
            // 帽子堆在颈后。
            P(c, {{cx - 13, sy - 4}, {cx - 18, sy + 2}, {cx - 14, sy + 7}, {cx - 5, sy + 2}, {cx - 6, sy - 4}}, p.inner);
            P(c, {{cx + 13, sy - 4}, {cx + 18, sy + 2}, {cx + 14, sy + 7}, {cx + 5, sy + 2}, {cx + 6, sy - 4}}, p.inner);
            line(c, cx - 13, sy - 3, cx - 17, sy + 2, p.innerSh, 1);
            line(c, cx + 13, sy - 3, cx + 17, sy + 2, p.innerSh, 1);
            // 夹克翻边与拉链边。
            P(c, {{cx - 8, sy - 3}, {cx - 15, sy + 2}, {cx - 12, sy + 14}, {cx - 8, wy + 4}, {cx - 11, wy + 4}, {cx - 11, sy + 2}}, p.outfitSh);
            P(c, {{cx + 8, sy - 3}, {cx + 15, sy + 2}, {cx + 12, sy + 14}, {cx + 8, wy + 4}, {cx + 11, wy + 4}, {cx + 11, sy + 2}}, p.outfitSh);
            line(c, cx - 8, sy - 1, cx - 15, sy + 2, p.line, 1);
            line(c, cx + 8, sy - 1, cx + 15, sy + 2, p.line, 1);
            // 卫衣抽绳。
            line(c, cx - 3, sy + 2, cx - 4, sy + 12, p.innerSh, 2);
            line(c, cx + 3, sy + 2, cx + 4, sy + 12, p.innerSh, 2);
            rect(c, cx - 4, sy + 13, cx - 4, sy + 14, p.trim);
            rect(c, cx + 4, sy + 13, cx + 4, sy + 14, p.trim);
            // 卫衣前袋。
            line(c, cx - 7, wy + 1, cx + 7, wy + 1, p.innerSh, 2);
            line(c, cx - 7, wy + 1, cx - 9, wy + 7, p.innerSh, 2);
            line(c, cx + 7, wy + 1, cx + 9, wy + 7, p.innerSh, 2);
            // 旧夹克的磨边与口袋。
            line(c, cx - 14, wy + 3, cx - 10, wy + 9, p.outfitSh, 2);
            line(c, cx + 14, wy + 3, cx + 10, wy + 9, p.outfitSh, 2);
            speckle(c, cx - 18, sy + 8, cx + 18, hemy - 2, fade(p.outfitHi, 130), 22, 21);
            break;
        }
        case OUT_WORK_BLUE:
        case OUT_WORKER_BLUE: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            if (ch.openFront) {
                // 工装敞开，露出灰色内搭。
                P(c, {{cx - 8, sy - 2}, {cx + 8, sy - 2}, {cx + 10, wy + 6}, {cx + 10, hemy - 1}, {cx - 10, hemy - 1}, {cx - 10, wy + 6}}, p.inner);
                P(c, {{cx + 3, sy + 2}, {cx + 8, sy + 2}, {cx + 9, wy + 6}, {cx + 9, hemy - 2}, {cx + 4, hemy - 2}}, p.innerSh);
                // 领口。
                line(c, cx - 8, sy - 2, cx - 7, sy + 8, p.line, 2);
                line(c, cx + 8, sy - 2, cx + 7, sy + 8, p.line, 2);
                line(c, cx - 8, sy + 8, cx - 10, hemy - 1, p.outfitSh, 2);
                line(c, cx + 8, sy + 8, cx + 10, hemy - 1, p.outfitSh, 2);
                // 内搭的圆领。
                line(c, cx - 5, sy, cx + 5, sy, p.innerSh, 2);
            } else {
                // 拉链与立领。
                P(c, {{cx - 8, sy - 5}, {cx - 2, sy - 3}, {cx - 3, sy + 3}, {cx - 9, sy + 2}}, p.outfitSh);
                P(c, {{cx + 8, sy - 5}, {cx + 2, sy - 3}, {cx + 3, sy + 3}, {cx + 9, sy + 2}}, p.outfitSh);
                line(c, cx, sy + 3, cx, hemy - 1, p.outfitSh, 2);
                rect(c, cx - 2, sy + 8, cx - 2, sy + 11, p.trim);
                // 内领。
                P(c, {{cx - 5, sy - 4}, {cx, sy + 1}, {cx + 5, sy - 4}}, p.inner);
            }
            // 胸袋与袋盖。
            frameRect(c, cx + 7, sy + 12, cx + 16, sy + 21, p.outfitSh, 1);
            rect(c, cx + 7, sy + 12, cx + 16, sy + 14, p.outfitSh);
            frameRect(c, cx - 16, sy + 12, cx - 7, sy + 21, p.outfitSh, 1);
            rect(c, cx - 16, sy + 12, cx - 7, sy + 14, p.outfitSh);
            // 反光条。
            rect(c, cx - 17, wy - 4, cx + 17, wy - 2, rgb(0xB6BCC2));
            rect(c, cx - 17, wy - 2, cx + 17, wy - 1, rgb(0x8D959C));
            // 下摆。
            rect(c, cx - b.hipHalf + 1, hemy - 3, cx + b.hipHalf - 1, hemy, p.outfitSh);
            break;
        }
        case OUT_SUIT_BORROWED: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 白衬衫。
            P(c, {{cx - 7, sy - 4}, {cx + 7, sy - 4}, {cx + 7, wy + 6}, {cx + 5, hemy - 1}, {cx - 5, hemy - 1}, {cx - 7, wy + 6}}, p.inner);
            P(c, {{cx + 2, sy - 1}, {cx + 6, sy - 1}, {cx + 6, wy + 6}, {cx + 4, hemy - 2}, {cx + 2, hemy - 2}}, p.innerSh);
            // 领带，略歪。
            P(c, {{cx - 2, sy - 2}, {cx + 3, sy - 2}, {cx + 3, sy + 2}, {cx - 2, sy + 2}}, p.accentSh);
            P(c, {{cx - 2, sy + 3}, {cx + 2, sy + 3}, {cx + 4, wy + 4}, {cx + 2, wy + 8}, {cx - 2, wy + 7}, {cx - 3, wy + 2}}, p.accent);
            P(c, {{cx + 1, sy + 4}, {cx + 2, sy + 4}, {cx + 3, wy + 4}, {cx + 2, wy + 7}, {cx + 1, wy + 5}}, p.accentSh);
            // 略大的西装翻领。
            drawLapels(c, ch, p.outfitSh, p.outfitHi, p.line);
            // 扣子。
            ellipse(c, cx + 3, wy - 6, 1.8, 1.8, p.trimSh);
            ellipse(c, cx + 4, wy + 1, 1.8, 1.8, p.trimSh);
            // 胸袋里的蓝钢笔。
            rect(c, cx + 10, sy + 16, cx + 10, sy + 21, p.trim);
            rect(c, cx + 10, sy + 14, cx + 10, sy + 15, p.accent);
            line(c, cx + 8, sy + 22, cx + 14, sy + 22, p.outfitSh, 1);
            // 下摆略长，显出借来的不合身。
            P(c, {{cx - b.hipHalf, hemy - 3}, {cx + b.hipHalf, hemy - 3}, {cx + b.hipHalf - 1, hemy + 2}, {cx - b.hipHalf + 1, hemy + 2}}, p.outfit);
            break;
        }
        case OUT_DARK_WORK_RED: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            P(c, {{cx - 8, sy - 5}, {cx - 2, sy - 3}, {cx - 3, sy + 3}, {cx - 9, sy + 2}}, p.outfitSh);
            P(c, {{cx + 8, sy - 5}, {cx + 2, sy - 3}, {cx + 3, sy + 3}, {cx + 9, sy + 2}}, p.outfitSh);
            line(c, cx, sy + 3, cx, hemy - 1, p.outfitSh, 2);
            rect(c, cx - 5, sy - 3, cx + 5, sy + 1, p.inner);
            // 胸袋、腰带与扣。
            frameRect(c, cx + 8, sy + 13, cx + 16, sy + 21, p.outfitSh, 1);
            rect(c, cx - 17, wy - 1, cx + 17, wy + 2, p.shoe);
            rect(c, cx - 3, wy - 1, cx + 3, wy + 2, p.trimSh);
            rect(c, cx - 3, wy, cx + 3, wy + 1, p.trim);
            // 下摆。
            rect(c, cx - b.hipHalf + 1, hemy - 3, cx + b.hipHalf - 1, hemy, p.outfitSh);
            speckle(c, cx - 18, sy + 8, cx + 18, hemy - 2, fade(rgb(0x6A6258), 120), 35, 61);
            break;
        }
        case OUT_CARDIGAN_STUDENT: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 校服内搭：白衬衫、藏蓝背心、深蓝领带。
            P(c, {{cx - 8, sy - 2}, {cx + 8, sy - 2}, {cx + 9, hemy - 1}, {cx - 9, hemy - 1}}, p.inner);
            P(c, {{cx - 5, sy - 1}, {cx + 5, sy - 1}, {cx + 5, wy + 1}, {cx - 5, wy + 1}}, rgb(0x394B68));
            P(c, {{cx - 5, sy - 5}, {cx - 1, sy + 1}, {cx - 5, sy + 3}}, p.inner);
            P(c, {{cx + 5, sy - 5}, {cx + 1, sy + 1}, {cx + 5, sy + 3}}, p.inner);
            P(c, {{cx - 1, sy - 1}, {cx + 2, sy - 1}, {cx + 3, wy - 1}, {cx, wy + 2}, {cx - 2, wy}}, rgb(0x2E3E5C));
            // 开衫前襟与纽扣。
            line(c, cx - 9, sy + 2, cx - 9, hemy - 2, p.outfitSh, 2);
            line(c, cx + 9, sy + 2, cx + 9, hemy - 2, p.outfitSh, 2);
            line(c, cx - 9, sy + 3, cx - 9, hemy - 3, p.outfitHi, 1);
            for (int k = 0; k < 3; ++k) {
                ellipse(c, cx + 9, sy + 14 + k * 12, 2.0, 2.0, p.outfitSh);
                ellipse(c, cx + 9, sy + 14 + k * 12, 1.3, 1.3, p.trim);
            }
            // 罗纹下摆与口袋。
            rect(c, cx - b.hipHalf, hemy - 5, cx + b.hipHalf, hemy, p.outfitSh);
            for (int x = cx - b.hipHalf + 3; x < cx + b.hipHalf - 2; x += 4) rect(c, x, hemy - 4, x, hemy - 1, p.outfit);
            frameRect(c, cx - 16, wy + 3, cx - 6, wy + 12, p.outfitSh, 1);
            frameRect(c, cx + 6, wy + 3, cx + 16, wy + 12, p.outfitSh, 1);
            // 过大的开衫在肩头堆出的褶。
            line(c, cx - 15, sy + 5, cx - 11, sy + 10, p.outfitSh, 2);
            line(c, cx + 15, sy + 5, cx + 11, sy + 10, p.outfitSh, 2);
            break;
        }
        case OUT_NAVY_SUIT: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 衬衫扣到最上，露出高领。
            P(c, {{cx - 6, sy - 5}, {cx + 6, sy - 5}, {cx + 6, sy + 8}, {cx - 6, sy + 8}}, p.inner);
            line(c, cx, sy - 4, cx, sy + 6, p.innerSh, 1);
            ellipse(c, cx, sy - 1, 1.4, 1.4, p.innerSh);
            // 收腰的西装前襟与翻领。
            drawLapels(c, ch, p.outfitSh, p.outfitHi, p.line);
            P(c, {{cx - 6, sy + 12}, {cx + 6, sy + 12}, {cx + 7, hemy - 2}, {cx - 7, hemy - 2}}, p.outfitSh);
            line(c, cx, sy + 14, cx, hemy - 2, p.outfit, 2);
            ellipse(c, cx + 2, wy - 6, 2.0, 2.0, p.trimSh);
            ellipse(c, cx + 2, wy - 6, 1.2, 1.2, p.trim);
            // 胸袋线。
            line(c, cx + 9, sy + 16, cx + 15, sy + 16, p.outfitSh, 1);
            line(c, cx + 9, sy + 16, cx + 8, sy + 15, p.outfitHi, 1);
            // 细腰与下摆开衩。
            P(c, {{cx - b.hipHalf, hemy - 3}, {cx + b.hipHalf, hemy - 3}, {cx + b.hipHalf - 2, hemy + 2}, {cx - b.hipHalf + 2, hemy + 2}}, p.outfitSh);
            line(c, cx, hemy - 2, cx, hemy + 1, p.line, 1);
            break;
        }
        case OUT_CARDIGAN_APRON: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 白衬衫领。
            P(c, {{cx - 7, sy - 4}, {cx - 1, sy + 2}, {cx - 6, sy + 4}}, p.inner);
            P(c, {{cx + 7, sy - 4}, {cx + 1, sy + 2}, {cx + 6, sy + 4}}, p.inner);
            line(c, cx, sy + 2, cx, sy + 8, p.innerSh, 1);
            // 米白开衫与颜料。
            line(c, cx - 10, sy + 2, cx - 12, hemy - 2, p.outfitSh, 2);
            line(c, cx + 10, sy + 2, cx + 12, hemy - 2, p.outfitSh, 2);
            for (int k = 0; k < 3; ++k) {
                ellipse(c, cx + 11, sy + 16 + k * 13, 2.0, 2.0, p.outfitSh);
                ellipse(c, cx + 11, sy + 16 + k * 13, 1.2, 1.2, rgb(0xE8D8B8));
            }
            rect(c, cx - b.hipHalf, hemy - 4, cx + b.hipHalf, hemy, p.outfitSh);
            for (int x = cx - b.hipHalf + 3; x < cx + b.hipHalf - 2; x += 4) rect(c, x, hemy - 3, x, hemy - 1, p.outfit);
            // 围裙（带画笔和颜料）。
            drawBibApron(c, ch, rgb(0xEADFC6), rgb(0xB9AA8A), rgb(0xFBF5E6), true);
            break;
        }
        case OUT_OLD_WORK_JACKET: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 旧工装的翻领与褪色。
            P(c, {{cx - 8, sy - 4}, {cx - 2, sy + 1}, {cx - 6, sy + 5}}, p.inner);
            P(c, {{cx + 8, sy - 4}, {cx + 2, sy + 1}, {cx + 6, sy + 5}}, p.inner);
            P(c, {{cx - 8, sy - 4}, {cx - 3, sy - 1}, {cx - 4, sy + 4}, {cx - 10, sy + 2}}, p.outfitSh);
            P(c, {{cx + 8, sy - 4}, {cx + 3, sy - 1}, {cx + 4, sy + 4}, {cx + 10, sy + 2}}, p.outfitSh);
            // 一排旧铜扣。
            for (int k = 0; k < 4; ++k) {
                ellipse(c, cx + 1, sy + 11 + k * 10, 2.1, 2.1, p.trimSh);
                ellipse(c, cx + 1, sy + 11 + k * 10, 1.3, 1.3, rgb(0x8A7A58));
            }
            line(c, cx - 1, sy + 4, cx - 1, hemy - 2, p.outfitSh, 1);
            // 胸袋与磨白的肘部补丁（补丁在手臂上）。
            frameRect(c, cx + 8, sy + 13, cx + 16, sy + 22, p.outfitSh, 1);
            rect(c, cx - 16, wy + 5, cx - 9, wy + 12, p.outfitSh);
            speckle(c, cx - 18, sy + 8, cx + 18, hemy - 2, fade(p.outfitHi, 120), 25, 77);
            rect(c, cx - b.hipHalf + 1, hemy - 4, cx + b.hipHalf - 1, hemy, p.outfitSh);
            break;
        }
        case OUT_NAVY_BESPOKE: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 白衬衫与深蓝领带。
            P(c, {{cx - 6, sy - 4}, {cx + 6, sy - 4}, {cx + 6, sy + 10}, {cx - 6, sy + 10}}, p.inner);
            P(c, {{cx - 2, sy - 3}, {cx + 2, sy - 3}, {cx + 2, sy + 1}, {cx - 2, sy + 1}}, p.accentSh);
            P(c, {{cx - 2, sy + 2}, {cx + 2, sy + 2}, {cx + 3, wy + 2}, {cx + 1, wy + 7}, {cx - 2, wy + 6}, {cx - 3, wy + 1}}, rgb(0x2C3E5E));
            line(c, cx, sy + 2, cx, wy + 3, rgba(160, 180, 210, 180), 1);
            // 定制西装翻领。
            drawLapels(c, ch, p.outfitSh, p.outfitHi, p.line);
            // 胸袋巾。
            P(c, {{cx - 15, sy + 14}, {cx - 10, sy + 13}, {cx - 9, sy + 17}, {cx - 15, sy + 18}}, p.inner);
            P(c, {{cx - 14, sy + 14}, {cx - 11, sy + 13}, {cx - 10, sy + 15}, {cx - 14, sy + 16}}, rgb(0xF6F2E8));
            line(c, cx - 16, sy + 19, cx - 8, sy + 19, p.outfitSh, 1);
            // 两颗扣。
            ellipse(c, cx + 3, wy - 5, 2.0, 2.0, p.trimSh);
            ellipse(c, cx + 3, wy - 5, 1.2, 1.2, p.trim);
            ellipse(c, cx + 4, wy + 3, 2.0, 2.0, p.trimSh);
            ellipse(c, cx + 4, wy + 3, 1.2, 1.2, p.trim);
            // 边缘的丝光。
            line(c, cx - b.shoulderHalf + 2, sy + 5, cx - b.waistHalf, wy - 1, fade(p.outfitHi, 170), 1);
            line(c, cx + b.shoulderHalf - 3, sy + 5, cx + b.waistHalf - 1, wy - 1, fade(p.outfitHi, 90), 1);
            break;
        }
        case OUT_TWEED_SCARF: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 米色衬衫与旧领带。
            P(c, {{cx - 6, sy - 4}, {cx + 6, sy - 4}, {cx + 5, sy + 14}, {cx - 5, sy + 14}}, p.inner);
            P(c, {{cx - 1, sy - 2}, {cx + 2, sy - 2}, {cx + 2, sy + 2}, {cx - 1, sy + 2}}, rgb(0x6E5A3A));
            P(c, {{cx - 1, sy + 3}, {cx + 2, sy + 3}, {cx + 2, sy + 13}, {cx, sy + 15}, {cx - 2, sy + 13}}, rgb(0x7E6842));
            // 粗花呢翻领与贴袋。
            drawLapels(c, ch, p.outfitSh, p.outfitHi, p.line);
            P(c, {{cx - 17, wy + 3}, {cx - 7, wy + 3}, {cx - 7, wy + 12}, {cx - 17, wy + 12}}, p.outfitSh);
            frameRect(c, cx - 17, wy + 3, cx - 7, wy + 12, p.outfitSh, 1);
            rect(c, cx - 17, wy + 3, cx - 7, wy + 4, p.outfitHi);
            ellipse(c, cx + 3, wy - 7, 2.0, 2.0, p.propASh);
            ellipse(c, cx + 4, wy + 1, 2.0, 2.0, p.propASh);
            // 粗花呢的杂色颗粒。
            speckle(c, cx - b.shoulderHalf, sy, cx + b.shoulderHalf, hemy, fade(rgb(0xE0C88E), 130), 70, 811);
            speckle(c, cx - b.shoulderHalf, sy, cx + b.shoulderHalf, hemy, fade(rgb(0x5C4C34), 150), 90, 812);
            speckle(c, cx - b.shoulderHalf, sy, cx + b.shoulderHalf, hemy, fade(rgb(0x9C8A64), 120), 60, 813);
            rect(c, cx - b.hipHalf + 1, hemy - 4, cx + b.hipHalf - 1, hemy, p.outfitSh);
            break;
        }
        case OUT_STAND_COLLAR: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 立领：贴着脖子立起来的一圈。
            P(c, {{cx - 9, sy - 8}, {cx - 7, sy - 10}, {cx + 7, sy - 10}, {cx + 9, sy - 8}, {cx + 9, sy + 1}, {cx - 9, sy + 1}}, p.outfitSh);
            P(c, {{cx - 8, sy - 7}, {cx - 6, sy - 9}, {cx + 6, sy - 9}, {cx + 8, sy - 7}, {cx + 8, sy + 0}, {cx - 8, sy + 0}}, p.outfit);
            line(c, cx - 7, sy - 8, cx + 7, sy - 8, p.outfitHi, 1);
            // 对襟与四颗扣。
            P(c, {{cx - 5, sy - 6}, {cx + 5, sy - 6}, {cx + 5, hemy - 1}, {cx - 5, hemy - 1}}, p.outfitSh);
            line(c, cx, sy - 6, cx, hemy - 1, p.line, 1);
            for (int k = 0; k < 4; ++k) {
                ellipse(c, cx + 3, sy + 8 + k * 10, 2.2, 2.2, p.trimSh);
                ellipse(c, cx + 3, sy + 8 + k * 10, 1.3, 1.3, p.trim);
            }
            // 胸袋、腰带与下摆。
            frameRect(c, cx + 8, sy + 13, cx + 17, sy + 22, p.outfitSh, 1);
            rect(c, cx + 8, sy + 13, cx + 17, sy + 15, p.outfitSh);
            rect(c, cx - 17, wy - 2, cx + 17, wy + 2, p.shoe);
            rect(c, cx - 4, wy - 2, cx + 4, wy + 2, p.trimSh);
            rect(c, cx - 3, wy - 1, cx + 3, wy + 1, p.trim);
            rect(c, cx - b.hipHalf + 1, hemy - 3, cx + b.hipHalf - 1, hemy, p.outfitSh);
            // 旧国的影子：肩线硬朗，布面有一点褪色。
            speckle(c, cx - 18, sy + 6, cx + 18, hemy - 2, fade(rgb(0x8A8468), 110), 25, 91);
            break;
        }
        case OUT_BLOUSE_APRON: {
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            // 花衬衫的领口与扣子。
            P(c, {{cx - 7, sy - 4}, {cx - 1, sy + 2}, {cx - 6, sy + 4}}, p.inner);
            P(c, {{cx + 7, sy - 4}, {cx + 1, sy + 2}, {cx + 6, sy + 4}}, p.inner);
            line(c, cx, sy + 3, cx, wy, p.outfitSh, 1);
            // 小碎花。
            speckle(c, cx - 18, sy + 2, cx + 18, wy, rgb(0xF0E2C8), 70, 101);
            speckle(c, cx - 18, sy + 2, cx + 18, wy, rgb(0x7C8C6A), 55, 102);
            // 围裙（面粉与传单）。
            drawBibApron(c, ch, rgb(0xE6D8BC), rgb(0xB7A582), rgb(0xF8F1DE), false);
            break;
        }
        default:
            torsoBase(c, b, p.outfit);
            torsoShade(c, ch);
            break;
    }
}

// 领口、袖口、围裙腰带、手臂。side=-1 为角色右手（观者左），+1 为角色左手（观者右）。
inline int armTarget(Canvas& c, const Character& ch, int side, int mode, int& sx, int& sy, int& ex, int& ey, int& wx, int& wy, int& hx, int& hy) {
    const Body& b = ch.body;
    (void)c;
    int sx0 = b.cx + side * (b.shoulderHalf - 2);
    int sy0 = b.shoulderY + 4;
    int armX = b.cx + side * (b.shoulderHalf + 2);
    switch (mode) {
        case ARM_HOLD:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 4); ey = b.waistY - 5;
            wx = b.cx + side * (b.shoulderHalf - 5); wy = b.waistY + 2;
            hx = b.cx + side * (b.shoulderHalf - 8); hy = b.waistY + 3;
            break;
        case ARM_SIDE:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 4); ey = b.waistY - 3;
            wx = b.cx + side * (b.shoulderHalf + 5); wy = b.waistY + 4;
            hx = b.cx + side * (b.shoulderHalf + 6); hy = b.waistY + 8;
            break;
        case ARM_HIP:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 6); ey = b.waistY - 4;
            wx = b.cx + side * (b.hipHalf + 7); wy = b.waistY + 6;
            hx = b.cx + side * (b.hipHalf + 5); hy = b.waistY + 8;
            break;
        case ARM_RAISED:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 8); ey = b.shoulderY + 2;
            wx = b.cx + side * (b.shoulderHalf + 9); wy = b.shoulderY - 16;
            hx = b.cx + side * (b.shoulderHalf + 10); hy = b.shoulderY - 21;
            break;
        case ARM_OPEN:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 5); ey = b.waistY - 6;
            wx = b.cx + side * (b.shoulderHalf + 7); wy = b.waistY - 1;
            hx = b.cx + side * (b.shoulderHalf + 9); hy = b.waistY + 2;
            break;
        case ARM_DOWN:
        default:
            sx = sx0; sy = sy0;
            ex = b.cx + side * (b.shoulderHalf + 2); ey = (b.shoulderY + b.handY) / 2;
            wx = armX; wy = b.handY - 5;
            hx = armX; hy = b.handY;
            break;
    }
    return armX;
}

// 手：kind 0 自然下垂、1 张开、2 张开且右手小指缺一截、3 握拳、4 握持、5 摊手。
inline void drawHand(Canvas& c, const Character& ch, int x, int y, int kind, int side) {
    const Pal& p = ch.pal;
    RGBA ink = rgb(0x35507A);
    bool rightSide = side < 0;
    RGBA inkC = (ch.outfit == OUT_SCHOOL_UNIFORM) ? ink : (ch.outfit == OUT_CARDIGAN_APRON ? rgb(0x3E4E6A) : rgb(0x3A3A46));
    if (ch.inkLeftHand && !rightSide) inkC = rgb(0x35507A);
    if (ch.inkRightHand && rightSide) inkC = rgb(0x3A3A46);
    bool inked = (ch.inkRightHand && rightSide) || (ch.inkLeftHand && !rightSide) || ch.face.inkFingers;
    if (kind == 3 || kind == 4) {
        // 握拳或握手：一个圆团，指节用暗线分开。
        ellipse(c, x, y, 5.2, 5.0, p.line);
        ellipse(c, x, y, 4.4, 4.2, p.skin);
        ellipse(c, x - 1, y - 1, 2.8, 2.4, p.skinHi);
        line(c, x - 2, y - 2, x - 2, y + 2, p.skinSh, 1);
        line(c, x + 1, y - 2, x + 1, y + 2, p.skinSh, 1);
        if (inked) for (int k = 0; k < 3; ++k) rect(c, x - 2 + k * 2, y + 2, x - 1 + k * 2, y + 3, inkC);
        return;
    }
    bool missing = ch.outfit == OUT_WORK_BLUE && ch.face.scarBrow && rightSide;
    if (kind == 5) {
        // 摊手或亮出手掌：四指并拢；夏屿的右手小指缺一截。
        ellipse(c, x, y + 1, 5.6, 4.2, p.line);
        ellipse(c, x, y + 1, 4.8, 3.4, p.skin);
        const int fingerX[4] = {-4, -1, 2, 5};
        int from = missing ? 1 : 0;
        for (int i = from; i < 4; ++i) {
            int fx = x + fingerX[i];
            line(c, fx, y + 2, fx + 1, y + 6, p.line, 3);
            line(c, fx, y + 2, fx + 1, y + 5, p.skin, 1);
            if (inked) rect(c, fx, y + 5, fx + 1, y + 6, inkC);
        }
        // 拇指靠在掌心内侧。
        ellipse(c, x - side * 5, y, 2.2, 2.6, p.line);
        ellipse(c, x - side * 5, y, 1.5, 1.9, p.skin);
        if (missing) {
            // 缺指一侧的圆滑残端与浅疤，不画血腥断面。
            ellipse(c, x - 6, y + 2, 2.4, 2.2, p.line);
            ellipse(c, x - 6, y + 2, 1.7, 1.5, p.skin);
            line(c, x - 6, y + 2, x - 5, y + 4, rgb(0xE4B6A2), 1);
            rect(c, x - 7, y + 1, x - 6, y + 1, rgb(0xEBC7B6));
        }
        return;
    }
    // 手掌。
    int palmTop = y - 4;
    int palmBot = y + 1;
    ellipse(c, x, y - 1, 5.0, 4.6, p.line);
    ellipse(c, x, y - 1, 4.2, 3.8, p.skin);
    // 手指：正常四根，断指三根。
    int fingers = missing ? 3 : 4;
    int start = missing ? -1 : -2;
    if (missing) {
        // 小指一侧少了半截，只剩圆滑的残端与一道浅疤。
        for (int k = 0; k < 3; ++k) {
            int fx = x - 3 + k * 3;
            rect(c, fx - 1, y + 1, fx + 1, y + 5, p.line);
            rect(c, fx, y + 1, fx, y + 4, p.skin);
        }
        ellipse(c, x + side * 4, y, 2.2, 2.6, p.line);
        ellipse(c, x + side * 4, y, 1.5, 1.9, p.skin);
        line(c, x + side * 5, y + 1, x + side * 5, y + 3, rgb(0xE4B6A2), 1);
        // 断口处的浅色旧疤。
        rect(c, x + side * 4, y - 3, x + side * 4, y - 2, rgb(0xEBC7B6));
    } else {
        for (int k = 0; k < fingers; ++k) {
            int fx = x - 4 + k * 3;
            rect(c, fx - 1, y + 1, fx + 1, y + 5, p.line);
            rect(c, fx, y + 1, fx, y + 4, p.skin);
        }
    }
    // 拇指。
    ellipse(c, x - side * 5, y, 2.2, 2.8, p.line);
    ellipse(c, x - side * 5, y, 1.5, 2.0, p.skin);
    if (inked) {
        int fx = x - side * 3;
        rect(c, fx - 1, y + 3, fx + 2, y + 5, inkC);
        rect(c, fx, y + 5, fx + 1, y + 6, inkC);
    }
    if (ch.flourHands) {
        speckle(c, x - 6, y - 4, x + 6, y + 6, rgb(0xFFFDF6), 220, 301 + side);
    }
}

// 手臂：袖子、卷起的袖口、袖套、手，以及红袖标。返回手的中心坐标。
inline void drawArmFront(Canvas& c, const Character& ch, int side, int mode, const Mood& m, int& outHandX, int& outHandY) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int sx, sy, ex, ey, wx, wy, hx, hy;
    armTarget(c, ch, side, mode, sx, sy, ex, ey, wx, wy, hx, hy);
    sy += m.shoulderDy;
    ey += m.shoulderDy;
    // 有时肩膀略抬，袖子起点跟着抬。
    int armW = b.armW;
    bool suit = ch.outfit == OUT_SUIT_BORROWED || ch.outfit == OUT_NAVY_SUIT || ch.outfit == OUT_NAVY_BESPOKE;
    bool cardigan = ch.outfit == OUT_CARDIGAN_STUDENT || ch.outfit == OUT_CARDIGAN_APRON;
    bool rolled = ch.rolledSleeves || b.rolledSleeves;
    bool cover = ch.outfit == OUT_BLOUSE_APRON;
    RGBA sleeveCol = p.outfit;
    RGBA sleeveSh = p.outfitSh;
    RGBA cuffCol = p.outfitSh;
    // 肩头圆头。
    ellipse(c, sx, sy, armW / 2.0 + 2.0, armW / 2.0 + 1.0, p.line);
    ellipse(c, sx, sy, armW / 2.0 + 1.0, armW / 2.0, sleeveCol);
    if (rolled) {
        // 卷袖：上臂是袖子，前臂露皮肤。
        int mx = (sx + ex) / 2, my = (sy + ey) / 2;
        line(c, sx, sy, mx, my, p.line, armW + 2);
        line(c, sx, sy, mx, my, sleeveCol, armW);
        line(c, sx, sy, mx, my - 2, sleeveCol, 2);
        line(c, mx, my, ex, ey, p.line, armW + 2);
        line(c, mx, my, ex, ey, sleeveCol, armW);
        // 卷起的袖口。
        line(c, mx - 1, my - 1, ex, ey, p.line, armW + 3);
        line(c, mx, my, (mx + ex) / 2, (my + ey) / 2, lighten(sleeveCol, 0.18), armW);
        line(c, (mx + ex) / 2, (my + ey) / 2, (mx + ex) / 2 + 2, (my + ey) / 2 + 2, p.line, armW + 1);
        line(c, mx, my, ex, ey, p.line, armW + 1);
        // 前臂。
        int fx0 = (mx + ex) / 2 + 1, fy0 = (my + ey) / 2 + 1;
        line(c, fx0, fy0, wx, wy, p.line, armW - 1);
        line(c, fx0, fy0, wx, wy, p.skin, armW - 3);
        line(c, fx0, fy0, wx, wy, fade(p.skinSh, 150), 2);
    } else if (cover) {
        // 袖套：前臂套着旧布袖套。
        line(c, sx, sy, ex, ey, p.line, armW + 2);
        line(c, sx, sy, ex, ey, sleeveCol, armW);
        ellipse(c, ex, ey, armW / 2.0 + 1.5, armW / 2.0 + 1.5, p.line);
        ellipse(c, ex, ey, armW / 2.0 + 0.5, armW / 2.0 + 0.5, rgb(0x6E7E86));
        line(c, ex, ey, wx, wy, p.line, armW + 2);
        line(c, ex, ey, wx, wy, rgb(0x6E7E86), armW);
        line(c, ex - 1, ey - 1, wx - 1, wy - 1, rgb(0x8E9EA4), 2);
        speckle(c, ex - armW / 2 - 1, ey - armW / 2, wx + armW / 2 + 1, wy, rgb(0xE0D6C0), 150, 401 + side);
        // 袖口收边。
        line(c, wx - 1, wy, wx + 1, wy, p.line, armW + 2);
        line(c, wx, wy, wx, wy + 1, rgb(0xD8CBB2), armW);
    } else {
        // 整条袖子。
        line(c, sx, sy, ex, ey, p.line, armW + 2);
        line(c, sx, sy, ex, ey, sleeveCol, armW);
        line(c, ex, ey, wx, wy, p.line, armW + 2);
        line(c, ex, ey, wx, wy, sleeveCol, armW);
        // 高光与暗面。
        line(c, sx - side * 1, sy + 2, ex - side * 1, ey - 2, lighten(sleeveCol, 0.16), 2);
        line(c, ex + side * 2, ey, wx + side * 2, wy - 1, fade(sleeveSh, 200), 2);
        // 肘部补丁（柯茨的粗花呢、老秦的旧工装）。
        if (ch.outfit == OUT_TWEED_SCARF || ch.outfit == OUT_OLD_WORK_JACKET) {
            ellipse(c, ex, ey, armW / 2.0 + 0.5, 3.4, ch.outfit == OUT_TWEED_SCARF ? rgb(0x6E5A3A) : p.outfitSh);
            speckle(c, ex - 4, ey - 3, ex + 4, ey + 3, fade(rgb(0xE0C88E), 160), 140, 501 + side);
        }
        // 袖口。
        if (suit) {
            // 西装袖口露出一点白衬衫。
            int cxw = wx - (wx - ex) / 6, cyw = wy - (wy - ey) / 6;
            line(c, cxw, cyw, wx, wy, p.line, armW + 2);
            line(c, cxw, cyw, wx, wy, p.inner, armW);
            line(c, wx - side * 1, wy - 2, wx + side * 1, wy + 1, p.line, 2);
        } else if (cardigan) {
            // 罗纹袖口。
            int cxw = (ex + wx) / 2, cyw = (ey + wy) / 2;
            line(c, cxw, cyw, wx, wy, p.line, armW + 3);
            line(c, cxw, cyw, wx, wy, p.outfitSh, armW + 1);
            for (int k = -1; k <= 1; ++k) line(c, cxw + k * 2, cyw, wx + k * 2, wy, p.outfit, 1);
        } else if (ch.outfit == OUT_SCHOOL_UNIFORM) {
            // 校服袖子略短，露出一截手腕。
            line(c, wx - 1, wy - 2, wx + 1, wy, p.outfitSh, armW + 1);
            rect(c, wx - 3, wy, wx + 3, wy + 3, p.skin);
        } else {
            // 工装、旧夹克、立领、花衬衫的袖口。
            line(c, wx - 1, wy - 2, wx + 1, wy, p.line, armW + 3);
            line(c, wx - 2, wy - 2, wx + 0, wy, p.outfitSh, armW + 1);
        }
    }
    // 手表（白露的细表）。
    if (ch.outfit == OUT_NAVY_SUIT && side == +1) {
        int mxw = (ex + wx) / 2 + 1, myw = (ey + wy) / 2;
        rect(c, mxw - 3, myw - 2, mxw + 3, myw - 1, rgb(0x6A6A72));
        ellipse(c, mxw, myw, 2.6, 2.6, rgb(0x2A2A32));
        ellipse(c, mxw, myw, 1.7, 1.7, rgb(0xD8D4C4));
        line(c, mxw, myw, mxw, myw - 1, rgb(0x3A3A42), 1);
        // 表带。
        rect(c, mxw - 1, myw - 3, mxw + 1, myw - 2, rgb(0x3A3A42));
        rect(c, mxw - 1, myw + 2, mxw + 1, myw + 3, rgb(0x3A3A42));
    }
    // 手。
    int handKind = 0;
    if (mode == ARM_RAISED) handKind = 3;
    else if (mode == ARM_HOLD) handKind = 4;
    else if (mode == ARM_SIDE || mode == ARM_OPEN) handKind = 5;
    else if (mode == ARM_HIP) handKind = 0;
    drawHand(c, ch, hx, hy, handKind, side);
    // 手在袖口之上：补几针手腕。
    if (mode == ARM_DOWN && !rolled && !cover) {
        ellipse(c, wx, wy - 1, 3.6, 2.2, p.skin);
        rect(c, wx - 3, wy - 2, wx + 3, wy - 2, p.skin);
    }
    // 红袖标与红布条，都系在角色右臂（观者左）；侧视图朝右时右臂正对观者。
    if (side == -1 && (ch.armband || ch.armbandCloth)) {
        int bx = sx + (ex - sx) * 3 / 8;
        int by = sy + (ey - sy) * 3 / 8;
        if (ch.armband) {
            ellipse(c, bx, by, armW / 2.0 + 2.6, 4.2, p.line);
            ellipse(c, bx, by, armW / 2.0 + 1.8, 3.4, p.accent);
            line(c, bx - armW / 2 - 1, by - 2, bx + armW / 2 + 1, by - 2, p.trim, 1);
            line(c, bx - armW / 2 - 1, by + 2, bx + armW / 2 + 1, by + 2, p.trimSh, 1);
            // 袖标上的小拳头。
            ellipse(c, bx + 1, by, 2.2, 2.0, rgb(0xE8C86A));
            rect(c, bx, by - 1, bx + 2, by + 1, p.accentSh);
        } else {
            // 红布条：系得随意，留两截垂下的布头。
            ellipse(c, bx, by, armW / 2.0 + 2.4, 3.8, p.line);
            ellipse(c, bx, by, armW / 2.0 + 1.6, 3.0, p.accent);
            rect(c, bx - 1, by + 2, bx + 1, by + 4, p.accent);
            line(c, bx + 2, by + 3, bx + 5, by + 9, p.line, 4);
            line(c, bx + 2, by + 3, bx + 5, by + 9, p.accent, 2);
            line(c, bx, by + 3, bx - 2, by + 8, p.line, 3);
            line(c, bx, by + 3, bx - 2, by + 8, p.accentSh, 1);
        }
    }
    outHandX = hx;
    outHandY = hy;
}

// ---------- 配饰 ----------

inline void drawIDBadge(Canvas& c, const Character& ch, int x, int y, bool blank, bool lanyard) {
    const Pal& p = ch.pal;
    if (lanyard) {
        line(c, x - 6, y - 12, x + 1, y - 1, rgb(0x3E5878), 2);
        line(c, x + 8, y - 12, x + 6, y - 1, rgb(0x3E5878), 2);
    }
    frameRect(c, x, y, x + 12, y + 15, p.line, 1);
    rect(c, x + 1, y + 1, x + 11, y + 14, rgb(0xF1EDE0));
    rect(c, x + 1, y + 1, x + 11, y + 3, blank ? rgb(0x9A9A9A) : rgb(0x3E5878));
    // 照片框：磨掉的脸。
    rect(c, x + 2, y + 5, x + 8, y + 12, rgb(0xC9C4B8));
    if (blank) {
        speckle(c, x + 2, y + 5, x + 8, y + 12, rgb(0xF1EDE0), 450, 701);
        rect(c, x + 3, y + 6, x + 7, y + 7, rgb(0xECE7DA));
    } else {
        ellipse(c, x + 5, y + 7, 1.8, 1.8, rgb(0xA8A296));
        rect(c, x + 3, y + 9, x + 7, y + 11, rgb(0xA8A296));
    }
    // 文字线。
    rect(c, x + 9, y + 5, x + 12, y + 6, rgb(0x6A6A70));
    rect(c, x + 9, y + 7, x + 12, y + 8, rgb(0x8A8A90));
    rect(c, x + 9, y + 9, x + 11, y + 10, rgb(0x8A8A90));
    rect(c, x + 2, y + 13, x + 9, y + 13, rgb(0x8A8A90));
    // 夹子。
    rect(c, x + 4, y - 2, x + 8, y, p.trimSh);
    // 塑料毛边。
    rect(c, x + 12, y + 2, x + 12, y + 3, rgb(0xD8D2C4));
}

inline void drawBlankBadge(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    frameRect(c, x, y, x + 11, y + 14, p.line, 1);
    rect(c, x + 1, y + 1, x + 10, y + 13, rgb(0xE8E4D8));
    // 没印名字的工牌：照片与姓名栏都是空的。
    rect(c, x + 2, y + 3, x + 8, y + 10, rgb(0xD4CFC2));
    speckle(c, x + 2, y + 3, x + 8, y + 10, rgb(0xF6F3EA), 420, 711);
    rect(c, x + 2, y + 11, x + 9, y + 12, rgb(0xBFB9AA));
    rect(c, x + 4, y - 1, x + 7, y, p.trimSh);
}

inline void drawRoundBadge(Canvas& c, const Character& ch, int x, int y) {
    // 旧国徽章：金边深红圆章，拳头与麦穗，不是现实徽记。
    const Pal& p = ch.pal;
    ellipse(c, x, y, 7.0, 7.0, p.line);
    ellipse(c, x, y, 6.0, 6.0, p.trim);
    ellipse(c, x, y, 4.8, 4.8, rgb(0x7E1D22));
    // 麦穗：沿左下到右上的一串金点。
    for (int k = 0; k < 5; ++k) {
        int gx = x - 3 + k, gy = y + 3 - k;
        ellipse(c, gx, gy, 1.1, 1.1, p.trim);
        ellipse(c, gx + 2, gy - 1, 1.0, 1.0, p.trim);
    }
    // 拳头：简化成一块方形与四道指节。
    ellipse(c, x + 0.5, y - 1, 2.8, 2.6, rgb(0xEBCB86));
    rect(c, x - 1, y - 4, x + 2, y, rgb(0xEBCB86));
    line(c, x - 1, y - 4, x + 2, y - 4, rgb(0x8A6A2E), 1);
    line(c, x - 1, y - 2, x + 2, y - 2, rgb(0x8A6A2E), 1);
    rect(c, x - 1, y, x - 1, y + 2, rgb(0xEBCB86));
    rect(c, x + 2, y, x + 2, y + 2, rgb(0xEBCB86));
}

inline void drawLapelCheck(Canvas& c, const Character& ch, int x, int y) {
    // 金色对勾领针。
    const Pal& p = ch.pal;
    line(c, x - 1, y, x + 2, y + 4, p.line, 3);
    line(c, x + 2, y + 4, x + 8, y - 4, p.line, 3);
    line(c, x - 1, y, x + 2, y + 4, p.trim, 2);
    line(c, x + 2, y + 4, x + 8, y - 4, p.trim, 2);
    rect(c, x + 1, y + 2, x + 2, y + 3, rgb(0xFFF0B8));
}

inline void drawBagFront(Canvas& c, const Character& ch) {
    // 帆布包与旧校徽；带子斜过胸前，包垂在观者左侧胯旁。
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx;
    // 带子。
    std::vector<Pt> strap = {{cx + 13, b.shoulderY - 2}, {cx + 2, b.shoulderY + 12}, {cx - 15, b.hipY - 4}};
    polyline(c, strap, p.line, 5);
    polyline(c, strap, p.propB, 3);
    polyline(c, strap, p.propBSh, 1);
    // 包身。
    int bx = cx - 31, by = b.hipY - 4;
    P(c, {{bx - 1, by}, {bx + 18, by - 1}, {bx + 19, by + 21}, {bx, by + 22}}, p.line);
    P(c, {{bx, by + 1}, {bx + 17, by}, {bx + 18, by + 20}, {bx + 1, by + 21}}, p.propB);
    P(c, {{bx + 12, by + 2}, {bx + 17, by + 1}, {bx + 18, by + 20}, {bx + 12, by + 20}}, p.propBSh);
    line(c, bx + 2, by + 4, bx + 15, by + 3, p.propBSh, 1);
    line(c, bx + 1, by + 8, bx + 16, by + 7, p.propBSh, 1);
    P(c, {{bx + 3, by + 12}, {bx + 9, by + 11}, {bx + 9, by + 18}, {bx + 3, by + 19}}, p.propASh);
    P(c, {{bx + 4, by + 13}, {bx + 8, by + 12}, {bx + 8, by + 17}, {bx + 4, by + 18}}, rgb(0xE8E0CC));
    line(c, bx + 6, by + 13, bx + 6, by + 17, rgb(0x7E3A36), 1);
    line(c, bx + 4, by + 14, bx + 8, by + 14, rgb(0x7E3A36), 1);
}

inline void drawPocketWatch(Canvas& c, const Character& ch) {
    const Body& b = ch.body;
    const Pal& p = ch.pal;
    int cx = b.cx, sy = b.shoulderY;
    // 表链从领口垂到胸前。
    std::vector<Pt> chain = {{cx - 7, sy + 1}, {cx - 5, sy + 9}, {cx - 7, sy + 15}, {cx - 4, sy + 19}};
    polyline(c, chain, p.trimSh, 2);
    polyline(c, chain, p.trim, 1);
    // 怀表。
    int wx = cx - 4, wy = sy + 23;
    ellipse(c, wx, wy, 4.8, 4.8, p.line);
    ellipse(c, wx, wy, 4.0, 4.0, p.trim);
    ellipse(c, wx, wy, 3.0, 3.0, rgb(0xF2EDDC));
    line(c, wx, wy, wx, wy - 2, rgb(0x3A3430), 1);
    line(c, wx, wy, wx + 2, wy + 1, rgb(0x3A3430), 1);
    rect(c, wx - 1, wy - 6, wx + 1, wy - 5, p.trimSh);
}

inline void drawShoulderAsh(Canvas& c, const Character& ch) {
    const Body& b = ch.body;
    speckle(c, b.cx - 24, b.shoulderY - 3, b.cx + 24, b.shoulderY + 12, fade(rgb(0xD8D2C4), 190), 55, 931);
    speckle(c, b.cx - 24, b.shoulderY - 3, b.cx + 24, b.shoulderY + 12, fade(rgb(0x8E887C), 170), 30, 932);
}

// ---------- 手持道具 ----------

inline void drawBookProp(Canvas& c, const Character& ch, int x, int y, int w, int h, bool dark) {
    const Pal& p = ch.pal;
    RGBA cover = dark ? rgb(0x3E4E66) : rgb(0x7A5A3A);
    RGBA coverSh = dark ? rgb(0x2A364A) : rgb(0x56402A);
    RGBA coverHi = dark ? rgb(0x5A6E8C) : rgb(0x9A7852);
    // 书脊、书页与封面。
    P(c, {{x - w / 2, y - h / 2}, {x + w / 2 - 3, y - h / 2}, {x + w / 2 - 3, y + h / 2}, {x - w / 2, y + h / 2}}, p.line);
    P(c, {{x + w / 2 - 3, y - h / 2 + 1}, {x + w / 2 + 1, y - h / 2 + 2}, {x + w / 2 + 1, y + h / 2 - 1}, {x + w / 2 - 3, y + h / 2}}, rgb(0xF2EBD8));
    for (int k = 1; k <= 3; ++k) line(c, x + w / 2 - 2, y - h / 2 + 2 + k * 3, x + w / 2, y - h / 2 + 2 + k * 3, rgb(0xC4BBA4), 1);
    rect(c, x - w / 2 + 1, y - h / 2 + 1, x + w / 2 - 4, y + h / 2 - 1, cover);
    rect(c, x - w / 2 + 1, y - h / 2 + 1, x - w / 2 + 3, y + h / 2 - 1, coverSh);
    line(c, x - w / 2 + 4, y - h / 2 + 2, x + w / 2 - 5, y - h / 2 + 2, coverHi, 1);
    // 封面的书名条。
    rect(c, x - w / 2 + 6, y - h / 2 + 5, x + w / 2 - 7, y - h / 2 + 7, coverSh);
    line(c, x - w / 2 + 7, y - h / 2 + 6, x + w / 2 - 8, y - h / 2 + 6, p.trim, 1);
    line(c, x - w / 2 + 6, y + 2, x + w / 2 - 7, y + 2, coverHi, 1);
    line(c, x - w / 2 + 6, y + 6, x + w / 2 - 9, y + 6, coverHi, 1);
    // 露出的书签带。
    P(c, {{x + w / 2 - 8, y + h / 2 - 2}, {x + w / 2 - 6, y + h / 2 - 2}, {x + w / 2 - 6, y + h / 2 + 4}, {x + w / 2 - 8, y + h / 2 + 2}}, p.accent);
    // 磨损的角。
    rect(c, x - w / 2 + 2, y + h / 2 - 2, x - w / 2 + 4, y + h / 2 - 1, coverHi);
}

inline void drawWrenchProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    RGBA steel = rgb(0xA8B0B8), steelSh = rgb(0x6E7882), steelHi = rgb(0xDCE2E6);
    // 开口扳手，竖着握在左手。
    line(c, x + 1, y - 12, x + 1, y + 16, p.line, 6);
    line(c, x, y - 12, x, y + 15, steel, 3);
    line(c, x - 1, y - 10, x - 1, y + 12, steelHi, 1);
    // 开口头。
    P(c, {{x - 4, y - 14}, {x + 6, y - 14}, {x + 7, y - 20}, {x + 3, y - 22}, {x - 1, y - 22}, {x - 5, y - 19}}, p.line);
    P(c, {{x - 3, y - 15}, {x + 5, y - 15}, {x + 5, y - 19}, {x + 2, y - 20}, {x - 1, y - 20}, {x - 4, y - 18}}, steel);
    rect(c, x + 1, y - 21, x + 3, y - 15, steelSh);
    // 尾环。
    ellipse(c, x + 1, y + 17, 4.2, 4.2, p.line);
    ellipse(c, x + 1, y + 17, 3.2, 3.2, steel);
    ellipse(c, x + 1, y + 17, 1.6, 1.6, p.line);
    // 油污。
    speckle(c, x - 3, y - 8, x + 4, y + 8, rgb(0x4A4E52), 150, 1001);
}

inline void drawMagnifierProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    // 放大镜：黄铜圈、浅蓝镜片、木柄。
    line(c, x - 9, y + 12, x - 3, y + 4, p.line, 5);
    line(c, x - 9, y + 12, x - 3, y + 4, rgb(0x7A5636), 3);
    line(c, x - 8, y + 11, x - 4, y + 6, rgb(0xA07A50), 1);
    ellipse(c, x + 3, y - 4, 9.2, 9.2, p.line);
    ellipse(c, x + 3, y - 4, 8.2, 8.2, p.trim);
    ellipse(c, x + 3, y - 4, 6.8, 6.8, rgb(0xC9D6D8));
    ellipse(c, x + 3, y - 4, 6.0, 6.0, rgb(0xE4EEF0));
    // 玻璃反光与透过镜片放大的纹理。
    line(c, x - 1, y - 8, x + 5, y - 2, rgb(0xFFFFFF), 2);
    line(c, x + 5, y - 8, x + 7, y - 6, rgb(0xFFFFFF), 1);
    ellipse(c, x + 3, y - 4, 4.2, 4.2, fade(rgb(0xBFD4D8), 130));
    line(c, x - 1, y - 3, x + 6, y - 3, fade(rgb(0x6E7E80), 150), 1);
    line(c, x + 2, y - 7, x + 2, y - 1, fade(rgb(0x6E7E80), 150), 1);
}

inline void drawThermosProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    RGBA steel = rgb(0xC4CCD2), steelSh = rgb(0x8A959E), steelHi = rgb(0xEFF4F6);
    // 保温杯：银色杯身、深色杯盖、一道暗红腰线。
    P(c, {{x - 5, y - 12}, {x + 5, y - 12}, {x + 6, y + 12}, {x - 6, y + 12}}, p.line);
    rect(c, x - 4, y - 11, x + 4, y + 11, steel);
    rect(c, x + 1, y - 11, x + 4, y + 11, steelSh);
    rect(c, x - 4, y - 11, x - 3, y + 11, steelHi);
    // 杯盖。
    rect(c, x - 5, y - 17, x + 5, y - 12, p.line);
    rect(c, x - 4, y - 16, x + 4, y - 12, rgb(0x3A4654));
    rect(c, x - 4, y - 16, x + 4, y - 15, rgb(0x5A6A7C));
    // 腰线与小标。
    rect(c, x - 5, y - 3, x + 5, y - 1, rgb(0x8A4A3E));
    rect(c, x - 5, y - 3, x + 5, y - 3, rgb(0xB46A58));
    rect(c, x - 2, y + 2, x + 2, y + 4, rgb(0xE8E2D2));
    // 杯底。
    rect(c, x - 5, y + 11, x + 5, y + 12, steelSh);
}

inline void drawSteamerProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    // 蒸笼与四个包子，蒸汽升到肩头。
    ellipse(c, x, y + 3, 15.5, 6.2, p.line);
    ellipse(c, x, y + 2, 14.6, 5.2, rgb(0xC4A064));
    ellipse(c, x, y + 1, 14.0, 4.4, rgb(0xE0BE80));
    ellipse(c, x, y + 0.5, 12.6, 3.4, rgb(0x7C5C34));
    // 蒸笼竹篾纹。
    for (int k = -2; k <= 2; ++k) line(c, x + k * 5, y - 2, x + k * 6, y + 3, rgb(0xA4804A), 1);
    // 包子。
    const int bx[] = {-8, -1, 6, 0};
    const int by[] = {-1, -3, -1, 2};
    for (int i = 0; i < 4; ++i) {
        ellipse(c, x + bx[i], y + by[i], 4.4, 3.6, rgb(0xC9C2B0));
        ellipse(c, x + bx[i], y + by[i] - 0.4, 3.8, 3.0, rgb(0xF7F3E8));
        rect(c, x + bx[i] - 1, y + by[i] - 4, x + bx[i] + 1, y + by[i] - 3, rgb(0xE8E0CC));
        // 包子褶。
        line(c, x + bx[i], y + by[i] - 3, x + bx[i] - 2, y + by[i], fade(rgb(0xC9BEA4), 180), 1);
        line(c, x + bx[i], y + by[i] - 3, x + bx[i] + 2, y + by[i], fade(rgb(0xC9BEA4), 180), 1);
    }
    // 蒸汽。
    for (int k = 0; k < 4; ++k) {
        int sx = x - 9 + k * 6;
        for (int dy = 0; dy < 26; ++dy) {
            int px = sx + int(std::lround(3.2 * std::sin((dy + k * 7) * 0.24)));
            int py = y - 6 - dy;
            int alpha = 110 - dy * 3;
            if (alpha > 12) {
                ellipse(c, px, py, 3.2 - dy * 0.05, 2.4, fade(rgb(0xF4F2EC), alpha));
            }
        }
    }
}

inline void drawMugProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    // 搪瓷缸：白底蓝边，磕掉一小块瓷。
    frameRect(c, x - 6, y - 6, x + 6, y + 6, p.line, 1);
    rect(c, x - 5, y - 5, x + 5, y + 5, rgb(0xF2EFE6));
    rect(c, x - 5, y - 5, x + 5, y - 4, rgb(0x3E5878));
    rect(c, x - 5, y + 4, x + 5, y + 5, rgb(0x3E5878));
    rect(c, x - 5, y - 4, x - 4, y + 4, rgb(0xD8D4C8));
    // 把手。
    ellipse(c, x + 7, y + 0.5, 3.2, 3.6, p.line);
    ellipse(c, x + 7, y + 0.5, 2.0, 2.4, rgb(0xE8E4D8));
    ellipse(c, x + 7, y + 0.5, 1.0, 1.4, RGBA{0, 0, 0, 0});
    // 掉瓷。
    P(c, {{x - 3, y + 1}, {x - 1, y + 1}, {x - 1, y + 3}, {x - 3, y + 2}}, rgb(0x6E5A48));
    line(c, x - 2, y - 2, x + 2, y - 2, rgb(0xFFFFFF), 1);
}

inline void drawHardHatProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    // 黄色安全帽，被左手拎在身侧。
    ellipse(c, x, y, 12.5, 8.6, p.line);
    ellipse(c, x, y - 0.5, 11.5, 7.6, rgb(0xD8B23C));
    ellipse(c, x, y - 2, 8.6, 5.4, rgb(0xE8C858));
    // 帽檐。
    P(c, {{x - 14, y + 4}, {x + 14, y + 4}, {x + 11, y + 8}, {x - 11, y + 8}}, p.line);
    P(c, {{x - 12, y + 4}, {x + 12, y + 4}, {x + 10, y + 7}, {x - 10, y + 7}}, rgb(0xC9A232));
    // 顶部加强筋与高光。
    line(c, x - 5, y - 7, x, y - 9, rgb(0xF4DE86), 2);
    line(c, x, y - 9, x + 5, y - 7, rgb(0xF4DE86), 2);
    line(c, x - 8, y - 2, x - 4, y - 5, fade(rgb(0xFFFFFF), 180), 2);
    // 帽侧的小标。
    rect(c, x + 4, y - 1, x + 7, y + 2, rgb(0x8A6A22));
    // 旧划痕。
    speckle(c, x - 9, y - 5, x + 9, y + 3, rgb(0xA07E2A), 55, 1102);
}

inline void drawFolderProp(Canvas& c, const Character& ch, int x, int y) {
    const Pal& p = ch.pal;
    // 借来的深色文件夹，夹在左手。
    P(c, {{x - 7, y - 8}, {x + 6, y - 9}, {x + 8, y + 11}, {x - 5, y + 12}}, p.line);
    P(c, {{x - 6, y - 7}, {x + 5, y - 8}, {x + 7, y + 10}, {x - 4, y + 11}}, rgb(0x34425A));
    P(c, {{x + 2, y - 7}, {x + 5, y - 8}, {x + 7, y + 10}, {x + 3, y + 11}}, rgb(0x263246));
    line(c, x - 5, y - 6, x + 4, y - 7, rgb(0x5A6C88), 1);
    rect(c, x - 1, y - 2, x + 3, y + 1, p.trim);
    rect(c, x, y - 1, x + 2, y, p.trimSh);
    // 纸页露出一角。
    P(c, {{x - 6, y - 8}, {x - 1, y - 10}, {x - 1, y - 8}, {x - 5, y - 6}}, rgb(0xF2EDDC));
}

// 把道具画在手边。mode 决定道具挂在哪里。
inline void drawPropsFront(Canvas& c, const Character& ch, const Mood& m, Expr e) {
    const Body& b = ch.body;
    int fxR = 0, fyR = 0, fxL = 0, fyL = 0;
    // 手的位置与 drawArmFront 保持一致（重复计算，避免把道具画到空处）。
    int sx, sy, ex, ey, wx, wy, hx, hy;
    int modeR = m.armR >= 0 ? m.armR : ch.armR;
    int modeL = m.armL >= 0 ? m.armL : ch.armL;
    if (ch.propR != PROP_NONE) {
        armTarget(c, ch, -1, modeR, sx, sy, ex, ey, wx, wy, hx, hy);
        fxR = hx; fyR = hy + m.shoulderDy;
    }
    if (ch.propL != PROP_NONE) {
        armTarget(c, ch, +1, modeL, sx, sy, ex, ey, wx, wy, hx, hy);
        fxL = hx; fyL = hy + m.shoulderDy;
    }
    (void)e;
    // 左手道具（观者右）。
    switch (ch.propL) {
        case PROP_BOOK:
            drawBookProp(c, ch, fxL - 2, fyL - 4, 15, 21, false);
            // 握书的手指压在封面上。
            ellipse(c, fxL, fyL - 3, 4.2, 3.4, ch.pal.line);
            ellipse(c, fxL, fyL - 3, 3.4, 2.6, ch.pal.skin);
            line(c, fxL - 2, fyL - 4, fxL - 2, fyL - 1, ch.pal.skinSh, 1);
            line(c, fxL + 1, fyL - 4, fxL + 1, fyL - 1, ch.pal.skinSh, 1);
            break;
        case PROP_WRENCH:
            drawWrenchProp(c, ch, fxL + 1, fyL);
            // 握扳手的手。
            ellipse(c, fxL, fyL, 4.6, 4.2, ch.pal.line);
            ellipse(c, fxL, fyL, 3.7, 3.4, ch.pal.skin);
            rect(c, fxL - 2, fyL - 2, fxL + 2, fyL, ch.pal.skinSh);
            break;
        case PROP_MAGNIFIER:
            drawMagnifierProp(c, ch, fxL + 6, fyL - 10);
            ellipse(c, fxL, fyL, 4.6, 4.2, ch.pal.line);
            ellipse(c, fxL, fyL, 3.7, 3.4, ch.pal.skin);
            break;
        case PROP_THERMOS:
            drawThermosProp(c, ch, fxL + 1, fyL + 2);
            ellipse(c, fxL, fyL, 4.8, 4.6, ch.pal.line);
            ellipse(c, fxL, fyL, 4.0, 3.8, ch.pal.skin);
            line(c, fxL - 3, fyL - 1, fxL + 3, fyL - 1, ch.pal.skinSh, 2);
            break;
        case PROP_STEAMER:
            drawSteamerProp(c, ch, fxL - 6, fyL + 2);
            // 托着蒸笼的手。
            ellipse(c, fxL - 4, fyL + 2, 4.6, 4.0, ch.pal.line);
            ellipse(c, fxL - 4, fyL + 2, 3.8, 3.2, ch.pal.skin);
            break;
        case PROP_HARDHAT:
            drawHardHatProp(c, ch, fxL + 3, fyL + 2);
            ellipse(c, fxL, fyL, 4.6, 4.2, ch.pal.line);
            ellipse(c, fxL, fyL, 3.7, 3.4, ch.pal.skin);
            line(c, fxL - 3, fyL - 1, fxL + 2, fyL - 2, ch.pal.skinSh, 2);
            break;
        case PROP_FOLDER:
            drawFolderProp(c, ch, fxL + 1, fyL + 2);
            ellipse(c, fxL, fyL, 4.8, 4.4, ch.pal.line);
            ellipse(c, fxL, fyL, 3.9, 3.5, ch.pal.skin);
            break;
        default:
            break;
    }
    // 右手道具（观者左）。
    switch (ch.propR) {
        case PROP_BOOK:
            drawBookProp(c, ch, fxR + 1, fyR - 3, 15, 21, true);
            ellipse(c, fxR, fyR - 2, 4.2, 3.4, ch.pal.line);
            ellipse(c, fxR, fyR - 2, 3.4, 2.6, ch.pal.skin);
            line(c, fxR - 2, fyR - 3, fxR - 2, fyR, ch.pal.skinSh, 1);
            break;
        case PROP_MUG:
            drawMugProp(c, ch, fxR - 1, fyR + 4);
            ellipse(c, fxR, fyR, 4.8, 4.4, ch.pal.line);
            ellipse(c, fxR, fyR, 4.0, 3.6, ch.pal.skin);
            line(c, fxR - 3, fyR - 2, fxR + 2, fyR - 2, ch.pal.skinSh, 1);
            break;
        default:
            break;
    }
}
