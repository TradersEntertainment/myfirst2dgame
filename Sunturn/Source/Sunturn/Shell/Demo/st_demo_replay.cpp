// st_demo_replay.cpp - replay records of the light maquette: writer, parser, digest, event check.
// See st_demo_replay.h; the format is documented in the comment block that text() writes (below)
// and in native/demo/README.md.
#include "st_demo_replay.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace stdemo {

// Helpers live in a named namespace (not an anonymous one): Unreal may compile this file in one
// unity blob with st_demo_game.cpp / st_demo_rules.cpp, whose anonymous helpers would clash.
namespace replay_detail {

std::uint32_t float_bits(float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    return u;
}

float bits_float(std::uint32_t u) {
    float v = 0.0f;
    std::memcpy(&v, &u, sizeof v);
    return v;
}

const char* const hex_digits = "0123456789abcdef";

void put_uint(std::string& s, std::uint64_t v) {
    char buf[24];
    std::size_t n = 0;
    do {
        buf[n++] = static_cast<char>('0' + static_cast<char>(v % 10u));
        v /= 10u;
    } while (v != 0u && n < sizeof buf);
    while (n > 0) {
        s += buf[--n];
    }
}

void put_int(std::string& s, std::int64_t v) {
    if (v < 0) {
        s += '-';
        put_uint(s, static_cast<std::uint64_t>(-(v + 1)) + 1u);
    } else {
        put_uint(s, static_cast<std::uint64_t>(v));
    }
}

// A float that reads back bit for bit: a small integer as such, anything else as its IEEE-754 bit
// pattern ("x" + 8 hex digits).
void put_float(std::string& s, float v) {
    if (std::isfinite(v) && !std::signbit(v) && v <= 1000000.0f) {
        const std::int32_t i = static_cast<std::int32_t>(v);
        if (static_cast<float>(i) == v) {
            put_int(s, i);
            return;
        }
    }
    if (std::isfinite(v) && std::signbit(v) && v >= -1000000.0f && v != 0.0f) {
        const std::int32_t i = static_cast<std::int32_t>(v);
        if (static_cast<float>(i) == v) {
            put_int(s, i);
            return;
        }
    }
    const std::uint32_t u = float_bits(v);
    s += 'x';
    for (std::int32_t shift = 28; shift >= 0; shift -= 4) {
        s += hex_digits[(u >> static_cast<std::uint32_t>(shift)) & 15u];
    }
}

void put_hex64(std::string& s, std::uint64_t v) {
    for (std::int32_t shift = 60; shift >= 0; shift -= 4) {
        s += hex_digits[static_cast<std::size_t>((v >> static_cast<std::uint64_t>(shift)) & 15u)];
    }
}

// "18:45" for a comment (rounded to the minute).
void put_clock(std::string& s, float hour) {
    const float h = wrap_hour(hour);
    std::int32_t minutes = static_cast<std::int32_t>(std::lround(h * 60.0f)) % (24 * 60);
    const std::int32_t hh = minutes / 60;
    const std::int32_t mm = minutes % 60;
    if (hh < 10) {
        s += '0';
    }
    put_int(s, hh);
    s += ':';
    if (mm < 10) {
        s += '0';
    }
    put_int(s, mm);
}

std::string buttons_text(const Input& in) {
    std::string b;
    if (in.hurry) {
        b += 'H';
    }
    if (in.astrolabe) {
        b += 'A';
    }
    if (in.interact) {
        b += 'E';
    }
    if (in.companion) {
        b += 'Q';
    }
    return b.empty() ? std::string("-") : b;
}

bool same_input(const ReplayRun& r, float dt, const Input& in) {
    return float_bits(r.dt) == float_bits(dt) && float_bits(r.in.move_x) == float_bits(in.move_x) &&
           float_bits(r.in.turn_axis) == float_bits(in.turn_axis) &&
           float_bits(r.in.turn_notches) == float_bits(in.turn_notches) && r.in.hurry == in.hurry &&
           r.in.astrolabe == in.astrolabe && r.in.interact == in.interact && r.in.companion == in.companion;
}

// ---- digest (FNV-1a 64 over integers, little-endian bytes on every platform) ----
struct Fnv {
    std::uint64_t h = 1469598103934665603ull;
    void put(std::int64_t v) {
        std::uint64_t u = static_cast<std::uint64_t>(v);
        for (std::int32_t i = 0; i < 8; ++i) {
            h ^= (u & 0xFFu);
            h *= 1099511628211ull;
            u >>= 8u;
        }
    }
    void mm(float metres) { put(static_cast<std::int64_t>(std::lround(static_cast<double>(metres) * 1000.0))); }
    void milli_hours(float hours) { put(static_cast<std::int64_t>(std::lround(static_cast<double>(hours) * 1000.0))); }
};

// ---- parsing ----
struct Tokens {
    std::array<std::string_view, 12> t = {};
    std::size_t n = 0;
    bool too_many = false;
};

Tokens tokenize(std::string_view line) {
    Tokens out;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) {
            ++i;
        }
        if (i >= line.size()) {
            break;
        }
        const std::size_t start = i;
        while (i < line.size() && line[i] != ' ' && line[i] != '\t') {
            ++i;
        }
        if (out.n >= out.t.size()) {
            out.too_many = true;
            break;
        }
        out.t[out.n++] = line.substr(start, i - start);
    }
    return out;
}

bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

std::int32_t hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'F') {
        return 10 + (c - 'A');
    }
    return -1;
}

bool read_uint(std::string_view s, std::uint64_t limit, std::uint64_t& out) {
    if (s.empty() || s.size() > 19) {
        return false;
    }
    std::uint64_t v = 0;
    for (char c : s) {
        if (!is_digit(c)) {
            return false;
        }
        v = v * 10u + static_cast<std::uint64_t>(c - '0');
    }
    if (v > limit) {
        return false;
    }
    out = v;
    return true;
}

bool read_u32(std::string_view s, std::uint32_t& out) {
    std::uint64_t v = 0;
    if (!read_uint(s, 0xFFFFFFFFull, v)) {
        return false;
    }
    out = static_cast<std::uint32_t>(v);
    return true;
}

bool read_i32(std::string_view s, std::int32_t& out) {
    bool neg = false;
    if (!s.empty() && s[0] == '-') {
        neg = true;
        s.remove_prefix(1);
    }
    std::uint64_t v = 0;
    if (!read_uint(s, 2147483647ull, v)) {
        return false;
    }
    out = neg ? -static_cast<std::int32_t>(v) : static_cast<std::int32_t>(v);
    return true;
}

bool read_float(std::string_view s, float& out) {
    if (!s.empty() && s[0] == 'x') {
        if (s.size() != 9) {
            return false;
        }
        std::uint32_t u = 0;
        for (std::size_t i = 1; i < s.size(); ++i) {
            const std::int32_t d = hex_value(s[i]);
            if (d < 0) {
                return false;
            }
            u = (u << 4u) | static_cast<std::uint32_t>(d);
        }
        out = bits_float(u);
        return true;
    }
    std::int32_t i = 0;
    if (!read_i32(s, i) || i > 1000000 || i < -1000000) {
        return false;
    }
    out = static_cast<float>(i);
    return true;
}

bool read_hex64(std::string_view s, std::uint64_t& out) {
    if (s.size() != 16) {
        return false;
    }
    std::uint64_t v = 0;
    for (char c : s) {
        const std::int32_t d = hex_value(c);
        if (d < 0) {
            return false;
        }
        v = (v << 4u) | static_cast<std::uint64_t>(d);
    }
    out = v;
    return true;
}

