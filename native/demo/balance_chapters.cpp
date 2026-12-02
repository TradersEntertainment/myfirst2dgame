// balance_chapters.cpp - the balance designer's check of the rework's fights where the player meets them (2026-12-02):
// every keeper and every memory guardian IN ITS CHAPTER'S ARENA (Content/Sunturn/Data/probe_feel.json, probe_chapter2 -
// 5.json), played through the game's own loop (stdemo::FeelLab with st_play's LabPlay: the body, the strike, the fight,
// Lokum, the hit-stop), by the play check's players (native/sandbox/play_check_players.h: naive, masher, competent) and
// by a few exploit probes of its own, over seeds; and the street's foe groups of each chapter's act 3 played by a
// competent foes player (the combat lab's, test_combat_lab.cpp FoesPlayer, copied here with a climb of its own).
//
// What a fight is here: the chapter file read as the shell reads it, every foe of the layout removed (the fight is
// measured alone: she would have met them before the arena), her gear the one the chapter assumes at that point (its
// route's header "# gear" / "# abilities", the chapter's bot record names the same; the keeper's fight adds the ability
// its dungeon's Memory Bell gave), the regions' seed set per seed, her vessel full, and she starts at the arena's door
// (1.5 m outside the gate on its entry side, on its floor). She walks in until the gates rise; then the player plays.
// A fight ends when the keeper is beaten (+30 steps), when her light goes out (+10) or at the time limit (5 minutes).
// Its length is counted in the lab's steps (hit-stop steps included: the loop's time) from the gates rising.
//
// Players (play_check_players.h, unchanged):
//   competent  the play check's: reads an attack a human's reaction after it begins, parries with a timing error,
//              dodges what it does not parry in her real body, sends projectiles back, punishes only in openings, pours
//              combos and the wave into a kneel, heals when nothing can reach her for a focus's length
//   naive      walks up and presses the strike whenever her strike is free
//   masher     the same, pressing on every step
// Exploit probes (here):
//   greedy     the competent player striking into every tell it can prove safe (play check --greedy)
//   stand@k    walks to spot k of the arena (0: against the near gate, 1: 2 m in, 2: the middle, 3: 2 m from the far
//              gate, 4: against it) and never moves again; strikes (or up-slashes) whenever the keeper is in reach
//   pogo       rides the keeper: jumps beside it and pogoes on it whenever falling over it, steering to its centre
//   dasher     dashes through the keeper whenever the dash is ready (Kor Atilmasi: no hit during it), mashes otherwise
//   jumper     jumps whenever grounded and mashes the air slash toward the keeper
//
// Usage (from native/demo; built by `make balance`):
//   balance_chapters [--data <dir>] [--routes <dir>] [--fights k1,g1,...|all] [--players p1,p2,...|all|core|exploits]
//                    [--seeds n] [--seed-from s] [--max-steps n] [--streets] [--no-fights] [--lines] [--log]
//   --data     Content/Sunturn/Data (default ../../Sunturn/Content/Sunturn/Data): the chapters, combat.json, gear.json
//   --routes   the chapters' routes (default .): chapter<n>_route.txt, their headers name the gear
//   --fights   k<n> keeper of chapter n, g<n> its guardian (default all ten)
//   --players  default core (competent, naive, masher); exploits = greedy, stand@0 - 4, pogo, dasher, jumper
//   --seeds    8 (seeds 1 - 8), --seed-from 1
//   --streets  also the act-3 foe groups of every chapter (the competent foes player, --seeds seeds each): the street's
//              foes past the dungeon's seam house joined while less than 6 m apart, each group alone (no keeper, the
//              level's hazards left out: what she loses is the foes' doing), she starts 5 m before it on its floor
//   --lines    one line per fight (else only the tables)
//   --log      every blow (where the keeper and she stand) and every hurt (by what), parry, kneel and phase
// Output: Markdown tables (the balance report's), one per fight with its attacks, then a summary.
// The regions' seed of seed s in chapter n is 1000 n + s (the keeper's choices), the competent player's own Rng s.
// To try a data change: a scratch folder holding links to Data's files and an edited combat.json, then --data there
// (the tool hands the lab that folder's combat.json and gear.json; both must be there).
//
// Deterministic: every number comes from the lab's integer steps and the seeds; the clock is never read.
// Native only: a tool (not core, never in Unreal), written like its neighbours (no exceptions, no RTTI, snake_case).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_combat.h"
#include "Core/st_feel.h"
#include "Core/st_gear.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"
#include "st_feel_lab.h"
#include "st_play.h"
// the play check's players (native/sandbox): they name the core's headers by their own names (the core's folder is on
// this file's include path: native/demo/Makefile)
#include "st_boss.h"
#include "st_foes.h"
#include "st_rng.h"
#include "play_check_players.h"

namespace {

using stdemo::FeelLab;
using stdemo::LabInput;
using stplayers::Keys;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
    std::fflush(stdout);
}

std::string f1(double v) { return st::fmt_fixed(v, 1); }
std::string f2(double v) { return st::fmt_fixed(v, 2); }
std::string i2s(std::int64_t v) { return st::fmt_int(v); }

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

// =================================================================================================
// The game as the players read it (play_check_players.h's interface, the combat lab test's adapter)
// =================================================================================================

struct LabGame {
    const FeelLab* lab = nullptr;
    const st::BodyMotion& body() const { return lab->body(); }
    const st::BodyTuning& tuning() const { return lab->tuning(); }
    const st::Collision& collision() const { return lab->strip().collision; }
    const st::LaleCombat& her() const { return lab->play().her(); }
    const st::CombatWorld& world() const { return lab->play().world(); }
    const st::CombatData& data() const { return lab->play().data(); }
    const st::CombatMods& mods() const { return lab->play().mods(); }
    const st::StrikeState& strike() const { return lab->strike(); }
    const st::FeedbackState& feedback() const { return lab->feedback(); }
    std::uint32_t steps() const { return lab->play().chapter_steps(); }
};

// The players' keys as the lab's input (a move snapped to a full key, as the play check snaps it).
LabInput lab_input(const Keys& k) {
    LabInput in;
    in.move = k.move > 0.0f ? 1.0f : (k.move < 0.0f ? -1.0f : 0.0f);
    in.up_held = k.up;
    in.down = k.down;
    in.jump_pressed = k.jump_pressed;
    in.jump_held = k.jump_held || k.jump_pressed;
    in.strike_pressed = k.strike_pressed;
    in.strike_held = k.strike_pressed;
    in.dash_pressed = k.dash_pressed;
    in.focus_held = k.focus_held;
    in.wave_pressed = k.wave_pressed;
    in.lokum_pressed = k.lokum_pressed;
    in.cap_pressed = k.cap_pressed;
    in.cap_held = k.cap_held || k.cap_pressed;
    return in;
}

// =================================================================================================
// The chapters: their files, the gear each assumes, the arenas
// =================================================================================================

struct Chapter {
    std::int32_t n = 0;
    std::string stem;                     // probe_feel, probe_chapter2 ...
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    st::Gear gear;                        // what the route's header names (the chapter's start)
    st::AbilityId bell = st::AbilityId::EmberDash;   // what its dungeon's Memory Bell gives
    bool has_bell = false;
    bool ok = false;
};

// The route's header: "# gear staff <n> vessel <n> shell <n>" and "# abilities <key> ..." (chapter_bot.cpp's reading).
void read_route_gear(const std::string& text, st::Gear& g) {
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t e = text.find('\n', at);
        if (e == std::string::npos) e = text.size();
        const std::string line = text.substr(at, e - at);
        at = e + 1;
        if (line.rfind("# gear ", 0) == 0) {
            const char* names[3] = {"staff ", "vessel ", "shell "};
            for (std::size_t k = 0; k < 3; ++k) {
                const std::size_t p = line.find(names[k]);
                if (p != std::string::npos) {
                    g.levels[k] = static_cast<std::int32_t>(std::strtol(line.c_str() + p + std::strlen(names[k]), nullptr, 10));
                }
            }
        } else if (line.rfind("# abilities ", 0) == 0) {
            std::size_t p = 12;
            while (p < line.size()) {
                std::size_t q = line.find(' ', p);
                if (q == std::string::npos) q = line.size();
                const std::string key = line.substr(p, q - p);
                st::AbilityId a = st::AbilityId::EmberDash;
                if (!key.empty() && st::ability_from_key(key, a)) g.abilities |= st::ability_bit(a);
                p = q + 1;
            }
        }
    }
}

std::string g_data = "../../Sunturn/Content/Sunturn/Data";
std::string g_routes = ".";
std::string g_combat_text;
std::string g_gear_text;

