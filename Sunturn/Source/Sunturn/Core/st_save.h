// st_save.h - the save file: one JSON text blob produced and consumed by the core; the
// platform only stores it (Saved/SunturnSave.json). Owner: M4. Format: DATA_FORMATS 7.
//
// Versioned ("format": 1). Tolerant: unknown fields are ignored, missing ones take defaults,
// out-of-range values are clamped, a field of the wrong type is reported and defaulted. A file
// that is not JSON, not an object or from a newer format is reported; whatever settings can
// be read are kept and the rest is fresh. Never crashes, never throws, never reads out of
// bounds (fuzzed in native/tests/test_save.cpp).
//
// The chapter checkpoint snapshot is World + Rules state (CORE_ARCHITECTURE 7.5): SaveData keeps
// it as a JSON value; ChapterSnapshot is its typed form with the hour-light fields (flames with
// hour, kindle serial and reach). Never saved: the hysteresis memory, the dwell, binding
// smoothing, the rim selection, a hint walk, an open notebook page (K2).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_platform.h"

namespace st {

constexpr std::int32_t save_format = 1;

struct SaveData {
    std::int32_t format = save_format;
    Settings settings;
    bool language_chosen = false;           // the first-run language choice was made
    std::vector<std::string> completed;     // chapter ids in completion order
    std::vector<std::string> lenses;        // lens ids
    std::vector<std::string> postcards;     // chapter ids whose postcard is in the journal
    std::vector<std::string> sketches;      // journal sketch ids unlocked
    std::vector<std::string> crossed;       // chapter ids whose Söz Lale crossed through (NOTEBOOK)
    std::string chapter;                    // current chapter ("" = none)
    std::string checkpoint;                 // last checkpoint id in that chapter
    json::Value snapshot;                   // chapter state at that checkpoint (null = none)
};

std::string save_to_text(const SaveData& s);
// Returns false when text is not a valid save; out then holds defaults (with whatever
// settings could be read). Problems are appended to errors (also on success: warnings for
// fields that were defaulted). Empty text is a fresh game: returns false, no error.
bool save_from_text(std::string_view text, SaveData& out, std::vector<std::string>& errors);

// Settings sanitised in place: language / voice_language in {"tr", "en"} (else "tr"),
// quality 1..4, volumes finite and in 0..1. Returns true if anything changed.
bool sanitize_settings(Settings& s);
// Settings <-> JSON (the "settings" object of the save).
json::Value settings_to_json(const Settings& s);
void settings_from_json(const json::Value& v, Settings& out, std::vector<std::string>& errors);

// ---- the checkpoint snapshot, typed (DATA_FORMATS 7) ----

// One flame's state. In JSON: {"hour": h, "serial": n, "reach": r} or null when out.
struct SaveFlame {
    bool lit = false;
    float hour = 0.0f;            // [0, 24)
    std::uint64_t serial = 0;     // kindle serial (R2.2: larger = younger = gives)
    float reach = -1.0f;          // current reach in m; < 0 = the data default
};

struct SaveItem {
    std::string id;
    std::string where;            // "held", "home", a slot id, "x,y,z" ... (the world's words)
    bool has_flame = false;       // the item has a flame block (then flame is meaningful)
    SaveFlame flame;
};

struct SaveLale {
    std::string seg;              // rail segment id ("" = unknown); movement is UNDER REDESIGN
    float s = 0.0f;
    float facing = 1.0f;          // +1 / -1
    bool has_pos = false;         // free position (the action layer), scene space
    Vec3 pos;
    std::string holding;          // item id or ""
};

struct SaveLokum {
    std::string mode = "follow";  // follow / pack / sent / stay ... (the world's words)
    std::string seg;
    float s = 0.0f;
    std::string spot;             // paw mark id when sent / settled
    SaveFlame flame;
};

struct ChapterSnapshot {
    float t = 0.0f;               // continuous chapter time
    std::vector<std::pair<std::string, float>> vars;
    std::vector<std::pair<std::string, std::int32_t>> fired;
    std::vector<std::pair<std::string, std::int32_t>> used;
    std::vector<std::string> scripts_done;
    SaveLale lale;
    SaveLokum lokum;
    std::vector<std::pair<std::string, SaveFlame>> flames;      // flame props by id
    std::vector<SaveItem> items;
    std::vector<std::pair<std::string, std::string>> slots;     // slot id -> item id ("" = empty)
    std::vector<std::pair<std::string, std::string>> poses;     // prop id -> pose
    std::vector<std::pair<std::string, std::string>> actors;    // actor id -> mode
};

json::Value save_flame_to_json(const SaveFlame& f);
// null / absent -> out; legacy `true` (format 1 "lokum": {"flame": true}) -> lit at
// fallback_hour, serial 0; an object -> its fields (hour wrapped into [0, 24), serial >= 0,
// reach >= 0 or default). Returns false (and an out flame) for anything else.
bool save_flame_from_json(const json::Value* v, float fallback_hour, SaveFlame& out);

json::Value snapshot_to_json(const ChapterSnapshot& s);
// Tolerant: always fills out (defaults for what is missing or malformed); returns false and
// appends warnings when something had to be defaulted.
bool snapshot_from_json(const json::Value& v, ChapterSnapshot& out, std::vector<std::string>& warnings);

}  // namespace st
