// 04 夏栀（C）。小个子、栗色双马尾、圆眼、鼻尖雀斑、栀花发饰、红铅笔耳钉；米白开衫带颜料，围裙口袋插画笔。
#pragma once

#include "oldname_character.h"

inline Character make_xiazhi(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x2E2430);
    ch.pal.skin = rgb(0xF6D2B8); ch.pal.skinSh = rgb(0xE0AE92); ch.pal.skinHi = rgb(0xFDE9D8); ch.pal.blush = rgb(0xF09A90);
    ch.pal.hair = rgb(0xA8643C); ch.pal.hairSh = rgb(0x74401F); ch.pal.hairHi = rgb(0xD99A63);
    ch.pal.brow = rgb(0x5A3420); ch.pal.iris = rgb(0x8A4E2A); ch.pal.irisHi = rgb(0xC98A4E); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0xE8DCC2); ch.pal.outfitSh = rgb(0xBFB08E); ch.pal.outfitHi = rgb(0xFBF3E0);
    ch.pal.inner = rgb(0xF8F2E6); ch.pal.innerSh = rgb(0xD8CFBC);
    ch.pal.pants = rgb(0x3A3A44); ch.pal.pantsSh = rgb(0x25252E);
    ch.pal.accent = rgb(0xC2413B); ch.pal.accentSh = rgb(0x8E2A26);
    ch.pal.shoe = rgb(0x6A4A32); ch.pal.shoeSh = rgb(0x4A3222);
    ch.pal.trim = rgb(0xE8B84B);
    ch.pal.mouth = rgb(0x8A4040);

    ch.body.cx = 64;
    ch.body.headCy = 45;
    ch.body.faceRx = 13; ch.body.faceRy = 14;
    ch.body.neckW = 8;
    ch.body.shoulderY = 64;
    ch.body.shoulderHalf = 18;
    ch.body.waistY = 93; ch.body.waistHalf = 12;
    ch.body.hipY = 101; ch.body.hipHalf = 14;
    ch.body.hemY = 106;
    ch.body.skirt = true; ch.body.skirtY = 113;
    ch.body.footY = 150;
    ch.body.legHalf = 5; ch.body.legGap = 1;
    ch.body.armW = 7; ch.body.handY = 109;

    ch.face.shape = FACE_ROUND;
    ch.face.eyeW = 10; ch.face.eyeH = 10; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 0;
    ch.face.browThick = 2;
    ch.face.female = true;
    ch.face.freckles = true;
    ch.face.gardenia = true;
    ch.face.earringPencil = true;
    ch.face.mouthW = 8;
    ch.face.baseBlush = 1;

    ch.hair = HAIR_BOB_TWINS;
    ch.outfit = OUT_CARDIGAN_APRON;
    ch.inkLeftHand = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_DOWN;
    return ch;
}

inline const ExprEntry kXiaZhiExprs[] = {
    {"笑", E_LAUGH}, {"平静", E_CALM}, {"惊讶", E_SURPRISED}, {"认真", E_SERIOUS}, {"困惑", E_CONFUSED},
    {"生气", E_ANGRY}, {"担心", E_WORRIED}, {"哭", E_CRY}, {"坚定", E_DETERMINED},
};

inline CharDef def_04() {
    return CharDef{"04", "04", "夏栀", "", true, E_CALM, kXiaZhiExprs, 9, make_xiazhi,
                   "今天线：栗色双马尾、栀花发饰、红铅笔耳钉、米白开衫与围裙；短裙过膝，不性化"};
}
