// chapter_bot.cpp - the scripted player of the chapters the content pass builds (docs/handoff/briefs/rework_content.md
// item 5; chapter I at stage 1, chapters II and III at stage 2a): it plays a chapter file (Content/Sunturn/Data/
// probe_feel.json, probe_chapter2.json, probe_chapter3.json) through the real lab (stdemo::FeelLab with the loop of
// st_play: the body, the strike, the fight, Lokum) from the start lamp to the summit lamp, entering and finishing the
// memory dungeon on the way, and writes its record (format 5): native/demo/chapter<n>_record.txt, replayed in every
// configuration by the lab suite and pinned by its final digest (the chapter's regression test).
//
// The route file's header may name the gear and the abilities the chapter assumes (stage 2a: a chapter starts owning the
// abilities of the chapters before it, and the forge's levels the balance pass assumed there): "# gear staff 2 vessel 2
// shell 1" and "# abilities ember_dash sun_slam"; the bot then starts with them (the record names them: format 5).
//
//   chapter_bot --data <dir> [--probe <stem>] --route <file> --record <file> [--until <milestone>] [--log]
//     <dir>/<stem>.json is the chapter (default probe_feel); combat.json and gear.json are read from the same folder when
//     they are there, else the compiled defaults are used: exactly as `feel_tool replay <record> --data <dir>` replays it
//   --from x,y   a test of act 3 on a scratch variant (build.py --act3-test): she starts there owning Kor Atilmasi
//
// How it plays: it never reads the future and never edits the lab; it chooses keys. Each choice is a small plan (run,
// jump, double jump, dash, strike, pogo, up-slash, wait, Lokum's shell, focus, E) tried on COPIES of the real lab for
// a second or two of steps and scored by what happened (where she stands, what she hit, what hit her); the best plan's
// keys are then played on the real lab (deterministic: the same keys give the same steps). The route is the chapter's
// critical path, read from the chapter file (lamps, the plate, the seam house, the dungeon's storeys, the exit door,
// the arena, the tower), plus a few points of its own where a flight needs one.
//
// Native only: a tool (not core, never in Unreal). Built by `make -C native/demo chapter_record` (gcc20).
#include <algorithm>
#include <chrono>
#include <cmath>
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

namespace {

using stdemo::FeelLab;
using stdemo::LabInput;

bool g_log = false;
bool g_log2 = false;   // every candidate's outcome (--log2)

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
    std::fflush(stdout);
}

std::string f2(float v) { return st::fmt_fixed(static_cast<double>(v), 2); }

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
// A plan: her keys for a few steps
// =================================================================================================

struct Plan {
    const char* name = "";
    float move = 0.0f;           // the stick while k is in [move_from, move_to)
    std::int32_t move_from = 0;
    std::int32_t move_to = 1 << 20;
    std::int32_t jump_at = -1;   // jump pressed at step jump_at, held jump_hold steps
    std::int32_t jump_hold = 40;
    std::int32_t double_at = -1;  // a second press (the double jump), held double_hold steps
    std::int32_t double_hold = 30;
    std::int32_t dash_at = -1;
    std::int32_t strike_at = -1;  // the strike pressed; strike_dir 'd' with down held (pogo), 'u' with up (up-slash)
    char strike_dir = 0;
    std::int32_t strike2_at = -1;
    std::int32_t strike3_at = -1;
    std::int32_t lokum_at = -1;
    std::int32_t hands_at = -1;
    std::int32_t forge_at = -1;
    std::int32_t focus_from = -1;
    std::int32_t focus_to = -1;
    std::int32_t wave_at = -1;
    std::int32_t slam_at = -1;   // stage 2a: S + Space in the air (Gunes Cakilmasi), S held a few steps around it
    float move_after = 0.0f;     // stage 2a: the stick from move_after_from on (a ride: in, still while it lifts, on)
    std::int32_t move_after_from = -1;
    std::int32_t len = 60;
    bool auto_pogo = false;      // falling over a bulb (or a foe) below: a pogo (S + strike), at most every 16 steps
};

// What she would press on step k of the plan (lab: the state now, for the automatic pogo).
LabInput plan_keys(const Plan& p, std::int32_t k, const FeelLab& lab, std::int32_t& last_pogo) {
    LabInput in;
    if (k >= p.move_from && k < p.move_to) in.move = p.move;
    if (p.move_after_from >= 0 && k >= p.move_after_from) in.move = p.move_after;
    if (p.slam_at >= 0 && k >= p.slam_at - 2 && k < p.slam_at + 6) {
        in.down = true;
        if (k == p.slam_at) {
            in.jump_pressed = true;
            in.jump_held = true;
        }
    }
    if (p.jump_at >= 0 && k >= p.jump_at && k < p.jump_at + p.jump_hold) {
        in.jump_held = true;
        in.jump_pressed = k == p.jump_at;
    }
    if (p.double_at >= 0 && k >= p.double_at && k < p.double_at + p.double_hold) {
        in.jump_held = true;
        in.jump_pressed = k == p.double_at;
    }
    if (k == p.dash_at) in.dash_pressed = true;
    for (const std::int32_t s : {p.strike_at, p.strike2_at, p.strike3_at}) {
        if (s >= 0 && k == s) {
            in.strike_pressed = true;
            in.strike_held = true;
            if (p.strike_dir == 'd') in.down = true;
            if (p.strike_dir == 'u') {
                in.up_held = true;
                in.up_pressed = true;
            }
        }
    }
    if (p.strike_dir == 'd' && p.strike_at >= 0 && k > p.strike_at && k < p.strike_at + 12) in.down = true;
    if (p.strike_dir == 'u' && p.strike_at >= 0 && k > p.strike_at && k < p.strike_at + 8) in.up_held = true;
    if (k == p.lokum_at) in.lokum_pressed = true;
    if (k == p.hands_at) {
        in.hands_pressed = true;
        in.hands_held = true;
    }
    if (k == p.forge_at) in.forge_pressed = true;
    if (p.focus_from >= 0 && k >= p.focus_from && k < p.focus_to) in.focus_held = true;
    if (k == p.wave_at) in.wave_pressed = true;
    if (p.auto_pogo && !in.strike_pressed && lab.body().phase == st::BodyPhase::Airborne && lab.body().vel.y < -0.5f &&
        k - last_pogo >= 16) {
        const st::Vec2 feet = lab.body().pos;
        bool below = false;
        const st::CombatWorld& w = lab.play().world();
        for (std::int32_t i = 0; i < w.bulb_count; ++i) {
            const st::PogoBulb& b = w.bulbs[static_cast<std::size_t>(i)];
            if (b.used && std::fabs(b.at.x - feet.x) < 0.45f && feet.y - b.at.y > 0.25f && feet.y - b.at.y < 1.5f) below = true;
        }
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
            if (st::foe_alive(f) && std::fabs(f.pos.x - feet.x) < 0.5f && feet.y - f.pos.y > 0.2f && feet.y - f.pos.y < 1.5f) below = true;
        }
        if (below) {
            in.strike_pressed = true;
            in.strike_held = true;
            in.down = true;
            last_pogo = k;
        }
    }
    return in;
}

