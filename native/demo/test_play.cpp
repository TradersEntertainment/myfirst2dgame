// test_play.cpp - native tests of the playable loop of a combat chapter (Shell/Demo/st_play.h with the feel lab,
// st_feel_lab.h, and the gameplay core): the brief docs/handoff/briefs/rework_integration.md items 1 - 4 (engineer A).
// Every rule is played through the lab itself (FeelLab::step) on a small combat strip of the tests' own (one probe
// text, below): the seam's order with the body's dash as the only dash, the breath's links, the hit-stop, checkpoints
// and her wake, the monotonic kindle clock, the probe's play data (regions, seams, the townsperson, ground lamps, plates,
// geometry, platforms, updrafts, the gate), the changing geometry, the inputs, the screens that hold the fight, the
// forge's page, E's one meaning, record format 5 and its replay; and the first combat record (one moth, one beetle, a
// lamp checkpoint, a death and a wake) replaying to its pinned digest in every configuration.
//
//   play_tests [--data <Content/Sunturn/Data>] [--record <file>] [--probe-out <file>] [filter]
//   (--record / --probe-out: the first combat record and the tests' probe it names, written as files: the lab suite's
//   Makefile compares them with native/demo/play_first_record.txt and probe_play_test.json and replays the committed
//   record with feel_tool, which loads that probe: ruling 33)
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_boss.h"
#include "Core/st_breath.h"
#include "Core/st_combat.h"
#include "Core/st_feel.h"
#include "Core/st_foes.h"
#include "Core/st_gear.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"
#include "st_feel_lab.h"
#include "st_play.h"
#include "st_play_view.h"

namespace {

using stdemo::FeelLab;
using stdemo::LabInput;

std::string g_data_dir;
std::string g_record_out;
std::string g_probe_out;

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

std::string f3(float v) { return st::fmt_fixed(static_cast<double>(v), 3); }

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

bool write_file(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return false;
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    std::fclose(f);
    return ok;
}

// =================================================================================================
// The tests' combat strip (a probe text). The street (x 0 - 120) and its memory dungeon (x 200 - 260) in one file:
//   x 0.8 Lokum (18:30)   x 2 her start   x 4 lamp_a (lit 18:30)   x 10 lamp_b   x 13 lamp_c   x 18.5 - 19.1 spikes
//   x 23 a crate   x 32 a moth (y 2.2, 05:17)   x 40 a beetle (patrol 37 - 43)   x 57 the townsperson
//   x 60 seam_a (the dungeon's house)   x 64 seam_b (a small memory room)   x 69 - 71 a cracked floor over a 3 m pit
//   x 76 - 77 plate_1   x 80 stair_gate (a barrier held open by plate_1)   x 82 - 86 bridge_1 (y 2, there while held)
//   x 92 - 94 lift_1 (from y 1, 2 m up and back in 240 steps)
//   the dungeon: entry x 203, its exit door x 201.5, lamp_d x 206, the Saatli guardian's arena x 220 - 250
// =================================================================================================

struct ProbeOpts {
    bool foes = true;           // the moth and the beetle
    bool crate = true;
    bool lokum = true;
    bool guardian = true;
    std::string updrafts;       // a root "updrafts" member's array text ("" none)
    std::string gate;           // lab.strip.gate's array text ("" none)
    std::string extra_root;     // more root members (",\n" separated, no leading comma)
    bool combat = true;         // lab.combat
};

std::string bil(std::string_view tr, std::string_view en) {
    return st::cat({"[\"", tr, "\", \"", en, "\"]"});
}

std::string probe_text(const ProbeOpts& o) {
    std::string s;
    s += "{\n\"version\": 1,\n\"chapter\": 1,\n";
    s += "\"collision\": {\"segments\": [\n";
    s += " {\"a\": [0, 0], \"b\": [69, 0], \"safe\": true},\n";
    s += " {\"a\": [71, 0], \"b\": [120, 0], \"safe\": true},\n";
    s += " {\"a\": [69, -3], \"b\": [71, -3], \"safe\": true},\n";
    s += " {\"a\": [69, 0], \"b\": [69, -3], \"kind\": \"wall\"},\n";
    s += " {\"a\": [71, -3], \"b\": [71, 0], \"kind\": \"wall\"},\n";
    s += " {\"a\": [0, 0], \"b\": [0, 12], \"kind\": \"wall\"},\n";
    s += " {\"a\": [120, 12], \"b\": [120, 0], \"kind\": \"wall\"},\n";
    s += " {\"a\": [200, 0], \"b\": [260, 0], \"safe\": true},\n";
    s += " {\"a\": [200, 0], \"b\": [200, 12], \"kind\": \"wall\"},\n";
    s += " {\"a\": [260, 12], \"b\": [260, 0], \"kind\": \"wall\"}],\n";
    s += " \"barriers\": [{\"id\": \"stair_gate\", \"a\": [80, 0], \"b\": [80, 4]}]},\n";
    s += "\"strike\": {\"points\": [], \"lamps\": [], \"living\": [], \"start\": [2, 0]},\n";
    s += "\"lab\": {\"strip\": {\"start\": [2, 0], \"camera_x\": [8, 112]";
    if (!o.gate.empty()) s += ", \"gate\": " + o.gate;
    s += "}";
    if (o.combat) s += ", \"combat\": true";
    s += "},\n";
    if (!o.updrafts.empty()) s += "\"updrafts\": " + o.updrafts + ",\n";
    s += "\"regions\": [\n";
    s += " {\"id\": \"street\", \"x\": [0, 120], \"camera_x\": [8, 112], \"look\": \"street\", \"entry\": [2, 0]},\n";
    s += " {\"id\": \"dungeon\", \"x\": [200, 260], \"camera_x\": [208, 252], \"look\": \"memory\", \"entry\": [203, 0], "
         "\"door\": [201.5, 0], \"seam\": \"seam_a\"}],\n";
    s += "\"seams\": [\n";
    s += " {\"id\": \"seam_a\", \"at\": [60, 0], \"asset\": \"pk_dio_ege\", \"title\": " + bil("Atolye", "Workshop") +
         ", \"hour_tag\": " + bil("18:47", "18:47") + ", \"memory_title\": " + bil("Iki Bardak", "Two Glasses") +
         ", \"secret\": " + bil("Aralandi", "It parts") + ", \"dungeon\": \"dungeon\"},\n";
    s += " {\"id\": \"seam_b\", \"at\": [64, 0], \"asset\": \"pk_dio_ege\", \"title\": " + bil("Firin", "Bakery") +
         ", \"hour_tag\": " + bil("05:17", "05:17") + ", \"memory_title\": " + bil("Ekmek", "Bread") + ", \"secret\": " +
         bil("Uyandi", "It wakes") + "}],\n";
    s += "\"townsperson\": {\"asset\": \"pk_npc_ege\", \"x\": 57, \"name\": " + bil("Rahmi", "Rahmi") + ", \"before\": [" +
         bil("Bir", "One") + ", " + bil("Iki", "Two") + ", " + bil("Uc", "Three") + "], \"after\": [" + bil("Dort", "Four") + ", " +
         bil("Bes", "Five") + "]},\n";
    if (!o.extra_root.empty()) s += o.extra_root + ",\n";
    s += "\"combat\": {\"seed\": 7,\n";
    if (o.lokum) s += " \"lokum\": {\"at\": [0.8, 0], \"lokum_hour\": \"18:30\"},\n";
    s += " \"ground_lamps\": [{\"id\": \"lamp_a\", \"x\": 4, \"y\": 0, \"lit\": true, \"hour\": \"18:30\"},\n";
    s += "   {\"id\": \"lamp_b\", \"x\": 10, \"y\": 0}, {\"id\": \"lamp_c\", \"x\": 13, \"y\": 0},\n";
    s += "   {\"id\": \"lamp_d\", \"x\": 206, \"y\": 0}],\n";
    if (o.foes) {
        s += " \"foes\": [{\"id\": \"moth_1\", \"kind\": \"moth\", \"at\": [32, 2.2], \"hour\": \"05:17\"},\n";
        s += "   {\"id\": \"beetle_1\", \"kind\": \"beetle\", \"at\": [40, 0], \"patrol\": [37, 43]}],\n";
    }
    s += " \"breakables\": [";
    if (o.crate) s += "{\"id\": \"crate_1\", \"kind\": \"crate\", \"at\": [23, 0], \"loot\": 4}, ";
    s += "{\"id\": \"crack_1\", \"kind\": \"cracked_floor\", \"at\": [70, -0.3]}],\n";
    s += " \"hazards\": [{\"id\": \"spikes_1\", \"min\": [18.5, 0], \"max\": [19.1, 0.3]}],\n";
    s += " \"plates\": [{\"id\": \"plate_1\", \"min\": [76, 0], \"max\": [77, 0.1]}],\n";
    s += " \"geometry\": [{\"id\": \"stair_gate\", \"kind\": \"door\", \"plate\": \"plate_1\"},\n";
    s += "   {\"id\": \"bridge_1\", \"kind\": \"bridge\", \"a\": [82, 2], \"b\": [86, 2], \"plate\": \"plate_1\", \"one_way\": true}],\n";
    s += " \"platforms\": [{\"id\": \"lift_1\", \"a\": [92, 1], \"b\": [94, 1], \"travel\": [0, 2], \"period_steps\": 240}],\n";
    if (o.guardian) {
        s += " \"guardian\": {\"keeper\": \"muhafiz_saatli\", \"x0\": 220, \"x1\": 250, \"enter_x\": 222, \"home\": [240, 0]},\n";
    }
    s += " \"tower_lamp\": \"lamp_c\"}\n";
    s += "}\n";
    return s;
}

bool load_strip(const std::string& text, stdemo::Strip& strip, std::vector<std::string>& messages) {
    stdemo::LabCameraParams cam;
    const bool ok = stdemo::read_probe_feel(text, strip, cam, messages);
    strip.probe = "probe_play_test";
    return ok;
}

// A lab on the tests' strip (the compiled numbers: feel.json's defaults, combat.json's, gear.json's).
bool make_lab(FeelLab& lab, const ProbeOpts& o, std::vector<std::string>* messages = nullptr) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(probe_text(o), strip, m);
    if (messages != nullptr) *messages = m;
    lab.init(strip, st::feel_defaults(), "");
    return ok;
}

// The keys of one step. letters: l r (move), J (jump pressed, held), j (jump held), X (strike pressed), D (down held),
// U (up pressed, held), u (up held), S (the dash), F (focus held), R (the wave), Q (Lokum), G (the forge: U), E (E: the
// lab's hands), M (a screen open), L (back to the last lamp), C (the cap pressed, held), c (the cap held).
LabInput keys(float move, std::string_view letters, bool first) {
    LabInput in;
    in.move = move;
    for (const char c : letters) {
        switch (c) {
            case 'l': in.move = -1.0f; break;
            case 'r': in.move = 1.0f; break;
            case 'J': in.jump_pressed = first; in.jump_held = true; break;
            case 'j': in.jump_held = true; break;
            case 'X': in.strike_pressed = first; in.strike_held = true; break;
            case 'D': in.down = true; break;
            case 'U': in.up_pressed = first; in.up_held = true; break;
            case 'u': in.up_held = true; break;
            case 'S': in.dash_pressed = first; break;
            case 'F': in.focus_held = true; break;
            case 'R': in.wave_pressed = first; break;
            case 'Q': in.lokum_pressed = first; break;
            case 'G': in.forge_pressed = first; break;
            case 'E': in.hands_pressed = first; in.hands_held = true; break;
            case 'M': in.screen = true; break;
            case 'L': in.back_pressed = first; break;
            case 'C': in.cap_pressed = first; in.cap_held = true; break;
            case 'c': in.cap_held = true; break;
            default: break;
        }
    }
    return in;
}

// What the fight said over a run of steps (counted only on the steps it stepped: its events are those steps').
struct Watch {
    std::array<std::int32_t, static_cast<std::size_t>(st::CombatEventKind::Count)> kinds = {};
    std::int32_t frozen = 0;
    std::int32_t held = 0;
    std::int32_t placed = 0;
    std::int32_t woke = 0;
    std::int32_t hits_moth = 0;
    std::int32_t hits_beetle = 0;
    std::int32_t count(st::CombatEventKind k) const { return kinds[static_cast<std::size_t>(k)]; }
};

Watch* g_watch = nullptr;

void step(FeelLab& lab, const LabInput& in) {
    lab.step(in);
    if (g_watch == nullptr) return;
    const stdemo::PlayStepReport& r = lab.play().report();
    if (r.frozen) ++g_watch->frozen;
    if (r.held) ++g_watch->held;
    if (r.woke) ++g_watch->woke;
    if (!r.world_step) return;
    const st::CombatOut& o = lab.play().out();
    for (std::int32_t i = 0; i < o.events.count; ++i) {
        const st::CombatEvent& e = o.events.items[static_cast<std::size_t>(i)];
        ++g_watch->kinds[static_cast<std::size_t>(e.kind)];
        if (e.kind == st::CombatEventKind::Hit && e.target == st::TargetKind::Foe && e.subject >= 0 &&
            e.subject < lab.play().world().foe_count) {
            const st::FoeKind k = lab.play().world().foes[static_cast<std::size_t>(e.subject)].kind;
            if (k == st::FoeKind::Moth) ++g_watch->hits_moth;
            if (k == st::FoeKind::Beetle) ++g_watch->hits_beetle;
        }
    }
}

void run(FeelLab& lab, std::int32_t n, float move, std::string_view letters) {
    for (std::int32_t i = 0; i < n; ++i) step(lab, keys(move, letters, i == 0));
}

void wait(FeelLab& lab, std::int32_t n) { run(lab, n, 0.0f, ""); }

// Walks her to x (closed loop on her feet; the keyboard's run far off, the pad's walk near), then lets her stop.
bool walk_to(FeelLab& lab, float x, std::int32_t max_steps = 3000) {
    for (std::int32_t i = 0; i < max_steps; ++i) {
        const float dx = x - lab.body().pos.x;
        if (std::fabs(dx) < 0.04f) {
            wait(lab, 8);
            return std::fabs(x - lab.body().pos.x) < 0.12f;
        }
        const float m = std::fabs(dx) > 0.8f ? 1.0f : 0.3f;
        step(lab, keys(dx > 0.0f ? m : -m, "", false));
    }
    return false;
}

// Faces her toward +1 / -1 (one walk step that way, then stands).
void face(FeelLab& lab, std::int32_t dir) {
    if (lab.body().facing == dir) return;
    step(lab, keys(static_cast<float>(dir) * 0.3f, "", false));
    wait(lab, 6);
}

// A strike now and the rest of its swing.
void strike(FeelLab& lab, std::string_view extra = "") {
    run(lab, 1, 0.0f, std::string("X") + std::string(extra));
    wait(lab, 30);
}

