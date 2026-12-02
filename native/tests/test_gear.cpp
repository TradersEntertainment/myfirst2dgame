// test_gear.cpp - st_gear (owner: builder 3): the wallet, the forge's three lines, the charms, gear_mods, the forge's
// page, the save. The architecture pass wrote the first smoke tests (the design's numbers, the gear -> fight contract);
// builder 3 added the rest, named by section of docs/design/REWORK_2026_12.md: every price and refusal, every effect of
// every level and charm, the three slots, the page's lines in both languages, the save's round trip, its tolerance and
// a corruption fuzz, and the forge scripts of the sandbox.
// (The brief's test_gear_lokum.cpp is split into test_gear.cpp and test_lokum.cpp so builders 3 and 4 never edit one
// file.) Run alone: make -C native combat-test FILTER=gear
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

#include "../sandbox/combat_sandbox.h"
#include "st_combat_types.h"
#include "st_gear.h"
#include "st_json.h"
#include "st_rng.h"
#include "st_test.h"

using namespace st;

namespace gear_test {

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

std::string script_path(const std::string& name) { return data_root() + "/../../../../native/sandbox/scripts/" + name; }

std::string file_text() {
    std::string text;
    read_file(data_root() + "/gear.json", text);
    return text;
}

// The file's text with the first `from` replaced by `to` (the test fails when `from` is not there).
std::string with(const std::string& text, const std::string& from, const std::string& to) {
    std::string t = text;
    const std::size_t at = t.find(from);
    ST_EXPECT(at != std::string::npos);
    if (at != std::string::npos) t.replace(at, from.size(), to);
    return t;
}

bool has_message(const std::vector<std::string>& list, const std::string& part) {
    for (const std::string& s : list) {
        if (s.find(part) != std::string::npos) return true;
    }
    return false;
}

Gear rich_gear() {
    Gear g;
    g.wallet.sparks = 1234;
    g.wallet.cores = 3;
    g.wallet.fragments = 2;
    g.levels = {4, 2, 3};
    g.charms_owned = charm_bit(CharmId::QuickMainspring) | charm_bit(CharmId::MirrorGear) | charm_bit(CharmId::SparkMagnet);
    g.worn = {static_cast<std::int32_t>(CharmId::MirrorGear), -1, static_cast<std::int32_t>(CharmId::QuickMainspring)};
    g.abilities = ability_bit(AbilityId::EmberDash) | ability_bit(AbilityId::EchoCut);
    g.chapters[0].checkpoint = "post_3";
    g.chapters[0].keeper_beaten = true;
    g.chapters[0].guardian_beaten = true;
    g.chapters[0].niches = {"niche_1", "niche_roof"};
    g.chapters[2].checkpoint = "ground_7";
    g.chapters[4].guardian_beaten = true;
    return g;
}

ForgeRow row_of(const ForgePage& p, ForgeRowKind kind, std::int32_t index) {
    for (const ForgeRow& r : p.rows) {
        if (r.kind == kind && r.index == index) return r;
    }
    ST_EXPECT(false);
    return ForgeRow{};
}

}  // namespace gear_test

// ---- the design's numbers (8.2, 8.3) and the file ----

ST_TEST(gear_8_2_defaults_are_the_design) {
    const GearTuning t = gear_defaults();
    const float damage[] = {1.0f, 1.4f, 1.9f, 2.5f, 3.2f};
    const std::int32_t sparks[] = {0, 60, 140, 260, 420};
    const std::int32_t cores[] = {0, 0, 1, 1, 2};
    const char* flames[] = {"copper", "amber", "gold", "pale_gold", "sun_white"};
    for (std::size_t i = 0; i < 5; ++i) {
        ST_EXPECT_NEAR(t.staff[i].damage, damage[i], 1e-6);
        ST_EXPECT_NEAR(t.staff[i].reach, 0.15f * static_cast<float>(i), 1e-6);
        ST_EXPECT_EQ(t.staff[i].price.sparks, sparks[i]);
        ST_EXPECT_EQ(t.staff[i].price.cores, cores[i]);
        ST_EXPECT_STR(t.staff[i].flame, flames[i]);
    }
    const std::int32_t vessel_flames[] = {5, 6, 7, 8};
    const std::int32_t focus[] = {102, 94, 84, 72};   // 0.85 / 0.78 / 0.70 / 0.60 s
    const std::int32_t vessel_sparks[] = {0, 80, 160, 300};
    const std::int32_t vessel_cores[] = {0, 0, 1, 1};
    const std::int32_t cooldown[] = {336, 276, 228, 180};   // 2.8 / 2.3 / 1.9 / 1.5 s
    const std::int32_t shield[] = {3000, 2640, 2280, 1920};  // 25 / 22 / 19 / 16 s
    const std::int32_t shell_sparks[] = {0, 70, 150, 260};
    const std::int32_t shell_cores[] = {0, 0, 1, 1};
    for (std::size_t i = 0; i < 4; ++i) {
        ST_EXPECT_EQ(t.vessel[i].flames, vessel_flames[i]);
        ST_EXPECT_EQ(t.vessel[i].focus_steps, focus[i]);
        ST_EXPECT_EQ(t.vessel[i].price.sparks, vessel_sparks[i]);
        ST_EXPECT_EQ(t.vessel[i].price.cores, vessel_cores[i]);
        ST_EXPECT_EQ(t.shell[i].cooldown_steps, cooldown[i]);
        ST_EXPECT_EQ(t.shell[i].shield_steps, shield[i]);
        ST_EXPECT_NEAR(t.shell[i].damage, 2.0f + static_cast<float>(i), 1e-6);
        ST_EXPECT_NEAR(t.shell[i].poise, 3.0f + static_cast<float>(i), 1e-6);
        ST_EXPECT_EQ(t.shell[i].price.sparks, shell_sparks[i]);
        ST_EXPECT_EQ(t.shell[i].price.cores, shell_cores[i]);
    }
    ST_EXPECT_EQ(t.fragments_per_core, 3);
    ST_EXPECT_EQ(t.charm_slots, 3);
    ST_EXPECT(t.charms[static_cast<std::size_t>(CharmId::QuickMainspring)].source == CharmSource::Bought);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::QuickMainspring)].price, 120);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::EmberCloak)].price, 150);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::SparkMagnet)].price, 90);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::MirrorGear)].found_in, 2);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::HeavyHammer)].found_in, 3);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::LastBreathBell)].found_in, 4);
    for (std::size_t i = 0; i < charm_count; ++i) ST_EXPECT(t.charms[i].id == static_cast<CharmId>(i));
}

ST_TEST(gear_defaults_equal_the_file) {
    const std::string text = gear_test::file_text();
    ST_EXPECT(!text.empty());
    GearTuning t;
    CombatReport report;
    ST_EXPECT(parse_gear(text, t, report));
    ST_EXPECT(report.ok());
    ST_EXPECT(report.warnings.empty());   // the file holds every key
    ST_EXPECT_STR(gear_tuning_diff(gear_defaults(), t), "");
    ST_EXPECT(t.source_hash != 0u);
    // the diff sees a change of a number, a price, a flame's name and a word
    GearTuning d = gear_defaults();
    d.staff[3].price.cores = 2;
    d.vessel[2].focus_steps = 85;
    d.staff[0].flame = "iron";
    d.texts.why_owned.tr = "x";
    d.charms[2].dash_cooldown_mult = 0.6f;
    const std::string diff = gear_tuning_diff(gear_defaults(), d);
    ST_EXPECT(diff.find("upgrades.staff.levels[3].price[1]") != std::string::npos);
    ST_EXPECT(diff.find("upgrades.vessel.levels[2].focus_steps") != std::string::npos);
    ST_EXPECT(diff.find("upgrades.staff.levels[0].flame") != std::string::npos);
    ST_EXPECT(diff.find("texts.why_owned[0]") != std::string::npos);
    ST_EXPECT(diff.find("charms.ember_cloak.dash_cooldown_mult") != std::string::npos);
}

