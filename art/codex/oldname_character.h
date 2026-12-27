// 旧名字 立绘代码块：角色定义入口。
// 每位角色在 char_XX_*.h 里给出调色板、体型、发型、服装、配饰与表情映射；
// 出图由 oldname_views.h 的 renderFrontPortrait / renderTurnaround 完成。
#pragma once

#include "oldname_views.h"

struct ExprEntry {
    const char* name;  // data/characters.json 与 08 规范里的表情名
    Expr expr;
};

struct CharDef {
    const char* id;        // 01A、07B、11C 等
    const char* group;     // 01 至 12
    const char* charName;  // 周既白 等
    const char* state;     // 学生、今天、正常、扭曲、青年 等；无状态为空串
    bool turnaround;
    Expr neutral;          // 三视图正面用的中性表情
    const ExprEntry* exprs;
    int exprCount;
    Character (*make)(Expr);
    const char* note;
};