// =================================================================================================
// What a stretch of steps did
// =================================================================================================

struct Outcome {
    st::Vec2 at;
    bool grounded = false;
    std::int32_t hurts = 0;
    std::int32_t flames_lost = 0;
    bool void_cut = false;
    bool light_out = false;
    float foe_damage = 0.0f;
    std::int32_t kills = 0;
    float keeper_damage = 0.0f;
    float keeper_poise = 0.0f;
    std::int32_t region = 0;
    std::int32_t steps = 0;
    bool bounced = false;
    std::int32_t checkpoints = 0;
};

float foe_health_sum(const st::CombatWorld& w, std::int32_t* alive) {
    float h = 0.0f;
    std::int32_t n = 0;
    for (std::int32_t i = 0; i < w.foe_count; ++i) {
        const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
        if (!f.used) continue;
        if (st::foe_alive(f)) {
            h += f.health;
            ++n;
        }
    }
    if (alive != nullptr) *alive = n;
    return h;
}

// Steps `lab` with the plan, then `tail` more steps of no keys but the automatic pogo (or until she stands still).
Outcome play_plan(FeelLab& lab, const Plan& p, std::int32_t tail, bool record_to_log = false) {
    Outcome o;
    const std::int32_t region0 = lab.play().region();
    std::int32_t alive0 = 0;
    const float foes0 = foe_health_sum(lab.play().world(), &alive0);
    const float keeper0 = lab.play().world().keeper.health;
    const float poise0 = lab.play().world().keeper.poise;
    const std::int32_t flames0 = lab.play().her().flames;
    std::int32_t last_pogo = -100;
    const std::int32_t total = p.len + tail;
    std::int32_t k = 0;
    for (; k < total; ++k) {
        LabInput in;
        if (k < p.len) {
            in = plan_keys(p, k, lab, last_pogo);
        } else {
            Plan idle;
            idle.auto_pogo = p.auto_pogo;
            in = plan_keys(idle, k, lab, last_pogo);
            if (lab.body().phase == st::BodyPhase::Grounded && std::fabs(lab.body().vel.x) < 0.05f && k >= p.len + 4) break;
        }
        lab.step(in);
        if (lab.body().phase == st::BodyPhase::VoidCut) o.void_cut = true;
        if (lab.play().her().act == st::HerAct::LightOut) o.light_out = true;
        const stdemo::PlayStepReport& r = lab.play().report();
        if (r.world_step) {
            const st::CombatOut& co = lab.play().out();
            for (std::int32_t e = 0; e < co.events.count; ++e) {
                const st::CombatEvent& ev = co.events.items[static_cast<std::size_t>(e)];
                if (ev.kind == st::CombatEventKind::Hurt) ++o.hurts;
                if (ev.kind == st::CombatEventKind::Bounced) o.bounced = true;
                if (ev.kind == st::CombatEventKind::Checkpoint) ++o.checkpoints;
                if (record_to_log && g_log && (ev.kind == st::CombatEventKind::Hurt || ev.kind == st::CombatEventKind::FoeDied)) {
                    out(std::string("      event ") + (ev.kind == st::CombatEventKind::Hurt ? "hurt" : "foe died") + "\n");
                }
            }
        }
    }
    o.steps = k;
    o.at = lab.body().pos;
    o.grounded = lab.body().phase == st::BodyPhase::Grounded;
    o.region = lab.play().region();
    std::int32_t alive1 = 0;
    if (o.region == region0) {
        o.foe_damage = st::max_of(0.0f, foes0 - foe_health_sum(lab.play().world(), &alive1));
        o.kills = st::max_of(0, alive0 - alive1);
        o.keeper_damage = st::max_of(0.0f, keeper0 - lab.play().world().keeper.health);
        o.keeper_poise = lab.play().world().keeper.poise - poise0;
    }
    o.flames_lost = st::max_of(0, flames0 - lab.play().her().flames);
    return o;
}

FeelLab copy_of(const FeelLab& lab) {
    FeelLab c = lab;
    c.set_recorder(nullptr, false);
    c.set_trace(nullptr);
    return c;
}

// =================================================================================================
// The bot
// =================================================================================================

struct Bot {
    FeelLab lab;
    stdemo::FeelRecorder rec;
    std::int32_t steps = 0;
    std::int32_t deaths = 0;
    std::vector<std::string> notes;
    std::string stopped;     // why the record ends where it does ("" when it reached the summit)

    bool over_budget() const { return steps > 120000; }

    void play(const Plan& p, std::int32_t tail) {
        const bool out_before = lab.play().her().act == st::HerAct::LightOut;
        const Outcome o = play_plan(lab, p, tail, true);
        steps += o.steps;
        if (o.light_out && !out_before) ++deaths;   // a death once (the kneel and the fade span several plans)
        if (g_log) {
            out("    play " + std::string(p.name) + " -> x " + f2(o.at.x) + " y " + f2(o.at.y) + (o.hurts ? " HURT" : "") +
                (o.light_out ? " LIGHT OUT" : "") + " (step " + st::fmt_int(steps) + ")\n");
        }
    }

    void idle(std::int32_t n) {
        Plan p;
        p.name = "idle";
        p.len = n;
        play(p, 0);
    }

    void mark(const std::string& name) {
        lab.mark(name);
        notes.push_back(st::fmt_int(steps) + " " + name + " at x " + f2(lab.body().pos.x) + " y " + f2(lab.body().pos.y) +
                        ", flames " + st::fmt_int(lab.play().her().flames) + ", sparks " + st::fmt_int(lab.play().gear().wallet.sparks));
        out("  [" + st::fmt_int(steps) + "] " + name + ": x " + f2(lab.body().pos.x) + " y " + f2(lab.body().pos.y) + ", flames " +
            st::fmt_int(lab.play().her().flames) + ", sparks " + st::fmt_int(lab.play().gear().wallet.sparks) + "\n");
    }

    // ---- moving ----

    static void add_moves(std::vector<Plan>& c, float dir) {
        auto P = [&](const char* name) -> Plan& {
            c.emplace_back();
            c.back().name = name;
            c.back().move = dir;
            return c.back();
        };
        P("run 12").len = 12;
        P("run 30").len = 30;
        {
            Plan& p = P("walk 6");
            p.move = 0.3f * dir;
            p.len = 6;
        }
        for (const std::int32_t hold : {4, 12, 40}) {
            Plan& p = P(hold == 40 ? "jump" : (hold == 12 ? "jump mid" : "hop"));
            p.jump_at = 0;
            p.jump_hold = hold;
            p.len = 50;
            p.auto_pogo = true;
        }
        for (const std::int32_t d : {14, 22, 30, 38}) {
            Plan& p = P("jump + double");
            p.jump_at = 0;
            p.double_at = d;
            p.len = 80;
            p.auto_pogo = true;
            Plan& q = P("jump + double + dash");
            q.jump_at = 0;
            q.double_at = d;
            q.dash_at = d + 10;
            q.len = 80;
            q.auto_pogo = true;
        }
        for (const std::int32_t e : {16, 28}) {
            Plan& p = P("jump + dash");
            p.jump_at = 0;
            p.dash_at = e;
            p.len = 70;
            p.auto_pogo = true;
        }
        for (const std::int32_t late : {10, 20}) {
            Plan& p = P("jump up, then over");
            p.jump_at = 0;
            p.move_from = late;
            p.len = 60;
            p.auto_pogo = true;
            Plan& q = P("jump up + double, then over");
            q.jump_at = 0;
            q.double_at = 30;
            q.move_from = late + 14;
            q.len = 80;
            q.auto_pogo = true;
        }
        {
            Plan& p = P("dash");
            p.dash_at = 0;
            p.len = 20;
        }
        {
            Plan& p = P("walk off + double");
            p.len = 70;
            p.double_at = 18;
            p.auto_pogo = true;
        }
    }

