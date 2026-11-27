// st_curve.h - easing, keyframe tracks (step / linear / monotone cubic, optionally cyclic),
// colour gradients, polylines with arc-length parametrisation, critically damped smoothing.
// Owner: ARCH.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "st_math.h"

namespace st {

// ---- Easing (t in [0,1] -> [0,1], clamped input) ----
enum class Ease : std::uint8_t {
    Linear,
    InQuad, OutQuad, InOutQuad,
    InCubic, OutCubic, InOutCubic,
    InQuart, OutQuart, InOutQuart,
    InSine, OutSine, InOutSine,
    InExpo, OutExpo, InOutExpo,
    InBack, OutBack, InOutBack,
    OutBounce,
    Smooth,  // smoothstep
    Step,    // 0 until t >= 1
    Count
};
float ease(Ease e, float t);
// Names are snake_case: "linear", "in_quad", "out_quad", "in_out_quad", ..., "out_bounce",
// "smooth", "step".
bool parse_ease(std::string_view name, Ease& out);
std::string_view ease_name(Ease e);

// ---- Scalar keyframe track ----
enum class Interp : std::uint8_t { Step, Linear, Cubic };  // Cubic = monotone (Fritsch-Carlson)
bool parse_interp(std::string_view name, Interp& out);      // "step", "linear", "cubic"

struct Key {
    float x = 0.0f;
    float y = 0.0f;
};

// A function y(x) through keys. Keys must have strictly increasing x.
// Non-cyclic: clamps outside the key range. Cyclic (period > 0): the track repeats with the
// given period; keys must span less than one period; the segment from the last key to the
// first key + period is interpolated like any other, so hour tracks wrap through midnight.
// Monotone cubic never overshoots: between two keys the value stays within their range.
class Track {
public:
    // Returns false (and leaves the track empty) when keys are empty, unsorted, contain
    // non-finite values, or do not fit within one period.
    bool set(const std::vector<Key>& keys, Interp interp, float period);
    void set_constant(float value);
    bool empty() const { return keys_.empty(); }
    float eval(float x) const;
    const std::vector<Key>& keys() const { return keys_; }
    Interp interp() const { return interp_; }
    float period() const { return period_; }

private:
    void build_tangents();
    std::vector<Key> keys_;
    std::vector<float> tangents_;
    Interp interp_ = Interp::Linear;
    float period_ = 0.0f;
};

// ---- Colour gradient: one Track per channel sharing the same x positions ----
struct ColorKey {
    float x = 0.0f;
    Color c;
};
class ColorTrack {
public:
    bool set(const std::vector<ColorKey>& keys, Interp interp, float period);
    bool empty() const { return r_.empty(); }
    Color eval(float x) const;

private:
    Track r_, g_, b_, a_;
};

// ---- Polyline with arc-length parametrisation ----
// s is the distance along the line from the first point (metres in scene space).
class Polyline {
public:
    void set(const std::vector<Vec3>& points);  // needs >= 2 points; duplicates are removed
    std::size_t count() const { return pts_.size(); }
    const std::vector<Vec3>& points() const { return pts_; }
    float length() const { return cum_.empty() ? 0.0f : cum_.back(); }
    float s_at_vertex(std::size_t i) const { return cum_[i]; }
    Vec3 point_at(float s) const;    // clamped to [0, length]
    Vec3 tangent_at(float s) const;  // unit direction of travel (toward increasing s)
    // Closest point on the line to p. Returns s; writes the squared distance if requested.
    float project(Vec3 p, float* dist_sq) const;
    // s of the first point whose x equals x (linear search along segments); -1 if none.
    float s_at_x(float x) const;

private:
    std::size_t segment_of(float s) const;
    std::vector<Vec3> pts_;
    std::vector<float> cum_;
};

// ---- Critically damped smoothing (Game Programming Gems 4, "smooth damp") ----
// Moves current toward target with no overshoot; smooth_time ~ time to reach the target.
// velocity is state owned by the caller. smooth_time <= 0 snaps.
float smooth_damp(float current, float target, float& velocity, float smooth_time, float dt);
Vec3 smooth_damp(Vec3 current, Vec3 target, Vec3& velocity, float smooth_time, float dt);
// Same for angles in degrees, taking the shortest way around.
float smooth_damp_deg(float current, float target, float& velocity, float smooth_time, float dt);
// Frame-rate independent exponential approach: rate = 1/seconds.
float exp_approach(float current, float target, float rate, float dt);

// Damped harmonic spring (semi-implicit Euler, stable for dt <= 1/60 at omega <= 60).
// omega = natural frequency (rad/s), zeta = damping ratio (1 = critical).
struct Spring1 {
    float x = 0.0f;
    float v = 0.0f;
    void step(float target, float omega, float zeta, float dt);
};
struct Spring3 {
    Vec3 x;
    Vec3 v;
    void step(Vec3 target, float omega, float zeta, float dt);
};

}  // namespace st
