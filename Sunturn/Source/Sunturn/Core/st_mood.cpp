// st_mood.cpp - Owner: M2 (field-name table written by ARCH: it is a data contract).
#include "st_mood.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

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

}  // namespace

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
    return false;
}

Mood default_mood() {
    Mood m;
    auto set3 = [&m](SkyField r, float a, float b, float c) {
        const std::size_t i = static_cast<std::size_t>(r);
        m.v[i] = a;
        m.v[i + 1] = b;
        m.v[i + 2] = c;
    };
    m.set(SkyField::SunLux, 10.0f);
    set3(SkyField::SunColorR, 1.0f, 0.95f, 0.88f);
    m.set(SkyField::SunDiscScale, 1.0f);
    m.set(SkyField::MoonLux, 0.0f);
    set3(SkyField::MoonColorR, 0.7f, 0.8f, 1.0f);
    set3(SkyField::ZenithColorR, 0.25f, 0.45f, 0.85f);
    set3(SkyField::HorizonColorR, 0.75f, 0.8f, 0.9f);
    m.set(SkyField::SkyLight, 1.0f);
    set3(SkyField::SkyLightTintR, 1.0f, 1.0f, 1.0f);
    m.set(SkyField::FogDensity, 0.02f);
    m.set(SkyField::FogFalloff, 0.2f);
    m.set(SkyField::FogBaseHeight, 0.0f);
    m.set(SkyField::FogStart, 0.0f);
    set3(SkyField::FogColorR, 0.7f, 0.75f, 0.85f);
    m.set(SkyField::FogVolumetric, 0.0f);
    set3(SkyField::FogAlbedoR, 0.9f, 0.9f, 0.9f);
    m.set(SkyField::CloudCoverage, 0.3f);
    m.set(SkyField::CloudDensity, 0.5f);
    set3(SkyField::CloudColorR, 1.0f, 1.0f, 1.0f);
    m.set(SkyField::CloudSpeed, 1.0f);
    m.set(SkyField::Stars, 0.0f);
    m.set(SkyField::Aurora, 0.0f);
    set3(SkyField::AuroraAR, 0.2f, 1.0f, 0.5f);
    set3(SkyField::AuroraBR, 0.6f, 0.3f, 1.0f);
    m.set(SkyField::WindBase, 0.5f);
    m.set(SkyField::WindGust, 0.3f);
    m.set(SkyField::Exposure, 0.0f);
    m.set(SkyField::Temperature, 6500.0f);
    m.set(SkyField::Tint, 0.0f);
    m.set(SkyField::Saturation, 1.0f);
    m.set(SkyField::Contrast, 1.0f);
    set3(SkyField::GainR, 1.0f, 1.0f, 1.0f);
    set3(SkyField::ShadowTintR, 0.0f, 0.0f, 0.0f);
    set3(SkyField::HighlightTintR, 0.0f, 0.0f, 0.0f);
    m.set(SkyField::Bloom, 0.5f);
    m.set(SkyField::BloomThreshold, 1.0f);
    m.set(SkyField::Vignette, 0.3f);
    m.set(SkyField::Grain, 0.0f);
    return m;
}

}  // namespace st
