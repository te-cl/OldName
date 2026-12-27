// 旧名字 立绘代码块：角色数据、调色板、表情参数。
// 一位角色的外观全部写成数据（Character），由 oldname_views.h 的通用绘制函数出图。
#pragma once

#include "oldname_pixel.h"

enum Expr {
    E_CALM, E_TIRED, E_SERIOUS, E_SURPRISED, E_FEAR, E_NUMB, E_DETERMINED,
    E_NORMAL, E_SMILE, E_LAUGH, E_EXCITED, E_WORRIED, E_ANGRY, E_RAGE,
    E_COLD, E_DISPLEASED, E_SAD, E_CONFUSED, E_CRY, E_HURT, E_STERN,
    E_HELPLESS, E_AWKWARD, E_PASSIONATE, E_SMIRK, E_DEFEATED, E_GRIN,
    E_SASS, E_TWISTED, E_TWIST_FEAR, E_TWIST_ANGRY,
    E_FACELESS, E_FACELESS_LOW, E_FACELESS_UP, E_FAINT, E_RETURN
};

enum HairStyle {
    HAIR_SHORT_MESSY,     // 周既白：黑短发，刘海略长
    HAIR_FLUFFY,          // 顾星野：浅棕偏金蓬松短发
    HAIR_LONG_STRAIGHT,   // 白露：黑蓝长发
    HAIR_BOB_TWINS,       // 夏栀：栗色短发加双马尾
    HAIR_SHORT_SPIKY,     // 夏屿：短黑硬发
    HAIR_OLD_WISPY,       // 秦守业：白发像旧棉絮
    HAIR_SILVER_SWEPT,    // 蓝嘉树：银灰短发，梳得整齐
    HAIR_GREY_WAVY,       // 柯茨：灰白微卷
    HAIR_HARD_CROP,       // 厉鸿：短硬发
    HAIR_BUN,             // 赵春华：发髻
    HAIR_WORKER_SHORT,    // 无面工人：青年
    HAIR_WORKER_MID,      // 无面工人：中年
    HAIR_WORKER_OLD       // 无面工人：老年
};

enum OutfitStyle {
    OUT_SCHOOL_UNIFORM,   // 01A 洗得发白的蓝灰校服
    OUT_HOODIE_JACKET,    // 01B 灰卫衣与旧夹克
    OUT_WORK_BLUE,        // 01C 蓝工装
    OUT_SUIT_BORROWED,    // 01D 借来的西装
    OUT_DARK_WORK_RED,    // 01E 深色工装与红布条
    OUT_CARDIGAN_STUDENT, // 02 校服外的大号米色开衫
    OUT_NAVY_SUIT,        // 03 深蓝西装
    OUT_CARDIGAN_APRON,   // 04 米白开衫与围裙
    OUT_OLD_WORK_JACKET,  // 06 深蓝旧工装
    OUT_NAVY_BESPOKE,     // 07 深蓝定制西装
    OUT_TWEED_SCARF,      // 08 粗花呢外套与围巾
    OUT_STAND_COLLAR,     // 09 立领外套
    OUT_BLOUSE_APRON,     // 10 花衬衫、围裙与袖套
    OUT_WORKER_BLUE       // 11 蓝灰工装
};

enum FaceShape { FACE_OVAL, FACE_ROUND, FACE_ANGULAR, FACE_GAUNT };

enum ViewKind { VIEW_FRONT, VIEW_SIDE, VIEW_BACK };

enum Backdrop { BG_NONE, BG_MIRROR, BG_RED_STAGE };

enum ArmMode { ARM_DOWN, ARM_HOLD, ARM_SIDE, ARM_HIP, ARM_RAISED, ARM_OPEN };

enum PropKind { PROP_NONE, PROP_BOOK, PROP_WRENCH, PROP_MAGNIFIER, PROP_THERMOS, PROP_STEAMER, PROP_MUG, PROP_HARDHAT, PROP_FOLDER };

enum MouthType {
    M_LINE, M_SOFT_SMILE, M_SMILE, M_SMILE_OPEN, M_OPEN, M_SHOUT, M_FROWN, M_WAVY,
    M_POUT, M_GRIN, M_SMIRK, M_CRY, M_TINY_O, M_GRIT, M_DROOP
};

struct Pal {
    RGBA line = rgb(0x2A2430);
    RGBA skin = rgb(0xF0CBAE), skinSh = rgb(0xD9A98C), skinHi = rgb(0xFBE3CC), blush = rgb(0xE8958A);
    RGBA hair = rgb(0x2C2A33), hairSh = rgb(0x1D1B24), hairHi = rgb(0x4A4A5C);
    RGBA brow = rgb(0x2A2430), iris = rgb(0x6B4B32), irisHi = rgb(0xA9784C), sclera = rgb(0xFBF6EC);
    RGBA outfit = rgb(0x4C5F7E), outfitSh = rgb(0x35455E), outfitHi = rgb(0x66799A);
    RGBA inner = rgb(0xEFE9DA), innerSh = rgb(0xCFC6B2);
    RGBA pants = rgb(0x3A3F4E), pantsSh = rgb(0x282C38);
    RGBA shoe = rgb(0x2C2622), shoeSh = rgb(0x1B1714);
    RGBA accent = rgb(0x9E2B2B), accentSh = rgb(0x6E1B1E);
    RGBA trim = rgb(0xD9A441), trimSh = rgb(0x9C7026);
    RGBA propA = rgb(0x6B4E32), propASh = rgb(0x493321);
    RGBA propB = rgb(0xCFC8B8), propBSh = rgb(0x9E9788);
    RGBA mouth = rgb(0x7C3A38), teeth = rgb(0xFFFBF0);
};

