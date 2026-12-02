// st_feel_lab.h - the FEEL LAB strip, phases A and B (docs/handoff/briefs/feel_lab.md): the white test
// rig that puts the body (Core/st_body.h, ACTION 2.3 and A1), the strike and the plant (Core/st_strike.h,
// ACTION 2.5, 2.6, A2, A3, A9, A10.3) and their feedback (Core/st_feedback.h, A8, 6.1-6.5) in the owner's
// hands. A test rig, never a
// demo of the game: its code only builds the strip, feeds input to st::step_body, and turns the
// body's state into what the shell already draws (white shapes, a camera, HUD lines, two motor levels).
//
// What is here:
// - Strip: zone 1 of the brief in full (a 0.6 m wall, garden steps 3 x 0.18 m, a 1.2 m ledge to mantle,
//   two gaps with a lower path under them (1.9 m first, 2.3 m the reach; pass J-2), a 1.6 m and a 2.2 m drop onto flat floor, a void channel
//   with a safe foothold before it) as solid blocks; their collision (CORE_DELTA 10.2, the outline of
//   the blocks with shared edges removed); zones 2 and 3 as white set dressing only (unfinished).
// - FeelLab: the update loop around st::step_body at 1/120 s steps (A1.2) with press edges latched to
//   the first step of a frame; keys 1-5 (the two blind choices of feel.json: run-up 1 / 2, jump
//   length 3 / 4 / 5), F5 (reload feel.json), E / pad B
//   (back to the start of zone 1, while grounded); the mannequin's Tier 0 blocked poses (ACTION 9.1)
//   with one spring-chain coat tail (2.3: "the coat is the squash and stretch"); the camera (TECH_SPEC 8,
//   ACTION 6.3: 21 m, FOV 24.7, re-centre on landing, never follow the arc, look-ahead 1.0 / 2.0 m) with
//   a switch to the 14-16 m action zone (15 m); the F1 overlay's lines; the rumble test page (phase 0,
//   st_rumble_page.h) as a mode in which the body gets no input.
// - Records ("sunturn_feel_replay 1"): the input of every fixed step, the body's events, retunes
//   (presets, F5), marks with digests, written and read with the number and line helpers of the
//   maquette's replay format (st_demo_replay.h). A record replays bit for bit natively and with
//   rounded digests in the engine (-SunturnDemoReplay=<file> with -SunturnProbeFile=probe_feel).
//
// Phase B (2026-11-28): zone 2 of the strip is built as strike points (st::StrikeWorld: six lamp posts
// in the layout of ACTION 2.6, four bollards, a cold hanging bell, two swinging signs, a pigeon that
// walks near one post for A10.3's check-swing). FeelLab steps st::step_strike after the body with the
// same input and runs st_feedback around both (A8.1: a frozen step calls hold_body / hold_strike; the
// two motor levels per frame go to the pad; camera kicks; the keyboard substitutes as cues). The phase
// B layer is on in a live lab and in format-2 records; a format-1 record (phase A) replays with it off,
// so phase A's records and play-through stay byte-identical.
//
// Nothing here decides a rule of the body or the strike: every "if" is about the strip, drawing,
// measuring or recording. Portable C++17/20 (TECH_SPEC 4.1), like st_demo.h. Tests: native/demo/test_feel_lab.cpp.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"  // lint-allow(header): the lab calls the core body itself (brief: the lab's code is the game's code)
#include "Core/st_breath.h"  // lint-allow(header): see above (pass M: the breath, A7)
#include "Core/st_feedback.h"  // lint-allow(header): see above (phase B: hit-stop, the rumble mixer, kicks)
#include "Core/st_feel.h"  // lint-allow(header): see above
#include "Core/st_math.h"  // lint-allow(header): see above
#include "Core/st_strike.h"  // lint-allow(header): see above (phase B: the strike and the plant)
#include "st_breath_show.h"
#include "st_demo_replay.h"
#include "st_lab_body.h"
#include "st_lab_figure.h"
#include "st_play.h"
#include "st_rumble_page.h"