    // Stage 2a: rides on a warm column (chapter II): in toward it, the stick let go while it lifts her, then on (the jump
    // held through, so no release cut). Tried only where the chapter has a column near her.
    static void add_rides(std::vector<Plan>& c, float dir) {
        for (const std::int32_t in_steps : {10, 18, 26, 36}) {
            for (const std::int32_t up_steps : {50, 80, 110, 150}) {
                c.emplace_back();
                Plan& p = c.back();
                p.name = "ride the warm column";
                p.move = dir;
                p.move_to = in_steps;
                p.move_after = dir;
                p.move_after_from = in_steps + up_steps;
                p.jump_at = 0;
                p.jump_hold = in_steps + up_steps;
                p.len = in_steps + up_steps + 50;
            }
        }
    }

    bool column_near(float x) const {
        for (const st::ArenaUpdraft& u : lab.play().chapter().updrafts) {
            if (x > u.x0 - 8.0f && x < u.x1 + 8.0f) return true;
        }
        return false;
    }

    float dist(st::Vec2 a, float tx, float ty) const {
        const float dx = std::fabs(a.x - tx);
        const float dy = a.y - ty;
        return dx + (dy < 0.0f ? -1.5f * dy : 0.6f * dy);
    }

    // To (tx, ty), standing, within tol in x. False: no plan got her closer for a while.
    bool go_to(float tx, float ty, float tol, const char* what, std::int32_t budget = 200) {
        if (g_log) out("  go to " + std::string(what) + " (" + f2(tx) + ", " + f2(ty) + ")\n");
        std::int32_t stuck = 0;
        float best_seen = 1e9f;
        for (std::int32_t round = 0; round < budget && !over_budget(); ++round) {
            const st::BodyMotion& b = lab.body();
            const float here = dist(b.pos, tx, ty);
            if (std::fabs(b.pos.x - tx) <= tol && std::fabs(b.pos.y - ty) < 0.3f && b.phase == st::BodyPhase::Grounded) return true;
            if (fight_if_needed(6.0f)) continue;
            std::vector<Plan> cand;
            add_moves(cand, b.pos.x < tx ? 1.0f : -1.0f);
            if (std::fabs(b.pos.x - tx) < 2.5f) add_moves(cand, b.pos.x < tx ? -1.0f : 1.0f);
            if (column_near(b.pos.x)) add_rides(cand, b.pos.x < tx ? 1.0f : -1.0f);
            {
                Plan w;
                w.name = "wait 20";
                w.len = 20;
                cand.push_back(w);
                Plan w2;
                w2.name = "wait 60";
                w2.len = 60;
                cand.push_back(w2);
            }
            double best = -1e18;
            std::size_t bi = 0;
            for (std::size_t i = 0; i < cand.size(); ++i) {
                FeelLab c = copy_of(lab);
                const Outcome o = play_plan(c, cand[i], 90);
                double s = -static_cast<double>(dist(o.at, tx, ty));
                if (std::fabs(o.at.x - tx) <= tol && std::fabs(o.at.y - ty) < 0.3f && o.grounded) s += 5.0;
                s -= 40.0 * o.hurts + 60.0 * o.flames_lost + 400.0 * (o.void_cut ? 1 : 0) + 2000.0 * (o.light_out ? 1 : 0);
                s -= o.grounded ? 0.0 : 0.5;
                s -= 0.0015 * o.steps;
                if (o.region != lab.play().region()) s -= 1000.0;
                if (g_log2) {
                    out("      cand " + std::string(cand[i].name) + ": x " + f2(o.at.x) + " y " + f2(o.at.y) + (o.grounded ? " grounded" : " air") +
                        (o.void_cut ? " VOID" : "") + (o.hurts ? " hurt" : "") + " score " + st::fmt_fixed(s, 2) + "\n");
                }
                if (s > best) {
                    best = s;
                    bi = i;
                }
            }
            play(cand[bi], 90);
            const float now = dist(lab.body().pos, tx, ty);
            if (now < best_seen - 0.05f) {
                best_seen = now;
                stuck = 0;
            } else if (++stuck > 12) {
                out("  stuck going to " + std::string(what) + " at x " + f2(lab.body().pos.x) + " y " + f2(lab.body().pos.y) + "\n");
                return false;
            }
            (void)here;
        }
        return false;
    }

    void face(std::int32_t dir) {
        if (lab.body().facing == dir) return;
        Plan p;
        p.name = "face";
        p.move = 0.3f * static_cast<float>(dir);
        p.len = 1;
        play(p, 6);
    }

    // ---- fighting ----

    // The nearest living foe of her region within r (index, -1 none).
    std::int32_t nearest_foe(float r) const {
        const st::CombatWorld& w = lab.play().world();
        std::int32_t best = -1;
        float bd = r;
        for (std::int32_t i = 0; i < w.foe_count; ++i) {
            const st::Foe& f = w.foes[static_cast<std::size_t>(i)];
            if (!st::foe_alive(f)) continue;
            const float dy = f.pos.y - lab.body().pos.y;
            if (dy < -1.5f || dy > 4.0f) continue;   // another storey
            // stage 2a: a walking foe stands on its own floor: another storey when it is not the floor she last stood on
            // (chapter III's crown puts an elder beetle over the pogo chain she bounces up)
            const float ground = lab.body().phase == st::BodyPhase::Grounded ? lab.body().pos.y : lab.body().ground_ref_y;
            if (f.kind == st::FoeKind::Beetle && std::fabs(f.pos.y - ground) > 1.0f) continue;
            const float d = std::fabs(f.pos.x - lab.body().pos.x) + 0.5f * std::fabs(dy);
            if (d < bd) {
                bd = d;
                best = i;
            }
        }
        return best;
    }

    bool keeper_on() const {
        const st::KeeperState& k = lab.play().world().keeper;
        return k.def >= 0 && k.stage != st::KeeperStage::Waiting && k.stage != st::KeeperStage::Defeated && k.health > 0.0f;
    }

