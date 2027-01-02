#ifndef OLDNAME_ON_H
#define OLDNAME_ON_H

#include "vn.h"
#include <deque>
#include <set>

struct OnRender;

// ===================== 运行时数据 =====================
struct OnCmd {
    std::string op;
    std::vector<std::string> args;
    int line;
    OnCmd() : line(0) {}
};

struct OnPuzzle {
    std::string id, title, prompt, hint, success, failure, effect;
    std::vector<std::string> options;
    int answer;
    bool valid;
    OnPuzzle() : answer(-1), valid(false) {}
};

struct OnEnding {
    std::string id, title, kind, chapter;
};

struct OnChar {
    std::string name, color, codex, special;
    std::vector<std::string> exprs;
};

struct OnData {
    std::vector<OnCmd> cmds;
    std::map<std::string, int> labels;
    std::map<std::string, int> chapters;
    std::vector<std::string> chapter_order;
    std::vector<OnPuzzle> puzzles;
    std::map<std::string, int> puzzle_index;
    std::vector<OnEnding> endings;
    std::vector<OnChar> chars;
    std::map<std::string, OnChar> char_map;
    std::map<std::string, std::string> sfx_cat;
    bool has_story, has_puzzles, has_endings, has_chars;
    OnData() : has_story(false), has_puzzles(false), has_endings(false), has_chars(false) {}
    OnEnding* find_ending(const std::string& id);
};

struct OnChoiceOpt {
    std::wstring text;
    std::string target, cond, set;
};

// 排版结果：lines 为折行后的整段文字，pages 为按 maxlines 分页后的页信息。
struct OnTextLayout {
    std::vector<std::wstring> lines;
    std::vector<int> line_start;
    std::vector<int> line_len;
    std::vector<int> page_first;
    std::vector<int> page_count;
    std::vector<int> page_chars;
    void clear();
    int pages() const { return (int)page_first.size(); }
};

// ===================== 解析与表达式 =====================
std::string on_trim(const std::string& s);
std::vector<std::string> on_split(const std::string& s, char sep);
std::string on_join_from(const std::vector<std::string>& a, int from, const std::string& sep);
int on_to_int(const std::string& s);
DWORD on_hex_color(const std::string& s, DWORD def);
std::string on_time_label(const std::string& raw);
std::string on_esc(const std::string& s);
std::string on_unesc(const std::string& s);
bool on_eval_cond(const std::string& expr, const std::map<std::string, std::string>& vars);
void on_apply_set(const std::string& sets, std::map<std::string, std::string>& vars);
// 解谜 effect：数值按增量累加，字符串才覆盖。题目可能同时给 truth=1 与 fragments=1。
void on_apply_effect(const std::string& sets, std::map<std::string, std::string>& vars);
bool on_parse_opt(const OnCmd& c, OnChoiceOpt& out);
bool on_load_all(const std::string& dir, OnData& data, std::string& err);
std::string on_selftest(const std::string& dir, bool& ok);

struct OnSave {
    int version;
    int pc, mode;
    std::string name;
    int playtime;
    std::string chapter_id, chapter_number, chapter_title, time_label;
    std::string bg, bgm;
    std::vector<std::string> cast;  // role|emote|pos
    std::string mirror_role, mirror_emote;
    std::string upper_text, lower_text;
    int upper_page, lower_page;
    int active_upper;
    std::string lower_kind, lower_speaker, lower_emote, lower_color, lower_name;
    std::string ending_id, ending_title;
    int ending_kind;
    int t15_played;
    std::map<std::string, std::string> vars;
    std::string preview, stamp;
    OnSave() : version(1), pc(0), mode(0), playtime(0), upper_page(0), lower_page(0), active_upper(0),
               ending_kind(0), t15_played(0) {}
};
std::string on_save_serialize(const OnSave& s);
bool on_save_parse(const std::string& text, OnSave& s);
std::string on_save_path(const std::string& dir, int slot);  // slot -1 = auto

