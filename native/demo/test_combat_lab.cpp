// test_combat_lab.cpp - the rework's combat test chapter (Content/Sunturn/Data/probe_combat_lab.json, written by
// native/demo/make_probe_combat_lab.py) played through the feel lab's real loop (FeelLab::step: the body, the strike, the
// fight, Lokum, the breath, the feedback), the integration brief's item 7 (engineer B, 2026-12-01):
//   - the chapter reads: every foe kind and an elder, the plate door, the pogo chain, ground lamps, Lokum, the forge
//     lamp, 05:17 Golge Bekcisi's arena, the memory dungeon with its guardian, its turning platform and its Memory Bell;
//   - the world view (st_play_view.h) at moments of it: parts with design 16's asset ids, stable ids, culling, no drop;
//   - the records, each played twice to the same text, its replay byte for byte, its digest pinned:
//       foes    a competent scripted player clears the street's foes (the moth and the beetle, the crow and the elder)
//       keeper  the play check's competent player (native/sandbox/play_check_players.h) wins 05:17 Golge Bekcisi at
//               staff level 1 with five flames (the fight's length measured: the brief wants 60 - 120 s)
//       lokum   Lokum's acts: the springboard, the shell on the weight plate (the door opens), the shell sent at a beetle
//       forge   the forge at the lamp: a level of the staff bought, a charm bought and worn, the page closed
//       death   her light goes out (Lokum's golden shell stops one blow first) and she wakes at the last lamp she lit
//       dungeon into the memory dungeon, its guardian beaten by the competent player, the Memory Bell rung, back out
//
//   combat_lab_tests --data <Content/Sunturn/Data> [--records <dir>] [filter]
//   (--records: the records written as <dir>/combat_lab_<name>_replay.txt: the lab suite's Makefile compares them with
//   the committed files in Content/Sunturn/Data and replays those with feel_tool, which loads their probe: ruling 33)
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
#include "Core/st_combat.h"
#include "Core/st_feel.h"
#include "Core/st_gear.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"
#include "st_feel_lab.h"
#include "st_play.h"
#include "st_play_view.h"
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

std::string g_data_dir;
std::string g_records_dir;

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

std::string f1(double v) { return st::fmt_fixed(v, 1); }
[[maybe_unused]] std::string f2(double v) { return st::fmt_fixed(v, 2); }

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

[[maybe_unused]] bool write_file(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return false;
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    std::fclose(f);
    return ok;
}

// ---- the chapter and its lab ----

bool load_chapter(stdemo::Strip& strip, stdemo::LabCameraParams& cam, std::vector<std::string>& messages) {
    std::string text;
    if (!read_file(g_data_dir + "/probe_combat_lab.json", text)) {
        messages.push_back("cannot read " + g_data_dir + "/probe_combat_lab.json");
        return false;
    }
    const bool ok = stdemo::read_probe_feel(text, strip, cam, messages);
    strip.probe = "probe_combat_lab";
    return ok;
}

// A lab on the chapter (the compiled numbers: feel.json's, combat.json's and gear.json's defaults equal the files), her
// gear set, standing at `start` (a record starts where its play starts; its replay restarts there).
bool make_lab(FeelLab& lab, st::Vec2 start, const st::Gear& gear) {
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> m;
    if (!load_chapter(strip, cam, m)) return false;
    lab.set_gear(gear);
    lab.init(strip, st::feel_defaults(), "");
    lab.set_camera_params(cam);
    if (start.x != strip.start.x || start.y != strip.start.y) lab.restart(lab.numbers(), lab.preset(), start);
    return true;
}

// The play check's game interface over the lab (play_check_players.h: what the sandbox gives).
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
    std::uint32_t steps() const { return lab->play().chapter_steps(); }   // every step, frozen ones too (the sandbox's)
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

// The keys of one scripted step. letters: l r (move), J (jump pressed, held), j (jump held), X (strike pressed), D (down
// held), U (up pressed, held), u (up held), S (the dash), F (focus held), R (the wave), Q (Lokum), G (the forge: U), E (E),
// M (a screen open), L (back to the last lamp), C (the cap pressed, held).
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
            default: break;
        }
    }
    return in;
}

// What the fight said over a run of steps.
struct Watch {
    std::array<std::int32_t, static_cast<std::size_t>(st::CombatEventKind::Count)> kinds = {};
    std::array<std::int32_t, static_cast<std::size_t>(st::FoeKind::Count)> killed = {};
    std::int32_t elders_killed = 0;
    std::int32_t woke = 0;
    std::int32_t frozen = 0;
    std::int32_t frozen_in_fight = 0;     // hit-stop steps between the keeper's beginning and its defeat
    std::int32_t steps = 0;
    std::int32_t keeper_began = -1;       // the step its fight began (from the watch's first step)
    std::int32_t keeper_beaten = -1;
    std::int32_t bell_rung = -1;
    std::int32_t forge_bought = 0;
    std::int32_t forge_wore = 0;
    std::int32_t count(st::CombatEventKind k) const { return kinds[static_cast<std::size_t>(k)]; }
};

Watch* g_watch = nullptr;
bool g_debug = false;

// A mark in the record (and, exploring, a line of where things stand).
void note(FeelLab& lab, std::string_view name) {
    lab.mark(name);
    if (!g_debug) return;
    const st::LokumState& l = lab.play().lokum();
    out("    [" + std::string(name) + "] x " + st::fmt_fixed(static_cast<double>(lab.body().pos.x), 2) + " y " +
        st::fmt_fixed(static_cast<double>(lab.body().pos.y), 2) + " flames " + st::fmt_int(lab.play().her().flames) + " act " +
        std::string(st::her_act_name(lab.play().her().act)) + " | lokum " + std::string(st::lokum_mode_name(l.mode)) + " x " +
        st::fmt_fixed(static_cast<double>(l.feet.x), 2) + " cd " + st::fmt_int(l.cooldown_left) + (g_watch != nullptr ? " | hurt " +
        st::fmt_int(g_watch->count(st::CombatEventKind::Hurt)) + " out " + st::fmt_int(g_watch->count(st::CombatEventKind::LightOut)) : std::string()) + "\n");
}

void step(FeelLab& lab, const LabInput& in) {
    lab.step(in);
    if (g_watch == nullptr) return;
    Watch& w = *g_watch;
    ++w.steps;
    const stdemo::PlayStepReport& r = lab.play().report();
    if (r.frozen) ++w.frozen;
    if (r.frozen && w.keeper_began >= 0 && w.keeper_beaten < 0) ++w.frozen_in_fight;
    if (r.woke) ++w.woke;
    if (r.bell_rung >= 0 && w.bell_rung < 0) w.bell_rung = w.steps;
    if (r.forge_action == st::ForgeAction::Bought) ++w.forge_bought;
    if (r.forge_action == st::ForgeAction::Wore) ++w.forge_wore;
    if (!r.world_step) return;
    const st::CombatOut& o = lab.play().out();
    for (std::int32_t i = 0; i < o.events.count; ++i) {
        const st::CombatEvent& e = o.events.items[static_cast<std::size_t>(i)];
        ++w.kinds[static_cast<std::size_t>(e.kind)];
        if (e.kind == st::CombatEventKind::FoeDied && e.subject >= 0 && e.subject < lab.play().world().foe_count) {
            const st::Foe& f = lab.play().world().foes[static_cast<std::size_t>(e.subject)];
            ++w.killed[static_cast<std::size_t>(f.kind)];
            if (f.elder) ++w.elders_killed;
        }
        if (e.kind == st::CombatEventKind::KeeperBegan && w.keeper_began < 0) w.keeper_began = w.steps;
        if (e.kind == st::CombatEventKind::KeeperDefeated && w.keeper_beaten < 0) w.keeper_beaten = w.steps;
    }
}

void run(FeelLab& lab, std::int32_t n, float move, std::string_view letters) {
    for (std::int32_t i = 0; i < n; ++i) step(lab, keys(move, letters, i == 0));
}

void wait(FeelLab& lab, std::int32_t n) { run(lab, n, 0.0f, ""); }

// Walks her to x (closed loop on her feet; a full key far off, the stick's walk near), then lets her stop.
bool walk_to(FeelLab& lab, float x, std::int32_t max_steps = 4000) {
    for (std::int32_t i = 0; i < max_steps; ++i) {
        const float dx = x - lab.body().pos.x;
        if (std::fabs(dx) < 0.05f) {
            wait(lab, 8);
            return std::fabs(x - lab.body().pos.x) < 0.15f;
        }
        const float m = std::fabs(dx) > 0.8f ? 1.0f : 0.3f;
        step(lab, keys(dx > 0.0f ? m : -m, "", false));
    }
    return false;
}

void face(FeelLab& lab, std::int32_t dir) {
    if (lab.body().facing == dir) return;
    step(lab, keys(static_cast<float>(dir) * 0.3f, "", false));
    wait(lab, 6);
}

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

[[maybe_unused]] const st::StrikeLamp& lamp(const FeelLab& lab, std::string_view id) {
    return lab.world().lamps[static_cast<std::size_t>(lamp_index(lab, id))];
}

// Takes the fire of the lit lamp at `from_x` onto her pole (if her pole is out), then lights the lamp at target_x
// (standing a step before it, facing it).
void light(FeelLab& lab, float from_x, float target_x) {
    if (!lab.strike().pole.lit) {
        walk_to(lab, from_x - 1.0f);
        face(lab, 1);
        strike(lab);
    }
    const float side = target_x >= lab.body().pos.x ? -1.0f : 1.0f;
    walk_to(lab, target_x + side * 1.0f);
    face(lab, side < 0.0f ? 1 : -1);
    strike(lab);
}

std::int32_t foe_slot(const FeelLab& lab, std::string_view id) {
    const st::CombatWorld& w = lab.play().world();
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
        if (f.used && f.layout_index >= 0 && static_cast<std::size_t>(f.layout_index) < w.layout.foes.size() &&
            w.layout.foes[static_cast<std::size_t>(f.layout_index)].id == id) {
            return i;
        }
    }
    return -1;
}

bool foe_alive_id(const FeelLab& lab, std::string_view id) {
    const std::int32_t s = foe_slot(lab, id);
    return s >= 0 && st::foe_alive(lab.play().world().foes[static_cast<std::size_t>(s)]);
}

// ---- a competent player against the common foes (5.6): it sees what a player sees and plays like the play check's
// competent player (the same machinery: it steps copies of the foes and their projectiles ahead with her standing where
// she is, parries a parryable blow by timing her strike, sends projectiles back, dodges what it cannot meet by trying
// her real body's plans, heals when nothing can reach her for a focus's length), and attacks with what each foe allows:
// a moth or a crow when it comes low (its dive's recovery, stunned, settled) or above her within the up-slash; a beetle
// from behind (it dashes through it) or when its armour is broken or it lies flipped ----
struct FoesPlayer {
    stplayers::Mind m;
    stplayers::Stats stats;
    std::vector<stplayers::Frame> kf;
    std::vector<stplayers::ProjSeen> ps;
    float x_lo = -1.0e9f;                  // the stretch it fights in (targets inside it)
    float x_hi = 1.0e9f;
    std::int32_t only = -1;                // >= 0: the one foe slot it goes for
    std::int32_t behind = 0;               // steps since it dashed through a beetle (turn and strike its back)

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

    // the foe it goes for: the nearest alive one in its stretch (an aware one first)
    std::int32_t target(const LabGame& g) const {
        const st::CombatWorld& w = g.world();
        std::int32_t best = -1;
        float best_d = 1.0e9f;
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
            if (!st::foe_alive(f) || f.pos.x < x_lo || f.pos.x > x_hi || (only >= 0 && i != only)) continue;
            const float d = std::fabs(f.pos.x - g.body().pos.x) + (f.aware ? 0.0f : 6.0f);
            if (d < best_d) {
                best_d = d;
                best = i;
            }
        }
        return best;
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
        see(lab, g);
        const bool grounded = st::body_grounded(b);
        const float hx = b.pos.x;
        // ---- a dodge plan under way: follow it while it is still safe ----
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
        // ---- the parry: a parryable blow reaching her where she stands ----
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
        // ---- a projectile reaching her: strike it back (the play check's rule) ----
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
        // ---- a blow or a projectile she does not meet: dodge it ----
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
        // ---- heal: nothing reaches her for a focus's length ----
        if (her.flames <= her.max_flames - 2 && her.energy >= g.data().her.focus_cost && grounded && free &&
            next_threat > g.mods().focus_steps + 8) {
            k.focus_held = true;
            ++stats.heals;
            return k;
        }
        if (tf == nullptr) return k;
        const st::Box2 hurt = st::foe_hurt_box(*tf, g.data().foes);
        const st::MoveTuning full = c1;
        const std::int32_t commit = full.startup + full.active + 6;
        auto reaches = [&](st::StrikeMove mv, std::int32_t fc) {
            return st::boxes_overlap(stplayers::strike_box_now(g, mv, fc, b.pos), hurt);
        };
        const float dist = std::fabs(tx - hx);
        if (tf->kind == st::FoeKind::Beetle) {
            // its front armour faces where it faces; not from behind, flipped, broken or stunned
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
                // through it: the dash passes foes (5.4), then its back is hers
                k.move = static_cast<float>(to_t);
                k.dash_pressed = true;
                behind = 1;
                ++stats.dashes;
                return k;
            }
            if (!exposed && dist > 3.0f) k.move = static_cast<float>(to_t);
            return k;
        }
        // a flyer: when it comes low or is down, strike; above her within the up-slash, up-slash; else keep near it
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