    void add_fight(std::vector<Plan>& c, float toward) {
        auto P = [&](const char* name) -> Plan& {
            c.emplace_back();
            c.back().name = name;
            return c.back();
        };
        P("wait").len = 8;
        {
            Plan& p = P("step toward");
            p.move = toward;
            p.len = 8;
        }
        {
            Plan& p = P("step away");
            p.move = -toward;
            p.len = 10;
        }
        {
            Plan& p = P("strike");
            p.move = 0.3f * toward;
            p.move_to = 1;
            p.strike_at = 1;
            p.len = 24;
        }
        {
            Plan& p = P("combo");
            p.move = 0.3f * toward;
            p.move_to = 1;
            p.strike_at = 1;
            p.strike2_at = 14;
            p.strike3_at = 27;
            p.len = 56;
        }
        {
            Plan& p = P("up-slash");
            p.move = 0.3f * toward;
            p.move_to = 1;
            p.strike_at = 1;
            p.strike_dir = 'u';
            p.len = 24;
        }
        for (const std::int32_t k : {6, 12}) {
            Plan& p = P("jump + up-slash");
            p.jump_at = 0;
            p.strike_at = k;
            p.strike_dir = 'u';
            p.len = 50;
        }
        for (const std::int32_t k : {10, 18}) {
            Plan& p = P("jump + air slash");
            p.move = toward;
            p.jump_at = 0;
            p.strike_at = k;
            p.len = 50;
        }
        for (const std::int32_t k : {16, 24, 32}) {
            Plan& p = P("jump + pogo");
            p.move = toward;
            p.move_to = k;
            p.jump_at = 0;
            p.strike_at = k;
            p.strike_dir = 'd';
            p.len = 60;
            p.auto_pogo = true;
        }
        {
            Plan& p = P("dash through");
            p.move = toward;
            p.move_to = 1;
            p.dash_at = 1;
            p.len = 24;
        }
        {
            Plan& p = P("dash away");
            p.move = -toward;
            p.move_to = 1;
            p.dash_at = 1;
            p.len = 24;
        }
        {
            Plan& p = P("jump away");
            p.move = -toward;
            p.jump_at = 0;
            p.len = 50;
        }
        {
            Plan& p = P("jump over");
            p.move = toward;
            p.jump_at = 0;
            p.double_at = 22;
            p.len = 70;
        }
        if (lab.play().her().energy >= 33.0f && lab.play().her().flames < lab.play().her().max_flames) {
            Plan& p = P("focus");
            p.focus_from = 0;
            p.focus_to = 110;
            p.len = 110;
        }
        if (lab.play().her().energy >= 33.0f) {
            Plan& p = P("wave");
            p.move = 0.3f * toward;
            p.move_to = 1;
            p.wave_at = 1;
            p.len = 30;
        }
        if (lab.play().lokum_on()) {
            Plan& p = P("shell");
            p.move = 0.3f * toward;
            p.move_to = 1;
            p.lokum_at = 2;
            p.len = 30;
        }
    }

    double fight_score(const Outcome& o) const {
        double s = 12.0 * static_cast<double>(o.foe_damage) + 30.0 * o.kills + 8.0 * static_cast<double>(o.keeper_damage) +
                   3.0 * static_cast<double>(o.keeper_poise);
        s -= 150.0 * o.flames_lost + 40.0 * o.hurts + 3000.0 * (o.light_out ? 1 : 0) + 300.0 * (o.void_cut ? 1 : 0);
        return s;
    }

    // Fights while a living foe of her region is within r (or the keeper's fight is on). True if it fought. A foe it
    // cannot get at (it keeps away, it is on another storey) for 50 choices in a row is left alone for 900 steps.
    std::vector<std::int32_t> ignored_until = std::vector<std::int32_t>(64, -1);

    bool fight_if_needed(float r) {
        bool fought = false;
        std::int32_t idle_rounds = 0;
        float last_health = -1.0f;
        for (std::int32_t round = 0; round < 6000; ++round) {
            std::int32_t f = nearest_foe(r);
            if (f >= 0 && ignored_until[static_cast<std::size_t>(f)] > steps) f = -1;
            const bool keeper = keeper_on();
            if (f < 0 && !keeper) break;
            const float health_now = keeper ? lab.play().world().keeper.health : lab.play().world().foes[static_cast<std::size_t>(f)].health;
            if (std::fabs(health_now - last_health) < 1e-4f) {
                if (++idle_rounds > 50 && !keeper) {
                    if (g_log) out("    leaving foe " + st::fmt_int(f) + " alone (no way at it)\n");
                    ignored_until[static_cast<std::size_t>(f)] = steps + 900;
                    idle_rounds = 0;
                    continue;
                }
            } else {
                idle_rounds = 0;
            }
            last_health = health_now;
            if (lab.play().her().act == st::HerAct::LightOut) {
                idle(30);
                continue;
            }
            fought = true;
            float tx = 0.0f;
            if (keeper) {
                tx = lab.play().world().keeper.feet.x;
            } else {
                tx = lab.play().world().foes[static_cast<std::size_t>(f)].pos.x;
            }
            const float toward = tx > lab.body().pos.x ? 1.0f : -1.0f;
            std::vector<Plan> cand;
            add_fight(cand, toward);
            double best = -1e18;
            std::size_t bi = 0;
            for (std::size_t i = 0; i < cand.size(); ++i) {
                FeelLab c = copy_of(lab);
                const Outcome o = play_plan(c, cand[i], 60);
                double s = fight_score(o);
                // stay where the fight is
                const float d = std::fabs(o.at.x - tx);
                s -= 0.6 * static_cast<double>(st::max_of(0.0f, d - 2.2f));
                if (s > best) {
                    best = s;
                    bi = i;
                }
            }
            Plan commit = cand[bi];
            commit.len = st::min_of(commit.len, 12);
            if (cand[bi].jump_at >= 0 || cand[bi].focus_from >= 0 || cand[bi].strike_at >= 0) commit.len = cand[bi].len;
            play(commit, 0);
        }
        return fought;
    }

    // ---- the chapter's acts ----

    std::int32_t lamp_index(std::string_view id) const {
        for (std::size_t i = 0; i < lab.world().lamps.size(); ++i) {
            if (lab.world().lamps[i].id == id) return static_cast<std::int32_t>(i);
        }
        return -1;
    }

    bool lamp_lit(std::string_view id) const {
        const std::int32_t i = lamp_index(id);
        return i >= 0 && lab.world().lamps[static_cast<std::size_t>(i)].lit;
    }

    // Lights the lamp (or copies its flame onto a capped pole): stands 1.1 m before it facing it and strikes.
    bool light(std::string_view id, std::int32_t side = -1) {
        const std::int32_t i = lamp_index(id);
        if (i < 0) return false;
        const st::StrikeLamp& l = lab.world().lamps[static_cast<std::size_t>(i)];
        const float fx = l.flame.x;
        const float floor_y = id.substr(0, 3) == "dg_" ? l.flame.y - 0.45f : l.flame.y - 2.2f;
        for (std::int32_t attempt = 0; attempt < 4; ++attempt) {
            if (!go_to(fx + 1.1f * static_cast<float>(side), floor_y, 0.15f, std::string(id).c_str())) return false;
            face(side < 0 ? 1 : -1);
            const bool was_lit = l.lit;
            Plan p;
            p.name = "strike the lamp";
            p.strike_at = 0;
            p.len = 30;
            play(p, 0);
            if (!was_lit && lamp_lit(id)) return true;
            if (was_lit && lab.strike().pole.lit) return true;
        }
        return lamp_lit(id);
    }

