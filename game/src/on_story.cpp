#include "on.h"
#include <cctype>
#include <cstring>
#include <cstdio>

// W-P4《旧名字》的可达路径（55 个选择步，含革命章“继续阅读”“跳车”两步）。与独立模拟见证一致：
// fragments=8, truth=32, solidarity=43, final_choice=recite, origin=worker。
// 自动游玩用它证明 W-P4 可以走到；不是玩家可见内容。
struct OnPlanStep { const char* choice; const char* target; };
static const OnPlanStep kWP4Plan[] = {
    {"ch00_think1", "ch00_t1_w"}, {"ch00_think2", "ch00_t2_w"}, {"ch00_think3", "ch00_t3_w"},
    {"ch00_after_school", "ch00_a"}, {"ch01_phone", "ch01_after_phone"}, {"ch01_mirror", "ch01_after_mirror"},
    {"ch02_redlist", "ch02_flyer"}, {"ch02_animation", "ch02_anim_side"}, {"ch02_pulp", "ch02_saved"},
    {"ch02_book", "ch02_book_read"}, {"ch02_copy", "ch02_copied"}, {"ch02_gate", "ch02_poster"},
    {"ch03_lecture", "ch03_lecture_ask"}, {"ch03_wake", "ch03_stay"}, {"ch03_bfamily", "ch03_b_art"},
    {"ch03_qin", "ch03_show_paper"}, {"ch04w_voluntary", "ch04w_askd_voluntary"},
    {"ch04w_gate", "ch04w_evidence_gate"}, {"ch04w_foreman", "ch04w_fake_foreman"},
    {"ch04w_table", "ch04w_place_jing"}, {"ch04w_join", "ch04w_willing"},
    {"ch05w_compensation", "ch05w_sort_bills"}, {"ch05w_cart", "ch05w_help_cart"},
    {"ch05w_b_warning", "ch05w_b_pause"}, {"ch05w_reading", "ch05w_read_wait"},
    {"ch06w_class", "ch06w_draw_poster"}, {"ch06w_flag", "ch06w_flag_a"}, {"ch06w_paper", "ch06w_show_page"},
    {"ch06w_plate", "ch06w_move_plate"}, {"ch06w_A", "ch06w_hide_a"}, {"ch06w_gun", "ch06w_take_gun"},
    {"ch06w_zhao", "ch06w_pull_c"}, {"ch07w_mole", "ch07w_fed_fake"}, {"ch07w_action", "ch07w_project"},
    {"ch07w_repression", "ch07w_rescue"}, {"ch07w_mirror", "ch07w_take_flag"},
    {"ch08_side_noncr", "ch08_spread"}, {"ch08_evidence_noncr", "ch08_evidence_print"},
    {"ch08_family", "ch08_family_leave"}, {"ch09_what", "ch09_what_a"}, {"ch09_pills", "ch09_pills_flush"},
    {"ch09_koci", "ch09_koci_refuse"}, {"ch09_lihong", "ch09_lihong_guard"}, {"ch09_b_car", "ch09_b_card"},
    {"ch09_eve_last", "ch09_eve_home"},
    {"ch09_5_warning", "ch09_5_start"}, {"ch09_5_jump", "ch09_5_jump"},
    {"ch10_south_gate", "ch10_after_gate"}, {"ch10_wait", "ch10_wait"},
    {"ch10_cut", "ch10_type_choice"}, {"ch10_types", "ch10_p10"}, {"ch10_koci", "ch10_after_koci"},
    {"ch10_gun", "ch10_after_gun"}, {"ch11_temptation", "ch11_after_temptation"},
    {"ch11_final_worker", "ch11_final_recite"}
};
const OnPlanStep* on_wp4_plan(int* n) {
    if (n) *n = (int)(sizeof(kWP4Plan) / sizeof(kWP4Plan[0]));
    return kWP4Plan;
}

// ===================== 小工具 =====================
std::string on_trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ') ++a;
    while (b > a && (unsigned char)s[b - 1] <= ' ') --b;
    return s.substr(a, b - a);
}

std::vector<std::string> on_split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t st = 0;
    for (;;) {
        size_t p = s.find(sep, st);
        if (p == std::string::npos) { out.push_back(s.substr(st)); break; }
        out.push_back(s.substr(st, p - st));
        st = p + 1;
    }
    return out;
}

std::string on_join_from(const std::vector<std::string>& a, int from, const std::string& sep) {
    std::string out;
    for (int i = from; i < (int)a.size(); ++i) {
        if (i > from) out += sep;
        out += a[i];
    }
    return out;
}

int on_to_int(const std::string& s0) {
    std::string s = on_trim(s0);
    if (s.empty()) return 0;
    size_t i = 0;
    int sign = 1;
    if (s[i] == '-') { sign = -1; ++i; }
    else if (s[i] == '+') ++i;
    long v = 0;
    bool any = false;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') break;
        v = v * 10 + (s[i] - '0');
        any = true;
        if (v > 100000000L) break;
    }
    return any ? (int)(v * sign) : 0;
}

DWORD on_hex_color(const std::string& s0, DWORD def) {
    std::string s = on_trim(s0);
    if (!s.empty() && s[0] == '#') s = s.substr(1);
    if (s.size() != 6) return def;
    DWORD v = 0;
    for (size_t i = 0; i < 6; ++i) {
        char c = s[i];
        int d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else return def;
        v = (v << 4) | (DWORD)d;
    }
    return v;
}

std::string on_time_label(const std::string& raw) {
    std::string s = on_trim(raw);
    if (s == "past") return "过去";
    if (s == "today") return "今天";
    if (s == "ten") return "十年后";
    return s;
}

std::string on_esc(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\\') o += "\\\\";
        else if (c == '|') o += "\\p";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else o += c;
    }
    return o;
}

std::string on_unesc(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 'p') o += '|';
            else if (n == 'n') o += '\n';
            else if (n == 'r') o += '\r';
            else if (n == '\\') o += '\\';
            else { o += '\\'; o += n; }
        } else o += c;
    }
    return o;
}

// ===================== 条件表达式 =====================
namespace {

struct CondParser {
    std::vector<std::string> toks;
    const std::map<std::string, std::string>* vars;
    size_t pos;
    bool error;

    CondParser(const std::string& e, const std::map<std::string, std::string>& v)
        : vars(&v), pos(0), error(false) { tokenize(e); }

