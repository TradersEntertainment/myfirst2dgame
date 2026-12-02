// test_boss.cpp - st_boss (owner: builder 2): the keepers and the memory guardians of docs/design/REWORK_2026_12.md
// 5.7 and 10. Tests are named by section (boss_5_7_...); "boss_data_..." prove the compiled data equal to combat.json
// and the loaders strict; "boss_every_attack_..." walk every attack of every keeper and guardian beat by beat against
// its data. The fight runs on the real st_boss functions with a test double of her (a position, a facing, a strike
// box): the integration with her real body is st_combat's (builder 1) and the sandbox's keeper_*.txt scripts.
// Run alone: make -C native combat-test FILTER=boss
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../sandbox/combat_sandbox.h"
#include "st_boss.h"
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_math.h"
#include "st_test.h"

using namespace st;

namespace boss_test {

std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

// A keeper with one of its attacks only (the fight chooses it whenever her distance allows).
KeeperDef one_attack(const KeeperDef& d, std::size_t a) {
    KeeperDef r = d;
    r.attacks.clear();
    r.attacks.push_back(d.attacks[a]);
    r.attacks[0].cooldown_steps = 0;
    return r;
}

bool box_near(const Box2& a, const Box2& b, float eps) {
    return std::fabs(a.lo.x - b.lo.x) <= eps && std::fabs(a.lo.y - b.lo.y) <= eps && std::fabs(a.hi.x - b.hi.x) <= eps &&
           std::fabs(a.hi.y - b.hi.y) <= eps;
}

Box2 box_union(const Box2& a, const Box2& b) {
    return make_box(min_of(a.lo.x, b.lo.x), min_of(a.lo.y, b.lo.y), max_of(a.hi.x, b.hi.x), max_of(a.hi.y, b.hi.y));
}

// The keeper and a test double of her on a flat arena (floor y = 0, gates at x0 and x1).
// 05:17 Golge Bekcisi at the owner's health 20: the framework's arithmetic below (phases at 50 %, the kneel's x1.25)
// reads small numbers. The data holds 100 (160 from the balance pass's second iteration until the integration's re-run
// after the body's dash, integration PROGRESS engineer B); the mechanics are the same at any health.
KeeperDef at_design_health(KeeperDef d) {
    if (d.id == "golge_bekcisi") d.health = 20.0f;
    return d;
}

struct Duel {
    KeeperDef d;
    KeeperFramework fw = keeper_framework_defaults();
    ArenaDef arena;
    KeeperState k;
    CombatEvents events;          // this step's
    CombatEvents begin_events;
    KeeperStepOut out;
    ProjectileTunings pt = projectile_defaults();
    Vec2 her{16.0f, 0.0f};
    std::int32_t her_facing = 1;
    float her_height = 1.326f;
    bool light_out = false;
    std::uint32_t step = 0;

