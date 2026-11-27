// st_mood.cpp - Owner: M2. Field-name table (a data contract), field ranges, built-in presets
// and the JSON readers for mood objects.
#include "st_mood.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

namespace {

struct FieldName {
    std::string_view name;
    SkyField field;
    bool color;
};

// Order does not matter; colour groups name their R member.
constexpr FieldName field_names[] = {
    {"sun_lux", SkyField::SunLux, false},
    {"sun_color", SkyField::SunColorR, true},
    {"sun_disc_scale", SkyField::SunDiscScale, false},
    {"moon_lux", SkyField::MoonLux, false},
    {"moon_color", SkyField::MoonColorR, true},
    {"zenith_color", SkyField::ZenithColorR, true},
    {"horizon_color", SkyField::HorizonColorR, true},
    {"sky_light", SkyField::SkyLight, false},
    {"sky_light_tint", SkyField::SkyLightTintR, true},
    {"fog_density", SkyField::FogDensity, false},
    {"fog_falloff", SkyField::FogFalloff, false},
    {"fog_base_height", SkyField::FogBaseHeight, false},
    {"fog_start", SkyField::FogStart, false},
    {"fog_color", SkyField::FogColorR, true},
    {"fog_volumetric", SkyField::FogVolumetric, false},
    {"fog_albedo", SkyField::FogAlbedoR, true},
    {"cloud_coverage", SkyField::CloudCoverage, false},
    {"cloud_density", SkyField::CloudDensity, false},
    {"cloud_color", SkyField::CloudColorR, true},
    {"cloud_speed", SkyField::CloudSpeed, false},
    {"stars", SkyField::Stars, false},
    {"aurora", SkyField::Aurora, false},
    {"aurora_a", SkyField::AuroraAR, true},
    {"aurora_b", SkyField::AuroraBR, true},
    {"wind", SkyField::WindBase, false},
    {"gust", SkyField::WindGust, false},
    {"exposure", SkyField::Exposure, false},
    {"temperature", SkyField::Temperature, false},
    {"tint", SkyField::Tint, false},
    {"saturation", SkyField::Saturation, false},
    {"contrast", SkyField::Contrast, false},
    {"gain", SkyField::GainR, true},
    {"shadow_tint", SkyField::ShadowTintR, true},
    {"highlight_tint", SkyField::HighlightTintR, true},
    {"bloom", SkyField::Bloom, false},
    {"bloom_threshold", SkyField::BloomThreshold, false},
    {"vignette", SkyField::Vignette, false},
    {"grain", SkyField::Grain, false},
};

constexpr std::string_view builtin_names[] = {
    "predawn", "dawn", "morning", "noon", "afternoon", "golden", "sunset", "dusk",
    "blue_hour", "night", "aurora_night", "overcast", "overcast_snow", "snow_night",
};

SkyField field_at(std::size_t i) { return static_cast<SkyField>(static_cast<std::uint8_t>(i)); }

// Default value and sane range of every field, indexed by SkyField (one row per float, colour
// channels included). Defaults are DATA_FORMATS 3.4; ranges are what fill_sky_view clamps to.
struct FieldInfo {
    float def;
    float lo;
    float hi;
};

constexpr float c_hi = 64.0f;  // linear HDR colour channels

constexpr FieldInfo field_info[] = {
    {10.0f, 0.0f, 200.0f},                                         // SunLux
    {1.0f, 0.0f, c_hi}, {0.95f, 0.0f, c_hi}, {0.88f, 0.0f, c_hi},  // SunColor
    {1.0f, 0.0f, 20.0f},                                           // SunDiscScale
    {0.0f, 0.0f, 20.0f},                                           // MoonLux
    {0.7f, 0.0f, c_hi}, {0.8f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi},    // MoonColor
    {0.25f, 0.0f, c_hi}, {0.45f, 0.0f, c_hi}, {0.85f, 0.0f, c_hi}, // ZenithColor
    {0.75f, 0.0f, c_hi}, {0.8f, 0.0f, c_hi}, {0.9f, 0.0f, c_hi},   // HorizonColor
    {1.0f, 0.0f, 20.0f},                                           // SkyLight
    {1.0f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi},    // SkyLightTint
    {0.02f, 0.0f, 1.0f},                                           // FogDensity
    {0.2f, 0.0f, 10.0f},                                           // FogFalloff
    {0.0f, -1000.0f, 1000.0f},                                     // FogBaseHeight
    {0.0f, 0.0f, 10000.0f},                                        // FogStart
    {0.7f, 0.0f, c_hi}, {0.75f, 0.0f, c_hi}, {0.85f, 0.0f, c_hi},  // FogColor
    {0.0f, 0.0f, 1.0f},                                            // FogVolumetric
    {0.9f, 0.0f, c_hi}, {0.9f, 0.0f, c_hi}, {0.9f, 0.0f, c_hi},    // FogAlbedo
    {0.3f, 0.0f, 1.0f},                                            // CloudCoverage
    {0.5f, 0.0f, 1.0f},                                            // CloudDensity
    {1.0f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi},    // CloudColor
    {1.0f, -100.0f, 100.0f},                                       // CloudSpeed
    {0.0f, 0.0f, 1.0f},                                            // Stars
    {0.0f, 0.0f, 1.0f},                                            // Aurora
    {0.2f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi}, {0.5f, 0.0f, c_hi},    // AuroraA (green)
    {0.6f, 0.0f, c_hi}, {0.3f, 0.0f, c_hi}, {1.0f, 0.0f, c_hi},    // AuroraB (violet)
    {0.5f, -60.0f, 60.0f},                                         // WindBase
    {0.3f, 0.0f, 1.0f},                                            // WindGust
    {0.0f, -16.0f, 16.0f},                                         // Exposure
    {6500.0f, 1000.0f, 40000.0f},                                  // Temperature
    {0.0f, -1.0f, 1.0f},                                           // Tint
    {1.0f, 0.0f, 4.0f},                                            // Saturation
    {1.0f, 0.0f, 4.0f},                                            // Contrast
    {1.0f, 0.0f, 4.0f}, {1.0f, 0.0f, 4.0f}, {1.0f, 0.0f, 4.0f},    // Gain
    {0.0f, -1.0f, 1.0f}, {0.0f, -1.0f, 1.0f}, {0.0f, -1.0f, 1.0f}, // ShadowTint
    {0.0f, -1.0f, 1.0f}, {0.0f, -1.0f, 1.0f}, {0.0f, -1.0f, 1.0f}, // HighlightTint
    {0.5f, 0.0f, 16.0f},                                           // Bloom
    {1.0f, -1.0f, 64.0f},                                          // BloomThreshold
    {0.3f, 0.0f, 1.0f},                                            // Vignette
    {0.0f, 0.0f, 1.0f},                                            // Grain
};
static_assert(sizeof(field_info) / sizeof(field_info[0]) == sky_field_count, "one FieldInfo per SkyField");

// Shared night base used by several presets.
void night_base(Mood& m) {
    m.set(SkyField::SunLux, 0.0f);
    m.set3(SkyField::SunColorR, 1.0f, 0.6f, 0.4f);
    m.set(SkyField::MoonLux, 0.22f);
    m.set3(SkyField::MoonColorR, 0.55f, 0.66f, 1.0f);
    m.set3(SkyField::ZenithColorR, 0.008f, 0.014f, 0.04f);
    m.set3(SkyField::HorizonColorR, 0.03f, 0.045f, 0.1f);
    m.set(SkyField::SkyLight, 0.22f);
    m.set3(SkyField::SkyLightTintR, 0.55f, 0.65f, 1.0f);
    m.set(SkyField::FogDensity, 0.025f);
    m.set(SkyField::FogFalloff, 0.25f);
    m.set3(SkyField::FogColorR, 0.035f, 0.05f, 0.11f);
    m.set(SkyField::FogVolumetric, 0.25f);
    m.set3(SkyField::FogAlbedoR, 0.8f, 0.85f, 1.0f);
    m.set(SkyField::CloudCoverage, 0.25f);
    m.set3(SkyField::CloudColorR, 0.12f, 0.15f, 0.25f);
    m.set(SkyField::CloudSpeed, 0.6f);
    m.set(SkyField::Stars, 1.0f);
    m.set(SkyField::WindBase, 0.5f);
    m.set(SkyField::WindGust, 0.2f);
    m.set(SkyField::Exposure, 1.6f);
    m.set(SkyField::Temperature, 9200.0f);
    m.set(SkyField::Tint, 0.03f);
    m.set(SkyField::Saturation, 0.85f);
    m.set(SkyField::Contrast, 1.05f);
    m.set3(SkyField::GainR, 0.95f, 0.97f, 1.05f);
    // Cool violet shadows; warm highlights keep lanterns and windows precious (warm in cool).
    m.set3(SkyField::ShadowTintR, 0.0f, 0.01f, 0.04f);
    m.set3(SkyField::HighlightTintR, 0.035f, 0.02f, 0.0f);
    m.set(SkyField::Bloom, 0.7f);
    m.set(SkyField::BloomThreshold, 0.8f);
    m.set(SkyField::Vignette, 0.4f);
    m.set(SkyField::Grain, 0.03f);
}

}  // namespace

