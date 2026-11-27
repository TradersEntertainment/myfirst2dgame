// st_math.h - scalar helpers, Vec2 / Vec3 / Quat / Mat3 / Xform / Color, hour arithmetic.
// Owner: ARCH. Scene space S: metres, +X right, +Y up, +Z into the screen (TECH_SPEC 3).
#pragma once

#include <cstdint>
#include <string_view>

namespace st {

constexpr float pi_f = 3.14159265358979323846f;
constexpr float two_pi_f = 6.28318530717958647692f;
constexpr float deg_to_rad = pi_f / 180.0f;
constexpr float rad_to_deg = 180.0f / pi_f;
// A large finite sentinel used instead of numeric_limits (whose member names clash with Windows macros).
constexpr float float_big = 3.0e38f;

// Unqualified min/max are banned (Windows macros). Always use these.
template <typename T>
constexpr T min_of(T a, T b) { return b < a ? b : a; }
template <typename T>
constexpr T max_of(T a, T b) { return a < b ? b : a; }
template <typename T>
constexpr T clamp_of(T v, T lo, T hi) { return v < lo ? lo : (hi < v ? hi : v); }

float clamp01(float v);
float lerp(float a, float b, float k);
// Returns where v lies between a and b (0 at a, 1 at b). Returns 0 when a == b.
float inverse_lerp(float a, float b, float v);
float smoothstep(float edge0, float edge1, float x);
float sign_of(float v);  // -1, 0 or +1
float abs_of(float v);
bool approx_eq(float a, float b, float eps);
bool is_finite(float v);
// Floating modulo with a result in [0, period). period must be > 0.
float wrap(float v, float period);
// Angle in degrees wrapped to (-180, 180].
float wrap_deg(float deg);
// Moves cur toward target by at most max_delta (max_delta >= 0).
float move_toward(float cur, float target, float max_delta);
// Integer division helpers that never produce negative remainders.
std::int32_t mod_pos(std::int32_t a, std::int32_t b);

// ---- Hour arithmetic (chapter time t is continuous and may exceed 24; hour = t mod 24) ----
// Hour of day in [0, 24) for a continuous time value t (hours).
float hour_of(float t);
// Shortest signed difference to - from on the 24 h circle, in (-12, 12].
float hour_delta(float from, float to);
// Wrap-aware inclusive interval test on the 24 h circle.
//  - if b - a >= 24 the interval is the whole day (always true);
//  - a and b are wrapped into [0, 24); if a <= b the test is a <= h <= b, otherwise (the
//    interval crosses midnight) h >= a || h <= b.
// So between(h, 22.5, 1.5) and between(h, 22.5, 25.5) are the same interval.
bool hour_between(float h, float a, float b);

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

// Unit quaternion [x, y, z, w]; rotation applied as v' = q v q*.
struct Quat {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

// Row-major 3x3 matrix; m[r][c]. Used for basis changes and tests.
struct Mat3 {
    float m[3][3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
};

// Translation-rotation-scale. Composition ignores shear (non-uniform scale under rotation is
// applied in the child's local frame, as in Unreal and Blender object transforms).
struct Xform {
    Vec3 pos;
    Quat rot;
    Vec3 scale = {1.0f, 1.0f, 1.0f};
};

// Linear colour (or sRGB where a field says so), straight alpha.
struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

// ---- Vec2 ----
Vec2 operator+(Vec2 a, Vec2 b);
Vec2 operator-(Vec2 a, Vec2 b);
Vec2 operator*(Vec2 a, float k);
Vec2 operator*(float k, Vec2 a);
Vec2 operator-(Vec2 a);
float dot(Vec2 a, Vec2 b);
float cross(Vec2 a, Vec2 b);  // z of the 3D cross product
float length(Vec2 a);
float length_sq(Vec2 a);
Vec2 normalized(Vec2 a);      // returns (0,0) for a zero vector
Vec2 perp(Vec2 a);            // rotated +90 degrees: (-y, x)
Vec2 rotate_deg(Vec2 a, float deg);  // counter-clockwise in the x/y plane (screen: +x right, +y up)
Vec2 reflect(Vec2 d, Vec2 unit_normal);
Vec2 dir_from_deg(float deg);  // (cos, sin); 0 = +x, 90 = +y
float deg_from_dir(Vec2 d);    // atan2 in degrees, (-180, 180]

// ---- Vec3 ----
Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 a, float k);
Vec3 operator*(float k, Vec3 a);
Vec3 operator/(Vec3 a, float k);
Vec3 operator-(Vec3 a);
Vec3& operator+=(Vec3& a, Vec3 b);
Vec3& operator-=(Vec3& a, Vec3 b);
Vec3& operator*=(Vec3& a, float k);
Vec3 mul(Vec3 a, Vec3 b);  // component-wise
float dot(Vec3 a, Vec3 b);
Vec3 cross(Vec3 a, Vec3 b);
float length(Vec3 a);
float length_sq(Vec3 a);
float distance(Vec3 a, Vec3 b);
Vec3 normalized(Vec3 a);  // returns (0,0,0) for a zero vector
Vec3 lerp(Vec3 a, Vec3 b, float k);
bool approx_eq(Vec3 a, Vec3 b, float eps);
Vec2 xy(Vec3 a);

// ---- Quat ----
Quat operator*(Quat a, Quat b);  // a then... note: (a*b) v = a (b v): b is applied first
Quat conjugate(Quat q);
Quat normalized(Quat q);
float dot(Quat a, Quat b);
Quat quat_axis_angle(Vec3 unit_axis, float radians);
// Scene-space yaw convention of TECH_SPEC 3: positive yaw (degrees) turns an asset's front
// (-Z) toward +X. This is a rotation about +Y by -yaw in the right-hand rule sense.
Quat quat_from_yaw_deg(float yaw_deg);
// Inverse of quat_from_yaw_deg for rotations that are pure yaw (degrees, (-180, 180]).
float yaw_deg_of(Quat q);
// Rotation about +Z (the camera axis): positive roll turns +X toward +Y (counter-clockwise on
// screen). Used for gears, mirrors, wheels seen from the front.
Quat quat_from_roll_deg(float roll_deg);
// Rotation about +X: positive pitch turns +Y toward +Z (tips the top away from the camera).
Quat quat_from_pitch_deg(float pitch_deg);
// Applies yaw first, then pitch, then roll in the object's frame: q = yaw * pitch * roll.
Quat quat_from_ypr_deg(float yaw_deg, float pitch_deg, float roll_deg);
Vec3 rotate(Quat q, Vec3 v);
Quat slerp(Quat a, Quat b, float k);  // shortest path
Quat nlerp(Quat a, Quat b, float k);  // shortest path, normalized
// Rotation that turns unit vector from into unit vector to (shortest arc).
Quat quat_from_to(Vec3 from, Vec3 to);
Mat3 to_mat3(Quat q);
Quat quat_from_mat3(const Mat3& m);  // m must be a proper rotation
bool approx_same_rotation(Quat a, Quat b, float eps);  // q and -q are the same rotation

// ---- Mat3 ----
Mat3 operator*(const Mat3& a, const Mat3& b);
Vec3 operator*(const Mat3& a, Vec3 v);
Mat3 transpose(const Mat3& a);
float determinant(const Mat3& a);
Mat3 mat3_rows(Vec3 r0, Vec3 r1, Vec3 r2);
Mat3 mat3_scale(Vec3 s);

// ---- Xform ----
Xform xform_identity();
Xform xform_at(Vec3 pos);
// parent * child: the child expressed in the parent's frame.
Xform compose(const Xform& parent, const Xform& child);
Vec3 apply_point(const Xform& x, Vec3 p);
Vec3 apply_dir(const Xform& x, Vec3 d);  // rotation only
// Exact inverse for uniform scale; approximate (no shear) otherwise.
Xform inverse(const Xform& x);
Xform lerp(const Xform& a, const Xform& b, float k);  // pos/scale lerp, rotation slerp

// ---- Color ----
Color rgb(float r, float g, float b);
Color rgba(float r, float g, float b, float a);
Color lerp(Color a, Color b, float k);
Color operator*(Color c, float k);  // scales rgb only, alpha unchanged
Color mul(Color a, Color b);        // component-wise rgb, alpha multiplied
float srgb_to_linear(float c);
float linear_to_srgb(float c);
Color srgb_to_linear(Color c);
Color linear_to_srgb(Color c);
// Parses "#rrggbb" or "#rrggbbaa" (sRGB) into an sRGB colour. Returns false on bad input.
bool parse_hex_color(std::string_view text, Color& out);

}  // namespace st
