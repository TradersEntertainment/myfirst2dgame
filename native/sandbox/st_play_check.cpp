// st_play_check.cpp - the play check of the balance pass (2026-12-01): reactive players for every keeper and memory
// guardian on the fight sandbox (combat_sandbox.h: the real body, strike, hit-stop clock and combat modules, stepped
// in the seam's order). Each step a player reads what a player sees and chooses the keys; the keys it played are
// written as a sandbox script, so `build/st_combat_sandbox <script>` replays the very fight (the same digest).
//
// Players:
//   competent  reads the keeper as a practised human does: an attack is read a reaction time after it begins (--react,
//              16 - 28 steps, drawn per attack) and known from then on (it steps a copy of the keeper ahead with her
//              standing where she is), never an attack that has not begun; projectiles in flight are seen. It parries a
//              parryable blow by pressing the strike so that her strike is out when the blow reaches her body; the
//              timing of each press carries an error drawn per blow (--sigma steps, a human's spread). It dodges what it
//              does not parry (it tries standing, running, jumping and dashing ahead in her real body and takes a plan
//              that is not hit), sends reflectable projectiles back, punishes only when no blow can reach her before her
//              strike is done (the steady style, the default: only in recoveries, the idle and kneels, never into a tell
//              it has read; --greedy: in any window it can prove safe), pours combos and the sun-crescent wave into a
//              kneel, heals with focus when no blow can come for the focus's length, and strikes a floating keeper with
//              the up-slash: from the ground when that reaches it (in an opening, as any punish; added by the second
//              iteration of the balance pass, PROGRESS "Balance, second iteration" - the Kapadokya guardian floats 2.5 m
//              up, within that reach, and the jump was all it knew), else jumping under it.
//   naive      walks up to the keeper and presses the strike whenever her strike is idle (the up-slash when the keeper
//              is above her reach).
//   masher     the same, pressing the strike on every step (a held, hammered button: presses are buffered and chained).
//
// Usage: st_play_check <keeper or guardian id> <competent|naive|masher> <seed> [options]
//   --staff n --vessel n --shell n   gear levels (default 1 1 1)
//   --charm <key>                    wear a charm (repeatable)
//   --sigma s                        the competent player's parry timing spread in steps (default 2.0)
//   --react lo hi                    its reaction to a new attack in steps (default 16 28)
//   --greedy                         it also strikes into tells it can prove safe
//   --max n                          steps to play at most (default 36000 = 5 minutes)
//   --data <dir>                     feel.json, combat.json, gear.json from this directory (default: the compiled data)
//   --out <script>                   write the played keys as a sandbox script
//   --log                            one line per event of note
// Output: one line "<id> <player> seed <n>: WON|LOST|TIMEOUT at <s> s ..." with the fight's numbers.
//
// Native only: a tool of the balance pass (not core, never in Unreal). Built by `make play-check`.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "combat_sandbox.h"
#include "play_check_players.h"

