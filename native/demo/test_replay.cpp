// test_replay.cpp - round trips of the light maquette's replay records (Shell/Demo/st_demo_replay.h):
// record -> parse -> replay on a fresh Game reproduces every mark digest and the final digest bit for
// bit; one flipped input fails at the right mark; truncated or corrupt records give an error with
// their line number; the committed record (Content/Sunturn/Data/probe_demo_replay.txt) replays.
// Native only. Run: make -C native/demo test   (every configuration, ASan + UBSan included)
//
//   replay_tests [--data <Content/Sunturn/Data>] [filter]
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"
#include "Core/st_str.h"
#include "demo_script.h"
#include "st_demo.h"
#include "st_demo_replay.h"

// ---- allocation counter (the "no allocation per update" test) ----
namespace {
std::int64_t g_allocations = 0;
}

void* operator new(std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void* operator new[](std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

namespace {

using stdemo::Game;
using stdemo::Replay;
using stdemo::ReplayError;
using stdemo::ReplayResult;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;
    void expect(bool ok, std::string_view what) {
        ++checks;
        if (!ok) {
            ++fails;
            out(st::cat({"  FAIL [", test, "] ", what, "\n"}));
        }
    }
};

std::string g_data_dir;

bool read_file(const std::string& path, std::string& text) {
    std::FILE* fp = std::fopen(path.c_str(), "rb");
    if (fp == nullptr) {
        return false;
    }
    char buf[4096];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, fp)) > 0) {
        text.append(buf, n);
    }
    std::fclose(fp);
    return true;
}

std::vector<std::string> split_lines(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t eol = text.find('\n', pos);
        if (eol == std::string::npos) {
            eol = text.size();
        }
        lines.push_back(text.substr(pos, eol - pos));
        pos = eol + 1;
    }
    return lines;
}

std::string join_lines(const std::vector<std::string>& lines, std::size_t count) {
    std::string s;
    for (std::size_t i = 0; i < count && i < lines.size(); ++i) {
        s += lines[i];
        s += "\n";
    }
    return s;
}

std::vector<std::string_view> words(std::string_view line) {
    std::vector<std::string_view> w;
    st::split(line, ' ', w);
    std::vector<std::string_view> kept;
    for (std::string_view x : w) {
        if (!x.empty()) {
            kept.push_back(x);
        }
    }
    return kept;
}

// The standard play-through, recorded in this process.
struct Recorded {
    std::string text;
    std::uint64_t final_digest = 0;
    std::uint32_t updates = 0;
    std::int32_t rc = 1;
};

const Recorded& recorded() {
    static Recorded r;
    static bool done = false;
    if (!done) {
        done = true;
        stdemo::ReplayRecorder rec;
        rec.set_about("recorded by native/demo/demo_tool --record from its scripted play-through (native/demo/demo_script.cpp)");
        demo_script::Playthrough p(true, &rec);
        r.rc = p.play();
        r.text = rec.text(p.game());
        r.final_digest = stdemo::replay_digest(p.game());
        r.updates = rec.update_count();
    }
    return r;
}

std::string err_text(const ReplayError& e) {
    return st::cat({"line ", st::fmt_int(e.line), ": ", e.message});
}

