// 02 顾星野（A）。浅棕偏金蓬松短发、圆眼圆脸、小虎牙；米色大号开衫、帆布包旧校徽、旧书、细框眼镜、肩头纸灰。
#pragma once

#include "oldname_character.h"

inline Character make_guxingye(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x2E2630);
    ch.pal.skin = rgb(0xF3CEB2); ch.pal.skinSh = rgb(0xDBAD90); ch.pal.skinHi = rgb(0xFCE6D0); ch.pal.blush = rgb(0xE8998C);
    ch.pal.hair = rgb(0xC99458); ch.pal.hairSh = rgb(0x9A6B3E); ch.pal.hairHi = rgb(0xEBC98B);
    ch.pal.brow = rgb(0x6E4A2C); ch.pal.iris = rgb(0x8A5A2E); ch.pal.irisHi = rgb(0xC98A4E); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0xD8C7A8); ch.pal.outfitSh = rgb(0xB29F7E); ch.pal.outfitHi = rgb(0xEFE3C9);
    ch.pal.inner = rgb(0xF4EFE2); ch.pal.innerSh = rgb(0xD2CAB8);
    ch.pal.pants = rgb(0x3A465C); ch.pal.pantsSh = rgb(0x283244);
    ch.pal.shoe = rgb(0x4A3A2C); ch.pal.shoeSh = rgb(0x2E241A);
    ch.pal.accent = rgb(0x3E5A86); ch.pal.accentSh = rgb(0x2A3E60);
    ch.pal.trim = rgb(0xC9A441);
    ch.pal.propA = rgb(0x7A5A3A); ch.pal.propASh = rgb(0x56402A);
    ch.pal.propB = rgb(0xD8C9A8); ch.pal.propBSh = rgb(0xA89672);
    ch.pal.mouth = rgb(0x7E3E3A);

    ch.body.cx = 64;
    ch.body.headCy = 43;
    ch.body.faceRx = 13; ch.body.faceRy = 14;
    ch.body.neckW = 8;
    ch.body.shoulderY = 62;
    ch.body.shoulderHalf = 20;
    ch.body.waistY = 92; ch.body.waistHalf = 13;
    ch.body.hipY = 100; ch.body.hipHalf = 15;
    ch.body.hemY = 106;
    ch.body.footY = 149;
    ch.body.legHalf = 5; ch.body.legGap = 1;
    ch.body.armW = 8; ch.body.handY = 108;

    ch.face.shape = FACE_ROUND;
    ch.face.eyeW = 9; ch.face.eyeH = 10; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 0;
    ch.face.browThick = 2;
    ch.face.fang = true;
    ch.face.glassesThin = true;
    ch.face.mouthW = 8;
    ch.face.baseBlush = 1;

    ch.hair = HAIR_FLUFFY;
    ch.outfit = OUT_CARDIGAN_STUDENT;
    ch.bag = true;
    ch.shoulderAsh = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_HOLD;
    ch.propL = PROP_BOOK;
    return ch;
}

inline const ExprEntry kGuExprs[] = {
    {"普通", E_NORMAL}, {"平静", E_CALM}, {"笑", E_SMILE}, {"认真", E_SERIOUS}, {"兴奋", E_EXCITED},
    {"担心", E_WORRIED}, {"生气", E_ANGRY}, {"疲惫", E_TIRED}, {"坚定", E_DETERMINED}, {"惊讶", E_SURPRISED},
};

inline CharDef def_02() {
    return CharDef{"02", "02", "顾星野", "", true, E_NORMAL, kGuExprs, 10, make_guxingye,
                   "今天线：细框眼镜、肩上纸灰、大号米色开衫、帆布包旧校徽、抱旧书；去掉眼镜与纸灰即成学生线"};
}
