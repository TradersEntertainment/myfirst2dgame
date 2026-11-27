// st_sky.h - time of day -> complete lighting state (TECH_SPEC 7). Owner: M2.
// Sun/moon directions from the chapter's BodyPath; every mood field from the chapter's mood
// keys (presets + overrides) interpolated with cyclic monotone cubic tracks so turning time
// never pops; wind = hour track (the mood's "wind") + deterministic gust noise; the world then
// applies "sky.binds" to the Mood (apply_bindings over Mood::v, param = SkyField index) before
// the view is filled.
//
// ---------------------------------------------------------------- two layers
// 1. SkyModel + free functions: PURE. A SkyModel is built once per chapter (presets resolved,
//    keys sorted on the 24 h circle) and never changes. sample_mood(model, hour, out),
//    body_direction(path, hour), fill_sky_view(model, t, mood, gust, out) depend only on their
//    arguments, never allocate and may be called for ANY hour, many times per frame - "what
//    does the sky look like at 06:05 inside this lantern's pool while the real sky stands at
//    20:00" (MECHANIC R6, the optional "little sun": sun direction at the pool's hour).
// 2. Sky: the per-chapter object the World owns. It holds a SkyModel and the gust-noise clock
//    (the only state: real seconds advanced by update(dt)), and answers with exactly the
//    functions of layer 1, so the frame's sky and any off-hour query can never disagree.
//
// Typical use (World):
//   sky.init(chapter, catalog, errors);              // once per chapter load
//   time_control_step(chapter.time, turn, dt, t, v); // astrolabe -> continuous t
//   sky.update(dt);                                  // gust noise clock
//   Mood m; sky.mood_at(t, m); apply_bindings(chapter.sky.binds, ..., m.v.data(), sky_field_count);
//   sky.fill_view(t, m, frame.sky);                  // sun/moon, lux, wind, clamped fields
//   // off-hour query, e.g. a pool lit at 06:05:
//   Mood pool; sample_mood(sky.model(), 6.083f, pool);
//   Vec3 little_sun = body_direction(sky.model().sun, 6.083f);
//
// ---------------------------------------------------------------- the sun / moon geometry
// Frozen formula (DATA_FORMATS 3.4; puzzles depend on it, change only with re-validation of
// every chapter). Elevation e and azimuth az in degrees; azimuth is measured in the ground
// plane from +Z (into the screen, "behind the scene") toward +X (screen right):
//
//     d = (cos e * sin az,  sin e,  cos e * cos az)          unit vector TOWARD the body
//
//   top view (looking down -Y)               side view (what the camera sees, looking +Z)
//
//            +Z (far, behind the scene)               +Y        sun at p = 0.5 (peak_elev)
//             ^      az_set = +70                      ^          .  *  .
//    az_rise   \     /                                 |      .            .
//     = -70     \   /                                  |   .                  .
//      (rise)    \ /   (set)                           |  *  rise  (az<0)      * set (az>0)
//   -X <----------o----------> +X                 -X --+--------o--------------+--> +X
//                 |                                        the play path (z = 0)
//                 v -Z (camera)
//
// Day (h between rise and set, wrap-aware): day = wrap(set - rise, 24),
//   p = wrap(h - rise, 24) / day in [0, 1), e = peak_elev * sin(pi p),
//   az = lerp(az_rise, az_set, p): the body climbs from the left rear, peaks behind the scene
//   and sets right rear. Night: q = wrap(h - set, 24) / (24 - day),
//   e = -night_depth * sin(pi q), az runs back from az_set to az_rise, so the direction is
//   continuous at rise and set (e = 0 there, az continuous). rise == set: never rises.
// With |az| < 90 the light comes from behind the scene: shadows fall along the path and
// slightly toward the camera (-Z), which reads well in side view. In the play cross-section
// (the x/y plane) sunlight travels along -(d.x, d.y): sunbeam_direction_2d.
//
//   shadow of a tip T on a plane (P, n), L = d toward the light:
//        L  *                         s = T - L * ((T - P).n / (L.n))
//            \   T  (gnomon tip)
//             \  |
//   -----------s--+--------- plane      valid only while L.n > 0 (light above the plane)
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_chapter.h"
#include "st_curve.h"
#include "st_frame.h"
#include "st_math.h"
#include "st_mood.h"

