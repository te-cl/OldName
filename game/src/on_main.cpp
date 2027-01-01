#include "on.h"
#include "on_update.h"
#include <cstdio>
#include <cstring>

static const wchar_t* kClass = L"OldNameMainWindow";
static Game* g_game = NULL;
static Surface* g_screen = NULL;
static bool g_force_windowed = false;
static DWORD g_runfor = 0;
static HDC g_memdc = NULL;
static HBITMAP g_membmp = NULL;
static int g_memw = 0, g_memh = 0;

static const char* kTitleUtf8 = "旧名字";

static void write_text_file(const std::string& path, const std::string& text) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
}

static void ensure_parent(const std::string& path) {
    size_t p = path.find_last_of("\\/");
    if (p != std::string::npos) ensure_dir(path.substr(0, p));
}

static void scale_to_bmp(const Surface& src, const std::string& path, int scale) {
    if (scale <= 1) { src.save_bmp(path.c_str()); return; }
    Surface big;
    big.create(src.w * scale, src.h * scale);
    for (int y = 0; y < src.h; ++y)
        for (int x = 0; x < src.w; ++x) {
            DWORD c = src.px[(size_t)y * src.w + x];
            for (int dy = 0; dy < scale; ++dy)
                for (int dx = 0; dx < scale; ++dx)
                    big.px[(size_t)(y * scale + dy) * big.w + (x * scale + dx)] = c;
        }
    big.save_bmp(path.c_str());
    big.destroy();
}

static void clean_test_dir(const std::string& dir) {
    ensure_dir(dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::string nm = fd.cFileName;
        if (nm.size() > 4 && (nm.substr(nm.size() - 4) == ".sav" || nm.substr(nm.size() - 4) == ".ini" ||
                              nm.substr(nm.size() - 4) == ".tmp"))
            DeleteFileA((dir + "\\" + nm).c_str());
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

// ===================== 窗口呈现 =====================
// 全屏时把 480x270 画布铺满整个客户区。旧实现按整数倍放大并居中，显示器分辨率
// 不是 480x270 的整数倍（如 1366x768、2560x1600、4:3 平板屏）时四周会留下黑边。
static void view_metrics(HWND hwnd, int cw, int ch, int& ox, int& oy, int& dw, int& dh, bool& fill) {
    fill = g_game && g_game->fullscreen();
    if (fill) {
        ox = 0; oy = 0; dw = cw; dh = ch;
        return;
    }
    int sx = cw / VN_W, sy = ch / VN_H;
    int scale = sx < sy ? sx : sy;
    if (scale < 1) scale = 1;
    dw = VN_W * scale; dh = VN_H * scale;
    ox = (cw - dw) / 2; oy = (ch - dh) / 2;
}

static void present(HWND hwnd, HDC target, Surface& s) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int cw = rc.right - rc.left, ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return;
    if (!g_memdc) g_memdc = CreateCompatibleDC(NULL);
    if (!g_memdc) return;
    if (cw != g_memw || ch != g_memh || !g_membmp) {
        if (g_membmp) DeleteObject(g_membmp);
        g_membmp = CreateCompatibleBitmap(target, cw, ch);
        g_memw = cw; g_memh = ch;
    }
    if (!g_membmp) return;
    HGDIOBJ old = SelectObject(g_memdc, g_membmp);
    int ox, oy, dw, dh;
    bool fill = false;
    view_metrics(hwnd, cw, ch, ox, oy, dw, dh, fill);
    if (!fill) {
        HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(g_memdc, &rc, black);
        DeleteObject(black);
    }
    SetStretchBltMode(g_memdc, COLORONCOLOR);
    StretchBlt(g_memdc, ox, oy, dw, dh, s.dc, 0, 0, VN_W, VN_H, SRCCOPY);
    BitBlt(target, 0, 0, cw, ch, g_memdc, 0, 0, SRCCOPY);
    SelectObject(g_memdc, old);
}

static void shutdown_present() {
    if (g_membmp) { DeleteObject(g_membmp); g_membmp = NULL; }
    if (g_memdc) { DeleteDC(g_memdc); g_memdc = NULL; }
    g_memw = g_memh = 0;
}

static void map_mouse(HWND hwnd, LPARAM lp, int& vx, int& vy) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int cw = rc.right - rc.left, ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) { vx = 0; vy = 0; return; }
    int ox, oy, dw, dh;
    bool fill = false;
    view_metrics(hwnd, cw, ch, ox, oy, dw, dh, fill);
    int mx = (int)(short)LOWORD(lp) - ox;
    int my = (int)(short)HIWORD(lp) - oy;
    if (fill) {
        vx = (int)((long long)mx * VN_W / dw);
        vy = (int)((long long)my * VN_H / dh);
    } else {
        vx = mx / (dw / VN_W);
        vy = my / (dh / VN_H);
    }
    if (vx < 0) vx = 0;
    if (vy < 0) vy = 0;
    if (vx >= VN_W) vx = VN_W - 1;
    if (vy >= VN_H) vy = VN_H - 1;
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_game = (Game*)((CREATESTRUCT*)lp)->lpCreateParams;
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (g_game && g_screen) present(hwnd, dc, *g_screen);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
    case WM_DISPLAYCHANGE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (g_game) g_game->on_key((int)wp, true);
        return 0;
    case WM_KEYUP:
        if (g_game) g_game->on_key((int)wp, false);
        return 0;
    case WM_CHAR:
        if (g_game) g_game->on_char((wchar_t)wp);
        return 0;
    case WM_KILLFOCUS:
        if (g_game) { g_game->on_key(VK_CONTROL, false); g_game->on_key(VK_SHIFT, false); }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        if (g_game) {
            int vx = 0, vy = 0;
            map_mouse(hwnd, lp, vx, vy);
            g_game->on_mouse(vx, vy, true, msg == WM_RBUTTONDOWN);
        }
        return 0;
    }
    case WM_MOUSEWHEEL:
        if (g_game) g_game->on_wheel((short)HIWORD(wp));
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND make_window(HINSTANCE inst, int width, int height, bool show) {
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = kClass;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);
    RECT rc;
    rc.left = 0; rc.top = 0; rc.right = width; rc.bottom = height;
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
    int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
    int x = (sw - ww) / 2, y = (sh - wh) / 2;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    std::wstring title = u8_to_w(kTitleUtf8);
    HWND hwnd = CreateWindowExW(0, kClass, title.c_str(), WS_OVERLAPPEDWINDOW, x, y, ww, wh,
                                NULL, NULL, inst, g_game);
    if (hwnd && show) {
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        SetForegroundWindow(hwnd);
    }
    return hwnd;
}

