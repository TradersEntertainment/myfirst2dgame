// st_sky.cpp - Owner: M2. Sun/moon paths, astrolabe time control, mood tracks, wind gusts and
// the SkyView. Geometry and formulas: see the comment block in st_sky.h.
#include "st_sky.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_json.h"
#include "st_rng.h"
#include "st_str.h"

namespace st {

namespace {

constexpr float hours_per_day = 24.0f;

float finite_or(float v, float fallback) { return is_finite(v) ? v : fallback; }

Color color_at(const Mood& m, SkyField r) {
    const std::size_t i = static_cast<std::size_t>(r);
    return Color{m.v[i], m.v[i + 1], m.v[i + 2], 1.0f};
}

// Arc bounds repaired so that lo <= hi <= lo + 24.
void arc_bounds(const TimeSpec& spec, float& lo, float& hi) {
    lo = finite_or(spec.arc_lo, 0.0f);
    hi = finite_or(spec.arc_hi, lo + hours_per_day);
    if (hi < lo) {
        const float tmp = lo;
        lo = hi;
        hi = tmp;
    }
    if (hi - lo > hours_per_day) hi = lo + hours_per_day;
}

}  // namespace

// ---------------------------------------------------------------- presets

bool parse_sky_presets(std::string_view file_name, std::string_view text, std::vector<MoodPreset>& out,
                       std::vector<std::string>& errors) {
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    json::Fields f(root, diag, "sky_presets");
    if (f.valid()) {
        const std::int32_t format = f.int32("format", 0);
        if (format != 1) diag.error(root, "sky_presets: \"format\" must be 1");
        const json::Value* presets = f.req("presets");
        if (presets != nullptr && !presets->is_object()) {
            diag.error(*presets, "sky_presets.presets must be an object {\"name\": {fields}}");
        } else if (presets != nullptr) {
            for (std::size_t i = 0; i < presets->size(); ++i) {
                const json::Member& m = presets->member(i);
                if (!is_valid_id(m.key)) {
                    diag.error(m.value, cat({"preset name \"", m.key, "\" must be an id ([a-z0-9_]+)"}));
                    continue;
                }
                std::vector<std::pair<SkyField, float>> fields;
                if (!parse_mood_fields(m.value, diag, cat({"preset ", m.key}), fields)) continue;
                MoodPreset p;
                p.id = m.key;
                p.mood = default_mood();
                apply_mood_overrides(p.mood, fields);
                out.push_back(std::move(p));
            }
        }
        f.finish();
    }
    for (const std::string& e : diag.errors()) errors.push_back(e);
    return diag.ok();
}

void add_builtin_sky_presets(std::vector<MoodPreset>& presets) {
    for (std::size_t i = 0; i < builtin_mood_preset_count(); ++i) {
        const std::string_view name = builtin_mood_preset_name(i);
        bool present = false;
        for (const MoodPreset& p : presets) {
            if (p.id == name) {
                present = true;
                break;
            }
        }
        if (present) continue;
        MoodPreset p;
        p.id = std::string(name);
        builtin_mood_preset(name, p.mood);
        presets.push_back(std::move(p));
    }
}

bool resolve_mood_preset(const Catalog* catalog, std::string_view id, Mood& out) {
    if (catalog != nullptr) {
        const MoodPreset* p = catalog->preset(id);
        if (p != nullptr) {
            out = p->mood;
            return true;
        }
    }
    if (builtin_mood_preset(id, out)) return true;
    out = default_mood();
    return false;
}

// ---------------------------------------------------------------- body paths

BodyState body_state(const BodyPath& path, float hour) {
    BodyState s;
    const float h = is_finite(hour) ? hour : 12.0f;
    const float rise = finite_or(path.rise, 6.0f);
    const float set = finite_or(path.set, 18.0f);
    const float day = wrap(set - rise, hours_per_day);
    const float k = wrap(h - rise, hours_per_day);
    float e = 0.0f;
    float az = 0.0f;
    if (k < day) {
        const float p = k / day;
        e = finite_or(path.peak_elev, 60.0f) * std::sin(pi_f * p);
        az = lerp(finite_or(path.az_rise, -70.0f), finite_or(path.az_set, 70.0f), p);
        s.day = true;
        s.phase = p;
    } else {
        const float q = wrap(h - set, hours_per_day) / (hours_per_day - day);
        e = -finite_or(path.night_depth, 30.0f) * std::sin(pi_f * q);
        az = lerp(finite_or(path.az_set, 70.0f), finite_or(path.az_rise, -70.0f), q);
        s.day = false;
        s.phase = q;
    }
    const float er = e * deg_to_rad;
    const float ar = az * deg_to_rad;
    s.dir = Vec3{std::cos(er) * std::sin(ar), std::sin(er), std::cos(er) * std::cos(ar)};
    s.elevation_deg = e;
    s.azimuth_deg = az;
    return s;
}

Vec3 body_direction(const BodyPath& path, float hour, float* elevation_deg) {
    const BodyState s = body_state(path, hour);
    if (elevation_deg != nullptr) *elevation_deg = s.elevation_deg;
    return s.dir;
}

float body_elevation_deg(const BodyPath& path, float hour) { return body_state(path, hour).elevation_deg; }
float body_azimuth_deg(const BodyPath& path, float hour) { return body_state(path, hour).azimuth_deg; }

// ---------------------------------------------------------------- analytic helpers

bool shadow_point_on_plane(Vec3 tip, Vec3 toward_light, Vec3 plane_point, Vec3 plane_normal, Vec3& out) {
    const float ln = dot(toward_light, plane_normal);
    if (!is_finite(ln) || ln <= 1e-6f) return false;
    const float d = dot(tip - plane_point, plane_normal) / ln;
    out = tip - toward_light * d;
    return is_finite(out.x) && is_finite(out.y) && is_finite(out.z);
}

Vec2 body_xy(Vec3 toward_body) {
    const Vec2 v{toward_body.x, toward_body.y};
    const float l = length(v);
    if (!(l > 1e-5f)) return Vec2{0.0f, 1.0f};
    return v * (1.0f / l);
}

bool sunbeam_direction_2d(Vec3 toward_body, Vec2& out) {
    const Vec2 v{-toward_body.x, -toward_body.y};
    const float l = length(v);
    if (!(l > 1e-5f)) {
        out = Vec2{0.0f, -1.0f};
        return false;
    }
    out = v * (1.0f / l);
    return true;
}

float sunbeam_angle_deg(Vec3 toward_body) {
    Vec2 d;
    sunbeam_direction_2d(toward_body, d);
    return deg_from_dir(d);
}

float elevation_of(Vec3 toward_body) {
    const float l = length(toward_body);
    if (!(l > 1e-9f)) return 0.0f;
    return std::asin(clamp_of(toward_body.y / l, -1.0f, 1.0f)) * rad_to_deg;
}

// ---------------------------------------------------------------- the astrolabe

float time_clamp(const TimeSpec& spec, float t) {
    const float start = finite_or(spec.start, 12.0f);
    if (!is_finite(t)) t = start;
    float lo = 0.0f;
    float hi = 0.0f;
    arc_bounds(spec, lo, hi);
    switch (spec.mode) {
        case TimeMode::Fixed: return start;
        case TimeMode::Loop: return lo + wrap(t - lo, hours_per_day);
        case TimeMode::Arc: break;
    }
    return clamp_of(t, lo, hi);
}

float time_for_hour(const TimeSpec& spec, float current_t, float hour) {
    if (!is_finite(hour)) return time_clamp(spec, current_t);
    if (!is_finite(current_t)) current_t = finite_or(spec.start, 12.0f);
    if (spec.mode == TimeMode::Fixed) return time_clamp(spec, current_t);
    if (spec.mode == TimeMode::Loop) {
        return time_clamp(spec, current_t + hour_delta(hour_of(current_t), hour));
    }
    float lo = 0.0f;
    float hi = 0.0f;
    arc_bounds(spec, lo, hi);
    const float first = lo + wrap(hour - lo, hours_per_day);  // first time >= lo showing hour
    float best = 0.0f;
    bool found = false;
    for (std::int32_t k = 0; k < 2; ++k) {
        const float c = first + hours_per_day * static_cast<float>(k);
        if (c > hi + 1e-4f) break;
        if (!found || abs_of(c - current_t) < abs_of(best - current_t)) best = c;
        found = true;
    }
    if (found) return clamp_of(best, lo, hi);
    // The hour is outside the arc: the end nearer to it on the 24 h circle.
    const float to_lo = abs_of(hour_delta(hour, hour_of(lo)));
    const float to_hi = abs_of(hour_delta(hour, hour_of(hi)));
    return to_lo <= to_hi ? lo : hi;
}

TimeLimit time_control_step(const TimeSpec& spec, float input, float dt, float& t, float& velocity) {
    const float start = finite_or(spec.start, 12.0f);
    if (!is_finite(t)) t = start;
    if (!is_finite(velocity)) velocity = 0.0f;
    if (!is_finite(input)) input = 0.0f;
    input = clamp_of(input, -1.0f, 1.0f);
    if (!is_finite(dt) || dt < 0.0f) dt = 0.0f;
    dt = min_of(dt, 0.25f);
    if (spec.mode == TimeMode::Fixed) {
        t = start;
        velocity = 0.0f;
        return TimeLimit::None;
    }
    const float rate = max_of(finite_or(spec.turn_rate, 0.6f), 0.0f);
    const float target_v = input * rate;
    const float inertia = finite_or(spec.inertia, 0.35f);
    if (inertia <= 1e-4f) {
        velocity = target_v;
    } else {
        velocity = exp_approach(velocity, target_v, 1.0f / inertia, dt);
    }
    float lo = 0.0f;
    float hi = 0.0f;
    arc_bounds(spec, lo, hi);
    if (spec.mode == TimeMode::Loop) {
        t = time_clamp(spec, t + velocity * dt);
        return TimeLimit::None;
    }
    // Arc: soft stop near the ends.
    t = clamp_of(t, lo, hi);
    const float zone = clamp_of((hi - lo) * 0.15f, 0.01f, 0.25f);
    const float snap = 1e-4f;
    if (velocity > 0.0f) {
        const float room = hi - t;
        const float v_lim = rate * room / zone;
        if (velocity > v_lim) velocity = v_lim;
    } else if (velocity < 0.0f) {
        const float room = t - lo;
        const float v_lim = rate * room / zone;
        if (-velocity > v_lim) velocity = -v_lim;
    }
    t += velocity * dt;
    if (t >= hi - snap) {
        t = hi;
        if (velocity > 0.0f) velocity = 0.0f;
    } else if (t <= lo + snap) {
        t = lo;
        if (velocity < 0.0f) velocity = 0.0f;
    }
    // Resting against an end while the player pushes into it.
    if (input > 0.0f && hi - t < 0.002f) return TimeLimit::High;
    if (input < 0.0f && t - lo < 0.002f) return TimeLimit::Low;
    return TimeLimit::None;
}

// ---------------------------------------------------------------- Sky

bool Sky::init(const Chapter& chapter, const Catalog& catalog, std::vector<std::string>& errors) {
    return build(chapter, &catalog, errors);
}

bool Sky::init(const Chapter& chapter, std::vector<std::string>& errors) { return build(chapter, nullptr, errors); }

bool Sky::build(const Chapter& chapter, const Catalog* catalog, std::vector<std::string>& errors) {
    chapter_ = &chapter;
    reset_clock();
    bool ok = true;
    // Resolve every key to a full mood; sort by wrapped hour (insertion sort: few keys).
    struct Resolved {
        float hour;
        Mood mood;
    };
    std::vector<Resolved> keys;
    keys.reserve(chapter.sky.keys.size());
    for (std::size_t i = 0; i < chapter.sky.keys.size(); ++i) {
        const MoodKey& k = chapter.sky.keys[i];
        const std::string where = cat({chapter.meta.id, ": sky.keys[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        if (!is_finite(k.hour)) {
            errors.push_back(cat({where, ": hour is not a finite number (key dropped)"}));
            ok = false;
            continue;
        }
        Resolved r;
        r.hour = hour_of(k.hour);
        r.mood = default_mood();
        if (k.preset != no_str) {
            const std::string_view name = str_of(chapter, k.preset);
            if (!resolve_mood_preset(catalog, name, r.mood)) {
                errors.push_back(cat({where, ": unknown sky preset \"", name, "\" (default mood used)"}));
                ok = false;
            }
        }
        apply_mood_overrides(r.mood, k.overrides);
        std::size_t pos = keys.size();
        bool duplicate = false;
        for (std::size_t j = 0; j < keys.size(); ++j) {
            if (abs_of(keys[j].hour - r.hour) < 1e-4f) duplicate = true;
            if (keys[j].hour > r.hour && pos == keys.size()) pos = j;
        }
        if (duplicate) {
            errors.push_back(cat({where, ": two sky keys at hour ", fmt_num(static_cast<double>(r.hour), 3),
                                  " (this one dropped)"}));
            ok = false;
            continue;
        }
        keys.insert(keys.begin() + static_cast<std::ptrdiff_t>(pos), r);
    }
    key_hours_.clear();
    for (const Resolved& r : keys) key_hours_.push_back(r.hour);
    std::vector<Key> track_keys(keys.size());
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        if (keys.empty()) {
            tracks_[f].set_constant(default_mood().v[f]);
            continue;
        }
        for (std::size_t j = 0; j < keys.size(); ++j) {
            track_keys[j].x = keys[j].hour;
            track_keys[j].y = keys[j].mood.v[f];
        }
        if (!tracks_[f].set(track_keys, Interp::Cubic, hours_per_day)) {
            tracks_[f].set_constant(keys[0].mood.v[f]);  // cannot happen with sorted finite keys
        }
    }
    return ok;
}

void Sky::reset_clock() {
    gust_cell_ = 0;
    gust_frac_ = 0.0f;
    gust01_ = 0.5f;
    wander_ = 0.0f;
    update(0.0f);
}

float Sky::noise_at(std::uint32_t seed_offset) const {
    // Exact lattice values (integers below 2^24 are exact floats), smooth interpolation of the
    // fraction: precision does not decay over a long session.
    const std::uint32_t s = seed_ * 2654435761u + seed_offset;
    const float a = value_noise_1d(static_cast<float>(gust_cell_), s);
    const float b = value_noise_1d(static_cast<float>(gust_cell_ + 1), s);
    const float f = gust_frac_;
    return a + (b - a) * (f * f * (3.0f - 2.0f * f));
}

void Sky::update(float dt) {
    if (!is_finite(dt) || dt < 0.0f) dt = 0.0f;
    float rate = chapter_ != nullptr ? chapter_->sky.gust_rate : 0.25f;
    if (!is_finite(rate) || rate < 0.0f) rate = 0.0f;
    rate = min_of(rate, 20.0f);
    gust_frac_ += min_of(dt, 1.0f) * rate;
    if (gust_frac_ >= 1.0f) {
        const float whole = std::floor(gust_frac_);
        gust_frac_ -= whole;
        gust_cell_ = (gust_cell_ + static_cast<std::int32_t>(whole)) & 0xFFFFFF;
    }
    // Two octaves; biased so calm and full gusts both happen.
    const float n = 0.7f * noise_at(1u) + 0.3f * noise_at(7u);
    gust01_ = clamp01(0.5f + 0.8f * n);
    wander_ = noise_at(13u);
}

void Sky::mood_at(float t, Mood& out) const {
    if (tracks_[0].empty()) {  // not initialised
        out = default_mood();
        return;
    }
    const float h = is_finite(t) ? hour_of(t) : 12.0f;
    for (std::size_t f = 0; f < sky_field_count; ++f) out.v[f] = tracks_[f].eval(h);
}

Mood Sky::mood_at(float t) const {
    Mood m;
    mood_at(t, m);
    return m;
}

void Sky::fill_view(float t, const Mood& mood_in, SkyView& out) const {
    // Sanitise: non-finite -> default, then clamp to the field's range.
    Mood m = mood_in;
    const Mood def = default_mood();
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        float lo = 0.0f;
        float hi = 0.0f;
        sky_field_range(static_cast<SkyField>(static_cast<std::uint8_t>(f)), lo, hi);
        const float v = is_finite(m.v[f]) ? m.v[f] : def.v[f];
        m.v[f] = clamp_of(v, lo, hi);
    }
    const float tt = is_finite(t) ? t : 12.0f;
    out.t = tt;
    out.hour = hour_of(tt);
    const BodyPath sun_path = chapter_ != nullptr ? chapter_->sky.sun : BodyPath{};
    BodyPath moon_default;
    moon_default.rise = 18.0f;
    moon_default.set = 6.0f;
    moon_default.az_rise = 60.0f;
    moon_default.az_set = -60.0f;
    moon_default.peak_elev = 45.0f;
    const BodyPath moon_path = chapter_ != nullptr ? chapter_->sky.moon : moon_default;
    const BodyState sun = body_state(sun_path, out.hour);
    const BodyState moon = body_state(moon_path, out.hour);

