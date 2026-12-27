// 01 周既白（主角，“我”）。六种状态：学生、今天、工人、创业者、革命者、无面、扭曲。
// 黑短发、刘海略长、眉眼干净；学生与今天有年龄差，但保留同一张脸。
#pragma once

#include "oldname_character.h"

inline Pal zhouPalette() {
    Pal p;
    p.line = rgb(0x2A2430);
    p.skin = rgb(0xF0CBAE); p.skinSh = rgb(0xD9A98C); p.skinHi = rgb(0xFBE3CC); p.blush = rgb(0xE8958A);
    p.hair = rgb(0x2A2830); p.hairSh = rgb(0x1A1921); p.hairHi = rgb(0x4C5066);
    p.brow = rgb(0x25222A); p.iris = rgb(0x5C4832); p.irisHi = rgb(0x92704C); p.sclera = rgb(0xFBF6EC);
    p.mouth = rgb(0x7C3A38); p.teeth = rgb(0xFFFBF0);
    return p;
}

inline Body zhouBody() {
    Body b;
    b.cx = 64;
    b.headCy = 42;
    b.faceRx = 13; b.faceRy = 14;
    b.neckW = 9;
    b.shoulderY = 62;
    b.shoulderHalf = 22;
    b.waistY = 91; b.waistHalf = 14;
    b.hipY = 100; b.hipHalf = 16;
    b.hemY = 106;
    b.crotchY = 102;
    b.footY = 151;
    b.legHalf = 6; b.legGap = 1;
    b.armW = 8; b.handY = 109;
    return b;
}

inline Face zhouFace() {
    Face f;
    f.shape = FACE_OVAL;
    f.eyeW = 8; f.eyeH = 9; f.eyeGap = 6; f.eyeY = 1;
    f.eyeStyle = 0;
    f.browThick = 2;
    f.mouthW = 8;
    return f;
}

inline Character make_zhoujibai_student(Expr e) {
    Character ch;
    ch.pal = zhouPalette();
    ch.pal.outfit = rgb(0x6C7C9A); ch.pal.outfitSh = rgb(0x4E5C78); ch.pal.outfitHi = rgb(0x8E9CB8);
    ch.pal.inner = rgb(0xEFE9DA); ch.pal.innerSh = rgb(0xCFC6B2);
    ch.pal.pants = rgb(0x4C5870); ch.pal.pantsSh = rgb(0x384258);
    ch.pal.shoe = rgb(0x3A3430); ch.pal.shoeSh = rgb(0x25201C);
    ch.pal.trim = rgb(0xC4A860);
    ch.body = zhouBody();
    ch.body.headCy = 42; ch.body.faceRy = 14; ch.body.shoulderHalf = 21;
    ch.body.waistY = 92; ch.body.waistHalf = 13; ch.body.hipHalf = 15; ch.body.hemY = 105;
    ch.body.footY = 150;
    ch.face = zhouFace();
    ch.face.eyeBags = false;
    ch.hair = HAIR_SHORT_MESSY;
    ch.outfit = OUT_SCHOOL_UNIFORM;
    ch.armR = ARM_DOWN; ch.armL = ARM_DOWN;
    (void)e;
    return ch;
}

inline Character make_zhoujibai_today(Expr e) {
    Character ch;
    ch.pal = zhouPalette();
    ch.pal.outfit = rgb(0x5A5148); ch.pal.outfitSh = rgb(0x3C352D); ch.pal.outfitHi = rgb(0x7C7060);
    ch.pal.inner = rgb(0x8D8F94); ch.pal.innerSh = rgb(0x6C6E74);
    ch.pal.pants = rgb(0x3A3D48); ch.pal.pantsSh = rgb(0x272A32);
    ch.pal.shoe = rgb(0x33302C); ch.pal.shoeSh = rgb(0x1F1C19);
    ch.pal.trim = rgb(0xB8A56E);
    ch.body = zhouBody();
    ch.face = zhouFace();
    ch.face.eyeBags = true;
    ch.face.darkCircles = true;
    ch.hair = HAIR_SHORT_MESSY;
    ch.outfit = OUT_HOODIE_JACKET;
    (void)e;
    return ch;
}

inline Character make_zhoujibai_worker(Expr e) {
    Character ch;
    ch.pal = zhouPalette();
    ch.pal.outfit = rgb(0x3E5E86); ch.pal.outfitSh = rgb(0x2B4363); ch.pal.outfitHi = rgb(0x5E82AC);
    ch.pal.inner = rgb(0xB8BEC4); ch.pal.innerSh = rgb(0x939AA2);
    ch.pal.pants = rgb(0x2E3A4C); ch.pal.pantsSh = rgb(0x1E2836);
    ch.pal.shoe = rgb(0x2A2A2E); ch.pal.shoeSh = rgb(0x19191C);
    ch.pal.propB = rgb(0xCFC8B8); ch.pal.propBSh = rgb(0x9E9788);
    ch.body = zhouBody();
    ch.body.shoulderHalf = 23; ch.body.headCy = 42; ch.body.footY = 152; ch.body.handY = 109;
    ch.face = zhouFace();
    ch.face.eyeBags = true;
    ch.hair = HAIR_SHORT_MESSY;
    ch.outfit = OUT_WORK_BLUE;
    ch.idBadge = true;
    ch.lanyard = true;
    ch.inkLeftHand = true;
    (void)e;
    return ch;
}

