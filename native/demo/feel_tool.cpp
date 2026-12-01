// feel_tool.cpp - the feel lab strip's native tool (phase A, docs/handoff/briefs/feel_lab.md).
//
//   feel_tool play [--data <dir>] [--record <file>] [--trace feel <file>]
//                                                     the scripted play-through of zone 1 (prints
//                                                     native/demo/feel_playthrough_A.txt; --record writes
//                                                     its record, Content/Sunturn/Data/feel_playthrough_A_replay.txt;
//                                                     --trace feel writes one st::append_body_trace line per
//                                                     body step: the brief's determinism check runs it twice
//                                                     and compares the files byte for byte)
//   feel_tool play-b [--data <dir>] [--record <file>] [--trace feel <file>] [--hitstop on|reduced|off]
//                                                     the scripted play-through of phase B on zone 2 (prints
//                                                     native/demo/feel_playthrough_B.txt; --record writes its
//                                                     format-2 record, Content/Sunturn/Data/feel_playthrough_B_replay.txt;
//                                                     --trace feel writes body, strike and feedback lines per step)
//   feel_tool play-goal [--data <dir>] [--record <file>]
//   feel_tool play-breath [--data <dir>] [--record <file>] [--trace feel <file>] [--hitstop on|reduced|off]
//                                                     pass J-2 (J5): the goal "light them all" as a first-time
//                                                     player could play it (native/demo/feel_playthrough_goal.txt;
//                                                     --record: Content/Sunturn/Data/feel_playthrough_goal_replay.txt)
//   feel_tool replay <file> [--tolerance <m>] [--trace feel <file>]
//                                                     plays a record (the owner's session from the PC, or
//                                                     the play-through's): every mark digest, every event
//                                                     and the end digest checked; prints the measures and,
//                                                     for a format-3 record, the presses near the plant
//                                                     cone's edge (R5: the strike / plant confusion measure).
//                                                     Events are compared within --tolerance metres (and m/s):
//                                                     0 for the committed script record (session "script"),
//                                                     stdemo::lab_engine_tolerance (2 mm) by default for any
//                                                     other session, because a record made by another compiler
//                                                     (MSVC on the PC) may round floats differently. The record
//                                                     is written again from the replay and compared byte for
//                                                     byte: a failure for the script record, information only
//                                                     for a session. Exit 0 only when every check that counts
//                                                     passes.
//   feel_tool probe-owned <generated> <chapter>       the rework: what chapter I's probe_feel.json still takes from the
//                                                     generator (version, demo, looks) equals it; its strike world is the
//                                                     chapter's own since the content pass (tools/levels builds it)
//   feel_tool probe-json [--backdrop <backdrop.json> [--strip <lab_cards.json>]] [--kit <lab_kit.json>] writes Content/Sunturn/Data/probe_lab.json
//                                                     (the lab's own strip; probe_feel.json until the v1.0 sprint) to stdout; pass K:
//                                                     with the street's backdrop.json (the Makefile passes
//                                                     pipeline/backdrop/gurup/backdrop.json) the file gains the
//                                                     "backdrop" cards and the strip is dressed for dusk; pass S:
//                                                     --strip adds the strip's own stone cards (bkd_serit_*,
//                                                     pipeline/backdrop/serit/lab_cards.json by cozykit/strip.py)
//   feel_tool dump-strip | dump-route | dump-arcs | dump-landings | dump-zone2 | dump-route-b | dump-motion | dump-goal [--data <dir>]
//                                                     JSON for the diagrams (previews/feel_lab, draw_feel.py,
//                                                     draw_motion.py, draw_goal.py)
//   feel_tool pose-jumps <record>... [--figure old|new] [--at <step>]   pass J-2 (J4): the largest one-step move of any figure
//                                                     (--at: what the body does on the steps around one step)
//                                                     part relative to her feet over the records' every step
//   feel_tool dump-sheets [--figure old|new]          pass L: the four motion strips (scripted inputs) as JSON for
//                                                     draw_motion.py: the figure's parts every 2nd step. old = the
//                                                     blocked-pose mannequin as it was before pass L
//   feel_tool dump-idle [--seconds <n>]               pass L2: a long rest in the sheets' format (every act of the idle)
//   feel_tool figure-measures [<record>...]           pass L: the living body's measures over the strips' inputs
//                                                     and the records: the largest slide of a planted foot, the
//                                                     aim's error on contact steps, the longest held pose at rest
//
// <dir> is Content/Sunturn/Data (feel.json is read from it; default ../../Sunturn/Content/Sunturn/Data).
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "Core/st_strike.h"
#include "feel_script.h"
#include "feel_script_b.h"
#include "st_feel_lab.h"

// body stage 1 (feel_tool_body.cpp): dump-bones; --body <rest.json> on dump-breath and figure-measures
int cmd_dump_bones(int argc, char** argv);  bool body_arg(stdemo::FeelLab& lab, int argc, char** argv);
// the rework's movement (feel_tool_feel.cpp): feel-targets measures every target of REWORK_2026_12.md section 4
int cmd_feel_targets(int argc, char** argv, const std::string& data);

namespace {

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

bool read_file(const std::string& path, std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) {
        return false;
    }
    text.clear();
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
        text.append(buf, n);
    }
    std::fclose(f);
    return true;
}

bool write_file(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) {
        return false;
    }
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    return std::fclose(f) == 0 && ok;
}

std::string num(double v) {
    return st::fmt_num(v, 4);
}

std::string strip_crlf(const std::string& s) {
    std::string r;
    r.reserve(s.size());
    std::size_t start = 0;
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF && static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        start = 3;
    }
    for (std::size_t i = start; i < s.size(); ++i) {
        if (s[i] != '\r') {
            r += s[i];
        }
    }
    return r;
}

const char* look_tint(stdemo::StripLook l) {
    switch (l) {
        case stdemo::StripLook::Chalk: return "#ECE7DD";
        case stdemo::StripLook::Stone: return "#D3CCBE";
        case stdemo::StripLook::Foothold: return "#F7F4ED";
        case stdemo::StripLook::Void: return "#2B2825";
        case stdemo::StripLook::Dressing: return "#DEDAD2";
    }
    return "#ECE7DD";
}

// Pass K: the strip dressed for dusk when the street's picture stands behind it (feel_lab__K_final.md):
// the lane's top wet dark stone, the walls and blocks dark stone, the lab's own iron a warm pale grey that
// still reads against the dark picture, brass and the polished patches as they are.
// PC round K2 (2026-11-29): #3A3B3E came out warm under any light (36, 30, 25 in the engine frame); #313D44 reads
// neutral there (27.0, 27.4, 27.7). The wall and the blocks keep #4B4741: cooling them over-blues the wall.
// Pass S (stage 1): the lane's tops are the kerb's own stone seen from above at dusk (the kerb card under them,
// previews/street/strip/kerb.jpg, ~(44, 40, 44) on screen; its top a little darker, wet: ~(40, 38, 39)). Through the
// engine's response measured in K2 for #313D44 ((27, 27.4, 27.7) / (49, 61, 68) per channel) that wants #49555F.
// Unverified until the PC round (the brief: the tops' tint is the knob).
// PC round S (2026-11-29): #49555F read neutral only in a lamp's light and bluish away from it ((20, 27, 35):
// the dusk sky and key are blue). #57554E is warmer: computed to (23, 27, 29) in the shade and (47, 41, 37) under a
// lamp from that round's measures; unverified until the next PC start.
const char* dusk_lane_top = "#57554E";
// Pass K2: the chalk paler (#C2BBAE -> #CFC9BD, albedo ~0.50 -> ~0.58): in the engine (round K) the posts, bars,
// bollards and sign plates were dark on the dark house row; the key light (look) does most of the work, the paler
// tint gives the margin where a post stands before a lit wall (post 1 before the lantern). Brass stays brass.
const char* dusk_chalk = "#CFC9BD";
// Pass K2: the west end wall (x 26 - 26.6) is drawn only up to y 4 so it no longer runs through the lab's title
// at the zone-1 start; its collision keeps its 6 m (the strip's collision is written from the blocks, not from the
// statics), and no body reaches above 3.1 m there (feet 0 + the 1.3 m jump + her 1.7 m), so nothing invisible is met.
constexpr double end_wall_drawn_top = 4.0;
// Pass S stage 2a: the east end wall (x 103 - 103.6) is drawn as a gate pier, up to y 4.3 (under its cap card,
// cozykit/strip.py), so it no longer runs out of the frame's top; its collision keeps its 6 m. Beside it nobody
// stands higher than the upper landing (0.14) + the 1.3 m jump + her 1.7 m = 3.14 m (the vault's arc ends on the
// landings, 1.5 m short of the wall). Its static is dark stone: the game camera, west of it, sees its west face,
// which no card can cover (the round-M stills): a shaded flank of the pier, not a pale slab.
constexpr double east_wall_drawn_top = 4.3;
const char* east_wall_tint = "#2E2A25";
// Ground fix (2026-11-29): the kit's ground's bed, seen only through the few gaps between the wall's stones and between
// the slabs' rows (3.5 % and 4.9 % of their cells) and at the west lip's flank: the dark of a deep joint, the void's own
// dark back (#1C1B1A) a step lighter so a gap reads as depth in the stone, not as a hole in the picture.
const char* ground_bed_tint = "#24211E";

// Pass K2: probe_feel.json "look" (st_feel_lab.h LabLook), written only with a backdrop. The first values were
// chosen from the engine still of round K (street_54.jpg) against the reference (street_behind_54.jpg) and from
// the sky table's dusk row (SunturnProbeSky.cpp): see docs/handoff/reports/feel_lab__K2_final.md. Two of them
// were then tuned in the engine (PC round K2, run t8, docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md):
// sky_light_tint [0.9, 0.94, 1] -> [0.75, 0.85, 1] and key_color [0.8, 0.88, 1] -> [0.6, 0.75, 1] (the wall and
// the lane neutral within 0.04 and 0.03; the posts and the figure still read).
std::string look_json() {
    std::string s = "  \"look\": {\n";
    s += "    \"about\": \"Pass K2: the street's look over the hour's sky (read only with a backdrop; every field optional, an absent "
         "field leaves the hour's value; out-of-range values are clamped and named in one log line; F5 reloads). Colours linear "
         "[r, g, b]. key_* = the sky rig's moon light used as the play plane's key (azimuth 0 = from the camera, + toward screen "
         "right). Tuned on the PC, regenerated here (feel_tool).\",\n";
    s += "    \"fog_density_scale\": 0.1,\n";
    s += "    \"fog_color\": [0.2, 0.21, 0.23],\n";
    s += "    \"sky_light_intensity\": 1.2,\n";
    s += "    \"sky_light_tint\": [0.75, 0.85, 1],\n";
    s += "    \"grade_temperature_k\": 6500,\n";
    s += "    \"grade_tint\": 0,\n";
    s += "    \"grade_saturation\": 1,\n";
    s += "    \"grade_contrast\": 1,\n";
    s += "    \"grade_gain\": [1, 1, 1],\n";
    s += "    \"grade_shadow_tint\": [0, 0, 0],\n";
    s += "    \"grade_highlight_tint\": [0, 0, 0],\n";
    s += "    \"key_lux\": 1.4,\n";
    s += "    \"key_color\": [0.6, 0.75, 1],\n";
    s += "    \"key_elevation_deg\": 32,\n";
    s += "    \"key_azimuth_deg\": -20\n";
    s += "  },\n";
    return s;
}

const char* look_tint_dusk(stdemo::StripLook l) {
    switch (l) {
        case stdemo::StripLook::Chalk: return "#4B4741";
        case stdemo::StripLook::Stone: return "#4B4741";
        case stdemo::StripLook::Foothold: return "#5E5850";
        case stdemo::StripLook::Void: return "#1C1B1A";
        case stdemo::StripLook::Dressing: return dusk_chalk;   // K2: with a backdrop only the round dressing posts remain: pale
    }
    return "#4B4741";
}

const char* look_name(stdemo::StripLook l) {
    switch (l) {
        case stdemo::StripLook::Chalk: return "chalk";
        case stdemo::StripLook::Stone: return "stone";
        case stdemo::StripLook::Foothold: return "foothold";
        case stdemo::StripLook::Void: return "void";
        case stdemo::StripLook::Dressing: return "dressing";
    }
    return "?";
}

std::string xy(st::Vec2 v) {
    return "[" + num(static_cast<double>(v.x)) + ", " + num(static_cast<double>(v.y)) + "]";
}

std::string collision_json(const st::Collision& c, const std::string& indent) {
    std::string s = "{\n" + indent + "  \"plane_z\": " + num(static_cast<double>(c.plane_z)) + ",\n";
    s += indent + "  \"segments\": [\n";
    for (std::size_t i = 0; i < c.segments.size(); ++i) {
        const st::CollisionSegment& g = c.segments[i];
        const bool flat = g.a.y == g.b.y;
        const char* kind = flat ? "ground" : "wall";
        s += indent + "    {\"a\": " + xy(g.a) + ", \"b\": " + xy(g.b) + ", \"kind\": \"" + kind + "\"" +
             (g.safe ? ", \"safe\": true" : "") + "}" + (i + 1 < c.segments.size() ? "," : "") + "\n";
    }
    s += indent + "  ],\n";
    s += indent + "  \"voids\": [";
    for (std::size_t i = 0; i < c.voids.size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "{\"min\": " + xy(c.voids[i].lo) + ", \"max\": " + xy(c.voids[i].hi) + "}";
    }
    s += "]\n" + indent + "}";
    return s;
}

const char* shape_asset(stdemo::LabShape sh) {
    switch (sh) {
        case stdemo::LabShape::Box: return "shape_cube";
        case stdemo::LabShape::Cylinder: return "shape_cylinder";
        case stdemo::LabShape::Sphere: return "shape_sphere";
    }
    return "shape_cube";
}

// The tints of the strip's looks (probe_feel.json "looks"; the shell maps LabTint to these keys).
const char* tint_hex(stdemo::LabTint t) {
    switch (t) {
        case stdemo::LabTint::Body: return "#F4F0E9";
        case stdemo::LabTint::BodyFar: return "#DCD6CC";
        case stdemo::LabTint::Coat: return "#7F8791";   // PC round L (2026-11-29): the pale #C9C1B3 merged her arms and the coat's panels with her trunk in the engine
        case stdemo::LabTint::Pole: return "#8B6F4E";
        case stdemo::LabTint::Brass: return "#C8A050";
        case stdemo::LabTint::Chalk: return "#ECE7DD";
        case stdemo::LabTint::Iron: return "#5E5A55";
        case stdemo::LabTint::Glass: return "#E9EEF0";
        case stdemo::LabTint::Polish: return "#F6E7BE";
        case stdemo::LabTint::Pigeon: return "#8E8C8F";
        case stdemo::LabTint::Dark: return "#4A423A";     // pass L: the living body's hair and boots
        case stdemo::LabTint::Scarf: return "#922B2F";    // pass L: her scarf (ART_DIRECTION 4.4: madder red)
    }
    return "#ECE7DD";
}

const char* tint_hex_dusk(stdemo::LabTint t) {
    // ground fix (PC round Kit): at dusk the polished patches are worn brass at a low level, not pale cream squares
    return t == stdemo::LabTint::Chalk ? dusk_chalk : (t == stdemo::LabTint::Polish ? stdemo::lab_polish_tint : tint_hex(t));
}

std::string minutes_json(std::int32_t m) {
    return st::fmt_int(m);
}

// probe_feel.json "strike": zone 2's strike points (A9.1, st::parse_strike_point), its lamps and the living.
std::string strike_json(const stdemo::Strip& strip) {
    const st::StrikeWorld& w = strip.world;
    std::string s = "{\n";
    s += "    \"about\": \"Zone 2 (phase B): A9.1 strike points (st::parse_strike_point), the lamps they serve (lit, hour in minutes, "
         "kindled order, takes [from, to) minutes: A6's refusal), the living (A10.3), the pigeon's walk. Strike points never collide "
         "(A9.4). A record replays only on this world.\",\n";
    s += "    \"start\": " + xy(strip.start_b) + ",\n";
    s += "    \"points\": [\n";
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        const st::StrikePoint& p = w.points[i];
        s += "      {\"id\": \"" + p.id + "\", \"kind\": \"" + std::string(st::strike_kind_name(p.kind)) + "\", \"at\": " + xy(p.at) +
             ", \"sweep\": " + (p.sweep ? "true" : "false") + ", \"plant\": " + (p.plant ? "true" : "false") + ", \"patch\": " +
             num(static_cast<double>(p.patch)) + ", \"half_width\": " + num(static_cast<double>(p.half_width)) + ", \"material\": \"" +
             p.material + "\"" + (p.lamp >= 0 ? ", \"lamp\": " + st::fmt_int(p.lamp) : std::string()) + "}" +
             (i + 1 < w.points.size() ? "," : "") + "\n";
    }
    s += "    ],\n";
    s += "    \"lamps\": [\n";
    for (std::size_t i = 0; i < w.lamps.size(); ++i) {
        const st::StrikeLamp& l = w.lamps[i];
        s += "      {\"id\": \"" + l.id + "\", \"flame\": " + xy(l.flame) + ", \"lit\": " + (l.lit ? "true" : "false") + ", \"hour\": " +
             minutes_json(l.hour_min) + ", \"kindled\": " + st::fmt_int(static_cast<std::int64_t>(l.kindled)) + ", \"takes\": [" +
             minutes_json(l.takes_from_min) + ", " + minutes_json(l.takes_to_min) + "]}" + (i + 1 < w.lamps.size() ? "," : "") + "\n";
    }
    s += "    ],\n";
    s += "    \"living\": [";
    for (std::size_t i = 0; i < w.living.size(); ++i) {
        const st::StrikeLiving& l = w.living[i];
        s += std::string(i > 0 ? ", " : "") + "{\"id\": \"" + l.id + "\", \"at\": " + xy(l.at) + ", \"radius\": " +
             num(static_cast<double>(l.radius)) + "}";
    }
    s += "],\n";
    s += "    \"pigeon\": {\"path\": [" + num(static_cast<double>(strip.pigeon_x0)) + ", " + num(static_cast<double>(strip.pigeon_x1)) +
         "], \"speed\": " + num(static_cast<double>(strip.pigeon_speed)) + ", \"pause_steps\": " + st::fmt_int(strip.pigeon_pause) + "}\n";
    s += "  }";
    return s;
}