struct Body {
    int cx = 64;
    int headCy = 42;
    int faceRx = 13, faceRy = 15;
    int neckW = 9;
    int shoulderY = 62;
    int shoulderHalf = 22;
    int waistY = 91;
    int waistHalf = 14;
    int hipY = 100;
    int hipHalf = 16;
    int hemY = 105;
    int crotchY = 102;
    int footY = 150;
    int legHalf = 6;
    int legGap = 2;
    int armW = 8;
    int handY = 108;
    bool skirt = false;
    int skirtY = 108;
    bool stoop = false;
    bool rolledSleeves = false;
};

struct Face {
    FaceShape shape = FACE_OVAL;
    int eyeW = 8, eyeH = 9, eyeGap = 6, eyeY = 1;
    int eyeStyle = 0;  // 0 圆眼, 1 凤眼, 2 锐眼, 3 垂眼
    int browThick = 2;
    bool female = false;
    bool freckles = false, fang = false, mole = false, scarBrow = false;
    bool whiteEye = false, eyeBags = false, darkCircles = false;
    bool smileLines = false, wrinkles = false, stubble = false, soot = false, flour = false;
    bool smooth = false, bigTeeth = false, old = false;
    bool glassesThin = false, glassesRound = false;
    bool earringPencil = false, gardenia = false;
    bool inkFingers = false;
    int mouthW = 8;
    int baseBlush = 0;
};

// 表情只改脸、头肩姿态与少数手势；身体、服装、配饰仍由 Character 决定。
struct Mood {
    double eyeOpen = 1.0;
    double irisScale = 1.0;
    bool happyClosed = false, sadClosed = false, wince = false;
    bool dull = false, underEye = false, shadow = false, sparkle = false;
    bool tears = false, sweat = false, vein = false, tearGlint = false;
    int gaze = 0, eyeAsym = 0;
    int browTilt = 0, browRaise = 0, browAsymL = 0, browAsymR = 0;
    int mouth = M_LINE, mouthW = 0, blush = 0;
    int headDx = 0, headDy = 0, shoulderDy = 0, lean = 0;
    int armR = -1, armL = -1;  // -1 用 Character 默认；显式设置时只用于全组通用手势
};

struct Character {
    Pal pal;
    Body body;
    Face face;
    HairStyle hair = HAIR_SHORT_MESSY;
    OutfitStyle outfit = OUT_SCHOOL_UNIFORM;
    Backdrop backdrop = BG_NONE;
    // 特殊状态
    bool blankFace = false;
    bool twistedFace = false;
    // 身体与配饰
    bool blankBadge = false;     // 无字工牌，别在胸前
    bool idBadge = false;        // 带照片框与磨掉字迹的工牌
    bool lanyard = false;
    bool bag = false;            // 帆布包与旧校徽
    bool scarf = false;
    bool pocketWatch = false;
    bool armband = false;        // 红袖标
    bool armbandCloth = false;   // 红布条
    bool lapelCheck = false;     // 金色对勾领针
    bool chestRoundBadge = false;// 拳头与麦穗旧国徽章
    bool shoulderAsh = false;    // 纸灰
    bool silverStreak = false;   // 黑发里的一缕银
    bool inkRightHand = false, inkLeftHand = false;
    bool flourHands = false;
    bool rolledSleeves = false;
    bool openFront = false;      // 工装敞开，露出内搭
    int armR = ARM_DOWN, armL = ARM_DOWN;
    PropKind propR = PROP_NONE, propL = PROP_NONE;
    bool mirrorCrack = true;
    // 用于 11 的“脸回来”程度；0 无面，1 微光，2 简单五官
    int faceReturn = 0;
    // 07B 等状态的轻微佝偻：头与肩略下沉。
    int hunch = 0;
    // 空镜：只画镜框与空镜面，不画人。
    bool emptyMirror = false;
};