// The competent keeper player (the play check's, its style and numbers) driving the lab: one step.
Keys competent_step(stplayers::Competent& c, const FeelLab& lab) {
    LabGame g{&lab};
    return c.step(g);
}

// =================================================================================================
// Records
// =================================================================================================

struct Played {
    std::string text;
    std::uint64_t digest = 0;
    Watch w;
    double fight_s = 0.0;                 // the keeper's or the guardian's fight (s), when there was one
    std::int32_t flames_lost = 0;
    bool chapter_end = false;             // keeper: the tower lamp lit after the keeper (ruling 16)
    bool forge_opened = false;            // forge
    bool forge_at_person = false;
    st::Gear gear;                        // forge, dungeon: her gear at the end
    float woke_x = 0.0f;                  // death: where she woke
    bool entered = false;                 // dungeon
    bool back_out = false;
    bool bridge = false;
    bool door_open = false;               // lokum: the plate door open while he holds the plate
    bool through = false;                 // ... and she walked through it
};

std::string record_end(FeelLab& lab, stdemo::FeelRecorder& rec, Played& p) {
    lab.mark("end");
    lab.set_recorder(nullptr, false);
    p.digest = stdemo::lab_digest(lab);
    p.text = rec.text(p.digest);
    return p.text;
}

// Stands still until Lokum has caught up and waits near her (his never-seen catch-up at her next stop: design 9).
void wait_for_lokum(FeelLab& lab) {
    for (std::int32_t i = 0; i < 1200; ++i) {
        const st::LokumState& l = lab.play().lokum();
        if (l.mode == st::LokumMode::Wait && std::fabs(l.feet.x - lab.body().pos.x) < 6.5f) break;
        wait(lab, 1);
    }
}

// Lokum's shell onto the weight plate (34.5 - 35.5): he waits behind her (west), she faces east and sends it; it stops on
// the plate and he holds it: the plate door at 38 is open.
void shell_onto_plate(FeelLab& lab) {
    walk_to(lab, 32.6f);
    wait_for_lokum(lab);
    face(lab, 1);
    run(lab, 1, 0.0f, "Q");
    wait(lab, 120);
}

