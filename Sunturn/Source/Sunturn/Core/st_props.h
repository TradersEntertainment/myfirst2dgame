// st_props.h - dynamic props (poses, tweens, bindings, parenting) and local lights. Owner: M3.
// World transform of a prop = parent world (prop / actor / item / lale / lokum, optionally at a
// socket, if attached) * pose transform (tweened between poses with easing) with PropParam
// bindings applied on top. Bindings: x y z replace (mode set) or combine with the pose position
// (absolute for props placed with [x, y, z], relative to the anchor otherwise); yaw / pitch /
// roll rotate the prop in its pose frame (set replaces the extra rotation, which starts at 0);
// scale multiplies the pose scale; scale_x/y/z replace its components; emissive, visible,
// opacity replace the pose values. A here binding hides its owner while it blinks (R6.6).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "st_bind.h"
#include "st_chapter.h"
#include "st_curve.h"
#include "st_math.h"
#include "st_types.h"

namespace st {

struct PropState {
    Index pose = 0;                  // current (target) pose
    Index from_pose = 0;
    float tween_t = 1.0f;            // 0..1 progress
    float tween_time = 0.0f;
    Ease ease = Ease::InOutSine;
    std::uint32_t task = 0;          // RuleHost task of the running pose action
    bool visible = true;             // show / hide actions
    bool blink_hidden = false;       // a here binding's tick-blink (R6.6)
    std::vector<BindState> binds;
    float params[static_cast<std::size_t>(PropParam::Count)] = {};
    Xform world;                     // resolved this step
    float emissive = 1.0f;
    float opacity = 1.0f;
    bool shown = true;               // visible && pose visible && binding visible && !blink
    bool ride_override = false;      // a ride vehicle: world set by the ride
    Xform ride_xform;
};

struct LightState {
    std::vector<BindState> binds;
    Vec3 pos;
    Vec3 dir;
    Color color;
    float cd = 0.0f;
    float radius = 8.0f;
    bool visible = true;
    bool blink_hidden = false;
    float params[static_cast<std::size_t>(LightParam::Count)] = {};
};

}  // namespace st
