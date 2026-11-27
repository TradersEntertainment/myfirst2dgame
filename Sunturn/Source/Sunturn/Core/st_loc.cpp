// st_loc.cpp - Owner: M4. Localisation tables, placeholder substitution, explicit letter case,
// roman numerals and the clock form of an hour.
#include "st_loc.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

namespace {

bool key_less(const std::pair<std::string, std::string>& a, const std::pair<std::string, std::string>& b) {
    return a.first < b.first;
}

// Collects the placeholder names of a string ("{name}", braces doubled are literal), sorted.
void placeholders_of(std::string_view s, std::vector<std::string>& out) {
    out.clear();
    std::size_t i = 0;
    while (i < s.size()) {
        const char c = s[i];
        if (c == '{' && i + 1 < s.size() && s[i + 1] == '{') {
            i += 2;
            continue;
        }
        if (c == '{') {
            const std::size_t close = s.find('}', i + 1);
            if (close == std::string_view::npos) break;
            out.emplace_back(s.substr(i + 1, close - i - 1));
            i = close + 1;
            continue;
        }
        ++i;
    }
    std::sort(out.begin(), out.end());
}

}  // namespace

// ---------------------------------------------------------------- tables

bool Loc::load(std::string_view lang, std::string_view file_name, std::string_view text, std::vector<std::string>& errors) {
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    if (!root.is_object()) {
        diag.error(root, "a localisation file is a JSON object");
        for (const std::string& e : diag.errors()) errors.push_back(e);
        return false;
    }
    bool fatal = false;
    const json::Value* fmt = root.find("format");
    if (fmt == nullptr || !fmt->is_number() || fmt->as_double(0.0) != 1.0) {
        diag.error(fmt != nullptr ? *fmt : root, "\"format\" must be 1");
        fatal = true;
    }
    const json::Value* lang_v = root.find("lang");
    if (lang_v != nullptr && (!lang_v->is_string() || lang_v->as_string() != lang)) {
        diag.error(*lang_v, cat({"\"lang\" must be \"", lang, "\""}));
        fatal = true;
    }
    const json::Value* strings = root.find("strings");
    if (strings == nullptr || !strings->is_object()) {
        diag.error(strings != nullptr ? *strings : root, "\"strings\" must be an object of key -> text");
        for (const std::string& e : diag.errors()) errors.push_back(e);
        return false;
    }
    Table t;
    t.lang.assign(lang.data(), lang.size());
    t.entries.reserve(strings->size());
    for (std::size_t i = 0; i < strings->size(); ++i) {
        const json::Member& m = strings->member(i);
        if (!is_valid_id(m.key)) {
            diag.error(m.value, cat({"strings: key \"", m.key, "\" is not an id ([a-z0-9_])"}));
            continue;
        }
        if (!m.value.is_string()) {
            diag.error(m.value, cat({"strings.", m.key, ": text must be a string"}));
            continue;
        }
        if (!utf8_valid(m.value.as_string())) {
            diag.error(m.value, cat({"strings.", m.key, ": invalid UTF-8"}));
            continue;
        }
        t.entries.emplace_back(m.key, std::string(m.value.as_string()));
    }
    std::stable_sort(t.entries.begin(), t.entries.end(), key_less);
    // Duplicates: keep the last one (file order is preserved by the stable sort).
    std::vector<std::pair<std::string, std::string>> unique;
    unique.reserve(t.entries.size());
    for (std::size_t i = 0; i < t.entries.size(); ++i) {
        if (i + 1 < t.entries.size() && t.entries[i + 1].first == t.entries[i].first) {
            diag.error(root, cat({"strings: duplicate key \"", t.entries[i].first, "\""}));
            continue;
        }
        unique.push_back(std::move(t.entries[i]));
    }
    t.entries = std::move(unique);
    for (const std::string& e : diag.errors()) errors.push_back(e);
    if (fatal) return false;
    for (Table& existing : tables_) {
        if (existing.lang == t.lang) {
            existing = std::move(t);
            reported_.clear();
            return diag.ok();
        }
    }
    tables_.push_back(std::move(t));
    reported_.clear();
    return diag.ok();
}

void Loc::clear() {
    tables_.clear();
    reported_.clear();
}

void Loc::set_language(std::string_view lang) { lang_.assign(lang.data(), lang.size()); }

const Loc::Table* Loc::table(std::string_view lang) const {
    for (const Table& t : tables_) {
        if (t.lang == lang) return &t;
    }
    return nullptr;
}

