// st_sky.cpp - Owner: M2. STUB (ARCH): returns a neutral midday sky.
#include "st_sky.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_catalog.h"

namespace st {

bool parse_sky_presets(std::string_view file_name, std::string_view, std::vector<MoodPreset>&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M2 stub)");
    return false;
}

Vec3 body_direction(const BodyPath&, float, float* elevation_deg) {
    if (elevation_deg != nullptr) *elevation_deg = 90.0f;
    return {0.0f, 1.0f, 0.0f};
}

bool Sky::init(const Chapter& chapter, const Catalog&, std::vector<std::string>&) {
    chapter_ = &chapter;
    return true;
}

void Sky::update(float dt) { clock_ += dt; }

Mood Sky::mood_at(float) const { return default_mood(); }

void Sky::fill_view(float t, const Mood&, SkyView& out) const {
    out = SkyView{};
    out.t = t;
    out.hour = hour_of(t);
}

}  // namespace st