// ================================================================================================
void test_round_trip(Suite& s) {
    const Recorded& rec = recorded();
    s.expect(rec.rc == 0, "the scripted play-through completes the guide");
    Replay r;
    ReplayError e;
    s.expect(stdemo::parse_replay(rec.text, r, e), st::cat({"the record parses: ", err_text(e)}));
    s.expect(r.update_count == rec.updates, "update count");
    s.expect(r.update_count > 2000u, "a real play-through (more than 2000 updates)");
    s.expect(r.marks.size() == 10u, st::cat({"ten marks (", st::fmt_int(static_cast<std::int64_t>(r.marks.size())), ")"}));
    s.expect(r.events.size() > 50u, "events recorded");
    s.expect(r.final_digest == rec.final_digest, "the final digest is written");
    s.expect(r.config == "defaults" && r.start_state == "start", "config and start state");
    // Fresh game, exact comparison (hours bit for bit).
    Game g;
    g.init(stdemo::default_config());
    const ReplayResult res = stdemo::run_replay(r, g, 0.0f);
    s.expect(res.started, "started");
    s.expect(res.updates == r.update_count, "every update replayed");
    s.expect(res.marks_ok == 10 && res.marks_bad == 0, st::cat({"every mark digest reproduced (", st::fmt_int(res.marks_ok), " ok, ",
                                                              st::fmt_int(res.marks_bad), " bad)"}));
    s.expect(res.events_matched == res.events_expected && res.event_mismatches == 0,
             st::cat({"every event reproduced (", st::fmt_int(res.events_matched), "/", st::fmt_int(res.events_expected), ", ",
                      st::fmt_int(res.event_mismatches), " mismatches)"}));
    s.expect(res.final_ok && res.final_digest == rec.final_digest, "the final digest reproduced");
    s.expect(res.ok(), "replay OK");
    s.expect(g.frame().guide_complete, "the replayed game completes the guide");
    // The same with the engine's tolerance (what the shell uses).
    Game g2;
    g2.init(stdemo::default_config());
    s.expect(stdemo::run_replay(r, g2, stdemo::replay_engine_hour_tolerance).ok(), "replay OK with the engine's hour tolerance");
    // A used game, put back with set_state (what the shell does after the level has idled).
    Game g3;
    g3.init(stdemo::default_config());
    stdemo::Input in;
    in.move_x = 1.0f;
    in.interact = true;
    for (std::int32_t i = 0; i < 300; ++i) {
        in.astrolabe = (i % 70) > 50;
        in.turn_axis = in.astrolabe ? 1.0f : 0.0f;
        in.companion = (i % 90) == 3;
        g3.update(1.0f / 60.0f, in);
    }
    s.expect(stdemo::run_replay(r, g3, 0.0f).ok(), "replay OK on a used game (set_state resets everything)");
    // Every mark name is unique and usable as a file name; marks are where the play-through puts them.
    bool names_ok = true;
    for (std::size_t i = 0; i < r.marks.size(); ++i) {
        for (std::size_t j = i + 1; j < r.marks.size(); ++j) {
            names_ok = names_ok && r.marks[i].name != r.marks[j].name;
        }
    }
    s.expect(names_ok, "mark names are unique");
    s.expect(r.marks.front().name == "sec0_start" && r.marks.front().at == 0u, "the first mark is the start (after 0 updates)");
    s.expect(r.marks.back().name == "street4_three_hours" && r.marks.back().at == r.update_count, "the last mark is the end");
}

void test_lookups(Suite& s) {
    Replay r;
    ReplayError e;
    stdemo::parse_replay(recorded().text, r, e);
    float dt = 0.0f;
    stdemo::Input in;
    s.expect(r.input_at(0, dt, in) && dt == 1.0f / 60.0f, "input of update 0 (dt 1/60 exactly)");
    s.expect(r.input_at(r.update_count - 1, dt, in), "input of the last update");
    s.expect(!r.input_at(r.update_count, dt, in), "no input past the end");
    std::uint32_t covered = 0;
    for (const stdemo::ReplayRun& run : r.runs) {
        s.expect(run.first == covered && run.count > 0, "runs tile the updates");
        covered += run.count;
    }
    s.expect(covered == r.update_count, "runs cover every update");
    s.expect(r.first_mark_at(0) == 0, "mark at 0");
    const std::int32_t m = r.first_mark_at(r.marks[2].at);
    s.expect(m >= 0 && r.marks[static_cast<std::size_t>(m)].at == r.marks[2].at && m <= 2, "first_mark_at finds the first of a group");
    s.expect(r.first_mark_at(1) == -1, "no mark after one update");
}