std::int32_t lamp_index(const FeelLab& lab, std::string_view id) {
    for (std::size_t i = 0; i < lab.world().lamps.size(); ++i) {
        if (lab.world().lamps[i].id == id) return static_cast<std::int32_t>(i);
    }
    return -1;
}

const st::StrikeLamp& lamp(const FeelLab& lab, std::string_view id) {
    return lab.world().lamps[static_cast<std::size_t>(lamp_index(lab, id))];
}

// Copies 18:30 from lamp_a onto the pole, then lights the lamp at target_x (standing 1.2 m before it, facing it).
void light(FeelLab& lab, float target_x) {
    walk_to(lab, 2.8f);
    face(lab, 1);
    strike(lab);
    walk_to(lab, target_x - 1.2f);
    face(lab, 1);
    strike(lab);
}

// Into the spikes (x 18.5 - 19.1) from the west until a blow lands (a hurt, or Lokum's golden shell stopping one), then
// back west of them; then her invulnerability runs out. False: no blow came.
bool hurt_once(FeelLab& lab) {
    walk_to(lab, 17.0f);
    const std::int32_t flames = lab.play().her().flames;
    bool hurt = false;
    for (std::int32_t i = 0; i < 300 && !hurt; ++i) {
        step(lab, keys(1.0f, "", false));
        hurt = lab.play().her().flames != flames || lab.play().her().invulnerable_left > 0 || lab.play().her().act == st::HerAct::LightOut;
    }
    if (lab.play().her().act == st::HerAct::LightOut) return true;
    walk_to(lab, 16.0f);
    wait(lab, 130);
    return hurt;
}

// =================================================================================================
// Tests
// =================================================================================================

// Item 1: with the switch off nothing of the fight runs: the lab on the default strip never begins it, the
// integration's keys are dropped (the body moves exactly as without them) and a record stays format 4.
void test_off_nothing_runs(Suite& s) {
    FeelLab a;
    FeelLab b;
    a.init(stdemo::default_strip(), st::feel_defaults(), "");
    b.init(stdemo::default_strip(), st::feel_defaults(), "");
    s.expect(!a.play().begun() && !a.combat(), "the default strip: the switch off, the fight never begun");
    stdemo::FeelRecorder rec;
    b.set_recorder(&rec, false);
    rec.begin(b, "script");
    for (std::int32_t i = 0; i < 400; ++i) {
        LabInput plain = keys(i < 200 ? 1.0f : 0.0f, i % 50 == 0 ? "X" : "", true);
        LabInput more = plain;
        more.focus_held = true;
        more.wave_pressed = i % 7 == 0;
        more.lokum_pressed = i % 11 == 0;
        more.forge_pressed = i % 13 == 0;
        more.screen = i % 3 == 0;
        more.back_pressed = i % 17 == 0;
        a.step(plain);
        b.step(more);
    }
    b.set_recorder(nullptr, false);
    s.expect(stdemo::lab_exact_digest(a) == stdemo::lab_exact_digest(b) && stdemo::lab_digest(a) == stdemo::lab_digest(b),
             "the integration's keys change nothing with the switch off");
    s.expect(!b.play().begun(), "... and the fight was never begun");
    const std::string text = rec.text(stdemo::lab_digest(b));
    s.expect(text.find("sunturn_feel_replay 4") != std::string::npos && text.find("\nprobe ") == std::string::npos,
             "a session with the switch off is recorded in format 4 with no probe line");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err), "it parses (" + err.message + ")");
    bool letters = false;
    for (const stdemo::FeelRun& run_ : r.runs) {
        letters = letters || run_.in.focus_held || run_.in.wave_pressed || run_.in.lokum_pressed || run_.in.forge_pressed ||
                  run_.in.screen || run_.in.back_pressed;
    }
    s.expect(!letters, "... and holds none of the integration's letters");
}

// Item 2: the probe's play data reads cleanly, every part where it belongs.
void test_data_reads(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(probe_text(ProbeOpts{}), strip, m);
    s.expect(ok && m.empty(), "the tests' probe reads cleanly" + (m.empty() ? std::string() : ": " + m[0]));
    const stdemo::PlayChapter& c = strip.play;
    s.expect(strip.combat && c.present && c.chapter == 1 && c.seed == 7u, "the switch, the block, the chapter and the seed");
    s.expect(c.regions.size() == 2u && c.regions[1].id == "dungeon" && c.regions[1].has_door && c.regions[1].seam == "seam_a" &&
                 c.regions[1].entry_checkpoint && !c.regions[0].entry_checkpoint,
             "two regions: the street and its dungeon (entered through seam_a, its entry a checkpoint)");
    s.expect(c.seams.size() == 2u && c.seams[0].dungeon == "dungeon" && c.seams[1].dungeon.empty() && c.seams[0].title.tr == "Atolye" &&
                 c.seams[0].title.en == "Workshop",
             "two seam houses (one opens the dungeon, the other its small memory room), both languages");
    s.expect(c.townsperson.present && c.townsperson.x == 57.0f && c.townsperson.before.size() == 3u && c.townsperson.after.size() == 2u &&
                 c.townsperson.talk_range == 2.2f,
             "the townsperson: where, three lines before, two after, talk range 2.2 m");
    s.expect(c.has_lokum && c.lokum_at.x == 0.8f && c.lokum_hour == 18 * 60 + 30, "Lokum's start and his hour (18:30)");
    s.expect(c.layout.foes.size() == 2u && c.layout.breakables.size() == 2u && c.layout.hazards.size() == 1u && c.arenas.size() == 1u &&
                 c.arenas[0].keeper == "muhafiz_saatli",
             "foes, breakables, the hazard and the guardian's arena");
    s.expect(c.plates.size() == 1u && c.geometry.size() == 3u && c.geometry[0].named && c.geometry[2].kind == stdemo::PlayGeometryKind::Platform,
             "a plate, a door taking over a named barrier, a bridge, a platform");
    s.expect(st::collision_named(strip.collision, "stair_gate") >= 0, "REWORK 15.25: the barrier's id survived the parser");
    s.expect(lamp_index(FeelLab(), "x") < 0 && strip.world.lamps.size() == 4u && strip.world.points.size() == 4u &&
                 strip.world.lamps[0].lit && strip.world.lamps[0].hour_min == 18 * 60 + 30 &&
                 std::fabs(strip.world.points[0].at.y - 0.45f) < 1.0e-6f,
             "ground lamps join the strike world (a port 0.45 m up)");
    s.expect(c.tower_lamp == "lamp_c", "the end lamp");
    stdemo::Strip again;
    load_strip(probe_text(ProbeOpts{}), again, m);
    s.expect(again.probe_hash == strip.probe_hash && strip.probe_hash != 0u, "the strip's hash is stable");
    ProbeOpts moved;
    moved.extra_root = "\"about_tests\": 1";
    stdemo::Strip other;
    load_strip(probe_text(moved), other, m);
    s.expect(other.probe_hash == strip.probe_hash, "a member the lab does not read leaves the hash");
    ProbeOpts no_crate;
    no_crate.crate = false;
    load_strip(probe_text(no_crate), other, m);
    s.expect(other.probe_hash != strip.probe_hash, "a changed layout changes the hash");
}

// Item 2: what the loader refuses (each alone, everything else as above).
void test_data_refused(Suite& s) {
    struct Bad {
        const char* what;
        const char* from;
        const char* to;
    };
    const Bad bad[] = {
        {"an unknown key in the combat block", "\"tower_lamp\": \"lamp_c\"", "\"tower_lamp\": \"lamp_c\", \"towr\": 1"},
        {"overlapping regions", "\"x\": [200, 260]", "\"x\": [110, 260]"},
        {"a door naming a missing plate", "\"plate\": \"plate_1\"}", "\"plate\": \"plate_9\"}"},
        {"a foe in no region", "\"at\": [40, 0]", "\"at\": [150, 0]"},
        {"an unknown guardian", "muhafiz_saatli", "muhafiz_yok"},
        {"a seam opening a missing region", "\"dungeon\": \"dungeon\"}", "\"dungeon\": \"cellar\"}"},
        {"an end lamp naming no lamp", "\"tower_lamp\": \"lamp_c\"", "\"tower_lamp\": \"lamp_z\""},
        {"a line in one language", "[\"Bir\", \"One\"]", "[\"Bir\"]"},
        {"a lit ground lamp with no hour", "\"lit\": true, \"hour\": \"18:30\"", "\"lit\": true"},
        {"a platform with no period", "\"period_steps\": 240", "\"period_steps\": 1"},
        {"a door with no shape naming no segment", "{\"id\": \"stair_gate\", \"kind\": \"door\"", "{\"id\": \"no_gate\", \"kind\": \"door\""},
    };
    for (const Bad& b : bad) {
        std::string text = probe_text(ProbeOpts{});
        const std::size_t at = text.find(b.from);
        if (at == std::string::npos) {
            s.expect(false, std::string("the probe holds '") + b.from + "'");
            continue;
        }
        text.replace(at, std::strlen(b.from), b.to);
        stdemo::Strip strip;
        std::vector<std::string> m;
        s.expect(!load_strip(text, strip, m) && !m.empty(), std::string(b.what) + " is refused");
    }
    ProbeOpts up;
    up.updrafts = "[{\"x0\": 5, \"x1\": 3, \"top_y\": 2, \"up_speed\": 1, \"accel\": 30}]";
    stdemo::Strip strip;
    std::vector<std::string> m;
    s.expect(!load_strip(probe_text(up), strip, m), "an updraft with x1 under x0 is refused");
}

// Item 2: the two seam houses and the townsperson of each chapter are data now; they equal the shell's C++ tables
// (Shell/SunturnProbeDemo.cpp SetupFeelDioramas, Shell/SunturnProbeNpcs.cpp NpcDefs) until engineer C switches to them.
void test_chapters_seams_and_townspeople(Suite& s) {
    if (g_data_dir.empty()) {
        s.expect(false, "--data is needed");
        return;
    }
    struct Want {
        const char* file;
        float seam_x[2];
        float bridge_x0[2];
        const char* asset;
        float npc_x;
        const char* npc_asset;
    };
    const Want want[5] = {
        {"probe_feel.json", {55.4f, 94.0f}, {49.8f, 97.6f}, "pk_dio_ege", 61.6f, "pk_npc_ege"},
        {"probe_chapter2.json", {43.2f, 92.4f}, {46.6f, 95.6f}, "pk_dio_kap", 52.6f, "pk_npc_kap"},
        {"probe_chapter3.json", {43.8f, 92.2f}, {46.8f, 95.6f}, "pk_dio_jpn", 55.4f, "pk_npc_jpn"},
        {"probe_chapter4.json", {43.6f, 92.2f}, {46.8f, 95.6f}, "pk_dio_prg", 55.0f, "pk_npc_prg"},
        {"probe_chapter5.json", {43.6f, 92.2f}, {46.8f, 95.6f}, "pk_dio_kzy", 55.0f, "pk_npc_kzy"},
    };
    for (const Want& w : want) {
        std::string text;
        if (!read_file(g_data_dir + "/" + w.file, text)) {
            s.expect(false, std::string(w.file) + " reads");
            continue;
        }
        stdemo::Strip strip;
        std::vector<std::string> m;
        stdemo::LabCameraParams cam;
        const bool ok = stdemo::read_probe_feel(text, strip, cam, m);
        s.expect(ok && m.empty(), std::string(w.file) + " reads cleanly" + (m.empty() ? std::string() : ": " + m[0]));
        if (std::string(w.file) == "probe_feel.json") {
            // the content pass (2026-12-01) rebuilt chapter I (tools/levels): its houses and its townsperson moved along
            // the new length and its fight is on; what they are is checked here, where they are by test_chapters.cpp
            const stdemo::PlayChapter& c1 = strip.play;
            s.expect(strip.combat && c1.seams.size() == 2u && c1.seams[0].asset == w.asset && c1.seams[1].asset == w.asset &&
                         !c1.seams[0].dungeon.empty() && c1.seams[1].dungeon.empty() && c1.townsperson.present &&
                         c1.townsperson.asset == w.npc_asset && c1.townsperson.before.size() == 3u && c1.townsperson.after.size() == 2u,
                     "probe_feel.json: chapter I as the content pass built it (a combat chapter; house 0 opens its dungeon)");
            continue;
        }
        if (std::string(w.file) == "probe_chapter2.json" || std::string(w.file) == "probe_chapter3.json" ||
            std::string(w.file) == "probe_chapter4.json" || std::string(w.file) == "probe_chapter5.json") {
            // the content pass's stage 2a (2026-12-01) rebuilt chapters II and III the same way, and stage 2b (2026-12-02)
            // chapters IV and V: what their houses and townsperson are is checked here, where they stand by
            // test_chapters.cpp; one of the two houses opens the chapter's memory dungeon (II: house 0, Hidir's Balloon
            // Room; III: house 1, Shokei's Bell Room; IV: house 1, the Clockmaker's House; V: house 1, Signe's Lens Room)
            const stdemo::PlayChapter& cn = strip.play;
            const bool one = cn.seams.size() == 2u && cn.seams[0].dungeon.empty() != cn.seams[1].dungeon.empty();
            s.expect(strip.combat && one && cn.seams[0].asset == w.asset && cn.seams[1].asset == w.asset && cn.townsperson.present &&
                         cn.townsperson.asset == w.npc_asset && cn.townsperson.before.size() == 3u && cn.townsperson.after.size() == 2u &&
                         cn.townsperson.z == 0.85f && cn.townsperson.talk_range == 2.2f,
                     std::string(w.file) + ": as the content pass built it (a combat chapter; one house opens its dungeon)");
            continue;
        }
        const stdemo::PlayChapter& c = strip.play;
        s.expect(!strip.combat, std::string(w.file) + ": not a combat chapter yet (the content pass switches it on)");
        s.expect(c.seams.size() == 2u, std::string(w.file) + ": two seam houses");
        for (std::size_t i = 0; i < c.seams.size() && i < 2u; ++i) {
            const stdemo::PlaySeam& sm = c.seams[i];
            s.expect(sm.at.x == w.seam_x[i] && sm.bridge_x0 == w.bridge_x0[i] && sm.asset == w.asset && !sm.title.tr.empty() &&
                         !sm.title.en.empty() && !sm.secret.tr.empty() && !sm.secret.en.empty() && sm.dungeon.empty(),
                     std::string(w.file) + ": seam " + st::fmt_int(static_cast<std::int64_t>(i)) + " as the shell's table");
        }
        s.expect(c.townsperson.present && c.townsperson.x == w.npc_x && c.townsperson.asset == w.npc_asset &&
                     c.townsperson.before.size() == 3u && c.townsperson.after.size() == 2u && c.townsperson.z == 0.85f &&
                     c.townsperson.talk_range == 2.2f,
                 std::string(w.file) + ": the townsperson as the shell's table");
    }
}