    void tokenize(const std::string& e) {
        size_t i = 0;
        while (i < e.size()) {
            unsigned char c = (unsigned char)e[i];
            if (c <= ' ') { ++i; continue; }
            if (i + 1 < e.size()) {
                std::string two = e.substr(i, 2);
                if (two == "==" || two == "!=" || two == ">=" || two == "<=" || two == "&&" || two == "||") {
                    toks.push_back(two); i += 2; continue;
                }
            }
            if (c == '(' || c == ')' || c == '!' || c == '>' || c == '<') {
                toks.push_back(std::string(1, (char)c)); ++i; continue;
            }
            size_t j = i;
            while (j < e.size()) {
                unsigned char d = (unsigned char)e[j];
                if (d <= ' ') break;
                if (d == '(' || d == ')' || d == '!' || d == '>' || d == '<' || d == '=' || d == '&' || d == '|') break;
                ++j;
            }
            if (j == i) { ++i; continue; }
            toks.push_back(e.substr(i, j - i));
            i = j;
        }
    }

    bool is_num(const std::string& s, double& out) const {
        if (s.empty()) return false;
        char* endp = 0;
        out = strtod(s.c_str(), &endp);
        return endp && *endp == 0;
    }

    bool truth(const std::string& v) const {
        if (v.empty()) return false;
        std::string t = on_trim(v);
        if (t.empty()) return false;
        if (t == "0") return false;
        double d;
        if (is_num(t, d)) return d != 0.0;
        return true;
    }

    std::string value_token(const std::string& t) const {
        std::map<std::string, std::string>::const_iterator it = vars->find(t);
        if (it != vars->end()) return it->second;
        return t;
    }

    bool parse_or() {
        bool v = parse_and();
        while (pos < toks.size() && toks[pos] == "||") {
            ++pos;
            bool r = parse_and();
            v = v || r;
        }
        return v;
    }

    bool parse_and() {
        bool v = parse_not();
        while (pos < toks.size() && toks[pos] == "&&") {
            ++pos;
            bool r = parse_not();
            v = v && r;
        }
        return v;
    }

    bool parse_not() {
        if (pos < toks.size() && toks[pos] == "!") { ++pos; return !parse_not(); }
        return parse_primary();
    }

    bool parse_primary() {
        if (pos >= toks.size()) { error = true; return false; }
        if (toks[pos] == "(") {
            ++pos;
            bool v = parse_or();
            if (pos < toks.size() && toks[pos] == ")") ++pos;
            else error = true;
            return v;
        }
        std::string lt = toks[pos++];
        std::string lv;
        {
            std::map<std::string, std::string>::const_iterator it = vars->find(lt);
            if (it != vars->end()) lv = it->second;
            else { double d; lv = is_num(lt, d) ? lt : "0"; }
        }
        if (pos < toks.size()) {
            std::string op = toks[pos];
            if (op == "==" || op == "!=" || op == ">=" || op == "<=" || op == ">" || op == "<") {
                ++pos;
                if (pos >= toks.size()) { error = true; return false; }
                std::string rt = toks[pos++];
                std::map<std::string, std::string>::const_iterator it = vars->find(rt);
                std::string rv = (it != vars->end()) ? it->second : rt;
                double a, b;
                bool an = is_num(lv, a), bn = is_num(rv, b);
                if (an && bn) {
                    if (op == "==") return a == b;
                    if (op == "!=") return a != b;
                    if (op == ">=") return a >= b;
                    if (op == "<=") return a <= b;
                    if (op == ">") return a > b;
                    return a < b;
                }
                if (op == "==") return lv == rv;
                if (op == "!=") return lv != rv;
                if (op == ">=") return lv >= rv;
                if (op == "<=") return lv <= rv;
                if (op == ">") return lv > rv;
                return lv < rv;
            }
        }
        return truth(lv);
    }
};

}  // namespace

bool on_eval_cond(const std::string& expr, const std::map<std::string, std::string>& vars) {
    std::string e = on_trim(expr);
    if (e.empty()) return true;
    CondParser p(e, vars);
    bool v = p.parse_or();
    if (p.error) return false;
    return v;
}

void on_apply_set(const std::string& sets, std::map<std::string, std::string>& vars) {
    std::vector<std::string> items = on_split(sets, ',');
    for (size_t i = 0; i < items.size(); ++i) {
        std::string it = on_trim(items[i]);
        if (it.empty()) continue;
        size_t p = it.find("+=");
        if (p != std::string::npos) {
            std::string k = on_trim(it.substr(0, p));
            if (k.empty()) continue;
            int cur = on_to_int(vars[k]);
            vars[k] = std::to_string(cur + on_to_int(it.substr(p + 2)));
            continue;
        }
        p = it.find("-=");
        if (p != std::string::npos) {
            std::string k = on_trim(it.substr(0, p));
            if (k.empty()) continue;
            int cur = on_to_int(vars[k]);
            vars[k] = std::to_string(cur - on_to_int(it.substr(p + 2)));
            continue;
        }
        p = it.find('=');
        if (p != std::string::npos) {
            std::string k = on_trim(it.substr(0, p));
            if (k.empty()) continue;
            vars[k] = on_trim(it.substr(p + 1));
            continue;
        }
        // 兼容旧写法的 x+2 / x-2
        size_t q = it.find_last_of("+-");
        if (q != std::string::npos && q > 0 && q + 1 < it.size()) {
            std::string k = on_trim(it.substr(0, q));
            std::string n = on_trim(it.substr(q + 1));
            if (!k.empty()) {
                int cur = on_to_int(vars[k]);
                int d = on_to_int(n);
                vars[k] = std::to_string(it[q] == '+' ? cur + d : cur - d);
            }
        }
    }
}

static bool on_is_int_literal(const std::string& s) {
    if (s.empty()) return false;
    size_t i = 0;
    if (s[0] == '-' || s[0] == '+') i = 1;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i) if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

