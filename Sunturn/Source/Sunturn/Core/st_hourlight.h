// st_hourlight.h - "Işığın Saati / The Hour in the Light": the pure hour-light resolver and its
// helpers (bands, tints, flame points, reach animation, actor dwell, motes). Owner: ARCH.
// Rules are cited from docs/design/MECHANIC.md (R..., K...), data from docs/design/CORE_DELTA.md
// and docs/DATA_FORMATS.md. Nothing here knows chapters, ids or the world: the world (M3)
// gathers sources and anchors each recompute, calls resolve_hour_field(), and feeds the result
// to actors (clock "here"), bindings (by "here"), rules (local_hour, hour_at, in_sky, lit_by)
// and the FrameView (pools, motes, pool lights, glass tints).
//
// ---------------------------------------------------------------- the resolver, exactly
// For every anchor a (an object authored of_place, tested at ONE point, R3.4) and every lit
// source s (a flame with reach > 0, or a beam with an hour):
//  * s is a CANDIDATE for a when they are in the same room (R4.1; room 0 = outdoors, i.e.
//    everything outside every room) and, for a point source, |a - s.point| <= s.reach (R3.1),
//    for a beam, the distance from a to a segment measured in the x/z plane is <= half_width +
//    spread * d, d = beam path length at the closest point (R9.1); and, when a is lale_shade
//    and s is not shade_exempt (the hand flame), the straight line from s.point to a does not
//    cross Lale's box in the x/y (screen) plane (R4.2).
//  * Hysteresis (R3.5): the source that OWNS a since the previous resolve stays a candidate
//    up to reach + exit_margin (beam: + exit_margin on the band). Every other source must
//    satisfy the entry threshold. Only the owner is remembered (HourAnchorState); that is the
//    complete hysteresis memory of the field (K2) besides the actor dwell (HourDwell).
//  * Ranking (R5.2, R9.2): a candidate's key is (quiet, beam, distance, index): a non-quiet
//    pool beats a quiet one; among equals a point pool beats a beam; then the nearest; exact
//    ties go to the lower source index (= authored order, sources are passed in ascending id).
//    A pool is quiet when its hour is within quiet_h of the sky hour on the 24 h circle.
//  * Switch margin (R5.2): the owner keeps a while it is a candidate in the best class and no
//    candidate of that class is more than switch_margin nearer. Otherwise the best candidate
//    takes it. No candidate: owner 0, the sky (R5.1).
//  * The local hour is the owner's hour (quiet pools included: their hour is within quiet_h of
//    the sky); hours never mix (R5.3).
// Deterministic: fixed loops in array order, no hashing, no allocation. Cost: anchors x sources
// distance tests (400 x 24 at most, CORE_DELTA 2).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_frame.h"
#include "st_math.h"

