// st_catalog.cpp - the global catalogues: assets.json, audio.json, game.json (with hour_light)
// and sky_presets.json (parsed by M2's parse_sky_presets). Owner: M1.
// Formats: docs/DATA_FORMATS.md 3.1-3.4. Strict: unknown keys are errors, every message is
// "file:line:col: json.path: what was expected". Bad entries are skipped, good ones kept.
#include "st_catalog.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_sky.h"
#include "st_str.h"

namespace st {

namespace {

std::string fmt_f(float v, std::int32_t decimals = 6) { return fmt_num(static_cast<double>(v), decimals); }

std::string path_key(std::string_view base, std::string_view key) { return cat({base, "[\"", key, "\"]"}); }
std::string path_index(std::string_view base, std::size_t i) {
    return cat({base, "[", fmt_int(static_cast<std::int64_t>(i)), "]"});
}

// "#rrggbb" / "#rrggbbaa" (sRGB) or [r, g, b(, a)] (linear). want_linear converts hex to linear;
// otherwise hex stays sRGB and arrays are converted to sRGB.
bool read_color(const json::Value& v, json::Diag& diag, std::string_view what, bool want_linear, Color& out) {
    if (v.is_string()) {
        Color c;
        if (!parse_hex_color(v.as_string(), c)) {
            diag.error(v, cat({what, ": expected a colour \"#rrggbb\" or \"#rrggbbaa\""}));
            return false;
        }
        out = want_linear ? srgb_to_linear(c) : c;
        return true;
    }
    if (v.is_array() && (v.size() == 3 || v.size() == 4)) {
        float ch[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        for (std::size_t i = 0; i < v.size(); ++i) {
            const json::Value& e = v.at(i);
            if (!e.is_number() || !is_finite(e.as_float(0.0f)) || e.as_float(0.0f) < 0.0f) {
                diag.error(e, cat({what, ": colour channels must be finite numbers >= 0"}));
                return false;
            }
            ch[i] = e.as_float(0.0f);
        }
        const Color c = rgba(ch[0], ch[1], ch[2], ch[3]);
        out = want_linear ? c : linear_to_srgb(c);
        return true;
    }
    diag.error(v, cat({what, ": expected a colour \"#rrggbb\" or [r, g, b]"}));
    return false;
}

bool finite_in(float v, float lo, float hi) { return is_finite(v) && v >= lo && v <= hi; }

float range_num(json::Fields& f, std::string_view key, float fallback, float lo, float hi, std::string_view what) {
    const json::Value* v = f.opt(key);
    if (v == nullptr) return fallback;
    if (!v->is_number() || !finite_in(v->as_float(0.0f), lo, hi)) {
        f.diag().error(*v, cat({what, ".", key, ": expected a number in [", fmt_f(lo), ", ", fmt_f(hi), "]"}));
        return fallback;
    }
    return v->as_float(fallback);
}

std::int32_t range_int(json::Fields& f, std::string_view key, std::int32_t fallback, std::int32_t lo, std::int32_t hi,
                       std::string_view what) {
    const json::Value* v = f.opt(key);
    if (v == nullptr) return fallback;
    const double d = v->as_double(0.5);
    if (!v->is_number() || d != std::floor(d) || d < static_cast<double>(lo) || d > static_cast<double>(hi)) {
        f.diag().error(*v, cat({what, ".", key, ": expected an integer in [", fmt_int(lo), ", ", fmt_int(hi), "]"}));
        return fallback;
    }
    return static_cast<std::int32_t>(d);
}

std::string sound_id(json::Fields& f, std::string_view key, std::string_view fallback, std::string_view what) {
    const json::Value* v = f.opt(key);
    if (v == nullptr) return std::string(fallback);
    if (!v->is_string() || !is_valid_id(v->as_string())) {
        f.diag().error(*v, cat({what, ".", key, ": expected a sound id ([a-z0-9_]+)"}));
        return std::string(fallback);
    }
    return std::string(v->as_string());
}

bool parse_root(std::string_view file_name, std::string_view text, json::Value& root, std::vector<std::string>& errors) {
    json::ParseError e;
    if (!json::parse(text, root, e)) {
        errors.push_back(e.format(file_name));
        return false;
    }
    if (!root.is_object()) {
        errors.push_back(cat({file_name, ":1:1: the file must contain a JSON object"}));
        return false;
    }
    return true;
}

bool check_format(json::Fields& f) {
    const json::Value* v = f.req("format");
    if (v == nullptr) return false;
    if (!v->is_number() || v->as_double(0.0) != 1.0) {
        f.diag().error(*v, "format: expected 1 (the only version this core reads)");
        return false;
    }
    return true;
}

void finish_diag(json::Diag& diag, std::vector<std::string>& errors) {
    for (const std::string& e : diag.errors()) errors.push_back(e);
}

bool parse_layer_name(std::string_view s, std::uint8_t& out) {
    constexpr std::string_view names[] = {"fore", "play", "close", "mid", "distant"};
    for (std::size_t i = 0; i < 5; ++i) {
        if (names[i] == s) {
            out = static_cast<std::uint8_t>(i);
            return true;
        }
    }
    return false;
}

void parse_socket(const json::Value& v, json::Diag& diag, const std::string& what, AssetSocket& s) {
    json::Fields f(v, diag, what);
    if (!f.valid()) return;
    float p[3] = {0.0f, 0.0f, 0.0f};
    if (f.floats("pos", p, 3, false)) s.xform.pos = Vec3{p[0], p[1], p[2]};
    const bool has_rot = f.has("rot");
    if (has_rot) {
        float q[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        if (f.floats("rot", q, 4, false)) s.xform.rot = normalized(Quat{q[0], q[1], q[2], q[3]});
    }
    const float yaw = f.num("yaw", 0.0f);
    if (!has_rot) s.xform.rot = quat_from_yaw_deg(yaw);
    if (const json::Value* c = f.opt("color")) read_color(*c, diag, what + ".color", true, s.light_color);
    s.light_cd = range_num(f, "cd", 0.0f, 0.0f, 1.0e6f, what);
    s.light_radius = range_num(f, "radius", 0.0f, 0.0f, 1.0e4f, what);
    f.finish();
}

template <typename T>
void sort_by_id(std::vector<T>& v) {
    std::sort(v.begin(), v.end(), [](const T& a, const T& b) { return a.id < b.id; });
}

template <typename T>
const T* find_by_id(const std::vector<T>& v, std::string_view id) {
    const auto it = std::lower_bound(v.begin(), v.end(), id, [](const T& e, std::string_view k) { return std::string_view(e.id) < k; });
    if (it != v.end() && it->id == id) return &*it;
    return nullptr;
}

}  // namespace

const AssetSocket* find_socket(const AssetInfo& a, std::string_view name) {
    for (const AssetSocket& s : a.sockets) {
        if (s.name == name) return &s;
    }
    return nullptr;
}

bool asset_has_tag(const AssetInfo& a, std::string_view tag) {
    for (const std::string& t : a.tags) {
        if (t == tag) return true;
    }
    return false;
}

// ---------------------------------------------------------------- assets.json

bool parse_assets_json(std::string_view file_name, std::string_view text, std::vector<AssetInfo>& out,
                       std::vector<std::string>& errors) {
    out.clear();
    json::Value root;
    if (!parse_root(file_name, text, root, errors)) return false;
    json::Diag diag{std::string(file_name)};
    json::Fields top(root, diag, "assets.json");
    check_format(top);
    const json::Value* assets = top.req("assets");
    top.finish();
    if (assets != nullptr && !assets->is_object()) diag.error(*assets, "assets: expected an object {id: {...}}");
    if (assets != nullptr && assets->is_object()) {
        for (std::size_t i = 0; i < assets->size(); ++i) {
            const json::Member& m = assets->member(i);
            const std::string what = path_key("assets", m.key);
            const std::size_t before = diag.errors().size();
            if (!is_valid_id(m.key)) diag.error(m.value, cat({what, ": asset ids are lowercase [a-z0-9_]+"}));
            AssetInfo a;
            a.id = m.key;
            json::Fields f(m.value, diag, what);
            if (!f.valid()) continue;
            if (const json::Value* b = f.req("bounds")) {
                float lo[3] = {0.0f, 0.0f, 0.0f};
                float hi[3] = {0.0f, 0.0f, 0.0f};
                if (b->is_array() && b->size() == 2 && json::read_floats(b->at(0), lo, 3, &diag) &&
                    json::read_floats(b->at(1), hi, 3, &diag)) {
                    a.bounds_lo = Vec3{lo[0], lo[1], lo[2]};
                    a.bounds_hi = Vec3{hi[0], hi[1], hi[2]};
                    if (lo[0] > hi[0] || lo[1] > hi[1] || lo[2] > hi[2]) diag.error(*b, cat({what, ".bounds: lo must not exceed hi"}));
                } else if (!(b->is_array() && b->size() == 2)) {
                    diag.error(*b, cat({what, ".bounds: expected [[x0, y0, z0], [x1, y1, z1]]"}));
                }
            }
            a.category = f.str("category", "");
            const std::string layer = f.str("layer", "play");
            if (!parse_layer_name(layer, a.layer)) {
                diag.error(*f.opt("layer"), cat({what, ".layer: expected fore, play, close, mid or distant"}));
            }
            f.int32("tris", 0);
            f.str("preview", "");
            a.sway = static_cast<std::uint8_t>(f.choice("sway", {"none", "canopy", "tuft", "cloth"}, 0));
            if (const json::Value* mats = f.opt("materials")) {
                if (!mats->is_array()) {
                    diag.error(*mats, cat({what, ".materials: expected an array of strings"}));
                } else {
                    for (std::size_t k = 0; k < mats->size(); ++k) {
                        if (!mats->at(k).is_string()) {
                            diag.error(mats->at(k), cat({what, ".materials: expected strings"}));
                            continue;
                        }
                        a.materials.emplace_back(mats->at(k).as_string());
                    }
                }
            }
            if (const json::Value* tags = f.opt("tags")) {
                if (!tags->is_array()) {
                    diag.error(*tags, cat({what, ".tags: expected an array of ids"}));
                } else {
                    for (std::size_t k = 0; k < tags->size(); ++k) {
                        if (!tags->at(k).is_string() || !is_valid_id(tags->at(k).as_string())) {
                            diag.error(tags->at(k), cat({what, ".tags: expected ids ([a-z0-9_]+)"}));
                            continue;
                        }
                        a.tags.emplace_back(tags->at(k).as_string());
                    }
                }
            }
            if (const json::Value* socks = f.opt("sockets")) {
                if (!socks->is_object()) {
                    diag.error(*socks, cat({what, ".sockets: expected an object {name: {...}}"}));
                } else {
                    for (std::size_t k = 0; k < socks->size(); ++k) {
                        AssetSocket s;
                        s.name = socks->member(k).key;
                        parse_socket(socks->member(k).value, diag, path_key(what + ".sockets", s.name), s);
                        a.sockets.push_back(std::move(s));
                    }
                }
            }
            f.finish();
            a.placeholder = starts_with(a.id, "tmp_") || a.category == "placeholder";
            if (diag.errors().size() == before) out.push_back(std::move(a));
        }
    }
    sort_by_id(out);
    finish_diag(diag, errors);
    return diag.ok();
}

// ---------------------------------------------------------------- audio.json

bool parse_audio_json(std::string_view file_name, std::string_view text, std::vector<SoundInfo>& out,
                      std::vector<std::string>& errors) {
    out.clear();
    json::Value root;
    if (!parse_root(file_name, text, root, errors)) return false;
    json::Diag diag{std::string(file_name)};
    json::Fields top(root, diag, "audio.json");
    check_format(top);
    const json::Value* sounds = top.req("sounds");
    top.finish();
    if (sounds != nullptr && !sounds->is_object()) diag.error(*sounds, "sounds: expected an object {id: {...}}");
    if (sounds != nullptr && sounds->is_object()) {
        for (std::size_t i = 0; i < sounds->size(); ++i) {
            const json::Member& m = sounds->member(i);
            const std::string what = path_key("sounds", m.key);
            const std::size_t before = diag.errors().size();
            if (!is_valid_id(m.key)) diag.error(m.value, cat({what, ": sound ids are lowercase [a-z0-9_]+"}));
            SoundInfo s;
            s.id = m.key;
            json::Fields f(m.value, diag, what);
            if (!f.valid()) continue;
            s.file = f.req_str("file");
            const json::Value* cat_v = f.req("category");
            if (cat_v != nullptr) {
                constexpr std::string_view names[] = {"music", "ambience", "sfx", "ui", "voice"};
                bool found = false;
                for (std::size_t k = 0; k < 5; ++k) {
                    if (cat_v->is_string() && cat_v->as_string() == names[k]) {
                        s.category = static_cast<SoundCategory>(k);
                        found = true;
                    }
                }
                if (!found) diag.error(*cat_v, cat({what, ".category: expected music, ambience, sfx, ui or voice"}));
            }
            s.loop = f.flag("loop", false);
            s.gain = range_num(f, "gain", 1.0f, 0.0f, 16.0f, what);
            s.pitch_var = range_num(f, "pitch_var", 0.0f, 0.0f, 1.0f, what);
            s.positional = f.flag("positional", false);
            s.radius = range_num(f, "radius", 15.0f, 0.0f, 1.0e4f, what);
            s.length_s = range_num(f, "length", 0.0f, 0.0f, 1.0e5f, what);
            f.finish();
            if (diag.errors().size() == before) out.push_back(std::move(s));
        }
    }
    sort_by_id(out);
    finish_diag(diag, errors);
    return diag.ok();
}

// ---------------------------------------------------------------- game.json

bool parse_hour_light_json(const json::Value& v, json::Diag& diag, std::string_view what, HourParams& p) {
    const std::size_t before = diag.errors().size();
    const std::string w(what);
    json::Fields f(v, diag, w);
    if (!f.valid()) return false;
    if (const json::Value* bands = f.opt("bands")) {
        if (!bands->is_array() || bands->size() != static_cast<std::size_t>(hour_band_count)) {
            diag.error(*bands, cat({w, ".bands: expected exactly 7 bands (night, predawn, dawn, day, sunset, blue, evening)"}));
        } else {
            constexpr std::string_view ids[] = {"night", "predawn", "dawn", "day", "sunset", "blue", "evening"};
            HourParams np = p;
            const std::size_t band_errors = diag.errors().size();
            for (std::size_t i = 0; i < bands->size(); ++i) {
                const std::string bw = path_index(w + ".bands", i);
                json::Fields bf(bands->at(i), diag, bw);
                if (!bf.valid()) continue;
                HourBandSpec& b = np.bands[i];
                const std::string id = bf.req_str("id");
                if (bf.has("id") && id != ids[i]) {
                    diag.error(*bf.opt("id"), cat({bw, ".id: expected \"", ids[i], "\" (the seven bands are listed in order)"}));
                }
                b.id = std::string(ids[i]);
                b.from = range_num(bf, "from", b.from, 0.0f, 24.0f, bw);
                b.to = range_num(bf, "to", b.to, 0.0f, 24.0f, bw);
                bf.req("from");
                bf.req("to");
                if (const json::Value* c = bf.req("color")) read_color(*c, diag, bw + ".color", true, b.color);
                b.drift = static_cast<MoteDrift>(
                    bf.choice("drift", {"hang", "settle", "rise", "shimmer", "sideways", "spiral", "sink"}, static_cast<std::int32_t>(b.drift)));
                b.voice = sound_id(bf, "voice", b.voice, bw);
                bf.finish();
            }
            if (diag.errors().size() == band_errors) {
                std::string problem;
                if (!hour_bands_tile_circle(np, problem)) {
                    diag.error(*bands, cat({w, ".bands: the bands must tile the 24 h circle exactly once: ", problem}));
                } else {
                    for (std::int32_t i = 0; i < hour_band_count; ++i) p.bands[i] = np.bands[i];
                }
            }
        }
    }
    p.quiet_h = range_num(f, "quiet_h", p.quiet_h, 0.0f, 2.0f, w);
    p.exit_margin = range_num(f, "exit_margin", p.exit_margin, 0.0f, 5.0f, w);
    p.switch_margin = range_num(f, "switch_margin", p.switch_margin, 0.0f, 5.0f, w);
    p.actor_dwell_s = range_num(f, "actor_dwell_s", p.actor_dwell_s, 0.0f, 10.0f, w);
    p.here_smooth_s = range_num(f, "here_smooth_s", p.here_smooth_s, 0.0f, 10.0f, w);
    if (const json::Value* h = f.opt("hand_flame_point")) {
        float hp[2] = {p.hand_forward, p.hand_up};
        if (json::read_floats(*h, hp, 2, &diag)) {
            if (!finite_in(hp[0], -2.0f, 2.0f) || !finite_in(hp[1], 0.0f, 3.0f)) {
                diag.error(*h, cat({w, ".hand_flame_point: expected [forward in -2..2, up in 0..3]"}));
            } else {
                p.hand_forward = hp[0];
                p.hand_up = hp[1];
            }
        }
    }
    p.hand_reach = range_num(f, "hand_reach", p.hand_reach, 0.0f, 20.0f, w);
    p.prop_reach = range_num(f, "prop_reach", p.prop_reach, 0.0f, 50.0f, w);
    if (const json::Value* lk = f.opt("lokum")) {
        const std::string lw = w + ".lokum";
        json::Fields lf(*lk, diag, lw);
        if (lf.valid()) {
            HourLokumParams& l = p.lokum;
            l.walk_reach = range_num(lf, "walk_reach", l.walk_reach, 0.0f, 20.0f, lw);
            l.settled_reach = range_num(lf, "settled_reach", l.settled_reach, 0.0f, 20.0f, lw);
            l.walk_y = range_num(lf, "walk_y", l.walk_y, 0.0f, 5.0f, lw);
            l.settled_y = range_num(lf, "settled_y", l.settled_y, 0.0f, 5.0f, lw);
            l.bloom_s = range_num(lf, "bloom_s", l.bloom_s, 0.0f, 10.0f, lw);
            l.shrink_s = range_num(lf, "shrink_s", l.shrink_s, 0.0f, 10.0f, lw);
            l.kindle_range = range_num(lf, "kindle_range", l.kindle_range, 0.0f, 20.0f, lw);
            lf.finish();
        }
    }
    if (const json::Value* lt = f.opt("light")) {
        const std::string lw = w + ".light";
        json::Fields lf(*lt, diag, lw);
        if (lf.valid()) {
            HourLightParams& l = p.light;
            l.blend = range_num(lf, "blend", l.blend, 0.0f, 1.0f, lw);
            l.max_shadowed = range_int(lf, "max_shadowed", l.max_shadowed, 0, 64, lw);
            if (const json::Value* c = lf.opt("candle_warm")) read_color(*c, diag, lw + ".candle_warm", true, l.candle_warm);
            l.lokum_cd = range_num(lf, "lokum_cd", l.lokum_cd, 0.0f, 1.0e5f, lw);
            l.taper_cd = range_num(lf, "taper_cd", l.taper_cd, 0.0f, 1.0e5f, lw);
            l.lamp_cd = range_num(lf, "lamp_cd", l.lamp_cd, 0.0f, 1.0e5f, lw);
            l.attenuation = range_num(lf, "attenuation", l.attenuation, 0.0f, 100.0f, lw);
            lf.finish();
        }
    }
    if (const json::Value* mt = f.opt("motes")) {
        const std::string mw = w + ".motes";
        json::Fields mf(*mt, diag, mw);
        if (mf.valid()) {
            HourMoteParams& m = p.motes;
            m.per_m = range_num(mf, "per_m", m.per_m, 0.0f, 1000.0f, mw);
            m.min_count = range_int(mf, "min", m.min_count, 0, 256, mw);
            m.max_count = range_int(mf, "max", m.max_count, 0, 256, mw);
            m.max_total = range_int(mf, "max_total", m.max_total, 0, 256, mw);
            if (m.min_count > m.max_count) diag.error(*mt, cat({mw, ": min must not exceed max"}));
            m.size_night = range_num(mf, "size_night", m.size_night, 0.0f, 5.0f, mw);
            m.size_day = range_num(mf, "size_day", m.size_day, 0.0f, 5.0f, mw);
            if (const json::Value* dl = mf.opt("day_lux")) {
                float d[2] = {m.day_lux_lo, m.day_lux_hi};
                if (json::read_floats(*dl, d, 2, &diag)) {
                    if (!(is_finite(d[0]) && is_finite(d[1]) && d[0] < d[1])) {
                        diag.error(*dl, cat({mw, ".day_lux: expected [lo, hi] with lo < hi"}));
                    } else {
                        m.day_lux_lo = d[0];
                        m.day_lux_hi = d[1];
                    }
                }
            }
            m.faint = range_num(mf, "faint", m.faint, 0.0f, 1.0f, mw);
            m.intensity_night = range_num(mf, "intensity_night", m.intensity_night, 0.0f, 1.0e4f, mw);
            m.intensity_day = range_num(mf, "intensity_day", m.intensity_day, 0.0f, 1.0e4f, mw);
            mf.finish();
        }
    }
    if (const json::Value* sd = f.opt("sounds")) {
        const std::string sw = w + ".sounds";
        json::Fields sf(*sd, diag, sw);
        if (sf.valid()) {
            HourSounds& s = p.sounds;
            s.knee = sound_id(sf, "knee", s.knee, sw);
            s.match = sound_id(sf, "match", s.match, sw);
            s.catch_wick = sound_id(sf, "catch", s.catch_wick, sw);
            s.shimmer = sound_id(sf, "shimmer", s.shimmer, sw);
            s.settle = sound_id(sf, "settle", s.settle, sw);
            s.taper_catch = sound_id(sf, "taper_catch", s.taper_catch, sw);
            s.lamp_catch = sound_id(sf, "lamp_catch", s.lamp_catch, sw);
            s.refusal = sound_id(sf, "refusal", s.refusal, sw);
            s.snuff = sound_id(sf, "snuff", s.snuff, sw);
            sf.finish();
        }
    }
    if (const json::Value* bd = f.opt("budget")) {
        const std::string bw = w + ".budget";
        json::Fields bf(*bd, diag, bw);
        if (bf.valid()) {
            p.max_lit_flames = range_int(bf, "lit_flames", p.max_lit_flames, 1, 4096, bw);
            p.max_anchors = range_int(bf, "anchors", p.max_anchors, 1, 100000, bw);
            p.max_rooms = range_int(bf, "rooms", p.max_rooms, 0, 1024, bw);
            bf.finish();
        }
    }
    f.finish();
    return diag.errors().size() == before;
}

namespace {

void parse_outfit(const json::Value& v, json::Diag& diag, const std::string& what,
                  std::vector<std::pair<std::string, std::string>>& out) {
    if (!v.is_object()) {
        diag.error(v, cat({what, ": expected an object {part_set: variant}"}));
        return;
    }
    for (std::size_t i = 0; i < v.size(); ++i) {
        const json::Member& m = v.member(i);
        if (!is_valid_id(m.key) || !m.value.is_string() || !is_valid_id(m.value.as_string())) {
            diag.error(m.value, cat({what, ": part sets and variants are ids ([a-z0-9_]+)"}));
            continue;
        }
        out.emplace_back(m.key, std::string(m.value.as_string()));
    }
}

void parse_puppet_info(const json::Value& v, json::Diag& diag, const std::string& what, PuppetInfo& out) {
    json::Fields f(v, diag, what);
    if (!f.valid()) return;
    out.rig = f.id("rig", true);
    if (const json::Value* o = f.opt("outfit")) parse_outfit(*o, diag, what + ".outfit", out.outfit);
    f.finish();
}

}  // namespace

bool parse_game_json(std::string_view file_name, std::string_view text, GameInfo& out, std::vector<std::string>& errors) {
    out = GameInfo{};
    json::Value root;
    if (!parse_root(file_name, text, root, errors)) return false;
    json::Diag diag{std::string(file_name)};
    json::Fields f(root, diag, "game.json");
    check_format(f);
    out.first = f.id("first", true);
    out.finale = f.id("finale", false);
    if (const json::Value* p = f.req("player")) parse_puppet_info(*p, diag, "player", out.player);
    if (const json::Value* c = f.req("companion")) parse_puppet_info(*c, diag, "companion", out.companion);
    if (const json::Value* hl = f.opt("hour_light")) parse_hour_light_json(*hl, diag, "hour_light", out.hour_light);
    if (const json::Value* lenses = f.req("lenses")) {
        if (!lenses->is_array()) {
            diag.error(*lenses, "lenses: expected an array");
        } else {
            for (std::size_t i = 0; i < lenses->size(); ++i) {
                const std::string w = path_index("lenses", i);
                json::Fields lf(lenses->at(i), diag, w);
                if (!lf.valid()) continue;
                LensInfo l;
                l.id = lf.id("id", true);
                const json::Value* h = lf.req("hour");
                if (h != nullptr) {
                    if (!h->is_number() || !finite_in(h->as_float(0.0f), 0.0f, 24.0f) || h->as_float(0.0f) >= 24.0f) {
                        diag.error(*h, cat({w, ".hour: expected an hour in [0, 24)"}));
                    } else {
                        l.hour = h->as_float(0.0f);
                    }
                }
                if (const json::Value* c = lf.opt("color")) {
                    read_color(*c, diag, w + ".color", false, l.color);
                } else {
                    // Default: the band colour of its hour (sRGB for the UI).
                    l.color = linear_to_srgb(hour_band_color(out.hour_light, hour_band(out.hour_light, l.hour)));
                }
                l.note = sound_id(lf, "note", "", w);
                if (const json::Value* n = lf.opt("name")) {
                    if (!n->is_string() || !is_valid_id(n->as_string())) {
                        diag.error(*n, cat({w, ".name: expected a loc key id"}));
                    } else {
                        l.name_key = std::string(n->as_string());
                    }
                }
                lf.finish();
                for (const LensInfo& o : out.lenses) {
                    if (!l.id.empty() && o.id == l.id) diag.error(lenses->at(i), cat({w, ".id: duplicate lens id \"", l.id, "\""}));
                }
                if (!l.id.empty()) out.lenses.push_back(std::move(l));
            }
        }
    }
    if (const json::Value* chapters = f.req("chapters")) {
        if (!chapters->is_array()) {
            diag.error(*chapters, "chapters: expected an array");
        } else {
            for (std::size_t i = 0; i < chapters->size(); ++i) {
                const std::string w = path_index("chapters", i);
                json::Fields cf(chapters->at(i), diag, w);
                if (!cf.valid()) continue;
                ChapterEntry c;
                c.id = cf.id("id", true);
                c.numeral = cf.req_str("numeral");
                float m[2] = {0.0f, 0.0f};
                if (cf.floats("map", m, 2, false)) c.map_pos = Vec2{m[0], m[1]};
                c.lens = cf.str("lens", "");
                c.playable = cf.flag("playable", true);
                cf.finish();
                if (!c.lens.empty()) {
                    bool known = false;
                    for (const LensInfo& l : out.lenses) known = known || l.id == c.lens;
                    if (!known) diag.error(chapters->at(i), cat({w, ".lens: unknown lens \"", c.lens, "\" (not in lenses)"}));
                }
                for (const ChapterEntry& o : out.chapters) {
                    if (!c.id.empty() && o.id == c.id) diag.error(chapters->at(i), cat({w, ".id: duplicate chapter id \"", c.id, "\""}));
                }
                if (!c.id.empty()) out.chapters.push_back(std::move(c));
            }
        }
    }
    f.finish();
    if (!out.first.empty()) {
        bool known = false;
        for (const ChapterEntry& c : out.chapters) known = known || c.id == out.first;
        if (!known) diag.error(root, cat({"first: unknown chapter \"", out.first, "\""}));
    }
    finish_diag(diag, errors);
    return diag.ok();
}

// ---------------------------------------------------------------- Catalog

bool Catalog::load(const FileLoader& loader, std::vector<std::string>& errors, std::vector<std::string>& warnings) {
    const std::size_t errors_before = errors.size();
    assets_.clear();
    sounds_.clear();
    presets_.clear();
    game_ = GameInfo{};
    std::string text;
    if (!loader) {
        errors.push_back("catalog: no file loader");
        return false;
    }
    if (loader("assets.json", text)) {
        parse_assets_json("assets.json", text, assets_, errors);
    } else {
        warnings.push_back("assets.json: missing (every asset id is a placeholder box)");
    }
    if (loader("audio.json", text)) {
        parse_audio_json("audio.json", text, sounds_, errors);
    } else {
        warnings.push_back("audio.json: missing (every sound is silent)");
    }
    if (loader("game.json", text)) {
        parse_game_json("game.json", text, game_, errors);
    } else {
        errors.push_back("game.json: missing (chapter order, lenses and the hour-light tuning live there)");
    }
    if (loader("sky_presets.json", text)) {
        parse_sky_presets("sky_presets.json", text, presets_, errors);
    } else {
        warnings.push_back("sky_presets.json: missing (the built-in moods are used)");
    }
    add_builtin_sky_presets(presets_);
    // Lens colours equal their band's (DATA_FORMATS 3.1); a mismatch is reported here as a
    // warning and by validate_catalog as an error.
    for (const LensInfo& l : game_.lenses) {
        const Color band = linear_to_srgb(hour_band_color(game_.hour_light, hour_band(game_.hour_light, l.hour)));
        if (std::fabs(band.r - l.color.r) > 0.01f || std::fabs(band.g - l.color.g) > 0.01f ||
            std::fabs(band.b - l.color.b) > 0.01f) {
            warnings.push_back(cat({"game.json: lens \"", l.id, "\" colour differs from the colour of its band (",
                                    game_.hour_light.bands[hour_band(game_.hour_light, l.hour)].id, ")"}));
        }
    }
    return errors.size() == errors_before;
}

const AssetInfo* Catalog::asset(std::string_view id) const { return find_by_id(assets_, id); }
const SoundInfo* Catalog::sound(std::string_view id) const { return find_by_id(sounds_, id); }
const MoodPreset* Catalog::preset(std::string_view id) const {
    for (const MoodPreset& p : presets_) {
        if (p.id == id) return &p;
    }
    return nullptr;
}
const LensInfo* Catalog::lens(std::string_view id) const {
    for (const LensInfo& l : game_.lenses) {
        if (l.id == id) return &l;
    }
    return nullptr;
}
const ChapterEntry* Catalog::chapter(std::string_view id) const {
    for (const ChapterEntry& c : game_.chapters) {
        if (c.id == id) return &c;
    }
    return nullptr;
}
void Catalog::add_asset(AssetInfo a) {
    for (AssetInfo& e : assets_) {
        if (e.id == a.id) {
            e = std::move(a);
            return;
        }
    }
    assets_.push_back(std::move(a));
    sort_by_id(assets_);
}
void Catalog::add_sound(SoundInfo s) {
    for (SoundInfo& e : sounds_) {
        if (e.id == s.id) {
            e = std::move(s);
            return;
        }
    }
    sounds_.push_back(std::move(s));
    sort_by_id(sounds_);
}
void Catalog::add_preset(MoodPreset p) { presets_.push_back(std::move(p)); }
void Catalog::set_game(GameInfo g) { game_ = std::move(g); }

}  // namespace st