// probe_feel.json: the probe file the shell loads with -SunturnProbeFile=probe_feel.
// Stage 2 (the kit): one static or stand-in as probe_feel.json writes it.
std::string static_json(const stdemo::LabStatic& t) {
    return "{\"asset\": \"" + t.asset + "\", \"pos\": [" + num(static_cast<double>(t.pos.x)) + ", " + num(static_cast<double>(t.pos.y)) + ", " +
           num(static_cast<double>(t.pos.z)) + "], \"scale\": [" + num(static_cast<double>(t.scale.x)) + ", " + num(static_cast<double>(t.scale.y)) +
           ", " + num(static_cast<double>(t.scale.z)) + "], \"tint\": \"" + t.tint + "\"" + (t.shadows ? "" : ", \"shadows\": false") + "}";
}

stdemo::LabStatic stand_in_of(const stdemo::LabPart& p, bool dusk) {
    stdemo::LabStatic t;
    t.asset = shape_asset(p.shape);
    t.pos = p.base;
    t.scale = p.size;
    t.tint = dusk ? tint_hex_dusk(p.tint) : tint_hex(p.tint);
    t.shadows = true;
    return t;
}

// probe_feel.json "kit": the pieces of lab_kit.json (cozykit/kit.py) with the stand-in of each (the lab's pale shapes
// it replaces, taken out of "statics"; a sign post's is a post and an arm over its boards) and the cards it covers.
std::string kit_json(const stdemo::LabKit& kit, const std::string& source) {
    std::string s = "  \"kit\": {\n";
    s += "    \"about\": \"Stage 2 of the play line from generated pieces: every iron thing of zone 2 and the ground between x 52.4 and 93 "
         "as a generated piece (assets of the set kit, cozykit/kit.py, from " + source + "). role post / lantern / bollard / bell / board: "
         "a moving part the lab draws at its strike point (point; its origin is the pivot, pos is its rest); gallows / sign_post / "
         "door_lamp / wall / top: a static at pos, scale 1, no rotation. stand_in: the lab's pale shapes drawn when the piece's mesh is "
         "not imported (never nothing). covers: the strip's cards hidden when every wall and top piece is imported. marks: a piece's strike marks (point, "
         "the mark's middle in its origin's frame), drawn as small worn-brass discs on its own surface while its mesh is there "
         "(its stand-in carries the old polished patch). ground_stand_in: "
         "the strip's blocks under the ground (taken out of statics), drawn while the ground is not complete; ground_bed: drawn "
         "in their place when it is (set back behind the wall tiles' rubble and under the top tiles: the dark between the stones). "
         "Presentation only.\",\n";
    s += "    \"covers\": [";
    for (std::size_t i = 0; i < kit.covers.size(); ++i) s += std::string(i > 0 ? ", " : "") + "\"" + kit.covers[i] + "\"";
    s += "],\n";
    // ground fix: the strip's blocks the ground covers (drawn while it is not complete) and its bed (drawn when it is)
    s += "    \"ground_stand_in\": [";
    for (std::size_t i = 0; i < kit.ground_stand_in.size(); ++i) s += std::string(i > 0 ? ", " : "") + static_json(kit.ground_stand_in[i]);
    s += "],\n    \"ground_bed\": [";
    for (std::size_t i = 0; i < kit.ground_bed.size(); ++i) s += std::string(i > 0 ? ", " : "") + static_json(kit.ground_bed[i]);
    s += "],\n    \"pieces\": [\n";
    const stdemo::Strip strip = stdemo::default_strip();
    for (std::size_t i = 0; i < kit.pieces.size(); ++i) {
        const stdemo::LabKitPiece& p = kit.pieces[i];
        s += "      {\"asset\": \"" + p.asset + "\", \"thing\": \"" + p.thing + "\", \"role\": \"" + stdemo::kit_role_name(p.role) +
             "\", \"pos\": [" + num(static_cast<double>(p.pos.x)) + ", " + num(static_cast<double>(p.pos.y)) + ", " + num(static_cast<double>(p.pos.z)) + "]";
        if (p.point >= 0) s += ", \"point\": \"" + strip.world.points[static_cast<std::size_t>(p.point)].id + "\"";
        if (!p.marks.empty()) {
            s += ", \"marks\": [";
            for (std::size_t k = 0; k < p.marks.size(); ++k) {
                const stdemo::LabKitMark& m = p.marks[k];
                s += std::string(k > 0 ? ", " : "") + "{\"point\": \"" + strip.world.points[static_cast<std::size_t>(m.point)].id + "\", \"at\": [" +
                     num(static_cast<double>(m.at.x)) + ", " + num(static_cast<double>(m.at.y)) + ", " + num(static_cast<double>(m.at.z)) + "]}";
            }
            s += "]";
        }
        if (!p.stand_in.empty()) {
            s += ", \"stand_in\": [";
            for (std::size_t k = 0; k < p.stand_in.size(); ++k) s += std::string(k > 0 ? ", " : "") + static_json(p.stand_in[k]);
            s += "]";
        }
        s += std::string("}") + (i + 1 < kit.pieces.size() ? "," : "") + "\n";
    }
    s += "    ]\n  },\n";
    return s;
}

std::string probe_json(const std::vector<stdemo::LabCard>& cards, const std::string& backdrop_source, const stdemo::LabKit* kit_in = nullptr,
                       const std::string& kit_source = std::string()) {
    const bool dusk = !cards.empty();
    // stage 2: the kit's pieces take their stand-ins out of "statics" (filled below as the statics are written)
    stdemo::LabKit kit;
    if (kit_in != nullptr) kit = *kit_in;
    auto kit_piece = [&kit](const std::string& thing, std::initializer_list<stdemo::LabKitRole> roles) -> stdemo::LabKitPiece* {
        for (stdemo::LabKitPiece& p : kit.pieces) {
            if (p.thing != thing) continue;
            for (const stdemo::LabKitRole r : roles) {
                if (p.role == r) return &p;
            }
        }
        return nullptr;
    };
    const stdemo::Strip strip = stdemo::default_strip();
    const stdemo::LabCameraParams cam;
    std::string s = "{\n";
    s += "  \"version\": 1,\n";
    s += "  \"about\": \"The feel lab strip (his laboratuvari), phases A and B: a white test rig for the body (ACTION 2.3, A1) and the "
         "strike and the plant (ACTION 2.5, 2.6, A2, A3, A8, A9, A10.3, 6), never a demo of the game; the strip every record of the lab "
         "replays on (-SunturnProbeFile=probe_lab). Written by native/demo/feel_tool probe-json (make -C native/demo probe_lab) as "
         "Content/Sunturn/Data/probe_lab.json; the test fails when this file differs. Chapter I's probe_feel.json is the chapter's own "
         "hand-edited data since the v1.0 sprint: of it the generator owns only version, demo, looks and strike (feel_tool probe-owned). "
         "collision = CORE_DELTA 10.2 "
         "(st::parse_collision); statics = the strip's blocks and zone 2's still iron as engine shapes; strike = zone 2's strike points, "
         "lamps and the pigeon (st_strike.h); lab = the strip's numbers and the camera (TECH_SPEC 8, ACTION 6.3); texts = the HUD, "
         "Turkish first." +
         std::string(dusk ? " Pass K: backdrop = the dusk street's picture tiles as flat cards behind the strip (cozykit/cards.py assets, "
                            "made from " + backdrop_source + "; x / y = the middle of a card's lower edge, z = depth behind the lane, "
                            "nits = its emit_card EmissiveStrength: tune them here and press F5), the strip dressed for dusk, "
                            "goal_end_hour = where the goal's end slides the sky; pass K2: look = the street's look over the hour's sky (fog, grade, "
                            "the key light), tune it here and press F5." : "") + "\",\n";
    s += "  \"demo\": \"feel_lab\",\n";
    if (dusk) {
        s += "  \"start_hour\": " + num(static_cast<double>(stdemo::lab_backdrop_hour)) + ",\n";
        s += "  \"goal_end_hour\": " + num(static_cast<double>(stdemo::lab_backdrop_end_hour)) + ",\n";
    } else {
        s += "  \"start_hour\": 10.5,\n";
    }
    s += "  \"texts\": {\n";
    s += "    \"title\": \"His laboratuvarı — hareket denemesi\",\n";
    s += "    \"title_en\": \"Feel lab — movement test\",\n";
    s += "    \"not_game\": \"Bir deneme düzeneği; oyunun görüntüsü değildir.\",\n";
    s += "    \"not_game_en\": \"A test rig, not the look of the game.\",\n";
    // The director's decision 3 (2026-11-27): no teaching text before a gate. The owner-facing words say
    // only that this is a test rig and not the game's picture, how to quit, and which keys exist; never
    // what the body can do (native test no_teaching_text). No arrow glyph: ui.ttf (Nunito) has no U+2191.
    // Phase B adds its keys bare (J, K, S; the pad's X, LB and the stick need no line): a key that exists,
    // never what it does (the owner finds the strike and the bounce unprompted).
    // Pass M: the vault's keys join them the same way, bare (koşarken S+J: "while running", S held with J; the
    // plant in the air is the same chord, so the line names the one condition and nothing it does).
    // The default keys (docs/handoff/briefs/keys_defaults.md, 2026-11-29; the owner: "default klavye seçimleri pek
    // akıllıca durmuyor"): ONE layout, the left hand on W A S D and round it, the right hand on the mouse, and the
    // line now names every verb in the game's own words (vur, kapa, sırıkla atla; the director lifts decision 3 for
    // the key line only: test no_teaching_text still bans everything else). Keys that work unshown: W (jump), F
    // (cap), J, K, the arrows (run), the middle mouse button (the vault key, like Ctrl). R must be held 0.33 s
    // ("uzun bas", not "basılı tut", which the test keeps banned). Each line fits the 1000-pixel panel: measured
    // with ui.ttf, the Turkish lines 711 and 852 px at 17 px, the English 967 px at 13 px (968 inside the panel).
    // The rework (2026-12-01, REWORK_2026_12.md 2 and rulings 4, 6, 18): Left Shift dashes (the pad's right trigger walks), no
    // key changes the camera, the blind choices left the game (its keys 1-5 pick chapters in the menus). W still jumps until
    // the integration makes it "up" (REWORK 2). The owner's glyph rule: Turkish and English Latin and · — … “ ” only.
    s += "    \"help\": [\"A / D koş · Boşluk / W zıpla (havada bir kez daha) · sol tık vur · sağ tık kapa · koşarken S + sol tık (ya da "
         "Ctrl) sırıkla atla\", \"Shift atıl · R'ye uzun bas: başa dön · Esc çıkış · T titreşim · F1 sayılar · F5 feel.json\"],\n";
    s += "    \"help_en\": \"A/D run · Space/W jump (once more in the air) · left click strike · right click cap · running, S + left click "
         "(or Ctrl) vault · Shift dash · hold R restart · Esc quit · T rumble · F1 numbers\",\n";
    s += "    \"preset_changed\": \"ayar seçildi\",\n";
    s += "    \"preset_changed_en\": \"setting chosen\",\n";
    s += "    \"zone2\": \"Bölge 2\",\n";
    s += "    \"zone2_en\": \"Zone 2\",\n";
    // (pass N: the long line and the vault gap stand in zone 3; its old "not built in this phase" line is gone)
    s += "    \"zone3\": \"Bölge 3\",\n";
    s += "    \"zone3_en\": \"Zone 3\",\n";
    s += "    \"replay\": \"kayıt oynatılıyor — dokunma\",\n";
    s += "    \"replay_en\": \"a record is playing — hands off\",\n";
    s += "    \"recording\": \"oturum kaydediliyor\",\n";
    s += "    \"recording_en\": \"the session is being recorded\"\n";
    s += "  },\n";
    s += "  \"looks\": {\"body\": \"#F4F0E9\", \"body_far\": \"#DCD6CC\", \"coat\": \"#7F8791\", \"pole\": \"#8B6F4E\", "
         "\"brass\": \"#C8A050\", \"chalk\": \"" + std::string(dusk ? dusk_chalk : "#ECE7DD") +
         "\", \"iron\": \"#5E5A55\", \"glass\": \"#E9EEF0\", \"polish\": \"" + std::string(dusk ? stdemo::lab_polish_tint : "#F6E7BE") + "\", "
         "\"pigeon\": \"#8E8C8F\", \"dark\": \"#4A423A\", \"scarf\": \"#922B2F\"},\n";
    if (dusk) {
        s += look_json();
        // far to near (the reader sorts again); one line per card
        s += "  \"backdrop\": [\n";
        for (std::size_t i = 0; i < cards.size(); ++i) {
            const stdemo::LabCard& c = cards[i];
            s += "    {\"asset\": \"" + c.asset + "\", \"x\": " + num(static_cast<double>(c.x)) + ", \"y\": " + num(static_cast<double>(c.y)) +
                 ", \"z\": " + num(static_cast<double>(c.z)) + ", \"width\": " + num(static_cast<double>(c.width)) + ", \"height\": " +
                 num(static_cast<double>(c.height)) + ", \"nits\": " + num(static_cast<double>(c.nits)) +
                 (c.facing == "front" ? std::string() : ", \"facing\": \"" + c.facing + "\"") + "}" + (i + 1 < cards.size() ? "," : "") + "\n";
        }
        s += "  ],\n";
    }
    // statics: the ground behind the play plane, the blocks, the void's dark back
    s += "  \"statics\": [\n";
    std::vector<std::string> items;
    if (!dusk) {   // pass K: with a backdrop the cards stand where the pale ground was
        items.push_back("    {\"asset\": \"shape_plane\", \"pos\": [61, -0.47, 21.2], \"scale\": [130, 1, 40], \"tint\": \"#D3CCBE\", "
                        "\"shadows\": false}");
    }
    for (const stdemo::StripBlock& b : strip.blocks) {
        if (dusk && b.look == stdemo::StripLook::Dressing && !b.solid && !b.round) {
            continue;   // the white house stand-ins behind the lane: the picture's houses replace them
        }
        const double cx = 0.5 * (static_cast<double>(b.x0) + static_cast<double>(b.x1));
        const double cz = 0.5 * (static_cast<double>(b.z0) + static_cast<double>(b.z1));
        const double w = static_cast<double>(b.x1) - static_cast<double>(b.x0);
        const bool west_end = b.solid && b.x1 <= strip.zone1_x0 && static_cast<double>(b.y1) > end_wall_drawn_top;
        const bool east_end = dusk && b.solid && b.x0 >= strip.zone3_x1 && static_cast<double>(b.y1) > east_wall_drawn_top;
        const double top = west_end ? end_wall_drawn_top : (east_end ? east_wall_drawn_top : static_cast<double>(b.y1));   // drawn top (presentation)
        const double h = top - static_cast<double>(b.y0);
        const double d = static_cast<double>(b.z1) - static_cast<double>(b.z0);
        if (dusk && !kit.empty() && kit.has_ground_x && kit.has_bed && b.solid && !b.round && b.look != stdemo::StripLook::Void &&
            b.x0 >= kit.ground_x0 - 0.01f && b.x1 <= kit.ground_x1 + 0.01f) {
            // ground fix: a block the kit's ground covers (with its lane skin) is the ground's stand-in, drawn only while the
            // ground is not complete; its bed is the same block set back behind the wall tiles and under the top tiles
            const std::string tint = east_end ? east_wall_tint : look_tint_dusk(b.look);
            stdemo::LabStatic blk;
            blk.asset = "shape_cube";
            blk.pos = st::Vec3{static_cast<float>(cx), b.y0, static_cast<float>(cz)};
            blk.scale = st::Vec3{static_cast<float>(w), static_cast<float>(h), static_cast<float>(d)};
            blk.tint = tint;
            blk.shadows = true;
            kit.ground_stand_in.push_back(blk);
            stdemo::LabStatic skin = blk;
            skin.pos.y = static_cast<float>(top - 0.006);
            skin.scale.y = 0.01f;
            skin.tint = dusk_lane_top;
            kit.ground_stand_in.push_back(skin);
            stdemo::LabStatic bed;
            bed.asset = "shape_cube";
            bed.pos = st::Vec3{static_cast<float>(cx), b.y0, 0.5f * (kit.bed_front_z + b.z1)};
            bed.scale = st::Vec3{static_cast<float>(w), kit.bed_top_y - b.y0, b.z1 - kit.bed_front_z};
            bed.tint = ground_bed_tint;
            bed.shadows = true;
            kit.ground_bed.push_back(bed);
            continue;
        }
        if (b.round && !kit.empty()) {
            // stage 2: a door-lamp post the kit replaces (its piece stands at the same x): its stand-in
            stdemo::LabKitPiece* door = nullptr;
            for (stdemo::LabKitPiece& p : kit.pieces) {
                if (p.role == stdemo::LabKitRole::DoorLamp && std::fabs(static_cast<double>(p.pos.x) - cx) < 0.05) door = &p;
            }
            if (door != nullptr) {
                stdemo::LabStatic t;
                t.asset = "shape_cylinder";
                t.pos = st::Vec3{static_cast<float>(cx), b.y0, static_cast<float>(cz)};
                t.scale = st::Vec3{static_cast<float>(w), static_cast<float>(h), static_cast<float>(d)};
                t.tint = dusk ? look_tint_dusk(b.look) : look_tint(b.look);
                door->stand_in.push_back(t);
                continue;
            }
        }
        items.push_back(std::string("    {\"asset\": \"") + (b.round ? "shape_cylinder" : "shape_cube") + "\", \"pos\": [" + num(cx) + ", " +
                        num(static_cast<double>(b.y0)) + ", " + num(cz) + "], \"scale\": [" + num(w) + ", " + num(h) + ", " + num(d) +
                        "], \"tint\": \"" + (east_end ? east_wall_tint : (dusk ? look_tint_dusk(b.look) : look_tint(b.look))) + "\"}");
        if (dusk && b.solid && b.look != stdemo::StripLook::Void) {
            // the lane's top: a 1 cm wet-stone skin over the block's top (presentation; the collision is the block's)
            items.push_back(std::string("    {\"asset\": \"shape_cube\", \"pos\": [") + num(cx) + ", " + num(top - 0.006) +
                            ", " + num(cz) + "], \"scale\": [" + num(w) + ", 0.01, " + num(d) + "], \"tint\": \"" + dusk_lane_top + "\"}");
        }
    }
    for (const st::CollisionBox& v : strip.collision.voids) {
        const double cx = 0.5 * (static_cast<double>(v.lo.x) + static_cast<double>(v.hi.x));
        items.push_back("    {\"asset\": \"shape_cube\", \"pos\": [" + num(cx) + ", " + num(static_cast<double>(v.lo.y)) +
                        ", 0.9], \"scale\": [" + num(static_cast<double>(v.hi.x - v.lo.x)) + ", " +
                        num(static_cast<double>(v.hi.y - v.lo.y) + 0.14) + ", 0.6], \"tint\": \"" + (dusk ? "#1C1B1A" : "#2B2825") +
                        "\", \"shadows\": false}");
    }
    // zone 2's still iron (phase B): posts, bars, crowns, brackets, bollards, gallows, brass and polish
    std::vector<stdemo::LabPart> iron;
    std::vector<std::string> owner;
    stdemo::zone2_statics_owned(strip, iron, owner);
    for (std::size_t k = 0; k < iron.size(); ++k) {
        const stdemo::LabPart& p = iron[k];
        // stage 2: a shape of a thing the kit draws goes to that piece's stand-in; ground fix: a polished patch too, when the
        // piece carries its own strike marks (they replace it while its mesh is there)
        stdemo::LabKitPiece* piece = owner[k].empty() ? nullptr :
                kit_piece(owner[k], {stdemo::LabKitRole::Post, stdemo::LabKitRole::Bollard, stdemo::LabKitRole::Gallows});
        if (piece != nullptr && p.tint == stdemo::LabTint::Polish && piece->marks.empty()) piece = nullptr;
        if (piece != nullptr) {
            piece->stand_in.push_back(stand_in_of(p, dusk));
            continue;
        }
        items.push_back(std::string("    {\"asset\": \"") + shape_asset(p.shape) + "\", \"pos\": [" + num(static_cast<double>(p.base.x)) + ", " +
                        num(static_cast<double>(p.base.y)) + ", " + num(static_cast<double>(p.base.z)) + "], \"scale\": [" +
                        num(static_cast<double>(p.size.x)) + ", " + num(static_cast<double>(p.size.y)) + ", " + num(static_cast<double>(p.size.z)) +
                        "], \"tint\": \"" + (dusk ? tint_hex_dusk(p.tint) : tint_hex(p.tint)) + "\"}");
    }
    for (std::size_t i = 0; i < items.size(); ++i) {
        s += items[i] + (i + 1 < items.size() ? ",\n" : "\n");
    }
    s += "  ],\n";
    if (!kit.empty()) {
        // a sign post's stand-in: a post and an arm over the boards nearest to it
        for (stdemo::LabKitPiece& post : kit.pieces) {
            if (post.role != stdemo::LabKitRole::SignPost) continue;
            std::vector<float> boards;
            for (const stdemo::LabKitPiece& b : kit.pieces) {
                if (b.role != stdemo::LabKitRole::Board) continue;
                const stdemo::LabKitPiece* nearest = nullptr;
                for (const stdemo::LabKitPiece& q : kit.pieces) {
                    if (q.role == stdemo::LabKitRole::SignPost && (nearest == nullptr || std::fabs(q.pos.x - b.pos.x) < std::fabs(nearest->pos.x - b.pos.x))) nearest = &q;
                }
                if (nearest == &post) boards.push_back(b.pos.x);
            }
            std::vector<stdemo::LabPart> parts;
            stdemo::sign_post_stand_in(post.pos.x, boards, post.pos.z, parts);
            for (const stdemo::LabPart& p : parts) post.stand_in.push_back(stand_in_of(p, dusk));
        }
        s += kit_json(kit, kit_source);
    }
    s += "  \"collision\": " + collision_json(strip.collision, "  ") + ",\n";
    s += "  \"strike\": " + strike_json(strip) + ",\n";
    s += "  \"lab\": {\n";
    s += "    \"about\": \"strip: start feet, zone extents, the first gap (1.9 m, the gate's measure) and the reach (2.3 m), the camera's x range; camera: "
         "the rework of 2026-12-01 (REWORK_2026_12.md 3, ruling 4): one wide camera at 19 m (her 0.78 figure about 15 % of the screen), "
         "the arenas' 21 m read and not used yet, her feet a quarter from the bottom on the ground, the dead zone 2.3 m up and 0.4 m "
         "down from the ground she left. Presentation only: F5 reloads it; records do not depend on the camera.\",\n";
    s += "    \"strip\": {\"start\": " + xy(strip.start) + ", \"zone1\": [" + num(static_cast<double>(strip.zone1_x0)) + ", " +
         num(static_cast<double>(strip.zone1_x1)) + "], \"zone2_x1\": " + num(static_cast<double>(strip.zone2_x1)) + ", \"zone3_x1\": " +
         num(static_cast<double>(strip.zone3_x1)) + ", \"gap\": [" + num(static_cast<double>(strip.gap_x0)) + ", " +
         num(static_cast<double>(strip.gap_x1)) + "], \"reach\": [" + num(static_cast<double>(strip.reach_x0)) + ", " +
         num(static_cast<double>(strip.reach_x1)) + "], \"gap_top_y\": " + num(static_cast<double>(strip.gap_top_y)) +
         ", \"gap_low_y\": " + num(static_cast<double>(strip.gap_low_y)) + ", \"camera_x\": [" +
         num(static_cast<double>(strip.camera_x_lo)) + ", " + num(static_cast<double>(strip.camera_x_hi)) + "]},\n";
    s += "    \"camera\": {\"distance\": " + num(static_cast<double>(cam.distance)) + ", \"zone_distance\": " +
         num(static_cast<double>(cam.zone_distance)) + ", \"dead_up\": " + num(static_cast<double>(cam.dead_up)) + ", \"dead_down\": " +
         num(static_cast<double>(cam.dead_down)) + ", \"height\": " + num(static_cast<double>(cam.height)) +
         ", \"target_height\": " + num(static_cast<double>(cam.target_height)) + ", \"fov_v\": " + num(static_cast<double>(cam.fov_v)) +
         ", \"look_walk\": " + num(static_cast<double>(cam.look_walk)) + ", \"look_run\": " + num(static_cast<double>(cam.look_run)) +
         ", \"smooth_s\": " + num(static_cast<double>(cam.smooth_s)) + ", \"fstop\": " + num(static_cast<double>(cam.fstop)) +
         ", \"sensor_mm\": " + num(static_cast<double>(cam.sensor_mm)) + "}\n";
    s += "  }\n";
    s += "}\n";
    return s;
}