const std::string* Loc::lookup(const Table& t, std::string_view key) const {
    auto it = std::lower_bound(t.entries.begin(), t.entries.end(), key,
                               [](const std::pair<std::string, std::string>& e, std::string_view k) {
                                   return std::string_view(e.first) < k;
                               });
    if (it == t.entries.end() || std::string_view(it->first) != key) return nullptr;
    return &it->second;
}

std::string_view Loc::find(std::string_view key, std::string_view lang) const {
    const Table* t = table(lang);
    if (t == nullptr) return {};
    const std::string* s = lookup(*t, key);
    return s != nullptr ? std::string_view(*s) : std::string_view();
}

bool Loc::has(std::string_view key, std::string_view lang) const {
    const Table* t = table(lang);
    return t != nullptr && lookup(*t, key) != nullptr;
}

bool Loc::has_language(std::string_view lang) const { return table(lang) != nullptr; }

std::size_t Loc::size(std::string_view lang) const {
    const Table* t = table(lang);
    return t != nullptr ? t->entries.size() : 0;
}

std::string_view Loc::get(std::string_view key) const {
    if (key.empty()) return {};
    if (const Table* t = table(lang_)) {
        if (const std::string* s = lookup(*t, key)) return *s;
    }
    // Turkish first, then any other table in load order.
    const std::string* found = nullptr;
    if (const Table* tr = table("tr")) found = lookup(*tr, key);
    for (std::size_t i = 0; found == nullptr && i < tables_.size(); ++i) found = lookup(tables_[i], key);
    bool known = false;
    for (const std::string& r : reported_) {
        if (r == key) {
            known = true;
            break;
        }
    }
    if (!known) {
        reported_.emplace_back(key);
        if (log_ != nullptr) {
            log_->warn(found != nullptr ? cat({"loc: \"", key, "\" missing in ", lang_, ", using another language"})
                                        : cat({"loc: \"", key, "\" missing in every language"}));
        }
    }
    if (found != nullptr) return *found;
    fallback_.assign("[");
    fallback_.append(key.data(), key.size());
    fallback_.push_back(']');
    return fallback_;
}

