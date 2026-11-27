// st_props.h - dynamic props (poses, tweens, bindings, parenting) and local lights. Owner: M3.
// World transform of a prop = parent world (prop / actor socket / lale / lokum, if attached)
// * pose transform (tweened between poses with easing) with PropParam bindings applied on top
// (Set replaces the pose value, Mul/Add combine).
#pragma once

#include <cstdint>
#include <vector>

#include "st_bind.h"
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
    bool visible = true;
    std::vector<BindState> binds;
    Xform world;                     // resolved this step
    float emissive = 1.0f;
    float opacity = 1.0f;
};

struct LightState {
    std::vector<BindState> binds;
    Vec3 pos;
    Vec3 dir;
    Color color;
    float cd = 0.0f;
    float radius = 8.0f;
};

}  // namespace st
