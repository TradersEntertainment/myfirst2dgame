// st_puzzle.cpp - puzzle evaluators: shadow (sundials), beam (mirrors, blockers, targets; the
// upright x/y plane and the horizontal x/z plane with an hour payload, MECHANIC R9), sequence
// (code locks) and gears (gear trains). Owner: M1. Reference: docs/DATA_FORMATS.md R.4; the
// frozen sun formula and its helpers are M2's (st_sky.h); native/tools/puzzle_reference.py is an
// independent implementation the tests agree with.
#include "st_puzzle.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_rules.h"
#include "st_sky.h"
#include "st_str.h"

namespace st {

namespace {

constexpr float hit_eps = 1e-5f;

// Ray o + t d (|d| = 1) against segment a-b: t > eps and the segment parameter u in [0, 1].
bool ray_segment(Vec2 o, Vec2 d, Vec2 a, Vec2 b, float& t_out) {
    const Vec2 e = b - a;
    const float den = cross(d, e);
    if (std::fabs(den) < 1e-9f) return false;  // parallel (also: degenerate segment)
    const Vec2 ao = a - o;
    const float t = cross(ao, e) / den;
    const float u = cross(ao, d) / den;
    if (!(t > hit_eps) || u < -1e-6f || u > 1.0f + 1e-6f) return false;
    t_out = t;
    return true;
}

// Ray against circle: the entry distance (> eps) and the exit distance.
bool ray_circle(Vec2 o, Vec2 d, Vec2 c, float r, float& t_in, float& t_out) {
    const Vec2 f = o - c;
    const float b = dot(f, d);
    const float cc = dot(f, f) - r * r;
    const float disc = b * b - cc;
    if (disc < 0.0f || !(r > 0.0f)) return false;
    const float sq = std::sqrt(disc);
    float t0 = -b - sq;
    const float t1 = -b + sq;
    if (t1 <= hit_eps) return false;   // behind
    if (t0 <= hit_eps) t0 = hit_eps;   // starts inside: hits at once
    t_in = t0;
    t_out = t1;
    return true;
}

bool finite2(Vec2 v) { return is_finite(v.x) && is_finite(v.y); }

std::int32_t step_index(float value, std::int32_t steps) {
    if (steps <= 0 || !is_finite(value)) return 0;
    const float r = std::round(value);
    if (std::fabs(r) > 1.0e6f) return 0;
    return mod_pos(static_cast<std::int32_t>(r), steps);
}

Vec3 to_scene(const BeamSpec& b, Vec2 p) {
    return b.plane == BeamPlane::Ground ? Vec3{p.x, b.plane_y, p.y} : Vec3{p.x, p.y, b.plane_z};
}

}  // namespace

// ====================================================================== pure helpers

bool shadow_on_plane(Vec3 tip, Vec3 toward_light, Vec3 plane_point, Vec3 plane_normal, Vec3& out) {
    return shadow_point_on_plane(tip, toward_light, plane_point, plane_normal, out);
}

bool shadow_on_plane_point_light(Vec3 tip, Vec3 light_pos, Vec3 plane_point, Vec3 plane_normal, Vec3& out) {
    const Vec3 n = normalized(plane_normal);
    if (length_sq(n) < 0.5f) return false;
    const float hl = dot(light_pos - plane_point, n);  // light height over the plane
    const float ht = dot(tip - plane_point, n);        // tip height
    if (!(hl > 1e-6f) || !(ht < hl - 1e-6f)) return false;  // light below the plane or tip above the light
    if (ht < 0.0f) return false;                       // tip under the plane
    const Vec3 d = tip - light_pos;
    const float k = -hl / dot(d, n);                   // light_pos + k d lies on the plane
    if (!(k > 0.0f) || !is_finite(k)) return false;
    out = light_pos + d * k;
    return true;
}

void trace_beam(Vec2 origin, Vec2 dir, const std::vector<Segment2>& segs, const std::vector<Vec2>& target_pos,
                const std::vector<float>& target_radius, std::int32_t max_bounces, float max_length, BeamHit& out) {
    out.target = -1;
    out.blocker = -1;
    out.points.clear();
    out.mirrors_lit.clear();
    out.target_far = origin;
    out.length = 0.0f;
    if (!finite2(origin) || !finite2(dir) || !(max_length > 0.0f) || !is_finite(max_length)) return;
    Vec2 d = normalized(dir);
    if (length_sq(d) < 0.5f) return;
    Vec2 o = origin;
    out.points.push_back(o);
    float left = max_length;
    std::int32_t ignore = -1;  // the segment we just reflected from
    const std::int32_t bounces = max_bounces < 0 ? 0 : max_bounces;
    for (std::int32_t cast = 0; cast <= bounces + 1; ++cast) {
        float best = left;
        std::int32_t best_seg = -1;
        std::int32_t best_target = -1;
        float best_far = 0.0f;
        for (std::size_t i = 0; i < segs.size(); ++i) {
            if (static_cast<std::int32_t>(i) == ignore) continue;
            float t = 0.0f;
            if (ray_segment(o, d, segs[i].a, segs[i].b, t) && t < best) {
                best = t;
                best_seg = static_cast<std::int32_t>(i);
                best_target = -1;
            }
        }
        const std::size_t nt = target_pos.size() < target_radius.size() ? target_pos.size() : target_radius.size();
        for (std::size_t i = 0; i < nt; ++i) {
            float t_in = 0.0f;
            float t_out = 0.0f;
            if (ray_circle(o, d, target_pos[i], target_radius[i], t_in, t_out) && t_in < best) {
                best = t_in;
                best_far = t_out;
                best_target = static_cast<std::int32_t>(i);
                best_seg = -1;
            }
        }
        const Vec2 p = o + d * best;
        out.points.push_back(p);
        out.length += best;
        left -= best;
        if (best_target >= 0) {
            out.target = best_target;
            out.target_far = o + d * best_far;
            return;
        }
        if (best_seg < 0) return;  // ran out of length
        const Segment2& s = segs[static_cast<std::size_t>(best_seg)];
        if (!s.mirror || cast >= bounces) {
            if (!s.mirror) out.blocker = s.tag;
            if (s.mirror) out.mirrors_lit.push_back(s.tag);  // lit, but the bounce budget is spent
            return;
        }
        Vec2 n = normalized(perp(s.b - s.a));
        if (!s.two_sided && dot(d, n) > 0.0f) {  // hit from behind: a one-sided mirror blocks
            out.blocker = s.tag;
            return;
        }
        out.mirrors_lit.push_back(s.tag);
        d = normalized(reflect(d, n));
        o = p;
        ignore = best_seg;
        if (!(left > hit_eps)) return;
    }
}

bool gear_ratios(const std::vector<Vec2>& pegs, const std::vector<std::int32_t>& teeth, float module, float tolerance,
                 std::int32_t drive, std::vector<float>& ratio) {
    const std::size_t n = pegs.size() < teeth.size() ? pegs.size() : teeth.size();
    ratio.assign(n, 0.0f);
    if (drive < 0 || static_cast<std::size_t>(drive) >= n || teeth[static_cast<std::size_t>(drive)] <= 0) return true;
    ratio[static_cast<std::size_t>(drive)] = 1.0f;
    // Breadth-first over meshing pairs, in peg order (deterministic). A peg reached twice must
    // agree (|r1 - r2| tiny), otherwise the train is jammed.
    bool changed = true;
    std::size_t rounds = 0;
    while (changed && rounds <= n) {
        changed = false;
        ++rounds;
        for (std::size_t i = 0; i < n; ++i) {
            if (ratio[i] == 0.0f || teeth[i] <= 0) continue;
            for (std::size_t j = 0; j < n; ++j) {
                if (j == i || teeth[j] <= 0) continue;
                const float want = static_cast<float>(teeth[i] + teeth[j]) * module * 0.5f;
                if (std::fabs(length(pegs[i] - pegs[j]) - want) > tolerance) continue;
                const float r = -ratio[i] * static_cast<float>(teeth[i]) / static_cast<float>(teeth[j]);
                if (ratio[j] == 0.0f) {
                    ratio[j] = r;
                    changed = true;
                } else if (std::fabs(ratio[j] - r) > 1e-4f * std::fabs(r)) {
                    for (float& x : ratio) x = 0.0f;
                    return false;  // jammed
                }
            }
        }
    }
    return true;
}

float gear_ratio(const std::vector<Vec2>& pegs, const std::vector<std::int32_t>& teeth, float module, float tolerance,
                 std::int32_t drive, std::int32_t output) {
    std::vector<float> ratio;
    if (!gear_ratios(pegs, teeth, module, tolerance, drive, ratio)) return 0.0f;
    if (output < 0 || static_cast<std::size_t>(output) >= ratio.size() || output == drive) return 0.0f;
    return ratio[static_cast<std::size_t>(output)];
}

// ====================================================================== Puzzles

void Puzzles::init(const Chapter& chapter) {
    chapter_ = &chapter;
    out_first_.clear();
    out_vars_.clear();
    gear_offset_.clear();
    std::int32_t pegs = 0;
    for (const PuzzleSpec& p : chapter.puzzles) {
        out_first_.push_back(static_cast<VarId>(out_vars_.size()));
        auto add = [&](std::string_view field) { out_vars_.push_back(find_var(chapter, cat({p.id, ".", field}))); };
        switch (p.kind) {
            case PuzzleKind::Shadow:
                for (const char* f : {"x", "y", "z", "dist", "on"}) add(f);
                break;
            case PuzzleKind::Beam:
                for (const BeamTarget& t : p.beam.targets) add(t.id);
                for (const BeamMirror& m : p.beam.mirrors) add(m.id);
                add("bounces");
                add("lit");
                break;
            case PuzzleKind::Sequence:
                for (const char* f : {"progress", "done", "errors"}) add(f);
                break;
            case PuzzleKind::Gears:
                for (const char* f : {"connected", "ratio", "speed"}) add(f);
                for (const GearPeg& g : p.gears.pegs) {
                    add(cat({g.id, ".angle"}));
                    add(cat({g.id, ".teeth"}));
                }
                break;
        }
        gear_offset_.push_back(pegs);
        if (p.kind == PuzzleKind::Gears) pegs += static_cast<std::int32_t>(p.gears.pegs.size());
    }
    gear_angle_.assign(static_cast<std::size_t>(pegs), 0.0f);
    gear_teeth_.assign(static_cast<std::size_t>(pegs), 0);
    reset();
}

void Puzzles::reset() {
    seq_.clear();
    beams_.clear();
    if (chapter_ == nullptr) return;
    seq_.assign(chapter_->puzzles.size(), SequenceState{});
    beams_.assign(chapter_->puzzles.size(), BeamResult{});
    for (float& a : gear_angle_) a = 0.0f;
    for (std::int32_t& t : gear_teeth_) t = 0;
    drive_angle_.assign(chapter_->puzzles.size(), 0.0f);
    std::size_t segs = 0;
    for (const PuzzleSpec& p : chapter_->puzzles) {
        segs = p.beam.mirrors.size() + p.beam.blockers.size() > segs ? p.beam.mirrors.size() + p.beam.blockers.size() : segs;
    }
    segs_.reserve(segs);
    hit_.points.reserve(16);
    hit_.mirrors_lit.reserve(16);
    for (BeamResult& b : beams_) {
        b.points.reserve(16);
        b.hour_segments.reserve(16);
    }
}

VarId Puzzles::out(std::size_t puzzle, std::size_t k) const {
    if (puzzle >= out_first_.size()) return no_var;
    const std::size_t i = static_cast<std::size_t>(out_first_[puzzle]) + k;
    return i < out_vars_.size() ? out_vars_[i] : no_var;
}

void Puzzles::update(float dt, const PuzzleInputs& in, Rules& rules) {
    if (chapter_ == nullptr) return;
    for (std::size_t i = 0; i < chapter_->puzzles.size(); ++i) {
        switch (chapter_->puzzles[i].kind) {
            case PuzzleKind::Shadow: update_shadow(i, in, rules); break;
            case PuzzleKind::Beam: update_beam(i, in, rules); break;
            case PuzzleKind::Sequence: write_sequence(i, rules); break;
            case PuzzleKind::Gears: update_gears(i, dt, in, rules); break;
        }
    }
}

void Puzzles::update_shadow(std::size_t i, const PuzzleInputs& in, Rules& rules) {
    const ShadowSpec& s = chapter_->puzzles[i].shadow;
    Vec3 tip = s.gnomon.pos;
    if (in.resolve_anchor != nullptr) tip = in.resolve_anchor(in.resolve_ctx, s.gnomon);
    Vec3 shadow = tip;
    bool ok = false;
    if (s.light.kind == EntityKind::Light) {
        const std::size_t li = static_cast<std::size_t>(s.light.index < 0 ? 0 : s.light.index);
        if (in.light_positions != nullptr && li < in.light_positions->size()) {
            ok = shadow_on_plane_point_light(tip, (*in.light_positions)[li], s.plane_point, s.plane_normal, shadow);
        }
    } else if (s.use_moon) {
        ok = in.moon_elevation_deg > 0.0f && shadow_point_on_plane(tip, in.moon_dir, s.plane_point, s.plane_normal, shadow);
    } else {
        ok = in.sun_elevation_deg > 0.0f && shadow_point_on_plane(tip, in.sun_dir, s.plane_point, s.plane_normal, shadow);
    }
    if (!ok || !is_finite(shadow.x) || !is_finite(shadow.y) || !is_finite(shadow.z)) {
        ok = false;
        shadow = tip;
    }
    const float dist = ok ? distance(shadow, s.target) : 1.0e4f;
    rules.set_output(out(i, 0), shadow.x);
    rules.set_output(out(i, 1), shadow.y);
    rules.set_output(out(i, 2), shadow.z);
    rules.set_output(out(i, 3), dist);
    rules.set_output(out(i, 4), ok && dist <= s.tolerance ? 1.0f : 0.0f);
}

void Puzzles::update_beam(std::size_t i, const PuzzleInputs& in, Rules& rules) {
    const BeamSpec& b = chapter_->puzzles[i].beam;
    BeamResult& r = beams_[i];
    r.points.clear();
    r.hour_segments.clear();
    r.lit = false;
    r.target = -1;
    r.bounces = 0;
    r.carries_hour = false;
    EvalContext ctx;
    ctx.vars = rules.values().data();
    ctx.var_count = rules.var_count();
    ctx.builtins = in.builtins;
    ctx.world = in.world;
    // Source: "if", then the direction (sunlight inside "accept", or dir + step * dir_var).
    bool on = b.source.when == no_expr || truthy(eval_chapter_expr(*chapter_, b.source.when, ctx, 0.0f));
    Vec2 dir{1.0f, 0.0f};
    if (on && b.source.from_sun) {
        on = in.sun_elevation_deg > 0.0f && sunbeam_direction_2d(in.sun_dir, dir);
        if (on) {
            const float ang = deg_from_dir(dir);
            on = ang >= b.source.accept_lo && ang <= b.source.accept_hi;
        }
    } else if (on) {
        const float steps = b.source.dir_var != no_var ? rules.get(b.source.dir_var) : 0.0f;
        const float ang = b.source.dir_deg + b.source.step_deg * (is_finite(steps) ? steps : 0.0f);
        dir = dir_from_deg(ang);
        const float a = wrap_deg(ang);  // (-180, 180]
        on = a >= b.source.accept_lo && a <= b.source.accept_hi;
    }
    // Hour payload (R9.1): the flame's hour while it burns.
    if (b.hour.present && in.world != nullptr) {
        const EntityRef flame{EntityKind::Prop, b.hour.from_prop};
        if (truthy(in.world->query(Func::Lit, flame, EntityRef{}, no_str, nullptr, 0))) {
            const float h = in.world->query(Func::FlameHour, flame, EntityRef{}, no_str, nullptr, 0);
            if (h >= 0.0f && is_finite(h)) {
                r.carries_hour = true;
                r.hour = wrap(h, 24.0f);
                r.half_width = b.hour.half_width;
                r.spread = b.hour.spread;
            }
        }
    }
    r.color = b.color;
    if (b.color_band) {
        const HourParams defaults = in.hour_params != nullptr ? HourParams{} : default_hour_params();
        const HourParams& hp = in.hour_params != nullptr ? *in.hour_params : defaults;
        r.color = r.carries_hour ? hour_band_color(hp, hour_band(hp, r.hour)) : b.color;
    }
    for (std::size_t k = 0; k < b.targets.size() + b.mirrors.size(); ++k) rules.set_output(out(i, k), 0.0f);
    rules.set_output(out(i, b.targets.size() + b.mirrors.size()), 0.0f);
    rules.set_output(out(i, b.targets.size() + b.mirrors.size() + 1), on ? 1.0f : 0.0f);
    if (!on) {
        r.carries_hour = false;
        return;
    }
    r.lit = true;
    segs_.clear();
    for (std::size_t k = 0; k < b.mirrors.size(); ++k) {
        const BeamMirror& m = b.mirrors[k];
        const float v = m.var != no_var ? rules.get(m.var) : 0.0f;
        const float ang = m.angle0 + m.step_deg * static_cast<float>(step_index(v, m.steps));
        const Vec2 half = dir_from_deg(ang) * (0.5f * m.length);
        Segment2 s;
        s.a = m.pos - half;
        s.b = m.pos + half;
        s.mirror = true;
        s.two_sided = m.two_sided;
        s.tag = static_cast<std::int32_t>(k);
        segs_.push_back(s);
    }
    for (std::size_t k = 0; k < b.blockers.size(); ++k) {
        const BeamBlocker& bl = b.blockers[k];
        if (bl.when != no_expr && !truthy(eval_chapter_expr(*chapter_, bl.when, ctx, 0.0f))) continue;
        Segment2 s;
        s.a = bl.a;
        s.b = bl.b;
        s.mirror = false;
        s.tag = static_cast<std::int32_t>(k);
        segs_.push_back(s);
    }
    tpos_.clear();
    trad_.clear();
    for (const BeamTarget& t : b.targets) {
        tpos_.push_back(t.pos);
        trad_.push_back(t.radius);
    }
    trace_beam(b.source.pos, dir, segs_, tpos_, trad_, b.max_bounces, b.max_length, hit_);
    for (const Vec2& p : hit_.points) r.points.push_back(to_scene(b, p));
    r.target = hit_.target;
    r.bounces = static_cast<std::int32_t>(hit_.mirrors_lit.size());
    if (hit_.target >= 0) rules.set_output(out(i, static_cast<std::size_t>(hit_.target)), 1.0f);
    for (std::int32_t m : hit_.mirrors_lit) rules.set_output(out(i, b.targets.size() + static_cast<std::size_t>(m)), 1.0f);
    rules.set_output(out(i, b.targets.size() + b.mirrors.size()), static_cast<float>(r.bounces));
    if (r.carries_hour && b.plane == BeamPlane::Ground) {
        float d0 = 0.0f;
        for (std::size_t k = 1; k < hit_.points.size(); ++k) {
            HourBeamSegment seg;
            seg.a = hit_.points[k - 1];
            seg.b = (k + 1 == hit_.points.size() && hit_.target >= 0) ? hit_.target_far : hit_.points[k];
            seg.d0 = d0;
            d0 += length(hit_.points[k] - hit_.points[k - 1]);
            r.hour_segments.push_back(seg);
        }
    }
}

void Puzzles::update_gears(std::size_t i, float dt, const PuzzleInputs& in, Rules& rules) {
    const GearsSpec& g = chapter_->puzzles[i].gears;
    const std::size_t off = static_cast<std::size_t>(gear_offset_[i]);
    peg_pos_.clear();
    peg_teeth_.clear();
    for (std::size_t k = 0; k < g.pegs.size(); ++k) {
        const GearPeg& p = g.pegs[k];
        std::int32_t teeth = p.fixed_teeth;
        if (p.slot >= 0 && in.slot_items != nullptr && static_cast<std::size_t>(p.slot) < in.slot_items->size()) {
            const Index item = (*in.slot_items)[static_cast<std::size_t>(p.slot)];
            teeth = 0;
            for (const auto& gt : g.gear_teeth) {
                if (gt.first == item) teeth = gt.second;
            }
        }
        peg_pos_.push_back(p.pos);
        peg_teeth_.push_back(teeth);
        gear_teeth_[off + k] = teeth;
    }
    const bool free_turning = gear_ratios(peg_pos_, peg_teeth_, g.module, g.tolerance, g.drive, peg_ratio_);
    const std::size_t out_peg = static_cast<std::size_t>(g.output);
    const float ratio = out_peg < peg_ratio_.size() && g.output != g.drive ? peg_ratio_[out_peg] : 0.0f;
    const bool connected = free_turning && ratio != 0.0f;
    EvalContext ctx;
    ctx.vars = rules.values().data();
    ctx.var_count = rules.var_count();
    ctx.builtins = in.builtins;
    ctx.world = in.world;
    const float drive_speed = g.speed == no_expr ? 0.0f : eval_chapter_expr(*chapter_, g.speed, ctx, 0.0f);
    // Gears turn only when nothing jams; the drive turns even when the output is not connected.
    if (free_turning && is_finite(drive_speed) && dt > 0.0f && is_finite(dt)) {
        drive_angle_[i] = wrap(drive_angle_[i] + drive_speed * 360.0f * dt, 360.0f * 1000.0f);
        for (std::size_t k = 0; k < g.pegs.size() && k < peg_ratio_.size(); ++k) {
            if (peg_ratio_[k] != 0.0f) gear_angle_[off + k] = wrap(drive_angle_[i] * peg_ratio_[k], 360.0f);
        }
    }
    rules.set_output(out(i, 0), connected ? 1.0f : 0.0f);
    rules.set_output(out(i, 1), connected ? ratio : 0.0f);
    rules.set_output(out(i, 2), connected ? drive_speed * ratio : 0.0f);
    for (std::size_t k = 0; k < g.pegs.size(); ++k) {
        rules.set_output(out(i, 3 + 2 * k), gear_angle_[off + k]);
        rules.set_output(out(i, 4 + 2 * k), static_cast<float>(gear_teeth_[off + k]));
    }
}

void Puzzles::write_sequence(std::size_t i, Rules& rules) const {
    if (i >= seq_.size()) return;
    const SequenceState& s = seq_[i];
    rules.set_output(out(i, 0), static_cast<float>(s.progress));
    rules.set_output(out(i, 1), s.done ? 1.0f : 0.0f);
    rules.set_output(out(i, 2), static_cast<float>(s.errors));
}

void Puzzles::seq_push(Index puzzle, StrId token, Rules& rules) {
    if (chapter_ == nullptr || puzzle < 0 || static_cast<std::size_t>(puzzle) >= chapter_->puzzles.size()) return;
    const std::size_t i = static_cast<std::size_t>(puzzle);
    if (chapter_->puzzles[i].kind != PuzzleKind::Sequence) return;
    const std::vector<StrId>& tokens = chapter_->puzzles[i].sequence.tokens;
    SequenceState& s = seq_[i];
    if (s.done || tokens.empty()) return;  // done is a latch (K1)
    if (tokens[static_cast<std::size_t>(s.progress)] == token) {
        ++s.progress;
        if (s.progress >= static_cast<std::int32_t>(tokens.size())) s.done = true;
    } else {
        ++s.errors;
        if (chapter_->puzzles[i].sequence.reset_on_wrong) s.progress = tokens[0] == token ? 1 : 0;
        if (s.progress >= static_cast<std::int32_t>(tokens.size())) s.done = true;
    }
    write_sequence(i, rules);
}

void Puzzles::seq_reset(Index puzzle, Rules& rules) {
    if (chapter_ == nullptr || puzzle < 0 || static_cast<std::size_t>(puzzle) >= seq_.size()) return;
    SequenceState& s = seq_[static_cast<std::size_t>(puzzle)];
    if (!s.done) s.progress = 0;  // a solved code stays solved (K1)
    write_sequence(static_cast<std::size_t>(puzzle), rules);
}

void Puzzles::emit_beams(std::vector<BeamView>& out_views) const {
    if (chapter_ == nullptr) return;
    for (std::size_t i = 0; i < beams_.size() && i < chapter_->puzzles.size(); ++i) {
        const BeamResult& r = beams_[i];
        if (!r.lit || r.points.size() < 2) continue;
        const BeamSpec& b = chapter_->puzzles[i].beam;
        for (std::size_t k = 1; k < r.points.size() && k <= 16; ++k) {
            BeamView v;
            v.id = 1000u + static_cast<std::uint32_t>(i) * 16u + static_cast<std::uint32_t>(k - 1);
            v.a = r.points[k - 1];
            v.b = r.points[k];
            v.width_m = b.width;
            v.color = r.color;
            v.intensity = b.intensity;
            out_views.push_back(v);
        }
    }
}

void Puzzles::emit_gears(std::vector<GearInstance>& out_gears) const {
    if (chapter_ == nullptr) return;
    for (std::size_t i = 0; i < chapter_->puzzles.size(); ++i) {
        const PuzzleSpec& p = chapter_->puzzles[i];
        if (p.kind != PuzzleKind::Gears) continue;
        const std::size_t off = static_cast<std::size_t>(gear_offset_[i]);
        for (std::size_t k = 0; k < p.gears.pegs.size(); ++k) {
            const GearPeg& peg = p.gears.pegs[k];
            if (peg.slot < 0 || gear_teeth_[off + k] <= 0) continue;
            GearInstance g;
            g.id = 2000u + static_cast<std::uint32_t>(i) * 16u + static_cast<std::uint32_t>(k);
            g.pos = Vec3{peg.pos.x, peg.pos.y, p.gears.plane_z};
            g.roll_deg = gear_angle_[off + k];
            for (const auto& gt : p.gears.gear_teeth) {
                if (gt.second == gear_teeth_[off + k]) g.item = gt.first;
            }
            out_gears.push_back(g);
        }
    }
}

const SequenceState* Puzzles::sequence(Index puzzle) const {
    if (puzzle < 0 || static_cast<std::size_t>(puzzle) >= seq_.size()) return nullptr;
    if (chapter_ == nullptr || chapter_->puzzles[static_cast<std::size_t>(puzzle)].kind != PuzzleKind::Sequence) return nullptr;
    return &seq_[static_cast<std::size_t>(puzzle)];
}

const BeamResult* Puzzles::beam(Index puzzle) const {
    if (puzzle < 0 || static_cast<std::size_t>(puzzle) >= beams_.size()) return nullptr;
    if (chapter_ == nullptr || chapter_->puzzles[static_cast<std::size_t>(puzzle)].kind != PuzzleKind::Beam) return nullptr;
    return &beams_[static_cast<std::size_t>(puzzle)];
}

void Puzzles::add_hour_sources(HourField& field, const std::vector<HourRoom>& rooms) const {
    if (chapter_ == nullptr) return;
    for (std::size_t i = 0; i < beams_.size() && i < chapter_->puzzles.size(); ++i) {
        const BeamResult& r = beams_[i];
        if (!r.lit || !r.carries_hour || r.hour_segments.empty()) continue;
        const BeamSpec& b = chapter_->puzzles[i].beam;
        HourSource s;
        s.id = 900u + static_cast<std::uint32_t>(i);
        s.kind = HourSourceKind::Beam;
        s.point = to_scene(b, b.source.pos);
        s.reach = 0.0f;
        s.hour = r.hour;
        s.room = hour_room_of(rooms.empty() ? nullptr : rooms.data(), static_cast<std::int32_t>(rooms.size()), s.point);
        s.beam_first = static_cast<std::int32_t>(field.segments().size());
        s.beam_count = static_cast<std::int32_t>(r.hour_segments.size());
        s.beam_half_width = r.half_width;
        s.beam_spread = r.spread;
        for (const HourBeamSegment& seg : r.hour_segments) field.add_beam_segment(seg);
        field.add_source(s);
    }
}

}  // namespace st
