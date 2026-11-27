// st_camera.h - camera director (TECH_SPEC 8, DATA_FORMATS 5.9). Owner: M3.
// Follow: the point is Lale's body position (st_player.h; the director never knows how she
// moves). Camera at (x + lookahead*facing + offset_x, y + height, z_play - distance) looking at
// (x + lookahead*facing + offset_x, y + look_height, z_play), x clamped to [x_lo, x_hi],
// critically damped (smooth_damp, time constant "smooth") per axis. Zones override fields while
// the follow point is inside (highest priority wins; the parameters ease to the zone's values
// over its blend time). Shots replace the follow camera with an authored pose (optionally
// keeping their offset to a moving entity), blended in / out over their blend time.
// Focus distance = distance to the look point (+ focus_offset) or the shot's focus.
#pragma once

#include <cstdint>

#include "st_chapter.h"
#include "st_frame.h"
#include "st_math.h"

namespace st {

struct CameraState {
    CameraParams params;             // blended current parameters
    CameraParams target_params;
    float param_rate = 0.0f;         // 1 / blend of the active zone (0 = snap)
    std::int32_t zone = -1;          // active zone (-1 = defaults)
    Vec3 pos;
    Vec3 pos_vel;
    Vec3 target;
    Vec3 target_vel;
    Index shot = no_index;           // active (or fading out) shot
    float shot_blend = 0.0f;         // 0 follow .. 1 shot
    float shot_rate = 1.0f;          // blend units per second (sign = direction)
    bool shot_ending = false;
    Vec3 shot_pos;                   // resolved shot pose this step
    Vec3 shot_look;
    bool cut_pending = true;
    bool primed = false;
};

class CameraDirector {
public:
    void init(const Chapter& chapter);
    void snap();                     // next update jumps (teleport, chapter start, portal)
    void start_shot(Index shot, float blend);
    void end_shot(float blend);
    // The shot's pose: look and follow positions are resolved by the world each step.
    void set_shot_pose(Vec3 pos, Vec3 look);
    bool shot_settled() const;       // blend reached its end (shot / shot_end tasks)
    // follow_point: Lale's position; facing +-1; dt in seconds.
    void update(float dt, Vec3 follow_point, float facing);
    // Writes the view (no side effects: frame() may be called twice).
    void fill(CameraView& out) const;
    void clear_cut() { state_.cut_pending = false; }  // start of each Game::update
    const CameraState& state() const { return state_; }
    const Chapter* chapter() const { return chapter_; }

private:
    const Chapter* chapter_ = nullptr;
    CameraState state_;
};

// The default camera of TECH_SPEC 8 (used by previz and tests): returns the view for a follow
// point with no smoothing.
CameraView default_camera_view(Vec3 follow_point, const CameraParams& p, float facing);
// Applies the fields of override selected by mask (bit per CamField) onto base.
void apply_camera_mask(CameraParams& base, const CameraParams& over, std::uint32_t mask);

}  // namespace st