// The rework (2026-12-01): chapter I's probe_feel.json is the chapter's own hand-edited data since the v1.0 sprint (its
// strip, collision, backdrop, statics, kit, look, texts and chapter fields are the chapter's). Of it the generator still
// owns what must be the lab's own: "version", "demo" (the shell loads a feel lab by it), "looks" (the mannequin's tints)
// and "strike" (zone 2's points, lamps and the pigeon: the compiled world every phase B record checks). Equal values, the
// numbers compared as numbers (the chapter's file is written by another writer).
bool same_json(const st::json::Value& a, const st::json::Value& b, const std::string& at, std::string& why) {
    if (a.is_object() != b.is_object() || a.is_array() != b.is_array() || a.is_number() != b.is_number() ||
        a.is_string() != b.is_string() || a.is_bool() != b.is_bool() || a.is_null() != b.is_null()) {
        why = at + ": not the same kind of value";
        return false;
    }
    if (a.is_number()) {
        if (a.as_double(0.0) != b.as_double(0.0)) {
            why = at + ": " + st::fmt_num(a.as_double(0.0), 6) + " vs " + st::fmt_num(b.as_double(0.0), 6);
            return false;
        }
        return true;
    }
    if (a.is_string() || a.is_bool()) {
        if (a.as_string() != b.as_string() || a.as_bool(false) != b.as_bool(false)) {
            why = at + ": \"" + std::string(a.as_string()) + "\" vs \"" + std::string(b.as_string()) + "\"";
            return false;
        }
        return true;
    }
    if (a.size() != b.size()) {
        why = at + ": " + st::fmt_int(static_cast<std::int64_t>(a.size())) + " vs " + st::fmt_int(static_cast<std::int64_t>(b.size())) + " entries";
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.is_array()) {
            if (!same_json(a.at(i), b.at(i), at + "[" + st::fmt_int(static_cast<std::int64_t>(i)) + "]", why)) return false;
        } else {
            const st::json::Member& ma = a.member(i);
            const st::json::Member& mb = b.member(i);
            if (ma.key != mb.key) {
                why = at + ": key \"" + std::string(ma.key) + "\" vs \"" + std::string(mb.key) + "\"";
                return false;
            }
            if (!same_json(ma.value, mb.value, at + "." + std::string(ma.key), why)) return false;
        }
    }
    return true;
}

int cmd_probe_owned(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: feel_tool probe-owned <the generator's probe> <a chapter's probe>\n");
        return 2;
    }
    st::json::Value ga;
    st::json::Value cb;
    st::json::ParseError pa;
    st::json::ParseError pb;
    std::string ta;
    std::string tb;
    if (!read_file(argv[2], ta) || !st::json::parse(ta, ga, pa) || !read_file(argv[3], tb) || !st::json::parse(tb, cb, pb)) {
        std::fprintf(stderr, "feel_tool probe-owned: cannot read both files\n");
        return 2;
    }
    // the content pass (2026-12-01): chapter I's "strike" is the chapter's own (tools/levels/build.py writes it with the
    // chapter's lamps and iron); the lab's zone 2 lives in probe_lab.json
    const char* const owned[3] = {"version", "demo", "looks"};
    std::int32_t bad = 0;
    for (const char* k : owned) {
        const st::json::Value* a = ga.find(k);
        const st::json::Value* b = cb.find(k);
        std::string why;
        if (a == nullptr || b == nullptr) {
            out(std::string("  ") + k + ": missing in " + (a == nullptr ? "the generator's probe" : "the chapter") + "\n");
            ++bad;
        } else if (!same_json(*a, *b, k, why)) {
            out("  " + why + "\n");
            ++bad;
        }
    }
    out(bad == 0 ? "the chapter carries the lab's own version, demo and looks\n"
                 : "the chapter's " + st::fmt_int(bad) + " owned value(s) differ from the generator's\n");
    return bad == 0 ? 0 : 1;
}

std::string arg_value(int argc, char** argv, const char* key, const std::string& fallback) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], key) == 0) {
            return argv[i + 1];
        }
    }
    return fallback;
}

// --trace feel <file> (or --trace <file>): the trace file, empty when not asked for.
std::string trace_path(int argc, char** argv) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--trace") == 0) {
            if (std::strcmp(argv[i + 1], "feel") == 0) {
                return i + 2 < argc ? std::string(argv[i + 2]) : std::string();
            }
            return argv[i + 1];
        }
    }
    return std::string();
}

bool trace_asked(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--trace") == 0) return true;
    }
    return false;
}

std::string feel_text(const std::string& data) {
    std::string text;
    if (!read_file(data + "/feel.json", text)) {
        std::fprintf(stderr, "feel_tool: could not read %s/feel.json (the base values are used)\n", data.c_str());
    }
    return text;
}

int cmd_play(int argc, char** argv, const std::string& data) {
    const std::string record = arg_value(argc, argv, "--record", "");
    const std::string trace = trace_path(argc, argv);
    if (trace_asked(argc, argv) && trace.empty()) {
        std::fprintf(stderr, "usage: feel_tool play --trace feel <file>\n");
        return 2;
    }
    stdemo::FeelRecorder rec;
    std::string trace_text;
    feel_script::Playthrough play(false, record.empty() ? nullptr : &rec, feel_text(data), trace.empty() ? nullptr : &trace_text);
    const std::int32_t r = play.play();
    if (!record.empty()) {
        if (!write_file(record, rec.text(stdemo::lab_digest(play.lab())))) {
            std::fprintf(stderr, "feel_tool: could not write %s\n", record.c_str());
            return 2;
        }
    }
    if (!trace.empty() && !write_file(trace, trace_text)) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", trace.c_str());
        return 2;
    }
    return r;
}

// J5 (pass J-2): the goal's scripted run (prints native/demo/feel_playthrough_goal.txt; --record writes its record,
// Content/Sunturn/Data/feel_playthrough_goal_replay.txt).
int cmd_play_goal(int argc, char** argv, const std::string& data) {
    const std::string record = arg_value(argc, argv, "--record", "");
    stdemo::FeelRecorder rec;
    feel_script::PlaythroughB play(false, record.empty() ? nullptr : &rec, feel_text(data));
    const std::int32_t r = play.play_goal();
    if (!record.empty() && !write_file(record, rec.text(stdemo::lab_digest(play.lab())))) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", record.c_str());
        return 2;
    }
    return r;
}

// Pass M (stage M-1): the showpiece of the breath (prints native/demo/feel_playthrough_breath.txt; --record writes
// Content/Sunturn/Data/feel_playthrough_breath_replay.txt; --trace feel <file>; --hitstop on|reduced|off).
int cmd_play_breath(int argc, char** argv, const std::string& data) {
    const std::string record = arg_value(argc, argv, "--record", "");
    const std::string trace = trace_path(argc, argv);
    const std::string hs = arg_value(argc, argv, "--hitstop", "on");
    st::HitstopSetting hitstop = st::HitstopSetting::On;
    if (hs == "reduced") {
        hitstop = st::HitstopSetting::Reduced;
    } else if (hs == "off") {
        hitstop = st::HitstopSetting::Off;
    } else if (hs != "on") {
        std::fprintf(stderr, "feel_tool: --hitstop wants on, reduced or off\n");
        return 2;
    }
    stdemo::FeelRecorder rec;
    std::string trace_text;
    feel_script::PlaythroughB play(false, record.empty() ? nullptr : &rec, feel_text(data), trace.empty() ? nullptr : &trace_text, hitstop);
    const std::int32_t r = play.play_breath();
    if (!record.empty() && !write_file(record, rec.text(stdemo::lab_digest(play.lab())))) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", record.c_str());
        return 2;
    }
    if (!trace.empty() && !write_file(trace, trace_text)) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", trace.c_str());
        return 2;
    }
    return r;
}

int cmd_play_b(int argc, char** argv, const std::string& data) {
    const std::string record = arg_value(argc, argv, "--record", "");
    const std::string trace = trace_path(argc, argv);
    if (trace_asked(argc, argv) && trace.empty()) {
        std::fprintf(stderr, "usage: feel_tool play-b --trace feel <file>\n");
        return 2;
    }
    const std::string hs = arg_value(argc, argv, "--hitstop", "on");
    st::HitstopSetting hitstop = st::HitstopSetting::On;
    if (hs == "reduced") {
        hitstop = st::HitstopSetting::Reduced;
    } else if (hs == "off") {
        hitstop = st::HitstopSetting::Off;
    } else if (hs != "on") {
        std::fprintf(stderr, "feel_tool: --hitstop wants on, reduced or off\n");
        return 2;
    }
    stdemo::FeelRecorder rec;
    std::string trace_text;
    feel_script::PlaythroughB play(false, record.empty() ? nullptr : &rec, feel_text(data), trace.empty() ? nullptr : &trace_text, hitstop);
    const std::int32_t r = play.play();
    if (!record.empty()) {
        if (!write_file(record, rec.text(stdemo::lab_digest(play.lab())))) {
            std::fprintf(stderr, "feel_tool: could not write %s\n", record.c_str());
            return 2;
        }
    }
    if (!trace.empty() && !write_file(trace, trace_text)) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", trace.c_str());
        return 2;
    }
    return r;
}