ST_TEST(gear_data_file_is_json_with_every_section) {
    std::string text;
    ST_EXPECT(gear_test::read_file(gear_test::data_root() + "/gear.json", text));
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    for (const char* key : {"fragments_per_core", "charm_slots", "upgrades", "charms", "texts"}) {
        ST_EXPECT(root.find(key) != nullptr);
    }
    const json::Value* charms = root.find("charms");
    ST_EXPECT(charms != nullptr && charms->size() == charm_count);
    for (std::size_t i = 0; i < charm_count && charms != nullptr; ++i) {
        ST_EXPECT(charms->find(charm_key(static_cast<CharmId>(i))) != nullptr);
    }
}

ST_TEST(gear_parse_starts_from_the_defaults_and_reads_the_file) {
    std::string text;
    ST_EXPECT(gear_test::read_file(gear_test::data_root() + "/gear.json", text));
    GearTuning t;                    // not the defaults: the loader must write every field
    t.staff[2].damage = -1.0f;
    CombatReport report;
    ST_EXPECT(parse_gear(text, t, report));
    ST_EXPECT(report.ok());
    ST_EXPECT_NEAR(t.staff[2].damage, 1.9f, 1e-6);
    ST_EXPECT_EQ(t.vessel[3].flames, 8);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::EmberCloak)].price, 150);
    CombatReport bad;
    GearTuning kept = gear_defaults();
    ST_EXPECT(!parse_gear("{ not json", kept, bad));
    ST_EXPECT(!bad.ok());
    ST_EXPECT_NEAR(kept.staff[4].damage, 3.2f, 1e-6);   // a refused file changes nothing
}

ST_TEST(gear_parse_reads_a_changed_value_and_refuses_bad_data) {
    const std::string text = gear_test::file_text();
    // a changed number and word are read
    {
        GearTuning t;
        CombatReport r;
        const std::string changed = gear_test::with(gear_test::with(text, "\"price\": [140, 1]", "\"price\": [150, 1]"),
                                                    "\"Kapat\"", "\"Kapa\"");
        ST_EXPECT(parse_gear(changed, t, r));
        ST_EXPECT_EQ(t.staff[2].price.sparks, 150);
        ST_EXPECT_STR(t.texts.close.tr, "Kapa");
    }
    // each of these is an error, and nothing is applied
    const std::vector<std::pair<std::string, std::string>> bad = {
        {"\"charm_slots\": 3", "\"charm_slots\": 4"},                               // more slots than the fight has
        {"\"fragments_per_core\": 3", "\"fragments_per_core\": 0"},
        {"\"fragments_per_core\": 3", "\"fragments_per_core\": 2.5"},              // not whole
        {"\"version\": 1", "\"version\": 2"},
        {"\"charm_slots\": 3", "\"charm_slots\": 3, \"spare\": 1"},                 // an unknown key
        {"\"price\": [60, 0]", "\"price\": [60, 0], \"weight\": 2"},                // unknown in a level
        {"\"price\": [60, 0]", "\"price\": [60]"},                                  // a price is [sparks, cores]
        {"\"price\": [60, 0]", "\"price\": [-60, 0]"},
        {"{\"damage\": 1.0, \"reach\": 0.0, \"flame\": \"copper\", \"price\": [0, 0]}",
         "{\"damage\": 1.0, \"reach\": 0.0, \"flame\": \"copper\", \"price\": [5, 0]}"},   // level 1 is free
        {"{\"flames\": 8, \"focus_steps\": 72, \"price\": [300, 1]}", "{\"flames\": 8, \"focus_steps\": 72, \"price\": [300, 1]}, "
                                                                    "{\"flames\": 9, \"focus_steps\": 60, \"price\": [400, 2]}"},   // 5 vessel levels
        {"\"flame\": \"amber\"", "\"flame\": \"Amber Glow\""},                      // not an id
        {"\"source\": \"found\",\n      \"found_in\": 2", "\"source\": \"found\",\n      \"found_in\": 2, \"price\": 10"},   // a found charm is not sold
        {"\"source\": \"bought\",\n      \"price\": 120", "\"source\": \"bought\",\n      \"price\": 120, \"found_in\": 1"},
        {"\"source\": \"bought\",\n      \"price\": 120", "\"source\": \"stolen\",\n      \"price\": 120"},
        {"\"found_in\": 2", "\"found_in\": 6"},
        {"\"strike_speed\": 0.75", "\"strike_speed\": 0.0"},
        {"\"parry_crit\": true", "\"parry_crit\": 1"},
        {"\"quick_mainspring\": {", "\"lucky_coin\": {\"name\": [\"a\", \"b\"]},\n    \"quick_mainspring\": {"},   // unknown charm
        {"\"title\": [\"At\xC3\xB6lye\", \"The Forge\"]", "\"title\": [\"At\xC3\xB6lye\"]"},                          // one language
        {"\"title\": [\"At\xC3\xB6lye\", \"The Forge\"]", "\"title\": [\"At\xC3\xB6lye\", \"\"]"},                     // an empty word
        {"\"why_owned\":", "\"why_lost\": [\"a\", \"b\"],\n    \"why_owned\":"},                                         // unknown text
    };
    for (const std::pair<std::string, std::string>& b : bad) {
        GearTuning t = gear_defaults();
        t.staff[1].damage = 9.0f;   // a marker: nothing is applied on a refusal
        CombatReport r;
        const bool ok = parse_gear(gear_test::with(text, b.first, b.second), t, r);
        ST_EXPECT(!ok);
        ST_EXPECT(!r.errors.empty());
        ST_EXPECT_NEAR(t.staff[1].damage, 9.0f, 1e-6);
        if (ok) std::fprintf(stderr, "    accepted: %s\n", b.second.c_str());
    }
}

ST_TEST(gear_parse_warns_and_keeps_the_default_for_a_missing_key) {
    const std::string text = gear_test::file_text();
    GearTuning t;
    CombatReport r;
    // a level's damage, a text and a charm's non-neutral effect left out: warned, the compiled values kept
    std::string cut2 = gear_test::with(text, "{\"damage\": 2.5, \"reach\": 0.45,", "{\"reach\": 0.45,");
    cut2 = gear_test::with(cut2, "    \"why_owned\": [\"Bu t\xC4\xB1ls\xC4\xB1m zaten sende.\", \"You already own this charm.\"],\n", "");
    cut2 = gear_test::with(cut2, ",\n      \"poise_mult\": 1.45", "");
    ST_EXPECT(parse_gear(cut2, t, r));
    ST_EXPECT(gear_test::has_message(r.warnings, "upgrades.staff.levels[3].damage"));
    ST_EXPECT(gear_test::has_message(r.warnings, "texts.why_owned"));
    ST_EXPECT(gear_test::has_message(r.warnings, "charms.heavy_hammer.poise_mult"));
    ST_EXPECT_STR(gear_tuning_diff(gear_defaults(), t), "");
    // a charm's neutral effect keys are optional: the file leaves most of them out without a warning
    ST_EXPECT(!gear_test::has_message(r.warnings, "charms.quick_mainspring.poise_mult"));
}

// ---- 8.1 what she gathers ----

ST_TEST(gear_8_1_three_fragments_make_a_core) {
    const GearTuning t = gear_defaults();
    Gear g;
    gear_add_loot(g, t, 0, 0, 2);
    ST_EXPECT_EQ(g.wallet.cores, 0);
    ST_EXPECT_EQ(g.wallet.fragments, 2);
    gear_add_loot(g, t, 0, 0, 1);   // the third fragment
    ST_EXPECT_EQ(g.wallet.cores, 1);
    ST_EXPECT_EQ(g.wallet.fragments, 0);
    gear_add_loot(g, t, 40, 1, 7);   // a keeper's 40 sparks and core, and seven fragments: two more cores, one left
    ST_EXPECT_EQ(g.wallet.sparks, 40);
    ST_EXPECT_EQ(g.wallet.cores, 4);
    ST_EXPECT_EQ(g.wallet.fragments, 1);
    gear_add_loot(g, t, -5, -1, -2);   // nothing is taken away by loot
    ST_EXPECT_EQ(g.wallet.sparks, 40);
    ST_EXPECT_EQ(g.wallet.cores, 4);
    ST_EXPECT_EQ(g.wallet.fragments, 1);
    gear_add_loot(g, t, 2000000000, 0, 0);   // a wallet never overflows
    ST_EXPECT_EQ(g.wallet.sparks, 999999999);
    GearTuning four = t;
    four.fragments_per_core = 4;   // the number is the data's
    Gear h;
    gear_add_loot(h, four, 0, 0, 3);
    ST_EXPECT_EQ(h.wallet.cores, 0);
    gear_add_loot(h, four, 0, 0, 1);
    ST_EXPECT_EQ(h.wallet.cores, 1);
}