    explicit Duel(const KeeperDef& def, float x0 = 0.0f, float x1 = 30.0f, float home_x = 20.0f) : d(def) {
        arena.keeper = def.id;
        arena.x0 = x0;
        arena.x1 = x1;
        arena.floor_y = 0.0f;
        arena.enter_x = x0 + 1.0f;
        arena.keeper_home = Vec2{home_x, 0.0f};
    }
    void begin(std::uint64_t seed = 7) {
        begin_events.clear();
        keeper_begin(k, 0, d, fw, arena, seed, step, begin_events);
    }
    void tick() {
        ++step;
        events.clear();
        KeeperStepIn in;
        in.her_feet = her;
        in.her_height = her_height;
        in.her_facing = her_facing;
        in.her_light_out = light_out;
        in.arena = &arena;
        in.projectiles = &pt;
        in.step = step;
        step_keeper(k, d, fw, in, out, events);
    }
    template <typename F>
    std::int32_t run_until(F done, std::int32_t max_steps) {
        for (std::int32_t i = 0; i < max_steps; ++i) {
            tick();
            if (done()) return i + 1;
        }
        return -1;
    }
    std::int32_t to_stage(KeeperStage s, std::int32_t max_steps = 2000) {
        return run_until([this, s]() { return k.stage == s; }, max_steps);
    }
    const CombatEvent* find(CombatEventKind kind) const {
        for (std::int32_t i = 0; i < events.count; ++i) {
            if (events.items[static_cast<std::size_t>(i)].kind == kind) return &events.items[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    bool saw(CombatEventKind kind) const { return find(kind) != nullptr; }
    HitResult hit(float damage, HitSource source = HitSource::Strike, bool finisher = false) {
        HitInfo h;
        h.source = source;
        h.from = Faction::Lale;
        h.damage = damage;
        h.finisher = finisher;
        return keeper_take_hit(k, d, fw, h, events, step);
    }
    HitResult parry(const AttackBox& b, float poise_mult = 1.0f) {
        HitInfo h;
        h.source = HitSource::Strike;
        h.from = Faction::Lale;
        h.poise_mult = poise_mult;
        return keeper_parried(k, d, fw, b, h, events, step);
    }
    const AttackBox* own_box() const {
        for (std::int32_t i = 0; i < out.box_count; ++i) {
            if (out.boxes[static_cast<std::size_t>(i)].owner_kind == TargetKind::Keeper) return &out.boxes[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    const AttackBox* copy_box() const {
        for (std::int32_t i = 0; i < out.box_count; ++i) {
            if (out.boxes[static_cast<std::size_t>(i)].owner_kind == TargetKind::KeeperCopy) return &out.boxes[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    Box2 her_hurt() const { return make_box(her.x - 0.1755f, her.y, her.x + 0.1755f, her.y + her_height); }
};

// The box an active beat should hold `progress` of the way through, at the keeper's feet and facing now.
Box2 expected_box(const AttackBeat& b, float progress, Vec2 feet, std::int32_t facing) {
    return facing_box_world(facing_box_lerp(b.box, b.box_to, progress), feet, facing);
}

// The facing-frame x range of a world box (facing -1 mirrors).
void frame_x(const Box2& w, Vec2 feet, std::int32_t facing, float& x0, float& x1) {
    if (facing < 0) {
        x0 = feet.x - w.hi.x;
        x1 = feet.x - w.lo.x;
    } else {
        x0 = w.lo.x - feet.x;
        x1 = w.hi.x - feet.x;
    }
}

std::int32_t index_of(const std::vector<KeeperDef>& v, const char* id) {
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i].id == id) return static_cast<std::int32_t>(i);
    }
    return -1;
}

bool parse_one(const char* text, KeeperKind kind, std::vector<KeeperDef>& out, json::Diag& diag) {
    json::Value v;
    json::ParseError err;
    if (!json::parse(text, v, err)) return false;
    return parse_keeper_defs(v, kind, out, diag);
}

bool parse_framework_text(const char* text, KeeperFramework& out, json::Diag& diag) {
    json::Value v;
    json::ParseError err;
    if (!json::parse(text, v, err)) return false;
    return parse_keeper_framework(v, out, diag);
}

bool any_contains(const std::vector<std::string>& lines, const char* what) {
    for (const std::string& s : lines) {
        if (s.find(what) != std::string::npos) return true;
    }
    return false;
}

}  // namespace boss_test

using boss_test::Duel;

// =============================================================================================
// The data: identities, the file, the loaders
// =============================================================================================

ST_TEST(boss_5_7_the_five_keepers_and_five_guardians) {
    const std::vector<KeeperDef> v = keeper_defaults();
    ST_EXPECT_EQ(v.size(), 10u);
    const char* ids[] = {"golge_bekcisi",  "kizil_ruzgar",      "can_golgesi",   "cark_ustasi",  "gundondunun_golgesi",
                         "muhafiz_saatli", "muhafiz_kapadokya", "muhafiz_kyoto", "muhafiz_prag", "muhafiz_kuzey"};
    // The second balance iteration (2026-12-01, PROGRESS "Balance, second iteration"; the director's ruling: the owner's
    // goal - hard fights learned by their patterns - wins over his numbers 20 / 26 / 32 / 38 / 50 and 12 - 20, which his
    // staff's damage ended in 4 - 14 s): each health is the one at which the play check's competent player, at the
    // chapter's gear, needs 50 - 80 s (I), 60 - 90 (II), 70 - 100 (III), 80 - 110 (IV), 100 - 150 (V), 30 - 50 (the
    // guardians), and both spammers lose. II floats out of reach most of the fight and IV's saws keep her jumping, so
    // their healths are below the staff's growth; the guardians' bars grew with their healths (they were 6 - 10: two
    // parries, a hammered button's accidental ones too, knelt them).
    // The integration's re-run (engineer B, 2026-12-01; integration PROGRESS "The play check after the dash change"):
    // with the body's dash the only dash and phase 1's movement the same player took I 100.7 s, II 47.1, IV 116.2, the
    // Kyoto guardian 56.9 and the Prag 76.0, and both spammers beat the North's guardian once in 8: I 160 -> 100, II
    // 62 -> 105, IV 275 -> 245, the Kyoto guardian 235 -> 175 (its bar 12 -> 16), the Prag 295 -> 210, the North's
    // 460 -> 430 (the Prag guardian's press and the North's low slash heavy: 2 flames).
    // The balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md): measured in each
    // chapter's own arena (15 m, not the sandbox's 28 m) through the lab's loop, with the blows' answers to the risk-free
    // wins it found (a blow chosen only within its reach, close blows over the body and the head, a re-aim tell): I
    // 100 -> 118, II 105 -> 140, III 480 -> 600, IV 245 -> 500 (its press heavy), the guardians 135 / 95 / 175 / 210 /
    // 430 -> 110 / 100 / 150 / 200 / 410.
    const float health[] = {118.0f, 140.0f, 600.0f, 500.0f, 1200.0f, 110.0f, 100.0f, 150.0f, 200.0f, 410.0f};
    const float poise[] = {10.0f, 12.0f, 14.0f, 16.0f, 18.0f, 10.0f, 11.0f, 16.0f, 13.0f, 14.0f};
    const KeeperIdea ideas[] = {KeeperIdea::Halberd, KeeperIdea::Columns, KeeperIdea::Copies, KeeperIdea::Saws,
                                KeeperIdea::Composite, KeeperIdea::Halberd, KeeperIdea::Columns, KeeperIdea::Copies,
                                KeeperIdea::Saws, KeeperIdea::Halberd};
    for (std::size_t i = 0; i < v.size() && i < 10; ++i) {
        ST_EXPECT_STR(v[i].id, ids[i]);
        ST_EXPECT_NEAR(v[i].health, health[i], 1e-6);
        ST_EXPECT_NEAR(v[i].poise, poise[i], 1e-6);
        ST_EXPECT(v[i].kind == (i < 5 ? KeeperKind::Keeper : KeeperKind::Guardian));
        ST_EXPECT(v[i].idea == ideas[i]);
        ST_EXPECT_EQ(v[i].reward_sparks, i < 5 ? 40 : 25);   // 5.7: a core and 40 sparks; 8.1: a guardian 25
        // a keeper's core; a guardian's dungeon gives its core by the Memory Bell (the director, 2026-12-01)
        ST_EXPECT_EQ(v[i].reward_cores, i < 5 ? 1 : 0);
        ST_EXPECT(!v[i].name_tr.empty() && !v[i].name_en.empty());
        // two or three attacks for a guardian (10), more for a keeper
        ST_EXPECT(v[i].attacks.size() >= (i < 5 ? 3u : 2u) && (i < 5 || v[i].attacks.size() <= 3u));
        // only V tolls (5.7: phase 3 of the last keeper)
        ST_EXPECT_EQ(v[i].toll_phase, i == 4 ? 2 : -1);
    }
    // 2.5 - 3 x her height (1.326 m at her 0.78) for the keepers; 05:17 Golge Bekcisi is 2.8 x
    for (std::size_t i = 0; i < 5 && i < v.size(); ++i) ST_EXPECT(v[i].height >= 2.5f * 1.326f && v[i].height <= 3.0f * 1.326f);
    ST_EXPECT_NEAR(v[0].height, 2.8f * 1.326f, 0.02);
    const CombatData d = combat_defaults();
    ST_EXPECT_EQ(find_keeper(d, "cark_ustasi"), 3);
    ST_EXPECT_EQ(find_keeper(d, "nobody"), -1);
}

ST_TEST(boss_5_7_framework_numbers_are_the_design) {
    // the balance pass of 2026-12-01 (PROGRESS "Balance with the owner's numbers"): the gold bar fills by parries (a
    // parried lunge 8), it drains after 2 s; the kneel is the owner's. Its second iteration (the healths scaled
    // x2.4 - x24): a hit 0.1, a finisher or the wave 0.2, a parry 3 (0.25 / 0.5 / 0.5 / 4 before: 160 health worth of
    // hits filled 05:17's bar three times over and 43 % of the damage fell in kneels; the target is under 40 %)
    const KeeperFramework fw = keeper_framework_defaults();
    ST_EXPECT_NEAR(fw.poise_per_hit, 0.1f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_finisher, 0.2f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_wave, 0.2f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_parry, 3.0f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_parry_lunge, 8.0f, 1e-6);
    ST_EXPECT_EQ(fw.poise_drain_delay_steps, 240);
    ST_EXPECT_NEAR(fw.poise_drain_per_s, 1.5f, 1e-6);
    ST_EXPECT_EQ(fw.kneel_steps, 288);
    ST_EXPECT_NEAR(fw.kneel_damage_mult, 1.25f, 1e-6);
    ST_EXPECT_EQ(fw.phase_change_steps, 144);
    ST_EXPECT_NEAR(fw.phase_tell_mult, 0.85f, 1e-6);
}

ST_TEST(boss_tells_are_readable_for_a_person) {
    // The balance pass's second iteration (the director's ruling, PROGRESS "Balance, second iteration"): with the
    // healths scaled no fight needs a fast tell. 05:17's halberd and leap tells are the design's 0.55 s and 0.45 s, and
    // no keeper's or guardian's blow follows less than 0.4 s (48 steps) of tell - a tell of two beats (the chime, then
    // the shimmer) counts whole - but the second strike of a combo whose first was read (the rising slash, 0.25 s after
    // the first). As written; a later phase's x0.85 and V's tolls quicken them as designed (the [arch] tells that go on
    // into a phase 2 are 57 steps, 48 there; 05:17's leap is the design's 54, 46 there).
    const std::vector<KeeperDef> v = keeper_defaults();
    ST_EXPECT_EQ(v[0].attacks[0].beats[0].steps, 66);
    ST_EXPECT_EQ(v[0].attacks[1].beats[0].steps, 54);
    for (const KeeperDef& d : v) {
        for (const AttackDef& a : d.attacks) {
            std::int32_t tell = 0;
            bool struck = false;   // an earlier blow of this attack: a combo's first strike
            for (const AttackBeat& b : a.beats) {
                if (b.kind == BeatKind::Tell) {
                    tell += b.steps;
                } else if (b.kind == BeatKind::Active) {
                    const bool readable = struck || tell >= 48;
                    ST_EXPECT(readable);
                    if (!readable) {
                        std::fprintf(stderr, "    %s.%s: a tell of %d steps\n", d.id.c_str(), a.id.c_str(), tell);
                    }
                    struck = true;
                    tell = 0;
                }
            }
        }
    }
}

ST_TEST(boss_data_file_lists_every_keeper_with_its_attacks) {
    std::string text;
    ST_EXPECT(boss_test::read_file(boss_test::data_root() + "/combat.json", text));
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    const json::Value* keepers = root.find("keepers");
    const json::Value* guardians = root.find("guardians");
    ST_EXPECT(keepers != nullptr && keepers->is_array() && keepers->size() == 5u);
    ST_EXPECT(guardians != nullptr && guardians->is_array() && guardians->size() == 5u);
    if (keepers == nullptr || !keepers->is_array()) return;
    // 05:17 Golge Bekcisi (the model): the double halberd's tell 0.55 s (the design's; the second balance iteration put
    // it back from the first's 0.35 s), the orbs from phase 2
    const json::Value& golge = keepers->at(0);
    const json::Value* attacks = golge.find("attacks");
    ST_EXPECT(attacks != nullptr && attacks->size() == 4u);
    if (attacks == nullptr || attacks->size() < 4u) return;
    const json::Value* halberd = attacks->at(0).find("beats");
    ST_EXPECT(halberd != nullptr && halberd->size() == 6u);
    if (halberd != nullptr && halberd->size() > 0u) {
        const json::Value* steps = halberd->at(0).find("steps");
        ST_EXPECT(steps != nullptr && steps->as_double(0.0) == 66.0);
    }
    const json::Value* orbs_from = attacks->at(3).find("phase_from");
    ST_EXPECT(orbs_from != nullptr && orbs_from->as_double(0.0) == 1.0);
}

ST_TEST(boss_data_defaults_equal_combat_json) {
    std::string text;
    ST_EXPECT(boss_test::read_file(boss_test::data_root() + "/combat.json", text));
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    const json::Value* fwv = root.find("keeper_framework");
    const json::Value* kv = root.find("keepers");
    const json::Value* gv = root.find("guardians");
    ST_EXPECT(fwv != nullptr && kv != nullptr && gv != nullptr);
    if (fwv == nullptr || kv == nullptr || gv == nullptr) return;
    json::Diag diag("combat.json");
    KeeperFramework fw = keeper_framework_defaults();
    ST_EXPECT(parse_keeper_framework(*fwv, fw, diag));
    ST_EXPECT_STR(keeper_framework_diff(fw, keeper_framework_defaults()), "");
    std::vector<KeeperDef> read;
    ST_EXPECT(parse_keeper_defs(*kv, KeeperKind::Keeper, read, diag));
    ST_EXPECT(parse_keeper_defs(*gv, KeeperKind::Guardian, read, diag));
    ST_EXPECT(diag.ok());
    ST_EXPECT_EQ(diag.warnings().size(), 0u);   // every key of the three sections is in the file
    for (const std::string& e : diag.errors()) std::fprintf(stderr, "    %s\n", e.c_str());
    for (const std::string& w : diag.warnings()) std::fprintf(stderr, "    %s\n", w.c_str());
    const std::vector<KeeperDef> compiled = keeper_defaults();
    ST_EXPECT_EQ(read.size(), compiled.size());
    for (std::size_t i = 0; i < read.size() && i < compiled.size(); ++i) {
        ST_EXPECT_STR(keeper_def_diff(read[i], compiled[i]), "");
    }
    // and through the file-level loader (st_combat's dispatch): the keepers it holds are the compiled ones
    CombatData d;
    CombatReport report;
    if (parse_combat(text, d, report)) {
        ST_EXPECT_EQ(d.keepers.size(), compiled.size());
        for (std::size_t i = 0; i < d.keepers.size() && i < compiled.size(); ++i) {
            ST_EXPECT_STR(keeper_def_diff(d.keepers[i], compiled[i]), "");
        }
        ST_EXPECT_STR(keeper_framework_diff(d.keeper_framework, keeper_framework_defaults()), "");
    }
    // 05:17 Golge Bekcisi in the file (5.7 as the balance pass of 2026-12-01 tuned it: punish windows of 0.2 - 0.25 s;
    // its second iteration put the halberd's and the leap's tells back to the design's 0.55 / 0.45 s - readable for a
    // person, and with 160 health no fast tell is needed; the blows, the leap's 1.0 s, the lunge's and the orbs' tells
    // as designed)
    const KeeperDef& g = compiled[0];
    ST_EXPECT_EQ(g.attacks[0].beats[0].steps, 66);    // the double halberd's tell 0.55 s (the design's)
    ST_EXPECT_EQ(g.attacks[0].beats[1].steps, 14);    // slash 1 0.12 s
    ST_EXPECT_EQ(g.attacks[0].beats[2].steps, 30);    // 0.25 s (design 0.4 s)
    ST_EXPECT_EQ(g.attacks[0].beats[3].steps, 30);    // the rising slash's tell 0.25 s
    ST_EXPECT_EQ(g.attacks[0].beats[4].steps, 14);    // slash 2 0.12 s
    ST_EXPECT_EQ(g.attacks[0].beats[5].steps, 24);    // recovery 0.2 s (design 0.9 s)
    ST_EXPECT_EQ(g.attacks[1].beats[0].steps, 54);    // the leap's tell 0.45 s (the design's)
    ST_EXPECT_EQ(g.attacks[1].beats[1].steps, 120);   // the leap 1.0 s
    ST_EXPECT_EQ(g.attacks[1].beats[3].steps, 24);    // recovery 0.2 s (design 1.1 s)
    ST_EXPECT_EQ(g.attacks[2].beats[0].steps, 84);    // the lunge's tell 0.7 s
    ST_EXPECT_EQ(g.attacks[2].beats[2].steps, 30);    // recovery 0.25 s (design 1.2 s)
    ST_EXPECT(!g.attacks[2].beats[1].parry_fills_poise);   // a parried lunge: 8 poise, not the whole bar
    ST_EXPECT_EQ(g.attacks[3].beats[0].steps, 72);    // the orbs' tell 0.6 s
    ST_EXPECT_EQ(g.attacks[3].phase_from, 1);         // phase 2 (<= 50 %)
    ST_EXPECT_NEAR(g.phases[1].below, 0.5f, 1e-6);
}

ST_TEST(boss_data_loader_reads_every_key) {
    const char* fw_text =
        "{\"about\": \"x\", \"poise_per_hit\": 1.5, \"poise_per_finisher\": 2.5, \"poise_per_wave\": 3.5, "
        "\"poise_per_parry\": 6.5, \"poise_per_parry_lunge\": 8.5, \"poise_drain_delay_steps\": 301, "
        "\"poise_drain_per_s\": 1.75, \"kneel_steps\": 289, \"kneel_damage_mult\": 1.5, \"phase_change_steps\": 145, "
        "\"phase_tell_mult\": 0.8, \"gate_rise_steps\": 61, \"gate_sink_steps\": 91, \"gate_height\": 5.0, "
        "\"gate_width\": 0.5, \"intro_steps\": 91, \"idle_lo_steps\": 31, \"idle_hi_steps\": 73, \"defeat_steps\": 121, "
        "\"turn_steps\": 19, \"approach_distance\": 3.5, \"float_rise_speed\": 2.5, \"fall_speed\": 9.5, \"flash_steps\": 4}";
    json::Diag diag("t");
    KeeperFramework fw = keeper_framework_defaults();
    ST_EXPECT(boss_test::parse_framework_text(fw_text, fw, diag));
    ST_EXPECT(diag.ok());
    ST_EXPECT_EQ(diag.warnings().size(), 0u);
    ST_EXPECT_NEAR(fw.poise_per_hit, 1.5f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_finisher, 2.5f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_wave, 3.5f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_parry, 6.5f, 1e-6);
    ST_EXPECT_NEAR(fw.poise_per_parry_lunge, 8.5f, 1e-6);
    ST_EXPECT_EQ(fw.poise_drain_delay_steps, 301);
    ST_EXPECT_NEAR(fw.poise_drain_per_s, 1.75f, 1e-6);
    ST_EXPECT_EQ(fw.kneel_steps, 289);
    ST_EXPECT_NEAR(fw.kneel_damage_mult, 1.5f, 1e-6);
    ST_EXPECT_EQ(fw.phase_change_steps, 145);
    ST_EXPECT_NEAR(fw.phase_tell_mult, 0.8f, 1e-6);
    ST_EXPECT_EQ(fw.gate_rise_steps, 61);
    ST_EXPECT_EQ(fw.gate_sink_steps, 91);
    ST_EXPECT_NEAR(fw.gate_height, 5.0f, 1e-6);
    ST_EXPECT_NEAR(fw.gate_width, 0.5f, 1e-6);
    ST_EXPECT_EQ(fw.intro_steps, 91);
    ST_EXPECT_EQ(fw.idle_lo_steps, 31);
    ST_EXPECT_EQ(fw.idle_hi_steps, 73);
    ST_EXPECT_EQ(fw.defeat_steps, 121);
    ST_EXPECT_EQ(fw.turn_steps, 19);
    ST_EXPECT_NEAR(fw.approach_distance, 3.5f, 1e-6);
    ST_EXPECT_NEAR(fw.float_rise_speed, 2.5f, 1e-6);
    ST_EXPECT_NEAR(fw.fall_speed, 9.5f, 1e-6);
    ST_EXPECT_EQ(fw.flash_steps, 4);

    const char* keeper_text =
        "[{\"id\": \"golge_bekcisi\", \"idea\": \"saws\", \"chapter\": 3, \"name\": [\"A\", \"B\"], \"health\": 33, "
        "\"poise\": 7, \"height\": 2.5, \"walk_speed\": 0.9, \"hurt\": [[-1, 1, 0, 2], [-0.5, 0.5, 2, 2.5]], "
        "\"phases\": [{\"below\": 1.0}, {\"below\": 0.4, \"tell_mult\": 0.7}], "
        "\"attacks\": [{\"id\": \"x\", \"weight\": 5, \"phase_from\": 0, \"phase_to\": 1, \"range\": [1, 9], "
        "\"cooldown_steps\": 12, \"beats\": ["
        "{\"kind\": \"tell\", \"steps\": 10, \"pose\": \"p\", \"chime\": true, \"shimmer\": true, \"toll\": true}, "
        "{\"kind\": \"active\", \"steps\": 4, \"box\": [0, 1, 0, 1], \"box_to\": [1, 2, 0.5, 1.5], \"damage\": 2, "
        "\"heavy\": true, \"parryable\": false, \"parry_poise\": 3, \"parry_fills_poise\": true, \"lunge\": true, "
        "\"move\": \"lunge\", \"speed\": 5, \"distance\": 4, \"height\": 1, \"spawn\": {\"kind\": \"spanner\", "
        "\"count\": 2, \"speed\": 3, \"fan_deg\": 10, \"offset\": [1, 2], \"aimed\": false, \"spacing\": 0.5}}, "
        "{\"kind\": \"recovery\", \"steps\": 9}]}], "
        "\"float_height\": 2.0, \"copy_delay_steps\": 20, \"copy_behind\": 1.0, \"toll_every_steps\": 100, "
        "\"toll_quicken_milli\": 1100, \"toll_max_milli\": 1300, \"toll_phase\": 1, \"reward_cores\": 2, "
        "\"reward_sparks\": 50}]";
    std::vector<KeeperDef> read;
    json::Diag kd("t");
    ST_EXPECT(boss_test::parse_one(keeper_text, KeeperKind::Keeper, read, kd));
    ST_EXPECT(kd.ok());
    ST_EXPECT_EQ(kd.warnings().size(), 0u);
    ST_EXPECT_EQ(read.size(), 1u);
    if (read.size() != 1u) return;
    const KeeperDef& d = read[0];
    ST_EXPECT(d.idea == KeeperIdea::Saws);
    ST_EXPECT_EQ(d.chapter, 3);
    ST_EXPECT_STR(d.name_tr, "A");
    ST_EXPECT_STR(d.name_en, "B");
    ST_EXPECT_NEAR(d.health, 33.0f, 1e-6);
    ST_EXPECT_NEAR(d.poise, 7.0f, 1e-6);
    ST_EXPECT_NEAR(d.height, 2.5f, 1e-6);
    ST_EXPECT_NEAR(d.walk_speed, 0.9f, 1e-6);
    ST_EXPECT_EQ(d.hurt.size(), 2u);
    ST_EXPECT_NEAR(d.hurt[1].y1, 2.5f, 1e-6);
    ST_EXPECT_EQ(d.phases.size(), 2u);
    ST_EXPECT_NEAR(d.phases[0].tell_mult, -1.0f, 1e-6);   // absent: the framework's rule
    ST_EXPECT_NEAR(d.phases[1].below, 0.4f, 1e-6);
    ST_EXPECT_NEAR(d.phases[1].tell_mult, 0.7f, 1e-6);
    ST_EXPECT_EQ(d.attacks.size(), 1u);
    const AttackDef& a = d.attacks[0];
    ST_EXPECT_STR(a.id, "x");
    ST_EXPECT_EQ(a.weight, 5);
    ST_EXPECT_EQ(a.phase_to, 1);
    ST_EXPECT_NEAR(a.range_lo, 1.0f, 1e-6);
    ST_EXPECT_NEAR(a.range_hi, 9.0f, 1e-6);
    ST_EXPECT_EQ(a.cooldown_steps, 12);
    ST_EXPECT_EQ(a.beats.size(), 3u);
    const AttackBeat& t = a.beats[0];
    ST_EXPECT(t.kind == BeatKind::Tell && t.steps == 10 && t.pose == "p" && t.chime && t.shimmer && t.toll);
    ST_EXPECT(!t.has_box);
    const AttackBeat& b = a.beats[1];
    ST_EXPECT(b.kind == BeatKind::Active && b.steps == 4 && b.has_box);
    ST_EXPECT_NEAR(b.box.x1, 1.0f, 1e-6);
    ST_EXPECT_NEAR(b.box_to.x0, 1.0f, 1e-6);
    ST_EXPECT_NEAR(b.box_to.y1, 1.5f, 1e-6);
    ST_EXPECT_NEAR(b.damage, 2.0f, 1e-6);
    ST_EXPECT(b.heavy && !b.parryable && b.parry_fills_poise && b.lunge);
    ST_EXPECT_NEAR(b.parry_poise, 3.0f, 1e-6);
    ST_EXPECT(b.move == BeatMove::Lunge);
    ST_EXPECT_NEAR(b.speed, 5.0f, 1e-6);
    ST_EXPECT_NEAR(b.distance, 4.0f, 1e-6);
    ST_EXPECT_NEAR(b.height, 1.0f, 1e-6);
    ST_EXPECT(b.spawn.kind == ProjectileKind::Spanner && b.spawn.count == 2 && !b.spawn.aimed);
    ST_EXPECT_NEAR(b.spawn.speed, 3.0f, 1e-6);
    ST_EXPECT_NEAR(b.spawn.fan_deg, 10.0f, 1e-6);
    ST_EXPECT_NEAR(b.spawn.offset.x, 1.0f, 1e-6);
    ST_EXPECT_NEAR(b.spawn.offset.y, 2.0f, 1e-6);
    ST_EXPECT_NEAR(b.spawn.spacing, 0.5f, 1e-6);
    // a beat with no box_to keeps its box still
    ST_EXPECT(!a.beats[2].has_box);
    ST_EXPECT_NEAR(d.float_height, 2.0f, 1e-6);
    ST_EXPECT_EQ(d.copy_delay_steps, 20);
    ST_EXPECT_NEAR(d.copy_behind, 1.0f, 1e-6);
    ST_EXPECT_EQ(d.toll_every_steps, 100);
    ST_EXPECT_EQ(d.toll_quicken_milli, 1100);
    ST_EXPECT_EQ(d.toll_max_milli, 1300);
    ST_EXPECT_EQ(d.toll_phase, 1);
    ST_EXPECT_EQ(d.reward_cores, 2);
    ST_EXPECT_EQ(d.reward_sparks, 50);
    ST_EXPECT(d.kind == KeeperKind::Keeper);
}

ST_TEST(boss_data_loader_refuses_bad_data) {
    const char* attack_ok = "\"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"tell\", \"steps\": 5}]}]";
    std::string base = std::string("\"hurt\": [[-1, 1, 0, 2]], \"phases\": [{\"below\": 1.0}], ") + attack_ok;
    const std::string cases[] = {
        "[{\"id\": \"golge_bekcisi\", \"colour\": 1}]",
        "[{\"id\": \"golge_bekcisi\", \"health\": \"many\"}]",
        "[{\"id\": \"golge_bekcisi\", \"health\": -1}]",
        "[{\"id\": \"golge_bekcisi\", \"chapter\": 2.5}]",
        "[{\"id\": \"golge_bekcisi\", \"idea\": \"thunder\"}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"tell\"}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"tell\", \"steps\": 5, "
        "\"box_to\": [0, 1, 0, 1]}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"wave\", \"steps\": 5}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"tell\", \"steps\": 5, "
        "\"glow\": 1}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"active\", \"steps\": 5, "
        "\"box\": [2, 1, 0, 1]}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"active\", \"steps\": 1, "
        "\"spawn\": {\"kind\": \"orb\", \"count\": 5, \"both_ways\": true}}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"beats\": [{\"kind\": \"active\", \"steps\": 1, "
        "\"spawn\": {\"kind\": \"meteor\", \"count\": 1}}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"attacks\": [{\"id\": \"a\", \"phase_from\": 1, \"phase_to\": 0, \"beats\": "
        "[{\"kind\": \"tell\", \"steps\": 5}]}]}]",
        "[{\"id\": \"golge_bekcisi\", \"phases\": [{\"below\": 0.9}]}]",
        "[{\"id\": \"golge_bekcisi\", \"phases\": [{\"below\": 1.0}, {\"below\": 0.5}, {\"below\": 0.6}]}]",
        "[{\"id\": \"golge_bekcisi\", \"toll_phase\": 3}]",
        "[{\"id\": \"golge_bekcisi\"}, {\"id\": \"golge_bekcisi\"}]",
        "[{\"id\": \"Golge\"}]",
        "[{\"health\": 3}]",
        "{\"id\": \"golge_bekcisi\"}",
        "[{\"id\": \"new_keeper\", " + base.substr(0, base.find(", \"attacks\"")) + "}]",
    };
    for (const std::string& c : cases) {
        std::vector<KeeperDef> read;
        json::Diag diag("t");
        const bool ok = boss_test::parse_one(c.c_str(), KeeperKind::Keeper, read, diag);
        ST_EXPECT(!ok);
        ST_EXPECT(!diag.ok());
        if (ok || diag.ok()) std::fprintf(stderr, "    accepted: %s\n", c.c_str());
    }
    // the framework: unknown key, not a whole number, out of range, idle_lo > idle_hi
    const char* fw_cases[] = {
        "{\"poise_per_hit\": 1, \"colour\": 2}",
        "{\"kneel_steps\": 288.5}",
        "{\"kneel_damage_mult\": -1}",
        "{\"idle_lo_steps\": 80, \"idle_hi_steps\": 40}",
        "[1, 2]",
    };
    for (const char* c : fw_cases) {
        KeeperFramework fw = keeper_framework_defaults();
        json::Diag diag("t");
        ST_EXPECT(!boss_test::parse_framework_text(c, fw, diag));
        ST_EXPECT_STR(keeper_framework_diff(fw, keeper_framework_defaults()), "");   // nothing applied
    }
    // a refused keeper refuses the whole file (st_combat's loader): the defaults stay
    CombatData d = combat_defaults();
    CombatReport report;
    ST_EXPECT(!parse_combat("{\"version\": 1, \"keepers\": [{\"id\": \"golge_bekcisi\", \"colour\": 1}]}", d, report));
    ST_EXPECT(boss_test::any_contains(report.errors, "colour"));
    ST_EXPECT_EQ(d.keepers.size(), 10u);
}

ST_TEST(boss_data_missing_keeper_key_warns_and_keeps_the_compiled_value) {
    // a file keeper without "float_height": the compiled Kizil Ruzgar's 3.5 stays, with a warning
    const std::vector<KeeperDef> compiled = keeper_defaults();
    const KeeperDef& ii = compiled[1];
    std::vector<KeeperDef> read;
    json::Diag diag("t");
    ST_EXPECT(boss_test::parse_one("[{\"id\": \"kizil_ruzgar\", \"health\": 30}]", KeeperKind::Keeper, read, diag));
    ST_EXPECT(diag.ok());
    ST_EXPECT(boss_test::any_contains(diag.warnings(), "kizil_ruzgar.float_height is missing"));
    ST_EXPECT_EQ(read.size(), 1u);
    if (read.size() != 1u) return;
    ST_EXPECT_NEAR(read[0].health, 30.0f, 1e-6);
    ST_EXPECT_NEAR(read[0].float_height, ii.float_height, 1e-6);
    ST_EXPECT_EQ(read[0].attacks.size(), ii.attacks.size());
}

// =============================================================================================
// 05:17 Golge Bekcisi exactly as 5.7 gives it
// =============================================================================================

ST_TEST(boss_5_7_golge_double_halberd_timing_and_boxes) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 0));   // the double halberd
    duel.her = Vec2{18.0f, 0.0f};                // 2 m in front of it (it stands at 20, facing her)
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    const AttackDef& a = duel.d.attacks[0];
    // the expected timeline (steps from the tell's first step): its six beats as the data gives them (tell 66 - the
    // design's 0.55 s again since the balance pass's second iteration -, slash 14, pause 30, tell 30, slash 14, recovery
    // 24 since the balance pass), then Idle
    std::int32_t lengths[6] = {};
    std::int32_t total = 0;
    for (std::size_t i = 0; i < 6 && i < a.beats.size(); ++i) {
        lengths[i] = a.beats[i].steps;
        total += lengths[i];
    }
    ST_EXPECT_EQ(total, 178);
    std::int32_t at = 0;
    Box2 slash[2] = {};
    bool seen[2] = {false, false};
    for (std::int32_t beat = 0; beat < 6; ++beat) {
        for (std::int32_t s = 1; s <= lengths[beat]; ++s) {
            duel.tick();
            ++at;
            ST_EXPECT_EQ(duel.k.beat, beat);
            ST_EXPECT_EQ(duel.k.beat_steps, s);
            ST_EXPECT_NEAR(duel.k.feet.x, 20.0f, 1e-5);   // it plants its feet for the halberd
            const bool active = beat == 1 || beat == 4;
            const AttackBox* box = duel.own_box();
            ST_EXPECT_EQ(box != nullptr, active);
            if (s == 1 && (beat == 0 || beat == 3)) ST_EXPECT(duel.saw(CombatEventKind::KeeperTell));
            if (s == 1 && active) ST_EXPECT(duel.saw(CombatEventKind::KeeperActive));
            if (box == nullptr) continue;
            const AttackBeat& b = a.beats[static_cast<std::size_t>(beat)];
            const float progress = static_cast<float>(s - 1) / static_cast<float>(lengths[beat] - 1);
            ST_EXPECT(boss_test::box_near(box->box, boss_test::expected_box(b, progress, duel.k.feet, -1), 1e-4f));
            ST_EXPECT(box->hit.parryable);                   // both parryable
            ST_EXPECT_NEAR(box->hit.damage, 1.0f, 1e-6);
            ST_EXPECT(!box->hit.heavy);
            ST_EXPECT(box->hit.source == HitSource::FoeAttack);
            ST_EXPECT(box->hit.dir.x < 0.0f);                // toward her
            const std::size_t i = beat == 1 ? 0u : 1u;
            slash[i] = seen[i] ? boss_test::box_union(slash[i], box->box) : box->box;
            seen[i] = true;
        }
    }
    ST_EXPECT_EQ(at, total);
    duel.tick();
    ST_EXPECT(duel.k.stage == KeeperStage::Idle);
    // the weapon's path covers the design's boxes and, since the balance designer's chapter check (2026-12-02:
    // a player pressed against its body, or riding it with the pogo, was never reached), its own body and the air over
    // its head: slash 1 -0.6..3.6 ahead (0.5 before) x 0..2.2 up, slash 2 (rising) -0.6..3.4 (0.3) x 0.5..6.2 (3.5)
    float x0 = 0.0f;
    float x1 = 0.0f;
    boss_test::frame_x(slash[0], Vec2{20.0f, 0.0f}, -1, x0, x1);
    ST_EXPECT_NEAR(x0, -0.6f, 1e-4);
    ST_EXPECT_NEAR(x1, 3.6f, 1e-4);
    ST_EXPECT_NEAR(slash[0].lo.y, 0.0f, 1e-4);
    ST_EXPECT_NEAR(slash[0].hi.y, 2.2f, 1e-4);
    boss_test::frame_x(slash[1], Vec2{20.0f, 0.0f}, -1, x0, x1);
    ST_EXPECT_NEAR(x0, -0.6f, 1e-4);
    ST_EXPECT_NEAR(x1, 3.4f, 1e-4);
    ST_EXPECT_NEAR(slash[1].lo.y, 0.5f, 1e-4);
    ST_EXPECT_NEAR(slash[1].hi.y, 6.2f, 1e-4);
    // the second slash rises: its box ends higher than it began
    ST_EXPECT(a.beats[4].box_to.y1 > a.beats[4].box.y1);
}

ST_TEST(boss_5_7_golge_dash_through_the_first_parry_the_second) {
    // she dashes behind it during slash 1's tell: slash 1 cuts the air in front; the rising slash's tell turns it to
    // her (she is met), and a parry of it gives the framework's parry poise (3) and ends the attack in its recovery
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 0));
    duel.her = Vec2{18.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    for (std::int32_t s = 0; s < 40; ++s) duel.tick();
    duel.her = Vec2{22.5f, 0.0f};   // behind it now
    bool slash1_met_her = false;
    while (duel.k.beat < 3) {
        duel.tick();
        const AttackBox* b = duel.own_box();
        if (b != nullptr && boxes_overlap(b->box, duel.her_hurt())) slash1_met_her = true;
    }
    ST_EXPECT(!slash1_met_her);
    ST_EXPECT_EQ(duel.k.facing, 1);   // the rising slash's tell turned it toward her
    while (duel.own_box() == nullptr) duel.tick();
    ST_EXPECT(boxes_overlap(duel.own_box()->box, duel.her_hurt()));
    const AttackBox met = *duel.own_box();
    const HitResult r = duel.parry(met);
    ST_EXPECT(r.outcome == HitOutcome::Parried);
    ST_EXPECT_NEAR(r.poise, duel.fw.poise_per_parry, 1e-5);   // a parry: +3 (the second balance iteration; 4 before)
    ST_EXPECT_NEAR(duel.k.poise, duel.fw.poise_per_parry, 1e-5);
    ST_EXPECT_EQ(duel.k.beat, 5);                  // straight into its recovery
    ST_EXPECT_EQ(duel.k.beat_steps, 0);
    duel.tick();
    ST_EXPECT(duel.own_box() == nullptr);
    ST_EXPECT_EQ(duel.k.beat, 5);
    // a box that is not the one it holds now is no parry
    const HitResult stale = duel.parry(met);
    ST_EXPECT(stale.outcome == HitOutcome::None);
}

ST_TEST(boss_5_7_golge_leap_and_crack) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 1));   // the leap and crack
    duel.her = Vec2{15.0f, 0.0f};                // 5 m away
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    const float kx = duel.k.feet.x;
    // the tell: 54 steps (the design's 0.45 s; the balance pass's second iteration put it back from 42), it stays, no
    // box
    const std::int32_t leap_tell = duel.d.attacks[0].beats[0].steps;
    ST_EXPECT_EQ(leap_tell, 54);
    for (std::int32_t s = 0; s < leap_tell; ++s) {
        duel.tick();
        ST_EXPECT(duel.own_box() == nullptr);
        ST_EXPECT_NEAR(duel.k.feet.x, kx, 1e-5);
    }
    ST_EXPECT_NEAR(duel.k.target.x, 15.0f, 1e-5);   // where she was at the tell's start
    duel.her = Vec2{9.0f, 0.0f};                     // she runs: it still leaps to where she was
    float top = 0.0f;
    for (std::int32_t s = 1; s <= 120; ++s) {
        duel.tick();
        ST_EXPECT_EQ(duel.k.beat, 1);
        ST_EXPECT(duel.out.box_count == 0);          // nothing hurts in the air
        top = max_of(top, duel.k.lift);
    }
    ST_EXPECT_NEAR(top, 5.5f, 1e-3);                 // the leap's arc (5.5 m since the balance pass: out of reach sooner)
    ST_EXPECT_NEAR(duel.k.feet.x, 15.0f, 1e-4);
    ST_EXPECT_NEAR(duel.k.lift, 0.0f, 1e-5);
    // the landing: 6 steps, 1.6 m around, 2 damage (heavy), not parryable; two shock waves both ways on its first step.
    // 2.2 m up since the balance designer's chapter check (2026-12-02; 1.2 before: a player jumping in place at its feet
    // was always over it)
    for (std::int32_t s = 1; s <= 6; ++s) {
        duel.tick();
        const AttackBox* b = duel.own_box();
        ST_EXPECT(b != nullptr);
        if (b == nullptr) continue;
        ST_EXPECT(boss_test::box_near(b->box, make_box(13.4f, 0.0f, 16.6f, 2.2f), 1e-4f));
        ST_EXPECT(b->hit.heavy);
        ST_EXPECT_NEAR(b->hit.damage, 2.0f, 1e-6);
        ST_EXPECT(!b->hit.parryable);
        if (s == 1) {
            ST_EXPECT_EQ(duel.out.spawn_count, 2);
            const ProjectileTuning& w = duel.pt.kinds[static_cast<std::size_t>(ProjectileKind::ShockWave)];
            float vx_sum = 0.0f;
            for (std::int32_t i = 0; i < duel.out.spawn_count && i < 2; ++i) {
                const ProjectileSpawn& p = duel.out.spawns[static_cast<std::size_t>(i)];
                ST_EXPECT(p.kind == ProjectileKind::ShockWave);
                ST_EXPECT(p.source_kind == TargetKind::Keeper);
                ST_EXPECT_NEAR(p.pos.x, 15.0f, 1e-4);
                ST_EXPECT_NEAR(p.pos.y, w.half.y, 1e-5);   // on the floor: 0.7 m high
                ST_EXPECT_NEAR(std::fabs(p.vel.x), 7.0f, 1e-5);
                ST_EXPECT_NEAR(p.vel.y, 0.0f, 1e-6);
                vx_sum += p.vel.x;
            }
            ST_EXPECT_NEAR(vx_sum, 0.0f, 1e-5);           // one each way
        } else {
            ST_EXPECT_EQ(duel.out.spawn_count, 0);
        }
    }
    for (std::int32_t s = 1; s <= duel.d.attacks[0].beats[3].steps; ++s) {   // its recovery (0.2 s)
        duel.tick();
        ST_EXPECT_EQ(duel.k.beat, 3);
        ST_EXPECT(duel.out.box_count == 0);
    }
    duel.tick();
    ST_EXPECT(duel.k.stage == KeeperStage::Idle);
}

