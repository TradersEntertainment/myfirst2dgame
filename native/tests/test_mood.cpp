// test_mood.cpp - M2: mood field table (names, defaults, ranges), built-in presets (TECH_SPEC 7
// lux scale, ART_DIRECTION coloured shadows / warm in cool) and the mood JSON readers.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_mood.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

namespace {

SkyField field(std::size_t i) { return static_cast<SkyField>(static_cast<std::uint8_t>(i)); }

Mood preset(std::string_view id) {
    Mood m;
    ST_EXPECT(builtin_mood_preset(id, m));
    return m;
}

bool parse_text(std::string_view text, json::Value& v) {
    json::ParseError e;
    return json::parse(text, v, e);
}

}  // namespace

ST_TEST(mood_field_names_roundtrip) {
    // Every field is reachable by name: scalars by their name, colour channels by "<colour>.r|g|b".
    std::size_t named = 0;
    for (std::size_t i = 0; i < sky_field_count; ++i) {
        const std::string_view n = sky_field_json_name(field(i));
        if (n.empty()) continue;
        ++named;
        SkyField back = SkyField::Count;
        bool is_color = false;
        ST_EXPECT(sky_field_from_json_name(n, back, is_color));
        ST_EXPECT(back == field(i));
        if (is_color) {
            for (std::size_t k = 0; k < 3; ++k) {
                const char suffix[] = {'.', "rgb"[k], 0};
                SkyField ch = SkyField::Count;
                bool ch_color = true;
                ST_EXPECT(sky_field_from_json_name(cat({n, suffix}), ch, ch_color));
                ST_EXPECT(static_cast<std::size_t>(ch) == i + k);
                ST_EXPECT(!ch_color);
            }
        }
    }
    ST_EXPECT_EQ(named, static_cast<std::size_t>(38));  // DATA_FORMATS 3.4 table: 38 names
    SkyField f = SkyField::Count;
    bool c = false;
    ST_EXPECT(!sky_field_from_json_name("sun_colour", f, c));
    ST_EXPECT(!sky_field_from_json_name("sun_lux.r", f, c));    // channels only exist on colours
    ST_EXPECT(!sky_field_from_json_name("sun_color.a", f, c));
    ST_EXPECT(!sky_field_from_json_name("", f, c));
}

ST_TEST(mood_defaults_match_data_formats) {
    const Mood d = default_mood();
    ST_EXPECT_NEAR(d.get(SkyField::SunLux), 10.0f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::SunColorG), 0.95f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::MoonLux), 0.0f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::ZenithColorB), 0.85f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::FogDensity), 0.02f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::FogFalloff), 0.2f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::CloudCoverage), 0.3f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::WindBase), 0.5f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::WindGust), 0.3f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::Temperature), 6500.0f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::Bloom), 0.5f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::BloomThreshold), 1.0f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::Vignette), 0.3f, 0);
    ST_EXPECT_NEAR(d.get(SkyField::GainB), 1.0f, 0);
    for (std::size_t i = 0; i < sky_field_count; ++i) {
        float lo = 0.0f;
        float hi = 0.0f;
        sky_field_range(field(i), lo, hi);
        ST_EXPECT(lo < hi);
        ST_EXPECT(d.v[i] >= lo && d.v[i] <= hi);
        ST_EXPECT_NEAR(sky_field_default(field(i)), d.v[i], 0);
    }
}

ST_TEST(mood_sanitize) {
    const float nan = std::nanf("");
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::SunLux, nan), 10.0f, 0);
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::SunLux, -3.0f), 0.0f, 0);       // never a negative light
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::Stars, 7.0f), 1.0f, 0);
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::ShadowTintB, -0.5f), -0.5f, 0);  // additive tints may be negative
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::Temperature, 10.0f), 1000.0f, 0);
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::WindBase, -3.0f), -3.0f, 0);    // wind blowing left
    ST_EXPECT_NEAR(sanitize_sky_field(SkyField::Count, 5.0f), 0.0f, 0);
}

