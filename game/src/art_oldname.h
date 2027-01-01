#ifndef OLDNAME_ART_OLDNAME_H
#define OLDNAME_ART_OLDNAME_H

#include "vn.h"

// 36 个 BG00-BG35 的程序绘制入口。
namespace oldname_art {
    void init();
    void draw_bg(Surface& s, const std::string& key, DWORD now);
    void draw_mirror_frame(Surface& s, int x, int y, int w, int h, DWORD now);
    void draw_mirror_frame_body(Surface& s, int x, int y, int w, int h);
    void draw_mirror_glint(Surface& s, int x, int y, int w, int h, DWORD now);
    void draw_oldflag(Surface& s, int x, int y, int w, int h, DWORD now);
}

#endif