ST_TEST(boss_5_7_golge_lunge_to_the_wall_or_10_m) {
    const std::vector<KeeperDef> v = keeper_defaults();
    const KeeperDef& g = v[0];
    // the lunge's tell is its longest (the clock-head spins and brightens)
    for (std::size_t a = 0; a < g.attacks.size(); ++a) {
        for (const AttackBeat& b : g.attacks[a].beats) {
            if (b.kind == BeatKind::Tell && a != 2) ST_EXPECT(b.steps < g.attacks[2].beats[0].steps);
        }
    }
    {
        Duel duel(boss_test::one_attack(g, 2), 0.0f, 30.0f, 25.0f);
        duel.her = Vec2{18.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        const float start = duel.k.feet.x;
        for (std::int32_t s = 0; s < 84; ++s) {
            duel.tick();
            ST_EXPECT(duel.own_box() == nullptr);
        }
        std::int32_t active = 0;
        float last_x = start;
        for (std::int32_t s = 0; s < 200; ++s) {
            duel.tick();
            if (duel.k.beat != 1) break;
            ++active;
            const AttackBox* b = duel.own_box();
            ST_EXPECT(b != nullptr);
            if (b != nullptr) {
                // the box rides with it, 0..1.8 m ahead
                ST_EXPECT(boss_test::box_near(b->box, facing_box_world(make_facing_box(0.0f, 1.8f, 0.2f, 2.6f), duel.k.feet, -1), 1e-4f));
                ST_EXPECT(b->hit.parryable);
            }
            ST_EXPECT_NEAR(last_x - duel.k.feet.x, 15.0f / 120.0f, 1e-4);   // 15 m/s
            last_x = duel.k.feet.x;
        }
        ST_EXPECT_EQ(active, 80);                                   // 10 m at 15 m/s
        ST_EXPECT_NEAR(start - duel.k.feet.x, 10.0f, 1e-3);
        ST_EXPECT_EQ(duel.k.beat, 2);                               // the recovery: 0.25 s (design 1.2 s)
        for (std::int32_t s = 1; s < duel.d.attacks[0].beats[2].steps; ++s) duel.tick();
        ST_EXPECT_EQ(duel.k.beat, 2);
        duel.tick();
        ST_EXPECT(duel.k.stage == KeeperStage::Idle);
    }
    {
        // near the wall it stops there and the beat ends early
        Duel duel(boss_test::one_attack(g, 2), 0.0f, 30.0f, 8.0f);
        duel.her = Vec2{3.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        const float start = duel.k.feet.x;
        for (std::int32_t s = 0; s < 84; ++s) duel.tick();
        std::int32_t active = 0;
        for (std::int32_t s = 0; s < 100; ++s) {
            duel.tick();
            if (duel.k.beat != 1) break;
            ++active;
        }
        const float wall = 0.2f + 0.7f;   // the gate's inner face plus its half width
        ST_EXPECT_NEAR(duel.k.feet.x, wall, 1e-4);
        ST_EXPECT(active < 80);
        ST_EXPECT_EQ(active, static_cast<std::int32_t>(std::ceil((start - wall) / (15.0f / 120.0f) - 1.0e-3f)));
        ST_EXPECT_EQ(duel.k.beat, 2);
    }
}

ST_TEST(boss_5_7_golge_parried_lunge_gives_8_of_10) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 2), 0.0f, 30.0f, 25.0f);
    duel.her = Vec2{18.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    for (std::int32_t s = 0; s < 84 + 5; ++s) duel.tick();
    const AttackBox* b = duel.own_box();
    ST_EXPECT(b != nullptr);
    if (b == nullptr) return;
    ST_EXPECT_NEAR(duel.k.poise, 0.0f, 1e-6);
    const HitResult r = duel.parry(*b);
    ST_EXPECT(r.outcome == HitOutcome::Parried);
    // the balance pass of 2026-12-01: a parried lunge gives a large poise (8 of its 10), not the whole bar; the attack
    // ends in its recovery, and hits take it the rest of the way (a kneel needs a parry plus hits)
    ST_EXPECT(!r.staggered);
    ST_EXPECT_NEAR(r.poise, 8.0f, 1e-5);
    ST_EXPECT_NEAR(duel.k.poise, 8.0f, 1e-5);
    ST_EXPECT(duel.k.stage == KeeperStage::Attacking);
    ST_EXPECT_EQ(duel.k.beat, 2);                              // its recovery
    std::int32_t hits = 0;
    while (duel.k.stage != KeeperStage::Kneeling && hits < 40) {
        duel.hit(0.1f);
        ++hits;
    }
    ST_EXPECT_EQ(hits, 20);   // 20 hits of 0.1 fill the last 2 (the second balance iteration; 8 of 0.25 before)
    ST_EXPECT(duel.saw(CombatEventKind::KeeperKneel));
    ST_EXPECT_NEAR(duel.k.poise, 0.0f, 1e-6);                  // the bar empties
    duel.tick();
    ST_EXPECT(duel.out.box_count == 0);
    // the North's guardian's lunge does not fill it: a parried lunge gives 8
    Duel north(boss_test::one_attack(v[9], 1), 0.0f, 30.0f, 25.0f);
    north.her = Vec2{18.0f, 0.0f};
    north.begin();
    ST_EXPECT(north.to_stage(KeeperStage::Attacking) > 0);
    while (north.own_box() == nullptr) north.tick();
    const HitResult rn = north.parry(*north.own_box());
    ST_EXPECT(rn.outcome == HitOutcome::Parried);
    ST_EXPECT(!rn.staggered);
    ST_EXPECT_NEAR(rn.poise, 8.0f, 1e-5);
    ST_EXPECT_EQ(north.k.beat, 2);   // its recovery
}