// ---- 8.2 the forge's three lines ----

ST_TEST(gear_8_2_every_price_of_every_line_and_its_refusal) {
    const GearTuning t = gear_defaults();
    for (std::size_t li = 0; li < upgrade_line_count; ++li) {
        const UpgradeLine line = static_cast<UpgradeLine>(li);
        const std::int32_t levels = gear_line_levels(line);
        ST_EXPECT_EQ(levels, li == 0 ? 5 : 4);
        for (std::int32_t level = 1; level < levels; ++level) {
            const std::size_t next = static_cast<std::size_t>(level);
            const Price p = li == 0 ? t.staff[next].price : (li == 1 ? t.vessel[next].price : t.shell[next].price);
            Gear g;
            g.levels[li] = level;
            // one spark short
            g.wallet.sparks = p.sparks - 1;
            g.wallet.cores = p.cores;
            GearRefusal why = GearRefusal::None;
            ST_EXPECT(!gear_buy_upgrade(g, t, line, &why));
            ST_EXPECT(why == GearRefusal::NeedSparks);
            ST_EXPECT_EQ(g.levels[li], level);
            ST_EXPECT_EQ(g.wallet.sparks, p.sparks - 1);
            if (p.cores > 0) {
                // one core short; both short
                g.wallet.sparks = p.sparks;
                g.wallet.cores = p.cores - 1;
                ST_EXPECT(gear_upgrade_refusal(g, t, line) == GearRefusal::NeedCores);
                g.wallet.sparks = p.sparks - 1;
                ST_EXPECT(gear_upgrade_refusal(g, t, line) == GearRefusal::NeedBoth);
            }
            // exactly enough: bought, the wallet empty, the next level had
            g.wallet.sparks = p.sparks;
            g.wallet.cores = p.cores;
            ST_EXPECT(gear_upgrade_refusal(g, t, line) == GearRefusal::None);
            ST_EXPECT(gear_buy_upgrade(g, t, line, &why));
            ST_EXPECT(why == GearRefusal::None);
            ST_EXPECT_EQ(g.levels[li], level + 1);
            ST_EXPECT_EQ(g.wallet.sparks, 0);
            ST_EXPECT_EQ(g.wallet.cores, 0);
        }
        Gear top;
        top.levels[li] = levels;
        top.wallet.sparks = 100000;
        top.wallet.cores = 99;
        GearRefusal why = GearRefusal::None;
        ST_EXPECT(!gear_buy_upgrade(top, t, line, &why));
        ST_EXPECT(why == GearRefusal::MaxLevel);
        ST_EXPECT_EQ(top.wallet.sparks, 100000);
    }
    // 8.2's prices spelled out: level 3 and up need cores
    Gear g;
    g.wallet.sparks = 1000;
    ST_EXPECT(gear_buy_upgrade(g, t, UpgradeLine::Staff));   // 60
    ST_EXPECT(gear_upgrade_refusal(g, t, UpgradeLine::Staff) == GearRefusal::NeedCores);   // 140 + 1
    ST_EXPECT_EQ(g.wallet.sparks, 940);
    // the whole way to the top of every line costs 880 + 4, 540 + 2, 480 + 2
    Gear all;
    all.wallet.sparks = 880 + 540 + 480;
    all.wallet.cores = 8;
    for (std::int32_t i = 0; i < 4; ++i) ST_EXPECT(gear_buy_upgrade(all, t, UpgradeLine::Staff));
    for (std::int32_t i = 0; i < 3; ++i) ST_EXPECT(gear_buy_upgrade(all, t, UpgradeLine::Vessel));
    for (std::int32_t i = 0; i < 3; ++i) ST_EXPECT(gear_buy_upgrade(all, t, UpgradeLine::Shell));
    ST_EXPECT_EQ(all.wallet.sparks, 0);
    ST_EXPECT_EQ(all.wallet.cores, 0);
}

ST_TEST(gear_8_2_every_level_is_what_the_fight_reads) {
    const GearTuning t = gear_defaults();
    const float damage[] = {1.0f, 1.4f, 1.9f, 2.5f, 3.2f};
    const float reach[] = {0.0f, 0.15f, 0.3f, 0.45f, 0.6f};
    for (std::int32_t l = 1; l <= 5; ++l) {
        Gear g;
        g.levels[0] = l;
        const CombatMods m = gear_mods(g, t);
        ST_EXPECT_EQ(m.staff_level, l);
        ST_EXPECT_NEAR(m.staff_damage, damage[l - 1], 1e-6);
        ST_EXPECT_NEAR(m.reach_add, reach[l - 1], 1e-6);
    }
    const std::int32_t flames[] = {5, 6, 7, 8};
    const std::int32_t focus[] = {102, 94, 84, 72};
    const float shell_damage[] = {2.0f, 3.0f, 4.0f, 5.0f};
    const float shell_poise[] = {3.0f, 4.0f, 5.0f, 6.0f};
    const std::int32_t cooldown[] = {336, 276, 228, 180};
    const std::int32_t shield[] = {3000, 2640, 2280, 1920};
    for (std::int32_t l = 1; l <= 4; ++l) {
        Gear g;
        g.levels[1] = l;
        g.levels[2] = l;
        const CombatMods m = gear_mods(g, t);
        ST_EXPECT_EQ(m.vessel_level, l);
        ST_EXPECT_EQ(m.max_flames, flames[l - 1]);
        ST_EXPECT_EQ(m.focus_steps, focus[l - 1]);
        const ShellStats s = gear_shell(g, t);
        ST_EXPECT_EQ(s.level, l);
        ST_EXPECT_NEAR(s.damage, shell_damage[l - 1], 1e-6);
        ST_EXPECT_NEAR(s.poise, shell_poise[l - 1], 1e-6);
        ST_EXPECT_EQ(s.cooldown_steps, cooldown[l - 1]);
        ST_EXPECT_EQ(s.shield_steps, shield[l - 1]);
        ST_EXPECT_NEAR(s.gather_radius, 0.0f, 1e-6);   // Lokum's own 6 m
    }
    // a hand-edited level out of range is clamped, never read past the table
    Gear wild;
    wild.levels = {9, -3, 7};
    const CombatMods m = gear_mods(wild, t);
    ST_EXPECT_EQ(m.staff_level, 5);
    ST_EXPECT_EQ(m.vessel_level, 1);
    ST_EXPECT_EQ(gear_shell(wild, t).level, 4);
}

ST_TEST(gear_mods_are_what_she_owns_and_wears) {
    const GearTuning t = gear_defaults();
    Gear g;
    CombatMods m = gear_mods(g, t);
    ST_EXPECT_EQ(m.max_flames, 5);
    ST_EXPECT_NEAR(m.staff_damage, 1.0f, 1e-6);
    ST_EXPECT_EQ(m.focus_steps, 102);
    g.levels = {3, 4, 2};
    g.charms_owned = charm_bit(CharmId::QuickMainspring) | charm_bit(CharmId::SparkMagnet) | charm_bit(CharmId::HeavyHammer);
    g.worn = {static_cast<std::int32_t>(CharmId::QuickMainspring), static_cast<std::int32_t>(CharmId::SparkMagnet), -1};
    m = gear_mods(g, t);
    ST_EXPECT_NEAR(m.staff_damage, 1.9f, 1e-6);
    ST_EXPECT_NEAR(m.reach_add, 0.30f, 1e-6);
    ST_EXPECT_EQ(m.max_flames, 8);
    ST_EXPECT_EQ(m.focus_steps, 72);
    ST_EXPECT_NEAR(m.strike_speed, 0.75f, 1e-6);
    ST_EXPECT_EQ(m.combo_window_add, 6);
    ST_EXPECT_NEAR(m.spark_mult, 1.4f, 1e-6);
    ST_EXPECT_NEAR(m.draw_radius, 3.0f, 1e-6);
    ST_EXPECT_NEAR(m.lokum_gather_radius, 14.0f, 1e-6);
    ST_EXPECT_NEAR(m.poise_mult, 1.0f, 1e-6);           // the hammer is owned, not worn
    ST_EXPECT(mods_wear(m, CharmId::SparkMagnet));
    const ShellStats s = gear_shell(g, t);
    ST_EXPECT_EQ(s.level, 2);
    ST_EXPECT_NEAR(s.damage, 3.0f, 1e-6);
    ST_EXPECT_EQ(s.cooldown_steps, 276);
    ST_EXPECT_NEAR(s.gather_radius, 14.0f, 1e-6);
}

