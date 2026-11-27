// st_save.cpp - Owner: M4. The save file (settings, progress, checkpoint snapshot), tolerant reading.
#include "st_save.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

namespace {

constexpr double max_serial = 9.0e15;  // below 2^53: exact in a JSON double

bool finite_d(double v) { return v == v && v < 1.0e300 && v > -1.0e300; }

void warn(std::vector<std::string>& errors, std::string_view path, std::string_view what) {
    errors.push_back(cat({"save: ", path, ": ", what}));
}

// Reads an optional number; reports and keeps the default when it has the wrong type.
bool read_num(const json::Value& obj, std::string_view key, std::string_view path, double& out, std::vector<std::string>& errors) {
    const json::Value* v = obj.find(key);
    if (v == nullptr) return false;
    if (!v->is_number() || !finite_d(v->as_double(0.0))) {
        warn(errors, cat({path, ".", key}), "not a number, default kept");
        return false;
    }
    out = v->as_double(0.0);
    return true;
}

bool read_bool(const json::Value& obj, std::string_view key, std::string_view path, bool& out, std::vector<std::string>& errors) {
    const json::Value* v = obj.find(key);
    if (v == nullptr) return false;
    if (!v->is_bool()) {
        warn(errors, cat({path, ".", key}), "not true / false, default kept");
        return false;
    }
    out = v->as_bool(out);
    return true;
}

bool read_str(const json::Value& obj, std::string_view key, std::string_view path, std::string& out, std::vector<std::string>& errors) {
    const json::Value* v = obj.find(key);
    if (v == nullptr) return false;
    if (!v->is_string()) {
        warn(errors, cat({path, ".", key}), "not a string, default kept");
        return false;
    }
    out.assign(v->as_string());
    return true;
}

// An array of ids; non-strings and invalid ids are skipped (reported), duplicates dropped.
void read_ids(const json::Value& obj, std::string_view key, std::string_view path, std::vector<std::string>& out,
              std::vector<std::string>& errors) {
    out.clear();
    const json::Value* v = obj.find(key);
    if (v == nullptr) return;
    if (!v->is_array()) {
        warn(errors, cat({path, ".", key}), "not a list, ignored");
        return;
    }
    for (std::size_t i = 0; i < v->size(); ++i) {
        const json::Value& e = v->at(i);
        if (!e.is_string() || !is_valid_id(e.as_string())) {
            warn(errors, cat({path, ".", key, "[", fmt_int(static_cast<std::int64_t>(i)), "]"}), "not an id, skipped");
            continue;
        }
        bool dup = false;
        for (const std::string& s : out) {
            if (s == e.as_string()) {
                dup = true;
                break;
            }
        }
        if (!dup) out.emplace_back(e.as_string());
    }
}

json::Value ids_to_json(const std::vector<std::string>& ids) {
    json::Value a = json::Value::array();
    for (const std::string& s : ids) a.push(json::Value::string(s));
    return a;
}

float clamp_volume(float v) { return is_finite(v) ? clamp01(v) : 1.0f; }

bool valid_language(std::string_view l) { return l == "tr" || l == "en"; }

// A damaged file may still hold an intact "settings" object (the writer puts it first): find
// it by brace matching (strings and escapes respected) and read it alone.
void salvage_settings(std::string_view text, Settings& out, std::vector<std::string>& errors) {
    const std::size_t key = text.find("\"settings\"");
    if (key == std::string_view::npos) return;
    const std::size_t open = text.find('{', key);
    if (open == std::string_view::npos) return;
    std::int32_t depth = 0;
    bool in_string = false;
    for (std::size_t i = open; i < text.size(); ++i) {
        const char c = text[i];
        if (in_string) {
            if (c == '\\') {
                ++i;
            } else if (c == '"') {
                in_string = false;
            }
            continue;
        }
        if (c == '"') {
            in_string = true;
        } else if (c == '{') {
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0) {
                json::Value v;
                json::ParseError perr;
                if (json::parse(text.substr(open, i - open + 1), v, perr) && v.is_object()) {
                    std::vector<std::string> ignored;
                    settings_from_json(v, out, ignored);
                    errors.push_back("save: the settings were recovered from the damaged file");
                }
                return;
            }
        }
    }
}

}  // namespace

