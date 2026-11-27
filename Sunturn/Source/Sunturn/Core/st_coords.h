// st_coords.h - the ONLY place where scene space S is converted to Unreal (U) and Blender (B).
// Owner: ARCH. TECH_SPEC 3. Nobody else re-derives these.
//
//   S: metres, +X right, +Y up, +Z into the screen (left-handed). Yaw +theta turns the front
//      (-Z) toward +X.
//   U: centimetres, U = 100 * (S.x, -S.z, S.y). Basis matrix has determinant +1, so rotations
//      map as q_U = (q.x, -q.z, q.y, q.w). Yaw-only: FRotator(Pitch 0, Yaw -theta, Roll 0).
//   B: metres, B = (S.x, S.z, S.y). Basis matrix has determinant -1 (a reflection), so a
//      rotation maps as q_B = (-q.x, -q.z, -q.y, q.w). Yaw-only: rotation_euler.z = +theta.
#pragma once

#include "st_math.h"

namespace st {

// ---- Unreal ----
Mat3 ue_basis();                    // rows map S -> U directions (unit-less, no 100x)
Vec3 to_ue_pos(Vec3 s);             // centimetres
Vec3 to_ue_dir(Vec3 s);             // direction (no scaling)
Quat to_ue_quat(Quat s);
Vec3 to_ue_scale(Vec3 s);           // (s.x, s.z, s.y)
float to_ue_yaw_deg(float yaw_deg);  // FRotator.Yaw for a yaw-only scene rotation
Vec3 from_ue_pos(Vec3 u);           // inverse of to_ue_pos
Quat from_ue_quat(Quat u);

// ---- Blender ----
Mat3 blender_basis();               // rows map S -> B (determinant -1)
Vec3 to_blender_pos(Vec3 s);
Vec3 to_blender_dir(Vec3 s);
Quat to_blender_quat(Quat s);
Vec3 to_blender_scale(Vec3 s);
float to_blender_yaw_rad(float yaw_deg);  // value for rotation_euler.z (radians)
Vec3 from_blender_pos(Vec3 b);
Quat from_blender_quat(Quat b);

}  // namespace st