// ===================== GDI 截图 =====================
static bool save_bgra_bmp(const std::string& path, int w, int h, const std::vector<unsigned char>& bits) {
    BITMAPFILEHEADER fh;
    ZeroMemory(&fh, sizeof(fh));
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(BITMAPINFOHEADER);
    DWORD imgsz = (DWORD)(w * h * 4);
    fh.bfSize = fh.bfOffBits + imgsz;
    BITMAPINFOHEADER bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = w;
    bi.biHeight = -h;
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = imgsz;
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    fwrite(&fh, 1, sizeof(fh), f);
    fwrite(&bi, 1, sizeof(bi), f);
    fwrite(&bits[0], 1, imgsz, f);
    fclose(f);
    return true;
}

static bool capture_client(HWND hwnd, const std::string& path) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return false;
    HDC wdc = GetDC(hwnd);
    if (!wdc) return false;
    HDC mdc = CreateCompatibleDC(wdc);
    HBITMAP bmp = CreateCompatibleBitmap(wdc, w, h);
    if (!mdc || !bmp) { if (mdc) DeleteDC(mdc); if (bmp) DeleteObject(bmp); ReleaseDC(hwnd, wdc); return false; }
    HGDIOBJ old = SelectObject(mdc, bmp);
    bool ok = BitBlt(mdc, 0, 0, w, h, wdc, 0, 0, SRCCOPY) != 0;
    // 检查是否全黑（某些远程桌面/遮挡下窗口 BitBlt 会黑），退回 PrintWindow。
    int nonblack = 0;
    for (int y = 8; y < h && nonblack < 20; y += 17)
        for (int x = 8; x < w && nonblack < 20; x += 23) {
            COLORREF c = GetPixel(mdc, x, y);
            if (c != 0) ++nonblack;
        }
    if (!ok || nonblack < 3) {
        typedef BOOL(WINAPI* PrintWindowFn)(HWND, HDC, UINT);
        HMODULE u = GetModuleHandleA("user32.dll");
        PrintWindowFn pw = u ? (PrintWindowFn)GetProcAddress(u, "PrintWindow") : 0;
        if (pw) {
            SelectObject(mdc, old);
            BitBlt(mdc, 0, 0, w, h, NULL, 0, 0, BLACKNESS);
            bool pwok = pw(hwnd, mdc, 1) != 0;
            old = SelectObject(mdc, bmp);
            (void)pwok;
            ok = true;
        }
    }
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    std::vector<unsigned char> bits((size_t)w * h * 4, 0);
    int lines = GetDIBits(mdc, bmp, 0, h, &bits[0], &bi, DIB_RGB_COLORS);
    SelectObject(mdc, old);
    DeleteObject(bmp);
    DeleteDC(mdc);
    ReleaseDC(hwnd, wdc);
    if (lines <= 0) return false;
    return save_bgra_bmp(path, w, h, bits);
}