    // ---- Lokum's plate ----
    bool send_shell(std::string_view plate, float x, float y) {
        if (!go_to(x, y, 0.2f, "the plate's sending place")) return false;
        const stdemo::PlayChapter& ch = lab.play().chapter();
        float px = 0.0f;
        for (const st::LokumPlate& pl : ch.plates) {
            if (pl.id == plate) px = 0.5f * (pl.box.lo.x + pl.box.hi.x);
        }
        const std::int32_t dir = px > lab.body().pos.x ? 1 : -1;
        face(dir);
        // wait for him behind her on her floor
        for (std::int32_t i = 0; i < 40; ++i) {
            const st::LokumState& lk = lab.play().lokum();
            const float behind = (lab.body().pos.x - lk.feet.x) * static_cast<float>(dir);
            if (lk.grounded && behind > 0.3f && behind < 6.0f && std::fabs(lk.feet.y - lab.body().pos.y) < 0.3f &&
                lk.mode != st::LokumMode::Hidden) {
                break;
            }
            idle(15);
        }
        face(dir);
        Plan q;
        q.name = "Q: the shell";
        q.lokum_at = 0;
        q.len = 1;
        play(q, 0);
        std::vector<std::string> doors;
        for (const stdemo::PlayGeometryDef& g : ch.geometry) {
            if (g.plate == plate) doors.push_back(g.id);
        }
        for (std::int32_t i = 0; i < 40; ++i) {
            bool open = !doors.empty();
            for (const std::string& d : doors) {
                const std::int32_t gi = lab.play().geometry_index(d);
                // a door is held open (not there); a bridge is held there (stage 2b: IV's drawbridge, V's gangway)
                const bool bridge = gi >= 0 && lab.play().geometry(gi).kind == stdemo::PlayGeometryKind::Bridge;
                open = open && gi >= 0 && (bridge ? lab.play().geometry(gi).there : !lab.play().geometry(gi).there);
            }
            if (open) return true;
            idle(10);
        }
        return false;
    }

    // ---- the ember run: a dash across each strip of rusted teeth (Kor Atilmasi: no harm) ----
    bool ember_run(float end_x, float end_y = 0.0f) {
        const st::CombatWorld& w = lab.play().world();
        std::vector<st::Box2> strips;
        for (std::int32_t i = 0; i < w.hazard_count; ++i) {
            const st::Hazard& h = w.hazards[static_cast<std::size_t>(i)];
            if (h.used && h.box.lo.x > lab.body().pos.x - 0.5f && h.box.hi.x < end_x + 1.0f) strips.push_back(h.box);
        }
        std::sort(strips.begin(), strips.end(), [](const st::Box2& a, const st::Box2& b) { return a.lo.x < b.lo.x; });
        // her box clear of the strip before the dash and past it after (the dash is 2.25 m; a strip 1.2 m, 1.4 m apart):
        // she stands anywhere from 0.9 m to 0.2 m before it; the middle of that
        for (const st::Box2& b : strips) {
            if (!go_to(b.lo.x - 0.55f, b.lo.y, 0.2f, "before the teeth")) return false;
            face(1);
            idle(40);   // the dash's cooldown
            const std::int32_t flames = lab.play().her().flames;
            Plan d;
            d.name = "dash across the teeth";
            d.dash_at = 0;
            d.len = 24;
            play(d, 0);
            if (lab.play().her().flames < flames) out("  the teeth hurt her (no Kor Atilmasi?)\n");
        }
        return go_to(end_x, end_y, 0.3f, "out of the arcade");
    }

    // ---- stage 2a: the slam through a cracked floor (Gunes Cakilmasi) ----
    // Stands on it, jumps, and presses S + Space at the top of the jump: she slams down, its shock breaks the floor and she
    // drops through. True when the floor is gone and she stands lower than it was.
    bool slam_through(std::string_view id, float x, float y) {
        if (!go_to(x, y, 0.3f, "the cracked floor")) return false;
        const float top = lab.body().pos.y;
        for (std::int32_t attempt = 0; attempt < 4; ++attempt) {
            Plan p;
            p.name = "jump and slam";
            p.jump_at = 0;
            p.jump_hold = 30;
            p.slam_at = 24 + 4 * attempt;
            p.len = 100;
            play(p, 60);
            idle(30);
            bool broken = false;
            const std::int32_t gi = lab.play().geometry_index(std::string("floor.") + std::string(id));
            if (gi >= 0) broken = !lab.play().geometry(gi).there;
            if (broken && lab.body().pos.y < top - 1.0f) return true;
            if (broken) return lab.body().pos.y < top - 1.0f;
        }
        return false;
    }

    // ---- stage 2a: a turning gear platform (integration B's circle and arc paths) ----
    // The platform nearest (x, y) of the chapter's platforms: its geometry row (-1 none).
    std::int32_t platform_near(float x, float y, float r) const {
        std::int32_t best = -1;
        float bd = r;
        for (std::int32_t i = 0; i < lab.play().geometry_count(); ++i) {
            const stdemo::PlayGeometry& g = lab.play().geometry(i);
            if (g.kind != stdemo::PlayGeometryKind::Platform) continue;
            const stdemo::PlayGeometryDef& d = lab.play().chapter().geometry[static_cast<std::size_t>(g.def)];
            // its path's middle: a circle's or an arc's centre, a line's middle
            const st::Vec2 mid = d.path == stdemo::PlayPath::Line ? (d.shape.a + d.shape.b) * 0.5f + d.travel * 0.5f : d.centre;
            const float dd = std::fabs(mid.x - x) + 0.5f * std::fabs(mid.y - y);
            if (dd < bd) {
                bd = dd;
                best = i;
            }
        }
        return best;
    }

    bool on_platform(std::int32_t gi) const {
        return gi >= 0 && lab.body().phase == st::BodyPhase::Grounded && lab.body().support == lab.play().geometry(gi).segment;
    }

