#include "on.h"
#include "art_oldname.h"
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#include <shlobj.h>
#include <shellapi.h>
#endif
#if ON_HAS_UPDATE
#include "on_update.h"
#endif

struct OnPlanStep { const char* choice; const char* target; };
extern const OnPlanStep* on_wp4_plan(int* n);

// ===================== 基础工具 =====================
namespace {

bool write_atomic(const std::string& path, const std::string& data) {
    return ::write_file_atomic(path, data);
}

std::string stamp_now() {
    return local_time_text();
}

std::wstring W(const char* s) { return u8_to_w(s); }

const char* kDefaultName = "周既白";

// 致命错误与数据无法读取时写入 %APPDATA%\OldName\error.log（存档目录的上一级；
// 存档回退到 exe\save 时，日志回退到 exe\error.log）。写日志失败不影响游戏继续运行。
void write_error_log(const std::string& msg) {
    std::string sd = save_dir();
    size_t p = sd.find_last_of("\\/");
    std::string dir = (p == std::string::npos) ? sd : sd.substr(0, p);
    ensure_dir(dir);
    #ifdef _WIN32
    std::string path = dir + "\\error.log";
#else
    std::string path = dir + "/error.log";
#endif
    FILE* f = fopen(path.c_str(), "ab");
    if (!f) f = fopen(join_path(sd, "error.log").c_str(), "ab");
    if (!f) return;
    fprintf(f, "[%s] %s\n", local_time_text().c_str(), msg.c_str());
    fclose(f);
}

}  // namespace

// ===================== 构造/初始化 =====================
Game::Game()
    : hwnd_(0), quit_(false), fullscreen_(true), force_windowed_(false), now_(0), last_tick_(0),
      screen_(SCR_TITLE), mode_(MODE_STORY), reading_mode_(false), pc_(0), waiting_(false),
      wait_until_(0), card_start_(0), chapter_next_(0), ending_kind_(0), t15_played_(false),
      be_t15_violation_(false), started_(false), playtime_last_(0), lower_color_(RGB(232, 224, 210)),
      playtime_ms_(0), active_upper_(false), type_start_(0), cur_ms_(26), backlog_scroll_(0),
      anim_start_(0), anim_dur_(0), shake_start_(0), shake_dur_(0), shake_amp_(0), flash_start_(0),
      flash_dur_(0), fade_active_(false), fade_start_(0), fade_dur_(0), fade_from_(0), fade_to_(0),
      black_alpha_(0), auto_mode_(false), skip_mode_(false), ctrl_held_(false), auto_at_(0),
      skip_at_(0), was_done_(false), choice_sel_(0), choice_prompt_lines_(0), pz_(0), pz_sel_(0),
      pz_state_(0), pz_wrong_count_(0), pz_scroll_(0), pz_content_h_(0), pz_feedback_at_(0), title_sel_(0), has_continue_(false),
      menu_sel_(0), menu_prev_(SCR_STORY), sub_from_menu_(0), load_page_(0), load_sel_(0),
      save_page_(0), save_sel_(0), confirm_slot_(-1), auto_valid_(false), settings_sel_(0),
      help_page_(0), changelog_page_(0), ending_result_sel_(0), ending_scroll_(0), ending_scroll_at_(0), ending_scroll_max_(0), chapter_sel_(0), drag_last_y_(0), drag_acc_(0), toast_until_(0), has_saves_cache_(false),
      set_fullscreen_(1), set_text_speed_(3), set_auto_speed_(1), set_music_(70), set_sfx_(70),
      set_shake_(1), set_flash_(1) {
    name_ = kDefaultName;
    time_label_ = "过去";
}

Game::~Game() { shutdown(); }

std::string Game::data_dir() const {
    return data_dir_cache_.empty() ? ::data_dir() : data_dir_cache_;
}
std::string Game::save_path(int slot) const {
    return on_save_path(save_dir(), slot);
}