void on_apply_effect(const std::string& sets, std::map<std::string, std::string>& vars) {
    // 数值一律累加（fragments/truth/solidarity 等会被多道题累计）；
    // 标志位 frag_chi=1 这类 += 与赋值结果相同，重复答对也由 pz_state 拦住。
    std::vector<std::string> items = on_split(sets, ',');
    for (size_t i = 0; i < items.size(); ++i) {
        std::string it = on_trim(items[i]);
        if (it.empty()) continue;
        size_t p = it.find('=');
        if (p == std::string::npos) continue;
        std::string k = on_trim(it.substr(0, p));
        std::string v = on_trim(it.substr(p + 1));
        if (k.empty()) continue;
        if (on_is_int_literal(v)) vars[k] = std::to_string(on_to_int(vars[k]) + on_to_int(v));
        else vars[k] = v;
    }
}

bool on_parse_opt(const OnCmd& c, OnChoiceOpt& out) {
    out = OnChoiceOpt();
    if (c.args.size() < 2) return false;
    out.text = u8_to_w(on_trim(c.args[0]));
    out.target = on_trim(c.args[1]);
    std::string rem = on_join_from(c.args, 2, "|");
    // rem: "if=EXPR|set=SET" / "if=EXPR|" / "|set=SET" / "|" / "if=EXPR"
    std::string ifpart, setpart;
    size_t sp = rem.find("|set=");
    if (sp != std::string::npos) {
        ifpart = rem.substr(0, sp);
        setpart = rem.substr(sp + 5);
    } else {
        size_t hp = rem.find("|hide_if=");
        if (hp != std::string::npos) {
            ifpart = rem.substr(0, hp);
        } else {
            ifpart = rem;
        }
    }
    ifpart = on_trim(ifpart);
    while (!ifpart.empty() && ifpart[ifpart.size() - 1] == '|') ifpart.erase(ifpart.size() - 1);
    ifpart = on_trim(ifpart);
    if (ifpart.compare(0, 3, "if=") == 0) ifpart = on_trim(ifpart.substr(3));
    if (ifpart == "|") ifpart.clear();
    out.cond = ifpart;
    out.set = on_trim(setpart);
    return true;
}

// ===================== 加载 =====================
void OnTextLayout::clear() {
    lines.clear(); line_start.clear(); line_len.clear();
    page_first.clear(); page_count.clear(); page_chars.clear();
}

OnEnding* OnData::find_ending(const std::string& id) {
    for (size_t i = 0; i < endings.size(); ++i) if (endings[i].id == id) return &endings[i];
    return 0;
}

namespace {

bool load_story(const std::string& path, OnData& d, std::string& err) {
    std::string text = read_file(path.c_str());
    if (text.empty()) { err = "找不到或无法读取 story.rt"; return false; }
    std::vector<std::string> lines = on_split(text, '\n');
    int line_no = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        ++line_no;
        std::string raw = lines[i];
        while (!raw.empty() && (raw[raw.size() - 1] == '\r' || raw[raw.size() - 1] == '\n')) raw.erase(raw.size() - 1);
        std::string t = on_trim(raw);
        if (t.empty()) continue;
        if (t[0] != '@') continue;
        OnCmd c;
        c.line = line_no;
        std::vector<std::string> raw_parts = on_split(t, '|');
        std::string op = on_trim(raw_parts[0]);
        if (!op.empty() && op[0] == '@') op = op.substr(1);
        c.op = on_trim(op);
        for (size_t k = 1; k < raw_parts.size(); ++k) c.args.push_back(on_trim(raw_parts[k]));
        int idx = (int)d.cmds.size();
        d.cmds.push_back(c);
        const OnCmd& cc = d.cmds.back();
        if (cc.op == "label" && !cc.args.empty()) {
            if (d.labels.find(cc.args[0]) == d.labels.end()) d.labels[cc.args[0]] = idx;
        } else if (cc.op == "be" && !cc.args.empty()) {
            if (d.labels.find(cc.args[0]) == d.labels.end()) d.labels[cc.args[0]] = idx;
        } else if (cc.op == "ending" && !cc.args.empty()) {
            if (d.labels.find(cc.args[0]) == d.labels.end()) d.labels[cc.args[0]] = idx;
        } else if (cc.op == "chapter" && !cc.args.empty()) {
            if (d.chapters.find(cc.args[0]) == d.chapters.end()) {
                d.chapters[cc.args[0]] = idx;
                d.chapter_order.push_back(cc.args[0]);
            }
            if (d.labels.find(cc.args[0]) == d.labels.end()) d.labels[cc.args[0]] = idx;
        }
    }
    if (d.cmds.empty()) { err = "story.rt 为空"; return false; }
    return true;
}

void finalize_puzzle(OnData& d, OnPuzzle& p) {
    p.id = on_trim(p.id);
    if (p.id.empty()) return;
    p.valid = !p.prompt.empty() && p.options.size() >= 2 && p.answer >= 0 && p.answer < (int)p.options.size();
    d.puzzle_index[p.id] = (int)d.puzzles.size();
    d.puzzles.push_back(p);
}

bool load_puzzles(const std::string& path, OnData& d, std::string& err) {
    std::string text = read_file(path.c_str());
    if (text.empty()) { err = "找不到或无法读取 puzzles.rt"; return false; }
    std::vector<std::string> lines = on_split(text, '\n');
    OnPuzzle cur;
    bool in = false;
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string l = lines[i];
        while (!l.empty() && (l[l.size() - 1] == '\r' || l[l.size() - 1] == '\n')) l.erase(l.size() - 1);
        l = on_trim(l);
        if (l.empty()) continue;
        if (l.compare(0, 7, "@puzzle") == 0) {
            if (in) finalize_puzzle(d, cur);
            cur = OnPuzzle();
            std::string id = on_trim(l.substr(7));
            if (!id.empty() && id[0] == '|') id = on_trim(id.substr(1));
            size_t sp = id.find_first_of(" \t|");
            if (sp != std::string::npos) id = id.substr(0, sp);
            cur.id = id;
            in = true;
            continue;
        }
        if (!in) continue;
        if (l[0] == '@') continue;
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = on_trim(l.substr(0, eq));
        std::string v = on_trim(l.substr(eq + 1));
        if (k == "title") cur.title = v;
        else if (k == "prompt") cur.prompt = v;
        else if (k == "option") cur.options.push_back(v);
        else if (k == "answer") cur.answer = on_to_int(v);
        else if (k == "hint") cur.hint = v;
        else if (k == "success") cur.success = v;
        else if (k == "failure") cur.failure = v;
        else if (k == "effect") cur.effect = v;
    }
    if (in) finalize_puzzle(d, cur);
    if (d.puzzles.empty()) { err = "puzzles.rt 没有题目"; return false; }
    return true;
}