ST_TEST(boss_5_7_parry_poise_takes_the_heavy_hammer) {
    // Agir Cekic Carki: poise damage +45 % (8.3), parries too
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 0));
    duel.her = Vec2{18.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    while (duel.own_box() == nullptr) duel.tick();
    const HitResult r = duel.parry(*duel.own_box(), 1.45f);
    ST_EXPECT_NEAR(r.poise, duel.fw.poise_per_parry * 1.45f, 1e-4);
    HitInfo h;
    h.source = HitSource::Strike;
    h.damage = 1.0f;
    h.poise_mult = 1.45f;
    const HitResult hr = keeper_take_hit(duel.k, duel.d, duel.fw, h, duel.events, duel.step);
    ST_EXPECT_NEAR(hr.poise, duel.fw.poise_per_hit * 1.45f, 1e-5);
}

ST_TEST(boss_5_7_golge_orbs_in_phase_2) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(boss_test::at_design_health(v[0]), 3));   // the shadow orbs only
    duel.her = Vec2{14.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    // phase 1: never
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking, 900) < 0);
    // half its health gone: the phase change, then the orbs
    const HitResult r = duel.hit(10.0f);
    ST_EXPECT(r.outcome == HitOutcome::Hit);
    ST_EXPECT(duel.k.stage == KeeperStage::PhaseChange);
    ST_EXPECT_EQ(duel.k.phase, 1);
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking, 600) > 0);
    // the tell: 0.6 s (as written: phase 2 is where the orbs join; it quickens the halberd's, not theirs); it rises 2 m;
    // the bell tolls (a beat's toll, no quickening)
    const std::int32_t tell = keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0);
    ST_EXPECT_EQ(tell, 72);
    duel.tick();
    const CombatEvent* toll = duel.find(CombatEventKind::KeeperToll);
    ST_EXPECT(toll != nullptr && !toll->flag && toll->value == 1000);
    for (std::int32_t s = 1; s < tell; ++s) duel.tick();
    ST_EXPECT_NEAR(duel.k.lift, 2.0f, 1e-4);
    ST_EXPECT_NEAR(duel.k.feet.y, 2.0f, 1e-4);
    duel.tick();   // the volley
    ST_EXPECT_EQ(duel.k.beat, 1);
    ST_EXPECT_EQ(duel.out.spawn_count, 3);
    const Vec2 origin{duel.k.feet.x + static_cast<float>(duel.k.facing) * 0.8f, duel.k.feet.y + 3.0f};
    const Vec2 her_centre{duel.her.x, duel.her.y + 0.5f * duel.her_height};
    const Vec2 aim = normalized(her_centre - origin);
    float angles[3] = {0.0f, 0.0f, 0.0f};
    for (std::int32_t i = 0; i < duel.out.spawn_count && i < 3; ++i) {
        const ProjectileSpawn& p = duel.out.spawns[static_cast<std::size_t>(i)];
        ST_EXPECT(p.kind == ProjectileKind::Orb);
        ST_EXPECT_NEAR(p.pos.x, origin.x, 1e-4);
        ST_EXPECT_NEAR(p.pos.y, origin.y, 1e-4);
        ST_EXPECT_NEAR(length(p.vel), 5.0f, 1e-4);
        angles[i] = wrap_deg(deg_from_dir(p.vel) - deg_from_dir(aim));
    }
    ST_EXPECT_NEAR(angles[0], -20.0f, 1e-3);   // a 40 deg fan about her
    ST_EXPECT_NEAR(angles[1], 0.0f, 1e-3);
    ST_EXPECT_NEAR(angles[2], 20.0f, 1e-3);
    // the recovery: it sinks back to its floor (0.2 s since the balance pass)
    for (std::int32_t s = 0; s < duel.d.attacks[0].beats[2].steps; ++s) duel.tick();
    ST_EXPECT_EQ(duel.k.beat, 2);
    ST_EXPECT_NEAR(duel.k.lift, 0.0f, 1e-5);
}

