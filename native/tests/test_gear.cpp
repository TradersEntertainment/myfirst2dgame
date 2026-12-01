// test_gear.cpp - st_gear (owner: builder 3): the wallet, the forge's three lines, the charms, gear_mods, the forge's
// page, the save. The architecture pass wrote the smoke tests below (the design's numbers, the gear -> fight contract);
// builder 3 adds the rest, named by section of docs/design/REWORK_2026_12.md (gear_8_2_level_3_needs_a_core,
// gear_8_3_three_slots, gear_8_4_broken_file_is_a_fresh_start, gear_defaults_equal_file, ...).
// (The brief's test_gear_lokum.cpp is split into test_gear.cpp and test_lokum.cpp so builders 3 and 4 never edit one
// file.) Run alone: make -C native combat-test FILTER=gear
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <string>

#include "st_combat_types.h"
#include "st_gear.h"
#include "st_json.h"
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

}  // namespace gear_test

ST_TEST(gear_8_2_defaults_are_the_design) {
    const GearTuning t = gear_defaults();
    const float damage[] = {1.0f, 1.4f, 1.9f, 2.5f, 3.2f};
    const std::int32_t sparks[] = {0, 60, 140, 260, 420};
    const std::int32_t cores[] = {0, 0, 1, 1, 2};
    for (std::size_t i = 0; i < 5; ++i) {
        ST_EXPECT_NEAR(t.staff[i].damage, damage[i], 1e-6);
        ST_EXPECT_NEAR(t.staff[i].reach, 0.15f * static_cast<float>(i), 1e-6);
        ST_EXPECT_EQ(t.staff[i].price.sparks, sparks[i]);
        ST_EXPECT_EQ(t.staff[i].price.cores, cores[i]);
    }
    const std::int32_t flames[] = {5, 6, 7, 8};
    const std::int32_t focus[] = {102, 94, 84, 72};
    const std::int32_t cooldown[] = {336, 276, 228, 180};
    const std::int32_t shield[] = {3000, 2640, 2280, 1920};
    for (std::size_t i = 0; i < 4; ++i) {
        ST_EXPECT_EQ(t.vessel[i].flames, flames[i]);
        ST_EXPECT_EQ(t.vessel[i].focus_steps, focus[i]);
        ST_EXPECT_EQ(t.shell[i].cooldown_steps, cooldown[i]);
        ST_EXPECT_EQ(t.shell[i].shield_steps, shield[i]);
        ST_EXPECT_NEAR(t.shell[i].damage, 2.0f + static_cast<float>(i), 1e-6);
    }
    ST_EXPECT_EQ(t.fragments_per_core, 3);
    ST_EXPECT_EQ(t.charm_slots, 3);
    ST_EXPECT(t.charms[static_cast<std::size_t>(CharmId::QuickMainspring)].source == CharmSource::Bought);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::SparkMagnet)].price, 90);
    ST_EXPECT_EQ(t.charms[static_cast<std::size_t>(CharmId::MirrorGear)].found_in, 2);
    ST_EXPECT(!t.texts.title.tr.empty());
    ST_EXPECT(!t.texts.why_need_sparks.en.empty());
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

ST_TEST(gear_text_is_turkish_first) {
    Bilingual b;
    b.tr = "Kapat";
    b.en = "Close";
    ST_EXPECT_STR(gear_text(b, ForgeLanguage::TurkishFirst), "Kapat \xC2\xB7 Close");
    ST_EXPECT_STR(gear_text(b, ForgeLanguage::English), "Close");
    ST_EXPECT_STR(gear_format("{n} / {max}", {{"n", "2"}, {"max", "5"}}), "2 / 5");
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