void test_committed(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data <Content/Sunturn/Data> is needed for the committed record");
        return;
    }
    std::string text;
    const std::string path = g_data_dir + "/probe_demo_replay.txt";
    s.expect(read_file(path, text), st::cat({"the committed record is readable: ", path}));
    s.expect(text == recorded().text, "the committed record is what the play-through records now (make -C native/demo replay)");
    Replay r;
    ReplayError e;
    s.expect(stdemo::parse_replay(text, r, e), st::cat({"the committed record parses: ", err_text(e)}));
    Game g;
    g.init(stdemo::default_config());
    s.expect(stdemo::run_replay(r, g, 0.0f).ok(), "the committed record replays (default config)");
    // The engine runs with probe_demo.json's garden: the record must replay with it too.
    std::string json;
    s.expect(read_file(g_data_dir + "/probe_demo.json", json), "probe_demo.json is readable");
    st::json::Value root;
    st::json::ParseError perr;
    s.expect(st::json::parse(json, root, perr), "probe_demo.json parses");
    const st::json::Value* garden = root.find("garden");
    s.expect(garden != nullptr, "probe_demo.json has a garden");
    if (garden != nullptr) {
        stdemo::Config cfg = stdemo::default_config();
        std::vector<std::string> warnings;
        stdemo::read_config(*garden, cfg, warnings);
        s.expect(warnings.empty(), "the garden reads without warnings");
        Game gj;
        gj.init(cfg);
        const ReplayResult res = stdemo::run_replay(r, gj, stdemo::replay_engine_hour_tolerance);
        s.expect(res.ok(), "the committed record replays with probe_demo.json's garden (as in the engine)");
    }
    // A Windows checkout may turn the file into CRLF, an editor may add a byte-order mark.
    std::string crlf = "\xEF\xBB\xBF";
    for (char c : text) {
        if (c == '\n') {
            crlf += '\r';
        }
        crlf += c;
    }
    Replay rc;
    s.expect(stdemo::parse_replay(crlf, rc, e), st::cat({"CRLF + BOM parse: ", err_text(e)}));
    Game gc;
    gc.init(stdemo::default_config());
    s.expect(stdemo::run_replay(rc, gc, 0.0f).ok(), "CRLF + BOM replay");
}

// Changes the first `in` line after the mark named `after_mark` that satisfies `pick`, with `edit`;
// returns the update index of that line's first update, or -1.
template <typename Pick, typename Edit>
std::int64_t flip_line(std::vector<std::string>& lines, std::string_view after_mark, Pick pick, Edit edit) {
    bool armed = false;
    std::uint32_t updates = 0;
    for (std::string& line : lines) {
        const std::vector<std::string_view> w = words(line);
        if (w.empty()) {
            continue;
        }
        if (w[0] == "mark" && w.size() >= 3 && w[2] == after_mark) {
            armed = true;
        }
        if (w[0] == "in" && w.size() == 7) {
            std::int64_t n = 0;
            st::parse_int(w[1], n);
            if (armed && pick(w)) {
                line = edit(w);
                return updates;
            }
            updates += static_cast<std::uint32_t>(n);
        }
    }
    return -1;
}