namespace stdemo {

constexpr float lab_step_s = st::body_step_dt;              // 1/120 s (A1.2)
constexpr std::int32_t lab_max_steps_per_update = 30;        // a frame longer than 0.25 s runs 0.25 s
constexpr std::int32_t lab_max_update_events = 32;           // body events kept per frame (for the log)
constexpr std::int64_t lab_ticks_per_step = 1000;            // the frame-time accumulator's integer unit
constexpr std::int64_t lab_ticks_per_second = 120 * lab_ticks_per_step;
constexpr std::int32_t feel_record_format = 4;               // written (the rework: + the up and dash letters U u A);
                                                             // formats 1 (phase A), 2 (phase B) and 3 (B.1) are still read
// The integration (ruling 33): a record of a combat chapter names its probe (and that strip's hash), the fight's seed,
// the gear (st_gear gear_record_text) and the abilities; its replay loads that probe's strip. Letters F R Q G M L
// appended to the buttons (focus, wave, Lokum, forge, a screen open, back to the last lamp).
constexpr std::int32_t feel_record_format_combat = 5;
constexpr std::int32_t feel_record_format_a = 1;
constexpr std::int32_t feel_record_format_b = 2;             // phase B before B.1 (no stick lines)
constexpr std::int32_t feel_record_format_b1 = 3;            // B.1 (+ the stick at every strike press), before the rework
constexpr float lab_engine_tolerance = 0.002f;               // m and m/s: events compared in the engine
constexpr std::uint32_t lab_session_mark_steps = 1200;       // a session record marks every 10 s
constexpr std::int32_t lab_max_strike_events = 32;           // strike events kept per frame (for the log)
constexpr std::int32_t lab_max_cues = 16;                    // feedback cues kept per frame (sub-bass, flash, swell)
constexpr std::int32_t lab_max_world_parts = 128;            // moving parts of zone 2 per frame (lanterns, bell, signs, pigeon)
constexpr std::int32_t lab_max_glows = 448;                  // flames, glints, flashes, walk lights, and chasm mist per frame
// Pass O round 2 (the director, PC round N, section A: the game with every glow at 1, 0.5, 0.25, 0.12 and 0.06 of its
// level): one gain on every glow the lab hands the shell. At 0.12 the ribbon's core is a warm cream that still reads at a
// glance; the lamps' white glass is not a glow (the lantern box lit by its own point light) and does not change.
constexpr float lab_glow_gain = 0.12f;
// The highest level a glow is handed to the shell at, under the gain (pass O round 2's ceiling, which feel_tool
// figure-measures holds every record to). The v1.0 sprint raised the lamps' flames to 3.12 under the gain, their marks
// to 1.80, the pole's flame and the ribbon to 1.68, past it; the rework keeps it (REWORK_2026_12.md 12: no cheap
// lights): add_glow hands no level above it.
constexpr float lab_glow_top = 1.5f;
constexpr std::int32_t lab_max_lights = 24;                  // point lights of lit lamps, pole, and chasm depth (shadows off)
// The integration (engineer B, the brief's item 5): the lab's glows reach the shell as ids lab_glow_id_base + their
// index (the shell adds its own 600 on top), far above every glow id the shell picks by hand (690 - 1451: the pole's
// flame, Lokum's candle, the weather, the seams, the finale), so a busy frame never shares a component with them; the
// fight's own glows have their block (st_play_view.h play_view_glow_base).
constexpr std::int32_t lab_glow_id_base = 20000;
// The moving parts keep stable ids (a part's id never changes its mesh as others enter or leave the view): a strike
// point's parts lab_part_id_base + its index x lab_part_slots + k, then the posts and bollards, the pigeon, the birds.
constexpr std::int32_t lab_part_id_base = 40000;
constexpr std::int32_t lab_part_slots = 6;
// The world view keeps what lies within the camera's half width (at 21:9, the widest screen) plus this margin (m: a
// lamp's light reaches 8 m) of the camera's x; the rest is culled (counted in LabWorldView::culled).
constexpr float lab_view_aspect = 21.0f / 9.0f;
constexpr float lab_view_margin = 8.0f;
// The blind choice of the phase A gate (the director's decision 2, 2026-11-27): two independent
// choices, never named on screen unless F1 is open. Keys 1 / 2: the run-up (feel.json presets of
// group "runup", 0.04 / 0.065 s since the rework of 2026-12-01); keys 3 / 4 / 5: the same 2.4 m jump quicker or
// slower (group "length": apex on step 32 / 36 / 40). The active pair is the preset string "<runup>+<length>"; the lab
// starts on 1 + 4 (the base values). Every switch is a record retune with its step. Ruling 18: retired from the game (its
// keys 1-5 pick chapters); the lab and its tools keep them.
constexpr std::string_view lab_start_choices = "1+4";
constexpr std::int32_t lab_choice_keys = 5;

// =================================================================================================
// The strip
// =================================================================================================

enum class StripLook : std::uint8_t {
    Chalk,       // the strip's white forms (#ECE7DD)
    Stone,       // the pale stone ground behind the play plane
    Foothold,    // the safe foothold before the void (a paler stone slab)
    Void,        // the void channel (dark)
    Dressing,    // zones 2 and 3: white set dressing, unfinished
};

struct StripBlock {
    float x0 = 0.0f;
    float x1 = 0.0f;
    float y0 = 0.0f;
    float y1 = 0.0f;
    float z0 = -0.8f;            // depth (scene z; the play plane is z = 0)
    float z1 = 1.2f;
    StripLook look = StripLook::Chalk;
    bool solid = true;           // part of the collision (only blocks across the play plane)
    bool safe = true;            // its top is authored safe ground (A14.2)
    bool round = false;          // drawn as a cylinder (dressing posts)
};

struct Strip {
    std::vector<StripBlock> blocks;
    st::Collision collision;     // built from the solid blocks (build_strip_collision) or read from JSON
    st::Vec2 start;              // feet at the start (and where E returns her)
    float zone1_x0 = 0.0f;       // zone 1: the body
    float zone1_x1 = 0.0f;
    float zone2_x1 = 0.0f;       // zone 2: iron (set dressing only in phase A)
    float zone3_x1 = 0.0f;       // zone 3: evening (set dressing only in phase A)
    float gap_x0 = 0.0f;         // the first gap (1.9 m since pass J-2: meant to be cleared), lip to lip
    float gap_x1 = 0.0f;
    float reach_x0 = 0.0f;       // the reach (2.3 m, pass J-2: the mantle or coyote time may save it), lip to lip
    float reach_x1 = 0.0f;
    float gap_top_y = 0.0f;      // both gaps' lips' height
    float gap_low_y = 0.0f;      // the lower path under it
    // Pass M: the vault gap (the original plan's "3.0 m vault gap with a lower path and an upper landing at 3.6 m"),
    // at the strip's east end (x 93.5 - 103), on the way to no lamp: a take-off terrace, the street under the gap as
    // the lower path, a lower far landing and the upper landing 3.6 m out. Where the blocks are (default_strip); not read from
    // probe_feel.json (a file strip keeps these defaults).
    float vault_lip_x = 0.0f;    // the take-off terrace's east lip
    float vault_far_x = 0.0f;    // the far lip, 3.0 m on (the lower landing's west edge)
    float vault_upper_x = 0.0f;  // the upper landing's west edge, 3.6 m from the take-off lip
    float vault_top_y = 0.0f;    // the terrace's and the upper landing's top
    float vault_low_y = 0.0f;    // the lower landing's top
    float camera_x_lo = 0.0f;    // the camera's centre stays in this range
    float camera_x_hi = 0.0f;
    // Phase B: zone 2's strike points, lamps and the pigeon (st_strike.h); never collision (A9.4).
    st::StrikeWorld world;
    st::Vec2 start_b;            // feet at the start of a phase B session (zone 2's west end)
    float zone2_x0 = 0.0f;       // zone 2 begins (the void's east lip)
    float pigeon_x0 = 0.0f;      // the pigeon walks between these (world.living[0])
    float pigeon_x1 = 0.0f;
    float pigeon_speed = 0.0f;   // m/s while walking
    std::int32_t pigeon_pause = 0;   // steps it stands at each end
    // Ruling 2 (2026-12-01): the chapter's combat switch, probe "lab" "combat": true. Off by default (the default strip
    // and the four records). The lab hands it to the body (st::BodyMotion::combat: ruling 7's arc lock reads it).
    bool combat = false;
    // The integration (st_play.h): the probe's play data - the "combat" block, regions, seams, the townsperson, the
    // updrafts (ruling 28: any chapter), the gate - read by read_probe_feel_value (empty on the default strip).
    PlayChapter play;
    // The probe's stem ("probe_chapter2"), set by whoever loads it (the shell, feel_tool): a combat record names it and
    // its replay loads that probe's strip (ruling 33). "" unknown.
    std::string probe;
    // play_strip_hash of the strip as read_probe_feel_value read it (before the fight's geometry went into its
    // collision): a combat record carries it and its replay checks it. 0: not read from a probe.
    std::uint64_t probe_hash = 0;
};

// A combat record's strip check (ruling 33): FNV-1a 64 over the collision, the strike world and the play data.
std::uint64_t play_strip_hash(const Strip& s);

// The phase A strip (the numbers in the comment block of st_feel_lab.cpp).
Strip default_strip();
// The collision of the solid blocks: each block's outline, minus the parts of its edges that touch a
// neighbour's (so floors have no seams), plus the void box. Replaces s.collision.
void build_strip_collision(Strip& s);
// Field by field, bit for bit. why: the first difference.
bool collision_equal(const st::Collision& a, const st::Collision& b, std::string& why);
bool strip_equal(const Strip& a, const Strip& b, std::string& why);
// FNV-1a 64 over the collision's bit patterns (a record names the strip it was made on).
std::uint64_t collision_hash(const st::Collision& c);
// FNV-1a 64 over every rule-relevant field of a strike world (points, lamps, the living), bit for bit.
std::uint64_t strike_world_hash(const st::StrikeWorld& w);
// Zone 2 of the default strip (phase B): see the comment block of st_feel_lab.cpp.
void build_zone2_world(Strip& s);
constexpr float zone2_z = 0.35f;     // the iron stands just behind her plane (she passes in front of it)

// Presentation numbers (probe_feel.json "lab"; never part of a digest, F5 reloads them).
struct LabCameraParams {
    float distance = 19.0f;        // rework 2026-12 (REWORK_2026_12.md 3, 15.4): one wide camera, always; her 0.78 figure
                                   // (1.295 m) covers about 15 % of the screen height at fov_v 25
    float zone_distance = 21.0f;   // the arena distance (ruling 20: 21.0 m; no key changes the camera, 15.4): in a combat
                                   // chapter while a keeper's or guardian's fight is on (CombatOut::arena_on) the camera
                                   // eases out to it over 0.6 s and back over 1.0 s, and frames the arena (3.3: its middle
                                   // when it fits the view, else her look clamped inside it)
    float height = 2.59f;          // camera above the framed path (aim + 0.48: today's tilt)
    float target_height = 2.11f;   // the point it looks at: puts her feet 25 % from the bottom on the ground (V / 4)
    float dead_up = 2.3f;          // 15.4: airborne, the frame holds until her feet are this far above the framed ground ...
    float dead_down = 0.4f;        // ... or this far below it (then it follows at that offset)
    float fov_v = 25.0f;
    float look_walk = 1.2f;        // look-ahead walking / running (m)
    float look_run = 2.4f;
    float smooth_s = 0.28f;        // responsive critically damped follow
    float fstop = 2.0f;            // film camera, sensor 64 mm, f/2.0
    float sensor_mm = 64.0f;
};

// Reads probe_feel.json: "collision" (CORE_DELTA 10.2, st::parse_collision), "strike" {"points": [A9.1
// points, st::parse_strike_point], "lamps": [...], "living": [...], "pigeon": {...}}, "lab" {"strip": {...},
// "camera": {...}}. Starts from default_strip() / LabCameraParams(); messages: "file:line:col: ..."
// for every problem. False: an error (out values are the defaults then).
bool read_probe_feel(std::string_view text, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages);
// The same from an already parsed root (the shell's probe loader has it).
bool read_probe_feel_value(const st::json::Value& root, Strip& strip, LabCameraParams& camera, std::vector<std::string>& messages);

// Pass K: the street behind the strip. A backdrop card is one picture tile of the dusk street (the artist's
// backdrop.json, made into an asset bkd_<street>_<layer>_<n> by pipeline/cozykit/cards.py): a flat quad whose
// origin is the middle of its lower edge, standing at x (its middle), y (its lower edge), z (depth behind
// the play plane), width x height metres, shown by its own light at `nits` (the EmissiveStrength of its
// emit_card slot). Presentation only: no card is collision, none is part of any digest.
struct LabCard {
    std::string asset;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float nits = 0.5f;
    // Pass S2a round 2: how the card's quad lies (its GLB is built so; the shell places it by position only).
    // "front": upright, facing the camera (x, y = middle of the lower edge, width x height).
    // "up": flat, facing the sky (a top: x = middle, y = its height, z = its near edge; width along x,
    //       height = its depth along +z). "west" / "east": upright side-on, facing -x / +x (a flank: x = its
    //       plane, y = its foot, z = its near edge; width = its depth along +z, height along y).
    std::string facing = "front";
    // The rework (REWORK_2026_12.md 3.5, ruling 4): the wider camera sees past the cards' edges, so a card is drawn scaled
    // about its origin (scale x along its width, y along its height; 1 = the mesh as built, whose size the probe's width
    // and height name) and its origin moved by an offset (scene metres along x and y). Probe "scale": [x, y] and
    // "offset": [x, y], both optional. Presentation only.
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float offset_x = 0.0f;
    float offset_y = 0.0f;
};

// One static of the lab's frame placed by asset id (what the shell turns into a placement + a slot emission).
struct LabStatic {
    std::string asset;
    st::Vec3 pos;                 // the asset's origin (scene metres); no rotation
    std::string slot;             // the emissive slot the shell drives ("emit_card"); empty: none
    float nits = 0.0f;
    bool shadows = false;
    // Stage 2 (the kit): a kit piece is drawn at scale 1 with no tint (its own lit material); its stand-in, the
    // lab's pale engine shape, carries the shape's scale and tint as probe_feel.json "statics" do.
    st::Vec3 scale{1.0f, 1.0f, 1.0f};
    std::string tint;
};

// The cards' brightness, measured in the engine. PC round K (2026-11-28, before the dusk look): 0.8 (house row 34.3
// against the reference picture's 33.1; 0.5 was the first guess). PC round K2 (2026-11-29, off-screen, under the
// look below): the look moved the auto-exposure and 0.8 left the row at 24.3; 1.1 gives 30.6 against 30.9.
// Provisional until an on-screen still has been compared with an off-screen one (pc_silent_path.md).
constexpr float lab_card_nits_front = 1.1f;
constexpr float lab_card_nits_far = 1.1f;
constexpr float lab_backdrop_hour = 18.3f;    // pass K: the backdrop's hour (the sky table's "dusk" key)
constexpr float lab_backdrop_end_hour = 20.6f;   // ...and where the goal's end slides (between blue hour and night)

// The artist's backdrop.json ({"tiles": [{"file", "layer", "rect": [x0, x1, y0, y1], "z", ...}]}) as cards,
// with the ids cozykit/cards.py gives them (n counts from 0 per layer in file order) and the default nits
// per layer. False: an error (messages say which).
bool cards_from_backdrop_json(std::string_view text, std::string_view street, std::vector<LabCard>& cards,
                              std::vector<std::string>& messages);
// probe_feel.json "backdrop" (a list of {"asset", "x", "y", "z", "width", "height", "nits"}) and the top-level
// "goal_end_hour" (absent: lab_goal_dusk_hour). No "backdrop": an empty list, true. A broken entry is
// reported and left out; the rest are kept (the lab never fails on its dressing). Sorted far to near.
bool read_probe_feel_backdrop(const st::json::Value& root, std::vector<LabCard>& cards, float& goal_end_hour,
                              std::vector<std::string>& messages);
// Far to near (z descending; equal z: x ascending, then the asset id): the order the cards are drawn in.
void sort_cards_far_to_near(std::vector<LabCard>& cards);
// The frame's statics for the cards, far to near. present (may be null): one flag per card, whether its
// asset is imported; a card without one is left out with one line in `skipped` ("... not imported: skipped").
void backdrop_frame_statics(const std::vector<LabCard>& cards, const std::vector<bool>* present, std::vector<LabStatic>& out,
                            std::vector<std::string>& skipped);

// Stage 2 of the play line from generated pieces (docs/handoff/briefs/play_line_kit_engine.md): the KIT. Every iron
// thing of zone 2 and the ground between x 52.4 and 93 names a generated piece (an asset of the set "kit", made by
// pipeline/cozykit/kit.py from pipeline/playkit/out/manifest.json, whose seeded choice of variants it keeps) and the
// origin it is drawn at, in probe_feel.json "kit" (feel_tool probe-json --kit, as the cards come from lab_cards.json).
// Presentation only: no piece is collision, none is part of any digest, and the lab's engine shapes stay the rule's
// truth and the fallback: a piece whose mesh is not imported draws its stand-in (the pale shapes of before), never
// nothing.
//   post, bollard           moving parts (FeelLab::world_view): standing at their foot; a struck post's column rings a
//                           few millimetres at its top, a struck bollard jolts, for the length of their answer.
//                           Their stand-ins (shaft, bar, crown, arm, cylinder and brass) are statics.
//   lantern, bell, board    moving parts hung at their pivot (the lab's own); their stand-ins are world_view's shapes.
//   gallows, sign_post,     statics at pos, scale 1, no rotation; their stand-ins are statics (a gallows' post and
//   door_lamp, wall, top    arm, a sign post's shaft and arm to its boards, a door lamp's pale post; the ground's are
//                           the strip's blocks it covers, LabKit::ground_stand_in, and its cards: both stay unless every
//                           ground piece is there; then its bed, LabKit::ground_bed, is drawn).
// The polished patches at the strike points (A9.2) stay in every case, until the meshes carry worn metal themselves.
enum class LabKitRole : std::uint8_t { Post, Lantern, Bollard, Bell, Board, Gallows, SignPost, DoorLamp, Wall, Top };

// Ground fix, item 5 (PC round Kit: the polished patches were pale 12 cm squares floating beside the new pieces): a
// strike mark, metal worn bright where a pole has struck it for years (feel_lab_passS2b_iron.md, "What she can strike
// must be findable in the dark"). cozykit/kit.py finds it on the piece's own surface: the point nearest the camera
// within a few centimetres of the rule's point. It is drawn only with the piece's mesh: a small flat disc of worn brass,
// lab_kit_mark_m across, at a low level so that it only glints (no arrow, no icon, no outline); a missing mesh draws
// the old patch with its pale shapes.
struct LabKitMark {
    std::int32_t point = -1;      // the strike point (index into the strip's world.points)
    st::Vec3 at;                  // the mark's middle, in the piece's origin's frame (a hung part's: its pivot's, at rest)
};

struct LabKitPiece {
    std::string asset;            // "pk_post_full_c"
    std::string thing;            // "post_1", "bell", "sign_3", "door_lamp_0", "ground"
    LabKitRole role = LabKitRole::Post;
    st::Vec3 pos;                 // its origin (scene metres); a moving part's: its pivot at rest
    std::int32_t point = -1;      // a moving part's strike point (index into the strip's world.points); -1: a static
    std::vector<LabStatic> stand_in;   // statics drawn when its mesh is missing (may be empty)
    std::vector<LabKitMark> marks;     // its strike marks (posts: bar, crown, bracket; the others: their one point)
};

constexpr float lab_kit_mark_m = 0.05f;          // a strike mark's width and height (the brief: at most about 6 cm)
constexpr float lab_kit_mark_depth_m = 0.004f;   // its thickness: a disc on the surface
// The polished patches' and the marks' colour: worn brass at a low level (it glints only in a flame's light). The old
// patches were #F6E7BE, pale cream, and read in the engine as pale squares (PC round Kit).
constexpr const char* lab_polish_tint = "#9A7840";

// Ground fix (2026-11-29, after PC round Kit): the strip's block under the ground stood with its front face at z -0.80,
// through the middle of the wall tiles' rubble (z -1.13 .. -0.29), and the engine's depth test hid 82 % of the wall behind
// it. Like the cards, the blocks the ground covers are named in the kit's data: ground_stand_in holds them (with their lane
// skins) and they are drawn only while the ground is not complete; when it is, ground_bed is drawn instead: the same block
// set back behind the wall tiles' deepest point and under the top tiles' lowest walked point (the dark the few gaps between
// the stones look into). All or nothing, as the cards.
struct LabKit {
    std::vector<LabKitPiece> pieces;
    std::vector<std::string> covers;   // the strip's cards the ground replaces (hidden only when every ground piece is there)
    std::vector<LabStatic> ground_stand_in;   // the strip's blocks the ground covers: drawn while it is not complete
    std::vector<LabStatic> ground_bed;        // the ground's dark bed: drawn when it is complete
    // lab_kit.json only (feel_tool builds the two lists above from them): the ground's limits and its bed's planes
    bool has_ground_x = false;
    float ground_x0 = 0.0f;
    float ground_x1 = 0.0f;
    bool has_bed = false;
    float bed_front_z = 0.0f;
    float bed_top_y = 0.0f;
    bool empty() const { return pieces.empty(); }
};

constexpr std::int32_t lab_max_kit_pieces = 512;   // a LabPart's kit index is 16 bits
constexpr float lab_kit_ring_m = 0.006f;           // a struck post's top rings this far at its first swing (~0.7 px at 21 m)
constexpr float lab_kit_jolt_m = 0.02f;            // a struck bollard jolts this far (and a fifth of it up and down)
const char* kit_role_name(LabKitRole r);
bool kit_role_from_name(std::string_view name, LabKitRole& out);
bool kit_role_moving(LabKitRole r);   // post, lantern, bollard, bell, board
// probe_feel.json "kit" ({"covers": [...], "ground_stand_in"?: [static...], "ground_bed"?: [static...], "pieces": [{"asset",
// "thing", "role", "pos", "point"?, "stand_in"?: [static...]}]}, a static being {"asset", "pos", "scale", "tint",
// "shadows"?}); lab_kit.json's "ground_x": [x0, x1] and "bed": {"front_z", "top_y"} are read too. A moving part names its
// strike point by id; it is resolved against world (a point that is not there: the piece is reported and left out). No
// "kit": empty, true. A broken entry is reported and left out (the lab never fails on its dressing).
bool read_probe_feel_kit(const st::json::Value& root, const st::StrikeWorld& world, LabKit& kit, std::vector<std::string>& messages);
// The frame's statics for the kit. present (may be null = none imported): one flag per piece. A static piece that is
// there: its mesh at pos (scale 1, no tint); missing: its stand-in. A moving piece: nothing when it is there (world_view
// draws it), its stand-in when it is missing. ground_complete: every wall and top piece is there (then the cards it
// covers are hidden). The ground is all or nothing: when it is not complete none of its tiles is drawn (the cards
// alone show the stone) and the blocks it covers are drawn (ground_stand_in); when it is, its bed (ground_bed) is drawn
// and those blocks are not. lines: one summary line, and one naming the missing pieces (if any; each asset once).
void kit_frame_statics(const LabKit& kit, const std::vector<bool>* present, std::vector<LabStatic>& out, bool& ground_complete,
                       std::vector<std::string>& lines);
// A standing piece's strike mark as a static (a flat worn-brass disc, lab_kit_mark_m across, on its surface).
LabStatic kit_mark_static(const LabKitPiece& pc, const LabKitMark& m);
// The cards still shown: every card, less those the kit's ground covers when the ground is complete.
std::vector<LabCard> cards_not_covered(const std::vector<LabCard>& cards, const LabKit& kit, bool ground_complete);
// Zone 2's still shapes with the thing each belongs to ("post_1" for post_1.bar's shaft, bar, brass, crown, arm and their
// polished patches; "bell" for the bell's gallows). Same parts and order as zone2_statics. (Ground fix: a polished patch
// used to have no owner and stayed in every case; now the kit piece that carries strike marks takes it into its stand-in.)
void zone2_statics_owned(const Strip& s, std::vector<LabPart>& out, std::vector<std::string>& owner);
// A sign post's stand-in when its mesh is missing: a pale shaft from the lane to G+2.66 and an arm at G+2.6 over its
// boards (board_x: the boards it carries), as the lab's gallows were drawn (0.10 m shaft, 0.05 m arm).
void sign_post_stand_in(float post_x, const std::vector<float>& board_x, float z, std::vector<LabPart>& out);

// Pass K2: the street's look as data. probe_feel.json's optional top-level "look" object, read only when a
// backdrop stands behind the strip, overrides (or, for the fog's density, scales) the frame's sky state after
// the hour's evaluation, so the pictures, which carry their own air, are not tinted twice. Every field is
// optional; an absent field leaves the hour's value alone. Colours are linear [r, g, b]. The KEY is the sky
// rig's moon light (no new light): its lux, colour, elevation and azimuth (the frame carries the moon's
// direction; azimuth 0 = from the camera, + toward screen right, so the key stands on the camera's side).
// Presentation only: no digest reads it.
struct LabLookRgb {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

struct LabLook {
    bool has_fog_density_scale = false;
    float fog_density_scale = 1.0f;         // x the hour's fog density, [0, 4]
    bool has_fog_color = false;
    LabLookRgb fog_color;                   // [0, 4] per channel
    bool has_sky_light_intensity = false;
    float sky_light_intensity = 1.0f;       // [0, 10]
    bool has_sky_light_tint = false;
    LabLookRgb sky_light_tint;              // [0, 4]
    bool has_exposure_bias_ev = false;
    float exposure_bias_ev = 0.0f;          // [-3, 3] (the rig's own clamp)
    bool has_grade_temperature_k = false;
    float grade_temperature_k = 6500.0f;    // [1500, 15000]; 6500 = neutral
    bool has_grade_tint = false;
    float grade_tint = 0.0f;                // [-1, 1]
    bool has_grade_saturation = false;
    float grade_saturation = 1.0f;          // [0, 2]
    bool has_grade_contrast = false;
    float grade_contrast = 1.0f;            // [0.5, 1.5]
    bool has_grade_gain = false;
    LabLookRgb grade_gain;                  // [0, 4]
    bool has_grade_shadow_tint = false;
    LabLookRgb grade_shadow_tint;           // [-0.2, 0.2] (an offset added to the shadows)
    bool has_grade_highlight_tint = false;
    LabLookRgb grade_highlight_tint;        // [-0.5, 0.5] (1 + it = the highlights' gain)
    bool has_key_lux = false;
    float key_lux = 0.0f;                   // the moon light's lux, [0, 20]
    bool has_key_color = false;
    LabLookRgb key_color;                   // [0, 4]
    bool has_key_elevation_deg = false;
    float key_elevation_deg = 30.0f;        // [2, 89]
    bool has_key_azimuth_deg = false;
    float key_azimuth_deg = 0.0f;           // [-180, 180]
    // The repair after the integration's review (finding 5): what a region's own look also says (region_looks.json, the
    // memory dungeon's: design 10), and the street's "look" may say too.
    bool has_sun = false;
    bool sun = true;                        // false: no sun (no light, no disc; set below the horizon, no twilight floor)
    bool has_sky_luminance = false;
    float sky_luminance = 1.0f;             // the visible sky's brightness (the atmosphere's luminance factor), [0, 100]
    bool has_cards = false;
    bool cards = true;                      // false: the street's backdrop cards are hidden (the shell's statics)
    bool any() const;
};

// The part of the frame's sky state the look touches (the shell copies FSunturnSkyState in and out).
struct LabSkyFields {
    float fog_density = 0.0f;
    LabLookRgb fog_color;
    float sky_light_intensity = 0.0f;
    LabLookRgb sky_light_tint;
    float exposure_bias_ev = 0.0f;
    float grade_temperature_k = 6500.0f;
    float grade_tint = 0.0f;
    float grade_saturation = 1.0f;
    float grade_contrast = 1.0f;
    LabLookRgb grade_gain;
    LabLookRgb grade_shadow_tint;
    LabLookRgb grade_highlight_tint;
    float moon_lux = 0.0f;
    LabLookRgb moon_color;
    float moon_elevation_deg = 0.0f;
    st::Vec3 moon_dir{0.0f, 1.0f, 0.0f};   // unit, toward the moon (scene space: +X right, +Y up, +Z into the screen)
    // the repair after the integration's review (finding 5): the sun and the visible sky
    float sun_lux = 0.0f;
    float sun_disc_scale = 1.0f;
    float sun_elevation_deg = 0.0f;
    st::Vec3 sun_dir{0.0f, 1.0f, 0.0f};    // unit, toward the sun
    float sky_luminance = 1.0f;             // the atmosphere's luminance factor (r = g = b)
};

// A sun set off by a look ("sun": false) stands this far below the horizon: the sky rig's twilight floor is 0 at
// -16 degrees and below (SunturnSkyRig.cpp), so no light comes from it (the elevation KF1 gives its sun).
constexpr float lab_look_sun_off_elevation_deg = -21.0f;

// A region's own look (the repair after the integration's review, finding 5; design 10: the memory dungeon's dark gold,
// clockwork light): Content/Sunturn/Data/region_looks.json {"format": 1, "looks": {"<name>": {LabLook's fields}}}, named
// by a region's "look" ("memory"). The street's look is the probe's "look" (or the hour's sky); a region whose look has
// no entry keeps it. Presentation only: no digest reads it.
struct LabRegionLook {
    std::string name;
    LabLook look;
};
constexpr std::string_view lab_street_look = "street";   // a region's "look" that is the street's own
constexpr std::int32_t lab_region_look_ease_steps = 72;   // the ease into a region's own look and back (the door): 0.6 s

// probe_feel.json "look". has_backdrop false: the look is empty (and, if the file has one, one message says it
// is ignored). Not an object: empty, one message. A field of the wrong type is left out (one message each); an
// unknown field is named (one message, ignored); out-of-range values are clamped and ALL of them are named in
// ONE message ("look: clamped key_lux 25 -> 20, ..."). Returns true when a look was read.
bool read_probe_feel_look(const st::json::Value& root, bool has_backdrop, LabLook& look, std::vector<std::string>& messages);
// region_looks.json's text. Every look is read as the probe's "look" is (the same fields, ranges and messages, each
// message naming "region_looks.<name>"); a broken file, a "format" other than 1 or "looks" not an object: no looks, one
// message. Returns the number of looks read.
std::int32_t read_region_looks(std::string_view text, std::vector<LabRegionLook>& out, std::vector<std::string>& messages);
// The look of that name (nullptr: none, or an empty name).
const LabLook* find_region_look(const std::vector<LabRegionLook>& looks, std::string_view name);
// The street's sky eased toward a region's own (t 0 = a, 1 = b): every number and colour in a straight line, the moon's
// direction along the arc between; the sun's direction and elevation, which the rig's twilight floor reads, are a's
// until t reaches one half and b's from then on (its light and disc fade with t), so no twilight lights up mid-way.
LabSkyFields blend_lab_sky(const LabSkyFields& a, const LabSkyFields& b, float t);
// Applies the look to the hour's sky (absent fields untouched). The key: lux and colour replace the moon's;
// an elevation or an azimuth rebuilds the moon's direction (the other angle kept from the hour's direction).
// "sun": false sets the sun's lux and disc to 0 and stands it lab_look_sun_off_elevation_deg below the horizon (its
// azimuth kept); "sky_luminance" replaces the atmosphere's luminance factor. "cards" is the shell's (its statics).
void apply_lab_look(const LabLook& look, LabSkyFields& sky);
// The lab's words take the cream ink whenever the sky is dark: a picture behind the strip, the goal's end,
// or the sky's hour outside the probe's day (sunset 18:00 .. sunrise 06:00 on its arc).
bool lab_words_cream(bool has_backdrop, bool goal_done, float sky_hour);

// =================================================================================================
// Input, poses, camera, measures
// =================================================================================================

// What the lab reads every frame and every fixed step (ACTION 2.2). Pressed = an edge; in a frame it
// is delivered to the first fixed step that frame runs (or the next frame's, if it runs none).
struct LabInput {
    float move = 0.0f;            // -1..1 (A / D, the stick after its deadzone)
    bool walk = false;            // Left Shift (the pad walks below 0.6 deflection, in the body)
    bool down = false;            // S, or the stick in the down cone
    bool jump_held = false;       // Space / pad A
    bool jump_pressed = false;
    bool strike_held = false;     // J / LMB / pad X (phase A: only A1.4's arc lock)
    bool strike_pressed = false;
    bool cap_held = false;        // K / RMB / F / pad LB (phase A: only A1.4's arc lock)
    bool cap_pressed = false;
    bool hands_held = false;      // E / pad B (phase A: back to the start, while grounded)
    bool hands_pressed = false;
    bool pad = false;             // the last action press came from the pad (measures)
    // R5 (the designer, 2026-11-28): the raw pad stick (x right, y up, -1..1; 0, 0 for keys). No rule reads
    // it (down is the rule's input); a format-3 record keeps it at every strike and plant press.
    float stick_x = 0.0f;
    float stick_y = 0.0f;
    // The rework of 2026-12-01 (format-4 records; letters appended to the buttons):
    bool up_held = false;         // ruling 5: W / the stick up: "up" (the up-slash's aim, the menus' cursor). No rule of
    bool up_pressed = false;      // the lab reads it yet; W no longer jumps
    bool dash_pressed = false;    // ruling 6: the dash (Left Shift in a combat chapter; the walk key elsewhere): the
                                  // body's dash (st::BodyInput::dash_pressed)
    // The integration (format-5 records; letters F R Q G M L appended). Read only in a combat chapter (st_play.h):
    bool focus_held = false;      // F / pad Y held: focus, the heal (5.1)
    bool wave_pressed = false;    // R / pad B: the sun-crescent wave (5.1)
    bool lokum_pressed = false;   // Q / pad LT: Lokum's shell sent, or him called back (9)
    bool forge_pressed = false;   // U (Tab's forge page): the forge at a lit lamp or the townsperson (8.2); on the open
                                  // page it closes it
    bool screen = false;          // a screen is open (title, book, pause, settings, talk, finale, a memory room): the
                                  // fight holds (ruling 23). FeelLab::set_screen sets it on every step of a frame
    bool back_pressed = false;    // the pause screen's "Son fenere don": back to the last lamp she lit (REWORK 2)
};

// The record letters of a LabInput's buttons, in their written order (format 4 appended U u A).
std::string_view lab_buttons_order();

// R5: the stick at a press. The angle in degrees (st::det_atan2_deg(y, x): 0 right, 90 up, -90 straight
// down) and the magnitude; the angle from straight down (0..180, either side); the plant cone's edge
// (ACTION 2.2: |x| <= 0.7 |y|, i.e. atan(0.7) = 34.99 deg from straight down). The confusion measure counts
// the presses with the stick deflected (magnitude >= stick_deadzone) within lab_cone_edge_margin_deg of the
// edge, on either side of it.
constexpr float lab_cone_edge_margin_deg = 10.0f;
float lab_stick_angle_deg(float x, float y);
float lab_stick_magnitude(float x, float y);
float lab_stick_from_down_deg(float x, float y);
float lab_plant_cone_edge_deg();
bool lab_stick_near_cone_edge(float x, float y);

// ACTION 2.2 Move: the stick's circular deadzone 0.30 (no rescale: the 0.6 walk threshold stays a
// physical deflection), the vector clamped to length 1, and the blowback filter: after the stick
// was held at >= 0.6 and falls back (under 0.3, or straight past the centre), a move of the
// opposite sign within 3 steps (3 x 1/120 s, counted in whole microseconds) reads as 0, so a
// released stick that springs past the centre never turns her. Runs once per frame in the shell
// before the frame's LabInput is built; its result is what a record stores. Keyboard moves never
// pass through it (lab_move adds them after).
constexpr float stick_deadzone = 0.30f;
constexpr float stick_strong = 0.6f;          // held at least this far arms the filter
constexpr float stick_released = 0.3f;        // under this the release has happened
constexpr std::int64_t stick_blowback_us = 3 * 8333;   // 3 steps of 1/120 s

class StickShaper {
public:
    // Raw stick (x right, y up) and the frame's dt in seconds; returns the stick's move x.
    float shape(float x, float y, float dt);
    void reset();

private:
    std::int32_t armed_sign_ = 0;      // the side the stick was strongly held to, 0 none
    bool holding_ = false;             // the release happened; the hold is counting down
    std::int64_t hold_left_us_ = 0;
};

// The move the lab reads: keyboard (-1, 0, +1) plus the shaped stick, clamped to -1..1.
float lab_move(float keys_x, float stick_x);

// The default keys (docs/handoff/briefs/keys_defaults.md): R takes her back to the start only after it has
// been held for about a third of a second, so that a brush of the key does nothing. Runs once per frame in
// the shell before the frame's LabInput is built; it fires once per hold (the frame the held time reaches
// lab_back_hold_us) and the shell turns that frame into the lab's hands press, the same input pad B gives.
// A record stores that press, never the key. Counted in whole microseconds like StickShaper.
constexpr std::int64_t lab_back_hold_us = 330000;   // 0.33 s

class HoldToFire {
public:
    // The key's level this frame and the frame's dt in seconds; true on the one frame the hold completes.
    bool update(bool held, float dt);
    void reset();

private:
    bool fired_ = false;            // this hold has fired; nothing more until the key is let go
    std::int64_t held_us_ = 0;
};

// The frame's shell keys (edges) that are never part of a record.
struct LabFrameKeys {
    std::int32_t preset = 0;      // 1 / 2: the run-up choice; 3 / 4 / 5: the jump-length choice
    bool page_toggle = false;     // T / pad View: the rumble test page
    bool nav_left = false;        // arrows / d-pad: the page's previous / next / play all / floor (the rework 15.4: no key
    bool nav_right = false;       //   changes the camera any more)
    bool nav_up = false;
    bool nav_down = false;
    bool confirm = false;         // Enter: the page plays the current item (so does jump)
};

// PoseKind, LabShape, LabTint, LabPart, LabPose and CoatTail live in st_lab_figure.h since pass L (the living
// body needs them; this header includes it).

// J4 (pass J-2, "no statue"): the mannequin's own motion state. Presentation only: no rule, record, event or
// digest reads it; it is driven by the body's state and events and advances once per lab step (it holds in a
// hit-stop, as the coat does). Channels of a pose: the nine joint angles of the Tier 0 poses, the hip's lift
// above the feet and the whole-body rotation (the roll).
constexpr std::int32_t lab_pose_channels = 11;
constexpr std::int32_t lab_pose_blend_steps = 6;     // every pose change blends over 6 steps (brief: four to six)
constexpr std::int32_t lab_max_dust = 8;

struct LabDust {
    st::Vec2 at;                  // where it rose (her feet)
    float strength = 0.0f;        // 0 = unused; 0.2 .. 1 (a landing: the impact speed)
    float drift = 0.0f;           // m/s along x (away from her motion)
    std::int32_t age = 0;         // steps since it rose
};

struct LabMotion {
    bool ready = false;           // the yaw, lean and squash have been started from her state
    bool shown_ready = false;     // false: the next pose is shown as it is (a start, E, a restart)
    PoseKind kind = PoseKind::Idle;
    std::int32_t pole_mode = 0;
    std::int32_t left = 0;        // steps of the pose crossfade still to run
    std::array<float, lab_pose_channels> from = {};
    std::array<float, lab_pose_channels> shown = {};
    std::array<float, 4> pole_shown = {};  // the pole's foot and tip in her frame (x forward), metres
    float yaw = 0.0f;             // 0 facing +x, pi facing -x: a turn is a rotation seen from the side
    float head_yaw = 0.0f;        // leads the body's yaw into a turn
    float lean = 0.0f;            // degrees forward, into her acceleration
    float prev_vx = 0.0f;
    float takeoff_squash = 0.0f;  // the take-off step's squash, decaying
    float land_amp = 0.0f;        // the landing squash, scaled by the impact speed
    std::int32_t land_age = 1000;
    std::int32_t nudge_age = 1000;   // phase A: the camera's hard-landing nudge (ACTION 6.3: 3 cm down, back over 10 steps)
    // the rework (ruling 29, design 4): her mesh's squash and stretch (LabBodyView::scale_x / scale_y): steps since a
    // hard landing and since a take-off (1000: none)
    std::int32_t body_squash_age = 1000;
    std::int32_t body_stretch_age = 1000;
    std::array<LabDust, lab_max_dust> dust = {};
};

// The still parts of zone 2 as engine shapes, all axis-aligned (feel_tool writes them into
// probe_feel.json "statics"; the diagrams draw them): post shafts, ladder bars, crowns, bracket arms,
// bollards, gallows, and on every strike point that does not swing a brass fitting with its polished
// patch (A9.2: at least 0.12 m, on the camera's side). The lanterns, the bell and the signs swing:
// FeelLab::world_view draws them.
void zone2_statics(const Strip& s, std::vector<LabPart>& out);

// Phase B: what zone 2 shows this frame besides the statics (feel_tool writes the posts, bollards and
// gallows as statics into probe_feel.json): the swinging lanterns, the bell and the signs (A8.3: the
// struck thing shivers during a freeze, then swings on its bracket), the pigeon, and light (the only
// colour on the strip): flames in their hour's colour, the 2-frame glint of A9.3, the soft glint of a
// plant point ahead, the 2-frame emissive flash of 6.5 on a struck polished spot, the lamps' lights.
// Mark: a steady, wordless sign of what a lamp takes (a small disc in the colour of the hours it accepts),
// drawn on a lamp whose catch window is limited, lit or not (review finding 23: the refusal's reason).
// Dust (pass J-2, J4): a small pale puff at a take-off, a landing (scaled by the impact) and a turn skid.
enum class LabGlowKind : std::uint8_t { Flame, PoleFlame, Glint, SoftGlint, Flash, Mark, Dust, Ribbon };

struct LabGlow {
    std::int32_t id = 0;
    LabGlowKind kind = LabGlowKind::Flame;
    st::Vec3 pos;                 // centre of the quad (scene metres)
    float size = 0.1f;            // metres (square; with an angle or a height: its length)
    float r = 1.0f;               // linear colour
    float g = 1.0f;
    float b = 1.0f;
    float intensity = 0.0f;       // emissive level; 0 hides it
    float height = 0.0f;          // pass O (the director, PC round N): metres; 0 = square (size by size). A line of
                                  // light on the lane (the landing's wave) is a glow longer than it is high
    // Stage 2 (PC round O: a spark drew as two discs, a ring of sparks as a ring of dots): degrees in the play plane,
    // counter-clockwise from +x. Non-zero: one long thin quad, size long along the angle and height thick (a spark's
    // streak along its velocity). 0: as before.
    float angle_deg = 0.0f;
};

struct LabLight {
    std::int32_t id = 0;
    st::Vec3 pos;
    float r = 1.0f;
    float g = 0.8f;
    float b = 0.6f;
    float candela = 0.0f;
    float radius = 6.0f;
};

// Body stage 2 (docs/handoff/briefs/body_stage2_in_engine.md): the figure the game wears, as the shell poses it. Filled
// by FeelLab::world_view when a body is set (FeelLab::set_body), else count is 0 and the shell draws the capsules. Bone i
// is the i-th bone of her rest file (FeelLab::body_bone_names(), the rest file's order: parents first); every bone of
// the file is listed, whatever chains the figure has (a bone that only rides its parent carries its parent's change).
// Scene space; presentation only (no rule, record or digest reads it).
constexpr std::int32_t lab_body_max_bones = 256;
struct LabBodyView {
    std::int32_t count = 0;       // bones listed (0: no body)
    st::Vec3 pelvis;              // the pelvis bone's head, scene metres
    // per bone, its change from rest (world rotation x rest rotation transposed, st_lab_body.h body_delta) as a unit
    // quaternion w, x, y, z in scene axes; the engine turns the bone's own reference pose by it
    std::array<std::array<float, 4>, lab_body_max_bones> delta = {};
    // 3D clock staff locked inside Lale's closed hand(s), oriented along the live figure pole axis
    bool staff_shown = false;
    bool staff_left_hand = false;
    bool staff_right_hand = true;
    st::Vec3 staff_dir{0.0f, 1.0f, 0.0f};
    st::Vec3 staff_tip;
    // the rework (ruling 29, design 4): her body's squash and stretch, about her feet, on the body only: a hard landing
    // 0.92 x her height for 4 steps (then back over 4), a take-off 1.06 x (gone in 10); x widens by half of what y
    // loses. The shell multiplies them into her 0.78 picture scale; the staff takes the 0.78 and never these.
    float scale_x = 1.0f;
    float scale_y = 1.0f;
};

struct LabWorldView {
    std::int32_t part_count = 0;
    std::array<LabPart, lab_max_world_parts> parts = {};
    std::int32_t glow_count = 0;
    std::array<LabGlow, lab_max_glows> glows = {};
    std::int32_t light_count = 0;
    std::array<LabLight, lab_max_lights> lights = {};
    LabBodyView body;             // body stage 2
    // the integration (engineer B): never a silent cap - what a full list could not hold is counted (the shell logs it),
    // and the strike points and standing pieces beyond the camera's reach are culled (counted)
    std::int32_t parts_dropped = 0;
    std::int32_t glows_dropped = 0;
    std::int32_t lights_dropped = 0;
    std::int32_t culled = 0;
};

// One strike event with the lab step it happened on (0-based).
struct LabStrikeEvent {
    std::uint32_t step = 0;
    st::StrikeEvent e;
};

// Pass M: a breath event of a frame (the log's lines: the answers, the exhale) with its lab step.
constexpr std::int32_t lab_max_breath_events = 16;
struct LabBreathEvent {
    std::uint32_t step = 0;
    st::BreathEvent e;
};

// Pass M stage M-2: whether the breath's layer is drawn (FeelLab::set_breath_style).
enum class LabBreathStyle : std::uint8_t { Off, On };

struct LabCameraView {
    st::Vec3 pos;
    st::Vec3 target;
    float fov_v = 24.7f;
    float focus_m = 21.0f;
    float fstop = 1.4f;
    float sensor_mm = 64.0f;
    float distance = 21.0f;
    bool zone = false;            // the 14-16 m action-zone camera is on
};

// The measures of the brief's "Records and measures" that exist in phase A (all in steps of 1/120 s).
struct LabMeasures {
    std::uint32_t steps = 0;
    std::int32_t first_move_step = -1;
    std::int32_t first_jump_step = -1;        // time to first jump
    std::int32_t first_landing_step = -1;
    std::int32_t jumps = 0;                   // TookOff Jump
    std::int32_t coyote_jumps = 0;            // TookOff CoyoteJump
    std::int32_t walk_offs = 0;
    std::array<std::int32_t, 3> landings = {};   // Light, Hard, Roll
    float max_landing_speed = 0.0f;
    std::int32_t mantles = 0;
    std::int32_t mantle_cancels = 0;
    std::int32_t rolls = 0;
    std::int32_t roll_cancels = 0;
    std::int32_t head_bumps = 0;
    std::int32_t corner_corrections = 0;
    std::int32_t turn_skids = 0;
    std::int32_t void_cuts = 0;
    std::int32_t gap_falls = 0;               // the first gap: the gate: no more than two (any landing on the lower path from the lips)
    std::int32_t gap_falls_after_jump = 0;    // of those, the ones whose stretch began with a jump (a missed jump)
    std::int32_t gap_crossings = 0;
    // The reach (pass J-2): the same measures for the 2.3 m gap (never part of a digest: lab_digest reads
    // the first gap's two counts as before, so records that never meet the reach keep their digests).
    std::int32_t reach_falls = 0;
    std::int32_t reach_falls_after_jump = 0;
    std::int32_t reach_crossings = 0;
    std::int32_t returns = 0;                 // E / pad B: back to the start
    std::int32_t retunes = 0;                 // presets and F5
    std::int32_t presses_pad = 0;             // jump / strike / cap / hands presses by device
    std::int32_t presses_keys = 0;
    std::int32_t max_takeoff_latency = -1;    // steps from a jump press to its take-off (2.3: <= 1)
    std::array<std::uint32_t, 6> steps_by_choice = {};   // [1] [2] run-up, [3] [4] [5] length; [0] none chosen
    std::int32_t first_input_step = -1;       // the first step with any move or press (the gate's "10 s" zero)
    std::int32_t steps_still = 0;             // grounded, |vx| < 0.05 and no input
    // ---- phase B (the brief's "Records and measures"; counted only while the strike layer runs) ----
    bool phase_b = false;                     // the strike layer ran (the text then prints the lines below)
    std::int32_t first_strike_press_step = -1;
    std::int32_t first_contact_step = -1;     // any sweep contact
    std::int32_t first_lamp_step = -1;        // the gate: a lamp struck (a contact on a port) within 30 s
    std::int32_t first_bounce_step = -1;      // the gate: a plant resolved (a bounce) within 60 s
    std::int32_t strike_presses = 0;
    std::int32_t sweeps = 0;
    std::int32_t whiffs = 0;
    std::array<std::int32_t, 13> contacts = {};   // by st::StrikeContact
    std::int32_t plants = 0;                  // plant presses (airborne, down + strike)
    std::int32_t plant_latches = 0;
    std::int32_t plants_unlatched = 0;        // seeking ended with no iron (A3.1)
    std::int32_t plant_resolves = 0;
    std::int32_t plants_perfect = 0;
    std::int32_t resolves_pad = 0;            // plant resolves whose press came from the pad ...
    std::int32_t perfect_pad = 0;             // ... and of those, perfect
    std::int32_t resolves_keys = 0;
    std::int32_t perfect_keys = 0;
    // A strike / plant confusion (the gate: at most 1 per 10 minutes): a plant pressed with a sweep
    // target in the air arc that then found no iron, or an air sweep pressed over plantable iron (in the
    // capsule) that then met nothing.
    std::int32_t confusions_plant_for_sweep = 0;
    std::int32_t confusions_sweep_for_plant = 0;
    // Every air sweep pressed while plantable iron was in the capsule, whatever it then met (review
    // finding 27: on this strip almost every such sweep finds a lamp or a bollard, so the confusion above
    // can hardly be counted; this column shows how often the situation arose).
    std::int32_t possible_sweep_for_plant = 0;
    std::int32_t check_swings = 0;
    std::int32_t hitches = 0;
    std::int32_t caps = 0;
    std::int32_t put_outs = 0;
    std::int32_t kindles = 0;
    std::int32_t lamp_overwrites = 0;         // a lit lamp's hour replaced by the pole (A2.3)
    std::int32_t pole_overwrites = 0;         // a lit pole's hour replaced by a younger lamp (A2.3)
    std::int32_t freezes = 0;                 // hit-stops granted (A8)
    std::int32_t frozen_steps = 0;
    std::int32_t max_frozen_in_120 = 0;       // A8.4: never above 16
    // the motor levels of every event (6.1): per pattern id, how often it started and its peaks (after
    // the link bonus); landings apart (they are parametric)
    std::array<std::int32_t, st::rumble_pattern_count> pattern_count = {};
    std::array<float, st::rumble_pattern_count> pattern_low = {};
    std::array<float, st::rumble_pattern_count> pattern_high = {};
    std::int32_t landing_patterns = 0;
    float landing_low_max = 0.0f;
    float landing_high_max = 0.0f;
    float frame_low_max = 0.0f;               // the highest level sent to each motor in a frame
    float frame_high_max = 0.0f;
    // R2: landings that end an airborne stretch with a spring in it: light by R2's rule (the body's
    // BodyEvent::spring), or by the ordinary rule (beyond the fall); the light ones' strongest thump, and how
    // many of them reached the pulse of the spring before them on either motor (the ruling: never)
    std::int32_t spring_landings_light = 0;
    std::int32_t spring_landings_ordinary = 0;
    std::int32_t spring_landings_over = 0;
    float spring_landing_low_max = 0.0f;
    float spring_landing_high_max = 0.0f;
    // R5: the stick at the strike presses (the confusion measure; lab_stick_near_cone_edge)
    std::int32_t stick_presses = 0;           // strike presses
    std::int32_t stick_deflected = 0;         // ... with the stick outside its deadzone (pad presses)
    std::int32_t stick_near_edge = 0;         // ... within 10 deg of the plant cone's edge
    std::int32_t stick_near_inside = 0;       //     inside the cone (a plant)
    std::int32_t stick_near_outside = 0;      //     outside it (a sweep)
    // pass M (the breath A7, the vault A4); printed only when a breath had a link or a vault was pressed
    std::int32_t breaths = 0;                 // breaths that ended with at least one link
    std::int32_t max_links = 0;               // the most links in one breath
    std::int32_t answers = 0;                 // A7.7 the place's answers (links 4, 8, 12, 16)
    std::int32_t vaults = 0;                  // vault plants
    std::int32_t vaults_perfect = 0;          // vault releases graded perfect
    std::int32_t vault_plain_jumps = 0;       // A4.5
    float top_speed = 0.0f;                   // the highest |vx| (m/s; the grown run cap shows here)
};

// =================================================================================================
// J5 (pass J-2): "light them all" - zone 2's goal, made only of what the strip has
// =================================================================================================
// The lamps that count: every lamp of the strip that is not fixed (R1.6) and not Lokum's candle; on the
// default strip all six posts (two burn at the start). The clock starts at the round's first strike press;
// the round ends when every counted lamp burns: the sky slides to dusk over 3 s, the two bells ring once by
// themselves, the HUD shows the time and the session's best, and E (grounded) starts the round again (the
// lamps as the strip lays them, the pole capped, back to the start). E also starts again when a counted lamp
// can no longer be lit (no flame of an hour it takes burns anywhere: the only dead end there is, e.g. post 4's
// morning flame overwritten before post 5 had it). No fail state. A lamp her pole cannot light now (it needs
// the cap or the copy, or its hour is gone) shows one short line beside it after she has stood within 2 m of
// it for 60 s; it goes when she moves on. Presentation and records only: no rule of the body or the strike
// reads it; the world reset of "again" is the lab's (like E's teleport).
constexpr std::int32_t lab_goal_hint_steps = 60 * 120;   // pass J's 60 s near the same lamp; since the v1.0 sprint the hint
                                                         // comes after 360 steps (180 at a dead end; a refusal at once)
constexpr float lab_goal_hint_reach = 2.0f;               // m from her feet to the lamp (x)
constexpr std::int32_t lab_goal_dusk_steps = 3 * 120;     // the sky's slide to dusk (and back on "again")
constexpr float lab_goal_dusk_hour = 19.25f;
constexpr std::int32_t lab_goal_ring_steps = 240;         // the bells' own ring (presentation)

enum class GoalStage : std::uint8_t { Waiting, Running, Done };
enum class GoalHint : std::uint8_t { None, TakeFirst, WantsHour, HourGone };

// A round's result as the session record keeps it ("round <step> done|left <clock steps> <lit> <total>").
struct LabGoalEvent {
    std::uint32_t step = 0;       // the lab step it happened on (0-based)
    bool done = true;             // done: every lamp burns; left: E started again before that (a dead end)
    std::uint32_t clock_steps = 0;
    std::int32_t lit = 0;
    std::int32_t total = 0;
};

struct LabGoal {
    GoalStage stage = GoalStage::Waiting;
    std::int32_t total = 0;       // lamps that count
    std::int32_t lit = 0;         // of those, burning
    std::uint32_t clock_start = 0;    // the step of the round's first strike press
    std::uint32_t clock_steps = 0;    // the round's time so far (its result when done)
    std::int32_t best_steps = -1;     // the session's best round (-1 none yet)
    std::int32_t rounds_done = 0;
    std::int32_t rounds_left = 0;
    bool dead_end = false;        // a counted lamp can no longer be lit
    std::int32_t near_lamp = -1;  // the lamp she stands near that her pole cannot light now
    std::int32_t near_steps = 0;
    GoalHint hint = GoalHint::None;   // shown once near_steps reaches 360 (180 at a dead end: the v1.0 sprint)
    std::int32_t dusk = 0;        // 0 .. lab_goal_dusk_steps: the sky's slide (presentation)
    std::int32_t ring_left = 0;   // the bells' own ring (presentation)
};

// Whether a lamp counts for the goal; whether `hour_min` is an hour it takes.
bool goal_lamp_counts(const st::StrikeLamp& l);
bool goal_lamp_takes(const st::StrikeLamp& l, std::int32_t hour_min);
// "1:42" (minutes and seconds of 120 steps each, rounded down).
std::string goal_clock_text(std::uint32_t steps);

// One body event with the lab step it happened on (0-based).
struct LabEvent {
    std::uint32_t step = 0;
    st::BodyEvent e;
};

class FeelRecorder;

// =================================================================================================
// The lab
// =================================================================================================

class FeelLab {
public:
    // The strip, the starting numbers (feel.json parsed with its preset) and the text they came from
    // (for keys 1-3; may be empty: then the presets do nothing). Places the body at the start.
    void init(const Strip& strip, const st::Feel& feel, std::string_view feel_text);
    void set_camera_params(const LabCameraParams& p) { cam_params_ = p; }
    // F5: new strip collision and camera numbers keep the body where it is.
    void set_strip(const Strip& strip);

