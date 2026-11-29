// st_lab_wear.h - which figure the game wears (body stage 2, docs/handoff/briefs/body_stage2_in_engine.md).
//
// One small data file, Content/Sunturn/Data/body.json, names the figure:
//   {"format": "sunturn-body/1", "tag": "r3_e", "asset": "body_r3_e", "rest": "body/rest_r3_e.json",
//    "rest_source": "pipeline/body/rest_r3_e.json"}
//   tag          the figure's short name (pipeline/body: rest_<tag>.json, out/<tag>/)
//   asset        her skeletal mesh's id: Sunturn/SourceAssets/bodies/<asset>.fbx / .glb and its sidecar
//                <asset>.asset.json; the editor setup lists it in gen_manifest.json "skeletal" once imported
//   rest         her rest file, relative to the Data folder: a byte copy of the file Blender wrote (rest_source,
//                relative to the repository; the test suite proves the copy is byte-equal)
// The lab wears her only when all three hold: the data file reads, the rest file parses, and the engine has her mesh
// (the shell asks its manifest). Otherwise nothing changes: no body, pass O's measures, the capsule figure.
// Portable (TECH_SPEC 4): no engine types; the shell calls these and draws what the lab says.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "st_feel_lab.h"
#include "st_lab_figure.h"

namespace stdemo {

struct LabWear {
    std::string tag;
    std::string asset;
    std::string rest;             // relative to the Data folder
    std::string rest_source;      // relative to the repository (tests and tools only)
};

// Reads body.json. False (messages say why) when it is not that file or a field is missing or empty.
bool parse_lab_wear(std::string_view text, LabWear& out, std::vector<std::string>& messages);

// The decision, in one place: the lab wears the figure when the data file read (wear_ok), her rest file parses
// (rest_text) and the engine has her mesh (asset_present). Wearing: FeelLab::set_body (her measures; her pose every step).
// Not wearing: FeelLab::set_body(nullptr) (no body, pass O's measures), whatever the lab wore before. Returns whether
// she is worn; messages say what was decided and why (one line each, for the shell's log).
bool lab_wear_body(FeelLab& lab, bool wear_ok, const LabWear& wear, std::string_view rest_text, bool asset_present,
                   std::vector<std::string>& messages);

// With her body worn the shell draws, of the lab's pose, only the pole (its quarters, Pole) and its brass (the hood and
// the sleeves, Brass): her body is the skeletal mesh. The pole's flame and the ribbon are glows of the world view and
// stay as they are. In the lab's pose Brass is the pole's alone (st_lab_figure.cpp, st_feel_lab.cpp build_pose).
bool lab_part_drawn_with_body(const LabPart& part);

}  // namespace stdemo
