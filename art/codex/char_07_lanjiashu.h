// 07 蓝嘉树。银灰短发、深蓝定制西装、金色对勾领针；07A 正常（过分光滑的假面感）、07B 扭曲（脸折叠、笑容错位、牙齿层叠）。
#pragma once

#include "oldname_character.h"

inline Character make_lanjiashu_common(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x201C2A);
    ch.pal.skin = rgb(0xF2D2BC); ch.pal.skinSh = rgb(0xDAB09A); ch.pal.skinHi = rgb(0xFDEBDC); ch.pal.blush = rgb(0xE09A90);
    ch.pal.hair = rgb(0xCFD3D9); ch.pal.hairSh = rgb(0x9AA0AC); ch.pal.hairHi = rgb(0xF4F6F8);
    ch.pal.brow = rgb(0x8A909C); ch.pal.iris = rgb(0x5A6A82); ch.pal.irisHi = rgb(0x94A8C0); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x1F2E4C); ch.pal.outfitSh = rgb(0x121D34); ch.pal.outfitHi = rgb(0x3A4E78);
    ch.pal.inner = rgb(0xF6F2E8); ch.pal.innerSh = rgb(0xD8D0BE);
    ch.pal.pants = rgb(0x1B2840); ch.pal.pantsSh = rgb(0x101A2E);
    ch.pal.accent = rgb(0x243A5E); ch.pal.accentSh = rgb(0x162740);
    ch.pal.shoe = rgb(0x16161A); ch.pal.shoeSh = rgb(0x0C0C10);
    ch.pal.trim = rgb(0xE0B24C); ch.pal.trimSh = rgb(0x9C7A2E);
    ch.pal.mouth = rgb(0x824444);

    ch.body.cx = 64;
    ch.body.headCy = 40;
    ch.body.faceRx = 13; ch.body.faceRy = 14;
    ch.body.neckW = 9;
    ch.body.shoulderY = 61;
    ch.body.shoulderHalf = 23;
    ch.body.waistY = 90; ch.body.waistHalf = 14;
    ch.body.hipY = 100; ch.body.hipHalf = 16;
    ch.body.hemY = 107;
    ch.body.footY = 153;
    ch.body.legHalf = 6; ch.body.legGap = 1;
    ch.body.armW = 8; ch.body.handY = 110;

    ch.face.shape = FACE_OVAL;
    ch.face.eyeW = 8; ch.face.eyeH = 7; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 3;
    ch.face.browThick = 2;
    ch.face.smooth = true;
    ch.face.smileLines = true;
    ch.face.mouthW = 8;

    ch.hair = HAIR_SILVER_SWEPT;
    ch.outfit = OUT_NAVY_BESPOKE;
    ch.lapelCheck = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_DOWN;
    return ch;
}

inline Character make_lanjiashu_normal(Expr e) {
    return make_lanjiashu_common(e);
}

inline Character make_lanjiashu_twisted(Expr e) {
    Character ch = make_lanjiashu_common(e);
    ch.twistedFace = true;
    ch.hunch = 1;
    ch.body.stoop = true;
    return ch;
}

inline const ExprEntry kLanNormalExprs[] = {
    {"微笑", E_SMILE}, {"平静", E_CALM}, {"冷淡", E_COLD}, {"不悦", E_DISPLEASED}, {"愤怒", E_ANGRY},
};
inline const ExprEntry kLanTwistedExprs[] = {
    {"扭曲", E_TWISTED}, {"愤怒", E_ANGRY},
};

inline CharDef def_07A() {
    return CharDef{"07A", "07", "蓝嘉树", "正常", true, E_SMILE, kLanNormalExprs, 5, make_lanjiashu_normal,
                   "60 岁；银灰短发、深蓝定制西装、金色对勾领针；公开笑容温和，皮肤过分光滑，像慈祥校长"};
}
inline CharDef def_07B() {
    return CharDef{"07B", "07", "蓝嘉树", "扭曲", true, E_TWISTED, kLanTwistedExprs, 2, make_lanjiashu_twisted,
                   "脸侧折叠拉长、眼睛变窄、嘴角裂得过宽、牙齿层叠；不画成怪物或丑角"};
}
