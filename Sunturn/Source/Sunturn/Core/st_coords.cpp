// st_coords.cpp - Owner: ARCH.
#include "st_coords.h"

namespace st {

Mat3 ue_basis() { return mat3_rows({1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}); }
Vec3 to_ue_pos(Vec3 s) { return {100.0f * s.x, -100.0f * s.z, 100.0f * s.y}; }
Vec3 to_ue_dir(Vec3 s) { return {s.x, -s.z, s.y}; }
Quat to_ue_quat(Quat s) { return {s.x, -s.z, s.y, s.w}; }
Vec3 to_ue_scale(Vec3 s) { return {s.x, s.z, s.y}; }
float to_ue_yaw_deg(float yaw_deg) { return -yaw_deg; }
Vec3 from_ue_pos(Vec3 u) { return {u.x * 0.01f, u.z * 0.01f, -u.y * 0.01f}; }
Quat from_ue_quat(Quat u) { return {u.x, u.z, -u.y, u.w}; }

Mat3 blender_basis() { return mat3_rows({1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f}); }
Vec3 to_blender_pos(Vec3 s) { return {s.x, s.z, s.y}; }
Vec3 to_blender_dir(Vec3 s) { return {s.x, s.z, s.y}; }
Quat to_blender_quat(Quat s) { return {-s.x, -s.z, -s.y, s.w}; }
Vec3 to_blender_scale(Vec3 s) { return {s.x, s.z, s.y}; }
float to_blender_yaw_rad(float yaw_deg) { return yaw_deg * deg_to_rad; }
Vec3 from_blender_pos(Vec3 b) { return {b.x, b.z, b.y}; }
Quat from_blender_quat(Quat b) { return {-b.x, -b.z, -b.y, b.w}; }

}  // namespace st