void Mood::set3(SkyField r, float a, float b, float c) {
    const std::size_t i = static_cast<std::size_t>(r);
    if (i + 2 >= sky_field_count) return;
    v[i] = a;
    v[i + 1] = b;
    v[i + 2] = c;
}

std::string_view sky_field_json_name(SkyField f) {
    for (const FieldName& n : field_names) {
        if (n.field == f) return n.name;
    }
    return std::string_view();
}

bool sky_field_from_json_name(std::string_view name, SkyField& out, bool& is_color) {
    for (const FieldName& n : field_names) {
        if (n.name == name) {
            out = n.field;
            is_color = n.color;
            return true;
        }
    }
    // "<colour>.r" / ".g" / ".b": one channel of a colour group.
    if (name.size() > 2 && name[name.size() - 2] == '.') {
        const char ch = name.back();
        std::size_t offset = 0;
        if (ch == 'r') {
            offset = 0;
        } else if (ch == 'g') {
            offset = 1;
        } else if (ch == 'b') {
            offset = 2;
        } else {
            return false;
        }
        const std::string_view base = name.substr(0, name.size() - 2);
        for (const FieldName& n : field_names) {
            if (n.color && n.name == base) {
                out = field_at(static_cast<std::size_t>(n.field) + offset);
                is_color = false;
                return true;
            }
        }
    }
    return false;
}