std::vector<std::string> Loc::missing_keys() const {
    std::vector<std::string> out;
    for (const Table& a : tables_) {
        for (const Table& b : tables_) {
            if (&a == &b) continue;
            for (const auto& e : a.entries) {
                if (lookup(b, e.first) == nullptr) out.push_back(cat({b.lang, ": ", e.first}));
            }
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> Loc::format_problems() const {
    std::vector<std::string> out;
    std::vector<std::string> pa;
    std::vector<std::string> pb;
    for (std::size_t i = 0; i < tables_.size(); ++i) {
        for (const auto& e : tables_[i].entries) {
            placeholders_of(e.second, pa);
            for (std::size_t j = i + 1; j < tables_.size(); ++j) {
                const std::string* other = lookup(tables_[j], e.first);
                if (other == nullptr) continue;
                placeholders_of(*other, pb);
                if (pa != pb) {
                    out.push_back(cat({e.first, ": placeholders differ between ", tables_[i].lang, " and ", tables_[j].lang}));
                }
            }
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

void Loc::format(std::string_view key, std::initializer_list<LocArg> args, std::string& out) const {
    loc_format(get(key), args.begin(), args.size(), out);
}

// ---------------------------------------------------------------- placeholders

void loc_format(std::string_view pattern, const LocArg* args, std::size_t count, std::string& out) {
    out.clear();
    std::size_t i = 0;
    while (i < pattern.size()) {
        const char c = pattern[i];
        if ((c == '{' || c == '}') && i + 1 < pattern.size() && pattern[i + 1] == c) {
            out.push_back(c);
            i += 2;
            continue;
        }
        if (c == '{') {
            const std::size_t close = pattern.find('}', i + 1);
            if (close == std::string_view::npos) {
                out.append(pattern.data() + i, pattern.size() - i);
                break;
            }
            const std::string_view name = pattern.substr(i + 1, close - i - 1);
            bool done = false;
            for (std::size_t a = 0; a < count; ++a) {
                if (args[a].name == name) {
                    out.append(args[a].value.data(), args[a].value.size());
                    done = true;
                    break;
                }
            }
            if (!done) out.append(pattern.data() + i, close - i + 1);
            i = close + 1;
            continue;
        }
        out.push_back(c);
        ++i;
    }
}

void loc_format(std::string_view pattern, std::initializer_list<LocArg> args, std::string& out) {
    loc_format(pattern, args.begin(), args.size(), out);
}

// ---------------------------------------------------------------- letter case

bool is_turkish_case(std::string_view lang) { return lang == "tr" || lang == "az"; }

std::uint32_t upper_cp(std::uint32_t cp, bool turkish) {
    if (cp == 0x69u) return turkish ? 0x130u : 0x49u;  // i
    if (cp == 0x131u) return 0x49u;                      // ı -> I
    if (cp >= 0x61u && cp <= 0x7Au) return cp - 0x20u;
    if (cp >= 0xE0u && cp <= 0xFEu && cp != 0xF7u) return cp - 0x20u;
    if (cp == 0xFFu) return 0x178u;
    if (cp >= 0x100u && cp <= 0x137u && cp != 0x130u && (cp & 1u) == 1u) return cp - 1u;
    if (cp >= 0x139u && cp <= 0x148u && (cp & 1u) == 0u) return cp - 1u;
    if (cp >= 0x14Au && cp <= 0x177u && (cp & 1u) == 1u) return cp - 1u;
    if (cp >= 0x179u && cp <= 0x17Eu && (cp & 1u) == 0u) return cp - 1u;
    if (cp == 0x17Fu) return 0x53u;  // long s
    return cp;
}

std::uint32_t lower_cp(std::uint32_t cp, bool turkish) {
    if (cp == 0x49u) return turkish ? 0x131u : 0x69u;  // I
    if (cp == 0x130u) return 0x69u;                      // İ -> i
    if (cp >= 0x41u && cp <= 0x5Au) return cp + 0x20u;
    if (cp >= 0xC0u && cp <= 0xDEu && cp != 0xD7u) return cp + 0x20u;
    if (cp == 0x178u) return 0xFFu;
    if (cp >= 0x100u && cp <= 0x137u && cp != 0x131u && (cp & 1u) == 0u) return cp + 1u;
    if (cp >= 0x139u && cp <= 0x148u && (cp & 1u) == 1u) return cp + 1u;
    if (cp >= 0x14Au && cp <= 0x177u && (cp & 1u) == 0u) return cp + 1u;
    if (cp >= 0x179u && cp <= 0x17Eu && (cp & 1u) == 1u) return cp + 1u;
    return cp;
}

void utf8_to_upper(std::string_view s, std::string_view lang, std::string& out) {
    out.clear();
    const bool tr = is_turkish_case(lang);
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    while (pos < s.size()) {
        utf8_next(s, pos, cp);
        if (cp == 0xDFu) {  // ß -> SS
            out.append("SS");
            continue;
        }
        utf8_append(out, upper_cp(cp, tr));
    }
}

void utf8_to_lower(std::string_view s, std::string_view lang, std::string& out) {
    out.clear();
    const bool tr = is_turkish_case(lang);
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    while (pos < s.size()) {
        utf8_next(s, pos, cp);
        utf8_append(out, lower_cp(cp, tr));
    }
}

// ---------------------------------------------------------------- roman numerals, clock

namespace {
struct RomanStep {
    std::int32_t value;
    const char* digits;
};
constexpr RomanStep roman_steps[] = {{1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"}, {100, "C"}, {90, "XC"}, {50, "L"},
                                     {40, "XL"},  {10, "X"},   {9, "IX"},   {5, "V"},    {4, "IV"},  {1, "I"}};
}  // namespace

std::string roman_numeral(std::int32_t n) {
    std::string out;
    if (n < 1 || n > 3999) return out;
    for (const RomanStep& step : roman_steps) {
        while (n >= step.value) {
            out.append(step.digits);
            n -= step.value;
        }
    }
    return out;
}

std::int32_t parse_roman(std::string_view s) {
    if (s.empty() || s.size() > 15) return 0;
    std::int32_t total = 0;
    std::size_t i = 0;
    while (i < s.size()) {
        bool matched = false;
        for (const RomanStep& step : roman_steps) {
            const std::string_view d(step.digits);
            if (s.substr(i, d.size()) == d) {
                total += step.value;
                i += d.size();
                matched = true;
                break;
            }
        }
        if (!matched) return 0;
    }
    // Canonical form only ("IIII", "VX" ... are rejected).
    return roman_numeral(total) == s ? total : 0;
}

void format_clock(float hour, std::string_view lang, std::string& out) {
    out.clear();
    float h = is_finite(hour) ? wrap(hour, 24.0f) : 0.0f;
    std::int32_t minutes = static_cast<std::int32_t>(std::floor(h * 60.0f + 0.5f));
    minutes = mod_pos(minutes, 24 * 60);
    const std::int32_t hh = minutes / 60;
    const std::int32_t mm = minutes % 60;
    out.push_back(static_cast<char>('0' + hh / 10));
    out.push_back(static_cast<char>('0' + hh % 10));
    out.push_back(is_turkish_case(lang) ? '.' : ':');
    out.push_back(static_cast<char>('0' + mm / 10));
    out.push_back(static_cast<char>('0' + mm % 10));
}

}  // namespace st
