// st_gear.cpp - the wallet, the forge, the charms and the progress kept between sittings (see st_gear.h).
// gear_defaults() is generated from the same table as Content/Sunturn/Data/gear.json (every number and word; a native
// test proves them equal). Builder 3 of the gameplay rework (docs/handoff/reports/gameplay__PROGRESS.md).
#include "st_gear.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_combat_types.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace gear_detail {

constexpr std::int32_t wallet_most = 999999999;   // a wallet never counts past this (a broken file, a long play)
constexpr std::int32_t price_cores_most = 99;
constexpr std::size_t id_most = 256;              // checkpoint and niche ids kept from a save (longer: dropped)
constexpr std::size_t niches_most = 64;           // niches kept per chapter
constexpr std::string_view middle_dot = " \xC2\xB7 ";

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

Bilingual bi(std::string_view tr, std::string_view en) {
    Bilingual b;
    b.tr = std::string(tr);
    b.en = std::string(en);
    return b;
}

Price price(std::int32_t sparks, std::int32_t cores) {
    Price p;
    p.sparks = sparks;
    p.cores = cores;
    return p;
}

StaffLevel staff_level(float damage, float reach, std::string_view flame, std::int32_t sparks, std::int32_t cores) {
    StaffLevel l;
    l.damage = damage;
    l.reach = reach;
    l.flame = std::string(flame);
    l.price = price(sparks, cores);
    return l;
}

VesselLevel vessel_level(std::int32_t flames, std::int32_t focus_steps, std::int32_t sparks, std::int32_t cores) {
    VesselLevel l;
    l.flames = flames;
    l.focus_steps = focus_steps;
    l.price = price(sparks, cores);
    return l;
}

ShellLevel shell_level(float damage, float poise, std::int32_t cooldown_steps, std::int32_t shield_steps, std::int32_t sparks,
                       std::int32_t cores) {
    ShellLevel l;
    l.damage = damage;
    l.poise = poise;
    l.cooldown_steps = cooldown_steps;
    l.shield_steps = shield_steps;
    l.price = price(sparks, cores);
    return l;
}

std::int32_t clamp_level(std::int32_t level, std::int32_t levels) { return clamp_of(level, 1, levels); }

bool line_valid(UpgradeLine l) { return static_cast<std::size_t>(l) < upgrade_line_count; }
bool charm_valid(CharmId c) { return static_cast<std::size_t>(c) < charm_count; }
bool chapter_valid(std::int32_t chapter) { return chapter >= 1 && chapter <= combat_chapters; }

// Her level of a line now (clamped: a hand-edited Gear never indexes past the table).
std::int32_t level_of(const Gear& g, UpgradeLine l) {
    const std::size_t i = static_cast<std::size_t>(l);
    if (i >= g.levels.size()) return 1;
    return clamp_level(g.levels[i], gear_line_levels(l));
}

// The price of reaching `level` (2 .. levels) of a line.
Price price_of(const GearTuning& t, UpgradeLine l, std::int32_t level) {
    const std::size_t i = idx(clamp_level(level, gear_line_levels(l)) - 1);
    switch (l) {
        case UpgradeLine::Staff: return t.staff[i].price;
        case UpgradeLine::Vessel: return t.vessel[i].price;
        case UpgradeLine::Shell: return t.shell[i].price;
        case UpgradeLine::Count: break;
    }
    return Price{};
}

std::int32_t add_capped(std::int32_t a, std::int64_t b) {
    const std::int64_t s = static_cast<std::int64_t>(max_of(0, a)) + max_of(static_cast<std::int64_t>(0), b);
    return static_cast<std::int32_t>(min_of(s, static_cast<std::int64_t>(wallet_most)));
}

GearRefusal price_refusal(const Wallet& w, std::int32_t sparks, std::int32_t cores) {
    const bool short_sparks = w.sparks < sparks;
    const bool short_cores = w.cores < cores;
    if (short_sparks && short_cores) return GearRefusal::NeedBoth;
    if (short_cores) return GearRefusal::NeedCores;
    if (short_sparks) return GearRefusal::NeedSparks;
    return GearRefusal::None;
}

std::int32_t worn_count(const Gear& g, const GearTuning& t) {
    std::int32_t n = 0;
    const std::int32_t slots = clamp_of(t.charm_slots, 0, combat_max_slots);
    for (std::int32_t s = 0; s < slots; ++s) {
        if (g.worn[idx(s)] >= 0) ++n;
    }
    return n;
}

// ---- the page's words ----

// One value of a pattern: a number (written per language) or a word (the same in both).
struct Fill {
    std::string_view key;
    double number = 0.0;
    std::int32_t decimals = 0;
    std::string word;
};

Fill num(std::string_view key, double v, std::int32_t decimals = 0) {
    Fill f;
    f.key = key;
    f.number = v;
    f.decimals = decimals;
    return f;
}

Fill word(std::string_view key, std::string w) {
    Fill f;
    f.key = key;
    f.word = std::move(w);
    return f;
}

std::string fill_one(std::string_view pattern, const std::vector<Fill>& values, bool turkish) {
    std::vector<std::pair<std::string_view, std::string>> v;
    v.reserve(values.size());
    for (const Fill& f : values) {
        v.push_back(std::make_pair(f.key, f.word.empty() ? gear_number(f.number, f.decimals, turkish) : f.word));
    }
    return gear_format(pattern, v);
}

// A pattern in the page's language(s), each language with its own numbers.
std::string fill(const Bilingual& b, const std::vector<Fill>& values, ForgeLanguage language) {
    const std::string en = fill_one(b.en, values, false);
    if (language == ForgeLanguage::English) return en;
    return cat({fill_one(b.tr, values, true), middle_dot, en});
}

std::string price_text(const GearTuning& t, const Price& p, ForgeLanguage language) {
    if (p.cores <= 0) return fill(t.texts.price_sparks, {num("price", p.sparks)}, language);
    const Bilingual& b = p.cores == 1 ? t.texts.price_one_core : t.texts.price_both;
    return fill(b, {num("price", p.sparks), num("cores", p.cores)}, language);
}

// What the next level of a line brings (level: the level she has now).
std::string next_text(const GearTuning& t, UpgradeLine l, std::int32_t level, ForgeLanguage language) {
    if (level >= gear_line_levels(l)) return std::string();
    const std::size_t n = idx(level);   // index of the next level
    constexpr double steps_per_s = 120.0;   // st_body's body_steps_per_second (st_gear includes only the vocabulary)
    switch (l) {
        case UpgradeLine::Staff:
            return fill(t.texts.next_staff,
                        {num("damage", static_cast<double>(t.staff[n].damage), 2), num("reach", static_cast<double>(t.staff[n].reach), 2)},
                        language);
        case UpgradeLine::Vessel:
            return fill(t.texts.next_vessel,
                        {num("flames", t.vessel[n].flames), num("focus", static_cast<double>(t.vessel[n].focus_steps) / steps_per_s, 2)},
                        language);
        case UpgradeLine::Shell:
            return fill(t.texts.next_shell,
                        {num("damage", static_cast<double>(t.shell[n].damage), 2),
                         num("cooldown", static_cast<double>(t.shell[n].cooldown_steps) / steps_per_s, 2),
                         num("shield", static_cast<double>(t.shell[n].shield_steps) / steps_per_s, 1)},
                        language);
        case UpgradeLine::Count: break;
    }
    return std::string();
}

// ---- reading gear.json ----

void copy_diag(const json::Diag& diag, CombatReport& report) {
    for (const std::string& e : diag.errors()) report.errors.push_back(e);
    for (const std::string& w : diag.warnings()) report.warnings.push_back(w);
}

std::uint64_t text_hash(std::string_view text) {
    CombatHash h;
    for (const char c : text) h.byte(static_cast<std::uint8_t>(c));
    return h.h;
}

// [Turkish, English]: two non-empty strings.
void read_bilingual(TuningReader& r, json::Diag& diag, std::string_view key, std::string_view where, Bilingual& out) {
    const json::Value* x = r.member(key);
    if (x == nullptr) return;   // missing: warned, the default kept
    const bool ok = x->is_array() && x->size() == 2 && x->at(0).is_string() && x->at(1).is_string() &&
                    !x->at(0).as_string().empty() && !x->at(1).as_string().empty();
    if (!ok) {
        diag.error(*x, cat({where, ".", key, " must be [\"Turkish\", \"English\"]: two words that are not empty"}));
        return;
    }
    out.tr = std::string(x->at(0).as_string());
    out.en = std::string(x->at(1).as_string());
}

// "price": [sparks, cores], whole numbers.
void read_price(TuningReader& r, json::Diag& diag, std::string_view where, Price& out) {
    const json::Value* x = r.member("price");
    if (x == nullptr) return;
    bool ok = x->is_array() && x->size() == 2;
    double v[2] = {-1.0, -1.0};
    for (std::size_t i = 0; ok && i < 2; ++i) {
        ok = x->at(i).is_number();
        v[i] = x->at(i).as_double(-1.0);
        ok = ok && std::floor(v[i]) == v[i];
    }
    ok = ok && v[0] >= 0.0 && v[0] <= static_cast<double>(wallet_most) && v[1] >= 0.0 && v[1] <= static_cast<double>(price_cores_most);
    if (!ok) {
        diag.error(*x, cat({where, ".price must be [sparks, cores]: whole numbers, sparks 0 .. 999999999, cores 0 .. 99"}));
        return;
    }
    out.sparks = static_cast<std::int32_t>(v[0]);
    out.cores = static_cast<std::int32_t>(v[1]);
}