void Game::set_window_fullscreen(bool on) {
    if (!hwnd_) { fullscreen_ = on; return; }
#ifdef _WIN32
    static RECT windowed_rect;
    static bool has_rect = false;
    if (on) {
        if (!has_rect) { GetWindowRect(hwnd_, &windowed_rect); has_rect = true; }
        HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        if (mon && GetMonitorInfoA(mon, &mi)) {
            SetWindowLongPtrA(hwnd_, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(hwnd_, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        }
    } else {
        RECT wr;
        wr.left = 0; wr.top = 0; wr.right = 960; wr.bottom = 540;
        AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
        int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
        int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
        int x = (sw - ww) / 2, y = (sh - wh) / 2;
        if (x < 0) x = 0;
        if (y < 0) y = 0;
        SetWindowLongPtrA(hwnd_, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(hwnd_, HWND_TOP, x, y, ww, wh, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    ShowWindow(hwnd_, SW_SHOW);
#endif
    fullscreen_ = on;
}

void Game::toggle_fullscreen() {
    fullscreen_ = !fullscreen_;
    set_fullscreen_ = fullscreen_ ? 1 : 0;
    if (hwnd_) set_window_fullscreen(fullscreen_);
    save_settings();
}

bool Game::init(HWND hwnd) {
    hwnd_ = hwnd;
    frame_.create(VN_W, VN_H);
    data_dir_cache_ = ::data_dir();
    load_settings();
    load_progress();
    art::init();
    oldname_art::init();
    audio::init();
#if ON_HAS_UPDATE
    upd::init();
#endif
    apply_settings();
    std::string err;
    bool ok = on_load_all(data_dir_cache_, data_, err);
    now_ = now_ms();
    last_tick_ = now_;
    playtime_last_ = now_;
    if (!ok) {
        error_msg_ = err.empty() ? "找不到游戏数据，无法开始。" : err;
        write_error_log("init failed: " + error_msg_ + " (data dir: " + data_dir_cache_ + ")");
        if (data_.cmds.empty()) { screen_ = SCR_ERROR; return true; }
    }
    fullscreen_ = (set_fullscreen_ != 0) && !force_windowed_ && hwnd_ != 0;
    enter_title();
    if (hwnd_ && fullscreen_) set_window_fullscreen(true);
    return true;
}

void Game::shutdown() {
#if ON_HAS_UPDATE
    upd::shutdown();
#endif
    save_settings();
    audio::shutdown();
    art::shutdown();
    frame_.destroy();
    hwnd_ = 0;
}

void Game::fail(const std::string& msg) {
    error_msg_ = msg;
    write_error_log("fatal: " + msg + " (pc=" + std::to_string(pc_) + " chapter=" + chapter_id_ + ")");
    screen_ = SCR_ERROR;
    nav_stack_.clear();
    waiting_ = false;
}

// ===================== 角色/颜色/立绘 =====================
const OnChar* Game::find_char(const std::string& role) const {
    if (is_main_alias(role)) {
        std::map<std::string, OnChar>::const_iterator it = data_.char_map.find("我");
        if (it != data_.char_map.end()) return &it->second;
        return 0;
    }
    std::map<std::string, OnChar>::const_iterator it = data_.char_map.find(role);
    if (it != data_.char_map.end()) return &it->second;
    return 0;
}

bool Game::is_main_alias(const std::string& role) const {
    return role == "我" || role == "周既白" || role == name_ || role == "{NAME}";
}

std::string Game::display_name(const std::string& role) const {
    if (role.empty()) return "";
    if (is_main_alias(role)) return name_;
    return role;
}

DWORD Game::color_for(const std::string& kind, const std::string& speaker) const {
    if (kind == "think") return RGB(242, 232, 213);
    if (kind == "narr") return RGB(207, 200, 184);
    if (kind == "phone") return RGB(143, 214, 194);
    if (kind == "tv" || kind == "screen") return RGB(169, 200, 232);
    if (kind == "radio") return RGB(196, 196, 196);
    const OnChar* c = find_char(speaker);
    if (c) { DWORD col = on_hex_color(c->color, RGB(232, 224, 210)); return col; }
    return RGB(232, 224, 210);
}

std::string Game::role_codex(const std::string& role) const {
    const OnChar* c = find_char(role);
    return c ? c->codex : "";
}
std::string Game::role_special(const std::string& role) const {
    const OnChar* c = find_char(role);
    return c ? c->special : "";
}
bool Game::role_has_portrait(const std::string& role) const {
    if (role.empty() || is_main_alias(role)) return false;
    const OnChar* c = find_char(role);
    return c && !c->codex.empty();
}

void Game::cast_show(const std::string& role_in, const std::string& emote_in, const std::string& pos_in) {
    std::string role = on_trim(role_in);
    if (role.empty()) return;
    if (is_main_alias(role)) {
        mirror_role_ = "我";
        mirror_emote_ = emote_in.empty() ? "平静" : emote_in;
        return;
    }
    if (!role_has_portrait(role)) return;
    std::string pos = pos_in;
    if (pos == "左" || pos == "l" || pos == "L") pos = "left";
    else if (pos == "右" || pos == "r" || pos == "R") pos = "right";
    else if (pos == "中" || pos == "c" || pos == "C" || pos.empty()) pos = "center";
    else if (pos != "left" && pos != "right" && pos != "center") pos = "center";
    for (size_t i = 0; i < cast_.size(); ++i) {
        if (cast_[i].role == role) {
            if (!emote_in.empty()) cast_[i].emote = emote_in;
            cast_[i].pos = pos;
            return;
        }
    }
    if (cast_.size() >= 3) {
        // 替换同位置的人；没有同位置就挤掉最早的一位
        for (size_t i = 0; i < cast_.size(); ++i) if (cast_[i].pos == pos) {
            cast_[i].role = role; cast_[i].emote = emote_in; cast_[i].pos = pos; return;
        }
        cast_.erase(cast_.begin());
    }
    CastMember m;
    m.role = role; m.emote = emote_in; m.pos = pos;
    cast_.push_back(m);
}

void Game::cast_hide(const std::string& role) {
    for (size_t i = 0; i < cast_.size();) {
        if (cast_[i].role == role) cast_.erase(cast_.begin() + i);
        else ++i;
    }
}

// ===================== 语速 =====================
int Game::pace_ms(const std::string& kind) const {
    std::string p = pace_override_;
    if (p.empty()) p = (kind == "think") ? "think" : "calm";
    if (p == "slow") return 55;
    if (p == "fast") return 12;
    if (p == "normal") return 26;
    if (p == "calm") return 26;
    if (p == "think") return 40;
    if (p == "tense") return 16;
    if (p == "numb") return 80;
    if (p == "whisper") return 36;
    return 26;
}
int Game::text_ms() const {
    static const int mul[6] = {100, 180, 135, 100, 72, 45};
    int m = (set_text_speed_ >= 1 && set_text_speed_ <= 5) ? mul[set_text_speed_] : 100;
    int v = cur_ms_ * m / 100;
    // 旁白出字速度是其他台词的 1.5 倍：每字间隔按 2/3 计。
    if (!active_upper_ && lower_kind_ == "narr") v = v * 2 / 3;
    if (v < 1) v = 1;
    return v;
}
int Game::auto_delay_ms() const {
    int base = 1400;
    if (set_auto_speed_ <= 0) base = 2200;
    else if (set_auto_speed_ >= 2) base = 800;
    int chars = cur_page_chars();
    return base + chars * 12;
}
DWORD Game::anim_duration(const std::string& key) {
    if (key == "A01") return 2200;
    if (key == "A02") return 2200;
    if (key == "A03") return 1500;
    if (key == "A04") return 1600;
    if (key == "A05") return 2600;
    if (key == "A06") return 1800;
    if (key == "A07") return 1800;
    if (key == "A08") return 1600;
    if (key == "A09") return 1800;
    if (key == "A10") return 2400;
    if (key == "A11") return 1600;
    if (key == "A12") return 2200;
    if (key == "A13") return 2200;
    if (key == "A14") return 2600;
    if (key == "A15") return 2400;
    if (key == "A16") return 2600;
    return 1500;
}

// ===================== 文本状态 =====================
int Game::lower_maxw(const std::string& kind) const {
    if (kind == "phone" || kind == "tv") return 380;
    if (kind == "screen") return 396;
    if (kind == "radio") return 360;
    return 430;
}
int Game::lower_lineh(const std::string& kind) const {
    (void)kind;
    return 16;
}

std::wstring Game::replace_name(const std::string& s) const {
    std::string out;
    std::string nm = name_.empty() ? std::string(kDefaultName) : name_;
    size_t i = 0;
    while (i < s.size()) {
        if (s.compare(i, 6, "{NAME}") == 0) { out += nm; i += 6; }
        else { out += s[i]; ++i; }
    }
    return u8_to_w(out);
}

void Game::build_text_layouts() {
    if (upper_.active) on_layout_build(frame_, upper_.text, FONT_SMALL, 432, 4, upper_.layout);
    if (lower_.active) on_layout_build(frame_, lower_.text, FONT_SMALL, lower_maxw(lower_kind_.empty() ? "narr" : lower_kind_), 4, lower_.layout);
    if (upper_.page < 0) upper_.page = 0;
    if (upper_.page >= upper_.layout.pages() && upper_.layout.pages() > 0) upper_.page = upper_.layout.pages() - 1;
    if (lower_.page < 0) lower_.page = 0;
    if (lower_.page >= lower_.layout.pages() && lower_.layout.pages() > 0) lower_.page = lower_.layout.pages() - 1;
}

void Game::clear_thought() {
    upper_.active = false;
    upper_.text.clear();
    upper_.layout.clear();
    upper_.page = 0;
    if (active_upper_) active_upper_ = false;
}
void Game::clear_lower() {
    lower_.active = false;
    lower_.text.clear();
    lower_.layout.clear();
    lower_.page = 0;
    lower_kind_.clear();
    lower_speaker_.clear();
    lower_emote_.clear();
    speaker_.clear();
}
void Game::clear_scene_text() { clear_thought(); clear_lower(); }

int Game::cur_page_index() const { return active_upper_ ? upper_.page : lower_.page; }
int Game::cur_pages() const {
    const OnTextLayout& lay = active_upper_ ? upper_.layout : lower_.layout;
    return lay.pages();
}
int Game::cur_page_chars() const {
    const OnTextLayout& lay = active_upper_ ? upper_.layout : lower_.layout;
    int p = cur_page_index();
    if (p < 0 || p >= lay.pages()) return 0;
    return lay.page_chars[p];
}
int Game::cur_reveal() const {
    int chars = cur_page_chars();
    if (chars <= 0) return 0;
    int ms = text_ms();
    if (ms <= 0) return chars;
    // 以无符号回绕计算经过时间：type_start_ = now_ - 1000000 在系统启动不足 16 分钟时
    // 会大于 now_，旧写法把这种情况当成 0，导致开始游戏或继续游戏后始终打不出字。
    DWORD el = now_ - type_start_;
    if (el > 0x7FFFFFFFu) el = 0;
    int r = (int)(el / (DWORD)ms);
    if (r > chars) r = chars;
    return r;
}
bool Game::page_done() const {
    return cur_reveal() >= cur_page_chars();
}

void Game::add_backlog(const std::wstring& nm, const std::wstring& text, DWORD color) {
    BacklogItem it;
    it.name = nm; it.text = text; it.color = color;
    backlog_.push_back(it);
    while (backlog_.size() > 240) backlog_.pop_front();
}

void Game::toast(const std::wstring& t, int ms) {
    toast_ = t;
    toast_until_ = (int)(now_ + (DWORD)ms);
}

// ===================== 设置与进度 =====================
void Game::load_settings() {
    std::string t = read_file(join_path(save_dir(), "settings.ini").c_str());
    if (t.empty()) return;
    std::vector<std::string> lines = on_split(t, '\n');
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string l = on_trim(lines[i]);
        size_t p = l.find('=');
        if (p == std::string::npos) continue;
        std::string k = on_trim(l.substr(0, p)), v = on_trim(l.substr(p + 1));
        int n = on_to_int(v);
        if (k == "fullscreen") set_fullscreen_ = n ? 1 : 0;
        else if (k == "text_speed") set_text_speed_ = n < 1 ? 1 : (n > 5 ? 5 : n);
        else if (k == "auto_speed") set_auto_speed_ = n < 0 ? 0 : (n > 2 ? 2 : n);
        else if (k == "music_vol") set_music_ = n < 0 ? 0 : (n > 100 ? 100 : n);
        else if (k == "sfx_vol") set_sfx_ = n < 0 ? 0 : (n >100 ? 100 : n);
        else if (k == "shake") set_shake_ = n ? 1 : 0;
        else if (k == "flash") set_flash_ = n ? 1 : 0;
    }
}
void Game::save_settings() {
    std::string o = "version=1\n";
    o += "fullscreen=" + std::to_string(set_fullscreen_) + "\n";
    o += "text_speed=" + std::to_string(set_text_speed_) + "\n";
    o += "auto_speed=" + std::to_string(set_auto_speed_) + "\n";
    o += "music_vol=" + std::to_string(set_music_) + "\n";
    o += "sfx_vol=" + std::to_string(set_sfx_) + "\n";
    o += "shake=" + std::to_string(set_shake_) + "\n";
    o += "flash=" + std::to_string(set_flash_) + "\n";
    write_atomic(join_path(save_dir(), "settings.ini"), o);
}
void Game::apply_settings() {
    audio::set_music_volume(set_music_);
    audio::set_sfx_volume(set_sfx_);
}

void Game::load_progress() {
    unlocked_.clear();
    std::string t = read_file(join_path(save_dir(), "progress.ini").c_str());
    if (t.empty()) return;
    std::vector<std::string> lines = on_split(t, '\n');
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string l = on_trim(lines[i]);
        if (l.compare(0, 7, "ending=") == 0) {
            std::string id = on_trim(l.substr(7));
            if (!id.empty()) unlocked_.insert(id);
        }
    }
}
void Game::save_progress() {
    std::string o = "version=1\n";
    for (std::set<std::string>::iterator it = unlocked_.begin(); it != unlocked_.end(); ++it)
        o += "ending=" + *it + "\n";
    write_atomic(join_path(save_dir(), "progress.ini"), o);
}
void Game::apply_ending_unlock(const std::string& id) {
    if (id.empty()) return;
    if (!data_.endings.empty() && !data_.find_ending(id)) return;
    if (unlocked_.insert(id).second) save_progress();
}

// ===================== 存档 =====================
std::string Game::preview_text() const {
    std::wstring t = lower_.active ? lower_.text : upper_.text;
    if (t.size() > 40) t = t.substr(0, 40) + W("…");
    std::string s = w_to_u8(t);
    if (s.empty()) s = chapter_number_ + " " + chapter_title_;
    return s;
}

OnSave Game::make_save(int pc, const std::string& preview_override) const {
    OnSave s;
    s.pc = pc; s.mode = mode_; s.name = name_; s.playtime = playtime_ms_;
    s.chapter_id = chapter_id_; s.chapter_number = chapter_number_;
    s.chapter_title = chapter_title_; s.time_label = time_label_;
    s.bg = bg_; s.bgm = bgm_;
    for (size_t i = 0; i < cast_.size(); ++i)
        s.cast.push_back(cast_[i].role + "|" + cast_[i].emote + "|" + cast_[i].pos);
    s.mirror_role = mirror_role_; s.mirror_emote = mirror_emote_;
    s.upper_text = w_to_u8(upper_.text); s.lower_text = w_to_u8(lower_.text);
    s.upper_page = upper_.page; s.lower_page = lower_.page;
    s.active_upper = active_upper_ ? 1 : 0;
    s.lower_kind = lower_kind_; s.lower_speaker = lower_speaker_; s.lower_emote = lower_emote_;
    {
        char buf[16];
        sprintf(buf, "%06X", (unsigned)lower_color_);
        s.lower_color = buf;
    }
    s.ending_id = ending_id_; s.ending_title = ending_title_; s.ending_kind = ending_kind_;
    s.t15_played = t15_played_ ? 1 : 0;
    s.vars = vars_;
    s.preview = preview_override.empty() ? preview_text() : preview_override;
    s.stamp = stamp_now();
    return s;
}

void Game::write_slot(int slot, int pc, const std::string& preview_override, bool from_auto_ok) {
    (void)from_auto_ok;
    OnSave s = make_save(pc, preview_override);
    std::string path = save_path(slot);
    if (!write_atomic(path, on_save_serialize(s))) {
        toast(W("保存失败，存档目录不可写。请检查磁盘或改用可写目录。"));
        return;
    }
    if (slot < 0) { auto_valid_ = true; auto_info_ = s; }
    else if (slot / 20 == save_page_) {
        int c = slot % 20;
        if ((int)page_saves_.size() != 20) { page_saves_.assign(20, OnSave()); page_valid_.assign(20, false); }
        page_saves_[c] = s;
        page_valid_[c] = true;
    }
}

void Game::refresh_page() {
    // 读档界面按 load_page_ 读取，存档界面才用 save_page_。
    // 此前固定用 save_page_，保存后翻过别的页再去读档，会把读档页刷新成空页或错页。
    int page = (screen_ == SCR_LOAD) ? load_page_ : save_page_;
    page_saves_.assign(20, OnSave());
    page_valid_.assign(20, false);
    for (int c = 0; c < 20; ++c) {
        std::string p = save_path(page * 20 + c);
        std::string t = read_file(p.c_str());
        if (t.empty()) continue;
        OnSave s;
        if (on_save_parse(t, s)) { page_saves_[c] = s; page_valid_[c] = true; }
    }
    auto_valid_ = false;
    {
        std::string t = read_file(save_path(-1).c_str());
        if (!t.empty()) {
            OnSave s;
            if (on_save_parse(t, s)) { auto_valid_ = true; auto_info_ = s; }
        }
    }
}

bool Game::find_latest_save(std::string& path) const {
    bool any = false;
    uint64_t best = 0;
    for (int slot = -1; slot < 300; ++slot) {
        std::string p = save_path(slot);
        uint64_t t = file_mtime_ms(p.c_str());
        if (t == 0) continue;
        if (!any || t >= best) {
            any = true; best = t; path = p;
        }
    }
    return any;
}

bool Game::load_path(const std::string& path) {
    std::string t = read_file(path.c_str());
    OnSave s;
    if (t.empty() || !on_save_parse(t, s) || s.pc < 0 || s.pc >= (int)data_.cmds.size()) {
        write_error_log("save load failed: " + path);
        toast(W("存档损坏，原文件未改动。可以换一个存档，或重新开始。"), 2600);
        return false;
    }
    apply_save(s);
    return true;
}

bool Game::load_slot(int slot) {
    return load_path(save_path(slot));
}

void Game::apply_save(const OnSave& s) {
    vars_ = s.vars;
    name_ = s.name.empty() ? std::string(kDefaultName) : s.name;
    playtime_ms_ = s.playtime;
    playtime_last_ = now_;
    chapter_id_ = s.chapter_id; chapter_number_ = s.chapter_number;
    chapter_title_ = s.chapter_title; time_label_ = s.time_label;
    bg_ = s.bg; bgm_ = s.bgm;
    audio::set_mood((bgm_.empty() || bgm_ == "none") ? "none" : bgm_);
    cast_.clear();
    for (size_t i = 0; i < s.cast.size(); ++i) {
        std::vector<std::string> p = on_split(s.cast[i], '|');
        if (p.size() >= 3) {
            CastMember m; m.role = p[0]; m.emote = p[1]; m.pos = p[2];
            cast_.push_back(m);
        }
    }
    mirror_role_ = s.mirror_role; mirror_emote_ = s.mirror_emote;
    lower_kind_ = s.lower_kind; lower_speaker_ = s.lower_speaker; lower_emote_ = s.lower_emote;
    lower_color_ = on_hex_color(s.lower_color, RGB(232, 224, 210));
    upper_.active = !s.upper_text.empty(); upper_.text = u8_to_w(s.upper_text); upper_.page = s.upper_page;
    upper_.layout.clear();
    lower_.active = !s.lower_text.empty(); lower_.text = u8_to_w(s.lower_text); lower_.page = s.lower_page;
    lower_.layout.clear();
    build_text_layouts();
    active_upper_ = s.active_upper != 0;
    if (active_upper_ && upper_.layout.pages() == 0) active_upper_ = false;
    if (!active_upper_ && lower_.layout.pages() == 0 && upper_.layout.pages() > 0) active_upper_ = true;
    mode_ = s.mode; ending_id_ = s.ending_id; ending_title_ = s.ending_title;
    ending_kind_ = s.ending_kind; t15_played_ = s.t15_played != 0;
    pc_ = s.pc;
    reading_mode_ = false;
    waiting_ = false;
    fade_active_ = false;
    black_alpha_ = 0;
    anim_.clear();
    shake_dur_ = 0; flash_dur_ = 0;
    auto_mode_ = false; skip_mode_ = false;
    was_done_ = true;
    type_start_ = now_ - 1000000;
    cur_ms_ = 26;
    pace_override_.clear();
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    nav_stack_.clear();
    confirm_slot_ = -1;
    backlog_.clear();
    backlog_scroll_ = 0;
    ending_scroll_ = 0; ending_scroll_max_ = 0;
    toast_until_ = 0;
    if (pc_ < 0 || pc_ >= (int)data_.cmds.size()) { go_title(); return; }
    const OnCmd& c = data_.cmds[pc_];
    if (c.op == "say") {
        speaker_ = (lower_kind_ == "say") ? lower_speaker_ : "";
        screen_ = SCR_STORY;
    } else if (c.op == "choice") {
        screen_ = SCR_STORY;
        enter_choice(pc_);
    } else if (c.op == "puzzle") {
        screen_ = SCR_STORY;
        enter_puzzle(pc_);
    } else {
        screen_ = SCR_STORY;
        exec_until_wait();
    }
}

// ===================== 导航 =====================
void Game::push_screen(int next) {
    nav_stack_.push_back(screen_);
    screen_ = next;
}
void Game::pop_screen() {
    if (nav_stack_.empty()) { go_title(); return; }
    int p = nav_stack_.back();
    nav_stack_.pop_back();
    screen_ = p;
    confirm_slot_ = -1;
    if (screen_ == SCR_TITLE) refresh_continue();
    if (screen_ == SCR_MENU) menu_sel_ = 0;
}
void Game::refresh_continue() {
    std::string p;
    has_continue_ = find_latest_save(p);
}
void Game::enter_title() {
    screen_ = SCR_TITLE;
    title_sel_ = 0;
    // 标题页左侧旧镜固定为主角的镜中像（血污），不再随机抽取其他状态。
    title_mirror_emote_ = "血污";
    nav_stack_.clear();
    mode_ = MODE_STORY;
    reading_mode_ = false;
    auto_mode_ = false;
    skip_mode_ = false;
    hold_skip_ = false;
    auto_due_ = 0;
    waiting_ = false;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    confirm_slot_ = -1;
    toast_until_ = 0;
    anim_.clear();
    fade_active_ = false;
    black_alpha_ = 0;
    shake_dur_ = 0;
    flash_dur_ = 0;
    // 主菜单配乐 T15；无配乐包缺少该文件时自动静音。
    audio::set_mood("T15");
    bgm_ = "T15";
    title_err_ = false;
    title_fx_t0_ = now_ ? now_ : now_ms();
    title_next_fx_ = 0;
#if ON_HAS_UPDATE
    // 每次运行首次进入主菜单时在后台查一次更新，发现新版本只在主菜单左上角提示，
    // 是否下载由玩家在“设置 → 检查更新”里决定。
    if (!upd_auto_started_) {
        upd_auto_started_ = true;
        upd::check_async(ON_VERSION);
        upd_auto_pending_ = true;
    }
#endif
    refresh_continue();
}
void Game::go_title() { enter_title(); }

void Game::open_menu() {
    if (screen_ != SCR_STORY && screen_ != SCR_CHOICE) return;
    menu_prev_ = screen_;
    menu_sel_ = 0;
    push_screen(SCR_MENU);
    confirm_slot_ = -1;
}
#if ON_HAS_UPDATE
static std::string upd_clean_name(const std::string& n) {
    std::string o;
    for (size_t i = 0; i < n.size(); ++i) {
        char c = n[i];
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') continue;
        o += c;
    }
    if (o.empty()) o = "OldName-update.bin";
    return o;
}
static std::string upd_default_name() {
#ifdef __ANDROID__
    return "OldName-update.apk";
#else
    return "OldName-update-setup.exe";
#endif
}
static std::string upd_make_path(const std::string& asset_name) {
    return upd::download_dir() + "/" + upd_clean_name(asset_name.empty() ? upd_default_name() : asset_name);
}
#endif

void Game::open_update() {
#if ON_HAS_UPDATE
    if (screen_ == SCR_UPDATE) return;
    push_screen(SCR_UPDATE);
    start_update_check();
#endif
}

void Game::start_update_check() {
#if ON_HAS_UPDATE
    upd_auto_pending_ = false;
    upd_state_ = 1;
    upd_msg_.clear();
    upd_tag_.clear(); upd_url_.clear(); upd_asset_name_.clear(); upd_asset_url_.clear(); upd_asset_sha256_.clear();
    upd_delta_url_.clear(); upd_delta_sha256_.clear(); upd_delta_size_ = 0; upd_use_delta_ = false;
    upd_is_latest_ = false;
    upd_got_ = 0; upd_size_ = 0;
    // 正在检查时 check_async 复用已有任务，这里直接轮询那份结果。
    upd::check_async(ON_VERSION);
#endif
}

void Game::update_tick() {
#if ON_HAS_UPDATE
    if (upd_state_ == 1) {
        upd::Result r;
        int st = upd::check_poll(r);
        if (st == 2) {
            upd_tag_ = r.tag; upd_url_ = r.html_url;
            upd_asset_name_ = r.asset_name; upd_asset_url_ = r.asset_url; upd_asset_sha256_ = r.asset_sha256;
            upd_delta_url_ = r.delta_url; upd_delta_sha256_ = r.delta_sha256; upd_delta_size_ = r.delta_size;
            upd_state_ = (upd::compare_version(r.tag, ON_VERSION) > 0) ? 3 : 2;
            // 无论自动检查还是手动检查，只要发现新版本就保留主菜单提示；确认已是最新则记下最新标记。
            upd_title_hint_ = (upd_state_ == 3);
            upd_is_latest_ = (upd_state_ == 2);
        } else if (st == 3) {
            upd_state_ = 4;
            upd_msg_ = r.note.empty() ? "网络不可用" : r.note;
        }
    } else if (upd_state_ == 5) {
        long long got = 0, total = 0;
        std::string err;
        int st = upd::download_poll(got, total, err);
        if (st != 0) {  // 0 表示没有下载任务（截图/调试态），保留当前显示值
            upd_got_ = got;
            if (total > 0) upd_size_ = total;
            if (st == 2) upd_state_ = 6;
            else if (st == 3) { upd_state_ = 7; upd_msg_ = err.empty() ? "下载失败" : err; }
        }
    }
    if (upd_auto_pending_) {
        upd::Result r;
        int st = upd::check_poll(r);
        if (st == 2 || st == 3) {
            upd_auto_pending_ = false;
            if (st == 2) {
                bool newer = upd::compare_version(r.tag, ON_VERSION) > 0;
                upd_title_hint_ = newer;
                upd_is_latest_ = !newer;
                if (newer) {
                    upd_tag_ = r.tag; upd_url_ = r.html_url;
                    upd_asset_name_ = r.asset_name; upd_asset_url_ = r.asset_url; upd_asset_sha256_ = r.asset_sha256;
                    upd_delta_url_ = r.delta_url; upd_delta_sha256_ = r.delta_sha256; upd_delta_size_ = r.delta_size;
                }
            }
        }
    }
#endif
}

// 开始下载更新：Windows 优先下载差量包（只替换有变化的文件，不重新安装），
// 没有差量信息时退回完整安装包；Android 始终下载 APK。
void Game::start_update_download(bool allow_delta) {
#if ON_HAS_UPDATE
    std::string url, sha, name;
#ifdef __ANDROID__
    (void)allow_delta;
    url = upd_asset_url_; sha = upd_asset_sha256_; name = upd_asset_name_;
    upd_use_delta_ = false;
#else
    if (allow_delta && !upd_delta_url_.empty() && !upd_delta_sha256_.empty()) {
        url = upd_delta_url_; sha = upd_delta_sha256_;
        size_t sl = url.rfind('/');
        name = (sl == std::string::npos) ? std::string("OldName-delta.zip") : url.substr(sl + 1);
        upd_use_delta_ = true;
    } else {
        url = upd_asset_url_; sha = upd_asset_sha256_; name = upd_asset_name_;
        upd_use_delta_ = false;
    }
#endif
    upd_got_ = 0; upd_size_ = 0; upd_msg_.clear();
    if (url.empty()) { upd_state_ = 7; upd_msg_ = "没有可下载的更新包"; return; }
    if (sha.empty()) { upd_state_ = 7; upd_msg_ = "缺少 SHA256 校验值，无法校验更新包，请打开发布页下载"; return; }
    upd_path_ = upd_make_path(name);
    if (upd::download_async(url, upd_path_, 0, sha)) upd_state_ = 5;
    else { upd_state_ = 7; upd_msg_ = "无法开始下载"; }
#endif
}

void Game::update_action(int slot) {
#if ON_HAS_UPDATE
    std::string page = upd_url_.empty() ? ("https://github.com/te-cl/OldName/releases/tag/v" + std::string(ON_VERSION)) : upd_url_;
    switch (upd_state_) {
    case 1:
    case 5:
        // 检查或下载进行中只开放“打开发布页”和“返回”，不卡住界面。
        if (slot == 1) upd::open_url(page);
        else if (slot == 2) pop_screen();
        break;
    case 2:
        if (slot == 0) start_update_check();
        else if (slot == 1) upd::open_url(page);
        else pop_screen();
        break;
    case 3:
        if (slot == 0) {
            start_update_download(true);
        } else if (slot == 1) upd::open_url(page);
        else pop_screen();
        break;
    case 4:
        if (slot == 0) start_update_check();
        else if (slot == 1) upd::open_url(page);
        else pop_screen();
        break;
    case 6:
        if (slot == 0) {
            if (upd_path_.empty()) break;
#ifdef __ANDROID__
            int r = upd::run_installer(upd_path_);
            if (r == 1) {
                toast(W("请在系统设置中允许安装未知应用，返回后再点一次。"), 2800);
            } else if (r != 0) {
                upd_state_ = 7; upd_msg_ = "无法启动安装程序";
            }
#else
            if (upd_use_delta_) {
                std::string ver = upd_tag_;
                if (!ver.empty() && (ver[0] == 'v' || ver[0] == 'V')) ver = ver.substr(1);
                std::string err;
                int r = upd::delta_apply(upd_path_, exe_dir(), ver, err);
                if (r == 0) {
                    // 差量包已替换数据文件并排好重启脚本，退出后由脚本替换 OldName.exe 并重新打开。
                    quit_ = true;
                } else if (r == -2) {
                    toast(W("本机版本过旧，改为下载完整安装包"), 2600);
                    start_update_download(false);
                } else {
                    upd_state_ = 7;
                    upd_msg_ = err.empty() ? "差量更新失败" : err;
                }
            } else {
                int r = upd::run_installer(upd_path_);
                if (r == 0) quit_ = true;  // 完整安装包接管，退出本程序
                else { upd_state_ = 7; upd_msg_ = "无法启动安装程序"; }
            }
#endif
        } else if (slot == 1) {
#ifdef __ANDROID__
            // 安卓：再下一次同一个安装包
            if (!upd_asset_url_.empty()) {
                if (upd_path_.empty()) upd_path_ = upd_make_path(upd_asset_name_);
                upd_got_ = 0; upd_size_ = 0; upd_msg_.clear();
                if (upd::download_async(upd_asset_url_, upd_path_, 0, upd_asset_sha256_)) upd_state_ = 5;
                else { upd_state_ = 7; upd_msg_ = "无法开始下载"; }
            }
#else
            upd::reveal_file(upd_path_);
#endif
        } else pop_screen();
        break;
    case 7:
        if (slot == 0) {
            if (!upd_delta_url_.empty() || !upd_asset_url_.empty())
                start_update_download(upd_use_delta_);
            else start_update_check();
        } else if (slot == 1) upd::open_url(page);
        else pop_screen();
        break;
    default:
        if (slot == 2) pop_screen();
        break;
    }
#endif
}

void Game::mouse_update(int x, int y) {
#if ON_HAS_UPDATE
    int s = on_hit_update(x, y);
    if (s >= 0) update_action(s);
#else
    (void)x; (void)y;
#endif
}

void Game::key_update(int vk) {
#if ON_HAS_UPDATE
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    if (vk == VK_RETURN || vk == VK_SPACE) update_action(0);
#else
    (void)vk;
#endif
}

void Game::open_more() {
    if (screen_ != SCR_STORY && screen_ != SCR_CHOICE) return;
    push_screen(SCR_MORE);
}

void Game::story_bar_action(int b) {
    switch (b) {
    case 0:
        auto_mode_ = !auto_mode_;
        auto_due_ = 0;
        if (auto_mode_) { skip_mode_ = false; was_done_ = false; }
        toast(auto_mode_ ? W("自动播放：开") : W("自动播放：关"), 1000);
        break;
    case 1:
        // 快进是按住生效：按下走 press_at，抬起走 release_press，单击不切换。
        break;
    case 2: open_backlog(); break;
    case 3: open_more(); break;
    default: break;
    }
}

// 触屏按下：落在“快进”上就进入按住快进，其它按钮在抬起时按单击处理。
void Game::press_at(int x, int y) {
    if (screen_ != SCR_STORY && screen_ != SCR_CHOICE) return;
    if (on_hit_story_bar(x, y) == 1) {
        hold_skip_ = true;
        skip_at_ = 0;
        type_start_ = now_ - 1000000;
    }
}

void Game::release_press() { hold_skip_ = false; }

void Game::open_load(bool from_menu) {
    (void)from_menu;
    push_screen(SCR_LOAD);
    load_page_ = 0; load_sel_ = 0; confirm_slot_ = -1; load_note_.clear();
    refresh_page();
    if (!auto_valid_) {
        for (int c = 0; c < 20; ++c) if (page_valid_[c]) { load_sel_ = c + 1; break; }
    }
}
void Game::open_save() {
    if (mode_ != MODE_STORY || reading_mode_) return;
    push_screen(SCR_SAVE);
    save_page_ = 0; save_sel_ = 0; confirm_slot_ = -1;
    refresh_page();
}
void Game::open_settings() {
    push_screen(SCR_SETTINGS);
    settings_sel_ = 0;
}
void Game::open_help() {
    push_screen(SCR_HELP);
    help_page_ = 0;
}
void Game::open_endings() {
    push_screen(SCR_ENDINGS);
}
void Game::open_chapters() {
    push_screen(SCR_CHAPTERS);
    chapter_sel_ = 0;
}
void Game::open_backlog() {
    // 回顾可以从正文、选择或游戏内菜单打开；菜单项“回顾”在 SCR_MENU 下调用。
    if (screen_ != SCR_STORY && screen_ != SCR_CHOICE && screen_ != SCR_MENU) return;
    push_screen(SCR_BACKLOG);
    backlog_scroll_ = 0;
}

void Game::menu_items(std::vector<std::wstring>& out) const {
    static const char* items[ON_MENU_COUNT] = {"继续", "存档", "读档", "自动", "快进", "回顾", "设置", "返回主菜单"};
    out.clear();
    for (int i = 0; i < ON_MENU_COUNT; ++i) {
        std::string s = items[i];
        if (i == 3 && auto_mode_) s += "（开）";
        if (i == 4 && skip_mode_) s += "（开）";
        out.push_back(u8_to_w(s.c_str()));
    }
}

void Game::activate_title(int item) {
    switch (item) {
    case 0: start_new_game(); break;
    case 1: if (has_continue_) continue_game(); break;
    case 2: open_load(false); break;
    case 3: open_chapters(); break;
    case 4: open_endings(); break;
    case 5: open_settings(); break;
    case 6: open_help(); break;
    case 7:
#ifdef _WIN32
        quit_ = true;
#endif
        break;
    default: break;
    }
}

void Game::activate_menu(int item) {
    switch (item) {
    case 0: pop_screen(); break;
    case 1:
        if (mode_ == MODE_STORY && !reading_mode_) open_save();
        else toast(W("当前状态不能手动存档。"));
        break;
    case 2: open_load(true); break;
    case 3: auto_mode_ = !auto_mode_; auto_due_ = 0; if (auto_mode_) skip_mode_ = false; was_done_ = false; pop_screen(); break;
    case 4: skip_mode_ = !skip_mode_; if (skip_mode_) auto_mode_ = false; skip_at_ = now_; pop_screen(); break;
    case 5: open_backlog(); break;
    case 6: open_settings(); break;
    case 7: go_title(); break;
    default: break;
    }
}

void Game::activate_ending_result(int item) {
    if (item == 0) go_title();
    else if (item == 1) open_load(false);
}
void Game::activate_result(int item) { activate_ending_result(item); }
void Game::activate_ending_card() { advance(); }

void Game::activate_settings(int item) {
    if (item == SET_BACK) { pop_screen(); return; }
    adjust_setting(item, +1);
}

void Game::adjust_setting(int item, int dir, bool wrap) {
    switch (item) {
    case SET_FULLSCREEN:
        fullscreen_ = !fullscreen_;
        set_fullscreen_ = fullscreen_ ? 1 : 0;
        if (hwnd_) set_window_fullscreen(fullscreen_);
        break;
    case SET_TEXTSPEED:
        if (wrap) {
            set_text_speed_ = (set_text_speed_ % 5) + 1;  // 1..5 循环
            break;
        }
        set_text_speed_ += dir;
        if (set_text_speed_ < 1) set_text_speed_ = 1;
        if (set_text_speed_ > 5) set_text_speed_ = 5;
        break;
    case SET_AUTOSPEED:
        if (wrap) {
            set_auto_speed_ = (set_auto_speed_ + 1) % 3;  // 0..2 循环
            break;
        }
        set_auto_speed_ += dir;
        if (set_auto_speed_ < 0) set_auto_speed_ = 0;
        if (set_auto_speed_ > 2) set_auto_speed_ = 2;
        break;
    case SET_MUSIC:
        set_music_ += dir * 10;
        if (wrap) {
            if (set_music_ > 100) set_music_ = 0;
            if (set_music_ < 0) set_music_ = 100;
        } else {
            if (set_music_ < 0) set_music_ = 0;
            if (set_music_ > 100) set_music_ = 100;
        }
        audio::set_music_volume(set_music_);
        break;
    case SET_SFX:
        set_sfx_ += dir * 10;
        if (wrap) {
            if (set_sfx_ > 100) set_sfx_ = 0;
            if (set_sfx_ < 0) set_sfx_ = 100;
        } else {
            if (set_sfx_ < 0) set_sfx_ = 0;
            if (set_sfx_ > 100) set_sfx_ = 100;
        }
        audio::set_sfx_volume(set_sfx_);
        break;
    case SET_SHAKE: set_shake_ = set_shake_ ? 0 : 1; break;
    case SET_FLASH: set_flash_ = set_flash_ ? 0 : 1; break;
#if ON_HAS_UPDATE
    case SET_CHECKUPDATE: open_update(); break;
    case SET_CHANGELOG:
        push_screen(SCR_CHANGELOG);
        changelog_page_ = 0;
        break;
#endif
    default: break;
    }
    save_settings();
}

// ===================== 流程 =====================
int Game::resolve_target(const std::string& t) const {
    std::map<std::string, int>::const_iterator it = data_.labels.find(t);
    if (it != data_.labels.end()) return it->second;
    it = data_.chapters.find(t);
    if (it != data_.chapters.end()) return it->second;
    return -1;
}

void Game::start_new_game() {
    vars_.clear();
    name_ = kDefaultName;
    playtime_ms_ = 0;
    playtime_last_ = now_;
    mode_ = MODE_STORY;
    reading_mode_ = false;
    chapter_id_.clear(); chapter_number_.clear(); chapter_title_.clear(); time_label_ = "过去";
    bg_ = "BG00"; bgm_ = "none";
    audio::set_mood("none");
    cast_.clear();
    mirror_role_.clear(); mirror_emote_.clear();
    speaker_.clear();
    upper_ = LineState(); lower_ = LineState();
    active_upper_ = false;
    lower_kind_.clear(); lower_speaker_.clear(); lower_emote_.clear();
    lower_color_ = RGB(232, 224, 210);
    backlog_.clear(); backlog_scroll_ = 0;
    anim_.clear(); anim_start_ = 0; anim_dur_ = 0;
    shake_dur_ = 0; flash_dur_ = 0; fade_active_ = false; black_alpha_ = 0;
    auto_mode_ = false; skip_mode_ = false; ctrl_held_ = false;
    pace_override_.clear();
    ending_id_.clear(); ending_title_.clear(); ending_kind_ = 0;
    t15_played_ = false; be_t15_violation_ = false;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    nav_stack_.clear();
    waiting_ = false;
    confirm_slot_ = -1;
    toast_until_ = 0;
    disc_text_ = W("本故事纯属虚构，与现实中一切人物、团体、事件无关。如有雷同，纯属巧合。本作不代表作者或任何人及组织的政治立场等一切观点态度。");
    pc_ = 0;
    if (!data_.cmds.empty()) {
        const OnCmd& c0 = data_.cmds[0];
        if (c0.op == "disclaimer") {
            std::string tx = on_join_from(c0.args, 0, "|");
            if (!tx.empty()) disc_text_ = u8_to_w(tx);
            pc_ = 1;
        }
    }
    screen_ = SCR_DISCLAIMER;
    card_start_ = now_;
    started_ = true;
}

void Game::start_chapter_reading(const std::string& ch) {
    std::map<std::string, int>::const_iterator it = data_.chapters.find(ch);
    if (it == data_.chapters.end()) { toast(W("这一章没有找到。")); return; }
    vars_.clear();
    name_ = kDefaultName;
    playtime_ms_ = 0;
    playtime_last_ = now_;
    mode_ = MODE_STORY;
    reading_mode_ = true;
    bg_ = "BG00"; bgm_ = "none";
    audio::set_mood("none");
    cast_.clear();
    mirror_role_.clear(); mirror_emote_.clear();
    speaker_.clear();
    upper_ = LineState(); lower_ = LineState();
    active_upper_ = false;
    backlog_.clear(); backlog_scroll_ = 0;
    anim_.clear(); shake_dur_ = 0; flash_dur_ = 0; fade_active_ = false; black_alpha_ = 0;
    auto_mode_ = false; skip_mode_ = false;
    pace_override_.clear();
    ending_id_.clear(); ending_title_.clear(); ending_kind_ = 0;
    t15_played_ = false; be_t15_violation_ = false;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    nav_stack_.clear();
    waiting_ = false; confirm_slot_ = -1; toast_until_ = 0;
    pc_ = it->second;
    screen_ = SCR_STORY;
    exec_until_wait();
}

void Game::continue_game() {
    std::string p;
    if (!find_latest_save(p)) { toast(W("没有可以继续的存档。")); has_continue_ = false; return; }
    load_path(p);
}

void Game::advance() {
    switch (screen_) {
    case SCR_DISCLAIMER:
        screen_ = SCR_STORY;
        exec_until_wait();
        break;
    case SCR_CHAPTER:
        pc_ = chapter_next_;
        screen_ = SCR_STORY;
        exec_until_wait();
        break;
    case SCR_EPIGRAPH:
        if (gunquote_ && gunquote_page_ + 1 < epigraph_layout_.pages()) {
            ++gunquote_page_;
            card_start_ = now_;
            break;
        }
        gunquote_ = false;
        screen_ = SCR_STORY;
        exec_until_wait();
        break;
    case SCR_ENDING_CARD:
        screen_ = SCR_STORY;
        exec_until_wait();
        break;
    case SCR_STORY:
        advance_story();
        break;
    case SCR_ENDING_RESULT:
        activate_ending_result(ending_result_sel_);
        break;
    default:
        break;
    }
}

void Game::advance_story() {
    if (screen_ != SCR_STORY || waiting_) return;
    if (!page_done()) { type_start_ = now_ - 1000000; return; }
    int p = active_upper_ ? upper_.page : lower_.page;
    const OnTextLayout& lay = active_upper_ ? upper_.layout : lower_.layout;
    if (p + 1 < lay.pages()) {
        if (active_upper_) upper_.page = p + 1;
        else lower_.page = p + 1;
        type_start_ = now_;
        was_done_ = false;
        auto_at_ = now_;
        auto_due_ = 0;
        return;
    }
    ++pc_;
    exec_until_wait();
}

void Game::enter_chapter(int idx) {
    const OnCmd& c = data_.cmds[idx];
    chapter_id_ = c.args.size() > 0 ? c.args[0] : "";
    chapter_number_ = c.args.size() > 1 ? c.args[1] : "";
    chapter_title_ = c.args.size() > 2 ? c.args[2] : "";
    time_label_ = on_time_label(c.args.size() > 3 ? c.args[3] : "");
    bg_ = "BG00";
    bgm_ = "none";
    audio::set_mood("none");
    if (!reading_mode_ && mode_ == MODE_STORY) {
        write_slot(-1, idx, chapter_number_ + " " + chapter_title_);
    }
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    clear_scene_text();
    cast_.clear();
    mirror_role_.clear(); mirror_emote_.clear();
    speaker_.clear();
    anim_.clear();
    shake_dur_ = 0; flash_dur_ = 0;
    fade_active_ = false; black_alpha_ = 0;
    skip_mode_ = false;
    screen_ = SCR_CHAPTER;
    card_start_ = now_;
    pc_ = idx;
    chapter_next_ = idx + 1;
}

void Game::enter_epigraph(int idx) {
    const OnCmd& c = data_.cmds[idx];
    epigraph_quote_ = c.args.size() > 0 ? u8_to_w(c.args[0]) : std::wstring();
    epigraph_source_ = c.args.size() > 1 ? u8_to_w(c.args[1]) : std::wstring();
    gunquote_ = false;
    gunquote_no_ = 0;
    gunquote_page_ = 0;
    pc_ = idx + 1;
    screen_ = SCR_EPIGRAPH;
    card_start_ = now_;
    skip_mode_ = false;
}

void Game::enter_gunquote(int idx) {
    const OnCmd& c = data_.cmds[idx];
    epigraph_quote_ = c.args.size() > 0 ? u8_to_w(c.args[0]) : std::wstring();
    epigraph_source_ = c.args.size() > 1 ? u8_to_w(on_join_from(c.args, 1, "|")) : std::wstring();
    gunquote_ = true;
    gunquote_no_ = 0;
    for (int i = 0; i <= idx && i < (int)data_.cmds.size(); ++i)
        if (data_.cmds[i].op == "gunquote") ++gunquote_no_;
    pc_ = idx + 1;
    screen_ = SCR_EPIGRAPH;
    card_start_ = now_;
    skip_mode_ = false;
    build_gunquote_layout();
}

// 优先用 12px 正文字体，约 100 字也能在 4 行内放下；异常长文本退到 10px，
// 再放不下就分页（advance 会先翻页再退出），不截断。
void Game::build_gunquote_layout() {
    gunquote_page_ = 0;
    epigraph_font_ = FONT_SMALL;
    on_layout_build(frame_, epigraph_quote_, FONT_SMALL, 392, 9, epigraph_layout_);
    if (epigraph_layout_.pages() > 1) {
        epigraph_font_ = FONT_TINY;
        on_layout_build(frame_, epigraph_quote_, FONT_TINY, 404, 16, epigraph_layout_);
    }
}

void Game::enter_disclaimer(int idx, const std::string& text) {
    disc_text_ = u8_to_w(text);
    gunquote_ = false;
    pc_ = idx + 1;
    screen_ = SCR_DISCLAIMER;
    card_start_ = now_;
}

void Game::start_think(const std::wstring& wt) {
    upper_.text = wt;
    upper_.page = 0;
    upper_.active = true;
    active_upper_ = true;
    on_layout_build(frame_, upper_.text, FONT_SMALL, 432, 4, upper_.layout);
}

void Game::start_lower(const std::string& kind, const std::string& speaker, const std::string& emote,
                       const std::wstring& wt) {
    lower_kind_ = kind;
    lower_speaker_ = speaker;
    lower_emote_ = emote;
    lower_color_ = color_for(kind, speaker);
    lower_.text = wt;
    lower_.page = 0;
    lower_.active = true;
    active_upper_ = false;
    on_layout_build(frame_, lower_.text, FONT_SMALL, lower_maxw(kind), 4, lower_.layout);
}

void Game::start_say(int idx) {
    const OnCmd& c = data_.cmds[idx];
    std::string kind = c.args.size() > 0 ? c.args[0] : "narr";
    std::string sp = c.args.size() > 1 ? c.args[1] : "";
    std::string em = c.args.size() > 2 ? c.args[2] : "";
    std::string text = on_join_from(c.args, 3, "|");
    std::wstring wt = replace_name(text);
    if (kind != "narr" && kind != "think" && kind != "say" && kind != "phone" && kind != "tv" &&
        kind != "screen" && kind != "radio") kind = "say";
    pc_ = idx;
    cur_ms_ = pace_ms(kind);
    type_start_ = now_;
    waiting_ = false;
    was_done_ = false;
    auto_at_ = now_;
    auto_due_ = 0;
    skip_at_ = now_;
    if (kind == "think") {
        start_think(wt);
        screen_ = SCR_STORY;
        return;
    }
    if (kind == "say") {
        speaker_ = sp;
        if (role_has_portrait(sp)) {
            bool found = false;
            for (size_t i = 0; i < cast_.size(); ++i) {
                if (cast_[i].role == sp) {
                    if (!em.empty()) cast_[i].emote = em;
                    found = true;
                    break;
                }
            }
            if (!found && cast_.size() < 3) {
                std::string pos = "center";
                bool c_used = false, l_used = false, r_used = false;
                for (size_t i = 0; i < cast_.size(); ++i) {
                    if (cast_[i].pos == "center") c_used = true;
                    else if (cast_[i].pos == "left") l_used = true;
                    else if (cast_[i].pos == "right") r_used = true;
                }
                if (!c_used) pos = "center";
                else if (!l_used) pos = "left";
                else if (!r_used) pos = "right";
                cast_show(sp, em, pos);
            }
        }
    } else {
        speaker_.clear();
    }
    start_lower(kind, sp, em, wt);
    std::wstring nm;
    if (kind == "phone" || kind == "tv" || kind == "screen" || kind == "radio")
        nm = u8_to_w(display_name(sp).c_str());
    else
        nm = u8_to_w(display_name(sp).c_str());
    add_backlog(nm, wt, lower_color_);
    screen_ = SCR_STORY;
}

void Game::enter_choice(int idx) {
    const OnCmd& c = data_.cmds[idx];
    pc_ = idx;
    choice_prompt_ = c.args.size() > 0 ? replace_name(c.args[0]) : std::wstring();
    choice_id_ = c.args.size() > 1 ? c.args[1] : "";
    choice_opts_.clear();
    choice_enabled_.clear();
    for (int k = idx + 1; k < (int)data_.cmds.size(); ++k) {
        const OnCmd& o = data_.cmds[k];
        if (o.op == "endchoice" || o.op == "choice") break;
        if (o.op != "opt") continue;
        OnChoiceOpt co;
        if (!on_parse_opt(o, co)) continue;
        co.text = replace_name(w_to_u8(co.text));
        choice_opts_.push_back(co);
    }
    if (choice_opts_.empty()) { fail("这个选择没有选项，剧本无法继续。"); return; }
    for (size_t i = 0; i < choice_opts_.size(); ++i) {
        bool en = choice_opts_[i].cond.empty() || on_eval_cond(choice_opts_[i].cond, vars_);
        choice_enabled_.push_back(en);
    }
    choice_sel_ = 0;
    bool any = false;
    for (size_t i = 0; i < choice_opts_.size(); ++i) if (choice_enabled_[i]) { choice_sel_ = (int)i; any = true; break; }
    if (!any) { fail("所有选项都不满足条件，剧本无法继续。请读取自动存档重试。"); return; }
    if (!reading_mode_ && mode_ == MODE_STORY) write_slot(-1, idx, "");
    waiting_ = false;
    skip_mode_ = false;
    was_done_ = true;
    screen_ = SCR_CHOICE;
}

bool Game::option_enabled(int i) const {
    return i >= 0 && i < (int)choice_enabled_.size() && choice_enabled_[i];
}
int Game::next_enabled_choice(int from, int dir) const {
    int n = (int)choice_opts_.size();
    if (n <= 0) return 0;
    int i = from;
    for (int k = 0; k < n; ++k) {
        i = (i + dir + n) % n;
        if (option_enabled(i)) return i;
    }
    return from;
}
void Game::choose_option(int i) {
    if (!option_enabled(i)) return;
    on_apply_set(choice_opts_[i].set, vars_);
    int t = resolve_target(choice_opts_[i].target);
    if (t < 0) { fail("选项跳转目标丢失：" + choice_opts_[i].target); return; }
    pc_ = t;
    screen_ = SCR_STORY;
    was_done_ = false;
    exec_until_wait();
}

void Game::enter_puzzle(int idx) {
    const OnCmd& c = data_.cmds[idx];
    pc_ = idx;
    pz_id_ = c.args.size() > 0 ? c.args[0] : "";
    pz_ = 0;
    std::map<std::string, int>::const_iterator it = data_.puzzle_index.find(pz_id_);
    if (it != data_.puzzle_index.end()) pz_ = &data_.puzzles[it->second];
    if (!pz_ || !pz_->valid) { fail("解谜数据缺失：" + pz_id_); return; }
    pz_sel_ = 0;
    pz_state_ = 0;
    pz_wrong_count_ = 0;
    pz_feedback_at_ = 0;
    pz_row_y_.clear();
    pz_row_h_.clear();
    pz_scroll_ = 0;
    {
        // 题面与选项一起放进可滚动内容，12px 正文、行高 17px。
        // 题面行数不设上限，选项也不截断，总高度超过可视区时由 pz_scroll_ 滚动。
        int y = 0;
        {
            OnTextLayout pl;
            on_layout_build(frame_, replace_name(pz_->prompt), FONT_SMALL, 432, 200, pl);
            int n = (int)pl.lines.size();
            if (n < 1) n = 1;
            y = n * 17 + 8;  // 题面与第一项选项之间留 8px
        }
        for (size_t i = 0; i < pz_->options.size(); ++i) {
            OnTextLayout lay;
            on_layout_build(frame_, replace_name(pz_->options[i]), FONT_SMALL, 368, 200, lay);
            int n = (int)lay.lines.size();
            if (n < 1) n = 1;
            int h = n * 17 + 9;
            pz_row_y_.push_back(y);
            pz_row_h_.push_back(h);
            y += h;
        }
        pz_content_h_ = y;
    }
    pz_ensure_visible();
    if (!reading_mode_ && mode_ == MODE_STORY) write_slot(-1, idx, "");
    waiting_ = false;
    skip_mode_ = false;
    screen_ = SCR_PUZZLE;
}

void Game::pz_ensure_visible() {
    const int view_h = 216; // 与 draw_puzzle 的可视区一致（y 34 到 250）
    if (pz_content_h_ <= view_h) { pz_scroll_ = 0; return; }
    int sel = pz_sel_;
    if (sel < 0) sel = 0;
    if (sel >= (int)pz_row_y_.size()) sel = (int)pz_row_y_.size() - 1;
    if (sel >= 0) {
        int top = pz_row_y_[sel];
        int bottom = top + pz_row_h_[sel];
        if (sel == 0 && bottom <= view_h) {
            // 第一项能和题面同屏时退回顶部，否则只滚到第一项会一直把题面顶在可视区外。
            pz_scroll_ = 0;
        } else {
            if (bottom > pz_scroll_ + view_h) pz_scroll_ = bottom - view_h;
            if (top < pz_scroll_) pz_scroll_ = top;
        }
    }
    int maxs = pz_content_h_ - view_h;
    if (pz_scroll_ > maxs) pz_scroll_ = maxs;
    if (pz_scroll_ < 0) pz_scroll_ = 0;
}

void Game::pz_scroll_by(int delta) {
    const int view_h = 216;
    int maxs = pz_content_h_ - view_h;
    if (maxs < 0) maxs = 0;
    pz_scroll_ += delta;
    if (pz_scroll_ > maxs) pz_scroll_ = maxs;
    if (pz_scroll_ < 0) pz_scroll_ = 0;
}

void Game::pz_clamp_sel_to_view() {
    // 滚动后高亮项若完全离开可视区，把高亮落到离它最近的可见选项上，
    // 这样滚轮翻看题面与选项时按回车不会提交屏幕上看不到的那一项。
    if (pz_row_y_.empty()) return;
    const int view_h = 216;
    int sel = pz_sel_;
    if (sel < 0) sel = 0;
    if (sel >= (int)pz_row_y_.size()) sel = (int)pz_row_y_.size() - 1;
    int top = pz_row_y_[sel], bottom = top + pz_row_h_[sel];
    if (bottom > pz_scroll_ && top < pz_scroll_ + view_h) return;
    int best = -1, best_dist = 0;
    for (int i = 0; i < (int)pz_row_y_.size(); ++i) {
        int t = pz_row_y_[i], b = t + pz_row_h_[i];
        if (b <= pz_scroll_ || t >= pz_scroll_ + view_h) continue;
        int dist = i > sel ? i - sel : sel - i;
        if (best < 0 || dist < best_dist) { best = i; best_dist = dist; }
    }
    if (best >= 0) pz_sel_ = best;
}

void Game::submit_puzzle() {
    if (!pz_) return;
    if (pz_state_ == 2) { continue_puzzle(); return; }
    if (pz_sel_ == pz_->answer) {
        pz_state_ = 2;
        // effect 按增量累加：fragments/truth/solidarity 会跨题累计，不能覆盖。
        on_apply_effect(pz_->effect, vars_);
        pz_feedback_at_ = now_;
        audio::sfx("消息提示");
    } else {
        pz_state_ = 1;
        ++pz_wrong_count_;
        pz_feedback_at_ = now_;
        audio::sfx("笔尖");
    }
}

void Game::continue_puzzle() {
    if (!pz_ || pz_state_ != 2) return;
    pc_ = pc_ + 1;
    screen_ = SCR_STORY;
    was_done_ = false;
    exec_until_wait();
}

void Game::enter_ending_card(int idx, int kind, const std::string& id, const std::string& title_in) {
    std::string title = title_in;
    if (title.empty()) {
        OnEnding* e = data_.find_ending(id);
        if (e) title = e->title;
    }
    mode_ = (kind == 1) ? MODE_BE : MODE_MAIN;
    ending_kind_ = kind;
    ending_id_ = id;
    ending_title_ = title;
    ending_result_sel_ = 0;
    pc_ = idx + 1;
    if (kind == 1) {
        // BE 不播 T15
        if (bgm_ == "T15" || audio::current() == "T15") { audio::set_mood("none"); bgm_ = "none"; }
    } else {
        audio::set_mood("T15");
        bgm_ = "T15";
        t15_played_ = true;
    }
    auto_mode_ = false; skip_mode_ = false;
    waiting_ = false;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    screen_ = SCR_ENDING_CARD;
    card_start_ = now_;
}

void Game::finish_be() {
    pc_ = pc_ + 1;
    audio::set_mood("none");
    bgm_ = "none";
    mode_ = MODE_STORY;
    ending_kind_ = 1;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    auto_mode_ = false; skip_mode_ = false;
    waiting_ = false;
    nav_stack_.clear();
    screen_ = SCR_LOAD;
    load_page_ = 0;
    load_sel_ = 0;
    confirm_slot_ = -1;
    load_note_ = ending_title_.empty() ? std::string("结局已点亮") : ("已点亮  " + ending_title_);
    refresh_page();
    if (!auto_valid_) {
        for (int c = 0; c < 20; ++c) if (page_valid_[c]) { load_sel_ = c + 1; break; }
    }
}

void Game::finish_ending() {
    pc_ = pc_ + 1;
    if (!t15_played_) {
        audio::set_mood("T15");
        bgm_ = "T15";
        t15_played_ = true;
    }
    mode_ = MODE_MAIN;
    ending_kind_ = 2;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    auto_mode_ = false; skip_mode_ = false;
    waiting_ = false;
    nav_stack_.clear();
    ending_result_sel_ = 0;
    ending_scroll_ = 0;
    ending_scroll_at_ = now_;
    ending_scroll_max_ = 900;
    screen_ = SCR_ENDING_RESULT;
}

void Game::on_bgm(const std::string& v) {
    std::string m = on_trim(v);
    if (m.empty() || m == "none") { audio::set_mood("none"); bgm_ = "none"; return; }
    if (mode_ == MODE_BE && m == "T15") { be_t15_violation_ = true; return; }
    audio::set_mood(m);
    bgm_ = m;
    if (m == "T15" && mode_ == MODE_MAIN) t15_played_ = true;
}

void Game::exec_until_wait() {
    int guard = 0;
    for (;;) {
        if (++guard > 200000) { fail("剧本在循环里走了太久，已停止。"); return; }
        if (pc_ < 0 || pc_ >= (int)data_.cmds.size()) {
            if (mode_ == MODE_BE) { finish_be(); return; }
            if (mode_ == MODE_MAIN) { finish_ending(); return; }
            go_title();
            return;
        }
        const OnCmd& c = data_.cmds[pc_];
        const int idx = pc_;
        const std::string& op = c.op;
        if (op == "say") { start_say(idx); return; }
        if (op == "choice") { enter_choice(idx); return; }
        if (op == "puzzle") { enter_puzzle(idx); return; }
        if (op == "chapter") { enter_chapter(idx); return; }
        if (op == "epigraph") { enter_epigraph(idx); return; }
        if (op == "gunquote") { enter_gunquote(idx); return; }
        if (op == "disclaimer") {
            std::string tx = on_join_from(c.args, 0, "|");
            enter_disclaimer(idx, tx);
            return;
        }
        if (op == "be") {
            clear_scene_text();
            cast_.clear();
            mirror_role_.clear(); mirror_emote_.clear();
            speaker_.clear();
            anim_.clear();
            int kind = 1;
            ending_id_ = c.args.size() > 0 ? c.args[0] : "";
            ending_title_ = c.args.size() > 1 ? c.args[1] : "";
            apply_ending_unlock(ending_id_);
            enter_ending_card(idx, kind, ending_id_, ending_title_);
            return;
        }
        if (op == "ending") {
            clear_scene_text();
            cast_.clear();
            mirror_role_.clear(); mirror_emote_.clear();
            speaker_.clear();
            anim_.clear();
            int kind = 2;
            ending_id_ = c.args.size() > 0 ? c.args[0] : "";
            ending_title_ = c.args.size() > 1 ? c.args[1] : "";
            apply_ending_unlock(ending_id_);
            enter_ending_card(idx, kind, ending_id_, ending_title_);
            return;
        }
        if (op == "endbe") { finish_be(); return; }
        if (op == "endending") { finish_ending(); return; }
        if (op == "label" || op == "endchoice" || op == "opt" || op == "chapterend" ||
            op == "chapter_end" || op == "scene" || op == "end") { ++pc_; continue; }
        if (op == "set") { on_apply_set(on_join_from(c.args, 0, ","), vars_); ++pc_; continue; }
        if (op == "goto") {
            std::string t = c.args.empty() ? "" : c.args[0];
            int to = resolve_target(t);
            if (to < 0) { fail("找不到跳转目标：" + t); return; }
            pc_ = to;
            continue;
        }
        if (op == "jumpif" || op == "jumpifnot") {
            if (c.args.empty()) { ++pc_; continue; }
            std::string label = c.args.back();
            std::string all = on_join_from(c.args, 0, "|");
            std::string suffix = "|" + label;
            std::string expr = all;
            if (all.size() >= suffix.size() && all.compare(all.size() - suffix.size(), suffix.size(), suffix) == 0)
                expr = all.substr(0, all.size() - suffix.size());
            bool v = on_eval_cond(expr, vars_);
            if (op == "jumpifnot") v = !v;
            if (v) {
                int to = resolve_target(label);
                if (to < 0) { fail("条件跳转找不到标签：" + label); return; }
                pc_ = to;
            } else {
                ++pc_;
            }
            continue;
        }
        if (op == "bg") {
            bg_ = c.args.empty() ? "BG00" : c.args[0];
            clear_scene_text();
            mirror_role_.clear(); mirror_emote_.clear();
            speaker_.clear();
            ++pc_;
            continue;
        }
        if (op == "bgm") { on_bgm(c.args.empty() ? "none" : c.args[0]); ++pc_; continue; }
        if (op == "sfx") { if (!c.args.empty()) audio::sfx(c.args[0]); ++pc_; continue; }
        if (op == "anim") {
            anim_ = c.args.empty() ? "" : c.args[0];
            anim_start_ = now_;
            anim_dur_ = anim_duration(anim_);
            ++pc_;
            continue;
        }
        if (op == "wait") {
            int ms = c.args.empty() ? 0 : on_to_int(c.args[0]);
            ++pc_;
            if (ms > 0) { waiting_ = true; wait_until_ = now_ + (DWORD)ms; return; }
            continue;
        }
        if (op == "fade") {
            std::string dir = c.args.size() > 0 ? c.args[0] : "out";
            int ms = c.args.size() > 1 ? on_to_int(c.args[1]) : 500;
            int to = (dir == "in") ? 0 : 255;
            fade_from_ = black_alpha_;
            fade_to_ = to;
            fade_start_ = now_;
            fade_dur_ = (DWORD)(ms < 0 ? 0 : ms);
            fade_active_ = true;
            ++pc_;
            if (ms > 0) { waiting_ = true; wait_until_ = now_ + (DWORD)ms; return; }
            black_alpha_ = to;
            fade_active_ = false;
            continue;
        }
        if (op == "shake") {
            int ms = 200, amp = 2;
            if (c.args.size() >= 2) { ms = on_to_int(c.args[0]); amp = on_to_int(c.args[1]); }
            else if (c.args.size() == 1) {
                std::vector<std::string> p = on_split(c.args[0], ' ');
                std::vector<std::string> q;
                for (size_t i = 0; i < p.size(); ++i) if (!on_trim(p[i]).empty()) q.push_back(on_trim(p[i]));
                if (q.size() >= 2) {
                    int a = on_to_int(q[0]), b = on_to_int(q[1]);
                    // 源脚本写法是 "强度 毫秒"；RUNTIME_SPEC 是 "毫秒|强度"。
                    if (a <= 5 && b > 5) { amp = a; ms = b; } else { ms = a; amp = b; }
                } else if (q.size() == 1) { ms = on_to_int(q[0]); amp = 2; }
            }
            if (set_shake_) {
                if (ms < 1) ms = 1;
                if (amp < 1) amp = 1;
                if (amp > 4) amp = 4;
                shake_start_ = now_; shake_dur_ = (DWORD)ms; shake_amp_ = amp;
            }
            ++pc_;
            continue;
        }
        if (op == "flash") {
            int ms = c.args.empty() ? 200 : on_to_int(c.args[0]);
            if (set_flash_ && ms > 0) { flash_start_ = now_; flash_dur_ = (DWORD)ms; }
            ++pc_;
            continue;
        }
        if (op == "time") { time_label_ = on_time_label(c.args.empty() ? "" : c.args[0]); ++pc_; continue; }
        if (op == "pace") { pace_override_ = c.args.empty() ? "" : c.args[0]; ++pc_; continue; }
        if (op == "clearthought") { clear_thought(); ++pc_; continue; }
        if (op == "show") {
            cast_show(c.args.size() > 0 ? c.args[0] : "", c.args.size() > 1 ? c.args[1] : "",
                      c.args.size() > 2 ? c.args[2] : "center");
            ++pc_;
            continue;
        }
        if (op == "hide") {
            std::string r = c.args.empty() ? "" : c.args[0];
            if (r == "*") {
                cast_.clear();
                mirror_role_.clear(); mirror_emote_.clear();
            } else if (is_main_alias(r)) {
                mirror_role_.clear(); mirror_emote_.clear();
            } else {
                cast_hide(r);
            }
            ++pc_;
            continue;
        }
        if (op == "portrait") {
            std::string r = c.args.size() > 0 ? c.args[0] : "";
            std::string em = c.args.size() > 1 ? c.args[1] : "平静";
            if (is_main_alias(r)) { mirror_role_ = "我"; mirror_emote_ = em.empty() ? "平静" : em; }
            else cast_show(r, em, "center");
            ++pc_;
            continue;
        }
        if (op == "cast") {
            cast_.clear();
            mirror_role_.clear(); mirror_emote_.clear();
            std::string all = on_join_from(c.args, 0, "|");
            std::vector<std::string> parts = on_split(all, ',');
            for (size_t i = 0; i < parts.size(); ++i) {
                std::vector<std::string> f = on_split(on_trim(parts[i]), ':');
                if (f.size() >= 1) cast_show(on_trim(f[0]), f.size() > 1 ? on_trim(f[1]) : "", f.size() > 2 ? on_trim(f[2]) : "center");
            }
            ++pc_;
            continue;
        }
        // 未知指令安全忽略
        ++pc_;
    }
}

// ===================== tick =====================
void Game::tick(DWORD now) {
    now_ = now;
    if (last_tick_ == 0) { last_tick_ = now; playtime_last_ = now; }
    DWORD dt = now - last_tick_;
    if (dt > 250) dt = 250;
    last_tick_ = now;
    if (screen_ == SCR_STORY || screen_ == SCR_CHOICE || screen_ == SCR_PUZZLE ||
        screen_ == SCR_MENU || screen_ == SCR_SAVE || screen_ == SCR_LOAD ||
        screen_ == SCR_BACKLOG || screen_ == SCR_ENDING_CARD || screen_ == SCR_EPIGRAPH ||
        screen_ == SCR_CHAPTER || screen_ == SCR_DISCLAIMER) {
        playtime_ms_ += (int)dt;
    }
    audio::tick();
#if ON_HAS_UPDATE
    update_tick();
#endif
    if (screen_ == SCR_ENDING_RESULT && ending_scroll_ < ending_scroll_max_) {
        // 主要结局后的《共产党宣言》自动缓慢上滚，滚轮可手动快进。
        int step = (int)(dt * 15 / 1000);
        if (step < 0) step = 0;
        ending_scroll_ += step;
        if (ending_scroll_ > ending_scroll_max_) ending_scroll_ = ending_scroll_max_;
    }
    if (hold_skip_ && screen_ != SCR_STORY && screen_ != SCR_CHOICE) hold_skip_ = false;
    if (screen_ == SCR_TITLE) {
        if (title_next_fx_ == 0) {
            title_fx_t0_ = now;
            title_next_fx_ = now + 3000u + ((now * 2654435761u >> 12) % 5000u);
        }
        if (!title_err_) {
            if ((int)(now - title_next_fx_) >= 0) { title_err_ = true; title_err_start_ = now; }
        } else if ((int)(now - (title_err_start_ + 2000)) >= 0) {
            title_err_ = false;
            title_fx_t0_ = now;
            title_next_fx_ = now + 3000u + ((now * 2654435761u >> 12) % 5000u);
        }
    }
    if (screen_ == SCR_CHAPTER && now_ - card_start_ >= 1600) {
        advance();
        return;
    }
    if (waiting_) {
        if ((int)(now_ - wait_until_) >= 0) {
            if (fade_active_ && (int)(now_ - (fade_start_ + fade_dur_)) >= 0) {
                fade_active_ = false;
                black_alpha_ = fade_to_;
            }
            waiting_ = false;
            exec_until_wait();
        }
        return;
    }
    if (screen_ == SCR_STORY) {
        bool done = page_done();
        if (!done) {
            was_done_ = false;
            auto_due_ = 0;
        } else if (!was_done_) {
            was_done_ = true;
            auto_at_ = now_;
            auto_due_ = 0;
        }
        if (done) {
            if (auto_mode_) {
                // 自动播放不设句间停顿：本页文字出完就接下一句。
                auto_due_ = 0;
                advance_story();
                return;
            } else {
                auto_due_ = 0;
            }
            if (skip_mode_ || ctrl_held_ || hold_skip_) {
                if ((int)(now_ - skip_at_) >= 24) { skip_at_ = now_; advance_story(); return; }
            }
        } else if (skip_mode_ || ctrl_held_ || hold_skip_) {
            type_start_ = now_ - 1000000;
        }
    } else if (auto_mode_ && (screen_ == SCR_EPIGRAPH || screen_ == SCR_DISCLAIMER || screen_ == SCR_ENDING_CARD)) {
        // 自动播放不因题记、免责声明与结局卡中断：按文字量停留后自动翻过。
        DWORD stay = 2600;
        if (screen_ == SCR_EPIGRAPH) {
            stay = (DWORD)(2200 + epigraph_quote_.size() * 30);
            if (stay > 9000) stay = 9000;
        } else if (screen_ == SCR_ENDING_CARD) {
            stay = 2200;
        }
        if (now_ - card_start_ >= stay) { advance(); return; }
    }
    if (!anim_.empty() && now_ - anim_start_ >= anim_dur_) anim_.clear();
}

// ===================== 输入 =====================
void Game::on_key(int vk, bool down) {
    if (vk == VK_CONTROL) { ctrl_held_ = down; return; }
    if (vk == VK_SHIFT || vk == VK_MENU) return;
    if (!down) return;
    if (vk == VK_F11) { toggle_fullscreen(); return; }
    switch (screen_) {
    case SCR_TITLE: key_title(vk); break;
    case SCR_DISCLAIMER:
    case SCR_EPIGRAPH:
    case SCR_ENDING_CARD:
    case SCR_CHAPTER: advance(); break;
    case SCR_STORY: key_story(vk); break;
    case SCR_CHOICE: key_choice(vk); break;
    case SCR_PUZZLE: key_puzzle(vk); break;
    case SCR_MENU: key_menu(vk); break;
    case SCR_SAVE: key_save(vk); break;
    case SCR_LOAD: key_load(vk); break;
    case SCR_SETTINGS: key_settings(vk); break;
    case SCR_ENDINGS:
        if (vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE) pop_screen();
        break;
    case SCR_HELP: key_help(vk); break;
    case SCR_CHANGELOG: key_changelog(vk); break;
    case SCR_CHAPTERS: key_chapters(vk); break;
    case SCR_ENDING_RESULT: key_result(vk); break;
    case SCR_BACKLOG: key_backlog(vk); break;
    case SCR_ERROR:
        if (vk == VK_RETURN || vk == VK_SPACE || vk == VK_ESCAPE) go_title();
        break;
    case SCR_MORE:
        if (vk == VK_ESCAPE) pop_screen();
        break;
    case SCR_UPDATE: key_update(vk); break;
    case SCR_CONFIRM_TITLE:
        if (vk == VK_ESCAPE) pop_screen();
        else if (vk == VK_RETURN || vk == VK_SPACE) go_title();
        break;
    default: break;
    }
}

void Game::on_char(wchar_t ch) { (void)ch; }

void Game::on_wheel(int delta) {
    int d = delta > 0 ? 1 : -1;
    if (screen_ == SCR_SAVE || screen_ == SCR_LOAD) {
        if (screen_ == SCR_SAVE) {
            int np = save_page_ - d; // 向上滚 = 上一页
            if (np >= 0 && np < 15) { save_page_ = np; save_sel_ = 0; confirm_slot_ = -1; refresh_page(); }
        } else {
            int np = load_page_ - d;
            if (np >= 0 && np < 15) { load_page_ = np; if (load_sel_ > 0) load_sel_ = 1; refresh_page(); }
        }
    } else if (screen_ == SCR_BACKLOG) {
        backlog_scroll_ += d * 2 * 19;
        int maxs = backlog_max_scroll();
        if (backlog_scroll_ > maxs) backlog_scroll_ = maxs;
        if (backlog_scroll_ < 0) backlog_scroll_ = 0;
    } else if (screen_ == SCR_CHOICE) {
        choice_sel_ = next_enabled_choice(choice_sel_, -d);
    } else if (screen_ == SCR_PUZZLE && pz_ && pz_state_ == 0) {
        int n = (int)pz_->options.size();
        if (pz_content_h_ > 216) {
            // 内容超过一屏时滚轮用来滚动题面与选项；此前滚轮只改高亮，滚回第一项后题面仍被滚出画面。
            pz_scroll_by(-d * 34);
            pz_clamp_sel_to_view();
        } else if (n > 0) {
            pz_sel_ = (pz_sel_ - d + n) % n;
            pz_ensure_visible();
        }
    } else if (screen_ == SCR_ENDING_RESULT) {
        // 滚轮向上（delta>0）往回看，滚动量减小；与回顾页的方向一致。
        ending_scroll_ -= d * 22;
        if (ending_scroll_ > ending_scroll_max_) ending_scroll_ = ending_scroll_max_;
        if (ending_scroll_ < 0) ending_scroll_ = 0;
    } else if (screen_ == SCR_HELP) {
        if (d > 0) { if (help_page_ > 0) --help_page_; }
        else { if (help_page_ + 1 < ON_HELP_PAGES) ++help_page_; }
    } else if (screen_ == SCR_CHANGELOG) {
        int np = on_changelog_pages();
        if (d > 0) { if (changelog_page_ > 0) --changelog_page_; }
        else { if (changelog_page_ + 1 < np) ++changelog_page_; }
    } else if (screen_ == SCR_CHAPTERS) {
        int n = (int)data_.chapter_order.size();
        if (n > 0) {
            int col = chapter_sel_ / 9, row = chapter_sel_ % 9;
            row -= d;
            if (row < 0) row = 0;
            if (row > 8) row = 8;
            chapter_sel_ = col * 9 + row;
            if (chapter_sel_ >= n) chapter_sel_ = n - 1;
        }
    }
}

void Game::on_mouse(int vx, int vy, bool down, bool right) {
    if (!down) return;
    if (!right) { drag_last_y_ = vy; drag_acc_ = 0; }
    if (right) {
        switch (screen_) {
        case SCR_STORY:
        case SCR_CHOICE: open_menu(); break;
        case SCR_SAVE:
            if (confirm_slot_ >= 0) confirm_slot_ = -1; else pop_screen();
            break;
        case SCR_LOAD: case SCR_SETTINGS: case SCR_HELP: case SCR_CHANGELOG: case SCR_CHAPTERS:
        case SCR_BACKLOG: case SCR_ENDINGS: case SCR_MENU: case SCR_MORE:
        case SCR_CONFIRM_TITLE: case SCR_UPDATE:
            pop_screen();
            break;
        case SCR_ENDING_RESULT: go_title(); break;
        default: break;
        }
        return;
    }
    switch (screen_) {
    case SCR_TITLE: mouse_title(vx, vy); break;
    case SCR_DISCLAIMER:
    case SCR_EPIGRAPH:
    case SCR_ENDING_CARD:
    case SCR_CHAPTER: advance(); break;
    case SCR_STORY: {
        int b = on_hit_story_bar(vx, vy);
        if (b >= 0) { story_bar_action(b); break; }
        mouse_story(vx, vy);
        break;
    }
    case SCR_CHOICE: {
        int b = on_hit_story_bar(vx, vy);
        if (b >= 0) { story_bar_action(b); break; }
        mouse_choice(vx, vy);
        break;
    }
    case SCR_MORE: mouse_more(vx, vy); break;
    case SCR_UPDATE: mouse_update(vx, vy); break;
    case SCR_CONFIRM_TITLE: {
        int b = on_hit_quit_confirm(vx, vy);
        if (b == 1) go_title();
        else pop_screen();  // 取消或点框外都回到上一级
        break;
    }
    case SCR_PUZZLE: mouse_puzzle(vx, vy); break;
    case SCR_MENU: mouse_menu(vx, vy); break;
    case SCR_SAVE: mouse_save(vx, vy); break;
    case SCR_LOAD:
        if (on_hit_back(vx, vy)) { pop_screen(); break; }
        mouse_load(vx, vy);
        break;
    case SCR_SETTINGS: mouse_settings(vx, vy); break;
    case SCR_ENDINGS:
        if (on_hit_back(vx, vy)) pop_screen();
        break;
    case SCR_HELP: {
        // 右上角返回键统一；底部左右分别是上一页、下一页。
        if (on_hit_back(vx, vy)) { pop_screen(); break; }
        int b = on_hit_help_btn(vx, vy);
        if (b == 0) { if (help_page_ > 0) --help_page_; }
        else if (b == 2) { if (help_page_ + 1 < ON_HELP_PAGES) ++help_page_; else pop_screen(); }
        else if (help_page_ + 1 < ON_HELP_PAGES) ++help_page_; else pop_screen();
        break;
    }
    case SCR_CHANGELOG: {
        if (on_hit_back(vx, vy)) { pop_screen(); break; }
        int np = on_changelog_pages();
        int b = on_hit_help_btn(vx, vy);
        if (b == 0) { if (changelog_page_ > 0) --changelog_page_; }
        else if (b == 2) { if (changelog_page_ + 1 < np) ++changelog_page_; else pop_screen(); }
        else if (changelog_page_ + 1 < np) ++changelog_page_;
        else pop_screen();
        break;
    }
    case SCR_CHAPTERS: mouse_chapters(vx, vy); break;
    case SCR_ENDING_RESULT: {
        int b = on_hit_result(vx, vy);
        if (b >= 0) activate_result(b);
        break;
    }
    case SCR_BACKLOG:
        if (on_hit_back(vx, vy)) pop_screen();
        break;
    case SCR_ERROR: go_title(); break;
    default: break;
    }
}

void Game::key_title(int vk) {
    if (vk == VK_UP || vk == 'W') {
        for (int k = 0; k < ON_TITLE_COUNT; ++k) {
            title_sel_ = (title_sel_ + ON_TITLE_COUNT - 1) % ON_TITLE_COUNT;
            if (title_sel_ != 1 || has_continue_) break;
        }
    } else if (vk == VK_DOWN || vk == 'S') {
        for (int k = 0; k < ON_TITLE_COUNT; ++k) {
            title_sel_ = (title_sel_ + 1) % ON_TITLE_COUNT;
            if (title_sel_ != 1 || has_continue_) break;
        }
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        if (title_sel_ == 1 && !has_continue_) return;
        activate_title(title_sel_);
    }
}

void Game::key_story(int vk) {
    if (vk == VK_RETURN || vk == VK_SPACE) { advance_story(); }
    else if (vk == 'A') {
        auto_mode_ = !auto_mode_;
        auto_due_ = 0;
        if (auto_mode_) { skip_mode_ = false; was_done_ = false; }
        toast(auto_mode_ ? W("自动播放：开") : W("自动播放：关"), 1000);
    } else if (vk == 'L' || vk == VK_TAB) open_backlog();
    else if (vk == VK_ESCAPE) open_menu();
    else if (vk == VK_NEXT || vk == VK_PRIOR) open_backlog();
}

void Game::key_choice(int vk) {
    if (vk == VK_UP || vk == 'W') choice_sel_ = next_enabled_choice(choice_sel_, -1);
    else if (vk == VK_DOWN || vk == 'S') choice_sel_ = next_enabled_choice(choice_sel_, +1);
    else if (vk >= '1' && vk <= '5') {
        int i = vk - '1';
        if (option_enabled(i)) choose_option(i);
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        choose_option(choice_sel_);
    } else if (vk == VK_ESCAPE) {
        open_menu();
    }
}

void Game::key_puzzle(int vk) {
    if (!pz_) return;
    int n = (int)pz_->options.size();
    if (pz_state_ == 2) {
        if (vk == VK_RETURN || vk == VK_SPACE) continue_puzzle();
        return;
    }
    if (pz_state_ == 1) {
        if (vk == VK_RETURN || vk == VK_SPACE) { pz_state_ = 0; pz_feedback_at_ = 0; }
        return;
    }
    if (vk == VK_UP || vk == 'W') { pz_sel_ = (pz_sel_ + n - 1) % n; pz_ensure_visible(); }
    else if (vk == VK_DOWN || vk == 'S') { pz_sel_ = (pz_sel_ + 1) % n; pz_ensure_visible(); }
    else if (vk >= '1' && vk <= '4') {
        int i = vk - '1';
        if (i >= 0 && i < n) { pz_sel_ = i; submit_puzzle(); }
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        submit_puzzle();
    }
}

void Game::key_menu(int vk) {
    if (vk == VK_UP || vk == 'W') {
        for (int k = 0; k < ON_MENU_COUNT; ++k) {
            menu_sel_ = (menu_sel_ + ON_MENU_COUNT - 1) % ON_MENU_COUNT;
            if (menu_sel_ != 1 || (mode_ == MODE_STORY && !reading_mode_)) break;
        }
    } else if (vk == VK_DOWN || vk == 'S') {
        for (int k = 0; k < ON_MENU_COUNT; ++k) {
            menu_sel_ = (menu_sel_ + 1) % ON_MENU_COUNT;
            if (menu_sel_ != 1 || (mode_ == MODE_STORY && !reading_mode_)) break;
        }
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        if (menu_sel_ == 1 && !(mode_ == MODE_STORY && !reading_mode_)) return;
        activate_menu(menu_sel_);
    } else if (vk == VK_ESCAPE) {
        pop_screen();
    } else if (vk == 'A') { menu_sel_ = 3; activate_menu(3); }
    else if (vk == 'S' && false) {}
}

void Game::key_save(int vk) {
    int col = save_sel_ % 5, row = save_sel_ / 5;
    if (vk == VK_LEFT || vk == 'A') {
        if (confirm_slot_ >= 0) { confirm_slot_ = -1; return; }
        if (col > 0) --col;
        else if (save_page_ > 0) { --save_page_; refresh_page(); }
    } else if (vk == VK_RIGHT || vk == 'D') {
        if (confirm_slot_ >= 0) { confirm_slot_ = -1; return; }
        if (col < 4) ++col;
        else if (save_page_ < 14) { ++save_page_; refresh_page(); }
    } else if (vk == VK_UP || vk == 'W') {
        if (confirm_slot_ >= 0) return;
        row = (row + 3) % 4;
    } else if (vk == VK_DOWN || vk == 'S') {
        if (confirm_slot_ >= 0) return;
        row = (row + 1) % 4;
    } else if (vk == VK_PRIOR || vk == 'Q') {
        if (save_page_ > 0) { --save_page_; refresh_page(); }
    } else if (vk == VK_NEXT || vk == 'E') {
        if (save_page_ < 14) { ++save_page_; refresh_page(); }
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        int slot = save_page_ * 20 + save_sel_;
        if (confirm_slot_ >= 0) {
            if (confirm_slot_ == save_sel_) {
                write_slot(slot, pc_, "");
                confirm_slot_ = -1;
                refresh_page();
                toast(W("已保存。"));
            } else confirm_slot_ = -1;
        } else if (page_valid_[save_sel_]) {
            confirm_slot_ = save_sel_;
        } else {
            write_slot(slot, pc_, "");
            refresh_page();
            toast(W("已保存。"));
        }
        return;
    } else if (vk == VK_ESCAPE) {
        if (confirm_slot_ >= 0) { confirm_slot_ = -1; return; }
        pop_screen();
        return;
    }
    if (confirm_slot_ >= 0) return;
    save_sel_ = row * 5 + col;
}

void Game::key_load(int vk) {
    int pages = 15;
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    if (vk == VK_PRIOR || vk == 'Q') {
        if (load_page_ > 0) { --load_page_; if (load_sel_ > 0) load_sel_ = 1; refresh_page(); }
        return;
    }
    if (vk == VK_NEXT || vk == 'E') {
        if (load_page_ < pages - 1) { ++load_page_; if (load_sel_ > 0) load_sel_ = 1; refresh_page(); }
        return;
    }
    if (load_sel_ == 0) {
        if (vk == VK_DOWN || vk == 'S') {
            load_sel_ = 1;
            for (int c = 0; c < 20; ++c) if (page_valid_[c]) { load_sel_ = c + 1; break; }
        } else if (vk == VK_UP || vk == 'W') {
            load_page_ = 14; refresh_page();
            load_sel_ = 20;
            for (int c = 19; c >= 0; --c) if (page_valid_[c]) { load_sel_ = c + 1; break; }
        } else if (vk == VK_RETURN || vk == VK_SPACE) {
            if (!auto_valid_) { toast(W("自动存档还不存在。")); return; }
            load_path(save_path(-1));
        }
        return;
    }
    int cell = load_sel_ - 1;
    int col = cell % 5, row = cell / 5;
    if (vk == VK_LEFT || vk == 'A') {
        if (col > 0) --col;
        else if (load_page_ > 0) { --load_page_; refresh_page(); col = 4; }
    } else if (vk == VK_RIGHT || vk == 'D') {
        if (col < 4) ++col;
        else if (load_page_ < pages - 1) { ++load_page_; refresh_page(); col = 0; }
    } else if (vk == VK_UP || vk == 'W') {
        if (row > 0) --row; else { load_sel_ = 0; return; }
    } else if (vk == VK_DOWN || vk == 'S') {
        row = (row + 1) % 4;
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        if (!page_valid_[cell]) { toast(W("这个位置没有存档。")); return; }
        load_path(save_path(load_page_ * 20 + cell));
        return;
    }
    load_sel_ = row * 5 + col + 1;
}

void Game::key_settings(int vk) {
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    if (vk == VK_UP || vk == 'W') { settings_sel_ = (settings_sel_ + ON_SETTINGS_COUNT - 1) % ON_SETTINGS_COUNT; return; }
    if (vk == VK_DOWN || vk == 'S') { settings_sel_ = (settings_sel_ + 1) % ON_SETTINGS_COUNT; return; }
    if (vk == VK_LEFT || vk == 'A') { adjust_setting(settings_sel_, -1); return; }
    if (vk == VK_RIGHT || vk == 'D') { adjust_setting(settings_sel_, +1); return; }
    if (vk == VK_RETURN || vk == VK_SPACE) {
        if (settings_sel_ == SET_BACK) pop_screen();
        else adjust_setting(settings_sel_, +1);
    }
}

void Game::key_chapters(int vk) {
    int n = (int)data_.chapter_order.size();
    if (n <= 0) { pop_screen(); return; }
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    int col = chapter_sel_ / 9, row = chapter_sel_ % 9;
    if (vk == VK_UP || vk == 'W') row = (row + 8) % 9;
    else if (vk == VK_DOWN || vk == 'S') row = (row + 1) % 9;
    else if (vk == VK_LEFT || vk == 'A') col = 0;
    else if (vk == VK_RIGHT || vk == 'D') col = 1;
    else if (vk == VK_RETURN || vk == VK_SPACE) {
        if (chapter_sel_ < n) start_chapter_reading(data_.chapter_order[chapter_sel_]);
        return;
    }
    chapter_sel_ = col * 9 + row;
    if (chapter_sel_ >= n) chapter_sel_ = n - 1;
}

void Game::key_help(int vk) {
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    if (vk == VK_RIGHT || vk == VK_DOWN || vk == VK_SPACE || vk == VK_RETURN || vk == VK_NEXT) {
        if (help_page_ + 1 < ON_HELP_PAGES) ++help_page_;
        else pop_screen();
    } else if (vk == VK_LEFT || vk == VK_UP || vk == VK_PRIOR) {
        if (help_page_ > 0) --help_page_;
    }
}

void Game::key_changelog(int vk) {
    int np = on_changelog_pages();
    if (vk == VK_ESCAPE) { pop_screen(); return; }
    if (vk == VK_RIGHT || vk == VK_DOWN || vk == VK_SPACE || vk == VK_RETURN || vk == VK_NEXT) {
        if (changelog_page_ + 1 < np) ++changelog_page_;
        else pop_screen();
    } else if (vk == VK_LEFT || vk == VK_UP || vk == VK_PRIOR) {
        if (changelog_page_ > 0) --changelog_page_;
    }
}

int Game::backlog_max_scroll() {
    int total = 0;
    for (size_t i = 0; i < backlog_.size(); ++i) {
        const BacklogItem& it = backlog_[i];
        std::wstring full = it.name.empty() ? it.text : (it.name + L"  " + it.text);
        OnTextLayout lay;
        on_layout_build(frame_, full, FONT_SMALL, 420, 3, lay);
        int n = (int)lay.lines.size();
        total += (n > 0 ? n : 1) + 1;
    }
    // 以像素为单位：一行 19px，可视 11 行。拖动时内容随手指逐像素移动。
    int maxs = (total - 11) * 19;
    return maxs > 0 ? maxs : 0;
}

void Game::key_backlog(int vk) {
    if (vk == VK_ESCAPE || vk == VK_RETURN || vk == VK_SPACE || vk == 'L' || vk == VK_TAB) { pop_screen(); return; }
    if (vk == VK_UP || vk == 'W') backlog_scroll_ += 3 * 19;
    else if (vk == VK_DOWN || vk == 'S') backlog_scroll_ -= 3 * 19;
    else if (vk == VK_PRIOR) backlog_scroll_ += 10 * 19;
    else if (vk == VK_NEXT) backlog_scroll_ -= 10 * 19;
    int maxs = backlog_max_scroll();
    if (backlog_scroll_ > maxs) backlog_scroll_ = maxs;
    if (backlog_scroll_ < 0) backlog_scroll_ = 0;
}

void Game::key_result(int vk) {
    if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN || vk == 'A' || vk == 'D') {
        ending_result_sel_ = 1 - ending_result_sel_;
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        activate_result(ending_result_sel_);
    } else if (vk == VK_ESCAPE) {
        go_title();
    }
}

void Game::mouse_title(int x, int y) {
    int i = on_hit_title(x, y);
    if (i < 0) return;
    if (i == 1 && !has_continue_) return;
    title_sel_ = i;
    activate_title(i);
}
void Game::mouse_story(int x, int y) { (void)x; (void)y; advance_story(); }
void Game::mouse_choice(int x, int y) {
    int i = on_hit_choice(x, y, (int)choice_opts_.size());
    if (i < 0) return;
    if (!option_enabled(i)) return;
    choose_option(i);
}
void Game::mouse_puzzle(int x, int y) {
    if (!pz_) return;
    if (pz_state_ == 2) { continue_puzzle(); return; }
    if (pz_state_ == 1) { pz_state_ = 0; pz_feedback_at_ = 0; return; }
    const int view_top = 34, view_bottom = 250;
    if (y < view_top || y >= view_bottom) return;
    for (int i = 0; i < (int)pz_row_y_.size(); ++i) {
        int ry = view_top + pz_row_y_[i] - pz_scroll_;
        if (y >= ry && y < ry + pz_row_h_[i]) {
            pz_sel_ = i;
            pz_ensure_visible();
            submit_puzzle();
            return;
        }
    }
}
void Game::mouse_menu(int x, int y) {
    int i = on_hit_menu(x, y);
    if (i < 0) return;
    if (i == 1 && !(mode_ == MODE_STORY && !reading_mode_)) return;
    menu_sel_ = i;
    activate_menu(i);
}
void Game::mouse_more(int x, int y) {
    int i = on_hit_more(x, y);
    if (i < 0) { pop_screen(); return; }
    switch (i) {
    case 0:
        if (mode_ == MODE_STORY && !reading_mode_) { pop_screen(); open_save(); }
        else toast(W("当前状态不能手动存档。"));
        break;
    case 1: pop_screen(); open_load(true); break;
    case 2: pop_screen(); open_settings(); break;
    case 3: pop_screen(); open_chapters(); break;
    case 4: push_screen(SCR_CONFIRM_TITLE); break;
    case 5: pop_screen(); break;
    default: break;
    }
}

void Game::mouse_save(int x, int y) {
    if (confirm_slot_ < 0 && on_hit_back(x, y)) { pop_screen(); return; }
    if (confirm_slot_ >= 0) {
        int c, r;
        int cell = on_hit_slot(x, y, c, r);
        if (cell >= 0 && cell == confirm_slot_) {
            write_slot(save_page_ * 20 + cell, pc_, "");
            confirm_slot_ = -1;
            refresh_page();
            toast(W("已保存。"));
        } else {
            confirm_slot_ = -1;
        }
        return;
    }
    if (on_hit_page_prev(x, y)) {
        if (save_page_ > 0) { --save_page_; refresh_page(); }
        return;
    }
    if (on_hit_page_next(x, y)) {
        if (save_page_ < 14) { ++save_page_; refresh_page(); }
        return;
    }
    int c, r;
    int cell = on_hit_slot(x, y, c, r);
    if (cell < 0) return;
    save_sel_ = cell;
    if (page_valid_[cell]) {
        confirm_slot_ = cell;
    } else {
        write_slot(save_page_ * 20 + cell, pc_, "");
        refresh_page();
        toast(W("已保存。"));
    }
}
void Game::mouse_load(int x, int y) {
    if (on_hit_page_prev(x, y)) {
        if (load_page_ > 0) { --load_page_; if (load_sel_ > 0) load_sel_ = 1; refresh_page(); }
        return;
    }
    if (on_hit_page_next(x, y)) {
        if (load_page_ < 14) { ++load_page_; if (load_sel_ > 0) load_sel_ = 1; refresh_page(); }
        return;
    }
    if (y >= ON_AUTO_Y && y <= ON_AUTO_Y + ON_AUTO_H && x >= ON_GRID_X && x <= ON_GRID_X + 5 * ON_GRID_DX - 2) {
        load_sel_ = 0;
        if (!auto_valid_) { toast(W("自动存档还不存在。")); return; }
        load_path(save_path(-1));
        return;
    }
    int c, r;
    int cell = on_hit_slot(x, y, c, r);
    if (cell < 0) return;
    load_sel_ = cell + 1;
    if (!page_valid_[cell]) { toast(W("这个位置没有存档。")); return; }
    load_path(save_path(load_page_ * 20 + cell));
}
void Game::mouse_settings(int x, int y) {
    if (on_hit_back(x, y)) { pop_screen(); return; }
    int row = on_hit_settings(x, y);
    if (row < 0) return;
    settings_sel_ = row;
    if (row == SET_BACK) { pop_screen(); return; }
#if ON_TOUCH_UI
    // 触屏端没有左右箭头：点一下整行循环切换到下一个值。
    (void)x;
    adjust_setting(row, +1, true);
#else
    // 数值画在 x=320 两侧带三角箭头：点左半减、点右半加，两个方向都能调。
    adjust_setting(row, x < 320 ? -1 : +1);
#endif
}
void Game::mouse_chapters(int x, int y) {
    if (on_hit_back(x, y)) { pop_screen(); return; }
    int i = on_hit_chapter(x, y, (int)data_.chapter_order.size());
    if (i < 0) return;
    chapter_sel_ = i;
    start_chapter_reading(data_.chapter_order[i]);
}

// ===================== 触屏拖动滚动 =====================
// 手指在屏幕上滑动时调用，坐标为当前触点在 480x270 画布上的位置。
// 只有可滚动界面响应：回顾、解谜选项、主要结局宣言。
void Game::drag_begin(int y) { drag_last_y_ = y; drag_acc_ = 0; }

void Game::on_drag(int x, int y) {
    (void)x;
    int dy = y - drag_last_y_;
    drag_last_y_ = y;
    if (dy == 0) return;
    if (screen_ == SCR_BACKLOG) {
        // 向下拖回看更早的台词。滚动量就是手指位移，逐像素跟随，不再按行取整跳动。
        backlog_scroll_ += dy;
        int maxs = backlog_max_scroll();
        if (backlog_scroll_ > maxs) backlog_scroll_ = maxs;
        if (backlog_scroll_ < 0) backlog_scroll_ = 0;
    } else if (screen_ == SCR_PUZZLE && pz_ && pz_state_ == 0) {
        pz_scroll_by(-dy);
    } else if (screen_ == SCR_ENDING_RESULT) {
        ending_scroll_ -= dy;
        if (ending_scroll_ > ending_scroll_max_) ending_scroll_ = ending_scroll_max_;
        if (ending_scroll_ < 0) ending_scroll_ = 0;
    }
}

// ===================== 渲染 =====================
// render() 在 on_render.cpp 中实现。

// ===================== 调试/截图状态 =====================
int Game::debug_find_preceding_bg(int idx) const {
    for (int i = idx; i >= 0 && i > idx - 400; --i) {
        if (data_.cmds[i].op == "bg" && !data_.cmds[i].args.empty()) return i;
    }
    return -1;
}

void Game::debug_setup_near(int idx) {
    for (int i = idx; i >= 0; --i) {
        if (data_.cmds[i].op == "chapter") {
            const OnCmd& c = data_.cmds[i];
            chapter_id_ = c.args.size() > 0 ? c.args[0] : "";
            chapter_number_ = c.args.size() > 1 ? c.args[1] : "";
            chapter_title_ = c.args.size() > 2 ? c.args[2] : "";
            time_label_ = on_time_label(c.args.size() > 3 ? c.args[3] : "");
            break;
        }
    }
    for (int i = idx; i >= 0 && i > idx - 400; --i) {
        if (data_.cmds[i].op == "time" && !data_.cmds[i].args.empty()) {
            time_label_ = on_time_label(data_.cmds[i].args[0]);
            break;
        }
    }
    int b = debug_find_preceding_bg(idx);
    bg_ = b >= 0 ? data_.cmds[b].args[0] : "BG00";
}

void Game::debug_replay_cast(int idx) {
    cast_.clear();
    int start = idx - 220 < 0 ? 0 : idx - 220;
    for (int i = idx - 1; i >= start; --i) {
        if (data_.cmds[i].op == "hide" && !data_.cmds[i].args.empty() && data_.cmds[i].args[0] == "*") { start = i + 1; break; }
        if (data_.cmds[i].op == "chapter") { start = i + 1; break; }
    }
    for (int i = start; i < idx; ++i) {
        const OnCmd& c = data_.cmds[i];
        if (c.op == "show" && c.args.size() >= 1)
            cast_show(c.args[0], c.args.size() > 1 ? c.args[1] : "", c.args.size() > 2 ? c.args[2] : "center");
        else if (c.op == "hide" && c.args.size() >= 1 && c.args[0] != "*" && !is_main_alias(c.args[0]))
            cast_hide(c.args[0]);
        else if (c.op == "portrait" && c.args.size() >= 1 && is_main_alias(c.args[0])) {
            mirror_role_ = "我"; mirror_emote_ = c.args.size() > 1 ? c.args[1] : "平静";
        }
    }
}

// 按 @say 指令设置显示状态（不改变 pc / screen），供截图与自动测试用。
void Game::debug_apply_say(int idx) {
    if (idx < 0 || idx >= (int)data_.cmds.size()) return;
    const OnCmd& c = data_.cmds[idx];
    std::string kind = c.args.size() > 0 ? c.args[0] : "narr";
    std::string sp = c.args.size() > 1 ? c.args[1] : "";
    std::string em = c.args.size() > 2 ? c.args[2] : "";
    std::wstring wt = replace_name(on_join_from(c.args, 3, "|"));
    if (kind == "think") {
        start_think(wt);
    } else {
        if (kind == "say") {
            speaker_ = sp;
            bool found = false;
            for (size_t i = 0; i < cast_.size(); ++i) if (cast_[i].role == sp) { if (!em.empty()) cast_[i].emote = em; found = true; break; }
            if (!found && role_has_portrait(sp) && cast_.size() < 3) cast_show(sp, em, "center");
        } else speaker_.clear();
        start_lower(kind, sp, em, wt);
    }
    active_upper_ = (kind == "think");
    type_start_ = now_ - 1000000;
    was_done_ = true;
}

void Game::debug_state(const std::string& state) {
    now_ = now_ms();
    on_render_reset_transition();
    reading_mode_ = true;
    mode_ = MODE_STORY;
    vars_.clear();
    name_ = kDefaultName;
    playtime_ms_ = 0;
    cast_.clear();
    mirror_role_.clear(); mirror_emote_.clear();
    speaker_.clear();
    upper_ = LineState(); lower_ = LineState();
    active_upper_ = false;
    lower_kind_.clear(); lower_speaker_.clear(); lower_emote_.clear();
    lower_color_ = RGB(232, 224, 210);
    backlog_.clear(); backlog_scroll_ = 0;
    anim_.clear(); shake_dur_ = 0; flash_dur_ = 0; fade_active_ = false; black_alpha_ = 0;
    auto_mode_ = false; skip_mode_ = false;
    ending_id_.clear(); ending_title_.clear(); ending_kind_ = 0;
    t15_played_ = false; be_t15_violation_ = false;
    gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
    epigraph_layout_.clear(); epigraph_font_ = FONT_SMALL;
    nav_stack_.clear();
    waiting_ = false; confirm_slot_ = -1; toast_until_ = 0;
    pc_ = 0;
    if (data_.cmds.empty()) { screen_ = SCR_ERROR; error_msg_ = "没有剧本数据。"; return; }

    if (state.compare(0, 5, "anim:") == 0) {
        int sayi = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "bg" && c.args.size() > 0 && c.args[0] != "BG00" && i > 20) {
                for (int k = i + 1; k < (int)data_.cmds.size() && k < i + 80; ++k) {
                    const OnCmd& s2 = data_.cmds[k];
                    if (s2.op == "say" && s2.args.size() >= 4 && s2.args[0] == "say" &&
                        role_has_portrait(s2.args[1]) && !s2.args[3].empty()) { sayi = k; break; }
                }
                if (sayi >= 0) break;
            }
        }
        if (sayi < 0) {
            for (int i = 0; i < (int)data_.cmds.size(); ++i) {
                const OnCmd& c = data_.cmds[i];
                if (c.op == "say" && c.args.size() >= 4 && c.args[0] == "narr") { sayi = i; break; }
            }
        }
        if (sayi < 0) sayi = 0;
        debug_setup_near(sayi);
        debug_replay_cast(sayi);
        debug_apply_say(sayi);
        anim_ = state.substr(5);
        anim_dur_ = anim_duration(anim_);
        anim_start_ = now_ - (DWORD)(anim_dur_ / 3);
        screen_ = SCR_STORY;
        return;
    }

    if (state == "title") {
        enter_title();
        return;
    }
    if (state.compare(0, 6, "update") == 0) {
        screen_ = SCR_UPDATE;
        upd_state_ = 1;
        upd_tag_ = "v0.2.41";
        upd_url_ = "https://github.com/te-cl/OldName/releases/tag/v0.2.41";
        upd_asset_name_ = "OldName-0.2.40-setup.exe";
        upd_asset_url_ = "https://github.com/te-cl/OldName/releases/download/v0.2.41/OldName-0.2.40-setup.exe";
        upd_delta_url_ = "https://github.com/te-cl/OldName/releases/download/v0.2.41/OldName-0.2.40-delta.zip";
        upd_delta_sha256_ = "0000000000000000000000000000000000000000000000000000000000000000";
        upd_delta_size_ = 1557916;
        upd_path_ = "C:////Temp////OldName-0.2.40-delta.zip";
        if (state == "update_latest") upd_state_ = 2;
        else if (state == "update_found") upd_state_ = 3;
        else if (state == "update_fail") { upd_state_ = 4; upd_msg_ = "连接失败（12029）"; }
        else if (state == "update_dl") { upd_state_ = 5; upd_got_ = 43253760; upd_size_ = 103435800; upd_use_delta_ = false; }
        else if (state == "update_done") { upd_state_ = 6; upd_use_delta_ = true; }
        else if (state == "update_dlfail") { upd_state_ = 7; upd_msg_ = "下载中断"; }
        return;
    }
    if (state == "more" || state == "quit_confirm") {
        debug_state("story");
        reading_mode_ = false;
        open_more();
        if (state == "quit_confirm") push_screen(SCR_CONFIRM_TITLE);
        return;
    }
    if (state == "more" || state == "quit_confirm") {
        debug_state("story");
        reading_mode_ = false;
        open_more();
        if (state == "quit_confirm") push_screen(SCR_CONFIRM_TITLE);
        return;
    }
    if (state == "title_err" || state == "title_err_off") {
        enter_title();
        title_err_ = true;
        title_err_start_ = now_ - (state == "title_err" ? 35 : 105);  // 亮帧 / 灭帧
        return;
    }
    if (state == "disclaimer") {
        disc_text_ = W("本故事纯属虚构，与现实中一切人物、团体、事件无关。如有雷同，纯属巧合。本作不代表作者或任何人及组织的政治立场等一切观点态度。");
        screen_ = SCR_DISCLAIMER;
        return;
    }
    if (state == "chapter") {
        for (int i = 0; i < (int)data_.cmds.size(); ++i) if (data_.cmds[i].op == "chapter") {
            const OnCmd& c = data_.cmds[i];
            chapter_id_ = c.args.size() > 0 ? c.args[0] : "";
            chapter_number_ = c.args.size() > 1 ? c.args[1] : "";
            chapter_title_ = c.args.size() > 2 ? c.args[2] : "";
            time_label_ = on_time_label(c.args.size() > 3 ? c.args[3] : "");
            break;
        }
        screen_ = SCR_CHAPTER;
        return;
    }
    if (state == "epigraph" || state == "gunquote" || state.compare(0, 9, "gunquote:") == 0) {
        bool gq = state.compare(0, 8, "gunquote") == 0;
        int want = state.compare(0, 9, "gunquote:") == 0 ? on_to_int(state.substr(9)) : 0;
        int ei = -1, seen = 0, longest = -1, longest_len = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (gq) {
                if (c.op != "gunquote") continue;
                ++seen;
                int len = c.args.size() > 0 ? (int)c.args[0].size() : 0;
                if (len > longest_len) { longest_len = len; longest = i; }
                if (want > 0 && seen == want) { ei = i; break; }
            } else if (c.op == "epigraph") { ei = i; break; }
        }
        // --capture gunquote 取最长一条，方便检查自动换行；gunquote:N 可指定第 N 条。
        if (gq && want <= 0) ei = longest;
        if (ei >= 0) {
            debug_setup_near(ei);
            epigraph_quote_ = u8_to_w(data_.cmds[ei].args.size() > 0 ? data_.cmds[ei].args[0] : "");
            epigraph_source_ = u8_to_w(data_.cmds[ei].args.size() > 1 ? data_.cmds[ei].args[1] : "");
            gunquote_ = gq;
            if (gq) {
                gunquote_no_ = 0;
                for (int i = 0; i <= ei; ++i) if (data_.cmds[i].op == "gunquote") ++gunquote_no_;
                build_gunquote_layout();
            }
        }
        screen_ = SCR_EPIGRAPH;
        return;
    }
    if (state == "story" || state == "story_say") {
        int narr = -1, think = -1, sayi = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "say" && c.args.size() >= 4) {
                if (c.args[0] == "narr" && narr < 0 && i < 140) narr = i;
                if (c.args[0] == "think" && think < 0 && i < 140) think = i;
                if (c.args[0] == "say" && sayi < 0 && i < 300 && role_has_portrait(c.args[1])) sayi = i;
            }
        }
        if (state == "story_say" && sayi >= 0) {
            debug_setup_near(sayi);
            debug_replay_cast(sayi);
            debug_apply_say(sayi);
            screen_ = SCR_STORY;
            return;
        }
        if (narr < 0) narr = 0;
        debug_setup_near(narr);
        debug_replay_cast(narr);
        debug_apply_say(narr);
        if (think >= 0) {
            std::wstring oldlower = lower_.text;
            OnTextLayout oldlay = lower_.layout;
            std::string oldkind = lower_kind_, oldsp = lower_speaker_, oldem = lower_emote_;
            DWORD oldcol = lower_color_;
            debug_apply_say(think);
            // 同时保留上框思考与下框旁白
            upper_.text = replace_name(on_join_from(data_.cmds[think].args, 3, "|"));
            on_layout_build(frame_, upper_.text, FONT_SMALL, 432, 4, upper_.layout);
            upper_.page = 0; upper_.active = true;
            lower_.text = oldlower; lower_.layout = oldlay; lower_.page = 0; lower_.active = true;
            lower_kind_ = oldkind; lower_speaker_ = oldsp; lower_emote_ = oldem; lower_color_ = oldcol;
            active_upper_ = false;
            type_start_ = now_ - 1000000;
            was_done_ = true;
        }
        screen_ = SCR_STORY;
        return;
    }
    if (state == "phone" || state == "tv" || state == "screen" || state == "radio") {
        int k = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "say" && c.args.size() >= 4 && c.args[0] == state) { k = i; break; }
        }
        if (k >= 0) {
            debug_setup_near(k);
            debug_replay_cast(k);
            debug_apply_say(k);
            // 若前一段有上框，展示上下并置
            for (int i = k - 1; i >= 0 && i > k - 30; --i) {
                const OnCmd& c = data_.cmds[i];
                if (c.op == "say" && c.args.size() >= 4 && c.args[0] == "think") {
                    upper_.text = replace_name(on_join_from(c.args, 3, "|"));
                    on_layout_build(frame_, upper_.text, FONT_SMALL, 432, 4, upper_.layout);
                    upper_.page = 0; upper_.active = true;
                    type_start_ = now_ - 1000000;
                    break;
                }
            }
            active_upper_ = false;
        }
        screen_ = SCR_STORY;
        return;
    }
    if (state == "choice" || state == "choice_disabled") {
        int ci = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            if (data_.cmds[i].op != "choice") continue;
            bool hasEn = false, hasDis = false;
            for (int k = i + 1; k < (int)data_.cmds.size() && data_.cmds[k].op == "opt"; ++k) {
                OnChoiceOpt o;
                if (on_parse_opt(data_.cmds[k], o)) {
                    if (o.cond.empty()) hasEn = true; else hasDis = true;
                }
            }
            if (state == "choice" || (hasEn && hasDis)) { ci = i; break; }
        }
        if (ci < 0) ci = 0;
        debug_setup_near(ci);
        int prev = -1;
        for (int i = ci - 1; i >= 0 && i > ci - 60; --i) if (data_.cmds[i].op == "say") { prev = i; break; }
        if (prev >= 0) { debug_replay_cast(prev); debug_apply_say(prev); }
        enter_choice(ci);
        return;
    }
    if (state == "puzzle" || state == "puzzle_wrong" || state == "puzzle_success" || state.compare(0, 7, "puzzle_") == 0) {
        int pi = -1;
        bool pz_bottom = false;
        if (state.compare(0, 7, "puzzle_") == 0) {
            std::string pid = state.substr(7);
            if (pid.size() > 7 && pid.compare(pid.size() - 7, 7, "_bottom") == 0) {
                pz_bottom = true;
                pid = pid.substr(0, pid.size() - 7);
            }
            for (int i = 0; i < (int)data_.cmds.size(); ++i)
                if (data_.cmds[i].op == "puzzle" && !data_.cmds[i].args.empty() && data_.cmds[i].args[0] == pid) { pi = i; break; }
        }
        if (pi < 0) for (int i = 0; i < (int)data_.cmds.size(); ++i) if (data_.cmds[i].op == "puzzle") { pi = i; break; }
        if (pi < 0) { screen_ = SCR_ERROR; return; }
        debug_setup_near(pi);
        int prev = -1;
        for (int i = pi - 1; i >= 0 && i > pi - 60; --i) if (data_.cmds[i].op == "say") { prev = i; break; }
        if (prev >= 0) { debug_replay_cast(prev); debug_apply_say(prev); }
        enter_puzzle(pi);
        if (pz_bottom) { pz_scroll_by(9999); pz_clamp_sel_to_view(); }
        if (state == "puzzle_wrong" && pz_) { pz_sel_ = (pz_->answer + 1) % (int)pz_->options.size(); submit_puzzle(); pz_state_ = 1; }
        if (state == "puzzle_success" && pz_) { pz_sel_ = pz_->answer; submit_puzzle(); }
        return;
    }
    if (state == "save" || state == "load" || state == "menu" || state == "backlog" || state == "backlog_mid" || state.compare(0, 5, "load:") == 0) {
        // 先搭一个带立绘/对话框的场景，再进覆盖层
        int sayi = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "say" && c.args.size() >= 4 && c.args[0] == "say" && role_has_portrait(c.args[1]) && i > 400 && i < 1400) { sayi = i; break; }
        }
        if (sayi < 0) for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "say" && c.args.size() >= 4 && c.args[0] == "say" && role_has_portrait(c.args[1])) { sayi = i; break; }
        }
        if (sayi < 0) sayi = 0;
        debug_setup_near(sayi);
        debug_replay_cast(sayi);
        debug_apply_say(sayi);
        reading_mode_ = (state != "menu" && state != "save");
        if (state == "menu") { reading_mode_ = false; open_menu(); menu_sel_ = 0; return; }
        if (state == "backlog" || state == "backlog_mid") {
            screen_ = SCR_STORY;
            nav_stack_.clear();
            // 从真实剧本里取最近几条下框台词填入回顾
            int count = 0;
            for (int i = sayi; i >= 0 && count < 6; --i) {
                const OnCmd& c = data_.cmds[i];
                if (c.op == "say" && c.args.size() >= 4 && c.args[0] != "think") {
                    BacklogItem it;
                    it.name = u8_to_w(display_name(c.args[1]).c_str());
                    it.text = replace_name(on_join_from(c.args, 3, "|"));
                    it.color = color_for(c.args[0], c.args[1]);
                    backlog_.push_front(it);
                    ++count;
                }
            }
            // 走真实路径：先打开菜单，再触发“回顾”，确保菜单项也能进入回顾。
            open_menu();
            activate_menu(5);
            if (state == "backlog_mid") backlog_scroll_ = 47;  // 2 行 + 9px，检查像素级滚动的裁切
            return;
        }
        if (state == "save") {
            save_page_ = 0; save_sel_ = 0; confirm_slot_ = -1;
            // 生成两条示例存档，便于截图查看已填格子
            write_slot(0, pc_, "");
            write_slot(1, pc_, "");
            reading_mode_ = true;
            push_screen(SCR_SAVE);
            save_page_ = 0; save_sel_ = 0; confirm_slot_ = -1;
            refresh_page();
            return;
        }
        if (state == "load") {
            write_slot(0, pc_, "");
            write_slot(2, pc_, "");
            write_slot(-1, pc_, "");
            reading_mode_ = true;
            push_screen(SCR_LOAD);
            load_page_ = 0; load_sel_ = 0; confirm_slot_ = -1; load_note_.clear();
            refresh_page();
            return;
        }
        if (state.compare(0, 5, "load:") == 0) {
            // 测试读档翻页：load:3 表示第 3 页（41 至 60 格），不写入示例存档。
            int p = on_to_int(state.substr(5));
            if (p < 1) p = 1;
            if (p > 15) p = 15;
            reading_mode_ = true;
            screen_ = SCR_LOAD;
            nav_stack_.clear();
            nav_stack_.push_back(SCR_STORY);
            load_page_ = p - 1;
            load_sel_ = 0;
            confirm_slot_ = -1;
            load_note_.clear();
            refresh_page();
            return;
        }
        return;
    }
    if (state == "load_be") {
        int bi = -1;
        for (int i = 0; i < (int)data_.cmds.size(); ++i) if (data_.cmds[i].op == "be") { bi = i; break; }
        ending_title_ = bi >= 0 && data_.cmds[bi].args.size() > 1 ? data_.cmds[bi].args[1] : "夜班";
        screen_ = SCR_LOAD;
        load_page_ = 0; load_sel_ = 0; confirm_slot_ = -1;
        load_note_ = "已点亮  " + ending_title_;
        write_slot(0, 0, "");
        refresh_page();
        reading_mode_ = true;
        return;
    }
    if (state == "be" || state == "ending" || state == "ending_card" || state == "ending_result") {
        int ei = -1;
        bool want_main = (state != "be");
        for (int i = 0; i < (int)data_.cmds.size(); ++i) {
            const OnCmd& c = data_.cmds[i];
            if (want_main && c.op == "ending" && c.args.size() >= 1 && c.args[0] == "W-P4") { ei = i; break; }
            if (!want_main && c.op == "be" && c.args.size() >= 1) { ei = i; break; }
        }
        if (ei < 0) { screen_ = SCR_ERROR; return; }
        const OnCmd& ec = data_.cmds[ei];
        ending_id_ = ec.args[0];
        ending_title_ = ec.args.size() > 1 ? ec.args[1] : "";
        ending_kind_ = want_main ? 2 : 1;
        mode_ = want_main ? MODE_MAIN : MODE_BE;
        if (state == "ending_card") {
            t15_played_ = want_main;
            screen_ = SCR_ENDING_CARD;
            return;
        }
        if (state == "ending_result") {
            t15_played_ = true;
            unlocked_.insert("W-P4");
            unlocked_.insert("W-P1");
            unlocked_.insert("BE-01");
            unlocked_.insert("BE-07");
            unlocked_.insert("C-P1");
            ending_result_sel_ = 0;
            screen_ = SCR_ENDING_RESULT;
            return;
        }
        // 取段内第一条正文，配背景/立绘
        int sayi = -1;
        for (int i = ei + 1; i < (int)data_.cmds.size() && i < ei + 60; ++i) {
            const OnCmd& c = data_.cmds[i];
            if (c.op == "endbe" || c.op == "endending") break;
            if (c.op == "say" && c.args.size() >= 4) { sayi = i; break; }
        }
        debug_setup_near(ei + 1);
        if (sayi >= 0) {
            debug_replay_cast(sayi);
            debug_apply_say(sayi);
            // 有@if包裹时，取到的可能不是实际首句；只作画面展示
        } else {
            lower_.active = true; lower_.text = W("……"); lower_.page = 0;
            on_layout_build(frame_, lower_.text, FONT_SMALL, 430, 4, lower_.layout);
            active_upper_ = false; type_start_ = now_ - 1000000;
        }
        active_upper_ = false;
        screen_ = SCR_STORY;
        return;
    }
    if (state == "settings") {
        nav_stack_.clear();
        nav_stack_.push_back(SCR_TITLE);
        screen_ = SCR_SETTINGS;
        settings_sel_ = 0;
        return;
    }
    if (state == "help" || (state.size() == 5 && state.compare(0, 4, "help") == 0 && state[4] >= '1' && state[4] <= '9')) {
        nav_stack_.clear();
        nav_stack_.push_back(SCR_TITLE);
        screen_ = SCR_HELP;
        help_page_ = (state.size() > 4) ? (state[4] - '1') : 0;
        if (help_page_ < 0) help_page_ = 0;
        if (help_page_ >= ON_HELP_PAGES) help_page_ = ON_HELP_PAGES - 1;
        return;
    }
    if (state == "changelog") {
        nav_stack_.clear();
        nav_stack_.push_back(SCR_TITLE);
        screen_ = SCR_CHANGELOG;
        changelog_page_ = 0;
        return;
    }
    if (state == "chapters") {
        nav_stack_.clear();
        nav_stack_.push_back(SCR_TITLE);
        screen_ = SCR_CHAPTERS;
        chapter_sel_ = 0;
        return;
    }
    if (state == "endings" || state == "endings_all") {
        if (state == "endings_all") {
            for (size_t i = 0; i < data_.endings.size(); ++i) unlocked_.insert(data_.endings[i].id);
        } else {
            unlocked_.insert("W-P1"); unlocked_.insert("W-P3"); unlocked_.insert("W-P4");
            unlocked_.insert("C-P1"); unlocked_.insert("W-R1");
            unlocked_.insert("BE-01"); unlocked_.insert("BE-02"); unlocked_.insert("BE-04");
            unlocked_.insert("BE-07"); unlocked_.insert("BE-12"); unlocked_.insert("BE-23");
            unlocked_.insert("BE-30"); unlocked_.insert("BE-41"); unlocked_.insert("BE-50");
            unlocked_.insert("BE-51");
        }
        nav_stack_.clear();
        nav_stack_.push_back(SCR_TITLE);
        screen_ = SCR_ENDINGS;
        return;
    }
    enter_title();
}