void sky_field_range(SkyField f, float& lo, float& hi) {
    const std::size_t i = static_cast<std::size_t>(f);
    if (i >= sky_field_count) {
        lo = 0.0f;
        hi = 0.0f;
        return;
    }
    lo = field_info[i].lo;
    hi = field_info[i].hi;
}

float sky_field_default(SkyField f) {
    const std::size_t i = static_cast<std::size_t>(f);
    return i < sky_field_count ? field_info[i].def : 0.0f;
}

float sanitize_sky_field(SkyField f, float v) {
    const std::size_t i = static_cast<std::size_t>(f);
    if (i >= sky_field_count) return 0.0f;
    const FieldInfo& fi = field_info[i];
    if (!is_finite(v)) return fi.def;
    return clamp_of(v, fi.lo, fi.hi);
}

Mood default_mood() {
    Mood m;
    for (std::size_t i = 0; i < sky_field_count; ++i) m.v[i] = field_info[i].def;
    return m;
}

std::size_t builtin_mood_preset_count() { return sizeof(builtin_names) / sizeof(builtin_names[0]); }

std::string_view builtin_mood_preset_name(std::size_t i) {
    return i < builtin_mood_preset_count() ? builtin_names[i] : std::string_view();
}

// Values are linear RGB. Lux follows TECH_SPEC 7 (noon 10, golden ~4, blue hour 0, moon
// 0.15-0.3). Every preset has a coloured shadow tint (lavender, teal, plum) and a warm or cool
// counter-accent in the highlights (ART_DIRECTION 2: warm in cool / cool in warm).
bool builtin_mood_preset(std::string_view id, Mood& out) {
    Mood m = default_mood();
    if (id == "night") {
        night_base(m);
    } else if (id == "aurora_night") {
        night_base(m);
        m.set3(SkyField::ZenithColorR, 0.008f, 0.025f, 0.05f);
        m.set3(SkyField::HorizonColorR, 0.02f, 0.07f, 0.08f);
        m.set3(SkyField::SkyLightTintR, 0.5f, 0.9f, 0.8f);
        m.set(SkyField::SkyLight, 0.3f);
        m.set3(SkyField::FogColorR, 0.03f, 0.07f, 0.08f);
        m.set(SkyField::FogDensity, 0.02f);
        m.set(SkyField::CloudCoverage, 0.1f);
        m.set(SkyField::Aurora, 1.0f);
        m.set3(SkyField::AuroraAR, 0.15f, 1.0f, 0.45f);
        m.set3(SkyField::AuroraBR, 0.55f, 0.25f, 1.0f);
        m.set(SkyField::WindBase, 0.8f);
        m.set(SkyField::Exposure, 1.5f);
        m.set(SkyField::Temperature, 9000.0f);
        m.set(SkyField::Saturation, 1.1f);
        m.set(SkyField::Bloom, 0.8f);
    } else if (id == "snow_night") {
        night_base(m);
        m.set(SkyField::MoonLux, 0.18f);
        m.set3(SkyField::ZenithColorR, 0.03f, 0.04f, 0.08f);
        m.set3(SkyField::HorizonColorR, 0.08f, 0.09f, 0.14f);
        m.set(SkyField::SkyLight, 0.35f);
        m.set(SkyField::FogDensity, 0.045f);
        m.set3(SkyField::FogColorR, 0.07f, 0.08f, 0.13f);
        m.set(SkyField::FogVolumetric, 0.4f);
        m.set(SkyField::CloudCoverage, 0.85f);
        m.set(SkyField::CloudDensity, 0.7f);
        m.set3(SkyField::CloudColorR, 0.1f, 0.11f, 0.16f);
        m.set(SkyField::Stars, 0.15f);
        m.set(SkyField::WindBase, 1.2f);
        m.set(SkyField::WindGust, 0.35f);
        m.set(SkyField::Exposure, 1.4f);
    } else if (id == "predawn") {
        night_base(m);
        m.set(SkyField::MoonLux, 0.15f);
        m.set3(SkyField::ZenithColorR, 0.02f, 0.04f, 0.12f);
        m.set3(SkyField::HorizonColorR, 0.18f, 0.16f, 0.3f);
        m.set(SkyField::SkyLight, 0.35f);
        m.set3(SkyField::SkyLightTintR, 0.65f, 0.72f, 1.0f);
        m.set(SkyField::FogDensity, 0.035f);
        m.set3(SkyField::FogColorR, 0.1f, 0.11f, 0.22f);
        m.set(SkyField::FogVolumetric, 0.3f);
        m.set3(SkyField::CloudColorR, 0.3f, 0.28f, 0.42f);
        m.set(SkyField::Stars, 0.6f);
        m.set(SkyField::Exposure, 1.3f);
        m.set(SkyField::Temperature, 8500.0f);
        m.set(SkyField::Saturation, 0.9f);
        m.set3(SkyField::ShadowTintR, 0.01f, 0.01f, 0.05f);
        m.set3(SkyField::HighlightTintR, 0.04f, 0.025f, 0.0f);
        m.set(SkyField::Bloom, 0.65f);
    } else if (id == "blue_hour") {
        night_base(m);
        m.set(SkyField::MoonLux, 0.15f);
        m.set3(SkyField::ZenithColorR, 0.04f, 0.08f, 0.24f);
        m.set3(SkyField::HorizonColorR, 0.3f, 0.28f, 0.45f);
        m.set(SkyField::SkyLight, 0.45f);
        m.set3(SkyField::SkyLightTintR, 0.7f, 0.8f, 1.0f);
        m.set(SkyField::FogDensity, 0.035f);
        m.set3(SkyField::FogColorR, 0.18f, 0.2f, 0.34f);
        m.set(SkyField::FogVolumetric, 0.3f);
        m.set(SkyField::CloudCoverage, 0.3f);
        m.set3(SkyField::CloudColorR, 0.45f, 0.42f, 0.6f);
        m.set(SkyField::Stars, 0.35f);
        m.set(SkyField::WindBase, 0.6f);
        m.set(SkyField::WindGust, 0.25f);
        m.set(SkyField::Exposure, 1.1f);
        m.set(SkyField::Temperature, 8200.0f);
        m.set(SkyField::Saturation, 0.95f);
        m.set3(SkyField::ShadowTintR, 0.01f, 0.01f, 0.06f);
        m.set3(SkyField::HighlightTintR, 0.06f, 0.035f, 0.0f);
        m.set(SkyField::Bloom, 0.65f);
        m.set(SkyField::Vignette, 0.35f);
        m.set(SkyField::Grain, 0.02f);
    } else if (id == "dawn") {
        m.set(SkyField::SunLux, 3.0f);
        m.set3(SkyField::SunColorR, 1.0f, 0.55f, 0.3f);
        m.set(SkyField::SunDiscScale, 1.3f);
        m.set3(SkyField::ZenithColorR, 0.25f, 0.35f, 0.7f);
        m.set3(SkyField::HorizonColorR, 1.0f, 0.55f, 0.38f);
        m.set(SkyField::SkyLight, 0.7f);
        m.set3(SkyField::SkyLightTintR, 0.9f, 0.85f, 1.0f);
        m.set(SkyField::FogDensity, 0.045f);
        m.set(SkyField::FogFalloff, 0.35f);
        m.set3(SkyField::FogColorR, 0.9f, 0.62f, 0.55f);
        m.set(SkyField::FogVolumetric, 0.55f);
        m.set(SkyField::CloudCoverage, 0.35f);
        m.set3(SkyField::CloudColorR, 1.0f, 0.7f, 0.6f);
        m.set(SkyField::Stars, 0.05f);
        m.set(SkyField::WindBase, 1.2f);
        m.set(SkyField::Exposure, 0.4f);
        m.set(SkyField::Temperature, 5000.0f);
        m.set(SkyField::Saturation, 1.1f);
        m.set3(SkyField::ShadowTintR, 0.03f, 0.02f, 0.09f);   // lavender
        m.set3(SkyField::HighlightTintR, 0.05f, 0.025f, 0.0f);
        m.set(SkyField::Bloom, 0.55f);
    } else if (id == "morning") {
        m.set(SkyField::SunLux, 7.0f);
        m.set3(SkyField::SunColorR, 1.0f, 0.9f, 0.75f);
        m.set3(SkyField::ZenithColorR, 0.2f, 0.42f, 0.88f);
        m.set3(SkyField::HorizonColorR, 0.72f, 0.8f, 0.92f);
        m.set3(SkyField::SkyLightTintR, 0.95f, 0.97f, 1.0f);
        m.set3(SkyField::FogColorR, 0.72f, 0.78f, 0.9f);
        m.set(SkyField::FogVolumetric, 0.15f);
        m.set(SkyField::WindBase, 1.8f);
        m.set(SkyField::Exposure, 0.05f);
        m.set(SkyField::Temperature, 6000.0f);
        m.set(SkyField::Saturation, 1.05f);
        m.set3(SkyField::ShadowTintR, 0.01f, 0.02f, 0.05f);   // teal-blue shade
        m.set3(SkyField::HighlightTintR, 0.02f, 0.01f, 0.0f);
        m.set(SkyField::Bloom, 0.4f);
        m.set(SkyField::Vignette, 0.25f);
    } else if (id == "noon") {
        m.set(SkyField::SunLux, 10.0f);
        m.set3(SkyField::SunColorR, 1.0f, 0.97f, 0.92f);
        m.set3(SkyField::ZenithColorR, 0.16f, 0.4f, 0.95f);
        m.set3(SkyField::HorizonColorR, 0.78f, 0.85f, 0.95f);
        m.set(SkyField::SkyLight, 1.1f);
        m.set(SkyField::FogDensity, 0.012f);
        m.set3(SkyField::FogColorR, 0.78f, 0.84f, 0.95f);
        m.set(SkyField::CloudCoverage, 0.25f);
        m.set(SkyField::WindBase, 1.0f);
        m.set(SkyField::Exposure, -0.25f);
        m.set(SkyField::Contrast, 1.05f);
        m.set3(SkyField::ShadowTintR, 0.0f, 0.02f, 0.06f);    // pool of blue shade in warm noon
        m.set3(SkyField::HighlightTintR, 0.02f, 0.015f, 0.0f);
        m.set(SkyField::Bloom, 0.3f);
        m.set(SkyField::Vignette, 0.2f);
    } else if (id == "afternoon") {
        m.set(SkyField::SunLux, 8.0f);
        m.set3(SkyField::SunColorR, 1.0f, 0.88f, 0.7f);
        m.set3(SkyField::ZenithColorR, 0.2f, 0.42f, 0.9f);
        m.set3(SkyField::HorizonColorR, 0.82f, 0.82f, 0.86f);
        m.set(SkyField::SkyLight, 1.0f);
        m.set(SkyField::FogDensity, 0.018f);
        m.set3(SkyField::FogColorR, 0.85f, 0.82f, 0.82f);
        m.set(SkyField::FogVolumetric, 0.15f);
        m.set(SkyField::WindBase, 1.4f);
        m.set(SkyField::Exposure, -0.1f);
        m.set(SkyField::Temperature, 5800.0f);
        m.set(SkyField::Saturation, 1.05f);
        m.set3(SkyField::ShadowTintR, 0.02f, 0.02f, 0.07f);
        m.set3(SkyField::HighlightTintR, 0.03f, 0.02f, 0.0f);
        m.set(SkyField::Bloom, 0.4f);
    } else if (id == "golden") {
        m.set(SkyField::SunLux, 4.0f);
        m.set3(SkyField::SunColorR, 1.0f, 0.62f, 0.28f);
        m.set(SkyField::SunDiscScale, 1.2f);
        m.set3(SkyField::ZenithColorR, 0.32f, 0.42f, 0.78f);
        m.set3(SkyField::HorizonColorR, 1.0f, 0.68f, 0.38f);
        m.set(SkyField::SkyLight, 0.8f);
        m.set3(SkyField::SkyLightTintR, 1.0f, 0.9f, 0.85f);
        m.set(SkyField::FogDensity, 0.03f);
        m.set3(SkyField::FogColorR, 1.0f, 0.72f, 0.45f);
        m.set(SkyField::FogVolumetric, 0.45f);
        m.set3(SkyField::CloudColorR, 1.0f, 0.75f, 0.55f);
        m.set(SkyField::WindBase, 1.2f);
        m.set(SkyField::Exposure, 0.3f);
        m.set(SkyField::Temperature, 4300.0f);
        m.set(SkyField::Saturation, 1.15f);
        m.set3(SkyField::ShadowTintR, 0.05f, 0.02f, 0.09f);   // plum
        m.set3(SkyField::HighlightTintR, 0.05f, 0.03f, 0.0f);
        m.set(SkyField::Bloom, 0.6f);
    } else if (id == "sunset") {
        m.set(SkyField::SunLux, 1.8f);
        m.set3(SkyField::SunColorR, 1.0f, 0.42f, 0.18f);
        m.set(SkyField::SunDiscScale, 1.5f);
        m.set3(SkyField::ZenithColorR, 0.22f, 0.24f, 0.55f);
        m.set3(SkyField::HorizonColorR, 1.0f, 0.45f, 0.25f);
        m.set(SkyField::SkyLight, 0.6f);
        m.set3(SkyField::SkyLightTintR, 1.0f, 0.8f, 0.85f);
        m.set(SkyField::FogDensity, 0.04f);
        m.set3(SkyField::FogColorR, 0.85f, 0.45f, 0.4f);
        m.set(SkyField::FogVolumetric, 0.5f);
        m.set(SkyField::CloudCoverage, 0.4f);
        m.set3(SkyField::CloudColorR, 1.0f, 0.5f, 0.4f);
        m.set(SkyField::WindBase, 0.9f);
        m.set(SkyField::Exposure, 0.6f);
        m.set(SkyField::Temperature, 3800.0f);
        m.set(SkyField::Saturation, 1.2f);
        m.set3(SkyField::ShadowTintR, 0.06f, 0.02f, 0.1f);
        m.set3(SkyField::HighlightTintR, 0.06f, 0.02f, 0.0f);
        m.set(SkyField::Bloom, 0.7f);
        m.set(SkyField::Vignette, 0.35f);
    } else if (id == "dusk") {
        m.set(SkyField::SunLux, 0.3f);
        m.set3(SkyField::SunColorR, 1.0f, 0.45f, 0.3f);
        m.set(SkyField::MoonLux, 0.08f);
        m.set3(SkyField::ZenithColorR, 0.08f, 0.1f, 0.3f);
        m.set3(SkyField::HorizonColorR, 0.65f, 0.38f, 0.4f);
        m.set(SkyField::SkyLight, 0.45f);
        m.set3(SkyField::SkyLightTintR, 0.8f, 0.75f, 1.0f);
        m.set(SkyField::FogDensity, 0.04f);
        m.set3(SkyField::FogColorR, 0.32f, 0.25f, 0.38f);
        m.set(SkyField::FogVolumetric, 0.35f);
        m.set(SkyField::CloudCoverage, 0.35f);
        m.set3(SkyField::CloudColorR, 0.6f, 0.4f, 0.5f);
        m.set(SkyField::Stars, 0.15f);
        m.set(SkyField::WindBase, 0.7f);
        m.set(SkyField::Exposure, 0.9f);
        m.set(SkyField::Temperature, 7000.0f);
        m.set(SkyField::Saturation, 1.05f);
        m.set3(SkyField::ShadowTintR, 0.03f, 0.01f, 0.07f);
        m.set3(SkyField::HighlightTintR, 0.06f, 0.03f, 0.0f);  // lit windows in violet dusk
        m.set(SkyField::Bloom, 0.65f);
        m.set(SkyField::Vignette, 0.35f);
    } else if (id == "overcast") {
        m.set(SkyField::SunLux, 3.5f);
        m.set3(SkyField::SunColorR, 0.9f, 0.92f, 0.95f);
        m.set(SkyField::SunDiscScale, 0.0f);
        m.set3(SkyField::ZenithColorR, 0.45f, 0.5f, 0.58f);
        m.set3(SkyField::HorizonColorR, 0.68f, 0.7f, 0.74f);
        m.set(SkyField::SkyLight, 1.3f);
        m.set3(SkyField::SkyLightTintR, 0.92f, 0.95f, 1.0f);
        m.set(SkyField::FogDensity, 0.035f);
        m.set3(SkyField::FogColorR, 0.6f, 0.63f, 0.68f);
        m.set(SkyField::FogVolumetric, 0.2f);
        m.set(SkyField::CloudCoverage, 0.95f);
        m.set(SkyField::CloudDensity, 0.8f);
        m.set3(SkyField::CloudColorR, 0.75f, 0.77f, 0.8f);
        m.set(SkyField::WindBase, 2.5f);
        m.set(SkyField::WindGust, 0.45f);
        m.set(SkyField::Exposure, 0.4f);
        m.set(SkyField::Temperature, 7000.0f);
        m.set(SkyField::Saturation, 0.85f);
        m.set(SkyField::Contrast, 0.95f);
        m.set3(SkyField::ShadowTintR, 0.01f, 0.015f, 0.03f);
        m.set3(SkyField::HighlightTintR, 0.02f, 0.015f, 0.0f);
        m.set(SkyField::Bloom, 0.3f);
    } else if (id == "overcast_snow") {
        m.set(SkyField::SunLux, 2.5f);
        m.set3(SkyField::SunColorR, 0.92f, 0.95f, 1.0f);
        m.set(SkyField::SunDiscScale, 0.0f);
        m.set3(SkyField::ZenithColorR, 0.5f, 0.55f, 0.65f);
        m.set3(SkyField::HorizonColorR, 0.78f, 0.8f, 0.86f);
        m.set(SkyField::SkyLight, 1.4f);
        m.set3(SkyField::SkyLightTintR, 0.85f, 0.92f, 1.0f);
        m.set(SkyField::FogDensity, 0.05f);
        m.set(SkyField::FogFalloff, 0.3f);
        m.set3(SkyField::FogColorR, 0.72f, 0.76f, 0.84f);
        m.set(SkyField::FogVolumetric, 0.3f);
        m.set(SkyField::CloudCoverage, 1.0f);
        m.set(SkyField::CloudDensity, 0.85f);
        m.set3(SkyField::CloudColorR, 0.82f, 0.84f, 0.9f);
        m.set(SkyField::WindBase, 1.5f);
        m.set(SkyField::WindGust, 0.35f);
        m.set(SkyField::Exposure, 0.5f);
        m.set(SkyField::Temperature, 7600.0f);
        m.set(SkyField::Saturation, 0.8f);
        m.set(SkyField::Contrast, 0.95f);
        m.set3(SkyField::ShadowTintR, 0.02f, 0.03f, 0.07f);
        m.set3(SkyField::HighlightTintR, 0.03f, 0.02f, 0.0f);
        m.set(SkyField::Bloom, 0.35f);
    } else {
        return false;
    }
    out = m;
    return true;
}

