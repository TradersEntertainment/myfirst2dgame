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

float azimuth_of(Vec3 toward_body) {
    const float flat = toward_body.x * toward_body.x + toward_body.z * toward_body.z;
    if (!(flat > 1e-12f)) return 0.0f;
    return wrap_deg(std::atan2(toward_body.x, toward_body.z) * rad_to_deg);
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

// ---------------------------------------------------------------- the sky model

bool set_sky_keys(SkyModel& model, std::vector<MoodKeyframe> keys, std::string_view where,
                  std::vector<std::string>& errors) {
    bool ok = true;
    // Wrap into [0, 24), drop non-finite hours, then a stable insertion sort (few keys).
    std::vector<MoodKeyframe> sorted;
    sorted.reserve(keys.size());
    for (std::size_t i = 0; i < keys.size(); ++i) {
        MoodKeyframe k = keys[i];
        const std::string what = cat({where, "[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        if (!is_finite(k.hour)) {
            errors.push_back(cat({what, ": hour is not a finite number (key dropped)"}));
            ok = false;
            continue;
        }
        k.hour = hour_of(k.hour);
        bool duplicate = false;
        std::size_t pos = sorted.size();
        for (std::size_t j = 0; j < sorted.size(); ++j) {
            if (abs_of(hour_delta(sorted[j].hour, k.hour)) < 1e-4f) duplicate = true;
            if (sorted[j].hour > k.hour && pos == sorted.size()) pos = j;
        }
        if (duplicate) {
            errors.push_back(cat({what, ": two sky keys at hour ", fmt_num(static_cast<double>(k.hour), 3),
                                  " (this one dropped)"}));
            ok = false;
            continue;
        }
        sorted.insert(sorted.begin() + static_cast<std::ptrdiff_t>(pos), k);
    }
    model.key_hours.clear();
    for (const MoodKeyframe& k : sorted) model.key_hours.push_back(k.hour);
    const Mood def = default_mood();
    std::vector<Key> track_keys(sorted.size());
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        if (sorted.empty()) {
            model.tracks[f].set_constant(def.v[f]);
            continue;
        }
        const SkyField field = static_cast<SkyField>(static_cast<std::uint8_t>(f));
        for (std::size_t j = 0; j < sorted.size(); ++j) {
            track_keys[j].x = sorted[j].hour;
            // Keys hold sanitised values: a NaN in a preset can never reach the tracks.
            track_keys[j].y = sanitize_sky_field(field, sorted[j].mood.v[f]);
        }
        if (!model.tracks[f].set(track_keys, Interp::Cubic, hours_per_day)) {
            model.tracks[f].set_constant(track_keys[0].y);  // cannot happen with sorted finite keys
        }
    }
    return ok;
}

bool build_sky_model(const Chapter& chapter, const Catalog* catalog, SkyModel& out, std::vector<std::string>& errors) {
    out.sun = chapter.sky.sun;
    out.moon = chapter.sky.moon;
    out.moon_phase = is_finite(chapter.sky.moon_phase) ? wrap(chapter.sky.moon_phase, 1.0f) : 0.5f;
    out.gust_rate = is_finite(chapter.sky.gust_rate) ? clamp_of(chapter.sky.gust_rate, 0.0f, 20.0f) : 0.25f;
    bool ok = true;
    std::vector<MoodKeyframe> keys;
    keys.reserve(chapter.sky.keys.size());
    for (std::size_t i = 0; i < chapter.sky.keys.size(); ++i) {
        const MoodKey& k = chapter.sky.keys[i];
        MoodKeyframe r;
        r.hour = k.hour;
        r.mood = default_mood();
        if (k.preset != no_str) {
            const std::string_view name = str_of(chapter, k.preset);
            if (!resolve_mood_preset(catalog, name, r.mood)) {
                errors.push_back(cat({chapter.meta.id, ": sky.keys[", fmt_int(static_cast<std::int64_t>(i)),
                                      "]: unknown sky preset \"", name, "\" (default mood used)"}));
                ok = false;
            }
        }
        apply_mood_overrides(r.mood, k.overrides);
        keys.push_back(r);
    }
    if (!set_sky_keys(out, std::move(keys), cat({chapter.meta.id, ": sky.keys"}), errors)) ok = false;
    return ok;
}

void sample_mood(const SkyModel& model, float hour, Mood& out) {
    const float h = is_finite(hour) ? hour_of(hour) : 12.0f;
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        const Track& tr = model.tracks[f];
        out.v[f] = tr.empty() ? sky_field_default(static_cast<SkyField>(static_cast<std::uint8_t>(f))) : tr.eval(h);
    }
}

Mood sample_mood(const SkyModel& model, float hour) {
    Mood m;
    sample_mood(model, hour, m);
    return m;
}

float sample_mood_field(const SkyModel& model, float hour, SkyField field) {
    const std::size_t f = static_cast<std::size_t>(field);
    if (f >= sky_field_count) return 0.0f;
    const float h = is_finite(hour) ? hour_of(hour) : 12.0f;
    const Track& tr = model.tracks[f];
    return tr.empty() ? sky_field_default(field) : tr.eval(h);
}