    // F5: parse new feel.json text with the current choices. False: nothing changed (report says why).
    bool reload_feel(std::string_view text, st::FeelReport& report);
    // Keys 1-5: key 1 / 2 replaces the run-up choice, 3 / 4 / 5 the length choice, the other stays.
    // False: no text, or the preset is unknown / broken (nothing changed).
    bool select_preset(std::int32_t key, st::FeelReport& report);
    // The active choices (0 when none of that group is active, e.g. a record that began on "-").
    std::int32_t runup_choice() const { return runup_choice_; }
    std::int32_t length_choice() const { return length_choice_; }
    // Sets the body's numbers (presets, F5, a record's retune); the body state carries over (st_body.h).
    // The strike's and the feedback's numbers stay.
    void set_body_numbers(const st::FeelBody& b, std::string_view preset);
    // All three (F5, a format-2 record's retune).
    void set_numbers(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::string_view preset);
    // Back to a fresh start with these numbers (records: FeelReplay::begin): the body placed at
    // `start`, every counter, buffer, measure and the presentation reset; zone 2's lamps as the strip
    // lays them, the pole capped, the feedback cleared. Nothing is recorded.
    void restart(const st::FeelBody& b, std::string_view preset, st::Vec2 start);
    void restart(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::string_view preset, st::Vec2 start);