bool read_buttons(std::string_view s, Input& in) {
    in.hurry = false;
    in.astrolabe = false;
    in.interact = false;
    in.companion = false;
    if (s == "-") {
        return true;
    }
    if (s.empty()) {
        return false;
    }
    for (char c : s) {
        bool* flag = nullptr;
        switch (c) {
            case 'H': flag = &in.hurry; break;
            case 'A': flag = &in.astrolabe; break;
            case 'E': flag = &in.interact; break;
            case 'Q': flag = &in.companion; break;
            default: return false;
        }
        if (*flag) {
            return false;   // a letter twice
        }
        *flag = true;
    }
    return true;
}

bool read_kind(std::string_view s, EventKind& out) {
    const EventKind kinds[] = {EventKind::Kindled,      EventKind::PutOut,     EventKind::TaperTaken,
                               EventKind::TaperReturned, EventKind::LokumStays, EventKind::LokumComes,
                               EventKind::Bloom,         EventKind::GuideDone,  EventKind::GuideComplete,
                               EventKind::ThingChanged};
    for (EventKind k : kinds) {
        if (event_kind_name(k) == s) {
            out = k;
            return true;
        }
    }
    return false;
}

bool valid_name(std::string_view s) {
    if (s.empty() || s.size() > 48) {
        return false;
    }
    for (char c : s) {
        if (!((c >= 'a' && c <= 'z') || is_digit(c) || c == '_')) {
            return false;
        }
    }
    return true;
}

bool fail(ReplayError& err, std::int32_t line, std::string_view what) {
    err.line = line;
    err.message = std::string(what);
    return false;
}

}  // namespace replay_detail

// ------------------------------------------------------------------------------------------------
// Names, digest
// ------------------------------------------------------------------------------------------------
std::string_view event_kind_name(EventKind k) {
    switch (k) {
        case EventKind::Kindled: return "kindled";
        case EventKind::PutOut: return "put_out";
        case EventKind::TaperTaken: return "taper_taken";
        case EventKind::TaperReturned: return "taper_returned";
        case EventKind::LokumStays: return "lokum_stays";
        case EventKind::LokumComes: return "lokum_comes";
        case EventKind::Bloom: return "bloom";
        case EventKind::GuideDone: return "guide_done";
        case EventKind::GuideComplete: return "guide_complete";
        case EventKind::ThingChanged: return "thing_changed";
    }
    return "?";
}

std::string replay_hex(std::uint64_t v) {
    std::string s;
    replay_detail::put_hex64(s, v);
    return s;
}

std::uint64_t replay_digest(const Frame& f) {
    replay_detail::Fnv d;
    d.put(static_cast<std::int64_t>(f.step_index));
    d.milli_hours(f.sky_hour);
    d.mm(f.lale_pos.x);
    d.mm(f.lale_pos.y);
    d.put(f.lale_facing < 0.0f ? -1 : 1);
    d.mm(f.lokum_pos.x);
    d.put(f.lokum_staying ? 1 : 0);
    d.put(static_cast<std::int64_t>(f.taper));
    for (const FlameView& fl : f.flames) {
        d.put(fl.exists ? 1 : 0);
        d.put(fl.lit ? 1 : 0);
        d.milli_hours(fl.hour);
        d.put(static_cast<std::int64_t>(fl.serial));
    }
    for (const ThingView& t : f.things) {
        d.put(t.state);
        d.put(t.owner);
    }
    for (bool g : f.guide) {
        d.put(g ? 1 : 0);
    }
    d.put(f.guide_complete ? 1 : 0);
    d.put(f.distinct_hours);
    d.put(static_cast<std::int64_t>(f.prompt_tap));
    d.put(static_cast<std::int64_t>(f.prompt_hold));
    d.put(static_cast<std::int64_t>(f.prompt_q));
    return d.h;
}

std::uint64_t replay_digest(const Game& game) {
    return replay_digest(game.frame());
}

