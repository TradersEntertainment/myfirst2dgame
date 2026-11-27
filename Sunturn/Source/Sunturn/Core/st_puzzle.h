// st_puzzle.h - puzzle evaluators: shadow, beam, sequence, gears. Each exposes its state as
// output variables ("<puzzle_id>.<field>", VarKind::Output) and may emit render data.
// Owner: M1. Zone occupancy / weight plates are expression functions (weight(), in_zone())
// answered by the world; water, embers, tides, wind are variables + bindings.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "st_chapter.h"
#include "st_frame.h"
#include "st_hourlight.h"
#include "st_math.h"
#include "st_types.h"

namespace st {

class Rules;

// What the evaluators need from the world each step.
struct PuzzleInputs {
    Vec3 sun_dir;                        // toward the sun (SkyView::sun_dir)
    float sun_elevation_deg = 0.0f;
    Vec3 moon_dir;
    float moon_elevation_deg = 0.0f;
    const std::vector<Vec3>* light_positions = nullptr;  // per chapter light (world space)
    const std::vector<Index>* slot_items = nullptr;      // item in each slot (no_index = empty)
    const float* builtins = nullptr;
    const WorldQuery* world = nullptr;
    // Resolves an anchor to a world position (props move, so gnomons can be props). Without it
    // a World anchor is used as is and other anchors at their authored offset.
    Vec3 (*resolve_anchor)(const void* ctx, const Anchor& a) = nullptr;
    const void* resolve_ctx = nullptr;
    // Band colours for beams with "color": "band" (game.json hour_light); null = defaults.
    const HourParams* hour_params = nullptr;
};

struct SequenceState {
    std::int32_t progress = 0;
    std::int32_t errors = 0;
    bool done = false;
};

struct BeamResult {
    std::vector<Vec3> points;            // polyline of the beam (start, bounces..., end), scene space
    bool lit = false;                    // the source emits (if holds, sun inside accept)
    std::int32_t target = -1;            // index of the target hit, -1 none
    std::int32_t bounces = 0;
    // Hour payload (R9): while its flame burns the beam carries the flame's hour; the drawn
    // segments in the x/z plane, the one that hits a target extended to the target's far edge.
    bool carries_hour = false;
    float hour = 0.0f;
    float half_width = 0.5f;
    float spread = 0.0f;
    std::vector<HourBeamSegment> hour_segments;
    Color color;                         // drawn colour (band colour with "color": "band")
};

struct Segment2 {
    Vec2 a;
    Vec2 b;
    bool mirror = false;
    bool two_sided = true;
    std::int32_t tag = -1;               // mirror index / blocker index
};
struct BeamHit {
    std::int32_t target = -1;            // index of the first target circle hit, -1 none
    std::vector<Vec2> points;            // origin, every reflection point, the end point
    std::vector<std::int32_t> mirrors_lit;  // tags of the mirrors hit, in order (may repeat)
    std::int32_t blocker = -1;           // tag of the blocking segment that stopped it, -1 none
    Vec2 target_far;                     // where the ray leaves the target circle it hit
    float length = 0.0f;                 // path length from origin to the end point
};
class Puzzles {
public:
    void init(const Chapter& chapter);
    void reset();
    // Evaluates all puzzles and writes their outputs into rules (set_output).
    void update(float dt, const PuzzleInputs& in, Rules& rules);
    // seq_push / seq_reset actions.
    void seq_push(Index puzzle, StrId token, Rules& rules);
    void seq_reset(Index puzzle, Rules& rules);
    // Render data: beam segments and gear instances (asset of the gear item at its peg,
    // rotated by roll). ids are stable: beams 1000 + puzzle*16 + segment, gears 2000 + ...
    void emit_beams(std::vector<BeamView>& out) const;
    struct GearInstance {
        std::uint32_t id = 0;
        Index item = no_index;           // item whose asset is drawn
        Vec3 pos;
        float roll_deg = 0.0f;
    };
    void emit_gears(std::vector<GearInstance>& out) const;

