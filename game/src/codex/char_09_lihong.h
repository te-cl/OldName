// 09 厉鸿。宽肩、短硬发、深色立领外套、红袖标、改制旧国徽章（拳头与麦穗）；红底舞台、露白牙、笑时带煽动性。
#pragma once

#include "oldname_character.h"

inline Character make_lihong(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x1E1A1E);
    ch.pal.skin = rgb(0xE8BE9A); ch.pal.skinSh = rgb(0xCE9F7C); ch.pal.skinHi = rgb(0xF8DCC0); ch.pal.blush = rgb(0xD98A72);
    ch.pal.hair = rgb(0x2E2A28); ch.pal.hairSh = rgb(0x1C1917); ch.pal.hairHi = rgb(0x5C5148);
    ch.pal.brow = rgb(0x221E1C); ch.pal.iris = rgb(0x4A3E30); ch.pal.irisHi = rgb(0x8A7250); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x34383A); ch.pal.outfitSh = rgb(0x222628); ch.pal.outfitHi = rgb(0x52585A);
    ch.pal.inner = rgb(0xD8D0C0); ch.pal.innerSh = rgb(0xB0A898);
    ch.pal.pants = rgb(0x2A2C2E); ch.pal.pantsSh = rgb(0x1A1C1E);
    ch.pal.shoe = rgb(0x1E1C1A); ch.pal.shoeSh = rgb(0x101010);
    ch.pal.accent = rgb(0xC0352F); ch.pal.accentSh = rgb(0x8E2420);
    ch.pal.trim = rgb(0xD9A441); ch.pal.trimSh = rgb(0x9C7026);
    ch.pal.mouth = rgb(0x6A2C2A); ch.pal.teeth = rgb(0xFFFBF0);

    ch.body.cx = 64;
    ch.body.headCy = 41;
    ch.body.faceRx = 14; ch.body.faceRy = 15;
    ch.body.neckW = 11;
    ch.body.shoulderY = 61;
    ch.body.shoulderHalf = 26;
    ch.body.waistY = 91; ch.body.waistHalf = 18;
    ch.body.hipY = 101; ch.body.hipHalf = 19;
    ch.body.hemY = 107;
    ch.body.footY = 153;
    ch.body.legHalf = 7; ch.body.legGap = 2;
    ch.body.armW = 9; ch.body.handY = 110;

    ch.face.shape = FACE_ANGULAR;
    ch.face.eyeW = 8; ch.face.eyeH = 8; ch.face.eyeGap = 7; ch.face.eyeY = 1;
    ch.face.eyeStyle = 2;
    ch.face.browThick = 3;
    ch.face.bigTeeth = true;
    ch.face.stubble = true;
    ch.face.mouthW = 10;

    ch.hair = HAIR_HARD_CROP;
    ch.outfit = OUT_STAND_COLLAR;
    ch.backdrop = BG_RED_STAGE;
    ch.armband = true;
    ch.chestRoundBadge = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_DOWN;
    return ch;
}

// 前五个是 data/characters.json 里的表情；平静为补充中立，用于三视图与过渡，不参与对白。
inline const ExprEntry kLiExprs[] = {
    {"笑", E_GRIN}, {"激昂", E_PASSIONATE}, {"愤怒", E_RAGE}, {"冷笑", E_SMIRK}, {"狼狈", E_DEFEATED}, {"平静", E_CALM},
};

inline CharDef def_09() {
    return CharDef{"09", "09", "厉鸿", "", true, E_CALM, kLiExprs, 6, make_lihong,
                   "红底舞台、立领外套、红袖标、拳头与麦穗旧国徽章；笑露白牙；狼狈时湿发、汗、塌肩；平静为补充表情"};
}