// foes: from the chapter's start: lamp_1 lit (her checkpoint), the moth and the beetle of 24 - 32, Lokum's shell on the
// plate, the beetle behind the plate door (39.5 - 43.5), then up the step to the balcony (47 - 61): the crow and the
// elder moth, by the competent foes player.
void play_foes(Played& p) {
    FeelLab lab;
    make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_foes");
    g_watch = &p.w;
    light(lab, 4.0f, 8.0f);
    note(lab, "checkpoint");
    FoesPlayer fp;
    fp.m.rng.seed(11u, 0x666f6573ull);   // "foes"
    fp.x_lo = 20.0f;
    fp.x_hi = 34.0f;
    walk_to(lab, 21.5f);
    for (std::int32_t i = 0; i < 9000 && (foe_alive_id(lab, "moth_1") || foe_alive_id(lab, "beetle_1")); ++i) {
        step(lab, lab_input(fp.step(lab)));
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    note(lab, "street");
    shell_onto_plate(lab);
    note(lab, "plate");
    fp.x_lo = 38.2f;
    fp.x_hi = 46.0f;
    for (std::int32_t i = 0; i < 9000 && foe_alive_id(lab, "beetle_2"); ++i) {
        step(lab, lab_input(fp.step(lab)));
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    note(lab, "door_beetle");
    // up to the balcony: the step (47 - 49, 1.4 m), then the balcony (49 - 61, 3.0 m), both one-way ledges
    walk_to(lab, 46.2f);
    run(lab, 1, 1.0f, "J");
    run(lab, 44, 0.4f, "j");
    walk_to(lab, 48.3f);
    run(lab, 1, 1.0f, "J");
    run(lab, 44, 0.6f, "j");
    walk_to(lab, 51.0f);
    note(lab, "balcony");
    fp.x_lo = 46.0f;
    fp.x_hi = 64.0f;
    for (std::int32_t i = 0; i < 12000 && (foe_alive_id(lab, "crow_1") || foe_alive_id(lab, "moth_elder")); ++i) {
        step(lab, lab_input(fp.step(lab)));
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    note(lab, "sky");
    wait(lab, 240);   // the sparks settle; she gathers what lies near
    g_watch = nullptr;
    p.flames_lost = fp.stats.hurt;
    record_end(lab, rec, p);
}

// keeper: from beside lamp_3 (x 81, lit: the forge's lamp before the arena; she takes its fire on her pole) into 05:17
// Golge Bekcisi's arena (86 - 114) at staff level 1 and five flames; the play check's competent player fights it (its
// rng seeded as the play check seeds seed n); then the tower lamp (120) is lit past the sunk gates: the chapter's end
// (ruling 16).
void play_keeper(Played& p, std::uint64_t seed) {
    FeelLab lab;
    make_lab(lab, st::Vec2{79.0f, 0.0f}, st::Gear{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_keeper");
    g_watch = &p.w;
    walk_to(lab, 80.0f);
    face(lab, 1);
    strike(lab);   // the pole takes lamp_3's 18:30 (a copy: the lamp keeps it)
    lab.mark("fire");
    stplayers::Competent c;
    stplayers::Stats stats;
    c.st = &stats;
    c.m.rng.seed(seed, 0x706c6179ull);   // "play", as the play check seeds it
    for (std::int32_t i = 0; i < 36000; ++i) {
        step(lab, lab_input(competent_step(c, lab)));
        if (p.w.keeper_beaten >= 0 && p.w.steps >= p.w.keeper_beaten + 30) break;
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    lab.mark("keeper");
    if (p.w.keeper_beaten >= 0) {
        // the gates sink; the tower lamp past the arena (its flame from her pole if a cut kindled it: 5.0)
        wait(lab, 120);
        walk_to(lab, 118.8f);
        face(lab, 1);
        strike(lab);
    }
    g_watch = nullptr;
    p.fight_s = p.w.keeper_began >= 0 && p.w.keeper_beaten >= 0 ? static_cast<double>(p.w.keeper_beaten - p.w.keeper_began) / 120.0 : -1.0;
    p.flames_lost = stats.flames_lost;
    p.chapter_end = lab.play().chapter_end(lab.world());
    record_end(lab, rec, p);
}

// lokum: Lokum's acts - his shell sent at a beetle (it flips it: she strikes its unarmoured belly; the moth near it is
// cut first by the competent foes player), the springboard (she lands on his shell from above: it bounces her high),
// his shell sent onto the weight plate (it stops there and he holds it: the plate door opens and she walks through).
// The fourth, the golden shell that stops the blow that would put her light out, is in the death record.
void play_lokum(Played& p) {
    FeelLab lab;
    make_lab(lab, st::Vec2{22.0f, 0.0f}, st::Gear{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_lokum");
    g_watch = &p.w;
    FoesPlayer fp;
    fp.m.rng.seed(11u, 0x6c6f6b75ull);   // "loku"
    fp.x_lo = 18.0f;
    fp.x_hi = 34.5f;
    fp.only = foe_slot(lab, "moth_1");
    for (std::int32_t i = 0; i < 8000 && foe_alive_id(lab, "moth_1"); ++i) {
        step(lab, lab_input(fp.step(lab)));
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    note(lab, "moth");
    // the shell at the beetle: Lokum behind her, she faces it and sends it; flipped (3 s on its back, no armour, x1.5),
    // it is struck until it breaks
    const std::int32_t beetle = foe_slot(lab, "beetle_1");
    walk_to(lab, 24.5f);
    wait_for_lokum(lab);
    for (std::int32_t attempt = 0; attempt < 8 && beetle >= 0 && st::foe_alive(lab.play().world().foes[static_cast<std::size_t>(beetle)]); ++attempt) {
        const st::Foe& f = lab.play().world().foes[static_cast<std::size_t>(beetle)];
        if (f.mode != st::FoeMode::Flipped) {
            // out of its claws' reach, facing it, Lokum within 12 m behind her
            const float dx = f.pos.x - lab.body().pos.x;
            if (std::fabs(dx) < 3.0f) walk_to(lab, f.pos.x - 4.0f, 400);
            face(lab, f.pos.x > lab.body().pos.x ? 1 : -1);
            if (lab.play().lokum().cooldown_left > 0 || lab.play().lokum().mode == st::LokumMode::Hidden) wait_for_lokum(lab);
            run(lab, 1, 0.0f, "Q");
            for (std::int32_t i = 0; i < 160; ++i) {
                wait(lab, 1);
                if (lab.play().world().foes[static_cast<std::size_t>(beetle)].mode == st::FoeMode::Flipped) break;
            }
        }
        for (std::int32_t i = 0; i < 400; ++i) {
            const st::Foe& g = lab.play().world().foes[static_cast<std::size_t>(beetle)];
            if (!st::foe_alive(g) || g.mode != st::FoeMode::Flipped) break;
            const float dx = g.pos.x - lab.body().pos.x;
            if (std::fabs(dx) > 1.3f) {
                step(lab, keys(dx > 0.0f ? 1.0f : -1.0f, "", false));
                continue;
            }
            if (lab.body().facing != (dx > 0.0f ? 1 : -1)) face(lab, dx > 0.0f ? 1 : -1);
            run(lab, 1, 0.0f, "X");
            wait(lab, 16);
        }
    }
    note(lab, "beetle");
    // the springboard: beside him, a jump that comes down on his shell's top
    wait(lab, 60);
    wait_for_lokum(lab);
    const float lx = lab.play().lokum().feet.x;
    const float side = lx < lab.body().pos.x ? 1.0f : -1.0f;
    walk_to(lab, lx + side * 1.6f);
    wait(lab, 20);
    const float target = lab.play().lokum().feet.x;
    run(lab, 1, 0.0f, "J");
    for (std::int32_t i = 0; i < 80; ++i) {
        const float dx = target - lab.body().pos.x;
        step(lab, keys(std::fabs(dx) > 0.15f ? (dx > 0.0f ? 0.5f : -0.5f) : 0.0f, "j", false));
        if (p.w.count(st::CombatEventKind::Bounced) > 0) break;
    }
    run(lab, 120, 0.0f, "");
    note(lab, "springboard");
    // the shell onto the plate (34.5 - 35.5): it stops there and he holds it: the door at 38 is open; she walks through
    shell_onto_plate(lab);
    note(lab, "plate");
    p.door_open = !lab.play().geometry(lab.play().geometry_index("plate_door")).there;
    walk_to(lab, 38.7f);
    p.through = lab.body().pos.x > 38.3f;
    wait(lab, 20);
    note(lab, "through");
    g_watch = nullptr;
    record_end(lab, rec, p);
}

// forge: at the lit forge lamp (13) U opens the forge's page; Enter buys the staff's second level (60 sparks); S down to
// Kivilcim Miknatisi (90) and Enter buys it (worn at once: a slot is free); Enter takes it off, Enter wears it again; U
// closes the page. Then at the townsperson (17) U opens the same forge and Esc (the cap) closes it. Her gear: 200 sparks.
void play_forge(Played& p) {
    FeelLab lab;
    st::Gear g;
    g.wallet.sparks = 200;
    make_lab(lab, st::Vec2{11.5f, 0.0f}, g);
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_forge");
    g_watch = &p.w;
    walk_to(lab, 12.4f);
    run(lab, 1, 0.0f, "G");
    wait(lab, 10);
    p.forge_opened = lab.play().forge_open();
    run(lab, 1, 0.0f, "X");   // Enter: the staff's next level
    wait(lab, 10);
    // down to the spark magnet's row (rows: staff, vessel, shell, then the six charms in gear.json's order)
    std::int32_t magnet_row = -1;
    for (std::size_t i = 0; i < lab.play().forge().rows.size(); ++i) {
        const st::ForgeRow& r = lab.play().forge().rows[i];
        if (r.kind == st::ForgeRowKind::Charm && r.index == static_cast<std::int32_t>(st::CharmId::SparkMagnet)) magnet_row = static_cast<std::int32_t>(i);
    }
    for (std::int32_t i = 0; i < 12 && lab.play().forge().selected != magnet_row; ++i) {
        run(lab, 1, 0.0f, "D");
        run(lab, 6, 0.0f, "");
    }
    run(lab, 1, 0.0f, "X");   // Enter: bought, and worn (a slot is free)
    wait(lab, 10);
    run(lab, 1, 0.0f, "X");   // Enter: taken off
    wait(lab, 10);
    run(lab, 1, 0.0f, "X");   // Enter: worn again
    wait(lab, 10);
    run(lab, 1, 0.0f, "G");   // U: closed
    wait(lab, 20);
    lab.mark("lamp_forge");
    walk_to(lab, 16.4f);
    run(lab, 1, 0.0f, "G");
    wait(lab, 20);
    p.forge_at_person = lab.play().forge_open() && lab.play().forge().place == st::ForgePlace::Townsperson;
    run(lab, 1, 0.0f, "C");   // Esc / right click: closed
    wait(lab, 20);
    g_watch = nullptr;
    p.gear = lab.play().gear();
    record_end(lab, rec, p);
}

// death: from the start, lamp_1 lit (her checkpoint); she walks into the moth and the beetle and does not fight: Lokum's
// golden shell stops the blow that would put her light out, then her light goes out; she kneels, the screen fades, she
// wakes at lamp_1's foot with a full vessel; the foes are back where they started.
void play_death(Played& p) {
    FeelLab lab;
    make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_death");
    g_watch = &p.w;
    light(lab, 4.0f, 8.0f);
    lab.mark("checkpoint");
    walk_to(lab, 29.0f);
    for (std::int32_t i = 0; i < 9000 && p.w.woke == 0; ++i) {
        // she stands by the beetle, facing it, and does nothing (its claws and the moth's dives come)
        const std::int32_t b = foe_slot(lab, "beetle_1");
        float move = 0.0f;
        if (b >= 0) {
            const float dx = lab.play().world().foes[static_cast<std::size_t>(b)].pos.x - lab.body().pos.x;
            if (std::fabs(dx) > 1.2f) move = dx > 0.0f ? 0.4f : -0.4f;
        }
        step(lab, keys(move, "", false));
    }
    lab.mark("woke");
    p.woke_x = lab.body().pos.x;
    wait(lab, 120);
    walk_to(lab, 12.0f);
    g_watch = nullptr;
    record_end(lab, rec, p);
}

// dungeon: into the clockmaker's house (E at x 21: the memory dungeon's entry, x 203), past its turning gear platform,
// its guardian (the Saatli guardian, 220 - 248) beaten by the play check's competent player, the Memory Bell (256) rung
// with E (a core, Kor Atilmasi for good, the Time Bridge over the street's pit wakes), and back out through its door.
void play_dungeon(Played& p, std::uint64_t seed) {
    FeelLab lab;
    make_lab(lab, st::Vec2{19.5f, 0.0f}, st::Gear{});
    stdemo::FeelRecorder rec;
    lab.set_recorder(&rec, false);
    rec.begin(lab, "combat_lab_dungeon");
    g_watch = &p.w;
    walk_to(lab, 20.6f);
    run(lab, 1, 0.0f, "E");
    wait(lab, 20);
    p.entered = lab.play().region() == 1;
    lab.mark("entered");
    walk_to(lab, 216.0f);
    stplayers::Competent c;
    stplayers::Stats stats;
    c.st = &stats;
    c.m.rng.seed(seed, 0x706c6179ull);
    for (std::int32_t i = 0; i < 36000; ++i) {
        step(lab, lab_input(competent_step(c, lab)));
        if (p.w.keeper_beaten >= 0 && p.w.steps >= p.w.keeper_beaten + 30) break;
        if (lab.play().her().act == st::HerAct::LightOut) break;
    }
    lab.mark("guardian");
    wait(lab, 150);   // its gates sink
    walk_to(lab, 255.4f);
    run(lab, 1, 0.0f, "E");
    wait(lab, 30);
    lab.mark("bell");
    walk_to(lab, 201.9f);
    run(lab, 1, 0.0f, "E");
    wait(lab, 30);
    p.back_out = lab.play().region() == 0;
    const std::int32_t bridge = lab.play().geometry_index("time_bridge");
    p.bridge = bridge >= 0 && lab.play().geometry(bridge).there;
    g_watch = nullptr;
    p.fight_s = p.w.keeper_began >= 0 && p.w.keeper_beaten >= 0 ? static_cast<double>(p.w.keeper_beaten - p.w.keeper_began) / 120.0 : -1.0;
    p.gear = lab.play().gear();
    record_end(lab, rec, p);
}

}  // namespace

// =================================================================================================
// Tests
// =================================================================================================

namespace {

// The chapter reads, with everything the brief asks of it.
void test_probe_reads(Suite& s) {
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> m;
    const bool ok = load_chapter(strip, cam, m);
    s.expect(ok, "probe_combat_lab.json reads" + (m.empty() ? std::string() : ": " + m[0]));
    if (!ok) return;
    const stdemo::PlayChapter& c = strip.play;
    s.expect(strip.combat && c.present && c.has_lokum && c.lokum_hour == 18 * 60 + 30, "combat on; Lokum with his 18:30");
    std::array<std::int32_t, 3> kinds = {};
    std::int32_t elders = 0;
    for (const st::FoeSpawn& f : c.layout.foes) {
        ++kinds[static_cast<std::size_t>(f.kind)];
        elders += f.elder ? 1 : 0;
    }
    s.expect(kinds[0] >= 1 && kinds[1] >= 1 && kinds[2] >= 1 && elders >= 1, "every foe kind and an elder");
    s.expect(c.arenas.size() == 2u && c.arenas[0].keeper == "golge_bekcisi" && c.arenas[1].keeper == "muhafiz_saatli",
             "05:17 Golge Bekcisi's arena and the dungeon's guardian");
    s.expect(c.regions.size() == 2u && c.regions[1].bell.present && c.regions[1].bell.ability == st::AbilityId::EmberDash,
             "a dungeon region with its Memory Bell");
    s.expect(c.layout.bulbs.size() == 4u && c.plates.size() == 1u && c.ground_lamps.size() == 7u, "the pogo chain, the plate, seven ground lamps");
    bool door = false;
    bool bridge = false;
    bool wheel = false;
    for (const stdemo::PlayGeometryDef& g : c.geometry) {
        door = door || (g.kind == stdemo::PlayGeometryKind::Door && g.plate == "plate_1");
        bridge = bridge || (g.kind == stdemo::PlayGeometryKind::Bridge && g.ability == static_cast<std::int32_t>(st::AbilityId::EmberDash));
        wheel = wheel || (g.kind == stdemo::PlayGeometryKind::Platform && g.path == stdemo::PlayPath::Circle);
    }
    s.expect(door && bridge && wheel, "the plate door, the Time Bridge (the bell's), a turning gear platform");
    bool forge_lit = false;
    for (const st::StrikeLamp& l : strip.world.lamps) forge_lit = forge_lit || (l.id == "lamp_forge" && l.lit);
    s.expect(forge_lit && c.townsperson.present, "the forge lamp lit; the townsperson");
    // its records name it: the same strip hash twice
    stdemo::Strip again;
    load_chapter(again, cam, m);
    s.expect(again.probe_hash == strip.probe_hash, "one hash");
    // the repair after the integration's review (finding 11): the rig says it is one (the shell then writes no progress and
    // no gear all session); no chapter of the game says so
    auto test_rig = [](const std::string& name) {
        std::string text;
        st::json::Value root;
        st::json::ParseError err;
        if (!read_file(g_data_dir + "/" + name, text) || !st::json::parse(text, root, err) || !root.is_object()) return -1;
        const st::json::Value* v = root.find("test_rig");
        return v != nullptr && v->is_bool() && v->as_bool(false) ? 1 : 0;
    };
    s.expect(test_rig("probe_combat_lab.json") == 1, "the combat lab is a test rig (\"test_rig\": true)");
    std::int32_t chapters_rig = 0;
    for (const char* name : {"probe.json", "probe_feel.json", "probe_chapter2.json", "probe_chapter3.json", "probe_chapter4.json", "probe_chapter5.json"}) {
        chapters_rig += test_rig(name) == 0 ? 0 : 1;
    }
    s.expect(chapters_rig == 0, "no chapter of the game is a test rig (" + st::fmt_int(chapters_rig) + ")");
}

// ---- the help strip (the director's ruling, 2026-12-01): only what the moment teaches ----

bool has_line(const stdemo::PlayView& v, stdemo::PlayVerb verb, stdemo::PlayHelpWhy why) {
    for (std::int32_t i = 0; i < v.hud.help_count; ++i) {
        const stdemo::PlayHelpLine& l = v.hud.help[static_cast<std::size_t>(i)];
        if (l.verb == verb && l.why == why) return true;
    }
    return false;
}

const stdemo::PlayHelpLine* line_of(const stdemo::PlayView& v, stdemo::PlayVerb verb) {
    for (std::int32_t i = 0; i < v.hud.help_count; ++i) {
        if (v.hud.help[static_cast<std::size_t>(i)].verb == verb) return &v.hud.help[static_cast<std::size_t>(i)];
    }
    return nullptr;
}

// What breaks the ruling in this frame: more than four lines, a verb twice, a line while the forge's page is open or her
// light is out, an empty text, a fade outside 0 - 1, a line whose reason does not hold.
std::int32_t help_mistakes(const FeelLab& lab, const stdemo::PlayView& v) {
    const stdemo::PlayHud& h = v.hud;
    const stdemo::LabPlay& play = lab.play();
    const st::LaleCombat& her = play.her();
    const st::Vec2 at = lab.body().pos;
    std::int32_t bad = h.help_count > stdemo::play_view_max_help ? 1 : 0;
    if (h.help_count > 0 && (play.forge_open() || her.act == st::HerAct::LightOut)) ++bad;
    for (std::int32_t i = 0; i < h.help_count && i < stdemo::play_view_max_help; ++i) {
        const stdemo::PlayHelpLine& l = h.help[static_cast<std::size_t>(i)];
        for (std::int32_t k = 0; k < i; ++k) bad += h.help[static_cast<std::size_t>(k)].verb == l.verb ? 1 : 0;
        if (!(l.alpha > 0.0f && l.alpha <= 1.0f) || l.keys.empty() || l.tr.empty() || l.en.empty()) ++bad;
        bool holds = true;
        switch (l.why) {
            case stdemo::PlayHelpWhy::Start: holds = play.chapter_steps() < static_cast<std::uint32_t>(stdemo::play_view_help_steps); break;
            case stdemo::PlayHelpWhy::FoeNear: {
                holds = h.keeper;
                const st::CombatWorld& w = play.world();
                for (std::int32_t f = 0; f < w.foe_count; ++f) {
                    const st::Foe& foe = w.foes[static_cast<std::size_t>(f)];
                    if (!foe.used || foe.mode == st::FoeMode::Dead || foe.mode == st::FoeMode::Dying) continue;
                    holds = holds || (std::fabs(foe.pos.x - at.x) <= 6.0f && std::fabs(foe.pos.y - at.y) <= 4.0f);
                }
                break;
            }
            case stdemo::PlayHelpWhy::Taught:
                holds = false;
                for (const stdemo::PlayTeach& t : play.chapter().teach) holds = holds || (t.verb == l.verb && at.x >= t.x0 && at.x <= t.x1);
                break;
            case stdemo::PlayHelpWhy::EnergyReady:
                holds = l.verb == stdemo::PlayVerb::Focus ? her.energy >= play.data().her.focus_cost && her.flames < her.max_flames
                                                          : her.energy >= play.data().her.wave_cost;
                break;
            case stdemo::PlayHelpWhy::LokumTask: {
                const st::LokumMode lm = play.lokum().mode;
                holds = play.lokum_on() && l.verb == stdemo::PlayVerb::Lokum &&
                        (lm == st::LokumMode::Follow || lm == st::LokumMode::Hurry || lm == st::LokumMode::Wait);
                break;
            }
            case stdemo::PlayHelpWhy::AtLamp: holds = h.prompt.forge && l.verb == stdemo::PlayVerb::Forge; break;
            case stdemo::PlayHelpWhy::AtTownsperson: {
                const stdemo::PlayTownsperson& p = play.chapter().townsperson;
                holds = p.present && std::fabs(p.x - at.x) <= p.talk_range;
                break;
            }
        }
        bad += holds ? 0 : 1;
    }
    return bad;
}

// A committed record replayed with the view every step: frames showing each verb's line, and the frames' mistakes.
struct HelpSeen {
    std::array<std::int32_t, stdemo::play_verb_count> frames = {};
    std::array<std::int32_t, stdemo::play_verb_count> taught = {};   // frames where the line showed as taught there
    std::int32_t mistakes = 0;
    std::int32_t most = 0;
};

bool replay_help(std::string_view name, HelpSeen& seen) {
    std::string text;
    if (!read_file(g_data_dir + "/combat_lab_" + std::string(name) + "_replay.txt", text)) return false;
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(text, r, err)) return false;
    FeelLab lab;
    make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(r, lab, 0.0f, why)) return false;
    stdemo::PlayView v;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        stdemo::play_view(lab, v);
        seen.mistakes += help_mistakes(lab, v);
        seen.most = st::max_of(seen.most, v.hud.help_count);
        for (std::int32_t i = 0; i < v.hud.help_count; ++i) {
            const stdemo::PlayHelpLine& l = v.hud.help[static_cast<std::size_t>(i)];
            ++seen.frames[static_cast<std::size_t>(l.verb)];
            if (l.why == stdemo::PlayHelpWhy::Taught) ++seen.taught[static_cast<std::size_t>(l.verb)];
        }
    }
    return true;
}

// The director's ruling (2026-12-01): the help strip shows only what the moment teaches - at most four lines, one a
// verb, each for its reason - and a verb's line fades out once she has used it a few times.
void test_help_moments(Suite& s) {
    using stdemo::PlayHelpWhy;
    using stdemo::PlayVerb;
    FeelLab lab;
    s.expect(make_lab(lab, st::Vec2{4.0f, 0.0f}, st::Gear{}), "the lab at lamp_start");
    stdemo::PlayView v;
    wait(lab, 10);
    stdemo::play_view(lab, v);
    s.expect(v.hud.help_count == 3 && has_line(v, PlayVerb::Move, PlayHelpWhy::Start) && has_line(v, PlayVerb::Jump, PlayHelpWhy::Start) &&
                 has_line(v, PlayVerb::Forge, PlayHelpWhy::AtLamp) && help_mistakes(lab, v) == 0,
             "the start at a lit lamp, no foe near: run, jump and U (" + st::fmt_int(v.hud.help_count) + " lines)");
    // three seconds of walking: the run's line fades out over a second, then stays away
    std::int32_t guard = 0;
    while (lab.play().verb_learned_at(PlayVerb::Move) == 0u && guard < 3000) {
        step(lab, keys(guard % 160 < 80 ? 1.0f : -1.0f, "", false));
        ++guard;
    }
    wait(lab, 60);
    stdemo::play_view(lab, v);
    const stdemo::PlayHelpLine* run_line = line_of(v, PlayVerb::Move);
    s.expect(run_line != nullptr && run_line->alpha > 0.3f && run_line->alpha < 0.7f,
             "walked 3 s: the run's line fading (alpha " + (run_line != nullptr ? f1(static_cast<double>(run_line->alpha)) : std::string("-")) + ")");
    wait(lab, 70);
    stdemo::play_view(lab, v);
    s.expect(line_of(v, PlayVerb::Move) == nullptr && line_of(v, PlayVerb::Jump) != nullptr, "a second on it is gone; the jump's stays");
    for (std::int32_t i = 0; i < 3; ++i) {
        run(lab, 1, 0.0f, "J");
        wait(lab, 90);
    }
    wait(lab, 130);
    stdemo::play_view(lab, v);
    s.expect(lab.play().verb_uses(PlayVerb::Jump) >= 3 && line_of(v, PlayVerb::Jump) == nullptr, "three jumps: its line gone too");
    // U at the lit forge lamp; U and E at the townsperson; none while the forge's page is open
    walk_to(lab, 13.0f);
    stdemo::play_view(lab, v);
    s.expect(has_line(v, PlayVerb::Forge, PlayHelpWhy::AtLamp), "at the lit forge lamp: U, the forge");
    walk_to(lab, 17.0f);
    stdemo::play_view(lab, v);
    s.expect(has_line(v, PlayVerb::Forge, PlayHelpWhy::AtTownsperson) && has_line(v, PlayVerb::Talk, PlayHelpWhy::AtTownsperson),
             "at the townsperson: U and E");
    run(lab, 1, 0.0f, "G");
    stdemo::play_view(lab, v);
    s.expect(lab.play().forge_open() && v.hud.help_count == 0, "the forge's page open: no lines");
    s.expect(help_mistakes(lab, v) == 0, "every line for its reason");
    // where the chapter teaches the dash (36 - 44: the second beetle's patrol) and the parry (50 - 62: the crow)
    FeelLab dash;
    make_lab(dash, st::Vec2{37.0f, 0.0f}, st::Gear{});
    wait(dash, 10);
    stdemo::play_view(dash, v);
    s.expect(has_line(v, PlayVerb::Dash, PlayHelpWhy::Taught) && has_line(v, PlayVerb::Strike, PlayHelpWhy::FoeNear) &&
                 v.hud.help_count == stdemo::play_view_max_help && help_mistakes(dash, v) == 0,
             "in the dash's place by a beetle: strike, dash, run, jump (four lines, no more)");
    FeelLab parry;
    make_lab(parry, st::Vec2{52.0f, 0.0f}, st::Gear{});
    wait(parry, 10);
    stdemo::play_view(parry, v);
    s.expect(has_line(v, PlayVerb::Parry, PlayHelpWhy::Taught), "under the crow: the parry, as the chapter teaches it there");
    // the records: Q near Lokum's tasks, F and R when the energy allows, the parry taught in the arena, never a wrong line
    HelpSeen lok;
    HelpSeen kee;
    s.expect(replay_help("lokum", lok) && replay_help("keeper", kee), "the lokum and keeper records replay with the view");
    const auto at = [](const HelpSeen& h, PlayVerb verb) { return h.frames[static_cast<std::size_t>(verb)]; };
    out("  help: lokum record Q " + st::fmt_int(at(lok, PlayVerb::Lokum)) + " frames; keeper record F " + st::fmt_int(at(kee, PlayVerb::Focus)) +
        ", R " + st::fmt_int(at(kee, PlayVerb::Wave)) + ", strike " + st::fmt_int(at(kee, PlayVerb::Strike)) + ", parry taught " +
        st::fmt_int(kee.taught[static_cast<std::size_t>(PlayVerb::Parry)]) + " frames; at most " + st::fmt_int(st::max_of(lok.most, kee.most)) +
        " lines\n");
    s.expect(at(lok, PlayVerb::Lokum) > 0 && lok.mistakes == 0 && lok.most <= stdemo::play_view_max_help,
             "lokum: Q near his tasks (" + st::fmt_int(at(lok, PlayVerb::Lokum)) + " frames), every line for its reason");
    s.expect(at(kee, PlayVerb::Focus) + at(kee, PlayVerb::Wave) > 0 && kee.taught[static_cast<std::size_t>(PlayVerb::Parry)] > 0 &&
                 kee.mistakes == 0 && kee.most <= stdemo::play_view_max_help,
             "keeper: F / R when the energy allows (" + st::fmt_int(at(kee, PlayVerb::Focus)) + " / " + st::fmt_int(at(kee, PlayVerb::Wave)) +
                 " frames), the parry taught in its arena (" + st::fmt_int(kee.taught[static_cast<std::size_t>(PlayVerb::Parry)]) +
                 "), every line for its reason");
}

// The world view at the chapter's start and in the fights: design 16's asset ids, stable ids, the camera's culling, no drop.
void test_view(Suite& s) {
    FeelLab lab;
    s.expect(make_lab(lab, st::Vec2{22.0f, 0.0f}, st::Gear{}), "the lab");
    stdemo::PlayView v;
    for (std::int32_t i = 0; i < 30; ++i) step(lab, keys(0.0f, "", false));
    stdemo::play_view(lab, v);
    s.expect(v.on && v.hud.shown && v.hud.flames == 5 && v.hud.max_flames == 5 && v.dropped == 0, "the view: on, five flames, nothing dropped");
    std::int32_t moth = 0;
    std::int32_t beetle = 0;
    std::int32_t lamps = 0;
    std::int32_t lokum = 0;
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(i)];
        moth += p.asset.substr(0, 12) == "pk_foe_moth_" ? 1 : 0;
        beetle += p.asset.substr(0, 14) == "pk_foe_beetle_" ? 1 : 0;
        lamps += p.asset == "pk_prop_ground_lamp" ? 1 : 0;
        lokum += p.asset == "pk_lokum_tortoise" ? 1 : 0;
    }
    s.expect(moth == 3 && beetle == 5, "the moth as three parts and the beetle as five (design 16): " + st::fmt_int(moth) + ", " + st::fmt_int(beetle));
    s.expect(lamps >= 1 && v.culled > 0, "the forge lamp in view; the far ones culled (" + st::fmt_int(v.culled) + ")");
    (void)lokum;
    // stable ids: the same part keeps its id while it lives
    stdemo::PlayView v2;
    for (std::int32_t i = 0; i < 12; ++i) step(lab, keys(0.0f, "", false));
    stdemo::play_view(lab, v2);
    bool same = true;
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        const stdemo::PlayPart& a = v.parts[static_cast<std::size_t>(i)];
        for (std::int32_t j = 0; j < v2.part_count; ++j) {
            const stdemo::PlayPart& b = v2.parts[static_cast<std::size_t>(j)];
            if (a.id == b.id && a.asset != b.asset) same = false;
        }
    }
    s.expect(same, "an id keeps its asset");
    // the help strip at the start: the movement's lines, the strike's (the moth 5 m ahead); the pause screen's full list
    s.expect(has_line(v, stdemo::PlayVerb::Move, stdemo::PlayHelpWhy::Start) && has_line(v, stdemo::PlayVerb::Jump, stdemo::PlayHelpWhy::Start) &&
                 has_line(v, stdemo::PlayVerb::Strike, stdemo::PlayHelpWhy::FoeNear) && v.hud.help_count <= stdemo::play_view_max_help &&
                 help_mistakes(lab, v) == 0,
             "the help strip at the start: run and jump (the start), strike (the moth near); " + st::fmt_int(v.hud.help_count) + " lines");
    std::vector<stdemo::PlayLine> help;
    stdemo::play_help_lines(help);
    s.expect(help.size() >= 10u && !help[0].tr.empty() && !help[0].en.empty(), "the pause screen's list: every verb, Turkish first");
}

// The records' digests (engineer B, 2026-12-01; native/demo/Makefile DIGEST_LAB_*): every configuration plays each to
// this digest, and its committed file (Content/Sunturn/Data/combat_lab_<name>_replay.txt) replays to it byte for byte.
constexpr std::uint64_t digest_foes = 0x12b9f61ab39320b8ull;
// The balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md) re-made three of them with
// this file's own players (make combat_lab_records) after its data change: keeper (05:17 Golge Bekcisi 118 health, its
// slashes over its body and head, its landing 2.2 m high: the same competent player wins in 96.7 s; was
// edfb2726b63c6292), dungeon (the Saatli guardian 110 health, its re-aimed swipe over its head, its hop's box: was
// 28f46c662a41fde6), death (no keeper fights in it, but her wake resets the world's keepers to their new full health,
// which the digest folds: was 53ecae4ea9175513). foes, lokum and forge did not move.
constexpr std::uint64_t digest_keeper = 0xca5f30d656d96614ull;
constexpr std::uint64_t digest_lokum = 0x3843236d0bfed623ull;
constexpr std::uint64_t digest_forge = 0xec66d89d7fe848a7ull;
constexpr std::uint64_t digest_death = 0xbcbe89bd14d3feb4ull;
constexpr std::uint64_t digest_dungeon = 0x6485fb5cb819d9edull;
// the keeper's record is the play check's competent player with its rng seeded as seed 1 (in the lab's real loop seeds
// 1 - 8 won 74 - 90 s: test explore_keeper_seeds; since the balance designer's chapter check this 28 m test arena is
// not where keeper I is balanced - its chapter's 15.5 m hall is: native/demo/balance_chapters.cpp)
constexpr std::uint64_t keeper_seed = 1u;

// Played twice to one text; written (--records); parsed; replayed byte for byte on a fresh lab of the chapter (its replay
// restarts where it began, with its gear and seed); its digest the pinned one.
void check_record(Suite& s, std::string_view name, const Played& a, const Played& b, std::uint64_t pinned) {
    s.expect(a.text == b.text && !a.text.empty(), "played twice: the same record, byte for byte");
    if (!g_records_dir.empty()) {
        const std::string path = g_records_dir + "/combat_lab_" + std::string(name) + "_replay.txt";
        s.expect(write_file(path, a.text), "written to " + path);
    }
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    s.expect(stdemo::parse_feel_record(a.text, r, err) && r.format == stdemo::feel_record_format_combat && r.probe == "probe_combat_lab",
             "a format-5 record naming its probe (" + err.message + ")");
    FeelLab c;
    make_lab(c, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, c, 0.0f, why), "it replays (" + why + ")");
    while (!rp.finished()) rp.step(c, nullptr);
    s.expect(rp.finish(c) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(c) == r.final_digest,
             "byte for byte: marks, events and the final digest");
    out("  record " + std::string(name) + ": " + st::fmt_int(r.step_count) + " steps (" + f1(static_cast<double>(r.step_count) / 120.0) +
        " s), digest " + stdemo::replay_hex(r.final_digest) + "\n");
    s.expect(r.final_digest == pinned, "its digest is the pinned one (" + stdemo::replay_hex(r.final_digest) + ")");
}

void test_record_foes(Suite& s) {
    Played a;
    Played b;
    play_foes(a);
    play_foes(b);
    const Watch& w = a.w;
    s.expect(w.count(st::CombatEventKind::Checkpoint) >= 1, "lamp_1 lit: her checkpoint");
    s.expect(w.killed[static_cast<std::size_t>(st::FoeKind::Moth)] >= 2 && w.killed[static_cast<std::size_t>(st::FoeKind::Beetle)] >= 2 &&
                 w.killed[static_cast<std::size_t>(st::FoeKind::Crow)] >= 1 && w.elders_killed >= 1,
             "every foe kind broken, the elder too (moths " + st::fmt_int(w.killed[0]) + ", beetles " + st::fmt_int(w.killed[1]) + ", crow " +
                 st::fmt_int(w.killed[2]) + ")");
    s.expect(w.count(st::CombatEventKind::LightOut) == 0 && w.count(st::CombatEventKind::Hurt) <= 3,
             "a competent player: her light never out, hurt " + st::fmt_int(w.count(st::CombatEventKind::Hurt)) + " times");
    s.expect(w.count(st::CombatEventKind::FragmentGained) >= 1, "the marked elder's mainspring fragment");
    out("  foes: hurt " + st::fmt_int(w.count(st::CombatEventKind::Hurt)) + ", parried " + st::fmt_int(w.count(st::CombatEventKind::Parried)) +
        ", reflected " + st::fmt_int(w.count(st::CombatEventKind::Reflected)) + ", sparks gathered " +
        st::fmt_int(w.count(st::CombatEventKind::SparkGathered)) + "\n");
    check_record(s, "foes", a, b, digest_foes);
}

void test_record_keeper(Suite& s) {
    Played a;
    Played b;
    play_keeper(a, keeper_seed);
    play_keeper(b, keeper_seed);
    const Watch& w = a.w;
    s.expect(w.keeper_began >= 0 && w.keeper_beaten >= 0 && w.count(st::CombatEventKind::LightOut) == 0,
             "05:17 Golge Bekcisi beaten at staff level 1, five flames, her light never out");
    s.expect(a.fight_s >= 60.0 && a.fight_s <= 120.0, "the fight lasts 60 - 120 s (the brief): " + f1(a.fight_s) + " s");
    s.expect(a.chapter_end, "the tower lamp lit after the keeper: the chapter's end (ruling 16)");
    out("  keeper: " + f1(a.fight_s) + " s, hurt " + st::fmt_int(w.count(st::CombatEventKind::Hurt)) + ", parried " +
        st::fmt_int(w.count(st::CombatEventKind::Parried)) + ", kneels " + st::fmt_int(w.count(st::CombatEventKind::KeeperKneel)) + "\n");
    check_record(s, "keeper", a, b, digest_keeper);
}

void test_record_lokum(Suite& s) {
    Played a;
    Played b;
    play_lokum(a);
    play_lokum(b);
    const Watch& w = a.w;
    s.expect(w.count(st::CombatEventKind::FoeFlipped) >= 1 && w.killed[static_cast<std::size_t>(st::FoeKind::Beetle)] >= 1,
             "his shell flips the beetle; she breaks it on its back");
    s.expect(w.count(st::CombatEventKind::Bounced) >= 1, "the springboard bounces her");
    s.expect(a.door_open && a.through, "his shell on the plate holds the door open; she walks through");
    check_record(s, "lokum", a, b, digest_lokum);
}

void test_record_forge(Suite& s) {
    Played a;
    Played b;
    play_forge(a);
    play_forge(b);
    s.expect(a.forge_opened && a.forge_at_person, "U opens the forge at the lit lamp and at the townsperson");
    s.expect(a.gear.levels[0] == 2 && st::gear_owns(a.gear, st::CharmId::SparkMagnet) && st::gear_wears(a.gear, st::CharmId::SparkMagnet) &&
                 a.gear.wallet.sparks == 200 - 60 - 90,
             "the staff's second level and Kivilcim Miknatisi bought and worn (" + st::fmt_int(a.gear.wallet.sparks) + " sparks left)");
    s.expect(a.w.forge_bought == 2 && a.w.forge_wore >= 1, "two purchases, a charm worn again after it was taken off");
    check_record(s, "forge", a, b, digest_forge);
}

void test_record_death(Suite& s) {
    Played a;
    Played b;
    play_death(a);
    play_death(b);
    const Watch& w = a.w;
    s.expect(w.count(st::CombatEventKind::GoldenShell) >= 1, "Lokum's golden shell stops the blow that would put her light out");
    s.expect(w.count(st::CombatEventKind::LightOut) == 1 && w.woke == 1 && std::fabs(a.woke_x - 8.0f) < 0.6f,
             "her light out once; she wakes at lamp_1's foot (x " + f1(static_cast<double>(a.woke_x)) + ")");
    check_record(s, "death", a, b, digest_death);
}

void test_record_dungeon(Suite& s) {
    Played a;
    Played b;
    play_dungeon(a, keeper_seed);
    play_dungeon(b, keeper_seed);
    s.expect(a.entered && a.back_out, "E into the memory dungeon and back out through its door");
    s.expect(a.w.keeper_beaten >= 0 && a.w.count(st::CombatEventKind::LightOut) == 0, "the guardian beaten (" + f1(a.fight_s) + " s)");
    s.expect(a.w.bell_rung >= 0 && st::gear_has_ability(a.gear, st::AbilityId::EmberDash) && a.gear.wallet.cores == 1 && a.bridge,
             "the Memory Bell: a core, Kor Atilmasi for good, the Time Bridge over the pit");
    check_record(s, "dungeon", a, b, digest_dungeon);
}

// The world view in the fights: the keeper's parts and gates, a slash arc's colour, the HUD's bars (from the keeper's
// record replayed to moments of it).
void test_view_fights(Suite& s) {
    Played k;
    play_keeper(k, keeper_seed);
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(k.text, r, err)) {
        s.expect(false, "the keeper's record parses");
        return;
    }
    FeelLab lab;
    make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelReplay rp;
    std::string why;
    rp.begin(r, lab, 0.0f, why);
    bool keeper_parts = false;
    bool gates = false;
    bool bars = false;
    bool slash = false;
    std::int32_t most_parts = 0;
    std::int32_t most_glows = 0;
    std::int32_t dropped = 0;
    std::int32_t sunk = 0;
    std::int32_t help_wrong = 0;          // a line whose reason does not hold, more than four, one verb twice
    std::int32_t help_frames = 0;
    std::int32_t pill_in_air = 0;
    stdemo::PlayView v;
    st::CombatView cv;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        stdemo::play_view(lab, v);
        st::combat_view(lab.play().world(), lab.play().her(), lab.play().data(), lab.play().mods(), cv);
        most_parts = st::max_of(most_parts, v.part_count);
        most_glows = st::max_of(most_glows, v.glow_count);
        dropped += v.dropped;
        help_wrong += help_mistakes(lab, v);
        help_frames += v.hud.help_count > 0 ? 1 : 0;
        pill_in_air += v.hud.prompt.interact != stdemo::PlayInteract::None && !st::body_grounded(lab.body()) ? 1 : 0;
        std::int32_t kp = 0;
        for (std::int32_t i = 0; i < v.part_count; ++i) {
            const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(i)];
            const bool keeper = p.asset.substr(0, 11) == "pk_keeper1_";
            kp += keeper ? 1 : 0;
            gates = gates || p.asset == "pk_prop_arena_gate";
            // its parts stand on its feet: the crouch squashes the cloak and bends it at the hips, never sinks it
            const bool its = keeper && cv.keeper.shown && p.role == stdemo::PlayPartRole::Keeper;
            const float floor_y = cv.keeper.feet.y + (p.asset == "pk_keeper1_body" ? 0.25f : -0.01f);
            sunk += its && p.pos.y < floor_y ? 1 : 0;
            if (its && p.asset == "pk_keeper1_arm_r") {
                // the halberd's foot (the stand-in's reach: 0.62 of its 3.63 m below the shoulder) above the floor:
                // the y of rot * (0, -reach, 0) is -reach * (1 - 2 (x^2 + z^2))
                const float x = p.rot[0];
                const float z = p.rot[2];
                const float down = -0.62f * 3.63f * p.scale.y;
                const float foot_y = p.pos.y + down * (1.0f - 2.0f * (x * x + z * z));
                sunk += foot_y < cv.keeper.feet.y - 0.05f ? 1 : 0;
            }
        }
        keeper_parts = keeper_parts || kp == 5;
        bars = bars || (v.hud.keeper && v.hud.keeper_health > 0.0f && v.hud.keeper_health < 1.0f && v.hud.keeper_name_tr == "05:17 G\xC3\xB6lge Bek\xC3\xA7isi");
        if (v.slash_count > 0) {
            const stdemo::PlaySlash& sl = v.slashes[0];
            slash = slash || (sl.staff_level == 1 && sl.r > sl.b && sl.age >= 0 && sl.age <= 14);
        }
    }
    s.expect(keeper_parts && gates, "05:17 Golge Bekcisi as its five parts (pk_keeper1_*), the arena's gates risen");
    s.expect(sunk == 0, "its parts stand on its feet in every frame (" + st::fmt_int(sunk) + " below)");
    s.expect(bars, "its health and name on the HUD while its fight is on");
    s.expect(help_wrong == 0 && help_frames > 0 && pill_in_air == 0,
             "the help strip: at most four lines, one a verb, each for its reason (" + st::fmt_int(help_frames) + " frames with lines, " +
                 st::fmt_int(help_wrong) + " wrong); E's pill only while she stands (" + st::fmt_int(pill_in_air) + " frames)");
    s.expect(slash, "her slash: copper at staff level 1, 0 - 14 steps old");
    s.expect(dropped == 0 && most_parts < stdemo::play_view_max_parts && most_glows < stdemo::play_view_max_glows,
             "nothing dropped (the most parts in a frame " + st::fmt_int(most_parts) + ", glows " + st::fmt_int(most_glows) + ")");
    // the lab's own world view in the same frames: nothing dropped, its glow ids above the shell's own
    stdemo::LabWorldView wv;
    lab.world_view(wv);
    bool ids = true;
    for (std::int32_t i = 0; i < wv.glow_count; ++i) ids = ids && wv.glows[static_cast<std::size_t>(i)].id >= stdemo::lab_glow_id_base;
    s.expect(ids && wv.glows_dropped == 0 && wv.parts_dropped == 0 && wv.lights_dropped == 0, "the lab's view: ids in their block, nothing dropped");
}

