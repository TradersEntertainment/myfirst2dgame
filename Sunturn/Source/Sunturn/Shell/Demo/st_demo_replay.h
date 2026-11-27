// st_demo_replay.h - replay records of the light maquette ("Saat Bahcesi"): the scripted play-through
// of native/demo/demo_tool, written as the exact stdemo::Input of every Game::update call, so that
// the real engine can play the same play-through unattended and check itself against it.
// Brief: docs/handoff/briefs/demo1_replay.md. Format: native/demo/README.md and the comment block at
// the top of every record (Sunturn/Content/Sunturn/Data/probe_demo_replay.txt).
//
// Portable C++17/20 (TECH_SPEC 4.1), like st_demo.h: standard library only, no exceptions / RTTI /
// locale functions / macros. Errors are values (ReplayError, with the line number). Nothing here
// allocates per update once a record is loaded (input_at, ReplayEventCheck::compare_update, replay_digest).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_demo.h"

namespace stdemo {

constexpr std::int32_t replay_format = 1;
constexpr std::int32_t replay_max_mismatches = 16;   // mismatching events kept for the log (all are counted)
constexpr float replay_engine_hour_tolerance = 0.001f; // hours (3.6 s): events compared in the engine build

// A stretch of updates with the same dt and the same input ("for count updates: these values").
struct ReplayRun {
    std::uint32_t first = 0;   // index of its first update (0-based)
    std::uint32_t count = 0;
    float dt = 0.0f;
    Input in;
};

// A named capture point: taken when `at` updates have been applied (0 = the start, before any).
struct ReplayMark {
    std::uint32_t at = 0;
    std::string name;
    std::uint64_t digest = 0;  // replay_digest() at that moment
};

// One event the game emitted during update number `update` (0-based), as Frame::events reports it.
struct ReplayEvent {
    std::uint32_t update = 0;
    EventKind kind = EventKind::Kindled;
    std::int32_t flame = -1;
    std::int32_t from = -1;
    std::int32_t index = -1;
    std::int32_t flag = 0;
    float hour = 0.0f;
};

struct ReplayError {
    std::int32_t line = 0;     // 1-based line of the record; 0 = not tied to one line
    std::string message;
};

struct Replay {
    std::string config;        // "defaults": recorded with default_config() (== probe_demo.json "garden")
    std::string start_state;   // the authored state the play-through starts from (Game::set_state)
    std::vector<ReplayRun> runs;
    std::vector<ReplayMark> marks;     // in order of `at` (several may share one `at`)
    std::vector<ReplayEvent> events;   // in order of `update`, then as emitted
    std::uint32_t update_count = 0;
    std::uint64_t final_digest = 0;

    // The dt and input of update k (0-based). False when k >= update_count. No allocation.
    bool input_at(std::uint32_t k, float& dt, Input& in) const;
    // Index of the first mark taken after `at` updates, or -1; marks sharing `at` follow it.
    std::int32_t first_mark_at(std::uint32_t at) const;
};

// Parses a record. False: `err` says why, with the line number (no partial result is meant to be used).
bool parse_replay(std::string_view text, Replay& out, ReplayError& err);

// The digest of the state as the game exposes it in its frame: flames (exists, lit, hour, serial),
// Lokum staying (who holds his flame where) and the taper's state (in the tin / held unlit / held lit),
// Lale's and Lokum's positions rounded to a millimetre, the sky hour and every hour rounded to a
// thousandth of an hour, every thing's state and owner, the guide ticks, the prompts, the step count.
// FNV-1a 64 over those integers (little-endian bytes). Nothing about light, motes or the camera:
// the PC helper tunes light values without breaking the record.
std::uint64_t replay_digest(const Frame& f);
std::uint64_t replay_digest(const Game& game);

std::string replay_hex(std::uint64_t v);            // 16 lower-case hex digits
std::string_view event_kind_name(EventKind k);       // "kindled", "put_out", ... (the record's words)

// Builds a record while a driver plays: call record() after every Game::update, mark() at the
// capture points, then text() for the whole file.
class ReplayRecorder {
public:
    void set_about(std::string_view line) { about_ = std::string(line); }
    void record(float dt, const Input& in, const Frame& after);
    void mark(std::string_view name, const Game& game);
    std::uint32_t update_count() const { return updates_; }
    std::string text(const Game& game) const;   // `game`: the final state (its digest ends the record)

private:
    std::string about_;
    std::vector<ReplayRun> runs_;
    std::vector<ReplayEvent> events_;
    std::vector<ReplayMark> marks_;
    std::uint32_t updates_ = 0;
};

// One expected/actual event pair that differs (or one side missing).
struct ReplayMismatch {
    std::uint32_t update = 0;
    std::int32_t expected_index = -1;   // index into Replay::events, -1: an extra event
    bool has_expected = false;
    bool has_got = false;
    ReplayEvent expected;
    ReplayEvent got;
};

// Compares the events of each update with the expected ones, in order. No allocation per check.
class ReplayEventCheck {
public:
    void reset(const Replay& replay, float hour_tolerance);
    // The events of update `update` (0-based), read from the frame after that update. Call it for
    // every update in order.
    void compare_update(std::uint32_t update, const Frame& after);
    // Counts the expected events of updates that were never checked as missing.
    void finish();