// ---------------------------------------------------------------- settings

bool sanitize_settings(Settings& s) {
    bool changed = false;
    if (!valid_language(s.language)) {
        s.language = "tr";
        changed = true;
    }
    if (!valid_language(s.voice_language)) {
        s.voice_language = "tr";
        changed = true;
    }
    const std::int32_t q = clamp_of(s.quality, 1, 4);
    if (q != s.quality) {
        s.quality = q;
        changed = true;
    }
    float* vols[] = {&s.volume_master, &s.volume_music, &s.volume_sfx, &s.volume_ambience, &s.volume_voice};
    for (float* v : vols) {
        const float c = clamp_volume(*v);
        if (!(c == *v)) {
            *v = c;
            changed = true;
        }
    }
    return changed;
}

json::Value settings_to_json(const Settings& in) {
    Settings s = in;
    sanitize_settings(s);
    json::Value o = json::Value::object();
    o.set("language", json::Value::string(s.language));
    o.set("voice_language", json::Value::string(s.voice_language));
    o.set("subtitles", json::Value::boolean(s.subtitles));
    o.set("quality", json::Value::number(static_cast<double>(s.quality)));
    json::Value vol = json::Value::object();
    vol.set("master", json::Value::number(static_cast<double>(s.volume_master)));
    vol.set("music", json::Value::number(static_cast<double>(s.volume_music)));
    vol.set("sfx", json::Value::number(static_cast<double>(s.volume_sfx)));
    vol.set("ambience", json::Value::number(static_cast<double>(s.volume_ambience)));
    vol.set("voice", json::Value::number(static_cast<double>(s.volume_voice)));
    o.set("volume", std::move(vol));
    o.set("on_twos", json::Value::boolean(s.on_twos));
    return o;
}

void settings_from_json(const json::Value& v, Settings& out, std::vector<std::string>& errors) {
    if (!v.is_object()) {
        warn(errors, "settings", "not an object, defaults used");
        return;
    }
    std::string lang = out.language;
    if (read_str(v, "language", "settings", lang, errors)) {
        if (valid_language(lang)) {
            out.language = lang;
        } else {
            warn(errors, "settings.language", "unknown language, kept the default");
        }
    }
    std::string voice = out.voice_language;
    if (read_str(v, "voice_language", "settings", voice, errors)) {
        if (valid_language(voice)) {
            out.voice_language = voice;
        } else {
            warn(errors, "settings.voice_language", "unknown language, kept the default");
        }
    }
    read_bool(v, "subtitles", "settings", out.subtitles, errors);
    double q = 0.0;
    if (read_num(v, "quality", "settings", q, errors)) {
        out.quality = static_cast<std::int32_t>(clamp_of(std::floor(q + 0.5), 1.0, 4.0));
    }
    if (const json::Value* vol = v.find("volume")) {
        if (!vol->is_object()) {
            warn(errors, "settings.volume", "not an object, defaults kept");
        } else {
            struct Slot {
                const char* key;
                float* value;
            };
            const Slot slots[] = {{"master", &out.volume_master},
                                  {"music", &out.volume_music},
                                  {"sfx", &out.volume_sfx},
                                  {"ambience", &out.volume_ambience},
                                  {"voice", &out.volume_voice}};
            for (const Slot& slot : slots) {
                double x = 0.0;
                if (read_num(*vol, slot.key, "settings.volume", x, errors)) {
                    *slot.value = clamp01(static_cast<float>(clamp_of(x, -1.0, 2.0)));
                }
            }
        }
    }
    read_bool(v, "on_twos", "settings", out.on_twos, errors);
    sanitize_settings(out);
}

// ---------------------------------------------------------------- flames and snapshot