namespace {

using stsandbox::CombatSandbox;
using stsandbox::SandboxKeys;


using stplayers::Competent;
using stplayers::Keys;
using stplayers::Options;
using stplayers::Stats;
using stplayers::naive_keys;

SandboxKeys to_sandbox(const Keys& k) {
    SandboxKeys s;
    s.move = k.move;
    s.up = k.up;
    s.down = k.down;
    s.jump_pressed = k.jump_pressed;
    s.jump_held = k.jump_held;
    s.strike_pressed = k.strike_pressed;
    s.dash_pressed = k.dash_pressed;
    s.focus_held = k.focus_held;
    s.wave_pressed = k.wave_pressed;
    s.lokum_pressed = k.lokum_pressed;
    s.cap_pressed = k.cap_pressed;
    s.cap_held = k.cap_held;
    return s;
}

std::string letters(const SandboxKeys& k, bool with_press) {
    std::string s;
    if (k.move < 0.0f) s += 'l';
    if (k.move > 0.0f) s += 'r';
    if (k.up) s += 'U';
    if (k.down) s += 'D';
    if (k.focus_held) s += 'F';
    if (with_press && k.jump_pressed) s += 'J';
    else if (k.jump_held) s += 'j';
    if (with_press && k.strike_pressed) s += 'X';
    if (with_press && k.dash_pressed) s += 'S';
    if (with_press && k.wave_pressed) s += 'R';
    return s;
}

bool has_press(const SandboxKeys& k) { return k.jump_pressed || k.strike_pressed || k.dash_pressed || k.wave_pressed; }

// The script's keys: a move key at 0.2 (a tap to turn) is a full move key there (the script has no half keys), so the
// player's own keys are snapped the same way before they are stepped.
SandboxKeys snapped(SandboxKeys k) {
    if (k.move > 0.0f) k.move = 1.0f;
    if (k.move < 0.0f) k.move = -1.0f;
    if (k.jump_pressed) k.jump_held = true;
    return k;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: st_play_check <keeper id> <competent|naive|masher> <seed> [options]\n");
        return 2;
    }
    Options o;
    o.keeper = argv[1];
    o.player = argv[2];
    o.seed = std::atoi(argv[3]);
    for (int a = 4; a < argc; ++a) {
        const std::string s = argv[a];
        auto next = [&]() -> std::string { return a + 1 < argc ? std::string(argv[++a]) : std::string(); };
        if (s == "--staff") o.staff = std::atoi(next().c_str());
        else if (s == "--vessel") o.vessel = std::atoi(next().c_str());
        else if (s == "--shell") o.shell = std::atoi(next().c_str());
        else if (s == "--charm") o.charms.push_back(next());
        else if (s == "--sigma") o.sigma = static_cast<float>(std::atof(next().c_str()));
        else if (s == "--react") {
            o.react_lo = std::atoi(next().c_str());
            o.react_hi = std::atoi(next().c_str());
        }
        else if (s == "--max") o.max_steps = std::atoi(next().c_str());
        else if (s == "--data") o.data_dir = next();
        else if (s == "--out") o.out = next();
        else if (s == "--log") o.log = true;
        else if (s == "--greedy") o.steady = false;
    }
    CombatSandbox sb;
    if (!o.data_dir.empty()) {
        std::string why;
        if (!sb.load_data(o.data_dir, why)) {
            std::fprintf(stderr, "data: %s\n", why.c_str());
            return 2;
        }
    }
    const std::int32_t def = st::find_keeper(sb.data(), o.keeper);
    if (def < 0) {
        std::fprintf(stderr, "no keeper or guardian '%s'\n", o.keeper.c_str());
        return 2;
    }
    const bool guardian = sb.data().keepers[static_cast<std::size_t>(def)].kind == st::KeeperKind::Guardian;
    // a keeper's arena: 28 m between the gates; a guardian's: 18 m (a memory dungeon's room)
    const float x1 = guardian ? 24.0f : 34.0f;
    const float home = guardian ? 20.0f : 28.0f;
    const float arena_end = guardian ? 30.0f : 40.0f;
    sb.set_seed(static_cast<std::uint64_t>(o.seed));
    sb.set_arena(0.0f, arena_end);
    sb.set_start(3.0f);
    sb.set_keeper(o.keeper, 6.0f, x1, home);
    sb.set_gear_levels(o.staff, o.vessel, o.shell);
    for (const std::string& c : o.charms) sb.wear_charm(c);
    char setup[256];
    std::snprintf(setup, sizeof setup, "seed %d\narena 0 %g\nstart 3\nkeeper %s 6 %g %g\ngear staff %d vessel %d shell %d\n", o.seed,
                  static_cast<double>(arena_end), o.keeper.c_str(), static_cast<double>(x1), static_cast<double>(home), o.staff,
                  o.vessel, o.shell);
    std::string script_setup = setup;
    for (const std::string& c : o.charms) script_setup += "charm " + c + "\n";
    sb.begin();