inline Mood moodFor(Expr e) {
    Mood m;
    switch (e) {
        case E_CALM: m.mouth = M_LINE; break;
        case E_NORMAL: m.mouth = M_SOFT_SMILE; break;
        case E_SMILE: m.mouth = M_SMILE; m.blush = 1; break;
        case E_LAUGH: m.happyClosed = true; m.mouth = M_SMILE_OPEN; m.mouthW = 2; m.blush = 2; break;
        case E_EXCITED: m.mouth = M_SMILE_OPEN; m.mouthW = 1; m.browRaise = 1; m.sparkle = true; m.blush = 1; break;
        case E_TIRED: m.eyeOpen = 0.52; m.dull = true; m.underEye = true; m.browTilt = -1; m.mouth = M_LINE; m.headDy = 1; break;
        case E_SERIOUS: m.eyeOpen = 0.88; m.browTilt = 1; m.browRaise = -1; m.mouth = M_LINE; break;
        case E_DETERMINED: m.eyeOpen = 0.92; m.browTilt = 1; m.browRaise = -1; m.mouth = M_LINE; break;
        case E_SURPRISED: m.irisScale = 0.66; m.browRaise = 2; m.mouth = M_TINY_O; m.headDy = -1; m.shoulderDy = -1; break;
        case E_FEAR: m.irisScale = 0.58; m.browTilt = -2; m.browRaise = 2; m.mouth = M_WAVY; m.mouthW = 2; m.sweat = true; m.shadow = true; m.shoulderDy = 1; m.headDy = 1; break;
        case E_NUMB: m.eyeOpen = 0.5; m.dull = true; m.irisScale = 0.78; m.underEye = true; m.shadow = true; m.mouth = M_LINE; m.headDy = 1; break;
        case E_WORRIED: m.eyeOpen = 0.9; m.browTilt = -2; m.browRaise = 1; m.mouth = M_WAVY; m.headDy = 1; break;
        case E_SAD: m.eyeOpen = 0.82; m.browTilt = -2; m.mouth = M_FROWN; m.tearGlint = true; m.headDy = 1; break;
        case E_CRY: m.sadClosed = true; m.mouth = M_CRY; m.mouthW = 1; m.blush = 2; m.tears = true; m.headDy = 1; m.shoulderDy = 1; break;
        case E_CONFUSED: m.browAsymR = 2; m.browTilt = -1; m.eyeAsym = 1; m.mouth = M_WAVY; m.headDx = 2; m.headDy = 0; break;
        case E_ANGRY: m.eyeOpen = 0.74; m.browTilt = 2; m.browRaise = -1; m.mouth = M_FROWN; break;
        case E_RAGE: m.eyeOpen = 0.8; m.browTilt = 2; m.browRaise = -1; m.mouth = M_SHOUT; m.mouthW = 2; m.vein = true; m.shadow = true; m.shoulderDy = 1; break;
        case E_COLD: m.eyeOpen = 0.5; m.browTilt = 0; m.browRaise = -1; m.mouth = M_LINE; break;
        case E_DISPLEASED: m.eyeOpen = 0.78; m.browTilt = 1; m.mouth = M_FROWN; break;
        case E_STERN: m.eyeOpen = 0.76; m.browTilt = 2; m.browRaise = -1; m.mouth = M_LINE; break;
        case E_HURT: m.wince = true; m.browTilt = 2; m.mouth = M_GRIT; m.sweat = true; m.headDy = 1; m.lean = 1; break;
        case E_HELPLESS: m.eyeOpen = 0.58; m.browTilt = -1; m.browRaise = 1; m.mouth = M_SMIRK; m.sweat = true; break;
        case E_AWKWARD: m.eyeOpen = 0.85; m.browTilt = -1; m.browRaise = 1; m.mouth = M_WAVY; m.sweat = true; m.blush = 2; m.headDy = 1; m.gaze = -1; break;
        case E_GRIN: m.browRaise = 1; m.mouth = M_GRIN; m.mouthW = 2; m.sparkle = true; m.blush = 1; break;
        case E_SMIRK: m.eyeOpen = 0.55; m.browTilt = 1; m.browAsymR = 2; m.mouth = M_SMIRK; break;
        case E_SASS: m.eyeOpen = 0.9; m.browTilt = 1; m.browAsymR = 2; m.mouth = M_SHOUT; m.mouthW = 1; m.headDx = -2; m.armR = ARM_HIP; m.blush = 1; break;
        case E_PASSIONATE: m.browTilt = -1; m.browRaise = 1; m.mouth = M_SHOUT; m.mouthW = 3; m.sparkle = true; m.blush = 1; m.headDy = -1; m.armR = ARM_RAISED; m.shoulderDy = -1; break;
        case E_DEFEATED: m.eyeOpen = 0.48; m.dull = true; m.underEye = true; m.browTilt = -2; m.mouth = M_OPEN; m.sweat = true; m.shadow = true; m.headDy = 2; m.shoulderDy = 2; m.lean = 2; break;
        case E_TWISTED: m.mouth = M_GRIN; m.mouthW = 4; m.headDx = 1; break;
        case E_TWIST_FEAR: m.browTilt = -2; m.mouth = M_OPEN; m.sweat = true; m.headDy = 1; break;
        case E_TWIST_ANGRY: m.browTilt = 2; m.mouth = M_GRIN; m.mouthW = 5; m.vein = true; break;
        case E_FACELESS: m.mouth = M_LINE; break;
        case E_FACELESS_LOW: m.headDy = 3; m.shoulderDy = 1; break;
        case E_FACELESS_UP: m.headDy = -2; m.shoulderDy = -1; break;
        case E_FAINT: m.headDy = -1; m.browTilt = -1; break;
        case E_RETURN: m.mouth = M_SOFT_SMILE; m.browTilt = -1; break;
    }
    return m;
}