inline Character make_zhoujibai_founder(Expr e) {
    Character ch;
    ch.pal = zhouPalette();
    ch.pal.outfit = rgb(0x3A3F4C); ch.pal.outfitSh = rgb(0x282C36); ch.pal.outfitHi = rgb(0x586072);
    ch.pal.inner = rgb(0xF2EDE0); ch.pal.innerSh = rgb(0xD2CAB8);
    ch.pal.pants = rgb(0x333844); ch.pal.pantsSh = rgb(0x232730);
    ch.pal.accent = rgb(0x7A3A3E); ch.pal.accentSh = rgb(0x5A282C);
    ch.pal.shoe = rgb(0x262426); ch.pal.shoeSh = rgb(0x161416);
    ch.pal.trim = rgb(0xC9A441);
    ch.body = zhouBody();
    ch.body.shoulderHalf = 23; ch.body.headCy = 42; ch.body.hemY = 107; ch.body.footY = 152;
    ch.face = zhouFace();
    ch.face.eyeBags = true;
    ch.hair = HAIR_SHORT_MESSY;
    ch.outfit = OUT_SUIT_BORROWED;
    ch.armL = ARM_DOWN;
    ch.propL = PROP_FOLDER;
    (void)e;
    return ch;
}

inline Character make_zhoujibai_revolutionary(Expr e) {
    Character ch;
    ch.pal = zhouPalette();
    ch.pal.outfit = rgb(0x3A3A3C); ch.pal.outfitSh = rgb(0x262628); ch.pal.outfitHi = rgb(0x58585A);
    ch.pal.inner = rgb(0x8A8478); ch.pal.innerSh = rgb(0x6A655C);
    ch.pal.pants = rgb(0x2E2E30); ch.pal.pantsSh = rgb(0x1E1E20);
    ch.pal.accent = rgb(0xB33A34); ch.pal.accentSh = rgb(0x7E2420);
    ch.pal.shoe = rgb(0x2A2622); ch.pal.shoeSh = rgb(0x181512);
    ch.pal.trim = rgb(0xC9A441);
    ch.body = zhouBody();
    ch.body.shoulderHalf = 23; ch.body.waistHalf = 13; ch.body.footY = 153; ch.body.handY = 109;
    ch.face = zhouFace();
    ch.face.soot = true;
    ch.hair = HAIR_SHORT_MESSY;
    ch.outfit = OUT_DARK_WORK_RED;
    ch.armbandCloth = true;
    ch.inkLeftHand = true;
    (void)e;
    return ch;
}

inline Character make_zhoujibai_faceless(Expr e) {
    Character ch = make_zhoujibai_today(e);
    ch.blankFace = true;
    ch.blankBadge = true;
    ch.idBadge = false;
    ch.faceReturn = 0;
    ch.body.footY = 150;
    ch.body.hemY = 106;
    if (e == E_FACELESS) {
        ch.backdrop = BG_MIRROR;
        ch.mirrorCrack = true;
    } else if (e == E_FAINT) {
        ch.emptyMirror = true;  // 空镜：不画倒影
    }
    return ch;
}

inline Character make_zhoujibai_twisted(Expr e) {
    Character ch = make_zhoujibai_founder(e);
    ch.twistedFace = true;
    ch.silverStreak = true;
    ch.lapelCheck = true;
    ch.hunch = 1;
    ch.propL = PROP_NONE;
    ch.body.footY = 150;
    ch.body.hemY = 107;
    if (e == E_TWISTED) {
        ch.backdrop = BG_MIRROR;
        ch.mirrorCrack = true;
    }
    return ch;
}

// 01A 至 01E 的常规表情；无面与扭曲单列。
inline const ExprEntry kZhouExprs[] = {
    {"平静", E_CALM}, {"疲惫", E_TIRED}, {"认真", E_SERIOUS}, {"惊讶", E_SURPRISED},
    {"恐惧", E_FEAR}, {"麻木", E_NUMB}, {"坚定", E_DETERMINED},
};
inline const ExprEntry kZhouFacelessExprs[] = {
    {"无面", E_FACELESS}, {"麻木", E_NUMB}, {"恐惧", E_FEAR}, {"空镜", E_FAINT},
};
inline const ExprEntry kZhouTwistedExprs[] = {
    {"扭曲", E_TWISTED}, {"恐惧", E_FEAR},
};

inline CharDef def_01A() { return CharDef{"01A", "01", "周既白", "学生", true, E_CALM, kZhouExprs, 7, make_zhoujibai_student, "17 岁高二，洗得发白的蓝灰校服，袖子略短"}; }
inline CharDef def_01B() { return CharDef{"01B", "01", "周既白", "今天", true, E_CALM, kZhouExprs, 7, make_zhoujibai_today, "24 岁，灰卫衣旧夹克，眼下发青；镜中常规状态"}; }
inline CharDef def_01C() { return CharDef{"01C", "01", "周既白", "工人", true, E_CALM, kZhouExprs, 7, make_zhoujibai_worker, "恒光机电蓝工装，工牌，左手钢笔蓝痕"}; }
inline CharDef def_01D() { return CharDef{"01D", "01", "周既白", "创业者", true, E_CALM, kZhouExprs, 7, make_zhoujibai_founder, "白衬衫、借来的西装、领带略歪，夹着文件夹"}; }
inline CharDef def_01E() { return CharDef{"01E", "01", "周既白", "革命者", true, E_CALM, kZhouExprs, 7, make_zhoujibai_revolutionary, "34 岁，深色工装、红布条、脸上有灰"}; }
inline CharDef def_01F() { return CharDef{"01F", "01", "周既白", "无面", false, E_FACELESS, kZhouFacelessExprs, 4, make_zhoujibai_faceless, "镜前无面、镜后麻木、镜后恐惧、空镜；无面只用于 01F"}; }
inline CharDef def_01G() { return CharDef{"01G", "01", "周既白", "扭曲", false, E_TWISTED, kZhouTwistedExprs, 2, make_zhoujibai_twisted, "镜前扭曲、镜后恐惧；脸侧拉长、笑容错位，与蓝嘉树叠在一起"}; }
