// st_validate.h - chapter validator: the structural proof that a chapter cannot softlock, and the
// hour-light obligations V1..V18. Owner: M1. Used by native/build/st_validate_data (and
// pipeline/validate_data.py), st_sim --validate, and Game::load_chapter (errors block loading in
// development builds, warnings are logged).
//
// Structure (DATA_FORMATS 6.1):
//  1. One id namespace; every reference resolves (done by the loader).
//  2. Rail: every node reachable from the start with all gates open (portals and rides count).
//  3. Time: hour windows of between(hour, ...) lie in [0, 24] (warning).
//  4. Items: every item needed by an interactable or accepted by a gear peg has a source (a home,
//     a give / place_item action); a consumed item needed by two interactables (warning).
//  5. Gates: segment open_if classified (open / time-only / latch / re-closable state). A
//     re-closable gate between the start and a needed thing is a "possible strand" (warning).
//  6. Completion: some action list contains "complete" and is reachable from a trigger,
//     interactable, slot, portal, ride or the notebook.
// Hour-light (DATA_FORMATS 6.2; CORE_DELTA 5): V1..V18. Every message starts with its code
// ("V7: ..."). D1..D5 are st_sim's (dynamic).
//
// THE STAND SET (UNDER REDESIGN with docs/design/ACTION.md): every obligation that asks where
// Lale can stand (V3, V7's hand flame, V8, V14, V18) reads a StandSet supplied from outside. Today
// rail_stand_set() samples every segment Lale may use every 0.25 m; a platforming movement model
// supplies its own (reachable ground under its physics) and nothing else here changes.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "st_chapter.h"
#include "st_math.h"
#include "st_platform.h"
#include "st_types.h"

namespace st {

class Catalog;

struct ValidationReport {
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    bool ok() const { return errors.empty(); }
};

// Where Lale can stand (her root), with connectivity under two assumptions about state gates.
// region_open: connected component with every gate open (structure: what exists at all).
// region_kept: connected component when every RE-CLOSABLE state gate is closed and every other
// gate (none, time-only, latch) open: places that stay connected whatever she does (V3).
// -1 = not reachable under that assumption.
struct StandPoint {
    Vec3 pos;
    Index segment = no_index;            // rail model: the segment and arc length (informative)
    float s = 0.0f;
    std::int32_t region_open = -1;
    std::int32_t region_kept = -1;
};
struct StandSet {
    std::vector<StandPoint> points;
    std::int32_t start_region_open = -1;  // the region of the start position
    std::int32_t start_region_kept = -1;
};

// Today's provider: every segment the player may walk (who includes the player, kind not ride /
// hidden) sampled every spacing metres, regions from rail connectivity (portals and rides join
// their ends). Only points reachable from the start with all gates open get a region.
StandSet rail_stand_set(const Chapter& chapter, float spacing = 0.25f);

// Validates with the rail stand set.
ValidationReport validate_chapter(const Chapter& chapter, const Catalog& catalog);
// Validates with a stand set from another movement model.
ValidationReport validate_chapter(const Chapter& chapter, const Catalog& catalog, const StandSet& stand);

// Catalogue-level obligations (DATA_FORMATS 3.1, CORE_DELTA 1.1): the hour bands tile the 24 h
// circle, every lens colour equals its band's colour, every band's hour voice and the lens notes
// exist in audio.json (warnings for missing sounds), the chapter order names known lenses.
ValidationReport validate_catalog(const Catalog& catalog);

// True when the expression depends only on hour / t / sun / moon and on computed variables
// that themselves are time-only (no plain variables, no world queries).
bool expr_is_time_only(const Chapter& chapter, ExprId e);

class Loc;
// The chapter's references to data outside it (DATA_FORMATS 6.1, R1..R3; warnings while
// placeholders are allowed): R1 every rig (player, companion, actors) can be read; R2 every clip
// named by actor_play / lale_play / lokum_play, a schedule's clip and idle list, an actor's idle
// list, a reaction, an interactable's clip and a ride's lale_clip / lokum_clip exists in that
// rig's clip set; R3 meta.title / meta.place, captions and notebook lines exist in loc/tr.json
// (loc == nullptr skips R3). Used by st_sim --validate and st_validate_data.
void check_chapter_references(const Chapter& chapter, const Catalog& catalog, const FileLoader& loader, const Loc* loc,
                              std::vector<std::string>& warnings);

// Rail reachability from a start segment for who, through segments that segment_open allows
// (nullptr = all gates open); portals and rides join their ends (player). Returns a per-node flag.
std::vector<bool> reachable_nodes(const Chapter& chapter, Index start_segment, Who who,
                                  const std::vector<bool>* segment_open);

// Gate class of a segment's open_if (rule 5, V3, V11).
enum class GateClass : std::uint8_t { Open, Time, Latch, Reclosable };
GateClass gate_class(const Chapter& chapter, Index segment);

}  // namespace st
