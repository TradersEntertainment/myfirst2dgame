// test_catalog.cpp - the global catalogues (M1): assets.json, audio.json, game.json with the
// hour_light tuning (CORE_DELTA 1.1), sky presets through M2's parser; strict keys, JSON paths,
// defaults, and bad entries skipped without losing the good ones.
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_catalog.h"
#include "st_hourlight.h"
#include "st_test.h"

using namespace st;

namespace {

std::string q(std::string s) {
    for (char& ch : s) {
        if (ch == '\'') ch = '"';
    }
    return s;
}

}  // namespace

ST_TEST(catalog_real_data_loads) {
    const Catalog& c = m1::catalog();
    ST_EXPECT(c.asset("cal_cube") != nullptr && c.asset("nope") == nullptr);
    ST_EXPECT(c.sound("amb_pro_town_hush") != nullptr);
    ST_EXPECT(c.lens("dawn") != nullptr && c.lens("dawn")->note == "tun_chime_glass_c6");
    ST_EXPECT_NEAR(c.lens("dawn")->hour, 6.083f, 1e-5f);
    ST_EXPECT(c.chapter("kapadokya") != nullptr && c.chapter("kapadokya")->lens == "dawn");
    ST_EXPECT(c.game().first == "prologue" && c.game().player.rig == "stick");
    ST_EXPECT(c.preset("dawn_warm") != nullptr);  // data preset
    ST_EXPECT(c.preset("aurora_night") != nullptr);  // built-in fallback
    // hour_light: the seven bands and the tuning (CORE_DELTA 1.1).
    const HourParams& hp = c.game().hour_light;
    std::string problem;
    ST_EXPECT(hour_bands_tile_circle(hp, problem));
    ST_EXPECT(hp.bands[2].id == "dawn" && hp.bands[2].from == 5.75f && hp.bands[2].drift == MoteDrift::Rise);
    ST_EXPECT(hp.bands[0].voice == "amb_hour_night");
    ST_EXPECT(hp.lokum.settled_reach == 3.0f && hp.lokum.kindle_range == 2.0f && hp.motes.max_total == 256);
    ST_EXPECT(hp.hand_forward == 0.25f && hp.hand_up == 1.0f && hp.max_lit_flames == 24);
    // Lookups are by binary search over sorted tables.
    for (std::size_t i = 1; i < c.assets().size(); ++i) ST_EXPECT(c.assets()[i - 1].id < c.assets()[i].id);
}

ST_TEST(catalog_assets_audio_strict) {
    std::vector<AssetInfo> assets;
    std::vector<std::string> errors;
    const bool ok = parse_assets_json("assets.json", q("{'format': 1, 'assets': {"
        "'good': {'bounds': [[-1, 0, -1], [1, 2, 1]], 'layer': 'close', 'sockets': {'flame': {'pos': [0, 1.9, 0]}}, 'tags': ['open_flame']},"
        "'tmp_box': {'bounds': [[0, 0, 0], [1, 1, 1]]},"
        "'typo': {'bounds': [[0, 0, 0], [1, 1, 1]], 'lauer': 'play'},"
        "'Bad': {'bounds': [[0, 0, 0], [1, 1, 1]]},"
        "'inverted': {'bounds': [[1, 0, 0], [0, 1, 1]]}}}"), assets, errors);
    ST_EXPECT(!ok);
    ST_EXPECT(assets.size() == 2u);
    ST_EXPECT(m1::has_message(errors, "assets[\"typo\"]: unknown field \"lauer\""));
    ST_EXPECT(m1::has_message(errors, "assets[\"Bad\"]"));
    ST_EXPECT(m1::has_message(errors, "lo must not exceed hi"));
    ST_EXPECT(assets[0].id == "good" && asset_has_tag(assets[0], "open_flame") && find_socket(assets[0], "flame") != nullptr);
    ST_EXPECT(assets[1].placeholder);
    std::vector<SoundInfo> sounds;
    errors.clear();
    ST_EXPECT(!parse_audio_json("audio.json", q("{'format': 1, 'sounds': {'a': {'file': 'x.wav', 'category': 'voice'},"
                                                 "'b': {'file': 'y.wav', 'category': 'noise'}, 'c': {'category': 'sfx'}}}"), sounds, errors));
    ST_EXPECT(sounds.size() == 1u && sounds[0].category == SoundCategory::Voice);
    ST_EXPECT(m1::has_message(errors, "sounds[\"b\"].category"));
    ST_EXPECT(m1::has_message(errors, "missing required field \"file\""));
    errors.clear();
    ST_EXPECT(!parse_audio_json("audio.json", "{\"format\": 1, \"sounds\": {,}}", sounds, errors));
    ST_EXPECT(m1::has_message(errors, "audio.json:1:"));
}