// ===================== 测试模式 =====================
static int run_selftest(const std::string& out) {
    bool ok = false;
    std::string rep = on_selftest(data_dir(), ok);
    std::string path = out.empty() ? join_path(join_path(exe_dir(), "work"), "selftest.txt") : out;
    ensure_parent(path);
    write_text_file(path, rep);
    return ok ? 0 : 1;
}

static int run_capture(const std::string& dir) {
    ensure_dir(dir);
    Game g;
    g.init(NULL);
    Surface s;
    s.create(VN_W, VN_H);
    static const char* states[] = {
        "title", "title_err", "title_err_off", "disclaimer", "chapter", "epigraph", "gunquote", "story", "story_say", "phone", "tv", "screen", "radio",
        "more", "quit_confirm", "backlog_mid",
        "update_check", "update_latest", "update_found", "update_fail", "update_dl", "update_done", "update_dlfail",
        "more", "quit_confirm", "backlog_mid",
        "update_check", "update_latest", "update_found", "update_fail", "update_dl", "update_done", "update_dlfail",
        "choice", "choice_disabled", "puzzle", "puzzle_wrong", "puzzle_success",
        "puzzle_P05C", "puzzle_P07W", "puzzle_P09", "puzzle_P11",
        "save", "load", "load_be", "settings", "endings", "endings_all", "help", "changelog", "chapters", "ending_card", "ending_result",
        "be", "ending", "menu", "backlog",
        "anim:A01", "anim:A02", "anim:A03", "anim:A04", "anim:A05", "anim:A06", "anim:A07", "anim:A08",
        "anim:A09", "anim:A10", "anim:A11", "anim:A12", "anim:A13", "anim:A14", "anim:A15", "anim:A16"
    };
    int n = (int)(sizeof(states) / sizeof(states[0]));
    for (int i = 0; i < n; ++i) {
        g.debug_state(states[i]);
        DWORD t = now_ms();
        g.tick(t);
        g.render(s);
        std::string base = join_path(dir, std::string("cap-") + states[i]);
        scale_to_bmp(s, base + ".bmp", 1);
        scale_to_bmp(s, base + "@2x.bmp", 2);
    }
    s.destroy();
    g.shutdown();
    return 0;
}

static int run_playtest(const std::string& mode, const std::string& out) {
    Game g;
    g.init(NULL);
    std::string path = out.empty() ? join_path(join_path(exe_dir(), "work"), "playtest_" + mode + ".txt") : out;
    ensure_parent(path);
    g.autoplay_run(mode, path);
    g.shutdown();
    return 0;
}

static int run_savetest(const std::string& out) {
    Game g;
    g.init(NULL);
    std::string path = out.empty() ? join_path(join_path(exe_dir(), "work"), "savetest.txt") : out;
    ensure_parent(path);
    g.savetest_run(path);
    g.shutdown();
    return 0;
}

static int run_gdi_capture(const std::string& bmp, const std::string& state, HINSTANCE inst) {
    ensure_parent(bmp);
    Game game;
    g_game = &game;
    g_force_windowed = true;
    HWND hwnd = make_window(inst, 960, 540, false);
    if (!hwnd) return 2;
    game.set_force_windowed(true);
    game.init(hwnd);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);
    SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    game.debug_state(state.empty() ? "title" : state);
    Surface screen;
    screen.create(VN_W, VN_H);
    g_screen = &screen;
    DWORD start = now_ms();
    DWORD lastRender = 0;
    bool cap = false;
    while (now_ms() - start < 2600) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        DWORD t = now_ms();
        if (t - lastRender >= 33) {
            lastRender = t;
            game.tick(t);
            game.render(screen);
            HDC dc = GetDC(hwnd);
            if (dc) { present(hwnd, dc, screen); ReleaseDC(hwnd, dc); }
        }
        if (!cap && t - start >= 900) {
            Sleep(80);
            capture_client(hwnd, bmp);
            cap = true;
        }
        if (cap && t - start >= 1500) break;
        Sleep(6);
    }
    game.shutdown();
    screen.destroy();
    DestroyWindow(hwnd);
    shutdown_present();
    return 0;
}