// ------------------------------------------------------------------------------------------------
// Replay lookups
// ------------------------------------------------------------------------------------------------
bool Replay::input_at(std::uint32_t k, float& dt, Input& in) const {
    if (k >= update_count || runs.empty()) {
        return false;
    }
    // The last run whose first update is <= k.
    const auto it = std::upper_bound(runs.begin(), runs.end(), k,
                                     [](std::uint32_t value, const ReplayRun& r) { return value < r.first; });
    if (it == runs.begin()) {
        return false;
    }
    const ReplayRun& r = *(it - 1);
    if (k - r.first >= r.count) {
        return false;
    }
    dt = r.dt;
    in = r.in;
    return true;
}

std::int32_t Replay::first_mark_at(std::uint32_t at) const {
    const auto it = std::lower_bound(marks.begin(), marks.end(), at,
                                     [](const ReplayMark& m, std::uint32_t value) { return m.at < value; });
    if (it == marks.end() || it->at != at) {
        return -1;
    }
    return static_cast<std::int32_t>(it - marks.begin());
}

// ------------------------------------------------------------------------------------------------
// Recorder
// ------------------------------------------------------------------------------------------------
ReplayEvent replay_event_from(std::uint32_t update, const Event& e) {
    ReplayEvent r;
    r.update = update;
    r.kind = e.kind;
    r.flame = e.flame;
    r.from = e.from;
    r.index = e.index;
    r.flag = e.flag;
    r.hour = e.hour;
    return r;
}

void ReplayRecorder::record(float dt, const Input& in, const Frame& after) {
    if (!runs_.empty() && replay_detail::same_input(runs_.back(), dt, in)) {
        ++runs_.back().count;
    } else {
        ReplayRun r;
        r.first = updates_;
        r.count = 1;
        r.dt = dt;
        r.in = in;
        runs_.push_back(r);
    }
    for (std::int32_t i = 0; i < after.event_count && i < max_events; ++i) {
        events_.push_back(replay_event_from(updates_, after.events[static_cast<std::size_t>(i)]));
    }
    ++updates_;
}

void ReplayRecorder::mark(std::string_view name, const Game& game) {
    ReplayMark m;
    m.at = updates_;
    m.name = std::string(name);
    m.digest = replay_digest(game);
    marks_.push_back(m);
}

std::string replay_event_text(const ReplayEvent& e) {
    using replay_detail::put_int;
    std::string s(event_kind_name(e.kind));
    s += " flame ";
    put_int(s, e.flame);
    s += " from ";
    put_int(s, e.from);
    s += " index ";
    put_int(s, e.index);
    s += " flag ";
    put_int(s, e.flag);
    s += " hour ";
    replay_detail::put_clock(s, e.hour);
    s += " (";
    replay_detail::put_float(s, e.hour);
    s += ")";
    return s;
}