ST_TEST(boss_5_7_orbs_struck_back_hit_for_3_and_2_poise) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::at_design_health(v[0]));
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    // a reflected orb carries its kind's numbers back (st_foes projectile_reflect: reflected_damage / _poise)
    const ProjectileTuning& orb = duel.pt.kinds[static_cast<std::size_t>(ProjectileKind::Orb)];
    ST_EXPECT_NEAR(orb.reflected_damage, 3.0f, 1e-6);
    ST_EXPECT_NEAR(orb.reflected_poise, 2.0f, 1e-6);
    HitInfo h;
    h.source = HitSource::Reflected;
    h.from = Faction::Lale;
    h.damage = orb.reflected_damage;
    h.poise = orb.reflected_poise;
    const HitResult r = keeper_take_hit(duel.k, duel.d, duel.fw, h, duel.events, duel.step);
    ST_EXPECT(r.outcome == HitOutcome::Hit);
    ST_EXPECT_NEAR(r.damage, 3.0f, 1e-5);
    ST_EXPECT_NEAR(r.poise, 2.0f, 1e-5);
    ST_EXPECT_NEAR(duel.k.health, 17.0f, 1e-5);
    ST_EXPECT_NEAR(duel.k.poise, 2.0f, 1e-5);
    // a sent-back spanner (IV) the same way: 3 and 2 (the orb's poise since the second balance iteration; 3 before -
    // reflected spanners knelt Cark Ustasi, 41 % of the play check's damage in kneels)
    const ProjectileTuning& spanner = duel.pt.kinds[static_cast<std::size_t>(ProjectileKind::Spanner)];
    h.damage = spanner.reflected_damage;
    h.poise = spanner.reflected_poise;
    const HitResult rs = keeper_take_hit(duel.k, duel.d, duel.fw, h, duel.events, duel.step);
    ST_EXPECT_NEAR(rs.poise, 2.0f, 1e-5);
    ST_EXPECT_NEAR(duel.k.health, 14.0f, 1e-5);
}

// =============================================================================================
// The framework: poise, the kneel, phases, the gates, no damage from its body
// =============================================================================================

ST_TEST(boss_5_7_poise_by_source) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(v[4]);   // V: poise 18, so nothing kneels here
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    // the second balance iteration: a hit 0.1, a finisher or the wave 0.2 (0.25 / 0.5 / 0.5 before)
    ST_EXPECT_NEAR(duel.hit(0.1f).poise, 0.1f, 1e-6);                                 // a hit: 0.1
    ST_EXPECT_NEAR(duel.hit(0.1f, HitSource::Strike, true).poise, 0.2f, 1e-6);        // a finisher: 0.2
    ST_EXPECT_NEAR(duel.hit(0.1f, HitSource::Wave).poise, 0.2f, 1e-6);                // the wave: 0.2
    HitInfo shell;
    shell.source = HitSource::Shell;
    shell.from = Faction::Lokum;
    shell.damage = 2.0f;
    shell.poise = 4.0f;                                                               // Lokum's shell: its level's
    ST_EXPECT_NEAR(keeper_take_hit(duel.k, duel.d, duel.fw, shell, duel.events, duel.step).poise, 4.0f, 1e-6);
    HitInfo ring;
    ring.source = HitSource::LampRing;
    ST_EXPECT(keeper_take_hit(duel.k, duel.d, duel.fw, ring, duel.events, duel.step).outcome == HitOutcome::None);
    ST_EXPECT_NEAR(duel.k.poise, 4.5f, 1e-5);
}

ST_TEST(boss_5_7_full_poise_kneels_288_steps) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(v[0]);
    duel.her = Vec2{12.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    // a hit gives 0.1 (the balance pass's second iteration; 0.25 before): 99 hits leave it at 9.9, the hundredth fills
    // the bar of 10 - a kneel is the reward of parries, hits alone take a hundred of them
    for (std::int32_t i = 0; i < 99; ++i) {
        const HitResult r = duel.hit(0.1f);
        ST_EXPECT(!r.staggered);
    }
    ST_EXPECT_NEAR(duel.k.poise, 9.9f, 1e-4);
    const HitResult r = duel.hit(0.1f);
    ST_EXPECT(r.staggered);
    ST_EXPECT(duel.saw(CombatEventKind::KeeperKneel));
    ST_EXPECT(duel.k.stage == KeeperStage::Kneeling);
    ST_EXPECT_NEAR(duel.k.poise, 0.0f, 1e-6);  // the bar empties
    std::int32_t kneeling_steps = 1;           // the step of the hit
    bool rose = false;
    for (std::int32_t s = 1; s <= 400 && !rose; ++s) {
        // x1.25 damage and no poise while it kneels, and it never attacks
        if (s == 100) {
            const float before = duel.k.health;
            const HitResult k = duel.hit(2.0f);
            ST_EXPECT_NEAR(before - duel.k.health, 2.5f, 1e-5);
            ST_EXPECT_NEAR(k.poise, 0.0f, 1e-6);
        }
        duel.tick();
        ST_EXPECT(duel.out.box_count == 0 && duel.out.spawn_count == 0);
        if (duel.saw(CombatEventKind::KeeperRose)) {
            rose = true;
            ST_EXPECT(duel.k.stage == KeeperStage::Idle);
        } else {
            ST_EXPECT(duel.k.stage == KeeperStage::Kneeling);
            ++kneeling_steps;
        }
    }
    ST_EXPECT(rose);
    ST_EXPECT_EQ(kneeling_steps, 288);         // 2.4 s
    ST_EXPECT_NEAR(duel.k.poise, 0.0f, 1e-6);
    // finishers kneel it as well, twice a hit's poise each (0.2): fifty of them, and one more where the float sum of
    // fifty 0.2s falls short of 10
    Duel again(v[0]);
    again.begin();
    ST_EXPECT(again.to_stage(KeeperStage::Idle) > 0);
    std::int32_t want = 0;
    for (float sum = 0.0f; sum < again.d.poise; sum += again.fw.poise_per_finisher) ++want;
    ST_EXPECT(want == 50 || want == 51);
    for (std::int32_t i = 0; i + 1 < want; ++i) ST_EXPECT(!again.hit(0.1f, HitSource::Strike, true).staggered);
    ST_EXPECT(again.hit(0.1f, HitSource::Strike, true).staggered);
}

ST_TEST(boss_5_7_poise_drains_after_2_s) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 0));
    duel.her = Vec2{29.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    for (std::int32_t i = 0; i < 10; ++i) duel.hit(0.05f);   // 10 hits: 1 poise (0.1 each; the second iteration)
    ST_EXPECT_NEAR(duel.k.poise, 1.0f, 1e-6);
    for (std::int32_t s = 0; s < 240; ++s) duel.tick();
    ST_EXPECT_NEAR(duel.k.poise, 1.0f, 1e-6);           // 2 s without poise damage (the balance pass; design 2.5 s) ...
    duel.tick();
    ST_EXPECT_NEAR(duel.k.poise, 1.0f - 1.5f / 120.0f, 1e-5);   // ... then 1.5 a second
    for (std::int32_t s = 0; s < 79; ++s) duel.tick();
    ST_EXPECT(duel.k.poise < 1e-4f);
    ST_EXPECT(duel.k.poise >= 0.0f);
    // a new hit restarts the wait
    duel.hit(0.05f);
    for (std::int32_t s = 0; s < 240; ++s) duel.tick();
    ST_EXPECT_NEAR(duel.k.poise, 0.1f, 1e-6);
}

ST_TEST(boss_5_7_phase_change_is_invulnerable) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::at_design_health(v[0]));
    duel.her = Vec2{12.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    ST_EXPECT_EQ(keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0), 66);   // the halberd's tell, the design's 0.55 s
    const HitResult r = duel.hit(10.0f);   // to 50 %
    ST_EXPECT(r.outcome == HitOutcome::Hit);
    const CombatEvent* e = duel.find(CombatEventKind::KeeperPhase);
    ST_EXPECT(e != nullptr && e->value == 1);
    ST_EXPECT(duel.k.stage == KeeperStage::PhaseChange);
    std::int32_t changing = 1;
    for (std::int32_t s = 0; s < 300; ++s) {
        const HitResult h = duel.hit(1.0f);
        if (duel.k.stage == KeeperStage::PhaseChange) {
            ST_EXPECT(h.outcome == HitOutcome::Immune);
            ST_EXPECT_NEAR(duel.k.health, 10.0f, 1e-5);
            std::array<Box2, combat_max_hurt_boxes> hurt = {};
            ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 2);   // there to bounce off
        }
        duel.tick();
        ST_EXPECT(duel.out.box_count == 0 || duel.k.stage != KeeperStage::PhaseChange);
        if (duel.k.stage != KeeperStage::PhaseChange) break;
        ++changing;
    }
    ST_EXPECT_EQ(changing, 144);   // 1.2 s
    ST_EXPECT(duel.k.stage == KeeperStage::Idle);
    ST_EXPECT_EQ(keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0), 56);   // faster tells: 66 x 0.85
    ST_EXPECT_EQ(keeper_beat_length(duel.k, duel.d, duel.fw, 0, 1), 14);   // the blows themselves keep their length
}

ST_TEST(boss_5_7_a_threshold_crossed_while_it_kneels_waits) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::at_design_health(v[0]));
    duel.her = Vec2{12.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    for (std::int32_t i = 0; i < 100; ++i) duel.hit(0.05f);   // health 15, poise full (100 hits of 0.1)
    ST_EXPECT(duel.k.stage == KeeperStage::Kneeling);
    for (std::int32_t s = 0; s < 10; ++s) duel.tick();
    duel.hit(6.0f);                                           // x1.25 = 7.5: health 7.5, below 50 %
    ST_EXPECT(duel.k.stage == KeeperStage::Kneeling);         // the kneel is hers to use
    ST_EXPECT_EQ(duel.k.phase, 0);
    ST_EXPECT_EQ(duel.k.phase_pending, 1);
    bool changed = false;
    for (std::int32_t s = 0; s < 300 && !changed; ++s) {
        duel.tick();
        if (duel.saw(CombatEventKind::KeeperPhase)) {
            changed = true;
            ST_EXPECT(duel.saw(CombatEventKind::KeeperRose));
            ST_EXPECT(duel.k.stage == KeeperStage::PhaseChange);
            ST_EXPECT_EQ(duel.k.phase, 1);
        }
    }
    ST_EXPECT(changed);
}

ST_TEST(boss_5_7_gates_rise_and_sink) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::at_design_health(v[0]));
    duel.begin(3);
    bool began = false;
    bool rising = false;
    for (std::int32_t i = 0; i < duel.begin_events.count; ++i) {
        const CombatEvent& e = duel.begin_events.items[static_cast<std::size_t>(i)];
        if (e.kind == CombatEventKind::KeeperBegan && e.value == 0) began = true;
        if (e.kind == CombatEventKind::GatesRising) rising = true;
    }
    ST_EXPECT(began && rising);
    ST_EXPECT(keeper_fight_on(duel.k));
    std::array<GateView, 2> g = {};
    keeper_gates(duel.k, duel.fw, duel.arena, g);
    // real geometry at once: a wall at each end, the gate's full height, while the mesh rises
    ST_EXPECT(g[0].solid && g[1].solid);
    ST_EXPECT_NEAR(g[0].x, 0.0f, 1e-6);
    ST_EXPECT_NEAR(g[1].x, 30.0f, 1e-6);
    ST_EXPECT_NEAR(g[0].height, 4.5f, 1e-6);
    ST_EXPECT_NEAR(g[0].shown, 0.0f, 1e-6);
    duel.tick();
    ST_EXPECT(duel.out.gates_changed);   // the loop adds the walls
    duel.tick();
    ST_EXPECT(!duel.out.gates_changed);
    for (std::int32_t s = 2; s < 60; ++s) duel.tick();
    keeper_gates(duel.k, duel.fw, duel.arena, g);
    ST_EXPECT_NEAR(g[0].shown, 1.0f, 1e-6);   // risen in 0.5 s
    // it gathers for the intro: untouchable, nothing to hit
    ST_EXPECT(duel.k.stage == KeeperStage::Intro);
    ST_EXPECT(duel.hit(5.0f).outcome == HitOutcome::Immune);
    std::array<Box2, combat_max_hurt_boxes> hurt = {};
    ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 0);
    for (std::int32_t s = 60; s < 149; ++s) {
        duel.tick();
        ST_EXPECT(duel.k.stage == KeeperStage::Intro);
    }
    duel.tick();
    ST_EXPECT(duel.k.stage == KeeperStage::Idle);   // after 60 + 90 steps
    ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 2);
    // broken: it breaks into light for 1 s, then the gates sink
    const HitResult r = duel.hit(100.0f);
    ST_EXPECT(r.outcome == HitOutcome::Killed);
    const CombatEvent* e = duel.find(CombatEventKind::KeeperDefeated);
    ST_EXPECT(e != nullptr && e->value == 0);
    ST_EXPECT(keeper_defeated(duel.k) && !keeper_fight_on(duel.k));
    ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 0);
    for (std::int32_t s = 1; s < 120; ++s) {
        duel.tick();
        ST_EXPECT(duel.k.stage == KeeperStage::Defeated);
        ST_EXPECT(!duel.out.gates_changed);
        ST_EXPECT(duel.out.box_count == 0);
    }
    duel.tick();
    ST_EXPECT(duel.k.stage == KeeperStage::Done);
    ST_EXPECT(duel.out.gates_changed);   // the loop takes the walls away
    ST_EXPECT(duel.saw(CombatEventKind::GatesSinking));
    keeper_gates(duel.k, duel.fw, duel.arena, g);
    ST_EXPECT(!g[0].solid && !g[1].solid);
    for (std::int32_t s = 0; s < 90; ++s) duel.tick();
    keeper_gates(duel.k, duel.fw, duel.arena, g);
    ST_EXPECT_NEAR(g[0].shown, 0.0f, 1e-6);   // sunk in 0.75 s
    KeeperView view;
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT(!view.shown);
    // the reward is the data's: a core and 40 sparks (the world grants them on KeeperDefeated)
    ST_EXPECT_EQ(duel.d.reward_cores, 1);
    ST_EXPECT_EQ(duel.d.reward_sparks, 40);
}

