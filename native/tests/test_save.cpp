// test_save.cpp - M4: the save file. Round trips (settings, progress, the checkpoint snapshot with
// the hour-light's flames), tolerance (missing, extra, wrong-typed fields, old and new formats,
// the legacy `"flame": true`), and a corruption fuzz that must never crash (also under ASan).
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_json.h"
#include "st_rng.h"
#include "st_save.h"
#include "st_test.h"

using namespace st;

namespace {

ChapterSnapshot sample_snapshot() {
    ChapterSnapshot s;
    s.t = 29.4f;  // continuous time beyond 24 h
    s.vars = {{"ferry_side", 1.0f}, {"lamp_1", 0.0f}, {"ember", 0.35f}};
    s.fired = {{"crow", 1}};
    s.used = {{"perch_use", 2}};
    s.scripts_done = {"intro"};
    s.lale.seg = "s_pier";
    s.lale.s = 3.1f;
    s.lale.facing = -1.0f;
    s.lale.has_pos = true;
    s.lale.pos = {104.5f, 0.0f, 0.4f};
    s.lale.holding = "taper";
    s.lokum.mode = "sent";
    s.lokum.seg = "s_pier";
    s.lokum.s = 1.9f;
    s.lokum.spot = "paw_pot";
    s.lokum.flame.lit = true;
    s.lokum.flame.hour = 18.783f;
    s.lokum.flame.serial = 412;
    SaveFlame lantern;
    lantern.lit = true;
    lantern.hour = 18.783f;
    lantern.serial = 0;
    lantern.reach = 1.5f;
    s.flames = {{"grandpa_lantern", lantern}, {"lamp_70", SaveFlame{}}};
    SaveItem taper;
    taper.id = "taper";
    taper.where = "held";
    taper.has_flame = true;
    taper.flame.lit = true;
    taper.flame.hour = 18.783f;
    taper.flame.serial = 410;
    SaveItem key;
    key.id = "key";
    key.where = "home";
    s.items = {taper, key};
    s.slots = {{"peg_a", "gear_small"}, {"peg_b", ""}};
    s.poses = {{"gate", "open"}};
    s.actors = {{"boatman", "schedule"}};
    return s;
}

}  // namespace

ST_TEST(save_settings_progress_round_trip) {
    SaveData a;
    a.settings.language = "en";
    a.settings.voice_language = "tr";
    a.settings.subtitles = false;
    a.settings.quality = 2;
    a.settings.volume_music = 0.4f;
    a.settings.volume_voice = 0.7f;
    a.settings.on_twos = true;
    a.language_chosen = true;
    a.completed = {"prologue", "kapadokya"};
    a.lenses = {"dawn"};
    a.postcards = {"kapadokya"};
    a.sketches = {"kap_burner"};
    a.crossed = {"kapadokya"};
    a.chapter = "nil";
    a.checkpoint = "cp_ferry";
    a.snapshot = snapshot_to_json(sample_snapshot());
    const std::string text = save_to_text(a);
    SaveData b;
    std::vector<std::string> errors;
    ST_EXPECT(save_from_text(text, b, errors));
    ST_EXPECT(errors.empty());
    ST_EXPECT_STR(b.settings.language, "en");
    ST_EXPECT_STR(b.settings.voice_language, "tr");
    ST_EXPECT(!b.settings.subtitles);
    ST_EXPECT_EQ(b.settings.quality, 2);
    ST_EXPECT_NEAR(b.settings.volume_music, 0.4f, 1e-6f);
    ST_EXPECT_NEAR(b.settings.volume_voice, 0.7f, 1e-6f);
    ST_EXPECT(b.settings.on_twos);
    ST_EXPECT(b.language_chosen);
    ST_EXPECT(b.completed == a.completed);
    ST_EXPECT(b.lenses == a.lenses);
    ST_EXPECT(b.crossed == a.crossed);
    ST_EXPECT_STR(b.chapter, "nil");
    ST_EXPECT_STR(b.checkpoint, "cp_ferry");
    // byte-equal on a second round trip (deterministic writer)
    ST_EXPECT_STR(save_to_text(b), text);
}