// ===================== 自动游玩 / 测试 =====================
int Game::pick_greedy() const {
    // 有见证路径的选择严格按见证走；未列出的选择再按评分兜底。
    {
        int pn = 0;
        const OnPlanStep* plan = on_wp4_plan(&pn);
        for (int k = 0; k < pn; ++k) {
            if (choice_id_ != plan[k].choice) continue;
            for (int i = 0; i < (int)choice_opts_.size(); ++i) {
                if (choice_enabled_[i] && choice_opts_[i].target == plan[k].target) return i;
            }
        }
    }
    // 革命章：见证路径默认继续阅读、遇到危险选择跳车，不中途跳过本章。
    if (choice_id_ == "ch09_5_warning") {
        for (int i = 0; i < (int)choice_opts_.size(); ++i)
            if (choice_enabled_[i] && choice_opts_[i].target == "ch09_5_start") return i;
    }
    int best = -1;
    double best_score = -1e18;
    for (int i = 0; i < (int)choice_opts_.size(); ++i) {
        if (!choice_enabled_[i]) continue;
        const OnChoiceOpt& o = choice_opts_[i];
        if (o.target.compare(0, 3, "BE-") == 0) continue;
        double s = 0.0;
        if (chapter_id_ == "ch09_5" && o.target != "ch10") s += 60.0;
        if (o.target == "W-P4") s += 50000.0;
        if (o.target == "W-P1" || o.target == "W-P2" || o.target == "W-P3") s += 100.0;
        if (o.target == "ch07c_fail" || o.target == "ch07c_success") s -= 50.0;
        // 章节目标 / 本地标签只在同分时参考
        std::vector<std::string> asg = on_split(o.set, ',');
        for (size_t k = 0; k < asg.size(); ++k) {
            std::string a = on_trim(asg[k]);
            if (a.empty()) continue;
            std::string key, op, val;
            size_t p = a.find("+=");
            if (p != std::string::npos) { key = on_trim(a.substr(0, p)); op = "+="; val = on_trim(a.substr(p + 2)); }
            else {
                p = a.find("-=");
                if (p != std::string::npos) { key = on_trim(a.substr(0, p)); op = "-="; val = on_trim(a.substr(p + 2)); }
                else {
                    p = a.find('=');
                    if (p != std::string::npos) { key = on_trim(a.substr(0, p)); op = "="; val = on_trim(a.substr(p + 1)); }
                    else continue;
                }
            }
            int n = on_to_int(val);
            double d = (op == "+=") ? n : (op == "-=" ? -n : n);
            if (key == "fragments") s += 2500.0 * d;
            else if (key.compare(0, 5, "frag_") == 0) s += 1800.0 * (op == "=" ? 1.0 : d);
            else if (key == "truth") s += 500.0 * d;
            else if (key == "solidarity") s += 700.0 * d;
            else if (key == "w_thought") s += 120.0 * d;
            else if (key == "c_thought") s -= 120.0 * d;
            else if (key == "a_trust" || key == "d_trust") s += 220.0 * d;
            else if (key == "b_trust" || key == "c_trust") s += 20.0 * d;
            else if (key == "kept_page") s += (val == "1") ? 500.0 : -60.0;
            else if (key == "read_book") s += (val == "1") ? 300.0 : 0.0;
            else if (key == "helped_D") s += (val == "1") ? 400.0 : 0.0;
            else if (key == "reported_book") s += (val == "1") ? -400.0 : 0.0;
            else if (key == "defied_ranking") s += (val == "1") ? 80.0 : 0.0;
            else if (key == "copied_page" || key == "kept_data" || key == "leak_to_workers") s += (val == "1") ? 120.0 : 0.0;
            else if (key == "romance") {
                if (val == "C") s += 80.0;
                else if (val == "B") s += 30.0;
            } else if (key == "line" || key == "origin") {
                if (val == "worker") s += 60.0;
                else if (val == "capital") s -= 10.0;
            } else if (key == "final_choice") {
                if (val == "recite") s += 3000.0;
            } else if (key == "capital_progressive") {
                if (val == "1") s += 1000.0;
            } else if (key == "startup_success" || key == "startup_failed") {
                // 工作线不会走到这里
            } else if (key == "frag_guo" || key == "name_complete" || key == "grandfather_truth") {
                s += 800.0 * (op == "=" ? 1.0 : d);
            }
        }
        if (o.target == "ch00_t1_w" || o.target == "ch00_t2_w" || o.target == "ch00_t3_w") s += 150.0;
        s += 0.0001 * i; // 同分取靠后的选项（通常更主动）
        if (s > best_score) { best_score = s; best = i; }
    }
    return best;
}