bool parse_mood_color(const json::Value& v, float* out3, json::Diag* diag) {
    float c[3] = {0.0f, 0.0f, 0.0f};
    if (v.is_string()) {
        Color s;
        if (!parse_hex_color(v.as_string(), s)) {
            if (diag != nullptr) diag->error(v, "colour must be \"#rrggbb\", \"#rrggbbaa\" or [r, g, b]");
            return false;
        }
        const Color lin = srgb_to_linear(s);
        c[0] = lin.r;
        c[1] = lin.g;
        c[2] = lin.b;
    } else if (v.is_array() && (v.size() == 3 || v.size() == 4)) {
        for (std::size_t i = 0; i < v.size(); ++i) {
            const json::Value& e = v.at(i);
            const float x = e.as_float(-1.0f);
            if (!e.is_number() || !is_finite(x) || x < 0.0f) {
                if (diag != nullptr) diag->error(e, "colour channels must be finite numbers >= 0");
                return false;
            }
            if (i < 3) c[i] = x;
        }
    } else {
        if (diag != nullptr) diag->error(v, "colour must be \"#rrggbb\", \"#rrggbbaa\" or [r, g, b]");
        return false;
    }
    out3[0] = c[0];
    out3[1] = c[1];
    out3[2] = c[2];
    return true;
}

