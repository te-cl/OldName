// 05 夏屿（D）。高个宽肩、短黑硬发、眉骨旧疤；右手小指缺一截，蓝工装卷袖，左手扳手，工牌。
#pragma once

#include "oldname_character.h"

inline Character make_xiayu(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x22202A);
    ch.pal.skin = rgb(0xE8C0A2); ch.pal.skinSh = rgb(0xCFA184); ch.pal.skinHi = rgb(0xF8DEC6); ch.pal.blush = rgb(0xD98A7A);
    ch.pal.hair = rgb(0x24252C); ch.pal.hairSh = rgb(0x15161C); ch.pal.hairHi = rgb(0x4A5368);
    ch.pal.brow = rgb(0x1E1E24); ch.pal.iris = rgb(0x4A4E44); ch.pal.irisHi = rgb(0x8A8A6A); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x3E5E86); ch.pal.outfitSh = rgb(0x2B4363); ch.pal.outfitHi = rgb(0x5E82AC);
    ch.pal.inner = rgb(0x9A9CA0); ch.pal.innerSh = rgb(0x777A80);
    ch.pal.pants = rgb(0x2E3A4C); ch.pal.pantsSh = rgb(0x1E2836);
    ch.pal.shoe = rgb(0x2A2622); ch.pal.shoeSh = rgb(0x181512);
    ch.pal.trim = rgb(0xC9A441);
    ch.pal.mouth = rgb(0x743A36);

    ch.body.cx = 64;
    ch.body.headCy = 40;
    ch.body.faceRx = 13; ch.body.faceRy = 14;
    ch.body.neckW = 10;
    ch.body.shoulderY = 60;
    ch.body.shoulderHalf = 26;
    ch.body.waistY = 89; ch.body.waistHalf = 16;
    ch.body.hipY = 99; ch.body.hipHalf = 18;
    ch.body.hemY = 105;
    ch.body.footY = 155;
    ch.body.legHalf = 7; ch.body.legGap = 2;
    ch.body.armW = 9; ch.body.handY = 111;

    ch.face.shape = FACE_ANGULAR;
    ch.face.eyeW = 8; ch.face.eyeH = 8; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 2;
    ch.face.browThick = 3;
    ch.face.scarBrow = true;
    ch.face.stubble = true;
    ch.face.mouthW = 9;

    ch.hair = HAIR_SHORT_SPIKY;
    ch.outfit = OUT_WORK_BLUE;
    ch.rolledSleeves = true;
    ch.openFront = true;
    ch.idBadge = true;
    ch.lanyard = true;
    ch.armR = ARM_SIDE;   // 摊开右手，露出缺了一截的小指
    ch.armL = ARM_DOWN;
    ch.propL = PROP_WRENCH;
    return ch;
}

inline const ExprEntry kXiaYuExprs[] = {
    {"平静", E_CALM}, {"笑", E_SMILE}, {"认真", E_SERIOUS}, {"疲惫", E_TIRED},
    {"愤怒", E_RAGE}, {"受伤", E_HURT}, {"坚定", E_DETERMINED},
};

inline CharDef def_05() {
    return CharDef{"05", "05", "夏屿", "", true, E_CALM, kXiaYuExprs, 7, make_xiayu,
                   "右手小指缺一截，不画血腥；左手扳手、蓝工装、工牌、眉骨旧疤；侧视与手势见 README"};
}
