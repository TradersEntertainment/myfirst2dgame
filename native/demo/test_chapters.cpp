// test_chapters.cpp - the chapters the content pass builds (docs/handoff/briefs/rework_content.md item 6): each chapter
// file reads in the lab as the shell reads it (a combat chapter: its regions, seams, townsperson, gate and end lamp),
// its kit and its cards read cleanly, a lab starts on it, and its bot record replays to its pinned digest.
//
//   chapter_tests --data <Content/Sunturn/Data> --demo <native/demo> [filter]
//
// Stage 2a (2026-12-01): chapters II (Kapadokya, probe_chapter2.json) and III (Kyoto, probe_chapter3.json), written by
// tools/levels/build.py from chapters/2.json and 3.json; their records native/demo/chapter2_record.txt and
// chapter3_record.txt (chapter_bot.cpp: make -C native/demo chapter_records), played from the start with the gear each
// chapter assumes (II: Kor Atilmasi, staff 2, vessel 2; III: and Gunes Cakilmasi, staff 3, vessel 3). Also measured
// here: Kapadokya's warm column lifts her (its crossing needs it), and Kyoto's gallery gate stands until Yanki Kesmesi.
//
// Stage 2b (2026-12-02): chapters IV (Prag, probe_chapter4.json) and V (Kuzey, probe_chapter5.json), each from its own plan
// (docs/handoff/reports/content__PROGRESS.md); their records chapter4_record.txt and chapter5_record.txt (make -C native/demo
// chapter_records_b), played with the gear each assumes (IV: I - III's abilities, staff 4, vessel 4; V: I - IV's, staff 5,
// vessel 4). Also here: Prag's drawbridge held by Lokum's plate and its hour gate (05:17 Agir Cekim), the clock's figures and
// the great wheel moving; Kuzey's gangway held by the plate, the keepers' gate and the last arena that need Gundondu Muhru.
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
#include "Core/st_gear.h"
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
// Re-made in stage 2b's step 3 (2026-12-02): the workshop's own layout (the benches, the shelves of clocks, the great
// movement's wheel, the work lamps' pogo chain, the loft with the guardian), then on to the summit lamp.
// All five re-made by the balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md) with
// their own targets (make chapter_record, chapter_records, chapter_records_b) after its keeper and guardian data change:
// the same bot, the same routes and chapter files (byte for byte), now beating the re-tuned guardian and keeper of each
// chapter to the summit lamp (I 0 deaths, II 1 at Kizil Ruzgar (2 before), III - V 0). They were f0aec0be1b0e640f,
// 42db39833827db33, ac0a40b76fa32f3c, f5e97f5a8a5e494f, 31fdb1f35b0c368f.
constexpr std::uint64_t chapter1_digest = 0x69acb9a5d77b14dfull;
constexpr const char* chapter1_record = "chapter1_record.txt";
constexpr const char* chapter1_stage1_probe = "probe_chapter1_stage1";
// Stage 2a: chapters II and III's records (pinned here and in native/demo/Makefile DIGEST_CHAPTER2 / DIGEST_CHAPTER3);
// re-made in stage 2b's step 3: their streets re-sequenced, their dungeons their own (a shaft of warm air, a belfry)
constexpr std::uint64_t chapter2_digest = 0xf587265b2cef13f8ull;
constexpr std::uint64_t chapter3_digest = 0x7d3a7316b1f5202cull;
// Stage 2b: chapters IV and V's records (pinned here and in native/demo/Makefile DIGEST_CHAPTER4 / DIGEST_CHAPTER5)
constexpr std::uint64_t chapter4_digest = 0xe991f9c6e744b6deull;
constexpr std::uint64_t chapter5_digest = 0x5a51007011d05dfcull;

