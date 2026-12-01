// test_chapters.cpp - the chapters the content pass builds (docs/handoff/briefs/rework_content.md item 6): each chapter
// file reads in the lab as the shell reads it (a combat chapter: its regions, seams, townsperson, gate and end lamp),
// its kit and its cards read cleanly, a lab starts on it, and its bot record replays to its pinned digest.
//
//   chapter_tests --data <Content/Sunturn/Data> --demo <native/demo> [filter]
//
// Chapter I (Saatli): Content/Sunturn/Data/probe_feel.json, written by tools/levels/build.py from
// tools/levels/chapters/1.json. Its record: native/demo/chapter1_record.txt, made by native/demo/chapter_bot.cpp
// (make -C native/demo chapter_record). Stage 1 (2026-12-01): chapter I's file carries the Memory Bell's data of
// integration B (regions[].bell, the Time Bridge row), which this lab reads only once B's code is merged; until then the
// record is made on native/demo/probe_chapter1_stage1.json, the same chapter without the bell's data (build.py
// --no-bell), and stops at the bell (the bell's reward is B's).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_feel.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "st_feel_lab.h"
#include "st_play.h"

namespace {

std::string g_data;
std::string g_demo;

void out(const std::string& s) { std::fwrite(s.data(), 1, s.size(), stdout); }

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok) {
            ++fails;
            out("  FAIL [" + test + "] " + what + "\n");
        }
    }
};

bool read_file(const std::string& path, std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    text.clear();
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return true;
}

// Chapter I's record (pinned by the content pass, 2026-12-01; native/demo/Makefile DIGEST_CHAPTER1): the bot from the start
// lamp through the moth square, the beetle's alley, Lokum's plate door, the stair, the balconies, the roofs (the crow gap,
// the dash gap), the forge square, into the memory dungeon (its plate door, the first fight, the gear, the pogo chain, the
// climb, the elder, the guardian) to the Memory Bell, where the stage-1 record stops (the bell's reward is integration B's).
constexpr std::uint64_t chapter1_digest = 0xd82aca1ff0be3468ull;
constexpr const char* chapter1_record = "chapter1_record.txt";
constexpr const char* chapter1_stage1_probe = "probe_chapter1_stage1";

bool load(const std::string& path, std::string_view stem, stdemo::Strip& strip, std::vector<std::string>& m, std::string& text) {
    stdemo::LabCameraParams cam;
    if (!read_file(path, text)) {
        m.push_back("cannot read " + path);
        return false;
    }
    const bool ok = stdemo::read_probe_feel(text, strip, cam, m);
    strip.probe = std::string(stem);
    return ok;
}

// What every chapter the builder writes must be, read as the lab reads it.
void check_chapter(Suite& s, const std::string& file, const stdemo::Strip& strip, const std::string& text, bool bell) {
    const stdemo::PlayChapter& c = strip.play;
    s.expect(strip.combat && c.present, file + ": a combat chapter with its \"combat\" block");
    s.expect(c.regions.size() == 2u && c.regions[0].id == "street" && c.regions[1].seam == "seam_1",
             file + ": two regions, the street and the dungeon seam_1 opens");
    if (c.regions.size() == 2u) {
        const float street = c.regions[0].x1 - c.regions[0].x0;
        const float dungeon = c.regions[1].x1 - c.regions[1].x0;
        s.expect(street >= 150.0f && street <= 180.0f, file + ": the street is 150 - 180 m (" + st::fmt_fixed(static_cast<double>(street), 1) + ")");
        s.expect(dungeon >= 50.0f && dungeon <= 65.0f, file + ": the dungeon is 50 - 65 m (" + st::fmt_fixed(static_cast<double>(dungeon), 1) + ")");
        for (const stdemo::PlayRegion& r : c.regions) {
            s.expect(r.camera_x_lo >= r.x0 && r.camera_x_hi <= r.x1 && r.camera_x_lo < r.camera_x_hi,
                     file + ": the camera clamp of " + r.id + " lies inside it");
        }
        s.expect(c.regions[1].has_door && c.regions[1].entry_checkpoint, file + ": the dungeon has its exit door and saves its entry");
        s.expect(strip.camera_x_lo == c.regions[0].camera_x_lo && strip.camera_x_hi == c.regions[0].camera_x_hi,
                 file + ": the strip's clamp is the street's (the cards' test reads it)");
    }
    s.expect(c.seams.size() == 2u && c.seams[0].id == "seam_1" && c.seams[0].dungeon == "dungeon_1" && c.seams[1].id == "seam_2" &&
                 c.seams[1].dungeon.empty(),
             file + ": house 0 is seam_1 and opens the dungeon (the memories' bits and the finale keep their meaning)");
    s.expect(c.townsperson.present && c.townsperson.asset == "pk_npc_ege", file + ": Rahmi Usta is there");
    s.expect(c.has_gate, file + ": the gate is data (lab.strip.gate)");
    bool tower = false;
    for (const st::StrikeLamp& l : strip.world.lamps) tower = tower || l.id == c.tower_lamp;
    s.expect(!c.tower_lamp.empty() && tower, file + ": the chapter's end lamp exists (" + c.tower_lamp + ")");
    s.expect(c.arenas.size() == 2u, file + ": the keeper's arena and the guardian's");
    s.expect((text.find("\"bell\": {\"point\"") != std::string::npos) == bell,
             file + (bell ? ": carries the Memory Bell's data (regions[].bell)" : ": without the bell's data"));
    // its kit and its cards read as the shell reads them
    st::json::Value root;
    st::json::ParseError pe;
    s.expect(st::json::parse(text, root, pe), file + " parses");
    stdemo::LabKit kit;
    std::vector<std::string> km;
    s.expect(stdemo::read_probe_feel_kit(root, strip.world, kit, km) && km.empty() && !kit.pieces.empty(),
             file + ": the kit reads cleanly (" + st::fmt_int(static_cast<std::int64_t>(kit.pieces.size())) + " pieces)" + (km.empty() ? std::string() : ": " + km[0]));
    std::vector<stdemo::LabCard> cards;
    float end_hour = 0.0f;
    std::vector<std::string> bm;
    s.expect(stdemo::read_probe_feel_backdrop(root, cards, end_hour, bm) && bm.empty() && cards.size() == 4u,
             file + ": its four cards read cleanly" + (bm.empty() ? std::string() : ": " + bm[0]));
    // a lab starts on it: the fight is on, she is in the street at its start, the chapter has not ended
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    s.expect(lab.play().begun() && lab.play().region() == 0 && lab.play().lokum_on() && !lab.play().chapter_end(lab.world()),
             file + ": a lab starts on it (the fight on, the street, Lokum with her, the chapter not ended)");
    st::Vec2 g;
    s.expect(lab.gate_point(g) && g.y > 10.0f, file + ": the gate stands at the summit");
}