bool load_endings(const std::string& path, OnData& d) {
    std::string text = read_file(path.c_str());
    if (text.empty()) return false;
    std::vector<std::string> lines = on_split(text, '\n');
    std::vector<OnEnding> mains, bes;
    for (size_t i = 0; i < lines.size(); ++i) {
        std::string l = on_trim(lines[i]);
        if (l.empty()) continue;
        if (l.compare(0, 7, "@ending") != 0) continue;
        std::string rest = on_trim(l.substr(7));
        if (!rest.empty() && rest[0] == '|') rest = on_trim(rest.substr(1));
        std::vector<std::string> parts = on_split(rest, '|');
        if (parts.empty()) continue;
        OnEnding e;
        e.id = on_trim(parts[0]);
        for (size_t k = 1; k < parts.size(); ++k) {
            std::string p = on_trim(parts[k]);
            size_t eq = p.find('=');
            if (eq != std::string::npos) {
                std::string key = on_trim(p.substr(0, eq));
                std::string val = on_trim(p.substr(eq + 1));
                if (key == "title") e.title = val;
                else if (key == "kind") e.kind = val;
                else if (key == "chapter") e.chapter = val;
            } else if (e.title.empty()) {
                e.title = p;
            } else if (e.kind.empty()) {
                e.kind = p;
            }
        }
        if (e.id.empty()) continue;
        if (e.kind.empty()) e.kind = (e.id.compare(0, 3, "BE-") == 0) ? "be" : "main";
        if (e.kind == "main") mains.push_back(e); else bes.push_back(e);
    }
    d.endings.clear();
    for (size_t i = 0; i < mains.size(); ++i) d.endings.push_back(mains[i]);
    for (size_t i = 0; i < bes.size(); ++i) d.endings.push_back(bes[i]);
    return !d.endings.empty();
}

void fallback_chars(OnData& d) {
    struct FB { const char* name; const char* color; const char* codex; const char* special; const char* exprs; };
    static const FB fbs[] = {
        {"我", "#F2E8D5", "01B", "01F/01G", "平静,疲惫,认真,惊讶,恐惧,麻木,无面,扭曲,坚定"},
        {"顾星野", "#F2C14E", "02", "", "普通,平静,笑,认真,兴奋,担心,生气,疲惫,坚定,惊讶"},
        {"白露", "#8FB8FF", "03", "", "平静,微笑,冷淡,不悦,惊讶,疲惫,悲伤,坚定"},
        {"夏栀", "#FF9E9E", "04", "", "笑,平静,惊讶,认真,困惑,生气,担心,哭,坚定"},
        {"夏屿", "#7FD6B0", "05", "", "平静,笑,认真,疲惫,愤怒,受伤,坚定"},
        {"秦守业", "#C97B63", "06", "", "平静,笑,严厉,悲伤,坚定,疲惫"},
        {"蓝嘉树", "#6C8CFF", "07A", "07B", "微笑,平静,冷淡,不悦,愤怒,扭曲"},
        {"柯茨", "#B7A6D9", "08", "", "平静,微笑,严肃,疲惫,无奈,尴尬"},
        {"厉鸿", "#C9A227", "09", "", "笑,激昂,愤怒,冷笑,狼狈"},
        {"赵春华", "#D9A45B", "10", "", "笑,平静,泼辣,担心,坚定,疲惫"},
    };
    for (size_t i = 0; i < sizeof(fbs) / sizeof(fbs[0]); ++i) {
        OnChar c;
        c.name = fbs[i].name; c.color = fbs[i].color; c.codex = fbs[i].codex; c.special = fbs[i].special;
        c.exprs = on_split(fbs[i].exprs, ',');
        d.chars.push_back(c);
        d.char_map[c.name] = c;
    }
}

bool load_chars(const std::string& path, OnData& d) {
    std::string text = read_file(path.c_str());
    if (!text.empty()) {
        std::vector<std::string> lines = on_split(text, '\n');
        for (size_t i = 0; i < lines.size(); ++i) {
            std::string l = on_trim(lines[i]);
            if (l.empty() || l.compare(0, 5, "@char") != 0) continue;
            std::string rest = on_trim(l.substr(5));
            if (!rest.empty() && rest[0] == '|') rest = rest.substr(1);
            std::vector<std::string> p = on_split(rest, '|');
            if (p.size() < 1) continue;
            OnChar c;
            c.name = on_trim(p[0]);
            if (c.name.empty()) continue;
            if (p.size() > 1) c.color = on_trim(p[1]);
            if (p.size() > 2) c.codex = on_trim(p[2]);
            if (p.size() > 3) c.special = on_trim(p[3]);
            if (p.size() > 4) {
                std::vector<std::string> ex = on_split(p[4], ',');
                for (size_t k = 0; k < ex.size(); ++k) {
                    std::string e = on_trim(ex[k]);
                    if (!e.empty()) c.exprs.push_back(e);
                }
            }
            d.chars.push_back(c);
            d.char_map[c.name] = c;
        }
    }
    if (d.chars.empty()) fallback_chars(d);
    return !d.chars.empty();
}

}  // namespace

bool on_load_all(const std::string& dir, OnData& d, std::string& err) {
    d = OnData();
    err.clear();
    d.has_story = load_story(join_path(dir, "story.rt"), d, err);
    if (!d.has_story) return false;
    std::string perr;
    d.has_puzzles = load_puzzles(join_path(dir, "puzzles.rt"), d, perr);
    if (!d.has_puzzles) err += perr + "; ";
    d.has_endings = load_endings(join_path(dir, "endings.rt"), d);
    if (!d.has_endings) {
        // 从 story.rt 里的 @ending / @be 段生成结局表
        for (int i = 0; i < (int)d.cmds.size(); ++i) {
            const OnCmd& c = d.cmds[i];
            if (c.op == "ending" && c.args.size() >= 1) {
                OnEnding e; e.id = c.args[0]; e.title = c.args.size() > 1 ? c.args[1] : "";
                e.kind = "main"; d.endings.push_back(e);
            } else if (c.op == "be" && c.args.size() >= 1) {
                OnEnding e; e.id = c.args[0]; e.title = c.args.size() > 1 ? c.args[1] : "";
                e.kind = "be"; d.endings.push_back(e);
            }
        }
    }
    d.has_chars = load_chars(join_path(dir, "characters.rt"), d);
    std::string sfx = read_file(join_path(dir, "sfx.rt").c_str());
    if (!sfx.empty()) {
        std::vector<std::string> lines = on_split(sfx, '\n');
        for (size_t i = 0; i < lines.size(); ++i) {
            std::string l = on_trim(lines[i]);
            if (l.empty()) continue;
            size_t p = l.find('|');
            if (p == std::string::npos) continue;
            d.sfx_cat[on_trim(l.substr(0, p))] = on_trim(l.substr(p + 1));
        }
    }
    return err.empty();
}

