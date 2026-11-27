// st_math.cpp - Owner: ARCH.
#include "st_math.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace st {

float clamp01(float v) { return clamp_of(v, 0.0f, 1.0f); }
float lerp(float a, float b, float k) { return a + (b - a) * k; }
float inverse_lerp(float a, float b, float v) {
    const float d = b - a;
    if (d == 0.0f) return 0.0f;
    return (v - a) / d;
}
float smoothstep(float edge0, float edge1, float x) {
    const float k = clamp01(inverse_lerp(edge0, edge1, x));
    return k * k * (3.0f - 2.0f * k);
}
float sign_of(float v) { return v > 0.0f ? 1.0f : (v < 0.0f ? -1.0f : 0.0f); }
float abs_of(float v) { return v < 0.0f ? -v : v; }
bool approx_eq(float a, float b, float eps) { return abs_of(a - b) <= eps; }
bool is_finite(float v) { return std::isfinite(v); }

float wrap(float v, float period) {
    float r = std::fmod(v, period);
    if (r < 0.0f) r += period;
    if (r >= period) r = 0.0f;  // guards -0.0000001 + period rounding to period
    return r;
}

float wrap_deg(float deg) {
    float r = wrap(deg + 180.0f, 360.0f) - 180.0f;
    if (r <= -180.0f) r += 360.0f;
    return r;
}

float move_toward(float cur, float target, float max_delta) {
    const float d = target - cur;
    if (abs_of(d) <= max_delta) return target;
    return cur + sign_of(d) * max_delta;
}

std::int32_t mod_pos(std::int32_t a, std::int32_t b) {
    const std::int32_t r = a % b;
    return r < 0 ? r + b : r;
}

float hour_of(float t) { return wrap(t, 24.0f); }

float hour_delta(float from, float to) {
    float d = wrap(to - from, 24.0f);
    if (d > 12.0f) d -= 24.0f;
    return d;
}

bool hour_between(float h, float a, float b) {
    if (b - a >= 24.0f) return true;
    const float hh = wrap(h, 24.0f);
    const float aa = wrap(a, 24.0f);
    const float bb = wrap(b, 24.0f);
    if (aa <= bb) return hh >= aa && hh <= bb;
    return hh >= aa || hh <= bb;
}

// ---- Vec2 ----
Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
Vec2 operator*(Vec2 a, float k) { return {a.x * k, a.y * k}; }
Vec2 operator*(float k, Vec2 a) { return {a.x * k, a.y * k}; }
Vec2 operator-(Vec2 a) { return {-a.x, -a.y}; }
float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
float length(Vec2 a) { return std::sqrt(dot(a, a)); }
float length_sq(Vec2 a) { return dot(a, a); }
Vec2 normalized(Vec2 a) {
    const float l = length(a);
    if (l <= 0.0f) return {0.0f, 0.0f};
    return a * (1.0f / l);
}
Vec2 perp(Vec2 a) { return {-a.y, a.x}; }
Vec2 rotate_deg(Vec2 a, float deg) {
    const float r = deg * deg_to_rad;
    const float c = std::cos(r);
    const float s = std::sin(r);
    return {a.x * c - a.y * s, a.x * s + a.y * c};
}
Vec2 reflect(Vec2 d, Vec2 unit_normal) { return d - unit_normal * (2.0f * dot(d, unit_normal)); }
Vec2 dir_from_deg(float deg) { return {std::cos(deg * deg_to_rad), std::sin(deg * deg_to_rad)}; }
float deg_from_dir(Vec2 d) { return wrap_deg(std::atan2(d.y, d.x) * rad_to_deg); }