int Game::pick_be01() const {
    if (choice_id_ == "ch01_phone") return 0;
    if (choice_id_ == "ch00_think1" || choice_id_ == "ch00_think2" || choice_id_ == "ch00_think3") {
        for (int i = 0; i < (int)choice_opts_.size(); ++i)
            if (choice_enabled_[i] && choice_opts_[i].target.find("_none") != std::string::npos) return i;
        return next_enabled_choice(0, 1);
    }
    if (choice_id_ == "ch00_after_school") {
        for (int i = 0; i < (int)choice_opts_.size(); ++i)
            if (choice_enabled_[i] && choice_opts_[i].target == "ch00_home") return i;
    }
    // 其它选择：选第一个不是 BE 的可选项
    for (int i = 0; i < (int)choice_opts_.size(); ++i)
        if (choice_enabled_[i] && choice_opts_[i].target.compare(0, 3, "BE-") != 0) return i;
    return next_enabled_choice(0, 1);
}

bool Game::run_autoplay_loop(DWORD& fake, int maxsteps, bool greedy, std::string& trace, int& steps) {
    steps = 0;
    std::string last_ch;
    for (int it = 0; it < maxsteps; ++it) {
        ++steps;
        fake += 120;
        tick(fake);
        if (screen_ == SCR_ERROR) return true;
        if (screen_ == SCR_LOAD || screen_ == SCR_ENDING_RESULT) return true;
        if (waiting_) continue;
        switch (screen_) {
        case SCR_DISCLAIMER:
        case SCR_CHAPTER:
        case SCR_EPIGRAPH:
        case SCR_ENDING_CARD:
            if (screen_ == SCR_CHAPTER && last_ch != chapter_id_) {
                last_ch = chapter_id_;
                trace += "CHAPTER|" + chapter_id_ + "|" + chapter_number_ + " " + chapter_title_ + "\n";
            }
            if (screen_ == SCR_EPIGRAPH && gunquote_) {
                char gb[96];
                sprintf(gb, "GUNQUOTE|%d|%d|%d/%d\n", gunquote_no_, (int)epigraph_quote_.size(),
                        gunquote_page_ + 1, epigraph_layout_.pages());
                trace += gb;
            }
            advance();
            break;
        case SCR_STORY:
            type_start_ = now_ - 1000000;
            advance_story();
            break;
        case SCR_CHOICE: {
            int pick = -1;
            // --playtest be51：其余选择照 W-P4 见证走，只有“不跳车”这一步强制选 BE-51。
            if (autoplay_be51_ && choice_id_ == "ch09_5_jump") {
                for (int oi = 0; oi < (int)choice_opts_.size(); ++oi) {
                    if (choice_enabled_[oi] && choice_opts_[oi].target == "BE-51") { pick = oi; break; }
                }
            }
            if (pick < 0) {
                if (greedy) {
                    int pn = 0;
                    const OnPlanStep* pl = on_wp4_plan(&pn);
                    for (int pk = 0; pk < pn && pick < 0; ++pk) {
                        if (choice_id_ != pl[pk].choice) continue;
                        for (int oi = 0; oi < (int)choice_opts_.size(); ++oi) {
                            if (choice_enabled_[oi] && choice_opts_[oi].target == pl[pk].target) { pick = oi; break; }
                        }
                    }
                    if (pick < 0) pick = pick_greedy();
                } else {
                    pick = pick_be01();
                }
            }
            if (pick < 0) return true;
            trace += "EN|";
            for (int ei = 0; ei < (int)choice_enabled_.size(); ++ei) trace += (choice_enabled_[ei] ? "1" : "0");
            trace += "|";
            {
                int pn = 0; const OnPlanStep* pl = on_wp4_plan(&pn);
                trace += "PLAN|";
                for (int pk = 0; pk < pn; ++pk) if (choice_id_ == pl[pk].choice) trace += std::string(pl[pk].target) + "|";
            }
            trace += "CHOICE|" + choice_id_ + "|" + std::to_string(pick) + "|" + w_to_u8(choice_opts_[pick].text) +
                     "|" + choice_opts_[pick].target + "|" + choice_opts_[pick].set + "\n";
            choose_option(pick);
            break;
        }
        case SCR_PUZZLE:
            if (!pz_) return true;
            if (pz_state_ == 2) { trace += "PUZZLE_OK|" + pz_id_ + "\n"; continue_puzzle(); }
            else { pz_sel_ = pz_->answer; submit_puzzle(); }
            break;
        default:
            return true;
        }
    }
    return false;
}