// What a chapter's file must say (stage 2a: the chapters differ in their townsperson, the house that opens the dungeon,
// their cards and the ability their bell gives).
struct ChapterWant {
    const char* npc = "pk_npc_ege";
    const char* dungeon_seam = "seam_1";
    std::size_t cards = 4u;
    st::AbilityId gift = st::AbilityId::EmberDash;
};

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
void check_chapter(Suite& s, const std::string& file, const stdemo::Strip& strip, const std::string& text, bool bell,
                   const ChapterWant& want = ChapterWant{}) {
    const stdemo::PlayChapter& c = strip.play;
    s.expect(strip.combat && c.present, file + ": a combat chapter with its \"combat\" block");
    s.expect(c.regions.size() == 2u && c.regions[0].id == "street" && c.regions[1].seam == want.dungeon_seam,
             file + ": two regions, the street and the dungeon " + want.dungeon_seam + " opens");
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
    if (std::string(want.dungeon_seam) == "seam_1") {
        s.expect(c.seams.size() == 2u && c.seams[0].id == "seam_1" && c.seams[0].dungeon == c.regions[1].id && c.seams[1].id == "seam_2" &&
                     c.seams[1].dungeon.empty(),
                 file + ": house 0 is seam_1 and opens the dungeon (the memories' bits and the finale keep their meaning)");
    } else {
        s.expect(c.seams.size() == 2u && c.seams[0].id == "seam_1" && c.seams[0].dungeon.empty() && c.seams[1].id == "seam_2" &&
                     c.regions.size() == 2u && c.seams[1].dungeon == c.regions[1].id,
                 file + ": house 1 (seam_2) opens the dungeon, house 0 keeps its small memory room");
    }
    s.expect(c.townsperson.present && c.townsperson.asset == want.npc, file + ": its townsperson is there (" + want.npc + ")");
    if (c.regions.size() == 2u) {
        s.expect(!bell || (c.regions[1].bell.present && c.regions[1].bell.ability == want.gift),
                 file + ": its Memory Bell gives " + std::string(st::ability_key(want.gift)));
    }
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
    s.expect(stdemo::read_probe_feel_backdrop(root, cards, end_hour, bm) && bm.empty() && cards.size() == want.cards,
             file + ": its " + st::fmt_int(static_cast<std::int64_t>(want.cards)) + " cards read cleanly" + (bm.empty() ? std::string() : ": " + bm[0]));
    // a lab starts on it: the fight is on, she is in the street at its start, the chapter has not ended
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    s.expect(lab.play().begun() && lab.play().region() == 0 && lab.play().lokum_on() && !lab.play().chapter_end(lab.world()),
             file + ": a lab starts on it (the fight on, the street, Lokum with her, the chapter not ended)");
    st::Vec2 g;
    // (stage 2b step 3: II's last fairy chimney tops at 10 m, the other summits at 12 - 15.4 m)
    s.expect(lab.gate_point(g) && g.y > 9.5f, file + ": the gate stands at the summit");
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

// ---- stage 2a: chapters II and III ----

const ChapterWant want2 = {"pk_npc_kap", "seam_1", 4u, st::AbilityId::SunSlam};
const ChapterWant want3 = {"pk_npc_jpn", "seam_2", 1u, st::AbilityId::EchoCut};

void test_chapter_file(Suite& s, const char* file, const char* stem, const ChapterWant& want) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    const bool ok = load(g_data + "/" + file, stem, strip, m, text);
    s.expect(ok && m.empty(), std::string(file) + " reads in the lab" + (m.empty() ? std::string() : ": " + m[0]));
    if (ok) check_chapter(s, file, strip, text, true, want);
}

void test_chapter2(Suite& s) { test_chapter_file(s, "probe_chapter2.json", "probe_chapter2", want2); }
void test_chapter3(Suite& s) { test_chapter_file(s, "probe_chapter3.json", "probe_chapter3", want3); }

// Kapadokya's warm column (REWORK ruling 28; stage 2a's retune): a jump from the gully's lip into it, the stick let go while
// it lifts her, rises past the first chimney's top (5.6 m) to the column's (9.4 m); the same jump in the same chapter with
// the column taken away peaks at the jump's own height and the void cut takes her back (the crossing needs the column).
// Stage 2b step 3: the street re-sequenced (Hidir's square before the gully: the lip at x 80 - 85) and a second column, the
// burner's in Hidir's balloon room (the memory dungeon), lower (8.4 m).
float column_jump(const stdemo::Strip& strip, float& top) {
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    lab.restart(st::feel_defaults().body, "", st::Vec2{84.4f, 0.0f});
    top = 0.0f;
    float landed_x = -1.0f;
    for (std::int32_t k = 0; k < 420; ++k) {
        stdemo::LabInput in;
        in.jump_pressed = k == 6;
        in.jump_held = k >= 6 && k < 180;
        in.move = (k < 22 || k > 200) ? 1.0f : 0.0f;
        lab.step(in);
        top = st::max_of(top, lab.body().pos.y);
        if (k > 200 && lab.body().phase == st::BodyPhase::Grounded && landed_x < 0.0f) landed_x = lab.body().pos.x;
    }
    return landed_x;
}

