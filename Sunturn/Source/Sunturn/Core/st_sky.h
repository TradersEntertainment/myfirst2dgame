// st_sky.h - time of day -> complete lighting state (TECH_SPEC 7). Owner: M2.
// Sun/moon directions from the chapter's BodyPath; every mood field from the chapter's mood
// keys (presets + overrides) interpolated with cyclic monotone cubic tracks so turning time
// never pops; wind = base + gust noise; finally hour bindings ("sky.binds") override fields.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_chapter.h"
#include "st_curve.h"
#include "st_frame.h"
#include "st_mood.h"

namespace st {

class Catalog;

// Parses Data/sky_presets.json: {"format": 1, "presets": {"noon_clear": {"sun_lux": 10, ...}}}.
// Fields a preset omits take default_mood() values.
bool parse_sky_presets(std::string_view file_name, std::string_view text, std::vector<MoodPreset>& out,
                       std::vector<std::string>& errors);

// Direction toward a body for a given hour; writes elevation in degrees. See BodyPath.
Vec3 body_direction(const BodyPath& path, float hour, float* elevation_deg);

class Sky {
public:
    // Builds one cyclic track per SkyField from chapter.sky.keys (presets resolved through
    // the catalog). Returns false (and logs through errors) if a preset is unknown.
    bool init(const Chapter& chapter, const Catalog& catalog, std::vector<std::string>& errors);
    // Advances gust noise. Deterministic: depends only on accumulated dt and the seed.
    void update(float dt);
    // Mood at continuous time t (before bindings).
    Mood mood_at(float t) const;
    // Fills everything in SkyView from t and a mood (bindings already applied to the mood).
    void fill_view(float t, const Mood& mood, SkyView& out) const;
    void set_seed(std::uint32_t seed_value) { seed_ = seed_value; }

private:
    const Chapter* chapter_ = nullptr;
    std::array<Track, sky_field_count> tracks_{};
    float clock_ = 0.0f;
    std::uint32_t seed_ = 1;
};

}  // namespace st