// Item 2: the gate (the portal) is data or the street's east end - the old x < 160 m search went.
void test_gate_without_limit(Suite& s) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    std::string text = probe_text(ProbeOpts{});
    // the street runs to x 175 (a 150 - 180 m chapter)
    const std::string street = "{\"a\": [71, 0], \"b\": [120, 0], \"safe\": true}";
    text.replace(text.find(street), street.size(), "{\"a\": [71, 0], \"b\": [175, 0], \"safe\": true}");
    const std::string region = "\"x\": [0, 120]";
    text.replace(text.find(region), region.size(), "\"x\": [0, 180]");
    s.expect(load_strip(text, strip, m), "a 175 m street reads" + (m.empty() ? std::string() : ": " + m[0]));
    st::Vec2 g;
    s.expect(stdemo::play_gate_point(strip.play, strip.collision, g) && std::fabs(g.x - 174.15f) < 1.0e-4f && g.y == 0.0f,
             "its gate stands at the street's east end less 0.85 m (174.15; the old search stopped short of 160): " + f3(g.x));
    ProbeOpts given;
    given.gate = "[150.5, 0.5]";
    load_strip(probe_text(given), strip, m);
    s.expect(stdemo::play_gate_point(strip.play, strip.collision, g) && g.x == 150.5f && g.y == 0.5f, "lab.strip.gate is the gate when given");
    FeelLab lab;
    make_lab(lab, ProbeOpts{});
    s.expect(lab.gate_point(g) && std::fabs(g.x - 119.15f) < 1.0e-4f, "the lab's gate: the street's end, not the dungeon's (x 260): " + f3(g.x));
}

// Ruling 28: Kapadokya's warm column is chapter data, stepped by the lab (the shell's live one is not needed and is
// ignored where the data has one); its numbers are the shell's (SunturnProbeSeams.cpp).
void test_updraft_is_data(Suite& s) {
    ProbeOpts o;
    o.combat = false;
    o.updrafts = "[{\"x0\": 1.0, \"x1\": 3.5, \"top_y\": 2.9, \"up_speed\": 1.7, \"accel\": 30.0}]";
    FeelLab lab;
    std::vector<std::string> m;
    s.expect(make_lab(lab, o, &m) && m.empty(), "a probe with an updraft reads (no combat)");
    lab.set_updraft(true, 100.0f, 101.0f, 3.0f, 9.0f, 60.0f);   // the shell's live column elsewhere: ignored
    run(lab, 1, 0.0f, "J");
    float top = 0.0f;
    std::int32_t air = 0;
    for (std::int32_t i = 0; i < 360 && air < 300; ++i) {
        run(lab, 1, 0.0f, "j");
        top = st::max_of(top, lab.body().pos.y);
        air += lab.body().phase == st::BodyPhase::Airborne ? 1 : 0;
    }
    ProbeOpts plain_o = o;
    plain_o.updrafts.clear();
    FeelLab plain;
    make_lab(plain, plain_o);
    run(plain, 1, 0.0f, "J");
    std::int32_t plain_air = 0;
    for (std::int32_t i = 0; i < 360; ++i) {
        run(plain, 1, 0.0f, "j");
        plain_air += plain.body().phase == st::BodyPhase::Airborne ? 1 : 0;
    }
    // (v1.0's numbers: 1.7 m/s at 30 m/s^2 against v1.0's fall gravity of 34; the rework's fall is 107 m/s^2, so the column
    // slows her fall and no longer floats her: its numbers are the content pass's to tune - the report says so)
    s.expect(air > plain_air && top >= plain.body().pos.y, "inside the column a jump stays up longer: " + st::fmt_int(air) + " steps in the air, " +
                                                               st::fmt_int(plain_air) + " without it (top " + f3(top) + " m)");
    FeelLab again;
    make_lab(again, o);
    run(again, 1, 0.0f, "J");
    for (std::int32_t i = 0; i < 360; ++i) run(again, 1, 0.0f, "j");
    FeelLab twice;
    make_lab(twice, o);
    run(twice, 1, 0.0f, "J");
    for (std::int32_t i = 0; i < 360; ++i) run(twice, 1, 0.0f, "j");
    s.expect(stdemo::lab_exact_digest(again) == stdemo::lab_exact_digest(twice), "the column steps the same way twice (no live input)");
    std::string text;
    if (!g_data_dir.empty() && read_file(g_data_dir + "/probe_chapter2.json", text)) {
        stdemo::Strip k;
        stdemo::LabCameraParams cam;
        stdemo::read_probe_feel(text, k, cam, m);
        // the content pass (stage 2a) rebuilt chapter II and retuned its column so that it lifts her (5.0 m/s at
        // 180 m/s^2 up to 9.4 m: the gully's crossing needs it; test_chapters.cpp measures the lift); stage 2b's step 3
        // re-sequenced the street (the gully now after Hidir's square) and gave the balloon room its own column (8.4 m)
        s.expect(k.play.updrafts.size() == 2u && k.play.updrafts[0].x0 == 85.3f && k.play.updrafts[0].x1 == 88.5f &&
                     k.play.updrafts[0].top_y == 9.4f && k.play.updrafts[0].up_speed == 5.0f && k.play.updrafts[0].accel == 180.0f &&
                     k.play.updrafts[1].x0 > 300.0f && k.play.updrafts[1].top_y == 8.4f,
                 "Kapadokya's columns are its chapter's data (the gully x 85.3 - 88.5, top 9.4, 5.0 m/s, 180 m/s^2; the balloon room's, top 8.4)");
    }
}

// Item 1, REWORK 15.6: the body's dash is the only dash; the fight reads it (DashView) and never holds her velocity;
// Kor Pelerini's x0.7 goes to the body's cooldown; a press the fight does not allow waits for the recovery.
void test_dash_is_the_body(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    FeelLab lab;
    make_lab(lab, o);
    wait(lab, 10);
    const float x0 = lab.body().pos.x;
    Watch w;
    g_watch = &w;
    run(lab, 1, 0.0f, "S");
    s.expect(lab.body().phase == st::BodyPhase::Dash && std::fabs(lab.body().pos.x - x0 - 0.15f) < 1.0e-4f,
             "the press: the body's dash at once, 18 m/s (0.15 m this step): " + f3(lab.body().pos.x - x0));
    s.expect(lab.play().her().act == st::HerAct::Dash && lab.play().dash().began && lab.play().dash().dir == 1,
             "the fight sees it (her act, the view)");
    float least = 1.0e9f;
    for (std::int32_t i = 0; i < 13; ++i) {
        run(lab, 1, 0.0f, "");
        least = st::min_of(least, std::fabs(lab.body().vel.x));
    }
    s.expect(least == 18.0f && lab.body().phase == st::BodyPhase::Dash, "the body keeps its own 18 m/s through the dash");
    wait(lab, 4);
    g_watch = nullptr;
    s.expect(w.count(st::CombatEventKind::DashBegan) == 1 && w.count(st::CombatEventKind::DashEnded) == 1 &&
                 lab.play().her().act == st::HerAct::Free,
             "one DashBegan, one DashEnded, then free");
    s.expect(std::fabs(lab.body().pos.x - x0 - 2.25f) < 0.06f, "2.25 m: " + f3(lab.body().pos.x - x0));
    // the cooldown: 50 steps from the start (the body's own); Kor Pelerini x0.7 = 35
    FeelLab worn;
    make_lab(worn, o);
    st::Gear g;
    g.charms_owned = st::charm_bit(st::CharmId::EmberCloak);
    g.worn = {static_cast<std::int32_t>(st::CharmId::EmberCloak), -1, -1};
    worn.set_gear(g);
    wait(worn, 10);
    run(worn, 1, 0.0f, "S");
    s.expect(worn.body().dash_cooldown_left == 35, "Kor Pelerini: the body's cooldown 35 steps (50 x 0.7): " +
                                                     st::fmt_int(worn.body().dash_cooldown_left));
    wait(lab, 60);
    run(lab, 1, 0.0f, "S");
    s.expect(lab.body().phase == st::BodyPhase::Dash && lab.body().dash_cooldown_left == 50, "without it 50");
    // a dash pressed in a strike's startup waits (combat_dash_allowed): never in the startup or the active steps, and it
    // comes at the recovery (the press held as the body's buffer would hold it)
    FeelLab held;
    make_lab(held, o);
    wait(held, 10);
    run(held, 1, 0.0f, "X");
    wait(held, 3);
    run(held, 1, 0.0f, "S");   // in the startup (the dash's buffer, 8 steps, reaches the recovery)
    std::int32_t dashed_at = -1;
    bool early = false;
    for (std::int32_t i = 0; i < 40 && dashed_at < 0; ++i) {
        const st::LaleCombat before = held.play().her();
        run(held, 1, 0.0f, "");
        if (held.body().phase == st::BodyPhase::Dash) {
            dashed_at = i;
            early = before.act == st::HerAct::Strike && before.act_steps < before.move_t.startup + before.move_t.active;
        }
    }
    s.expect(dashed_at >= 0 && !early, "the press held through the startup and the active steps dashes at the recovery (step " +
                                           st::fmt_int(dashed_at) + ")");
}

// Item 3 (REWORK 7, ruling 15): only an unlit-to-lit lamp saves the checkpoint; each lamp gives its +2 flames once a
// life (a lamp put out and lit again saves the checkpoint again and heals no more).
void test_checkpoint_heals_once(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    Watch w;
    g_watch = &w;
    walk_to(lab, 2.8f);
    face(lab, 1);
    strike(lab);
    s.expect(lab.strike().pole.lit && lab.strike().pole.hour_min == 18 * 60 + 30, "the pole copies lamp_a's 18:30");
    s.expect(w.count(st::CombatEventKind::Checkpoint) == 0, "a lamp burning already saves nothing");
    walk_to(lab, 8.8f);
    face(lab, 1);
    strike(lab);
    const std::int32_t b = lamp_index(lab, "lamp_b");
    s.expect(lamp(lab, "lamp_b").lit && lab.play().her().checkpoint_lamp == b && w.count(st::CombatEventKind::Checkpoint) == 1,
             "lamp_b lit: the checkpoint");
    s.expect(lab.play().gear().chapters[0].checkpoint == "lamp_b", "... kept for the progress file (chapter I)");
    // hurt twice at the spikes (5 -> 3)
    hurt_once(lab);
    hurt_once(lab);
    s.expect(lab.play().her().flames == 3, "two hurts at the spikes: 3 flames (" + st::fmt_int(lab.play().her().flames) + ")");
    walk_to(lab, 11.8f);
    face(lab, 1);
    strike(lab);
    const std::int32_t c = lamp_index(lab, "lamp_c");
    s.expect(lamp(lab, "lamp_c").lit && lab.play().her().checkpoint_lamp == c && lab.play().her().flames == 5 &&
                 w.count(st::CombatEventKind::LampHealed) == 2,
             "lamp_c lit: the checkpoint again, +2 flames (3 -> 5)");
    // once a life: hurt again, put it out, light it again
    hurt_once(lab);
    s.expect(lab.play().her().flames == 4, "hurt again: 4 flames (" + st::fmt_int(lab.play().her().flames) + ")");
    walk_to(lab, 12.0f);
    run(lab, 1, 0.0f, "C");
    run(lab, 90, 0.0f, "c");
    wait(lab, 4);
    s.expect(!lamp(lab, "lamp_c").lit && lab.strike().pole.lit, "the cap held at lamp_c puts it out (her pole still burns)");
    walk_to(lab, 11.8f);
    face(lab, 1);
    strike(lab);
    g_watch = nullptr;
    s.expect(lamp(lab, "lamp_c").lit && w.count(st::CombatEventKind::Checkpoint) == 3 && w.count(st::CombatEventKind::LampHealed) == 2 &&
                 lab.play().her().flames == 4,
             "lit again: a checkpoint again, no second heal (4 flames)");
}

// Item 3 (REWORK 5.1, rulings 15 and 34): her light goes out; she wakes at the checkpoint lamp's foot without the world
// being laid out again (lamps keep their flames, nothing she owns is lost, the foes are back where they began); the step
// is the monotonic kindle clock (R1.4: a lamp lit after her wake is younger than one lit before).
void test_death_and_wake(Suite& s) {
    ProbeOpts o;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    Watch w;
    g_watch = &w;
    light(lab, 10.0f);
    walk_to(lab, 11.8f);
    face(lab, 1);
    strike(lab);
    const std::uint32_t c_kindled = lamp(lab, "lamp_c").kindled;
    st::Gear g = lab.play().gear();
    g.wallet.sparks = 33;
    lab.set_gear(g);
    const st::Vec2 moth_home = lab.play().world().foes[0].home;
    // into the spikes until her light goes out (Lokum's golden shell stops one blow on the way)
    std::int32_t blows = 0;
    while (blows < 10 && lab.play().her().act != st::HerAct::LightOut && hurt_once(lab)) ++blows;
    s.expect(lab.play().her().act == st::HerAct::LightOut && w.count(st::CombatEventKind::GoldenShell) == 1,
             "her light goes out at the spikes (" + st::fmt_int(blows) + " blows, one stopped by Lokum's golden shell)");
    const std::uint32_t step_before = lab.body().step;
    // ruling 23: a screen open does not hold her wake (the fade is the fight's own curtain)
    std::int32_t woke_after = -1;
    for (std::int32_t i = 0; i < 200 && woke_after < 0; ++i) {
        run(lab, 1, 0.0f, i < 100 ? "M" : "");
        if (lab.play().report().woke) woke_after = i;
    }
    g_watch = nullptr;
    s.expect(woke_after >= 0 && woke_after <= 140, "she wakes after the kneel and the fade (" + st::fmt_int(woke_after) + " steps), a screen open or not");
    s.expect(std::fabs(lab.body().pos.x - 13.0f) < 0.01f && lab.body().pos.y == 0.0f, "at lamp_c's foot (x " + f3(lab.body().pos.x) + ")");
    s.expect(lab.play().her().flames == lab.play().her().max_flames && lab.play().her().act == st::HerAct::Free, "her vessel full, free");
    s.expect(lamp(lab, "lamp_b").lit && lamp(lab, "lamp_c").lit && lab.play().gear().wallet.sparks == 33,
             "the lamps keep their flames, the sparks are hers");
    s.expect(lab.play().world().foes[0].pos.x == moth_home.x && lab.play().world().foes[0].pos.y == moth_home.y, "the moth is back home");
    s.expect(lab.body().step >= step_before, "the body's step runs on through her wake (the kindle clock)");
    s.expect(!lab.breath().alive, "her breath ended");
    // R1.4: put lamp_b out and light it again: younger than lamp_c (lit before her wake)
    walk_to(lab, 11.0f);
    run(lab, 1, 0.0f, "C");
    run(lab, 90, 0.0f, "c");
    wait(lab, 4);
    s.expect(!lamp(lab, "lamp_b").lit, "lamp_b put out");
    walk_to(lab, 8.8f);
    face(lab, 1);
    strike(lab);
    s.expect(lamp(lab, "lamp_b").lit && lamp(lab, "lamp_b").kindled > c_kindled,
             "lamp_b lit after her wake is younger than lamp_c lit before it (" + st::fmt_int(lamp(lab, "lamp_b").kindled) + " > " +
                 st::fmt_int(c_kindled) + ")");
}