// ---- Vec3 ----
Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
Vec3 operator*(float k, Vec3 a) { return {a.x * k, a.y * k, a.z * k}; }
Vec3 operator/(Vec3 a, float k) { return {a.x / k, a.y / k, a.z / k}; }
Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
Vec3& operator+=(Vec3& a, Vec3 b) {
    a = a + b;
    return a;
}
Vec3& operator-=(Vec3& a, Vec3 b) {
    a = a - b;
    return a;
}
Vec3& operator*=(Vec3& a, float k) {
    a = a * k;
    return a;
}
Vec3 mul(Vec3 a, Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float length(Vec3 a) { return std::sqrt(dot(a, a)); }
float length_sq(Vec3 a) { return dot(a, a); }
float distance(Vec3 a, Vec3 b) { return length(a - b); }
Vec3 normalized(Vec3 a) {
    const float l = length(a);
    if (l <= 0.0f) return {0.0f, 0.0f, 0.0f};
    return a * (1.0f / l);
}
Vec3 lerp(Vec3 a, Vec3 b, float k) { return a + (b - a) * k; }
bool approx_eq(Vec3 a, Vec3 b, float eps) {
    return approx_eq(a.x, b.x, eps) && approx_eq(a.y, b.y, eps) && approx_eq(a.z, b.z, eps);
}
Vec2 xy(Vec3 a) { return {a.x, a.y}; }

// ---- Quat ----
Quat operator*(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat conjugate(Quat q) { return {-q.x, -q.y, -q.z, q.w}; }
float dot(Quat a, Quat b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
Quat normalized(Quat q) {
    const float l = std::sqrt(dot(q, q));
    if (l <= 0.0f) return Quat{};
    const float k = 1.0f / l;
    return {q.x * k, q.y * k, q.z * k, q.w * k};
}
Quat quat_axis_angle(Vec3 unit_axis, float radians) {
    const float s = std::sin(radians * 0.5f);
    return {unit_axis.x * s, unit_axis.y * s, unit_axis.z * s, std::cos(radians * 0.5f)};
}
Quat quat_from_yaw_deg(float yaw_deg) { return quat_axis_angle({0.0f, 1.0f, 0.0f}, -yaw_deg * deg_to_rad); }
float yaw_deg_of(Quat q) {
    // Front (-Z) rotated; yaw measured from -Z toward +X.
    const Vec3 f = rotate(q, {0.0f, 0.0f, -1.0f});
    return wrap_deg(std::atan2(f.x, -f.z) * rad_to_deg);
}
Quat quat_from_roll_deg(float roll_deg) { return quat_axis_angle({0.0f, 0.0f, 1.0f}, roll_deg * deg_to_rad); }
Quat quat_from_pitch_deg(float pitch_deg) {
    // +Y toward +Z is a right-hand rotation about +X by +pitch.
    return quat_axis_angle({1.0f, 0.0f, 0.0f}, pitch_deg * deg_to_rad);
}
Quat quat_from_ypr_deg(float yaw_deg, float pitch_deg, float roll_deg) {
    return quat_from_yaw_deg(yaw_deg) * quat_from_pitch_deg(pitch_deg) * quat_from_roll_deg(roll_deg);
}
Vec3 rotate(Quat q, Vec3 v) {
    const Vec3 u = {q.x, q.y, q.z};
    const Vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}
Quat nlerp(Quat a, Quat b, float k) {
    if (dot(a, b) < 0.0f) b = {-b.x, -b.y, -b.z, -b.w};
    return normalized({lerp(a.x, b.x, k), lerp(a.y, b.y, k), lerp(a.z, b.z, k), lerp(a.w, b.w, k)});
}
Quat slerp(Quat a, Quat b, float k) {
    float d = dot(a, b);
    if (d < 0.0f) {
        b = {-b.x, -b.y, -b.z, -b.w};
        d = -d;
    }
    if (d > 0.9995f) return nlerp(a, b, k);
    const float th = std::acos(clamp_of(d, -1.0f, 1.0f));
    const float s = std::sin(th);
    const float wa = std::sin((1.0f - k) * th) / s;
    const float wb = std::sin(k * th) / s;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}
Quat quat_from_to(Vec3 from, Vec3 to) {
    const float d = dot(from, to);
    if (d >= 1.0f - 1e-6f) return Quat{};
    if (d <= -1.0f + 1e-6f) {
        Vec3 axis = cross({1.0f, 0.0f, 0.0f}, from);
        if (length_sq(axis) < 1e-6f) axis = cross({0.0f, 1.0f, 0.0f}, from);
        return quat_axis_angle(normalized(axis), pi_f);
    }
    const Vec3 c = cross(from, to);
    return normalized({c.x, c.y, c.z, 1.0f + d});
}
Mat3 to_mat3(Quat q) {
    const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    const float xy2 = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
    const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    Mat3 r;
    r.m[0][0] = 1.0f - 2.0f * (yy + zz);
    r.m[0][1] = 2.0f * (xy2 - wz);
    r.m[0][2] = 2.0f * (xz + wy);
    r.m[1][0] = 2.0f * (xy2 + wz);
    r.m[1][1] = 1.0f - 2.0f * (xx + zz);
    r.m[1][2] = 2.0f * (yz - wx);
    r.m[2][0] = 2.0f * (xz - wy);
    r.m[2][1] = 2.0f * (yz + wx);
    r.m[2][2] = 1.0f - 2.0f * (xx + yy);
    return r;
}
Quat quat_from_mat3(const Mat3& a) {
    const float tr = a.m[0][0] + a.m[1][1] + a.m[2][2];
    Quat q;
    if (tr > 0.0f) {
        const float s = std::sqrt(tr + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (a.m[2][1] - a.m[1][2]) / s;
        q.y = (a.m[0][2] - a.m[2][0]) / s;
        q.z = (a.m[1][0] - a.m[0][1]) / s;
    } else if (a.m[0][0] > a.m[1][1] && a.m[0][0] > a.m[2][2]) {
        const float s = std::sqrt(1.0f + a.m[0][0] - a.m[1][1] - a.m[2][2]) * 2.0f;
        q.w = (a.m[2][1] - a.m[1][2]) / s;
        q.x = 0.25f * s;
        q.y = (a.m[0][1] + a.m[1][0]) / s;
        q.z = (a.m[0][2] + a.m[2][0]) / s;
    } else if (a.m[1][1] > a.m[2][2]) {
        const float s = std::sqrt(1.0f + a.m[1][1] - a.m[0][0] - a.m[2][2]) * 2.0f;
        q.w = (a.m[0][2] - a.m[2][0]) / s;
        q.x = (a.m[0][1] + a.m[1][0]) / s;
        q.y = 0.25f * s;
        q.z = (a.m[1][2] + a.m[2][1]) / s;
    } else {
        const float s = std::sqrt(1.0f + a.m[2][2] - a.m[0][0] - a.m[1][1]) * 2.0f;
        q.w = (a.m[1][0] - a.m[0][1]) / s;
        q.x = (a.m[0][2] + a.m[2][0]) / s;
        q.y = (a.m[1][2] + a.m[2][1]) / s;
        q.z = 0.25f * s;
    }
    return normalized(q);
}
bool approx_same_rotation(Quat a, Quat b, float eps) { return abs_of(dot(a, b)) >= 1.0f - eps; }

// ---- Mat3 ----
Mat3 operator*(const Mat3& a, const Mat3& b) {
    Mat3 r;
    for (std::int32_t i = 0; i < 3; ++i) {
        for (std::int32_t j = 0; j < 3; ++j) {
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
        }
    }
    return r;
}
Vec3 operator*(const Mat3& a, Vec3 v) {
    return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
            a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
            a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z};
}
Mat3 transpose(const Mat3& a) {
    Mat3 r;
    for (std::int32_t i = 0; i < 3; ++i) {
        for (std::int32_t j = 0; j < 3; ++j) r.m[i][j] = a.m[j][i];
    }
    return r;
}
float determinant(const Mat3& a) {
    return a.m[0][0] * (a.m[1][1] * a.m[2][2] - a.m[1][2] * a.m[2][1]) -
           a.m[0][1] * (a.m[1][0] * a.m[2][2] - a.m[1][2] * a.m[2][0]) +
           a.m[0][2] * (a.m[1][0] * a.m[2][1] - a.m[1][1] * a.m[2][0]);
}
Mat3 mat3_rows(Vec3 r0, Vec3 r1, Vec3 r2) {
    Mat3 r;
    r.m[0][0] = r0.x; r.m[0][1] = r0.y; r.m[0][2] = r0.z;
    r.m[1][0] = r1.x; r.m[1][1] = r1.y; r.m[1][2] = r1.z;
    r.m[2][0] = r2.x; r.m[2][1] = r2.y; r.m[2][2] = r2.z;
    return r;
}
Mat3 mat3_scale(Vec3 s) { return mat3_rows({s.x, 0.0f, 0.0f}, {0.0f, s.y, 0.0f}, {0.0f, 0.0f, s.z}); }

// ---- Xform ----
Xform xform_identity() { return Xform{}; }
Xform xform_at(Vec3 pos) {
    Xform x;
    x.pos = pos;
    return x;
}
Xform compose(const Xform& parent, const Xform& child) {
    Xform r;
    r.pos = parent.pos + rotate(parent.rot, mul(parent.scale, child.pos));
    r.rot = normalized(parent.rot * child.rot);
    r.scale = mul(parent.scale, child.scale);
    return r;
}
Vec3 apply_point(const Xform& x, Vec3 p) { return x.pos + rotate(x.rot, mul(x.scale, p)); }
Vec3 apply_dir(const Xform& x, Vec3 d) { return rotate(x.rot, d); }
Xform inverse(const Xform& x) {
    Xform r;
    r.rot = conjugate(x.rot);
    r.scale = {x.scale.x != 0.0f ? 1.0f / x.scale.x : 0.0f, x.scale.y != 0.0f ? 1.0f / x.scale.y : 0.0f,
               x.scale.z != 0.0f ? 1.0f / x.scale.z : 0.0f};
    r.pos = mul(r.scale, rotate(r.rot, -x.pos));
    return r;
}
Xform lerp(const Xform& a, const Xform& b, float k) {
    Xform r;
    r.pos = lerp(a.pos, b.pos, k);
    r.rot = slerp(a.rot, b.rot, k);
    r.scale = lerp(a.scale, b.scale, k);
    return r;
}

// ---- Color ----
Color rgb(float r, float g, float b) { return {r, g, b, 1.0f}; }
Color rgba(float r, float g, float b, float a) { return {r, g, b, a}; }
Color lerp(Color a, Color b, float k) {
    return {lerp(a.r, b.r, k), lerp(a.g, b.g, k), lerp(a.b, b.b, k), lerp(a.a, b.a, k)};
}
Color operator*(Color c, float k) { return {c.r * k, c.g * k, c.b * k, c.a}; }
Color mul(Color a, Color b) { return {a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a}; }
float srgb_to_linear(float c) {
    if (c <= 0.04045f) return c / 12.92f;
    return std::pow((c + 0.055f) / 1.055f, 2.4f);
}
float linear_to_srgb(float c) {
    if (c <= 0.0031308f) return c * 12.92f;
    return 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}
Color srgb_to_linear(Color c) { return {srgb_to_linear(c.r), srgb_to_linear(c.g), srgb_to_linear(c.b), c.a}; }
Color linear_to_srgb(Color c) { return {linear_to_srgb(c.r), linear_to_srgb(c.g), linear_to_srgb(c.b), c.a}; }

namespace {
std::int32_t hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
}  // namespace

bool parse_hex_color(std::string_view text, Color& out) {
    if (text.size() != 7 && text.size() != 9) return false;
    if (text[0] != '#') return false;
    float ch[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    const std::size_t n = (text.size() - 1) / 2;
    for (std::size_t i = 0; i < n; ++i) {
        const std::int32_t hi = hex_digit(text[1 + i * 2]);
        const std::int32_t lo = hex_digit(text[2 + i * 2]);
        if (hi < 0 || lo < 0) return false;
        ch[i] = static_cast<float>(hi * 16 + lo) / 255.0f;
    }
    out = {ch[0], ch[1], ch[2], ch[3]};
    return true;
}

}  // namespace st