void test_chapter2_column(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    if (!load(g_data + "/probe_chapter2.json", "probe_chapter2", strip, m, text)) {
        s.expect(false, "probe_chapter2.json reads");
        return;
    }
    s.expect(strip.play.updrafts.size() == 2u && strip.play.updrafts[0].up_speed == 5.0f && strip.play.updrafts[0].accel == 180.0f &&
                 strip.play.updrafts[0].top_y == 9.4f,
             "the gully column's numbers: 5.0 m/s at 180 m/s^2 up to 9.4 m");
    s.expect(strip.play.updrafts.size() == 2u && strip.play.updrafts[1].x0 > 300.0f && strip.play.updrafts[1].top_y == 8.4f,
             "the balloon room's column (the dungeon): up to 8.4 m");
    float top = 0.0f;
    const float landed = column_jump(strip, top);
    s.expect(top > 9.0f && top < 10.4f, "a jump into the column rises to its top (9.4 m): " + st::fmt_fixed(static_cast<double>(top), 3) + " m");
    s.expect(landed > 88.5f && landed < 91.8f, "and, the stick on again, she lands on the first chimney (x 88.5 - 91.8): x " +
                                                   st::fmt_fixed(static_cast<double>(landed), 2));
    stdemo::Strip bare = strip;
    bare.play.updrafts.clear();
    float top_bare = 0.0f;
    column_jump(bare, top_bare);
    s.expect(top_bare < 3.0f, "without the column the same jump peaks at " + st::fmt_fixed(static_cast<double>(top_bare), 3) +
                                  " m (the chimney's top is 5.6 m: the crossing needs the column)");
    out("  chapter II column: peak " + st::fmt_fixed(static_cast<double>(top), 3) + " m with it, " +
        st::fmt_fixed(static_cast<double>(top_bare), 3) + " m without it\n");
}

// Kyoto's gallery gate: a door that stands until she owns Yanki Kesmesi (integration B's geometry ability), open from then on.
void test_chapter3_gate(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    if (!load(g_data + "/probe_chapter3.json", "probe_chapter3", strip, m, text)) {
        s.expect(false, "probe_chapter3.json reads");
        return;
    }
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    const std::int32_t gi = lab.play().geometry_index("gallery_gate");
    s.expect(gi >= 0 && lab.play().geometry(gi).there, "the gallery's gate stands at the start (Yanki Kesmesi not hers)");
    st::Gear g;
    g.abilities |= st::ability_bit(st::AbilityId::EmberDash) | st::ability_bit(st::AbilityId::SunSlam);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gi >= 0 && lab.play().geometry(gi).there, "with chapters I and II's abilities it still stands");
    g.abilities |= st::ability_bit(st::AbilityId::EchoCut);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gi >= 0 && !lab.play().geometry(gi).there, "owning Yanki Kesmesi, it is open");
}