    // ---- phase B ----
    // The strike layer (st_strike + st_feedback after the body). On after init; a format-1 record
    // (phase A) turns it off for its replay. Takes effect at the next restart (init restarts).
    void set_strike_layer(bool on) { strike_on_ = on; }
    bool strike_layer() const { return strike_on_; }
    // Ruling 2: the chapter's combat switch (the strip's: probe "lab" "combat"); the body carries it (ruling 7). The
    // shell's dash key (Left Shift) and "up" (W) are combat chapters' keys. set_combat changes it at once (the body
    // where it is); a record replays with it off (no record format carries it yet: FeelReplay::begin).
    bool combat() const { return strip_.combat; }
    void set_combat(bool on);
    // ---- the integration: the fight of a combat chapter (st_play.h; nothing of it runs with the switch off) ----
    const LabPlay& play() const { return play_; }
    // The integration (engineer C, the shell): what the fight did over this frame's steps, merged (play_report_merge):
    // update() runs one to four steps and play().report() is the last one's only, so the shell reads E's talk and room,
    // the bell, a found charm, the save and a region change here. update() starts it afresh, and so does step() without
    // keep_events (a replay steps one at a time). Presentation and the shell's routing only: no rule or digest reads it.
    const PlayStepReport& play_frame_report() const { return play_frame_report_; }
    // Every event of this frame's fight steps (the world steps only), in order (the shell's sounds; `dropped` counts what
    // did not fit: never a silent cap).
    const st::CombatEvents& play_frame_events() const { return play_frame_events_; }
    // combat.json and gear.json (parsed); the compiled defaults until then. Takes effect at the next restart.
    void set_play_data(const st::CombatData& data, const st::LokumTuning& lokum, const st::GearTuning& gear) {
        play_.set_data(data, lokum, gear);
    }
    bool set_play_texts(std::string_view combat_json, std::string_view gear_json, std::vector<std::string>& messages) {
        return play_.set_data_texts(combat_json, gear_json, messages);
    }
    // What she owns (the progress file's "gear"; a record's): the fight's numbers follow at once.
    void set_gear(const st::Gear& g) { play_.set_gear(g); }
    // The fight's seed (0: the chapter's); a record's replay sets its own. Takes effect at the next restart.
    void set_play_seed(std::uint64_t seed) { play_.set_seed_override(seed); }
    // Ruling 23: every screen (title, book, pause, settings, the townsperson's talk, the finale, a small memory room) stops
    // the fight: while set, each step of update() carries LabInput::screen (recorded), and in a combat chapter nothing of
    // the fight, her body or the strike advances (a hit-stop's hold, uncounted). The forge's page holds the fight by
    // itself. Her light going out is the fight's own curtain (CombatOut::fade): the hold is ignored then, so she wakes.
    void set_screen(bool open) { screen_open_ = open; }
    bool screen() const { return screen_open_; }
    // The east gate (the portal) as the strip lays it (st_play play_gate_point: lab.strip.gate, else the rightmost low
    // safe floor of the street; no x limit). False: none.
    bool gate_point(st::Vec2& out) const { return play_gate_point(strip_.play, strip_.collision, out); }
    // 6.6 Vurus donmasi (A8.5: recorded in a record's header; changes only which steps are frozen).
    void set_hitstop(st::HitstopSetting h) { fb_options_.hitstop = h; }
    st::HitstopSetting hitstop() const { return fb_options_.hitstop; }
    void set_feedback_options(const st::FeedbackOptions& o) { fb_options_ = o; }