ST_TEST(save_snapshot_flames_round_trip) {
    const ChapterSnapshot a = sample_snapshot();
    ChapterSnapshot b;
    std::vector<std::string> warnings;
    ST_EXPECT(snapshot_from_json(snapshot_to_json(a), b, warnings));
    ST_EXPECT(warnings.empty());
    ST_EXPECT_NEAR(b.t, 29.4f, 1e-5f);
    ST_EXPECT_EQ(b.vars.size(), std::size_t(3));
    ST_EXPECT_NEAR(b.vars[2].second, 0.35f, 1e-6f);
    ST_EXPECT_EQ(b.fired[0].second, 1);
    ST_EXPECT_EQ(b.used[0].second, 2);
    ST_EXPECT_STR(b.lale.seg, "s_pier");
    ST_EXPECT_EQ(b.lale.facing, -1.0f);
    ST_EXPECT(b.lale.has_pos);
    ST_EXPECT_NEAR(b.lale.pos.x, 104.5f, 1e-5f);
    ST_EXPECT_STR(b.lale.holding, "taper");
    ST_EXPECT_STR(b.lokum.mode, "sent");
    ST_EXPECT_STR(b.lokum.spot, "paw_pot");
    // R1.2 / R2.2: a flame keeps its hour and its kindle serial across a save
    ST_EXPECT(b.lokum.flame.lit);
    ST_EXPECT_NEAR(b.lokum.flame.hour, 18.783f, 1e-5f);
    ST_EXPECT_EQ(b.lokum.flame.serial, std::uint64_t(412));
    ST_EXPECT_EQ(b.flames.size(), std::size_t(2));
    ST_EXPECT_STR(b.flames[0].first, "grandpa_lantern");
    ST_EXPECT(b.flames[0].second.lit);
    ST_EXPECT_NEAR(b.flames[0].second.reach, 1.5f, 1e-6f);
    ST_EXPECT(!b.flames[1].second.lit);  // null = out
    ST_EXPECT_EQ(b.items.size(), std::size_t(2));
    ST_EXPECT(b.items[0].has_flame);
    ST_EXPECT_EQ(b.items[0].flame.serial, std::uint64_t(410));
    ST_EXPECT(!b.items[1].has_flame);
    ST_EXPECT_STR(b.slots[1].second, "");
    ST_EXPECT_STR(b.actors[0].second, "schedule");
    // deterministic: the same snapshot writes the same bytes
    ST_EXPECT_STR(json::write(snapshot_to_json(a)), json::write(snapshot_to_json(b)));
}

ST_TEST(save_flame_legacy_and_bad_values) {
    SaveFlame f;
    json::Value v;
    json::ParseError e;
    // DATA_FORMATS 7: format 1 "lokum": {"flame": true} reads as struck at the snapshot's hour
    const json::Value yes = json::Value::boolean(true);
    const json::Value no = json::Value::boolean(false);
    const json::Value word = json::Value::string("lit");
    ST_EXPECT(save_flame_from_json(&yes, 29.5f, f) && f.lit && std::fabs(f.hour - 5.5f) < 1e-4f);
    ST_EXPECT(save_flame_from_json(&no, 3.0f, f) && !f.lit);
    ST_EXPECT(save_flame_from_json(nullptr, 3.0f, f) && !f.lit);
    ST_EXPECT(json::parse(R"({"hour": 30.5, "serial": -4, "reach": "far"})", v, e));
    ST_EXPECT(save_flame_from_json(&v, 0.0f, f));
    ST_EXPECT(f.lit);
    ST_EXPECT_NEAR(f.hour, 6.5f, 1e-4f);  // wrapped into [0, 24)
    ST_EXPECT_EQ(f.serial, std::uint64_t(0));
    ST_EXPECT(f.reach < 0.0f);  // default
    ST_EXPECT(json::parse(R"({"hour": -1.5})", v, e));
    ST_EXPECT(save_flame_from_json(&v, 0.0f, f) && std::fabs(f.hour - 22.5f) < 1e-4f);
    ST_EXPECT(json::parse(R"({"serial": 3})", v, e));
    ST_EXPECT(!save_flame_from_json(&v, 0.0f, f) && !f.lit);
    ST_EXPECT(!save_flame_from_json(&word, 0.0f, f));
}

ST_TEST(save_tolerates_missing_extra_and_wrong_fields) {
    SaveData s;
    std::vector<std::string> errors;
    ST_EXPECT(!save_from_text("", s, errors));  // no save yet: a fresh game, no error
    ST_EXPECT(errors.empty());
    ST_EXPECT(save_from_text(R"({"format": 1})", s, errors));
    ST_EXPECT_STR(s.settings.language, "tr");
    ST_EXPECT(!s.language_chosen);
    errors.clear();
    const char* text = R"({"format": 1, "future_field": [1, 2, {"x": null}],
        "settings": {"language": "de", "voice_language": 7, "quality": 99, "subtitles": "yes",
                     "volume": {"master": 3.5, "music": -1, "sfx": "loud", "voice": 0.25}, "extra": true},
        "progress": {"completed": ["prologue", 5, "Bad Id", "prologue"], "lenses": "dawn"},
        "current": {"chapter": "kapadokya", "checkpoint": "cp_1", "snapshot": [1, 2]}})";
    ST_EXPECT(save_from_text(text, s, errors));
    ST_EXPECT(!errors.empty());  // reported, not fatal
    ST_EXPECT_STR(s.settings.language, "tr");
    ST_EXPECT_STR(s.settings.voice_language, "tr");
    ST_EXPECT_EQ(s.settings.quality, 4);
    ST_EXPECT(s.settings.subtitles);
    ST_EXPECT_NEAR(s.settings.volume_master, 1.0f, 1e-6f);
    ST_EXPECT_NEAR(s.settings.volume_music, 0.0f, 1e-6f);
    ST_EXPECT_NEAR(s.settings.volume_voice, 0.25f, 1e-6f);
    ST_EXPECT_EQ(s.completed.size(), std::size_t(1));
    ST_EXPECT(s.lenses.empty());
    ST_EXPECT_STR(s.chapter, "kapadokya");
    ST_EXPECT(s.snapshot.is_null());  // a broken snapshot restarts the chapter
    // a snapshot with wrong-typed parts keeps the rest
    ChapterSnapshot snap;
    std::vector<std::string> w;
    json::Value v;
    json::ParseError e;
    ST_EXPECT(json::parse(R"({"t": "noon", "vars": {"a": 1, "b": "x", "c": true}, "lale": [1], "lokum": {"flame": 5},
                             "flames": {"l1": {"hour": 20}, "l2": "lit"}, "items": {"taper": "held", "x": 3}})", v, e));
    ST_EXPECT(!snapshot_from_json(v, snap, w));
    ST_EXPECT(!w.empty());
    ST_EXPECT_EQ(snap.vars.size(), std::size_t(2));
    ST_EXPECT(!snap.lokum.flame.lit);
    ST_EXPECT_EQ(snap.flames.size(), std::size_t(2));
    ST_EXPECT(snap.flames[0].second.lit);
    ST_EXPECT(!snap.flames[1].second.lit);
    ST_EXPECT_EQ(snap.items.size(), std::size_t(1));
    ST_EXPECT_STR(snap.items[0].where, "held");
}