std::int32_t first_mark_after(const Replay& r, std::int64_t update) {
    for (std::size_t i = 0; i < r.marks.size(); ++i) {
        if (static_cast<std::int64_t>(r.marks[i].at) > update) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

void expect_fails_at(Suite& s, const std::string& text, std::int64_t update, std::string_view what) {
    Replay r;
    ReplayError e;
    s.expect(stdemo::parse_replay(text, r, e), st::cat({what, ": the changed record still parses: ", err_text(e)}));
    Game g;
    g.init(stdemo::default_config());
    const ReplayResult res = stdemo::run_replay(r, g, 0.0f);
    const std::int32_t want = first_mark_after(r, update);
    s.expect(update >= 0 && want > 0, st::cat({what, ": the line was found"}));
    s.expect(!res.ok(), st::cat({what, ": the replay FAILS"}));
    s.expect(res.first_bad_mark == want,
             st::cat({what, ": the first mismatching mark is the first after the change (want ",
                      want >= 0 ? r.marks[static_cast<std::size_t>(want)].name : std::string("?"), ", got ",
                      res.first_bad_mark >= 0 ? r.marks[static_cast<std::size_t>(res.first_bad_mark)].name : std::string("none"),
                      ")"}));
    s.expect(res.marks_ok == want, st::cat({what, ": every mark before it matches"}));
}

void test_flipped_input(Suite& s) {
    // 1. The tap of E at the tin in section 3 never happens: no taper, no lamp.
    {
        std::vector<std::string> lines = split_lines(recorded().text);
        const std::int64_t u = flip_line(
            lines, "sec3_carry_the_fire", [](const std::vector<std::string_view>& w) { return w[6] == "E"; },
            [](const std::vector<std::string_view>& w) {
                return st::cat({w[0], " ", w[1], " ", w[2], " ", w[3], " ", w[4], " ", w[5], " -"});
            });
        expect_fails_at(s, join_lines(lines, lines.size()), u, "E at the tin dropped");
    }
    // 2. One update in the middle of the first walk (full speed to the left) pushes right instead:
    //    the run is split around it, and Lale ends a few millimetres off (positions count in mm).
    {
        std::vector<std::string> lines = split_lines(recorded().text);
        const std::int64_t u = flip_line(
            lines, "sec1_kindle_lokum",
            [](const std::vector<std::string_view>& w) {
                std::int64_t n = 0;
                return st::parse_int(w[1], n) && n >= 20 && w[3] == "-1" && w[6] == "-";
            },
            [](const std::vector<std::string_view>& w) {
                std::int64_t n = 0;
                st::parse_int(w[1], n);
                const std::string rest = st::cat({" ", w[2], " -1 ", w[4], " ", w[5], " ", w[6]});
                return st::cat({"in 10", rest, "\nin 1 ", w[2], " 1 ", w[4], " ", w[5], " ", w[6], "\nin ",
                                st::fmt_int(n - 11), rest});
            });
        expect_fails_at(s, join_lines(lines, lines.size()), u, "one walking update flipped");
    }
    // 3. The changed record's events list the difference with its index.
    {
        std::vector<std::string> lines = split_lines(recorded().text);
        const std::int64_t u = flip_line(
            lines, "sec3_carry_the_fire", [](const std::vector<std::string_view>& w) { return w[6] == "E"; },
            [](const std::vector<std::string_view>& w) {
                return st::cat({w[0], " ", w[1], " ", w[2], " ", w[3], " ", w[4], " ", w[5], " -"});
            });
        Replay r;
        ReplayError e;
        stdemo::parse_replay(join_lines(lines, lines.size()), r, e);
        Game g;
        g.init(stdemo::default_config());
        g.set_state(r.start_state);
        stdemo::ReplayEventCheck chk;
        chk.reset(r, 0.0f);
        for (std::uint32_t k = 0; k < r.update_count; ++k) {
            float dt = 0.0f;
            stdemo::Input in;
            r.input_at(k, dt, in);
            g.update(dt, in);
            chk.compare_update(k, g.frame());
        }
        chk.finish();
        s.expect(chk.mismatch_count() > 0 && chk.stored() > 0, "mismatching events are reported");
        const stdemo::ReplayMismatch& m0 = chk.mismatch_at(0);
        s.expect(m0.has_expected && m0.expected.kind == stdemo::EventKind::TaperTaken &&
                     static_cast<std::int64_t>(m0.update) >= u,
                 st::cat({"the first mismatch is the missing 'taper taken' (got: ", stdemo::replay_event_text(m0.expected), ")"}));
        s.expect(m0.expected_index >= 0, "it carries its index in the expected list");
    }
}

void expect_error(Suite& s, const std::string& text, std::int32_t line, std::string_view what) {
    Replay r;
    ReplayError e;
    const bool ok = stdemo::parse_replay(text, r, e);
    s.expect(!ok, st::cat({what, ": refused"}));
    s.expect(e.line == line, st::cat({what, ": error on line ", st::fmt_int(line), " (got ", err_text(e), ")"}));
    s.expect(!e.message.empty(), st::cat({what, ": with a message"}));
}

std::size_t find_line(const std::vector<std::string>& lines, std::string_view prefix, std::size_t nth) {
    std::size_t seen = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (st::starts_with(lines[i], prefix)) {
            if (seen == nth) {
                return i;
            }
            ++seen;
        }
    }
    return lines.size();
}

void test_corrupt(Suite& s) {
    const std::vector<std::string> lines = split_lines(recorded().text);
    const std::int32_t n = static_cast<std::int32_t>(lines.size());
    // Truncated at a line boundary: the 'end' line is missing.
    expect_error(s, join_lines(lines, lines.size() / 2), static_cast<std::int32_t>(lines.size() / 2) + 1,
                 "truncated at half the lines");
    expect_error(s, join_lines(lines, lines.size() - 1), n, "the 'end' line cut off");
    // Truncated in the middle of an 'in' line (a float cut short).
    {
        const std::size_t i = find_line(lines, "in ", 40);
        std::string text = join_lines(lines, i);
        text += lines[i].substr(0, lines[i].size() - 4);
        expect_error(s, text, static_cast<std::int32_t>(i) + 1, "truncated inside an 'in' line");
    }
    // A corrupt float, a corrupt digest, an unknown event kind, an unknown line.
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "in ", 7);
        st::replace_all(bad[i], "x3c888889", "x3c88zz89");
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "a corrupt dt");
    }
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "mark ", 3);
        bad[i] = bad[i].substr(0, bad[i].size() - 1);
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "a digest one digit short");
    }
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "ev ", 5);
        const std::vector<std::string_view> w = words(bad[i]);
        bad[i] = st::cat({w[0], " ", w[1], " sparkled ", w[3], " ", w[4], " ", w[5], " ", w[6], " ", w[7]});
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "an unknown event kind");
    }
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "in ", 100);
        bad.insert(bad.begin() + static_cast<std::ptrdiff_t>(i), "jump 3");
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "an unknown line");
    }
    // Counts that do not add up are refused at the 'end' line.
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "counts ", 0);
        const std::vector<std::string_view> w = words(bad[i]);
        std::int64_t marks = 0;
        st::parse_int(w[2], marks);
        bad[i] = st::cat({"counts ", w[1], " ", st::fmt_int(marks + 1), " ", w[3]});
        expect_error(s, join_lines(bad, bad.size()), n, "one mark too many in 'counts'");
    }
    // Not a record at all; a wrong version; an event before its update.
    expect_error(s, "{\"demo\": \"hour_garden\"}\n", 1, "a JSON file");
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "sunturn_demo_replay", 0);
        bad[i] = "sunturn_demo_replay 2";
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "format 2");
    }
    {
        std::vector<std::string> bad = lines;
        const std::size_t i = find_line(bad, "in ", 0);
        bad.insert(bad.begin() + static_cast<std::ptrdiff_t>(i), "ev 5 put_out 0 -1 -1 0 0");
        expect_error(s, join_lines(bad, bad.size()), static_cast<std::int32_t>(i) + 1, "an event before its update");
    }
    expect_error(s, "", 1, "an empty file");
}