// ---- 8.3 the charms ----

ST_TEST(gear_8_3_every_charm_alone_is_its_effect) {
    const GearTuning t = gear_defaults();
    const CombatMods none = gear_mods(Gear{}, t);
    for (std::size_t i = 0; i < charm_count; ++i) {
        const CharmId c = static_cast<CharmId>(i);
        Gear g;
        g.charms_owned = charm_bit(c);
        g.worn = {static_cast<std::int32_t>(c), -1, -1};
        const CombatMods m = gear_mods(g, t);
        ST_EXPECT_EQ(m.charms, charm_bit(c));
        const bool quick = c == CharmId::QuickMainspring;
        const bool mirror = c == CharmId::MirrorGear;
        const bool cloak = c == CharmId::EmberCloak;
        const bool hammer = c == CharmId::HeavyHammer;
        const bool magnet = c == CharmId::SparkMagnet;
        const bool bell = c == CharmId::LastBreathBell;
        // Hizli Zemberek: strikes 25 % faster, the combo window +6 steps
        ST_EXPECT_NEAR(m.strike_speed, quick ? 0.75f : 1.0f, 1e-6);
        ST_EXPECT_EQ(m.combo_window_add, quick ? 6 : 0);
        // Ayna Dislisi: the parry window +4 steps, x2 energy, the next hit critical x2
        ST_EXPECT_EQ(m.parry_window_add, mirror ? 4 : 0);
        ST_EXPECT_NEAR(m.parry_energy_mult, mirror ? 2.0f : 1.0f, 1e-6);
        ST_EXPECT(m.parry_crit == mirror);
        ST_EXPECT_NEAR(m.crit_mult, 2.0f, 1e-6);
        // Kor Pelerini: the dash's cooldown -30 %, a dash through a foe singes it (1 damage, stun 0.4 s)
        ST_EXPECT_NEAR(m.dash_cooldown_mult, cloak ? 0.7f : 1.0f, 1e-6);
        ST_EXPECT(m.dash_singe == cloak);
        ST_EXPECT_NEAR(m.singe_damage, 1.0f, 1e-6);
        ST_EXPECT_EQ(m.singe_stun_steps, 48);
        // Agir Cekic Carki: poise damage +45 %
        ST_EXPECT_NEAR(m.poise_mult, hammer ? 1.45f : 1.0f, 1e-6);
        // Kivilcim Miknatisi: +40 % sparks, she draws them within 3 m, Lokum within 14 m
        ST_EXPECT_NEAR(m.spark_mult, magnet ? 1.4f : 1.0f, 1e-6);
        ST_EXPECT_NEAR(m.draw_radius, magnet ? 3.0f : none.draw_radius, 1e-6);
        ST_EXPECT_NEAR(m.lokum_gather_radius, magnet ? 14.0f : 0.0f, 1e-6);
        ST_EXPECT_NEAR(gear_shell(g, t).gather_radius, magnet ? 14.0f : 0.0f, 1e-6);
        // Son Nefes Cani: at 1 - 2 flames +45 % damage and a gold aura
        ST_EXPECT(m.last_breath == bell);
        ST_EXPECT_EQ(m.last_breath_flames, 2);
        ST_EXPECT_NEAR(m.last_breath_mult, 1.45f, 1e-6);
        // nothing of the levels changes
        ST_EXPECT_NEAR(m.staff_damage, none.staff_damage, 1e-6);
        ST_EXPECT_EQ(m.max_flames, none.max_flames);
    }
    ST_EXPECT_NEAR(none.draw_radius, 1.2f, 1e-6);
}

ST_TEST(gear_8_3_three_slots) {
    const GearTuning t = gear_defaults();
    Gear g;
    GearRefusal why = GearRefusal::None;
    ST_EXPECT(!gear_wear_charm(g, t, CharmId::QuickMainspring, &why));   // not owned
    ST_EXPECT(why == GearRefusal::NotOwned);
    g.charms_owned = 0x3Fu;   // all six
    ST_EXPECT(gear_wear_charm(g, t, CharmId::QuickMainspring, &why));
    ST_EXPECT(gear_wear_charm(g, t, CharmId::EmberCloak, &why));
    ST_EXPECT(gear_wear_charm(g, t, CharmId::EmberCloak, &why));   // worn already: still worn, no second slot
    ST_EXPECT(gear_wear_charm(g, t, CharmId::SparkMagnet, &why));
    ST_EXPECT(why == GearRefusal::None);
    ST_EXPECT(!gear_wear_charm(g, t, CharmId::HeavyHammer, &why));   // the fourth
    ST_EXPECT(why == GearRefusal::SlotsFull);
    ST_EXPECT(!gear_wears(g, CharmId::HeavyHammer));
    ST_EXPECT(gear_take_off_charm(g, CharmId::EmberCloak));
    ST_EXPECT(!gear_take_off_charm(g, CharmId::EmberCloak));        // not worn any more
    ST_EXPECT(gear_wear_charm(g, t, CharmId::HeavyHammer, &why));    // into the freed slot
    ST_EXPECT_EQ(g.worn[1], static_cast<std::int32_t>(CharmId::HeavyHammer));
    const CombatMods m = gear_mods(g, t);
    ST_EXPECT_EQ(m.charms, charm_bit(CharmId::QuickMainspring) | charm_bit(CharmId::HeavyHammer) | charm_bit(CharmId::SparkMagnet));
    // fewer slots in the data: the third is not used
    GearTuning two = t;
    two.charm_slots = 2;
    Gear h;
    h.charms_owned = 0x3Fu;
    ST_EXPECT(gear_wear_charm(h, two, CharmId::QuickMainspring));
    ST_EXPECT(gear_wear_charm(h, two, CharmId::MirrorGear));
    ST_EXPECT(!gear_wear_charm(h, two, CharmId::EmberCloak, &why));
    ST_EXPECT(why == GearRefusal::SlotsFull);
    h.worn[2] = static_cast<std::int32_t>(CharmId::EmberCloak);   // a third slot written by hand counts for nothing
    ST_EXPECT(!gear_mods(h, two).dash_singe);
    // a charm worn but not owned, or worn twice, counts once at most
    Gear odd;
    odd.charms_owned = charm_bit(CharmId::HeavyHammer);
    odd.worn = {static_cast<std::int32_t>(CharmId::HeavyHammer), static_cast<std::int32_t>(CharmId::HeavyHammer),
                static_cast<std::int32_t>(CharmId::QuickMainspring)};
    const CombatMods om = gear_mods(odd, t);
    ST_EXPECT_NEAR(om.poise_mult, 1.45f, 1e-6);
    ST_EXPECT_NEAR(om.strike_speed, 1.0f, 1e-6);
}