void test_chapter1(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    const bool ok = load(g_data + "/probe_feel.json", "probe_feel", strip, m, text);
    s.expect(ok && m.empty(), "probe_feel.json reads in the lab" + (m.empty() ? std::string() : ": " + m[0] +
             " (chapter I carries integration B's Memory Bell data: this lab reads it once B's code is merged)"));
    if (ok) check_chapter(s, "probe_feel.json", strip, text, true);
}

void test_chapter1_stage1(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    const bool ok = load(g_demo + "/" + chapter1_stage1_probe + ".json", chapter1_stage1_probe, strip, m, text);
    s.expect(ok && m.empty(), "probe_chapter1_stage1.json reads" + (m.empty() ? std::string() : ": " + m[0]));
    if (ok) check_chapter(s, "probe_chapter1_stage1.json", strip, text, false);
}

void test_chapter1_record(Suite& s) {
    std::string rec_text;
    s.expect(read_file(g_demo + "/" + chapter1_record, rec_text), "the record is there");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(rec_text, r, err), "the record parses (" + err.message + ")");
    // stage 1: on the variant beside these tests; after integration B's merge: on chapter I's own file
    s.expect(r.probe == chapter1_stage1_probe || r.probe == "probe_feel", "it names chapter I's probe (" + r.probe + ")");
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    load((r.probe == "probe_feel" ? g_data : g_demo) + "/" + r.probe + ".json", r.probe, strip, m, text);
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, lab, 0.0f, why), "it replays on its probe (" + why + ")");
    while (!rp.finished()) rp.step(lab, nullptr);
    s.expect(rp.finish(lab) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(lab) == r.final_digest,
             "byte for byte: marks, events, the final digest");
    s.expect(r.final_digest == chapter1_digest, "its digest is the pinned one (" + stdemo::replay_hex(r.final_digest) + ")");
    // what it shows: stage 1, the guardian beaten, standing at the Memory Bell in the dungeon; after B's merge, the
    // chapter's end (the summit lamp lit after the keeper)
    if (r.probe == "probe_feel") {
        s.expect(lab.play().chapter_end(lab.world()), "it ends at the summit lamp, the chapter's end");
    } else {
        s.expect(lab.play().region() == 1 && lab.play().region_state(1).keeper_beaten, "it ends in the dungeon with the guardian beaten");
    }
    out("  chapter I record: " + st::fmt_int(r.step_count) + " steps (" + st::fmt_fixed(static_cast<double>(r.step_count) / 120.0, 1) +
        " s of play), digest " + stdemo::replay_hex(r.final_digest) + ", her flames " + st::fmt_int(lab.play().her().flames) + ", sparks " +
        st::fmt_int(lab.play().gear().wallet.sparks) + "\n");
}

}  // namespace

int main(int argc, char** argv) {
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) g_data = argv[++i];
        else if (a == "--demo" && i + 1 < argc) g_demo = argv[++i];
        else filter = std::string(a);
    }
    if (g_data.empty()) g_data = "../../Sunturn/Content/Sunturn/Data";
    if (g_demo.empty()) g_demo = ".";
    struct Test {
        const char* name;
        void (*fn)(Suite&);
    };
    const Test tests[] = {
        {"chapter1", test_chapter1},
        {"chapter1_stage1", test_chapter1_stage1},
        {"chapter1_record", test_chapter1_record},
    };
    Suite s;
    std::int32_t n = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) continue;
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(std::string(s.fails == before ? "  ok   " : "  FAIL ") + t.name + "\n");
        ++n;
    }
    out(std::string("chapters ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(n) + " tests, " + st::fmt_int(s.checks) +
        " checks, " + st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
