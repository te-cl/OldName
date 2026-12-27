// 03 白露（B）。高挑御姐、黑蓝长发、凤眼、嘴角小痣；深蓝西装扣到最上、红丝巾、细表；清冷干净，不暴露。
#pragma once

#include "oldname_character.h"

inline Character make_bailu(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x241E2E);
    ch.pal.skin = rgb(0xF4D4BE); ch.pal.skinSh = rgb(0xDDAD98); ch.pal.skinHi = rgb(0xFDE8D6); ch.pal.blush = rgb(0xE8968E);
    ch.pal.hair = rgb(0x1F2740); ch.pal.hairSh = rgb(0x121929); ch.pal.hairHi = rgb(0x5C7AB0);
    ch.pal.brow = rgb(0x262838); ch.pal.iris = rgb(0x6E8FBF); ch.pal.irisHi = rgb(0xA8C6E8); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x26344E); ch.pal.outfitSh = rgb(0x182338); ch.pal.outfitHi = rgb(0x3E5276);
    ch.pal.inner = rgb(0xF4EFE2); ch.pal.innerSh = rgb(0xD4CCBA);
    ch.pal.pants = rgb(0x243048); ch.pal.pantsSh = rgb(0x171F30);
    ch.pal.shoe = rgb(0x1F1C20); ch.pal.shoeSh = rgb(0x121014);
    ch.pal.accent = rgb(0xA8393A); ch.pal.accentSh = rgb(0x7A2328);
    ch.pal.trim = rgb(0xD9B868);
    ch.pal.mouth = rgb(0x8A4444);

    ch.body.cx = 64;
    ch.body.headCy = 39;
    ch.body.faceRx = 12; ch.body.faceRy = 14;
    ch.body.neckW = 8;
    ch.body.shoulderY = 61;
    ch.body.shoulderHalf = 21;
    ch.body.waistY = 89; ch.body.waistHalf = 12;
    ch.body.hipY = 99; ch.body.hipHalf = 15;
    ch.body.hemY = 105;
    ch.body.footY = 154;
    ch.body.legHalf = 5; ch.body.legGap = 1;
    ch.body.armW = 7; ch.body.handY = 111;

    ch.face.shape = FACE_OVAL;
    ch.face.eyeW = 9; ch.face.eyeH = 7; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 1;  // 凤眼：眼尾上挑
    ch.face.browThick = 2;
    ch.face.female = true;
    ch.face.mole = true;
    ch.face.mouthW = 7;

    ch.hair = HAIR_LONG_STRAIGHT;
    ch.outfit = OUT_NAVY_SUIT;
    ch.scarf = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_DOWN;
    return ch;
}

inline const ExprEntry kBaiExprs[] = {
    {"平静", E_CALM}, {"微笑", E_SMILE}, {"冷淡", E_COLD}, {"不悦", E_DISPLEASED},
    {"惊讶", E_SURPRISED}, {"疲惫", E_TIRED}, {"悲伤", E_SAD}, {"坚定", E_DETERMINED},
};

inline CharDef def_03() {
    return CharDef{"03", "03", "白露", "", true, E_CALM, kBaiExprs, 8, make_bailu,
                   "今天线：深蓝西装、红丝巾、细表、黑蓝长发；校服版把 outfit 改为 OUT_SCHOOL_UNIFORM、去掉红丝巾与细表"};
}