ST_TEST(mood_builtin_presets) {
    const char* names[] = {"predawn", "dawn", "morning", "noon", "afternoon", "golden", "sunset", "dusk",
                           "blue_hour", "night", "aurora_night", "overcast", "overcast_snow", "snow_night"};
    ST_EXPECT_EQ(builtin_mood_preset_count(), sizeof(names) / sizeof(names[0]));
    for (std::size_t i = 0; i < builtin_mood_preset_count(); ++i) {
        ST_EXPECT_STR(std::string(builtin_mood_preset_name(i)), names[i]);
        const Mood m = preset(names[i]);
        for (std::size_t f = 0; f < sky_field_count; ++f) {
            ST_EXPECT_NEAR(sanitize_sky_field(field(f), m.v[f]), m.v[f], 0);  // every value in range
        }
        // ART_DIRECTION 2: shadows are coloured, never just darker - and cool (blue >= red).
        const float sr = m.get(SkyField::ShadowTintR);
        const float sb = m.get(SkyField::ShadowTintB);
        ST_EXPECT(sb > 0.0f);
        ST_EXPECT(sb >= sr);
    }
    Mood none;
    ST_EXPECT(!builtin_mood_preset("high_noon_2", none));
    ST_EXPECT(builtin_mood_preset_name(999).empty());
    // TECH_SPEC 7 lux scale.
    ST_EXPECT_NEAR(preset("noon").get(SkyField::SunLux), 10.0f, 0);
    ST_EXPECT_NEAR(preset("golden").get(SkyField::SunLux), 4.0f, 0.5);
    ST_EXPECT_NEAR(preset("blue_hour").get(SkyField::SunLux), 0.0f, 0);
    for (const char* n : {"night", "aurora_night", "snow_night", "blue_hour"}) {
        const float moon = preset(n).get(SkyField::MoonLux);
        ST_EXPECT(moon >= 0.15f && moon <= 0.3f);
        // Warm in cool: a night frame keeps its highlights warm (lanterns, windows).
        ST_EXPECT(preset(n).get(SkyField::HighlightTintR) > preset(n).get(SkyField::HighlightTintB));
        ST_EXPECT(preset(n).get(SkyField::Temperature) > 7500.0f);  // cool white balance
    }
    // Warm golden light, cool shade.
    const Mood g = preset("golden");
    ST_EXPECT(g.get(SkyField::SunColorR) > g.get(SkyField::SunColorB));
    ST_EXPECT(preset("night").get(SkyField::Stars) > 0.9f);
    ST_EXPECT(preset("aurora_night").get(SkyField::Aurora) > 0.9f);
    ST_EXPECT(preset("noon").get(SkyField::Stars) < 0.01f);
    ST_EXPECT(preset("overcast_snow").get(SkyField::CloudCoverage) > 0.9f);
    ST_EXPECT(preset("overcast_snow").get(SkyField::SunDiscScale) < 0.01f);
}

ST_TEST(mood_parse_color) {
    float c[3] = {0.0f, 0.0f, 0.0f};
    json::Value v;
    ST_EXPECT(parse_text("\"#ffffff\"", v) && parse_mood_color(v, c, nullptr));
    ST_EXPECT_NEAR(c[0], 1.0f, 1e-5);
    ST_EXPECT(parse_text("\"#808080\"", v) && parse_mood_color(v, c, nullptr));
    ST_EXPECT_NEAR(c[1], 0.2158605f, 1e-4);  // sRGB 128 -> linear
    ST_EXPECT(parse_text("[0.5, 2.0, 0.25, 1]", v) && parse_mood_color(v, c, nullptr));
    ST_EXPECT_NEAR(c[1], 2.0f, 0);           // linear HDR allowed
    json::Diag diag("x.json");
    ST_EXPECT(parse_text("[0.5, -1, 0.25]", v) && !parse_mood_color(v, c, &diag));
    ST_EXPECT(parse_text("\"#ff00\"", v) && !parse_mood_color(v, c, &diag));
    ST_EXPECT(parse_text("[1, 2]", v) && !parse_mood_color(v, c, &diag));
    ST_EXPECT(parse_text("7", v) && !parse_mood_color(v, c, &diag));
    ST_EXPECT_EQ(diag.errors().size(), static_cast<std::size_t>(4));
}

ST_TEST(mood_parse_fields) {
    json::Value v;
    ST_EXPECT(parse_text("{\n \"sun_lux\": 3,\n \"sun_color\": [1, 0.5, 0.25],\n \"fog_colour\": 1,\n"
                         " \"stars\": 4,\n \"gain.g\": 0.9,\n \"grain\": \"x\"\n}",
                         v));
    json::Diag diag("sky_presets.json");
    std::vector<std::pair<SkyField, float>> out;
    ST_EXPECT(!parse_mood_fields(v, diag, "preset dawn", out));
    // sun_lux + 3 colour channels + stars (warned, kept) + gain.g
    ST_EXPECT_EQ(out.size(), static_cast<std::size_t>(6));
    ST_EXPECT_EQ(diag.errors().size(), static_cast<std::size_t>(2));  // unknown name, non-number
    ST_EXPECT_EQ(diag.warnings().size(), static_cast<std::size_t>(1));  // stars out of range
    bool unknown_reported = false;
    for (const std::string& e : diag.errors()) {
        if (contains(e, "sky_presets.json:4:") && contains(e, "unknown mood field \"fog_colour\"")) unknown_reported = true;
    }
    ST_EXPECT(unknown_reported);
    Mood m = default_mood();
    apply_mood_overrides(m, out);
    ST_EXPECT_NEAR(m.get(SkyField::SunLux), 3.0f, 0);
    ST_EXPECT_NEAR(m.get(SkyField::SunColorB), 0.25f, 0);
    ST_EXPECT_NEAR(m.get(SkyField::GainG), 0.9f, 0);
    ST_EXPECT_NEAR(m.get(SkyField::GainR), 1.0f, 0);
    json::Diag d2("x.json");
    ST_EXPECT(parse_text("[1]", v) && !parse_mood_fields(v, d2, "keys[0].set", out));
}