ST_TEST(gear_8_3_found_charms_are_not_sold_and_bought_ones_cost_sparks) {
    const GearTuning t = gear_defaults();
    Gear g;
    g.wallet.sparks = 1000;
    GearRefusal why = GearRefusal::None;
    for (const CharmId c : {CharmId::MirrorGear, CharmId::HeavyHammer, CharmId::LastBreathBell}) {
        ST_EXPECT(!gear_buy_charm(g, t, c, &why));
        ST_EXPECT(why == GearRefusal::FoundOnly);
    }
    ST_EXPECT_EQ(g.wallet.sparks, 1000);
    ST_EXPECT(gear_find_charm(g, CharmId::MirrorGear));    // found in chapter II's dungeon
    ST_EXPECT(!gear_find_charm(g, CharmId::MirrorGear));   // found before
    ST_EXPECT(gear_owns(g, CharmId::MirrorGear));
    ST_EXPECT(gear_charm_refusal(g, t, CharmId::MirrorGear) == GearRefusal::Owned);
    const std::int32_t prices[] = {120, 150, 90};
    const CharmId bought[] = {CharmId::QuickMainspring, CharmId::EmberCloak, CharmId::SparkMagnet};
    for (std::size_t i = 0; i < 3; ++i) {
        Gear poor;
        poor.wallet.sparks = prices[i] - 1;
        ST_EXPECT(!gear_buy_charm(poor, t, bought[i], &why));
        ST_EXPECT(why == GearRefusal::NeedSparks);
        poor.wallet.sparks = prices[i];
        ST_EXPECT(gear_buy_charm(poor, t, bought[i], &why));
        ST_EXPECT_EQ(poor.wallet.sparks, 0);
        ST_EXPECT(gear_owns(poor, bought[i]));
        ST_EXPECT(!gear_wears(poor, bought[i]));   // buying is not wearing (the forge's page wears it when a slot is free)
        ST_EXPECT(!gear_buy_charm(poor, t, bought[i], &why));
        ST_EXPECT(why == GearRefusal::Owned);
    }
}

ST_TEST(gear_10_abilities_and_8_4_chapter_progress) {
    Gear g;
    gear_grant_ability(g, AbilityId::SunSlam);
    ST_EXPECT(gear_has_ability(g, AbilityId::SunSlam));
    ST_EXPECT(!gear_has_ability(g, AbilityId::Seal));
    ST_EXPECT(mods_have(gear_mods(g, gear_defaults()), AbilityId::SunSlam));
    gear_set_checkpoint(g, 2, "post_4");
    gear_set_checkpoint(g, 0, "nowhere");   // out of range: ignored
    gear_set_checkpoint(g, 6, "nowhere");
    ST_EXPECT_STR(g.chapters[1].checkpoint, "post_4");
    gear_mark_keeper(g, 5);
    gear_mark_guardian(g, 1);
    ST_EXPECT(g.chapters[4].keeper_beaten && !g.chapters[4].guardian_beaten);
    ST_EXPECT(g.chapters[0].guardian_beaten && !g.chapters[0].keeper_beaten);
    ST_EXPECT(gear_mark_niche(g, 3, "niche_roof"));
    ST_EXPECT(!gear_mark_niche(g, 3, "niche_roof"));   // found before
    ST_EXPECT(gear_mark_niche(g, 3, "niche_cellar"));
    ST_EXPECT(!gear_mark_niche(g, 9, "x"));
    ST_EXPECT(!gear_mark_niche(g, 3, ""));
    ST_EXPECT_EQ(static_cast<std::int32_t>(g.chapters[2].niches.size()), 2);
}

ST_TEST(gear_digest_sees_every_field) {
    const Gear base = gear_test::rich_gear();
    const std::uint64_t d = gear_digest(base);
    ST_EXPECT_EQ(gear_digest(gear_test::rich_gear()), d);
    std::vector<Gear> changed(10, base);
    changed[0].wallet.sparks += 1;
    changed[1].wallet.cores += 1;
    changed[2].wallet.fragments = 0;
    changed[3].levels[1] = 3;
    changed[4].charms_owned |= charm_bit(CharmId::EmberCloak);
    changed[5].worn[1] = static_cast<std::int32_t>(CharmId::SparkMagnet);
    changed[6].abilities |= ability_bit(AbilityId::Seal);
    changed[7].chapters[2].checkpoint = "ground_8";
    changed[8].chapters[4].keeper_beaten = true;
    changed[9].chapters[0].niches.push_back("niche_3");
    for (const Gear& g : changed) {
        ST_EXPECT(gear_digest(g) != d);
        ST_EXPECT(!gear_equal(g, base));
    }
}

// ---- 8.2 the forge's page ----

ST_TEST(gear_text_is_turkish_first) {
    Bilingual b;
    b.tr = "Kapat";
    b.en = "Close";
    ST_EXPECT_STR(gear_text(b, ForgeLanguage::TurkishFirst), "Kapat \xC2\xB7 Close");
    ST_EXPECT_STR(gear_text(b, ForgeLanguage::English), "Close");
    ST_EXPECT_STR(gear_format("{n} / {max}", {{"n", "2"}, {"max", "5"}}), "2 / 5");
    ST_EXPECT_STR(gear_number(static_cast<double>(1.4f), 2, true), "1,4");   // a float of the data, as the page writes it
    ST_EXPECT_STR(gear_number(static_cast<double>(1.4f), 2, false), "1.4");
    ST_EXPECT_STR(gear_number(94.0 / 120.0, 2, true), "0,78");
    ST_EXPECT_STR(gear_number(22.0, 1, true), "22");
    ST_EXPECT_STR(gear_roman(2), "II");
    ST_EXPECT_STR(gear_roman(4), "IV");
    ST_EXPECT_STR(gear_roman(7), "7");
}

