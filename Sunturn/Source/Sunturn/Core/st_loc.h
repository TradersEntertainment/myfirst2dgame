// st_loc.h - localisation tables (loc/tr.json, loc/en.json). Owner: M4.
// Format: {"format": 1, "lang": "tr", "strings": {"key": "text", ...}}. Keys are ids.
// Lookup falls back: current language -> the other language -> "[key]" (and logs once).
// Turkish text is authored in its final case: the core never changes letter case of
// non-ASCII text (dotted/dotless i).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace st {

class Loc {
public:
    bool load(std::string_view lang, std::string_view file_name, std::string_view text, std::vector<std::string>& errors);
    void set_language(std::string_view lang);   // "tr" or "en"
    const std::string& language() const { return lang_; }
    // Returns the string for key in the current language with fallbacks (never empty for a
    // non-empty key). The view stays valid until the next load().
    std::string_view get(std::string_view key) const;
    bool has(std::string_view key, std::string_view lang) const;
    // Keys present in one language but not the other (validator / st_sim --check-loc).
    std::vector<std::string> missing_keys() const;

private:
    struct Table {
        std::string lang;
        std::vector<std::pair<std::string, std::string>> entries;  // sorted by key
    };
    const Table* table(std::string_view lang) const;
    std::vector<Table> tables_;
    std::string lang_ = "tr";
    mutable std::string fallback_;
};

}  // namespace st