    const SequenceState* sequence(Index puzzle) const;
    const BeamResult* beam(Index puzzle) const;
    // Hour-field sources of the beams that carry an hour (pool id 900 + puzzle index, kind
    // Beam, room of the beam's source): appends their segments and sources to field. Call after
    // the flame sources (ascending ids). Uses the results of the last update() (the PREVIOUS
    // step's beam, CORE_ARCHITECTURE 3 step 6). rooms: the chapter's room boxes (may be empty).
    void add_hour_sources(HourField& field, const std::vector<HourRoom>& rooms) const;

private:
    const Chapter* chapter_ = nullptr;
    std::vector<SequenceState> seq_;
    std::vector<BeamResult> beams_;
    std::vector<float> gear_angle_;      // per puzzle per peg (flattened)
    std::vector<std::int32_t> gear_offset_;
    std::vector<std::int32_t> gear_teeth_;  // per puzzle per peg (flattened): mounted teeth this step
    std::vector<float> drive_angle_;     // per puzzle: degrees the drive has turned
    std::vector<VarId> out_first_;       // per puzzle: output variable ids (see out_vars_)
    std::vector<VarId> out_vars_;
    // scratch (reused every step: no allocation in steady state)
    std::vector<Segment2> segs_;
    std::vector<Vec2> tpos_;
    std::vector<float> trad_;
    BeamHit hit_;
    std::vector<Vec2> peg_pos_;
    std::vector<std::int32_t> peg_teeth_;
    std::vector<float> peg_ratio_;

    void update_shadow(std::size_t i, const PuzzleInputs& in, Rules& rules);
    void update_beam(std::size_t i, const PuzzleInputs& in, Rules& rules);
    void update_gears(std::size_t i, float dt, const PuzzleInputs& in, Rules& rules);
    void write_sequence(std::size_t i, Rules& rules) const;
    VarId out(std::size_t puzzle, std::size_t k) const;
};

// ---- Pure helpers (unit-testable, used by the evaluators and by the validator) ----

// Shadow of point tip cast by a directional light (toward_light = direction toward the light)
// onto the plane (point, normal). Returns false if the light is parallel to the plane or the
// tip is below the plane w.r.t. the light.
bool shadow_on_plane(Vec3 tip, Vec3 toward_light, Vec3 plane_point, Vec3 plane_normal, Vec3& out);
// Same for a point light at light_pos.
bool shadow_on_plane_point_light(Vec3 tip, Vec3 light_pos, Vec3 plane_point, Vec3 plane_normal, Vec3& out);

// Traces a 2D ray from origin in dir through segments (mirrors reflect, others block) and
// target circles (stop the beam). At most max_bounces reflections (a further mirror stops the
// beam), total length max_length. A one-sided mirror reflects on the side its normal (the
// direction (a->b) rotated +90 degrees) points to and blocks on the other. Robust: the segment
// just reflected from is ignored for the next cast, hits within 1e-5 of the start are ignored,
// non-finite input yields an empty result. out keeps its capacity (no allocation once warm).
void trace_beam(Vec2 origin, Vec2 dir, const std::vector<Segment2>& segs, const std::vector<Vec2>& target_pos,
                const std::vector<float>& target_radius, std::int32_t max_bounces, float max_length, BeamHit& out);

// Gear train: pegs with positions and mounted tooth counts (0 = empty). Two gears mesh when
// the distance between pegs equals (t1 + t2) * module / 2 within tolerance. Returns the
// signed ratio output/drive (negative = opposite rotation) or 0 if not connected or jammed (a
// loop of meshing gears that cannot turn consistently, e.g. three gears meshing in a triangle).
float gear_ratio(const std::vector<Vec2>& pegs, const std::vector<std::int32_t>& teeth, float module, float tolerance,
                 std::int32_t drive, std::int32_t output);
// The ratio of every peg relative to the drive (0 = not turned by it); false when jammed.
bool gear_ratios(const std::vector<Vec2>& pegs, const std::vector<std::int32_t>& teeth, float module, float tolerance,
                 std::int32_t drive, std::vector<float>& ratio_out);

}  // namespace st