ST_TEST(catalog_game_hour_light_validation) {
    GameInfo g;
    std::vector<std::string> errors;
    // Only a few keys: the rest keeps the CORE_DELTA defaults.
    ST_EXPECT(parse_game_json("game.json", q("{'format': 1, 'first': 'p', 'player': {'rig': 'stick'}, 'companion': {'rig': 'stick'},"
        "'chapters': [{'id': 'p', 'numeral': 'P', 'lens': 'dawn'}],"
        "'lenses': [{'id': 'dawn', 'hour': 6.083}],"
        "'hour_light': {'quiet_h': 0.3, 'lokum': {'walk_reach': 1.5}}}"), g, errors));
    ST_EXPECT(errors.empty());
    ST_EXPECT(g.hour_light.quiet_h == 0.3f && g.hour_light.lokum.walk_reach == 1.5f && g.hour_light.lokum.settled_reach == 3.0f);
    // A lens without a colour takes its band's (sRGB).
    const Color band = linear_to_srgb(hour_band_color(g.hour_light, 2));
    ST_EXPECT_NEAR(g.lenses[0].color.r, band.r, 1e-4f);
    // Bands that do not tile the circle are rejected (the defaults stay); unknown keys reported.
    errors.clear();
    GameInfo g2;
    ST_EXPECT(!parse_game_json("game.json", q("{'format': 1, 'first': 'p', 'player': {'rig': 's'}, 'companion': {'rig': 's'},"
        "'chapters': [{'id': 'p', 'numeral': 'P', 'lens': 'sunrise'}], 'lenses': [],"
        "'hour_light': {'bands': ["
        "{'id': 'night', 'from': 23, 'to': 4, 'color': '#8affc8'}, {'id': 'predawn', 'from': 4, 'to': 5.75, 'color': '#b4a8f0'},"
        "{'id': 'dawn', 'from': 5.75, 'to': 9, 'color': '#ffa8b8'}, {'id': 'day', 'from': 8.5, 'to': 15.5, 'color': '#fff2b0'},"
        "{'id': 'sunset', 'from': 15.5, 'to': 19.5, 'color': '#ffb347'}, {'id': 'blue', 'from': 19.5, 'to': 21, 'color': '#7ea2ff'},"
        "{'id': 'evening', 'from': 21, 'to': 23, 'color': '#ff5e3a'}], 'qiet_h': 1}}"), g2, errors));
    ST_EXPECT(m1::has_message(errors, "tile the 24 h circle"));
    ST_EXPECT(m1::has_message(errors, "unknown field \"qiet_h\""));
    ST_EXPECT(m1::has_message(errors, "unknown lens \"sunrise\""));
    ST_EXPECT(g2.hour_light.bands[2].to == 8.5f);  // the defaults stayed
    // Wrong band order and ranges.
    errors.clear();
    GameInfo g3;
    parse_game_json("game.json", q("{'format': 2, 'first': 'x', 'player': {'rig': 's'}, 'companion': {'rig': 's'}, 'chapters': [],"
        "'lenses': [{'id': 'l', 'hour': 25}], 'hour_light': {'exit_margin': -1}}"), g3, errors);
    ST_EXPECT(m1::has_message(errors, "format"));
    ST_EXPECT(m1::has_message(errors, "lenses[0].hour"));
    ST_EXPECT(m1::has_message(errors, "hour_light.exit_margin"));
    ST_EXPECT(m1::has_message(errors, "first: unknown chapter"));
}

ST_TEST(catalog_load_through_a_file_loader) {
    Catalog c;
    std::vector<std::string> errors, warnings;
    // Only game.json present: missing catalogues are warnings; the built-in skies are there.
    const FileLoader loader = [](std::string_view path, std::string& out) {
        if (path != "game.json") return false;
        out = "{\"format\": 1, \"first\": \"p\", \"player\": {\"rig\": \"s\"}, \"companion\": {\"rig\": \"s\"},"
              " \"chapters\": [{\"id\": \"p\", \"numeral\": \"P\"}], \"lenses\": []}";
        return true;
    };
    ST_EXPECT(c.load(loader, errors, warnings));
    ST_EXPECT(errors.empty() && warnings.size() == 3u);
    ST_EXPECT(c.preset("noon") != nullptr);
    Catalog none;
    errors.clear();
    ST_EXPECT(!none.load([](std::string_view, std::string&) { return false; }, errors, warnings));
    ST_EXPECT(m1::has_message(errors, "game.json: missing"));
}