bool load_chapter(std::int32_t n, Chapter& c) {
    c.n = n;
    c.stem = n == 1 ? std::string("probe_feel") : "probe_chapter" + i2s(n);
    std::string text;
    if (!read_file(g_data + "/" + c.stem + ".json", text)) {
        out("cannot read " + g_data + "/" + c.stem + ".json\n");
        return false;
    }
    std::vector<std::string> m;
    if (!stdemo::read_probe_feel(text, c.strip, c.cam, m)) {
        out(c.stem + ".json does not read: " + (m.empty() ? std::string("?") : m[0]) + "\n");
        return false;
    }
    c.strip.probe = c.stem;
    std::string route;
    if (read_file(g_routes + "/chapter" + i2s(n) + "_route.txt", route)) read_route_gear(route, c.gear);
    for (const stdemo::PlayRegion& r : c.strip.play.regions) {
        if (r.bell.present) {
            c.has_bell = true;
            c.bell = r.bell.ability;
        }
    }
    c.ok = true;
    return true;
}

std::string gear_text(const st::Gear& g) {
    std::string s = "staff " + i2s(g.levels[0]) + ", vessel " + i2s(g.levels[1]) + ", shell " + i2s(g.levels[2]);
    std::string ab;
    for (std::int32_t a = 0; a < static_cast<std::int32_t>(st::AbilityId::Count); ++a) {
        if ((g.abilities & st::ability_bit(static_cast<st::AbilityId>(a))) != 0u) {
            ab += (ab.empty() ? "" : " ") + std::string(st::ability_key(static_cast<st::AbilityId>(a)));
        }
    }
    return s + "; " + (ab.empty() ? std::string("no abilities") : ab);
}

// One fight to measure.
struct FightDef {
    std::string key;                      // k1 .. k5, g1 .. g5
    std::int32_t chapter = 1;
    bool guardian = false;
    st::ArenaDef arena;
    st::Gear gear;
    st::Vec2 door;                        // where she starts (outside the gate on its entry side)
    std::int32_t inward = 1;              // the way into the arena from the door
};

bool make_fight(const Chapter& c, bool guardian, FightDef& f) {
    const stdemo::PlayChapter& p = c.strip.play;
    // the arena of the street region ("arena") or of the dungeon region ("guardian"): by its keeper's kind
    for (const st::ArenaDef& a : p.arenas) {
        bool is_guardian = a.keeper.rfind("muhafiz_", 0) == 0;
        if (is_guardian != guardian) continue;
        f.arena = a;
        f.chapter = c.n;
        f.guardian = guardian;
        f.key = std::string(guardian ? "g" : "k") + i2s(c.n);
        f.gear = c.gear;
        // the keeper of act 3 comes after the dungeon: the bell's ability is hers (V: the seal opens its gate)
        if (!guardian && c.has_bell) f.gear.abilities |= st::ability_bit(c.bell);
        const bool from_west = std::fabs(a.enter_x - a.x0) <= std::fabs(a.enter_x - a.x1);
        f.inward = from_west ? 1 : -1;
        f.door = st::Vec2{from_west ? a.x0 - 1.5f : a.x1 + 1.5f, a.floor_y};
        return true;
    }
    return false;
}

// =================================================================================================
// Exploit probes (deterministic, no rng)
// =================================================================================================

const st::KeeperDef* keeper_def_of(const LabGame& g) { return stplayers::keeper_def(g); }

bool keeper_in_reach(const LabGame& g, st::StrikeMove mv, std::int32_t face) {
    const st::KeeperDef* d = keeper_def_of(g);
    if (d == nullptr) return false;
    std::array<st::Box2, st::combat_max_hurt_boxes> hurt = {};
    const std::int32_t n = st::keeper_hurt_boxes(g.world().keeper, *d, hurt);
    const st::Box2 sbox = stplayers::strike_box_now(g, mv, face, g.body().pos);
    for (std::int32_t i = 0; i < n; ++i) {
        if (st::boxes_overlap(sbox, hurt[static_cast<std::size_t>(i)])) return true;
    }
    return false;
}

struct Exploit {
    std::string kind;                     // stand, pogo, dasher, jumper
    float spot_x = 0.0f;                  // stand: where
    bool settled = false;                 // stand: arrived
    std::int32_t jump_hold = 0;
    std::int32_t since_bounce = 0;

    Keys step(const LabGame& g) {
        Keys k;
        const st::BodyMotion& b = g.body();
        const st::KeeperState& kp = g.world().keeper;
        if (g.her().act == st::HerAct::LightOut) return k;
        if (kp.stage == st::KeeperStage::Defeated || kp.stage == st::KeeperStage::Done) return k;
        if (g.feedback().freeze_left > 0) {
            if (jump_hold > 0) k.jump_held = true;
            return k;
        }
        const float hx = b.pos.x;
        const float kx = kp.feet.x;
        const std::int32_t to_k = kx >= hx ? 1 : -1;
        const bool grounded = st::body_grounded(b);
        const bool free = stplayers::can_strike(g);
        if (jump_hold > 0) {
            --jump_hold;
            k.jump_held = true;
        }
        if (kind == "stand") {
            if (!settled) {
                const float dx = spot_x - hx;
                if (std::fabs(dx) > 0.15f) {
                    k.move = dx > 0.0f ? 1.0f : -1.0f;
                    return k;
                }
                settled = true;
            }
            // turn toward it (a one-step tap), strike when it is in reach
            if (free && b.facing != to_k && std::fabs(kx - hx) > 0.3f) {
                k.move = static_cast<float>(to_k) * 0.2f;
                return k;
            }
            if (free && keeper_in_reach(g, st::StrikeMove::Combo1, b.facing)) {
                k.strike_pressed = true;
            } else if (free && keeper_in_reach(g, st::StrikeMove::UpSlash, b.facing)) {
                k.strike_pressed = true;
                k.up = true;
            }
            return k;
        }
        if (kind == "pogo") {
            ++since_bounce;
            const float dx = kx - hx;
            // steer over its centre
            if (std::fabs(dx) > 0.15f) k.move = dx > 0.0f ? 1.0f : -1.0f;
            if (grounded) {
                if (std::fabs(dx) < 1.6f && free) {
                    k.jump_pressed = true;
                    k.jump_held = true;
                    jump_hold = 40;
                }
                return k;
            }
            // falling: the pogo (down + strike); the double jump at the apex of the first jump when it is still low
            if (b.vel.y < 0.0f && free) {
                k.down = true;
                k.strike_pressed = true;
            }
            return k;
        }
        if (kind == "dasher") {
            const float dist = std::fabs(kx - hx);
            if (dist < 3.5f && dist > 0.3f && st::combat_dash_allowed(g.her()) && b.dash_cooldown_left == 0 && grounded) {
                k.move = static_cast<float>(to_k);
                k.dash_pressed = true;
                return k;
            }
            if (dist > 1.6f) k.move = static_cast<float>(to_k);
            else if (b.facing != to_k) k.move = static_cast<float>(to_k);
            if (dist < 2.4f) k.strike_pressed = true;
            return k;
        }
        if (kind == "jumper") {
            const float dist = std::fabs(kx - hx);
            if (dist > 1.2f) k.move = static_cast<float>(to_k);
            if (grounded && jump_hold == 0) {
                k.jump_pressed = true;
                k.jump_held = true;
                jump_hold = 30;
            }
            if (!grounded && dist < 2.6f) k.strike_pressed = true;
            return k;
        }
        return k;
    }
};

// =================================================================================================
// One fight
// =================================================================================================

struct AttackStat {
    std::string id;
    std::int32_t uses = 0;
    std::int32_t hits = 0;                // Hurt events it caused (its boxes; its projectiles: by kind below)
    std::int32_t flames = 0;
    std::int32_t parried = 0;
    std::int32_t antic_min = 1 << 30;     // steps from its first tell to its first active step (the anticipation)
    std::int32_t antic_max = 0;
};

struct Result {
    std::string fight;
    std::string player;
    std::int32_t seed = 0;
    std::int32_t outcome = 0;             // 1 won, -1 lost, 0 time out, -2 never began
    double secs = 0.0;
    std::int32_t flames_lost = 0;
    std::int32_t hurt = 0;
    std::int32_t golden = 0;
    std::int32_t parries = 0;
    std::int32_t parry_tries = 0;
    std::int32_t kneels = 0;
    std::int32_t heals = 0;
    double dmg = 0.0;
    double dmg_kneel = 0.0;
    double dealt_frac = 0.0;              // of its health
    double frozen_s = 0.0;                // hit-stop inside the fight
    std::int32_t phases = 0;
    std::vector<AttackStat> attacks;      // per attack of its def
    std::array<std::int32_t, st::projectile_kind_count> proj_hits = {};
    std::int32_t other_hits = 0;
    std::uint64_t digest = 0;
};

