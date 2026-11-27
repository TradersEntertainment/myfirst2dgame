// st_curve.cpp - Owner: ARCH.
#include "st_curve.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace st {

// ---------------------------------------------------------------- easing

namespace {

constexpr std::string_view ease_names[] = {
    "linear",   "in_quad",   "out_quad",   "in_out_quad", "in_cubic", "out_cubic", "in_out_cubic",
    "in_quart", "out_quart", "in_out_quart", "in_sine",   "out_sine", "in_out_sine", "in_expo",
    "out_expo", "in_out_expo", "in_back",  "out_back",  "in_out_back", "out_bounce", "smooth", "step"};
static_assert(sizeof(ease_names) / sizeof(ease_names[0]) == static_cast<std::size_t>(Ease::Count),
              "ease name table must match the Ease enum");

float out_bounce(float t) {
    const float n1 = 7.5625f;
    const float d1 = 2.75f;
    if (t < 1.0f / d1) return n1 * t * t;
    if (t < 2.0f / d1) {
        t -= 1.5f / d1;
        return n1 * t * t + 0.75f;
    }
    if (t < 2.5f / d1) {
        t -= 2.25f / d1;
        return n1 * t * t + 0.9375f;
    }
    t -= 2.625f / d1;
    return n1 * t * t + 0.984375f;
}

}  // namespace

float ease(Ease e, float t) {
    t = clamp01(t);
    const float c1 = 1.70158f;
    const float c2 = c1 * 1.525f;
    const float c3 = c1 + 1.0f;
    switch (e) {
        case Ease::Linear: return t;
        case Ease::InQuad: return t * t;
        case Ease::OutQuad: return 1.0f - (1.0f - t) * (1.0f - t);
        case Ease::InOutQuad: return t < 0.5f ? 2.0f * t * t : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
        case Ease::InCubic: return t * t * t;
        case Ease::OutCubic: {
            const float u = 1.0f - t;
            return 1.0f - u * u * u;
        }
        case Ease::InOutCubic: {
            if (t < 0.5f) return 4.0f * t * t * t;
            const float u = -2.0f * t + 2.0f;
            return 1.0f - u * u * u * 0.5f;
        }
        case Ease::InQuart: return t * t * t * t;
        case Ease::OutQuart: {
            const float u = 1.0f - t;
            return 1.0f - u * u * u * u;
        }
        case Ease::InOutQuart: {
            if (t < 0.5f) return 8.0f * t * t * t * t;
            const float u = -2.0f * t + 2.0f;
            return 1.0f - u * u * u * u * 0.5f;
        }
        case Ease::InSine: return 1.0f - std::cos(t * pi_f * 0.5f);
        case Ease::OutSine: return std::sin(t * pi_f * 0.5f);
        case Ease::InOutSine: return -(std::cos(pi_f * t) - 1.0f) * 0.5f;
        case Ease::InExpo: return t <= 0.0f ? 0.0f : std::pow(2.0f, 10.0f * t - 10.0f);
        case Ease::OutExpo: return t >= 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * t);
        case Ease::InOutExpo:
            if (t <= 0.0f) return 0.0f;
            if (t >= 1.0f) return 1.0f;
            return t < 0.5f ? std::pow(2.0f, 20.0f * t - 10.0f) * 0.5f : (2.0f - std::pow(2.0f, -20.0f * t + 10.0f)) * 0.5f;
        case Ease::InBack: return c3 * t * t * t - c1 * t * t;
        case Ease::OutBack: {
            const float u = t - 1.0f;
            return 1.0f + c3 * u * u * u + c1 * u * u;
        }
        case Ease::InOutBack:
            if (t < 0.5f) return (4.0f * t * t * ((c2 + 1.0f) * 2.0f * t - c2)) * 0.5f;
            {
                const float u = 2.0f * t - 2.0f;
                return (u * u * ((c2 + 1.0f) * u + c2) + 2.0f) * 0.5f;
            }
        case Ease::OutBounce: return out_bounce(t);
        case Ease::Smooth: return t * t * (3.0f - 2.0f * t);
        case Ease::Step: return t >= 1.0f ? 1.0f : 0.0f;
        case Ease::Count: break;
    }
    return t;
}