// ===================== 入口 =====================
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmdline, int show) {
    (void)prev; (void)show;
    {
        typedef BOOL(WINAPI* SetDpiFn)(void);
        HMODULE u = GetModuleHandleA("user32.dll");
        if (u) {
            SetDpiFn fn = (SetDpiFn)GetProcAddress(u, "SetProcessDPIAware");
            if (fn) fn();
        }
    }
    int argc = __argc;
    char** argv = __argv;
    std::string dataOvr, saveOvr, selftestOut, captureDir, playMode, playOut, saveTestOut, gdiBmp, gdiState;
    std::string deltaZip, deltaDir, deltaVer;
    bool doSelftest = false, doCapture = false, doGdi = false, doPlay = false, doSaveTest = false;
    bool explicitSave = false;
    bool wantWindowed = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--selftest") {
            doSelftest = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') selftestOut = argv[++i];
        } else if (a == "--capture" && i + 1 < argc) { doCapture = true; captureDir = argv[++i]; }
        else if (a == "--gdi-capture" && i + 1 < argc) { doGdi = true; gdiBmp = argv[++i]; }
        else if (a == "--gdi-state" && i + 1 < argc) gdiState = argv[++i];
        else if (a == "--playtest" && i + 2 < argc) { doPlay = true; playMode = argv[++i]; playOut = argv[++i]; }
        else if (a == "--savetest") {
            doSaveTest = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') saveTestOut = argv[++i];
        } else if (a == "--data" && i + 1 < argc) dataOvr = argv[++i];
        else if (a == "--save" && i + 1 < argc) { saveOvr = argv[++i]; explicitSave = true; }
        else if (a == "--windowed") wantWindowed = true;
        else if (a == "--fullscreen") wantWindowed = false;
        else if (a == "--runfor" && i + 1 < argc) g_runfor = (DWORD)on_to_int(argv[++i]);
        else if (a == "--apply-delta" && i + 3 < argc) { deltaZip = argv[++i]; deltaDir = argv[++i]; deltaVer = argv[++i]; }
    }
    if (!deltaZip.empty()) {
        // 差量包应用自测：把结果写入目标目录下的 _delta_result.txt，不启动游戏主流程。
        std::string err;
        int r = upd::delta_apply(deltaZip, deltaDir, deltaVer, err);
        write_text_file(join_path(deltaDir, "_delta_result.txt"),
                        std::string("result=") + std::to_string(r) + "\nerr=" + err + "\n");
        return r == 0 ? 0 : (r == -2 ? 2 : 1);
    }
    if (!dataOvr.empty()) set_data_dir(dataOvr);
    std::string work = join_path(exe_dir(), "work");
    bool testMode = doSelftest || doCapture || doGdi || doPlay || doSaveTest;
    if (testMode && saveOvr.empty()) {
        if (doCapture) saveOvr = join_path(captureDir, "_save");
        else if (doPlay) saveOvr = join_path(work, "playtest_" + playMode + "_save");
        else if (doSaveTest) saveOvr = join_path(work, "savetest_save");
        else if (doGdi) saveOvr = join_path(work, "gdi_save");
        else saveOvr = join_path(work, "selftest_save");
    }
    if (!saveOvr.empty()) {
        ensure_dir(saveOvr);
        if (!explicitSave) clean_test_dir(saveOvr);
        set_save_dir(saveOvr);
    }

    if (doSelftest) return run_selftest(selftestOut);
    if (doCapture) return run_capture(captureDir);
    if (doGdi) return run_gdi_capture(gdiBmp, gdiState, inst);
    if (doPlay) return run_playtest(playMode, playOut);
    if (doSaveTest) return run_savetest(saveTestOut);

    // 正常启动
    g_force_windowed = wantWindowed;
    Game game;
    g_game = &game;
    game.set_force_windowed(wantWindowed);
    HWND hwnd = make_window(inst, 960, 540, false);
    if (!hwnd) return 1;
    if (!game.init(hwnd)) { DestroyWindow(hwnd); return 1; }
    RECT cr;
    GetClientRect(hwnd, &cr);
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);
    Surface screen;
    screen.create(VN_W, VN_H);
    g_screen = &screen;
    DWORD start = now_ms();
    DWORD lastRender = 0;
    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running || game.quit()) break;
        DWORD t = now_ms();
        if (g_runfor && t - start >= g_runfor) break;
        if (t - lastRender >= 30) {
            lastRender = t;
            game.tick(t);
            game.render(screen);
            HDC dc = GetDC(hwnd);
            if (dc) { present(hwnd, dc, screen); ReleaseDC(hwnd, dc); }
        }
        Sleep(5);
    }
    game.shutdown();
    screen.destroy();
    g_screen = NULL;
    g_game = NULL;
    shutdown_present();
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    return 0;
}