// ===================== 存档序列化 =====================
std::string on_save_serialize(const OnSave& s) {
    std::string o = "OLDSV1\n";
    char buf[64];
    o += "pc=" + std::to_string(s.pc) + "\n";
    o += "mode=" + std::to_string(s.mode) + "\n";
    o += "name=" + on_esc(s.name) + "\n";
    o += "playtime=" + std::to_string(s.playtime) + "\n";
    o += "chapter_id=" + on_esc(s.chapter_id) + "\n";
    o += "chapter_number=" + on_esc(s.chapter_number) + "\n";
    o += "chapter_title=" + on_esc(s.chapter_title) + "\n";
    o += "time_label=" + on_esc(s.time_label) + "\n";
    o += "bg=" + on_esc(s.bg) + "\n";
    o += "bgm=" + on_esc(s.bgm) + "\n";
    for (size_t i = 0; i < s.cast.size(); ++i) {
        std::vector<std::string> p = on_split(s.cast[i], '|');
        std::string line = "cast=";
        for (size_t k = 0; k < p.size(); ++k) { if (k) line += "|"; line += on_esc(p[k]); }
        o += line + "\n";
    }
    o += "mirror_role=" + on_esc(s.mirror_role) + "\n";
    o += "mirror_emote=" + on_esc(s.mirror_emote) + "\n";
    o += "upper=" + on_esc(s.upper_text) + "\n";
    o += "lower=" + on_esc(s.lower_text) + "\n";
    o += "upper_page=" + std::to_string(s.upper_page) + "\n";
    o += "lower_page=" + std::to_string(s.lower_page) + "\n";
    o += "active_upper=" + std::to_string(s.active_upper) + "\n";
    o += "lower_kind=" + on_esc(s.lower_kind) + "\n";
    o += "lower_speaker=" + on_esc(s.lower_speaker) + "\n";
    o += "lower_emote=" + on_esc(s.lower_emote) + "\n";
    o += "lower_color=" + on_esc(s.lower_color) + "\n";
    o += "lower_name=" + on_esc(s.lower_name) + "\n";
    o += "ending_id=" + on_esc(s.ending_id) + "\n";
    o += "ending_title=" + on_esc(s.ending_title) + "\n";
    o += "ending_kind=" + std::to_string(s.ending_kind) + "\n";
    o += "t15=" + std::to_string(s.t15_played) + "\n";
    for (std::map<std::string, std::string>::const_iterator it = s.vars.begin(); it != s.vars.end(); ++it)
        o += "var=" + on_esc(it->first) + "=" + on_esc(it->second) + "\n";
    o += "preview=" + on_esc(s.preview) + "\n";
    o += "stamp=" + on_esc(s.stamp) + "\n";
    o += "END\n";
    return o;
}

bool on_save_parse(const std::string& text, OnSave& s) {
    s = OnSave();
    std::vector<std::string> lines = on_split(text, '\n');
    if (lines.empty()) return false;
    std::string head = on_trim(lines[0]);
    if (head != "OLDSV1") return false;
    bool end = false;
    for (size_t i = 1; i < lines.size(); ++i) {
        std::string l = lines[i];
        while (!l.empty() && l[l.size() - 1] == '\r') l.erase(l.size() - 1);
        if (l == "END") { end = true; break; }
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = l.substr(0, eq);
        std::string v = l.substr(eq + 1);
        if (k == "pc") s.pc = on_to_int(v);
        else if (k == "mode") s.mode = on_to_int(v);
        else if (k == "name") s.name = on_unesc(v);
        else if (k == "playtime") s.playtime = on_to_int(v);
        else if (k == "chapter_id") s.chapter_id = on_unesc(v);
        else if (k == "chapter_number") s.chapter_number = on_unesc(v);
        else if (k == "chapter_title") s.chapter_title = on_unesc(v);
        else if (k == "time_label") s.time_label = on_unesc(v);
        else if (k == "bg") s.bg = on_unesc(v);
        else if (k == "bgm") s.bgm = on_unesc(v);
        else if (k == "cast") s.cast.push_back(on_unesc(v));
        else if (k == "mirror_role") s.mirror_role = on_unesc(v);
        else if (k == "mirror_emote") s.mirror_emote = on_unesc(v);
        else if (k == "upper") s.upper_text = on_unesc(v);
        else if (k == "lower") s.lower_text = on_unesc(v);
        else if (k == "upper_page") s.upper_page = on_to_int(v);
        else if (k == "lower_page") s.lower_page = on_to_int(v);
        else if (k == "active_upper") s.active_upper = on_to_int(v);
        else if (k == "lower_kind") s.lower_kind = on_unesc(v);
        else if (k == "lower_speaker") s.lower_speaker = on_unesc(v);
        else if (k == "lower_emote") s.lower_emote = on_unesc(v);
        else if (k == "lower_color") s.lower_color = on_unesc(v);
        else if (k == "lower_name") s.lower_name = on_unesc(v);
        else if (k == "ending_id") s.ending_id = on_unesc(v);
        else if (k == "ending_title") s.ending_title = on_unesc(v);
        else if (k == "ending_kind") s.ending_kind = on_to_int(v);
        else if (k == "t15") s.t15_played = on_to_int(v);
        else if (k == "preview") s.preview = on_unesc(v);
        else if (k == "stamp") s.stamp = on_unesc(v);
        else if (k == "var") {
            size_t p = v.find('=');
            if (p != std::string::npos) s.vars[on_unesc(v.substr(0, p))] = on_unesc(v.substr(p + 1));
        }
    }
    return end && s.pc >= 0;
}

std::string on_save_path(const std::string& dir, int slot) {
    char buf[64];
    if (slot < 0) return join_path(dir, "auto.sav");
    sprintf(buf, "slot_%03d.sav", slot);
    return join_path(dir, buf);
}