// Engineer C (the shell): the committed keeper and dungeon records replayed with the view and the lab's camera every step.
// (1) Every part the view emits has a stand-in box (play_part_box: what the shell draws in grey while its generated piece
// is not imported) or is one of the three light effects the shell leaves undrawn when missing. (2) The arena camera
// (ruling 20, design 3.1 and 3.3): 19 m on the street; once a fight has been on for 0.6 s, the arena distance (21 m) and
// the arena framed (its middle when it fits the view, else her look clamped inside it); back to 19 m a second after it.
// (3) The frame's report and events equal the steps' own when a replay steps one at a time.
void test_shell_view(Suite& s) {
    std::int32_t missing_box = 0;
    std::string first_missing;
    std::int32_t parts_seen = 0;
    float street_most = 0.0f;
    float arena_least = 100.0f;
    float arena_most = 0.0f;
    std::int32_t framed_bad = 0;
    std::int32_t arena_frames = 0;
    float after_dist = 0.0f;
    std::int32_t report_bad = 0;
    for (const char* name : {"keeper", "dungeon"}) {
        std::string text;
        stdemo::FeelRecord r;
        stdemo::ReplayError err;
        if (!read_file(g_data_dir + "/combat_lab_" + std::string(name) + "_replay.txt", text) ||
            !stdemo::parse_feel_record(text, r, err)) {
            s.expect(false, std::string("the committed ") + name + " record reads");
            continue;
        }
        FeelLab lab;
        make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
        stdemo::FeelReplay rp;
        std::string why;
        if (!rp.begin(r, lab, 0.0f, why)) {
            s.expect(false, std::string("the ") + name + " record begins: " + why);
            continue;
        }
        stdemo::PlayView v;
        std::int32_t on_steps = 0;
        std::int32_t off_steps = 1000;
        bool was_on = false;
        while (!rp.finished()) {
            rp.step(lab, nullptr);
            stdemo::play_view(lab, v);
            for (std::int32_t i = 0; i < v.part_count; ++i) {
                const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(i)];
                ++parts_seen;
                st::Vec3 lo;
                st::Vec3 hi;
                const bool light = p.asset == "pk_fx_slash_arc" || p.asset == "pk_fx_shock_ring" || p.asset == "pk_fx_sun_crescent";
                const bool box = stdemo::play_part_box(lab.play().data(), p.standin.empty() ? p.asset : p.standin, lo, hi);
                if (light == box || (box && !(lo.x < hi.x && lo.y < hi.y && lo.z < hi.z))) {
                    ++missing_box;
                    if (first_missing.empty()) first_missing = std::string(p.asset);
                }
            }
            const bool on = lab.play().out().arena_on;
            on_steps = on ? on_steps + 1 : 0;
            off_steps = on ? 0 : off_steps + 1;
            const stdemo::LabCameraView& cam = lab.camera();
            if (!on && !was_on && off_steps > 200) street_most = st::max_of(street_most, cam.distance);
            if (on && on_steps > 80 && !lab.frozen()) {
                ++arena_frames;
                arena_least = st::min_of(arena_least, cam.distance);
                arena_most = st::max_of(arena_most, cam.distance);
                const float x0 = st::min_of(lab.play().out().arena_x0, lab.play().out().arena_x1);
                const float x1 = st::max_of(lab.play().out().arena_x0, lab.play().out().arena_x1);
                const float half = 21.0f * std::tan(0.5f * cam.fov_v * 3.14159265f / 180.0f) * (16.0f / 9.0f);
                // the camera follows the framed x with its smoothing (0.28 s): allow it 2.5 m of lag behind a dash
                const bool fits = x1 - x0 <= 2.0f * half;
                const float want_lo = fits ? 0.5f * (x0 + x1) - 2.5f : x0 + half - 2.5f;
                const float want_hi = fits ? 0.5f * (x0 + x1) + 2.5f : x1 - half + 2.5f;
                framed_bad += (cam.target.x < want_lo || cam.target.x > want_hi) ? 1 : 0;
            }
            if (was_on && !on) after_dist = 0.0f;
            if (!on && off_steps == 140) after_dist = st::max_of(after_dist, cam.distance);
            was_on = on;
            // one step a call: the frame's report is this step's own
            const stdemo::PlayStepReport& a = lab.play().report();
            const stdemo::PlayStepReport& b = lab.play_frame_report();
            report_bad += (a.talk != b.talk || a.room != b.room || a.gear_changed != b.gear_changed || a.bell_rung != b.bell_rung ||
                           a.woke != b.woke || a.world_step != b.world_step || a.region_to != b.region_to)
                              ? 1
                              : 0;
            if (a.world_step) {
                report_bad += lab.play_frame_events().count == lab.play().out().events.count ? 0 : 1;
            } else {
                report_bad += lab.play_frame_events().count == 0 ? 0 : 1;
            }
        }
    }
    s.expect(parts_seen > 0 && missing_box == 0, "every part has its stand-in box, the three light effects none (" + st::fmt_int(parts_seen) +
                                                     " parts; first wrong: " + (first_missing.empty() ? std::string("-") : first_missing) + ")");
    s.expect(street_most > 18.9f && street_most < 19.1f, "the street camera at 19 m (" + f1(static_cast<double>(street_most)) + ")");
    s.expect(arena_frames > 0 && arena_least > 20.95f && arena_most < 21.05f,
             "in a fight the arena camera at 21 m (" + f1(static_cast<double>(arena_least)) + " - " + f1(static_cast<double>(arena_most)) + ", " + st::fmt_int(arena_frames) + " frames)");
    s.expect(framed_bad == 0, "the arena framed: its middle or her look inside it (" + st::fmt_int(framed_bad) + " frames off)");
    s.expect(after_dist > 18.9f && after_dist < 19.1f, "back to 19 m after the fight (" + f1(static_cast<double>(after_dist)) + ")");
    s.expect(report_bad == 0, "a replay's frame report and events are its step's own (" + st::fmt_int(report_bad) + " differ)");
}