    // Rides a turning gear to (tx, ty): boards it (wait, then a jump or a walk onto it, tried on copies over its whole
    // period), stays on while it carries her, and steps off when a short plan lands her at the target.
    // Boards the platform gi (stage 2b: from a floor or from another moving platform she rides; any path): from a floor
    // it first stands beside the lowest point of the platform's path, then tries, over a whole period, a wait and a
    // jump or a walk toward where the platform then is, on copies; the first that ends with her standing on it is
    // played. True when she stands on it.
    bool board_platform(std::int32_t gi) {
        const stdemo::PlayGeometryDef& d = lab.play().chapter().geometry[static_cast<std::size_t>(lab.play().geometry(gi).def)];
        const std::int32_t period = st::max_of(60, d.period_steps);
        for (std::int32_t k = 0; k < 10 && lab.body().phase != st::BodyPhase::Grounded; ++k) idle(8);
        bool riding = false;
        for (std::int32_t i = 0; i < lab.play().geometry_count(); ++i) {
            if (lab.play().geometry(i).kind == stdemo::PlayGeometryKind::Platform && on_platform(i)) riding = true;
        }
        if (!riding) {
            st::Vec2 low{0.0f, 1e9f};
            for (std::int32_t t = 0; t < period; t += 4) {
                const st::Vec2 o = stdemo::play_platform_offset(d, static_cast<std::uint32_t>(t));
                const st::Vec2 m = (d.shape.a + d.shape.b) * 0.5f + o;
                if (m.y < low.y || (m.y < low.y + 1e-3f && std::fabs(m.x - lab.body().pos.x) < std::fabs(low.x - lab.body().pos.x))) low = m;
            }
            const float side = low.x > lab.body().pos.x ? 1.0f : -1.0f;
            if (std::fabs(low.x - lab.body().pos.x) > 2.6f && lab.body().phase == st::BodyPhase::Grounded && low.y - lab.body().pos.y < 3.0f &&
                low.y - lab.body().pos.y > -3.0f) {
                go_to(low.x - 1.6f * side, lab.body().pos.y, 0.5f, "beside the platform's lowest point", 40);
            }
        }
        static const std::int32_t kinds[][3] = {{0, 0, 8}, {0, 0, 14}, {12, 0, 8}, {12, 0, 14}, {40, 0, 10}, {40, 0, 18},
                                               {40, 0, 26}, {40, 20, 18}, {40, 20, 30}, {40, 0, 0}, {40, 0, 36},
                                               {40, 24, 40}, {40, 16, 24}};
        for (std::int32_t w = 0; w < period; w += 6) {
            FeelLab base = copy_of(lab);
            if (w > 0) {
                Plan wait;
                wait.name = "wait for the platform";
                wait.len = w;
                play_plan(base, wait, 0);
            }
            for (std::size_t kind = 0; kind < sizeof kinds / sizeof kinds[0]; ++kind) {
                FeelLab c = copy_of(base);
                const stdemo::PlayGeometry& g = c.play().geometry(gi);
                const float px = 0.5f * (g.shape.a.x + g.shape.b.x);
                const float dir = px > c.body().pos.x ? 1.0f : -1.0f;
                Plan p;
                p.name = "board the platform";
                p.move = dir;
                p.move_to = kinds[kind][2];
                p.len = 50;
                if (kinds[kind][0] > 0) {
                    p.jump_at = 0;
                    p.jump_hold = kinds[kind][0];
                }
                if (kinds[kind][1] > 0) p.double_at = kinds[kind][1];
                const Outcome o = play_plan(c, p, 20);
                if (o.hurts || o.void_cut) continue;
                if (!(c.body().phase == st::BodyPhase::Grounded && c.body().support == c.play().geometry(gi).segment)) continue;
                if (w > 0) idle(w);
                play(p, 20);
                return on_platform(gi);
            }
        }
        out("  no way onto the platform from x " + f2(lab.body().pos.x) + " y " + f2(lab.body().pos.y) + "\n");
        return false;
    }

    // Stage 2b: "ride:<id>" - board that platform and stand on it (the clock's figures one after the other).
    bool board(const std::string& id) {
        const std::int32_t gi = lab.play().geometry_index(id);
        if (gi < 0) return false;
        for (std::int32_t tries = 0; tries < 6 && !over_budget(); ++tries) {
            if (on_platform(gi)) return true;
            if (fight_if_needed(5.0f)) continue;
            if (board_platform(gi)) return true;
        }
        return on_platform(gi);
    }

    bool ride_gear(float tx, float ty, const char* what) {
        const std::int32_t gi = platform_near(tx, ty, 12.0f);
        if (gi < 0) return go_to(tx, ty, 0.35f, what);
        const stdemo::PlayGeometryDef& d = lab.play().chapter().geometry[static_cast<std::size_t>(lab.play().geometry(gi).def)];
        const std::int32_t period = st::max_of(60, d.period_steps);
        for (std::int32_t round = 0; round < 40 && !over_budget(); ++round) {
            if (std::fabs(lab.body().pos.x - tx) <= 0.4f && std::fabs(lab.body().pos.y - ty) < 0.3f &&
                lab.body().phase == st::BodyPhase::Grounded && !on_platform(gi)) {
                return true;
            }
            if (fight_if_needed(5.0f)) continue;
            if (!on_platform(gi) && d.path == stdemo::PlayPath::Line) {
                if (!board_platform(gi)) return false;
                continue;
            }
            if (!on_platform(gi)) {
                // land first (a fight may leave her in the air), then stand on the floor beside the lowest point of its path
                for (std::int32_t k = 0; k < 10 && lab.body().phase != st::BodyPhase::Grounded; ++k) idle(8);
                {
                    st::Vec2 low{0.0f, 1e9f};
                    for (std::int32_t t = 0; t < period; t += 4) {
                        const st::Vec2 o = stdemo::play_platform_offset(d, static_cast<std::uint32_t>(t));
                        const st::Vec2 m = (d.shape.a + d.shape.b) * 0.5f + o;
                        if (m.y < low.y) low = m;
                    }
                    const float side = low.x > lab.body().pos.x ? 1.0f : -1.0f;
                    if (std::fabs(low.x - lab.body().pos.x) > 2.6f && lab.body().phase == st::BodyPhase::Grounded &&
                        low.y - lab.body().pos.y < 3.0f) {
                        go_to(low.x - 1.6f * side, lab.body().pos.y, 0.5f, "beside the gear's lowest point", 40);
                    }
                }
                // board: after w steps of waiting, a jump (held h) or a walk toward where the platform is then
                std::int32_t best_w = -1;
                Plan best_p;
                float best_score = -1e9f;
                // the stick held only while she flies to it (m steps), then let go so the platform carries her
                static const std::int32_t kinds[][3] = {{0, 0, 8}, {0, 0, 14}, {12, 0, 8}, {12, 0, 14}, {40, 0, 10}, {40, 0, 18},
                                                       {40, 0, 26}, {40, 20, 18}, {40, 20, 30}, {40, 0, 0}, {40, 0, 36},
                                                       {40, 24, 40}};
                for (std::int32_t w = 0; w < period && best_w < 0; w += 6) {
                    FeelLab base = copy_of(lab);
                    if (w > 0) {
                        Plan wait;
                        wait.name = "wait for the gear";
                        wait.len = w;
                        play_plan(base, wait, 0);
                    }
                    for (std::size_t kind = 0; kind < sizeof kinds / sizeof kinds[0]; ++kind) {
                        FeelLab c = copy_of(base);
                        const stdemo::PlayGeometry& g = c.play().geometry(gi);
                        const float px = 0.5f * (g.shape.a.x + g.shape.b.x);
                        const float dir = px > c.body().pos.x ? 1.0f : -1.0f;
                        Plan p;
                        p.name = "board the gear";
                        p.move = dir;
                        p.move_to = kinds[kind][2];
                        p.len = 50;
                        if (kinds[kind][0] > 0) {
                            p.jump_at = 0;
                            p.jump_hold = kinds[kind][0];
                        }
                        if (kinds[kind][1] > 0) p.double_at = kinds[kind][1];
                        const Outcome o = play_plan(c, p, 20);
                        if (g_log2 && kind == 4) {
                            const stdemo::PlayGeometry& g2 = c.play().geometry(gi);
                            out("      board w " + st::fmt_int(w) + ": her x " + f2(c.body().pos.x) + " y " + f2(c.body().pos.y) + " support " +
                                st::fmt_int(c.body().support) + " phase " + st::fmt_int(static_cast<std::int32_t>(c.body().phase)) + "; gear seg " +
                                st::fmt_int(g2.segment) + " at " + f2(g2.shape.a.x) + ".." + f2(g2.shape.b.x) + " y " + f2(g2.shape.a.y) + "\n");
                        }
                        if (o.hurts || o.void_cut) continue;
                        const bool on = c.body().phase == st::BodyPhase::Grounded && c.body().support == c.play().geometry(gi).segment;
                        if (!on) continue;
                        const float score = -0.3f * static_cast<float>(kind);
                        if (score > best_score) {
                            best_score = score;
                            best_w = w;
                            best_p = p;
                        }
                    }
                }
                if (best_w < 0) {
                    out("  no way onto the turning gear from x " + f2(lab.body().pos.x) + " y " + f2(lab.body().pos.y) + "\n");
                    return false;
                }
                if (best_w > 0) idle(best_w);
                play(best_p, 20);
                continue;
            }
            // on it: step off now if a short plan lands her at the target, else ride on
            std::vector<Plan> cand;
            add_moves(cand, lab.body().pos.x < tx ? 1.0f : -1.0f);
            double best = -1e18;
            std::size_t bi = 0;
            bool lands = false;
            for (std::size_t i = 0; i < cand.size(); ++i) {
                FeelLab c = copy_of(lab);
                const Outcome o = play_plan(c, cand[i], 60);
                const bool at = std::fabs(o.at.x - tx) <= 0.8f && std::fabs(o.at.y - ty) < 0.3f && o.grounded && !o.hurts && !o.void_cut;
                double s = -static_cast<double>(dist(o.at, tx, ty)) - 0.002 * o.steps;
                if (at) s += 10.0;
                if (s > best) {
                    best = s;
                    bi = i;
                    lands = at;
                }
            }
            if (lands) {
                play(cand[bi], 60);
                continue;
            }
            idle(6);
        }
        return go_to(tx, ty, 0.35f, what);
    }
};