ST_TEST(gear_forge_page_lines_in_both_languages) {
    const GearTuning t = gear_defaults();
    Gear g;
    ForgePage p;
    forge_open(p, g, t, ForgePlace::Lamp, ForgeLanguage::TurkishFirst);
    ST_EXPECT(p.open);
    ST_EXPECT_EQ(static_cast<std::int32_t>(p.rows.size()), 10);   // three lines, six charms, close
    ST_EXPECT_EQ(p.selected, 0);
    ST_EXPECT_STR(p.title, "At\xC3\xB6lye \xC2\xB7 The Forge");
    ST_EXPECT_STR(p.wallet, "0 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m, 0 \xC3\xA7" "ekirdek, 0/3 par\xC3\xA7" "a \xC2\xB7 Sparks 0, cores 0, fragments 0/3");
    ST_EXPECT_STR(p.slots, "Yuvalar 0 / 3 \xC2\xB7 Slots 0 / 3");
    const ForgeRow staff = p.rows[0];
    ST_EXPECT(staff.kind == ForgeRowKind::Upgrade && staff.index == 0);
    ST_EXPECT_STR(staff.name, "Saat Asas\xC4\xB1 \xC2\xB7 The Clock Staff");
    ST_EXPECT_STR(staff.level, "Sv. 1 / 5 \xC2\xB7 Lv. 1 / 5");
    ST_EXPECT_STR(staff.price, "60 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m \xC2\xB7 60 sparks");
    ST_EXPECT_STR(staff.next, "Sonraki seviye: vuru\xC5\x9F 1,4, erim +0,15 m \xC2\xB7 Next level: damage 1.4, reach +0.15 m");
    ST_EXPECT(!staff.can_act);
    ST_EXPECT(staff.refusal == GearRefusal::NeedSparks);
    ST_EXPECT_STR(staff.reason, "K\xC4\xB1v\xC4\xB1lc\xC4\xB1m yetmiyor: 60 gerekli, 0 var. \xC2\xB7 Not enough sparks: 60 needed, you have 0.");
    ST_EXPECT_STR(p.reason, staff.reason);
    ST_EXPECT_STR(p.rows[1].next, "Sonraki seviye: 6 alev, odak 0,78 sn \xC2\xB7 Next level: 6 flames, focus 0.78 s");
    ST_EXPECT_STR(p.rows[2].next, "Sonraki seviye: kabuk vuru\xC5\x9Fu 3, d\xC3\xB6n\xC3\xBC\xC5\x9F 2,3 sn, alt\xC4\xB1n kabuk 22 sn'de bir"
                                  " \xC2\xB7 Next level: shell damage 3, back in 2.3 s, a golden shell every 22 s");
    const ForgeRow quick = gear_test::row_of(p, ForgeRowKind::Charm, static_cast<std::int32_t>(CharmId::QuickMainspring));
    ST_EXPECT_STR(quick.name, "H\xC4\xB1zl\xC4\xB1 Zemberek \xC2\xB7 Quick Mainspring");
    ST_EXPECT_STR(quick.price, "120 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m \xC2\xB7 120 sparks");
    ST_EXPECT_STR(quick.state, "");
    const ForgeRow mirror = gear_test::row_of(p, ForgeRowKind::Charm, static_cast<std::int32_t>(CharmId::MirrorGear));
    ST_EXPECT_STR(mirror.state, "II. b\xC3\xB6l\xC3\xBCmde bulunur \xC2\xB7 Found in chapter II");
    ST_EXPECT_STR(mirror.price, "");
    ST_EXPECT(mirror.refusal == GearRefusal::FoundOnly);
    ST_EXPECT_STR(mirror.reason, "Bu t\xC4\xB1ls\xC4\xB1m sat\xC4\xB1lmaz: II. b\xC3\xB6l\xC3\xBCmde bulunur. \xC2\xB7 "
                                 "This charm is not sold: it is found in chapter II.");
    ST_EXPECT_STR(p.rows[9].name, "Kapat \xC2\xB7 Close");
    ST_EXPECT(p.rows[9].kind == ForgeRowKind::Close && p.rows[9].can_act);
    // a price with one core, with two; the last level
    g.levels[0] = 2;
    g.wallet.sparks = 50;
    forge_refresh(p, g, t);
    ST_EXPECT_STR(p.rows[0].price, "140 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m + 1 \xC3\xA7" "ekirdek \xC2\xB7 140 sparks + 1 core");
    ST_EXPECT(p.rows[0].refusal == GearRefusal::NeedBoth);
    ST_EXPECT_STR(p.rows[0].reason, "K\xC4\xB1v\xC4\xB1lc\xC4\xB1m da zemberek \xC3\xA7" "ekirde\xC4\x9Fi de yetmiyor: 140 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m ve 1 "
                                    "\xC3\xA7" "ekirdek gerekli; 50 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m, 0 \xC3\xA7" "ekirdek var. \xC2\xB7 Not enough sparks or "
                                    "mainspring cores: needed 140 and 1, you have 50 and 0.");
    g.levels[0] = 4;
    g.wallet.sparks = 500;
    forge_refresh(p, g, t);
    ST_EXPECT_STR(p.rows[0].price, "420 k\xC4\xB1v\xC4\xB1lc\xC4\xB1m + 2 \xC3\xA7" "ekirdek \xC2\xB7 420 sparks + 2 cores");
    ST_EXPECT(p.rows[0].refusal == GearRefusal::NeedCores);
    ST_EXPECT_STR(p.rows[0].reason, "Zemberek \xC3\xA7" "ekirde\xC4\x9Fi yetmiyor: 2 gerekli, 0 var. \xC2\xB7 Not enough mainspring cores: 2 "
                                    "needed, you have 0.");
    g.levels[0] = 5;
    forge_refresh(p, g, t);
    ST_EXPECT_STR(p.rows[0].level, "Sv. 5 / 5 \xC2\xB7 Lv. 5 / 5");
    ST_EXPECT_STR(p.rows[0].price, "En y\xC3\xBCksek seviye \xC2\xB7 Highest level");
    ST_EXPECT_STR(p.rows[0].next, "");
    ST_EXPECT_STR(p.rows[0].reason, "Bu zaten en y\xC3\xBCksek seviye. \xC2\xB7 This is already the highest level.");
    // English only
    ForgePage en;
    forge_open(en, Gear{}, t, ForgePlace::Townsperson, ForgeLanguage::English);
    ST_EXPECT_STR(en.title, "The Forge");
    ST_EXPECT_STR(en.wallet, "Sparks 0, cores 0, fragments 0/3");
    ST_EXPECT_STR(en.rows[0].next, "Next level: damage 1.4, reach +0.15 m");
    ST_EXPECT_STR(en.rows[0].reason, "Not enough sparks: 60 needed, you have 0.");
    ST_EXPECT_STR(en.help, "W/S: choose; Enter or left click: buy, wear or take off; Esc or right click: close");
}

ST_TEST(gear_forge_page_selects_buys_wears_and_closes) {
    const GearTuning t = gear_defaults();
    Gear g;
    g.wallet.sparks = 300;
    ForgePage p;
    forge_open(p, g, t, ForgePlace::Townsperson, ForgeLanguage::TurkishFirst);
    // up from the first row wraps to Close, down wraps back
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Up) == ForgeAction::Moved);
    ST_EXPECT_EQ(p.selected, 9);
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Down) == ForgeAction::Moved);
    ST_EXPECT_EQ(p.selected, 0);
    // Enter on the staff buys level 2 (60)
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Bought);
    ST_EXPECT_EQ(g.levels[0], 2);
    ST_EXPECT_EQ(g.wallet.sparks, 240);
    ST_EXPECT_STR(p.rows[0].level, "Sv. 2 / 5 \xC2\xB7 Lv. 2 / 5");   // the page is rebuilt
    ST_EXPECT_EQ(p.selected, 0);                                      // and keeps its selection
    // Enter again: level 3 needs a core (the sparks are there)
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Refused);
    ST_EXPECT_EQ(g.levels[0], 2);
    ST_EXPECT(p.rows[0].refusal == GearRefusal::NeedCores);
    ST_EXPECT_STR(p.reason, "Zemberek \xC3\xA7" "ekirde\xC4\x9Fi yetmiyor: 1 gerekli, 0 var. \xC2\xB7 Not enough mainspring cores: 1 needed, "
                            "you have 0.");
    // down to Hizli Zemberek (row 3): bought and worn at once
    for (std::int32_t i = 0; i < 3; ++i) forge_key(p, g, t, ForgeKey::Down);
    ST_EXPECT_EQ(p.selected, 3);
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Bought);
    ST_EXPECT(gear_owns(g, CharmId::QuickMainspring) && gear_wears(g, CharmId::QuickMainspring));
    ST_EXPECT_EQ(g.wallet.sparks, 120);
    ST_EXPECT_STR(p.rows[3].state, "Tak\xC4\xB1l\xC4\xB1 \xC2\xB7 Worn");
    ST_EXPECT_STR(p.slots, "Yuvalar 1 / 3 \xC2\xB7 Slots 1 / 3");
    ST_EXPECT_NEAR(gear_mods(g, t).strike_speed, 0.75f, 1e-6);
    // Enter on a worn charm takes it off; again puts it back on
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::TookOff);
    ST_EXPECT(!gear_wears(g, CharmId::QuickMainspring));
    ST_EXPECT_STR(p.rows[3].state, "Sende \xC2\xB7 Owned");
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Wore);
    ST_EXPECT(gear_wears(g, CharmId::QuickMainspring));
    // a found charm: refused with its chapter
    forge_key(p, g, t, ForgeKey::Down);
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Refused);
    ST_EXPECT(p.reason.find("II") != std::string::npos);
    // slots full: owned but not worn is refused with the slots' reason
    g.charms_owned = 0x3Fu;
    g.worn = {0, 2, 4};
    forge_refresh(p, g, t);
    ST_EXPECT_EQ(p.selected, 4);   // Ayna Dislisi, now owned
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Refused);
    ST_EXPECT(p.rows[4].refusal == GearRefusal::SlotsFull);
    ST_EXPECT_STR(p.reason, "B\xC3\xBCt\xC3\xBCn yuvalar dolu: \xC3\xB6nce birini \xC3\xA7\xC4\xB1kar. \xC2\xB7 Every slot is full: take one off first.");
    // the Close row and the close key; a closed page does nothing
    p.selected = 9;
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Closed);
    ST_EXPECT(!p.open);
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::None);
    forge_open(p, g, t, ForgePlace::Lamp, ForgeLanguage::English);
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Close) == ForgeAction::Closed);
    ST_EXPECT(!p.open);
}