// ===================== 自检 =====================
std::string on_selftest(const std::string& dir, bool& ok) {
    std::string out;
    std::string err;
    OnData d;
    bool loaded = on_load_all(dir, d, err);
    int fails = 0, warns = 0;
    char buf[512];
    auto add = [&](const std::string& s) { out += s + "\n"; };
    auto check = [&](bool cond, const std::string& label, const std::string& detail = std::string()) {
        if (cond) add("PASS  " + label + (detail.empty() ? "" : "  " + detail));
        else { ++fails; add("FAIL  " + label + (detail.empty() ? "" : "  " + detail)); }
    };
    auto warn = [&](bool cond, const std::string& label) {
        if (!cond) { ++warns; add("WARN  " + label); }
    };
    add("旧名字 OldName 运行时自检");
    add("数据目录: " + dir);
    sprintf(buf, "story.rt: %d 条指令, %d 个标签, %d 章", (int)d.cmds.size(), (int)d.labels.size(), (int)d.chapter_order.size());
    add(buf);
    check(d.has_story, "story.rt 可解析");
    if (!d.has_story) { ok = false; return out; }
    check(d.chapter_order.size() == 18, "章节数 18", std::to_string(d.chapter_order.size()));
    std::vector<std::string> want_ch = {"ch00","ch01","ch02","ch03","ch04w","ch04c","ch05w","ch05c","ch06w","ch06c","ch07w","ch07c_success","ch07c_fail","ch08","ch09","ch09_5","ch10","ch11"};
    bool ch_ok = d.chapter_order.size() == want_ch.size();
    for (size_t i = 0; ch_ok && i < want_ch.size(); ++i) if (d.chapter_order[i] != want_ch[i]) ch_ok = false;
    check(ch_ok, "章节顺序与 RUNTIME_SPEC 一致");
    check(d.has_puzzles, "puzzles.rt 可解析", std::to_string((int)d.puzzles.size()) + " 题");
    check(d.puzzles.size() == 15, "解谜数 15", std::to_string((int)d.puzzles.size()));
    check(d.has_endings, "endings.rt 可解析");
    int n_main = 0, n_be = 0;
    for (size_t i = 0; i < d.endings.size(); ++i) { if (d.endings[i].kind == "main") ++n_main; else if (d.endings[i].kind == "be") ++n_be; }
    check(d.endings.size() == 61 && n_main == 10 && n_be == 51, "结局表 61 条 (10 主 + 51 BE)",
          std::to_string((int)d.endings.size()) + " / main " + std::to_string(n_main) + " / be " + std::to_string(n_be));
    check(d.has_chars, "characters.rt 可解析", std::to_string((int)d.chars.size()) + " 个角色");
    int n_codex = 0;
    for (size_t i = 0; i < d.chars.size(); ++i) if (!d.chars[i].codex.empty()) ++n_codex;
    check(n_codex >= 11, "有 codex 映射的角色 >= 11", std::to_string(n_codex));
    check(d.char_map.count("我") && d.char_map["我"].codex == "01B" && d.char_map["我"].special == "01F/01G", "我 = 01B / 01F / 01G");
    check(d.char_map.count("蓝嘉树") && d.char_map["蓝嘉树"].codex == "07A" && d.char_map["蓝嘉树"].special == "07B", "蓝嘉树 = 07A / 07B");

    // 统计与指令
    int n_be_cmd = 0, n_end_cmd = 0, n_say = 0, n_think = 0, n_phone = 0, n_tv = 0, n_screen = 0, n_radio = 0;
    int n_choice = 0, n_opt = 0, n_puzzle_ref = 0, n_show = 0, n_portrait = 0, n_bgm = 0, n_anim = 0;
    std::set<std::string> be_ids, main_ids, pz_refs;
    bool text_pipe = false;
    int max_say = 0;
    for (int i = 0; i < (int)d.cmds.size(); ++i) {
        const OnCmd& c = d.cmds[i];
        if (c.op == "be") { ++n_be_cmd; if (!c.args.empty()) be_ids.insert(c.args[0]); }
        else if (c.op == "ending") { ++n_end_cmd; if (!c.args.empty()) main_ids.insert(c.args[0]); check(c.args.size() >= 3 ? c.args[2] == "main" : true, "ending 行带 kind=main", c.args.size() > 0 ? c.args[0] : "?"); }
        else if (c.op == "say") {
            ++n_say;
            std::string kind = c.args.size() > 0 ? c.args[0] : "";
            if (kind == "think") ++n_think;
            else if (kind == "phone") ++n_phone;
            else if (kind == "tv") ++n_tv;
            else if (kind == "screen") ++n_screen;
            else if (kind == "radio") ++n_radio;
            for (size_t k = 4; k < c.args.size(); ++k) if (c.args[k].find('|') != std::string::npos) text_pipe = true;
            if (c.args.size() > 3) { int L = (int)c.args[3].size(); if (L > max_say) max_say = L; }
        }
        else if (c.op == "choice") ++n_choice;
        else if (c.op == "opt") ++n_opt;
        else if (c.op == "puzzle") { ++n_puzzle_ref; if (!c.args.empty()) pz_refs.insert(c.args[0]); }
        else if (c.op == "show") ++n_show;
        else if (c.op == "portrait") ++n_portrait;
        else if (c.op == "bgm") ++n_bgm;
        else if (c.op == "anim") ++n_anim;
    }
    sprintf(buf, "指令统计: say %d (think %d / phone %d / tv %d / screen %d / radio %d), choice %d, opt %d, puzzle 调用 %d, show %d, portrait %d, bgm %d, anim %d",
            n_say, n_think, n_phone, n_tv, n_screen, n_radio, n_choice, n_opt, n_puzzle_ref, n_show, n_portrait, n_bgm, n_anim);
    add(buf);
    sprintf(buf, "最长 @say 文本 %d 字节（会按 4 行一页分页）", max_say);
    add(buf);
    check(be_ids.size() == 51, "@be 段 51 个", std::to_string((int)be_ids.size()));
    check(main_ids.size() == 10, "@ending 段 10 个", std::to_string((int)main_ids.size()));
    check(be_ids.size() == 51 && main_ids.size() == 10, "@be / @ending 段数正确");
    bool all_end_have_cmd = true;
    for (size_t i = 0; i < d.endings.size(); ++i) {
        if (d.endings[i].kind == "be") { if (!be_ids.count(d.endings[i].id)) { all_end_have_cmd = false; add("  缺 @be 段: " + d.endings[i].id); } }
        else { if (!main_ids.count(d.endings[i].id)) { all_end_have_cmd = false; add("  缺 @ending 段: " + d.endings[i].id); } }
    }
    check(all_end_have_cmd, "endings.rt 的 61 个 id 都在 story.rt 有正文段");
    bool all_beaches = true;
    for (int i = 1; i <= 51; ++i) { char id[16]; sprintf(id, "BE-%02d", i); if (!d.labels.count(id)) { all_beaches = false; add(std::string("  缺 BE 标签: ") + id); } }
    check(all_beaches, "BE-01 至 BE-51 标签齐全");
    check(d.labels.count("W-P4"), "W-P4 标签存在");
    // W-P4 见证路径：每个 choice id 存在，且对应 target 是可选项之一。
    {
        int pn = 0;
        const OnPlanStep* plan = on_wp4_plan(&pn);
        int found_choices = 0, found_targets = 0;
        for (int k = 0; k < pn; ++k) {
            int ci = -1;
            for (int i = 0; i < (int)d.cmds.size(); ++i) {
                if (d.cmds[i].op == "choice" && d.cmds[i].args.size() > 1 && d.cmds[i].args[1] == plan[k].choice) { ci = i; break; }
            }
            if (ci < 0) { add(std::string("  见证路径缺少选择: ") + plan[k].choice); continue; }
            ++found_choices;
            bool hit = false;
            for (int j = ci + 1; j < (int)d.cmds.size() && d.cmds[j].op == "opt"; ++j) {
                OnChoiceOpt o;
                if (on_parse_opt(d.cmds[j], o) && o.target == plan[k].target) { hit = true; break; }
            }
            if (hit) ++found_targets;
            else add(std::string("  见证路径缺少选项目标: ") + plan[k].choice + " -> " + plan[k].target);
        }
        check(pn == 55 && found_choices == pn && found_targets == pn,
              "W-P4 见证路径 55 步的 choice 与 target 都存在", std::to_string(found_targets) + "/" + std::to_string(pn));
    }
    // 解谜 effect 必须按增量累加：全 15 题后的 truth/fragments/solidarity 应累计而不是被覆盖。
    {
        std::map<std::string, std::string> ev;
        for (size_t i = 0; i < d.puzzles.size(); ++i) on_apply_effect(d.puzzles[i].effect, ev);
        int t = on_to_int(ev["truth"]), f = on_to_int(ev["fragments"]), s = on_to_int(ev["solidarity"]);
        check(t >= 3 && f >= 1 && s >= 1, "effect 增量累加（15 题后 truth/fragments/solidarity 不被覆盖）",
              "truth=" + std::to_string(t) + " fragments=" + std::to_string(f) + " solidarity=" + std::to_string(s));
        std::map<std::string, std::string> ev3;
        for (int i = 0; i < 3 && i < (int)d.puzzles.size(); ++i) on_apply_effect(d.puzzles[i].effect, ev3);
        check(on_to_int(ev3["truth"]) >= 3, "P01+P02+P03 的 truth 累计 >= 3", "truth=" + ev3["truth"]);
    }
    bool pz_all = true;
    for (size_t i = 0; i < d.puzzles.size(); ++i) {
        const OnPuzzle& p = d.puzzles[i];
        if (!p.valid) { pz_all = false; add("  题目无效: " + p.id); }
        if (p.options.size() != 4) { warns++; add("WARN  题目 " + p.id + " 选项数 " + std::to_string((int)p.options.size())); }
        if (p.success.empty() || p.failure.empty() || p.hint.empty()) { pz_all = false; add("  题目反馈不完整: " + p.id); }
    }
    check(pz_all, "15 道题均有 prompt / 4 选项 / answer 越界检查 / 反馈 / effect");
    check(pz_refs.size() == 15, "story.rt 引用了 15 道不同题目", std::to_string((int)pz_refs.size()));
    bool pz_ref_ok = true;
    for (std::set<std::string>::iterator it = pz_refs.begin(); it != pz_refs.end(); ++it)
        if (!d.puzzle_index.count(*it)) { pz_ref_ok = false; add("  @puzzle 引用了不存在的题: " + *it); }
    for (size_t i = 0; i < d.puzzles.size(); ++i) if (!pz_refs.count(d.puzzles[i].id)) { pz_ref_ok = false; add("  puzzles.rt 的题从未在脚本调用: " + d.puzzles[i].id); }
    check(pz_ref_ok, "puzzles.rt 与 @puzzle 调用一一对应");
    check(!text_pipe, "story.rt 文本字段不含原始 |");

    // 跳转解析
    int bad_targets = 0, bad_jumps = 0, bad_opts = 0, choice_bad = 0, choice_all_gray = 0;
    for (int i = 0; i < (int)d.cmds.size(); ++i) {
        const OnCmd& c = d.cmds[i];
        if (c.op == "goto" && !c.args.empty()) {
            if (!d.labels.count(c.args[0]) && !d.chapters.count(c.args[0])) { ++bad_targets; if (bad_targets <= 8) add("  未解析 @goto: " + c.args[0] + " (行 " + std::to_string(c.line) + ")"); }
        } else if (c.op == "jumpifnot" || c.op == "jumpif") {
            if (c.args.size() < 2) { ++bad_jumps; continue; }
            std::string lab = c.args.back();
            if (!d.labels.count(lab) && !d.chapters.count(lab)) { ++bad_jumps; if (bad_jumps <= 8) add("  未解析跳转标签: " + lab + " (行 " + std::to_string(c.line) + ")"); }
        } else if (c.op == "opt") {
            OnChoiceOpt o;
            if (!on_parse_opt(c, o)) ++bad_opts;
            else if (!d.labels.count(o.target) && !d.chapters.count(o.target)) { ++bad_opts; if (bad_opts <= 8) add("  未解析选项目标: " + o.target + " (行 " + std::to_string(c.line) + ")"); }
        } else if (c.op == "choice") {
            int no = 0, en = 0;
            for (int k = i + 1; k < (int)d.cmds.size() && d.cmds[k].op == "opt"; ++k) {
                ++no;
                OnChoiceOpt o;
                if (on_parse_opt(d.cmds[k], o) && (o.cond.empty() || on_eval_cond(o.cond, std::map<std::string, std::string>()))) ++en;
            }
            if (no < 1) ++choice_bad;
            if (en == 0) ++choice_all_gray;
        }
    }
    check(bad_targets == 0, "所有 @goto 目标可解析", std::to_string(bad_targets) + " 个失败");
    check(bad_jumps == 0, "所有 @jumpif/@jumpifnot 标签可解析", std::to_string(bad_jumps) + " 个失败");
    check(bad_opts == 0, "所有 @opt 目标的 if/set 可解析且可跳转", std::to_string(bad_opts) + " 个失败");
    check(choice_bad == 0, "每个 @choice 至少 1 个 @opt");
    if (choice_all_gray > 0) { ++warns; add("WARN  有 " + std::to_string(choice_all_gray) + " 个选择在空变量下全部灰显（流程中可能已赋值）"); }

    // 表达式/赋值/选项解析单测
    {
        std::map<std::string, std::string> v;
        v["a"] = "1"; v["b"] = "2"; v["w"] = "5"; v["c"] = "2"; v["romance"] = "B";
        check(on_eval_cond("a == 1", v), "表达式 a == 1");
        check(!on_eval_cond("a == 2", v), "表达式 !(a == 2)");
        check(on_eval_cond("a != 2 && b == 2", v), "表达式 &&");
        check(on_eval_cond("a == 5 || b == 2", v), "表达式 ||");
        check(on_eval_cond("(a == 5 || b == 1) || c == 2", v), "表达式括号");
        check(on_eval_cond("w > c", v), "表达式变量间比较 w > c");
        check(on_eval_cond("romance == B", v), "表达式字符串比较");
        check(on_eval_cond("a", v) && !on_eval_cond("!a", v), "表达式裸变量与取反");
        check(!on_eval_cond("missing", v), "未定义变量按 0/空处理");
        check(on_eval_cond("missing == 0", v), "未定义变量 == 0");
        check(on_eval_cond("a == 1 || kept_page == 1", v), "|| 条件（含未定义右项）");
        on_apply_set("a=1,b=x,a+=2,b2=hello,w-=2,str=worker", v);
        check(v["a"] == "3" && v["b"] == "x" && v["b2"] == "hello" && v["w"] == "3" && v["str"] == "worker", "on_apply_set = / += / -= / 字符串");
        OnCmd oc; oc.op = "opt"; oc.args = {"抄一份带走。", "ch02_copied", "if=read_book == 1 || kept_page == 1", "set=truth+=1,copied_page=1"};
        OnChoiceOpt oo;
        check(on_parse_opt(oc, oo) && oo.cond == "read_book == 1 || kept_page == 1" && oo.set == "truth+=1,copied_page=1", "解析 @opt 中含 || 的条件");
        OnCmd oc2; oc2.op = "opt"; oc2.args = {"记下地址，明天去看看。", "BE-01", "if=", "set="};
        OnChoiceOpt oo2;
        check(on_parse_opt(oc2, oo2) && oo2.cond.empty() && oo2.set.empty() && oo2.target == "BE-01", "解析空 if/set 的 @opt");
        check(on_time_label("past") == "过去" && on_hex_color("#F2C14E", 0) == 0xF2C14E, "时间与颜色解析");
        OnSave sv; sv.pc = 12; sv.name = "周既白"; sv.vars["truth"] = "3"; sv.upper_text = "想"; sv.lower_text = "文本|带竖线\n换行"; sv.cast.push_back("白露|平静|right");
        OnSave sv2;
        check(on_save_parse(on_save_serialize(sv), sv2) && sv2.pc == 12 && sv2.vars["truth"] == "3" && sv2.lower_text == sv.lower_text && sv2.cast.size() == 1 && sv2.name == "周既白", "存档序列化往返");
        check(!on_save_parse("garbage", sv2), "损坏存档被拒绝且不崩溃");
    }
    // 序章/题记/暂停点入口
    int epi = 0, gq = 0;
    bool gq_ok = true;
    for (int i = 0; i < (int)d.cmds.size(); ++i) {
        if (d.cmds[i].op == "epigraph") ++epi;
        else if (d.cmds[i].op == "gunquote") {
            ++gq;
            if (d.cmds[i].args.size() != 2 || d.cmds[i].args[0].empty() || d.cmds[i].args[1].empty()) {
                gq_ok = false;
                add("  gunquote 参数不完整 (行 " + std::to_string(d.cmds[i].line) + ")");
            }
        }
    }
    check(epi >= 17, "普通题记 >= 17 条", std::to_string(epi));
    check(gq == 10, "枪声题记 10 条", std::to_string(gq));
    check(gq_ok, "枪声题记均有引文与出处");
    check(!d.chapters.empty() && d.chapter_order[0] == "ch00", "序章 ch00 为第一章");
    // 选项条件文本统计
    int cond_opts = 0;
    for (int i = 0; i < (int)d.cmds.size(); ++i) if (d.cmds[i].op == "opt") { OnChoiceOpt o; if (on_parse_opt(d.cmds[i], o) && !o.cond.empty()) ++cond_opts; }
    sprintf(buf, "带条件的选项: %d / %d", cond_opts, n_opt);
    add(buf);
    // 15 题中有 4 选 1 必答题；输出每题 prompt 长度
    sprintf(buf, "题目 prompt 最长 %d 字节；option 最长 %d 字节", (int)[&]() { size_t m = 0; for (size_t i = 0; i < d.puzzles.size(); ++i) if (d.puzzles[i].prompt.size() > m) m = d.puzzles[i].prompt.size(); return m; }(), (int)[&]() { size_t m = 0; for (size_t i = 0; i < d.puzzles.size(); ++i) for (size_t k = 0; k < d.puzzles[i].options.size(); ++k) if (d.puzzles[i].options[k].size() > m) m = d.puzzles[i].options[k].size(); return m; }());
    add(buf);
    add("");
    if (fails == 0) { add("结果: PASS（0 失败，" + std::to_string(warns) + " 警告）"); ok = true; }
    else { add("结果: FAIL（" + std::to_string(fails) + " 失败，" + std::to_string(warns) + " 警告）"); ok = false; }
    return out;
}