void read_flame(TuningReader& r, json::Diag& diag, std::string_view where, std::string& out) {
    const json::Value* x = r.member("flame");
    if (x == nullptr) return;
    if (!x->is_string() || !is_valid_id(x->as_string())) {
        diag.error(*x, cat({where, ".flame must be an id (\"copper\", \"amber\", \"gold\", \"pale_gold\", \"sun_white\")"}));
        return;
    }
    out = std::string(x->as_string());
}

// One list of fields per level: R is TuningReader (the loader) or TuningFields (the diff).
template <typename R>
void fields_staff(R& r, StaffLevel& o) {
    r.num("damage", o.damage, 0.0f, 1000.0f);
    r.num("reach", o.reach, 0.0f, 10.0f);
}

template <typename R>
void fields_vessel(R& r, VesselLevel& o) {
    r.steps("flames", o.flames, 1, 99);
    r.steps("focus_steps", o.focus_steps, 1, 12000);
}

template <typename R>
void fields_shell(R& r, ShellLevel& o) {
    r.num("damage", o.damage, 0.0f, 1000.0f);
    r.num("poise", o.poise, 0.0f, 1000.0f);
    r.steps("cooldown_steps", o.cooldown_steps, 1, 120000);
    r.steps("shield_steps", o.shield_steps, 1, 1200000);
}

// A charm's effect keys (8.3): only the ones the charm changes are written in the file.
template <typename R>
void fields_charm_effect(R& r, CharmDef& c) {
    r.num("strike_speed", c.strike_speed, 0.1f, 4.0f);
    r.steps("combo_window_add", c.combo_window_add, 0, 600);
    r.steps("parry_window_add", c.parry_window_add, 0, 600);
    r.num("parry_energy_mult", c.parry_energy_mult, 0.0f, 100.0f);
    r.flag("parry_crit", c.parry_crit);
    r.num("crit_mult", c.crit_mult, 1.0f, 100.0f);
    r.num("dash_cooldown_mult", c.dash_cooldown_mult, 0.01f, 10.0f);
    r.flag("dash_singe", c.dash_singe);
    r.num("singe_damage", c.singe_damage, 0.0f, 1000.0f);
    r.steps("singe_stun_steps", c.singe_stun_steps, 0, 12000);
    r.num("poise_mult", c.poise_mult, 0.0f, 100.0f);
    r.num("spark_mult", c.spark_mult, 0.0f, 100.0f);
    r.num("draw_radius", c.draw_radius, 0.0f, 100.0f);
    r.num("lokum_radius", c.lokum_radius, 0.0f, 1000.0f);
    r.flag("last_breath", c.last_breath);
    r.steps("last_breath_flames", c.last_breath_flames, 1, 99);
    r.num("last_breath_mult", c.last_breath_mult, 0.0f, 100.0f);
}

// Reads only the keys the object has (a charm's effect keys are optional).
struct PresentReader {
    TuningReader& r;
    const json::Value& obj;
    void num(std::string_view key, float& v, float lo, float hi) {
        if (obj.find(key) != nullptr) r.num(key, v, lo, hi);
    }
    void steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi) {
        if (obj.find(key) != nullptr) r.steps(key, v, lo, hi);
    }
    void flag(std::string_view key, bool& v) {
        if (obj.find(key) != nullptr) r.flag(key, v);
    }
};

// Collects the keys of a field list with their values (the neutral-value warnings).
struct KeyValues {
    std::vector<std::string_view> keys;
    std::vector<double> values;
    void num(std::string_view key, float& v, float lo, float hi) {
        (void)lo;
        (void)hi;
        keys.push_back(key);
        values.push_back(static_cast<double>(v));
    }
    void steps(std::string_view key, std::int32_t& v, std::int32_t lo, std::int32_t hi) {
        (void)lo;
        (void)hi;
        keys.push_back(key);
        values.push_back(static_cast<double>(v));
    }
    void flag(std::string_view key, bool& v) {
        keys.push_back(key);
        values.push_back(v ? 1.0 : 0.0);
    }
};

template <typename Level, typename Fields>
void read_line(const json::Value& v, json::Diag& diag, std::string_view key, Bilingual& name, Bilingual& sentence, Level* levels,
               std::size_t count, Fields fields) {
    const std::string where = cat({"upgrades.", key});
    TuningReader r(v, diag, where);
    if (!r.valid()) return;
    read_bilingual(r, diag, "name", where, name);
    read_bilingual(r, diag, "line", where, sentence);
    const json::Value* list = r.member("levels");
    if (list != nullptr) {
        if (!list->is_array() || list->size() != count) {
            diag.error(*list, cat({where, ".levels must be an array of exactly ", fmt_int(static_cast<std::int64_t>(count)),
                                   " levels (level 1 first)"}));
        } else {
            for (std::size_t i = 0; i < count; ++i) {
                const std::string lw = cat({where, ".levels[", fmt_int(static_cast<std::int64_t>(i)), "]"});
                TuningReader lr(list->at(i), diag, lw);
                if (!lr.valid()) continue;
                fields(lr, diag, lw, levels[i]);
                read_price(lr, diag, lw, levels[i].price);
                if (i == 0 && (levels[0].price.sparks != 0 || levels[0].price.cores != 0)) {
                    diag.error(list->at(0), cat({lw, ".price: level 1 is had from the start (its price is [0, 0])"}));
                }
                lr.finish();
            }
        }
    }
    r.finish();
}

void read_charm(const json::Value& v, json::Diag& diag, CharmId id, CharmDef& c) {
    const std::string where = cat({"charms.", charm_key(id)});
    TuningReader r(v, diag, where);
    if (!r.valid()) return;
    read_bilingual(r, diag, "name", where, c.name);
    read_bilingual(r, diag, "line", where, c.line);
    constexpr std::string_view sources[] = {"bought", "found"};
    std::int32_t source = static_cast<std::int32_t>(c.source);
    r.choice("source", sources, 2, source);
    c.source = static_cast<CharmSource>(clamp_of(source, 0, 1));
    if (c.source == CharmSource::Bought) {
        r.steps("price", c.price, 1, wallet_most);
        if (const json::Value* x = r.member("found_in", false)) {
            diag.error(*x, cat({where, ": a bought charm has no found_in (it is not found)"}));
        }
        if (c.price <= 0) diag.error(v, cat({where, ": a bought charm needs a price above 0"}));
    } else {
        r.steps("found_in", c.found_in, 1, combat_chapters);
        if (const json::Value* x = r.member("price", false)) diag.error(*x, cat({where, ": a found charm has no price (it is not sold)"}));
        if (c.found_in < 1 || c.found_in > combat_chapters) diag.error(v, cat({where, ": a found charm needs found_in 1 .. 5"}));
    }
    // an effect key left out keeps its compiled value: say so when that value is not the neutral one
    {
        KeyValues compiled;
        CharmDef cc = c;
        fields_charm_effect(compiled, cc);
        KeyValues neutral;
        CharmDef nc;
        fields_charm_effect(neutral, nc);
        for (std::size_t i = 0; i < compiled.keys.size(); ++i) {
            if (v.find(compiled.keys[i]) == nullptr && compiled.values[i] != neutral.values[i]) {
                diag.warn(v, cat({where, ".", compiled.keys[i], " is missing (compiled default used)"}));
            }
        }
    }
    PresentReader present{r, v};
    fields_charm_effect(present, c);
    r.finish();
}

// Every text of the page, by its gear.json key.
template <typename T, typename F>
void for_each_text(T& t, F f) {
    f("title", t.title);
    f("wallet", t.wallet);
    f("level", t.level);
    f("price_sparks", t.price_sparks);
    f("price_both", t.price_both);
    f("price_one_core", t.price_one_core);
    f("max_level", t.max_level);
    f("worn", t.worn);
    f("owned", t.owned);
    f("found_in", t.found_in);
    f("slots", t.slots);
    f("close", t.close);
    f("help", t.help);
    f("next_staff", t.next_staff);
    f("next_vessel", t.next_vessel);
    f("next_shell", t.next_shell);
    f("why_max_level", t.why_max_level);
    f("why_need_sparks", t.why_need_sparks);
    f("why_need_cores", t.why_need_cores);
    f("why_need_both", t.why_need_both);
    f("why_found_only", t.why_found_only);
    f("why_owned", t.why_owned);
    f("why_slots_full", t.why_slots_full);
    f("why_not_owned", t.why_not_owned);
    f("why_not_at_forge", t.why_not_at_forge);
}

// ---- the diff (tests) ----

void diff_num(std::string& out, std::string_view name, double a, double b) {
    if (a != b) out += cat({name, " ", fmt_num(a, 6), " != ", fmt_num(b, 6), "; "});
}