bool g_log = false;

Result play_fight(const Chapter& c, const FightDef& f, const std::string& player, std::int32_t seed, std::int32_t max_steps) {
    Result r;
    r.fight = f.key;
    r.player = player;
    r.seed = seed;
    stdemo::Strip strip = c.strip;
    strip.play.layout.foes.clear();       // the fight alone (she met the street's foes before its door)
    FeelLab lab;
    std::vector<std::string> dm;
    if (!lab.set_play_texts(g_combat_text, g_gear_text, dm)) {
        out("combat.json / gear.json: " + (dm.empty() ? std::string("?") : dm[0]) + "\n");
        r.outcome = -2;
        return r;
    }
    lab.init(strip, st::feel_defaults(), "");
    lab.set_camera_params(c.cam);
    lab.set_gear(f.gear);
    lab.set_play_seed(static_cast<std::uint64_t>(1000 * c.n + seed));
    lab.restart(st::feel_defaults().body, "", f.door);
    LabGame g{&lab};
    const st::KeeperDef* kd = nullptr;
    stplayers::Competent comp;
    stplayers::Stats stats;
    comp.st = &stats;
    comp.o.sigma = 2.0f;
    comp.o.steady = player != "greedy";
    comp.m.rng.seed(static_cast<std::uint64_t>(seed), 0x706c6179ull);   // "play", as the play check seeds it
    Exploit ex;
    const float a0 = f.arena.x0;
    const float a1 = f.arena.x1;
    if (player.rfind("stand@", 0) == 0) {
        ex.kind = "stand";
        const std::int32_t spot = std::atoi(player.c_str() + 6);
        const float near_gate = f.inward > 0 ? a0 : a1;
        const float far_gate = f.inward > 0 ? a1 : a0;
        const float in = static_cast<float>(f.inward);
        const float xs[5] = {near_gate + in * 0.6f, near_gate + in * 2.0f, 0.5f * (a0 + a1), far_gate - in * 2.0f, far_gate - in * 0.6f};
        ex.spot_x = xs[st::clamp_of(spot, 0, 4)];
    } else if (player == "pogo" || player == "dasher" || player == "jumper") {
        ex.kind = player;
    }
    std::int32_t began = -1;
    std::int32_t won = -1;
    std::int32_t lost = -1;
    std::int32_t frozen = 0;
    // per attack instance
    std::int32_t last_attack = -1;
    st::KeeperStage last_stage = st::KeeperStage::Waiting;
    std::int32_t last_stage_steps = 0;
    bool active_seen = false;
    std::vector<st::Projectile> before;
    for (std::int32_t i = 0; i < max_steps; ++i) {
        Keys k;
        if (began < 0) {
            // walk in until the gates rise
            k.move = static_cast<float>(f.inward);
            if (i > 2400) {
                r.outcome = -2;
                break;
            }
        } else if (player == "naive" || player == "masher") {
            k = stplayers::naive_keys(g, player == "masher");
        } else if (player == "competent" || player == "greedy") {
            k = comp.step(g);
        } else {
            k = ex.step(g);
        }
        // what was in flight before the step (a projectile that hurt her is gone after it)
        before.clear();
        for (const st::Projectile& p : g.world().projectiles) {
            if (p.live && p.faction == st::Faction::Foe) before.push_back(p);
        }
        const st::Box2 her_box = st::her_hurt_box(g.body(), g.tuning());
        lab.step(lab_input(k));
        const stdemo::PlayStepReport& rep = lab.play().report();
        if (rep.frozen && began >= 0 && won < 0 && lost < 0) ++frozen;
        if (kd == nullptr) kd = keeper_def_of(g);
        if (rep.world_step) {
            const st::KeeperState& kn = g.world().keeper;
            if (kd != nullptr && r.attacks.empty()) {
                for (const st::AttackDef& a : kd->attacks) {
                    AttackStat s;
                    s.id = a.id;
                    r.attacks.push_back(s);
                }
            }
            // a new attack instance; its first active step (the anticipation)
            if (kn.stage == st::KeeperStage::Attacking && kn.attack >= 0 && static_cast<std::size_t>(kn.attack) < r.attacks.size()) {
                const bool fresh = last_stage != st::KeeperStage::Attacking || kn.attack != last_attack || kn.stage_steps < last_stage_steps;
                if (fresh) {
                    ++r.attacks[static_cast<std::size_t>(kn.attack)].uses;
                    active_seen = false;
                }
                const st::AttackDef& ad = kd->attacks[static_cast<std::size_t>(kn.attack)];
                if (!active_seen && kn.beat >= 0 && static_cast<std::size_t>(kn.beat) < ad.beats.size() &&
                    ad.beats[static_cast<std::size_t>(kn.beat)].kind == st::BeatKind::Active) {
                    active_seen = true;
                    if (g_log) {
                        out("    " + f2(static_cast<double>(i + 1) / 120.0) + " s " + ad.id + " blow: keeper x " + f2(static_cast<double>(kn.feet.x)) +
                            " lift " + f2(static_cast<double>(kn.lift)) + " facing " + i2s(kn.facing) + "; her x " + f2(static_cast<double>(g.body().pos.x)) +
                            " y " + f2(static_cast<double>(g.body().pos.y)) + " facing " + i2s(g.body().facing) + " act " +
                            std::string(st::her_act_name(g.her().act)) + "\n");
                    }
                    AttackStat& s = r.attacks[static_cast<std::size_t>(kn.attack)];
                    s.antic_min = st::min_of(s.antic_min, kn.stage_steps - 1);
                    s.antic_max = st::max_of(s.antic_max, kn.stage_steps - 1);
                }
            }
            last_stage = kn.stage;
            last_attack = kn.attack;
            last_stage_steps = kn.stage_steps;
            const st::CombatOut& o = lab.play().out();
            for (std::int32_t e = 0; e < o.events.count; ++e) {
                const st::CombatEvent& ev = o.events.items[static_cast<std::size_t>(e)];
                switch (ev.kind) {
                    case st::CombatEventKind::KeeperBegan:
                        if (began < 0) began = i + 1;
                        break;
                    case st::CombatEventKind::KeeperDefeated:
                        if (won < 0) won = i + 1;
                        break;
                    case st::CombatEventKind::LightOut:
                        if (lost < 0) lost = i + 1;
                        break;
                    case st::CombatEventKind::GoldenShell: ++r.golden; break;
                    case st::CombatEventKind::KeeperKneel: ++r.kneels; break;
                    case st::CombatEventKind::KeeperPhase: ++r.phases; break;
                    case st::CombatEventKind::FocusHealed: ++r.heals; break;
                    case st::CombatEventKind::Parried:
                        ++r.parries;
                        if (kn.attack >= 0 && static_cast<std::size_t>(kn.attack) < r.attacks.size()) ++r.attacks[static_cast<std::size_t>(kn.attack)].parried;
                        break;
                    case st::CombatEventKind::Hurt: {
                        ++r.hurt;
                        r.flames_lost += static_cast<std::int32_t>(ev.amount);
                        const st::HitSource src = static_cast<st::HitSource>(ev.detail);
                        if (src == st::HitSource::FoeAttack && kn.attack >= 0 && static_cast<std::size_t>(kn.attack) < r.attacks.size()) {
                            AttackStat& s = r.attacks[static_cast<std::size_t>(kn.attack)];
                            ++s.hits;
                            s.flames += static_cast<std::int32_t>(ev.amount);
                        } else if (src == st::HitSource::FoeProjectile) {
                            // the projectile that met her: the nearest one in flight before the step
                            std::int32_t best = -1;
                            float best_d = 1.0e9f;
                            for (std::size_t q = 0; q < before.size(); ++q) {
                                const st::Box2 pb = st::projectile_box(before[q]);
                                const float d = std::fabs(st::box_centre(pb).x - st::box_centre(her_box).x) +
                                                std::fabs(st::box_centre(pb).y - st::box_centre(her_box).y);
                                if (d < best_d) {
                                    best_d = d;
                                    best = static_cast<std::int32_t>(q);
                                }
                            }
                            if (best >= 0) ++r.proj_hits[static_cast<std::size_t>(before[static_cast<std::size_t>(best)].kind)];
                            else ++r.other_hits;
                        } else {
                            ++r.other_hits;
                        }
                        break;
                    }
                    case st::CombatEventKind::Hit:
                        if (ev.target == st::TargetKind::Keeper) {
                            r.dmg += static_cast<double>(ev.amount);
                            if (kn.stage == st::KeeperStage::Kneeling) r.dmg_kneel += static_cast<double>(ev.amount);
                        }
                        break;
                    default: break;
                }
                if (g_log && (ev.kind == st::CombatEventKind::Hurt || ev.kind == st::CombatEventKind::Parried ||
                              ev.kind == st::CombatEventKind::KeeperKneel || ev.kind == st::CombatEventKind::KeeperPhase ||
                              ev.kind == st::CombatEventKind::GoldenShell)) {
                    const std::string src = ev.kind == st::CombatEventKind::Hurt ? " by " + std::string(st::hit_source_name(static_cast<st::HitSource>(ev.detail))) : std::string();
                    out("    " + f2(static_cast<double>(i + 1) / 120.0) + " s " + std::string(st::combat_event_name(ev.kind)) + src + " (attack " +
                        (kn.attack >= 0 && kd != nullptr && static_cast<std::size_t>(kn.attack) < kd->attacks.size() ? kd->attacks[static_cast<std::size_t>(kn.attack)].id : std::string("-")) +
                        ", keeper " + std::string(st::keeper_stage_name(kn.stage)) + " " + f1(static_cast<double>(kn.health)) + ", her x " +
                        f2(static_cast<double>(g.body().pos.x)) + " y " + f2(static_cast<double>(g.body().pos.y)) + " flames " + i2s(g.her().flames) + ")\n");
                }
            }
        }
        if (won >= 0 && i + 1 >= won + 30) break;
        if (lost >= 0 && i + 1 >= lost + 10) break;
    }
    r.parry_tries = stats.parry_tries;
    if (r.outcome != -2) {
        if (began < 0) r.outcome = -2;
        else if (won >= 0) r.outcome = 1;
        else if (lost >= 0) r.outcome = -1;
        else r.outcome = 0;
    }
    const std::int32_t end = won >= 0 ? won : (lost >= 0 ? lost : max_steps);
    r.secs = began >= 0 ? static_cast<double>(end - began) / 120.0 : 0.0;
    r.frozen_s = static_cast<double>(frozen) / 120.0;
    if (kd != nullptr) r.dealt_frac = 1.0 - static_cast<double>(g.world().keeper.health) / static_cast<double>(kd->health);
    if (r.outcome == 1) r.dealt_frac = 1.0;
    r.digest = stdemo::lab_digest(lab);
    return r;
}

