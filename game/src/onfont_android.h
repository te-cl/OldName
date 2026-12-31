#ifndef ONFONT_ANDROID_H
#define ONFONT_ANDROID_H

#include "vn.h"

// Android 软件点阵字体渲染：使用随包的 Unifont 16 点阵字模，按目标字号缩放。
// 与 Windows 的 GDI 宋体分开实现，只在非 Windows 平台编译。
namespace onfont_android {
    void init();
    void shutdown();
    bool load_from_file(const char* path);
    void draw_text(Surface& s, int x, int y, const std::wstring& text, DWORD col, int height, bool shadow);
    int text_width(const std::wstring& text, int height);
    int draw_wrapped(Surface& s, int x, int y, int maxw, const std::wstring& text,
                     int reveal, DWORD col, int height, int lineh, int maxlines);
}

#endif