    Stats stats;
    Competent comp;
    comp.o = o;
    comp.st = &stats;
    comp.m.rng.seed(static_cast<std::uint64_t>(o.seed), 0x706c6179ull);   // "play"
    std::vector<SandboxKeys> played;
    std::int32_t began = -1;
    std::int32_t won = -1;
    std::int32_t lost = -1;
    std::int32_t lowest = 99;
    const st::KeeperDef& kd = sb.data().keepers[static_cast<std::size_t>(def)];
    for (std::int32_t i = 0; i < o.max_steps; ++i) {
        Keys pk;
        if (o.player == "naive") pk = naive_keys(sb, false);
        else if (o.player == "masher") pk = naive_keys(sb, true);
        else pk = comp.step(sb);
        const SandboxKeys k = snapped(to_sandbox(pk));
        sb.step(k);
        played.push_back(k);
        const st::CombatOut& out = sb.last_out();
        for (std::int32_t e = 0; e < out.events.count; ++e) {
            const st::CombatEvent& ev = out.events.items[static_cast<std::size_t>(e)];
            switch (ev.kind) {
                case st::CombatEventKind::Parried: ++stats.parries; break;
                case st::CombatEventKind::Hurt:
                    ++stats.hurt;
                    stats.flames_lost += static_cast<std::int32_t>(ev.amount);
                    break;
                case st::CombatEventKind::LightOut:
                    ++stats.light_outs;
                    if (lost < 0) lost = i + 1;
                    break;
                case st::CombatEventKind::KeeperBegan:
                    if (began < 0) began = i + 1;
                    break;
                case st::CombatEventKind::KeeperDefeated:
                    if (won < 0) won = i + 1;
                    break;
                case st::CombatEventKind::KeeperKneel: ++stats.kneels; break;
                case st::CombatEventKind::Hit:
                    if (ev.target == st::TargetKind::Keeper) {
                        const double a = static_cast<double>(ev.amount);
                        const st::HitSource src = static_cast<st::HitSource>(ev.detail);
                        if (sb.world().keeper.stage == st::KeeperStage::Kneeling) stats.dmg_kneel += a;
                        if (src == st::HitSource::Wave) stats.dmg_wave += a;
                        else if (src == st::HitSource::Reflected) stats.dmg_reflect += a;
                        else if (src == st::HitSource::Strike) stats.dmg_strike += a;
                        else stats.dmg_other += a;
                    }
                    break;
                default: break;
            }
            if (o.log && (ev.kind == st::CombatEventKind::Hurt || ev.kind == st::CombatEventKind::Parried ||
                          ev.kind == st::CombatEventKind::KeeperKneel || ev.kind == st::CombatEventKind::KeeperPhase)) {
                std::printf("  %6.2f s %s (keeper %s, health %.2f, poise %.2f; her flames %d energy %.0f)\n",
                            static_cast<double>(i + 1) / 120.0, std::string(st::combat_event_name(ev.kind)).c_str(),
                            std::string(st::keeper_stage_name(sb.world().keeper.stage)).c_str(),
                            static_cast<double>(sb.world().keeper.health), static_cast<double>(sb.world().keeper.poise),
                            sb.her().flames, static_cast<double>(sb.her().energy));
            }
        }
        lowest = st::min_of(lowest, sb.her().flames);
        if (won >= 0 && i + 1 >= won + 30) break;
        if (lost >= 0 && i + 1 >= lost + 10) break;
    }
    if (!o.out.empty()) {
        std::string script = "# play check (the balance pass, 2026-12-01): the " + o.player + " player against " + o.keeper +
                             ", seed " + std::to_string(o.seed) + "; written by native/sandbox/st_play_check.cpp\n" + script_setup;
        std::size_t i = 0;
        while (i < played.size()) {
            const std::string held = letters(played[i], false);
            const std::string first = letters(played[i], true);
            std::size_t j = i + 1;
            while (j < played.size() && !has_press(played[j]) && letters(played[j], false) == held) ++j;
            script += "run " + std::to_string(j - i) + " " + (first.empty() ? std::string("-") : first) + "\n";
            i = j;
        }
        if (won >= 0) script += "expect keeper_health == 0\nexpect flames > 0\n";
        else if (lost >= 0) script += "expect keeper_health > 0\nexpect act == light_out\n";
        script += "mark end\n";
        if (std::FILE* f = std::fopen(o.out.c_str(), "wb")) {
            std::fwrite(script.data(), 1, script.size(), f);
            std::fclose(f);
        }
    }
    const st::KeeperState& kp = sb.world().keeper;
    const std::int32_t end = won >= 0 ? won : (lost >= 0 ? lost : static_cast<std::int32_t>(played.size()));
    const double secs = static_cast<double>(end - (began >= 0 ? began : 0)) / 120.0;
    std::printf("%s %s seed %d staff %d vessel %d: %s at %.1f s, keeper %.2f/%.0f, flames lost %d (hurt %d, lowest %d), "
                "parries %d/%d, kneels %d, dmg strike %.1f wave %.1f reflect %.1f other %.1f (kneel %.1f), waves %d, heals %d, "
                "dashes %d, jumps %d, digest %s\n",
                o.keeper.c_str(), o.player.c_str(), o.seed, o.staff, o.vessel, won >= 0 ? "WON" : (lost >= 0 ? "LOST" : "TIMEOUT"),
                secs, static_cast<double>(kp.health), static_cast<double>(kd.health), stats.flames_lost, stats.hurt, lowest,
                stats.parries, stats.parry_tries, stats.kneels, stats.dmg_strike, stats.dmg_wave, stats.dmg_reflect,
                stats.dmg_other, stats.dmg_kneel, stats.waves, stats.heals, stats.dashes, stats.jumps,
                stsandbox::digest_hex(sb.digest()).c_str());
    return 0;
}