void Game::finish_autoplay(const std::string& mode, const std::string& outpath, const std::string& extra) {
    std::string o;
    o += "playtest mode=" + mode + "\n";
    o += extra;
    o += "ending_id=" + ending_id_ + "\n";
    o += "ending_title=" + ending_title_ + "\n";
    o += "ending_kind=" + std::to_string(ending_kind_) + "\n";
    o += "screen=" + std::to_string(screen_) + "\n";
    o += "t15_played=" + std::to_string(t15_played_ ? 1 : 0) + "\n";
    o += "be_t15_violation=" + std::to_string(be_t15_violation_ ? 1 : 0) + "\n";
    int cnt = 0;
    for (size_t i = 0; i < data_.endings.size(); ++i) if (unlocked_.count(data_.endings[i].id)) ++cnt;
    o += "unlocked=" + std::to_string(cnt) + "/" + std::to_string((int)data_.endings.size()) + "\n";
    o += "vars:";
    for (std::map<std::string, std::string>::iterator it = vars_.begin(); it != vars_.end(); ++it)
        o += " " + it->first + "=" + it->second;
    o += "\n";
    write_atomic(outpath, o);
}

void Game::autoplay_all_endings(const std::string& kind, const std::string& outpath) {
    std::string o;
    o += "autoplay all endings kind=" + kind + "\n";
    int tested = 0, passed = 0;
    for (size_t e = 0; e < data_.endings.size(); ++e) {
        const OnEnding& en = data_.endings[e];
        if (en.kind != kind) continue;
        ++tested;
        now_ = now_ms();
        DWORD fake = 5000;
        vars_.clear(); name_ = kDefaultName;
        reading_mode_ = true;
        mode_ = MODE_STORY;
        cast_.clear(); mirror_role_.clear(); mirror_emote_.clear(); speaker_.clear();
        upper_ = LineState(); lower_ = LineState(); active_upper_ = false;
        backlog_.clear(); anim_.clear(); waiting_ = false; fade_active_ = false; black_alpha_ = 0;
        auto_mode_ = false; skip_mode_ = false; pace_override_.clear();
        ending_id_.clear(); ending_title_.clear(); ending_kind_ = 0;
        t15_played_ = false; be_t15_violation_ = false;
        gunquote_ = false; gunquote_no_ = 0; gunquote_page_ = 0;
        bg_ = "BG00"; bgm_ = "none"; audio::set_mood("none");
        nav_stack_.clear(); pc_ = 0;
        int t = resolve_target(en.id);
        std::string detail;
        if (t < 0) { detail = "label-missing"; }
        else {
            pc_ = t; screen_ = SCR_STORY;
            exec_until_wait();
            std::string trace;
            int steps = 0;
            bool finished = run_autoplay_loop(fake, 60000, true, trace, steps);
            bool ok = finished && ending_id_ == en.id;
            if (kind == "be") ok = ok && screen_ == SCR_LOAD && !be_t15_violation_ && unlocked_.count(en.id);
            else ok = ok && screen_ == SCR_ENDING_RESULT && t15_played_ && unlocked_.count(en.id);
            detail = std::string(ok ? "PASS" : "FAIL") + " steps=" + std::to_string(steps) + " screen=" + std::to_string(screen_) + " got=" + ending_id_;
            if (ok) ++passed;
        }
        o += (detail.compare(0, 4, "PASS") == 0 ? "PASS  " : "FAIL  ") + en.id + " " + en.title + "  " + detail + "\n";
    }
    int cnt = 0;
    for (size_t i = 0; i < data_.endings.size(); ++i) if (unlocked_.count(data_.endings[i].id)) ++cnt;
    o += "tested=" + std::to_string(tested) + " passed=" + std::to_string(passed) + " unlocked=" + std::to_string(cnt) + "\n";
    o += (passed == tested && tested > 0 ? "RESULT: PASS\n" : "RESULT: FAIL\n");
    write_atomic(outpath, o);
}