int cmd_replay(int argc, char** argv, const std::string& data) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: feel_tool replay <file>\n");
        return 2;
    }
    const std::string path = argv[2];
    std::string text;
    if (!read_file(path, text)) {
        std::fprintf(stderr, "feel_tool: could not read %s\n", path.c_str());
        return 2;
    }
    stdemo::FeelRecord record;
    stdemo::ReplayError err;
    if (!stdemo::parse_feel_record(text, record, err)) {
        out(path + " line " + st::fmt_int(err.line) + ": " + err.message + "\n");
        return 1;
    }
    out("record " + path + ": session " + record.session + ", " + st::fmt_int(record.step_count) + " steps (" +
        feel_script::fixed(static_cast<double>(record.step_count) / 120.0, 1) + " s), " + st::fmt_int(static_cast<std::int64_t>(record.marks.size())) +
        " marks, " + st::fmt_int(static_cast<std::int64_t>(record.events.size())) + " events, " +
        st::fmt_int(static_cast<std::int64_t>(record.retunes.size())) + " retunes, preset at the start " + record.preset + ", feel.json " +
        stdemo::replay_hex(record.feel_hash) + "\n");
    const bool script = record.session == "script";
    float tolerance = script ? 0.0f : stdemo::lab_engine_tolerance;
    const std::string tol_text = arg_value(argc, argv, "--tolerance", "");
    if (!tol_text.empty()) {
        double v = 0.0;
        if (!st::parse_double(tol_text, v) || !(v >= 0.0) || v > 1.0) {
            std::fprintf(stderr, "feel_tool: --tolerance wants metres from 0 to 1, not %s\n", tol_text.c_str());
            return 2;
        }
        tolerance = static_cast<float>(v);
    }
    const std::string trace = trace_path(argc, argv);
    if (trace_asked(argc, argv) && trace.empty()) {
        std::fprintf(stderr, "usage: feel_tool replay <file> --trace feel <file>\n");
        return 2;
    }
    out("events compared within " + feel_script::fixed(static_cast<double>(tolerance) * 1000.0, 1) + " mm" +
        (script ? " (the script record: bit for bit)" : " (a session record: another compiler may round differently)") + "\n");
    std::string trace_text;
    stdemo::FeelLab lab;
    if (record.format >= stdemo::feel_record_format_combat) {
        // ruling 33: a combat chapter's record replays on its probe's strip (<data>/<probe>.json) with combat.json and
        // gear.json from the same folder; the gear itself comes from the record (FeelReplay::begin)
        std::string probe_text;
        stdemo::Strip strip;
        stdemo::LabCameraParams cam;
        std::vector<std::string> messages;
        if (!read_file(data + "/" + record.probe + ".json", probe_text) || !stdemo::read_probe_feel(probe_text, strip, cam, messages)) {
            out("replay refused: the record's probe " + data + "/" + record.probe + ".json could not be read" +
                (messages.empty() ? std::string() : " (" + messages[0] + ")") + "\n");
            return 1;
        }
        strip.probe = record.probe;
        lab.init(strip, st::feel_defaults(), "");
        std::string combat_text;
        std::string gear_text;
        read_file(data + "/combat.json", combat_text);
        read_file(data + "/gear.json", gear_text);
        std::vector<std::string> data_messages;
        if (!lab.set_play_texts(combat_text, gear_text, data_messages)) {
            out("replay refused: combat.json or gear.json: " + (data_messages.empty() ? std::string("?") : data_messages[0]) + "\n");
            return 1;
        }
        out("probe " + record.probe + " (strip " + stdemo::replay_hex(strip.probe_hash) + "), seed " + stdemo::replay_hex(record.seed) + "\n");
    } else {
        lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    }
    // pass M-2: the breath's layer drawn or not (presentation only: the replay must match under both)
    const std::string style = arg_value(argc, argv, "--breath-style", "on");
    lab.set_breath_style(style == "off" ? stdemo::LabBreathStyle::Off : stdemo::LabBreathStyle::On);
    out("breath style " + std::string(style == "off" ? "off" : "on") + "\n");
    if (!trace.empty()) {
        lab.set_trace(&trace_text);
    }
    stdemo::FeelRecorder again;
    again.begin_like(record);
    lab.set_recorder(&again, false);   // the retunes at 0 that begin applies are written by the lab itself
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(record, lab, tolerance, why)) {
        out("replay refused: " + why + "\n");
        return 1;
    }
    // the marks at 0 were checked by begin; write them into the new record too
    for (std::int32_t i = 0; i < rp.marks_hit_count(); ++i) {
        again.mark(0, record.marks[static_cast<std::size_t>(rp.mark_hit(i))].name, rp.mark_hit_digest(i));
    }
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        for (std::int32_t i = 0; i < rp.marks_hit_count(); ++i) {
            const stdemo::ReplayMark& m = record.marks[static_cast<std::size_t>(rp.mark_hit(i))];
            again.mark(m.at, m.name, rp.mark_hit_digest(i));
            if (!rp.mark_hit_ok(i)) {
                out("mark " + m.name + " after " + st::fmt_int(m.at) + " steps: digest " + stdemo::replay_hex(rp.mark_hit_digest(i)) +
                    " expected " + stdemo::replay_hex(m.digest) + " MISMATCH\n");
            }
        }
    }
    const bool ok = rp.finish(lab);
    for (std::int32_t i = 0; i < rp.mismatch_lines(); ++i) {
        out("event MISMATCH " + rp.mismatch_line(i) + "\n");
    }
    lab.set_recorder(nullptr, false);
    const std::string regenerated = again.text(stdemo::lab_digest(lab));
    const bool same_text = regenerated == strip_crlf(text);
    std::string m;
    stdemo::append_measures(m, lab.measures());
    out(m);
    // R5 (the designer, 2026-11-28): the confusion measure of this session, from the record's own stick lines
    if (record.format >= 3) {
        const stdemo::StickEdgeCount sc = stdemo::count_stick_edge(record.sticks);
        out("stick (this session's record, format 3): " + st::fmt_int(sc.presses) + " strike / plant presses, " + st::fmt_int(sc.deflected) +
            " with the stick deflected; " + st::fmt_int(sc.near_edge) + " within " +
            feel_script::fixed(static_cast<double>(stdemo::lab_cone_edge_margin_deg), 0) + " deg of the plant cone's edge (" +
            feel_script::fixed(static_cast<double>(stdemo::lab_plant_cone_edge_deg()), 1) + " deg from straight down): " +
            st::fmt_int(sc.near_inside) + " inside it (planted), " + st::fmt_int(sc.near_outside) + " outside it (swept)\n");
    } else {
        out("stick: not recorded (a format-" + st::fmt_int(record.format) + " record; format 3 keeps it)\n");
    }
    out("marks " + st::fmt_int(rp.marks_ok()) + " OK, " + st::fmt_int(rp.marks_bad()) + " MISMATCH; events " +
        st::fmt_int(rp.events_matched()) + "/" + st::fmt_int(rp.events_expected()) + " matched; end digest " +
        stdemo::replay_hex(stdemo::lab_digest(lab)) + " expected " + stdemo::replay_hex(record.final_digest) + (rp.final_ok() ? " OK" : " MISMATCH") +
        "\n");
    lab.set_trace(nullptr);
    if (!trace.empty() && !write_file(trace, trace_text)) {
        std::fprintf(stderr, "feel_tool: could not write %s\n", trace.c_str());
        return 2;
    }
    out(std::string("record written again from the replay: ") + (same_text ? "identical, byte for byte" : "DIFFERENT") +
        (script ? "" : " (information only for a session record)") + "\n");
    const bool pass = ok && (same_text || !script);
    out(std::string("replay RESULT ") + (pass ? "OK" : "FAILED") + "\n");
    return pass ? 0 : 1;
}

// ---- diagram dumps (JSON) ----
std::string trace_json(const std::vector<std::array<float, 3>>& pts) {
    std::string s = "[";
    for (std::size_t i = 0; i < pts.size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "[" + num(static_cast<double>(pts[i][0])) + ", " + num(static_cast<double>(pts[i][1])) +
             ", " + num(static_cast<double>(pts[i][2])) + "]";
    }
    return s + "]";
}

int cmd_dump_strip() {
    const stdemo::Strip strip = stdemo::default_strip();
    std::string s = "{\"blocks\": [";
    for (std::size_t i = 0; i < strip.blocks.size(); ++i) {
        const stdemo::StripBlock& b = strip.blocks[i];
        s += std::string(i > 0 ? ", " : "") + "{\"x0\": " + num(static_cast<double>(b.x0)) + ", \"x1\": " + num(static_cast<double>(b.x1)) +
             ", \"y0\": " + num(static_cast<double>(b.y0)) + ", \"y1\": " + num(static_cast<double>(b.y1)) + ", \"z0\": " +
             num(static_cast<double>(b.z0)) + ", \"z1\": " + num(static_cast<double>(b.z1)) + ", \"look\": \"" +
             look_name(b.look) + "\", \"solid\": " + (b.solid ? "true" : "false") + ", \"round\": " + (b.round ? "true" : "false") + "}";
    }
    s += "], \"collision\": " + collision_json(strip.collision, "") + ", \"start\": " + xy(strip.start) + ", \"gap\": [" +
         num(static_cast<double>(strip.gap_x0)) + ", " + num(static_cast<double>(strip.gap_x1)) + "], \"reach\": [" +
         num(static_cast<double>(strip.reach_x0)) + ", " + num(static_cast<double>(strip.reach_x1)) + "], \"zone1\": [" +
         num(static_cast<double>(strip.zone1_x0)) + ", " + num(static_cast<double>(strip.zone1_x1)) + "], \"zone2_x1\": " +
         num(static_cast<double>(strip.zone2_x1)) + ", \"zone3_x1\": " + num(static_cast<double>(strip.zone3_x1)) + "}\n";
    out(s);
    return 0;
}

int cmd_dump_route(const std::string& data) {
    feel_script::Playthrough play(true, nullptr, feel_text(data));
    play.play();
    std::string s = "{\"route\": [";
    const std::vector<feel_script::RoutePoint>& r = play.route();
    for (std::size_t i = 0; i < r.size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "[" + st::fmt_int(r[i].step) + ", " + num(static_cast<double>(r[i].x)) + ", " +
             num(static_cast<double>(r[i].y)) + ", " + st::fmt_int(r[i].phase) + ", " + st::fmt_int(r[i].section) + "]";
    }
    s += "], \"marks\": [";
    for (std::size_t i = 0; i < play.mark_names().size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "[\"" + play.mark_names()[i] + "\", " + st::fmt_int(play.mark_steps()[i]) + "]";
    }
    s += "]}\n";
    out(s);
    return 0;
}

// A running jump on the flat floor of zone 2 with each jump-length choice (keys 3 / 4 / 5, run-up 1),
// and a running tap (choice 1 + 4, released after 2 steps: A1.4's minimum): the feet every step.
int cmd_dump_arcs(const std::string& data) {
    const std::string text = feel_text(data);
    std::string s = "{\"arcs\": [";
    const std::int32_t keys[4] = {3, 4, 5, 0};
    for (std::int32_t a = 0; a < 4; ++a) {
        const std::int32_t key = keys[a];
        const bool tap = key == 0;
        const std::string choices = tap ? std::string("1+4") : "1+" + st::fmt_int(key);
        st::Feel feel = st::feel_defaults();
        st::FeelReport rep;
        st::parse_feel(text, choices, feel, rep);
        stdemo::Strip strip = stdemo::default_strip();
        strip.start = st::Vec2{55.0f, -0.46f};
        stdemo::FeelLab lab;
        lab.init(strip, feel, text);
        stdemo::LabInput run;
        run.move = 1.0f;
        for (std::int32_t i = 0; i < 60; ++i) {
            lab.step(run);
        }
        const float x0 = lab.body().pos.x;
        const float y0 = lab.body().pos.y;
        std::vector<std::array<float, 3>> pts;
        stdemo::LabInput j = run;
        j.jump_pressed = true;
        j.jump_held = true;
        lab.step(j);
        j.jump_pressed = false;
        pts.push_back({0.0f, 0.0f, 0.0f});   // her feet before the press
        pts.push_back({1.0f, lab.body().pos.x - x0, lab.body().pos.y - y0});   // the press step is step 1
        std::int32_t n = 1;
        while (lab.body().phase != st::BodyPhase::Grounded && n < 400) {
            j.jump_held = !tap || n < 2;
            lab.step(j);
            ++n;
            pts.push_back({static_cast<float>(n), lab.body().pos.x - x0, lab.body().pos.y - y0});
        }
        s += std::string(a > 0 ? ", " : "") + "{\"key\": " + st::fmt_int(key) + ", \"choices\": \"" + choices + "\", \"tap\": " +
             (tap ? "true" : "false") + ", \"run_accel_time\": " + num(static_cast<double>(feel.body.run_accel_time)) +
             ", \"apex_steps\": " + st::fmt_int(feel.body.jump_apex_steps) + ", \"fall_gravity\": " +
             num(static_cast<double>(feel.body.fall_gravity)) + ", \"points\": " + trace_json(pts) + "}";
    }
    s += "]}\n";
    out(s);
    return 0;
}

// The landing classes on the strip's real drops: [name, start x, start y, how].
int cmd_dump_landings(const std::string& data) {
    const std::string text = feel_text(data);
    struct Case {
        const char* name;
        float x;
        float y;
        float move;
        bool walk;
        bool jump;
    };
    const Case cases[] = {
        {"running jump on flat floor (1.10 m)", 55.0f, -0.46f, 1.0f, false, true},
        {"walk off H (1.6 m)", 47.5f, 1.14f, 1.0f, true, false},
        {"run off H, stick forward (1.6 m)", 47.25f, 1.14f, 1.0f, false, false},
        {"walk off P into the gap (2.2 m)", 35.2f, 1.74f, 1.0f, true, false},
        {"run off R, stick forward (2.2 m)", 41.25f, 1.74f, 1.0f, false, false},
    };
    std::string s = "{\"cases\": [";
    bool first = true;
    for (const Case& c : cases) {
        st::Feel feel = st::feel_defaults();
        st::FeelReport rep;
        st::parse_feel(text, "", feel, rep);
        stdemo::Strip strip = stdemo::default_strip();
        strip.start = st::Vec2{c.x, c.y};
        stdemo::FeelLab lab;
        lab.init(strip, feel, text);
        stdemo::LabInput in;
        in.move = c.move;
        in.walk = c.walk;
        std::vector<std::array<float, 3>> pts;
        std::string cls = "-";
        float speed = 0.0f;
        std::int32_t pre = c.jump ? 50 : 0;
        for (std::int32_t i = 0; i < pre; ++i) {
            lab.step(in);
        }
        bool jumped = false;
        bool left_ground = false;
        for (std::int32_t i = 0; i < 400; ++i) {
            stdemo::LabInput si = in;
            if (c.jump && !jumped) {
                si.jump_pressed = true;
                si.jump_held = true;
                jumped = true;
            } else if (c.jump) {
                si.jump_held = true;
            }
            lab.step(si);
            if (lab.body().phase != st::BodyPhase::Grounded) {
                left_ground = true;
            }
            if (left_ground) {
                pts.push_back({static_cast<float>(i), lab.body().pos.x, lab.body().pos.y});
            }
            bool landed = false;
            for (std::int32_t k = 0; k < lab.event_count(); ++k) {
                if (lab.event_at(k).e.kind == st::BodyEventKind::Landed) {
                    cls = std::string(st::landing_class_name(static_cast<st::LandingClass>(lab.event_at(k).e.detail)));
                    speed = lab.event_at(k).e.speed;
                    landed = true;
                }
            }
            if (landed) {
                for (std::int32_t k = 0; k < 40; ++k) {
                    lab.step(in);
                    pts.push_back({static_cast<float>(i + k + 1), lab.body().pos.x, lab.body().pos.y});
                }
                break;
            }
        }
        s += std::string(first ? "" : ", ") + "{\"name\": \"" + c.name + "\", \"class\": \"" + cls + "\", \"speed\": " +
             num(static_cast<double>(speed)) + ", \"points\": " + trace_json(pts) + "}";
        first = false;
    }
    s += "]}\n";
    out(s);
    return 0;
}