// Item 3: "Son fenere don" (the pause screen's back to the last lamp): she is placed at the checkpoint, the world as it is.
void test_back_to_the_lamp(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    light(lab, 10.0f);
    walk_to(lab, 16.5f);
    run(lab, 1, 0.0f, "L");
    s.expect(lab.play().report().back && std::fabs(lab.body().pos.x - 10.0f) < 0.01f, "placed at lamp_b's foot (x " + f3(lab.body().pos.x) + ")");
    s.expect(lamp(lab, "lamp_b").lit && lab.play().her().flames == 5, "nothing else changed");
}

// The ruling 11 breath: a pogo bounce (airborne) links the breath; the same crate again in one breath is a repeat; a
// grounded hit never links. Ruling 12: the pogo's hit-stop holds the lab.
void test_breath_and_hitstop(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    FeelLab lab;
    make_lab(lab, o);
    walk_to(lab, 23.0f);
    Watch w;
    g_watch = &w;
    run(lab, 1, 0.0f, "J");
    auto pogo = [&lab]() {
        for (std::int32_t i = 0; i < 160; ++i) {
            if (lab.body().phase == st::BodyPhase::Airborne && lab.body().vel.y < 0.0f && lab.body().pos.y < 1.7f) break;
            run(lab, 1, 0.0f, "j");
        }
        run(lab, 1, 0.0f, "DX");
        for (std::int32_t i = 0; i < 40; ++i) run(lab, 1, 0.0f, "D");
    };
    pogo();
    s.expect(w.count(st::CombatEventKind::Bounced) == 1, "the pogo bounces off the crate");
    s.expect(lab.breath().links == 1, "... and links the breath (links " + st::fmt_int(lab.breath().links) + ")");
    s.expect(w.frozen >= 4, "the pogo's hit-stop holds the lab (" + st::fmt_int(w.frozen) + " frozen steps)");
    pogo();
    g_watch = nullptr;
    s.expect(w.count(st::CombatEventKind::Bounced) == 2 && lab.breath().links == 1, "the crate again in the same breath: a repeat, no link");
    s.expect(w.count(st::CombatEventKind::BreakableBroken) == 1, "two pogo hits break the crate");
    FeelLab ground;
    make_lab(ground, o);
    walk_to(ground, 21.9f);
    face(ground, 1);
    Watch gw;
    g_watch = &gw;
    strike(ground);
    g_watch = nullptr;
    s.expect(gw.count(st::CombatEventKind::Hit) >= 1 && ground.breath().links == 0, "a grounded hit on the crate links nothing");
}

// Item 4 (REWORK 15.25): the geometry table - a plate held by Lokum collapses its door (a barrier named in the collision)
// and raises its bridge, never erasing a segment; a cracked floor goes when the slam breaks it; a platform moves its ends
// and sets its velocity each step.
void test_geometry(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    const std::int32_t door = lab.play().geometry_index("stair_gate");
    const std::int32_t bridge = lab.play().geometry_index("bridge_1");
    const std::int32_t lift = lab.play().geometry_index("lift_1");
    const std::int32_t crack = lab.play().geometry_index("floor.crack_1");
    s.expect(door >= 0 && bridge >= 0 && lift >= 0 && crack >= 0, "every changing segment has its row");
    if (door < 0 || bridge < 0 || lift < 0 || crack < 0) return;
    const std::int32_t door_seg = lab.play().geometry(door).segment;
    const std::size_t segments = lab.strip().collision.segments.size();
    s.expect(door_seg == st::collision_named(lab.strip().collision, "stair_gate"), "the door is the barrier the data named");
    auto seg = [&lab](std::int32_t row) { return lab.strip().collision.segments[static_cast<std::size_t>(lab.play().geometry(row).segment)]; };
    s.expect(st::collision_segment_usable(seg(door)) && !st::collision_segment_usable(seg(bridge)), "at the start: the door shut, no bridge");
    // the platform: 60 world steps up (k = 0.5): y 2, 2 m/s up
    for (std::int32_t i = 0; i < 60; ++i) wait(lab, 1);
    const st::CollisionSegment l = seg(lift);
    s.expect(lab.play().world_steps() == 60u && l.a.y == 2.0f && l.b.y == 2.0f && l.a.x == 92.0f && std::fabs(l.velocity.y - 2.0f) < 1.0e-4f,
             "the lift after 60 steps: y " + f3(l.a.y) + ", " + f3(l.velocity.y) + " m/s");
    // Lokum's shell onto the plate
    walk_to(lab, 73.5f);
    wait(lab, 900);
    const float lokum_x = lab.play().lokum().feet.x;
    s.expect(lab.play().lokum_on() && lokum_x < 73.5f && lokum_x > 61.5f, "Lokum caught up behind her (x " + f3(lokum_x) + ")");
    face(lab, 1);
    run(lab, 1, 0.0f, "Q");
    wait(lab, 200);
    s.expect(lab.play().lokum().mode == st::LokumMode::OnPlate, "his shell stops on the plate (" +
                                                                    std::string(st::lokum_mode_name(lab.play().lokum().mode)) + ")");
    s.expect(!st::collision_segment_usable(seg(door)) && st::collision_segment_usable(seg(bridge)) &&
                 lab.strip().collision.segments.size() == segments && lab.play().geometry(door).segment == door_seg,
             "held: the door collapsed (never erased: the same index, as many segments), the bridge there");
    walk_to(lab, 83.0f);
    s.expect(lab.body().pos.x > 80.5f, "she walks through the open door (x " + f3(lab.body().pos.x) + ")");
    run(lab, 1, 0.0f, "Q");
    wait(lab, 60);
    s.expect(st::collision_segment_usable(seg(door)) && !st::collision_segment_usable(seg(bridge)), "called back: the door shut, the bridge gone");
    // the slam breaks the cracked floor (Gunes Cakilmasi)
    FeelLab slam;
    make_lab(slam, o);
    st::Gear g;
    g.abilities = st::ability_bit(st::AbilityId::SunSlam);
    slam.set_gear(g);
    walk_to(slam, 70.0f);
    run(slam, 1, 0.0f, "J");
    run(slam, 30, 0.0f, "j");
    run(slam, 1, 0.0f, "DJ");
    run(slam, 60, 0.0f, "D");
    wait(slam, 60);
    s.expect(!slam.play().geometry(crack).there && !st::collision_segment_usable(slam.strip().collision.segments[static_cast<std::size_t>(
                                                         slam.play().geometry(crack).segment)]),
             "the slam broke the cracked floor: its segment collapsed");
    s.expect(slam.body().pos.y < -2.9f, "she fell into the pit under it (y " + f3(slam.body().pos.y) + ")");
}

// Item 2 (REWORK 10): E has one meaning, nearest first - the townsperson talks, a seam house with a dungeon is entered (she
// stands at its entry, the region's own world and camera), its door leads back; the other house is its small memory room.
void test_interact_and_regions(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    walk_to(lab, 57.8f);
    s.expect(lab.play().interact_now(lab.body(), nullptr) == stdemo::PlayInteract::Talk, "at the townsperson: talk");
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().report().talk && !lab.play().report().room && std::fabs(lab.body().pos.x - 57.8f) < 0.05f,
             "E talks (the shell's screen), nothing else");
    walk_to(lab, 59.2f);
    std::int32_t subject = -1;
    s.expect(lab.play().interact_now(lab.body(), &subject) == stdemo::PlayInteract::Enter && subject == 0,
             "nearer the house than the townsperson: the house (one E, one meaning)");
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().region() == 1 && std::fabs(lab.body().pos.x - 203.0f) < 0.01f && lab.play().report().region_to == 1,
             "E enters the dungeon: at its entry (x " + f3(lab.body().pos.x) + ")");
    s.expect(lab.play().camera_x_lo(8.0f) == 208.0f && lab.play().camera_x_hi(112.0f) == 252.0f && lab.play().region_def(1).look == "memory",
             "its camera clamp and look");
    s.expect(lab.play().her().checkpoint_feet.x == lab.body().pos.x, "its entry is her checkpoint (10: dying there wakes her at it)");
    walk_to(lab, 201.9f);
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().region() == 0 && std::fabs(lab.body().pos.x - 60.0f) < 0.01f, "its door leads back to the house (x " +
                                                                                         f3(lab.body().pos.x) + ")");
    walk_to(lab, 63.7f);
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().report().room && lab.play().report().room_seam == 1 && lab.play().region() == 0,
             "the other house: its small memory room (the shell's), she stays");
    // the dungeon's guardian: its gates rise (real geometry) when she passes the arena's entry
    walk_to(lab, 59.4f);
    run(lab, 1, 0.0f, "E");
    walk_to(lab, 224.0f);
    wait(lab, 4);
    const std::int32_t g0 = lab.play().geometry_index("gate.1.0");
    const std::int32_t g1 = lab.play().geometry_index("gate.1.1");
    s.expect(g0 >= 0 && g1 >= 0 && lab.play().geometry(g0).there && lab.play().geometry(g1).there,
             "the guardian's fight: both gates up");
    if (g0 >= 0) {
        const st::CollisionSegment& gs = lab.strip().collision.segments[static_cast<std::size_t>(lab.play().geometry(g0).segment)];
        s.expect(gs.a.x == 220.0f && gs.b.x == 220.0f && std::fabs(gs.b.y - gs.a.y - 4.5f) < 1.0e-4f, "a 4.5 m wall at x 220");
    }
    s.expect(st::keeper_fight_on(lab.play().world().keeper) && lab.play().region_state(0).world.keeper.def < 0, "the dungeon's own world holds it");
}

// Engineer C (the shell): a frame runs one to four steps and play().report() is only the last one's: an E pressed in a
// frame of two steps acts on the first, and the frame's report still says what it did (the shell opens the talk from it);
// the frame's fight events are the steps' own, in order (two labs, one stepped step by step, one frame by frame).
void test_frame_report(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    FeelLab lab;
    make_lab(lab, o);
    walk_to(lab, 57.8f);
    const stdemo::LabFrameKeys no_keys;
    lab.update(2.0f / 120.0f, keys(0.0f, "E", true), no_keys);
    s.expect(!lab.play().report().talk && lab.play_frame_report().talk,
             "E in a frame of two steps: the last step's report no longer says it, the frame's does (the talk opens)");
    lab.update(2.0f / 120.0f, keys(0.0f, "", false), no_keys);
    s.expect(!lab.play_frame_report().talk, "the next frame begins afresh");
    // the fight's events over frames: a lab stepped one step at a time and one stepped four steps a frame
    ProbeOpts f;
    FeelLab a;
    FeelLab b;
    make_lab(a, f);
    make_lab(b, f);
    walk_to(a, 26.0f);
    walk_to(b, 26.0f);
    std::int32_t frames = 0;
    std::int32_t equal = 0;
    std::int32_t events = 0;
    for (std::int32_t frame = 0; frame < 150; ++frame) {
        const LabInput in = keys(frame % 10 == 0 ? 0.6f : 0.0f, (frame % 4 == 1) ? "X" : "", true);
        st::CombatEvents mine;
        for (std::int32_t k = 0; k < 4; ++k) {
            LabInput si = in;
            si.strike_pressed = in.strike_pressed && k == 0;
            a.step(si);
            if (a.play().report().world_step) {
                for (std::int32_t i = 0; i < a.play().out().events.count; ++i) mine.push(a.play().out().events.items[static_cast<std::size_t>(i)]);
            }
        }
        b.update(4.0f / 120.0f, in, no_keys);
        const st::CombatEvents& theirs = b.play_frame_events();
        bool same = theirs.count == mine.count;
        for (std::int32_t i = 0; same && i < mine.count; ++i) {
            const st::CombatEvent& x = mine.items[static_cast<std::size_t>(i)];
            const st::CombatEvent& y = theirs.items[static_cast<std::size_t>(i)];
            same = x.kind == y.kind && x.step == y.step && x.subject == y.subject;
        }
        ++frames;
        equal += same ? 1 : 0;
        events += mine.count;
    }
    s.expect(frames == equal && events > 0, "the frame's fight events are its four steps' own, in order (" + st::fmt_int(equal) + " / " +
                                                st::fmt_int(frames) + " frames, " + st::fmt_int(events) + " events)");
}

// Ruling 23: a screen holds the fight whole (nothing of her, the foes or the clock moves), recorded as M; the forge's page
// (U at a lit lamp) holds it by itself and reads W / S / Enter / Esc from the lab's keys; a purchase changes her numbers.
void test_screen_and_forge(Suite& s) {
    ProbeOpts o;
    FeelLab lab;
    make_lab(lab, o);
    walk_to(lab, 27.0f);
    wait(lab, 120);
    const st::Vec2 moth = lab.play().world().foes[0].pos;
    const st::Vec2 her = lab.body().pos;
    const std::uint32_t ws = lab.play().world_steps();
    const std::uint32_t lab_steps = lab.steps();
    run(lab, 120, 1.0f, "MXJ");
    s.expect(lab.play().world().foes[0].pos.x == moth.x && lab.play().world().foes[0].pos.y == moth.y && lab.body().pos.x == her.x &&
                 lab.body().pos.y == her.y && lab.play().world_steps() == ws && lab.steps() == lab_steps + 120u && lab.frozen(),
             "120 steps behind a screen: nothing moved (her, the moth, the fight's clock), the lab's steps counted");
    run(lab, 60, 0.0f, "");
    s.expect(lab.play().world_steps() > ws, "without it the fight goes on");
    // the forge at lamp_a
    FeelLab f;
    o.foes = false;
    o.crate = false;
    make_lab(f, o);
    st::Gear g;
    g.wallet.sparks = 100;
    f.set_gear(g);
    walk_to(f, 4.6f);
    run(f, 1, 0.0f, "G");
    s.expect(f.play().forge_open() && f.play().forge().place == st::ForgePlace::Lamp && f.play().report().forge_opened,
             "U within 2 m of a lit lamp opens the forge's page");
    const std::uint32_t ws2 = f.play().world_steps();
    run(f, 1, 0.0f, "X");
    s.expect(f.play().gear().levels[0] == 2 && f.play().gear().wallet.sparks == 40 && f.play().mods().staff_damage == 1.4f &&
                 f.play().report().gear_changed,
             "Enter (the strike) buys the staff's second level: 60 sparks, damage 1.4");
    run(f, 1, 0.0f, "D");
    wait(f, 1);
    run(f, 1, 0.0f, "X");
    s.expect(f.play().forge().selected == 1 && f.play().report().forge_action == st::ForgeAction::Refused && f.play().gear().levels[1] == 1,
             "S moves to the vessel; 80 sparks it costs, 40 she has: refused");
    run(f, 1, 0.0f, "G");
    s.expect(!f.play().forge_open() && f.play().world_steps() == ws2, "U again closes it; the fight held all along");
    wait(f, 2);
    s.expect(f.play().world_steps() > ws2, "then it goes on");
    FeelLab far;
    make_lab(far, o);
    walk_to(far, 7.5f);
    run(far, 1, 0.0f, "G");
    s.expect(!far.play().forge_open(), "away from a lit lamp and the townsperson U does nothing");
}

