// 06 秦守业（老秦）。瘦、背微驼；白发像旧棉絮，左眼白翳；深蓝旧工装、怀表、放大镜、指甲缝有墨。
#pragma once

#include "oldname_character.h"

inline Character make_qinshouye(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x2A2226);
    ch.pal.skin = rgb(0xDDB89A); ch.pal.skinSh = rgb(0xC39A7C); ch.pal.skinHi = rgb(0xF0D4B8); ch.pal.blush = rgb(0xC98A7A);
    ch.pal.hair = rgb(0xE8E4DA); ch.pal.hairSh = rgb(0xB9B3A6); ch.pal.hairHi = rgb(0xFFFFFF);
    ch.pal.brow = rgb(0xD8D4C8); ch.pal.iris = rgb(0x5A5040); ch.pal.irisHi = rgb(0x8A7A5A); ch.pal.sclera = rgb(0xF6F0E2);
    ch.pal.outfit = rgb(0x2E3B52); ch.pal.outfitSh = rgb(0x1E2838); ch.pal.outfitHi = rgb(0x465A78);
    ch.pal.inner = rgb(0x8A8478); ch.pal.innerSh = rgb(0x6A655C);
    ch.pal.pants = rgb(0x4A4A50); ch.pal.pantsSh = rgb(0x333338);
    ch.pal.shoe = rgb(0x2A2622); ch.pal.shoeSh = rgb(0x181512);
    ch.pal.trim = rgb(0xC9A441);
    ch.pal.propA = rgb(0x7A5636); ch.pal.propASh = rgb(0x503622);
    ch.pal.mouth = rgb(0x7A4640);

    ch.body.cx = 64;
    ch.body.headCy = 46;
    ch.body.faceRx = 12; ch.body.faceRy = 14;
    ch.body.neckW = 8;
    ch.body.shoulderY = 65;
    ch.body.shoulderHalf = 21;
    ch.body.waistY = 92; ch.body.waistHalf = 13;
    ch.body.hipY = 100; ch.body.hipHalf = 15;
    ch.body.hemY = 107;
    ch.body.footY = 151;
    ch.body.legHalf = 5; ch.body.legGap = 1;
    ch.body.armW = 7; ch.body.handY = 108;
    ch.body.stoop = true;

    ch.face.shape = FACE_GAUNT;
    ch.face.eyeW = 8; ch.face.eyeH = 7; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 3;  // 垂眼
    ch.face.browThick = 3;
    ch.face.old = true;
    ch.face.wrinkles = true;
    ch.face.whiteEye = true;  // 左眼白翳
    ch.face.eyeBags = true;
    ch.face.inkFingers = true;
    ch.face.mouthW = 8;

    ch.hair = HAIR_OLD_WISPY;
    ch.outfit = OUT_OLD_WORK_JACKET;
    ch.pocketWatch = true;
    ch.inkRightHand = true;
    ch.inkLeftHand = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_HOLD;
    ch.propL = PROP_MAGNIFIER;
    return ch;
}

inline const ExprEntry kQinExprs[] = {
    {"平静", E_CALM}, {"笑", E_SMILE}, {"严厉", E_STERN}, {"悲伤", E_SAD}, {"坚定", E_DETERMINED}, {"疲惫", E_TIRED},
};

inline CharDef def_06() {
    return CharDef{"06", "06", "秦守业", "", true, E_CALM, kQinExprs, 6, make_qinshouye,
                   "88 岁，背微驼；白发、左眼白翳、旧工装、怀表、放大镜、墨迹手；不画成邋遢"};
}
