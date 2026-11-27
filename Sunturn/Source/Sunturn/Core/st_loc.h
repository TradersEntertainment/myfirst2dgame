// st_loc.h - localisation tables (loc/tr.json, loc/en.json) and the language helpers of the
// UI. Owner: M4. Format (DATA_FORMATS 3.5): {"format": 1, "lang": "tr", "strings": {"key": "text"}}.
// Keys are ids. Lookup falls back: current language -> Turkish -> any other loaded language ->
// "[key]" (each missing key is logged once). Turkish first: Turkish is the fallback language.
//
// Letter case: text is authored in its final case. The only case change the core makes is for
// titles set in capitals (the arrival card), and it is done with the explicit table below,
// never with locale functions: in Turkish i -> İ and ı -> I (and back), elsewhere i -> I.
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_log.h"

namespace st {

// One {name} placeholder value for loc_format.
struct LocArg {
    std::string_view name;
    std::string_view value;
};

class Loc {
public:
    // Parses one table and adds it (a second load of the same language replaces it). Returns
    // false on a parse or format error; the table is then not added. Duplicate keys: the last
    // one wins and an error is reported (the table is still added).
    bool load(std::string_view lang, std::string_view file_name, std::string_view text, std::vector<std::string>& errors);
    void clear();
    void set_log(Log* log) { log_ = log; }
    void set_language(std::string_view lang);   // "tr" or "en" (any loaded language works)
    const std::string& language() const { return lang_; }
    // The string for key in the current language with fallbacks (never empty for a non-empty
    // key). The view stays valid until the next load() / clear().
    std::string_view get(std::string_view key) const;
    // The string in one language only; empty view when absent (no fallback, no logging).
    std::string_view find(std::string_view key, std::string_view lang) const;
    bool has(std::string_view key, std::string_view lang) const;
    bool has_language(std::string_view lang) const;
    // Keys present in one language but not in another ("en: key" / "tr: key"), sorted.
    std::vector<std::string> missing_keys() const;
    // Strings whose {placeholders} differ between languages, or that are not valid UTF-8.
    std::vector<std::string> format_problems() const;
    // get(key) with {name} placeholders substituted (loc_format).
    void format(std::string_view key, std::initializer_list<LocArg> args, std::string& out) const;
    std::size_t size(std::string_view lang) const;

private:
    struct Table {
        std::string lang;
        std::vector<std::pair<std::string, std::string>> entries;  // sorted by key
    };
    const Table* table(std::string_view lang) const;
    const std::string* lookup(const Table& t, std::string_view key) const;
    std::vector<Table> tables_;
    std::string lang_ = "tr";
    Log* log_ = nullptr;
    mutable std::string fallback_;
    mutable std::vector<std::string> reported_;   // keys already logged as missing
};

// Replaces every {name} in pattern by the value of the argument with that name; "{{" and "}}"
// are literal braces; unknown names stay as written ("{name}"); an unclosed brace is copied.
// out is cleared first (its capacity is kept).
void loc_format(std::string_view pattern, const LocArg* args, std::size_t count, std::string& out);
void loc_format(std::string_view pattern, std::initializer_list<LocArg> args, std::string& out);

// ---- Letter case by explicit table (Basic Latin, Latin-1, Latin Extended-A, ß) ----
// lang "tr" (and "az"): i <-> İ, ı <-> I. Other languages: i <-> I, ı -> I, İ -> i.
// Other code points are copied unchanged; invalid UTF-8 becomes U+FFFD.
std::uint32_t upper_cp(std::uint32_t cp, bool turkish);
std::uint32_t lower_cp(std::uint32_t cp, bool turkish);
bool is_turkish_case(std::string_view lang);
void utf8_to_upper(std::string_view s, std::string_view lang, std::string& out);
void utf8_to_lower(std::string_view s, std::string_view lang, std::string& out);

// Roman numerals 1..3999 ("XII"); anything else gives "".
std::string roman_numeral(std::int32_t n);
// Parses an upper-case roman numeral in canonical form; 0 when it is not one.
std::int32_t parse_roman(std::string_view s);

// Wall-clock form of an hour (any real; wrapped into [0, 24)), rounded to the minute:
// "05.17" in Turkish (the book's own notation), "05:17" otherwise.
void format_clock(float hour, std::string_view lang, std::string& out);

}  // namespace st
