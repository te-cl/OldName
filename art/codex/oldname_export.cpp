// 旧名字 立绘代码块：导出程序。
// 编译：g++ -O2 -std=c++17 -static -I art/codex art/codex/oldname_export.cpp -o art/build/oldname_art.exe
// 运行：oldname_art.exe <输出目录> <manifest.tsv>
// 输出全部为 32 位 TGA。
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "char_01_zhoujibai.h"
#include "char_02_guxingye.h"
#include "char_03_bailu.h"
#include "char_04_xiazhi.h"
#include "char_05_xiayu.h"
#include "char_06_qinshouye.h"
#include "char_07_lanjiashu.h"
#include "char_08_keci.h"
#include "char_09_lihong.h"
#include "char_10_zhaochunhua.h"
#include "char_11_faceless.h"
#include "oldname_props.h"

static std::string outDir;
static FILE* manifest = nullptr;

static void emitRow(const std::string& kind, const std::string& raw, const std::string& group, const std::string& id,
                    const std::string& charName, const std::string& state, const std::string& exprName, int order,
                    const std::string& note) {
    if (!manifest) return;
    std::fprintf(manifest, "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%s\n", kind.c_str(), raw.c_str(), group.c_str(), id.c_str(),
                 charName.c_str(), state.c_str(), exprName.c_str(), order, note.c_str());
}

static std::string rawPath(const std::string& name) { return outDir + "/" + name; }

static void exportChar(const CharDef& def, bool exportViews) {
    for (int i = 0; i < def.exprCount; ++i) {
        Expr e = def.exprs[i].expr;
        Character ch = def.make(e);
        Canvas c = renderFrontPortrait(ch, e);
        std::string raw = std::string("p_") + def.id + "_" + std::to_string(i) + ".tga";
        c.saveTGA(rawPath(raw));
        emitRow("portrait", raw, def.group, def.id, def.charName, def.state, def.exprs[i].name, i, def.note);
    }
    if (def.turnaround) {
        Character ch = def.make(def.neutral);
        Canvas t = renderTurnaround(ch, def.neutral);
        std::string raw = std::string("t_") + def.id + ".tga";
        t.saveTGA(rawPath(raw));
        emitRow("turnaround", raw, def.group, def.id, def.charName, def.state, "", -1, def.note);
    }
    if (exportViews) {
        Character ch = def.make(E_FACELESS);
        Canvas side = renderSide(ch);
        std::string rs = std::string("v_") + def.id + "_side.tga";
        side.saveTGA(rawPath(rs));
        emitRow("view", rs, def.group, def.id, def.charName, def.state, "侧影", 20, def.note);
        Canvas back = renderBack(ch);
        std::string rb = std::string("v_") + def.id + "_back.tga";
        back.saveTGA(rawPath(rb));
        emitRow("view", rb, def.group, def.id, def.charName, def.state, "背面", 21, def.note);
    }
}

int main(int argc, char** argv) {
    outDir = argc > 1 ? argv[1] : "art/build/raw";
    std::string manifestPath = argc > 2 ? argv[2] : "art/build/render_manifest.tsv";
    manifest = std::fopen(manifestPath.c_str(), "wb");
    if (!manifest) {
        std::fprintf(stderr, "cannot open manifest %s\n", manifestPath.c_str());
        return 1;
    }
    std::fprintf(manifest,
                 "kind\traw\tgroup\tid\tcharName\tstate\texprName\torder\tnote\n");

    std::vector<CharDef> defs = {
        def_01A(), def_01B(), def_01C(), def_01D(), def_01E(), def_01F(), def_01G(),
        def_02(), def_03(), def_04(), def_05(), def_06(), def_07A(), def_07B(),
        def_08(), def_09(), def_10(), def_11A(), def_11B(), def_11C(),
    };
    for (const CharDef& d : defs) {
        bool isFaceless = std::strcmp(d.group, "11") == 0;
        exportChar(d, isFaceless);
    }

    // 11 无面工人群像：三个变体并排，384x160。
    {
        Canvas g(384, 160);
        CharDef a = def_11A(), b = def_11B(), c = def_11C();
        Canvas ca = renderFrontPortrait(a.make(E_FACELESS), E_FACELESS);
        Canvas cb = renderFrontPortrait(b.make(E_FACELESS), E_FACELESS);
        Canvas cc = renderFrontPortrait(c.make(E_FACELESS), E_FACELESS);
        g.composite(ca, 0, 0);
        g.composite(cb, 128, 0);
        g.composite(cc, 256, 0);
        g.saveTGA(rawPath("g_11.tga"));
        emitRow("group", "g_11.tga", "11", "11", "无面工人", "", "群像", 0, "11A 青年、11B 中年、11C 老年，无五官，工牌照片磨掉");
    }

    // 12 道具与图标，192x192。
    const char* iconIds[8] = {"12A", "12B", "12C", "12D", "12E", "12F", "12G", "12H"};
    const char* iconNames[8] = {"旧旗", "选择之徽", "字盘", "静默钟", "镜子", "工牌", "怀表", "钟舌"};
    const char* iconNotes[8] = {
        "深红底、金色齿轮、齿轮中交叉锤镰、下方初升太阳；无五角星、建筑、麦穗、绶带；旧被面针脚",
        "白底、蓝圆、金色对勾；虚构官方标志",
        "木格 5x5、旧铅字、磨损边角",
        "青铜色合金钟、90 道细纹、钟面八个字、钟舌为国字铅块",
        "旧木框空镜；只照主角自己或空白",
        "恒光机电工牌，照片磨掉，姓名可换",
        "旧黄铜怀表，内盖刻望，留",
        "放大的国字铅块，静默钟钟舌",
    };
    for (int i = 0; i < 8; ++i) {
        Canvas c(192, 192);
        drawPropIcon(c, i);
        std::string raw = std::string("i_") + iconIds[i] + ".tga";
        c.saveTGA(rawPath(raw));
        emitRow("icon", raw, "12", iconIds[i], "道具", "", iconNames[i], i, iconNotes[i]);
    }

    std::fclose(manifest);
    manifest = nullptr;
    std::printf("exported %d character definitions, 8 icons, 1 group\n", int(defs.size()));
    return 0;
}