namespace st {

class Catalog;

// ---------------------------------------------------------------- presets

// Parses Data/sky_presets.json: {"format": 1, "presets": {"noon_clear": {"sun_lux": 10, ...}}}.
// Fields a preset omits take default_mood() values. Bad presets are reported (file:line:col)
// and skipped; the others are still returned. Returns true when there were no errors.
bool parse_sky_presets(std::string_view file_name, std::string_view text, std::vector<MoodPreset>& out,
                       std::vector<std::string>& errors);
// Appends every built-in preset (st_mood.h) whose id is not already in presets.
void add_builtin_sky_presets(std::vector<MoodPreset>& presets);
// Preset lookup used by Sky::init and the chapter validator: the catalog (data) first, then
// the built-ins. catalog may be nullptr. Returns false (out = default_mood()) when unknown.
bool resolve_mood_preset(const Catalog* catalog, std::string_view id, Mood& out);

// ---------------------------------------------------------------- body paths (pure)

struct BodyState {
    Vec3 dir = {0.0f, 1.0f, 0.0f};  // unit, toward the body
    float elevation_deg = 0.0f;
    float azimuth_deg = 0.0f;       // from +Z toward +X
    bool day = true;                // in the rise..set part of the path
    float phase = 0.0f;             // p (day) or q (night) in [0, 1)
};

// The frozen formula above. hour may be any finite value (wrapped); a non-finite hour is
// treated as 12. Degenerate paths (rise == set) mean the body never rises.
BodyState body_state(const BodyPath& path, float hour);
// Direction toward a body for a given hour; optionally writes the elevation in degrees.
Vec3 body_direction(const BodyPath& path, float hour, float* elevation_deg = nullptr);
float body_elevation_deg(const BodyPath& path, float hour);
float body_azimuth_deg(const BodyPath& path, float hour);

// ---------------------------------------------------------------- analytic helpers (puzzles)

// Shadow of the point tip cast by a directional light (toward_light: unit-ish vector toward
// the light) onto the plane (plane_point, plane_normal): s = tip - L * ((tip - P).n / (L.n)).
// Returns false when the light grazes the plane (L.n <= 1e-6) or shines from below it
// (the plane's lit side is the one its normal points to).
bool shadow_point_on_plane(Vec3 tip, Vec3 toward_light, Vec3 plane_point, Vec3 plane_normal, Vec3& out);
// Unit 2D direction toward the body in the play cross-section (x/y plane): the expression
// builtins sun_x, sun_y. Returns (0, 1) when the body is exactly in front of/behind the scene.
Vec2 body_xy(Vec3 toward_body);
// Direction light from the body TRAVELS in the play cross-section: -(d.x, d.y) normalised.
// Returns false when the projection is degenerate (|(d.x, d.y)| < 1e-5); out is then (0, -1).
bool sunbeam_direction_2d(Vec3 toward_body, Vec2& out);
// Same as an angle in degrees (0 = +x, 90 = up, (-180, 180]); beam "accept" windows use it.
float sunbeam_angle_deg(Vec3 toward_body);
// Elevation in degrees of a direction (asin of y, clamped).
float elevation_of(Vec3 toward_body);
// Azimuth in degrees of a direction (from +Z toward +X, (-180, 180]); 0 for straight up/down.
float azimuth_of(Vec3 toward_body);

// ---------------------------------------------------------------- the astrolabe (time control)

enum class TimeLimit : std::uint8_t { None, Low, High };  // resting against an arc end

// Advances continuous chapter time t by one step of the astrolabe.
//   input     -1..1 turning input (negative = earlier); 0 lets the dial coast to rest
//   velocity  hours/s, state owned by the caller (smoothed toward input * turn_rate with the
//             time constant spec.inertia, so t has no velocity jumps)
// Modes: Fixed -> t = start, velocity 0 (the prologue). Arc -> t stays inside
// [arc_lo, arc_hi]; within a soft zone of min(0.25 h, 15 % of the arc) from an end the speed
// toward that end is limited in proportion to the remaining distance, so the dial slows down
// and settles on the stop instead of hitting it. Loop -> full day: t wraps into
// [arc_lo, arc_lo + 24) (hour is continuous; t-based expressions see a jump of exactly 24 h
// at the seam). Returns which end t rests against while input pushes into it (ratchet sound).
// Non-finite t/velocity/input are repaired (t = start, velocity = 0, input = 0). Pure.
TimeLimit time_control_step(const TimeSpec& spec, float input, float dt, float& t, float& velocity);
// Clamps / wraps a continuous time into what the mode allows (hour_to targets, restores).
float time_clamp(const TimeSpec& spec, float t);
// The continuous time showing the given hour that is closest to current_t and allowed by the
// arc (Arc: inside [lo, hi], else the arc end nearest to that hour on the 24 h circle).
float time_for_hour(const TimeSpec& spec, float current_t, float hour);

// ---------------------------------------------------------------- the sky model (pure)

// A fully resolved mood key (preset + overrides already applied).
struct MoodKeyframe {
    float hour = 0.0f;
    Mood mood;
};

// Immutable per-chapter sky data. Build it with build_sky_model (from a chapter) or
// set_sky_keys (tools, tests); copyable; queries never modify it.
struct SkyModel {
    BodyPath sun;
    BodyPath moon = BodyPath{18.0f, 6.0f, 45.0f, 60.0f, -60.0f, 20.0f};
    float moon_phase = 0.5f;           // 0 new, 0.5 full
    float gust_rate = 0.25f;           // gust noise cells per second
    std::vector<float> key_hours;      // sorted, in [0, 24)
    std::array<Track, sky_field_count> tracks{};  // one cyclic (24 h) track per field
};

// Sorts keys on the 24 h circle and builds the tracks (keys may be written across midnight:
// 22.5, 23.5, 24.5 == 0.5). Non-finite hours and a second key at the same hour are reported
// ("<where>: ...") and dropped. No keys -> default_mood() all day. Returns false if anything
// was reported.
bool set_sky_keys(SkyModel& model, std::vector<MoodKeyframe> keys, std::string_view where,
                  std::vector<std::string>& errors);
// Paths, moon phase, gust rate and keys from chapter.sky (presets through the catalog, then the
// built-ins; "set" overrides applied). Unknown presets are reported and the key uses
// default_mood(). catalog may be nullptr. Returns false if anything was reported.
bool build_sky_model(const Chapter& chapter, const Catalog* catalog, SkyModel& out, std::vector<std::string>& errors);

// Mood at an hour of the day (any finite value; wrapped; non-finite = 12). Before bindings.
void sample_mood(const SkyModel& model, float hour, Mood& out);
Mood sample_mood(const SkyModel& model, float hour);
// One field only (cheaper when a caller needs e.g. sun_lux at a pool's hour).
float sample_mood_field(const SkyModel& model, float hour, SkyField field);

// Gust noise at a point of the gust clock: gust01 in 0..1 (0.5 average), wander in -1..1.
struct GustSample {
    float gust01 = 0.5f;
    float wander = 0.0f;
};
// clock = cells (seconds * gust_rate) split into an integer cell and a fraction in [0, 1) so
// precision never decays over a long session. Smooth (C1) in the clock; deterministic.
GustSample gust_sample(std::uint32_t seed, std::int32_t cell, float frac);
// Wind from the mood's hour track and a gust sample:
//   gust = WindGust * gust01 (SkyView::gust, 0..1, foliage sway)
//   wind.x = WindBase * (1 + 1.5 * WindGust * (gust01 - 0.3))  (lulls and gusts around base)
//   wind.z = |WindBase| * 0.2 * wander                          (a little sideways wander)
Vec3 wind_vector(const Mood& mood, GustSample g, float* gust_out);

// Fills every SkyView field from continuous time t, a mood (bindings already applied) and a
// gust sample. Every mood field is sanitised (non-finite -> default, clamped to its range);
// sun/moon lux fade out over elevation -2..3 degrees; moon lux scales with the illuminated
// fraction of the phase (never below 35 % so nights stay readable). Pure, no allocation.
void fill_sky_view(const SkyModel& model, float t, const Mood& mood, GustSample gust, SkyView& out);
// sample_mood + fill_sky_view without bindings (tools, previz, tests, off-hour views).
void sample_sky_view(const SkyModel& model, float t, GustSample gust, SkyView& out);

// ---------------------------------------------------------------- the sky (per chapter, stateful)

class Sky {
public:
    // build_sky_model with the catalog's presets (then the built-ins). Problems are appended
    // to errors and the sky degrades (default mood / key dropped); returns false if any.
    bool init(const Chapter& chapter, const Catalog& catalog, std::vector<std::string>& errors);
    // Same with no catalog (tests, tools): presets come from the built-ins only.
    bool init(const Chapter& chapter, std::vector<std::string>& errors);
    // Uses an already built model (tools, tests).
    void init(const SkyModel& model);
    // Advances the gust noise clock (real seconds). Deterministic: depends only on the
    // sequence of dt values, the model's gust_rate and the seed.
    void update(float dt);
    // Mood at continuous time t (before bindings) = sample_mood(model(), hour_of(t)).
    Mood mood_at(float t) const;
    void mood_at(float t, Mood& out) const;
    // fill_sky_view(model(), t, mood, gust(), out).
    void fill_view(float t, const Mood& mood, SkyView& out) const;
    // mood_at + fill_view without bindings (tools, previz, tests).
    void sample(float t, SkyView& out) const;
    void set_seed(std::uint32_t seed_value);
    void reset_clock();
    const SkyModel& model() const { return model_; }
    GustSample gust() const { return gust_; }
    // Current gust noise in 0..1 (before scaling by the mood's gust amplitude).
    float gust_noise() const { return gust_.gust01; }
    std::size_t key_count() const { return model_.key_hours.size(); }
    const std::vector<float>& key_hours() const { return model_.key_hours; }

private:
    SkyModel model_;
    std::int32_t gust_cell_ = 0;
    float gust_frac_ = 0.0f;
    GustSample gust_;
    std::uint32_t seed_ = 1;
};

}  // namespace st
