// st_hourlight.cpp - Owner: ARCH. The hour-light resolver and helpers; contract in st_hourlight.h.
#include "st_hourlight.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_curve.h"
#include "st_frame.h"
#include "st_math.h"
#include "st_rng.h"

namespace st {

namespace {

struct BandDefault {
    std::string_view id;
    float from;
    float to;
    std::string_view hex;
    MoteDrift drift;
    std::string_view voice;
};

// CORE_DELTA 1.1 / MECHANIC R7.1.
constexpr BandDefault band_defaults[hour_band_count] = {
    {"night", 23.0f, 4.0f, "#8affc8", MoteDrift::Hang, "amb_hour_night"},
    {"predawn", 4.0f, 5.75f, "#b4a8f0", MoteDrift::Settle, "amb_pro_town_hush"},
    {"dawn", 5.75f, 8.5f, "#ffa8b8", MoteDrift::Rise, "amb_kap_dawn_chorus"},
    {"day", 8.5f, 15.5f, "#fff2b0", MoteDrift::Shimmer, "amb_nil_palms_insects"},
    {"sunset", 15.5f, 19.5f, "#ffb347", MoteDrift::Sideways, "amb_hour_sunset"},
    {"blue", 19.5f, 21.0f, "#7ea2ff", MoteDrift::Spiral, "amb_prg_evening_city"},
    {"evening", 21.0f, 23.0f, "#ff5e3a", MoteDrift::Sink, "amb_hour_evening"},
};

Color linear_from_hex(std::string_view hex) {
    Color c;
    if (!parse_hex_color(hex, c)) return rgb(1.0f, 1.0f, 1.0f);
    return srgb_to_linear(c);
}

constexpr float same_hour_eps = 1.0e-4f;

// Distance from p to segment [a, b] in 2D; t receives the parameter of the closest point.
float segment_distance(Vec2 p, Vec2 a, Vec2 b, float& t) {
    const Vec2 ab = b - a;
    const float len2 = length_sq(ab);
    t = 0.0f;
    if (len2 > 1.0e-12f) t = clamp01(dot(p - a, ab) / len2);
    const Vec2 c = a + ab * t;
    return length(p - c);
}

// Does the segment p0 -> p1 cross the box (x/y plane)? Liang-Barsky clipping.
bool segment_hits_box(Vec2 p0, Vec2 p1, Vec2 lo, Vec2 hi) {
    float t0 = 0.0f;
    float t1 = 1.0f;
    const Vec2 d = p1 - p0;
    const float pv[4] = {-d.x, d.x, -d.y, d.y};
    const float qv[4] = {p0.x - lo.x, hi.x - p0.x, p0.y - lo.y, hi.y - p0.y};
    for (int i = 0; i < 4; ++i) {
        if (pv[i] == 0.0f) {
            if (qv[i] < 0.0f) return false;  // parallel and outside
            continue;
        }
        const float r = qv[i] / pv[i];
        if (pv[i] < 0.0f) {
            if (r > t1) return false;
            if (r > t0) t0 = r;
        } else {
            if (r < t0) return false;
            if (r < t1) t1 = r;
        }
    }
    return t0 <= t1;
}

// Candidate test of source s for anchor a. extra = exit margin when s owns a, else 0.
bool candidate(const HourResolveInput& in, const HourSource& s, const HourAnchor& a, float extra, float& dist) {
    if (s.room != a.room) return false;  // R4.1
    if (s.kind == HourSourceKind::Beam) {
        if (s.beam_count <= 0 || in.segments == nullptr) return false;
        const Vec2 p{a.pos.x, a.pos.z};       // R9.1: measured in the beam's own plane (x/z)
        bool hit = false;
        float best = float_big;
        for (std::int32_t k = 0; k < s.beam_count; ++k) {
            const std::int32_t si = s.beam_first + k;
            if (si < 0 || si >= in.segment_count) break;
            const HourBeamSegment& seg = in.segments[si];
            float t = 0.0f;
            const float perp = segment_distance(p, seg.a, seg.b, t);
            const float along = seg.d0 + t * length(seg.b - seg.a);
            const float band = s.beam_half_width + s.beam_spread * along + extra;
            if (perp <= band && perp < best) {
                best = perp;
                hit = true;
            }
        }
        if (!hit) return false;
        dist = best;
        return true;
    }
    if (!(s.reach > 0.0f)) return false;  // no pool (the carried pole, a hint walk: R3.3)
    const float d = distance(s.point, a.pos);
    if (!(d <= s.reach + extra)) return false;  // R3.1, R3.5
    if (a.lale_shade && !s.shade_exempt && in.lale.active) {  // R4.2
        if (segment_hits_box(xy(s.point), xy(a.pos), in.lale.lo, in.lale.hi)) return false;
    }
    dist = d;
    return true;
}

// Ranking key (R5.2, R9.2): smaller is better.
struct Rank {
    bool quiet = true;
    bool beam = true;
    float dist = float_big;
    std::int32_t index = -1;
};

bool better(const Rank& x, const Rank& y) {
    if (x.quiet != y.quiet) return !x.quiet;
    if (x.beam != y.beam) return !x.beam;
    if (x.dist != y.dist) return x.dist < y.dist;
    return x.index < y.index;
}

bool same_class(const Rank& x, const Rank& y) { return x.quiet == y.quiet && x.beam == y.beam; }

float frac01(float v) { return v - std::floor(v); }

}  // namespace

HourParams default_hour_params() {
    HourParams p;
    for (std::int32_t i = 0; i < hour_band_count; ++i) {
        const BandDefault& d = band_defaults[i];
        HourBandSpec& b = p.bands[i];
        b.id.assign(d.id.data(), d.id.size());
        b.from = d.from;
        b.to = d.to;
        b.color = linear_from_hex(d.hex);
        b.drift = d.drift;
        b.voice.assign(d.voice.data(), d.voice.size());
    }
    p.light.candle_warm = linear_from_hex("#ffb46b");
    return p;
}

// ---------------------------------------------------------------- hours and bands

float hour_distance(float a, float b) { return abs_of(hour_delta(a, b)); }

bool hour_in_window(float h, float a, float b) {
    if (b - a >= 24.0f) return true;
    const float hh = wrap(h, 24.0f);
    const float aa = wrap(a, 24.0f);
    const float bb = wrap(b, 24.0f);
    if (aa == bb) return false;
    if (aa < bb) return hh >= aa && hh < bb;
    return hh >= aa || hh < bb;
}

std::int32_t hour_band(const HourParams& p, float hour) {
    for (std::int32_t i = 0; i < hour_band_count; ++i) {
        if (hour_in_window(hour, p.bands[i].from, p.bands[i].to)) return i;
    }
    return 0;
}

Color hour_band_color(const HourParams& p, std::int32_t band) {
    if (band < 0 || band >= hour_band_count) return rgb(1.0f, 1.0f, 1.0f);
    return p.bands[band].color;
}

bool hour_is_quiet(const HourParams& p, float pool_hour, float sky_hour) {
    return hour_distance(pool_hour, sky_hour) <= p.quiet_h;
}

bool hour_bands_tile_circle(const HourParams& p, std::string& problem) {
    float total = 0.0f;
    for (std::int32_t i = 0; i < hour_band_count; ++i) {
        const HourBandSpec& b = p.bands[i];
        const float span = wrap(b.to - b.from, 24.0f);
        if (!(span > 0.0f) || !(span < 24.0f)) {
            problem = "band '" + b.id + "' has an empty or full-day span";
            return false;
        }
        total += span;
        // The middle of each band belongs to it alone.
        const float mid = b.from + 0.5f * span;
        for (std::int32_t j = 0; j < hour_band_count; ++j) {
            if (j != i && hour_in_window(mid, p.bands[j].from, p.bands[j].to)) {
                problem = "bands '" + b.id + "' and '" + p.bands[j].id + "' overlap";
                return false;
            }
        }
        // Every band ends where another one starts (no gaps).
        bool joined = false;
        for (std::int32_t j = 0; j < hour_band_count; ++j) {
            if (hour_distance(b.to, p.bands[j].from) < same_hour_eps) joined = true;
        }
        if (!joined) {
            problem = "no band starts where band '" + b.id + "' ends";
            return false;
        }
    }
    if (abs_of(total - 24.0f) > 1.0e-3f) {
        problem = "the bands do not add up to 24 hours";
        return false;
    }
    problem.clear();
    return true;
}

std::int32_t hour_band_index(const HourParams& p, std::string_view id) {
    for (std::int32_t i = 0; i < hour_band_count; ++i) {
        if (p.bands[i].id == id) return i;
    }
    return -1;
}

Color pool_light_color(const HourParams& p, std::int32_t band) {
    return lerp(p.light.candle_warm, hour_band_color(p, band), clamp01(p.light.blend));
}

float pool_light_radius(const HourParams& p, float reach) { return max_of(reach, 0.0f) * p.light.attenuation; }

// ---------------------------------------------------------------- flame points and reach

Vec3 lokum_flame_point(const HourParams& p, Vec3 lokum_root, float settle_blend) {
    const float y = lerp(p.lokum.walk_y, p.lokum.settled_y, clamp01(settle_blend));
    return Vec3{lokum_root.x, lokum_root.y + y, lokum_root.z};
}

Vec3 hand_flame_point(const HourParams& p, Vec3 lale_root, float facing) {
    const float f = facing < 0.0f ? -1.0f : 1.0f;
    return Vec3{lale_root.x + f * p.hand_forward, lale_root.y + p.hand_up, lale_root.z};
}

float lokum_reach_at(const HourParams& p, float from_reach, float to_reach, float t) {
    if (to_reach == from_reach) return to_reach;
    const bool grow = to_reach > from_reach;
    const float dur = grow ? p.lokum.bloom_s : p.lokum.shrink_s;
    if (!(dur > 0.0f) || t >= dur) return to_reach;
    if (t <= 0.0f) return from_reach;
    const float k = ease(grow ? Ease::OutBack : Ease::InOutSine, t / dur);
    return max_of(0.0f, from_reach + (to_reach - from_reach) * k);
}

// ---------------------------------------------------------------- the resolver

LaleShade lale_shade_box(Vec3 lale_root) {
    LaleShade s;
    s.active = true;
    s.lo = Vec2{lale_root.x - 0.225f, lale_root.y};
    s.hi = Vec2{lale_root.x + 0.225f, lale_root.y + 1.25f};
    return s;
}

namespace {
void resolve_with(const HourParams& p, const HourResolveInput& in, HourAnchorState* state, HourAnchorResult* anchors_out,
                  HourSourceResult* sources_out);
}  // namespace

void resolve_hour_field(const HourResolveInput& in, HourAnchorState* state, HourAnchorResult* anchors_out,
                        HourSourceResult* sources_out) {
    // HourParams owns strings and vectors: build the default only when no params are given
    // (constructing it on every call allocated in the steady state).
    if (in.params != nullptr) {
        resolve_with(*in.params, in, state, anchors_out, sources_out);
        return;
    }
    const HourParams fallback = HourParams{};
    resolve_with(fallback, in, state, anchors_out, sources_out);
}

namespace {
void resolve_with(const HourParams& p, const HourResolveInput& in, HourAnchorState* state, HourAnchorResult* anchors_out,
                  HourSourceResult* sources_out) {
    const float sky = hour_of(in.sky_hour);
    if (sources_out != nullptr) {
        for (std::int32_t i = 0; i < in.source_count; ++i) {
            HourSourceResult& r = sources_out[i];
            r = HourSourceResult{};
            r.quiet = hour_is_quiet(p, in.sources[i].hour, sky);
            r.band = hour_band(p, in.sources[i].hour);
        }
    }
    for (std::int32_t a = 0; a < in.anchor_count; ++a) {
        const HourAnchor& anchor = in.anchors[a];
        const std::uint32_t old_owner = state != nullptr ? state[a].owner : 0u;
        Rank best;
        Rank owner;
        for (std::int32_t i = 0; i < in.source_count; ++i) {
            const HourSource& s = in.sources[i];
            const bool is_owner = old_owner != 0u && s.id == old_owner;
            float d = 0.0f;
            if (!candidate(in, s, anchor, is_owner ? p.exit_margin : 0.0f, d)) continue;
            Rank r;
            r.quiet = hour_is_quiet(p, s.hour, sky);
            r.beam = s.kind == HourSourceKind::Beam;
            r.dist = d;
            r.index = i;
            if (sources_out != nullptr) sources_out[i].inside += 1;
            if (is_owner) owner = r;
            if (best.index < 0 || better(r, best)) best = r;
        }
        Rank chosen = best;
        if (owner.index >= 0 && same_class(owner, best) && owner.dist <= best.dist + p.switch_margin) chosen = owner;
        HourAnchorResult& out = anchors_out[a];
        if (chosen.index < 0) {
            out.hour = sky;
            out.owner = 0;
            out.source = -1;
            out.distance = 0.0f;
            out.quiet = true;
        } else {
            const HourSource& s = in.sources[chosen.index];
            out.hour = hour_of(s.hour);
            out.owner = s.id;
            out.source = chosen.index;
            out.distance = chosen.dist;
            out.quiet = chosen.quiet;
            if (sources_out != nullptr) sources_out[chosen.index].owned += 1;
        }
        if (state != nullptr) state[a].owner = out.owner;
    }
}
}  // namespace

void HourField::reserve(std::size_t anchors, std::size_t sources, std::size_t segments) {
    anchors_.reserve(anchors);
    state_.reserve(anchors);
    results_.reserve(anchors);
    sources_.reserve(sources);
    source_results_.reserve(sources);
    segments_.reserve(segments);
}

void HourField::set_anchors(const std::vector<HourAnchor>& anchors) {
    anchors_ = anchors;
    state_.assign(anchors_.size(), HourAnchorState{});
    results_.assign(anchors_.size(), HourAnchorResult{});
}

void HourField::clear_sources() {
    sources_.clear();
    segments_.clear();
}

void HourField::add_source(const HourSource& s) { sources_.push_back(s); }

void HourField::add_beam_segment(const HourBeamSegment& seg) { segments_.push_back(seg); }

void HourField::clear_memory() {
    for (HourAnchorState& s : state_) s = HourAnchorState{};
}

void HourField::resolve(const HourParams& p, float sky_hour, const LaleShade& lale) {
    source_results_.resize(sources_.size());
    results_.resize(anchors_.size());
    state_.resize(anchors_.size());
    HourResolveInput in;
    in.params = &p;
    in.sky_hour = sky_hour;
    in.lale = lale;
    in.sources = sources_.data();
    in.source_count = static_cast<std::int32_t>(sources_.size());
    in.segments = segments_.data();
    in.segment_count = static_cast<std::int32_t>(segments_.size());
    in.anchors = anchors_.data();
    in.anchor_count = static_cast<std::int32_t>(anchors_.size());
    resolve_hour_field(in, state_.data(), results_.data(), source_results_.data());
}

std::int32_t hour_room_of(const HourRoom* rooms, std::int32_t count, Vec3 p) {
    for (std::int32_t i = 0; i < count; ++i) {
        const HourRoom& r = rooms[i];
        if (p.x >= r.lo.x && p.x <= r.hi.x && p.y >= r.lo.y && p.y <= r.hi.y && p.z >= r.lo.z && p.z <= r.hi.z) {
            return i + 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- dwell

void hour_dwell_snap(HourDwell& d, float hour, std::uint32_t owner) {
    d.shown_hour = hour;
    d.shown_owner = owner;
    d.pending_hour = hour;
    d.pending_owner = owner;
    d.pending_for = 0.0f;
    d.primed = true;
}

void hour_dwell_step(HourDwell& d, float hour, std::uint32_t owner, float dt, float dwell_s) {
    if (!d.primed) {
        hour_dwell_snap(d, hour, owner);
        return;
    }
    const bool same_as_shown =
        owner == d.shown_owner && (owner == 0u || hour_distance(hour, d.shown_hour) < same_hour_eps);
    if (same_as_shown) {
        if (owner == 0u) d.shown_hour = hour;  // the sky turning is not a change of light
        d.pending_hour = d.shown_hour;
        d.pending_owner = d.shown_owner;
        d.pending_for = 0.0f;
        return;
    }
    const bool same_as_pending =
        owner == d.pending_owner && (owner == 0u || hour_distance(hour, d.pending_hour) < same_hour_eps);
    if (same_as_pending) {
        d.pending_for += max_of(dt, 0.0f);
        d.pending_hour = hour;
    } else {
        d.pending_owner = owner;
        d.pending_hour = hour;
        d.pending_for = max_of(dt, 0.0f);
    }
    if (d.pending_for >= dwell_s) {
        d.shown_hour = d.pending_hour;
        d.shown_owner = d.pending_owner;
        d.pending_for = 0.0f;
    }
}

// ---------------------------------------------------------------- presentation

void make_pool_view(const HourParams& p, const HourSource& s, const HourSourceResult& r, float strength,
                    const HourBeamSegment* segments, std::int32_t segment_count, HourPoolView& out) {
    out = HourPoolView{};
    out.id = s.id;
    out.kind = s.kind;
    out.center = s.point;
    out.hour = hour_of(s.hour);
    out.band = static_cast<std::uint8_t>(r.band >= 0 && r.band < hour_band_count ? r.band : 0);
    out.tint = hour_band_color(p, out.band);
    out.strength = clamp01(strength);
    out.answer = r.inside > 0 ? 1.0f : p.motes.faint;
    out.quiet = r.quiet;
    if (s.kind == HourSourceKind::Beam) {
        out.reach_m = 0.0f;
        const std::int32_t last = s.beam_first + s.beam_count - 1;
        if (segments != nullptr && s.beam_count > 0 && last >= 0 && last < segment_count) {
            out.beam_b = Vec3{segments[last].b.x, s.point.y, segments[last].b.y};
        } else {
            out.beam_b = s.point;
        }
    } else {
        out.reach_m = max_of(s.reach, 0.0f);
    }
}

std::int32_t pool_mote_count(const HourParams& p, float reach) {
    if (!(reach > 0.0f)) return 0;
    const std::int32_t n = static_cast<std::int32_t>(std::floor(p.motes.per_m * reach + 0.5f));
    return clamp_of(n, p.motes.min_count, p.motes.max_count);
}

float mote_day_blend(const HourParams& p, float sun_lux) {
    return smoothstep(p.motes.day_lux_lo, p.motes.day_lux_hi, sun_lux);
}

void emit_pool_motes(const HourParams& p, const HourPoolView& pool, std::uint64_t seed, float time_s, float sun_lux,
                     std::vector<MoteView>& out) {
    if (pool.kind == HourSourceKind::Beam || pool.quiet || !(pool.strength > 0.0f) || !(pool.reach_m > 0.0f)) return;
    const std::size_t cap = static_cast<std::size_t>(max_of(p.motes.max_total, 0));
    const std::int32_t n = pool_mote_count(p, pool.reach_m);
    const float day = mote_day_blend(p, sun_lux);
    const float size = lerp(p.motes.size_night, p.motes.size_day, day);
    const float base_intensity = lerp(p.motes.intensity_night, p.motes.intensity_day, day);
    const std::int32_t band = pool.band < hour_band_count ? pool.band : 0;
    const MoteDrift drift = p.bands[band].drift;
    const float reach = pool.reach_m;
    Rng rng(seed, static_cast<std::uint64_t>(pool.id) * 2u + 1u);
    for (std::int32_t k = 0; k < n; ++k) {
        // Draw every random number even when the mote is skipped, so the sequence of the
        // others does not depend on time (determinism, no popping).
        const float u_dir = rng.next_float();
        const float u_phi = rng.next_float();
        const float u_rad = rng.next_float();
        const float phase = rng.next_float();
        const float speed_j = 0.75f + 0.5f * rng.next_float();
        const float tw_phase = rng.next_float();
        if (out.size() >= cap) continue;
        // Base position: uniform direction, radius biased toward the flame (density thins to
        // nothing at the reach: no ring).
        const float cz = 2.0f * u_dir - 1.0f;
        const float sz = std::sqrt(max_of(0.0f, 1.0f - cz * cz));
        const float phi = two_pi_f * u_phi;
        const Vec3 dir{sz * std::cos(phi), cz, sz * std::sin(phi)};
        const float r = reach * (0.1f + 0.8f * u_rad);
        Vec3 pos = pool.center + dir * r;
        // Drift (R7.1): a looping travel with a fade at the loop ends, plus a small wobble.
        Vec3 travel{0.0f, 0.0f, 0.0f};
        float speed = 0.0f;
        float span = 0.6f;
        float wobble = 0.02f;
        switch (drift) {
            case MoteDrift::Hang: travel = Vec3{0.0f, 1.0f, 0.0f}; speed = 0.004f; span = 0.2f; wobble = 0.015f; break;
            case MoteDrift::Settle: travel = Vec3{0.0f, -1.0f, 0.0f}; speed = 0.03f; span = 0.6f; break;
            case MoteDrift::Rise: travel = Vec3{0.0f, 1.0f, 0.0f}; speed = 0.04f; span = 0.8f; break;
            case MoteDrift::Shimmer: speed = 0.0f; span = 0.0f; wobble = 0.04f; break;
            case MoteDrift::Sideways: travel = Vec3{1.0f, 0.0f, 0.0f}; speed = 0.08f; span = 1.2f; break;
            case MoteDrift::Spiral: travel = Vec3{0.0f, 1.0f, 0.0f}; speed = 0.01f; span = 0.4f; break;
            case MoteDrift::Sink: travel = Vec3{0.0f, -1.0f, 0.0f}; speed = 0.07f; span = 0.8f; break;
        }
        float loop_fade = 1.0f;
        if (span > 0.0f && speed > 0.0f) {
            const float q = frac01(phase + time_s * speed * speed_j / span);
            pos += travel * (span * (q - 0.5f));
            loop_fade = std::sin(pi_f * q);
        }
        if (drift == MoteDrift::Spiral) {
            const float ang = two_pi_f * phase + time_s * 0.5f * speed_j;
            pos += Vec3{0.25f * std::cos(ang), 0.0f, 0.25f * std::sin(ang)};
        }
        const float wf = drift == MoteDrift::Shimmer ? 9.0f : 1.3f;
        pos += Vec3{wobble * std::sin(wf * time_s * speed_j + 6.1f * phase),
                    wobble * std::sin(wf * 0.8f * time_s * speed_j + 2.3f * phase),
                    wobble * std::cos(wf * 0.9f * time_s * speed_j + 4.7f * phase)};
        const float rr = distance(pos, pool.center) / reach;
        if (rr >= 1.0f) continue;
        const float edge = 1.0f - smoothstep(0.45f, 1.0f, rr);
        const float twinkle = 0.75f + 0.25f * std::sin(two_pi_f * (0.7f * time_s * speed_j + tw_phase));
        const float intensity = base_intensity * pool.strength * pool.answer * edge * loop_fade * twinkle;
        if (!(intensity > 0.0f)) continue;
        MoteView m;
        m.pool = pool.id;
        m.band = static_cast<std::uint8_t>(band);
        m.pos = pos;
        m.scale = size * (0.85f + 0.15f * twinkle);
        m.intensity = intensity;
        out.push_back(m);
    }
}

}  // namespace st