ST_TEST(gear_forge_book_page_away_from_a_forge_only_shows) {
    const GearTuning t = gear_defaults();
    Gear g;
    g.wallet.sparks = 1000;
    g.wallet.cores = 5;
    g.charms_owned = charm_bit(CharmId::QuickMainspring);
    g.worn = {0, -1, -1};
    ForgePage p;
    forge_open(p, g, t, ForgePlace::Book, ForgeLanguage::TurkishFirst);
    for (const ForgeRow& r : p.rows) {
        if (r.kind == ForgeRowKind::Close) continue;
        ST_EXPECT(!r.can_act);
        ST_EXPECT(r.refusal == GearRefusal::NotAtForge);
    }
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Refused);
    ST_EXPECT_EQ(g.levels[0], 1);
    ST_EXPECT_EQ(g.wallet.sparks, 1000);
    ST_EXPECT_STR(p.reason, "Bunu yaln\xC4\xB1z at\xC3\xB6lyede yapabilirsin: bir kasabal\xC4\xB1n\xC4\xB1n yan\xC4\xB1nda ya da yanan bir "
                            "fenerin dibinde. \xC2\xB7 Only at the forge: beside a townsperson or at a lit lamp.");
    p.selected = 3;   // a worn charm is not taken off away from the forge either
    ST_EXPECT(forge_key(p, g, t, ForgeKey::Confirm) == ForgeAction::Refused);
    ST_EXPECT(gear_wears(g, CharmId::QuickMainspring));
}

// ---- 8.4 kept between sittings ----

ST_TEST(gear_8_4_round_trip) {
    const Gear g = gear_test::rich_gear();
    const std::string text = gear_progress_text("", g);
    ST_EXPECT(text.find("\"gear\"") != std::string::npos);
    Gear back;
    std::vector<std::string> log;
    ST_EXPECT(gear_from_progress_text(text, back, log));
    ST_EXPECT(log.empty());
    ST_EXPECT(gear_equal(back, g));
    ST_EXPECT_EQ(gear_digest(back), gear_digest(g));
    // the record's one line reads back equal too (a replay takes its gear from its record, never from the file)
    const std::string line = gear_record_text(g);
    ST_EXPECT(line.find('\n') == std::string::npos);
    Gear rec;
    std::vector<std::string> w;
    ST_EXPECT(gear_from_record_text(line, rec, w));
    ST_EXPECT(gear_equal(rec, g));
    ST_EXPECT(!gear_from_record_text("{gear", rec, w));
    ST_EXPECT(gear_equal(rec, Gear{}));
    // a fresh gear round-trips too
    Gear fresh;
    ST_EXPECT(gear_from_progress_text(gear_progress_text("", Gear{}), fresh, log));
    ST_EXPECT(gear_equal(fresh, Gear{}));
}

ST_TEST(gear_8_4_random_gears_round_trip) {
    Rng rng(2026u, 12u);
    for (std::int32_t round = 0; round < 300; ++round) {
        Gear g;
        g.wallet.sparks = rng.range_int(0, 999999);
        g.wallet.cores = rng.range_int(0, 40);
        g.wallet.fragments = rng.range_int(0, 2);
        g.levels = {rng.range_int(1, 5), rng.range_int(1, 4), rng.range_int(1, 4)};
        g.charms_owned = rng.below(64u);
        std::int32_t slot = 0;
        for (std::int32_t c = 0; c < 6 && slot < 3; ++c) {
            if ((g.charms_owned & (1u << static_cast<std::uint32_t>(c))) != 0u && rng.below(2u) == 0u) {
                g.worn[static_cast<std::size_t>(rng.below(3u))] = -1;   // holes anywhere
                g.worn[static_cast<std::size_t>(slot++)] = c;
            }
        }
        g.abilities = rng.below(32u);
        for (ChapterGear& c : g.chapters) {
            if (rng.below(2u) == 0u) c.checkpoint = "post_" + std::to_string(rng.below(40u));
            c.keeper_beaten = rng.below(2u) == 0u;
            c.guardian_beaten = rng.below(2u) == 0u;
            const std::uint32_t n = rng.below(4u);
            for (std::uint32_t k = 0; k < n; ++k) c.niches.push_back("niche_" + std::to_string(k));
        }
        Gear back;
        std::vector<std::string> log;
        const bool clean = gear_from_progress_text(gear_progress_text("{\"last_chapter\": 2}", g), back, log);
        ST_EXPECT(clean);
        ST_EXPECT(gear_equal(back, g));
        if (!clean || !gear_equal(back, g)) break;
    }
}

ST_TEST(gear_8_4_other_members_kept) {
    // the file the shell writes today (Shell/SunturnProbeDemo.cpp SaveFeelProgress), plus a member of a later version
    const std::string old_text =
        "{\n  \"last_chapter\": 3,\n  \"completed_mask\": 5,\n  \"memories_mask\": 12,\n  \"finale_seen\": 0,\n"
        "  \"best_sec\": [91.4, 0.0, 132.6, 0.0, 0.0],\n  \"later\": {\"x\": [1, \"two\", null]}\n}\n";
    const Gear g = gear_test::rich_gear();
    const std::string text = gear_progress_text(old_text, g);
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    ST_EXPECT_NEAR(root.find("last_chapter")->as_double(0.0), 3.0, 1e-9);
    ST_EXPECT_NEAR(root.find("completed_mask")->as_double(0.0), 5.0, 1e-9);
    ST_EXPECT_NEAR(root.find("memories_mask")->as_double(0.0), 12.0, 1e-9);
    ST_EXPECT_NEAR(root.find("finale_seen")->as_double(1.0), 0.0, 1e-9);
    const json::Value* best = root.find("best_sec");
    ST_EXPECT(best != nullptr && best->size() == 5u && best->at(0).as_double(0.0) == 91.4 && best->at(2).as_double(0.0) == 132.6);
    const json::Value* later = root.find("later");
    ST_EXPECT(later != nullptr && later->find("x") != nullptr && later->find("x")->size() == 3u);
    ST_EXPECT_STR(root.member(0).key, "last_chapter");   // the order of the file is kept, the gear comes last
    ST_EXPECT_STR(root.member(root.size() - 1).key, "gear");
    // writing again replaces the gear section in place (one "gear", the rest untouched)
    Gear more = g;
    more.wallet.sparks = 7;
    const std::string again = gear_progress_text(text, more);
    ST_EXPECT_EQ(again.find("\"gear\""), again.rfind("\"gear\""));
    Gear back;
    std::vector<std::string> log;
    ST_EXPECT(gear_from_progress_text(again, back, log));
    ST_EXPECT_EQ(back.wallet.sparks, 7);
    json::Value root2;
    ST_EXPECT(json::parse(again, root2, err));
    ST_EXPECT_NEAR(root2.find("last_chapter")->as_double(0.0), 3.0, 1e-9);
    ST_EXPECT_EQ(static_cast<std::int32_t>(root2.size()), static_cast<std::int32_t>(root.size()));
}

ST_TEST(gear_8_4_a_write_without_the_gear_keeps_it) {
    // the repair after the integration's review (finding 3): the shell wrote its progress text (SaveFeelProgress: the
    // chapter, the masks, the times) before it had read the gear, and the file lost the owner's gear. Written through
    // gear_progress_keep, the file's gear stays, exactly as it was; the new text's own members win.
    const std::string on_disk = gear_progress_text("{\"last_chapter\": 2, \"completed_mask\": 1}", gear_test::rich_gear());
    const std::string fresh = "{\n  \"last_chapter\": 3,\n  \"completed_mask\": 3,\n  \"memories_mask\": 0,\n  \"finale_seen\": 0,\n"
                              "  \"best_sec\": [0.0, 0.0, 0.0, 0.0, 0.0]\n}\n";
    const std::string kept = gear_progress_keep(fresh, on_disk);
    Gear back;
    std::vector<std::string> log;
    ST_EXPECT(gear_from_progress_text(kept, back, log));
    ST_EXPECT(gear_equal(back, gear_test::rich_gear()));
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(kept, root, err));
    ST_EXPECT_NEAR(root.find("last_chapter")->as_double(0.0), 3.0, 1e-9);
    ST_EXPECT_NEAR(root.find("completed_mask")->as_double(0.0), 3.0, 1e-9);
    ST_EXPECT_STR(root.member(0).key, "last_chapter");
    ST_EXPECT_STR(root.member(root.size() - 1).key, "gear");
    ST_EXPECT_EQ(kept.find("\"gear\""), kept.rfind("\"gear\""));
    // a text that keeps its own gear, a broken text, an old file without a gear (or broken, or none): as it is
    const std::string own = gear_progress_text(fresh, Gear{});
    ST_EXPECT_STR(gear_progress_keep(own, on_disk), own);
    ST_EXPECT_STR(gear_progress_keep("{ broken", on_disk), "{ broken");
    ST_EXPECT_STR(gear_progress_keep(fresh, "{\"last_chapter\": 1}"), fresh);
    ST_EXPECT_STR(gear_progress_keep(fresh, "{\"gear\": 5}"), fresh);
    ST_EXPECT_STR(gear_progress_keep(fresh, "{ broken"), fresh);
    ST_EXPECT_STR(gear_progress_keep(fresh, ""), fresh);
    // written again by the gear's own writer afterwards: one gear, the new one
    Gear more = gear_test::rich_gear();
    more.wallet.sparks = 3;
    const std::string again = gear_progress_text(kept, more);
    ST_EXPECT(gear_from_progress_text(again, back, log));
    ST_EXPECT_EQ(back.wallet.sparks, 3);
    ST_EXPECT_EQ(again.find("\"gear\""), again.rfind("\"gear\""));
}