json::Value save_flame_to_json(const SaveFlame& f) {
    if (!f.lit) return json::Value::null_value();
    json::Value o = json::Value::object();
    const float h = is_finite(f.hour) ? wrap(f.hour, 24.0f) : 0.0f;
    o.set("hour", json::Value::number(static_cast<double>(h)));
    o.set("serial", json::Value::number(static_cast<double>(f.serial)));
    if (is_finite(f.reach) && f.reach >= 0.0f) o.set("reach", json::Value::number(static_cast<double>(f.reach)));
    return o;
}

bool save_flame_from_json(const json::Value* v, float fallback_hour, SaveFlame& out) {
    out = SaveFlame{};
    if (v == nullptr || v->is_null()) return true;
    if (v->is_bool()) {
        if (v->as_bool(false)) {
            out.lit = true;
            out.hour = is_finite(fallback_hour) ? wrap(fallback_hour, 24.0f) : 0.0f;
        }
        return true;
    }
    if (!v->is_object()) return false;
    const json::Value* h = v->find("hour");
    if (h == nullptr || !h->is_number() || !finite_d(h->as_double(0.0))) return false;
    out.lit = true;
    out.hour = wrap(static_cast<float>(std::fmod(h->as_double(0.0), 24.0)), 24.0f);
    if (const json::Value* s = v->find("serial")) {
        const double d = s->as_double(0.0);
        if (s->is_number() && finite_d(d) && d >= 0.0) out.serial = static_cast<std::uint64_t>(std::floor(min_of(d, max_serial)));
    }
    if (const json::Value* r = v->find("reach")) {
        const double d = r->as_double(-1.0);
        if (r->is_number() && finite_d(d) && d >= 0.0 && d < 1000.0) out.reach = static_cast<float>(d);
    }
    return true;
}

json::Value snapshot_to_json(const ChapterSnapshot& s) {
    json::Value o = json::Value::object();
    o.set("t", json::Value::number(static_cast<double>(is_finite(s.t) ? s.t : 0.0f)));
    json::Value vars = json::Value::object();
    for (const auto& v : s.vars) vars.set(v.first, json::Value::number(static_cast<double>(is_finite(v.second) ? v.second : 0.0f)));
    o.set("vars", std::move(vars));
    json::Value fired = json::Value::object();
    for (const auto& v : s.fired) fired.set(v.first, json::Value::number(static_cast<double>(v.second)));
    o.set("fired", std::move(fired));
    json::Value used = json::Value::object();
    for (const auto& v : s.used) used.set(v.first, json::Value::number(static_cast<double>(v.second)));
    o.set("used", std::move(used));
    o.set("scripts_done", ids_to_json(s.scripts_done));

    json::Value lale = json::Value::object();
    if (!s.lale.seg.empty()) {
        lale.set("seg", json::Value::string(s.lale.seg));
        lale.set("s", json::Value::number(static_cast<double>(s.lale.s)));
    }
    lale.set("facing", json::Value::number(s.lale.facing < 0.0f ? -1.0 : 1.0));
    if (s.lale.has_pos) {
        json::Value p = json::Value::array();
        p.push(json::Value::number(static_cast<double>(s.lale.pos.x)));
        p.push(json::Value::number(static_cast<double>(s.lale.pos.y)));
        p.push(json::Value::number(static_cast<double>(s.lale.pos.z)));
        lale.set("pos", std::move(p));
    }
    lale.set("holding", json::Value::string(s.lale.holding));
    o.set("lale", std::move(lale));

    json::Value lokum = json::Value::object();
    lokum.set("mode", json::Value::string(s.lokum.mode));
    if (!s.lokum.seg.empty()) {
        lokum.set("seg", json::Value::string(s.lokum.seg));
        lokum.set("s", json::Value::number(static_cast<double>(s.lokum.s)));
    }
    if (!s.lokum.spot.empty()) lokum.set("spot", json::Value::string(s.lokum.spot));
    lokum.set("flame", save_flame_to_json(s.lokum.flame));
    o.set("lokum", std::move(lokum));

    json::Value flames = json::Value::object();
    for (const auto& f : s.flames) flames.set(f.first, save_flame_to_json(f.second));
    o.set("flames", std::move(flames));

    json::Value items = json::Value::object();
    for (const SaveItem& it : s.items) {
        json::Value e = json::Value::object();
        e.set("where", json::Value::string(it.where));
        if (it.has_flame) e.set("flame", save_flame_to_json(it.flame));
        items.set(it.id, std::move(e));
    }
    o.set("items", std::move(items));
    const std::pair<const char*, const std::vector<std::pair<std::string, std::string>>*> maps[] = {
        {"slots", &s.slots}, {"poses", &s.poses}};
    for (const auto& m : maps) {
        json::Value obj = json::Value::object();
        for (const auto& e : *m.second) obj.set(e.first, e.second.empty() ? json::Value::null_value() : json::Value::string(e.second));
        o.set(m.first, std::move(obj));
    }
    json::Value actors = json::Value::object();
    for (const auto& a : s.actors) {
        json::Value e = json::Value::object();
        e.set("mode", json::Value::string(a.second));
        actors.set(a.first, std::move(e));
    }
    o.set("actors", std::move(actors));
    return o;
}