struct Waypoint {
    float x = 0.0f;
    float y = 0.0f;
    std::string note;
    std::string label;
};

// The route's header (stage 2a): "# gear staff <n> vessel <n> shell <n>" and "# abilities <key> ...".
void read_route_gear(const std::string& text, st::Gear& g, bool& any) {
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
                    any = true;
                }
            }
        } else if (line.rfind("# abilities ", 0) == 0) {
            std::size_t p = 12;
            while (p < line.size()) {
                std::size_t q = line.find(' ', p);
                if (q == std::string::npos) q = line.size();
                const std::string key = line.substr(p, q - p);
                st::AbilityId a = st::AbilityId::EmberDash;
                if (!key.empty() && st::ability_from_key(key, a)) {
                    g.abilities |= st::ability_bit(a);
                    any = true;
                }
                p = q + 1;
            }
        }
    }
}

std::vector<Waypoint> read_route(const std::string& text) {
    std::vector<Waypoint> out_w;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t e = text.find('\n', at);
        if (e == std::string::npos) e = text.size();
        const std::string line = text.substr(at, e - at);
        at = e + 1;
        if (line.empty() || line[0] == '#') continue;
        Waypoint w;
        std::size_t a = line.find(' ');
        std::size_t b = line.find(' ', a + 1);
        std::size_t c = line.find(' ', b + 1);
        if (a == std::string::npos || b == std::string::npos || c == std::string::npos) continue;
        w.x = static_cast<float>(std::strtod(line.substr(0, a).c_str(), nullptr));
        w.y = static_cast<float>(std::strtod(line.substr(a + 1, b - a - 1).c_str(), nullptr));
        w.note = line.substr(b + 1, c - b - 1);
        w.label = line.substr(c + 1);
        out_w.push_back(w);
    }
    return out_w;
}

bool starts(const std::string& s, std::string_view p) { return s.size() >= p.size() && std::string_view(s).substr(0, p.size()) == p; }