void test_no_allocation_per_update(Suite& s) {
    Replay r;
    ReplayError e;
    stdemo::parse_replay(recorded().text, r, e);
    Game g;
    g.init(stdemo::default_config());
    g.set_state(r.start_state);
    stdemo::ReplayEventCheck chk;
    chk.reset(r, 0.0f);
    std::uint64_t sum = 0;
    const std::int64_t before = g_allocations;
    for (std::uint32_t k = 0; k < r.update_count; ++k) {
        float dt = 0.0f;
        stdemo::Input in;
        r.input_at(k, dt, in);
        g.update(dt, in);
        chk.compare_update(k, g.frame());
        if (r.first_mark_at(k + 1) >= 0) {
            sum ^= stdemo::replay_digest(g);
        }
    }
    chk.finish();
    const std::int64_t seen = g_allocations - before;
    s.expect(seen == 0, st::cat({"no allocation per update while replaying (", st::fmt_int(seen), " seen)"}));
    s.expect(sum != 0u && chk.mismatch_count() == 0, "and the replay matched");
}

void test_digest(Suite& s) {
    // The digest ignores light (the PC helper tunes it) but not the rules.
    Game a;
    Game b;
    stdemo::Config cfg = stdemo::default_config();
    cfg.lamp_cd = 5.0f;
    cfg.lokum_cd = 3.0f;
    a.init(stdemo::default_config());
    b.init(cfg);
    a.set_state("t4");
    b.set_state("t4");
    s.expect(stdemo::replay_digest(a) == stdemo::replay_digest(b), "candela values do not change the replay digest");
    s.expect(a.digest() != b.digest(), "(they do change the full frame digest)");
    Game c;
    c.set_state("t3");
    s.expect(stdemo::replay_digest(a) != stdemo::replay_digest(c), "another state, another digest");
    s.expect(stdemo::replay_hex(0x0123456789abcdefull) == "0123456789abcdef", "hex");
}

struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace

int main(int argc, char** argv) {
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            g_data_dir = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    const Test tests[] = {
        {"round_trip", test_round_trip},
        {"lookups", test_lookups},
        {"committed", test_committed},
        {"flipped_input", test_flipped_input},
        {"corrupt", test_corrupt},
        {"no_allocation_per_update", test_no_allocation_per_update},
        {"digest", test_digest},
    };
    Suite s;
    std::int32_t run = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) {
            continue;
        }
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(st::cat({s.fails == before ? "  ok   " : "  FAIL ", t.name, "\n"}));
        ++run;
    }
    out(st::cat({s.fails == 0 ? "PASS" : "FAIL", ": ", st::fmt_int(run), " tests, ", st::fmt_int(s.checks), " checks, ",
                 st::fmt_int(s.fails), " failures\n"}));
    return s.fails == 0 ? 0 : 1;
}