    // Appends one st::append_body_trace line per fixed step from now on (null: none). The brief's
    // determinism check (`feel_tool play|replay --trace feel <file>`, twice, cmp).
    void set_trace(std::string* out) { trace_ = out; }

    // Records every step, retune and mark from now on (null: none). auto_marks: a mark every
    // lab_session_mark_steps steps (a live session; never during a replay).
    void set_recorder(FeelRecorder* recorder, bool auto_marks);
    // A named capture point now (the recorder writes it with the digest).
    void mark(std::string_view name);

    // One frame: the shell keys (page, camera, presets), then the fixed steps dt completes.
    void update(float dt, const LabInput& in, const LabFrameKeys& keys);
    // Exactly one fixed step with this input (records, tools). Clears the frame's event list first
    // unless keep_events.
    void step(const LabInput& in, bool keep_events = false);

    // ---- read ----
    const st::BodyMotion& body() const { return body_; }
    const st::BodyTuning& tuning() const { return tuning_; }
    const st::FeelBody& numbers() const { return tuning_.p; }
    const std::string& preset() const { return preset_; }
    std::uint64_t feel_hash() const { return feel_hash_; }
    const Strip& strip() const { return strip_; }
    const LabPose& pose() const { return pose_; }
    // The coat's back tail: the living body's (pass L) or, in the Mannequin style, the old single tail.
    const CoatTail& coat() const { return figure_style_ == LabFigureStyle::Living ? figure_.tail() : coat_; }
    const LabMotion& motion() const { return motion_; }   // J4: the mannequin's presentation state
    // Pass L: which drawing of her the lab makes (presentation only: the body, its events and every digest are
    // the same under both). Living from the start; Mannequin is the body as it was drawn before pass L (the
    // "before" of the motion sheets). Takes effect at once: the drawing starts again from her state.
    void set_figure_style(LabFigureStyle style);
    // Pass L: the run cap inside a breath (A7.6, st::BodyMotion::run_cap_bonus: st_breath writes it from phase C on).
    // The motion sheets and the figure's tests show the sprint of a full breath with it. Clamped to 0 ..
    // run_cap_bonus_max; a restart clears it. Never called by the shell and never part of a record (a recorded session must not use it).
    // A tool's held run-cap bonus (the sprint the figure's tests and sheets ask for). Pass M: the breath writes the
    // body's bonus every step (A7.6), so the held one is a floor under the breath's: max(held, the breath's). 0 lets go.
    void set_run_cap_bonus(float bonus) {
        held_cap_bonus_ = st::clamp_of(bonus, 0.0f, tuning_.p.run_cap_bonus_max);
        body_.run_cap_bonus = st::max_of(held_cap_bonus_, breath_.cap_bonus);
    }
    LabFigureStyle figure_style() const { return figure_style_; }
    // Pass M stage M-2: the breath's layer (st_breath_show.h): the ember ribbon, the answers, the exhale's lamps, the
    // heat in her body, the vault's silhouettes. Presentation only (every digest and record is the same under both);
    // On from the start. Off draws the strip and her body as stage M-1 left them (no ribbon, no heat). The camera's
    // breath (6.3: the dolly, the frame rising to her apex) is its own switch, on from the start, and acts only
    // while the layer is On.
    void set_breath_style(LabBreathStyle style) { breath_style_ = style; }
    LabBreathStyle breath_style() const { return breath_style_; }
    void set_breath_camera(bool on) { breath_camera_ = on; }
    bool breath_camera() const { return breath_camera_; }
    const BreathShow& breath_show() const { return show_; }
    const LabFigure& figure() const { return figure_; }   // the living body's skeleton, feet and chains (tests, tools)
    // Body stage 1: the living body takes a figure's measures (st_lab_body.h reads them from the figure's rest file);
    // presentation only, no digest moves. The figure starts again from her state on the next step.
    void set_figure_measures(const FigureMeasures& m) { figure_.set_measures(m); }
    // Body stage 2: the figure the game wears. Set (a parsed rest file, st_lab_body.h): the lab takes her measures
    // (set_figure_measures(figure_measures_of(rest))) and, every step from then on (a hit-stop included, as its cloth),
    // runs her solve on the lab's exact frames, her coat's springs and her braid; world_view hands the shell the result
    // (LabWorldView::body). Null: no body, pass O's measures again (the capsule figure as before). False (nothing
    // changed, why says it): a rest file with more than lab_body_max_bones bones. Presentation only: no digest moves.
    bool set_body(const BodyRest* rest, std::string& why);
    bool has_body() const { return body_on_; }
    const BodyRest& body_rest() const { return body_rest_; }
    const BodyPose& body_pose() const { return body_pose_; }        // of the last step (world, scene space)
    const std::vector<std::string>& body_bone_names() const { return body_names_; }
    const LabCameraView& camera() const { return camera_; }
    // The region's own look (the repair after the integration's review, finding 5; design 10): the "look" of her region
    // when it is not the street's ("memory": a memory dungeon) and how far the frame has eased into it: 0 the street's ..
    // 1 its own (smoothstepped), lab_region_look_ease_steps each way at its door, snapped at a start. region_look() keeps
    // the name while the frame eases back out; region_look_on(): her region's own look is the target now (the shell
    // hides the street's backdrop cards then: the camera cuts at a door). Presentation only (no digest reads it).
    const std::string& region_look() const { return region_look_; }
    float region_look_weight() const {
        return st::smoothstep(0.0f, 1.0f, static_cast<float>(region_look_steps_) / static_cast<float>(lab_region_look_ease_steps));
    }
    bool region_look_on() const { return region_look_on_; }
    const LabMeasures& measures() const { return measures_; }
    std::uint32_t steps() const { return steps_; }
    st::Vec2 start_position() const { return start_; }   // where this run began (E returns here)
    // Body events of the last update / step (at most lab_max_update_events; dropped counts the rest).
    std::int32_t event_count() const { return event_count_; }
    std::int32_t events_dropped() const { return events_dropped_; }
    const LabEvent& event_at(std::int32_t i) const { return events_[static_cast<std::size_t>(i)]; }
    const RumblePage& page() const { return page_; }
    // What to send this frame: the rumble page's levels while it is open, otherwise the feedback
    // mixer's two levels (st::feedback_take_frame: the per-motor maximum over the frame's steps).
    const RumbleOutput& rumble() const { return rumble_; }
    // ---- phase B: read ----
    const st::FeelStrike& strike_numbers() const { return strike_p_; }
    const st::FeelFeedback& feedback_numbers() const { return feedback_p_; }
    const st::StrikeWorld& world() const { return world_; }
    const st::StrikeState& strike() const { return strike_; }
    const st::FeedbackState& feedback() const { return fb_; }
    const st::BreathState& breath() const { return breath_; }       // pass M (A7)
    std::int32_t breath_event_count() const { return brev_count_; }
    const LabBreathEvent& breath_event_at(std::int32_t i) const { return brevents_[static_cast<std::size_t>(i)]; }
    const st::FeedbackOut& feedback_out() const { return fb_out_; }   // of the last step
    bool frozen() const { return fb_out_.frozen; }                    // the last step was a hit-stop step
    // Lab state the digests read (it decides later steps): the pigeon's pause and direction, and an E
    // press carried over a hit-stop.
    std::int32_t pigeon_wait() const { return pigeon_wait_; }
    float pigeon_dir() const { return pigeon_dir_; }
    bool hands_carried() const { return hands_carry_; }
    // Contact sounds started by the last update (the stand-in click: one per contact pattern and one per
    // delayed flash, so the refusal's "no" clicks twice). The shell plays them; nothing reads them back.
    std::int32_t contact_clicks() const { return contact_clicks_; }
    // Strike events and feedback cues of the last update / step (fixed capacity; dropped counts the rest).
    std::int32_t strike_event_count() const { return sev_count_; }
    std::int32_t strike_events_dropped() const { return sev_dropped_; }
    const LabStrikeEvent& strike_event_at(std::int32_t i) const { return sevents_[static_cast<std::size_t>(i)]; }
    std::int32_t cue_count() const { return cue_count_; }
    const st::FeedbackCue& cue_at(std::int32_t i) const { return cues_[static_cast<std::size_t>(i)]; }
    // ---- J5: the goal ----
    const LabGoal& goal() const { return goal_; }
    // A round's result made by the last step (null: none).
    const LabGoalEvent* goal_event() const { return goal_event_now_ ? &goal_event_ : nullptr; }
    // The HUD's lines, Turkish first then English on each ("Lambalar 2 / 6 - Lamps 2 / 6 - 0:42" with middle dots;
    // at the end "Hepsi yandi - 1:42", "En iyi - Best 1:38", "E: yeniden - E: again"). Empty when the strike layer is off.
    // In English (set_language(1)) the lines are English only ("Lamps 2 / 6 - 0:42", "All lit - 1:42", "Best 1:38").
    void goal_lines(std::vector<std::string>& out) const;
    // The hint beside a lamp: its text (Turkish; English after set_language(1)) and where (scene metres). False: none now.
    bool goal_hint(std::string& text, st::Vec3& at) const;
    // The words of goal_lines and goal_hint: 0 Turkish (the default: the lines as they always were), 1 English. Presentation
    // only: no step, digest, record or rule reads it; the shell sets it every frame from the player's language.
    void set_language(int language) {
        language_ = (language == 1) ? 1 : 0;
        play_.set_language(language_);   // the forge's page (presentation)
    }
    int language() const { return language_; }
    // v1.0, Kapadokya's warm column: while on, and she is airborne inside [x0, x1] with her feet below top_y, each body
    // step ends by pushing her upward speed toward up_speed at accel m/s^2 (a slow sink, a soft rise). Off by default;
    // the shell sets it every frame and never in a replay, so a recorded session steps exactly as before.
    void set_updraft(bool on, float x0, float x1, float top_y, float up_speed, float accel);
    bool updraft_on() const { return updraft_on_; }
    // The sky's hour for the shell: base_hour until a round ends, then slid to the goal's end hour over 3 s
    // (lab_goal_dusk_hour; pass K: probe_feel.json "goal_end_hour" when a backdrop stands behind the strip).
    float goal_sky_hour(float base_hour) const;
    void set_goal_end_hour(float hour) { goal_end_hour_ = hour; }   // presentation only (no digest reads it)
    float goal_end_hour() const { return goal_end_hour_; }
    // Zone 2 as the shell draws it this frame (moving parts, flames, glints, flashes, lights).
    void world_view(LabWorldView& out) const;
    // The integration (engineer B): whether world_view culls to the camera's reach (on by default: the game; off: a tool
    // or a test that wants every strike point of the strip at once). Presentation only.
    void set_view_cull(bool on) { view_cull_ = on; }
    bool view_cull() const { return view_cull_; }
    // Stage 2 (the kit): which moving parts world_view draws as generated pieces (presentation only: no digest, record
    // or rule reads it). present: one flag per kit piece, whether its mesh is imported; a missing one keeps its shapes.
    // An empty kit (the default) draws the shapes of before.
    void set_kit(const LabKit& kit, const std::vector<bool>& present);
    std::int32_t kit_parts_drawn() const;   // pieces world_view draws as meshes (measures, the log)
    bool page_item_changed() const { return page_item_changed_; }
    bool camera_switched() const { return camera_switched_; }  // in the last update
    bool preset_flash() const { return preset_flash_steps_ > 0; }   // "ayar secildi" shows now
    // Which zone the camera looks at (1, 2, 3).
    std::int32_t zone_in_view() const;