namespace st {

constexpr std::int32_t hour_band_count = 7;

// Band indices (R7.1). The hours come from game.json hour_light.bands; these are the defaults.
enum class HourBand : std::uint8_t { Night, Predawn, Dawn, Day, Sunset, Blue, Evening };

// How a band's motes drift (R7.1 "mote drift").
enum class MoteDrift : std::uint8_t { Hang, Settle, Rise, Shimmer, Sideways, Spiral, Sink };

struct HourBandSpec {
    std::string id;                // "night", "predawn", "dawn", "day", "sunset", "blue", "evening"
    float from = 0.0f;             // [from, to) on the 24 h circle; from > to wraps midnight
    float to = 0.0f;
    Color color;                   // LINEAR (game.json gives sRGB hex; the loader converts)
    MoteDrift drift = MoteDrift::Hang;
    std::string voice;             // ambience loop id of the hour voice (R7.1)
};

struct HourLokumParams {
    float walk_reach = 1.2f;       // R3.1 "kisik alev": following, in the pack, on a hint walk (0 then: R3.3)
    float settled_reach = 3.0f;    // R3.1 "acik alev": sent and arrived, staying, riding, asleep
    float walk_y = 0.45f;          // flame point above his root while walking
    float settled_y = 0.55f;       // ... while settled
    float bloom_s = 0.8f;          // R3.2 grow 1.2 -> 3.0 (out_back)
    float shrink_s = 0.5f;         // R3.2 shrink (in_out_sine)
    float kindle_range = 2.0f;     // R10: the kindle prompt appears within this distance
};

struct HourLightParams {
    float blend = 0.7f;            // pool light colour = lerp(candle_warm, band colour, blend)
    std::int32_t max_shadowed = 3; // shadowed pool lights per camera zone (MECHANIC 4 layer 3)
    Color candle_warm = {1.0f, 0.46f, 0.15f, 1.0f};  // linear (#ffb46b)
    float lokum_cd = 12.0f;        // pool light candela by source kind (CORE_DELTA 3)
    float taper_cd = 4.0f;
    float lamp_cd = 20.0f;         // default for flame props without "cd"
    float attenuation = 1.5f;      // light radius = reach * attenuation
};

struct HourMoteParams {
    float per_m = 6.5f;            // motes per metre of reach ...
    std::int32_t min_count = 8;    // ... clamped to [min_count, max_count] per pool
    std::int32_t max_count = 24;
    std::int32_t max_total = 256;  // per frame, all pools
    float size_night = 0.03f;      // metres
    float size_day = 0.09f;
    float day_lux_lo = 4.0f;       // day blend = smoothstep(lo, hi, sun_lux) (MECHANIC 4 layer 2)
    float day_lux_hi = 8.0f;
    float faint = 0.3f;            // answer level when no of_place anchor is inside
    float intensity_night = 3.0f;  // emissive scene value of a mote at night ...
    float intensity_day = 10.0f;   // ... and by day (must beat sunlit ground at ~2)
};

// One-shots of the world-native flame interactions (MECHANIC 2.2; CORE_DELTA 4.4). Sound ids.
struct HourSounds {
    std::string knee = "sfx_cmn_putdown";            // kneeling (wooden knee-tap)
    std::string match = "sfx_cmn_match_strike";
    std::string catch_wick = "sfx_cmn_candle_catch";  // Lokum's wick catches
    std::string shimmer = "tun_band_shimmer";        // glass takes the band (pitched by band)
    std::string settle = "sfx_cmn_tortoise_settle";  // Lokum settles, the flame stands up
    std::string taper_catch = "sfx_cmn_taper_fwip";  // a taper catches
    std::string lamp_catch = "sfx_prg_gas_lamp_ignite";  // a lamp catches ("fwump")
    std::string refusal = "tun_clock_tock";          // catch_if refused (with the wick spitting)
    std::string snuff = "sfx_cmn_snuff";             // blow / pinch
};

// Everything of game.json "hour_light" (DATA_FORMATS 3.1). default_hour_params() returns the
// values of CORE_DELTA 1.1; the catalogue overrides what the file gives.
struct HourParams {
    HourBandSpec bands[hour_band_count];
    float quiet_h = 0.25f;         // R5.2
    float exit_margin = 0.3f;      // R3.5
    float switch_margin = 0.25f;   // R5.2
    float actor_dwell_s = 0.5f;    // R6.5
    float here_smooth_s = 0.6f;    // R6.6 default smoothing of by "here" bindings
    float hand_forward = 0.25f;    // R3.1 hand flame point: Lale's root + forward (facing) ...
    float hand_up = 1.0f;          // ... + up
    float hand_reach = 0.8f;       // default reach of an item flame (taper)
    float prop_reach = 1.5f;       // default reach of a flame prop
    HourLokumParams lokum;
    HourLightParams light;
    HourMoteParams motes;
    HourSounds sounds;
    std::int32_t max_lit_flames = 24;  // V13 budgets
    std::int32_t max_anchors = 400;
    std::int32_t max_rooms = 6;
};

HourParams default_hour_params();

// ---------------------------------------------------------------- hours and bands (R7.1)

// Shortest distance between two hours on the 24 h circle, in [0, 12].
float hour_distance(float a, float b);
// Half-open window [a, b) on the 24 h circle (a > b wraps midnight; b - a >= 24 = all day).
// This is the semantics of hour_at() and of band membership, so that a window written on band
// edges (CHAPTERS_V2 "local >= 05:45") and the band of an hour can never disagree (V15).
bool hour_in_window(float h, float a, float b);
// Band index 0..6 of an hour (first band whose window contains it; 0 if the table has a gap).
std::int32_t hour_band(const HourParams& p, float hour);
// Linear band colour; out-of-range bands give white.
Color hour_band_color(const HourParams& p, std::int32_t band);
// R5.2: within quiet_h of the sky hour on the 24 h circle.
bool hour_is_quiet(const HourParams& p, float pool_hour, float sky_hour);
// Validator helper (CORE_DELTA 1.1): the bands cover [0, 24) exactly once, each 0 < span < 24.
// On failure problem receives a short English description.
bool hour_bands_tile_circle(const HourParams& p, std::string& problem);
// The band index of a band id ("night" .. "evening"), -1 if unknown.
std::int32_t hour_band_index(const HourParams& p, std::string_view id);

// Pool light (MECHANIC 4 layer 3): colour lerp(candle_warm, band, blend), radius reach * att.
Color pool_light_color(const HourParams& p, std::int32_t band);
float pool_light_radius(const HourParams& p, float reach);

// ---------------------------------------------------------------- flame points and reach

// R3.1 gameplay flame points (fixed offsets; sockets only draw).
// Lokum: root + walk_y up while walking, + settled_y when settled; settle_blend 0..1 blends.
Vec3 lokum_flame_point(const HourParams& p, Vec3 lokum_root, float settle_blend);
// The hand flame: Lale's root + hand_forward along her facing (+1 right / -1 left) + hand_up.
Vec3 hand_flame_point(const HourParams& p, Vec3 lale_root, float facing);

// R3.2 reach animation of Lokum's candle (and flame_reach tweens). The animation goes from
// from_reach to to_reach; t is seconds since it started. Growing uses out_back over bloom_s,
// shrinking in_out_sine over shrink_s. Gameplay uses the animated value.
float lokum_reach_at(const HourParams& p, float from_reach, float to_reach, float t);

// ---------------------------------------------------------------- the resolver

struct HourSource {
    std::uint32_t id = 0;          // stable pool id (1 Lokum, 2 hand, 100 + prop, 900 + beam)
    HourSourceKind kind = HourSourceKind::Prop;
    Vec3 point;                    // gameplay flame point (beam: unused)
    float reach = 0.0f;            // current animated reach; <= 0: no pool (the pole, a hint walk)
    float hour = 0.0f;             // the flame's hour [0, 24)
    std::int32_t room = 0;         // 0 outdoors, 1 + i for rooms[i]
    bool shade_exempt = false;     // the flame in Lale's own hand: her body never blocks it (R4.2)
    // Beam (R9): segments [beam_first, beam_first + beam_count) of HourResolveInput::segments.
    std::int32_t beam_first = 0;
    std::int32_t beam_count = 0;
    float beam_half_width = 0.5f;
    float beam_spread = 0.0f;      // metres of band half width per metre along the beam
};

// One drawn beam segment in the beam's own plane: a and b are (x, z); d0 is the beam's path
// length at a (from the source). The beam evaluator extends a segment that hits a target to
// the far edge of that target before passing it here (R9.1).
struct HourBeamSegment {
    Vec2 a;
    Vec2 b;
    float d0 = 0.0f;
};

struct HourAnchor {
    Vec3 pos;                      // the test point (hour_anchor / actor anchor / base)
    std::int32_t room = 0;
    bool lale_shade = false;       // R4.2: Lale's box blocks hour-light for this object
};

// The hysteresis memory of one anchor (K2). Cleared on load / checkpoint (clear = owner 0),
// after which the next resolve uses entry thresholds only.
struct HourAnchorState {
    std::uint32_t owner = 0;       // pool id that owns the anchor (0 = the sky)
};

struct HourAnchorResult {
    float hour = 0.0f;             // the local hour (R5.3)
    std::uint32_t owner = 0;       // pool id, 0 = the sky
    std::int32_t source = -1;      // index into the source array, -1 = the sky
    float distance = 0.0f;         // to the owner (point: 3D; beam: x/z band distance)
    bool quiet = false;            // the owner is quiet (or the sky owns it)
};

struct HourSourceResult {
    bool quiet = false;
    std::int32_t band = 0;
    std::int32_t inside = 0;       // anchors for which this source is a candidate (R7.3 "answers")
    std::int32_t owned = 0;        // anchors it owns
};

// Lale's body (R4.2): an axis-aligned box in the x/y plane, 0.45 x 1.25 m standing on her root.
struct LaleShade {
    bool active = false;
    Vec2 lo;
    Vec2 hi;
};
LaleShade lale_shade_box(Vec3 lale_root);

struct HourResolveInput {
    const HourParams* params = nullptr;
    float sky_hour = 0.0f;
    LaleShade lale;
    const HourSource* sources = nullptr;       // ascending id (= authored order, the tie rule)
    std::int32_t source_count = 0;
    const HourBeamSegment* segments = nullptr;
    std::int32_t segment_count = 0;
    const HourAnchor* anchors = nullptr;
    std::int32_t anchor_count = 0;
};

// Resolves every anchor. state (anchor_count entries) is read and updated; anchors_out
// (anchor_count) and sources_out (source_count, may be null) are overwritten. Never allocates.
void resolve_hour_field(const HourResolveInput& in, HourAnchorState* state, HourAnchorResult* anchors_out,
                        HourSourceResult* sources_out);

// Convenience owner of the resolver's arrays for the world: size once at chapter load
// (reserve), then fill sources / segments each recompute and call resolve().
class HourField {
public:
    void reserve(std::size_t anchors, std::size_t sources, std::size_t segments);
    // Anchors are fixed for a chapter (actors use their home spot, R3.4); call once at load.
    void set_anchors(const std::vector<HourAnchor>& anchors);
    void clear_sources();
    void add_source(const HourSource& s);       // in ascending id order
    void add_beam_segment(const HourBeamSegment& seg);
    // Forgets the hysteresis memory (load, checkpoint restore, K2).
    void clear_memory();
    void resolve(const HourParams& p, float sky_hour, const LaleShade& lale);