// ===================== 美术 =====================
bool on_codex_draw(Surface& dst, int x, int y, const std::string& role, const std::string& codex,
                   const std::string& special, const std::string& emote, bool mirror, bool dim);
bool on_codex_blood_overlay(Surface& dst, int x, int y, const std::string& role, const std::string& codex,
                            const std::string& special, const std::string& emote, bool mirror);
bool on_codex_blood_overlay_rect(Surface& dst, int x, int y, int w, int h, const std::string& role, const std::string& codex,
                                 const std::string& special, const std::string& emote, bool mirror);
bool on_codex_draw_rect(Surface& dst, int x, int y, int w, int h, const std::string& role, const std::string& codex,
                        const std::string& special, const std::string& emote, bool mirror, bool dim);
void on_layout_build(Surface& s, const std::wstring& text, FontId font, int maxw, int maxlines,
                     OnTextLayout& out);

// 重置画面切换动画状态（截图与自检用，避免首帧沿用上一张画面）。
void on_render_reset_transition();
// 命中测试（与 on_render.cpp 的布局共用常量）
int on_hit_title(int x, int y);
int on_hit_menu(int x, int y);
int on_hit_choice(int x, int y, int n);
int on_hit_puzzle(int x, int y, int n);
int on_hit_slot(int x, int y, int& col, int& row);
bool on_hit_page_prev(int x, int y);
bool on_hit_page_next(int x, int y);
int on_hit_settings(int x, int y);
int on_hit_result(int x, int y);
int on_hit_chapter(int x, int y, int n);
// 触屏返回按钮：二级界面左上角标题旁（存档、读档、章节、结局），回顾在右上角，说明在底部中间。
bool on_hit_back(int x, int y);
bool on_hit_backlog_back(int x, int y);
// 说明页底部按钮，返回 0 上一页、1 返回、2 下一页，未命中 -1。
int on_hit_help_btn(int x, int y);
// 内置更新日志的分页总数（由界面绘制模块按嵌入文本排版得出）。
int on_changelog_pages();
// 触屏剧情控制条：自动、快进、回顾、更多。返回 0..3，未命中 -1；Windows 下恒为 -1。
int on_hit_story_bar(int x, int y);
// “更多”面板：存档、读档、设置、章节、返回主菜单、继续游戏。
int on_hit_more(int x, int y);
// 返回主菜单确认框：0 取消、1 确认退出，未命中 -1。
int on_hit_quit_confirm(int x, int y);
// 更新界面底部三个按钮：0 左、1 中、2 右，未命中 -1（Windows 版使用）。
int on_hit_update(int x, int y);

// ===================== 游戏 =====================
enum OnScreen {
    SCR_TITLE = 0, SCR_DISCLAIMER, SCR_CHAPTER, SCR_EPIGRAPH, SCR_STORY, SCR_CHOICE, SCR_PUZZLE,
    SCR_ENDING_CARD, SCR_MENU, SCR_SAVE, SCR_LOAD, SCR_SETTINGS, SCR_ENDINGS, SCR_HELP,
    SCR_CHAPTERS, SCR_ENDING_RESULT, SCR_BACKLOG, SCR_ERROR, SCR_MORE, SCR_CONFIRM_TITLE, SCR_UPDATE,
    SCR_CHANGELOG
};
// 更新功能（检查更新与下载安装包）在 Windows 与 Android 上提供。
#if defined(_WIN32) || defined(__ANDROID__)
#define ON_HAS_UPDATE 1
#else
#define ON_HAS_UPDATE 0
#endif
enum OnMode { MODE_STORY = 0, MODE_BE = 1, MODE_MAIN = 2 };
enum OnSubScreen { SUB_NONE = 0, SUB_SAVE, SUB_LOAD, SUB_SETTINGS, SUB_BACKLOG };
enum OnSettingsItem {
    SET_FULLSCREEN = 0, SET_TEXTSPEED, SET_AUTOSPEED, SET_MUSIC, SET_SFX, SET_SHAKE, SET_FLASH,
#if ON_HAS_UPDATE
    SET_CHECKUPDATE,
    SET_CHANGELOG,
#endif
    SET_BACK
};