std::string ReplayRecorder::text(const Game& game) const {
    using replay_detail::put_float;
    using replay_detail::put_int;
    using replay_detail::put_uint;
    std::string s;
    s += "# Sunturn - the light maquette (Saat Bahcesi): a replay record. Format 1.\n";
    if (!about_.empty()) {
        s += "# " + about_ + "\n";
    }
    s += "#\n";
    s += "# Plain text, one item per line; '#' starts a comment (to the end of the line); blank lines are\n";
    s += "# ignored. Updates are numbered from 0; every update is one stdemo::Game::update(dt, input) call.\n";
    s += "#   sunturn_demo_replay 1          format and version (first line that is not a comment)\n";
    s += "#   config defaults                the game's numbers: stdemo::default_config() (== probe_demo.json garden)\n";
    s += "#   state start                    Game::set_state() before the first update\n";
    s += "#   counts <updates> <marks> <events>\n";
    s += "#   in <n> <dt> <move_x> <turn_axis> <turn_notches> <buttons>\n";
    s += "#                                  the next n updates all get this dt and input; buttons: H hurry,\n";
    s += "#                                  A astrolabe, E interact, Q companion, '-' none\n";
    s += "#   ev <update> <kind> <flame> <from> <index> <flag> <hour>\n";
    s += "#                                  an event that update emitted, in order (Frame::events)\n";
    s += "#   mark <at> <name> <digest>      a capture point after <at> updates (0 = the start) and the\n";
    s += "#                                  state digest there (stdemo::replay_digest)\n";
    s += "#   end <updates> <digest>         the last line: the update count and the final digest\n";
    s += "# Numbers: a float is a small integer (\"0\", \"1\", \"-1\") or its IEEE-754 bit pattern written as\n";
    s += "# 'x' and 8 hex digits (x3c888889 = 1/60), so it reads back bit for bit; digests are 16 hex digits.\n";
    s += "# ev and mark lines follow the in line that contains their update; the reader checks every count.\n";
    s += "# Regenerate: make -C native/demo replay. Read by Shell/Demo/st_demo_replay.cpp (parse_replay).\n";
    s += "\n";
    s += "sunturn_demo_replay 1\n";
    s += "config defaults\n";
    s += "state start\n";
    s += "counts ";
    put_uint(s, updates_);
    s += ' ';
    put_uint(s, marks_.size());
    s += ' ';
    put_uint(s, events_.size());
    s += "\n";
    std::size_t next_event = 0;
    std::size_t next_mark = 0;
    auto put_marks_upto = [&](std::uint32_t done) {
        while (next_mark < marks_.size() && marks_[next_mark].at <= done) {
            const ReplayMark& m = marks_[next_mark++];
            s += "mark ";
            put_uint(s, m.at);
            s += ' ';
            s += m.name;
            s += ' ';
            replay_detail::put_hex64(s, m.digest);
            s += "\n";
        }
    };
    put_marks_upto(0);
    for (const ReplayRun& r : runs_) {
        s += "in ";
        put_uint(s, r.count);
        s += ' ';
        put_float(s, r.dt);
        s += ' ';
        put_float(s, r.in.move_x);
        s += ' ';
        put_float(s, r.in.turn_axis);
        s += ' ';
        put_float(s, r.in.turn_notches);
        s += ' ';
        s += replay_detail::buttons_text(r.in);
        s += "\n";
        const std::uint32_t end = r.first + r.count;
        // Events and marks inside this run, in time order (a mark after update k comes after k's events).
        for (std::uint32_t k = r.first; k < end; ++k) {
            while (next_event < events_.size() && events_[next_event].update == k) {
                const ReplayEvent& e = events_[next_event++];
                s += "ev ";
                put_uint(s, e.update);
                s += ' ';
                s += event_kind_name(e.kind);
                s += ' ';
                put_int(s, e.flame);
                s += ' ';
                put_int(s, e.from);
                s += ' ';
                put_int(s, e.index);
                s += ' ';
                put_int(s, e.flag);
                s += ' ';
                put_float(s, e.hour);
                s += "   # ";
                replay_detail::put_clock(s, e.hour);
                s += "\n";
            }
            put_marks_upto(k + 1);
        }
    }
    s += "end ";
    put_uint(s, updates_);
    s += ' ';
    replay_detail::put_hex64(s, replay_digest(game));
    s += "\n";
    return s;
}