    // The F1 overlay: state lines (left) and the live tunables (right), Turkish first where it is words.
    void overlay_lines(std::vector<std::string>& state, std::vector<std::string>& tunables) const;
    // Projects a scene point onto the 1920 x 1080 canvas through the lab camera (16:9). False:
    // behind the camera.
    bool project(const st::Vec3& p, float& sx, float& sy) const;

private:
    void take_events(const st::BodyEvents& ev);
    void take_strike_events(const st::StrikeEvents& ev);
    void take_breath_events(const st::BreathEvents& ev);
    void measure_strike(const LabInput& in, std::int32_t prev_phase, bool prev_latched);
    void step_pigeon(bool frozen);
    void reset_world();
    void measure_step(const LabInput& in, const st::BodyEvents& ev, bool returned, bool was_grounded);
    // The current airborne stretch began on F, between the two gaps, at least 1 m above the lower path.
    bool reach_start() const {
        return air_start_x_ > strip_.gap_x1 - 0.3f && air_start_x_ < strip_.reach_x0 + 0.3f && air_start_y_ > strip_.gap_low_y + 1.0f;
    }
    void step_coat();
    void build_pose();
    // Pass L: the pose kind from the body's state alone (ACTION 9.1; what build_pose always read), and one step
    // of the living body (advance: false in a hit-stop: everything holds).
    PoseKind read_pose_kind() const;
    void step_figure(const st::BodyEvents& ev, const LabInput& in, bool advance);
    PoseKind read_combat_pose_kind() const;   // the rework, ruling 31 (Idle: none of the fight's)
    // Body stage 2: her pose from the lab's figure (after step_figure); springs: false only when the pose is made
    // outside a step (set_body, a restart): the coat's springs and the braid are stepped once per lab step.
    void step_body(bool springs);
    // J4: once per step (not in a hit-stop): yaw, lean, squash, dust and the camera nudge from the body's state
    // and the step's events; then the pose crossfade build_pose computed is committed.
    void advance_motion(const st::BodyEvents& ev);
    void add_dust_glows(LabWorldView& v) const;
    // J5: once per step after the strike (phase B): the count, the clock, the end, the hint; again: whether
    // this step's E return starts the round again (then the world is laid out afresh).
    void step_goal(const LabInput& in, bool returned, bool frozen);
    void count_goal();
    // frozen: a hit-stop step: the follow holds (only the kick and shake move it, A8.2).
    void step_camera(bool snap, bool frozen = false);
    // The region's own look (the repair, finding 5): start snaps it to her region's; otherwise it eases (frozen holds).
    void step_region_look(bool start, bool frozen);
    // The camera's x clamp: the strip's, or in a combat chapter the region she is in (presentation only).
    float camera_lo() const { return strip_.combat ? play_.camera_x_lo(strip_.camera_x_lo) : strip_.camera_x_lo; }
    float camera_hi() const { return strip_.combat ? play_.camera_x_hi(strip_.camera_x_hi) : strip_.camera_x_hi; }
    void reset_presentation();