#ifdef _WIN32
void Game::autoplay_run(const std::string& mode, const std::string& outpath) {
    now_ = now_ms();
    reading_mode_ = false;
    autoplay_be51_ = (mode == "be51");
    if (mode == "be-all" || mode == "ending-all") {
        autoplay_all_endings(mode == "be-all" ? "be" : "main", outpath);
        return;
    }
    std::string trace;
    DWORD fake = 1000;
    int steps = 0;
    bool finished = false;
    if (mode.compare(0, 4, "end:") == 0) {
        // 测试入口：直接从某个结局段开头播放（只用于自动化验证结局段本身）
        std::string id = mode.substr(4);
        start_new_game();
        vars_.clear(); name_ = kDefaultName; reading_mode_ = true; mode_ = MODE_STORY;
        cast_.clear(); mirror_role_.clear(); mirror_emote_.clear(); speaker_.clear();
        upper_ = LineState(); lower_ = LineState(); active_upper_ = false;
        backlog_.clear(); anim_.clear(); waiting_ = false; fade_active_ = false; black_alpha_ = 0;
        ending_id_.clear(); ending_title_.clear(); ending_kind_ = 0; t15_played_ = false;
        bg_ = "BG00"; bgm_ = "none"; audio::set_mood("none");
        int t = resolve_target(id);
        if (t < 0) { fail("测试入口找不到结局：" + id); }
        else { pc_ = t; screen_ = SCR_STORY; exec_until_wait(); }
        finished = run_autoplay_loop(fake, 100000, true, trace, steps);
        bool ok = finished && screen_ == SCR_ENDING_RESULT && ending_id_ == id;
        std::string extra = trace;
        extra += "steps=" + std::to_string(steps) + "\n";
        extra += std::string(ok ? "RESULT: PASS\n" : "RESULT: FAIL\n");
        finish_autoplay(mode, outpath, extra);
        return;
    }
    if (mode == "auto") {
        // 自动播放回归测试：触屏按钮与菜单两条路径都要能开、能推进、关掉后停住。
        start_new_game();
        DWORD fake = 1000;
        for (int i = 0; i < 3000 && screen_ != SCR_STORY; ++i) {
            fake += 200; tick(fake);
            if (waiting_) continue;
            if (screen_ == SCR_DISCLAIMER || screen_ == SCR_CHAPTER || screen_ == SCR_EPIGRAPH || screen_ == SCR_ENDING_CARD) advance();
            else break;
        }
        bool reached = (screen_ == SCR_STORY);
        auto changed = [&](int last_pc, const std::string& last_text) {
            return pc_ != last_pc || (w_to_u8(lower_.text) + "|" + w_to_u8(upper_.text)) != last_text;
        };
        auto pump = [&](int n) {
            int moved = 0; int lp = pc_; std::string lt = w_to_u8(lower_.text) + "|" + w_to_u8(upper_.text);
            for (int i = 0; i < n && screen_ == SCR_STORY; ++i) {
                fake += 150; tick(fake);
                if (changed(lp, lt)) { ++moved; lp = pc_; lt = w_to_u8(lower_.text) + "|" + w_to_u8(upper_.text); }
            }
            return moved;
        };
        // 路径一：剧情顶部触屏控制条的“自动”
        story_bar_action(0);
        bool bar_on = auto_mode_ && screen_ == SCR_STORY;
        int m1 = pump(40);
        // 再点一次关闭，确认停住
        int stop_pc = pc_;
        std::string stop_text = w_to_u8(lower_.text) + "|" + w_to_u8(upper_.text);
        story_bar_action(0);
        bool bar_off = !auto_mode_;
        pump(40);
        int m_off = (pc_ != stop_pc || (w_to_u8(lower_.text) + "|" + w_to_u8(upper_.text)) != stop_text) ? 1 : 0;
        // 路径二：菜单里的“自动”
        open_menu();
        menu_sel_ = 3;
        activate_menu(3);
        bool menu_on = auto_mode_ && screen_ == SCR_STORY;
        int m2 = pump(800);
        // 路径三：按住“快进”连续跳行，松开停住（需要触屏界面启用）
        bool hold_ok = true, hold_stop_ok = true;
        std::string hold_note = "skip (touch ui off)";
#if ON_TOUCH_UI
        {
            // 先关掉自动，避免自动推进干扰“松开后应停住”的判断。
            if (auto_mode_) story_bar_action(0);
            bool at_choice = (screen_ == SCR_CHOICE);
            if (at_choice) {
                for (int i = 0; i < (int)choice_opts_.size(); ++i) if (choice_enabled_[i]) { choose_option(i); break; }
            }
            // 快进按钮在底部控制条：x 130..238、y 244..268
            press_at(180, 256);
            bool held = hold_skip_;
            int m3 = pump(15);
            release_press();
            bool released = !hold_skip_;
            // 松开后可能还挂着一次 @wait/@fade 的收尾，最多再放行一句；
            // 若快进没停，40 个 tick 会连跳十几句。
            int m_after = pump(40);
            bool stopped = (m_after <= 1);
            hold_ok = held && released && m3 >= 2 && !auto_mode_;
            hold_stop_ok = stopped;
            hold_note = std::string(held ? "PASS" : "FAIL") + " hold skip pressed moved=" + std::to_string(m3) +
                        " released=" + std::to_string(released ? 1 : 0) + " after_release_moved=" + std::to_string(m_after);
            // 单击快进按钮（不按住）不应切换开关
            story_bar_action(1);
            if (skip_mode_) hold_ok = false;
        }
#endif
        bool ok = reached && bar_on && bar_off && m_off == 0 && menu_on && m1 >= 2 && m2 >= 2 && hold_ok && hold_stop_ok;
        trace += std::string(reached ? "PASS" : "FAIL") + " reach story before auto\n";
        trace += std::string(bar_on ? "PASS" : "FAIL") + " bar auto on (moved=" + std::to_string(m1) + ")\n";
        trace += std::string((bar_off && m_off == 0) ? "PASS" : "FAIL") + " bar auto off stopped (moved=" + std::to_string(m_off) + ")\n";
        trace += std::string(menu_on ? "PASS" : "FAIL") + " menu auto on (moved=" + std::to_string(m2) + ", screen=" + std::to_string(screen_) + " pc=" + std::to_string(pc_) + ")\n";
        trace += hold_note + "\n";
        trace += std::string(ok ? "RESULT: PASS\n" : "RESULT: FAIL\n");
        finish_autoplay(mode, outpath, trace);
        return;
    }
    start_new_game();
    bool greedy = (mode != "be01");
    finished = run_autoplay_loop(fake, 600000, greedy, trace, steps);
    std::string extra = trace;
    extra += "steps=" + std::to_string(steps) + "\n";
    extra += std::string(finished ? "finished=1\n" : "finished=0\n");
    bool ok = false;
    if (mode == "be51") {
        // 真实选项目标：ch09_5_warning 选“继续阅读”，ch09_5_jump 选 target=BE-51。
        bool reach = finished && screen_ == SCR_LOAD && ending_id_ == "BE-51" && unlocked_.count("BE-51") != 0 &&
                     !t15_played_ && !be_t15_violation_;
        extra += std::string(reach ? "PASS" : "FAIL") + " reach BE-51 via ch09_5_jump real choice (ending_id=" +
                 ending_id_ + " ending_title=" + ending_title_ + " screen=" + std::to_string(screen_) +
                 " t15_played=" + std::to_string(t15_played_ ? 1 : 0) +
                 " be_t15_violation=" + std::to_string(be_t15_violation_ ? 1 : 0) +
                 " unlocked=" + std::to_string((int)unlocked_.count("BE-51")) + "/" + std::to_string((int)data_.endings.size()) + ")\n";
        bool auto_ok = auto_valid_;
        bool back = false;
        if (auto_ok) {
            back = load_path(save_path(-1)) && screen_ == SCR_CHOICE && choice_id_ == "ch09_5_jump";
            extra += std::string(back ? "PASS" : "FAIL") + " load auto -> back to ch09_5_jump before choice (screen=" +
                     std::to_string(screen_) + " choice=" + choice_id_ + ")\n";
            extra += "auto_pc=" + std::to_string(pc_) + " auto_chapter=" + chapter_id_ + "\n";
        } else {
            extra += "FAIL auto save missing after BE-51\n";
        }
        extra += std::string((reach && auto_ok && back) ? "RESULT: PASS\n" : "RESULT: FAIL\n");
        finish_autoplay(mode, outpath, extra);
        autoplay_be51_ = false;
        return;
    }
    if (mode == "be01") {
        ok = (screen_ == SCR_LOAD && ending_id_ == "BE-01" && unlocked_.count("BE-01") != 0);
        extra += std::string(ok ? "PASS" : "FAIL") + " reach BE-01 via ch01_phone choice\n";
        // BE 后回读档：默认自动存档；读自动存档应回到 ch01_phone 选择前
        bool auto_ok = auto_valid_;
        bool loaded = false, at_choice = false;
        std::string before_lower = w_to_u8(lower_.text);
        if (auto_ok) {
            loaded = load_path(save_path(-1));
            at_choice = (screen_ == SCR_CHOICE && choice_id_ == "ch01_phone");
            extra += std::string((loaded && at_choice) ? "PASS" : "FAIL") + " load auto -> back to ch01_phone before choice (screen=" +
                     std::to_string(screen_) + " choice=" + choice_id_ + ")\n";
            extra += "auto_pc=" + std::to_string(pc_) + " auto_chapter=" + chapter_id_ + "\n";
        } else {
            extra += "FAIL auto save missing after BE\n";
        }
        // 从自动档选“挂掉，继续投简历”应继续（不再次进入 BE）
        if (at_choice) {
            bool cont_ok = false;
            for (int i = 0; i < (int)choice_opts_.size(); ++i) {
                if (choice_enabled_[i] && choice_opts_[i].target == "ch01_after_phone") { choose_option(i); cont_ok = true; break; }
            }
            if (cont_ok) {
                DWORD f2 = fake + 1000;
                std::string tr2; int st2 = 0;
                run_autoplay_loop(f2, 400, true, tr2, st2);
                extra += std::string(screen_ != SCR_LOAD && ending_id_ != "BE-01" ? "PASS" : "FAIL") + " after loading auto, continue option leaves BE path\n";
                extra += "after_continue screen=" + std::to_string(screen_) + " pc=" + std::to_string(pc_) + " chapter=" + chapter_id_ + "\n";
            } else extra += "FAIL no continue option found\n";
        }
        extra += std::string((ok && auto_ok && loaded && at_choice) ? "RESULT: PASS\n" : "RESULT: FAIL\n");
        finish_autoplay(mode, outpath, extra);
        return;
    }
    // greedy 主线
    bool main_ok = (screen_ == SCR_ENDING_RESULT && ending_kind_ == 2);
    if (mode == "w-p4") main_ok = main_ok && ending_id_ == "W-P4";
    extra += std::string(finished ? "PASS" : "FAIL") + " autoplay finished\n";
    extra += std::string(main_ok ? "PASS" : "FAIL") + " main ending reached (mode " + mode + ", ending " + ending_id_ + ")\n";
    if (ending_id_ == "W-P4") {
        bool cond = (vars_["fragments"] == "8" && on_to_int(vars_["truth"]) >= 8 && on_to_int(vars_["solidarity"]) >= 15 &&
                     (vars_["origin"] == "worker" || vars_["origin"].empty() == false) );
        extra += std::string(cond ? "PASS" : "FAIL") + " W-P4 condition snapshot: fragments=" + vars_["fragments"] + " truth=" + vars_["truth"] + " solidarity=" + vars_["solidarity"] + " origin=" + vars_["origin"] + " line=" + vars_["line"] + " final_choice=" + vars_["final_choice"] + "\n";
        main_ok = main_ok && cond;
    }
    extra += std::string((finished && main_ok) ? "RESULT: PASS\n" : "RESULT: FAIL\n");
    finish_autoplay(mode, outpath, extra);
}