// ------------------------------------------------------------------------------------------------
// Parser
// ------------------------------------------------------------------------------------------------
bool parse_replay(std::string_view text, Replay& out, ReplayError& err) {
    using replay_detail::fail;
    out = Replay();
    err = ReplayError();
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        text.remove_prefix(3);   // a byte-order mark (an editor on the PC may add one)
    }
    bool have_header = false;
    bool have_counts = false;
    bool have_end = false;
    std::uint32_t want_updates = 0;
    std::uint32_t want_marks = 0;
    std::uint32_t want_events = 0;
    std::int32_t line_no = 0;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t eol = text.find('\n', pos);
        if (eol == std::string_view::npos) {
            eol = text.size();
        }
        std::string_view line = text.substr(pos, eol - pos);
        pos = eol + 1;
        ++line_no;
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);   // CRLF (a Windows checkout)
        }
        const std::size_t comment_at = line.find('#');
        if (comment_at != std::string_view::npos) {
            line = line.substr(0, comment_at);
        }
        const replay_detail::Tokens tk = replay_detail::tokenize(line);
        if (tk.too_many) {
            return fail(err, line_no, "too many words on the line");
        }
        if (tk.n == 0) {
            continue;
        }
        const std::string_view key = tk.t[0];
        if (have_end) {
            return fail(err, line_no, "text after the 'end' line");
        }
        if (!have_header) {
            if (key != "sunturn_demo_replay" || tk.n != 2) {
                return fail(err, line_no, "not a replay record (the first line must be 'sunturn_demo_replay 1')");
            }
            std::int32_t version = 0;
            if (!replay_detail::read_i32(tk.t[1], version) || version != replay_format) {
                return fail(err, line_no, "unsupported record format (this reader knows format 1)");
            }
            have_header = true;
            continue;
        }
        if (key == "config") {
            if (tk.n != 2 || tk.t[1] != "defaults") {
                return fail(err, line_no, "'config' must be 'config defaults'");
            }
            out.config = std::string(tk.t[1]);
            continue;
        }
        if (key == "state") {
            if (tk.n != 2 || !Game::is_state_name(tk.t[1])) {
                return fail(err, line_no, "'state' must name an authored state (start t0d t1 t2 t0n t3 t4 t6 foil)");
            }
            out.start_state = std::string(tk.t[1]);
            continue;
        }
        if (key == "counts") {
            if (have_counts || tk.n != 4 || !replay_detail::read_u32(tk.t[1], want_updates) ||
                !replay_detail::read_u32(tk.t[2], want_marks) || !replay_detail::read_u32(tk.t[3], want_events)) {
                return fail(err, line_no, "'counts' must be 'counts <updates> <marks> <events>' (once)");
            }
            if (want_updates > 10000000u || want_marks > 10000u || want_events > 10000000u) {
                return fail(err, line_no, "'counts' too large");
            }
            have_counts = true;
            out.runs.reserve(1024);
            out.marks.reserve(want_marks);
            out.events.reserve(want_events);
            continue;
        }
        if (!have_counts || out.config.empty() || out.start_state.empty()) {
            return fail(err, line_no, "'config', 'state' and 'counts' must come before the data");
        }
        if (key == "in") {
            ReplayRun r;
            if (tk.n != 7 || !replay_detail::read_u32(tk.t[1], r.count) || r.count == 0 ||
                !replay_detail::read_float(tk.t[2], r.dt) || !replay_detail::read_float(tk.t[3], r.in.move_x) ||
                !replay_detail::read_float(tk.t[4], r.in.turn_axis) ||
                !replay_detail::read_float(tk.t[5], r.in.turn_notches) || !replay_detail::read_buttons(tk.t[6], r.in)) {
                return fail(err, line_no, "bad 'in' line (in <n> <dt> <move_x> <turn_axis> <turn_notches> <buttons>)");
            }
            if (!std::isfinite(r.dt) || r.dt < 0.0f || r.dt > 0.25f || !std::isfinite(r.in.move_x) ||
                !std::isfinite(r.in.turn_axis) || !std::isfinite(r.in.turn_notches)) {
                return fail(err, line_no, "'in' value out of range (dt 0..0.25 s, finite numbers)");
            }
            r.first = out.update_count;
            if (static_cast<std::uint64_t>(out.update_count) + r.count > want_updates) {
                return fail(err, line_no, "more updates than 'counts' says");
            }
            out.update_count += r.count;
            out.runs.push_back(r);
            continue;
        }
        if (key == "ev") {
            ReplayEvent e;
            if (tk.n != 8 || !replay_detail::read_u32(tk.t[1], e.update) || !replay_detail::read_kind(tk.t[2], e.kind) ||
                !replay_detail::read_i32(tk.t[3], e.flame) || !replay_detail::read_i32(tk.t[4], e.from) ||
                !replay_detail::read_i32(tk.t[5], e.index) || !replay_detail::read_i32(tk.t[6], e.flag) ||
                !replay_detail::read_float(tk.t[7], e.hour)) {
                return fail(err, line_no, "bad 'ev' line (ev <update> <kind> <flame> <from> <index> <flag> <hour>)");
            }
            if (e.update >= out.update_count) {
                return fail(err, line_no, "'ev' for an update that no 'in' line above has given");
            }
            if (!out.events.empty() && e.update < out.events.back().update) {
                return fail(err, line_no, "'ev' lines out of order");
            }
            if (out.events.size() >= want_events) {
                return fail(err, line_no, "more events than 'counts' says");
            }
            out.events.push_back(e);
            continue;
        }
        if (key == "mark") {
            ReplayMark m;
            if (tk.n != 4 || !replay_detail::read_u32(tk.t[1], m.at) || !replay_detail::valid_name(tk.t[2]) ||
                !replay_detail::read_hex64(tk.t[3], m.digest)) {
                return fail(err, line_no, "bad 'mark' line (mark <at> <name a-z0-9_> <16 hex digits>)");
            }
            if (m.at > out.update_count) {
                return fail(err, line_no, "'mark' after more updates than the 'in' lines above give");
            }
            if (!out.marks.empty() && m.at < out.marks.back().at) {
                return fail(err, line_no, "'mark' lines out of order");
            }
            if (out.marks.size() >= want_marks) {
                return fail(err, line_no, "more marks than 'counts' says");
            }
            m.name = std::string(tk.t[2]);
            out.marks.push_back(m);
            continue;
        }
        if (key == "end") {
            std::uint32_t n = 0;
            if (tk.n != 3 || !replay_detail::read_u32(tk.t[1], n) || !replay_detail::read_hex64(tk.t[2], out.final_digest)) {
                return fail(err, line_no, "bad 'end' line (end <updates> <16 hex digits>)");
            }
            if (n != out.update_count || n != want_updates) {
                return fail(err, line_no, "'end' update count differs from the 'in' lines or 'counts'");
            }
            if (out.marks.size() != want_marks || out.events.size() != want_events) {
                return fail(err, line_no, "fewer marks or events than 'counts' says");
            }
            have_end = true;
            continue;
        }
        return fail(err, line_no, "unknown line (in / ev / mark / end expected)");
    }
    if (!have_end) {
        return fail(err, line_no + 1, have_header ? "the record ends without its 'end' line (truncated?)"
                                                  : "empty record");
    }
    return true;
}