    out.sun_dir = sun.dir;
    out.sun_elevation_deg = sun.elevation_deg;
    out.sun_lux = m.get(SkyField::SunLux) * smoothstep(-2.0f, 3.0f, sun.elevation_deg);
    out.sun_color = color_at(m, SkyField::SunColorR);
    out.sun_disc_scale = m.get(SkyField::SunDiscScale);

    float phase = chapter_ != nullptr ? chapter_->sky.moon_phase : 0.5f;
    phase = is_finite(phase) ? wrap(phase, 1.0f) : 0.5f;
    const float lit = 0.5f - 0.5f * std::cos(two_pi_f * phase);  // illuminated fraction
    out.moon_dir = moon.dir;
    out.moon_elevation_deg = moon.elevation_deg;
    out.moon_lux = m.get(SkyField::MoonLux) * smoothstep(-2.0f, 3.0f, moon.elevation_deg) * (0.35f + 0.65f * lit);
    out.moon_color = color_at(m, SkyField::MoonColorR);
    out.moon_phase = phase;

    out.zenith_color = color_at(m, SkyField::ZenithColorR);
    out.horizon_color = color_at(m, SkyField::HorizonColorR);
    out.sky_light_intensity = m.get(SkyField::SkyLight);
    out.sky_light_tint = color_at(m, SkyField::SkyLightTintR);
    out.fog_density = m.get(SkyField::FogDensity);
    out.fog_height_falloff = m.get(SkyField::FogFalloff);
    out.fog_base_height_m = m.get(SkyField::FogBaseHeight);
    out.fog_start_m = m.get(SkyField::FogStart);
    out.fog_color = color_at(m, SkyField::FogColorR);
    out.fog_volumetric = m.get(SkyField::FogVolumetric);
    out.fog_albedo = color_at(m, SkyField::FogAlbedoR);
    out.cloud_coverage = m.get(SkyField::CloudCoverage);
    out.cloud_density = m.get(SkyField::CloudDensity);
    out.cloud_color = color_at(m, SkyField::CloudColorR);
    out.cloud_speed = m.get(SkyField::CloudSpeed);
    out.star_visibility = m.get(SkyField::Stars);
    out.aurora = m.get(SkyField::Aurora);
    out.aurora_color_a = color_at(m, SkyField::AuroraAR);
    out.aurora_color_b = color_at(m, SkyField::AuroraBR);

    const float base = m.get(SkyField::WindBase);
    const float gust = m.get(SkyField::WindGust) * gust01_;
    out.gust = clamp01(gust);
    out.wind = Vec3{base * (1.0f + 1.2f * gust), 0.0f, abs_of(base) * 0.2f * wander_};

    out.exposure_bias_ev = m.get(SkyField::Exposure);
    out.grade_temperature_k = m.get(SkyField::Temperature);
    out.grade_tint = m.get(SkyField::Tint);
    out.grade_saturation = m.get(SkyField::Saturation);
    out.grade_contrast = m.get(SkyField::Contrast);
    out.grade_gain = color_at(m, SkyField::GainR);
    out.grade_shadow_tint = color_at(m, SkyField::ShadowTintR);
    out.grade_highlight_tint = color_at(m, SkyField::HighlightTintR);
    out.bloom_intensity = m.get(SkyField::Bloom);
    out.bloom_threshold = m.get(SkyField::BloomThreshold);
    out.vignette = m.get(SkyField::Vignette);
    out.grain = m.get(SkyField::Grain);
}

void Sky::sample(float t, SkyView& out) const {
    Mood m;
    mood_at(t, m);
    fill_view(t, m, out);
}

}  // namespace st