// A stage-2a chapter's record: it names the chapter's probe and the abilities the chapter assumes, replays byte for byte to
// its pinned digest, and ends at the summit lamp after the keeper owning the bell's gift.
void test_record(Suite& s, const char* record_file, const char* stem, std::uint64_t pinned, const std::vector<std::string>& assumes,
                 st::AbilityId gift, const char* name) {
    std::string rec_text;
    s.expect(read_file(g_demo + "/" + record_file, rec_text), std::string("the record ") + record_file + " is there");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(rec_text, r, err), "the record parses (" + err.message + ")");
    s.expect(r.probe == stem, std::string("it names ") + stem + " (" + r.probe + ")");
    s.expect(r.abilities == assumes, "it starts owning the abilities the chapter assumes");
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    load(g_data + "/" + stem + ".json", stem, strip, m, text);
    stdemo::FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, lab, 0.0f, why), "it replays on its probe (" + why + ")");
    while (!rp.finished()) rp.step(lab, nullptr);
    s.expect(rp.finish(lab) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(lab) == r.final_digest,
             "byte for byte: marks, events, the final digest");
    s.expect(r.final_digest == pinned, "its digest is the pinned one (" + stdemo::replay_hex(r.final_digest) + ")");
    s.expect(lab.play().chapter_end(lab.world()), "it ends at the summit lamp, the chapter's end");
    s.expect(st::gear_has_ability(lab.play().gear(), gift), std::string("the Memory Bell gave ") + std::string(st::ability_key(gift)));
    out(std::string("  ") + name + " record: " + st::fmt_int(r.step_count) + " steps (" +
        st::fmt_fixed(static_cast<double>(r.step_count) / 120.0, 1) + " s of play), digest " + stdemo::replay_hex(r.final_digest) +
        ", her flames " + st::fmt_int(lab.play().her().flames) + ", sparks " + st::fmt_int(lab.play().gear().wallet.sparks) + "\n");
}

void test_chapter2_record(Suite& s) {
    test_record(s, "chapter2_record.txt", "probe_chapter2", chapter2_digest, {"ember_dash"}, st::AbilityId::SunSlam, "chapter II");
}

void test_chapter3_record(Suite& s) {
    test_record(s, "chapter3_record.txt", "probe_chapter3", chapter3_digest, {"ember_dash", "sun_slam"}, st::AbilityId::EchoCut,
                "chapter III");
}

// ---- stage 2b: chapters IV and V, each from its own plan ----

const ChapterWant want4 = {"pk_npc_prg", "seam_2", 4u, st::AbilityId::SlowParry};
const ChapterWant want5 = {"pk_npc_kzy", "seam_2", 4u, st::AbilityId::Seal};

void test_chapter4(Suite& s) { test_chapter_file(s, "probe_chapter4.json", "probe_chapter4", want4); }
void test_chapter5(Suite& s) { test_chapter_file(s, "probe_chapter5.json", "probe_chapter5", want5); }

bool load_lab(const char* file, const char* stem, stdemo::FeelLab& lab) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text;
    if (!load(g_data + "/" + file, stem, strip, m, text) || !m.empty()) return false;
    lab.init(strip, st::feel_defaults(), "");
    return true;
}

// Prag: the mill-race's drawbridge is there only while Lokum's shell holds its plate (stage 2b: a plate that holds a
// bridge, where I - III's hold doors); the castle's hour gate stands until she owns 05:17 Agir Cekim; the clock's figures
// move along their track and the castle clock's great wheel turns.
void test_chapter4_ways(Suite& s) {
    stdemo::FeelLab lab;
    if (!load_lab("probe_chapter4.json", "probe_chapter4", lab)) {
        s.expect(false, "probe_chapter4.json reads");
        return;
    }
    const std::int32_t bridge = lab.play().geometry_index("millrace_bridge");
    s.expect(bridge >= 0 && lab.play().geometry(bridge).kind == stdemo::PlayGeometryKind::Bridge && !lab.play().geometry(bridge).there,
             "the mill-race's drawbridge is up at the start (Lokum holds it down on his plate)");
    const std::int32_t gate = lab.play().geometry_index("alleys_hour_gate");
    s.expect(gate >= 0 && lab.play().geometry(gate).there, "the hour gate stands at the start");
    st::Gear g;
    g.abilities |= st::ability_bit(st::AbilityId::EmberDash) | st::ability_bit(st::AbilityId::SunSlam) |
                   st::ability_bit(st::AbilityId::EchoCut);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gate >= 0 && lab.play().geometry(gate).there, "with chapters I - III's abilities it still stands");
    g.abilities |= st::ability_bit(st::AbilityId::SlowParry);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gate >= 0 && !lab.play().geometry(gate).there, "owning 05:17 Agir Cekim, it is open");
    const std::int32_t fig = lab.play().geometry_index("square_fig_low");
    const std::int32_t wheel = lab.play().geometry_index("summit_wheel");
    s.expect(fig >= 0 && wheel >= 0, "the clock's figure and the great wheel are platforms");
    if (fig >= 0 && wheel >= 0) {
        const float fx = lab.play().geometry(fig).shape.a.x;
        const float wy = lab.play().geometry(wheel).shape.a.y;
        for (std::int32_t k = 0; k < 120; ++k) lab.step(stdemo::LabInput{});
        s.expect(lab.play().geometry(fig).shape.a.x > fx + 1.0f && std::fabs(lab.play().geometry(fig).shape.a.y - 2.0f) < 1e-3f,
                 "the low figure walks along its track (x " + st::fmt_fixed(static_cast<double>(lab.play().geometry(fig).shape.a.x), 2) + ")");
        s.expect(std::fabs(lab.play().geometry(wheel).shape.a.y - wy) > 0.5f, "the great wheel turns");
    }
}