// ------------------------------------------------------------------------------------------------
// Event check
// ------------------------------------------------------------------------------------------------
bool replay_events_equal(const ReplayEvent& a, const ReplayEvent& b, float hour_tolerance) {
    if (a.update != b.update || a.kind != b.kind || a.flame != b.flame || a.from != b.from || a.index != b.index ||
        a.flag != b.flag) {
        return false;
    }
    if (hour_tolerance <= 0.0f) {
        return replay_detail::float_bits(a.hour) == replay_detail::float_bits(b.hour);
    }
    return st::abs_of(st::hour_delta(a.hour, b.hour)) <= hour_tolerance;
}

void ReplayEventCheck::reset(const Replay& replay, float hour_tolerance) {
    replay_ = &replay;
    tolerance_ = hour_tolerance;
    cursor_ = 0;
    expected_total_ = static_cast<std::int32_t>(replay.events.size());
    matched_ = 0;
    mismatch_count_ = 0;
    stored_ = 0;
}

void ReplayEventCheck::add(const ReplayMismatch& m) {
    ++mismatch_count_;
    if (stored_ < replay_max_mismatches) {
        mismatches_[static_cast<std::size_t>(stored_)] = m;
        ++stored_;
    }
}

void ReplayEventCheck::compare_update(std::uint32_t update, const Frame& after) {
    if (replay_ == nullptr) {
        return;
    }
    const std::vector<ReplayEvent>& ev = replay_->events;
    // Expected events of earlier updates that were never compared: missing.
    while (cursor_ < ev.size() && ev[cursor_].update < update) {
        ReplayMismatch m;
        m.update = ev[cursor_].update;
        m.expected_index = static_cast<std::int32_t>(cursor_);
        m.has_expected = true;
        m.expected = ev[cursor_];
        add(m);
        ++cursor_;
    }
    const std::size_t begin = cursor_;
    while (cursor_ < ev.size() && ev[cursor_].update == update) {
        ++cursor_;
    }
    const std::size_t n_expected = cursor_ - begin;
    const std::size_t n_got = static_cast<std::size_t>(st::clamp_of(after.event_count, 0, max_events));
    const std::size_t n = n_expected > n_got ? n_expected : n_got;
    for (std::size_t i = 0; i < n; ++i) {
        ReplayMismatch m;
        m.update = update;
        m.has_expected = i < n_expected;
        m.has_got = i < n_got;
        if (m.has_expected) {
            m.expected_index = static_cast<std::int32_t>(begin + i);
            m.expected = ev[begin + i];
        }
        if (m.has_got) {
            m.got = replay_event_from(update, after.events[i]);
        }
        if (m.has_expected && m.has_got && replay_events_equal(m.expected, m.got, tolerance_)) {
            ++matched_;
        } else {
            add(m);
        }
    }
}