#if defined(_WIN32) && !defined(OLDNAME_TOUCH_UI)
const int ON_TITLE_COUNT = 8;  // Windows 主菜单保留“退出”
#else
const int ON_TITLE_COUNT = 7;  // 触屏端没有独立退出项，标题页连按两次返回键退出
#endif
// 触屏剧情控制条：安卓端启用；Windows 下默认关闭，可用 -DOLDNAME_TOUCH_UI 编译预览。
#if !defined(_WIN32) || defined(OLDNAME_TOUCH_UI)
#define ON_TOUCH_UI 1
#else
#define ON_TOUCH_UI 0
#endif
const int ON_TITLE_Y = 100;
const int ON_TITLE_STEP = 17;
// 触屏端主菜单改为两列按钮，按顺序横向填充：每行 2 个，200×26。
// 项数为奇数时，最后一项单独居中。
const int ON_TITLE_BX = 34, ON_TITLE_BY = 102, ON_TITLE_BW = 200, ON_TITLE_BH = 26, ON_TITLE_DX = 212, ON_TITLE_DY = 32;
inline void on_title_item_pos(int i, int& bx, int& by) {
    bx = ON_TITLE_BX + (i % 2) * ON_TITLE_DX;
    if ((ON_TITLE_COUNT % 2) == 1 && i == ON_TITLE_COUNT - 1) bx = (480 - ON_TITLE_BW) / 2;
    by = ON_TITLE_BY + (i / 2) * ON_TITLE_DY;
}
const int ON_MENU_COUNT = 8;
const int ON_MENU_Y = 46;
const int ON_MENU_STEP = 23;
const int ON_SETTINGS_COUNT = SET_BACK + 1;
const int ON_SETTINGS_Y = 40;
#ifdef _WIN32
const int ON_SETTINGS_STEP = 21;  // Windows 设置页多两项更新设置
#else
const int ON_SETTINGS_STEP = 24;
#endif
// 当前版本号，更新检查与帮助页共用。
const char* const ON_VERSION = "0.2.41";
const int ON_HELP_PAGES = 5;
const int ON_GRID_X = 16;
const int ON_GRID_Y = 56;
const int ON_GRID_W = 88;
const int ON_GRID_H = 42;
const int ON_GRID_DX = 90;
const int ON_GRID_DY = 44;
const int ON_AUTO_Y = 28;
const int ON_AUTO_H = 22;
const int ON_PAGE_BTN_Y = 240;
const int ON_PAGE_BTN_H = 18;

class Game {
    friend struct OnRender;
public:
    Game();
    ~Game();
    bool init(HWND hwnd);
    void shutdown();
    void on_key(int vk, bool down);
    void on_char(wchar_t ch);
    void on_mouse(int vx, int vy, bool down, bool right);
    void on_wheel(int delta);
    void on_drag(int x, int y);
    void drag_begin(int y);
    // 触屏按下与抬起：按住“快进”期间连续跳行，松开即停。
    void press_at(int x, int y);
    void release_press();
    void tick(DWORD now);
    void render(Surface& s);
    bool quit() const { return quit_; }
    bool at_title() const { return screen_ == SCR_TITLE; }
    void toggle_fullscreen();
    bool fullscreen() const { return fullscreen_; }
    void set_force_windowed(bool b) { force_windowed_ = b; }

