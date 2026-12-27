// 11 无面工人群像。蓝灰工装、安全帽或工牌、无五官；保留发型、耳朵、脖子、手与工牌。
// 三个变体：11A 青年（灵活用工）、11B 中年（旧工装、手拎安全帽）、11C 老年（搪瓷缸、微驼）。
// 无面不是恐怖化，是日常的空白；听到名字、被叫出名字时，脸会慢慢回来。
#pragma once

#include "oldname_character.h"

inline Character make_faceless_base(Expr e) {
    Character ch;
    ch.blankFace = true;
    ch.faceReturn = (e == E_FAINT) ? 1 : (e == E_RETURN ? 2 : 0);
    ch.pal.line = rgb(0x24222C);
    ch.pal.skin = rgb(0xEDC8A8); ch.pal.skinSh = rgb(0xD4AA8A); ch.pal.skinHi = rgb(0xFBE2CC); ch.pal.blush = rgb(0xDB9382);
    ch.pal.brow = rgb(0x3A3430); ch.pal.iris = rgb(0x5A4A38); ch.pal.irisHi = rgb(0x8E7650); ch.pal.sclera = rgb(0xFBF6EC);
    ch.pal.outfit = rgb(0x4E6278); ch.pal.outfitSh = rgb(0x36485C); ch.pal.outfitHi = rgb(0x6C829A);
    ch.pal.inner = rgb(0xB8BEC4); ch.pal.innerSh = rgb(0x939AA2);
    ch.pal.pants = rgb(0x2E3A4A); ch.pal.pantsSh = rgb(0x1E2836);
    ch.pal.shoe = rgb(0x2A2828); ch.pal.shoeSh = rgb(0x181616);
    ch.pal.trim = rgb(0xB8A56E);
    ch.pal.mouth = rgb(0x7A4640);

    ch.body.cx = 64;
    ch.body.headCy = 40;
    ch.body.faceRx = 12; ch.body.faceRy = 14;
    ch.body.neckW = 9;
    ch.body.shoulderY = 61;
    ch.body.shoulderHalf = 21;
    ch.body.waistY = 90; ch.body.waistHalf = 14;
    ch.body.hipY = 99; ch.body.hipHalf = 16;
    ch.body.hemY = 105;
    ch.body.footY = 152;
    ch.body.legHalf = 6; ch.body.legGap = 1;
    ch.body.armW = 8; ch.body.handY = 110;

    ch.face.shape = FACE_OVAL;
    ch.face.eyeW = 8; ch.face.eyeH = 8; ch.face.eyeGap = 6; ch.face.eyeY = 1;
    ch.face.browThick = 2;
    ch.face.mouthW = 8;
    ch.face.baseBlush = 1;

    ch.outfit = OUT_WORKER_BLUE;
    ch.idBadge = true;
    ch.lanyard = true;
    ch.armR = ARM_DOWN;
    ch.armL = ARM_DOWN;
    return ch;
}

inline Character make_faceless_young(Expr e) {
    Character ch = make_faceless_base(e);
    ch.hair = HAIR_WORKER_SHORT;
    ch.pal.hair = rgb(0x2A2A32); ch.pal.hairSh = rgb(0x191920); ch.pal.hairHi = rgb(0x4A5060);
    return ch;
}

inline Character make_faceless_mid(Expr e) {
    Character ch = make_faceless_base(e);
    ch.hair = HAIR_WORKER_MID;
    ch.pal.hair = rgb(0x4A463E); ch.pal.hairSh = rgb(0x2E2C26); ch.pal.hairHi = rgb(0x7A7468);
    ch.pal.outfit = rgb(0x5A6470); ch.pal.outfitSh = rgb(0x3E4650); ch.pal.outfitHi = rgb(0x7A8490);
    ch.pal.inner = rgb(0xA8AEB4); ch.pal.innerSh = rgb(0x848A90);
    ch.pal.pants = rgb(0x33383E); ch.pal.pantsSh = rgb(0x22262A);
    ch.body.headCy = 41;
    ch.body.faceRx = 13;
    ch.body.shoulderY = 62;
    ch.body.shoulderHalf = 25;
    ch.body.waistY = 91; ch.body.waistHalf = 17;
    ch.body.hipY = 100; ch.body.hipHalf = 19;
    ch.body.hemY = 106;
    ch.body.footY = 152;
    ch.body.legHalf = 7; ch.body.legGap = 2;
    ch.body.armW = 9; ch.body.handY = 110;
    ch.body.neckW = 10;
    ch.armL = ARM_DOWN;
    ch.propL = PROP_HARDHAT;
    return ch;
}

inline Character make_faceless_old(Expr e) {
    Character ch = make_faceless_base(e);
    ch.hair = HAIR_WORKER_OLD;
    ch.pal.hair = rgb(0xD8D4C8); ch.pal.hairSh = rgb(0xA8A49A); ch.pal.hairHi = rgb(0xF4F2EC);
    ch.pal.brow = rgb(0xB8B4A8);
    ch.pal.skin = rgb(0xDDB698); ch.pal.skinSh = rgb(0xC49C7E); ch.pal.skinHi = rgb(0xF0D4B8);
    ch.pal.outfit = rgb(0x4A5868); ch.pal.outfitSh = rgb(0x343E4A); ch.pal.outfitHi = rgb(0x667684);
    ch.pal.inner = rgb(0x9AA0A6); ch.pal.innerSh = rgb(0x787E84);
    ch.pal.pants = rgb(0x3A3E44); ch.pal.pantsSh = rgb(0x262A2E);
    ch.body.headCy = 45;
    ch.body.faceRx = 12; ch.body.faceRy = 14;
    ch.body.shoulderY = 64;
    ch.body.shoulderHalf = 20;
    ch.body.waistY = 92; ch.body.waistHalf = 13;
    ch.body.hipY = 100; ch.body.hipHalf = 15;
    ch.body.hemY = 107;
    ch.body.footY = 150;
    ch.body.legHalf = 5; ch.body.legGap = 1;
    ch.body.armW = 7; ch.body.handY = 108;
    ch.body.neckW = 8;
    ch.body.stoop = true;
    ch.face.shape = FACE_GAUNT;
    ch.armR = ARM_DOWN;
    ch.propR = PROP_MUG;
    return ch;
}

// 11 没有可对白的表情；这里是无面状态与“脸回来”的过渡。
inline const ExprEntry kFacelessExprs[] = {
    {"无面", E_FACELESS}, {"低头", E_FACELESS_LOW}, {"听到名字", E_FAINT}, {"抬头", E_FACELESS_UP}, {"名字回来", E_RETURN},
};

inline CharDef def_11A() { return CharDef{"11A", "11", "无面工人", "青年", true, E_FACELESS, kFacelessExprs, 5, make_faceless_young, "青年变体：灵活用工工牌、蓝灰工装、无五官；保留短发、耳朵、脖子、手"}; }
inline CharDef def_11B() { return CharDef{"11B", "11", "无面工人", "中年", true, E_FACELESS, kFacelessExprs, 5, make_faceless_mid, "中年变体：旧工装、手拎黄色安全帽、工牌；体格更厚"}; }
inline CharDef def_11C() { return CharDef{"11C", "11", "无面工人", "老年", true, E_FACELESS, kFacelessExprs, 5, make_faceless_old, "老年变体：灰白短发、微驼、搪瓷缸、工牌；不恐怖化"}; }