// Zone 2 for the diagrams: the strike points, the lamps, the still iron, the strike's arcs and capsule.
int cmd_dump_zone2(const std::string& data) {
    const std::string text = feel_text(data);
    st::Feel feel = st::feel_defaults();
    st::FeelReport rep;
    st::parse_feel(text, "", feel, rep);
    const st::FeelStrike& p = feel.strike;
    const stdemo::Strip strip = stdemo::default_strip();
    std::string s = "{\"points\": [";
    for (std::size_t i = 0; i < strip.world.points.size(); ++i) {
        const st::StrikePoint& q = strip.world.points[i];
        s += std::string(i > 0 ? ", " : "") + "{\"id\": \"" + q.id + "\", \"kind\": \"" + std::string(st::strike_kind_name(q.kind)) +
             "\", \"at\": " + xy(q.at) + ", \"sweep\": " + (q.sweep ? "true" : "false") + ", \"plant\": " + (q.plant ? "true" : "false") +
             ", \"lamp\": " + st::fmt_int(q.lamp) + "}";
    }
    s += "], \"lamps\": [";
    for (std::size_t i = 0; i < strip.world.lamps.size(); ++i) {
        const st::StrikeLamp& l = strip.world.lamps[i];
        s += std::string(i > 0 ? ", " : "") + "{\"id\": \"" + l.id + "\", \"lit\": " + (l.lit ? "true" : "false") + ", \"hour\": " +
             st::fmt_int(l.hour_min) + ", \"takes\": [" + st::fmt_int(l.takes_from_min) + ", " + st::fmt_int(l.takes_to_min) + "]}";
    }
    s += "], \"statics\": [";
    std::vector<stdemo::LabPart> parts;
    stdemo::zone2_statics(strip, parts);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        const stdemo::LabPart& q = parts[i];
        const char* tint = q.tint == stdemo::LabTint::Brass ? "brass" : (q.tint == stdemo::LabTint::Polish ? "polish" : "chalk");
        s += std::string(i > 0 ? ", " : "") + "[" + num(static_cast<double>(q.base.x)) + ", " + num(static_cast<double>(q.base.y)) + ", " +
             num(static_cast<double>(q.size.x)) + ", " + num(static_cast<double>(q.size.y)) + ", \"" + tint + "\"]";
    }
    s += "], \"pigeon\": [" + num(static_cast<double>(strip.pigeon_x0)) + ", " + num(static_cast<double>(strip.pigeon_x1)) + ", " +
         num(static_cast<double>(strip.world.living.empty() ? 0.0f : strip.world.living[0].at.y)) + "]";
    s += ", \"start_b\": " + xy(strip.start_b);
    s += ", \"strike\": {\"shoulder\": " + num(static_cast<double>(p.shoulder_height)) + ", \"ground\": [" +
         num(static_cast<double>(p.ground_radius)) + ", " + num(static_cast<double>(p.ground_lo_deg)) + ", " + num(static_cast<double>(p.ground_hi_deg)) +
         "], \"air\": [" + num(static_cast<double>(p.air_radius)) + ", " + num(static_cast<double>(p.air_lo_deg)) + ", " +
         num(static_cast<double>(p.air_hi_deg)) + "], \"capsule\": [" + num(static_cast<double>(p.plant_depth)) + ", " +
         num(static_cast<double>(p.plant_half_width)) + "], \"apex\": [" + num(static_cast<double>(p.plant_apex_ordinary)) + ", " +
         num(static_cast<double>(p.plant_apex_perfect)) + "]}}\n";
    out(s);
    return 0;
}

// The phase B play-through's route and its strike events.
int cmd_dump_route_b(const std::string& data) {
    feel_script::PlaythroughB play(true, nullptr, feel_text(data));
    play.play();
    std::string s = "{\"route\": [";
    const std::vector<feel_script::RoutePoint>& r = play.route();
    for (std::size_t i = 0; i < r.size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "[" + st::fmt_int(r[i].step) + ", " + num(static_cast<double>(r[i].x)) + ", " +
             num(static_cast<double>(r[i].y)) + ", " + st::fmt_int(r[i].phase) + ", " + st::fmt_int(r[i].section) + "]";
    }
    s += "], \"marks\": [";
    for (std::size_t i = 0; i < play.mark_names().size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + "[\"" + play.mark_names()[i] + "\", " + st::fmt_int(play.mark_steps()[i]) + "]";
    }
    s += "], \"events\": [";
    bool first = true;
    for (const stdemo::LabStrikeEvent& e : play.strike_events()) {
        if (e.e.kind == st::StrikeEventKind::Kindle || e.e.kind == st::StrikeEventKind::Hitch) continue;
        std::string name(st::strike_event_name(e.e.kind));
        if (e.e.kind == st::StrikeEventKind::Contact) name = std::string(st::strike_contact_name(e.e.contact));
        if (e.e.kind == st::StrikeEventKind::PlantResolve) name = e.e.perfect ? "plant perfect" : "plant ordinary";
        s += std::string(first ? "" : ", ") + "[" + st::fmt_int(e.step) + ", \"" + name + "\", " + num(static_cast<double>(e.e.at.x)) + ", " +
             num(static_cast<double>(e.e.at.y)) + "]";
        first = false;
    }
    s += "]}\n";
    out(s);
    return 0;
}

// dump-goal (pass J-2, J5): three moments of the goal as JSON for draw_goal.py: the round running (post 3 lit),
// the hint at post 5 (60 s there with an evening pole), the end (3 s after every lamp burns).
namespace goal_dump {

void walk_to(stdemo::FeelLab& lab, float x) {
    for (std::int32_t i = 0; i < 2000 && std::fabs(lab.body().pos.x - x) > 0.04f; ++i) {
        stdemo::LabInput in;
        in.move = x > lab.body().pos.x ? 1.0f : -1.0f;
        in.walk = true;
        lab.step(in);
    }
    for (std::int32_t i = 0; i < 60; ++i) lab.step(stdemo::LabInput());
    if (lab.body().facing < 0) {
        stdemo::LabInput in;
        in.move = 1.0f;
        in.walk = true;
        lab.step(in);
        for (std::int32_t i = 0; i < 30; ++i) lab.step(stdemo::LabInput());
    }
}

void sweep(stdemo::FeelLab& lab) {
    stdemo::LabInput in;
    in.strike_pressed = true;
    in.strike_held = true;
    lab.step(in);
    for (std::int32_t i = 0; i < 90; ++i) lab.step(stdemo::LabInput());
}

std::string snapshot(const stdemo::FeelLab& lab, const char* label) {
    std::vector<std::string> lines;
    lab.goal_lines(lines);
    std::string s = std::string("{\"label\": \"") + label + "\", \"lines\": [";
    for (std::size_t i = 0; i < lines.size(); ++i) s += std::string(i > 0 ? ", " : "") + "\"" + lines[i] + "\"";
    s += "], \"hint\": ";
    std::string hint;
    st::Vec3 at;
    if (lab.goal_hint(hint, at)) {
        s += "{\"text\": \"" + hint + "\", \"x\": " + num(static_cast<double>(at.x)) + ", \"y\": " + num(static_cast<double>(at.y)) + "}";
    } else {
        s += "null";
    }
    s += ", \"sky_hour\": " + num(static_cast<double>(lab.goal_sky_hour(9.0f))) + ", \"her\": " + xy(lab.body().pos) +
         ", \"pole_lit\": " + (lab.strike().pole.lit ? "true" : "false") + ", \"pole_hour\": " + st::fmt_int(lab.strike().pole.hour_min) +
         ", \"lamps\": [";
    for (std::size_t i = 0; i < lab.world().lamps.size(); ++i) {
        const st::StrikeLamp& l = lab.world().lamps[i];
        s += std::string(i > 0 ? ", " : "") + "{\"id\": \"" + l.id + "\", \"x\": " + num(static_cast<double>(l.flame.x)) + ", \"y\": " +
             num(static_cast<double>(l.flame.y)) + ", \"lit\": " + (l.lit ? "true" : "false") + ", \"hour\": " + st::fmt_int(l.hour_min) + "}";
    }
    s += "]}";
    return s;
}

}  // namespace goal_dump

int cmd_dump_goal(const std::string& data) {
    const std::string text = feel_text(data);
    st::Feel feel = st::feel_defaults();
    st::FeelReport rep;
    st::parse_feel(text, stdemo::lab_start_choices, feel, rep);
    stdemo::Strip strip = stdemo::default_strip();
    strip.start = strip.start_b;
    std::string s = "{\"moments\": [";
    {
        stdemo::FeelLab lab;
        lab.init(strip, feel, text);
        goal_dump::sweep(lab);
        goal_dump::walk_to(lab, 56.15f);
        goal_dump::sweep(lab);
        goal_dump::walk_to(lab, 59.45f);
        goal_dump::sweep(lab);
        s += goal_dump::snapshot(lab, "the round running: post 3 lit");
        goal_dump::walk_to(lab, 69.35f);
        goal_dump::sweep(lab);
        goal_dump::walk_to(lab, 66.6f);
        stdemo::LabInput cap;
        cap.cap_pressed = true;
        cap.cap_held = true;
        lab.step(cap);
        for (std::int32_t i = 0; i < 30; ++i) lab.step(stdemo::LabInput());
        goal_dump::walk_to(lab, 62.8f);
        goal_dump::sweep(lab);
        goal_dump::walk_to(lab, 65.8f);
        goal_dump::sweep(lab);
        for (std::int32_t i = 0; i < 3 * 120 + 30; ++i) lab.step(stdemo::LabInput());
        s += ", " + goal_dump::snapshot(lab, "the end: 3 s after every lamp burns");
    }
    {
        stdemo::FeelLab lab;
        lab.init(strip, feel, text);
        goal_dump::sweep(lab);
        goal_dump::walk_to(lab, 66.4f);
        for (std::int32_t i = 0; i < stdemo::lab_goal_hint_steps; ++i) lab.step(stdemo::LabInput());
        s += ", " + goal_dump::snapshot(lab, "the hint: 60 s at post 5 with an evening pole");
    }
    s += "]}\n";
    out(s);
    return 0;
}

// ---- J4 (pass J-2): the mannequin's motion, measured and dumped ----

// The two endpoints of a part relative to her feet (base, and base + its up axis x its length).
void part_ends(const stdemo::LabPart& part, st::Vec2 root, st::Vec2& a, st::Vec2& b) {
    const float r = part.roll_deg * 3.14159265f / 180.0f;
    a = st::Vec2{part.base.x - root.x, part.base.y - root.y};
    b = st::Vec2{a.x - std::sin(r) * part.size.y, a.y + std::cos(r) * part.size.y};
}

// The mannequin's 18 parts (before pass L), and the living body's 43 (st_lab_figure.h; pass O: the pole in four).
const char* part_name(std::int32_t id, bool living) {
    static const char* names[] = {"pelvis",   "torso",    "head",     "far thigh", "far shin",  "near thigh", "near shin",
                                  "far upper arm", "far forearm", "near upper arm", "near forearm", "coat",  "coat tail 1",
                                  "coat tail 2", "coat tail 3", "coat tail 4", "pole", "pole hood"};
    static const char* living_names[] = {"pelvis", "waist", "chest", "nose", "head", "hair", "left thigh", "left shin", "left foot", "right thigh",
                                         "right shin", "right foot", "left upper arm", "left forearm", "left hand", "right upper arm", "right forearm",
                                         "right hand", "braid 1", "braid 2", "braid 3", "braid 4", "braid 5", "braid tie", "scarf", "scarf end 1",
                                         "scarf end 2", "scarf end 3", "coat tail 1", "coat tail 2", "coat tail 3", "coat tail 4", "left flap 1",
                                         "left flap 2", "right flap 1", "right flap 2", "pole", "pole hood", "pole sleeve 1", "pole sleeve 2",
                                         "pole 2", "pole 3", "pole 4"};
    if (living) return id >= 0 && id < 43 ? living_names[id] : "part";
    return id >= 0 && id < 18 ? names[id] : "part";
}

// Single-step pops of the living body (pass L): a part end that moves, in the world, more than `over` metres in
// one step and more than 2.5 times what it moved in the step before and in the step after (a jump, not a fast
// motion). Steps on which she is placed are left out. Counted apart: her body (pelvis to hands) and her cloth and
// hair; the pole is not counted (an aim puts it on its point at once, by rule).
struct PopMeter {
    static constexpr std::int32_t counted = stdemo::figure_part_pole;
    std::array<std::array<float, counted>, 3> moved = {};
    std::array<bool, 3> valid = {false, false, false};
    std::array<std::uint32_t, 3> at = {};
    std::array<bool, 3> snap = {};    // pass O: a step of the snap (the brief: her hands may move fast there, nothing else)
    stdemo::LabPose last;
    bool have = false;
    float over = 0.06f;
    std::int32_t body = 0;
    std::int32_t cloth = 0;
    float worst = 0.0f;
    std::int32_t worst_part = -1;
    std::uint32_t worst_step = 0;
    void feed(const stdemo::LabPose& now, bool placed, std::uint32_t step, bool snap_step = false) {
        snap[0] = snap[1];
        snap[1] = snap[2];
        snap[2] = snap_step;
        moved[0] = moved[1];
        moved[1] = moved[2];
        valid[0] = valid[1];
        valid[1] = valid[2];
        at[0] = at[1];
        at[1] = at[2];
        valid[2] = have && !placed && now.count == stdemo::figure_part_count && last.count == stdemo::figure_part_count;
        at[2] = step;
        if (valid[2]) {
            for (std::int32_t i = 0; i < counted; ++i) {
                const std::size_t k = static_cast<std::size_t>(i);
                st::Vec2 a0;
                st::Vec2 b0;
                st::Vec2 a1;
                st::Vec2 b1;
                part_ends(last.parts[k], st::Vec2{}, a0, b0);
                part_ends(now.parts[k], st::Vec2{}, a1, b1);
                moved[2][k] = st::max_of(st::length(a1 - a0), st::length(b1 - b0));
            }
        }
        if (valid[0] && valid[1] && valid[2]) {
            for (std::int32_t i = 0; i < counted; ++i) {
                const std::size_t k = static_cast<std::size_t>(i);
                const float m = moved[1][k];
                if (snap[1] && (i == stdemo::figure_part_arm + 2 || i == stdemo::figure_part_arm + 5)) continue;
                if (m > over && m > 2.5f * st::max_of(moved[0][k], moved[2][k])) {
                    if (std::getenv("FEEL_FIGURE_DEBUG") != nullptr) {
                        std::fprintf(stderr, "  pop %.3f m step %u part %d\n", static_cast<double>(m), at[1], i);
                    }
                    if (i < 18) {
                        ++body;
                    } else {
                        ++cloth;
                    }
                    if (m > worst) {
                        worst = m;
                        worst_part = i;
                        worst_step = at[1];
                    }
                }
            }
        }
        last = now;
        have = true;
    }
};