void ReplayEventCheck::finish() {
    if (replay_ == nullptr) {
        return;
    }
    const std::vector<ReplayEvent>& ev = replay_->events;
    while (cursor_ < ev.size()) {
        ReplayMismatch m;
        m.update = ev[cursor_].update;
        m.expected_index = static_cast<std::int32_t>(cursor_);
        m.has_expected = true;
        m.expected = ev[cursor_];
        add(m);
        ++cursor_;
    }
}

// ------------------------------------------------------------------------------------------------
// Whole replay
// ------------------------------------------------------------------------------------------------
ReplayResult run_replay(const Replay& replay, Game& game, float hour_tolerance) {
    ReplayResult res;
    if (!game.set_state(replay.start_state)) {
        return res;
    }
    res.started = true;
    ReplayEventCheck events;
    events.reset(replay, hour_tolerance);
    auto marks_at = [&](std::uint32_t done) {
        std::int32_t m = replay.first_mark_at(done);
        if (m < 0) {
            return;
        }
        const std::uint64_t d = replay_digest(game);
        for (; m < static_cast<std::int32_t>(replay.marks.size()) && replay.marks[static_cast<std::size_t>(m)].at == done; ++m) {
            if (replay.marks[static_cast<std::size_t>(m)].digest == d) {
                ++res.marks_ok;
            } else {
                ++res.marks_bad;
                if (res.first_bad_mark < 0) {
                    res.first_bad_mark = m;
                }
            }
        }
    };
    marks_at(0);
    for (std::uint32_t k = 0; k < replay.update_count; ++k) {
        float dt = 0.0f;
        Input in;
        if (!replay.input_at(k, dt, in)) {
            break;
        }
        game.update(dt, in);
        events.compare_update(k, game.frame());
        res.updates = k + 1;
        marks_at(k + 1);
    }
    events.finish();
    res.events_matched = events.matched();
    res.events_expected = events.expected_total();
    res.event_mismatches = events.mismatch_count();
    res.final_digest = replay_digest(game);
    res.final_ok = res.updates == replay.update_count && res.final_digest == replay.final_digest;
    return res;
}

}  // namespace stdemo