// ---- engineer C, the director after content stage 2a: the house that opens a dungeon comes from the data (Kyoto's
// opens from its second house), and the warm columns the shell shimmers over are every column that lifts her (the
// chapter's and, while its fight is on, the arena's: Kizil Ruzgar has two) ----

// A committed record replayed on the combat lab's chapter changed by `change` (the strip's probe hash is the file's, so
// the record still begins; a change that never touches her keeps the replay byte for byte). The record r is the caller's:
// the replay reads it to the end.
template <typename Change>
bool replay_changed(const char* name, Change change, FeelLab& lab, stdemo::FeelReplay& rp, stdemo::FeelRecord& r, std::string& why) {
    std::string text;
    stdemo::ReplayError err;
    if (!read_file(g_data_dir + "/combat_lab_" + std::string(name) + "_replay.txt", text) || !stdemo::parse_feel_record(text, r, err)) {
        why = std::string("the committed ") + name + " record does not read";
        return false;
    }
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> m;
    if (!load_chapter(strip, cam, m)) {
        why = "the combat lab's probe does not read";
        return false;
    }
    change(strip);
    lab.init(strip, st::feel_defaults(), "");
    lab.set_camera_params(cam);
    return rp.begin(r, lab, 0.0f, why);
}

// ---- the repair after the integration's review (finding 5, design 10): the memory dungeon's own look ----
// The committed region_looks.json reads ("memory": no sun, no sky, no moon key, the street's cards hidden, its fog and
// grade); its reader refuses and clamps as the probe's "look" does; the look applied to a sky and eased toward it (the
// sun's direction at the half: no twilight mid-way); and the lab's ease at the door, replaying the dungeon record byte for
// byte: 0 on the street, the dungeon's look the target from the step she enters, its weight 0.5 after 0.3 s and whole
// after 0.6 s (hit-stops hold it), the name kept while it eases back out on the street, 0 again 0.6 s later.
void test_region_look(Suite& s) {
    std::string text;
    std::vector<stdemo::LabRegionLook> looks;
    std::vector<std::string> m;
    const bool read = read_file(g_data_dir + "/region_looks.json", text);
    const std::int32_t n = read ? stdemo::read_region_looks(text, looks, m) : 0;
    const stdemo::LabLook* mem = stdemo::find_region_look(looks, "memory");
    s.expect(read && n == 1 && m.empty() && mem != nullptr, "region_looks.json reads: one look, no message (" + st::fmt_int(n) + ", " +
                                                             st::fmt_int(static_cast<std::int64_t>(m.size())) + " messages)");
    if (mem == nullptr) return;
    s.expect(mem->has_sun && !mem->sun && mem->has_cards && !mem->cards && mem->has_sky_luminance && mem->sky_luminance == 0.0f &&
                 mem->has_key_lux && mem->key_lux == 0.0f && mem->has_fog_color && mem->has_sky_light_intensity && mem->has_grade_gain,
             "the memory look: no sun, no sky, no moon key, no street cards; its haze, its ambience, its grade");
    s.expect(stdemo::find_region_look(looks, "street") == nullptr && stdemo::find_region_look(looks, "") == nullptr,
             "the street has no region look of its own (the probe's \"look\" is the street's)");
    // the reader: as the probe's look, plus the three fields; a wrong file gives no looks and one message
    auto messages_of = [](std::string_view t, std::int32_t& count) {
        std::vector<stdemo::LabRegionLook> l;
        std::vector<std::string> msg;
        count = stdemo::read_region_looks(t, l, msg);
        return msg;
    };
    std::int32_t c = 0;
    std::vector<std::string> bad = messages_of("{\"format\": 2, \"looks\": {}}", c);
    s.expect(c == 0 && bad.size() == 1u, "a format other than 1: no looks, one message");
    bad = messages_of("{\"format\": 1, \"looks\": [1]}", c);
    s.expect(c == 0 && bad.size() == 1u, "looks not an object: no looks, one message");
    bad = messages_of("{\"format\": 1", c);
    s.expect(c == 0 && bad.size() == 1u && bad[0].find("region_looks.json") == 0u, "a broken file: no looks, one message");
    bad = messages_of("{\"format\": 1, \"looks\": {\"memory\": {\"sun\": 0, \"glow\": 1, \"sky_luminance\": 500, \"cards\": false}}}", c);
    bool named_sun = false;
    bool named_glow = false;
    bool clamped = false;
    for (const std::string& line : bad) {
        named_sun = named_sun || line == "region_looks.memory: sun: not true or false (ignored)";
        named_glow = named_glow || line == "region_looks.memory: unknown field \"glow\" (ignored)";
        clamped = clamped || line == "region_looks.memory: clamped sky_luminance 500 -> 100";
    }
    s.expect(c == 1 && bad.size() == 3u && named_sun && named_glow && clamped,
             "a field of the wrong type, an unknown field and a value out of range are each named, the look kept");
    // applied to a sky at 32 degrees of sun, and eased toward it
    stdemo::LabSkyFields street;
    street.sun_lux = 3.0f;
    street.sun_disc_scale = 1.0f;
    street.sun_elevation_deg = 32.0f;
    street.sun_dir = st::Vec3{-0.6f, 0.53f, 0.6f};
    street.moon_lux = 0.6f;
    street.sky_luminance = 1.0f;
    street.fog_density = 0.01f;
    street.sky_light_intensity = 2.0f;
    stdemo::LabSkyFields own = street;
    stdemo::apply_lab_look(*mem, own);
    const float dir_len = std::sqrt(own.sun_dir.x * own.sun_dir.x + own.sun_dir.y * own.sun_dir.y + own.sun_dir.z * own.sun_dir.z);
    s.expect(own.sun_lux == 0.0f && own.sun_disc_scale == 0.0f && own.sun_elevation_deg == stdemo::lab_look_sun_off_elevation_deg &&
                 own.sun_dir.y < -0.35f && std::fabs(dir_len - 1.0f) < 1.0e-4f && own.sun_dir.x < 0.0f && own.sun_dir.z > 0.0f,
             "applied: no sun light or disc, the sun 21 degrees below the horizon at its own azimuth");
    s.expect(own.sky_luminance == 0.0f && own.moon_lux == 0.0f && std::fabs(own.fog_density - 0.016f) < 1.0e-6f &&
                 own.sky_light_intensity == mem->sky_light_intensity,
             "applied: no sky, no moon key, the street's haze x 1.6, the dungeon's ambience");
    const stdemo::LabSkyFields quarter = stdemo::blend_lab_sky(street, own, 0.25f);
    const stdemo::LabSkyFields three = stdemo::blend_lab_sky(street, own, 0.75f);
    s.expect(std::fabs(quarter.sun_lux - 2.25f) < 1.0e-5f && quarter.sun_elevation_deg == 32.0f && three.sun_elevation_deg == own.sun_elevation_deg &&
                 std::fabs(three.sky_luminance - 0.25f) < 1.0e-6f && std::fabs(quarter.fog_density - 0.0115f) < 1.0e-6f,
             "eased: numbers in a straight line, the sun's direction the street's until the half and the dungeon's after it");
    const stdemo::LabSkyFields none = stdemo::blend_lab_sky(street, own, 0.0f);
    const stdemo::LabSkyFields all = stdemo::blend_lab_sky(street, own, 1.0f);
    s.expect(none.sun_lux == street.sun_lux && none.sky_luminance == 1.0f && all.sun_lux == 0.0f && all.sky_luminance == 0.0f,
             "eased: 0 is the street's sky, 1 the dungeon's");

    // the lab's ease at the door, over the committed dungeon record
    FeelLab lab;
    stdemo::FeelReplay rp;
    stdemo::FeelRecord record;
    std::string why;
    if (!replay_changed("dungeon", [](stdemo::Strip&) {}, lab, rp, record, why)) {
        s.expect(false, "the dungeon record begins on its chapter: " + why);
        return;
    }
    std::int32_t street_bad = 0;
    std::int32_t steps_in = -1;     // non-frozen steps since she entered (-1: not yet)
    std::int32_t steps_out = -1;    // ... since she left
    float at_half = -1.0f;
    float at_whole = -1.0f;
    float before_whole = -1.0f;
    std::int32_t inside_bad = 0;
    std::int32_t out_named_bad = 0;
    float out_at_whole = -1.0f;
    bool entered = false;
    bool left = false;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        const bool memory = lab.play().region_def(lab.play().region()).look == "memory";
        const float w = lab.region_look_weight();
        if (!entered && !memory) {
            street_bad += (w == 0.0f && !lab.region_look_on() && lab.region_look().empty()) ? 0 : 1;
            continue;
        }
        if (memory && !left) {
            if (!entered) {
                entered = true;
                steps_in = 0;
            }
            if (!lab.frozen()) ++steps_in;
            if (steps_in == 36 && at_half < 0.0f) at_half = w;
            if (steps_in == 71 && before_whole < 0.0f) before_whole = w;
            if (steps_in == 72 && at_whole < 0.0f) at_whole = w;
            if (steps_in > 72) inside_bad += (w == 1.0f && lab.region_look_on() && lab.region_look() == "memory") ? 0 : 1;
            continue;
        }
        if (!memory) {
            if (!left) {
                left = true;
                steps_out = 0;
            }
            if (!lab.frozen()) ++steps_out;
            if (steps_out < 72) out_named_bad += (w > 0.0f && !lab.region_look_on() && lab.region_look() == "memory") ? 0 : 1;
            if (steps_out == 72 && out_at_whole < 0.0f) out_at_whole = w;
        }
    }
    s.expect(rp.finish(lab) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(lab) == record.final_digest,
             "the dungeon record replays byte for byte (the look is presentation)");
    // the record ends soon after the door: she stands on, the frame easing out
    for (std::int32_t i = 0; i < 200 && left && steps_out < 72; ++i) {
        lab.step(LabInput{});
        const float w = lab.region_look_weight();
        if (!lab.frozen()) ++steps_out;
        if (steps_out < 72) out_named_bad += (w > 0.0f && !lab.region_look_on() && lab.region_look() == "memory") ? 0 : 1;
        if (steps_out == 72 && out_at_whole < 0.0f) out_at_whole = w;
    }
    s.expect(entered && left && street_bad == 0, "on the street before the door: the street's look, nothing named (" + st::fmt_int(street_bad) + " steps off)");
    s.expect(std::fabs(at_half - 0.5f) < 0.02f && before_whole > 0.99f && before_whole < 1.0f && at_whole == 1.0f,
             "through the door: half eased after 0.3 s (" + f2(static_cast<double>(at_half)) + "), whole after 0.6 s (" +
                 f2(static_cast<double>(at_whole)) + ")");
    s.expect(inside_bad == 0, "inside: the dungeon's look whole (" + st::fmt_int(inside_bad) + " steps off)");
    s.expect(out_named_bad == 0 && out_at_whole == 0.0f, "back on the street: easing out under its name, the street's look again after 0.6 s (" +
                                                             st::fmt_int(out_named_bad) + " steps off)");
}