ST_TEST(boss_5_1_her_light_out_starts_the_fight_over) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::at_design_health(v[0]));
    duel.her = Vec2{16.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    duel.hit(10.0f);   // a phase change on the way
    // her light goes out: it waits (no blow, no new attack)
    duel.light_out = true;
    for (std::int32_t s = 0; s < 400; ++s) {
        duel.tick();
        ST_EXPECT(duel.out.box_count == 0 && duel.out.spawn_count == 0);
        ST_EXPECT(duel.k.stage != KeeperStage::Attacking);
    }
    duel.events.clear();
    keeper_reset(duel.k, duel.d, duel.events, duel.step);
    ST_EXPECT(duel.k.stage == KeeperStage::Waiting);
    ST_EXPECT(!keeper_fight_on(duel.k));
    ST_EXPECT_NEAR(duel.k.health, 20.0f, 1e-6);
    ST_EXPECT_NEAR(duel.k.poise, 0.0f, 1e-6);
    ST_EXPECT_EQ(duel.k.phase, 0);
    ST_EXPECT_EQ(duel.k.tempo_milli, 1000);
    ST_EXPECT_NEAR(duel.k.feet.x, 20.0f, 1e-6);   // home
    ST_EXPECT(duel.saw(CombatEventKind::GatesSinking));
    duel.light_out = false;
    duel.tick();
    ST_EXPECT(duel.out.gates_changed);
    std::array<GateView, 2> g = {};
    keeper_gates(duel.k, duel.fw, duel.arena, g);
    ST_EXPECT(!g[0].solid);
    // she re-enters: it begins again
    duel.begin(5);
    ST_EXPECT(duel.k.stage == KeeperStage::Intro);
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    // a defeated keeper stays defeated
    duel.hit(100.0f);
    keeper_reset(duel.k, duel.d, duel.events, duel.step);
    ST_EXPECT(keeper_defeated(duel.k));
}

ST_TEST(boss_no_damage_from_its_body) {
    // she stands in its body the whole fight: only its blows (active beats with boxes) and its copy's ever hurt
    const std::vector<KeeperDef> v = keeper_defaults();
    for (std::size_t i = 0; i < v.size(); ++i) {
        Duel duel(v[i]);
        duel.begin(11);
        std::int32_t boxed_steps = 0;
        for (std::int32_t s = 0; s < 2400; ++s) {
            duel.her = Vec2{duel.k.feet.x, 0.0f};
            duel.tick();
            for (std::int32_t b = 0; b < duel.out.box_count; ++b) {
                const AttackBox& box = duel.out.boxes[static_cast<std::size_t>(b)];
                if (box.owner_kind == TargetKind::KeeperCopy) {
                    ST_EXPECT(duel.k.copy.active);
                    continue;
                }
                ST_EXPECT(duel.k.stage == KeeperStage::Attacking);
                const AttackBeat& beat = duel.d.attacks[static_cast<std::size_t>(duel.k.attack)].beats[static_cast<std::size_t>(duel.k.beat)];
                ST_EXPECT(beat.kind == BeatKind::Active && beat.has_box);
                ++boxed_steps;
            }
            if (duel.k.stage != KeeperStage::Attacking) {
                for (std::int32_t b = 0; b < duel.out.box_count; ++b) {
                    ST_EXPECT(duel.out.boxes[static_cast<std::size_t>(b)].owner_kind == TargetKind::KeeperCopy);
                }
            }
        }
        (void)boxed_steps;
    }
}

// =============================================================================================
// Every attack of every keeper and guardian follows its beats (timing, boxes, volleys)
// =============================================================================================

ST_TEST(boss_every_attack_follows_its_beats) {
    const std::vector<KeeperDef> v = keeper_defaults();
    std::int32_t attacks_walked = 0;
    for (std::size_t i = 0; i < v.size(); ++i) {
        for (std::size_t a = 0; a < v[i].attacks.size(); ++a) {
            const AttackDef& atk = v[i].attacks[a];
            Duel duel(boss_test::one_attack(v[i], a), 0.0f, 40.0f, 26.0f);
            const float dist = clamp_of(2.0f, atk.range_lo + 0.5f, atk.range_hi - 0.1f);
            duel.her = Vec2{26.0f - dist, 0.0f};
            duel.begin(static_cast<std::uint64_t>(i * 31 + a));
            ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
            const std::int32_t p = atk.phase_from;
            duel.k.phase = p;
            duel.k.health = duel.d.health * duel.d.phases[static_cast<std::size_t>(p)].below;
            if (duel.to_stage(KeeperStage::Attacking, 1200) < 0) {
                std::fprintf(stderr, "    %s.%s never began\n", v[i].id.c_str(), atk.id.c_str());
                ST_EXPECT(false);
                continue;
            }
            std::int32_t beat_index = 0;
            std::int32_t expect_step = 1;
            std::int32_t len = keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0);
            bool ended = false;
            for (std::int32_t guard = 0; guard < 4000 && !ended; ++guard) {
                duel.tick();
                if (duel.k.stage != KeeperStage::Attacking) {
                    // the attack ends after its last beat's full length
                    ST_EXPECT_EQ(beat_index, static_cast<std::int32_t>(atk.beats.size()) - 1);
                    ST_EXPECT_EQ(expect_step - 1, len);
                    ST_EXPECT(duel.k.stage == KeeperStage::Idle);
                    ended = true;
                    break;
                }
                if (duel.k.beat != beat_index) {
                    const AttackBeat& prev = atk.beats[static_cast<std::size_t>(beat_index)];
                    const bool early = prev.move == BeatMove::Lunge || prev.move == BeatMove::Dive;
                    ST_EXPECT_EQ(duel.k.beat, beat_index + 1);
                    if (early) {
                        ST_EXPECT(expect_step - 1 <= len);
                    } else {
                        ST_EXPECT_EQ(expect_step - 1, len);
                    }
                    beat_index = duel.k.beat;
                    expect_step = 1;
                    len = keeper_beat_length(duel.k, duel.d, duel.fw, 0, beat_index);
                }
                const AttackBeat& beat = atk.beats[static_cast<std::size_t>(beat_index)];
                // walked in the phase it joins the fight: every beat as written
                ST_EXPECT_EQ(len, beat.steps);
                ST_EXPECT_EQ(duel.k.beat_steps, expect_step);
                const AttackBox* box = duel.own_box();
                const bool boxed = beat.kind == BeatKind::Active && beat.has_box;
                ST_EXPECT_EQ(box != nullptr, boxed);
                if (box != nullptr) {
                    const float progress = len > 1 ? static_cast<float>(expect_step - 1) / static_cast<float>(len - 1) : 0.0f;
                    ST_EXPECT(boss_test::box_near(box->box, boss_test::expected_box(beat, progress, duel.k.feet, duel.k.facing), 1e-4f));
                    ST_EXPECT_NEAR(box->hit.damage, beat.damage, 1e-6);
                    ST_EXPECT_EQ(box->hit.heavy, beat.heavy);
                    ST_EXPECT_EQ(box->hit.parryable, beat.parryable);
                    ST_EXPECT_EQ(box->attack, 0);
                    ST_EXPECT_EQ(box->beat, beat_index);
                }
                const std::int32_t volley = beat.spawn.count * ((beat.spawn.both_ways || beat.spawn.from_walls) ? 2 : 1);
                ST_EXPECT_EQ(duel.out.spawn_count, expect_step == 1 ? volley : 0);
                if (expect_step == 1 && beat.kind == BeatKind::Tell) ST_EXPECT(duel.saw(CombatEventKind::KeeperTell));
                if (expect_step == 1 && beat.kind == BeatKind::Active) ST_EXPECT(duel.saw(CombatEventKind::KeeperActive));
                for (std::int32_t k = 0; k < duel.out.spawn_count; ++k) {
                    const ProjectileSpawn& sp = duel.out.spawns[static_cast<std::size_t>(k)];
                    ST_EXPECT(sp.kind == beat.spawn.kind);
                    ST_EXPECT(sp.faction == Faction::Foe && sp.source_kind == TargetKind::Keeper && sp.source == 0);
                    ST_EXPECT(sp.pos.x >= 0.2f && sp.pos.x <= 39.8f);   // inside the gates
                }
                ++expect_step;
            }
            ST_EXPECT(ended);
            ++attacks_walked;
        }
    }
    ST_EXPECT_EQ(attacks_walked, 33);   // 4 + 3 + 3 + 4 + 5 keepers' attacks, 2 + 3 + 3 + 3 + 3 guardians'
}

// =============================================================================================
// II - V: their own ideas
// =============================================================================================

ST_TEST(boss_5_7_kizil_ruzgar_floats_over_her) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[1], 2));   // its dive only (phase 2): in phase 1 it only floats
    duel.her = Vec2{12.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    for (std::int32_t s = 0; s < 600; ++s) duel.tick();
    ST_EXPECT(duel.k.stage == KeeperStage::Idle);
    ST_EXPECT_NEAR(duel.k.lift, 3.5f, 1e-4);          // on the warm air, 3.5 m over its floor
    ST_EXPECT_NEAR(duel.k.feet.x, 12.0f, 1e-3);       // drifted over her
    KeeperView view;
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT_STR(std::string(view.pose), "float");
    // its body is up there: her up-slash from a jump reaches it (3.5 .. 6.1 m)
    std::array<Box2, combat_max_hurt_boxes> hurt = {};
    ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 1);
    ST_EXPECT_NEAR(hurt[0].lo.y, 3.5f, 1e-4);
    ST_EXPECT_NEAR(hurt[0].hi.y, 6.1f, 1e-4);
}