// =================================================================================================
// The street's act-3 foe groups: a competent foes player (test_combat_lab.cpp's FoesPlayer, copied, with a climb)
// =================================================================================================

struct FoesPlayer {
    stplayers::Mind m;
    stplayers::Stats stats;
    std::vector<stplayers::Frame> kf;
    std::vector<stplayers::ProjSeen> ps;
    float x_lo = -1.0e9f;
    float x_hi = 1.0e9f;
    std::int32_t behind = 0;
    std::int32_t climb_cool = 0;

    void see(const FeelLab& lab, const LabGame& g) {
        kf.assign(static_cast<std::size_t>(stplayers::see_ahead) + 1, stplayers::Frame{});
        ps.clear();
        const st::Box2 hb = st::her_hurt_box(g.body(), g.tuning());
        const st::Vec2 centre = st::box_centre(hb);
        const st::TerrainView terrain = st::terrain_of(g.collision(), g.tuning());
        const st::ProjectileTunings& pt = g.data().projectiles;
        auto follow = [&](st::Projectile q, std::int32_t from) {
            stplayers::ProjSeen s;
            s.kind = q.kind;
            s.reflectable = pt.kinds[static_cast<std::size_t>(q.kind)].reflectable;
            s.box.assign(static_cast<std::size_t>(stplayers::see_ahead) + 1, st::Box2{});
            s.on.assign(static_cast<std::size_t>(stplayers::see_ahead) + 1, 0u);
            for (std::int32_t t = from; t <= stplayers::see_ahead; ++t) {
                st::step_projectile(q, pt, terrain, centre);
                if (!q.live) break;
                s.box[static_cast<std::size_t>(t)] = st::projectile_box(q);
                s.on[static_cast<std::size_t>(t)] = st::projectile_active(q) ? 1u : 0u;
            }
            ps.push_back(s);
        };
        for (const st::Projectile& p : g.world().projectiles) {
            if (!p.live || p.faction != st::Faction::Foe) continue;
            follow(p, 1);
        }
        const st::CombatWorld& w = g.world();
        std::array<st::Foe, st::combat_max_foes> fs = w.foes;
        st::Rng rng = w.rng;
        st::FoeStepIn in;
        in.her_feet = g.body().pos;
        in.her_centre = centre;
        in.her_vel = st::Vec2{};
        in.her_grounded = st::body_grounded(g.body());
        in.terrain = terrain;
        in.lamps = &lab.world();
        in.pole = &lab.strike().pole;
        in.checkpoint_lamp = g.her().checkpoint_lamp;
        in.rng = &rng;
        for (std::int32_t t = 1; t <= stplayers::see_ahead; ++t) {
            stplayers::Frame& f = kf[static_cast<std::size_t>(t)];
            for (std::int32_t i = 0; i < w.foe_count; ++i) {
                st::Foe& fo = fs[static_cast<std::size_t>(i)];
                if (!st::foe_alive(fo) || std::fabs(fo.pos.x - g.body().pos.x) > 24.0f) continue;
                in.partner = fo.partner >= 0 && fo.partner < w.foe_count ? &fs[static_cast<std::size_t>(fo.partner)] : nullptr;
                in.step = g.body().step + static_cast<std::uint32_t>(t);
                st::FoeStepOut o;
                st::CombatEvents ev;
                st::step_foe(fo, g.data().foes, in, o, ev);
                for (std::int32_t b = 0; b < o.box_count && f.box_count < st::combat_max_attack_boxes; ++b) {
                    f.boxes[static_cast<std::size_t>(f.box_count)] = o.boxes[static_cast<std::size_t>(b)];
                    ++f.box_count;
                }
                for (std::int32_t s = 0; s < o.spawn_count; ++s) {
                    st::Projectile q;
                    st::projectile_init(q, o.spawns[static_cast<std::size_t>(s)], pt);
                    follow(q, t);
                }
            }
        }
    }

