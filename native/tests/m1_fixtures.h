// m1_fixtures.h - shared helpers for M1's tests (catalogue, chapters, rules, puzzles, validator):
// reading the sample data, a catalogue loaded from it, chapters from JSON text, and a recording
// fake of the world (RuleHost) for the rules tests.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_rules.h"
#include "st_test.h"

namespace m1 {

inline std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

inline std::string fixture_root() {
    const char* env = std::getenv("ST_FIXTURE_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "tests/fixtures";
}

inline bool read_file(const std::string& path, std::string& out) {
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

inline st::FileLoader data_loader() {
    return [](std::string_view path, std::string& out) { return read_file(data_root() + "/" + std::string(path), out); };
}

// The real catalogue of Content/Sunturn/Data (loaded once per call; cheap enough for tests).
inline const st::Catalog& catalog() {
    static st::Catalog* c = nullptr;
    if (c == nullptr) {
        c = new st::Catalog();
        std::vector<std::string> errors, warnings;
        c->load(data_loader(), errors, warnings);
        for (const std::string& e : errors) std::fprintf(stderr, "catalog error: %s\n", e.c_str());
    }
    return *c;
}

inline bool load_sample(const std::string& id, st::Chapter& out, st::LoadResult* result = nullptr) {
    std::string text;
    if (!read_file(data_root() + "/chapters/" + id + ".json", text)) return false;
    st::LoadResult r = st::load_chapter_json("chapters/" + id + ".json", text, catalog(), out);
    if (result != nullptr) *result = r;
    return r.ok;
}

inline bool has_message(const std::vector<std::string>& list, std::string_view needle) {
    for (const std::string& s : list) {
        if (s.find(needle) != std::string::npos) return true;
    }
    return false;
}

inline std::string joined(const std::vector<std::string>& list) {
    std::string s;
    for (const std::string& e : list) {
        s.append(e);
        s.push_back('\n');
    }
    return s;
}

// Whether a comma-separated list of top-level members ("a": 1, "b": {...}) has key at depth 0.
inline bool top_level_key(const std::string& text, const std::string& key) {
    const std::string needle = "\"" + key + "\":";
    int depth = 0;
    bool in_string = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char ch = text[i];
        if (in_string) {
            if (ch == '\\') ++i;
            else if (ch == '"') in_string = false;
            continue;
        }
        if (ch == '{' || ch == '[') ++depth;
        else if (ch == '}' || ch == ']') --depth;
        else if (ch == '"') {
            if (depth == 0 && text.compare(i, needle.size(), needle) == 0) return true;
            in_string = true;
        }
    }
    return false;
}

// A minimal valid chapter; tests splice sections into it with chapter_with(). A base section
// that the extra text also gives (e.g. "time" or "start") is replaced, not duplicated.
inline std::string chapter_with(const std::string& extra) {
    const std::pair<const char*, const char*> base[] = {
        {"format", "1"},
        {"id", "\"t\""},
        {"meta", "{\"title\": \"t_title\"}"},
        {"time", "{\"mode\": \"arc\", \"arc\": [5, 8], \"start\": 6.0}"},
        {"sky", "{}"},
        {"rail", "{\"nodes\": [{\"id\": \"n0\", \"pos\": [0, 0, 0]}, {\"id\": \"n1\", \"pos\": [10, 0, 0]}], "
                 "\"segments\": [{\"id\": \"s0\", \"a\": \"n0\", \"b\": \"n1\"}]}"},
        {"start", "{\"at\": \"n0\"}"},
    };
    std::string s = "{";
    bool first = true;
    for (const auto& kv : base) {
        if (top_level_key(extra, kv.first)) continue;
        if (!first) s += ", ";
        first = false;
        s += std::string("\"") + kv.first + "\": " + kv.second;
    }
    if (!extra.empty()) s += ", " + extra;
    s += "}";
    return s;
}

inline st::LoadResult load_text(const std::string& text, st::Chapter& out) {
    return st::load_chapter_json("t.json", text, catalog(), out);
}

// ---------------------------------------------------------------- a recording fake world

struct RecordedAction {
    st::ActionKind kind;
    st::EntityRef target;
    st::StrId name;
    float f0;
    std::uint32_t task;
};

class FakeHost final : public st::RuleHost {
public:
    std::vector<RecordedAction> started;
    std::vector<std::uint32_t> cancelled;
    std::vector<std::pair<std::uint32_t, float>> tasks;  // handle, seconds left (advance() counts down)
    float task_seconds = 0.0f;                           // > 0: world actions take this long
    std::uint32_t next = 1;
    float answer = 0.0f;                                 // every world query answers this ...
    std::vector<std::pair<st::Func, float>> answers;     // ... unless a function has its own answer
    st::Index held = st::no_index;

    std::uint32_t start_action(const st::Action& a) override {
        std::uint32_t h = 0;
        if (task_seconds > 0.0f) {
            h = next++;
            tasks.emplace_back(h, task_seconds);
        }
        started.push_back(RecordedAction{a.kind, a.target, a.name, a.f0, h});
        return h;
    }
    bool task_running(std::uint32_t task) const override {
        for (const auto& t : tasks) {
            if (t.first == task) return t.second > 0.0f;
        }
        return false;
    }
    void cancel_task(std::uint32_t task) override {
        cancelled.push_back(task);
        for (auto& t : tasks) {
            if (t.first == task) t.second = 0.0f;
        }
    }
    float query(st::Func f, st::EntityRef, st::EntityRef, st::StrId, const float*, std::uint8_t) const override {
        for (const auto& a : answers) {
            if (a.first == f) return a.second;
        }
        return answer;
    }
    void advance(float dt) {
        for (auto& t : tasks) t.second -= dt;
    }
    std::size_t count(st::ActionKind k) const {
        std::size_t n = 0;
        for (const RecordedAction& r : started) n += r.kind == k ? 1u : 0u;
        return n;
    }
};

}  // namespace m1