// Ruling 33: a combat chapter's record (format 5) names its probe, the seed, the gear and the abilities, carries the new
// letters, and replays only on that probe's strip, with its own gear.
void test_record_format_5(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    FeelLab lab;
    make_lab(lab, o);
    st::Gear g;
    g.wallet.sparks = 77;
    g.abilities = st::ability_bit(st::AbilityId::EmberDash) | st::ability_bit(st::AbilityId::SunSlam);
    lab.set_gear(g);
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "script");
    walk_to(lab, 4.6f);
    run(lab, 1, 0.0f, "G");
    run(lab, 1, 0.0f, "G");
    run(lab, 30, 0.0f, "F");
    run(lab, 1, 0.0f, "R");
    run(lab, 10, 0.0f, "M");
    run(lab, 1, 0.0f, "Q");
    walk_to(lab, 9.0f);
    run(lab, 1, 0.0f, "L");
    run(lab, 40, 1.0f, "S");
    lab.mark("end");
    lab.set_recorder(nullptr, false);
    const std::string text = rec.text(stdemo::lab_digest(lab));
    s.expect(text.find("sunturn_feel_replay 5\n") != std::string::npos && text.find("\nstrip probe\n") != std::string::npos &&
                 text.find("\nprobe probe_play_test ") != std::string::npos && text.find("\ncombat 0000000000000007\n") != std::string::npos &&
                 text.find("\ngear {") != std::string::npos && text.find("\nabilities ember_dash sun_slam\n") != std::string::npos,
             "format 5's header: the probe, the seed, the gear, the abilities");
    bool letters = text.find(" F\n") != std::string::npos && text.find(" R\n") != std::string::npos && text.find(" Q\n") != std::string::npos &&
                   text.find(" G\n") != std::string::npos && text.find(" M\n") != std::string::npos && text.find(" L\n") != std::string::npos;
    s.expect(letters, "the letters F R Q G M L in its 'in' lines");
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err) && r.format == 5 && r.probe == "probe_play_test" && r.seed == 7u &&
                 r.abilities.size() == 2u,
             "it parses (" + err.message + ")");
    // the replay: on that probe's strip, with the record's gear (a lab holding other gear plays the record's)
    FeelLab again;
    make_lab(again, o);
    st::Gear other;
    other.wallet.sparks = 5;
    again.set_gear(other);
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, again, 0.0f, why), "it replays on its probe's strip (" + why + ")");
    s.expect(again.play().gear().wallet.sparks == 77, "with the record's gear, not the lab's");
    while (!rp.finished()) rp.step(again, nullptr);
    s.expect(rp.finish(again) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(again) == r.final_digest,
             "byte for byte: marks, events and the final digest");
    // another strip refuses it
    ProbeOpts changed = o;
    changed.crate = false;
    FeelLab elsewhere;
    make_lab(elsewhere, changed);
    stdemo::FeelReplay rp2;
    s.expect(!rp2.begin(r, elsewhere, 0.0f, why) && why.find("probe_play_test") != std::string::npos, "another strip refuses it: " + why);
    FeelLab plain;
    plain.init(stdemo::default_strip(), st::feel_defaults(), "");
    stdemo::FeelReplay rp3;
    s.expect(!rp3.begin(r, plain, 0.0f, why), "the default strip refuses it");
    // the new letters belong to format 5
    std::string four = text;
    four.replace(four.find("sunturn_feel_replay 5"), 21, "sunturn_feel_replay 4");
    s.expect(!stdemo::parse_feel_record(four, r, err), "a format-4 record with them is refused (" + err.message + ")");
}

// =================================================================================================
// Engineer B: the Memory Bell (REWORK 10), doors and bridges by an ability, turning platforms
// =================================================================================================

// The tests' strip with a Memory Bell in the dungeon (x 212, y 2.0: Kor Atilmasi, its Time Bridge on the street at
// y 3 over x 100 - 104), a door the seal opens (x 110), a turning platform (a circle about (106, 4), its middle 1.5 m
// below the centre, one turn in 720 steps) and a swinging one (an arc of 60 degrees about (116, 4) and back in 480).
std::string bell_probe_text(std::string_view bell_extra = "", std::string_view geometry_extra = "") {
    std::string t = probe_text(ProbeOpts{});
    auto put = [&t](std::string_view from, const std::string& to) {
        const std::size_t at = t.find(from);
        if (at != std::string::npos) t.replace(at, from.size(), to);
    };
    put("\"strike\": {\"points\": []", "\"strike\": {\"points\": [{\"id\": \"memory_bell\", \"kind\": \"bell\", \"at\": [212, 2.0]}]");
    put("\"seam\": \"seam_a\"}", st::cat({"\"seam\": \"seam_a\", \"bell\": {\"point\": \"memory_bell\", \"ability\": \"ember_dash\", "
                                       "\"bridge\": \"time_bridge\"", bell_extra, "}}"}));
    put("\"one_way\": true}],", st::cat({"\"one_way\": true},\n   {\"id\": \"time_bridge\", \"kind\": \"bridge\", \"a\": [100, 3], "
                                     "\"b\": [104, 3], \"one_way\": true},\n   {\"id\": \"seal_door\", \"kind\": \"door\", \"a\": [110, 0], "
                                     "\"b\": [110, 4], \"ability\": \"seal\"}", geometry_extra, "],"}));
    put("\"period_steps\": 240}]", "\"period_steps\": 240},\n   {\"id\": \"wheel_1\", \"a\": [105.4, 2.5], \"b\": [106.6, 2.5], \"path\": "
        "\"circle\", \"centre\": [106, 4], \"period_steps\": 720},\n   {\"id\": \"swing_1\", \"a\": [115.4, 2.5], \"b\": [116.6, 2.5], "
        "\"path\": \"arc\", \"centre\": [116, 4], \"sweep_deg\": 60, \"period_steps\": 480}]");
    return t;
}

bool make_bell_lab(FeelLab& lab, const st::Gear& gear, std::vector<std::string>* messages = nullptr) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(bell_probe_text(), strip, m);
    if (messages != nullptr) *messages = m;
    lab.set_gear(gear);
    lab.init(strip, st::feel_defaults(), "");
    return ok;
}

bool usable(const FeelLab& lab, std::string_view row) {
    const std::int32_t i = lab.play().geometry_index(row);
    return i >= 0 && st::collision_segment_usable(lab.strip().collision.segments[static_cast<std::size_t>(lab.play().geometry(i).segment)]);
}

// REWORK 10: the bell sings but gives nothing before its guardian falls; rung after it (beaten in this sitting or in the
// gear's record), it gives a core, the chapter's ability for good and wakes the Time Bridge outside, once; E rings it,
// and so does her strike meeting it; a later start with the ability finds the bridge there.
void test_bell_rings_after_its_guardian(Suite& s) {
    FeelLab lab;
    std::vector<std::string> m;
    s.expect(make_bell_lab(lab, st::Gear{}, &m), "the bell's probe reads" + (m.empty() ? std::string() : ": " + m[0]));
    const stdemo::PlayBell& b = lab.play().chapter().regions[1].bell;
    s.expect(b.present && b.point_index == 0 && b.ability == st::AbilityId::EmberDash && b.cores == 1 && b.at.x == 212.0f,
             "the region's bell: its strike point, its ability, one core");
    wait(lab, 1);
    s.expect(!usable(lab, "time_bridge") && usable(lab, "seal_door"), "at the start: no Time Bridge, the seal's door shut");
    walk_to(lab, 59.4f);
    run(lab, 1, 0.0f, "E");
    walk_to(lab, 211.0f);
    face(lab, 1);
    s.expect(lab.play().interact_now(lab.body(), nullptr) == stdemo::PlayInteract::Ring, "under the bell: E rings it");
    s.expect(!lab.play().bell_ready(1), "its guardian stands: not ready");
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().report().bell_waits == 1 && lab.play().report().bell_rung < 0 &&
                 !st::gear_has_ability(lab.play().gear(), st::AbilityId::EmberDash),
             "rung before its guardian falls: it only sings");
    strike(lab);
    s.expect(!st::gear_has_ability(lab.play().gear(), st::AbilityId::EmberDash) && lab.play().gear().wallet.cores == 0, "struck: nothing either");
    // the guardian beaten in an earlier sitting (the gear's record)
    st::Gear g = lab.play().gear();
    st::gear_mark_guardian(g, 1);
    lab.set_gear(g);
    s.expect(lab.play().bell_ready(1), "the gear says its guardian fell: ready");
    run(lab, 1, 0.0f, "E");
    const stdemo::PlayStepReport r = lab.play().report();
    s.expect(r.bell_rung == 1 && r.gear_changed && st::gear_has_ability(lab.play().gear(), st::AbilityId::EmberDash) &&
                 lab.play().gear().wallet.cores == 1 && st::mods_have(lab.play().mods(), st::AbilityId::EmberDash),
             "rung: a core, Kor Atilmasi for good (the fight's mods at once), the save asked");
    s.expect(usable(lab, "time_bridge") && usable(lab, "seal_door"), "the Time Bridge outside wakes; the seal's door stays");
    run(lab, 1, 0.0f, "E");
    s.expect(lab.play().report().bell_rung < 0 && lab.play().gear().wallet.cores == 1, "rung again: nothing more");
    // her strike rings it too
    FeelLab hit;
    st::Gear beaten;
    st::gear_mark_guardian(beaten, 1);
    make_bell_lab(hit, beaten);
    walk_to(hit, 59.4f);
    run(hit, 1, 0.0f, "E");
    walk_to(hit, 211.0f);
    face(hit, 1);
    bool rung = false;
    run(hit, 1, 0.0f, "X");
    for (std::int32_t i = 0; i < 30 && !rung; ++i) {
        rung = hit.play().report().bell_rung == 1;
        wait(hit, 1);
    }
    s.expect(st::gear_has_ability(hit.play().gear(), st::AbilityId::EmberDash) && hit.play().gear().wallet.cores == 1,
             "her strike meeting the bell rings it");
    // a later start: the gear owns the ability, the bridge is there from the first step; the seal opens its door
    FeelLab later;
    st::Gear owned;
    st::gear_grant_ability(owned, st::AbilityId::EmberDash);
    st::gear_grant_ability(owned, st::AbilityId::Seal);
    make_bell_lab(later, owned);
    wait(later, 1);
    s.expect(usable(later, "time_bridge") && !usable(later, "seal_door"), "a later start: the bridge there, the seal's door open");
    // set_gear during a session: the geometry follows at the next step
    FeelLab grant;
    make_bell_lab(grant, st::Gear{});
    wait(grant, 5);
    grant.set_gear(owned);
    wait(grant, 1);
    s.expect(usable(grant, "time_bridge") && !usable(grant, "seal_door"), "a gear set mid-session: the bridge and the door follow");
    // bad bell data is refused
    const char* bad[][2] = {
        {", \"cores\": -1", ""},
        {", \"reach\": 0", ""},
    };
    for (const auto& b2 : bad) {
        stdemo::Strip strip;
        std::vector<std::string> mm;
        s.expect(!load_strip(bell_probe_text(b2[0], b2[1]), strip, mm) && !mm.empty(), std::string("refused: bell") + b2[0]);
    }
    std::string t = bell_probe_text();
    t.replace(t.find("\"ability\": \"ember_dash\""), 25, "\"ability\": \"ember_dahs\"");
    stdemo::Strip strip;
    std::vector<std::string> mm;
    s.expect(!load_strip(t, strip, mm), "refused: an unknown ability");
    t = bell_probe_text();
    t.replace(t.find("\"bridge\": \"time_bridge\""), 24, "\"bridge\": \"seal_door\"");
    s.expect(!load_strip(t, strip, mm), "refused: a bell's bridge that is a door");
    t = bell_probe_text();
    t.replace(t.find("\"kind\": \"bell\""), 14, "\"kind\": \"iron\"");
    s.expect(!load_strip(t, strip, mm), "refused: a bell's point that is no bell");
    t = bell_probe_text();
    t.replace(t.find(", \"ability\": \"seal\""), 18, "");
    s.expect(!load_strip(t, strip, mm), "refused: a door with no plate, button or ability");
}