void diff_text(std::string& out, std::string_view name, const std::string& a, const std::string& b) {
    if (a != b) out += cat({name, " \"", a, "\" != \"", b, "\"; "});
}

void diff_bilingual(std::string& out, std::string_view name, const Bilingual& a, const Bilingual& b) {
    diff_text(out, cat({name, "[0]"}), a.tr, b.tr);
    diff_text(out, cat({name, "[1]"}), a.en, b.en);
}

template <typename T, typename F>
void diff_fields(std::string& out, std::string_view where, const T& a, const T& b, F fields) {
    TuningFields fa(where);
    TuningFields fb(where);
    T ca = a;
    T cb = b;
    fields(fa, ca);
    fields(fb, cb);
    out += tuning_fields_diff(fa, fb);
}

// ---- the save ----

// Whole numbers 0 .. most; anything else is defaulted (with a warning).
bool read_count(const json::Value& obj, std::string_view key, std::string_view where, std::int32_t most, std::int32_t& out,
                std::vector<std::string>& warnings) {
    const json::Value* x = obj.find(key);
    if (x == nullptr) {
        warnings.push_back(cat({"gear: ", where, ".", key, " is missing: ", fmt_int(out)}));
        return false;
    }
    const double d = x->as_double(-1.0);
    if (!x->is_number() || !std::isfinite(d) || d < 0.0) {
        warnings.push_back(cat({"gear: ", where, ".", key, " is not a count: ", fmt_int(out)}));
        return false;
    }
    bool clean = true;
    double w = std::floor(d);
    if (w != d) {
        warnings.push_back(cat({"gear: ", where, ".", key, " is not whole: rounded down"}));
        clean = false;
    }
    if (w > static_cast<double>(most)) {
        warnings.push_back(cat({"gear: ", where, ".", key, " is above ", fmt_int(most), ": kept at it"}));
        w = static_cast<double>(most);
        clean = false;
    }
    out = static_cast<std::int32_t>(w);
    return clean;
}

bool read_level(const json::Value& obj, UpgradeLine l, std::int32_t& out, std::vector<std::string>& warnings) {
    const std::string_view key = upgrade_line_key(l);
    const json::Value* x = obj.find(key);
    const std::int32_t levels = gear_line_levels(l);
    out = 1;
    if (x == nullptr) {
        warnings.push_back(cat({"gear: levels.", key, " is missing: level 1"}));
        return false;
    }
    const double d = x->as_double(-1.0);
    if (!x->is_number() || !std::isfinite(d) || std::floor(d) != d) {
        warnings.push_back(cat({"gear: levels.", key, " is not a level: level 1"}));
        return false;
    }
    if (d < 1.0 || d > static_cast<double>(levels)) {
        out = d < 1.0 ? 1 : levels;
        warnings.push_back(cat({"gear: levels.", key, " is outside 1 .. ", fmt_int(levels), ": level ", fmt_int(out)}));
        return false;
    }
    out = static_cast<std::int32_t>(d);
    return true;
}

// An id kept from a save: a string, not empty, at most id_most bytes.
bool read_id(const json::Value& x, std::string& out) {
    if (!x.is_string()) return false;
    const std::string_view s = x.as_string();
    if (s.empty() || s.size() > id_most) return false;
    out = std::string(s);
    return true;
}

}  // namespace gear_detail

// =============================================================================================
// Defaults (generated from the table that wrote gear.json: keep them equal)
// =============================================================================================