ST_TEST(boss_5_7_kizil_ruzgar_columns_of_fire_and_embers) {
    const std::vector<KeeperDef> v = keeper_defaults();
    {
        Duel duel(boss_test::one_attack(v[1], 0));   // the fire columns
        duel.her = Vec2{12.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        for (std::int32_t s = 0; s < 60; ++s) duel.tick();
        duel.her = Vec2{11.0f, 0.0f};                  // where she is when they come
        duel.tick();
        ST_EXPECT_EQ(duel.out.spawn_count, 3);
        const ProjectileTuning& col = duel.pt.kinds[static_cast<std::size_t>(ProjectileKind::FireColumn)];
        const float xs[] = {8.5f, 11.0f, 13.5f};       // under her and 2.5 m to each side
        for (std::int32_t i = 0; i < duel.out.spawn_count && i < 3; ++i) {
            const ProjectileSpawn& p = duel.out.spawns[static_cast<std::size_t>(i)];
            ST_EXPECT(p.kind == ProjectileKind::FireColumn);
            ST_EXPECT_NEAR(p.pos.x, xs[i], 1e-4);
            ST_EXPECT_NEAR(p.pos.y, col.half.y, 1e-5);   // rising from the ground
            ST_EXPECT_NEAR(length(p.vel), 0.0f, 1e-6);
            ST_EXPECT_EQ(p.delay_steps, 0);              // the kind's glow (0.4 s) before it rises
        }
        ST_EXPECT_EQ(col.tell_steps, 48);
    }
    {
        Duel duel(boss_test::one_attack(v[1], 1));   // the ember rain: embers to pogo
        duel.her = Vec2{14.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        while (duel.out.spawn_count == 0 && duel.k.stage == KeeperStage::Attacking) duel.tick();
        ST_EXPECT_EQ(duel.out.spawn_count, 5);
        const ProjectileSpawn& first = duel.out.spawns[0];
        const ProjectileSpawn& last = duel.out.spawns[4];
        ST_EXPECT(first.kind == ProjectileKind::KeeperEmber);
        ST_EXPECT_NEAR(wrap_deg(deg_from_dir(last.vel) - deg_from_dir(first.vel)), 100.0f, 1e-3);   // a 100 deg fan
        ST_EXPECT_NEAR(length(first.vel), 4.0f, 1e-4);
        ST_EXPECT(duel.pt.kinds[static_cast<std::size_t>(ProjectileKind::KeeperEmber)].pogoable);
    }
}

ST_TEST(boss_5_7_kizil_ruzgar_dives_to_the_floor) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[1], 2));   // the gust dive (phase 2)
    duel.her = Vec2{15.0f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    duel.k.lift = 3.5f;                           // aloft
    duel.k.feet.y = 3.5f;
    duel.k.phase = 1;
    duel.k.health = 13.0f;
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking, 400) > 0);
    const Vec2 target = duel.k.target;
    const std::int32_t tell = keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0);
    ST_EXPECT_EQ(tell, 54);                        // as written: the dive joins in phase 2
    for (std::int32_t s = 0; s < tell; ++s) duel.tick();
    const Vec2 from = duel.k.feet;
    const Vec2 dir = normalized(Vec2{target.x, 0.0f} - from);
    std::int32_t diving = 0;
    while (duel.k.beat == 1 || diving == 0) {
        duel.tick();
        if (duel.k.beat != 1) break;
        ++diving;
        const AttackBox* b = duel.own_box();
        ST_EXPECT(b != nullptr && b->hit.parryable);
        // straight at where she was at the tell's start, 10 m/s
        const Vec2 expect = from + dir * (10.0f / 120.0f * static_cast<float>(diving));
        if (duel.k.lift > 0.0f) {
            ST_EXPECT_NEAR(duel.k.feet.x, expect.x, 1e-3);
            ST_EXPECT_NEAR(duel.k.feet.y, expect.y, 1e-3);
        }
        if (diving > 200) break;
    }
    ST_EXPECT(diving < 108);                       // it reached the floor: the beat ended there
    ST_EXPECT_NEAR(duel.k.lift, 0.0f, 1e-6);
    ST_EXPECT_EQ(duel.k.beat, 2);                  // grounded: the window
    for (std::int32_t s = 1; s < 120; ++s) {
        duel.tick();
        ST_EXPECT_NEAR(duel.k.lift, 0.0f, 1e-6);
    }
    // parried mid-dive, it falls
    Duel again(boss_test::one_attack(v[1], 2));
    again.her = Vec2{15.0f, 0.0f};
    again.begin();
    ST_EXPECT(again.to_stage(KeeperStage::Idle) > 0);
    again.k.lift = 3.5f;
    again.k.feet.y = 3.5f;
    again.k.phase = 1;
    again.k.health = 13.0f;
    ST_EXPECT(again.to_stage(KeeperStage::Attacking, 400) > 0);
    while (again.own_box() == nullptr) again.tick();
    again.tick();
    const float lift = again.k.lift;
    ST_EXPECT(lift > 0.5f);
    ST_EXPECT(again.parry(*again.own_box()).outcome == HitOutcome::Parried);
    ST_EXPECT(again.k.falling);
    again.tick();
    ST_EXPECT_NEAR(again.k.lift, lift - 9.0f / 120.0f, 1e-4);   // falls at fall_speed
}

ST_TEST(boss_5_7_can_golgesi_copy_and_arrival_behind_her) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[2], 0));   // the chime and the arrival
    duel.her = Vec2{17.5f, 0.0f};
    duel.her_facing = 1;                          // she faces it: behind her is to the left
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    duel.tick();                                  // the chime: the copy is left where it stands
    ST_EXPECT(duel.k.copy.active);
    ST_EXPECT_NEAR(duel.k.copy.feet.x, 20.0f, 1e-5);
    ST_EXPECT_EQ(duel.k.copy.facing, -1);
    ST_EXPECT(duel.copy_box() == nullptr);
    KeeperView view;
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT(view.copy_shown);
    ST_EXPECT_STR(std::string(view.copy_pose), "bell_raise");
    std::int32_t since_chime = 0;
    std::int32_t copy_first = -1;
    std::int32_t copy_steps = 0;
    std::int32_t shimmer_first = -1;
    std::int32_t arrive = -1;
    std::int32_t slash_first = -1;
    Vec2 shimmer_at;
    while (duel.k.stage == KeeperStage::Attacking && since_chime < 400) {
        duel.tick();
        ++since_chime;
        const AttackBox* c = duel.copy_box();
        if (c != nullptr) {
            if (copy_first < 0) {
                copy_first = since_chime;
                ST_EXPECT(boss_test::box_near(c->box, boss_test::expected_box(duel.d.attacks[0].beats[3], 0.0f, Vec2{20.0f, 0.0f}, -1), 1e-4f));
                ST_EXPECT(c->hit.parryable);
            }
            ++copy_steps;
        }
        if (shimmer_first < 0 && duel.k.shimmer) {
            shimmer_first = since_chime;
            shimmer_at = duel.k.shimmer_at;
            const CombatEvent* t = duel.find(CombatEventKind::KeeperTell);
            ST_EXPECT(t != nullptr && std::fabs(t->at.x - shimmer_at.x) < 1e-5f);   // the tell says where it will be
        }
        if (arrive < 0 && duel.saw(CombatEventKind::KeeperTeleport)) {
            arrive = since_chime;
            ST_EXPECT_NEAR(duel.k.feet.x, shimmer_at.x, 1e-5);
            ST_EXPECT_EQ(duel.k.facing, 1);       // it faces her back
            ST_EXPECT(!duel.k.shimmer);
        }
        if (slash_first < 0 && duel.own_box() != nullptr) {
            slash_first = since_chime;
            ST_EXPECT(boxes_overlap(duel.own_box()->box, duel.her_hurt()));   // from behind: she must turn and meet it
        }
    }
    ST_EXPECT_EQ(copy_first, 36);                 // the copy strikes copy_delay_steps after the chime
    ST_EXPECT_EQ(copy_steps, 10);
    ST_EXPECT_EQ(shimmer_first, 48);              // the arrival shimmers first ...
    ST_EXPECT_NEAR(shimmer_at.x, 17.5f - 1.6f, 1e-5);   // ... 1.6 m behind her
    ST_EXPECT_EQ(arrive, 78);                     // ... for 0.25 s, then it is there
    ST_EXPECT_EQ(slash_first, 79);
    // against the wall, behind her is out of the arena: it arrives in front of her
    Duel wall(boss_test::one_attack(v[2], 0));
    wall.her = Vec2{1.5f, 0.0f};
    wall.her_facing = 1;
    wall.begin();
    ST_EXPECT(wall.to_stage(KeeperStage::Attacking) > 0);
    while (!wall.k.shimmer && wall.k.stage == KeeperStage::Attacking) wall.tick();
    ST_EXPECT_NEAR(wall.k.shimmer_at.x, 1.5f + 1.6f, 1e-5);
}

ST_TEST(boss_5_7_can_golgesi_copy_parried_is_dispelled) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[2], 0));
    duel.her = Vec2{18.5f, 0.0f};
    duel.begin();
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    std::int32_t guard = 0;
    while (duel.copy_box() == nullptr && guard++ < 100) duel.tick();
    ST_EXPECT(duel.copy_box() != nullptr);
    if (duel.copy_box() == nullptr) return;
    // striking the copy does nothing (it has no body): its hurt boxes are the keeper's own
    std::array<Box2, combat_max_hurt_boxes> hurt = {};
    ST_EXPECT_EQ(keeper_hurt_boxes(duel.k, duel.d, hurt), 2);
    const HitResult r = duel.parry(*duel.copy_box());
    ST_EXPECT(r.outcome == HitOutcome::Parried);
    ST_EXPECT_NEAR(r.poise, duel.fw.poise_per_parry, 1e-5);
    ST_EXPECT(!duel.k.copy.active);
    duel.tick();
    ST_EXPECT(duel.copy_box() == nullptr);
    ST_EXPECT(duel.k.stage == KeeperStage::Attacking);   // the keeper's own arrival still comes
}