namespace {

const json::Value* object_member(const json::Value& o, std::string_view key, std::vector<std::string>& warnings) {
    const json::Value* v = o.find(key);
    if (v == nullptr) return nullptr;
    if (!v->is_object()) {
        warn(warnings, cat({"snapshot.", key}), "not an object, ignored");
        return nullptr;
    }
    return v;
}

}  // namespace

bool snapshot_from_json(const json::Value& v, ChapterSnapshot& out, std::vector<std::string>& warnings) {
    out = ChapterSnapshot{};
    const std::size_t before = warnings.size();
    if (!v.is_object()) {
        if (!v.is_null()) warn(warnings, "snapshot", "not an object, ignored");
        return v.is_null();
    }
    double t = 0.0;
    if (read_num(v, "t", "snapshot", t, warnings)) out.t = static_cast<float>(clamp_of(t, -1.0e6, 1.0e6));
    const float hour_now = hour_of(out.t);

    if (const json::Value* vars = object_member(v, "vars", warnings)) {
        for (std::size_t i = 0; i < vars->size(); ++i) {
            const json::Member& m = vars->member(i);
            const double d = m.value.as_double(0.0);
            if (m.value.is_number() && finite_d(d)) {
                out.vars.emplace_back(m.key, static_cast<float>(clamp_of(d, -3.0e38, 3.0e38)));
            } else if (m.value.is_bool()) {
                out.vars.emplace_back(m.key, m.value.as_bool(false) ? 1.0f : 0.0f);
            } else {
                warn(warnings, cat({"snapshot.vars.", m.key}), "not a number, skipped");
            }
        }
    }
    const std::pair<const char*, std::vector<std::pair<std::string, std::int32_t>>*> counters[] = {{"fired", &out.fired},
                                                                                                   {"used", &out.used}};
    for (const auto& c : counters) {
        if (const json::Value* obj = object_member(v, c.first, warnings)) {
            for (std::size_t i = 0; i < obj->size(); ++i) {
                const json::Member& m = obj->member(i);
                const double d = m.value.as_double(-1.0);
                if (m.value.is_number() && finite_d(d) && d >= 0.0) {
                    c.second->emplace_back(m.key, static_cast<std::int32_t>(clamp_of(std::floor(d), 0.0, 1.0e9)));
                } else {
                    warn(warnings, cat({"snapshot.", c.first, ".", m.key}), "not a count, skipped");
                }
            }
        }
    }
    read_ids(v, "scripts_done", "snapshot", out.scripts_done, warnings);

    if (const json::Value* lale = object_member(v, "lale", warnings)) {
        read_str(*lale, "seg", "snapshot.lale", out.lale.seg, warnings);
        double d = 0.0;
        if (read_num(*lale, "s", "snapshot.lale", d, warnings)) out.lale.s = static_cast<float>(clamp_of(d, -1.0e6, 1.0e6));
        if (read_num(*lale, "facing", "snapshot.lale", d, warnings)) out.lale.facing = d < 0.0 ? -1.0f : 1.0f;
        read_str(*lale, "holding", "snapshot.lale", out.lale.holding, warnings);
        if (const json::Value* p = lale->find("pos")) {
            bool ok = p->is_array() && p->size() == 3;
            for (std::size_t i = 0; ok && i < 3; ++i) ok = p->at(i).is_number() && finite_d(p->at(i).as_double(0.0));
            if (ok) {
                out.lale.has_pos = true;
                out.lale.pos = {static_cast<float>(clamp_of(p->at(0).as_double(0.0), -1.0e6, 1.0e6)),
                                static_cast<float>(clamp_of(p->at(1).as_double(0.0), -1.0e6, 1.0e6)),
                                static_cast<float>(clamp_of(p->at(2).as_double(0.0), -1.0e6, 1.0e6))};
            } else {
                warn(warnings, "snapshot.lale.pos", "not [x, y, z], ignored");
            }
        }
    }
    if (const json::Value* lokum = object_member(v, "lokum", warnings)) {
        read_str(*lokum, "mode", "snapshot.lokum", out.lokum.mode, warnings);
        read_str(*lokum, "seg", "snapshot.lokum", out.lokum.seg, warnings);
        double d = 0.0;
        if (read_num(*lokum, "s", "snapshot.lokum", d, warnings)) out.lokum.s = static_cast<float>(clamp_of(d, -1.0e6, 1.0e6));
        read_str(*lokum, "spot", "snapshot.lokum", out.lokum.spot, warnings);
        if (!save_flame_from_json(lokum->find("flame"), hour_now, out.lokum.flame)) {
            warn(warnings, "snapshot.lokum.flame", "not a flame, read as out");
        }
    }
    if (const json::Value* flames = object_member(v, "flames", warnings)) {
        for (std::size_t i = 0; i < flames->size(); ++i) {
            const json::Member& m = flames->member(i);
            SaveFlame f;
            if (!save_flame_from_json(&m.value, hour_now, f)) warn(warnings, cat({"snapshot.flames.", m.key}), "not a flame, read as out");
            out.flames.emplace_back(m.key, f);
        }
    }
    if (const json::Value* items = object_member(v, "items", warnings)) {
        for (std::size_t i = 0; i < items->size(); ++i) {
            const json::Member& m = items->member(i);
            SaveItem it;
            it.id = m.key;
            if (m.value.is_string()) {
                it.where.assign(m.value.as_string());  // shorthand: "taper": "held"
            } else if (m.value.is_object()) {
                read_str(m.value, "where", cat({"snapshot.items.", m.key}), it.where, warnings);
                if (const json::Value* f = m.value.find("flame")) {
                    it.has_flame = true;
                    if (!save_flame_from_json(f, hour_now, it.flame)) {
                        warn(warnings, cat({"snapshot.items.", m.key, ".flame"}), "not a flame, read as out");
                    }
                }
            } else {
                warn(warnings, cat({"snapshot.items.", m.key}), "not an item state, skipped");
                continue;
            }
            out.items.push_back(std::move(it));
        }
    }
    const std::pair<const char*, std::vector<std::pair<std::string, std::string>>*> maps[] = {{"slots", &out.slots},
                                                                                             {"poses", &out.poses}};
    for (const auto& mp : maps) {
        if (const json::Value* obj = object_member(v, mp.first, warnings)) {
            for (std::size_t i = 0; i < obj->size(); ++i) {
                const json::Member& m = obj->member(i);
                if (m.value.is_string()) {
                    mp.second->emplace_back(m.key, std::string(m.value.as_string()));
                } else if (m.value.is_null()) {
                    mp.second->emplace_back(m.key, std::string());
                } else {
                    warn(warnings, cat({"snapshot.", mp.first, ".", m.key}), "not an id, skipped");
                }
            }
        }
    }
    if (const json::Value* actors = object_member(v, "actors", warnings)) {
        for (std::size_t i = 0; i < actors->size(); ++i) {
            const json::Member& m = actors->member(i);
            std::string mode;
            if (m.value.is_object()) {
                read_str(m.value, "mode", cat({"snapshot.actors.", m.key}), mode, warnings);
            } else if (m.value.is_string()) {
                mode.assign(m.value.as_string());
            } else {
                warn(warnings, cat({"snapshot.actors.", m.key}), "not an actor state, skipped");
                continue;
            }
            out.actors.emplace_back(m.key, std::move(mode));
        }
    }
    return warnings.size() == before;
}

