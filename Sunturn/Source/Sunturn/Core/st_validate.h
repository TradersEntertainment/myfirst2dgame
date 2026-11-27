// st_validate.h - chapter validator: the structural proof that a chapter cannot softlock.
// Owner: M1. Used by st_sim --validate, by Game::load_chapter (errors block loading in
// development builds, warnings are logged) and by the pipeline.
//
// Checks (DATA_FORMATS.md "Validator"):
//  1. One id namespace; every reference resolves (done by the loader).
//  2. Rail: every node reachable from the start with all gates open; every portal paired;
//     ride paths are consecutive; companion-only segments start at a node the player can reach.
//  3. Time: arc_lo < arc_hi <= arc_lo + 24; start and goal inside the arc; every hour window
//     used by a hour track / between() bound lies in [0, 24] (else warning).
//  4. Items: every item that is needed (interactable needs, slot accepts used by a puzzle) has
//     a source (home or a give / place_item action); a consumed item is needed by exactly the
//     interactables that consume it; items never start on drop:false segments.
//  5. Gates: each segment gate (open_if) is classified as time-only (depends only on hour/t and
//     computed variables of them) or state-dependent. A state-dependent gate that can become
//     false again after being true (its variables are written by more than one action, or by a
//     rearm trigger) must not separate any item home / slot / interactable needed later from
//     the start -> warning "possible strand".
//  6. Completion: some action list contains "complete"; it is reachable from a trigger or
//     interactable.
//  7. Solution script exists (file present).
// The dynamic half of the proof is st_sim: the solution playthrough and the random soak.
//  8. Hour-light obligations V1..V18 of docs/design/CORE_DELTA.md 5 (DATA_FORMATS 6.2). Each
//     message starts with its code ("V7: ...") so tools and tests can match it. The dynamic
//     obligations D1..D5 are st_sim's (--solve, --soak --recover, _alt.sol, recovery .sol,
//     save/load byte-equality).
#pragma once

#include <string>
#include <vector>

#include "st_chapter.h"
#include "st_types.h"

namespace st {

class Catalog;

struct ValidationReport {
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    bool ok() const { return errors.empty(); }
};

ValidationReport validate_chapter(const Chapter& chapter, const Catalog& catalog);

// Catalogue-level obligations (DATA_FORMATS 3.1, CORE_DELTA 1.1): the hour bands tile the 24 h
// circle, every lens colour equals its band's colour, every band's hour voice and the lens notes
// exist in audio.json (warnings for missing sounds), the chapter order names known lenses.
ValidationReport validate_catalog(const Catalog& catalog);

// True when the expression depends only on hour / t / sun / moon and on computed variables
// that themselves are time-only (no plain variables, no world queries).
bool expr_is_time_only(const Chapter& chapter, ExprId e);

// Rail reachability from a start position for who, treating gate expressions via gate_open
// (nullptr = all gates open). Returns a per-node reachable flag.
std::vector<bool> reachable_nodes(const Chapter& chapter, Index start_segment, Who who,
                                  const std::vector<bool>* segment_open);

}  // namespace st
