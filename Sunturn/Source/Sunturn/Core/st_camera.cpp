// st_camera.cpp - the camera director. Owner: M3. See st_camera.h.
#include "st_camera.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "st_curve.h"

namespace st {

namespace {

float field(const CameraParams& p, CamField f) {
    switch (f) {
        case CamField::Distance: return p.distance;
        case CamField::Height: return p.height;
        case CamField::LookHeight: return p.look_height;
        case CamField::Fov: return p.fov;
        case CamField::Lookahead: return p.lookahead;
        case CamField::Smooth: return p.smooth;
        case CamField::OffsetX: return p.offset_x;
        case CamField::Aperture: return p.aperture;
        case CamField::Sensor: return p.sensor;
        case CamField::FocusOffset: return p.focus_offset;
        case CamField::Letterbox: return p.letterbox;
        case CamField::XLo: return p.x_lo;
        case CamField::XHi: return p.x_hi;
        case CamField::Count: break;
    }
    return 0.0f;
}

void set_field(CameraParams& p, CamField f, float v) {
    switch (f) {
        case CamField::Distance: p.distance = v; break;
        case CamField::Height: p.height = v; break;
        case CamField::LookHeight: p.look_height = v; break;
        case CamField::Fov: p.fov = v; break;
        case CamField::Lookahead: p.lookahead = v; break;
        case CamField::Smooth: p.smooth = v; break;
        case CamField::OffsetX: p.offset_x = v; break;
        case CamField::Aperture: p.aperture = v; break;
        case CamField::Sensor: p.sensor = v; break;
        case CamField::FocusOffset: p.focus_offset = v; break;
        case CamField::Letterbox: p.letterbox = v; break;
        case CamField::XLo: p.x_lo = v; break;
        case CamField::XHi: p.x_hi = v; break;
        case CamField::Count: break;
    }
}

constexpr std::uint32_t cam_field_count = static_cast<std::uint32_t>(CamField::Count);

bool inside(Vec3 p, Vec3 lo, Vec3 hi) {
    return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
}

}  // namespace

void apply_camera_mask(CameraParams& base, const CameraParams& over, std::uint32_t mask) {
    for (std::uint32_t i = 0; i < cam_field_count; ++i) {
        if ((mask & (1u << i)) != 0) set_field(base, static_cast<CamField>(i), field(over, static_cast<CamField>(i)));
    }
}

CameraView default_camera_view(Vec3 follow_point, const CameraParams& p, float facing) {
    CameraView v;
    const float ahead = p.lookahead * facing;
    float x = follow_point.x + ahead + p.offset_x;
    if (p.x_lo <= p.x_hi) x = clamp_of(x, p.x_lo, p.x_hi);
    v.target = {x, follow_point.y + p.look_height, follow_point.z};
    v.pos = {x, follow_point.y + p.height, follow_point.z - p.distance};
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
    state_.target_params = chapter.camera.defaults;
}

void CameraDirector::snap() { state_.cut_pending = true; }

void CameraDirector::start_shot(Index shot, float blend) {
    if (chapter_ == nullptr || shot < 0 || static_cast<std::size_t>(shot) >= chapter_->camera.shots.size()) return;
    const ShotSpec& s = chapter_->camera.shots[static_cast<std::size_t>(shot)];
    const float b = blend < 0.0f ? s.blend : blend;
    const bool was_none = state_.shot == no_index || state_.shot_blend <= 0.0f;
    state_.shot = shot;
    state_.shot_ending = false;
    if (b <= 0.0f) {
        state_.shot_blend = 1.0f;
        state_.cut_pending = true;
    } else {
        if (was_none) state_.shot_blend = 0.0f;
        state_.shot_rate = 1.0f / b;
    }
}

void CameraDirector::end_shot(float blend) {
    if (state_.shot == no_index) return;
    const ShotSpec* s = (chapter_ != nullptr && static_cast<std::size_t>(state_.shot) < chapter_->camera.shots.size())
                            ? &chapter_->camera.shots[static_cast<std::size_t>(state_.shot)]
                            : nullptr;
    const float b = blend < 0.0f ? (s != nullptr ? s->blend : 1.0f) : blend;
    state_.shot_ending = true;
    if (b <= 0.0f) {
        state_.shot_blend = 0.0f;
        state_.shot = no_index;
        state_.shot_ending = false;
        state_.cut_pending = true;
    } else {
        state_.shot_rate = 1.0f / b;
    }
}

void CameraDirector::set_shot_pose(Vec3 pos, Vec3 look) {
    state_.shot_pos = pos;
    state_.shot_look = look;
}

bool CameraDirector::shot_settled() const {
    if (state_.shot == no_index) return true;
    return state_.shot_ending ? state_.shot_blend <= 0.0f : state_.shot_blend >= 1.0f;
}

void CameraDirector::update(float dt, Vec3 follow_point, float facing) {
    if (chapter_ == nullptr) return;
    const float step = (is_finite(dt) && dt > 0.0f) ? dt : 0.0f;
    // zones: highest priority containing the follow point (ties: authored order)
    std::int32_t zone = -1;
    std::int32_t best_pri = 0;
    for (std::size_t i = 0; i < chapter_->camera.zones.size(); ++i) {
        const CameraZone& z = chapter_->camera.zones[i];
        if (!inside(follow_point, z.lo, z.hi)) continue;
        if (zone < 0 || z.priority > best_pri) {
            zone = static_cast<std::int32_t>(i);
            best_pri = z.priority;
        }
    }
    if (zone != state_.zone) {
        state_.zone = zone;
        state_.target_params = chapter_->camera.defaults;
        float blend = 1.0f;
        if (zone >= 0) {
            const CameraZone& z = chapter_->camera.zones[static_cast<std::size_t>(zone)];
            apply_camera_mask(state_.target_params, z.params, z.set_mask);
            blend = z.blend;
        }
        state_.param_rate = blend > 0.0f ? 1.0f / blend : 0.0f;
    }
    const bool cut = state_.cut_pending || !state_.primed;
    for (std::uint32_t i = 0; i < cam_field_count; ++i) {
        const CamField f = static_cast<CamField>(i);
        const float target = field(state_.target_params, f);
        float v = field(state_.params, f);
        if (cut || state_.param_rate <= 0.0f || f == CamField::XLo || f == CamField::XHi) v = target;
        else v = exp_approach(v, target, 3.0f * state_.param_rate, step);
        set_field(state_.params, f, v);
    }
    const CameraView want = default_camera_view(follow_point, state_.params, facing);
    if (cut) {
        state_.pos = want.pos;
        state_.target = want.target;
        state_.pos_vel = Vec3{};
        state_.target_vel = Vec3{};
    } else {
        state_.pos = smooth_damp(state_.pos, want.pos, state_.pos_vel, state_.params.smooth, step);
        state_.target = smooth_damp(state_.target, want.target, state_.target_vel, state_.params.smooth, step);
    }
    // shots
    if (state_.shot != no_index) {
        if (state_.shot_ending) {
            state_.shot_blend = cut ? 0.0f : move_toward(state_.shot_blend, 0.0f, state_.shot_rate * step);
            if (state_.shot_blend <= 0.0f) {
                state_.shot = no_index;
                state_.shot_ending = false;
            }
        } else {
            state_.shot_blend = cut ? 1.0f : move_toward(state_.shot_blend, 1.0f, state_.shot_rate * step);
        }
    }
    state_.primed = true;
}

void CameraDirector::fill(CameraView& out, bool consume_cut) {
    out = CameraView{};
    const CameraParams& p = state_.params;
    out.pos = state_.pos;
    out.target = state_.target;
    out.fov_v_deg = p.fov;
    out.aperture_fstop = p.aperture;
    out.sensor_width_mm = p.sensor;
    out.letterbox = p.letterbox;
    float focus = distance(out.pos, out.target) + p.focus_offset;
    if (state_.shot != no_index && chapter_ != nullptr &&
        static_cast<std::size_t>(state_.shot) < chapter_->camera.shots.size()) {
        const ShotSpec& s = chapter_->camera.shots[static_cast<std::size_t>(state_.shot)];
        const float k = ease(Ease::InOutSine, clamp01(state_.shot_blend));
        out.pos = lerp(out.pos, state_.shot_pos, k);
        out.target = lerp(out.target, state_.shot_look, k);
        out.fov_v_deg = lerp(p.fov, s.fov, k);
        out.aperture_fstop = lerp(p.aperture, s.aperture, k);
        out.letterbox = lerp(p.letterbox, s.letterbox, k);
        const float shot_focus = s.focus > 0.0f ? s.focus : distance(state_.shot_pos, state_.shot_look);
        focus = lerp(focus, shot_focus, k);
    }
    out.focus_distance_m = max_of(0.1f, focus);
    out.cut = state_.cut_pending;
    if (consume_cut) state_.cut_pending = false;
}

}  // namespace st