    Strip strip_;
    float goal_end_hour_ = lab_goal_dusk_hour;   // pass K: presentation
    int language_ = 0;                            // set_language: 0 Turkish, 1 English (presentation: the goal's words)
    bool updraft_on_ = false;                     // set_updraft (v1.0): the warm column, off unless the shell sets it
    float updraft_x0_ = 0.0f;
    float updraft_x1_ = 0.0f;
    float updraft_top_y_ = 0.0f;
    float updraft_up_speed_ = 0.0f;
    float updraft_accel_ = 0.0f;
    void apply_updraft();
    st::Vec2 start_;
    st::Vec2 pole_tip_;               // presentation: the pole's tip this step (the pole's flame)
    st::BodyTuning tuning_;
    st::BodyMotion body_;
    std::string feel_text_;
    std::string preset_;
    std::uint64_t feel_hash_ = 0;
    LabCameraParams cam_params_;
    LabCameraView camera_;
    float cam_x_ = 0.0f;
    float cam_vx_ = 0.0f;
    float cam_y_ = 0.0f;            // the framed path height (re-centred on landing)
    float cam_vy_ = 0.0f;
    float look_ = 0.0f;
    float look_v_ = 0.0f;
    bool zone_cam_ = false;
    bool camera_switched_ = false;
    LabPose pose_;
    CoatTail coat_;
    LabFigureStyle figure_style_ = LabFigureStyle::Living;   // pass L
    LabBreathStyle breath_style_ = LabBreathStyle::On;     // pass M-2
    bool breath_camera_ = true;
    BreathShow show_;                                       // pass M-2: presentation only
    // stage 2 (the kit), per strike point: the kit piece world_view draws there (-1: the shapes), and for a post
    // or a bollard the piece's index again on every point whose strike makes it answer (its bar, crown, bracket)
    std::vector<std::uint8_t> ground_port_;     // the integration (engineer B): strike point i is a ground lamp's port
    bool view_cull_ = true;                     // world_view culls to the camera's reach (set_view_cull)
    std::vector<std::int16_t> kit_at_point_;
    std::vector<std::int16_t> kit_answer_of_point_;
    std::vector<std::int16_t> kit_post_;          // kit index of each standing piece (post, bollard) drawn as a mesh
    std::vector<std::int32_t> kit_post_point_;    // its strike point (bar / top)
    std::vector<st::Vec3> kit_post_pos_;          // its foot
    std::vector<std::uint8_t> kit_post_is_bollard_;
    // ground fix, item 5: per strike point, the strike mark of the hung piece drawn there (its pivot's frame; has = 0:
    // the old polished patch)
    std::vector<st::Vec3> kit_mark_;
    std::vector<std::uint8_t> kit_mark_has_;
    LabFigure figure_;
    // body stage 2: the figure the game wears (set_body); presentation only
    bool body_on_ = false;
    bool body_restart_ = false;           // the figure was placed afresh this step (E, a void cut): the springs restart
    BodyRest body_rest_;
    std::vector<std::string> body_names_;
    BodyPose body_pose_;
    BodySkirt body_skirt_;
    BodySkirtTuning body_skirt_tuning_;
    LabMotion motion_;
    LabGoal goal_;
    LabGoalEvent goal_event_;
    bool goal_event_now_ = false;
    std::int32_t refuse_hint_steps_ = 0;  // instant refusal hint display countdown (4.5 s)
    std::int32_t refuse_lamp_ = -1;       // lamp index that just refused a flame
    std::int32_t dj_burst_steps_ = 0;     // mid-air double jump visual burst countdown
    st::Vec2 dj_burst_pos_;               // scene position where double jump fired
    LabMotion motion_next_;           // build_pose's crossfade for this step (committed by step)
    float stride_phase_ = 0.0f;
    std::int32_t preset_flash_steps_ = 0;
    std::uint32_t steps_ = 0;
    std::int32_t runup_choice_ = 0;   // 1 / 2, 0 none
    std::int32_t length_choice_ = 0;  // 3 / 4 / 5, 0 none
    std::int64_t carry_ticks_ = 0;   // frame time not yet stepped (lab_ticks_per_step per step)
    bool pending_jump_ = false;
    bool pending_strike_ = false;
    bool pending_cap_ = false;
    bool pending_hands_ = false;
    bool pending_up_ = false;        // the rework: the up and dash presses of a frame go to its first step
    bool pending_dash_ = false;
    bool pending_wave_ = false;      // the integration: the wave, Lokum, forge and back presses of a frame (its first step)
    bool pending_lokum_ = false;
    bool pending_forge_ = false;
    bool pending_back_ = false;
    bool screen_open_ = false;       // set_screen (ruling 23): every step of a frame carries LabInput::screen
    LabPlay play_;                   // the integration: the fight of a combat chapter (st_play.h)
    PlayStepReport play_frame_report_;     // engineer C: the frame's steps' reports merged (play_frame_report)
    st::CombatEvents play_frame_events_;   // ... and their fight events (play_frame_events)
    float arena_mix_ = 0.0f;               // engineer C: the arena camera (ruling 20), 0 the street's .. 1 the arena's
    float arena_lo_ = 0.0f;                // ... and the arena it frames (kept while it eases back)
    float arena_hi_ = 0.0f;
    std::string region_look_;              // the repair (finding 5): her region's own look, kept while the frame eases out
    std::int32_t region_look_steps_ = 0;   // ... 0 the street's .. lab_region_look_ease_steps its own (steps each way)
    bool region_look_on_ = false;          // ... her region's own look is the target now
    // the fight's step in place of the body / strike / breath block of FeelLab::step (held: a screen or the forge's
    // page holds it; frozen: a hit-stop step). returned: she was placed (a door, the last lamp, her wake)
    void step_play(const LabInput& in, st::BodyEvents& ev, bool frozen, bool held, bool& returned);
    float pending_stick_x_ = 0.0f;   // R5: the stick of the frame a strike press came in (latched with it)
    float pending_stick_y_ = 0.0f;
    std::int32_t pending_jump_age_ = -1;   // steps since an unanswered jump press (latency measure)
    float air_start_x_ = 0.0f;
    float air_start_y_ = 0.0f;
    bool air_start_jump_ = false;   // the current airborne stretch began with a jump (measures)
    LabMeasures measures_;
    std::array<LabEvent, lab_max_update_events> events_ = {};
    std::int32_t event_count_ = 0;
    std::int32_t events_dropped_ = 0;
    RumblePage page_;
    RumbleOutput rumble_;
    bool page_item_changed_ = false;
    std::int32_t page_last_item_ = -1;
    bool page_last_playing_ = false;
    FeelRecorder* recorder_ = nullptr;
    bool auto_marks_ = false;
    std::string* trace_ = nullptr;