// Design 10's turning gear platforms: a circle and an arc, constant angular speed, period and phase from data; the
// platform kept level and its velocity the step's chord; she rides it as she rides the lift.
void test_turning_platforms(Suite& s) {
    FeelLab lab;
    make_bell_lab(lab, st::Gear{});
    const std::int32_t wheel = lab.play().geometry_index("wheel_1");
    const std::int32_t swing = lab.play().geometry_index("swing_1");
    s.expect(wheel >= 0 && swing >= 0, "both have their rows");
    if (wheel < 0 || swing < 0) return;
    const stdemo::PlayGeometryDef& wd = lab.play().chapter().geometry[static_cast<std::size_t>(lab.play().geometry(wheel).def)];
    const stdemo::PlayGeometryDef& sd = lab.play().chapter().geometry[static_cast<std::size_t>(lab.play().geometry(swing).def)];
    s.expect(wd.path == stdemo::PlayPath::Circle && sd.path == stdemo::PlayPath::Arc && sd.sweep_deg == 60.0f, "their paths read");
    // the circle: a quarter turn (180 steps) takes its middle from below the centre to the right of it; half a turn above
    const st::Vec2 q = stdemo::play_platform_offset(wd, 180u);
    const st::Vec2 h = stdemo::play_platform_offset(wd, 360u);
    const st::Vec2 full = stdemo::play_platform_offset(wd, 720u);
    s.expect(std::fabs(q.x - 1.5f) < 1.0e-4f && std::fabs(q.y - 1.5f) < 1.0e-4f, "a quarter turn: (+1.5, +1.5) (" + f3(q.x) + ", " + f3(q.y) + ")");
    s.expect(std::fabs(h.x) < 1.0e-4f && std::fabs(h.y - 3.0f) < 1.0e-4f, "half a turn: 3 m up");
    s.expect(std::fabs(full.x) < 1.0e-4f && std::fabs(full.y) < 1.0e-4f, "a whole turn: back at its start");
    stdemo::PlayGeometryDef cw = wd;
    cw.clockwise = true;
    s.expect(stdemo::play_platform_offset(cw, 180u).x < -1.49f, "clockwise: a quarter turn takes it to the left");
    stdemo::PlayGeometryDef ph = wd;
    ph.phase_steps = 180;
    const st::Vec2 p0 = stdemo::play_platform_offset(ph, 0u);
    s.expect(std::fabs(p0.x - q.x) < 1.0e-5f && std::fabs(p0.y - q.y) < 1.0e-5f, "a phase starts it further round");
    // the arc: 60 degrees there (240 steps) and back (480)
    const st::Vec2 a1 = stdemo::play_platform_offset(sd, 240u);
    const st::Vec2 a2 = stdemo::play_platform_offset(sd, 480u);
    s.expect(std::fabs(a1.x - 1.5f * 0.8660254f) < 1.0e-4f && std::fabs(a1.y - 0.75f) < 1.0e-4f && std::fabs(a2.x) < 1.0e-4f &&
                 std::fabs(a2.y) < 1.0e-4f,
             "the arc: at 60 degrees halfway, back at its start");
    // in the lab: the segment level, its velocity the chord over a step
    for (std::int32_t i = 0; i < 90; ++i) wait(lab, 1);
    const st::CollisionSegment& w = lab.strip().collision.segments[static_cast<std::size_t>(lab.play().geometry(wheel).segment)];
    const st::Vec2 o89 = stdemo::play_platform_offset(wd, 89u);
    const st::Vec2 o90 = stdemo::play_platform_offset(wd, 90u);
    s.expect(w.a.y == w.b.y && std::fabs(w.b.x - w.a.x - 1.2f) < 1.0e-4f, "kept level, its length kept");
    s.expect(std::fabs(w.velocity.x - (o90.x - o89.x) * 120.0f) < 1.0e-3f && std::fabs(w.velocity.y - (o90.y - o89.y) * 120.0f) < 1.0e-3f &&
                 std::fabs(st::length(w.velocity) - 1.5f * 6.2831853f / 6.0f) < 0.01f,
             "its velocity: the step's chord, 1.57 m/s along the circle (" + f3(st::length(w.velocity)) + ")");
    // she rides it: placed on it at its start, half a turn later she is on it at the top
    FeelLab ride;
    make_bell_lab(ride, st::Gear{});
    ride.restart(ride.numbers(), ride.preset(), st::Vec2{106.0f, 2.5f});
    std::int32_t off = 0;
    for (std::int32_t i = 0; i < 360; ++i) {
        wait(ride, 1);
        const st::CollisionSegment& seg = ride.strip().collision.segments[static_cast<std::size_t>(ride.play().geometry(wheel).segment)];
        const bool on = ride.body().phase == st::BodyPhase::Grounded && std::fabs(ride.body().pos.y - seg.a.y) < 0.02f &&
                        ride.body().pos.x >= seg.a.x - 0.2f && ride.body().pos.x <= seg.b.x + 0.2f;
        if (!on) ++off;
    }
    s.expect(off == 0 && std::fabs(ride.body().pos.y - 5.5f) < 0.05f && std::fabs(ride.body().pos.x - 106.0f) < 0.1f,
             "she rides it half a turn, on it every step, to its top (" + f3(ride.body().pos.x) + ", " + f3(ride.body().pos.y) +
                 "; off " + st::fmt_int(off) + ")");
    // determinism: two labs, the same digest
    FeelLab a;
    FeelLab b;
    make_bell_lab(a, st::Gear{});
    make_bell_lab(b, st::Gear{});
    for (std::int32_t i = 0; i < 500; ++i) {
        wait(a, 1);
        wait(b, 1);
    }
    s.expect(stdemo::lab_digest(a) == stdemo::lab_digest(b), "two labs: one digest");
}

// ---- the director's additions (2026-12-01, engineer B) ----

// The tests' strip with a storey over the guardian's door: a ledge at y 4 from x 221 to 234 (its enter_x 222), and
// more members for the guardian's "arena" object (", \"enter_y0\": 3" ...).
std::string storey_probe_text(std::string_view guardian_extra) {
    std::string t = probe_text(ProbeOpts{});
    auto put = [&t](std::string_view from, const std::string& to) {
        const std::size_t at = t.find(from);
        if (at != std::string::npos) t.replace(at, from.size(), to);
    };
    put(" {\"a\": [200, 0], \"b\": [260, 0], \"safe\": true},\n",
        " {\"a\": [200, 0], \"b\": [260, 0], \"safe\": true},\n {\"a\": [221, 4], \"b\": [234, 4], \"safe\": true},\n");
    put("\"enter_x\": 222, \"home\": [240, 0]}", st::cat({"\"enter_x\": 222, \"home\": [240, 0]", guardian_extra, "}"}));
    return t;
}

bool make_storey_lab(FeelLab& lab, std::string_view guardian_extra, st::Vec2 start, std::vector<std::string>* messages = nullptr) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(storey_probe_text(guardian_extra), strip, m);
    if (messages != nullptr) *messages = m;
    lab.init(strip, st::feel_defaults(), "");
    lab.restart(lab.numbers(), lab.preset(), start);
    return ok;
}

bool guardian_woke(const FeelLab& lab) { return lab.play().world().keeper.stage != st::KeeperStage::Waiting; }

// An arena's fight begins only when her feet are on or near its floor (within 2.5 m, or the data's enter_y0 - enter_y1):
// in a chapter with storeys a keeper never wakes from the storey above or below it.
void test_arena_waits_for_her_floor(Suite& s) {
    FeelLab up;
    std::vector<std::string> m;
    s.expect(make_storey_lab(up, "", st::Vec2{226.0f, 4.0f}, &m), "the storey's probe reads" + (m.empty() ? std::string() : ": " + m[0]));
    wait(up, 60);
    s.expect(up.play().region() == 1 && up.body().pos.y > 3.9f && !guardian_woke(up),
             "on the storey 4 m above its floor, past its enter_x: the guardian waits (feet y " +
                 st::fmt_fixed(static_cast<double>(up.body().pos.y), 2) + ")");
    walk_to(up, 231.0f);
    s.expect(!guardian_woke(up), "walking on along the storey: it still waits");
    walk_to(up, 236.5f);
    wait(up, 20);
    s.expect(up.body().pos.y < 0.05f && guardian_woke(up), "down off the storey onto its floor: the fight begins");
    FeelLab floor;
    make_storey_lab(floor, "", st::Vec2{226.0f, 0.0f});
    wait(floor, 10);
    s.expect(guardian_woke(floor), "on its floor past its enter_x: it wakes at once");
    // the band from the data: here the storey's feet only
    FeelLab band;
    s.expect(make_storey_lab(band, ", \"enter_y0\": 3, \"enter_y1\": 6", st::Vec2{226.0f, 0.0f}, &m),
             "enter_y0 / enter_y1 read" + (m.empty() ? std::string() : ": " + m[0]));
    wait(band, 30);
    FeelLab band_up;
    make_storey_lab(band_up, ", \"enter_y0\": 3, \"enter_y1\": 6", st::Vec2{226.0f, 4.0f});
    wait(band_up, 30);
    s.expect(!guardian_woke(band) && guardian_woke(band_up),
             "a band of 3 - 6 m from the data: it waits for her on its floor, wakes for her on the storey");
    stdemo::Strip bad;
    std::vector<std::string> why;
    s.expect(!load_strip(storey_probe_text(", \"enter_y0\": 3, \"enter_y1\": 1"), bad, why) && !why.empty() &&
                 why[0].find("enter_y0") != std::string::npos,
             "enter_y0 above enter_y1 is refused: " + (why.empty() ? std::string("(no message)") : why[0]));
    // the core's rule alone (st_boss arena_entered)
    st::ArenaDef a;
    a.x0 = 0.0f;
    a.x1 = 30.0f;
    a.floor_y = 2.0f;
    a.enter_x = 1.0f;
    s.expect(st::arena_entered(a, st::Vec2{5.0f, 2.0f}) && st::arena_entered(a, st::Vec2{5.0f, 4.5f}) &&
                 st::arena_entered(a, st::Vec2{5.0f, -0.5f}) && !st::arena_entered(a, st::Vec2{5.0f, 4.6f}) &&
                 !st::arena_entered(a, st::Vec2{5.0f, -0.6f}) && !st::arena_entered(a, st::Vec2{0.5f, 2.0f}),
             "arena_entered: past enter_x, within 2.5 m of its floor");
}

// The tests' strip with a niche at x 26 holding a charm (design 8.3: the found charms in hidden niches); no foes, no crate.
std::string niche_probe_text(std::string_view charm) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    std::string t = probe_text(o);
    const std::string from = "\"breakables\": [";
    const std::size_t at = t.find(from);
    if (at != std::string::npos) {
        t.insert(at + from.size(), st::cat({"{\"id\": \"niche_1\", \"kind\": \"niche\", \"at\": [26, 0], \"loot\": 5, \"charm\": \"", charm, "\"}, "}));
    }
    return t;
}

bool make_niche_lab(FeelLab& lab, std::string_view charm, const st::Gear& gear, std::vector<std::string>* messages = nullptr) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(niche_probe_text(charm), strip, m);
    if (messages != nullptr) *messages = m;
    lab.set_gear(gear);
    lab.init(strip, st::feel_defaults(), "");
    return ok;
}

// What breaking the niche reported, step by step.
struct NicheBroken {
    bool broken = false;
    std::int32_t charm_found = -1;        // the report's charm_found, when a step gave one
    std::int32_t times = 0;               // steps that gave one
    bool saved = false;                   // such a step asked for the save (gear_changed)
};

// Strikes the niche at x 26 until it breaks (at most 8 swings).
NicheBroken break_niche(FeelLab& lab) {
    NicheBroken r;
    walk_to(lab, 24.9f);
    face(lab, 1);
    auto look = [&lab, &r]() {
        const stdemo::PlayStepReport& p = lab.play().report();
        if (p.charm_found >= 0) {
            r.charm_found = p.charm_found;
            ++r.times;
            r.saved = r.saved || p.gear_changed;
        }
    };
    for (std::int32_t k = 0; k < 8 && !r.broken; ++k) {
        run(lab, 1, 0.0f, "X");
        look();
        for (std::int32_t i = 0; i < 30; ++i) {
            wait(lab, 1);
            look();
        }
        const st::CombatWorld& w = lab.play().world();
        for (std::int32_t b = 0; b < w.breakable_count; ++b) {
            const st::Breakable& br = w.breakables[static_cast<std::size_t>(b)];
            r.broken = r.broken || (br.kind == st::BreakableKind::Niche && br.broken);
        }
    }
    return r;
}

// A found charm in a breakable: "charm" names it; breaking it gives it to the gear once (the save asked); a later
// sitting finds the niche whole again and breaking it gives nothing more; an unknown key is refused.
void test_charm_in_a_niche(Suite& s) {
    FeelLab lab;
    std::vector<std::string> m;
    s.expect(make_niche_lab(lab, "mirror_gear", st::Gear{}, &m), "the niche's probe reads" + (m.empty() ? std::string() : ": " + m[0]));
    s.expect(!lab.play().chapter().layout.breakables.empty() &&
                 lab.play().chapter().layout.breakables[0].charm == static_cast<std::int32_t>(st::CharmId::MirrorGear),
             "its charm read: Ayna Dislisi");
    wait(lab, 1);
    const NicheBroken a = break_niche(lab);
    s.expect(a.broken && a.charm_found == static_cast<std::int32_t>(st::CharmId::MirrorGear) && a.times == 1 && a.saved &&
                 st::gear_owns(lab.play().gear(), st::CharmId::MirrorGear) && !st::gear_wears(lab.play().gear(), st::CharmId::MirrorGear),
             "broken: Ayna Dislisi is hers (owned, not worn), given once, the save asked");
    FeelLab later;
    make_niche_lab(later, "mirror_gear", lab.play().gear());
    wait(later, 1);
    const NicheBroken b = break_niche(later);
    s.expect(b.broken && b.charm_found < 0 && st::gear_owns(later.play().gear(), st::CharmId::MirrorGear),
             "a later sitting: the niche whole again, broken it gives nothing more");
    stdemo::Strip bad;
    std::vector<std::string> why;
    s.expect(!load_strip(niche_probe_text("no_such_charm"), bad, why) && !why.empty() && why[0].find("charm") != std::string::npos,
             "an unknown charm key is refused: " + (why.empty() ? std::string("(no message)") : why[0]));
}

// =================================================================================================
// The repair after the integration's review: the content pass's three requests (an echo-struck button, the help strip's
// slam and echo, the niches and cracked floors drawn)
// =================================================================================================

// The tests' strip (no foes, no crate) with a gong (a button "echo": true at x 27.4 - 27.9, 1.6 m high) and the door it
// holds (x 30, 4 m); echo false: the same box as a button of Lokum's.
std::string echo_probe_text(bool echo, std::string_view button_extra = "") {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    std::string t = probe_text(o);
    auto put = [&t](std::string_view from, const std::string& to) {
        const std::size_t at = t.find(from);
        if (at != std::string::npos) t.replace(at, from.size(), to);
    };
    put(" \"plates\": [{\"id\": \"plate_1\", \"min\": [76, 0], \"max\": [77, 0.1]}],\n",
        st::cat({" \"plates\": [{\"id\": \"plate_1\", \"min\": [76, 0], \"max\": [77, 0.1]}],\n \"buttons\": [{\"id\": \"gong_1\", \"min\": [27.4, 0], "
                 "\"max\": [27.9, 1.6]", echo ? ", \"echo\": true" : "", button_extra, "}],\n"}));
    put(" \"geometry\": [", " \"geometry\": [{\"id\": \"gong_gate\", \"kind\": \"door\", \"a\": [30, 0], \"b\": [30, 4], \"button\": \"gong_1\"},\n   ");
    return t;
}

bool make_echo_lab(FeelLab& lab, bool echo, const st::Gear& gear, std::vector<std::string>* messages = nullptr) {
    stdemo::Strip strip;
    std::vector<std::string> m;
    const bool ok = load_strip(echo_probe_text(echo), strip, m);
    if (messages != nullptr) *messages = m;
    lab.set_gear(gear);
    lab.init(strip, st::feel_defaults(), "");
    return ok;
}

// Strikes pressed every `gap` steps, at most `presses`, until her combo's finisher sends an echo; true when one left.
bool finisher(FeelLab& lab, std::int32_t gap, std::int32_t presses, bool& struck) {
    Watch w;
    g_watch = &w;
    struck = false;
    for (std::int32_t k = 0; k < presses && w.count(st::CombatEventKind::EchoSent) == 0; ++k) {
        run(lab, 1, 0.0f, "X");
        struck = struck || lab.play().report().echo_struck >= 0;
        for (std::int32_t i = 1; i < gap; ++i) {
            wait(lab, 1);
            struck = struck || lab.play().report().echo_struck >= 0;
        }
    }
    for (std::int32_t i = 0; i < 90; ++i) {   // the echo's 8 m at 14 m/s
        wait(lab, 1);
        struck = struck || lab.play().report().echo_struck >= 0;
    }
    g_watch = nullptr;
    return w.count(st::CombatEventKind::EchoSent) > 0;
}