    std::int32_t expected_total() const { return expected_total_; }
    std::int32_t matched() const { return matched_; }
    std::int32_t mismatch_count() const { return mismatch_count_; }   // pairs that differ + extra + missing
    std::int32_t stored() const { return stored_; }                   // at most replay_max_mismatches
    const ReplayMismatch& mismatch_at(std::int32_t i) const { return mismatches_[static_cast<std::size_t>(i)]; }

private:
    void add(const ReplayMismatch& m);
    const Replay* replay_ = nullptr;
    float tolerance_ = 0.0f;
    std::size_t cursor_ = 0;
    std::int32_t expected_total_ = 0;
    std::int32_t matched_ = 0;
    std::int32_t mismatch_count_ = 0;
    std::int32_t stored_ = 0;
    std::array<ReplayMismatch, replay_max_mismatches> mismatches_ = {};
};

bool replay_events_equal(const ReplayEvent& a, const ReplayEvent& b, float hour_tolerance);
// One line describing an event (for logs): "kindled flame 0 from -1 index -1 flag 0 hour 18.7500".
std::string replay_event_text(const ReplayEvent& e);
ReplayEvent replay_event_from(std::uint32_t update, const Event& e);

// The whole replay at once (native tests, tools): game.set_state(start_state), every update with the
// recorded dt and input, mark digests, events and the final digest compared.
struct ReplayResult {
    bool started = false;               // the start state exists
    std::uint32_t updates = 0;
    std::int32_t marks_ok = 0;
    std::int32_t marks_bad = 0;
    std::int32_t first_bad_mark = -1;   // index into Replay::marks
    std::int32_t events_matched = 0;
    std::int32_t events_expected = 0;
    std::int32_t event_mismatches = 0;
    std::uint64_t final_digest = 0;
    bool final_ok = false;
    bool ok() const { return started && marks_bad == 0 && event_mismatches == 0 && final_ok; }
};
ReplayResult run_replay(const Replay& replay, Game& game, float hour_tolerance);

// The number and line helpers of this format, shared with the feel lab's records (st_feel_lab.cpp,
// "sunturn_feel_replay"), so both formats write and read numbers the same way: a float is a small
// integer or 'x' + its 8 hex digits, a digest 16 hex digits, a name a-z 0-9 _ (at most 48).
namespace replay_detail {
std::uint32_t float_bits(float v);
float bits_float(std::uint32_t u);
void put_uint(std::string& s, std::uint64_t v);
void put_int(std::string& s, std::int64_t v);
void put_float(std::string& s, float v);
void put_hex64(std::string& s, std::uint64_t v);
struct Tokens {
    std::array<std::string_view, 12> t = {};
    std::size_t n = 0;
    bool too_many = false;
};
Tokens tokenize(std::string_view line);
bool read_u32(std::string_view s, std::uint32_t& out);
bool read_i32(std::string_view s, std::int32_t& out);
bool read_float(std::string_view s, float& out);
bool read_hex64(std::string_view s, std::uint64_t& out);
bool valid_name(std::string_view s);
}  // namespace replay_detail

}  // namespace stdemo