    const std::vector<HourAnchor>& anchors() const { return anchors_; }
    const std::vector<HourSource>& sources() const { return sources_; }
    const std::vector<HourBeamSegment>& segments() const { return segments_; }
    const std::vector<HourAnchorResult>& results() const { return results_; }
    const std::vector<HourSourceResult>& source_results() const { return source_results_; }
    const std::vector<HourAnchorState>& memory() const { return state_; }

private:
    std::vector<HourAnchor> anchors_;
    std::vector<HourAnchorState> state_;
    std::vector<HourAnchorResult> results_;
    std::vector<HourSource> sources_;
    std::vector<HourBeamSegment> segments_;
    std::vector<HourSourceResult> source_results_;
};

// Room of a point: 1 + the index of the first room box containing it, 0 = outdoors (R4.1).
struct HourRoom {
    Vec3 lo;
    Vec3 hi;
};
std::int32_t hour_room_of(const HourRoom* rooms, std::int32_t count, Vec3 p);

// ---------------------------------------------------------------- actor dwell (R6.5)

// What an actor (or anything reading the hour with a dwell) currently "believes". The shown
// value follows the resolver's (owner, hour) only after it held dwell seconds; a change that
// lasts less is ignored. While the sky owns both old and new value the shown hour follows the
// sky continuously (turning the sky is not a change of light).
struct HourDwell {
    float shown_hour = 0.0f;
    std::uint32_t shown_owner = 0;
    float pending_hour = 0.0f;
    std::uint32_t pending_owner = 0;
    float pending_for = 0.0f;
    bool primed = false;
};
void hour_dwell_step(HourDwell& d, float hour, std::uint32_t owner, float dt, float dwell_s);
// Snaps (load, checkpoint: K2 "actors snapped").
void hour_dwell_snap(HourDwell& d, float hour, std::uint32_t owner);

// ---------------------------------------------------------------- presentation helpers

// Fills a pool view from a source and its resolve result. strength is the world's animated
// 0..1 fade (it should target 0 while the pool is quiet, 1 otherwise).
void make_pool_view(const HourParams& p, const HourSource& s, const HourSourceResult& r, float strength,
                    const HourBeamSegment* segments, std::int32_t segment_count, HourPoolView& out);

std::int32_t pool_mote_count(const HourParams& p, float reach);
float mote_day_blend(const HourParams& p, float sun_lux);

// Appends the motes of one pool (R7.3, MECHANIC 4 layer 2): scattered through the sphere of
// its reach, denser toward the flame and thinning to nothing at the reach (no ring, no edge),
// drifting by the band's MoteDrift, deterministic for (seed, pool id, time_s). Quiet or faded
// pools (strength <= 0) and beams emit nothing. Never exceeds motes.max_total in out.
void emit_pool_motes(const HourParams& p, const HourPoolView& pool, std::uint64_t seed, float time_s, float sun_lux,
                     std::vector<MoteView>& out);

}  // namespace st