ST_TEST(gear_8_4_broken_file_is_a_fresh_start) {
    const char* broken[] = {"", "   \n", "{", "[1, 2]", "\"text\"", "{\"last_chapter\": 2}", "{\"gear\": 5}",
                            "{\"gear\": [1]}", "\xEF\xBB\xBF{\"gear\":", "{\"gear\": {}} trailing"};
    for (const char* text : broken) {
        Gear g = gear_test::rich_gear();   // overwritten: a fresh start
        std::vector<std::string> log;
        ST_EXPECT(!gear_from_progress_text(text, g, log));
        ST_EXPECT(gear_equal(g, Gear{}));
        ST_EXPECT_EQ(static_cast<std::int32_t>(log.size()), 1);   // said in one log line
        ST_EXPECT(log.empty() || log[0].find("SunturnProgress.json") == 0u);
    }
    // a broken old text is replaced by just the gear
    const std::string text = gear_progress_text("{ broken", gear_test::rich_gear());
    json::Value root;
    json::ParseError err;
    ST_EXPECT(json::parse(text, root, err));
    ST_EXPECT_EQ(static_cast<std::int32_t>(root.size()), 1);
}

ST_TEST(gear_8_4_tolerates_unknown_and_broken_values) {
    const std::string text =
        "{\"gear\": {\"wallet\": {\"sparks\": -40, \"cores\": 2.5, \"fragments\": 1, \"gold\": 9},"
        " \"levels\": {\"staff\": 9, \"vessel\": \"two\", \"shell\": 2},"
        " \"charms\": [\"quick_mainspring\", \"lucky_coin\", 7, \"spark_magnet\"],"
        " \"worn\": [\"spark_magnet\", \"mirror_gear\", \"spark_magnet\", \"quick_mainspring\"],"
        " \"abilities\": [\"ember_dash\", \"flight\"],"
        " \"chapters\": [{\"checkpoint\": \"post_2\", \"keeper\": true, \"guardian\": \"yes\", \"niches\": [\"a\", \"a\", 3, \"b\"]},"
        "              {\"checkpoint\": 12}, 4],"
        " \"future\": {\"anything\": true}}}";
    Gear g;
    std::vector<std::string> log;
    ST_EXPECT(!gear_from_progress_text(text, g, log));   // something had to be defaulted ...
    ST_EXPECT(log.size() > 5u);                          // ... and each thing is said
    ST_EXPECT_EQ(g.wallet.sparks, 0);
    ST_EXPECT_EQ(g.wallet.cores, 2);                     // rounded down
    ST_EXPECT_EQ(g.wallet.fragments, 1);
    ST_EXPECT_EQ(g.levels[0], 5);                        // clamped
    ST_EXPECT_EQ(g.levels[1], 1);
    ST_EXPECT_EQ(g.levels[2], 2);
    ST_EXPECT_EQ(g.charms_owned, charm_bit(CharmId::QuickMainspring) | charm_bit(CharmId::SparkMagnet));
    ST_EXPECT_EQ(g.worn[0], static_cast<std::int32_t>(CharmId::SparkMagnet));
    ST_EXPECT_EQ(g.worn[1], -1);                         // not owned: taken off
    ST_EXPECT_EQ(g.worn[2], -1);                         // worn twice: taken off (and the fourth slot left out)
    ST_EXPECT_EQ(g.abilities, ability_bit(AbilityId::EmberDash));
    ST_EXPECT_STR(g.chapters[0].checkpoint, "post_2");
    ST_EXPECT(g.chapters[0].keeper_beaten && !g.chapters[0].guardian_beaten);
    ST_EXPECT_EQ(static_cast<std::int32_t>(g.chapters[0].niches.size()), 2);
    ST_EXPECT_STR(g.chapters[1].checkpoint, "");
    ST_EXPECT(gear_test::has_message(log, "levels.staff"));
    ST_EXPECT(gear_test::has_message(log, "mirror_gear is worn but not owned"));
    // what was read writes and reads back cleanly
    Gear again;
    std::vector<std::string> log2;
    ST_EXPECT(gear_from_progress_text(gear_progress_text(text, g), again, log2));
    ST_EXPECT(gear_equal(again, g));
}

ST_TEST(gear_8_4_corruption_fuzz_never_crashes) {
    const std::string good = gear_progress_text("{\"last_chapter\": 4, \"best_sec\": [1.5, 2, 3, 4, 5]}", gear_test::rich_gear());
    Rng rng(2026u, 13u);
    std::int32_t parsed = 0;
    for (std::int32_t round = 0; round < 1500; ++round) {
        std::string t = good;
        const std::uint32_t edits = 1 + rng.below(6u);
        for (std::uint32_t k = 0; k < edits && !t.empty(); ++k) {
            const std::size_t at = rng.below(static_cast<std::uint32_t>(t.size()));
            switch (rng.below(5u)) {
                case 0: t[at] = static_cast<char>(rng.below(256u)); break;
                case 1: t.erase(at, 1 + rng.below(12u)); break;
                case 2: t.insert(at, "{\"x\":[1e999,null,"); break;
                case 3: t.resize(at); break;
                default: t.insert(at, t.substr(at / 2, 1 + rng.below(30u))); break;
            }
        }
        Gear g;
        std::vector<std::string> log;
        if (gear_from_progress_text(t, g, log)) ++parsed;
        // whatever came in, the gear is sane ...
        ST_EXPECT(g.wallet.sparks >= 0 && g.wallet.cores >= 0 && g.wallet.fragments >= 0);
        ST_EXPECT(g.levels[0] >= 1 && g.levels[0] <= 5 && g.levels[1] >= 1 && g.levels[1] <= 4 && g.levels[2] >= 1 && g.levels[2] <= 4);
        for (std::size_t s = 0; s < g.worn.size(); ++s) {
            const std::int32_t w = g.worn[s];
            ST_EXPECT(w == -1 || (w >= 0 && w < 6 && gear_owns(g, static_cast<CharmId>(w))));
            for (std::size_t o = s + 1; o < g.worn.size(); ++o) ST_EXPECT(w == -1 || g.worn[o] != w);
        }
        // ... and writes a file that reads back to the same gear
        Gear again;
        std::vector<std::string> log2;
        ST_EXPECT(gear_from_progress_text(gear_progress_text(t, g), again, log2));
        ST_EXPECT(gear_equal(again, g));
    }
    ST_EXPECT(parsed > 0);
}

// ---- the sandbox: the forge's scripts ----

ST_TEST(gear_forge_scripts_pass_and_repeat) {
    for (const char* name : {"forge_mods.txt", "forge_buy.txt", "forge_page.txt", "forge_loot.txt", "crate_combo.txt"}) {
        std::string script;
        ST_EXPECT(gear_test::read_file(gear_test::script_path(name), script));
        stsandbox::SandboxOptions opt;
        stsandbox::SandboxResult a;
        stsandbox::SandboxResult b;
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, a));
        if (!a.ok) std::fprintf(stderr, "    %s: %s\n%s", name, a.error.c_str(), a.text.c_str());
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, b));
        ST_EXPECT_EQ(a.digest, b.digest);
        opt.data_dir = gear_test::data_root();   // the files give the same game as the compiled defaults
        stsandbox::SandboxResult c;
        ST_EXPECT(stsandbox::run_sandbox_script(script, opt, c));
        ST_EXPECT_EQ(c.digest, a.digest);
    }
}
