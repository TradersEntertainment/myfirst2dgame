// test_loc.cpp - M4: localisation tables, fallback, placeholders, Turkish letter case, roman
// numerals, the clock form, and coverage of the shipped loc/tr.json and loc/en.json.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "st_loc.h"
#include "st_log.h"
#include "st_test.h"

using namespace st;

namespace {

std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

Loc two_tables() {
    Loc loc;
    std::vector<std::string> errors;
    ST_EXPECT(loc.load("tr", "tr.json",
                       R"({"format": 1, "lang": "tr", "strings": {"a": "bir", "only_tr": "yalnız", "greet": "Merhaba {name}, saat {hour}."}})",
                       errors));
    ST_EXPECT(loc.load("en", "en.json", R"({"format": 1, "lang": "en", "strings": {"a": "one", "only_en": "alone", "greet": "Hello {name}, it is {hour}."}})",
                       errors));
    ST_EXPECT(errors.empty());
    return loc;
}

}  // namespace

ST_TEST(loc_lookup_and_fallback) {
    Loc loc = two_tables();
    loc.set_language("tr");
    ST_EXPECT_STR(loc.get("a"), "bir");
    loc.set_language("en");
    ST_EXPECT_STR(loc.get("a"), "one");
    // missing in English: Turkish first
    ST_EXPECT_STR(loc.get("only_tr"), "yalnız");
    // missing in Turkish: any other table
    loc.set_language("tr");
    ST_EXPECT_STR(loc.get("only_en"), "alone");
    // missing everywhere: [key], never empty
    ST_EXPECT_STR(loc.get("nope"), "[nope]");
    ST_EXPECT(loc.get("").empty());
    ST_EXPECT(loc.has("a", "en"));
    ST_EXPECT(!loc.has("only_tr", "en"));
    ST_EXPECT(loc.find("only_tr", "en").empty());
    const std::vector<std::string> miss = loc.missing_keys();
    ST_EXPECT_EQ(miss.size(), std::size_t(2));
    ST_EXPECT_STR(miss[0], "en: only_tr");
    ST_EXPECT_STR(miss[1], "tr: only_en");
}

ST_TEST(loc_missing_key_logged_once) {
    Loc loc = two_tables();
    Log log;
    std::int32_t warnings = 0;
    log.set_sink([&warnings](LogLevel level, std::string_view) {
        if (level == LogLevel::Warn) ++warnings;
    });
    loc.set_log(&log);
    loc.set_language("en");
    for (int i = 0; i < 10; ++i) loc.get("nope");
    for (int i = 0; i < 10; ++i) loc.get("only_tr");
    ST_EXPECT_EQ(warnings, 2);
}

ST_TEST(loc_malformed_tables) {
    Loc loc;
    std::vector<std::string> errors;
    ST_EXPECT(!loc.load("tr", "x.json", "{not json", errors));
    ST_EXPECT(!errors.empty());
    errors.clear();
    ST_EXPECT(!loc.load("tr", "x.json", R"([1, 2])", errors));
    errors.clear();
    ST_EXPECT(!loc.load("tr", "x.json", R"({"format": 2, "lang": "tr", "strings": {}})", errors));
    errors.clear();
    ST_EXPECT(!loc.load("tr", "x.json", R"({"format": 1, "lang": "en", "strings": {}})", errors));  // wrong lang
    errors.clear();
    ST_EXPECT(!loc.load("tr", "x.json", R"({"format": 1, "lang": "tr", "strings": 3})", errors));
    errors.clear();
    // bad entries are reported and skipped; the rest of the table loads
    ST_EXPECT(!loc.load("tr", "x.json", R"({"format": 1, "lang": "tr", "strings": {"ok": "evet", "Bad Key": "x", "num": 3, "two": "iki"}})",
                        errors));
    ST_EXPECT(errors.size() >= 2);
    loc.set_language("tr");
    ST_EXPECT_STR(loc.get("ok"), "evet");
    ST_EXPECT_STR(loc.get("two"), "iki");
    ST_EXPECT_STR(loc.get("num"), "[num]");
    ST_EXPECT_EQ(loc.size("tr"), std::size_t(2));
    // duplicate keys: reported, never a crash (the strict JSON parser may refuse the file)
    errors.clear();
    Loc dup;
    ST_EXPECT(!dup.load("tr", "d.json", R"({"format": 1, "lang": "tr", "strings": {"k": "1", "k": "2"}})", errors));
    ST_EXPECT(!errors.empty());
    // a reload replaces the table
    errors.clear();
    ST_EXPECT(loc.load("tr", "x.json", R"({"format": 1, "lang": "tr", "strings": {"ok": "tamam"}})", errors));
    ST_EXPECT_STR(loc.get("ok"), "tamam");
}