    // ---- phase B ----
    bool strike_on_ = true;
    st::FeelStrike strike_p_;
    st::FeelFeedback feedback_p_;
    st::StrikeWorld world_;
    st::StrikeState strike_;
    st::StrikeEvents strike_events_;
    st::FeedbackState fb_;
    st::FeedbackOptions fb_options_;
    st::FeedbackOut fb_out_;
    st::BreathState breath_;            // pass M: the breath (A7; its rule state is in the digests)
    float held_cap_bonus_ = 0.0f;       // set_run_cap_bonus (a tool's sprint), under the breath's bonus
    st::BreathEvents breath_events_;
    std::array<LabBreathEvent, lab_max_breath_events> brevents_ = {};
    std::int32_t brev_count_ = 0;
    bool hands_carry_ = false;          // E pressed during a hit-stop: acted on the next free step
    bool last_press_pad_ = false;       // the device of the last strike press (perfect rates by device)
    bool plant_pad_ = false;            // ... of the current plant
    bool plant_wanted_sweep_ = false;   // the current plant began with a sweep target in the air arc
    bool plant_latched_ = false;        // the current plant has latched
    bool sweep_over_iron_ = false;      // the current air sweep began over plantable iron
    bool spring_stretch_ = false;       // R2 measures: a plant resolved since the last landing
    float last_spring_low_ = 0.0f;      // R2 measures: the last plant pattern's peaks (its own pulse)
    float last_spring_high_ = 0.0f;
    float pigeon_dir_ = 1.0f;
    std::int32_t pigeon_wait_ = 0;
    std::int32_t pigeon_flinch_ = 0;    // presentation: steps of the flinch hop left
    std::vector<std::int32_t> flash_left_;   // per point: rendered frames of the 6.5 flash left
    std::vector<std::int32_t> flash_wait_;   // per point: steps until a delayed flash (a later high piece)
    bool glints_armed_ = false;         // the session's first input re-arms the glints (finding 28)
    std::int32_t contact_clicks_ = 0;
    std::array<LabStrikeEvent, lab_max_strike_events> sevents_ = {};
    std::int32_t sev_count_ = 0;
    std::int32_t sev_dropped_ = 0;
    std::array<st::FeedbackCue, lab_max_cues> cues_ = {};
    std::int32_t cue_count_ = 0;
};

// The digest of a lab state for records: integers only (positions in mm, speeds in mm/s, the
// numbers in 1/10000), so a compiler that rounds a float differently does not break an engine replay
// unless the body really went elsewhere. FNV-1a 64.
// Ruling 1 (2026-12-01): the body's numbers it folds are a FROZEN list - the st::FeelBody keys as they stood after the
// rework's movement pass, in that order (lab_digest_body_key) - plus any later body field only while it differs from its
// compiled default (its rest value), so a later pass may add body numbers without moving an old record's digests.
std::uint64_t lab_digest(const FeelLab& lab);
std::size_t lab_digest_body_key_count();
std::string_view lab_digest_body_key(std::size_t i);   // "" past the end
// The body numbers' part of the rule alone (FNV-1a 64 of what lab_digest folds for them), as if the frozen list held only
// its first `frozen` keys: native checks of the rule for a field added later (lab_digest uses the whole list).
std::uint64_t lab_digest_body_numbers(const st::FeelBody& p, std::size_t frozen);
// The exact digest (st::body_digest of the body, bit for bit): native checks only.
std::uint64_t lab_exact_digest(const FeelLab& lab);

// Names (records, logs, diagrams).
std::string_view pose_kind_name(PoseKind k);
// "contact port flame_gives (post_2.port) at x 57.30 y 1.74" etc. for the shell's log.
std::string lab_strike_event_text(const LabStrikeEvent& e, const st::StrikeWorld& w);
// "sub-bass 62 Hz 96 ms" / "flash post_2.port" / "pattern plant_perfect low 0.38 high 0.40" for the log.
std::string lab_cue_text(const st::FeedbackCue& c, const st::StrikeWorld& w);
// Pass M: a breath event as a log line ("breath answer 4", "breath exhale 9 links"); empty for the quiet ones.
std::string lab_breath_event_text(const LabBreathEvent& e, const st::StrikeWorld& w);
// "landed hard 8.42 m/s" etc. for the shell's log.
std::string lab_event_text(const LabEvent& e);
// The measures as text lines (feel_tool, the play-through, the overlay).
void append_measures(std::string& out, const LabMeasures& m);

// =================================================================================================
// Records ("sunturn_feel_replay 1"; the format is in the comment block FeelRecorder::text writes)
// =================================================================================================

struct FeelRun {
    std::uint32_t first = 0;
    std::uint32_t count = 0;
    LabInput in;
};

struct FeelTune {
    std::uint32_t field = 0;      // field index in its group's table
    float value = 0.0f;
    std::uint8_t group = 0;       // 0 body (st::feel_body_field), 1 strike (feel_strike_field), 2 feedback
                                  // (feel_feedback_field); written "tune strike.<key>" / "feedback.<key>"
};

struct FeelRetune {
    std::uint32_t at = 0;         // applied when `at` steps are done (after the marks at `at`)
    std::string preset;           // "-" for none
    std::vector<FeelTune> tunes;  // the whole set of numbers = feel_defaults() + these
};

// A strike event as a record stores it (format 2).
struct FeelStrikeRecordEvent {
    std::uint32_t step = 0;
    st::StrikeEventKind kind = st::StrikeEventKind::Whiff;
    st::StrikeTargetKind target = st::StrikeTargetKind::None;
    st::StrikeContact contact = st::StrikeContact::None;
    std::int32_t point = -1;
    bool perfect = false;
    st::Vec2 at;
};

// R5: the stick at a strike or plant press as a format-3 record stores it ("stick <step> <x> <y> <angle>
// <magnitude>"; angle and magnitude are lab_stick_angle_deg / lab_stick_magnitude of x, y).
struct FeelStickPress {
    std::uint32_t step = 0;
    float x = 0.0f;
    float y = 0.0f;
    float angle_deg = 0.0f;
    float magnitude = 0.0f;
};
FeelStickPress stick_press(std::uint32_t step, float x, float y);

// R5: the confusion measure over a record's presses (feel_tool replay prints it per session).
struct StickEdgeCount {
    std::int32_t presses = 0;
    std::int32_t deflected = 0;
    std::int32_t near_edge = 0;
    std::int32_t near_inside = 0;
    std::int32_t near_outside = 0;
};
StickEdgeCount count_stick_edge(const std::vector<FeelStickPress>& sticks);

struct FeelRecordEvent {
    std::uint32_t step = 0;
    st::BodyEventKind kind = st::BodyEventKind::TookOff;
    std::int32_t detail = 0;
    float speed = 0.0f;
    st::Vec2 at;
    std::int32_t segment = -1;
};

struct FeelRecord {
    std::int32_t format = feel_record_format;   // 1: phase A (the strike layer off); 2: phase B; 3: B.1 (+ sticks);
                                                // 4: the rework (+ the up and dash letters U u A, which a phase A
                                                // record written since the rework may hold too: phase A has no
                                                // later format)
    std::string strip;            // "defaults": recorded on default_strip()
    st::HitstopSetting hitstop = st::HitstopSetting::On;   // format 2 (A8.5)
    std::vector<FeelStrikeRecordEvent> strike_events;      // format 2
    std::string session;          // a plain word: "script", or the session's date
    std::uint64_t feel_hash = 0;  // feel_text_hash of feel.json at the start (information)
    std::string preset;           // the choices at the start ("1+4"; "-" none)
    std::vector<FeelTune> start_tunes;
    st::Vec2 start;
    std::vector<FeelRun> runs;
    std::vector<FeelRetune> retunes;   // in order of `at`
    std::vector<ReplayMark> marks;     // in order of `at` (several may share one)
    std::vector<FeelRecordEvent> events;
    std::vector<FeelStickPress> sticks;  // format 3 (R5): in order of step
    std::vector<LabGoalEvent> rounds;    // J5: the goal's rounds ("round" lines), in order of step
    // format 5 (a combat chapter, ruling 33): "strip probe", "probe <stem> <hash>", "combat <seed>", "gear <json>",
    // "abilities <key> ...". The replay loads that probe's strip and plays with that gear (never the progress file).
    std::string probe;                   // the probe's stem
    std::uint64_t probe_hash = 0;        // Strip::probe_hash of the strip it was made on
    std::uint64_t seed = 0;              // the fight's seed
    std::string gear;                    // st_gear gear_record_text (one-line JSON)
    std::vector<std::string> abilities;  // the abilities it was played with (their keys; also in the gear)
    std::uint32_t step_count = 0;
    std::uint64_t final_digest = 0;

    // false when k >= step_count. No allocation. Format 3: the stick of a press step comes with it (0, 0 on
    // every other step: no rule reads it).
    bool input_at(std::uint32_t k, LabInput& in) const;
    std::int32_t first_mark_at(std::uint32_t at) const;    // index or -1
    st::FeelBody start_body() const;
    st::FeelStrike start_strike() const;
    st::FeelFeedback start_feedback() const;
};

bool parse_feel_record(std::string_view text, FeelRecord& out, ReplayError& err);

// The body's numbers as tune lines (fields that differ from feel_defaults()), and back.
void tunes_from_body(const st::FeelBody& b, std::vector<FeelTune>& out);
st::FeelBody body_from_tunes(const std::vector<FeelTune>& tunes);
// All three groups (format 2), and back (fields not named keep feel_defaults()).
void tunes_from_numbers(const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp, std::vector<FeelTune>& out);
void numbers_from_tunes(const std::vector<FeelTune>& tunes, st::FeelBody& b, st::FeelStrike& sp, st::FeelFeedback& fp);

class FeelRecorder {
public:
    // The header: the lab's strip, numbers, preset and body position now. Clears everything else.
    void begin(const FeelLab& lab, std::string_view session);
    // The header of an existing record (a replay that writes the record again, byte for byte).
    void begin_like(const FeelRecord& record);
    void record_step(const LabInput& in, std::uint32_t step, const st::BodyEvents& ev);
    // Format 2: the strike events of the step (after its body events).
    void record_strike(std::uint32_t step, const st::StrikeEvents& ev);
    // J5: a round's result.
    void record_round(const LabGoalEvent& e) { rounds_.push_back(e); }
    std::size_t round_count() const { return rounds_.size(); }
    void retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b);
    void retune(std::uint32_t at, std::string_view preset, const st::FeelBody& b, const st::FeelStrike& sp, const st::FeelFeedback& fp);
    std::int32_t format() const { return format_; }
    void mark(std::uint32_t at, std::string_view name, std::uint64_t digest);
    std::uint32_t step_count() const { return steps_; }
    std::size_t mark_count() const { return marks_.size(); }
    // The whole record; final_digest: lab_digest() of the state now.
    std::string text(std::uint64_t final_digest) const;

private:
    std::int32_t format_ = feel_record_format;
    st::HitstopSetting hitstop_ = st::HitstopSetting::On;
    std::vector<FeelStrikeRecordEvent> strike_events_;
    std::string strip_;
    std::string session_;
    std::uint64_t feel_hash_ = 0;
    std::string preset_;
    std::vector<FeelTune> start_tunes_;
    st::Vec2 start_;
    std::vector<FeelRun> runs_;
    std::vector<FeelRetune> retunes_;
    std::vector<ReplayMark> marks_;
    std::vector<FeelRecordEvent> events_;
    std::vector<FeelStickPress> sticks_;   // format 3 (R5)
    std::vector<LabGoalEvent> rounds_;     // J5
    std::string probe_;                    // format 5 (a combat chapter)
    std::uint64_t probe_hash_ = 0;
    std::uint64_t seed_ = 0;
    std::string gear_;
    std::vector<std::string> abilities_;
    std::uint32_t steps_ = 0;
};

// Plays a record step by step (the engine, one step per rendered frame) or all at once (native).
class FeelReplay {
public:
    // Puts the lab at the record's start (strip kept; numbers = the record's start body; the body
    // placed at its start) and checks the marks at 0. False: the record was not made on this strip.
    bool begin(const FeelRecord& record, FeelLab& lab, float tolerance, std::string& why);
    bool finished() const;
    std::uint32_t done() const { return done_; }
    // The recorded input of the next step (false when none is left).
    bool next_input(LabInput& in) const;
    // One step: the retunes due, the recorded input (or *override when given), the events compared,
    // the marks after it checked.
    void step(FeelLab& lab, const LabInput* override_input);
    // Marks (indices into the record) checked by the last begin / step.
    std::int32_t marks_hit_count() const { return hit_count_; }
    std::int32_t mark_hit(std::int32_t i) const { return hits_[static_cast<std::size_t>(i)]; }
    bool mark_hit_ok(std::int32_t i) const { return hit_ok_[static_cast<std::size_t>(i)]; }
    std::uint64_t mark_hit_digest(std::int32_t i) const { return hit_digest_[static_cast<std::size_t>(i)]; }
    std::int32_t marks_ok() const { return marks_ok_; }
    std::int32_t marks_bad() const { return marks_bad_; }
    std::int32_t first_bad_mark() const { return first_bad_mark_; }
    std::int32_t events_matched() const { return events_matched_; }
    std::int32_t events_expected() const {
        return static_cast<std::int32_t>(record_ != nullptr ? record_->events.size() + record_->strike_events.size() + record_->rounds.size()
                                                            : 0u);
    }
    std::int32_t event_mismatches() const { return event_mismatches_; }
    // The first mismatching events (expected / got as text) for the log: at most replay_max_mismatches.
    std::int32_t mismatch_lines() const { return mismatch_count_; }
    const std::string& mismatch_line(std::int32_t i) const { return mismatches_[static_cast<std::size_t>(i)]; }
    // Counts the expected events never reached; compares the final digest.
    bool finish(const FeelLab& lab);
    bool final_ok() const { return final_ok_; }

private:
    void check_marks(const FeelLab& lab);
    void compare_events(const FeelLab& lab);
    void compare_strike_events(const FeelLab& lab);
    void compare_rounds(const FeelLab& lab);
    void apply_retune(FeelLab& lab, const FeelRetune& r);
    void add_mismatch(const std::string& line);

    const FeelRecord* record_ = nullptr;
    float tolerance_ = 0.0f;
    std::uint32_t done_ = 0;
    std::size_t next_retune_ = 0;
    std::size_t next_event_ = 0;
    std::size_t next_strike_event_ = 0;
    std::size_t next_round_ = 0;
    std::int32_t hit_count_ = 0;
    std::array<std::int32_t, 16> hits_ = {};
    std::array<bool, 16> hit_ok_ = {};
    std::array<std::uint64_t, 16> hit_digest_ = {};
    std::int32_t marks_ok_ = 0;
    std::int32_t marks_bad_ = 0;
    std::int32_t first_bad_mark_ = -1;
    std::int32_t events_matched_ = 0;
    std::int32_t event_mismatches_ = 0;
    std::int32_t mismatch_count_ = 0;
    std::array<std::string, replay_max_mismatches> mismatches_ = {};
    bool final_ok_ = false;
};

}  // namespace stdemo