bool parse_ease(std::string_view name, Ease& out) {
    for (std::size_t i = 0; i < static_cast<std::size_t>(Ease::Count); ++i) {
        if (ease_names[i] == name) {
            out = static_cast<Ease>(i);
            return true;
        }
    }
    return false;
}

std::string_view ease_name(Ease e) {
    const std::size_t i = static_cast<std::size_t>(e);
    if (i >= static_cast<std::size_t>(Ease::Count)) return "linear";
    return ease_names[i];
}

bool parse_interp(std::string_view name, Interp& out) {
    if (name == "step") {
        out = Interp::Step;
    } else if (name == "linear") {
        out = Interp::Linear;
    } else if (name == "cubic") {
        out = Interp::Cubic;
    } else {
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- Track

bool Track::set(const std::vector<Key>& keys, Interp interp, float period) {
    keys_.clear();
    tangents_.clear();
    period_ = 0.0f;
    if (keys.empty()) return false;
    if (!is_finite(period) || period < 0.0f) return false;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (!is_finite(keys[i].x) || !is_finite(keys[i].y)) return false;
        if (i > 0 && !(keys[i].x > keys[i - 1].x)) return false;
    }
    if (period > 0.0f && keys.back().x - keys.front().x >= period) return false;
    keys_ = keys;
    interp_ = interp;
    period_ = period;
    build_tangents();
    return true;
}

void Track::set_constant(float value) {
    keys_.assign(1, Key{0.0f, value});
    tangents_.assign(1, 0.0f);
    period_ = 0.0f;
    interp_ = Interp::Linear;
}

void Track::build_tangents() {
    const std::size_t n = keys_.size();
    tangents_.assign(n, 0.0f);
    if (n < 2) return;
    const bool cyc = period_ > 0.0f;
    const std::size_t segs = cyc ? n : n - 1;
    std::vector<float> d(segs, 0.0f);
    for (std::size_t k = 0; k < segs; ++k) {
        const Key a = keys_[k];
        const std::size_t j = (k + 1) % n;
        const float x1 = (j == 0) ? keys_[0].x + period_ : keys_[j].x;
        d[k] = (keys_[j].y - a.y) / (x1 - a.x);
    }
    for (std::size_t k = 0; k < n; ++k) {
        float dl = 0.0f;
        float dr = 0.0f;
        bool has_l = true;
        bool has_r = true;
        if (cyc) {
            dl = d[(k + segs - 1) % segs];
            dr = d[k % segs];
        } else {
            has_l = k > 0;
            has_r = k + 1 < n;
            if (has_l) dl = d[k - 1];
            if (has_r) dr = d[k];
        }
        if (has_l && has_r) {
            tangents_[k] = (dl * dr <= 0.0f) ? 0.0f : (dl + dr) * 0.5f;
        } else {
            tangents_[k] = has_l ? dl : dr;
        }
    }
    // Fritsch-Carlson limiter.
    for (std::size_t k = 0; k < segs; ++k) {
        const std::size_t j = (k + 1) % n;
        if (d[k] == 0.0f) {
            tangents_[k] = 0.0f;
            tangents_[j] = 0.0f;
            continue;
        }
        const float a = tangents_[k] / d[k];
        const float b = tangents_[j] / d[k];
        if (a < 0.0f) tangents_[k] = 0.0f;
        if (b < 0.0f) tangents_[j] = 0.0f;
        const float s = a * a + b * b;
        if (s > 9.0f) {
            const float tau = 3.0f / std::sqrt(s);
            tangents_[k] = tau * a * d[k];
            tangents_[j] = tau * b * d[k];
        }
    }
}

float Track::eval(float x) const {
    const std::size_t n = keys_.size();
    if (n == 0) return 0.0f;
    if (n == 1) return keys_[0].y;
    std::size_t k = 0;
    float x0 = 0.0f;
    float x1 = 0.0f;
    std::size_t j = 0;
    bool found = false;
    if (period_ > 0.0f) {
        x = keys_[0].x + wrap(x - keys_[0].x, period_);
        if (x >= keys_[n - 1].x) {
            k = n - 1;
            j = 0;
            x0 = keys_[k].x;
            x1 = keys_[0].x + period_;
            found = true;
        }
    } else {
        if (x <= keys_[0].x) return keys_[0].y;
        if (x >= keys_[n - 1].x) return keys_[n - 1].y;
    }
    if (!found) {
        // Binary search for the segment with keys_[k].x <= x < keys_[k+1].x.
        std::size_t lo = 0;
        std::size_t hi = n - 1;
        while (hi - lo > 1) {
            const std::size_t mid = (lo + hi) / 2;
            if (keys_[mid].x <= x) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        k = lo;
        j = lo + 1;
        x0 = keys_[k].x;
        x1 = keys_[j].x;
    }
    const float y0 = keys_[k].y;
    const float y1 = keys_[j].y;
    if (interp_ == Interp::Step) return y0;
    const float h = x1 - x0;
    const float t = h > 0.0f ? (x - x0) / h : 0.0f;
    if (interp_ == Interp::Linear) return y0 + (y1 - y0) * t;
    const float t2 = t * t;
    const float t3 = t2 * t;
    const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
    const float h10 = t3 - 2.0f * t2 + t;
    const float h01 = -2.0f * t3 + 3.0f * t2;
    const float h11 = t3 - t2;
    return h00 * y0 + h10 * h * tangents_[k] + h01 * y1 + h11 * h * tangents_[j];
}

// ---------------------------------------------------------------- ColorTrack

bool ColorTrack::set(const std::vector<ColorKey>& keys, Interp interp, float period) {
    std::vector<Key> kr, kg, kb, ka;
    for (const ColorKey& k : keys) {
        kr.push_back({k.x, k.c.r});
        kg.push_back({k.x, k.c.g});
        kb.push_back({k.x, k.c.b});
        ka.push_back({k.x, k.c.a});
    }
    const bool ok = r_.set(kr, interp, period) && g_.set(kg, interp, period) && b_.set(kb, interp, period) &&
                    a_.set(ka, interp, period);
    if (!ok) {
        r_ = Track();
        g_ = Track();
        b_ = Track();
        a_ = Track();
    }
    return ok;
}

Color ColorTrack::eval(float x) const { return {r_.eval(x), g_.eval(x), b_.eval(x), a_.eval(x)}; }

// ---------------------------------------------------------------- Polyline

void Polyline::set(const std::vector<Vec3>& points) {
    pts_.clear();
    cum_.clear();
    for (const Vec3& p : points) {
        if (!pts_.empty() && length_sq(p - pts_.back()) < 1e-12f) continue;
        pts_.push_back(p);
    }
    float acc = 0.0f;
    for (std::size_t i = 0; i < pts_.size(); ++i) {
        if (i > 0) acc += distance(pts_[i - 1], pts_[i]);
        cum_.push_back(acc);
    }
}

std::size_t Polyline::segment_of(float s) const {
    // Index i such that cum_[i] <= s <= cum_[i+1]; requires count() >= 2.
    std::size_t lo = 0;
    std::size_t hi = pts_.size() - 1;
    while (hi - lo > 1) {
        const std::size_t mid = (lo + hi) / 2;
        if (cum_[mid] <= s) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return lo;
}

Vec3 Polyline::point_at(float s) const {
    if (pts_.empty()) return Vec3{};
    if (pts_.size() == 1) return pts_[0];
    s = clamp_of(s, 0.0f, length());
    const std::size_t i = segment_of(s);
    const float seg = cum_[i + 1] - cum_[i];
    const float k = seg > 0.0f ? (s - cum_[i]) / seg : 0.0f;
    return lerp(pts_[i], pts_[i + 1], k);
}

Vec3 Polyline::tangent_at(float s) const {
    if (pts_.size() < 2) return {1.0f, 0.0f, 0.0f};
    s = clamp_of(s, 0.0f, length());
    const std::size_t i = segment_of(s);
    return normalized(pts_[i + 1] - pts_[i]);
}

float Polyline::project(Vec3 p, float* dist_sq) const {
    if (pts_.empty()) {
        if (dist_sq != nullptr) *dist_sq = 0.0f;
        return 0.0f;
    }
    float best_s = 0.0f;
    float best_d = length_sq(p - pts_[0]);
    for (std::size_t i = 0; i + 1 < pts_.size(); ++i) {
        const Vec3 a = pts_[i];
        const Vec3 ab = pts_[i + 1] - a;
        const float l2 = length_sq(ab);
        float k = l2 > 0.0f ? dot(p - a, ab) / l2 : 0.0f;
        k = clamp01(k);
        const Vec3 q = a + ab * k;
        const float d = length_sq(p - q);
        if (d < best_d) {
            best_d = d;
            best_s = cum_[i] + (cum_[i + 1] - cum_[i]) * k;
        }
    }
    if (dist_sq != nullptr) *dist_sq = best_d;
    return best_s;
}

float Polyline::s_at_x(float x) const {
    for (std::size_t i = 0; i + 1 < pts_.size(); ++i) {
        const float x0 = pts_[i].x;
        const float x1 = pts_[i + 1].x;
        const float lo = min_of(x0, x1);
        const float hi = max_of(x0, x1);
        if (x >= lo && x <= hi) {
            const float k = (x1 != x0) ? (x - x0) / (x1 - x0) : 0.0f;
            return cum_[i] + (cum_[i + 1] - cum_[i]) * k;
        }
    }
    return -1.0f;
}

// ---------------------------------------------------------------- smoothing

float smooth_damp(float current, float target, float& velocity, float smooth_time, float dt) {
    if (smooth_time <= 1e-4f || dt <= 0.0f) {
        if (dt > 0.0f) velocity = 0.0f;
        return smooth_time <= 1e-4f ? target : current;
    }
    const float omega = 2.0f / smooth_time;
    const float x = omega * dt;
    const float ex = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    const float change = current - target;
    const float temp = (velocity + omega * change) * dt;
    velocity = (velocity - omega * temp) * ex;
    float out = target + (change + temp) * ex;
    if ((target - current > 0.0f) == (out > target)) {
        out = target;
        velocity = 0.0f;
    }
    return out;
}

Vec3 smooth_damp(Vec3 current, Vec3 target, Vec3& velocity, float smooth_time, float dt) {
    return {smooth_damp(current.x, target.x, velocity.x, smooth_time, dt),
            smooth_damp(current.y, target.y, velocity.y, smooth_time, dt),
            smooth_damp(current.z, target.z, velocity.z, smooth_time, dt)};
}

float smooth_damp_deg(float current, float target, float& velocity, float smooth_time, float dt) {
    const float t = current + wrap_deg(target - current);
    return smooth_damp(current, t, velocity, smooth_time, dt);
}

float exp_approach(float current, float target, float rate, float dt) {
    if (rate <= 0.0f) return current;
    return target + (current - target) * std::exp(-rate * dt);
}

void Spring1::step(float target, float omega, float zeta, float dt) {
    const float a = omega * omega * (target - x) - 2.0f * zeta * omega * v;
    v += a * dt;
    x += v * dt;
}

void Spring3::step(Vec3 target, float omega, float zeta, float dt) {
    const Vec3 a = (target - x) * (omega * omega) - v * (2.0f * zeta * omega);
    v += a * dt;
    x += v * dt;
}

}  // namespace st