// Request 1: "combat.buttons[].echo": true - a gong her echo (Yanki Kesmesi, the combo's finisher) presses for good, never
// Lokum's shell; a door names it as any button. Kyoto's gate by ability stays as it is (the builder's line to change).
void test_echo_button(Suite& s) {
    FeelLab lab;
    std::vector<std::string> m;
    st::Gear echo_gear;
    echo_gear.abilities = st::ability_bit(st::AbilityId::EchoCut);
    s.expect(make_echo_lab(lab, true, echo_gear, &m), "the gong's probe reads" + (m.empty() ? std::string() : ": " + m[0]));
    s.expect(lab.play().chapter().echo_buttons.size() == 1u && lab.play().chapter().buttons.empty() && lab.play().echo_buttons().size() == 1u,
             "an echo button is her echo's, not one of Lokum's");
    s.expect(usable(lab, "gong_gate"), "at the start: the gong's door shut");
    // her finisher's echo (the gap between presses found by trying: the combo's window)
    bool struck = false;
    std::int32_t gap_used = 0;
    for (const std::int32_t gap : {14, 18, 22, 10, 26}) {
        FeelLab trial;
        make_echo_lab(trial, true, echo_gear);
        walk_to(trial, 24.0f);
        face(trial, 1);
        if (finisher(trial, gap, 6, struck)) {
            gap_used = gap;
            break;
        }
    }
    s.expect(gap_used > 0, "the combo's finisher sends an echo (strikes " + st::fmt_int(gap_used) + " steps apart)");
    if (gap_used == 0) return;
    walk_to(lab, 24.0f);
    face(lab, 1);
    const bool sent = finisher(lab, gap_used, 6, struck);
    s.expect(sent && struck && lab.play().echo_buttons()[0].pressed && !usable(lab, "gong_gate"),
             "the echo struck the gong (the report said so): pressed, its door open");
    wait(lab, 600);
    s.expect(lab.play().echo_buttons()[0].pressed && !usable(lab, "gong_gate"), "five seconds on: still pressed, the door still open");
    // without Yanki Kesmesi: no echo, the gong untouched
    FeelLab plain;
    make_echo_lab(plain, true, st::Gear{});
    walk_to(plain, 24.0f);
    face(plain, 1);
    const bool plain_sent = finisher(plain, gap_used, 6, struck);
    s.expect(!plain_sent && !plain.play().echo_buttons()[0].pressed && usable(plain, "gong_gate"),
             "without Yanki Kesmesi the finisher sends nothing: the gong untouched, its door shut");
    // Lokum's shell slid through the gong's box: never pressed (with "echo": false the same box is his and he presses it)
    for (const bool echo : {true, false}) {
        FeelLab shell;
        make_echo_lab(shell, echo, st::Gear{});
        walk_to(shell, 24.0f);
        wait(shell, 600);
        face(shell, 1);
        run(shell, 1, 0.0f, "Q");
        float furthest = 0.0f;
        for (std::int32_t i = 0; i < 200; ++i) {
            wait(shell, 1);
            furthest = st::max_of(furthest, shell.play().lokum().feet.x);
        }
        const bool pressed = echo ? shell.play().echo_buttons()[0].pressed : shell.play().lokum_world().buttons[0].pressed;
        if (echo) {
            s.expect(furthest > 27.9f && !pressed && usable(shell, "gong_gate"),
                     "Lokum's shell through the gong's box (to x " + f3(furthest) + "): an echo button is never his, the door shut");
        } else {
            s.expect(furthest > 27.4f && pressed && !usable(shell, "gong_gate"), "the same box as his button: his shell presses it");
        }
    }
    // the hash: an echo button is folded in (a probe without one keeps its hash: the first record and the combat lab's)
    stdemo::Strip a;
    stdemo::Strip b;
    std::vector<std::string> ma;
    load_strip(echo_probe_text(true), a, ma);
    load_strip(echo_probe_text(false), b, ma);
    s.expect(stdemo::play_chapter_hash(a.play) != stdemo::play_chapter_hash(b.play), "the chapter's hash tells an echo button from his");
    // refused: "echo" not a flag; "echo" on a plate
    stdemo::Strip bad;
    std::vector<std::string> why;
    s.expect(!load_strip(echo_probe_text(false, ", \"echo\": 1"), bad, why) && !why.empty(), "\"echo\" not a flag is refused");
    why.clear();
    std::string plate = probe_text(ProbeOpts{});
    const std::string from = "\"max\": [77, 0.1]}";
    const std::size_t at = plate.find(from);
    if (at != std::string::npos) plate.replace(at, from.size(), "\"max\": [77, 0.1], \"echo\": true}");
    s.expect(!load_strip(plate, bad, why) && !why.empty() && why[0].find("echo") != std::string::npos,
             "\"echo\" on a weight plate is refused: " + (why.empty() ? std::string("(no message)") : why[0]));
}

// Request 2: the help strip teaches the dungeons' abilities where a chapter's "teach" rows ask (II's slam, III's echo), only
// while she owns them; their lines name design 2's keys, Turkish first; each fades out after two uses.
void test_help_abilities(Suite& s) {
    ProbeOpts o;
    o.foes = false;
    o.crate = false;
    std::string t = probe_text(o);
    const std::string from = " \"tower_lamp\": \"lamp_c\"}";
    const std::size_t at = t.find(from);
    if (at != std::string::npos) {
        t.replace(at, from.size(), " \"teach\": [{\"verb\": \"slam\", \"x\": [0, 60]}, {\"verb\": \"echo\", \"x\": [0, 60]}],\n \"tower_lamp\": \"lamp_c\"}");
    }
    stdemo::PlayVerb v = stdemo::PlayVerb::Move;
    s.expect(stdemo::play_verb_from_key("slam", v) && v == stdemo::PlayVerb::Slam && stdemo::play_verb_from_key("echo", v) &&
                 v == stdemo::PlayVerb::Echo && stdemo::play_verb_key(stdemo::PlayVerb::Slam) == "slam",
             "the teach rows' keys \"slam\" and \"echo\"");
    stdemo::PlayView view;
    auto lines = [&view](const FeelLab& lab, const stdemo::PlayHelpLine*& slam, const stdemo::PlayHelpLine*& echo) {
        stdemo::play_view(lab, view);
        slam = nullptr;
        echo = nullptr;
        for (std::int32_t i = 0; i < view.hud.help_count; ++i) {
            const stdemo::PlayHelpLine& l = view.hud.help[static_cast<std::size_t>(i)];
            if (l.verb == stdemo::PlayVerb::Slam) slam = &l;
            if (l.verb == stdemo::PlayVerb::Echo) echo = &l;
        }
    };
    for (const bool owned : {false, true}) {
        stdemo::Strip strip;
        std::vector<std::string> m;
        s.expect(load_strip(t, strip, m), "the teach rows read" + (m.empty() ? std::string() : ": " + m[0]));
        FeelLab lab;
        st::Gear g;
        if (owned) g.abilities = st::ability_bit(st::AbilityId::SunSlam) | st::ability_bit(st::AbilityId::EchoCut);
        lab.set_gear(g);
        lab.init(strip, st::feel_defaults(), "");
        wait(lab, 2);
        const stdemo::PlayHelpLine* slam = nullptr;
        const stdemo::PlayHelpLine* echo = nullptr;
        lines(lab, slam, echo);
        if (!owned) {
            s.expect(slam == nullptr && echo == nullptr, "not owned: neither ability is taught");
            continue;
        }
        s.expect(slam != nullptr && echo != nullptr && slam != nullptr && slam->why == stdemo::PlayHelpWhy::Taught,
                 "owned: both taught where the chapter's rows ask");
        if (slam == nullptr || echo == nullptr) continue;
        s.expect(slam->keys == "S + Bo\xC5\x9Fluk (havada)" && slam->tr == "g\xC3\xBCne\xC5\x9F \xC3\xA7" "ak\xC4\xB1lmas\xC4\xB1" && slam->en == "sun slam",
                 "the slam's line: S + Bosluk (havada)  gunes cakilmasi / sun slam");
        s.expect(echo->keys == "Sol t\xC4\xB1k x3" && echo->tr == "yank\xC4\xB1 kesmesi" && echo->en == "echo cut",
                 "the echo's line: Sol tik x3  yanki kesmesi / echo cut (no glyph outside the owner's rule)");
        // two slams: learned, the line fades and stays away
        for (std::int32_t k = 0; k < 2; ++k) {
            run(lab, 1, 0.0f, "J");
            run(lab, 30, 0.0f, "j");
            run(lab, 1, 0.0f, "DJ");
            run(lab, 90, 0.0f, "D");
            wait(lab, 30);
        }
        s.expect(lab.play().verb_uses(stdemo::PlayVerb::Slam) >= 2 && lab.play().verb_learned_at(stdemo::PlayVerb::Slam) > 0u,
                 "two slams: the slam is learned (" + st::fmt_int(lab.play().verb_uses(stdemo::PlayVerb::Slam)) + " uses)");
        wait(lab, 150);
        lines(lab, slam, echo);
        s.expect(slam == nullptr && echo != nullptr, "learned: the slam's line gone, the echo's still there");
    }
}

// Request 3: the view draws a niche's breakable as a crate is drawn (its kind's prop fitted to its box, flashing when hit,
// gone when broken) and a cracked floor's slab while it stands; a piece named by the data ("asset") is drawn in its place,
// standing in as its kind's prop; the name is presentation (never in the hash); an asset that is no id is refused.
void test_view_niches_and_floors(Suite& s) {
    auto find = [](const stdemo::PlayView& v, std::string_view asset) -> const stdemo::PlayPart* {
        for (std::int32_t i = 0; i < v.part_count; ++i) {
            if (v.parts[static_cast<std::size_t>(i)].asset == asset) return &v.parts[static_cast<std::size_t>(i)];
        }
        return nullptr;
    };
    stdemo::PlayView v;
    FeelLab lab;
    make_niche_lab(lab, "mirror_gear", st::Gear{});
    walk_to(lab, 23.0f);
    stdemo::play_view(lab, v);
    const stdemo::PlayPart* niche = find(v, "pk_prop_niche");
    s.expect(niche != nullptr && niche->standin.empty() && niche->role == stdemo::PlayPartRole::Prop && niche->pos.x == 26.0f && niche->pos.y == 0.0f &&
                 std::fabs(niche->scale.x - 1.0f) < 1.0e-5f && std::fabs(niche->scale.y - 1.0f) < 1.0e-5f,
             "the niche's breakable: its kind's prop at its box (x 26, its 1.0 x 1.2 m at scale 1)");
    st::Vec3 lo;
    st::Vec3 hi;
    s.expect(stdemo::play_part_box(lab.play().data(), "pk_prop_niche", lo, hi) && std::fabs(hi.y - lo.y - 1.2f) < 1.0e-6f &&
                 stdemo::play_part_box(lab.play().data(), "pk_prop_cracked_slab", lo, hi) && std::fabs(hi.x - lo.x - 2.0f) < 1.0e-6f,
             "both props have their stand-in boxes (the shell's grey boxes until generated pieces exist)");
    break_niche(lab);
    stdemo::play_view(lab, v);
    s.expect(find(v, "pk_prop_niche") == nullptr, "broken: the niche's breakable is gone");
    walk_to(lab, 66.0f);
    stdemo::play_view(lab, v);
    const stdemo::PlayPart* slab = find(v, "pk_prop_cracked_slab");
    s.expect(slab != nullptr && slab->pos.x == 70.0f && std::fabs(slab->pos.y + 0.3f) < 1.0e-5f && std::fabs(slab->scale.z - 1.0f) < 1.0e-6f,
             "the cracked floor's slab at its box (x 70, its top at the floor)");
    // a piece of its own, named by the data
    std::string named = niche_probe_text("mirror_gear");
    const std::string from = "\"charm\": \"mirror_gear\"}";
    const std::size_t at = named.find(from);
    if (at != std::string::npos) named.replace(at, from.size(), "\"charm\": \"mirror_gear\", \"asset\": \"pk_kap_niche_tuff\"}");
    stdemo::Strip strip;
    std::vector<std::string> m;
    s.expect(load_strip(named, strip, m), "a breakable's \"asset\" reads" + (m.empty() ? std::string() : ": " + m[0]));
    stdemo::Strip plain;
    load_strip(niche_probe_text("mirror_gear"), plain, m);
    s.expect(stdemo::play_chapter_hash(strip.play) == stdemo::play_chapter_hash(plain.play), "the piece's name is never in the hash");
    FeelLab own;
    own.init(strip, st::feel_defaults(), "");
    walk_to(own, 23.0f);
    stdemo::play_view(own, v);
    const stdemo::PlayPart* tuff = find(v, "pk_kap_niche_tuff");
    s.expect(tuff != nullptr && tuff->standin == "pk_prop_niche", "drawn as the data's piece, standing in as the niche's prop");
    std::string bad = named;
    const std::size_t bad_at = bad.find("pk_kap_niche_tuff");
    if (bad_at != std::string::npos) bad.replace(bad_at, 17, "Niche Tuff");
    stdemo::Strip refused;
    s.expect(!load_strip(bad, refused, m), "an asset that is no id is refused");
}

// a part's rotation (x, y, z, w in scene axes) applied to v: v' = q v q*
st::Vec3 turned(const std::array<float, 4>& q, st::Vec3 v) {
    const float tx = 2.0f * (q[1] * v.z - q[2] * v.y);
    const float ty = 2.0f * (q[2] * v.x - q[0] * v.z);
    const float tz = 2.0f * (q[0] * v.y - q[1] * v.x);
    return st::Vec3{v.x + q[3] * tx + (q[1] * tz - q[2] * ty), v.y + q[3] * ty + (q[2] * tx - q[0] * tz), v.z + q[3] * tz + (q[0] * ty - q[1] * tx)};
}