GearTuning gear_defaults() {
    using gear_detail::bi;
    GearTuning t;
    t.fragments_per_core = 3;
    t.charm_slots = 3;
    t.staff[0] = gear_detail::staff_level(1.0f, 0.0f, "copper", 0, 0);
    t.staff[1] = gear_detail::staff_level(1.4f, 0.15f, "amber", 60, 0);
    t.staff[2] = gear_detail::staff_level(1.9f, 0.3f, "gold", 140, 1);
    t.staff[3] = gear_detail::staff_level(2.5f, 0.45f, "pale_gold", 260, 1);
    t.staff[4] = gear_detail::staff_level(3.2f, 0.6f, "sun_white", 420, 2);
    t.vessel[0] = gear_detail::vessel_level(5, 102, 0, 0);
    t.vessel[1] = gear_detail::vessel_level(6, 94, 80, 0);
    t.vessel[2] = gear_detail::vessel_level(7, 84, 160, 1);
    t.vessel[3] = gear_detail::vessel_level(8, 72, 300, 1);
    t.shell[0] = gear_detail::shell_level(2.0f, 3.0f, 336, 3000, 0, 0);
    t.shell[1] = gear_detail::shell_level(3.0f, 4.0f, 276, 2640, 70, 0);
    t.shell[2] = gear_detail::shell_level(4.0f, 5.0f, 228, 2280, 150, 1);
    t.shell[3] = gear_detail::shell_level(5.0f, 6.0f, 180, 1920, 260, 1);
    t.line_name[0] = bi("Saat Asas\xC4\xB1", "The Clock Staff");
    t.line_sentence[0] = bi("Asan\xC4\xB1n vuru\xC5\x9Fu a\xC4\x9F\xC4\xB1rla\xC5\x9F\xC4\xB1r, erimi uzar, alevi alt\xC4\xB1na d\xC3\xB6ner.", "Her strikes hit harder and reach farther; the staff's flame turns to gold.");
    t.line_name[1] = bi("Alev Kab\xC4\xB1", "The Flame Vessel");
    t.line_sentence[1] = bi("Kaba bir alev daha s\xC4\xB1\xC4\x9F" "ar; odaklan\xC4\xB1nca daha \xC3\xA7" "abuk tutu\xC5\x9Fur.", "The vessel holds one more flame, and focus kindles it sooner.");
    t.line_name[2] = bi("Lokum'un Pirin\xC3\xA7 Kabu\xC4\x9Fu", "Lokum's Brass Shell");
    t.line_sentence[2] = bi("Kabuk daha sert \xC3\xA7" "arpar, daha \xC3\xA7" "abuk d\xC3\xB6ner; alt\xC4\xB1n kabuk daha s\xC4\xB1k a\xC3\xA7\xC4\xB1l\xC4\xB1r.", "The shell strikes harder and comes back sooner; the golden shell returns more often.");
    {
        CharmDef& c = t.charms[0];
        c.id = CharmId::QuickMainspring;
        c.name = bi("H\xC4\xB1zl\xC4\xB1 Zemberek", "Quick Mainspring");
        c.line = bi("Vuru\xC5\x9Flar d\xC3\xB6rtte bir h\xC4\xB1zlan\xC4\xB1r, seri vuru\xC5\x9Fun penceresi geni\xC5\x9Fler.", "Strikes come a quarter faster and the combo's window widens.");
        c.source = CharmSource::Bought;
        c.price = 120;
        c.strike_speed = 0.75f;
        c.combo_window_add = 6;
    }
    {
        CharmDef& c = t.charms[1];
        c.id = CharmId::MirrorGear;
        c.name = bi("Ayna Di\xC5\x9Flisi", "Mirror Gear");
        c.line = bi("Kar\xC5\x9F\xC4\xB1lama penceresi uzar; kar\xC5\x9F\xC4\xB1lama iki kat enerji verir, ard\xC4\xB1ndan gelen vuru\xC5\x9F \xC3\xA7ift keser.", "The parry window grows; a parry gives twice the energy and the next hit strikes double.");
        c.source = CharmSource::Found;
        c.found_in = 2;
        c.parry_window_add = 4;
        c.parry_energy_mult = 2.0f;
        c.parry_crit = true;
        c.crit_mult = 2.0f;
    }
    {
        CharmDef& c = t.charms[2];
        c.id = CharmId::EmberCloak;
        c.name = bi("Kor Pelerini", "Ember Cloak");
        c.line = bi("At\xC4\xB1lma daha \xC3\xA7" "abuk d\xC3\xB6ner; i\xC3\xA7inden ge\xC3\xA7ti\xC4\x9Fin d\xC3\xBC\xC5\x9Fman\xC4\xB1 yakar.", "The dash comes back sooner and singes the foes it passes through.");
        c.source = CharmSource::Bought;
        c.price = 150;
        c.dash_cooldown_mult = 0.7f;
        c.dash_singe = true;
        c.singe_damage = 1.0f;
        c.singe_stun_steps = 48;
    }
    {
        CharmDef& c = t.charms[3];
        c.id = CharmId::HeavyHammer;
        c.name = bi("A\xC4\x9F\xC4\xB1r \xC3\x87" "eki\xC3\xA7 \xC3\x87" "ark\xC4\xB1", "Heavy Hammer Gear");
        c.line = bi("Bek\xC3\xA7ilerin dengesini daha \xC3\xA7" "abuk k\xC4\xB1rars\xC4\xB1n.", "You break the keepers' poise sooner.");
        c.source = CharmSource::Found;
        c.found_in = 3;
        c.poise_mult = 1.45f;
    }
    {
        CharmDef& c = t.charms[4];
        c.id = CharmId::SparkMagnet;
        c.name = bi("K\xC4\xB1v\xC4\xB1lc\xC4\xB1m M\xC4\xB1knat\xC4\xB1s\xC4\xB1", "Spark Magnet");
        c.line = bi("Daha \xC3\xA7ok k\xC4\xB1v\xC4\xB1lc\xC4\xB1m d\xC3\xBC\xC5\x9F" "er; sen ve Lokum onlar\xC4\xB1 uzaktan \xC3\xA7" "ekersiniz.", "More sparks fall, and you and Lokum draw them from farther away.");
        c.source = CharmSource::Bought;
        c.price = 90;
        c.spark_mult = 1.4f;
        c.draw_radius = 3.0f;
        c.lokum_radius = 14.0f;
    }
    {
        CharmDef& c = t.charms[5];
        c.id = CharmId::LastBreathBell;
        c.name = bi("Son Nefes \xC3\x87" "an\xC4\xB1", "Last Breath Bell");
        c.line = bi("Bir ya da iki alevin kal\xC4\xB1nca vuru\xC5\x9Flar\xC4\xB1n a\xC4\x9F\xC4\xB1rla\xC5\x9F\xC4\xB1r, alt\xC4\xB1n bir hale yanar.", "With one or two flames left your strikes grow heavier and a gold aura burns.");
        c.source = CharmSource::Found;
        c.found_in = 4;
        c.last_breath = true;
        c.last_breath_flames = 2;
        c.last_breath_mult = 1.45f;
    }
    t.texts.title = bi("At\xC3\xB6lye", "The Forge");
    t.texts.wallet = bi("{sparks} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m, {cores} \xC3\xA7" "ekirdek, {fragments}/{per_core} par\xC3\xA7" "a", "Sparks {sparks}, cores {cores}, fragments {fragments}/{per_core}");
    t.texts.level = bi("Sv. {n} / {max}", "Lv. {n} / {max}");
    t.texts.price_sparks = bi("{price} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m", "{price} sparks");
    t.texts.price_both = bi("{price} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m + {cores} \xC3\xA7" "ekirdek", "{price} sparks + {cores} cores");
    t.texts.price_one_core = bi("{price} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m + {cores} \xC3\xA7" "ekirdek", "{price} sparks + {cores} core");
    t.texts.max_level = bi("En y\xC3\xBCksek seviye", "Highest level");
    t.texts.worn = bi("Tak\xC4\xB1l\xC4\xB1", "Worn");
    t.texts.owned = bi("Sende", "Owned");
    t.texts.found_in = bi("{chapter}. b\xC3\xB6l\xC3\xBCmde bulunur", "Found in chapter {chapter}");
    t.texts.slots = bi("Yuvalar {n} / {max}", "Slots {n} / {max}");
    t.texts.close = bi("Kapat", "Close");
    t.texts.help = bi("W/S: se\xC3\xA7; Enter ya da sol t\xC4\xB1k: al, tak ya da \xC3\xA7\xC4\xB1kar; Esc ya da sa\xC4\x9F t\xC4\xB1k: kapat", "W/S: choose; Enter or left click: buy, wear or take off; Esc or right click: close");
    t.texts.next_staff = bi("Sonraki seviye: vuru\xC5\x9F {damage}, erim +{reach} m", "Next level: damage {damage}, reach +{reach} m");
    t.texts.next_vessel = bi("Sonraki seviye: {flames} alev, odak {focus} sn", "Next level: {flames} flames, focus {focus} s");
    t.texts.next_shell = bi("Sonraki seviye: kabuk vuru\xC5\x9Fu {damage}, d\xC3\xB6n\xC3\xBC\xC5\x9F {cooldown} sn, alt\xC4\xB1n kabuk {shield} sn'de bir", "Next level: shell damage {damage}, back in {cooldown} s, a golden shell every {shield} s");
    t.texts.why_max_level = bi("Bu zaten en y\xC3\xBCksek seviye.", "This is already the highest level.");
    t.texts.why_need_sparks = bi("K\xC4\xB1v\xC4\xB1lc\xC4\xB1m yetmiyor: {need} gerekli, {have} var.", "Not enough sparks: {need} needed, you have {have}.");
    t.texts.why_need_cores = bi("Zemberek \xC3\xA7" "ekirde\xC4\x9Fi yetmiyor: {need} gerekli, {have} var.", "Not enough mainspring cores: {need} needed, you have {have}.");
    t.texts.why_need_both = bi("K\xC4\xB1v\xC4\xB1lc\xC4\xB1m da zemberek \xC3\xA7" "ekirde\xC4\x9Fi de yetmiyor: {need} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m ve {need_cores} \xC3\xA7" "ekirdek gerekli; {have} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m, {have_cores} \xC3\xA7" "ekirdek var.", "Not enough sparks or mainspring cores: needed {need} and {need_cores}, you have {have} and {have_cores}.");
    t.texts.why_found_only = bi("Bu t\xC4\xB1ls\xC4\xB1m sat\xC4\xB1lmaz: {chapter}. b\xC3\xB6l\xC3\xBCmde bulunur.", "This charm is not sold: it is found in chapter {chapter}.");
    t.texts.why_owned = bi("Bu t\xC4\xB1ls\xC4\xB1m zaten sende.", "You already own this charm.");
    t.texts.why_slots_full = bi("B\xC3\xBCt\xC3\xBCn yuvalar dolu: \xC3\xB6nce birini \xC3\xA7\xC4\xB1kar.", "Every slot is full: take one off first.");
    t.texts.why_not_owned = bi("Bu t\xC4\xB1ls\xC4\xB1m sende de\xC4\x9Fil.", "You do not own this charm.");
    t.texts.why_not_at_forge = bi("Bunu yaln\xC4\xB1z at\xC3\xB6lyede yapabilirsin: bir kasabal\xC4\xB1n\xC4\xB1n yan\xC4\xB1nda ya da yanan bir fenerin dibinde.", "Only at the forge: beside a townsperson or at a lit lamp.");
    return t;
}

std::int32_t gear_line_levels(UpgradeLine line) {
    switch (line) {
        case UpgradeLine::Staff: return staff_levels;
        case UpgradeLine::Vessel: return vessel_levels;
        case UpgradeLine::Shell: return shell_levels;
        case UpgradeLine::Count: break;
    }
    return 1;
}

bool parse_gear(std::string_view text, GearTuning& out, CombatReport& report, std::string_view file_name) {
    using namespace gear_detail;
    report.errors.clear();
    report.warnings.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        report.errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    GearTuning next = gear_defaults();
    TuningReader r(root, diag, "gear");
    if (r.valid()) {
        r.steps("version", next.version, 1, 1);
        r.steps("fragments_per_core", next.fragments_per_core, 1, 99);
        r.steps("charm_slots", next.charm_slots, 1, combat_max_slots);
        if (const json::Value* u = r.member("upgrades")) {
            TuningReader ur(*u, diag, "upgrades");
            if (ur.valid()) {
                if (const json::Value* x = ur.member("staff")) {
                    read_line(*x, diag, "staff", next.line_name[0], next.line_sentence[0], next.staff.data(), next.staff.size(),
                              [](TuningReader& lr, json::Diag& d, std::string_view lw, StaffLevel& l) {
                                  fields_staff(lr, l);
                                  read_flame(lr, d, lw, l.flame);
                              });
                }
                if (const json::Value* x = ur.member("vessel")) {
                    read_line(*x, diag, "vessel", next.line_name[1], next.line_sentence[1], next.vessel.data(), next.vessel.size(),
                              [](TuningReader& lr, json::Diag& d, std::string_view lw, VesselLevel& l) {
                                  (void)d;
                                  (void)lw;
                                  fields_vessel(lr, l);
                              });
                }
                if (const json::Value* x = ur.member("shell")) {
                    read_line(*x, diag, "shell", next.line_name[2], next.line_sentence[2], next.shell.data(), next.shell.size(),
                              [](TuningReader& lr, json::Diag& d, std::string_view lw, ShellLevel& l) {
                                  (void)d;
                                  (void)lw;
                                  fields_shell(lr, l);
                              });
                }
                ur.finish();
            }
        }
        if (const json::Value* c = r.member("charms")) {
            TuningReader cr(*c, diag, "charms");
            if (cr.valid()) {
                for (std::size_t i = 0; i < charm_count; ++i) {
                    const CharmId id = static_cast<CharmId>(i);
                    if (const json::Value* x = cr.member(charm_key(id))) read_charm(*x, diag, id, next.charms[i]);
                    next.charms[i].id = id;
                }
                cr.finish();
            }
        }
        if (const json::Value* x = r.member("texts")) {
            TuningReader tr(*x, diag, "texts");
            if (tr.valid()) {
                for_each_text(next.texts, [&tr, &diag](std::string_view key, Bilingual& b) { read_bilingual(tr, diag, key, "texts", b); });
                tr.finish();
            }
        }
        r.finish();
    }
    copy_diag(diag, report);
    if (!report.ok()) return false;
    next.source_hash = text_hash(text);
    out = next;
    return true;
}