ST_TEST(loc_placeholders) {
    Loc loc = two_tables();
    std::string out;
    loc.set_language("tr");
    loc.format("greet", {{"name", "Lale"}, {"hour", "05.17"}}, out);
    ST_EXPECT_STR(out, "Merhaba Lale, saat 05.17.");
    loc_format("{a}{{b}}{c", {{"a", "x"}}, out);
    ST_EXPECT_STR(out, "x{b}{c");
    loc_format("{unknown} stays", {{"a", "x"}}, out);
    ST_EXPECT_STR(out, "{unknown} stays");
    loc_format("", {}, out);
    ST_EXPECT(out.empty());
    ST_EXPECT(loc.format_problems().empty());
    std::vector<std::string> errors;
    Loc bad;
    bad.load("tr", "tr", R"({"format": 1, "lang": "tr", "strings": {"k": "{a} {b}"}})", errors);
    bad.load("en", "en", R"({"format": 1, "lang": "en", "strings": {"k": "{a}"}})", errors);
    ST_EXPECT_EQ(bad.format_problems().size(), std::size_t(1));
}

ST_TEST(loc_turkish_case_by_table) {
    std::string out;
    utf8_to_upper("Saatli", "tr", out);
    ST_EXPECT_STR(out, "SAATLİ");
    utf8_to_upper("Saatli", "en", out);
    ST_EXPECT_STR(out, "SAATLI");
    utf8_to_upper("ışık iğne çöğüş", "tr", out);
    ST_EXPECT_STR(out, "IŞIK İĞNE ÇÖĞÜŞ");
    utf8_to_upper("Balonların Vadisi", "tr", out);
    ST_EXPECT_STR(out, "BALONLARIN VADİSİ");
    utf8_to_upper("Kapadokya · Yatsı — Straße", "tr", out);
    ST_EXPECT_STR(out, "KAPADOKYA · YATSI — STRASSE");
    utf8_to_lower("IŞIK İĞNE", "tr", out);
    ST_EXPECT_STR(out, "ışık iğne");
    utf8_to_lower("ISTANBUL İZMİR", "en", out);
    ST_EXPECT_STR(out, "istanbul izmir");
    utf8_to_upper("Shōkei Jiří Věra", "en", out);
    ST_EXPECT_STR(out, "SHŌKEI JIŘÍ VĚRA");
    // round trip over every Latin-1 / Latin Extended-A lower-case letter
    for (std::uint32_t cp = 0xE0u; cp < 0x180u; ++cp) {
        const std::uint32_t up = upper_cp(cp, false);
        if (up != cp && cp != 0x131u && cp != 0x17Fu && cp != 0x69u) ST_EXPECT_EQ(lower_cp(up, false), cp);
    }
    // invalid UTF-8 never crashes; it becomes U+FFFD
    utf8_to_upper(std::string_view("a\xFF" "b", 3), "tr", out);
    ST_EXPECT_STR(out, "A\xEF\xBF\xBD" "B");
}