    std::int32_t target(const LabGame& g) const {
        const st::CombatWorld& w = g.world();
        std::int32_t best = -1;
        float best_d = 1.0e9f;
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
            if (!st::foe_alive(f) || f.pos.x < x_lo || f.pos.x > x_hi) continue;
            const float d = std::fabs(f.pos.x - g.body().pos.x) + 0.5f * std::fabs(f.pos.y - g.body().pos.y) + (f.aware ? 0.0f : 6.0f);
            if (d < best_d) {
                best_d = d;
                best = i;
            }
        }
        return best;
    }

    // Her feet after a plan of keys (her real body on the lab's collision), and whether a step of it was hit.
    st::Vec2 feet_after(const LabGame& g, const std::vector<Keys>& keys, std::int32_t& hit) const {
        std::vector<st::Box2> hb;
        stplayers::body_ahead(g, keys, hb);
        hit = stplayers::first_hit(g, kf, ps, hb, static_cast<std::int32_t>(keys.size()) - 1);
        st::BodyMotion b = g.body();
        for (std::size_t t = 1; t < keys.size(); ++t) {
            st::BodyInput bin;
            bin.move = keys[t].move;
            bin.jump_pressed = keys[t].jump_pressed;
            bin.jump_held = keys[t].jump_held || keys[t].jump_pressed;
            bin.dash_pressed = keys[t].dash_pressed && t == 1;
            st::BodyEvents ev;
            st::step_body(b, bin, g.tuning(), g.collision(), ev);
        }
        return b.pos;
    }

    Keys step(const FeelLab& lab) {
        LabGame g{&lab};
        Keys k;
        const st::BodyMotion& b = g.body();
        const st::LaleCombat& her = g.her();
        if (her.act == st::HerAct::LightOut) {
            m.plan.clear();
            m.parry_key = -1;
            return k;
        }
        if (g.feedback().freeze_left > 0) {
            if (m.jump_hold > 0) k.jump_held = true;
            if (her.act == st::HerAct::Focus) k.focus_held = true;
            return k;
        }
        if (m.jump_hold > 0) {
            --m.jump_hold;
            k.jump_held = true;
        }
        if (climb_cool > 0) --climb_cool;
        see(lab, g);
        const bool grounded = st::body_grounded(b);
        const float hx = b.pos.x;
        if (!m.plan.empty() && m.plan_at + 1 < m.plan.size()) {
            std::vector<Keys> rest(m.plan.begin() + static_cast<std::ptrdiff_t>(m.plan_at), m.plan.end());
            rest[0] = Keys{};
            for (std::size_t t = 1; t < rest.size(); ++t) {
                rest[t].dash_pressed = false;
                if (rest[t].jump_pressed && t == 1 && !grounded) rest[t].jump_pressed = false;
            }
            std::vector<st::Box2> hb;
            stplayers::body_ahead(g, rest, hb);
            if (stplayers::first_hit(g, kf, ps, hb, stplayers::plan_ahead) == 0) {
                const Keys o = m.plan[m.plan_at];
                ++m.plan_at;
                if (m.plan_at >= m.plan.size()) m.plan.clear();
                return o;
            }
            m.plan.clear();
        }
        m.plan.clear();
        if (her.act == st::HerAct::Focus) {
            std::vector<st::Box2> still;
            stplayers::body_ahead(g, stplayers::make_plan(0.0f, false, false, stplayers::see_ahead), still);
            const std::int32_t left = g.mods().focus_steps - her.act_steps + 4;
            const std::int32_t hit = stplayers::first_hit(g, kf, ps, still, stplayers::see_ahead);
            if (hit == 0 || hit > left) {
                k.focus_held = true;
                return k;
            }
        }
        std::vector<st::Box2> still;
        stplayers::body_ahead(g, stplayers::make_plan(0.0f, false, false, stplayers::see_ahead), still);
        const std::int32_t hit_still = stplayers::first_hit(g, kf, ps, still, stplayers::see_ahead);
        const std::int32_t inv = her.invulnerable_left;
        const st::Box2 hb_now = st::her_hurt_box(b, g.tuning());
        std::int32_t blow_t = 0;
        std::int32_t bx = -1;
        for (std::int32_t t = 1; t <= stplayers::parry_within && blow_t == 0; ++t) {
            const stplayers::Frame& f = kf[static_cast<std::size_t>(t)];
            for (std::int32_t i = 0; i < f.box_count; ++i) {
                if (st::boxes_overlap(f.boxes[static_cast<std::size_t>(i)].box, hb_now)) {
                    blow_t = t;
                    bx = i;
                    break;
                }
            }
        }
        const st::StrikeMove fwd = grounded ? st::StrikeMove::Combo1 : st::StrikeMove::AirSlash;
        const st::MoveTuning c1 = st::move_with_mods(st::move_tuning(g.data().moves, fwd), g.mods());
        const std::int32_t window = st::min_of(c1.active - 1 + st::max_of(0, g.mods().parry_window_add),
                                               g.data().her.parry_window_steps + st::max_of(0, g.mods().parry_window_add));
        if (blow_t > 0 && blow_t > inv) {
            const st::AttackBox& ab = kf[static_cast<std::size_t>(blow_t)].boxes[static_cast<std::size_t>(bx)];
            const std::int32_t key = ab.owner * 64 + ab.attack;
            const float src_x = st::box_centre(ab.box).x;
            const std::int32_t fc = src_x >= hx ? 1 : -1;
            bool up = false;
            bool fits = ab.hit.parryable && st::boxes_overlap(stplayers::strike_box_now(g, fwd, fc, b.pos), ab.box);
            if (ab.hit.parryable && !fits && st::boxes_overlap(stplayers::strike_box_now(g, st::StrikeMove::UpSlash, b.facing, b.pos), ab.box)) {
                fits = true;
                up = true;
            }
            if (fits && blow_t >= c1.startup + 1) {
                if (m.parry_key != key) {
                    m.parry_key = key;
                    const float aim = 0.4f * static_cast<float>(window) + 2.0f * stplayers::gauss(m.rng);
                    m.parry_age = static_cast<std::int32_t>(std::floor(aim + 0.5f));
                    m.parry_done = false;
                    ++stats.parry_tries;
                }
                const std::int32_t press_in = blow_t - c1.startup - m.parry_age;
                const bool free = her.act == st::HerAct::Free && lab.strike().phase == st::StrikePhase::Idle;
                if (!m.parry_done && press_in <= 1 && free) {
                    k.strike_pressed = true;
                    k.up = up;
                    if (b.facing != fc && !up) k.move = static_cast<float>(fc);
                    m.parry_done = true;
                    return k;
                }
                if (!m.parry_done && free) {
                    if (b.facing != fc && press_in > 2 && !up) k.move = static_cast<float>(fc);
                    return k;
                }
                if (her.act == st::HerAct::Strike) return k;
            }
        }
        {
            stplayers::Competent c;
            c.ps = ps;
            std::int32_t pi = -1;
            const std::int32_t proj_t = c.proj_contact(g, stplayers::see_ahead, pi);
            const bool free = her.act == st::HerAct::Free && lab.strike().phase == st::StrikePhase::Idle;
            if (proj_t > 0 && proj_t > inv && pi >= 0 && ps[static_cast<std::size_t>(pi)].reflectable && free) {
                bool up = false;
                std::int32_t fc = b.facing;
                if (c.reflect_now(g, pi, up, fc)) {
                    k.strike_pressed = true;
                    k.up = up;
                    if (!up && b.facing != fc) k.move = static_cast<float>(fc) * 0.2f;
                    ++stats.reflects;
                    return k;
                }
                if (proj_t > 12) return k;
            }
        }
        const std::int32_t ti = target(g);
        const st::Foe* tf = ti >= 0 ? &g.world().foes[static_cast<std::size_t>(ti)] : nullptr;
        const float tx = tf != nullptr ? tf->pos.x : hx;
        const std::int32_t to_t = tx >= hx ? 1 : -1;
        if (hit_still > 0 && hit_still <= stplayers::dodge_within) {
            const float away = static_cast<float>(-to_t);
            const float toward = static_cast<float>(to_t);
            struct Cand {
                std::vector<Keys> keys;
                float cost;
            };
            std::vector<Cand> cands;
            cands.push_back({stplayers::make_plan(0.0f, true, false, stplayers::plan_ahead), 1.0f});
            cands.push_back({stplayers::make_plan(away, false, false, stplayers::plan_ahead), 1.5f});
            cands.push_back({stplayers::make_plan(away, true, false, stplayers::plan_ahead), 2.0f});
            cands.push_back({stplayers::make_plan(toward, true, false, stplayers::plan_ahead), 2.5f});
            cands.push_back({stplayers::make_plan(toward, false, false, stplayers::plan_ahead), 2.0f});
            cands.push_back({stplayers::make_plan(away, false, true, stplayers::plan_ahead), 3.0f});
            cands.push_back({stplayers::make_plan(toward, false, true, stplayers::plan_ahead), 3.0f});
            cands.push_back({stplayers::make_plan(away, false, false, 24), 1.2f});
            cands.push_back({stplayers::make_plan(toward, false, false, 24), 1.8f});
            const Cand* best = nullptr;
            std::int32_t best_hit = 0;
            float best_cost = 1.0e9f;
            for (const Cand& c : cands) {
                std::vector<Keys> ks = c.keys;
                if (ks.size() < static_cast<std::size_t>(stplayers::plan_ahead) + 1) ks.resize(static_cast<std::size_t>(stplayers::plan_ahead) + 1);
                std::vector<st::Box2> hb;
                stplayers::body_ahead(g, ks, hb);
                const std::int32_t h = stplayers::first_hit(g, kf, ps, hb, stplayers::plan_ahead);
                const float end_x = st::box_centre(hb.back()).x;
                const float cost = c.cost + 0.3f * std::fabs(std::fabs(tx - end_x) - 2.5f);
                if (h == 0) {
                    if (best_hit != 0 || best == nullptr || cost < best_cost) {
                        best = &c;
                        best_hit = 0;
                        best_cost = cost;
                    }
                } else if (best == nullptr || (best_hit != 0 && h > best_hit)) {
                    best = &c;
                    best_hit = h;
                    best_cost = cost;
                }
            }
            if (best != nullptr && (best_hit == 0 || best_hit > hit_still)) {
                m.plan = best->keys;
                m.plan.resize(static_cast<std::size_t>(stplayers::plan_ahead) + 1);
                const Keys o = m.plan[1];
                m.plan_at = 2;
                if (o.dash_pressed) ++stats.dashes;
                if (o.jump_pressed) {
                    ++stats.jumps;
                    m.jump_hold = 0;
                }
                return o;
            }
        }
        const std::int32_t next_threat = hit_still == 0 ? stplayers::see_ahead + 1 : hit_still;
        const bool free = her.act == st::HerAct::Free && lab.strike().phase == st::StrikePhase::Idle;
        if (her.flames <= her.max_flames - 2 && her.energy >= g.data().her.focus_cost && grounded && free &&
            next_threat > g.mods().focus_steps + 8) {
            k.focus_held = true;
            ++stats.heals;
            return k;
        }
        if (tf == nullptr) return k;
        const st::Box2 hurt = st::foe_hurt_box(*tf, g.data().foes);
        const std::int32_t commit = c1.startup + c1.active + 6;
        auto reaches = [&](st::StrikeMove mv, std::int32_t fc) {
            return st::boxes_overlap(stplayers::strike_box_now(g, mv, fc, b.pos), hurt);
        };
        const float dist = std::fabs(tx - hx);
        // (here) the climb: a foe on a floor above hers that she cannot reach where she stands - a jump (and the double
        // jump) toward it, tried in her real body, taken when it lands her higher and nearer without a hit
        const float target_floor = tf->kind == st::FoeKind::Beetle ? tf->pos.y : tf->pos.y - 2.0f;
        if (grounded && free && climb_cool == 0 && target_floor > b.pos.y + 0.6f && next_threat > 30) {
            const float dir = static_cast<float>(to_t);
            std::vector<std::vector<Keys>> plans;
            for (std::int32_t dbl = 0; dbl < 2; ++dbl) {
                for (std::int32_t run_in = 0; run_in < 3; ++run_in) {
                    std::vector<Keys> ks(91);
                    for (std::size_t t = 1; t < ks.size(); ++t) {
                        ks[t].move = static_cast<std::int32_t>(t) > run_in * 6 ? dir : (run_in == 2 ? -dir : 0.0f);
                        if (static_cast<std::int32_t>(t) == run_in * 6 + 1) ks[t].jump_pressed = true;
                        if (static_cast<std::int32_t>(t) > run_in * 6 && static_cast<std::int32_t>(t) <= run_in * 6 + 30) ks[t].jump_held = true;
                        if (dbl == 1 && static_cast<std::int32_t>(t) == run_in * 6 + 30) {
                            ks[t].jump_pressed = true;
                            ks[t].jump_held = true;
                        }
                        if (dbl == 1 && static_cast<std::int32_t>(t) > run_in * 6 + 30 && static_cast<std::int32_t>(t) <= run_in * 6 + 55) ks[t].jump_held = true;
                    }
                    plans.push_back(ks);
                }
            }
            std::int32_t best = -1;
            float best_score = 0.0f;
            for (std::size_t p = 0; p < plans.size(); ++p) {
                std::int32_t h = 0;
                const st::Vec2 e = feet_after(g, plans[p], h);
                if (h != 0) continue;
                const float score = (e.y - b.pos.y) - 0.2f * std::fabs(tx - e.x);
                if (e.y > b.pos.y + 0.5f && (best < 0 || score > best_score)) {
                    best = static_cast<std::int32_t>(p);
                    best_score = score;
                }
            }
            if (best >= 0) {
                m.plan = plans[static_cast<std::size_t>(best)];
                m.plan.resize(static_cast<std::size_t>(stplayers::plan_ahead) + 1);
                const Keys o = m.plan[1];
                m.plan_at = 2;
                ++stats.jumps;
                climb_cool = 20;
                return o;
            }
            climb_cool = 30;
        }
        if (tf->kind == st::FoeKind::Beetle) {
            const bool exposed = !tf->armour || tf->mode == st::FoeMode::Flipped || tf->mode == st::FoeMode::Stunned ||
                                 (tf->facing > 0) != (hx > tf->pos.x);
            if (behind > 0) ++behind;
            if (exposed && free && next_threat > commit && reaches(fwd, to_t)) {
                if (b.facing != to_t) {
                    k.move = static_cast<float>(to_t);
                    return k;
                }
                k.strike_pressed = true;
                behind = 0;
                return k;
            }
            if (exposed && dist > 1.4f) {
                k.move = static_cast<float>(to_t);
                return k;
            }
            if (!exposed && grounded && dist < 3.2f && dist > 0.6f && st::combat_dash_allowed(her) && b.dash_cooldown_left == 0 &&
                next_threat > 20) {
                k.move = static_cast<float>(to_t);
                k.dash_pressed = true;
                behind = 1;
                ++stats.dashes;
                return k;
            }
            if (!exposed && dist > 3.0f) k.move = static_cast<float>(to_t);
            return k;
        }
        const float above = st::box_centre(hurt).y - b.pos.y;
        const bool down = tf->mode == st::FoeMode::Recover || tf->mode == st::FoeMode::Stunned || tf->mode == st::FoeMode::Settled ||
                          tf->grounded || tf->mode == st::FoeMode::HitReact;
        if (free && next_threat > commit) {
            if (reaches(fwd, to_t)) {
                if (b.facing != to_t) {
                    k.move = static_cast<float>(to_t);
                    return k;
                }
                k.strike_pressed = true;
                return k;
            }
            if (reaches(st::StrikeMove::UpSlash, b.facing)) {
                k.up = true;
                k.strike_pressed = true;
                return k;
            }
        }
        const float want = down ? 1.0f : 2.6f;
        if (dist > want + 0.4f && next_threat > 24 && (down || above < 3.5f || dist > 4.0f)) {
            k.move = static_cast<float>(to_t);
        } else if (dist < want - 0.8f && !down && next_threat > 24) {
            k.move = static_cast<float>(-to_t);
        } else if (b.facing != to_t && next_threat > 6) {
            k.move = static_cast<float>(to_t) * 0.2f;
        }
        return k;
    }
};