    // 测试与截图
    void debug_state(const std::string& name);
    void start_new_game_for_test() { start_new_game(); }
    void autoplay_run(const std::string& mode, const std::string& outpath);
    void savetest_run(const std::string& outpath);
    void menu_items(std::vector<std::wstring>& out) const;

private:
    struct CastMember { std::string role, emote, pos; };
    struct LineState {
        std::wstring text;
        OnTextLayout layout;
        int page;
        bool active;
        LineState() : page(0), active(false) {}
    };
    struct BacklogItem { std::wstring name, text; DWORD color; BacklogItem() : color(0) {} };

    // 数据与窗口
    OnData data_;
    HWND hwnd_;
    bool quit_;
    bool fullscreen_;
    bool force_windowed_;
    Surface frame_;
    DWORD now_;
    DWORD last_tick_;
    int screen_;
    int mode_;
    std::vector<int> nav_stack_;
    bool reading_mode_;
    std::string data_dir_cache_;

    // 流程
    int pc_;
    bool waiting_;
    DWORD wait_until_;
    DWORD card_start_;
    int chapter_next_;
    std::string ending_id_, ending_title_;
    int ending_kind_;  // 1 be, 2 main
    bool t15_played_;
    bool be_t15_violation_;
    bool started_;
    DWORD playtime_last_;

    // 章节与演出状态
    std::string chapter_id_, chapter_number_, chapter_title_, time_label_;
    std::string bg_, bgm_;
    std::string name_;
    int playtime_ms_;
    std::map<std::string, std::string> vars_;
    std::vector<CastMember> cast_;
    std::string mirror_role_, mirror_emote_;
    std::string speaker_;  // 当前下框说话角色（用于立绘高亮）
    std::string lower_kind_, lower_speaker_, lower_emote_;
    DWORD lower_color_;
    std::wstring epigraph_quote_, epigraph_source_, disc_text_;
    // 枪声题记：与普通题记共用 SCR_EPIGRAPH，靠这个标志切换成白纸黑字血迹页。
    bool gunquote_ = false;
    int gunquote_no_ = 0;       // 第几声（1 起）；0 表示未知，不显示序号
    int gunquote_page_ = 0;
    OnTextLayout epigraph_layout_;  // 枪声题记用；普通题记仍每次现排
    FontId epigraph_font_ = FONT_SMALL;
    std::string error_msg_;
    LineState upper_, lower_;
    bool active_upper_;
    DWORD type_start_;
    int cur_ms_;
    std::string pace_override_;
    std::deque<BacklogItem> backlog_;
    int backlog_scroll_;
    // 动画
    std::string anim_;
    DWORD anim_start_;
    DWORD anim_dur_;
    DWORD shake_start_, shake_dur_;
    int shake_amp_;
    DWORD flash_start_, flash_dur_;
    bool fade_active_;
    DWORD fade_start_, fade_dur_;
    int fade_from_, fade_to_, black_alpha_;
    // 自动/快进
    bool auto_mode_, skip_mode_, ctrl_held_;
    DWORD auto_at_, skip_at_;
    bool was_done_;
    bool autoplay_be51_ = false;  // --playtest be51：走 W-P4 见证到 ch09_5_jump，强制选 BE-51

    // 选择
    std::wstring choice_prompt_;
    std::string choice_id_;
    std::vector<OnChoiceOpt> choice_opts_;
    std::vector<bool> choice_enabled_;
    int choice_sel_;
    int choice_prompt_lines_;

    // 解谜
    std::string pz_id_;
    const OnPuzzle* pz_;
    int pz_sel_;
    int pz_state_;  // 0 答题 1 答错 2 答对
    int pz_wrong_count_;
    std::vector<std::wstring> pz_feedback_lines_;
    std::vector<int> pz_row_y_, pz_row_h_;
    int pz_scroll_, pz_content_h_;
    DWORD pz_feedback_at_;