GustSample gust_sample(std::uint32_t seed, std::int32_t cell, float frac) {
    // Exact lattice values (integers below 2^24 are exact floats), smooth interpolation of the
    // fraction: precision does not decay over a long session.
    const float f = is_finite(frac) ? clamp01(frac) : 0.0f;
    const float k = f * f * (3.0f - 2.0f * f);
    const float x0 = static_cast<float>(cell & 0xFFFFFF);
    const float x1 = static_cast<float>((cell + 1) & 0xFFFFFF);
    auto noise = [&](std::uint32_t offset) {
        const std::uint32_t s = seed * 2654435761u + offset;
        const float a = value_noise_1d(x0, s);
        const float b = value_noise_1d(x1, s);
        return a + (b - a) * k;
    };
    GustSample g;
    // Two octaves (the second at the same cells, other seed); biased so calm and full gusts
    // both happen.
    const float n = 0.7f * noise(1u) + 0.3f * noise(7u);
    g.gust01 = clamp01(0.5f + 0.8f * n);
    g.wander = clamp_of(noise(13u), -1.0f, 1.0f);
    return g;
}

Vec3 wind_vector(const Mood& mood, GustSample g, float* gust_out) {
    const float base = sanitize_sky_field(SkyField::WindBase, mood.get(SkyField::WindBase));
    const float amp = sanitize_sky_field(SkyField::WindGust, mood.get(SkyField::WindGust));
    const float g01 = is_finite(g.gust01) ? clamp01(g.gust01) : 0.5f;
    const float wander = is_finite(g.wander) ? clamp_of(g.wander, -1.0f, 1.0f) : 0.0f;
    if (gust_out != nullptr) *gust_out = clamp01(amp * g01);
    return Vec3{base * (1.0f + 1.5f * amp * (g01 - 0.3f)), 0.0f, abs_of(base) * 0.2f * wander};
}

void fill_sky_view(const SkyModel& model, float t, const Mood& mood_in, GustSample gust, SkyView& out) {
    Mood m;
    for (std::size_t f = 0; f < sky_field_count; ++f) {
        m.v[f] = sanitize_sky_field(static_cast<SkyField>(static_cast<std::uint8_t>(f)), mood_in.v[f]);
    }
    const float tt = is_finite(t) ? t : 12.0f;
    out.t = tt;
    out.hour = hour_of(tt);
    const BodyState sun = body_state(model.sun, out.hour);
    const BodyState moon = body_state(model.moon, out.hour);

    out.sun_dir = sun.dir;
    out.sun_elevation_deg = sun.elevation_deg;
    out.sun_lux = m.get(SkyField::SunLux) * smoothstep(-2.0f, 3.0f, sun.elevation_deg);
    out.sun_color = color_at(m, SkyField::SunColorR);
    out.sun_disc_scale = m.get(SkyField::SunDiscScale);

    const float phase = is_finite(model.moon_phase) ? wrap(model.moon_phase, 1.0f) : 0.5f;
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

    float g = 0.0f;
    out.wind = wind_vector(m, gust, &g);
    out.gust = g;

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

void sample_sky_view(const SkyModel& model, float t, GustSample gust, SkyView& out) {
    Mood m;
    sample_mood(model, is_finite(t) ? t : 12.0f, m);
    fill_sky_view(model, t, m, gust, out);
}

// ---------------------------------------------------------------- Sky

bool Sky::init(const Chapter& chapter, const Catalog& catalog, std::vector<std::string>& errors) {
    model_ = SkyModel{};
    const bool ok = build_sky_model(chapter, &catalog, model_, errors);
    reset_clock();
    return ok;
}

bool Sky::init(const Chapter& chapter, std::vector<std::string>& errors) {
    model_ = SkyModel{};
    const bool ok = build_sky_model(chapter, nullptr, model_, errors);
    reset_clock();
    return ok;
}

void Sky::init(const SkyModel& model) {
    model_ = model;
    reset_clock();
}

void Sky::set_seed(std::uint32_t seed_value) {
    seed_ = seed_value;
    gust_ = gust_sample(seed_, gust_cell_, gust_frac_);
}

void Sky::reset_clock() {
    gust_cell_ = 0;
    gust_frac_ = 0.0f;
    gust_ = gust_sample(seed_, gust_cell_, gust_frac_);
}

void Sky::update(float dt) {
    if (!is_finite(dt) || dt < 0.0f) dt = 0.0f;
    float rate = model_.gust_rate;
    if (!is_finite(rate) || rate < 0.0f) rate = 0.0f;
    rate = min_of(rate, 20.0f);
    gust_frac_ += min_of(dt, 1.0f) * rate;
    if (gust_frac_ >= 1.0f) {
        const float whole = std::floor(gust_frac_);
        gust_frac_ -= whole;
        gust_cell_ = (gust_cell_ + static_cast<std::int32_t>(whole)) & 0xFFFFFF;
    }
    gust_ = gust_sample(seed_, gust_cell_, gust_frac_);
}

void Sky::mood_at(float t, Mood& out) const { sample_mood(model_, is_finite(t) ? t : 12.0f, out); }

Mood Sky::mood_at(float t) const {
    Mood m;
    mood_at(t, m);
    return m;
}

void Sky::fill_view(float t, const Mood& mood, SkyView& out) const { fill_sky_view(model_, t, mood, gust_, out); }

void Sky::sample(float t, SkyView& out) const { sample_sky_view(model_, t, gust_, out); }

}  // namespace st