struct StreetGroup {
    std::int32_t chapter = 0;
    std::string ids;                      // the foes' ids
    std::vector<std::size_t> foes;        // indices into the layout's foes
    float x0 = 0.0f;
    float x1 = 0.0f;
    st::Vec2 start;
};

struct StreetResult {
    std::int32_t seed = 0;
    bool cleared = false;
    bool light_out = false;
    double secs = 0.0;
    std::int32_t flames_lost = 0;
    std::int32_t hurt = 0;
    std::int32_t golden = 0;
    std::int32_t killed = 0;
};

// The act-3 groups of a chapter: the street's foes past the dungeon's seam house, joined while less than 6 m apart; she
// starts at the route's last waypoint 5 m or more before the group, on its storey.
void street_groups(const Chapter& c, std::vector<StreetGroup>& groups) {
    const stdemo::PlayChapter& p = c.strip.play;
    float house_x = 0.0f;
    for (const stdemo::PlaySeam& s : p.seams) {
        if (!s.dungeon.empty()) house_x = s.at.x;
    }
    float street_x1 = 1.0e9f;
    for (const stdemo::PlayRegion& r : p.regions) {
        if (r.seam.empty()) street_x1 = r.x1;
    }
    std::vector<std::size_t> idx;
    for (std::size_t i = 0; i < p.layout.foes.size(); ++i) {
        const st::FoeSpawn& f = p.layout.foes[i];
        if (f.home.x > house_x && f.home.x < street_x1) idx.push_back(i);
    }
    std::sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return p.layout.foes[a].home.x < p.layout.foes[b].home.x; });
    for (std::size_t i = 0; i < idx.size();) {
        StreetGroup g;
        g.chapter = c.n;
        std::size_t j = i;
        float last = p.layout.foes[idx[i]].home.x;
        while (j < idx.size() && p.layout.foes[idx[j]].home.x - last < 6.0f) {
            last = p.layout.foes[idx[j]].home.x;
            g.foes.push_back(idx[j]);
            g.ids += (g.ids.empty() ? "" : ", ") + p.layout.foes[idx[j]].id;
            ++j;
        }
        g.x0 = p.layout.foes[g.foes.front()].home.x;
        g.x1 = last;
        // the start: 5 m before the group's first foe, on the floor of its storey (a beetle's floor, the floor up to 4 m
        // under a flyer), outside the street's arena; walking on toward the group when there is no floor there
        // (a group with a beetle: its floor - flyers hover over roofs a group's beetle walks under)
        const st::FoeSpawn* ground = nullptr;
        for (const std::size_t fi : g.foes) {
            if (ground == nullptr && p.layout.foes[fi].kind == st::FoeKind::Beetle) ground = &p.layout.foes[fi];
        }
        const st::FoeSpawn& first = p.layout.foes[g.foes.front()];
        const st::TerrainView terrain = st::terrain_of(c.strip.collision, st::derive_body_tuning(st::feel_defaults().body));
        const float ref_y = ground != nullptr ? ground->home.y + 0.3f : first.home.y;
        g.start = st::Vec2{g.x0 - 5.0f, 0.0f};
        for (float x = g.x0 - 5.0f; x < g.x0 - 1.0f; x += 0.25f) {
            bool in_arena = false;
            for (const st::ArenaDef& a : p.arenas) in_arena = in_arena || (x > a.x0 - 0.5f && x < a.x1 + 0.5f);
            float fy = 0.0f;
            if (!in_arena && st::terrain_floor_below(terrain, st::TerrainUser::Foe, x, ref_y, 0.3f, 4.0f, fy)) {
                g.start = st::Vec2{x, fy};
                break;
            }
        }
        groups.push_back(g);
        i = j;
    }
}