// pose-jumps <record>...: replays each record step by step and measures, for every mannequin part, how far
// each of its two endpoints moves in one step relative to her feet (the pop measure of J4). Steps where the
// body is placed (E, a void cut's return) are left out: the whole figure moves with her there.
int cmd_pose_jumps(int argc, char** argv) {
    const bool living = arg_value(argc, argv, "--figure", "new") != "old";
    std::int32_t at_step = 0;
    for (const char c : arg_value(argc, argv, "--at", "")) {
        if (c >= '0' && c <= '9') at_step = at_step * 10 + (c - '0');
    }
    const std::int32_t pole_from = living ? stdemo::figure_part_pole : 16;   // the pole's parts (an aim puts them on the point)
    const std::int32_t body_parts = living ? 18 : 12;                        // pelvis .. hands (living) / pelvis .. coat (mannequin)
    float best = 0.0f;
    std::string best_where;
    std::int32_t over_10cm = 0;
    std::int32_t over_5cm = 0;
    std::uint32_t steps_total = 0;
    std::array<float, stdemo::lab_max_parts> per_part = {};
    std::array<std::string, stdemo::lab_max_parts> per_where;
    float contact_max = 0.0f;   // the pole on an aim's first step (ACTION 9.2)
    float change_max = 0.0f;    // the largest on a step where the pose kind changes (the snaps of blocked poses)
    float body_noroll_max = 0.0f;   // the body's parts (pelvis .. coat, not the tail or the pole), outside a roll
    for (std::int32_t a = 2; a < argc; ++a) {
        const std::string path = argv[a];
        if (path.rfind("--", 0) == 0) break;
        std::string text;
        stdemo::FeelRecord record;
        stdemo::ReplayError err;
        if (!read_file(path, text) || !stdemo::parse_feel_record(text, record, err)) {
            std::fprintf(stderr, "feel_tool: could not read the record %s\n", path.c_str());
            return 2;
        }
        stdemo::FeelLab lab;
        lab.set_figure_style(living ? stdemo::LabFigureStyle::Living : stdemo::LabFigureStyle::Mannequin);
        lab.init(stdemo::default_strip(), st::feel_defaults(), "");
        stdemo::FeelReplay rp;
        std::string why;
        if (!rp.begin(record, lab, 0.0f, why)) {
            std::fprintf(stderr, "feel_tool: replay refused: %s\n", why.c_str());
            return 1;
        }
        stdemo::LabPose prev = lab.pose();
        std::int32_t returns = lab.measures().returns;
        bool prev_connected = lab.strike().connected;
        std::int32_t prev_latched = lab.strike().latched;
        while (!rp.finished()) {
            rp.step(lab, nullptr);
            const stdemo::LabPose& now = lab.pose();
            bool placed = lab.measures().returns != returns;
            returns = lab.measures().returns;
            for (std::int32_t k = 0; k < lab.event_count(); ++k) {
                if (lab.event_at(k).e.kind == st::BodyEventKind::Respawned) placed = true;
            }
            // the aim's first step (a sweep's contact, a plant's latch): the pole is put on the point (ACTION 9.2),
            // counted apart
            const bool contact = (lab.strike().phase == st::StrikePhase::Sweep && lab.strike().connected && !prev_connected) ||
                                 (lab.strike().phase == st::StrikePhase::Plant && lab.strike().latched >= 0 && prev_latched < 0);
            prev_connected = lab.strike().connected;
            prev_latched = lab.strike().latched;
            if (!placed && now.count == prev.count) {
                ++steps_total;
                for (std::int32_t i = 0; i < now.count; ++i) {
                    st::Vec2 a0;
                    st::Vec2 b0;
                    st::Vec2 a1;
                    st::Vec2 b1;
                    part_ends(prev.parts[static_cast<std::size_t>(i)], prev.root, a0, b0);
                    part_ends(now.parts[static_cast<std::size_t>(i)], now.root, a1, b1);
                    const float j = st::max_of(st::length(a1 - a0), st::length(b1 - b0));
                    if (contact && i >= pole_from) {
                        contact_max = st::max_of(contact_max, j);
                        continue;
                    }
                    if (j > per_part[static_cast<std::size_t>(i)]) {
                        per_part[static_cast<std::size_t>(i)] = j;
                        per_where[static_cast<std::size_t>(i)] = path.substr(path.find_last_of('/') + 1) + " step " + st::fmt_int(lab.steps()) + ", " +
                                                                 std::string(stdemo::pose_kind_name(prev.kind)) + " -> " +
                                                                 std::string(stdemo::pose_kind_name(now.kind));
                    }
                    if (j > best) {
                        best = j;
                        best_where = path.substr(path.find_last_of('/') + 1) + " step " + st::fmt_int(lab.steps()) + ", " + part_name(i, living) + ", " +
                                     std::string(stdemo::pose_kind_name(prev.kind)) + " -> " + std::string(stdemo::pose_kind_name(now.kind));
                    }
                }
                float step_max = 0.0f;
                std::int32_t step_part = -1;
                for (std::int32_t i = 0; i < now.count; ++i) {
                    st::Vec2 a0;
                    st::Vec2 b0;
                    st::Vec2 a1;
                    st::Vec2 b1;
                    part_ends(prev.parts[static_cast<std::size_t>(i)], prev.root, a0, b0);
                    part_ends(now.parts[static_cast<std::size_t>(i)], now.root, a1, b1);
                    const float jj = (contact && i >= pole_from) ? 0.0f : st::max_of(st::length(a1 - a0), st::length(b1 - b0));
                    if (jj > step_max) {
                        step_max = jj;
                        step_part = i;
                    }
                }
                if (at_step > 0 && lab.steps() + 4 >= static_cast<std::uint32_t>(at_step) && lab.steps() <= static_cast<std::uint32_t>(at_step) + 4) {
                    // --at <step>: what the body does around one step (to find what a jump of the figure comes from)
                    const st::BodyMotion& bm = lab.body();
                    out("  at " + st::fmt_int(lab.steps()) + ": " + std::string(stdemo::pose_kind_name(now.kind)) + " phase " +
                        st::fmt_int(static_cast<std::int32_t>(bm.phase)) + " pos " + feel_script::fixed(static_cast<double>(bm.pos.x), 3) + ", " +
                        feel_script::fixed(static_cast<double>(bm.pos.y), 3) + " vel " + feel_script::fixed(static_cast<double>(bm.vel.x), 2) + ", " +
                        feel_script::fixed(static_cast<double>(bm.vel.y), 2) + " air " + st::fmt_int(bm.air_steps) + " recovery " + st::fmt_int(bm.recovery_left) +
                        " events " + st::fmt_int(lab.event_count()) + " strike " + st::fmt_int(static_cast<std::int32_t>(lab.strike().phase)) +
                        "; largest move " + feel_script::fixed(static_cast<double>(step_max), 3) + " m (" + part_name(step_part, living) + ")");
                    if (living) {
                        const stdemo::FigureSkeleton& fk = lab.figure().skeleton();
                        out("; pole " + feel_script::fixed(static_cast<double>(fk.pole_foot.x - bm.pos.x), 2) + ", " +
                            feel_script::fixed(static_cast<double>(fk.pole_foot.y - bm.pos.y), 2) + " -> " +
                            feel_script::fixed(static_cast<double>(fk.pole_tip.x - bm.pos.x), 2) + ", " +
                            feel_script::fixed(static_cast<double>(fk.pole_tip.y - bm.pos.y), 2) + " mode " + st::fmt_int(lab.figure().pole_mode()) +
                            (lab.figure().pole_aimed() ? " aimed" : "") + " facing " + st::fmt_int(bm.facing));
                        for (std::int32_t q = 0; q < 2; ++q) {
                            const stdemo::FigureFoot& ft = lab.figure().foot(q);
                            out(std::string("; foot ") + (ft.planted ? "on " : "off ") + feel_script::fixed(static_cast<double>(ft.ankle.x - bm.pos.x), 2) + ", " +
                                feel_script::fixed(static_cast<double>(ft.ankle.y - bm.pos.y), 2));
                        }
                    }
                    out("\n");
                }
                if (step_max > 0.25f && std::getenv("FEEL_POSE_DEBUG") != nullptr) {
                    out("  debug " + path.substr(path.find_last_of('/') + 1) + " step " + st::fmt_int(lab.steps()) + " " +
                        feel_script::fixed(static_cast<double>(step_max), 3) + " " + std::string(stdemo::pose_kind_name(prev.kind)) + " -> " +
                        std::string(stdemo::pose_kind_name(now.kind)) + " strike " + st::fmt_int(static_cast<std::int32_t>(lab.strike().phase)) +
                        " facing " + st::fmt_int(lab.body().facing) + " " + part_name(step_part, living) + "\n");
                }
                if (prev.kind != now.kind) change_max = st::max_of(change_max, step_max);
                float body_max = 0.0f;
                for (std::int32_t i = 0; i < now.count && i < body_parts; ++i) {
                    st::Vec2 a0;
                    st::Vec2 b0;
                    st::Vec2 a1;
                    st::Vec2 b1;
                    part_ends(prev.parts[static_cast<std::size_t>(i)], prev.root, a0, b0);
                    part_ends(now.parts[static_cast<std::size_t>(i)], now.root, a1, b1);
                    body_max = st::max_of(body_max, st::max_of(st::length(a1 - a0), st::length(b1 - b0)));
                }
                if (!(prev.kind == stdemo::PoseKind::Roll && now.kind == stdemo::PoseKind::Roll)) {
                    body_noroll_max = st::max_of(body_noroll_max, body_max);
                }
                if (step_max > 0.10f) ++over_10cm;
                if (step_max > 0.05f) ++over_5cm;
            }
            prev = now;
        }
    }
    out("pose jumps over " + st::fmt_int(steps_total) + " steps: the largest " + feel_script::fixed(static_cast<double>(best), 3) + " m (" +
        best_where + "); steps with a part moving more than 5 cm: " + st::fmt_int(over_5cm) + ", more than 10 cm: " + st::fmt_int(over_10cm) +
        "\n  on a step where the pose kind changes: " + feel_script::fixed(static_cast<double>(change_max), 3) +
        " m; the body's parts (" + (living ? "pelvis to hands" : "pelvis to coat") + ") outside a roll's own turn: " +
        feel_script::fixed(static_cast<double>(body_noroll_max), 3) +
        " m\n  the pole on an aim's first step (a sweep's contact, a plant's latch: ACTION 9.2, apart): " +
        feel_script::fixed(static_cast<double>(contact_max), 3) + " m\n");
    for (std::int32_t i = 0; i < stdemo::lab_max_parts; ++i) {
        if (per_part[static_cast<std::size_t>(i)] > 0.0f) {
            out("  " + std::string(part_name(i, living)) + " " + feel_script::fixed(static_cast<double>(per_part[static_cast<std::size_t>(i)]), 3) + " m (" +
                per_where[static_cast<std::size_t>(i)] + ")\n");
        }
    }
    return 0;
}

// dump-motion: the mannequin every 2nd step through four moves on flat zone-3 floor (a running jump, a
// standing jump, the 1.6 m hard landing off H, a turn at a run), with the dust glows: JSON for draw_motion.py.
int cmd_dump_motion(const std::string& data) {
    const std::string text = feel_text(data);
    struct Move {
        const char* name;
        float x;
        float y;
    };
    const Move moves[4] = {{"running jump", 76.0f, -0.46f}, {"standing jump", 80.0f, -0.46f}, {"landing (walk off H, 1.6 m)", 47.4f, 1.14f},
                           {"turn at a run", 84.0f, -0.46f}};
    std::string s = "{\"moves\": [";
    for (std::int32_t m = 0; m < 4; ++m) {
        st::Feel feel = st::feel_defaults();
        st::FeelReport rep;
        st::parse_feel(text, "1+4", feel, rep);
        stdemo::Strip strip = stdemo::default_strip();
        strip.start = st::Vec2{moves[m].x, moves[m].y};
        stdemo::FeelLab lab;
        lab.set_strike_layer(false);
        lab.init(strip, feel, text);
        s += std::string(m > 0 ? ", " : "") + "{\"name\": \"" + moves[m].name + "\", \"frames\": [";
        bool first = true;
        for (std::int32_t i = 0; i < 150; ++i) {
            stdemo::LabInput in;
            if (m == 0) {
                in.move = 1.0f;
                in.jump_pressed = i == 40;
                in.jump_held = i >= 40 && i < 100;
            } else if (m == 1) {
                in.jump_pressed = i == 20;
                in.jump_held = i >= 20 && i < 90;
            } else if (m == 2) {
                in.move = i < 70 ? 1.0f : 0.0f;
                in.walk = true;
            } else {
                in.move = i < 50 ? 1.0f : -1.0f;
            }
            lab.step(in);
            if (i % 2 != 1) continue;
            const stdemo::LabPose& p = lab.pose();
            stdemo::LabWorldView wv;
            lab.world_view(wv);
            s += std::string(first ? "" : ", ") + "{\"step\": " + st::fmt_int(i + 1) + ", \"kind\": \"" + std::string(stdemo::pose_kind_name(p.kind)) +
                 "\", \"root\": " + xy(p.root) + ", \"parts\": [";
            first = false;
            for (std::int32_t k = 0; k < p.count; ++k) {
                const stdemo::LabPart& q = p.parts[static_cast<std::size_t>(k)];
                s += std::string(k > 0 ? ", " : "") + "[" + st::fmt_int(static_cast<std::int32_t>(q.shape)) + ", " +
                     st::fmt_int(static_cast<std::int32_t>(q.tint)) + ", " + num(static_cast<double>(q.base.x)) + ", " +
                     num(static_cast<double>(q.base.y)) + ", " + num(static_cast<double>(q.base.z)) + ", " + num(static_cast<double>(q.size.x)) +
                     ", " + num(static_cast<double>(q.size.y)) + ", " + num(static_cast<double>(q.roll_deg)) + "]";
            }
            s += "], \"glows\": [";
            bool g0 = true;
            for (std::int32_t k = 0; k < wv.glow_count; ++k) {
                const stdemo::LabGlow& g = wv.glows[static_cast<std::size_t>(k)];
                if (g.intensity <= 0.0f) continue;
                s += std::string(g0 ? "" : ", ") + "[" + st::fmt_int(static_cast<std::int32_t>(g.kind)) + ", " + num(static_cast<double>(g.pos.x)) +
                     ", " + num(static_cast<double>(g.pos.y)) + ", " + num(static_cast<double>(g.size)) + ", " +
                     num(static_cast<double>(g.intensity)) + "]";
                g0 = false;
            }
            const stdemo::LabCameraView& c = lab.camera();
            s += "], \"camera_y\": " + num(static_cast<double>(c.target.y)) + "}";
        }
        s += "]}";
    }
    s += "]}\n";
    out(s);
    return 0;
}

// =================================================================================================
// Pass L: the motion sheets (dump-sheets) and the living body's measures (figure-measures)
// =================================================================================================
std::string part_json(const stdemo::LabPart& q) {
    // (stage 2: a kit piece carries its index into probe_feel.json "kit".pieces as a 9th number; only dump-breath --kit makes them)
    return "[" + st::fmt_int(static_cast<std::int32_t>(q.shape)) + ", " + st::fmt_int(static_cast<std::int32_t>(q.tint)) + ", " +
           num(static_cast<double>(q.base.x)) + ", " + num(static_cast<double>(q.base.y)) + ", " + num(static_cast<double>(q.base.z)) + ", " +
           num(static_cast<double>(q.size.x)) + ", " + num(static_cast<double>(q.size.y)) + ", " + num(static_cast<double>(q.roll_deg)) +
           (q.kit >= 0 ? ", " + st::fmt_int(static_cast<std::int32_t>(q.kit)) : std::string()) + "]";
}

struct SheetFrame {
    std::int32_t step = 0;
    std::string json;
};

// One run of the lab under scripted inputs; every 2nd step's drawing is kept (60 a second).
class SheetTake {
public:
    // first_step: the take's steps are numbered from there (two takes of one strip must not print the same frame
    // index twice: the jury is told which cells hold which move)
    SheetTake(bool old_figure, st::Vec2 start, const std::string& text, std::int32_t first_step = 0) : steps_(first_step) {
        st::Feel feel = st::feel_defaults();
        st::FeelReport rep;
        st::parse_feel(text, "1+4", feel, rep);
        stdemo::Strip strip = stdemo::default_strip();
        strip.start = start;
        lab_.set_figure_style(old_figure ? stdemo::LabFigureStyle::Mannequin : stdemo::LabFigureStyle::Living);
        lab_.init(strip, feel, text);
    }
    stdemo::FeelLab& lab() { return lab_; }
    std::int32_t steps() const { return steps_; }
    void go(const stdemo::LabInput& in) {
        lab_.step(in);
        ++steps_;
        if (lab_.figure_style() == stdemo::LabFigureStyle::Living) {
            for (std::int32_t i = 0; i < 2; ++i) {
                const stdemo::FigureFoot& ft = lab_.figure().foot(i);
                if (ft.planted && !ft.sliding) worst_slide_ = st::max_of(worst_slide_, ft.slide);
            }
        }
        if (steps_ % 2 != 0) return;
        const stdemo::LabPose& p = lab_.pose();
        stdemo::LabWorldView wv;
        lab_.world_view(wv);
        std::string s = "{\"step\": " + st::fmt_int(steps_) + ", \"kind\": \"" + std::string(stdemo::pose_kind_name(p.kind)) + "\", \"facing\": " +
                        st::fmt_int(lab_.body().facing) + ", \"root\": [" +
                        num(static_cast<double>(p.root.x)) + ", " + num(static_cast<double>(p.root.y)) + "], \"parts\": [";
        for (std::int32_t k = 0; k < p.count; ++k) {
            s += std::string(k > 0 ? ", " : "") + part_json(p.parts[static_cast<std::size_t>(k)]);
        }
        s += "], \"world\": [";
        bool w0 = true;
        for (std::int32_t k = 0; k < wv.part_count; ++k) {
            const stdemo::LabPart& q = wv.parts[static_cast<std::size_t>(k)];
            if (std::fabs(q.base.x - p.root.x) > 6.0f) continue;
            s += std::string(w0 ? "" : ", ") + part_json(q);
            w0 = false;
        }
        s += "], \"glows\": [";
        bool g0 = true;
        for (std::int32_t k = 0; k < wv.glow_count; ++k) {
            const stdemo::LabGlow& g = wv.glows[static_cast<std::size_t>(k)];
            if (g.intensity <= 0.0f || std::fabs(g.pos.x - p.root.x) > 6.0f) continue;
            s += std::string(g0 ? "" : ", ") + "[" + st::fmt_int(static_cast<std::int32_t>(g.kind)) + ", " + num(static_cast<double>(g.pos.x)) + ", " +
                 num(static_cast<double>(g.pos.y)) + ", " + num(static_cast<double>(g.size)) + ", " + num(static_cast<double>(g.intensity)) + ", " +
                 num(static_cast<double>(g.r)) + ", " + num(static_cast<double>(g.g)) + ", " + num(static_cast<double>(g.b)) + "]";
            g0 = false;
        }
        s += "]";
        if (lab_.figure_style() == stdemo::LabFigureStyle::Living) {
            s += ", \"feet\": [";
            for (std::int32_t i = 0; i < 2; ++i) {
                const stdemo::FigureFoot& ft = lab_.figure().foot(i);
                s += std::string(i > 0 ? ", " : "") + "[" + (ft.planted ? "1" : "0") + ", " + (ft.sliding ? "1" : "0") + ", " +
                     num(static_cast<double>(ft.slide)) + ", " + num(static_cast<double>(ft.contact.x)) + ", " + num(static_cast<double>(ft.contact.y)) + "]";
            }
            s += "], \"act\": [" + st::fmt_int(lab_.figure().idle_act()) + ", " + st::fmt_int(lab_.figure().idle_act_age()) + "]";
        }
        s += "}";
        frames_.push_back(SheetFrame{steps_, s});
    }
    void idle(std::int32_t n) {
        for (std::int32_t i = 0; i < n; ++i) go(stdemo::LabInput());
    }
    void move(std::int32_t n, float dir, bool walk) {
        stdemo::LabInput in;
        in.move = dir;
        in.walk = walk;
        for (std::int32_t i = 0; i < n; ++i) go(in);
    }
    // A jump pressed now and held `hold` steps, with this move.
    void jump(std::int32_t hold, float dir) {
        stdemo::LabInput in;
        in.move = dir;
        in.jump_pressed = true;
        in.jump_held = true;
        go(in);
        in.jump_pressed = false;
        for (std::int32_t i = 1; i < hold; ++i) go(in);
    }
    bool grounded() const { return lab_.body().phase == st::BodyPhase::Grounded; }
    // One part of the take for a strip: the frames from 24 steps before `from` (the onion skin) to `to`; the
    // strip shows every `every`-th step from `from`. base_y: the floor the cells stand on; height: the cell's.
    std::string segment(const char* name, std::int32_t from, std::int32_t to, std::int32_t every, float base_y, float height) const {
        from = st::max_of(from - from % every, every);   // on the strip's own grid (a frame index is a whole number)
        std::string s = std::string("{\"name\": \"") + name + "\", \"show\": [" + st::fmt_int(from) + ", " + st::fmt_int(to) + ", " + st::fmt_int(every) +
                        "], \"base_y\": " + num(static_cast<double>(base_y)) + ", \"height\": " + num(static_cast<double>(height)) + ", \"frames\": [";
        bool first = true;
        for (const SheetFrame& f : frames_) {
            if (f.step < from - 24 || f.step > to) continue;
            s += std::string(first ? "" : ", ") + f.json;
            first = false;
        }
        return s + "]}";
    }
    float worst_slide() const { return worst_slide_; }

private:
    stdemo::FeelLab lab_;
    std::vector<SheetFrame> frames_;
    std::int32_t steps_ = 0;
    float worst_slide_ = 0.0f;
};

