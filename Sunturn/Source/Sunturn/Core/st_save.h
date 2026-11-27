// st_save.h - the save file: one JSON text blob produced and consumed by the core; the
// platform only stores it (Saved/SunturnSave.json). Owner: M4. Format: DATA_FORMATS.md "Save".
// Unknown fields are ignored (forward compatible); a corrupt save is reported and replaced by
// a fresh one (settings kept if they parse).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_json.h"
#include "st_platform.h"

namespace st {

struct SaveData {
    std::int32_t format = 1;
    Settings settings;
    std::vector<std::string> completed;     // chapter ids in completion order
    std::vector<std::string> lenses;        // lens ids
    std::vector<std::string> postcards;     // chapter ids whose postcard is in the journal
    std::vector<std::string> sketches;      // journal sketch ids unlocked
    std::string chapter;                    // current chapter ("" = none)
    std::string checkpoint;                 // last checkpoint id in that chapter
    json::Value snapshot;                   // chapter state at that checkpoint (World + Rules)
};

std::string save_to_text(const SaveData& s);
// Returns false when text is not a valid save; out then holds defaults (with whatever
// settings could be read).
bool save_from_text(std::string_view text, SaveData& out, std::vector<std::string>& errors);

}  // namespace st