// Plays the route. Returns "" when she lit the summit lamp after the keeper, else where and why it stopped.
std::string play_route(Bot& bot, const std::vector<Waypoint>& route, const std::string& until, const std::string& from_label) {
    bool on = from_label.empty();
    for (const Waypoint& w : route) {
        if (!on) {
            on = w.label.find(from_label) != std::string::npos;
            if (!on) continue;
        }
        if (w.label == "start") continue;
        out("  -> " + w.label + "\n");
        if (w.note == "in_dungeon") {
            if (bot.lab.play().region() == 0) return "the seam house's door did not take her in";
            bot.mark("in the dungeon");
        } else if (starts(w.label, "lamp ")) {
            std::string id = w.label.substr(5);
            id = id.substr(0, id.find(' '));
            if (!bot.light(id)) return "could not light " + id;
            bot.mark(id);
        } else if (starts(w.note, "lokum_plate:")) {
            if (!bot.send_shell(w.note.substr(12), w.x, w.y)) return "Lokum's shell did not hold " + w.note.substr(12);
            bot.mark("plate " + w.note.substr(12));
        } else if (starts(w.note, "enter:")) {
            if (!bot.go_to(w.x, w.y, 0.4f, "the seam house")) return "could not reach the seam house";
            Plan e;
            e.name = "E: the house";
            e.hands_at = 0;
            e.len = 2;
            bot.play(e, 0);
            bot.idle(10);
        } else if (w.note == "guardian" || w.note == "keeper") {
            // into the arena: the fight starts when her feet pass its enter line; fight until it is beaten
            const std::int32_t r = bot.lab.play().region();
            for (std::int32_t tries = 0; tries < 12; ++tries) {
                bot.go_to(w.x, w.y, 1.0f, "the arena");
                bot.fight_if_needed(30.0f);
                if (bot.lab.play().region_state(bot.lab.play().region()).keeper_beaten) break;
            }
            if (!bot.lab.play().region_state(r).keeper_beaten) return std::string("the ") + w.note + " was not beaten";
            bot.mark(w.note == "keeper" ? "the keeper beaten" : "the guardian beaten");
        } else if (w.note == "bell") {
            if (!bot.go_to(w.x, w.y, 0.3f, "the Memory Bell")) return "could not reach the Memory Bell";
            Plan e;
            e.name = "E: the bell";
            e.hands_at = 0;
            e.len = 2;
            bot.play(e, 0);
            bot.idle(30);
            // the ability this dungeon's bell gives (I Kor Atilmasi, II Gunes Cakilmasi, III Yanki Kesmesi)
            const st::AbilityId gift = bot.lab.play().region_def(bot.lab.play().region()).bell.ability;
            bool owns = st::gear_has_ability(bot.lab.play().gear(), gift);
            if (!owns) {
                // strike it too (her strike meeting the bell point rings it as well)
                bot.face(1);
                Plan s;
                s.name = "strike the bell";
                s.strike_at = 0;
                s.strike_dir = 'u';
                s.len = 30;
                bot.play(s, 0);
                owns = st::gear_has_ability(bot.lab.play().gear(), gift);
            }
            if (!owns) return std::string("the Memory Bell gave no ") + std::string(st::ability_key(gift));
            bot.mark("the Memory Bell rung");
        } else if (w.note == "leave") {
            if (!bot.go_to(w.x, w.y, 0.4f, "the exit door")) return "could not reach the exit door";
            Plan e;
            e.name = "E: the door";
            e.hands_at = 0;
            e.len = 2;
            bot.play(e, 0);
            bot.idle(10);
            if (bot.lab.play().region() != 0) return "the exit door did not take her out";
            bot.mark("back on the street");
        } else if (w.note == "ember") {
            if (!bot.ember_run(w.x, w.y)) return "the ember run failed";
            bot.mark("through the teeth");
        } else if (starts(w.note, "slam:")) {
            if (!bot.slam_through(w.note.substr(5), w.x, w.y)) return "the slam did not break " + w.note.substr(5);
            bot.mark("slam " + w.note.substr(5));
        } else if (starts(w.note, "ride:")) {
            // stage 2b: board a moving platform and stand on it (IV's procession: the clock's figures)
            if (!bot.board(w.note.substr(5))) return "could not board " + w.note.substr(5);
            bot.mark("on " + w.note.substr(5));
        } else if (w.note == "gear" && bot.platform_near(w.x, w.y, 12.0f) >= 0 &&
                   (bot.lab.play().chapter().geometry[static_cast<std::size_t>(
                        bot.lab.play().geometry(bot.platform_near(w.x, w.y, 12.0f)).def)].path != stdemo::PlayPath::Line ||
                    bot.lab.play().chapter().chapter >= 4)) {
            if (!bot.ride_gear(w.x, w.y, w.label.c_str())) return "could not ride the turning gear to '" + w.label + "'";
            bot.fight_if_needed(7.0f);
            bot.mark("off the turning gear");
        } else if (w.note == "end") {
            if (!bot.light("lamp_tower")) return "could not light the summit lamp";
            if (!bot.lab.play().chapter_end(bot.lab.world())) return "the summit lamp is lit but the chapter did not end";
            bot.mark("the chapter's end");
        } else {
            if (!bot.go_to(w.x, w.y, 0.35f, w.label.c_str())) return "could not reach '" + w.label + "'";
            bot.fight_if_needed(7.0f);
        }
        if (!until.empty() && w.label.find(until) != std::string::npos) return "stopped at '" + w.label + "' (--until)";
    }
    return std::string();
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "../../Sunturn/Content/Sunturn/Data";
    std::string record_path;
    std::string route_path = "chapter1_route.txt";
    std::string probe = "probe_feel";
    std::string until;
    bool from = false;
    float from_x = 0.0f;
    float from_y = 0.0f;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) data = argv[++i];
        else if (a == "--record" && i + 1 < argc) record_path = argv[++i];
        else if (a == "--until" && i + 1 < argc) until = argv[++i];
        else if (a == "--route" && i + 1 < argc) route_path = argv[++i];
        else if (a == "--probe" && i + 1 < argc) probe = argv[++i];
        else if (a == "--from" && i + 1 < argc) {
            // a test of a later act (a scratch variant of the chapter): she starts there, owning Kor Atilmasi
            const std::string v = argv[++i];
            from_x = static_cast<float>(std::strtod(v.c_str(), nullptr));
            from_y = static_cast<float>(std::strtod(v.substr(v.find(',') + 1).c_str(), nullptr));
            from = true;
        }
        else if (a == "--log") g_log = true;
        else if (a == "--log2") g_log = g_log2 = true;
    }
    std::string text;
    std::string combat;
    std::string gear;
    if (!read_file(data + "/" + probe + ".json", text)) {
        out("chapter_bot: cannot read " + data + "/" + probe + ".json\n");
        return 2;
    }
    read_file(data + "/combat.json", combat);   // as feel_tool replay: absent -> the compiled defaults
    read_file(data + "/gear.json", gear);
    stdemo::Strip strip;
    stdemo::LabCameraParams cam;
    std::vector<std::string> msgs;
    if (!stdemo::read_probe_feel(text, strip, cam, msgs)) {
        out("chapter_bot: probe_feel.json does not read: " + (msgs.empty() ? std::string("?") : msgs[0]) + "\n");
        return 2;
    }
    strip.probe = probe;
    Bot bot;
    std::vector<std::string> dm;
    if (!bot.lab.set_play_texts(combat, gear, dm)) {
        out("chapter_bot: combat.json / gear.json: " + (dm.empty() ? std::string("?") : dm[0]) + "\n");
        return 2;
    }
    bot.lab.init(strip, st::feel_defaults(), "");
    std::string route_text;
    if (!read_file(route_path, route_text)) {
        out("chapter_bot: cannot read the route " + route_path + "\n");
        return 2;
    }
    st::Gear start_gear;
    bool has_gear = false;
    read_route_gear(route_text, start_gear, has_gear);
    if (from) {
        start_gear.abilities |= st::ability_bit(st::AbilityId::EmberDash);
        bot.lab.set_gear(start_gear);
        bot.lab.restart(st::feel_defaults().body, "", st::Vec2{from_x, from_y});
    } else if (has_gear) {
        // the gear the chapter assumes (stage 2a), set as a replay sets a record's: the gear, then a restart at the start
        bot.lab.set_gear(start_gear);
        bot.lab.restart(st::feel_defaults().body, "", strip.start);
    }
    bot.lab.set_recorder(&bot.rec, false);
    bot.rec.begin(bot.lab, "script");
    const std::vector<Waypoint> route = read_route(route_text);
    const auto t0 = std::chrono::steady_clock::now();
    bot.mark("start");
    out("chapter_bot: playing " + probe + " (" + st::fmt_int(static_cast<std::int64_t>(route.size())) + " waypoints)\n");
    bot.stopped = play_route(bot, route, until, from ? std::string("over the Time Bridge") : std::string());
    bot.mark(bot.stopped.empty() ? "end" : "stopped");
    const std::uint64_t digest = stdemo::lab_digest(bot.lab);
    const std::string text_out = bot.rec.text(digest);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    out("chapter_bot: " + std::string(bot.stopped.empty() ? "reached the summit lamp" : "STOPPED: " + bot.stopped) + "; " +
        st::fmt_int(bot.steps) + " steps (" + st::fmt_fixed(static_cast<double>(bot.steps) / 120.0, 1) + " s of play), deaths " +
        st::fmt_int(bot.deaths) + ", digest " + stdemo::replay_hex(digest) + " (" + st::fmt_fixed(secs, 1) + " s to play)\n");
    for (const std::string& n : bot.notes) out("  mark " + n + "\n");
    if (!record_path.empty() && !write_file(record_path, text_out)) {
        out("chapter_bot: cannot write " + record_path + "\n");
        return 2;
    }
    return 0;
}