StreetResult play_group(const Chapter& c, const StreetGroup& sg, std::int32_t seed) {
    StreetResult r;
    r.seed = seed;
    stdemo::Strip strip = c.strip;
    std::vector<st::FoeSpawn> keep;
    for (const std::size_t i : sg.foes) keep.push_back(c.strip.play.layout.foes[i]);
    strip.play.layout.foes = keep;
    // only the group: no keeper wakes behind her, and the level's hazards (I's rusted teeth, II's hot vents: the ability's
    // trials, crossed before the group) are left out, so that what she loses is the foes' doing
    strip.play.arenas.clear();
    strip.play.layout.hazards.clear();
    FeelLab lab;
    std::vector<std::string> dm;
    lab.set_play_texts(g_combat_text, g_gear_text, dm);
    lab.init(strip, st::feel_defaults(), "");
    lab.set_camera_params(c.cam);
    st::Gear gear = c.gear;
    if (c.has_bell) gear.abilities |= st::ability_bit(c.bell);   // act 3: after the dungeon
    lab.set_gear(gear);
    lab.set_play_seed(static_cast<std::uint64_t>(2000 * c.n + seed));
    lab.restart(st::feel_defaults().body, "", sg.start);
    LabGame g{&lab};
    FoesPlayer fp;
    fp.m.rng.seed(static_cast<std::uint64_t>(seed), 0x666f6573ull);   // "foes"
    fp.x_lo = sg.start.x - 1.0f;
    fp.x_hi = sg.x1 + 12.0f;
    const std::int32_t max_steps = 120 * 120;
    std::int32_t i = 0;
    for (; i < max_steps; ++i) {
        bool alive = false;
        for (std::int32_t f = 0; f < g.world().foe_count; ++f) alive = alive || st::foe_alive(g.world().foes[static_cast<std::size_t>(f)]);
        if (!alive) {
            r.cleared = true;
            break;
        }
        lab.step(lab_input(fp.step(lab)));
        if (!lab.play().report().world_step) continue;
        const st::CombatOut& o = lab.play().out();
        for (std::int32_t e = 0; e < o.events.count; ++e) {
            const st::CombatEvent& ev = o.events.items[static_cast<std::size_t>(e)];
            if (ev.kind == st::CombatEventKind::Hurt) {
                ++r.hurt;
                r.flames_lost += static_cast<std::int32_t>(ev.amount);
            } else if (ev.kind == st::CombatEventKind::GoldenShell) {
                ++r.golden;
            } else if (ev.kind == st::CombatEventKind::FoeDied) {
                ++r.killed;
            } else if (ev.kind == st::CombatEventKind::LightOut) {
                r.light_out = true;
            }
        }
        if (r.light_out) break;
    }
    r.secs = static_cast<double>(i) / 120.0;
    return r;
}

// =================================================================================================
// Tables
// =================================================================================================

double median(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 == 1 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

std::string range_text(std::vector<double> v) {
    if (v.empty()) return "-";
    std::sort(v.begin(), v.end());
    return f1(v.front()) + " - " + f1(v.back()) + " (" + f1(median(v)) + ")";
}

void summarize(const FightDef& f, const std::string& player, const std::vector<Result>& rs, std::vector<std::string>& lines) {
    std::int32_t won = 0;
    std::int32_t lost = 0;
    std::int32_t timeout = 0;
    std::vector<double> won_s;
    std::vector<double> lost_s;
    double flames = 0.0;
    double hurt = 0.0;
    double golden = 0.0;
    double heals = 0.0;
    double kneels = 0.0;
    double dmg = 0.0;
    double dmg_kneel = 0.0;
    double frozen = 0.0;
    double dealt = 0.0;
    double dealt_max = 0.0;
    std::int32_t parries = 0;
    std::int32_t tries = 0;
    for (const Result& r : rs) {
        if (r.outcome == 1) {
            ++won;
            won_s.push_back(r.secs);
        } else if (r.outcome == -1) {
            ++lost;
            lost_s.push_back(r.secs);
        } else {
            ++timeout;
        }
        flames += r.flames_lost;
        hurt += r.hurt;
        golden += r.golden;
        heals += r.heals;
        kneels += r.kneels;
        dmg += r.dmg;
        dmg_kneel += r.dmg_kneel;
        frozen += r.frozen_s;
        parries += r.parries;
        tries += r.parry_tries;
        if (r.outcome != 1) {
            dealt += r.dealt_frac;
            dealt_max = std::max(dealt_max, r.dealt_frac);
        }
    }
    const double n = rs.empty() ? 1.0 : static_cast<double>(rs.size());
    const std::int32_t not_won = lost + timeout;
    std::string line = "| " + f.key + " | " + player + " | " + i2s(won) + "/" + i2s(static_cast<std::int64_t>(rs.size())) + " | " +
                       range_text(won_s) + " | " + (lost > 0 ? i2s(lost) + " at " + range_text(lost_s) : std::string("-")) +
                       (timeout > 0 ? ", " + i2s(timeout) + " timed out" : std::string()) + " | " + f1(flames / n) + " / " + f1(hurt / n) +
                       " / " + f1(golden / n) + " / " + f1(heals / n) + " | " + f1(kneels / n) + ", " +
                       (dmg > 0.0 ? i2s(static_cast<std::int64_t>(std::lround(100.0 * dmg_kneel / dmg))) : std::string("0")) + " % | " +
                       i2s(parries) + (tries > 0 ? "/" + i2s(tries) : std::string()) + " | " +
                       (not_won > 0 ? i2s(static_cast<std::int64_t>(std::lround(100.0 * dealt / static_cast<double>(not_won)))) + " % (" +
                                          i2s(static_cast<std::int64_t>(std::lround(100.0 * dealt_max))) + " %)"
                                    : std::string("-")) +
                       " | " + f1(frozen / n) + " |";
    lines.push_back(line);
}

}  // namespace