void test_shell_houses_and_columns(Suite& s) {
    // the house: the combat lab's dungeon opens from its first house; with the two houses' order swapped, from its second
    std::int32_t houses[2] = {-9, -9};
    std::int32_t street_house[2] = {-9, -9};
    for (std::int32_t swapped = 0; swapped < 2; ++swapped) {
        FeelLab lab;
        stdemo::FeelReplay rp;
        stdemo::FeelRecord record;
        std::string why;
        auto swap_houses = [swapped](stdemo::Strip& strip) {
            if (swapped == 1 && strip.play.seams.size() == 2) std::swap(strip.play.seams[0], strip.play.seams[1]);
        };
        if (!replay_changed("dungeon", swap_houses, lab, rp, record, why)) {
            s.expect(false, "the dungeon record begins on its chapter: " + why);
            continue;
        }
        while (!rp.finished()) {
            rp.step(lab, nullptr);
            const stdemo::PlayStepReport& rep = lab.play_frame_report();
            if (rep.region_to > 0 && rep.region_to != rep.region_from && houses[swapped] == -9) {
                houses[swapped] = stdemo::play_dungeon_house(lab.strip().play, rep.region_to);
            }
        }
        street_house[swapped] = stdemo::play_dungeon_house(lab.strip().play, 0);
        s.expect(rp.finish(lab) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(lab) == record.final_digest,
                 std::string("the dungeon record replays byte for byte") + (swapped == 1 ? " with its houses swapped" : ""));
    }
    s.expect(houses[0] == 0 && houses[1] == 1, "the dungeon's house is the seam that names it: the first house, then the second "
                                                "with the order swapped (" + st::fmt_int(houses[0]) + ", " + st::fmt_int(houses[1]) + ")");
    s.expect(street_house[0] == -1 && street_house[1] == -1, "no house opens the street");
    stdemo::PlayChapter none;
    s.expect(stdemo::play_dungeon_house(none, 0) == -1 && stdemo::play_dungeon_house(none, -1) == -1, "a region out of range: no house");

    // the columns: one of the chapter's and two in the keeper's arena, far from anything she does (the record stays its own)
    FeelLab lab;
    stdemo::FeelReplay rp;
    stdemo::FeelRecord record;
    std::string why;
    auto add_columns = [](stdemo::Strip& strip) {
        st::ArenaUpdraft c;
        c.x0 = -500.0f;
        c.x1 = -497.0f;
        c.top_y = 2.9f;
        strip.play.updrafts.push_back(c);
        for (st::ArenaDef& a : strip.play.arenas) {
            if (a.keeper.empty()) continue;
            c.x0 = -480.0f;
            c.x1 = -478.0f;
            a.updrafts.push_back(c);
            c.x0 = -470.0f;
            c.x1 = -468.0f;
            a.updrafts.push_back(c);
        }
    };
    std::int32_t outside_most = 0;
    std::int32_t fight_least = 99;
    std::int32_t fight_steps = 0;
    std::int32_t arena_flags_bad = 0;
    std::int32_t dropped_any = 0;
    if (!replay_changed("keeper", add_columns, lab, rp, record, why)) {
        s.expect(false, "the keeper record begins on its chapter with the columns: " + why);
        return;
    }
    std::array<stdemo::PlayColumn, stdemo::play_max_columns> cols;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        std::int32_t dropped = 0;
        const std::int32_t n = stdemo::play_warm_columns(lab, cols, dropped);
        dropped_any += dropped;
        const stdemo::PlayRegionState& r = lab.play().region_state(lab.play().region());
        const bool fight = r.arena >= 0 && st::keeper_fight_on(r.world.keeper);
        if (fight) {
            ++fight_steps;
            fight_least = st::min_of(fight_least, n);
        } else {
            outside_most = st::max_of(outside_most, n);
        }
        for (std::int32_t i = 0; i < n; ++i) {
            const stdemo::PlayColumn& c = cols[static_cast<std::size_t>(i)];
            const bool want_arena = c.column.x0 > -490.0f;
            if (c.arena != want_arena || (i == 0 && c.column.x0 != -500.0f)) ++arena_flags_bad;
        }
    }
    s.expect(rp.finish(lab) && rp.marks_bad() == 0 && rp.event_mismatches() == 0 && stdemo::lab_digest(lab) == record.final_digest,
             "the keeper record replays byte for byte with the far columns");
    s.expect(fight_steps > 0 && fight_least == 3, "in the keeper's fight: the chapter's column and the arena's two (" +
                                                      st::fmt_int(fight_least) + " over " + st::fmt_int(fight_steps) + " steps)");
    s.expect(outside_most == 1, "outside the fight: the chapter's column alone (" + st::fmt_int(outside_most) + ")");
    s.expect(arena_flags_bad == 0 && dropped_any == 0, "each column marked as the arena's or the chapter's, the chapter's first, none dropped");
    // past the cap: counted, never silent
    stdemo::Strip many;
    FeelLab big;
    {
        stdemo::LabCameraParams cam;
        std::vector<std::string> m;
        load_chapter(many, cam, m);
        for (std::int32_t i = 0; i < stdemo::play_max_columns + 3; ++i) {
            st::ArenaUpdraft c;
            c.x0 = -900.0f + 4.0f * static_cast<float>(i);
            c.x1 = c.x0 + 2.0f;
            c.top_y = 2.0f;
            many.play.updrafts.push_back(c);
        }
        big.init(many, st::feel_defaults(), "");
        big.set_camera_params(cam);
    }
    std::int32_t dropped = 0;
    const std::int32_t n = stdemo::play_warm_columns(big, cols, dropped);
    s.expect(n == stdemo::play_max_columns && dropped == 3, "eleven columns: eight written, three counted as dropped");
}

