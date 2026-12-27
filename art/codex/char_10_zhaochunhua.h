// 10 赵春华。发髻、花衬衫、米色围裙、袖套、手上粉面；端蒸笼，眉眼利落，骂人也有精神，不画成苦情母亲。
#pragma once

#include "oldname_character.h"

inline Character make_zhaochunhua(Expr e) {
    (void)e;
    Character ch;
    ch.pal.line = rgb(0x2C2224);
    ch.pal.skin = rgb(0xEDC4A2); ch.pal.skinSh = rgb(0xD3A27E); ch.pal.skinHi = rgb(0xFADFC6); ch.pal.blush = rgb(0xDE9384);
    ch.pal.hair = rgb(0x4E3B2E); ch.pal.hairSh = rgb(0x33251C); ch.pal.hairHi = rgb(0x8A6B50);
    ch.pal.brow = rgb(0x3A2A20); ch.pal.iris = rgb(0x5A402C); ch.pal.irisHi = rgb(0x96704A); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0xA8564E); ch.pal.outfitSh = rgb(0x7E3B36); ch.pal.outfitHi = rgb(0xC97A6C);
    ch.pal.inner = rgb(0xF2EDE0); ch.pal.innerSh = rgb(0xD2CAB8);
    ch.pal.pants = rgb(0x4A3E36); ch.pal.pantsSh = rgb(0x332A24);
    ch.pal.shoe = rgb(0x3A2E26); ch.pal.shoeSh = rgb(0x241C16);
    ch.pal.accent = rgb(0xC2413B); ch.pal.accentSh = rgb(0x8E2A26);
    ch.pal.trim = rgb(0xD9A441);
    ch.pal.mouth = rgb(0x7E3E3A);

    ch.body.cx = 64;
    ch.body.headCy = 44;
    ch.body.faceRx = 13; ch.body.faceRy = 14;
    ch.body.neckW = 9;
    ch.body.shoulderY = 63;
    ch.body.shoulderHalf = 21;
    ch.body.waistY = 92; ch.body.waistHalf = 15;
    ch.body.hipY = 101; ch.body.hipHalf = 17;
    ch.body.hemY = 107;
    ch.body.footY = 150;
    ch.body.legHalf = 6; ch.body.legGap = 1;
    ch.body.armW = 8; ch.body.handY = 108;

    ch.face.shape = FACE_ROUND;
    ch.face.eyeW = 8; ch.face.eyeH = 8; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.eyeStyle = 0;
    ch.face.browThick = 2;
    ch.face.female = true;
    ch.face.smileLines = true;
    ch.face.flour = true;
    ch.face.mouthW = 8;
    ch.face.baseBlush = 1;

    ch.hair = HAIR_BUN;
    ch.outfit = OUT_BLOUSE_APRON;
    ch.flourHands = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_HOLD;
    ch.propL = PROP_STEAMER;
    return ch;
}

inline const ExprEntry kZhaoExprs[] = {
    {"笑", E_LAUGH}, {"平静", E_CALM}, {"泼辣", E_SASS}, {"担心", E_WORRIED}, {"坚定", E_DETERMINED}, {"疲惫", E_TIRED},
};

inline CharDef def_10() {
    return CharDef{"10", "10", "赵春华", "", true, E_CALM, kZhaoExprs, 6, make_zhaochunhua,
                   "发髻、花衬衫、围裙、袖套、粉面、蒸笼；泼辣时一手叉腰、声音拔高；不苦情"};
}