ST_TEST(save_versions_and_damage) {
    SaveData s;
    std::vector<std::string> errors;
    // a newer format: settings kept, progress fresh
    ST_EXPECT(!save_from_text(R"({"format": 2, "settings": {"language": "en"}, "progress": {"completed": ["prologue"]}})", s, errors));
    ST_EXPECT_STR(s.settings.language, "en");
    ST_EXPECT(s.completed.empty());
    // no format: read as 1
    errors.clear();
    ST_EXPECT(save_from_text(R"({"progress": {"lenses": ["dawn"]}})", s, errors));
    ST_EXPECT_EQ(s.lenses.size(), std::size_t(1));
    // cut off mid-file: the settings written first are recovered
    SaveData full;
    full.settings.language = "en";
    full.settings.volume_music = 0.3f;
    full.completed = {"prologue"};
    const std::string text = save_to_text(full);
    errors.clear();
    ST_EXPECT(!save_from_text(std::string_view(text).substr(0, text.size() * 2 / 3), s, errors));
    ST_EXPECT_STR(s.settings.language, "en");
    ST_EXPECT_NEAR(s.settings.volume_music, 0.3f, 1e-6f);
    ST_EXPECT(s.completed.empty());
    // not an object, not JSON
    ST_EXPECT(!save_from_text("[1]", s, errors));
    ST_EXPECT(!save_from_text("\xEF\xBB\xBF{", s, errors));
}

ST_TEST(save_corruption_fuzz_never_crashes) {
    SaveData full;
    full.settings.language = "en";
    full.completed = {"prologue", "kapadokya", "nil"};
    full.lenses = {"dawn", "noon"};
    full.chapter = "prag";
    full.checkpoint = "cp_street";
    full.snapshot = snapshot_to_json(sample_snapshot());
    const std::string good = save_to_text(full);
    Rng rng(2026u, 11u);
    std::int32_t parsed = 0;
    for (int round = 0; round < 1500; ++round) {
        std::string t = good;
        const std::uint32_t edits = 1 + rng.below(6u);
        for (std::uint32_t k = 0; k < edits && !t.empty(); ++k) {
            const std::size_t at = rng.below(static_cast<std::uint32_t>(t.size()));
            switch (rng.below(5u)) {
                case 0: t[at] = static_cast<char>(rng.below(256u)); break;     // flip a byte
                case 1: t.erase(at, 1 + rng.below(12u)); break;                // cut a piece
                case 2: t.insert(at, "{\"x\":[1e999,null,"); break;           // insert junk
                case 3: t.resize(at); break;                                   // truncate
                default: t.insert(at, t.substr(at / 2, 1 + rng.below(30u))); // duplicate a piece
            }
        }
        SaveData s;
        std::vector<std::string> errors;
        if (save_from_text(t, s, errors)) ++parsed;
        // whatever came in, the result is sane and writes a valid save
        ST_EXPECT(s.settings.language == "tr" || s.settings.language == "en");
        ST_EXPECT(s.settings.quality >= 1 && s.settings.quality <= 4);
        ST_EXPECT(s.settings.volume_master >= 0.0f && s.settings.volume_master <= 1.0f);
        ChapterSnapshot snap;
        std::vector<std::string> w;
        snapshot_from_json(s.snapshot, snap, w);
        for (const auto& f : snap.flames) ST_EXPECT(!f.second.lit || (f.second.hour >= 0.0f && f.second.hour < 24.0f));
        SaveData again;
        std::vector<std::string> e2;
        ST_EXPECT(save_from_text(save_to_text(s), again, e2));
    }
    ST_EXPECT(parsed > 0);
}