void Game::savetest_run(const std::string& outpath) {
    now_ = now_ms();
    reading_mode_ = false;
    start_new_game();
    DWORD fake = now_ + 1000;
    int steps = 0;
    std::string o = "savetest\n";
    // 推进到第一句正文
    for (int i = 0; i < 5000; ++i) {
        fake += 150;
        tick(fake);
        if (waiting_) continue;
        if (screen_ == SCR_DISCLAIMER || screen_ == SCR_CHAPTER || screen_ == SCR_EPIGRAPH || screen_ == SCR_ENDING_CARD) { advance(); continue; }
        if (screen_ == SCR_STORY) break;
        if (screen_ == SCR_ERROR) break;
    }
    bool ok = (screen_ == SCR_STORY && lower_.active);
    o += std::string(ok ? "PASS" : "FAIL") + " reach first story line\n";
    int saved_pc = pc_;
    std::wstring saved_lower = lower_.text;
    std::string saved_chapter = chapter_id_;
    vars_["savetest_marker"] = "7";
    write_slot(0, pc_, "");
    write_slot(299, pc_, "");
    refresh_page();
    bool slot0 = load_slot(0);
    bool ok0 = slot0 && screen_ == SCR_STORY && pc_ == saved_pc && vars_["savetest_marker"] == "7" &&
               lower_.text == saved_lower && chapter_id_ == saved_chapter;
    o += std::string(ok0 ? "PASS" : "FAIL") + " save slot 0 / load restores pc, chapter, text, vars\n";
    o += "slot0 pc=" + std::to_string(pc_) + " chapter=" + chapter_id_ + " lower_len=" + std::to_string((int)lower_.text.size()) + "\n";
    // 前进几行后读 299
    for (int i = 0; i < 6; ++i) { type_start_ = now_ - 1000000; advance_story(); for (int k = 0; k < 80 && waiting_; ++k) { fake += 200; tick(fake); } }
    int moved_pc = pc_;
    bool slot299 = load_slot(299);
    bool ok299 = slot299 && pc_ == saved_pc && lower_.text == saved_lower && vars_["savetest_marker"] == "7";
    o += std::string(ok299 ? "PASS" : "FAIL") + " page 15 slot 300 (slot_299) save / load\n";
    o += "moved_pc=" + std::to_string(moved_pc) + " restored_pc=" + std::to_string(pc_) + "\n";
    // 覆盖同格
    vars_["savetest_marker"] = "9";
    write_slot(0, pc_, "");
    load_slot(0);
    o += std::string(vars_["savetest_marker"] == "9" ? "PASS" : "FAIL") + " overwrite slot 0\n";
    // 走到第一个选择，检查自动存档
    bool at_choice = false;
    for (int i = 0; i < 20000; ++i) {
        fake += 150;
        tick(fake);
        if (waiting_) continue;
        if (screen_ == SCR_STORY) { type_start_ = now_ - 1000000; advance_story(); continue; }
        if (screen_ == SCR_CHOICE) { at_choice = true; break; }
        if (screen_ == SCR_ERROR) break;
    }
    o += std::string(at_choice ? "PASS" : "FAIL") + " reach first @choice\n";
    if (at_choice) {
        bool auto_ok = auto_valid_ && auto_info_.pc == pc_;
        o += std::string(auto_ok ? "PASS" : "FAIL") + " auto save written before choice (pc=" + std::to_string(pc_) + " auto_pc=" + std::to_string(auto_info_.pc) + ")\n";
        std::string cid = choice_id_;
        bool load_auto = load_path(save_path(-1));
        bool back = load_auto && screen_ == SCR_CHOICE && choice_id_ == cid && pc_ == auto_info_.pc;
        o += std::string(back ? "PASS" : "FAIL") + " load auto returns to same choice\n";
        // 损坏存档：不崩溃、不改变当前状态
        {
            std::string junk = "this is not a save file\n";
            write_atomic(save_path(5), junk);
            int before_pc = pc_;
            bool corrupt_ok = !load_slot(5) && pc_ == before_pc && screen_ == SCR_CHOICE;
            o += std::string(corrupt_ok ? "PASS" : "FAIL") + " corrupt save rejected; state intact; original file kept\n";
            DeleteFileA(save_path(5).c_str());
        }
        if (option_enabled(choice_sel_)) {
            choose_option(choice_sel_);
            for (int i = 0; i < 200; ++i) {
                fake += 200;
                tick(fake);
                if (waiting_) continue;
                if (screen_ == SCR_STORY) { type_start_ = now_ - 1000000; advance_story(); }
                else if (screen_ == SCR_CHOICE || screen_ == SCR_LOAD || screen_ == SCR_ENDING_RESULT || screen_ == SCR_ERROR) break;
            }
            o += std::string(screen_ != SCR_ERROR ? "PASS" : "FAIL") + " choose option and continue (screen=" + std::to_string(screen_) + ")\n";
        }
    }
    int pass = 0, fail = 0;
    {
        std::vector<std::string> ls = on_split(o, '\n');
        for (size_t i = 0; i < ls.size(); ++i) {
            if (ls[i].compare(0, 4, "PASS") == 0) ++pass;
            else if (ls[i].compare(0, 4, "FAIL") == 0) ++fail;
        }
    }
    o += "pass=" + std::to_string(pass) + " fail=" + std::to_string(fail) + "\n";
    o += (fail == 0 ? "RESULT: PASS\n" : "RESULT: FAIL\n");
    write_atomic(outpath, o);
}

#endif  // _WIN32 测试驱动