std::string gear_tuning_diff(const GearTuning& a, const GearTuning& b) {
    using namespace gear_detail;
    std::string out;
    diff_num(out, "version", a.version, b.version);
    diff_num(out, "fragments_per_core", a.fragments_per_core, b.fragments_per_core);
    diff_num(out, "charm_slots", a.charm_slots, b.charm_slots);
    for (std::size_t l = 0; l < upgrade_line_count; ++l) {
        const std::string where = cat({"upgrades.", upgrade_line_key(static_cast<UpgradeLine>(l))});
        diff_bilingual(out, cat({where, ".name"}), a.line_name[l], b.line_name[l]);
        diff_bilingual(out, cat({where, ".line"}), a.line_sentence[l], b.line_sentence[l]);
    }
    for (std::size_t i = 0; i < a.staff.size(); ++i) {
        const std::string where = cat({"upgrades.staff.levels[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        diff_fields(out, where, a.staff[i], b.staff[i], [](auto& x, StaffLevel& o) { fields_staff(x, o); });
        diff_text(out, cat({where, ".flame"}), a.staff[i].flame, b.staff[i].flame);
        diff_num(out, cat({where, ".price[0]"}), a.staff[i].price.sparks, b.staff[i].price.sparks);
        diff_num(out, cat({where, ".price[1]"}), a.staff[i].price.cores, b.staff[i].price.cores);
    }
    for (std::size_t i = 0; i < a.vessel.size(); ++i) {
        const std::string where = cat({"upgrades.vessel.levels[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        diff_fields(out, where, a.vessel[i], b.vessel[i], [](auto& x, VesselLevel& o) { fields_vessel(x, o); });
        diff_num(out, cat({where, ".price[0]"}), a.vessel[i].price.sparks, b.vessel[i].price.sparks);
        diff_num(out, cat({where, ".price[1]"}), a.vessel[i].price.cores, b.vessel[i].price.cores);
    }
    for (std::size_t i = 0; i < a.shell.size(); ++i) {
        const std::string where = cat({"upgrades.shell.levels[", fmt_int(static_cast<std::int64_t>(i)), "]"});
        diff_fields(out, where, a.shell[i], b.shell[i], [](auto& x, ShellLevel& o) { fields_shell(x, o); });
        diff_num(out, cat({where, ".price[0]"}), a.shell[i].price.sparks, b.shell[i].price.sparks);
        diff_num(out, cat({where, ".price[1]"}), a.shell[i].price.cores, b.shell[i].price.cores);
    }
    for (std::size_t i = 0; i < charm_count; ++i) {
        const CharmDef& ca = a.charms[i];
        const CharmDef& cb = b.charms[i];
        const std::string where = cat({"charms.", charm_key(static_cast<CharmId>(i))});
        diff_num(out, cat({where, ".id"}), static_cast<std::int32_t>(ca.id), static_cast<std::int32_t>(cb.id));
        diff_bilingual(out, cat({where, ".name"}), ca.name, cb.name);
        diff_bilingual(out, cat({where, ".line"}), ca.line, cb.line);
        diff_num(out, cat({where, ".source"}), static_cast<std::int32_t>(ca.source), static_cast<std::int32_t>(cb.source));
        diff_num(out, cat({where, ".price"}), ca.price, cb.price);
        diff_num(out, cat({where, ".found_in"}), ca.found_in, cb.found_in);
        diff_fields(out, where, ca, cb, [](auto& x, CharmDef& o) { fields_charm_effect(x, o); });
    }
    std::vector<std::pair<std::string_view, Bilingual>> ta;
    std::vector<std::pair<std::string_view, Bilingual>> tb;
    for_each_text(a.texts, [&ta](std::string_view key, const Bilingual& t) { ta.push_back(std::make_pair(key, t)); });
    for_each_text(b.texts, [&tb](std::string_view key, const Bilingual& t) { tb.push_back(std::make_pair(key, t)); });
    for (std::size_t i = 0; i < ta.size() && i < tb.size(); ++i) diff_bilingual(out, cat({"texts.", ta[i].first}), ta[i].second, tb[i].second);
    return out;
}

// =============================================================================================
// Gear -> the fight (the contract with st_combat and st_lokum)
// =============================================================================================

CombatMods gear_mods(const Gear& g, const GearTuning& t) {
    CombatMods m;
    const std::int32_t sl = gear_detail::clamp_level(g.levels[0], staff_levels);
    const std::int32_t vl = gear_detail::clamp_level(g.levels[1], vessel_levels);
    const StaffLevel& staff = t.staff[static_cast<std::size_t>(sl - 1)];
    const VesselLevel& vessel = t.vessel[static_cast<std::size_t>(vl - 1)];
    m.staff_level = sl;
    m.staff_damage = staff.damage;
    m.reach_add = staff.reach;
    m.vessel_level = vl;
    m.max_flames = vessel.flames;
    m.focus_steps = vessel.focus_steps;
    m.abilities = g.abilities;
    for (std::size_t slot = 0; slot < g.worn.size(); ++slot) {
        const std::int32_t c = g.worn[slot];
        if (c < 0 || static_cast<std::size_t>(c) >= charm_count) continue;
        if (static_cast<std::int32_t>(slot) >= t.charm_slots) continue;
        const CharmId id = static_cast<CharmId>(c);
        if (!gear_owns(g, id) || (m.charms & charm_bit(id)) != 0u) continue;   // worn and owned, once
        const CharmDef& d = t.charms[static_cast<std::size_t>(c)];
        m.charms |= charm_bit(id);
        m.strike_speed *= d.strike_speed;
        m.combo_window_add += d.combo_window_add;
        m.parry_window_add += d.parry_window_add;
        m.parry_energy_mult *= d.parry_energy_mult;
        if (d.parry_crit) {
            m.parry_crit = true;
            m.crit_mult = d.crit_mult;
        }
        m.dash_cooldown_mult *= d.dash_cooldown_mult;
        if (d.dash_singe) {
            m.dash_singe = true;
            m.singe_damage = d.singe_damage;
            m.singe_stun_steps = d.singe_stun_steps;
        }
        m.poise_mult *= d.poise_mult;
        m.spark_mult *= d.spark_mult;
        if (d.draw_radius > 0.0f) m.draw_radius = max_of(m.draw_radius, d.draw_radius);
        if (d.lokum_radius > 0.0f) m.lokum_gather_radius = max_of(m.lokum_gather_radius, d.lokum_radius);
        if (d.last_breath) {
            m.last_breath = true;
            m.last_breath_flames = d.last_breath_flames;
            m.last_breath_mult = d.last_breath_mult;
        }
    }
    return m;
}

ShellStats gear_shell(const Gear& g, const GearTuning& t) {
    ShellStats s;
    const std::int32_t level = gear_detail::clamp_level(g.levels[2], shell_levels);
    const ShellLevel& l = t.shell[static_cast<std::size_t>(level - 1)];
    s.level = level;
    s.damage = l.damage;
    s.poise = l.poise;
    s.cooldown_steps = l.cooldown_steps;
    s.shield_steps = l.shield_steps;
    s.gather_radius = gear_mods(g, t).lokum_gather_radius;
    return s;
}

// =============================================================================================
// Loot, purchases, charms, progress
// =============================================================================================

void gear_add_loot(Gear& g, const GearTuning& t, std::int32_t sparks, std::int32_t cores, std::int32_t fragments) {
    using gear_detail::add_capped;
    g.wallet.sparks = add_capped(g.wallet.sparks, sparks);
    g.wallet.cores = add_capped(g.wallet.cores, cores);
    // 8.1: three fragments make a core (whole cores are counted in cores)
    const std::int64_t per = max_of(1, t.fragments_per_core);
    const std::int64_t f = static_cast<std::int64_t>(max_of(0, g.wallet.fragments)) + max_of(0, fragments);
    g.wallet.cores = add_capped(g.wallet.cores, f / per);
    g.wallet.fragments = static_cast<std::int32_t>(f % per);
}

GearRefusal gear_upgrade_refusal(const Gear& g, const GearTuning& t, UpgradeLine line) {
    if (!gear_detail::line_valid(line)) return GearRefusal::MaxLevel;
    const std::int32_t level = gear_detail::level_of(g, line);
    if (level >= gear_line_levels(line)) return GearRefusal::MaxLevel;
    const Price p = gear_detail::price_of(t, line, level + 1);
    return gear_detail::price_refusal(g.wallet, p.sparks, p.cores);
}

bool gear_buy_upgrade(Gear& g, const GearTuning& t, UpgradeLine line, GearRefusal* why) {
    const GearRefusal r = gear_upgrade_refusal(g, t, line);
    if (why != nullptr) *why = r;
    if (r != GearRefusal::None) return false;
    const std::size_t i = static_cast<std::size_t>(line);
    if (i >= g.levels.size()) return false;
    const std::int32_t level = gear_detail::level_of(g, line);
    const Price p = gear_detail::price_of(t, line, level + 1);
    g.wallet.sparks -= p.sparks;
    g.wallet.cores -= p.cores;
    g.levels[i] = level + 1;
    return true;
}

GearRefusal gear_charm_refusal(const Gear& g, const GearTuning& t, CharmId c) {
    if (!gear_detail::charm_valid(c)) return GearRefusal::NotOwned;
    if (gear_owns(g, c)) return GearRefusal::Owned;
    const CharmDef& d = t.charms[static_cast<std::size_t>(c)];
    if (d.source == CharmSource::Found) return GearRefusal::FoundOnly;
    return gear_detail::price_refusal(g.wallet, d.price, 0);
}

bool gear_buy_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why) {
    const GearRefusal r = gear_charm_refusal(g, t, c);
    if (why != nullptr) *why = r;
    if (r != GearRefusal::None) return false;
    g.wallet.sparks -= t.charms[static_cast<std::size_t>(c)].price;
    g.charms_owned |= charm_bit(c);
    return true;
}

bool gear_owns(const Gear& g, CharmId c) { return gear_detail::charm_valid(c) && (g.charms_owned & charm_bit(c)) != 0u; }

bool gear_wears(const Gear& g, CharmId c) {
    for (const std::int32_t w : g.worn) {
        if (w == static_cast<std::int32_t>(c)) return true;
    }
    return false;
}

bool gear_find_charm(Gear& g, CharmId c) {
    if (!gear_detail::charm_valid(c) || gear_owns(g, c)) return false;
    g.charms_owned |= charm_bit(c);
    return true;
}

bool gear_wear_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why) {
    GearRefusal r = GearRefusal::None;
    bool done = false;
    if (!gear_owns(g, c)) {
        r = GearRefusal::NotOwned;
    } else if (gear_wears(g, c)) {
        done = true;
    } else {
        const std::int32_t slots = clamp_of(t.charm_slots, 0, combat_max_slots);
        for (std::int32_t s = 0; s < slots && !done; ++s) {
            if (g.worn[gear_detail::idx(s)] < 0) {
                g.worn[gear_detail::idx(s)] = static_cast<std::int32_t>(c);
                done = true;
            }
        }
        if (!done) r = GearRefusal::SlotsFull;
    }
    if (why != nullptr) *why = r;
    return done;
}

bool gear_take_off_charm(Gear& g, CharmId c) {
    bool found = false;
    for (std::int32_t& w : g.worn) {
        if (w == static_cast<std::int32_t>(c)) {
            w = -1;
            found = true;
        }
    }
    return found;
}

void gear_grant_ability(Gear& g, AbilityId a) { g.abilities |= ability_bit(a); }

bool gear_has_ability(const Gear& g, AbilityId a) { return (g.abilities & ability_bit(a)) != 0u; }

void gear_set_checkpoint(Gear& g, std::int32_t chapter, std::string_view lamp_id) {
    if (!gear_detail::chapter_valid(chapter)) return;
    g.chapters[gear_detail::idx(chapter - 1)].checkpoint = std::string(lamp_id);
}

void gear_mark_keeper(Gear& g, std::int32_t chapter) {
    if (gear_detail::chapter_valid(chapter)) g.chapters[gear_detail::idx(chapter - 1)].keeper_beaten = true;
}

void gear_mark_guardian(Gear& g, std::int32_t chapter) {
    if (gear_detail::chapter_valid(chapter)) g.chapters[gear_detail::idx(chapter - 1)].guardian_beaten = true;
}

bool gear_mark_niche(Gear& g, std::int32_t chapter, std::string_view niche_id) {
    if (!gear_detail::chapter_valid(chapter) || niche_id.empty()) return false;
    std::vector<std::string>& niches = g.chapters[gear_detail::idx(chapter - 1)].niches;
    for (const std::string& n : niches) {
        if (n == niche_id) return false;
    }
    niches.push_back(std::string(niche_id));
    return true;
}

// =============================================================================================
// The forge's page
// =============================================================================================

namespace gear_detail {

ForgeRow upgrade_row(const ForgePage& page, const Gear& g, const GearTuning& t, UpgradeLine l) {
    const ForgeLanguage lang = page.language;
    const std::size_t i = min_of(static_cast<std::size_t>(l), upgrade_line_count - 1);
    const std::int32_t level = level_of(g, l);
    const std::int32_t levels = gear_line_levels(l);
    ForgeRow row;
    row.kind = ForgeRowKind::Upgrade;
    row.index = static_cast<std::int32_t>(l);
    row.name = gear_text(t.line_name[i], lang);
    row.sentence = gear_text(t.line_sentence[i], lang);
    row.level = fill(t.texts.level, {num("n", level), num("max", levels)}, lang);
    if (level < levels) {
        row.price = price_text(t, price_of(t, l, level + 1), lang);
        row.next = next_text(t, l, level, lang);
    } else {
        row.price = gear_text(t.texts.max_level, lang);
    }
    row.refusal = gear_upgrade_refusal(g, t, l);
    if (page.place == ForgePlace::Book && row.refusal != GearRefusal::MaxLevel) row.refusal = GearRefusal::NotAtForge;
    row.can_act = row.refusal == GearRefusal::None;
    row.reason = gear_refusal_text(g, t, row.refusal, row.kind, row.index, lang);
    return row;
}

ForgeRow charm_row(const ForgePage& page, const Gear& g, const GearTuning& t, CharmId c) {
    const ForgeLanguage lang = page.language;
    const CharmDef& d = t.charms[static_cast<std::size_t>(c)];
    const bool owned = gear_owns(g, c);
    const bool worn = gear_wears(g, c);
    ForgeRow row;
    row.kind = ForgeRowKind::Charm;
    row.index = static_cast<std::int32_t>(c);
    row.name = gear_text(d.name, lang);
    row.sentence = gear_text(d.line, lang);
    if (worn) {
        row.state = gear_text(t.texts.worn, lang);
        row.refusal = GearRefusal::None;   // Enter takes it off
    } else if (owned) {
        row.state = gear_text(t.texts.owned, lang);
        row.refusal = worn_count(g, t) >= clamp_of(t.charm_slots, 0, combat_max_slots) ? GearRefusal::SlotsFull : GearRefusal::None;
    } else if (d.source == CharmSource::Found) {
        row.state = fill(t.texts.found_in, {word("chapter", gear_roman(d.found_in))}, lang);
        row.refusal = GearRefusal::FoundOnly;
    } else {
        Price p;
        p.sparks = d.price;
        row.price = price_text(t, p, lang);
        row.refusal = gear_charm_refusal(g, t, c);
    }
    if (page.place == ForgePlace::Book) row.refusal = GearRefusal::NotAtForge;
    row.can_act = row.refusal == GearRefusal::None;
    row.reason = gear_refusal_text(g, t, row.refusal, row.kind, row.index, lang);
    return row;
}

}  // namespace gear_detail

void forge_open(ForgePage& page, const Gear& g, const GearTuning& t, ForgePlace place, ForgeLanguage language) {
    page = ForgePage{};
    page.open = true;
    page.place = place;
    page.language = language;
    page.selected = 0;
    forge_refresh(page, g, t);
}

void forge_refresh(ForgePage& page, const Gear& g, const GearTuning& t) {
    using namespace gear_detail;
    const ForgeLanguage lang = page.language;
    page.title = gear_text(t.texts.title, lang);
    page.wallet = fill(t.texts.wallet,
                       {num("sparks", g.wallet.sparks), num("cores", g.wallet.cores), num("fragments", g.wallet.fragments),
                        num("per_core", t.fragments_per_core)},
                       lang);
    page.slots = fill(t.texts.slots, {num("n", worn_count(g, t)), num("max", clamp_of(t.charm_slots, 0, combat_max_slots))}, lang);
    page.help = gear_text(t.texts.help, lang);
    page.rows.clear();
    for (std::size_t l = 0; l < upgrade_line_count; ++l) page.rows.push_back(upgrade_row(page, g, t, static_cast<UpgradeLine>(l)));
    for (std::size_t c = 0; c < charm_count; ++c) page.rows.push_back(charm_row(page, g, t, static_cast<CharmId>(c)));
    ForgeRow close;
    close.kind = ForgeRowKind::Close;
    close.index = 0;
    close.name = gear_text(t.texts.close, lang);
    close.can_act = true;
    page.rows.push_back(close);
    const std::int32_t n = static_cast<std::int32_t>(page.rows.size());
    page.selected = clamp_of(page.selected, 0, n - 1);
    page.reason = page.rows[gear_detail::idx(page.selected)].reason;
}

ForgeAction forge_key(ForgePage& page, Gear& g, const GearTuning& t, ForgeKey key) {
    if (!page.open || key == ForgeKey::None) return ForgeAction::None;
    if (page.rows.empty()) forge_refresh(page, g, t);
    const std::int32_t n = static_cast<std::int32_t>(page.rows.size());
    switch (key) {
        case ForgeKey::Up:
        case ForgeKey::Down: {
            const std::int32_t d = key == ForgeKey::Up ? -1 : 1;
            page.selected = ((page.selected + d) % n + n) % n;
            page.reason = page.rows[gear_detail::idx(page.selected)].reason;
            return ForgeAction::Moved;
        }
        case ForgeKey::Close:
            page.open = false;
            return ForgeAction::Closed;
        case ForgeKey::Confirm:
        case ForgeKey::None:
            break;
    }
    const ForgeRow row = page.rows[gear_detail::idx(page.selected)];
    if (row.kind == ForgeRowKind::Close) {
        page.open = false;
        return ForgeAction::Closed;
    }
    if (!row.can_act) {
        page.reason = row.reason;
        return ForgeAction::Refused;
    }
    ForgeAction done = ForgeAction::Refused;
    if (row.kind == ForgeRowKind::Upgrade) {
        if (gear_buy_upgrade(g, t, static_cast<UpgradeLine>(row.index))) done = ForgeAction::Bought;
    } else {
        const CharmId c = static_cast<CharmId>(row.index);
        if (gear_wears(g, c)) {
            if (gear_take_off_charm(g, c)) done = ForgeAction::TookOff;
        } else if (gear_owns(g, c)) {
            if (gear_wear_charm(g, t, c)) done = ForgeAction::Wore;
        } else if (gear_buy_charm(g, t, c)) {
            gear_wear_charm(g, t, c);   // a bought charm goes on when a slot is free
            done = ForgeAction::Bought;
        }
    }
    forge_refresh(page, g, t);
    return done;
}

std::string gear_refusal_text(const Gear& g, const GearTuning& t, GearRefusal r, ForgeRowKind kind, std::int32_t index,
                              ForgeLanguage language) {
    using namespace gear_detail;
    std::int32_t need_sparks = 0;
    std::int32_t need_cores = 0;
    std::int32_t found_in = 0;
    if (kind == ForgeRowKind::Upgrade && index >= 0 && static_cast<std::size_t>(index) < upgrade_line_count) {
        const UpgradeLine l = static_cast<UpgradeLine>(index);
        const std::int32_t level = level_of(g, l);
        if (level < gear_line_levels(l)) {
            const Price p = price_of(t, l, level + 1);
            need_sparks = p.sparks;
            need_cores = p.cores;
        }
    } else if (kind == ForgeRowKind::Charm && index >= 0 && static_cast<std::size_t>(index) < charm_count) {
        need_sparks = t.charms[idx(index)].price;
        found_in = t.charms[idx(index)].found_in;
    }
    switch (r) {
        case GearRefusal::None: return std::string();
        case GearRefusal::MaxLevel: return gear_text(t.texts.why_max_level, language);
        case GearRefusal::NeedSparks:
            return fill(t.texts.why_need_sparks, {num("need", need_sparks), num("have", g.wallet.sparks)}, language);
        case GearRefusal::NeedCores:
            return fill(t.texts.why_need_cores, {num("need", need_cores), num("have", g.wallet.cores)}, language);
        case GearRefusal::NeedBoth:
            return fill(t.texts.why_need_both,
                        {num("need", need_sparks), num("need_cores", need_cores), num("have", g.wallet.sparks),
                         num("have_cores", g.wallet.cores)},
                        language);
        case GearRefusal::FoundOnly: return fill(t.texts.why_found_only, {word("chapter", gear_roman(found_in))}, language);
        case GearRefusal::Owned: return gear_text(t.texts.why_owned, language);
        case GearRefusal::NotOwned: return gear_text(t.texts.why_not_owned, language);
        case GearRefusal::SlotsFull: return gear_text(t.texts.why_slots_full, language);
        case GearRefusal::NotAtForge: return gear_text(t.texts.why_not_at_forge, language);
    }
    return std::string();
}

std::string gear_text(const Bilingual& b, ForgeLanguage language) {
    if (language == ForgeLanguage::English) return b.en;
    return cat({b.tr, gear_detail::middle_dot, b.en});
}

std::string gear_format(std::string_view pattern, const std::vector<std::pair<std::string_view, std::string>>& values) {
    std::string out(pattern);
    for (const std::pair<std::string_view, std::string>& v : values) {
        replace_all(out, cat({"{", v.first, "}"}), v.second);
    }
    return out;
}

std::string gear_number(double v, std::int32_t decimals, bool turkish) {
    std::string s = fmt_num(v, clamp_of(decimals, 0, 6));
    if (turkish) {
        for (char& c : s) {
            if (c == '.') c = ',';
        }
    }
    return s;
}

std::string gear_roman(std::int32_t chapter) {
    switch (chapter) {
        case 1: return "I";
        case 2: return "II";
        case 3: return "III";
        case 4: return "IV";
        case 5: return "V";
        default: break;
    }
    return fmt_int(chapter);
}

std::string_view gear_refusal_name(GearRefusal r) {
    switch (r) {
        case GearRefusal::None: return "none";
        case GearRefusal::MaxLevel: return "max_level";
        case GearRefusal::NeedSparks: return "need_sparks";
        case GearRefusal::NeedCores: return "need_cores";
        case GearRefusal::FoundOnly: return "found_only";
        case GearRefusal::Owned: return "owned";
        case GearRefusal::NotOwned: return "not_owned";
        case GearRefusal::SlotsFull: return "slots_full";
        case GearRefusal::NeedBoth: return "need_both";
        case GearRefusal::NotAtForge: return "not_at_forge";
    }
    return "?";
}

std::string_view upgrade_line_key(UpgradeLine l) {
    switch (l) {
        case UpgradeLine::Staff: return "staff";
        case UpgradeLine::Vessel: return "vessel";
        case UpgradeLine::Shell: return "shell";
        case UpgradeLine::Count: break;
    }
    return "?";
}

std::string_view forge_action_name(ForgeAction a) {
    switch (a) {
        case ForgeAction::None: return "none";
        case ForgeAction::Moved: return "moved";
        case ForgeAction::Bought: return "bought";
        case ForgeAction::Wore: return "wore";
        case ForgeAction::TookOff: return "took_off";
        case ForgeAction::Refused: return "refused";
        case ForgeAction::Closed: return "closed";
    }
    return "?";
}

// =============================================================================================
// Kept between sittings (8.4)
// =============================================================================================

json::Value gear_to_json(const Gear& g) {
    using json::Value;
    Value root = Value::object();
    Value wallet = Value::object();
    wallet.set("sparks", Value::number(static_cast<double>(g.wallet.sparks)));
    wallet.set("cores", Value::number(static_cast<double>(g.wallet.cores)));
    wallet.set("fragments", Value::number(static_cast<double>(g.wallet.fragments)));
    root.set("wallet", wallet);
    Value levels = Value::object();
    for (std::size_t l = 0; l < upgrade_line_count; ++l) {
        levels.set(upgrade_line_key(static_cast<UpgradeLine>(l)), Value::number(static_cast<double>(g.levels[l])));
    }
    root.set("levels", levels);
    Value charms = Value::array();
    for (std::size_t c = 0; c < charm_count; ++c) {
        if (gear_owns(g, static_cast<CharmId>(c))) charms.push(Value::string(charm_key(static_cast<CharmId>(c))));
    }
    root.set("charms", charms);
    Value worn = Value::array();
    for (const std::int32_t w : g.worn) {
        if (w >= 0 && static_cast<std::size_t>(w) < charm_count) {
            worn.push(Value::string(charm_key(static_cast<CharmId>(w))));
        } else {
            worn.push(Value::null_value());
        }
    }
    root.set("worn", worn);
    Value abilities = Value::array();
    for (std::size_t a = 0; a < ability_count; ++a) {
        if (gear_has_ability(g, static_cast<AbilityId>(a))) abilities.push(Value::string(ability_key(static_cast<AbilityId>(a))));
    }
    root.set("abilities", abilities);
    Value chapters = Value::array();
    for (const ChapterGear& c : g.chapters) {
        Value o = Value::object();
        o.set("checkpoint", Value::string(c.checkpoint));
        o.set("keeper", Value::boolean(c.keeper_beaten));
        o.set("guardian", Value::boolean(c.guardian_beaten));
        Value niches = Value::array();
        for (const std::string& n : c.niches) niches.push(Value::string(n));
        o.set("niches", niches);
        chapters.push(o);
    }
    root.set("chapters", chapters);
    return root;
}

bool gear_from_json(const json::Value& v, Gear& out, std::vector<std::string>& warnings) {
    using namespace gear_detail;
    out = Gear{};
    if (!v.is_object()) {
        warnings.push_back("gear: not an object: a fresh start");
        return false;
    }
    const std::size_t before = warnings.size();
    // the wallet
    if (const json::Value* w = v.find("wallet"); w != nullptr && w->is_object()) {
        read_count(*w, "sparks", "wallet", wallet_most, out.wallet.sparks, warnings);
        read_count(*w, "cores", "wallet", wallet_most, out.wallet.cores, warnings);
        read_count(*w, "fragments", "wallet", wallet_most, out.wallet.fragments, warnings);
    } else {
        warnings.push_back("gear: wallet is missing or not an object: an empty wallet");
    }
    // the levels
    if (const json::Value* l = v.find("levels"); l != nullptr && l->is_object()) {
        for (std::size_t i = 0; i < upgrade_line_count; ++i) read_level(*l, static_cast<UpgradeLine>(i), out.levels[i], warnings);
    } else {
        warnings.push_back("gear: levels is missing or not an object: every line at level 1");
    }
    // the charms owned
    if (const json::Value* c = v.find("charms"); c != nullptr && c->is_array()) {
        for (std::size_t i = 0; i < c->size(); ++i) {
            CharmId id = CharmId::QuickMainspring;
            if (!c->at(i).is_string() || !charm_from_key(c->at(i).as_string(), id)) {
                warnings.push_back("gear: charms: an entry that is not a charm's key was left out");
                continue;
            }
            out.charms_owned |= charm_bit(id);
        }
    } else {
        warnings.push_back("gear: charms is missing or not an array: no charms");
    }
    // the charms worn (a slot each; a charm not owned or worn twice is taken off)
    if (const json::Value* w = v.find("worn"); w != nullptr && w->is_array()) {
        if (w->size() > static_cast<std::size_t>(combat_max_slots)) warnings.push_back("gear: worn has more than three slots: the rest left out");
        for (std::size_t s = 0; s < w->size() && s < static_cast<std::size_t>(combat_max_slots); ++s) {
            const json::Value& e = w->at(s);
            if (e.is_null()) continue;
            CharmId id = CharmId::QuickMainspring;
            if (!e.is_string() || !charm_from_key(e.as_string(), id)) {
                warnings.push_back("gear: worn: a slot that is not a charm's key was emptied");
                continue;
            }
            if (!gear_owns(out, id)) {
                warnings.push_back(cat({"gear: worn: ", charm_key(id), " is worn but not owned: taken off"}));
                continue;
            }
            if (gear_wears(out, id)) {
                warnings.push_back(cat({"gear: worn: ", charm_key(id), " is worn twice: one taken off"}));
                continue;
            }
            out.worn[s] = static_cast<std::int32_t>(id);
        }
    } else {
        warnings.push_back("gear: worn is missing or not an array: nothing worn");
    }
    // the abilities
    if (const json::Value* a = v.find("abilities"); a != nullptr && a->is_array()) {
        for (std::size_t i = 0; i < a->size(); ++i) {
            AbilityId id = AbilityId::EmberDash;
            if (!a->at(i).is_string() || !ability_from_key(a->at(i).as_string(), id)) {
                warnings.push_back("gear: abilities: an entry that is not an ability's key was left out");
                continue;
            }
            out.abilities |= ability_bit(id);
        }
    } else {
        warnings.push_back("gear: abilities is missing or not an array: no abilities");
    }
    // the chapters
    if (const json::Value* list = v.find("chapters"); list != nullptr && list->is_array()) {
        if (list->size() != static_cast<std::size_t>(combat_chapters)) {
            warnings.push_back(cat({"gear: chapters has ", fmt_int(static_cast<std::int64_t>(list->size())), " entries, not 5: the rest fresh"}));
        }
        for (std::size_t i = 0; i < list->size() && i < static_cast<std::size_t>(combat_chapters); ++i) {
            const json::Value& c = list->at(i);
            ChapterGear& cg = out.chapters[i];
            const std::string where = cat({"gear: chapters[", fmt_int(static_cast<std::int64_t>(i)), "]"});
            if (!c.is_object()) {
                warnings.push_back(cat({where, " is not an object: fresh"}));
                continue;
            }
            if (const json::Value* x = c.find("checkpoint")) {
                if (x->is_string() && x->as_string().empty()) {
                    cg.checkpoint.clear();
                } else if (!read_id(*x, cg.checkpoint)) {
                    warnings.push_back(cat({where, ".checkpoint is not a lamp's id: none"}));
                }
            } else {
                warnings.push_back(cat({where, ".checkpoint is missing: none"}));
            }
            if (const json::Value* x = c.find("keeper"); x != nullptr && x->is_bool()) {
                cg.keeper_beaten = x->as_bool(false);
            } else {
                warnings.push_back(cat({where, ".keeper is missing or not true / false: not beaten"}));
            }
            if (const json::Value* x = c.find("guardian"); x != nullptr && x->is_bool()) {
                cg.guardian_beaten = x->as_bool(false);
            } else {
                warnings.push_back(cat({where, ".guardian is missing or not true / false: not beaten"}));
            }
            if (const json::Value* x = c.find("niches"); x != nullptr && x->is_array()) {
                for (std::size_t k = 0; k < x->size(); ++k) {
                    std::string id;
                    if (!read_id(x->at(k), id)) {
                        warnings.push_back(cat({where, ".niches: an entry that is not an id was left out"}));
                        continue;
                    }
                    if (cg.niches.size() >= niches_most) {
                        warnings.push_back(cat({where, ".niches: more than 64: the rest left out"}));
                        break;
                    }
                    bool seen = false;
                    for (const std::string& n : cg.niches) seen = seen || n == id;
                    if (!seen) cg.niches.push_back(id);
                }
            } else {
                warnings.push_back(cat({where, ".niches is missing or not an array: none found"}));
            }
        }
    } else {
        warnings.push_back("gear: chapters is missing or not an array: every chapter fresh");
    }
    return warnings.size() == before;
}

bool gear_from_progress_text(std::string_view text, Gear& out, std::vector<std::string>& log) {
    out = Gear{};
    if (trim(text).empty()) {
        log.push_back("SunturnProgress.json: missing or empty: a fresh start (no gear)");
        return false;
    }
    json::Value root;
    json::ParseError err;
    if (!json::parse(text, root, err)) {
        log.push_back(cat({"SunturnProgress.json: broken (", err.format("SunturnProgress.json"), "): a fresh start (no gear)"}));
        return false;
    }
    if (!root.is_object()) {
        log.push_back("SunturnProgress.json: not a JSON object: a fresh start (no gear)");
        return false;
    }
    const json::Value* g = root.find("gear");
    if (g == nullptr) {
        log.push_back("SunturnProgress.json: no gear yet: a fresh start (no gear)");
        return false;
    }
    std::vector<std::string> warnings;
    const bool clean = gear_from_json(*g, out, warnings);
    for (const std::string& w : warnings) log.push_back(cat({"SunturnProgress.json: ", w}));
    return clean;
}

std::string gear_progress_text(std::string_view old_text, const Gear& g) {
    json::Value root;
    json::ParseError err;
    if (trim(old_text).empty() || !json::parse(old_text, root, err) || !root.is_object()) root = json::Value::object();
    root.set("gear", gear_to_json(g));
    std::string s = json::write(root);
    if (s.empty() || s.back() != '\n') s.push_back('\n');
    return s;
}

std::string gear_progress_keep(std::string_view new_text, std::string_view old_text) {
    json::Value fresh;
    json::ParseError err;
    if (!json::parse(new_text, fresh, err) || !fresh.is_object() || fresh.find("gear") != nullptr) return std::string(new_text);
    json::Value old;
    if (trim(old_text).empty() || !json::parse(old_text, old, err) || !old.is_object()) return std::string(new_text);
    const json::Value* g = old.find("gear");
    if (g == nullptr || !g->is_object()) return std::string(new_text);
    fresh.set("gear", *g);
    std::string s = json::write(fresh);
    if (s.empty() || s.back() != '\n') s.push_back('\n');
    return s;
}

std::string gear_record_text(const Gear& g) {
    json::WriteOptions o;
    o.pretty = false;
    return json::write(gear_to_json(g), o);
}

bool gear_from_record_text(std::string_view text, Gear& out, std::vector<std::string>& warnings) {
    out = Gear{};
    json::Value v;
    json::ParseError err;
    if (!json::parse(text, v, err)) {
        warnings.push_back(cat({"gear: the record's gear line is broken (", err.format("record"), "): a fresh start"}));
        return false;
    }
    return gear_from_json(v, out, warnings);
}

bool gear_equal(const Gear& a, const Gear& b) {
    if (a.wallet.sparks != b.wallet.sparks || a.wallet.cores != b.wallet.cores || a.wallet.fragments != b.wallet.fragments) return false;
    if (a.levels != b.levels || a.charms_owned != b.charms_owned || a.worn != b.worn || a.abilities != b.abilities) return false;
    for (std::size_t i = 0; i < a.chapters.size(); ++i) {
        const ChapterGear& x = a.chapters[i];
        const ChapterGear& y = b.chapters[i];
        if (x.checkpoint != y.checkpoint || x.keeper_beaten != y.keeper_beaten || x.guardian_beaten != y.guardian_beaten ||
            x.niches != y.niches) {
            return false;
        }
    }
    return true;
}

std::uint64_t gear_digest(const Gear& g) {
    CombatHash h;
    h.i32(g.wallet.sparks);
    h.i32(g.wallet.cores);
    h.i32(g.wallet.fragments);
    for (const std::int32_t l : g.levels) h.i32(l);
    h.u32(g.charms_owned);
    for (const std::int32_t w : g.worn) h.i32(w);
    h.u32(g.abilities);
    for (const ChapterGear& c : g.chapters) {
        h.u32(static_cast<std::uint32_t>(c.checkpoint.size()));
        for (const char ch : c.checkpoint) h.byte(static_cast<std::uint8_t>(ch));
        h.flag(c.keeper_beaten);
        h.flag(c.guardian_beaten);
        h.u32(static_cast<std::uint32_t>(c.niches.size()));
        for (const std::string& n : c.niches) {
            h.u32(static_cast<std::uint32_t>(n.size()));
            for (const char ch : n) h.byte(static_cast<std::uint8_t>(ch));
        }
    }
    return h.h;
}

}  // namespace st