// Stage 2b's request 2: a swinging platform (an arc: IV's pendulum, III's bell) hangs from its pivot on a rod the view
// draws from the pivot to the platform's middle, turned with the swing (pk_prop_pendulum_rod, a stand-in box until its
// piece exists); a turning platform (a circle) has none.
void test_view_rod(Suite& s) {
    FeelLab lab;
    make_bell_lab(lab, st::Gear{});
    const std::int32_t swing = lab.play().geometry_index("swing_1");
    const std::int32_t wheel = lab.play().geometry_index("wheel_1");
    s.expect(swing >= 0 && wheel >= 0, "the swing and the wheel have their rows");
    if (swing < 0 || wheel < 0) return;
    lab.restart(lab.numbers(), lab.preset(), st::Vec2{111.0f, 0.0f});
    stdemo::PlayView v;
    auto rod_of = [&v](std::int32_t row) -> const stdemo::PlayPart* {
        for (std::int32_t i = 0; i < v.part_count; ++i) {
            const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(i)];
            if (p.asset == "pk_prop_pendulum_rod" && p.owner == row) return &p;
        }
        return nullptr;
    };
    std::int32_t checked = 0;
    float widest = 0.0f;
    bool all_on = true;
    for (std::int32_t k = 0; k < 8; ++k) {
        wait(lab, 37);
        stdemo::play_view(lab, v);
        const st::CollisionSegment& seg = lab.play().geometry(swing).shape;
        const st::Vec2 mid{0.5f * (seg.a.x + seg.b.x), 0.5f * (seg.a.y + seg.b.y)};
        const stdemo::PlayPart* rod = rod_of(swing);
        if (rod == nullptr) {
            all_on = false;
            continue;
        }
        const st::Vec3 tip = turned(rod->rot, st::Vec3{0.0f, -rod->scale.y, 0.0f});
        const bool on = rod->id == 1000 + swing && rod->pos.x == 116.0f && rod->pos.y == 4.0f && std::fabs(rod->scale.y - 1.5f) < 1.0e-3f &&
                        std::fabs(rod->pos.x + tip.x - mid.x) < 1.0e-3f && std::fabs(rod->pos.y + tip.y - mid.y) < 1.0e-3f;
        all_on = all_on && on;
        widest = st::max_of(widest, std::fabs(mid.x - 116.0f));
        ++checked;
    }
    s.expect(checked == 8 && all_on && widest > 0.7f,
             "the rod from the pivot (116, 4) to the platform's middle at every moment, 1.5 m, turned with the swing (widest " +
                 f3(widest) + " m off the pivot's line)");
    s.expect(rod_of(wheel) == nullptr, "a turning platform has no rod");
    st::Vec3 lo;
    st::Vec3 hi;
    s.expect(stdemo::play_part_box(lab.play().data(), "pk_prop_pendulum_rod", lo, hi) && hi.y == 0.0f && lo.y == -1.0f,
             "its stand-in box: 1 m hanging from its origin (the shell's grey box until the piece exists)");
}

// Stage 2b's request 3: the help strip's slow parry (IV) and seal (V): the teach rows' keys "slow" and "seal", their lines
// only while she owns the ability, the seal's learned once the gate it opens let her in (the fight behind it began).
void test_help_slow_and_seal(Suite& s) {
    stdemo::PlayVerb v = stdemo::PlayVerb::Move;
    s.expect(stdemo::play_verb_from_key("slow", v) && v == stdemo::PlayVerb::Slow && stdemo::play_verb_from_key("seal", v) &&
                 v == stdemo::PlayVerb::Seal && stdemo::play_verb_key(stdemo::PlayVerb::Seal) == "seal" &&
                 stdemo::play_verb_learn_uses[static_cast<std::size_t>(stdemo::PlayVerb::Slow)] == 2 &&
                 stdemo::play_verb_learn_uses[static_cast<std::size_t>(stdemo::PlayVerb::Seal)] == 1,
             "the teach rows' keys \"slow\" and \"seal\"; two slows or one gate passed and they are learned");
    // the slow taught in the street, the seal in the dungeon up to and inside the guardian's arena, which requires it
    std::string t = storey_probe_text(", \"requires\": \"seal\"");
    const std::string from = " \"tower_lamp\": \"lamp_c\"}";
    const std::size_t at = t.find(from);
    if (at != std::string::npos) {
        t.replace(at, from.size(), " \"teach\": [{\"verb\": \"slow\", \"x\": [0, 60]}, {\"verb\": \"seal\", \"x\": [205, 250]}],\n \"tower_lamp\": \"lamp_c\"}");
    }
    stdemo::PlayView view;
    auto line = [&view](const FeelLab& lab, stdemo::PlayVerb verb) -> const stdemo::PlayHelpLine* {
        stdemo::play_view(lab, view);
        for (std::int32_t i = 0; i < view.hud.help_count; ++i) {
            if (view.hud.help[static_cast<std::size_t>(i)].verb == verb) return &view.hud.help[static_cast<std::size_t>(i)];
        }
        return nullptr;
    };
    for (const bool owned : {false, true}) {
        stdemo::Strip strip;
        std::vector<std::string> m;
        s.expect(load_strip(t, strip, m), "the rows and the arena's \"requires\" read" + (m.empty() ? std::string() : ": " + m[0]));
        FeelLab lab;
        st::Gear g;
        if (owned) g.abilities = st::ability_bit(st::AbilityId::SlowParry) | st::ability_bit(st::AbilityId::Seal);
        lab.set_gear(g);
        lab.init(strip, st::feel_defaults(), "");
        wait(lab, 2);
        // (each line read before the next view: the pointers are into the view)
        const stdemo::PlayHelpLine* slow = line(lab, stdemo::PlayVerb::Slow);
        const bool slow_shown = slow != nullptr;
        const bool slow_text = slow != nullptr && slow->why == stdemo::PlayHelpWhy::Taught && slow->keys == "Sol t\xC4\xB1k (son anda)" &&
                               slow->tr == "a\xC4\x9F\xC4\xB1r \xC3\xA7" "ekim" && slow->en == "slow parry";
        lab.restart(lab.numbers(), lab.preset(), st::Vec2{212.0f, 0.0f});
        wait(lab, 2);
        const bool slow_in_dungeon = line(lab, stdemo::PlayVerb::Slow) != nullptr;
        const stdemo::PlayHelpLine* seal = line(lab, stdemo::PlayVerb::Seal);
        if (!owned) {
            s.expect(!slow_shown && seal == nullptr, "not owned: neither is taught");
            continue;
        }
        s.expect(slow_shown && slow_text, "owned: the slow's line in the street (Sol tik (son anda)  agir cekim / slow parry)");
        s.expect(!slow_in_dungeon, "the slow's row is the street's: not in the dungeon");
        s.expect(seal != nullptr && seal->why == stdemo::PlayHelpWhy::Taught && seal->keys == "M\xC3\xBCh\xC3\xBCr" &&
                     seal->tr == "bek\xC3\xA7ilerin kap\xC4\xB1s\xC4\xB1n\xC4\xB1 a\xC3\xA7" "ar" && seal->en == "opens the keepers' gate",
                 "owned: the seal's line before its gate (Muhur  bekcilerin kapisini acar / opens the keepers' gate)");
        // through the gate: the fight begins, the seal is learned and its line fades
        bool woke = false;
        for (std::int32_t i = 0; i < 900 && !woke; ++i) {
            run(lab, 1, 1.0f, "");
            woke = guardian_woke(lab);
        }
        s.expect(woke && lab.play().verb_uses(stdemo::PlayVerb::Seal) == 1 && lab.play().verb_learned_at(stdemo::PlayVerb::Seal) > 0u,
                 "the gate let her in: the guardian woke, the seal learned in one (" + st::fmt_int(lab.play().verb_uses(stdemo::PlayVerb::Seal)) +
                     " use)");
        wait(lab, 130);
        s.expect(line(lab, stdemo::PlayVerb::Seal) == nullptr, "learned: its line gone inside the row");
    }
}

// Items 1 - 5: the first combat record on the tests' strip - lamp_b's checkpoint, the moth and the beetle met with the
// staff, her light out, her wake at the lamp, a second try - played twice to the same text, its record replaying byte for
// byte to the pinned digest in every configuration.
// Pinned (engineer A, 2026-12-01; native/demo/Makefile DIGEST_PLAY_FIRST): every configuration plays it to this digest.
// Re-made by the balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md; make
// play_record): the strip carries the Saatli guardian's arena, and her wake resets it to its new full health (110, was
// 135), which the digest folds; the same keys, the same 3303 steps. It was c43c834bfb2b6dff.
constexpr std::uint64_t first_record_digest = 0xb21dbfb04542e09eull;

std::string play_first_record(FeelLab& lab, Watch& w) {
    make_lab(lab, ProbeOpts{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "script");
    g_watch = &w;
    light(lab, 10.0f);
    lab.mark("checkpoint");
    // to the moth: up-slashes when it dives at her, combos at the beetle, until her light goes out
    walk_to(lab, 27.5f);
    for (std::int32_t round = 0; round < 60 && w.woke == 0; ++round) {
        const st::CombatWorld& cw = lab.play().world();
        const st::Foe& moth = cw.foes[0];
        const st::Foe& beetle = cw.foes[1];
        const float her_x = lab.body().pos.x;
        if (st::foe_alive(moth) && std::fabs(moth.pos.x - her_x) < 2.2f) {
            face(lab, moth.pos.x > her_x ? 1 : -1);
            run(lab, 1, 0.0f, moth.pos.y > lab.body().pos.y + 1.6f ? "UX" : "X");
            wait(lab, 24);
        } else if (st::foe_alive(beetle) && std::fabs(beetle.pos.x - her_x) < 2.0f) {
            face(lab, beetle.pos.x > her_x ? 1 : -1);
            run(lab, 1, 0.0f, "X");
            wait(lab, 20);
        } else {
            run(lab, 20, 1.0f, "");
        }
    }
    lab.mark("woke");
    // the second life: the beetle from above (a pogo meets no armour: 5.6's ways in), three tries
    walk_to(lab, 34.0f);
    for (std::int32_t attempt = 0; attempt < 3 && lab.play().her().act != st::HerAct::LightOut; ++attempt) {
        for (std::int32_t i = 0; i < 400; ++i) {
            const float dx = lab.play().world().foes[1].pos.x - lab.body().pos.x;
            if (dx > 0.8f && dx < 2.2f) break;
            step(lab, keys(dx > 2.2f ? 0.3f : -0.3f, "", false));
        }
        run(lab, 1, 1.0f, "J");
        bool pressed = false;
        for (std::int32_t i = 0; i < 120; ++i) {
            const float dx = lab.play().world().foes[1].pos.x - lab.body().pos.x;
            if (!pressed && lab.body().vel.y < 0.0f && std::fabs(dx) < 0.5f) {
                run(lab, 1, 0.0f, "DX");
                pressed = true;
                continue;
            }
            step(lab, keys(pressed ? 0.0f : (dx > 0.0f ? 0.6f : -0.6f), pressed ? "D" : "j", false));
            if (lab.body().phase != st::BodyPhase::Airborne && i > 5) break;
        }
        wait(lab, 30);
    }
    walk_to(lab, 30.0f);
    lab.mark("end");
    g_watch = nullptr;
    lab.set_recorder(nullptr, false);
    return rec.text(stdemo::lab_digest(lab));
}

void test_first_record(Suite& s) {
    FeelLab a;
    Watch w;
    const std::string text = play_first_record(a, w);
    s.expect(w.count(st::CombatEventKind::Checkpoint) >= 1, "the checkpoint at lamp_b");
    s.expect(w.hits_moth >= 1, "the moth hit (" + st::fmt_int(w.hits_moth) + ")");
    s.expect(w.hits_beetle >= 1 && w.count(st::CombatEventKind::Blocked) >= 1,
             "the beetle: its front armour blocks the staff, a pogo from above hits it (" + st::fmt_int(w.hits_beetle) + " hits, " +
                 st::fmt_int(w.count(st::CombatEventKind::Blocked)) + " blocked)");
    s.expect(w.count(st::CombatEventKind::LightOut) == 1 && w.woke == 1, "her light out once, her wake once");
    FeelLab b;
    Watch w2;
    s.expect(play_first_record(b, w2) == text, "played twice: the same record, byte for byte");
    if (!g_record_out.empty()) s.expect(write_file(g_record_out, text), "the record written to " + g_record_out);
    if (!g_probe_out.empty()) s.expect(write_file(g_probe_out, probe_text(ProbeOpts{})), "its probe written to " + g_probe_out);
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(text, r, err), "it parses (" + err.message + ")");
    FeelLab c;
    make_lab(c, ProbeOpts{});
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, c, 0.0f, why), "it replays (" + why + ")");
    while (!rp.finished()) rp.step(c, nullptr);
    s.expect(rp.finish(c) && rp.marks_bad() == 0 && rp.event_mismatches() == 0, "byte for byte");
    out("  first combat record: " + st::fmt_int(r.step_count) + " steps, " + st::fmt_int(w.hits_moth) + " hits on the moth, " +
        st::fmt_int(w.hits_beetle) + " on the beetle (" + st::fmt_int(w.count(st::CombatEventKind::Blocked)) + " blocked), " +
        st::fmt_int(w.count(st::CombatEventKind::Hurt)) + " hurts, her light out " + st::fmt_int(w.count(st::CombatEventKind::LightOut)) +
        ", woke " + st::fmt_int(w.woke) + ", digest " + stdemo::replay_hex(r.final_digest) + "\n");
    s.expect(r.final_digest == first_record_digest,
             "its digest is the pinned one (" + stdemo::replay_hex(r.final_digest) + ")");
}

}  // namespace

int main(int argc, char** argv) {
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            g_data_dir = argv[++i];
        } else if (a == "--record" && i + 1 < argc) {
            g_record_out = argv[++i];
        } else if (a == "--probe-out" && i + 1 < argc) {
            g_probe_out = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    struct Test {
        const char* name;
        void (*fn)(Suite&);
    };
    const Test tests[] = {
        {"off_nothing_runs", test_off_nothing_runs},
        {"data_reads", test_data_reads},
        {"data_refused", test_data_refused},
        {"chapters_seams_and_townspeople", test_chapters_seams_and_townspeople},
        {"gate_without_limit", test_gate_without_limit},
        {"updraft_is_data", test_updraft_is_data},
        {"dash_is_the_body", test_dash_is_the_body},
        {"checkpoint_heals_once", test_checkpoint_heals_once},
        {"death_and_wake", test_death_and_wake},
        {"back_to_the_lamp", test_back_to_the_lamp},
        {"breath_and_hitstop", test_breath_and_hitstop},
        {"geometry", test_geometry},
        {"interact_and_regions", test_interact_and_regions},
        {"frame_report", test_frame_report},
        {"screen_and_forge", test_screen_and_forge},
        {"record_format_5", test_record_format_5},
        {"bell_rings_after_its_guardian", test_bell_rings_after_its_guardian},
        {"turning_platforms", test_turning_platforms},
        {"arena_waits_for_her_floor", test_arena_waits_for_her_floor},
        {"charm_in_a_niche", test_charm_in_a_niche},
        {"echo_button", test_echo_button},
        {"help_abilities", test_help_abilities},
        {"view_niches_and_floors", test_view_niches_and_floors},
        {"view_rod", test_view_rod},
        {"help_slow_and_seal", test_help_slow_and_seal},
        {"first_record", test_first_record},
    };
    Suite s;
    std::int32_t run_count = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) continue;
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(std::string(s.fails == before ? "  ok   " : "  FAIL ") + t.name + "\n");
        ++run_count;
    }
    out(std::string("play ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run_count) + " tests, " + st::fmt_int(s.checks) +
        " checks, " + st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