// The scripted inputs of the four strips (the same for the old and the new figure: the body under both is the
// same, step for step). floor: zone 3's flat floor.
constexpr float sheet_floor = -0.46f;

// A look at other moments of the stride (development only; unset, the sheets are the sheets): with
// FEEL_SHEET_SHIFT=<steps> the sprint of strip 1 and the run before the turn of strip 2 last that many steps
// longer, so the stop and the turn fall on another footing; FEEL_SHEET_MIRROR=1 runs strip 2 the other way.
std::int32_t sheet_shift() {
    const char* v = std::getenv("FEEL_SHEET_SHIFT");
    return v != nullptr ? st::clamp_of(std::atoi(v), 0, 200) : 0;
}

float sheet_way() {
    const char* v = std::getenv("FEEL_SHEET_MIRROR");
    return v != nullptr && v[0] == '1' ? -1.0f : 1.0f;
}

// Strip 1: a walk into a run into a sprint and a skid stop. The sprint is the run cap inside a full breath
// (FeelBody::run_cap_bonus_max, 5.7 m/s: A7.6); the lab has no breath yet, so the sheet sets the bonus itself
// (FeelLab::set_run_cap_bonus: the body's own field, which st_breath will write).
std::string sheet_strip_1(bool old_figure, const std::string& text, float* slide) {
    SheetTake t(old_figure, st::Vec2{76.0f, sheet_floor}, text);
    t.idle(24);
    t.move(196, 1.0f, true);
    t.move(100, 1.0f, false);
    t.lab().set_run_cap_bonus(t.lab().numbers().run_cap_bonus_max);
    t.move(72 + sheet_shift(), 1.0f, false);
    t.idle(84);
    if (slide != nullptr) *slide = t.worst_slide();
    return "{\"name\": \"walk, run, sprint, skid stop\", \"segments\": [" + t.segment("walk into run into sprint and a skid stop", 16, 472 + sheet_shift(), 4, sheet_floor, 2.45f) +
           "]}";
}

// Strip 2: a turn at a run, and a start from standstill.
std::string sheet_strip_2(bool old_figure, const std::string& text, float* slide) {
    const float way = sheet_way();
    SheetTake t(old_figure, st::Vec2{way > 0.0f ? 80.0f : 84.0f, sheet_floor}, text);
    if (way < 0.0f) {
        t.move(2, -1.0f, true);   // (the mirrored look: she turns to face west first)
        t.idle(60);
    }
    t.move(64 + sheet_shift(), way, false);
    t.move(72, -way, false);
    t.idle(32);
    t.move(2, 1.0f, true);    // (not shown: she turns to face east again, and stands)
    t.idle(74);
    const std::int32_t started = t.steps();
    t.move(96, 1.0f, false);
    // pass L2: a standing about-face. She walks on a few steps and stands; a tap of the stick the other way turns
    // her round (the only way the body turns), well before her first idle act.
    t.move(60, 1.0f, true);
    t.idle(64);
    const std::int32_t about = t.steps();
    t.move(2, -1.0f, true);
    t.idle(112);
    if (slide != nullptr) *slide = t.worst_slide();
    return "{\"name\": \"turn at a run, start from standstill, a standing about-face\", \"segments\": [" + t.segment("a turn at a run", 40, 164 + sheet_shift() + (way < 0.0f ? 62 : 0), 4, sheet_floor, 2.45f) + ", " +
           t.segment("a start from standstill", started - 16, started + 92, 4, sheet_floor, 2.45f) + ", " +
           t.segment("a standing about-face", about - 12, about + 72, 4, sheet_floor, 2.45f) + "]}";
}

// Strip 3: a standing jump, a running jump, and the hard landing off H (1.6 m).
std::string sheet_strip_3(bool old_figure, const std::string& text, float* slide) {
    SheetTake t(old_figure, st::Vec2{78.0f, sheet_floor}, text);
    t.idle(24);
    t.jump(40, 0.0f);
    while (t.steps() < 136) t.idle(1);
    t.move(48, 1.0f, false);
    const std::int32_t run_jump = t.steps();
    t.jump(40, 1.0f);
    while (t.steps() < run_jump + 96) t.move(1, 1.0f, false);
    t.idle(40);
    // (numbered after the jumps' take: no frame index of the strip is printed twice)
    constexpr std::int32_t h_first = 320;
    SheetTake h(old_figure, st::Vec2{47.35f, 1.14f}, text, h_first);
    h.idle(12);
    std::int32_t landed = -1;
    for (std::int32_t i = 0; i < 200 && h.steps() < h_first + 220; ++i) {
        const bool was_air = !h.grounded();
        h.move(1, landed < 0 ? 1.0f : 0.0f, true);
        if (landed < 0 && was_air && h.grounded()) landed = h.steps();
        if (landed >= 0 && h.steps() > landed + 76) break;
    }
    if (landed < 0) landed = h.steps() - 76;
    if (slide != nullptr) *slide = st::max_of(t.worst_slide(), h.worst_slide());
    return "{\"name\": \"standing jump, running jump, hard landing from 1.6 m\", \"segments\": [" + t.segment("a standing jump", 12, 128, 4, sheet_floor, 3.85f) + ", " +
           t.segment("a running jump", run_jump - 28, run_jump + 92, 4, sheet_floor, 3.85f) + ", " +
           h.segment("a hard landing from 1.6 m", landed - 60, landed + 72, 4, sheet_floor, 3.85f) + "]}";
}

// Strip 4: ten seconds of idle (shown every 1/5 s: pass L2, the idle's acts), then, in a take of its own that begins
// at rest again, a strike (post 1: the capped pole takes its flame) and a pole plant with its spring (bollard 1, as
// the phase B play-through does it).
std::string sheet_strip_4(bool old_figure, const std::string& text, float* slide) {
    const stdemo::Strip strip = stdemo::default_strip();
    SheetTake rest(old_figure, strip.start_b, text);
    rest.idle(1204);
    // (numbered after the idle's take. 62 steps of rest, not 60: the strike's three steps of wind-up then fall
    // across a cell of the strip instead of between two of them)
    SheetTake t(old_figure, strip.start_b, text, 1280);
    t.idle(62);
    const std::int32_t struck = t.steps();
    {
        stdemo::LabInput in;
        in.strike_pressed = true;
        in.strike_held = true;
        t.go(in);
        in.strike_pressed = false;
        for (std::int32_t i = 0; i < 5; ++i) t.go(in);
    }
    while (t.steps() < struck + 124) t.idle(1);
    // a step back for a run-up, facing east again
    for (std::int32_t i = 0; i < 200 && t.lab().body().pos.x > 52.9f; ++i) t.move(1, -1.0f, true);
    t.idle(30);
    t.move(2, 1.0f, true);
    t.idle(70);
    for (std::int32_t i = 0; i < 200 && t.lab().body().pos.x < 53.9f; ++i) t.move(1, 1.0f, false);
    const std::int32_t jumped = t.steps();
    std::int32_t bollard = -1;
    for (std::size_t i = 0; i < t.lab().world().points.size(); ++i) {
        if (t.lab().world().points[i].id == "bollard_1.top") bollard = static_cast<std::int32_t>(i);
    }
    stdemo::LabInput in;
    in.move = 1.0f;
    in.jump_pressed = true;
    in.jump_held = true;
    t.go(in);
    in.jump_pressed = false;
    bool pressed = false;
    bool resolved = false;
    std::int32_t landed = -1;
    for (std::int32_t i = 0; i < 300 && landed < 0; ++i) {
        // (the rework, as test_figure_holds_and_aims: a part-held jump, a full one now passes over the iron before she
        // comes down to it; pressed once the iron is in the plant capsule, past the apex)
        in.jump_held = t.steps() < jumped + 17;
        in.strike_pressed = false;
        in.strike_held = false;
        in.down = false;
        const st::BodyMotion& b = t.lab().body();
        if (!pressed && bollard >= 0 && b.phase == st::BodyPhase::Airborne && b.vel.y < 0.3f &&
            st::find_plant_iron(t.lab().world(), b.pos, t.lab().strike_numbers()) == bollard) {
            in.strike_pressed = true;
            in.strike_held = true;
            in.down = true;
            pressed = true;
        }
        const bool was_air = !t.grounded();
        t.go(in);
        for (std::int32_t k = 0; k < t.lab().strike_event_count(); ++k) {
            if (t.lab().strike_event_at(k).e.kind == st::StrikeEventKind::PlantResolve) resolved = true;
        }
        if (was_air && t.grounded() && t.steps() > jumped + 8) landed = t.steps();
    }
    if (landed < 0) landed = t.steps();
    t.move(8, 1.0f, false);
    t.idle(60);
    if (!resolved) std::fprintf(stderr, "feel_tool dump-sheets: the plant of strip 4 did not resolve\n");
    if (slide != nullptr) *slide = st::max_of(t.worst_slide(), rest.worst_slide());
    return "{\"name\": \"idle, strike, pole plant\", \"segments\": [" + rest.segment("ten seconds of idle, every 1/5 s", 24, 1200, 24, sheet_floor, 2.85f) + ", " +
           t.segment("a strike", struck - 8, struck + 108, 4, sheet_floor, 3.25f) + ", " +
           t.segment("a pole plant with its spring", jumped - 16, landed + 40, 4, sheet_floor, 4.45f) + "]}";
}

int cmd_dump_sheets(int argc, char** argv, const std::string& data) {
    const std::string text = feel_text(data);
    const std::string which = arg_value(argc, argv, "--figure", "new");
    const bool old_figure = which == "old";
    const stdemo::Strip strip = stdemo::default_strip();
    std::string s = std::string("{\"figure\": \"") + (old_figure ? "old" : "new") + "\", \"collision\": [";
    for (std::size_t i = 0; i < strip.collision.segments.size(); ++i) {
        const st::CollisionSegment& g = strip.collision.segments[i];
        s += std::string(i > 0 ? ", " : "") + "[" + num(static_cast<double>(g.a.x)) + ", " + num(static_cast<double>(g.a.y)) + ", " +
             num(static_cast<double>(g.b.x)) + ", " + num(static_cast<double>(g.b.y)) + "]";
    }
    s += "], \"statics\": [";
    std::vector<stdemo::LabPart> statics;
    stdemo::zone2_statics(strip, statics);
    for (std::size_t i = 0; i < statics.size(); ++i) {
        s += std::string(i > 0 ? ", " : "") + part_json(statics[i]);
    }
    s += "], \"strips\": [\n";
    s += sheet_strip_1(old_figure, text, nullptr) + ",\n";
    s += sheet_strip_2(old_figure, text, nullptr) + ",\n";
    s += sheet_strip_3(old_figure, text, nullptr) + ",\n";
    s += sheet_strip_4(old_figure, text, nullptr) + "\n]}\n";
    out(s);
    return 0;
}

// dump-idle [--seconds <n>]: a long rest beside post 1 in the sheets' format (one strip, one segment, shown every
// 1/5 s): every act of the idle in turn, for the key-pose cards and for looking (development; pass L2).
int cmd_dump_idle(int argc, char** argv, const std::string& data) {
    const std::string text = feel_text(data);
    const std::int32_t seconds = st::clamp_of(std::atoi(arg_value(argc, argv, "--seconds", "40").c_str()), 2, 600);
    const bool old_figure = arg_value(argc, argv, "--figure", "new") == "old";
    const stdemo::Strip strip = stdemo::default_strip();
    SheetTake t(old_figure, strip.start_b, text);
    t.idle(seconds * 120 + 4);
    out(std::string("{\"figure\": \"") + (old_figure ? "old" : "new") + "\", \"collision\": [], \"statics\": [], \"strips\": [\n{\"name\": \"a long rest\", \"segments\": [" +
        t.segment("a long rest, every 1/5 s", 24, seconds * 120, 24, sheet_floor, 2.85f) + "]}\n]}\n");
    return 0;
}

// dump-breath <record> --style on|off --from <step> --to <step> [--every <n>] (pass M-2): the jury's frames of a
// record: every n-th step (8: 1/15 s) her parts, zone 2's moving parts and every glow, the camera (its breath moves
// off, so that both styles frame alike), as JSON for draw_breath.py. The style is the breath's layer AND the body's
// heat (presentation only: the replay must still end on the record's digest).
// Stage 2: --kit <probe_feel.json> draws the moving parts as the kit's pieces (every piece taken as imported): a part
// that is a piece carries its index into that file's "kit".pieces; a glow with an angle carries its height and angle.
int cmd_dump_breath(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: feel_tool dump-breath <record> --style on|off --from <step> --to <step> [--every <n>]\n");
        return 2;
    }
    std::string rtext;
    stdemo::FeelRecord record;
    stdemo::ReplayError err;
    if (!read_file(argv[2], rtext) || !stdemo::parse_feel_record(rtext, record, err)) {
        std::fprintf(stderr, "feel_tool: could not read the record %s\n", argv[2]);
        return 2;
    }
    const bool on = arg_value(argc, argv, "--style", "on") != "off";
    const std::int32_t from = std::atoi(arg_value(argc, argv, "--from", "0").c_str());
    const std::int32_t to = std::atoi(arg_value(argc, argv, "--to", "0").c_str());
    const std::int32_t every = st::max_of(std::atoi(arg_value(argc, argv, "--every", "8").c_str()), 1);
    stdemo::FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    lab.set_breath_style(on ? stdemo::LabBreathStyle::On : stdemo::LabBreathStyle::Off);
    lab.set_breath_camera(false);
    if (!body_arg(lab, argc, argv)) return 2;
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(record, lab, 0.0f, why)) {
        std::fprintf(stderr, "feel_tool: replay refused: %s\n", why.c_str());
        return 1;
    }
    const std::string kit_probe = arg_value(argc, argv, "--kit", "");
    if (!kit_probe.empty()) {
        std::string ktext;
        st::json::Value kroot;
        st::json::ParseError kpe;
        stdemo::LabKit kit;
        std::vector<std::string> kmsg;
        if (!read_file(kit_probe, ktext) || !st::json::parse(ktext, kroot, kpe) || !stdemo::read_probe_feel_kit(kroot, lab.world(), kit, kmsg)) {
            std::fprintf(stderr, "feel_tool dump-breath: cannot read the kit of %s\n", kit_probe.c_str());
            return 1;
        }
        lab.set_kit(kit, std::vector<bool>(kit.pieces.size(), true));
    }
    // (pass O round 2: the gain the lab put on every glow, so that a drawing of an older build's dump can put it on too)
    std::string s = std::string("{\"style\": \"") + (on ? "on" : "off") + "\", \"glow_gain\": " + num(static_cast<double>(stdemo::lab_glow_gain)) +
                    ", \"frames\": [";
    bool first = true;
    std::int32_t step = 0;
    stdemo::LabWorldView wv;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        ++step;
        if (step < from || step > to || (step - from) % every != 0) continue;
        lab.world_view(wv);
        const stdemo::LabPose& pose = lab.pose();
        const stdemo::LabCameraView& c = lab.camera();
        s += std::string(first ? "\n" : ",\n") + "{\"step\": " + st::fmt_int(step) + ", \"cam\": [" + num(static_cast<double>(c.pos.x)) + ", " +
             num(static_cast<double>(c.pos.y)) + ", " + num(static_cast<double>(c.pos.z)) + ", " + num(static_cast<double>(c.target.x)) + ", " +
             num(static_cast<double>(c.target.y)) + ", " + num(static_cast<double>(c.target.z)) + ", " + num(static_cast<double>(c.fov_v)) + "], \"feet\": [" +
             num(static_cast<double>(lab.body().pos.x)) + ", " + num(static_cast<double>(lab.body().pos.y)) + "], \"links\": " + st::fmt_int(lab.breath().links) +
             ", \"ribbon\": " + num(static_cast<double>(lab.breath_show().ribbon_shown())) + ", \"phase\": [" +
             st::fmt_int(static_cast<std::int32_t>(lab.strike().phase)) + ", " + st::fmt_int(lab.strike().phase_steps) + ", " +
             st::fmt_int(lab.feedback_out().frozen ? 1 : 0) + ", " + st::fmt_int(static_cast<std::int32_t>(lab.body().phase)) + ", " +
             st::fmt_int(lab.figure().move_phase()) + "], \"parts\": [";
        first = false;
        for (std::int32_t k = 0; k < pose.count; ++k) s += std::string(k > 0 ? ", " : "") + part_json(pose.parts[static_cast<std::size_t>(k)]);
        s += "], \"world\": [";
        for (std::int32_t k = 0; k < wv.part_count; ++k) s += std::string(k > 0 ? ", " : "") + part_json(wv.parts[static_cast<std::size_t>(k)]);
        s += "], \"glows\": [";
        bool g0 = true;
        for (std::int32_t k = 0; k < wv.glow_count; ++k) {
            const stdemo::LabGlow& g = wv.glows[static_cast<std::size_t>(k)];
            if (g.intensity <= 0.0f) continue;
            s += std::string(g0 ? "" : ", ") + "[" + st::fmt_int(static_cast<std::int32_t>(g.kind)) + ", " + num(static_cast<double>(g.pos.x)) + ", " +
                 num(static_cast<double>(g.pos.y)) + ", " + num(static_cast<double>(g.pos.z)) + ", " + num(static_cast<double>(g.size)) + ", " +
                 num(static_cast<double>(g.r)) + ", " + num(static_cast<double>(g.g)) + ", " + num(static_cast<double>(g.b)) + ", " +
                 num(static_cast<double>(g.intensity)) + (g.height > 0.0f || g.angle_deg != 0.0f ? ", " + num(static_cast<double>(g.height)) : std::string()) +
                 (g.angle_deg != 0.0f ? ", " + num(static_cast<double>(g.angle_deg)) : std::string()) + "]";
            g0 = false;
        }
        s += "]}";
    }
    const bool ok = rp.finish(lab);
    s += std::string("\n], \"digest\": \"") + stdemo::replay_hex(stdemo::lab_digest(lab)) + "\", \"replay_ok\": " + (ok ? "true" : "false") + "}\n";
    out(s);
    return ok ? 0 : 1;
}

