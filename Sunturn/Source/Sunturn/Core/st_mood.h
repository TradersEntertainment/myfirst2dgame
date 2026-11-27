// st_mood.h - the keyframable sky/atmosphere/grade fields ("mood") and named presets.
// Owner: M2. Field names are a data contract (DATA_FORMATS.md "Sky"): JSON uses the snake_case
// names below; a colour field "x_color" is written as [r,g,b] (linear) or "#rrggbb" (sRGB) and
// occupies three consecutive floats (x_color.r/.g/.b) here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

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
};

// JSON name of a scalar field or of a colour group. For colour groups returns the base name
// ("sun_color") for the R member and "" for G/B members.
std::string_view sky_field_json_name(SkyField f);
// Resolves a JSON key. Sets is_color when the key names a colour group (3 fields starting at
// out). Returns false for unknown names.
bool sky_field_from_json_name(std::string_view name, SkyField& out, bool& is_color);
// Neutral defaults (noon-ish, readable) used when a preset omits a field.
Mood default_mood();

// Named global presets (Data/sky_presets.json): complete moods referenced by chapters.
struct MoodPreset {
    std::string id;
    Mood mood;
};

}  // namespace st