    // 标题/菜单
    int title_sel_;
    std::string title_mirror_emote_;  // 标题页左侧镜中此刻的主角状态，每次进标题随机
    bool has_continue_;
    int menu_sel_;
    int menu_prev_;
    int sub_from_menu_;
    int load_page_, load_sel_;
    int save_page_, save_sel_;
    int confirm_slot_;
    std::string load_note_;
    std::vector<OnSave> page_saves_;
    std::vector<bool> page_valid_;
    bool auto_valid_;
    OnSave auto_info_;
    int settings_sel_;
    int help_page_;
    int changelog_page_;
    int ending_result_sel_;
    int ending_scroll_;
    DWORD ending_scroll_at_;
    int ending_scroll_max_;
    int chapter_sel_;
    int drag_last_y_, drag_acc_;
    // 标题故障特效：常态故障标题，随机 3 到 8 秒后转红色 ERROR 闪动 2 秒。
    bool title_err_ = false;
    DWORD title_err_start_ = 0;
    DWORD title_fx_t0_ = 0;
    DWORD title_next_fx_ = 0;
    // 触屏快进按住状态；自动播放的到点时刻，0 表示尚未排期。
    bool hold_skip_ = false;
    DWORD auto_due_ = 0;
    // Windows 更新：GitHub Releases 检查与下载。
    bool set_auto_update_ = false;
    bool upd_auto_started_ = false;   // 本次运行是否已做过启动自动检查
    bool upd_auto_pending_ = false;   // 自动检查进行中
    bool upd_title_hint_ = false;     // 主菜单提示发现新版本
    bool upd_is_latest_ = false;      // 检查确认已是最新，主菜单左上角显示当前版本
    int upd_state_ = 0;               // 0 空闲 1 检查中 2 已是最新 3 有新版本 4 检查失败 5 下载中 6 下载完成 7 下载失败
    std::string upd_tag_, upd_url_, upd_asset_name_, upd_asset_url_, upd_asset_sha256_, upd_msg_, upd_path_;
    std::string upd_delta_url_, upd_delta_sha256_;   // Windows 差量更新包（优先于完整安装包）
    long long upd_delta_size_ = 0;                    // 差量包字节数（仅用于更新页提示）
    bool upd_use_delta_ = false;                      // 当前下载/完成的是差量包
    long long upd_size_ = 0, upd_got_ = 0;
    int toast_until_;
    std::wstring toast_;
    bool has_saves_cache_;
    // 设置
    int set_fullscreen_, set_text_speed_, set_auto_speed_, set_music_, set_sfx_, set_shake_, set_flash_;
    // 进度
    std::set<std::string> unlocked_;

    // 状态辅助
    const OnChar* find_char(const std::string& role) const;
    std::string display_name(const std::string& role) const;
    DWORD color_for(const std::string& kind, const std::string& speaker) const;
    bool role_has_portrait(const std::string& role) const;
    std::string role_codex(const std::string& role) const;
    std::string role_special(const std::string& role) const;
    void cast_show(const std::string& role, const std::string& emote, const std::string& pos);
    void cast_hide(const std::string& role);
    bool is_main_alias(const std::string& role) const;
    int pace_ms(const std::string& kind) const;
    int auto_delay_ms() const;
    int text_ms() const;
    static DWORD anim_duration(const std::string& key);

    // 流程
    void start_new_game();
    void start_chapter_reading(const std::string& ch);
    void continue_game();
    void advance();
    void advance_story();
    void exec_until_wait();
    void enter_chapter(int idx);
    void enter_epigraph(int idx);
    void enter_gunquote(int idx);
    void build_gunquote_layout();
    void enter_disclaimer(int idx, const std::string& text);
    void start_say(int idx);
    void start_think(const std::wstring& wt);
    void start_lower(const std::string& kind, const std::string& speaker, const std::string& emote,
                     const std::wstring& wt);
    void enter_choice(int idx);
    void choose_option(int i);
    bool option_enabled(int i) const;
    int next_enabled_choice(int from, int dir) const;
    void enter_puzzle(int idx);
    void pz_ensure_visible();
    void pz_scroll_by(int delta);
    void pz_clamp_sel_to_view();
    void submit_puzzle();
    void continue_puzzle();
    void enter_ending_card(int idx, int kind, const std::string& id, const std::string& title);
    void finish_be();
    void finish_ending();
    void apply_ending_unlock(const std::string& id);
    void on_bgm(const std::string& v);
    int resolve_target(const std::string& t) const;
    void fail(const std::string& msg);