// figure-measures [<record>...]: the living body's own measures (pass L): the largest slide of a planted foot
// over the four strips' inputs and over every record given (replayed with the living body), the aim's error on
// every aimed step, the stillest second of 15 s at rest.
int cmd_figure_measures(int argc, char** argv, const std::string& data) {
    const std::string text = feel_text(data);
    std::array<float, 4> slide = {};
    sheet_strip_1(false, text, &slide[0]);
    sheet_strip_2(false, text, &slide[1]);
    sheet_strip_3(false, text, &slide[2]);
    sheet_strip_4(false, text, &slide[3]);
    float worst = 0.0f;
    std::string s = "the living body's measures (pass L)\n";
    for (std::size_t i = 0; i < 4; ++i) {
        s += "  strip " + st::fmt_int(static_cast<std::int32_t>(i) + 1) + ": largest slide of a planted foot " + feel_script::fixed(static_cast<double>(slide[i]), 4) + " m\n";
        worst = st::max_of(worst, slide[i]);
    }
    for (std::int32_t a = 2; a < argc; ++a) {
        const std::string path = argv[a];
        if (path.rfind("--", 0) == 0) {
            ++a;
            continue;
        }
        std::string rtext;
        stdemo::FeelRecord record;
        stdemo::ReplayError err;
        if (!read_file(path, rtext) || !stdemo::parse_feel_record(rtext, record, err)) {
            std::fprintf(stderr, "feel_tool: could not read the record %s\n", path.c_str());
            return 2;
        }
        stdemo::FeelLab lab;
        lab.init(stdemo::default_strip(), st::feel_defaults(), "");
        lab.set_breath_style(arg_value(argc, argv, "--breath-style", "on") == "off" ? stdemo::LabBreathStyle::Off : stdemo::LabBreathStyle::On);
        if (!body_arg(lab, argc, argv)) return 2;
        stdemo::FeelReplay rp;
        std::string why;
        if (!rp.begin(record, lab, 0.0f, why)) {
            std::fprintf(stderr, "feel_tool: replay refused: %s\n", why.c_str());
            return 1;
        }
        float rec_slide = 0.0f;
        float rec_skid = 0.0f;
        float aim = 0.0f;
        std::int32_t aimed = 0;
        std::int32_t planted_steps = 0;
        std::uint32_t steps = 0;
        bool parts = true;
        PopMeter pops;
        std::int32_t returns = lab.measures().returns;
        // pass O round 2: the glows the lab hands the shell, under its one gain: the busiest step and the highest level
        stdemo::LabWorldView gv;
        std::int32_t glows_most = 0;
        std::uint32_t glows_most_step = 0;
        float glow_top = 0.0f;
        while (!rp.finished()) {
            rp.step(lab, nullptr);
            ++steps;
            lab.world_view(gv);
            if (gv.glow_count > glows_most) {
                glows_most = gv.glow_count;
                glows_most_step = steps;
            }
            for (std::int32_t k = 0; k < gv.glow_count; ++k) glow_top = st::max_of(glow_top, gv.glows[static_cast<std::size_t>(k)].intensity);
            parts = parts && lab.pose().count == stdemo::figure_part_count;
            bool placed = lab.measures().returns != returns;
            returns = lab.measures().returns;
            for (std::int32_t k = 0; k < lab.event_count(); ++k) {
                if (lab.event_at(k).e.kind == st::BodyEventKind::Respawned) placed = true;
            }
            pops.feed(lab.pose(), placed, steps, lab.figure().snap_step());
            for (std::int32_t i = 0; i < 2; ++i) {
                const stdemo::FigureFoot& ft = lab.figure().foot(i);
                if (ft.planted && !ft.sliding) {
                    if (ft.slide > 0.004f && std::getenv("FEEL_FIGURE_DEBUG") != nullptr) {
                        std::fprintf(stderr, "  slide %.3f step %u foot %d at x %.2f y %.2f vx %.2f kind %s plant (%.2f, %.2f) pitch %.2f hip %.3f\n",
                                     static_cast<double>(ft.slide), steps, i, static_cast<double>(lab.body().pos.x), static_cast<double>(lab.body().pos.y),
                                     static_cast<double>(lab.body().vel.x), std::string(stdemo::pose_kind_name(lab.pose().kind)).c_str(),
                                     static_cast<double>(ft.plant_x), static_cast<double>(ft.plant_y), static_cast<double>(ft.pitch),
                                     static_cast<double>(lab.figure().skeleton().hip_height));
                    }
                    rec_slide = st::max_of(rec_slide, ft.slide);
                    ++planted_steps;
                }
            }
            rec_skid = lab.figure().max_skid_slide();
            if (lab.figure().pole_aimed()) {
                const stdemo::FigureSkeleton& k = lab.figure().skeleton();
                if (lab.strike().phase == st::StrikePhase::Plant && lab.strike().latched >= 0) {
                    const st::Vec2 iron = lab.world().points[static_cast<std::size_t>(lab.strike().latched)].at;
                    aim = st::max_of(aim, st::length(st::Vec2{k.pole_foot.x, k.pole_foot.y} - iron));
                    ++aimed;
                } else if (lab.strike().phase == st::StrikePhase::Sweep && lab.strike().last_choice.point >= 0) {
                    const st::Vec2 at = lab.world().points[static_cast<std::size_t>(lab.strike().last_choice.point)].at;
                    aim = st::max_of(aim, st::length(st::Vec2{k.pole_tip.x, k.pole_tip.y} - at));
                    ++aimed;
                }
            }
        }
        const bool ok = rp.finish(lab);
        s += "  " + path.substr(path.find_last_of('/') + 1) + ": " + st::fmt_int(static_cast<std::int64_t>(steps)) + " steps, replay " + (ok ? "OK" : "FAILED") + " (final digest " +
             stdemo::replay_hex(stdemo::lab_digest(lab)) + "); largest slide of a planted foot " + feel_script::fixed(static_cast<double>(rec_slide), 5) + " m over " +
             st::fmt_int(planted_steps) + " planted foot-steps (a skid's feet slide by design, " + feel_script::fixed(static_cast<double>(rec_skid), 3) + " m at most); " + st::fmt_int(aimed) + " aimed steps, largest error " + feel_script::fixed(static_cast<double>(aim), 5) +
             " m; " + st::fmt_int(stdemo::figure_part_count) + " parts every step: " + (parts ? "yes" : "NO") + "\n    glows: " + st::fmt_int(glows_most) +
             " at the busiest step (" + st::fmt_int(static_cast<std::int64_t>(glows_most_step)) + "; cap " + st::fmt_int(stdemo::lab_max_glows) + "), the highest level " +
             feel_script::fixed(static_cast<double>(glow_top), 3) + " (under the gain " + feel_script::fixed(static_cast<double>(stdemo::lab_glow_gain), 2) + "; at most 1.5)" +
             "\n    single-step pops over 6 cm (a move in one step more than 2.5 x the steps before and after): " +
             st::fmt_int(pops.body) + " of her body's parts, " + st::fmt_int(pops.cloth) + " of her cloth and hair; the largest " +
             feel_script::fixed(static_cast<double>(pops.worst), 3) + " m (" + (pops.worst_part >= 0 ? part_name(pops.worst_part, true) : "none") + ", step " +
             st::fmt_int(static_cast<std::int64_t>(pops.worst_step)) + ")\n";
        worst = st::max_of(worst, rec_slide);
        if (glow_top > 1.5f || glows_most >= stdemo::lab_max_glows) {
            out(s + "  *** a glow above level 1.5 under the gain, or the glows at their cap\n");
            return 1;
        }
        if (!ok) {
            out(s);
            return 1;
        }
    }
    // 15 s at rest beside post 1: the stillest second
    {
        const stdemo::Strip strip = stdemo::default_strip();
        SheetTake t(false, strip.start_b, text);
        stdemo::LabPose mark = t.lab().pose();
        float least = 10.0f;
        float moved = 0.0f;
        for (std::int32_t i = 1; i <= 1800; ++i) {
            t.go(stdemo::LabInput());
            const stdemo::LabPose& p = t.lab().pose();
            for (std::int32_t k = 0; k < 18; ++k) {
                const stdemo::LabPart& a = p.parts[static_cast<std::size_t>(k)];
                const stdemo::LabPart& b = mark.parts[static_cast<std::size_t>(k)];
                moved = st::max_of(moved, st::max_of(std::fabs(a.base.x - b.base.x), std::fabs(a.base.y - b.base.y)));
            }
            if (i % 120 == 0) {
                least = st::min_of(least, moved);
                moved = 0.0f;
                mark = p;
            }
        }
        s += "  15 s at rest: in its stillest second a body part still moved " + feel_script::fixed(static_cast<double>(least), 4) + " m\n";
    }
    s += "largest slide of a planted foot over all of it: " + feel_script::fixed(static_cast<double>(worst), 5) + " m\n";
    out(s);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: feel_tool play [--record <file>] [--trace feel <file>] | play-b [--record <file>] [--trace feel <file>] [--hitstop on|reduced|off] | replay <file> [--tolerance <m>] "
                             "[--trace feel <file>] | probe-json | dump-strip | dump-route | dump-arcs | dump-landings  "
                             "[--data <dir>]\n");
        return 2;
    }
    const std::string cmd = argv[1];
    const std::string data = arg_value(argc, argv, "--data", "../../Sunturn/Content/Sunturn/Data");
    if (cmd == "play") return cmd_play(argc, argv, data);
    if (cmd == "play-b") return cmd_play_b(argc, argv, data);
    if (cmd == "play-goal") return cmd_play_goal(argc, argv, data);
    if (cmd == "play-breath") return cmd_play_breath(argc, argv, data);
    if (cmd == "replay") return cmd_replay(argc, argv, data);
    if (cmd == "probe-json") {
        std::vector<stdemo::LabCard> cards;
        const std::string backdrop = arg_value(argc, argv, "--backdrop", "");
        std::string source;
        if (!backdrop.empty()) {
            std::string text;
            std::vector<std::string> messages;
            if (!read_file(backdrop, text) || !stdemo::cards_from_backdrop_json(text, "gurup", cards, messages)) {
                std::fprintf(stderr, "feel_tool probe-json: cannot use %s\n", backdrop.c_str());
                for (const std::string& m : messages) {
                    std::fprintf(stderr, "  %s\n", m.c_str());
                }
                return 1;
            }
            // the path as the repository names it (the Makefile passes ../../pipeline/...)
            source = backdrop;
            while (source.rfind("../", 0) == 0) {
                source = source.substr(3);
            }
        }
        // pass S: the strip's front faces as cards (cozykit/strip.py writes them in the "backdrop" list's own
        // format; read with the shell's reader), added to the street's and sorted far to near again
        const std::string strip_cards = arg_value(argc, argv, "--strip", "");
        if (!strip_cards.empty()) {
            std::string text;
            st::json::Value root;
            st::json::ParseError pe;
            std::vector<stdemo::LabCard> more;
            std::vector<std::string> messages;
            float unused_hour = 0.0f;
            const bool ok = read_file(strip_cards, text) && st::json::parse(text, root, pe) &&
                            stdemo::read_probe_feel_backdrop(root, more, unused_hour, messages) && messages.empty() && !more.empty();
            if (!ok || cards.empty()) {
                std::fprintf(stderr, "feel_tool probe-json: cannot use %s%s\n", strip_cards.c_str(),
                             cards.empty() ? " (it needs --backdrop)" : "");
                for (const std::string& m : messages) {
                    std::fprintf(stderr, "  %s\n", m.c_str());
                }
                return 1;
            }
            for (const stdemo::LabCard& c : more) {
                cards.push_back(c);
            }
            stdemo::sort_cards_far_to_near(cards);
            std::string src = strip_cards;
            while (src.rfind("../", 0) == 0) {
                src = src.substr(3);
            }
            source += "; the strip's faces (pass S) from " + src;
        }
        // stage 2: the kit (cozykit/kit.py writes lab_kit.json beside the playkit manifest)
        const std::string kit_path = arg_value(argc, argv, "--kit", "");
        stdemo::LabKit kit;
        std::string kit_src;
        if (!kit_path.empty()) {
            std::string text;
            st::json::Value root;
            st::json::ParseError pe;
            std::vector<std::string> messages;
            const bool ok = read_file(kit_path, text) && st::json::parse("{\"kit\": " + text + "}", root, pe) &&
                            stdemo::read_probe_feel_kit(root, stdemo::default_strip().world, kit, messages) && messages.empty() && !kit.empty();
            if (!ok) {
                std::fprintf(stderr, "feel_tool probe-json: cannot use %s\n", kit_path.c_str());
                for (const std::string& m : messages) {
                    std::fprintf(stderr, "  %s\n", m.c_str());
                }
                return 1;
            }
            kit_src = kit_path;
            while (kit_src.rfind("../", 0) == 0) {
                kit_src = kit_src.substr(3);
            }
        }
        out(probe_json(cards, source, kit.empty() ? nullptr : &kit, kit_src));
        return 0;
    }
    if (cmd == "probe-owned") return cmd_probe_owned(argc, argv);
    if (cmd == "dump-strip") return cmd_dump_strip();
    if (cmd == "dump-route") return cmd_dump_route(data);
    if (cmd == "dump-arcs") return cmd_dump_arcs(data);
    if (cmd == "dump-landings") return cmd_dump_landings(data);
    if (cmd == "dump-zone2") return cmd_dump_zone2(data);
    if (cmd == "dump-route-b") return cmd_dump_route_b(data);
    if (cmd == "dump-motion") return cmd_dump_motion(data);
    if (cmd == "dump-goal") return cmd_dump_goal(data);
    if (cmd == "pose-jumps") return cmd_pose_jumps(argc, argv);
    if (cmd == "dump-sheets") return cmd_dump_sheets(argc, argv, data);
    if (cmd == "dump-idle") return cmd_dump_idle(argc, argv, data);
    if (cmd == "figure-measures") return cmd_figure_measures(argc, argv, data);
    if (cmd == "dump-breath") return cmd_dump_breath(argc, argv);
    if (cmd == "dump-bones") return cmd_dump_bones(argc, argv);
    if (cmd == "feel-targets") return cmd_feel_targets(argc, argv, data);
    std::fprintf(stderr, "feel_tool: unknown command %s\n", cmd.c_str());
    return 2;
}