// A pogo bulb's light stays in its glass while it swings (found on stage 2b's merge: the view turned the glass one way and
// put its glow the other, up to 0.5 m apart): chapter I's committed record replayed to the first steps her bounces swing
// the workshop's work lamps (its loft needs them: the content pass's proof), the glow at the glass the part's rotation
// gives (1.2 m under the hang point).
void test_bulb_glow(Suite& s) {
    std::string probe_text;
    std::string rec_text;
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> m;
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    const bool ok = read_file(g_data_dir + "/probe_feel.json", probe_text) && read_file(g_data_dir + "/chapter1_replay.txt", rec_text) &&
                    stdemo::read_probe_feel(probe_text, strip, cam, m) && stdemo::parse_feel_record(rec_text, r, err);
    s.expect(ok, "chapter I's probe and record read");
    if (!ok) return;
    strip.probe = "probe_feel";
    FeelLab lab;
    lab.init(strip, st::feel_defaults(), "");
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(r, lab, 0.0f, why), "it replays (" + why + ")");
    stdemo::PlayView v;
    std::int32_t seen = 0;
    float worst = 0.0f;
    float widest = 0.0f;
    while (!rp.finished() && seen < 24) {
        rp.step(lab, nullptr);
        const st::CombatWorld& w = lab.play().world();
        bool swinging = false;
        for (std::int32_t i = 0; i < w.bulb_count; ++i) swinging = swinging || (w.bulbs[static_cast<std::size_t>(i)].used && w.bulbs[static_cast<std::size_t>(i)].swing_left > 0);
        if (!swinging) continue;
        stdemo::play_view(lab, v);
        for (std::int32_t k = 0; k < v.part_count; ++k) {
            const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(k)];
            if (p.asset != "pk_prop_pogo_bulb" || std::fabs(p.roll_deg) < 2.0f) continue;
            // the glass: (0, -1.2) turned about +Z by the part's roll (the view's q_roll: +X toward +Y)
            const float a = p.roll_deg * 3.14159265f / 180.0f;
            const float gx = p.pos.x + 1.2f * std::sin(a);
            const float gy = p.pos.y - 1.2f * std::cos(a);
            float best = 1.0e9f;
            for (std::int32_t j = 0; j < v.glow_count; ++j) {
                const stdemo::PlayGlow& g = v.glows[static_cast<std::size_t>(j)];
                if (std::fabs(g.pos.y - gy) > 0.05f || std::fabs(g.size - 0.42f) > 1.0e-4f) continue;   // the bulbs' glows
                best = st::min_of(best, std::fabs(g.pos.x - gx));
            }
            worst = st::max_of(worst, best);
            widest = st::max_of(widest, std::fabs(p.roll_deg));
            ++seen;
        }
    }
    s.expect(seen >= 8 && worst < 1.0e-3f && widest > 5.0f,
             "every swinging bulb's glow at its glass (" + st::fmt_int(seen) + " frames, swings up to " + st::fmt_fixed(static_cast<double>(widest), 1) +
                 " degrees, the farthest glow " + st::fmt_fixed(static_cast<double>(worst), 4) + " m off)");
}

// ---- the drafts (native/demo/draw_play.py): a committed record replayed to given steps, each frame's camera, her figure,
// the lab's world view and the fight's view written as JSON (the draft draws them in the game's frame) ----

std::string num(float v) { return st::fmt_fixed(static_cast<double>(v), 4); }
std::string v3(st::Vec3 p) { return "[" + num(p.x) + ", " + num(p.y) + ", " + num(p.z) + "]"; }
std::string quoted(std::string_view s) {
    std::string o = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}