int main(int argc, char** argv) {
    std::string fights_arg = "all";
    std::string players_arg = "core";
    std::int32_t seeds = 8;
    std::int32_t seed_from = 1;
    std::int32_t max_steps = 36000;
    bool streets = false;
    bool fights_on = true;
    bool lines = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        auto next = [&]() -> std::string { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--data") g_data = next();
        else if (a == "--routes") g_routes = next();
        else if (a == "--fights") fights_arg = next();
        else if (a == "--players") players_arg = next();
        else if (a == "--seeds") seeds = std::atoi(next().c_str());
        else if (a == "--seed-from") seed_from = std::atoi(next().c_str());
        else if (a == "--max-steps") max_steps = std::atoi(next().c_str());
        else if (a == "--streets") streets = true;
        else if (a == "--no-fights") fights_on = false;
        else if (a == "--lines") lines = true;
        else if (a == "--log") g_log = true;
        else {
            out("unknown argument " + std::string(a) + "\n");
            return 2;
        }
    }
    if (!read_file(g_data + "/combat.json", g_combat_text) || !read_file(g_data + "/gear.json", g_gear_text)) {
        out("cannot read combat.json / gear.json in " + g_data + "\n");
        return 2;
    }
    std::vector<Chapter> chapters(5);
    for (std::int32_t n = 1; n <= 5; ++n) {
        if (!load_chapter(n, chapters[static_cast<std::size_t>(n - 1)])) return 2;
    }
    auto split = [](const std::string& s) {
        std::vector<std::string> v;
        std::size_t at = 0;
        while (at <= s.size()) {
            std::size_t e = s.find(',', at);
            if (e == std::string::npos) e = s.size();
            if (e > at) v.push_back(s.substr(at, e - at));
            at = e + 1;
        }
        return v;
    };
    std::vector<std::string> players;
    for (const std::string& p : split(players_arg)) {
        if (p == "core" || p == "all") {
            players.push_back("competent");
            players.push_back("naive");
            players.push_back("masher");
        }
        if (p == "exploits" || p == "all") {
            for (const char* e : {"greedy", "stand@0", "stand@1", "stand@2", "stand@3", "stand@4", "pogo", "dasher", "jumper"}) players.push_back(e);
        }
        if (p != "core" && p != "all" && p != "exploits") players.push_back(p);
    }
    std::vector<std::string> wanted = split(fights_arg);
    auto want = [&](const std::string& key) {
        for (const std::string& w : wanted) {
            if (w == "all" || w == key) return true;
        }
        return false;
    };
    if (fights_on) {
        std::vector<std::string> summary;
        for (std::int32_t kind = 0; kind < 2; ++kind) {
            for (std::int32_t n = 1; n <= 5; ++n) {
                const Chapter& c = chapters[static_cast<std::size_t>(n - 1)];
                FightDef f;
                if (!make_fight(c, kind == 1, f) || !want(f.key)) continue;
                out("\n### " + f.key + " " + f.arena.keeper + " (chapter " + i2s(n) + ", arena " + f1(static_cast<double>(f.arena.x0)) + " - " +
                    f1(static_cast<double>(f.arena.x1)) + ", " + f1(static_cast<double>(f.arena.x1 - f.arena.x0)) + " m, floor " +
                    f1(static_cast<double>(f.arena.floor_y)) + "; " + gear_text(f.gear) + ")\n\n");
                std::vector<std::vector<Result>> all;
                for (const std::string& p : players) {
                    std::vector<Result> rs;
                    for (std::int32_t s = seed_from; s < seed_from + seeds; ++s) {
                        if (g_log) out("  " + f.key + " " + p + " seed " + i2s(s) + "\n");
                        Result r = play_fight(c, f, p, s, max_steps);
                        if (lines) {
                            out("  " + f.key + " " + p + " seed " + i2s(s) + ": " +
                                (r.outcome == 1 ? "WON" : r.outcome == -1 ? "LOST" : r.outcome == 0 ? "TIMEOUT" : "NEVER BEGAN") + " " + f1(r.secs) +
                                " s, flames lost " + i2s(r.flames_lost) + " (hurt " + i2s(r.hurt) + ", golden " + i2s(r.golden) + "), parries " +
                                i2s(r.parries) + "/" + i2s(r.parry_tries) + ", kneels " + i2s(r.kneels) + ", heals " + i2s(r.heals) + ", dealt " +
                                i2s(static_cast<std::int64_t>(std::lround(100.0 * r.dealt_frac))) + " %, hit-stop " + f1(r.frozen_s) + " s, digest " +
                                stdemo::replay_hex(r.digest) + "\n");
                        }
                        rs.push_back(r);
                    }
                    summarize(f, p, rs, summary);
                    all.push_back(rs);
                }
                // the fight's table
                out("| fight | player | won | won in s (median) | lost | flames lost / hurt / golden / heals | kneels, kneel share | parries met/tried | dealt when not won (max) | hit-stop s |\n");
                out("|---|---|---|---|---|---|---|---|---|---|\n");
                for (std::size_t p = summary.size() - players.size(); p < summary.size(); ++p) out(summary[p] + "\n");
                // its attacks: anticipation, uses and hits per fight for each player
                if (!all.empty() && !all[0].empty() && !all[0][0].attacks.empty()) {
                    out("\n| attack | tell to blow (s) |");
                    for (const std::string& p : players) out(" " + p + ": uses / hits / parried |");
                    out("\n|---|---|");
                    for (std::size_t p = 0; p < players.size(); ++p) out("---|");
                    out("\n");
                    const std::size_t na = all[0][0].attacks.size();
                    for (std::size_t a = 0; a < na; ++a) {
                        std::int32_t lo = 1 << 30;
                        std::int32_t hi = 0;
                        for (const std::vector<Result>& rs : all) {
                            for (const Result& r : rs) {
                                if (a < r.attacks.size() && r.attacks[a].uses > 0) {
                                    lo = st::min_of(lo, r.attacks[a].antic_min);
                                    hi = st::max_of(hi, r.attacks[a].antic_max);
                                }
                            }
                        }
                        out("| " + all[0][0].attacks[a].id + " | " +
                            (hi > 0 ? f2(static_cast<double>(lo) / 120.0) + " - " + f2(static_cast<double>(hi) / 120.0) : std::string("-")) + " |");
                        for (const std::vector<Result>& rs : all) {
                            double uses = 0.0;
                            double hits = 0.0;
                            double par = 0.0;
                            for (const Result& r : rs) {
                                if (a < r.attacks.size()) {
                                    uses += r.attacks[a].uses;
                                    hits += r.attacks[a].hits;
                                    par += r.attacks[a].parried;
                                }
                            }
                            const double cnt = rs.empty() ? 1.0 : static_cast<double>(rs.size());
                            out(" " + f1(uses / cnt) + " / " + f1(hits / cnt) + " / " + f1(par / cnt) + " |");
                        }
                        out("\n");
                    }
                    // projectile hits
                    for (std::size_t k = 0; k < st::projectile_kind_count; ++k) {
                        double any = 0.0;
                        for (const std::vector<Result>& rs : all) {
                            for (const Result& r : rs) any += r.proj_hits[k];
                        }
                        if (any <= 0.0) continue;
                        out("| (" + std::string(st::projectile_kind_key(static_cast<st::ProjectileKind>(k))) + " hits) | |");
                        for (const std::vector<Result>& rs : all) {
                            double h = 0.0;
                            for (const Result& r : rs) h += r.proj_hits[k];
                            out(" " + f1(h / (rs.empty() ? 1.0 : static_cast<double>(rs.size()))) + " |");
                        }
                        out("\n");
                    }
                }
            }
        }
        out("\n### Summary\n\n| fight | player | won | won in s (median) | lost | flames lost / hurt / golden / heals | kneels, kneel share | parries met/tried | dealt when not won (max) | hit-stop s |\n");
        out("|---|---|---|---|---|---|---|---|---|---|\n");
        for (const std::string& l : summary) out(l + "\n");
    }
    if (streets) {
        out("\n### The street's act-3 foe groups (competent foes player, " + i2s(seeds) + " seeds)\n\n");
        out("| chapter | group | foes | start | cleared | in s (median) | flames lost a run (max) | hurt | golden | light out |\n");
        out("|---|---|---|---|---|---|---|---|---|---|\n");
        for (std::int32_t n = 1; n <= 5; ++n) {
            const Chapter& c = chapters[static_cast<std::size_t>(n - 1)];
            std::vector<StreetGroup> groups;
            street_groups(c, groups);
            for (std::size_t gi = 0; gi < groups.size(); ++gi) {
                const StreetGroup& sg = groups[gi];
                std::int32_t cleared = 0;
                std::int32_t outs = 0;
                std::vector<double> secs;
                double flames = 0.0;
                std::int32_t fmax = 0;
                double hurt = 0.0;
                double golden = 0.0;
                for (std::int32_t s = seed_from; s < seed_from + seeds; ++s) {
                    const StreetResult r = play_group(c, sg, s);
                    if (lines) {
                        out("  ch " + i2s(n) + " group " + i2s(static_cast<std::int64_t>(gi + 1)) + " seed " + i2s(s) + ": " +
                            (r.cleared ? "cleared" : r.light_out ? "LIGHT OUT" : "not cleared") + " " + f1(r.secs) + " s, flames lost " +
                            i2s(r.flames_lost) + ", hurt " + i2s(r.hurt) + ", golden " + i2s(r.golden) + ", killed " + i2s(r.killed) + "\n");
                    }
                    if (r.cleared) {
                        ++cleared;
                        secs.push_back(r.secs);
                    }
                    if (r.light_out) ++outs;
                    flames += r.flames_lost;
                    fmax = st::max_of(fmax, r.flames_lost);
                    hurt += r.hurt;
                    golden += r.golden;
                }
                const double nn = seeds > 0 ? static_cast<double>(seeds) : 1.0;
                out("| " + i2s(n) + " | " + i2s(static_cast<std::int64_t>(gi + 1)) + " | " + sg.ids + " | " + f1(static_cast<double>(sg.start.x)) + ", " +
                    f1(static_cast<double>(sg.start.y)) + " | " + i2s(cleared) + "/" + i2s(seeds) + " | " + range_text(secs) + " | " + f1(flames / nn) +
                    " (" + i2s(fmax) + ") | " + f1(hurt / nn) + " | " + f1(golden / nn) + " | " + i2s(outs) + " |\n");
            }
        }
    }
    return 0;
}
