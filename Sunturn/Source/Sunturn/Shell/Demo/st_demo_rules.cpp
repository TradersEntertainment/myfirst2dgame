// st_demo_rules.cpp - the pure rule helpers of the light maquette, its default configuration and
// the reader for the "garden" object of probe_demo.json. See st_demo.h.
#include "st_demo.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): core foundation allowed for the demo (brief)
#include "Core/st_math.h"  // lint-allow(header): core foundation allowed for the demo (brief)
#include "Core/st_str.h"   // lint-allow(header): core foundation allowed for the demo (brief)

namespace stdemo {

namespace {

Color hex_linear(std::string_view hex) {
    Color c;
    if (!st::parse_hex_color(hex, c)) {
        return st::rgb(1.0f, 0.0f, 1.0f);
    }
    return st::srgb_to_linear(c);
}

}  // namespace

// ------------------------------------------------------------------------------------------------
// Names
// ------------------------------------------------------------------------------------------------
std::string_view kind_name(ThingKind k) {
    switch (k) {
        case ThingKind::Window: return "window";
        case ThingKind::MorningGlory: return "morning_glory";
        case ThingKind::EveningFlower: return "evening_flower";
        case ThingKind::Cat: return "cat";
        case ThingKind::Frost: return "frost";
        case ThingKind::Laundry: return "laundry";
        case ThingKind::Smoke: return "smoke";
        case ThingKind::Sign: return "sign";
    }
    return "?";
}

std::int32_t kind_state_count(ThingKind k) {
    return k == ThingKind::Cat ? 4 : 2;
}

std::string_view state_name(ThingKind k, std::int32_t state) {
    switch (k) {
        case ThingKind::Window: return state == 1 ? "lit" : "dark";
        case ThingKind::MorningGlory: return state == 1 ? "open" : "closed";
        case ThingKind::EveningFlower: return state == 1 ? "open" : "closed";
        case ThingKind::Cat:
            if (state == 1) {
                return "at_door";
            }
            if (state == 2) {
                return "stretched";
            }
            if (state == 3) {
                return "at_bowl";
            }
            return "curled";
        case ThingKind::Frost: return state == 1 ? "frost" : "none";
        case ThingKind::Laundry: return state == 1 ? "out" : "in";
        case ThingKind::Smoke: return state == 1 ? "smoke" : "none";
        case ThingKind::Sign: return state == 1 ? "sun" : "moon";
    }
    return "?";
}

std::string_view flame_name(std::int32_t flame) {
    switch (flame) {
        case 0: return "lokum";
        case 1: return "taper";
        case 2: return "lamp1";
        case 3: return "lamp2";
        case 4: return "lamp3";
        case 5: return "lamp4";
        case 6: return "post_lamp";
        default: return "sky";
    }
}

std::string_view prompt_name(Prompt p) {
    switch (p) {
        case Prompt::None: return "none";
        case Prompt::KindleLokum: return "kindle_lokum";
        case Prompt::RekindleLokum: return "rekindle_lokum";
        case Prompt::TakeTaper: return "take_taper";
        case Prompt::ReturnTaper: return "return_taper";
        case Prompt::TaperToLokum: return "taper_to_lokum";
        case Prompt::TaperToLamp: return "taper_to_lamp";
        case Prompt::PutOutLokum: return "put_out_lokum";
        case Prompt::PutOutLamp: return "put_out_lamp";
        case Prompt::PinchTaper: return "pinch_taper";
        case Prompt::LokumStay: return "lokum_stay";
        case Prompt::LokumCome: return "lokum_come";
    }
    return "none";
}

std::string_view feedback_name(FeedbackKind k) {
    switch (k) {
        case FeedbackKind::LokumKindled: return "lokum_kindled";
        case FeedbackKind::LampLit: return "lamp_lit";
        case FeedbackKind::FlameOut: return "flame_out";
        case FeedbackKind::LokumSettled: return "lokum_settled";
    }
    return "?";
}

// ------------------------------------------------------------------------------------------------
// Lale's body (kept apart from the hour logic; a jump will add vy and gravity here only)
// ------------------------------------------------------------------------------------------------
bool step_body(LaleBody& body, const BodyParams& p, float move, bool hurry, float dt) {
    const float m = st::clamp_of(move, -1.0f, 1.0f);
    const float top = hurry ? p.hurry : p.walk;
    body.vx = st::move_toward(body.vx, m * top, p.accel * dt);
    body.x += body.vx * dt;
    if (body.x < p.x0 || body.x > p.x1) {
        body.x = st::clamp_of(body.x, p.x0, p.x1);
        body.vx = 0.0f;
    }
    // Vertical: gravity while airborne, landing on the ground plane y = 0. Nothing launches her
    // tonight, so she stays on the ground; the state is real for the action layer to come.
    if (!body.on_ground || body.y > 0.0f || body.vy > 0.0f) {
        body.vy -= p.gravity * dt;
        body.y += body.vy * dt;
        if (body.y <= 0.0f) {
            body.y = 0.0f;
            body.vy = 0.0f;
            body.on_ground = true;
        } else {
            body.on_ground = false;
        }
    }
    if (st::abs_of(m) > 0.1f) {
        body.facing = m > 0.0f ? 1.0f : -1.0f;
        return true;
    }
    return false;
}

// ------------------------------------------------------------------------------------------------
// Pure rules
// ------------------------------------------------------------------------------------------------
float wrap_hour(float h) {
    return st::wrap(h, 24.0f);
}

bool in_range(float h, HourRange r) {
    const float x = wrap_hour(h);
    const float a = wrap_hour(r.from);
    const float b = wrap_hour(r.to);
    if (a == b) {
        return false;   // an empty range (a full day would be written 0..24 -> also empty: never used)
    }
    if (a < b) {
        return x >= a && x < b;
    }
    return x >= a || x < b;   // crosses midnight
}

std::int32_t band_of(const Config& cfg, float h) {
    // Bands tile the circle in order; band i covers [from[i], from[i + 1]) (wrapping).
    const float x = wrap_hour(h);
    for (std::size_t i = 0; i < static_cast<std::size_t>(band_count); ++i) {
        const std::size_t next = (i + 1) % static_cast<std::size_t>(band_count);
        HourRange r;
        r.from = cfg.band_from[i];
        r.to = cfg.band_from[next];
        if (in_range(x, r)) {
            return static_cast<std::int32_t>(i);
        }
    }
    return 0;
}

bool is_quiet(const Config& cfg, float flame_hour, float sky_hour) {
    // R5.2: within quiet_h of the sky hour on the 24 h circle.
    return st::abs_of(st::hour_delta(sky_hour, flame_hour)) <= cfg.quiet_h;
}

std::int32_t thing_state_for(const Config& cfg, ThingKind k, float local_hour) {
    const float h = local_hour;
    switch (k) {
        case ThingKind::Window:
            return (in_range(h, cfg.window_lit[0]) || in_range(h, cfg.window_lit[1])) ? 1 : 0;
        case ThingKind::MorningGlory:
            return in_range(h, cfg.glory_open) ? 1 : 0;
        case ThingKind::EveningFlower:
            return in_range(h, cfg.evening_open) ? 1 : 0;
        case ThingKind::Cat:
            if (in_range(h, cfg.cat_curled)) {
                return 0;
            }
            if (in_range(h, cfg.cat_door)) {
                return 1;
            }
            if (in_range(h, cfg.cat_stretched)) {
                return 2;
            }
            if (in_range(h, cfg.cat_bowl)) {
                return 3;
            }
            return 0;   // curled otherwise
        case ThingKind::Frost:
            return in_range(h, cfg.frost) ? 1 : 0;
        case ThingKind::Laundry:
            return in_range(h, cfg.laundry_out) ? 1 : 0;
        case ThingKind::Smoke:
            return (in_range(h, cfg.smoke[0]) || in_range(h, cfg.smoke[1])) ? 1 : 0;
        case ThingKind::Sign:
            return in_range(h, cfg.sign_sun) ? 1 : 0;
    }
    return 0;
}

float sun_lux_at(const Config& cfg, float h) {
    const float x = wrap_hour(h);
    for (std::size_t i = 0; i + 1 < cfg.lux_hour.size(); ++i) {
        const float a = cfg.lux_hour[i];
        const float b = cfg.lux_hour[i + 1];
        if (x >= a && x <= b) {
            const float k = (b > a) ? (x - a) / (b - a) : 0.0f;
            return st::lerp(cfg.lux_value[i], cfg.lux_value[i + 1], k);
        }
    }
    return 0.0f;
}

float out_back(float t) {
    // Standard "back" ease-out: overshoots about 10 % and settles exactly on 1 at t = 1.
    const float x = st::clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    const float u = x - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

bool in_pool(bool was_inside, float distance, float reach, float exit_margin) {
    // R3.5: an anchor enters at distance <= reach and leaves only beyond reach + margin.
    if (reach <= 0.0f) {
        return false;
    }
    if (was_inside) {
        return distance <= reach + exit_margin;
    }
    return distance <= reach;
}

std::int32_t pick_owner(const std::array<PoolCandidate, flame_count>& c, std::int32_t current, float switch_margin) {
    // R5.1: no pool -> the sky.
    bool any_loud = false;
    bool any = false;
    for (const PoolCandidate& p : c) {
        if (p.inside) {
            any = true;
            any_loud = any_loud || !p.quiet;
        }
    }
    if (!any) {
        return -1;
    }
    // R5.2: a non-quiet pool beats a quiet one; only the winning class competes.
    const bool want_quiet = !any_loud;
    std::int32_t nearest = -1;
    for (std::int32_t i = 0; i < flame_count; ++i) {
        const PoolCandidate& p = c[static_cast<std::size_t>(i)];
        if (!p.inside || p.quiet != want_quiet) {
            continue;
        }
        // Strictly nearer replaces: exact ties keep the lower index (authored order).
        if (nearest < 0 || p.distance < c[static_cast<std::size_t>(nearest)].distance) {
            nearest = i;
        }
    }
    if (current >= 0 && current < flame_count) {
        const PoolCandidate& own = c[static_cast<std::size_t>(current)];
        if (own.inside && own.quiet == want_quiet) {
            // The owner keeps the anchor unless another is switch_margin nearer.
            const float other = c[static_cast<std::size_t>(nearest)].distance;
            if (nearest == current || other > own.distance - switch_margin) {
                return current;
            }
        }
    }
    return nearest;
}

// ------------------------------------------------------------------------------------------------
// Defaults
// ------------------------------------------------------------------------------------------------
Config default_config() {
    Config cfg;
    // R7.1 band colours (sRGB hex from MECHANIC / CORE_DELTA 1.1), stored linear.
    cfg.band_color[0] = hex_linear("#8affc8");   // night: aurora green
    cfg.band_color[1] = hex_linear("#b4a8f0");   // before dawn: lavender
    cfg.band_color[2] = hex_linear("#ffa8b8");   // dawn: rose-pink
    cfg.band_color[3] = hex_linear("#fff2b0");   // day: white-gold
    cfg.band_color[4] = hex_linear("#ffb347");   // sunset: honey-amber
    cfg.band_color[5] = hex_linear("#7ea2ff");   // blue hour
    cfg.band_color[6] = hex_linear("#ff5e3a");   // evening: vermilion
    cfg.candle_warm = hex_linear("#ffcf98");     // candle warm (MECHANIC 4 layer 3)
    cfg.window_color = hex_linear("#ffc282");    // a lit window's interior light
    return cfg;
}

// ------------------------------------------------------------------------------------------------
// Reading "garden" (all keys optional)
// ------------------------------------------------------------------------------------------------
namespace {

class Reader {
public:
    Reader(const st::json::Value* obj, std::string path, std::vector<std::string>& warnings)
        : obj_(obj), path_(std::move(path)), warnings_(warnings) {}

    bool valid() const { return obj_ != nullptr && obj_->is_object(); }

    const st::json::Value* take(std::string_view key) {
        known_.push_back(std::string(key));
        if (!valid()) {
            return nullptr;
        }
        return obj_->find(key);
    }

    void num(std::string_view key, float& out) {
        const st::json::Value* v = take(key);
        if (v == nullptr) {
            return;
        }
        if (!v->is_number()) {
            warn(key, "is not a number");
            return;
        }
        out = v->as_float(out);
    }

    void count(std::string_view key, std::int32_t& out) {
        float f = static_cast<float>(out);
        num(key, f);
        out = static_cast<std::int32_t>(std::lround(f));
    }

    bool floats(const st::json::Value* v, float* out, std::size_t n) {
        if (v == nullptr || !v->is_array() || v->size() != n) {
            return false;
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (!v->at(i).is_number()) {
                return false;
            }
        }
        for (std::size_t i = 0; i < n; ++i) {
            out[i] = v->at(i).as_float(out[i]);
        }
        return true;
    }

    void vec3(std::string_view key, Vec3& out) {
        const st::json::Value* v = take(key);
        if (v == nullptr) {
            return;
        }
        float f[3] = {out.x, out.y, out.z};
        if (!floats(v, f, 3)) {
            warn(key, "must be [x, y, z]");
            return;
        }
        out.x = f[0];
        out.y = f[1];
        out.z = f[2];
    }

    void range(std::string_view key, HourRange& out) {
        const st::json::Value* v = take(key);
        if (v == nullptr) {
            return;
        }
        float f[2] = {out.from, out.to};
        if (!floats(v, f, 2)) {
            warn(key, "must be [from, to]");
            return;
        }
        out.from = f[0];
        out.to = f[1];
    }

    void ranges2(std::string_view key, std::array<HourRange, 2>& out) {
        const st::json::Value* v = take(key);
        if (v == nullptr) {
            return;
        }
        if (!v->is_array() || v->size() != 2) {
            warn(key, "must be [[from, to], [from, to]]");
            return;
        }
        std::array<HourRange, 2> tmp = out;
        for (std::size_t i = 0; i < 2; ++i) {
            float f[2] = {tmp[i].from, tmp[i].to};
            if (!floats(&v->at(i), f, 2)) {
                warn(key, "must be [[from, to], [from, to]]");
                return;
            }
            tmp[i].from = f[0];
            tmp[i].to = f[1];
        }
        out = tmp;
    }

    void color(std::string_view key, Color& out) {
        const st::json::Value* v = take(key);
        if (v == nullptr) {
            return;
        }
        Color c;
        if (!v->is_string() || !st::parse_hex_color(v->as_string(), c)) {
            warn(key, "must be \"#rrggbb\"");
            return;
        }
        out = st::srgb_to_linear(c);
    }

    Reader sub(std::string_view key) {
        const st::json::Value* v = take(key);
        if (v != nullptr && !v->is_object()) {
            warn(key, "must be an object");
            v = nullptr;
        }
        return Reader(v, path_ + "." + std::string(key), warnings_);
    }

    void warn(std::string_view key, std::string_view what) {
        warnings_.push_back(st::cat({path_, ".", key, " ", what, " (ignored)"}));
    }

    void finish() {
        if (!valid()) {
            return;
        }
        for (std::size_t i = 0; i < obj_->size(); ++i) {
            const std::string& key = obj_->member(i).key;
            bool found = false;
            for (const std::string& k : known_) {
                found = found || k == key;
            }
            if (!found) {
                warnings_.push_back(st::cat({path_, ".", key, " is not a known key (ignored)"}));
            }
        }
    }

    const st::json::Value* raw() const { return obj_; }

private:
    const st::json::Value* obj_;
    std::string path_;
    std::vector<std::string>& warnings_;
    std::vector<std::string> known_;
};

}  // namespace

bool read_config(const st::json::Value& garden, Config& cfg, std::vector<std::string>& warnings) {
    if (!garden.is_object()) {
        warnings.push_back("garden must be an object (defaults used)");
        return false;
    }
    Reader r(&garden, "garden", warnings);

    // ---- layout ----
    {
        const st::json::Value* v = r.take("cottage_x");
        if (v != nullptr) {
            float f[4] = {cfg.cottage_x[0], cfg.cottage_x[1], cfg.cottage_x[2], cfg.cottage_x[3]};
            if (r.floats(v, f, 4)) {
                for (std::size_t i = 0; i < 4; ++i) {
                    cfg.cottage_x[i] = f[i];
                }
            } else {
                r.warn("cottage_x", "must be four numbers");
            }
        }
        const st::json::Value* p = r.take("path_x");
        if (p != nullptr) {
            float f[2] = {cfg.path_x0, cfg.path_x1};
            if (r.floats(p, f, 2) && f[0] < f[1]) {
                cfg.path_x0 = f[0];
                cfg.path_x1 = f[1];
            } else {
                r.warn("path_x", "must be [x0, x1] with x0 < x1");
            }
        }
    }
    r.num("front_z", cfg.front_z);
    {
        Reader a = r.sub("anchors");
        for (std::size_t i = 0; i < static_cast<std::size_t>(kinds_per_cottage); ++i) {
            a.vec3(kind_name(static_cast<ThingKind>(i)), cfg.anchor[i]);
        }
        a.finish();
    }
    {
        Reader h = r.sub("hours");
        h.ranges2("window_lit", cfg.window_lit);
        h.range("glory_open", cfg.glory_open);
        h.range("evening_open", cfg.evening_open);
        h.range("cat_curled", cfg.cat_curled);
        h.range("cat_door", cfg.cat_door);
        h.range("cat_stretched", cfg.cat_stretched);
        h.range("cat_bowl", cfg.cat_bowl);
        h.range("frost", cfg.frost);
        h.range("laundry_out", cfg.laundry_out);
        h.ranges2("smoke", cfg.smoke);
        h.range("sign_sun", cfg.sign_sun);
        h.finish();
    }
    {
        Reader l = r.sub("lamps");
        l.vec3("offset", cfg.lamp_offset);
        l.num("reach", cfg.lamp_reach);
        l.num("grow_s", cfg.lamp_grow_s);
        l.num("cd", cfg.lamp_cd);
        l.vec3("post", cfg.post_lamp);
        l.num("post_reach", cfg.post_reach);
        l.num("post_cd", cfg.post_cd);
        l.finish();
    }
    {
        Reader t = r.sub("tin");
        t.count("cottage", cfg.tin_cottage);
        cfg.tin_cottage = st::clamp_of(cfg.tin_cottage, std::int32_t{0}, std::int32_t{cottage_count - 1});
        t.vec3("offset", cfg.tin_offset);
        t.finish();
    }
    {
        Reader k = r.sub("lokum");
        k.num("z", cfg.lokum_z);
        k.num("speed", cfg.lokum_speed);
        k.num("follow_gap", cfg.follow_gap);
        k.num("walk_reach", cfg.walk_reach);
        k.num("settled_reach", cfg.settled_reach);
        k.num("walk_y", cfg.walk_y);
        k.num("settled_y", cfg.settled_y);
        k.num("bloom_s", cfg.bloom_s);
        k.num("shrink_s", cfg.shrink_s);
        k.num("kindle_range", cfg.kindle_range);
        k.num("cd", cfg.lokum_cd);
        k.finish();
    }
    {
        Reader l = r.sub("lale");
        l.num("walk", cfg.lale_walk);
        l.num("hurry", cfg.lale_hurry);
        l.num("accel", cfg.lale_accel);
        l.num("hand_forward", cfg.hand_forward);
        l.num("hand_up", cfg.hand_up);
        l.num("taper_reach", cfg.taper_reach);
        l.num("taper_cd", cfg.taper_cd);
        l.num("interact_dx", cfg.interact_dx);
        l.num("start_x", cfg.lale_start_x);
        l.finish();
    }
    {
        Reader q = r.sub("rules");
        q.num("quiet_h", cfg.quiet_h);
        q.num("exit_margin", cfg.exit_margin);
        q.num("switch_margin", cfg.switch_margin);
        q.num("actor_dwell_s", cfg.actor_dwell_s);
        q.num("smooth_s", cfg.smooth_s);
        q.num("hold_s", cfg.hold_s);
        q.num("kindle_beat_s", cfg.kindle_beat_s);
        q.num("kindle_strike_s", cfg.kindle_strike_s);
        q.num("flame_bloom_s", cfg.flame_bloom_s);
        q.num("taker_delay_s", cfg.taker_delay_s);
        q.finish();
    }
    {
        Reader s = r.sub("sky");
        s.num("turn_rate_h", cfg.turn_rate_h);
        s.num("notch_h", cfg.notch_h);
        s.num("start_hour", cfg.start_hour);
        s.finish();
    }
    {
        Reader l = r.sub("light");
        l.num("blend", cfg.light_blend);
        l.color("candle_warm", cfg.candle_warm);
        l.num("attenuation_k", cfg.attenuation_k);
        l.count("max_shadowed", cfg.max_shadowed);
        l.num("glass_nits", cfg.glass_nits);
        l.num("window_nits", cfg.window_nits);
        l.color("window_color", cfg.window_color);
        l.finish();
    }
    {
        Reader m = r.sub("motes");
        m.num("per_m", cfg.mote_per_m);
        m.count("min", cfg.mote_min);
        m.count("max", cfg.mote_max);
        m.num("size_night", cfg.mote_size_night);
        m.num("size_day", cfg.mote_size_day);
        m.num("day_lux0", cfg.mote_day_lux0);
        m.num("day_lux1", cfg.mote_day_lux1);
        m.num("faint", cfg.mote_faint);
        m.num("intensity_night", cfg.mote_intensity_night);
        m.num("intensity_day", cfg.mote_intensity_day);
        m.num("pool_fade_s", cfg.pool_fade_s);
        m.finish();
        cfg.mote_min = st::clamp_of(cfg.mote_min, std::int32_t{0}, std::int32_t{36});
        cfg.mote_max = st::clamp_of(cfg.mote_max, cfg.mote_min, std::int32_t{36});
    }
    {
        Reader b = r.sub("bands");
        const st::json::Value* from = b.take("from");
        if (from != nullptr) {
            float f[band_count];
            for (std::size_t i = 0; i < static_cast<std::size_t>(band_count); ++i) {
                f[i] = cfg.band_from[i];
            }
            if (b.floats(from, f, static_cast<std::size_t>(band_count))) {
                for (std::size_t i = 0; i < static_cast<std::size_t>(band_count); ++i) {
                    cfg.band_from[i] = f[i];
                }
            } else {
                b.warn("from", "must be seven hours");
            }
        }
        const st::json::Value* colors = b.take("colors");
        if (colors != nullptr) {
            bool ok = colors->is_array() && colors->size() == static_cast<std::size_t>(band_count);
            std::array<Color, band_count> tmp = cfg.band_color;
            for (std::size_t i = 0; ok && i < static_cast<std::size_t>(band_count); ++i) {
                Color c;
                ok = colors->at(i).is_string() && st::parse_hex_color(colors->at(i).as_string(), c);
                tmp[i] = st::srgb_to_linear(c);
            }
            if (ok) {
                cfg.band_color = tmp;
            } else {
                b.warn("colors", "must be seven \"#rrggbb\" strings");
            }
        }
        b.finish();
    }
    {
        Reader c = r.sub("camera");
        c.num("distance", cfg.cam_distance);
        c.num("height", cfg.cam_height);
        c.num("target_y", cfg.cam_target_y);
        c.num("fov_v", cfg.cam_fov_v);
        c.num("fstop", cfg.cam_fstop);
        c.num("look_ahead", cfg.cam_look_ahead);
        c.num("omega", cfg.cam_omega);
        c.finish();
    }
    r.finish();
    return true;
}

}  // namespace stdemo