ST_TEST(boss_5_7_cark_ustasi_saws_from_both_sides_and_spanners) {
    const std::vector<KeeperDef> v = keeper_defaults();
    const ProjectileTunings pt = projectile_defaults();
    const ProjectileTuning& saw = pt.kinds[static_cast<std::size_t>(ProjectileKind::Saw)];
    {
        Duel duel(boss_test::one_attack(v[3], 0));   // saw wheels (phase 1)
        duel.her = Vec2{14.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        while (duel.out.spawn_count == 0 && duel.k.stage == KeeperStage::Attacking) duel.tick();
        ST_EXPECT_EQ(duel.out.spawn_count, 2);
        const ProjectileSpawn& a = duel.out.spawns[0];
        const ProjectileSpawn& b = duel.out.spawns[1];
        ST_EXPECT(a.kind == ProjectileKind::Saw && b.kind == ProjectileKind::Saw);
        ST_EXPECT_NEAR(a.pos.x, 0.2f + saw.half.x, 1e-5);    // from the left gate's inner face ...
        ST_EXPECT_NEAR(a.vel.x, 6.0f, 1e-5);                  // ... rolling right
        ST_EXPECT_NEAR(b.pos.x, 29.8f - saw.half.x, 1e-5);   // from the right gate ...
        ST_EXPECT_NEAR(b.vel.x, -6.0f, 1e-5);                 // ... rolling left
        ST_EXPECT_NEAR(a.pos.y, saw.half.y, 1e-5);            // along the floor
        ST_EXPECT(saw.pogoable && saw.floor_bound);
    }
    {
        Duel duel(boss_test::one_attack(v[3], 3));   // saw pairs (phase 2)
        duel.her = Vec2{14.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
        duel.k.phase = 1;
        duel.k.health = 19.0f;
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        while (duel.out.spawn_count == 0 && duel.k.stage == KeeperStage::Attacking) duel.tick();
        ST_EXPECT_EQ(duel.out.spawn_count, 4);
        ST_EXPECT_NEAR(duel.out.spawns[2].pos.x - duel.out.spawns[0].pos.x, 2.0f, 1e-5);   // two, 2 m apart
        ST_EXPECT_NEAR(duel.out.spawns[1].pos.x - duel.out.spawns[3].pos.x, 2.0f, 1e-5);
        ST_EXPECT_NEAR(duel.out.spawns[0].vel.x, 6.5f, 1e-5);
    }
    {
        Duel duel(boss_test::one_attack(v[3], 1));   // spanners to send back
        duel.her = Vec2{15.0f, 0.0f};
        duel.begin();
        ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
        while (duel.out.spawn_count == 0 && duel.k.stage == KeeperStage::Attacking) duel.tick();
        ST_EXPECT_EQ(duel.out.spawn_count, 2);
        const ProjectileSpawn& a = duel.out.spawns[0];
        const ProjectileSpawn& b = duel.out.spawns[1];
        ST_EXPECT(a.kind == ProjectileKind::Spanner);
        ST_EXPECT_NEAR(length(a.vel), 8.0f, 1e-4);
        ST_EXPECT_NEAR(wrap_deg(deg_from_dir(b.vel) - deg_from_dir(a.vel)), 12.0f, 1e-3);
        ST_EXPECT(a.vel.x < 0.0f && b.vel.x < 0.0f);         // toward her
        ST_EXPECT(pt.kinds[static_cast<std::size_t>(ProjectileKind::Spanner)].reflectable);
    }
}

ST_TEST(boss_5_7_v_tolls_quicken_to_1_4) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(v[4]);   // Gundondu'nun Golgesi
    duel.her = Vec2{15.0f, 0.0f};
    duel.begin(9);
    ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
    // phases 1 and 2: the tower bell is silent
    for (std::int32_t s = 0; s < 1500; ++s) {
        duel.tick();
        const CombatEvent* e = duel.find(CombatEventKind::KeeperToll);
        ST_EXPECT(e == nullptr || !e->flag);
        if (duel.k.stage == KeeperStage::Kneeling) break;
    }
    ST_EXPECT_EQ(duel.k.tempo_milli, 1000);
    // straight to the third phase (<= 33 %): the deepest phase reached at once
    while (duel.k.stage == KeeperStage::Kneeling || duel.k.stage == KeeperStage::PhaseChange) duel.tick();
    const HitResult r = duel.hit(duel.k.health - 16.0f);
    ST_EXPECT(r.outcome == HitOutcome::Hit);
    const CombatEvent* ph = duel.find(CombatEventKind::KeeperPhase);
    ST_EXPECT(ph != nullptr && ph->value == 2);
    ST_EXPECT(duel.to_stage(KeeperStage::Idle, 200) > 0);
    std::vector<std::int32_t> tempos;
    std::vector<std::uint32_t> at;
    for (std::int32_t s = 0; s < 720 * 7 + 10; ++s) {
        duel.tick();
        for (std::int32_t i = 0; i < duel.events.count; ++i) {
            const CombatEvent& e = duel.events.items[static_cast<std::size_t>(i)];
            if (e.kind == CombatEventKind::KeeperToll && e.flag) {
                tempos.push_back(e.value);
                at.push_back(duel.step);
            }
        }
        // keep it from kneeling or dying: nothing hits it
    }
    const std::int32_t expect[] = {1080, 1166, 1259, 1359, 1400, 1400, 1400};
    ST_EXPECT_EQ(tempos.size(), 7u);
    for (std::size_t i = 0; i < tempos.size() && i < 7; ++i) ST_EXPECT_EQ(tempos[i], expect[i]);
    for (std::size_t i = 1; i < at.size(); ++i) ST_EXPECT_EQ(at[i] - at[i - 1], 720u);   // every 6 s
    ST_EXPECT_EQ(duel.k.tempo_milli, 1400);
    // quickened: every beat x 1000 / 1400 (and its tells x 0.85), every speed x 1.4
    ST_EXPECT_EQ(keeper_beat_length(duel.k, duel.d, duel.fw, 0, 0), 40);    // 66 x 0.85 / 1.4
    ST_EXPECT_EQ(keeper_beat_length(duel.k, duel.d, duel.fw, 0, 5), 26);    // 36 / 1.4 (its recovery since the balance pass)
    KeeperView view;
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT_NEAR(view.tempo, 1.4f, 1e-6);
    // its lunge at x1.4: 21 m/s, still 10 m
    Duel lunge(boss_test::one_attack(v[4], 1), 0.0f, 40.0f, 30.0f);
    lunge.her = Vec2{24.0f, 0.0f};
    lunge.begin();
    ST_EXPECT(lunge.to_stage(KeeperStage::Idle) > 0);
    lunge.k.tempo_milli = 1400;
    ST_EXPECT(lunge.to_stage(KeeperStage::Attacking) > 0);
    float start = lunge.k.feet.x;
    while (lunge.k.beat == 0) {
        start = lunge.k.feet.x;
        lunge.tick();
    }
    ST_EXPECT_NEAR(lunge.k.feet.x - start, -21.0f / 120.0f, 1e-4);   // 15 m/s x 1.4
    while (lunge.k.beat == 1) lunge.tick();
    ST_EXPECT_NEAR(start - lunge.k.feet.x, 10.0f, 1e-3);               // still 10 m
}

ST_TEST(boss_5_7_v_three_phases_bring_their_attacks) {
    const std::vector<KeeperDef> v = keeper_defaults();
    const KeeperDef& five = v[4];
    ST_EXPECT_EQ(five.phases.size(), 3u);
    ST_EXPECT_NEAR(five.phases[1].below, 0.66f, 1e-6);
    ST_EXPECT_NEAR(five.phases[2].below, 0.33f, 1e-6);
    for (std::int32_t phase = 0; phase < 3; ++phase) {
        Duel duel(five);
        duel.begin(static_cast<std::uint64_t>(40 + phase));
        ST_EXPECT(duel.to_stage(KeeperStage::Idle) > 0);
        duel.k.phase = phase;
        duel.k.health = five.health * five.phases[static_cast<std::size_t>(phase)].below;
        std::vector<std::uint8_t> used(five.attacks.size(), 0);
        for (std::int32_t s = 0; s < 12000; ++s) {
            duel.her = Vec2{duel.k.feet.x + ((s / 600) % 2 == 0 ? -2.0f : -6.0f), 0.0f};
            duel.her.x = clamp_of(duel.her.x, 1.0f, 29.0f);
            duel.tick();
            if (duel.k.stage == KeeperStage::Attacking) used[static_cast<std::size_t>(duel.k.attack)] = 1;
        }
        for (std::size_t a = 0; a < five.attacks.size(); ++a) {
            const bool allowed = phase >= five.attacks[a].phase_from && phase <= five.attacks[a].phase_to;
            if (!allowed) ST_EXPECT(used[a] == 0);
        }
        ST_EXPECT(used[0] == 1);                    // I's halberd in every phase
        if (phase >= 1) ST_EXPECT(used[2] == 1 && used[3] == 1);   // II's columns, III's copies
        if (phase == 2) ST_EXPECT(used[4] == 1);    // and the orbs
    }
}

ST_TEST(boss_10_guardians_fight_with_the_framework) {
    const std::vector<KeeperDef> v = keeper_defaults();
    // the second balance iteration's healths and bars (the owner's 12 - 20 and the design's 6 - 10 before: PROGRESS
    // "Balance, second iteration"), the Kyoto, Prag and North ones re-tuned by the integration's re-run (engineer B),
    // all five by the balance designer's chapter check (2026-12-02; balance__chapters.md: in their own dungeon rooms)
    const float health[] = {110.0f, 100.0f, 150.0f, 200.0f, 410.0f};
    for (std::size_t i = 5; i < 10 && i < v.size(); ++i) {
        const KeeperDef& g = v[i];
        ST_EXPECT(g.kind == KeeperKind::Guardian);
        ST_EXPECT_NEAR(g.health, health[i - 5], 1e-6);
        ST_EXPECT(g.poise >= 10.0f && g.poise <= 16.0f);
        ST_EXPECT(g.attacks.size() >= 2u && g.attacks.size() <= 3u);
        Duel duel(g);
        duel.her = Vec2{17.5f, 0.0f};
        duel.begin(static_cast<std::uint64_t>(i));
        std::int32_t blows = 0;
        for (std::int32_t s = 0; s < 3000; ++s) {
            duel.tick();
            if (duel.saw(CombatEventKind::KeeperActive)) ++blows;
        }
        ST_EXPECT(blows >= 8);   // it fights
        // and it can be beaten: hits to its kneels, then to its end (a tenth of its health a hit: the test's
        // arithmetic, not a staff)
        std::int32_t hits = 0;
        while (!keeper_defeated(duel.k) && hits < 200) {
            duel.hit(0.1f * g.health);
            for (std::int32_t s = 0; s < 6; ++s) duel.tick();
            ++hits;
        }
        ST_EXPECT(keeper_defeated(duel.k));
    }
}

// =============================================================================================
// Determinism, the view
// =============================================================================================

namespace boss_test {

// A scripted duel: she paces in and out, strikes every 40 steps (a 6-step box ahead of her), parries what meets her
// box, is hurt by what meets her body. Returns the digest after every step folded into one.
std::uint64_t scripted_duel(const KeeperDef& d, std::uint64_t seed, std::int32_t steps, std::int32_t& parries,
                            std::int32_t& hurts, std::int32_t& hits, std::int32_t& volleys) {
    Duel duel(d);
    duel.begin(seed);
    CombatHash h;
    std::int32_t invulnerable = 0;
    parries = 0;
    hurts = 0;
    hits = 0;
    volleys = 0;
    for (std::int32_t s = 0; s < steps; ++s) {
        const float phase = static_cast<float>(s % 480) / 480.0f;
        const float x = 10.0f + 8.0f * (phase < 0.5f ? phase * 2.0f : 2.0f - phase * 2.0f);
        duel.her = Vec2{x, 0.0f};
        duel.her_facing = duel.k.feet.x >= x ? 1 : -1;
        duel.tick();
        if (duel.out.spawn_count > 0) ++volleys;
        const bool striking = (s % 40) < 6;
        const Box2 strike = facing_box_world(make_facing_box(0.2f, 2.0f, 0.2f, 1.6f), duel.her, duel.her_facing);
        bool parried = false;
        for (std::int32_t b = 0; b < duel.out.box_count && striking; ++b) {
            const AttackBox& box = duel.out.boxes[static_cast<std::size_t>(b)];
            if (box.hit.parryable && boxes_overlap(box.box, strike)) {
                if (duel.parry(box).outcome == HitOutcome::Parried) {
                    ++parries;
                    parried = true;
                }
            }
        }
        if (invulnerable > 0) --invulnerable;
        for (std::int32_t b = 0; b < duel.out.box_count && !parried; ++b) {
            if (invulnerable == 0 && boxes_overlap(duel.out.boxes[static_cast<std::size_t>(b)].box, duel.her_hurt())) {
                ++hurts;
                invulnerable = 120;
            }
        }
        if (striking && (s % 40) == 3) {
            std::array<Box2, combat_max_hurt_boxes> hurt = {};
            const std::int32_t n = keeper_hurt_boxes(duel.k, duel.d, hurt);
            for (std::int32_t i = 0; i < n; ++i) {
                if (boxes_overlap(hurt[static_cast<std::size_t>(i)], strike)) {
                    duel.hit(1.0f);
                    ++hits;
                    break;
                }
            }
        }
        h.u64(keeper_digest(duel.k));
    }
    return h.h;
}

}  // namespace boss_test

ST_TEST(boss_determinism_same_inputs_same_fight) {
    const std::vector<KeeperDef> v = keeper_defaults();
    for (std::size_t i = 0; i < v.size(); ++i) {
        std::int32_t p1 = 0;
        std::int32_t u1 = 0;
        std::int32_t h1 = 0;
        std::int32_t p2 = 0;
        std::int32_t u2 = 0;
        std::int32_t h2 = 0;
        std::int32_t w1 = 0;
        std::int32_t w2 = 0;
        const std::uint64_t a = boss_test::scripted_duel(v[i], 21, 3600, p1, u1, h1, w1);
        const std::uint64_t b = boss_test::scripted_duel(v[i], 21, 3600, p2, u2, h2, w2);
        ST_EXPECT_EQ(a, b);
        ST_EXPECT_EQ(p1, p2);
        ST_EXPECT_EQ(u1, u2);
        ST_EXPECT_EQ(h1, h2);
        ST_EXPECT_EQ(w1, w2);
        ST_EXPECT(u1 + w1 + p1 > 0);   // its blows reach her or are met, or its volleys fly
        if (u1 + w1 + p1 == 0) std::fprintf(stderr, "    %s: no blow, no parry, no volley\n", v[i].id.c_str());
        const std::uint64_t c = boss_test::scripted_duel(v[i], 22, 3600, p2, u2, h2, w2);
        ST_EXPECT(a != c);   // another seed, another fight
    }
}

ST_TEST(boss_view_reports_health_and_poise_fractions) {
    const std::vector<KeeperDef> v = keeper_defaults();
    KeeperState k;
    k.def = 0;
    k.stage = KeeperStage::Idle;
    k.health = 10.0f;
    k.poise = 5.0f;
    KeeperView view;
    keeper_view(k, boss_test::at_design_health(v[0]), keeper_framework_defaults(), view);
    ST_EXPECT(view.shown);
    ST_EXPECT_NEAR(view.health, 0.5f, 1e-6);
    ST_EXPECT_NEAR(view.poise, 0.5f, 1e-6);
    ST_EXPECT(keeper_fight_on(k));
    ST_EXPECT(!keeper_defeated(k));
}

ST_TEST(boss_view_poses_tells_and_names) {
    const std::vector<KeeperDef> v = keeper_defaults();
    Duel duel(boss_test::one_attack(v[0], 0));
    duel.her = Vec2{18.0f, 0.0f};
    duel.begin();
    KeeperView view;
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT(view.shown);
    ST_EXPECT_NEAR(view.appear, 0.0f, 1e-6);   // it gathers through the intro
    ST_EXPECT_STR(std::string(view.name_tr), "05:17 G\xC3\xB6lge Bek\xC3\xA7isi");
    ST_EXPECT_STR(std::string(view.name_en), "05:17 Shadow Keeper");
    for (std::int32_t s = 0; s < 75; ++s) duel.tick();
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT_NEAR(view.appear, 0.5f, 1e-6);
    ST_EXPECT(duel.to_stage(KeeperStage::Attacking) > 0);
    for (std::int32_t s = 0; s < 33; ++s) duel.tick();   // half its tell of 66 (the design's 0.55 s)
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT_STR(std::string(view.pose), "crouch_raise");
    ST_EXPECT_STR(std::string(view.attack_id), "double_halberd");
    ST_EXPECT(view.beat_kind == BeatKind::Tell);
    ST_EXPECT_NEAR(view.tell, 0.5f, 1e-6);       // its light brightens through the tell
    for (std::int32_t s = 0; s < 37; ++s) duel.tick();
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT_STR(std::string(view.pose), "slash_low");
    ST_EXPECT_NEAR(view.tell, 0.0f, 1e-6);
    for (std::int32_t i = 0; i < 100; ++i) duel.hit(0.1f);   // 100 hits of 0.1 poise (the second balance iteration)
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT(view.kneeling);
    ST_EXPECT_STR(std::string(view.pose), "kneel");
    ST_EXPECT_NEAR(view.flash, 1.0f, 1e-6);       // the white-gold flash of the hit
    duel.tick();
    keeper_view(duel.k, duel.d, duel.fw, view);
    ST_EXPECT(view.flash > 0.0f && view.flash < 1.0f);
    std::string trace;
    append_keeper_trace(trace, duel.k);
    ST_EXPECT(trace.rfind("kneeling ", 0) == 0);
}

// =============================================================================================
// With her real body: the keeper scripts of the fight sandbox (native/sandbox/scripts/keeper_*.txt)
// =============================================================================================

ST_TEST(boss_sandbox_keeper_scripts_pass_and_equal_their_data) {
    // Each script plays a keeper's idea against her real body, strike and hit-stop clock (st_combat's world); with
    // the data folder the same fight comes out step for step (the compiled keepers equal combat.json).
    const char* scripts[] = {"keeper_golge.txt",        "keeper_golge_gates.txt", "keeper_golge_parry_lunge.txt",
                             "keeper_kizil_ruzgar.txt", "keeper_can_golgesi.txt", "keeper_cark_ustasi.txt",
                             "keeper_gundondu.txt",     "keeper_muhafiz_saatli.txt"};
    for (const char* name : scripts) {
        std::string script;
        const std::string path = boss_test::data_root() + "/../../../../native/sandbox/scripts/" + name;
        ST_EXPECT(boss_test::read_file(path, script));
        if (script.empty()) {
            std::fprintf(stderr, "    cannot read %s\n", path.c_str());
            continue;
        }
        stsandbox::SandboxResult compiled;
        stsandbox::SandboxResult data;
        stsandbox::SandboxOptions with_data;
        with_data.data_dir = boss_test::data_root();
        const bool a = stsandbox::run_sandbox_script(script, stsandbox::SandboxOptions{}, compiled);
        const bool b = stsandbox::run_sandbox_script(script, with_data, data);
        ST_EXPECT(a);
        ST_EXPECT(b);
        ST_EXPECT(compiled.expects > 0);
        ST_EXPECT_EQ(compiled.expects_failed, 0);
        ST_EXPECT_EQ(compiled.digest, data.digest);
        if (!a || !b || compiled.digest != data.digest) {
            std::fprintf(stderr, "    %s: %s | %s\n", name, compiled.error.c_str(), data.error.c_str());
        }
        // the same script twice: the same fight
        stsandbox::SandboxResult again;
        stsandbox::run_sandbox_script(script, stsandbox::SandboxOptions{}, again);
        ST_EXPECT_EQ(again.digest, compiled.digest);
    }
}