// ---------------------------------------------------------------- the file

std::string save_to_text(const SaveData& s) {
    json::Value root = json::Value::object();
    root.set("format", json::Value::number(static_cast<double>(save_format)));
    root.set("settings", settings_to_json(s.settings));
    root.set("language_chosen", json::Value::boolean(s.language_chosen));
    json::Value progress = json::Value::object();
    progress.set("completed", ids_to_json(s.completed));
    progress.set("lenses", ids_to_json(s.lenses));
    progress.set("postcards", ids_to_json(s.postcards));
    progress.set("sketches", ids_to_json(s.sketches));
    progress.set("crossed", ids_to_json(s.crossed));
    root.set("progress", std::move(progress));
    json::Value current = json::Value::object();
    current.set("chapter", json::Value::string(s.chapter));
    current.set("checkpoint", json::Value::string(s.checkpoint));
    current.set("snapshot", s.snapshot);
    root.set("current", std::move(current));
    std::string out = json::write(root);
    out.push_back('\n');
    return out;
}

bool save_from_text(std::string_view text, SaveData& out, std::vector<std::string>& errors) {
    out = SaveData{};
    if (trim(text).empty()) return false;  // no save yet: a fresh game
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        errors.push_back(cat({"save: damaged (", perr.format("SunturnSave.json"), "); a fresh save replaces it"}));
        salvage_settings(text, out.settings, errors);
        return false;
    }
    if (!root.is_object()) {
        errors.push_back("save: not a JSON object; a fresh save replaces it");
        return false;
    }
    double fmt = 0.0;
    const json::Value* fv = root.find("format");
    if (fv == nullptr || !fv->is_number() || !finite_d(fv->as_double(0.0))) {
        errors.push_back("save: \"format\" missing, read as format 1");
        fmt = 1.0;
    } else {
        fmt = fv->as_double(0.0);
    }
    if (const json::Value* sv = root.find("settings")) settings_from_json(*sv, out.settings, errors);
    if (fmt > static_cast<double>(save_format) || fmt < 1.0) {
        errors.push_back(cat({"save: format ", fmt_num(fmt, 3), " is not one this build reads; settings kept, progress fresh"}));
        return false;
    }
    read_bool(root, "language_chosen", "save", out.language_chosen, errors);
    if (const json::Value* p = root.find("progress")) {
        if (!p->is_object()) {
            warn(errors, "progress", "not an object, fresh progress");
        } else {
            read_ids(*p, "completed", "progress", out.completed, errors);
            read_ids(*p, "lenses", "progress", out.lenses, errors);
            read_ids(*p, "postcards", "progress", out.postcards, errors);
            read_ids(*p, "sketches", "progress", out.sketches, errors);
            read_ids(*p, "crossed", "progress", out.crossed, errors);
        }
    }
    if (const json::Value* c = root.find("current")) {
        if (!c->is_object()) {
            warn(errors, "current", "not an object, no checkpoint");
        } else {
            std::string chapter;
            if (read_str(*c, "chapter", "current", chapter, errors)) {
                if (chapter.empty() || is_valid_id(chapter)) {
                    out.chapter = chapter;
                } else {
                    warn(errors, "current.chapter", "not an id, no checkpoint");
                }
            }
            if (!out.chapter.empty()) {
                std::string cp;
                if (read_str(*c, "checkpoint", "current", cp, errors) && (cp.empty() || is_valid_id(cp))) out.checkpoint = cp;
                if (const json::Value* snap = c->find("snapshot")) {
                    if (snap->is_object() || snap->is_null()) {
                        out.snapshot = *snap;
                    } else {
                        warn(errors, "current.snapshot", "not an object, the chapter restarts");
                    }
                }
            }
        }
    }
    return true;
}

}  // namespace st