    // 文本
    int lower_maxw(const std::string& kind) const;
    int lower_lineh(const std::string& kind) const;
    void build_text_layouts();
    void clear_thought();
    void clear_lower();
    void clear_scene_text();
    int cur_page_chars() const;
    int cur_page_index() const;
    int cur_pages() const;
    int cur_reveal() const;
    bool page_done() const;
    std::wstring replace_name(const std::string& s) const;
    void add_backlog(const std::wstring& nm, const std::wstring& text, DWORD color);
    void toast(const std::wstring& t, int ms = 1800);

    // 存档
    void write_slot(int slot, int pc, const std::string& preview_override, bool from_auto_ok = true);
    bool load_path(const std::string& path);
    bool load_slot(int slot);
    bool find_latest_save(std::string& path) const;
    void refresh_page();
    void apply_save(const OnSave& s);
    OnSave make_save(int pc, const std::string& preview_override) const;
    std::string preview_text() const;
    std::string data_dir() const;
    std::string save_path(int slot) const;

    // 设置/进度
    void load_settings();
    void save_settings();
    void apply_settings();
    // wrap 为真时到端点回到另一端（触屏点击循环切换）。
    void adjust_setting(int item, int dir, bool wrap = false);
    void load_progress();
    void save_progress();
    void refresh_continue();

    // 导航
    void push_screen(int next);
    void pop_screen();
    void go_title();
    void enter_title();
    void open_menu();
    void open_more();
    void open_update();
    void start_update_check();
    void update_tick();
    void mouse_update(int x, int y);
    void key_update(int vk);
    void start_update_download(bool allow_delta = true);
    void update_action(int slot);
    void story_bar_action(int b);
    void open_load(bool from_menu);
    void open_save();
    void open_settings();
    void open_help();
    void open_endings();
    void open_chapters();
    void open_backlog();
    void activate_title(int item);
    void activate_menu(int item);
    void activate_settings(int item);
    void activate_result(int item);
    void activate_ending_result(int item);
    void activate_ending_card();

    // 输入
    void key_title(int vk);
    void key_story(int vk);
    void key_choice(int vk);
    void key_puzzle(int vk);
    void key_menu(int vk);
    void key_save(int vk);
    void key_load(int vk);
    void key_settings(int vk);
    void key_chapters(int vk);
    void key_help(int vk);
    void key_changelog(int vk);
    void key_backlog(int vk);
    int backlog_max_scroll();
    void key_result(int vk);
    void mouse_title(int x, int y);
    void mouse_story(int x, int y);
    void mouse_choice(int x, int y);
    void mouse_puzzle(int x, int y);
    void mouse_menu(int x, int y);
    void mouse_more(int x, int y);
    void mouse_save(int x, int y);
    void mouse_load(int x, int y);
    void mouse_settings(int x, int y);
    void mouse_chapters(int x, int y);

    // 测试
    int debug_find_preceding_bg(int idx) const;
    void debug_setup_near(int idx);
    void debug_apply_say(int idx);
    void debug_replay_cast(int idx);
    void set_window_fullscreen(bool on);
    int pick_greedy() const;
    int pick_be01() const;
    bool run_autoplay_loop(DWORD& fake, int maxsteps, bool greedy, std::string& trace, int& steps);
    void finish_autoplay(const std::string& mode, const std::string& outpath, const std::string& extra);
    void autoplay_all_endings(const std::string& kind, const std::string& outpath);
};

#endif