// Kuzey: the gangway up the first ship's hull is there only while Lokum's shell holds the boathouse's plate; the
// keepers' gate stands until she owns Gundondu Muhru, and the last keeper's arena requires it.
void test_chapter5_ways(Suite& s) {
    stdemo::FeelLab lab;
    if (!load_lab("probe_chapter5.json", "probe_chapter5", lab)) {
        s.expect(false, "probe_chapter5.json reads");
        return;
    }
    const std::int32_t gangway = lab.play().geometry_index("boathouse_gangway");
    s.expect(gangway >= 0 && lab.play().geometry(gangway).kind == stdemo::PlayGeometryKind::Bridge && !lab.play().geometry(gangway).there,
             "the gangway is not there at the start (Lokum lowers it from his plate)");
    if (gangway >= 0) {
        const st::CollisionSegment& sh = lab.play().chapter().geometry[static_cast<std::size_t>(lab.play().geometry(gangway).def)].shape;
        s.expect(sh.b.y - sh.a.y > 5.0f && (sh.b.y - sh.a.y) / (sh.b.x - sh.a.x) <= 1.0f,
                 "it climbs the hull (5.4 m) no steeper than a floor (45 degrees)");
    }
    const std::int32_t gate = lab.play().geometry_index("light_keepers_gate");
    s.expect(gate >= 0 && lab.play().geometry(gate).there, "the keepers' gate stands at the start");
    bool requires_seal = false;
    for (const st::ArenaDef& a : lab.play().chapter().arenas) {
        requires_seal = requires_seal || (a.keeper == "gundondunun_golgesi" && a.requires_ability == static_cast<std::int32_t>(st::AbilityId::Seal));
    }
    s.expect(requires_seal, "the last keeper's arena requires Gundondu Muhru");
    st::Gear g;
    g.abilities |= st::ability_bit(st::AbilityId::EmberDash) | st::ability_bit(st::AbilityId::SunSlam) |
                   st::ability_bit(st::AbilityId::EchoCut) | st::ability_bit(st::AbilityId::SlowParry);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gate >= 0 && lab.play().geometry(gate).there, "with chapters I - IV's abilities it still stands");
    g.abilities |= st::ability_bit(st::AbilityId::Seal);
    lab.set_gear(g);
    lab.step(stdemo::LabInput{});
    s.expect(gate >= 0 && !lab.play().geometry(gate).there, "owning Gundondu Muhru, it is open");
}

void test_chapter4_record(Suite& s) {
    test_record(s, "chapter4_record.txt", "probe_chapter4", chapter4_digest, {"ember_dash", "sun_slam", "echo_cut"},
                st::AbilityId::SlowParry, "chapter IV");
}

void test_chapter5_record(Suite& s) {
    test_record(s, "chapter5_record.txt", "probe_chapter5", chapter5_digest, {"ember_dash", "sun_slam", "echo_cut", "slow_parry"},
                st::AbilityId::Seal, "chapter V");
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
        {"chapter2", test_chapter2},
        {"chapter2_column", test_chapter2_column},
        {"chapter2_record", test_chapter2_record},
        {"chapter3", test_chapter3},
        {"chapter3_gate", test_chapter3_gate},
        {"chapter3_record", test_chapter3_record},
        {"chapter4", test_chapter4},
        {"chapter4_ways", test_chapter4_ways},
        {"chapter4_record", test_chapter4_record},
        {"chapter5", test_chapter5},
        {"chapter5_ways", test_chapter5_ways},
        {"chapter5_record", test_chapter5_record},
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
