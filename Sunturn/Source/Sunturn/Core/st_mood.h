// st_mood.h - the keyframable sky/atmosphere/grade fields ("mood") and named presets.
// Owner: M2. Field names are a data contract (DATA_FORMATS.md 3.4): JSON uses the snake_case
// names below; a colour field "x_color" is written as [r,g,b] (linear) or "#rrggbb" (sRGB) and
// occupies three consecutive floats (x_color.r/.g/.b) here. A single colour channel can be
// addressed as "<colour>.r" / ".g" / ".b" (bindings: {"param": "sun_color.g", ...}).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"

namespace st {

enum class SkyField : std::uint8_t {
    SunLux, SunColorR, SunColorG, SunColorB, SunDiscScale,
    MoonLux, MoonColorR, MoonColorG, MoonColorB,
    ZenithColorR, ZenithColorG, ZenithColorB,
    HorizonColorR, HorizonColorG, HorizonColorB,
    SkyLight, SkyLightTintR, SkyLightTintG, SkyLightTintB,
    FogDensity, FogFalloff, FogBaseHeight, FogStart,
    FogColorR, FogColorG, FogColorB,
    FogVolumetric, FogAlbedoR, FogAlbedoG, FogAlbedoB,
    CloudCoverage, CloudDensity, CloudColorR, CloudColorG, CloudColorB, CloudSpeed,
    Stars, Aurora, AuroraAR, AuroraAG, AuroraAB, AuroraBR, AuroraBG, AuroraBB,
    WindBase,     // m/s along +X (negative = blowing left)
    WindGust,     // 0..1 gust amplitude (noise)
    Exposure,     // EV bias
    Temperature,  // Kelvin
    Tint, Saturation, Contrast,
    GainR, GainG, GainB,
    ShadowTintR, ShadowTintG, ShadowTintB,
    HighlightTintR, HighlightTintG, HighlightTintB,
    Bloom, BloomThreshold, Vignette, Grain,
    Count
};

constexpr std::size_t sky_field_count = static_cast<std::size_t>(SkyField::Count);

// A complete set of mood values.
struct Mood {
    std::array<float, sky_field_count> v{};
    float get(SkyField f) const { return v[static_cast<std::size_t>(f)]; }
    void set(SkyField f, float x) { v[static_cast<std::size_t>(f)] = x; }
    // Colour group starting at its R member.
    void set3(SkyField r, float a, float b, float c);
};

// JSON name of a scalar field or of a colour group. For colour groups returns the base name
// ("sun_color") for the R member and "" for G/B members.
std::string_view sky_field_json_name(SkyField f);
// Resolves a JSON key. Sets is_color when the key names a colour group (3 fields starting at
// out). "<colour>.r|.g|.b" resolves to that single channel (is_color = false). Returns false
// for unknown names.
bool sky_field_from_json_name(std::string_view name, SkyField& out, bool& is_color);
// Sane range of a field. Values outside are clamped by fill_sky_view (never NaN, never a
// negative light). Colour channels: [0, 64] (linear, HDR allowed); additive tints [-1, 1].
void sky_field_range(SkyField f, float& lo, float& hi);
// Default of one field (DATA_FORMATS 3.4 table).
float sky_field_default(SkyField f);
// Non-finite -> the field's default, then clamped to its range. Pure, constexpr-table backed.
float sanitize_sky_field(SkyField f, float v);
// Neutral defaults (noon-ish, readable) used when a preset omits a field.
Mood default_mood();

// Named global presets (Data/sky_presets.json): complete moods referenced by chapters.
struct MoodPreset {
    std::string id;
    Mood mood;
};

// Built-in presets compiled into the core: the fallback when sky_presets.json is missing or
// lacks a name. Data presets with the same id win. Names: predawn, dawn, morning, noon,
// afternoon, golden, sunset, dusk, blue_hour, night, aurora_night, overcast, overcast_snow,
// snow_night (TECH_SPEC 7 lux scale, ART_DIRECTION coloured shadows and warm-in-cool).
std::size_t builtin_mood_preset_count();
std::string_view builtin_mood_preset_name(std::size_t i);
bool builtin_mood_preset(std::string_view id, Mood& out);

// ---- JSON helpers shared by sky_presets.json and the chapter's sky keys ("set") ----
// Colour value: "#rrggbb" / "#rrggbbaa" (sRGB -> linear) or [r, g, b] / [r, g, b, a] (linear,
// alpha ignored). Writes 3 floats. Reports through diag (when given) and returns false on bad
// input (wrong type, non-finite or negative channel).
bool parse_mood_color(const json::Value& v, float* out3, json::Diag* diag);
// Reads an object of mood fields ({"sun_lux": 3, "sun_color": "#ffb47a", ...}) into
// (field, value) overrides (a colour adds three entries). Unknown names and bad values are
// reported as errors; the remaining fields are still read. Returns diag-clean status.
bool parse_mood_fields(const json::Value& obj, json::Diag& diag, std::string_view what,
                       std::vector<std::pair<SkyField, float>>& out);
void apply_mood_overrides(Mood& m, const std::vector<std::pair<SkyField, float>>& overrides);

}  // namespace st
