// 08 柯茨。灰白微卷发、圆框眼镜、粗花呢外套、旧围巾、圆脸笑纹；抱书、拎保温杯，像愿意听人说话的长辈。
#pragma once

#include "oldname_character.h"

inline Character make_keci(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x2A2426);
    ch.pal.skin = rgb(0xF0CDB2); ch.pal.skinSh = rgb(0xD8A98E); ch.pal.skinHi = rgb(0xFBE4D0); ch.pal.blush = rgb(0xE29A8C);
    ch.pal.hair = rgb(0xC9C9C2); ch.pal.hairSh = rgb(0x94948C); ch.pal.hairHi = rgb(0xF4F2EA);
    ch.pal.brow = rgb(0x8E8A80); ch.pal.iris = rgb(0x6A5848); ch.pal.irisHi = rgb(0xA88E6E); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x7A6848); ch.pal.outfitSh = rgb(0x5A4C32); ch.pal.outfitHi = rgb(0x9C8A66);
    ch.pal.inner = rgb(0xEFE6D2); ch.pal.innerSh = rgb(0xCFC4AA);
    ch.pal.pants = rgb(0x5A4E3E); ch.pal.pantsSh = rgb(0x40372A);
    ch.pal.shoe = rgb(0x3A2E24); ch.pal.shoeSh = rgb(0x241C16);
    ch.pal.accent = rgb(0x8A7A96); ch.pal.accentSh = rgb(0x5E5270);
    ch.pal.trim = rgb(0xC9B078); ch.pal.trimSh = rgb(0x8E7A4A);
    ch.pal.propA = rgb(0x3E4E66); ch.pal.propASh = rgb(0x2A364A);
    ch.pal.propB = rgb(0xC4CCD2); ch.pal.propBSh = rgb(0x8A959E);
    ch.pal.mouth = rgb(0x7E4440);

    ch.body.cx = 64;
    ch.body.headCy = 42;
    ch.body.faceRx = 14; ch.body.faceRy = 14;
    ch.body.neckW = 9;
    ch.body.shoulderY = 63;
    ch.body.shoulderHalf = 23;
    ch.body.waistY = 92; ch.body.waistHalf = 16;
    ch.body.hipY = 101; ch.body.hipHalf = 18;
    ch.body.hemY = 107;
    ch.body.footY = 150;
    ch.body.legHalf = 6; ch.body.legGap = 1;
    ch.body.armW = 8; ch.body.handY = 108;

    ch.face.shape = FACE_ROUND;
    ch.face.eyeW = 8; ch.face.eyeH = 8; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 0;
    ch.face.browThick = 3;
    ch.face.glassesRound = true;
    ch.face.smileLines = true;
    ch.face.mouthW = 9;
    ch.face.baseBlush = 1;

    ch.hair = HAIR_GREY_WAVY;
    ch.outfit = OUT_TWEED_SCARF;
    ch.scarf = true;
    ch.armR = ARM_HOLD;
    ch.propR = PROP_BOOK;
    ch.armL = ARM_DOWN;
    ch.propL = PROP_THERMOS;
    return ch;
}

inline const ExprEntry kKeExprs[] = {
    {"平静", E_CALM}, {"微笑", E_SMILE}, {"严肃", E_STERN}, {"疲惫", E_TIRED}, {"无奈", E_HELPLESS}, {"尴尬", E_AWKWARD},
};

inline CharDef def_08() {
    return CharDef{"08", "08", "柯茨", "", true, E_CALM, kKeExprs, 6, make_keci,
                   "58 岁；灰白卷发、圆框眼镜、粗花呢、灰紫围巾、抱书拎保温杯；可亲比阴险更有效"};
}