std::string frame_json(const FeelLab& lab, std::int32_t at) {
    std::string j = "{\"step\": " + st::fmt_int(at);
    const stdemo::LabCameraView& cam = lab.camera();
    j += ", \"camera\": {\"pos\": " + v3(cam.pos) + ", \"target\": " + v3(cam.target) + ", \"fov_v\": " + num(cam.fov_v) +
         ", \"distance\": " + num(cam.distance) + "}";
    j += ", \"her\": {\"feet\": [" + num(lab.body().pos.x) + ", " + num(lab.body().pos.y) + "], \"facing\": " + st::fmt_int(lab.body().facing) +
         ", \"pose\": " + quoted(stdemo::pose_kind_name(lab.pose().kind)) + ", \"parts\": [";
    const stdemo::LabPose& pose = lab.pose();
    for (std::int32_t i = 0; i < pose.count; ++i) {
        const stdemo::LabPart& p = pose.parts[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"shape\": " + st::fmt_int(static_cast<std::int32_t>(p.shape)) + ", \"tint\": " +
             st::fmt_int(static_cast<std::int32_t>(p.tint)) + ", \"base\": " + v3(p.base) + ", \"size\": " + v3(p.size) + ", \"roll\": " + num(p.roll_deg) + "}";
    }
    j += "]}";
    stdemo::LabWorldView wv;
    lab.world_view(wv);
    j += ", \"lab_glows\": [";
    for (std::int32_t i = 0; i < wv.glow_count; ++i) {
        const stdemo::LabGlow& g = wv.glows[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"pos\": " + v3(g.pos) + ", \"size\": " + num(g.size) + ", \"height\": " + num(g.height) +
             ", \"angle\": " + num(g.angle_deg) + ", \"rgb\": [" + num(g.r) + ", " + num(g.g) + ", " + num(g.b) + "], \"i\": " + num(g.intensity) + "}";
    }
    j += "], \"lab_parts\": [";
    for (std::int32_t i = 0; i < wv.part_count; ++i) {
        const stdemo::LabPart& p = wv.parts[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"base\": " + v3(p.base) + ", \"size\": " + v3(p.size) + ", \"roll\": " + num(p.roll_deg) +
             ", \"shape\": " + st::fmt_int(static_cast<std::int32_t>(p.shape)) + "}";
    }
    stdemo::PlayView v;
    stdemo::play_view(lab, v);
    j += "], \"view\": {\"culled\": " + st::fmt_int(v.culled) + ", \"dropped\": " + st::fmt_int(v.dropped) + ", \"parts\": [";
    for (std::int32_t i = 0; i < v.part_count; ++i) {
        const stdemo::PlayPart& p = v.parts[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"id\": " + st::fmt_int(p.id) + ", \"asset\": " + quoted(p.asset) +
             (p.standin.empty() ? std::string() : ", \"standin\": " + quoted(p.standin)) + ", \"role\": " +
             quoted(stdemo::play_part_role_name(p.role)) + ", \"pos\": " + v3(p.pos) + ", \"rot\": [" + num(p.rot[0]) + ", " + num(p.rot[1]) + ", " +
             num(p.rot[2]) + ", " + num(p.rot[3]) + "], \"scale\": " + v3(p.scale) + ", \"fade\": " + num(p.fade) + ", \"flash\": " + num(p.flash) +
             ", \"tint\": [" + num(p.tint_r) + ", " + num(p.tint_g) + ", " + num(p.tint_b) + ", " + num(p.tint) + "]}";
    }
    j += "], \"glows\": [";
    for (std::int32_t i = 0; i < v.glow_count; ++i) {
        const stdemo::PlayGlow& g = v.glows[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"pos\": " + v3(g.pos) + ", \"size\": " + num(g.size) + ", \"height\": " + num(g.height) +
             ", \"angle\": " + num(g.angle_deg) + ", \"rgb\": [" + num(g.r) + ", " + num(g.g) + ", " + num(g.b) + "], \"i\": " + num(g.intensity) + "}";
    }
    j += "], \"slashes\": [";
    for (std::int32_t i = 0; i < v.slash_count; ++i) {
        const stdemo::PlaySlash& s = v.slashes[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"centre\": " + v3(s.centre) + ", \"angle\": " + num(s.angle_deg) + ", \"mirrored\": " +
             (s.mirrored ? "true" : "false") + ", \"age\": " + st::fmt_int(s.age) + ", \"steps\": " + st::fmt_int(s.steps) + ", \"scale\": " +
             num(s.scale) + ", \"rgb\": [" + num(s.r) + ", " + num(s.g) + ", " + num(s.b) + "], \"move\": " +
             quoted(st::strike_move_name(s.move)) + "}";
    }
    j += "], \"rings\": [";
    for (std::int32_t i = 0; i < v.ring_count; ++i) {
        const stdemo::PlayRing& r = v.rings[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"at\": " + v3(r.at) + ", \"radius\": " + num(r.radius) + ", \"fade\": " + num(r.fade) + "}";
    }
    const stdemo::PlayHud& h = v.hud;
    j += "], \"lokum\": {\"shown\": " + std::string(v.lokum.shown ? "true" : "false") + ", \"pose\": " + quoted(stdemo::play_lokum_pose_name(v.lokum.pose)) +
         ", \"feet\": [" + num(v.lokum.feet.x) + ", " + num(v.lokum.feet.y) + "]}";
    j += ", \"hud\": {\"flames\": " + st::fmt_int(h.flames) + ", \"max_flames\": " + st::fmt_int(h.max_flames) + ", \"energy\": " + num(h.energy) +
         ", \"focus\": " + num(h.focus) + ", \"fade\": " + num(h.fade) + ", \"keeper\": " + (h.keeper ? "true" : "false") + ", \"keeper_health\": " +
         num(h.keeper_health) + ", \"keeper_poise\": " + num(h.keeper_poise) + ", \"keeper_name_tr\": " + quoted(h.keeper_name_tr) +
         ", \"keeper_name_en\": " + quoted(h.keeper_name_en) + ", \"sparks\": " + st::fmt_int(h.sparks) + ", \"sparks_shown\": " +
         (h.sparks_shown ? "true" : "false") + ", \"cores\": " + st::fmt_int(h.cores) + ", \"fragments\": " + st::fmt_int(h.fragments) +
         ", \"prompt\": " + quoted(stdemo::play_interact_name(h.prompt.interact)) + ", \"prompt_at\": " + v3(h.prompt.at) + ", \"forge_prompt\": " +
         (h.prompt.forge ? "true" : "false") + ", \"help_count\": " + st::fmt_int(h.help_count) + "}";
    j += ", \"forge\": [";
    std::vector<stdemo::PlayLine> lines;
    stdemo::play_forge_lines(lab.play().forge(), lines);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        j += std::string(i > 0 ? ", " : "") + "{\"role\": " + st::fmt_int(static_cast<std::int32_t>(lines[i].role)) + ", \"tr\": " + quoted(lines[i].tr) +
             ", \"en\": " + quoted(lines[i].en) + ", \"can\": " + (lines[i].can_act ? "true" : "false") + "}";
    }
    j += "], \"help\": [";
    for (std::int32_t i = 0; i < h.help_count; ++i) {
        const stdemo::PlayHelpLine& l = h.help[static_cast<std::size_t>(i)];
        j += std::string(i > 0 ? ", " : "") + "{\"verb\": " + quoted(stdemo::play_verb_key(l.verb)) + ", \"why\": " +
             quoted(stdemo::play_help_why_name(l.why)) + ", \"keys\": " + quoted(l.keys) + ", \"tr\": " + quoted(l.tr) + ", \"en\": " +
             quoted(l.en) + ", \"alpha\": " + num(l.alpha) + "}";
    }
    j += "]}}";
    return j;
}

// dump_view <record> <steps a,b,...> <out.json> <data dir>: the committed Content/Sunturn/Data/combat_lab_<record>_replay.txt
// replayed to those steps (steps counted from the replay's first).
bool dump_view(const std::string& record, const std::string& steps_list, const std::string& out_path) {
    std::string text;
    if (!read_file(g_data_dir + "/combat_lab_" + record + "_replay.txt", text)) return false;
    stdemo::FeelRecord r;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(text, r, err)) return false;
    std::vector<std::int32_t> at;
    std::size_t pos = 0;
    while (pos < steps_list.size()) {
        const std::size_t comma = steps_list.find(',', pos);
        const std::string part = steps_list.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        std::int32_t v = 0;
        for (const char c : part) {
            if (c >= '0' && c <= '9') v = v * 10 + (c - '0');
        }
        at.push_back(v);
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    FeelLab lab;
    make_lab(lab, st::Vec2{2.0f, 0.0f}, st::Gear{});
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(r, lab, 0.0f, why)) return false;
    std::string j = "{\"record\": " + quoted(record) + ", \"frames\": [";
    std::int32_t n = 0;
    std::size_t next = 0;
    bool first = true;
    while (!rp.finished() && next < at.size()) {
        rp.step(lab, nullptr);
        ++n;
        while (next < at.size() && at[next] == n) {
            j += std::string(first ? "" : ",\n") + frame_json(lab, n);
            first = false;
            ++next;
        }
    }
    j += "]}\n";
    return write_file(out_path, j);
}

}  // namespace

int main(int argc, char** argv) {
    std::string filter;
    if (argc >= 6 && std::string_view(argv[1]) == "dump_view") {
        // combat_lab_tests dump_view <record> <steps> <out.json> <data dir>
        g_data_dir = argv[5];
        const bool ok = dump_view(argv[2], argv[3], argv[4]);
        out(ok ? std::string("wrote ") + argv[4] + "\n" : std::string("dump_view failed\n"));
        return ok ? 0 : 1;
    }
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            g_data_dir = argv[++i];
        } else if (a == "--records" && i + 1 < argc) {
            g_records_dir = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    if (g_data_dir.empty()) g_data_dir = "../../Sunturn/Content/Sunturn/Data";
    struct Test {
        const char* name;
        void (*fn)(Suite&);
    };
    const Test tests[] = {
        {"probe_reads", test_probe_reads},
        {"view", test_view},
        {"record_foes", test_record_foes},
        {"record_keeper", test_record_keeper},
        {"record_lokum", test_record_lokum},
        {"record_forge", test_record_forge},
        {"record_death", test_record_death},
        {"record_dungeon", test_record_dungeon},
        {"view_fights", test_view_fights},
        {"help_moments", test_help_moments},
        {"shell_view", test_shell_view},
        {"shell_houses_and_columns", test_shell_houses_and_columns},
        {"region_look", test_region_look},
        {"bulb_glow", test_bulb_glow},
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
    if (filter == "explore_keeper_seeds") {
        // the play check's protocol in the lab's real loop: seeds 1 - 8 of the competent player
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            Played p;
            play_keeper(p, seed);
            out("  seed " + st::fmt_int(static_cast<std::int64_t>(seed)) + ": " + (p.w.keeper_beaten >= 0 ? "WON" : "LOST") + " " + f1(p.fight_s) +
                " s, hurt " + st::fmt_int(p.w.count(st::CombatEventKind::Hurt)) + ", parried " + st::fmt_int(p.w.count(st::CombatEventKind::Parried)) +
                ", kneels " + st::fmt_int(p.w.count(st::CombatEventKind::KeeperKneel)) + ", light out " +
                st::fmt_int(p.w.count(st::CombatEventKind::LightOut)) + ", hit-stop " +
                f1(static_cast<double>(p.w.frozen_in_fight) / 120.0) + " s of it\n");
        }
    }
    if (filter.rfind("explore_", 0) == 0 && filter != "explore_keeper_seeds") {
        g_debug = true;
        Played p;
        if (filter == "explore_foes") {
            play_foes(p);
        } else if (filter == "explore_lokum") {
            play_lokum(p);
        } else if (filter == "explore_forge") {
            play_forge(p);
        } else if (filter == "explore_death") {
            play_death(p);
        } else if (filter == "explore_dungeon") {
            play_dungeon(p, 1u);
        } else {
            play_keeper(p, 1u);
        }
        out("  bounced " + st::fmt_int(p.w.count(st::CombatEventKind::Bounced)) + ", flipped " + st::fmt_int(p.w.count(st::CombatEventKind::FoeFlipped)) +
            ", golden " + st::fmt_int(p.w.count(st::CombatEventKind::GoldenShell)) + ", woke " + st::fmt_int(p.w.woke) + " at " + f1(static_cast<double>(p.woke_x)) +
            ", forge opened " + (p.forge_opened ? "1" : "0") + " person " + (p.forge_at_person ? "1" : "0") + ", bought " +
            st::fmt_int(p.w.forge_bought) + " wore " + st::fmt_int(p.w.forge_wore) + ", staff " + st::fmt_int(p.gear.levels[0]) + " sparks " +
            st::fmt_int(p.gear.wallet.sparks) + " cores " + st::fmt_int(p.gear.wallet.cores) + " abilities " +
            st::fmt_int(static_cast<std::int64_t>(p.gear.abilities)) + ", entered " + (p.entered ? "1" : "0") + " bell " +
            st::fmt_int(p.w.bell_rung) + " out " + (p.back_out ? "1" : "0") + " bridge " + (p.bridge ? "1" : "0") + ", chapter end " +
            (p.chapter_end ? "1" : "0") + ", door " + (p.door_open ? "1" : "0") + " through " + (p.through ? "1" : "0") + "\n");
        out("  steps " + st::fmt_int(p.w.steps) + ", killed moth " + st::fmt_int(p.w.killed[0]) + " beetle " + st::fmt_int(p.w.killed[1]) +
            " crow " + st::fmt_int(p.w.killed[2]) + " elders " + st::fmt_int(p.w.elders_killed) + ", hurt " +
            st::fmt_int(p.w.count(st::CombatEventKind::Hurt)) + ", light out " + st::fmt_int(p.w.count(st::CombatEventKind::LightOut)) +
            ", parried " + st::fmt_int(p.w.count(st::CombatEventKind::Parried)) + ", keeper " + f1(p.fight_s) + " s, digest " +
            stdemo::replay_hex(p.digest) + "\n");
    }
    out(std::string("combat lab ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run_count) + " tests, " + st::fmt_int(s.checks) +
        " checks, " + st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
