// st_camera.cpp - Owner: M3. STUB (ARCH): default_camera_view implements TECH_SPEC 8 exactly
// (no smoothing); the director just follows without zones or shots.
#include "st_camera.h"

namespace st {

CameraView default_camera_view(Vec3 follow_point, const CameraParams& p, float facing) {
    CameraView v;
    const float ahead = p.lookahead * facing;
    v.target = {follow_point.x + ahead + p.offset_x, follow_point.y + p.look_height, follow_point.z};
    v.pos = {follow_point.x + ahead + p.offset_x, follow_point.y + p.height, follow_point.z - p.distance};
    v.fov_v_deg = p.fov;
    v.focus_distance_m = distance(v.pos, v.target) + p.focus_offset;
    v.aperture_fstop = p.aperture;
    v.sensor_width_mm = p.sensor;
    v.letterbox = p.letterbox;
    return v;
}

void CameraDirector::init(const Chapter& chapter) {
    chapter_ = &chapter;
    state_ = CameraState{};
    state_.params = chapter.camera.defaults;
}
void CameraDirector::snap() { state_.cut_pending = true; }
void CameraDirector::start_shot(Index shot, float) { state_.shot = shot; }
void CameraDirector::end_shot(float) { state_.shot = no_index; }
void CameraDirector::update(float, Vec3 follow_point, float facing, float) {
    const CameraView v = default_camera_view(follow_point, state_.params, facing);
    state_.pos = v.pos;
    state_.target = v.target;
}
void CameraDirector::fill(CameraView& out) const {
    out = default_camera_view({state_.target.x, state_.target.y - state_.params.look_height, state_.target.z},
                              state_.params, 0.0f);
    out.pos = state_.pos;
    out.target = state_.target;
    out.cut = state_.cut_pending;
}

}  // namespace st