bool parse_mood_fields(const json::Value& obj, json::Diag& diag, std::string_view what,
                       std::vector<std::pair<SkyField, float>>& out) {
    if (!obj.is_object()) {
        diag.error(obj, cat({what, " must be an object of mood fields"}));
        return false;
    }
    bool ok = true;
    for (std::size_t i = 0; i < obj.size(); ++i) {
        const json::Member& m = obj.member(i);
        SkyField f = SkyField::Count;
        bool is_color = false;
        if (!sky_field_from_json_name(m.key, f, is_color)) {
            diag.error(m.value, cat({what, ": unknown mood field \"", m.key, "\""}));
            ok = false;
            continue;
        }
        if (is_color) {
            float c[3] = {0.0f, 0.0f, 0.0f};
            if (!parse_mood_color(m.value, c, &diag)) {
                ok = false;
                continue;
            }
            const std::size_t r = static_cast<std::size_t>(f);
            for (std::size_t k = 0; k < 3; ++k) out.emplace_back(field_at(r + k), c[k]);
            continue;
        }
        const float x = m.value.as_float(0.0f);
        if (!m.value.is_number() || !is_finite(x)) {
            diag.error(m.value, cat({what, ".", m.key, " must be a finite number"}));
            ok = false;
            continue;
        }
        float lo = 0.0f;
        float hi = 0.0f;
        sky_field_range(f, lo, hi);
        if (x < lo || x > hi) {
            diag.warn(m.value, cat({what, ".", m.key, " = ", fmt_num(static_cast<double>(x)), " is outside ",
                                    fmt_num(static_cast<double>(lo)), "..", fmt_num(static_cast<double>(hi)),
                                    " (clamped at runtime)"}));
        }
        out.emplace_back(f, x);
    }
    return ok;
}

void apply_mood_overrides(Mood& m, const std::vector<std::pair<SkyField, float>>& overrides) {
    for (const auto& o : overrides) {
        const std::size_t i = static_cast<std::size_t>(o.first);
        if (i < sky_field_count) m.v[i] = o.second;
    }
}

}  // namespace st
