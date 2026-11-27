// test_data.cpp - every data file under Content/Sunturn/Data parses as strict JSON and has the
// documented top-level shape. (Semantic loading is M1's loader; this guards the samples.)
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "st_chapter.h"
#include "st_json.h"
#include "st_str.h"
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

bool load(const std::string& rel, json::Value& v) {
    std::string text;
    if (!read_file(data_root() + "/" + rel, text)) {
        ::st_test::fail(__FILE__, __LINE__, "cannot read " + rel);
        return false;
    }
    json::ParseError e;
    if (!json::parse(text, v, e)) {
        ::st_test::fail(__FILE__, __LINE__, e.format(rel));
        return false;
    }
    return true;
}

}  // namespace

ST_TEST(data_catalogues_parse) {
    const char* files[] = {"assets.json", "audio.json", "game.json", "sky_presets.json", "loc/tr.json", "loc/en.json",
                           "rigs/stick.json", "clips/stick.json"};
    for (const char* f : files) {
        json::Value v;
        if (!load(f, v)) continue;
        ST_EXPECT(v.is_object());
        ST_EXPECT(v.find("format") != nullptr);
    }
}

ST_TEST(data_loc_tables_match) {
    json::Value tr, en;
    if (!load("loc/tr.json", tr) || !load("loc/en.json", en)) return;
    const json::Value* a = tr.find("strings");
    const json::Value* b = en.find("strings");
    ST_EXPECT(a != nullptr && b != nullptr);
    if (a == nullptr || b == nullptr) return;
    ST_EXPECT_EQ(a->size(), b->size());
    for (std::size_t i = 0; i < a->size(); ++i) {
        ST_EXPECT(b->find(a->member(i).key) != nullptr);
        ST_EXPECT(utf8_valid(a->member(i).value.as_string()));
    }
}

ST_TEST(data_chapters_shape) {
    const char* chapters[] = {"chapters/sandbox.json", "chapters/calibration.json", "chapters/sandbox_hour.json"};
    const char* required[] = {"format", "id", "meta", "time", "sky", "rail", "start"};
    for (const char* c : chapters) {
        json::Value v;
        if (!load(c, v)) continue;
        for (const char* k : required) {
            if (v.find(k) == nullptr) ::st_test::fail(__FILE__, __LINE__, std::string(c) + " lacks " + k);
        }
    }
}

ST_TEST(data_sandbox_covers_every_feature) {
    // The sandbox chapter must exercise every section and every action at least once.
    json::Value v;
    if (!load("chapters/sandbox.json", v)) return;
    const char* sections[] = {"static", "props", "lights", "actors", "items", "slots", "interactables", "spots",
                              "zones", "vars", "computed", "integrators", "triggers", "scripts", "hints",
                              "puzzles", "camera", "audio", "particles", "postcard", "portals", "rides"};
    for (const char* k : sections) {
        if (v.find(k) == nullptr) ::st_test::fail(__FILE__, __LINE__, std::string("sandbox lacks section ") + k);
    }
    std::string text;
    read_file(data_root() + "/chapters/sandbox.json", text);
    // Every action of the Rules Reference, straight from the name table (new verbs included).
    for (int i = 0; i < static_cast<int>(ActionKind::Count); ++i) {
        const std::string a(action_name(static_cast<ActionKind>(i)));
        const std::string needle = std::string("\"do\": \"") + a + "\"";
        if (text.find(needle) == std::string::npos) ::st_test::fail(__FILE__, __LINE__, std::string("sandbox never uses action ") + a);
    }
    const char* kinds[] = {"\"shadow\"", "\"beam\"", "\"sequence\"", "\"gears\""};
    for (const char* k : kinds) {
        if (text.find(std::string("\"kind\": ") + k) == std::string::npos) ::st_test::fail(__FILE__, __LINE__, std::string("sandbox lacks puzzle ") + k);
    }
}

ST_TEST(data_sandbox_covers_the_hour_light) {
    // CORE_DELTA 1: every new authoring feature appears in the sandbox at least once.
    std::string text;
    if (!read_file(data_root() + "/chapters/sandbox.json", text)) {
        ::st_test::fail(__FILE__, __LINE__, "cannot read sandbox.json");
        return;
    }
    const char* needles[] = {"\"lokum_flame\": {\"from\": \"sky\"}", "\"flame\": {", "\"catch_if\"", "\"fixed\": true",
                             "\"snuff_if\"", "\"light_by\"", "\"do_lit\"", "\"do_refused\"", "\"do_snuffed\"",
                             "\"of_place\": true", "\"hour_anchor\"", "\"by\": \"here\"", "\"cycle\"", "\"blink\"",
                             "\"clock\": \"here\"", "\"room\": true", "\"per\": \"sky_forward\"", "\"while\"",
                             "\"consume\": \"return_home\"", "\"home_on_swap\": true", "\"follow\": false",
                             "\"cosmetic\": true", "\"plane\": \"xz\"", "\"hour\": {\"from\"", "\"lens\": \"dawn\"",
                             "\"spot\": \"paw\"", "\"notebook\": {", "\"hour_light\": {", "hour_at(", "in_sky(",
                             "kindle_hour"};
    for (const char* n : needles) {
        if (text.find(n) == std::string::npos) ::st_test::fail(__FILE__, __LINE__, std::string("sandbox lacks ") + n);
    }
    std::string sol;
    read_file(data_root() + "/solutions/sandbox.sol", sol);
    const char* commands[] = {"\nkindle dawn", "\nkindle sky", "\nmeet lokum", "\nmeet dawn_lamp"};
    for (const char* c : commands) {
        if (sol.find(c) == std::string::npos) ::st_test::fail(__FILE__, __LINE__, std::string("sandbox.sol lacks ") + c);
    }
}
