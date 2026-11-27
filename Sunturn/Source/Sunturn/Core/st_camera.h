// st_camera.h - camera director (TECH_SPEC 8). Owner: M3.
// Follow: target = Lale's rail point; camera at (x + lookahead*facing + offset_x,
// y + height, z_play - distance) looking at (x + lookahead*facing, y + look_height, z_play),
// critically damped (smooth_damp) per axis. Zone overrides blend parameters by priority with
// their blend time. Shots replace the follow camera with an authored pose, blended in/out.
// Focus distance = distance to the look point (+ focus_offset); aperture from params.
#pragma once

#include <cstdint>

#include "st_chapter.h"
#include "st_frame.h"
#include "st_math.h"

namespace st {

struct CameraState {
    CameraParams params;             // blended current parameters
    Vec3 pos;
    Vec3 pos_vel;
    Vec3 target;
    Vec3 target_vel;
    Index shot = no_index;           // active shot
    float shot_blend = 0.0f;         // 0 follow .. 1 shot
    float shot_blend_speed = 1.0f;
    bool cut_pending = true;
};

class CameraDirector {
public:
    void init(const Chapter& chapter);
    void snap();                     // next update jumps (teleport, chapter start)
    void start_shot(Index shot, float blend);
    void end_shot(float blend);
    // follow_point: Lale's world position; facing +-1; dt in seconds.
    void update(float dt, Vec3 follow_point, float facing, float letterbox_override);
    void fill(CameraView& out) const;
    const CameraState& state() const { return state_; }

private:
    const Chapter* chapter_ = nullptr;
    CameraState state_;
};

// The default camera of TECH_SPEC 8 (used by previz and tests): returns the view for a follow
// point with no smoothing.
CameraView default_camera_view(Vec3 follow_point, const CameraParams& p, float facing);

}  // namespace st