ST_TEST(loc_roman_numerals) {
    ST_EXPECT_STR(roman_numeral(1), "I");
    ST_EXPECT_STR(roman_numeral(4), "IV");
    ST_EXPECT_STR(roman_numeral(9), "IX");
    ST_EXPECT_STR(roman_numeral(12), "XII");
    ST_EXPECT_STR(roman_numeral(1994), "MCMXCIV");
    ST_EXPECT_STR(roman_numeral(3999), "MMMCMXCIX");
    ST_EXPECT(roman_numeral(0).empty());
    ST_EXPECT(roman_numeral(-3).empty());
    ST_EXPECT(roman_numeral(4000).empty());
    for (std::int32_t i = 1; i < 4000; ++i) ST_EXPECT_EQ(parse_roman(roman_numeral(i)), i);
    ST_EXPECT_EQ(parse_roman("IIII"), 0);
    ST_EXPECT_EQ(parse_roman("VX"), 0);
    ST_EXPECT_EQ(parse_roman("xii"), 0);
    ST_EXPECT_EQ(parse_roman(""), 0);
}

ST_TEST(loc_clock_form) {
    std::string out;
    format_clock(5.283f, "tr", out);
    ST_EXPECT_STR(out, "05.17");
    format_clock(5.283f, "en", out);
    ST_EXPECT_STR(out, "05:17");
    format_clock(18.7833f, "tr", out);
    ST_EXPECT_STR(out, "18.47");
    format_clock(6.083f, "en", out);
    ST_EXPECT_STR(out, "06:05");
    format_clock(25.5f, "en", out);  // continuous time wraps
    ST_EXPECT_STR(out, "01:30");
    format_clock(-0.5f, "en", out);
    ST_EXPECT_STR(out, "23:30");
    format_clock(23.999f, "en", out);  // rounds to the minute, wraps at midnight
    ST_EXPECT_STR(out, "00:00");
    format_clock(std::nanf(""), "en", out);
    ST_EXPECT_STR(out, "00:00");
}

ST_TEST(loc_shipped_tables_cover_each_other_and_the_ui) {
    Loc loc;
    std::vector<std::string> errors;
    for (const char* lang : {"tr", "en"}) {
        std::string text;
        ST_EXPECT(read_file(data_root() + "/loc/" + lang + ".json", text));
        ST_EXPECT(loc.load(lang, lang, text, errors));
    }
    for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, e);
    for (const std::string& m : loc.missing_keys()) ::st_test::fail(__FILE__, __LINE__, "loc coverage: " + m);
    for (const std::string& m : loc.format_problems()) ::st_test::fail(__FILE__, __LINE__, m);
    // every key the UI draws exists in both languages
    const char* ui_keys[] = {"menu_continue", "menu_language", "menu_voice_language", "menu_subtitles", "menu_quality",
                             "menu_volume_master", "menu_volume_music", "menu_volume_ambience", "menu_volume_sfx",
                             "menu_volume_voice", "menu_quit", "menu_on", "menu_off", "menu_quality_1", "menu_quality_2",
                             "menu_quality_3", "menu_quality_4", "menu_quit_confirm", "menu_yes", "menu_no",
                             "menu_hint_select", "menu_hint_back", "menu_hint_close", "menu_lang_tr", "menu_lang_en",
                             "journal_map", "journal_pages", "journal_postcards", "journal_lenses", "journal_yet_to_come",
                             "journal_hint_pages", "lens_dawn", "lens_noon", "lens_blue_hour", "lens_evening", "lens_midnight",
                             "ctl_move", "ctl_jump", "ctl_strike", "ctl_interact", "ctl_companion", "ctl_astrolabe", "ctl_turn",
                             "ctl_choose"};
    for (const char* k : ui_keys) {
        if (!loc.has(k, "tr") || !loc.has(k, "en")) ::st_test::fail(__FILE__, __LINE__, std::string("UI key missing: ") + k);
    }
}
