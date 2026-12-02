// st_play_view.h - what the shell draws of a combat chapter (the rework of 2026-12-01: docs/design/REWORK_2026_12.md 12
// and 16; the integration brief docs/handoff/briefs/rework_integration.md item 5; engineer B). Presentation only: no
// rule, record or digest reads it. The shell draws each list with a pattern it already has: parts as static meshes by
// asset id through the dynamics list, glows as glow quads (they are light), lights as point lights, the HUD with its
// vector and text commands, the forge panel and the help strip with the menus' pattern.
//
// What is here:
// - play_view(lab, view): every frame, from the lab's state (FeelLab and its LabPlay):
//   * foes and keepers as PARTS (design 16: pk_foe_<kind>_<part>, pk_keeper<n>_<part>; guardians wear their chapter
//     keeper's parts at 0.6 with their own tint) posed from their state: the moth's and the crow's wings beat at 10 Hz
//     and fold for a dive, the beetle's claws open through its tell, the crow's head turns to her, a keeper's weapon arm
//     swings along its active beat, its cloak opens, it kneels, gathers out of the stopped time and breaks into light;
//   * projectiles (pk_fx_*: ember, feather, smoke orb, spanner, saw wheel, the shock ring, the sun crescent), the props
//     of a fight (pk_prop_*: the arena gates rising with the fight, crates, pogo bulbs, weight plates, plate doors and
//     bridges, gear platforms, ground lamps), Lokum (his pose: walk, withdrawn, sliding, on a plate, the golden flash);
//   * the slash arcs (pk_fx_slash_arc: the move, its angle, its age 0 .. 14 steps, the staff level's colour, ruling 19)
//     and the rings (pk_fx_shock_ring: a lamp's ring of light, a parry, a landing's shock);
//   * GLOWS only for light and flame (REWORK 12): sparks of light, embers, a tell's light, the fire columns, Lokum's
//     candle and its trail, the golden shell, her aura; at the lab's glow gain and ceiling;
//   * the HUD's numbers (her flames and their maximum, the sun energy, focus, the keeper's health and poise and name,
//     the spark count for 3 s after it changes, cores, fragments, the fade, what E and U would do here: E's pill only
//     while E would act, that is while she stands with her light not out, as LabPlay's E asks).
// - play_forge_lines(page, out): the forge page as the panel's lines, Turkish first and English under it.
// - the help strip (PlayHud::help, the director's ruling of 2026-12-01): only what the moment teaches, never every verb:
//   at most four lines, one verb a line (Shift, two spaces, "atil" with its dotless i, a middle dot, "dash": the
//   director's example), each with why it shows (the movement lines at the start, the strike when a foe is near, the
//   dash and the parry where the chapter teaches them, F and R when the energy allows, Q near Lokum's tasks, U and E at
//   a lit lamp or the townsperson); a line fades out once she has used its verb a few times (LabPlay counts the uses).
//   The shell only draws the lines it is given.
// - play_help_lines(out): every verb's keys (design 2), Turkish first and English under it: the pause screen's list
//   (ruling 22), never the play's strip.
//
// Culling and caps: everything farther than the camera's half width (at 21:9, the widest screen) plus a margin from the
// camera's x is left out (counted in `culled`); a list that is full counts what it could not hold in `dropped` (never a
// silent cap: the shell logs it). Ids are stable (a foe's parts keep their ids while it lives), so the shell's components
// never change their mesh because something else entered the view.
//
// The shell's id blocks (each kind has its own map in the shell; the blocks keep clear of the lab's and of the shell's own
// hand-picked ids: dynamics 100 - 142, 300 - 427, 780 - 886; glows 690 - 1451; lights 5100 - 5330):
//   dynamics  play_view_dynamic_base + PlayPart::id      glows  play_view_glow_base + PlayGlow::id
//   lights    play_view_light_base + PlayLight::id       (the lab's own glows: lab_glow_id_base + index, st_feel_lab.h)
//
// Angles are the shell's MakeRotation's (SunturnProbeDemo.cpp): yaw about +Y (0: the part's head toward +X, 180:
// toward -X), pitch about the part's X (+Y toward +Z), roll about its Z (+X toward +Y); `rot` is the same rotation as a
// quaternion (x, y, z, w) in scene axes (yaw, then pitch, then roll in the part's frame), so a part posed about two
// axes at once needs no Euler composition in the shell.
//
// Portable C++17/20 (TECH_SPEC 4.1), like st_play.h. Tests: native/demo/test_combat_lab.cpp (view, view_fights); drafts
// of it in the game's frame: native/demo/draw_play.py.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_gear.h"  // lint-allow(header): the forge's page (the panel's lines)
#include "Core/st_math.h"  // lint-allow(header): scene vectors
#include "st_play.h"

namespace stdemo {

class FeelLab;

constexpr std::int32_t play_view_max_parts = 320;
constexpr std::int32_t play_view_max_glows = 256;
constexpr std::int32_t play_view_max_lights = 8;
constexpr std::int32_t play_view_max_slashes = 2;
constexpr std::int32_t play_view_max_rings = 8;
constexpr std::int32_t play_view_dynamic_base = 30000;
constexpr std::int32_t play_view_glow_base = 26000;
constexpr std::int32_t play_view_light_base = 5400;
// the camera's half width is taken at 21:9 (the widest screen the cards are built for) plus this margin (m): a swinging
// part, a glow's size, a light's reach
constexpr float play_view_aspect = 21.0f / 9.0f;
constexpr float play_view_margin = 3.0f;
// the spark count shows for 3 s after it changes (REWORK 12)
constexpr std::int32_t play_view_sparks_steps = 360;
// the help strip's movement lines show in a chapter's first minute (until she has used them); at most four lines
constexpr std::int32_t play_view_help_steps = 7200;
constexpr std::int32_t play_view_max_help = 4;
// a learned verb's line fades out over this many steps
constexpr std::int32_t play_view_help_fade_steps = 120;

// What a part is (the log, tests; the shell treats them alike).
enum class PlayPartRole : std::uint8_t { Foe, Keeper, KeeperCopy, Projectile, Gate, Prop, Lokum, Slash, Ring };

struct PlayPart {
    std::int32_t id = 0;                  // stable (see the id blocks above)
    std::string_view asset;               // "pk_foe_moth_wing_l" ... (static text, or a breakable's "asset" in the
                                          // chapter's data: valid until the lab's next init)
    // the asset whose stand-in box the shell draws while `asset` is not imported (a breakable named by the data: its
    // kind's own prop, fitted to the same box); empty: `asset` itself
    std::string_view standin;
    PlayPartRole role = PlayPartRole::Foe;
    std::int32_t owner = -1;              // a foe's or a projectile's slot, a geometry row, -1 none
    st::Vec3 pos;                         // the part's pivot (its mesh's origin), scene metres
    float yaw_deg = 0.0f;                 // its facing (the shell's MakeRotation's angles, see the header); a posed part
    float pitch_deg = 0.0f;               // (a wing, a claw, a keeper's arm) is turned about more axes than these name:
    float roll_deg = 0.0f;                // draw every part from `rot`
    std::array<float, 4> rot = {0.0f, 0.0f, 0.0f, 1.0f};   // the whole rotation as a quaternion x, y, z, w (scene axes)
    st::Vec3 scale{1.0f, 1.0f, 1.0f};
    float flash = 0.0f;                   // 0 .. 1 the white-gold flash of a hit (an emissive add, ruling 30)
    float tint_r = 1.0f;                  // the elders' purple-gold, a guardian's own, the slash's level (linear)
    float tint_g = 1.0f;
    float tint_b = 1.0f;
    float tint = 0.0f;                    // 0 none .. 1 full
    float fade = 1.0f;                    // 1 shown .. 0 gone (breaking into ash, gathering, a slash's last steps)
};

struct PlayGlow {
    std::int32_t id = 0;                  // stable
    st::Vec3 pos;
    float size = 0.1f;                    // m (with height > 0: its width)
    float height = 0.0f;                  // m; 0 = square
    float angle_deg = 0.0f;               // a streak along its velocity (0: square)
    float r = 1.0f;
    float g = 0.8f;
    float b = 0.5f;
    float intensity = 0.0f;               // already at the lab's gain and ceiling (lab_glow_gain, lab_glow_top)
};

struct PlayLight {
    std::int32_t id = 0;
    st::Vec3 pos;
    float r = 1.0f;
    float g = 0.8f;
    float b = 0.5f;
    float candela = 0.0f;
    float radius = 3.0f;
};

// Her slash (REWORK 12: a thin, curved mesh arc shown 120 ms along the strike, coloured by the staff's level). Also in
// `parts` (role Slash) for a shell that draws everything alike; the fields here are what the arc needs.
struct PlaySlash {
    st::StrikeMove move = st::StrikeMove::None;
    st::Vec3 centre;                      // the swing's centre (her grip): the arc's origin
    float angle_deg = 0.0f;               // the arc's middle in the play plane (0: +x, 90: up)
    bool mirrored = false;                // it sweeps the other way (turned 180 degrees about its x)
    std::int32_t age = 0;                 // 0 .. slash_steps (14) steps since it came out
    std::int32_t steps = 14;
    float scale = 1.0f;                   // reach / 1.75 m (the mesh's radius)
    std::int32_t staff_level = 1;         // its colour: copper, amber, gold, pale gold, sun-white
    float r = 1.0f;
    float g = 0.6f;
    float b = 0.3f;
    bool landed = false;                  // it met something: brighter
};

enum class PlayRingKind : std::uint8_t { LampRing, Parry, Slam, Landing, Reflect };

struct PlayRing {
    PlayRingKind kind = PlayRingKind::LampRing;
    st::Vec3 at;
    float radius = 1.0f;                  // m now (it grows)
    float fade = 1.0f;                    // 1 .. 0
};

// Lokum's pose (design 9): what the shell shows of him.
enum class PlayLokumPose : std::uint8_t { Hidden, Walk, Wait, Withdrawn, Sliding, OnPlate };

struct PlayLokum {
    bool shown = false;
    PlayLokumPose pose = PlayLokumPose::Hidden;
    st::Vec2 feet;
    std::int32_t facing = 1;
    float withdraw = 0.0f;                // 0 out .. 1 inside his shell
    float walk = 0.0f;                    // the walk cycle 0 .. 1
    float spin_deg = 0.0f;                // the sliding shell's spin
    float golden = 0.0f;                  // 0 .. 1 the golden shell's flash
    bool golden_ready = false;
    bool candle_lit = false;
    std::int32_t candle_hour = -1;
    bool trail = false;                   // his candle trailing fire (the slide)
};

// Why a help line shows (the moment that teaches its verb).
enum class PlayHelpWhy : std::uint8_t { Start, FoeNear, Taught, EnergyReady, LokumTask, AtLamp, AtTownsperson };

// One line of the help strip: one verb, drawn as its keys, two spaces, the Turkish, " <middle dot> ", the English
// (UTF-8 U+00B7: the separator every bilingual line of the game uses).
struct PlayHelpLine {
    PlayVerb verb = PlayVerb::Move;
    PlayHelpWhy why = PlayHelpWhy::Start;
    std::string_view keys;                // "Shift" (static text)
    std::string_view tr;                  // "atil" (UTF-8 Turkish)
    std::string_view en;                  // "dash"
    float alpha = 1.0f;                   // 1 .. 0: it fades out over a second once she has used the verb enough
};

// What E and U would do where she stands (the shell's prompts).
struct PlayPrompt {
    PlayInteract interact = PlayInteract::None;   // what E would do now (None while she is off the ground or her light is out)
    std::int32_t subject = -1;
    st::Vec3 at;                          // where the pill hangs (scene metres)
    bool forge = false;                   // U opens the forge's page here (a lit lamp within reach, the townsperson)
};

struct PlayHud {
    bool shown = false;                   // a combat chapter
    std::int32_t flames = 0;              // her vessel's small flames (top left)
    std::int32_t max_flames = 0;
    float energy = 0.0f;                  // 0 .. 1: the slim bar under them
    float focus = 0.0f;                   // 0 .. 1 of a focus under way
    bool aura = false;                    // Son Nefes Cani's gold aura
    float fade = 0.0f;                    // 0 .. 1 her light out: the curtain
    float kneel = 0.0f;
    bool slow = false;                    // 05:17 Agir Cekim under way
    // the keeper's bars at the bottom centre while its fight is on
    bool keeper = false;
    float keeper_health = 0.0f;           // 0 .. 1
    float keeper_poise = 0.0f;            // 0 .. 1 (the gold bar under it)
    bool keeper_kneeling = false;
    std::int32_t keeper_phase = 0;
    std::string_view keeper_name_tr;
    std::string_view keeper_name_en;
    bool guardian = false;                // a memory guardian (the same bars)
    // what she gathered: the spark count only for 3 s after it changes
    std::int32_t sparks = 0;
    bool sparks_shown = false;
    float sparks_alpha = 0.0f;            // 1 .. 0 over its last half second
    std::int32_t cores = 0;
    std::int32_t fragments = 0;
    std::int32_t fragments_per_core = 3;
    PlayPrompt prompt;
    // the help strip (bottom right; the director's ruling, 2026-12-01): what the moment teaches, at most four lines;
    // none while the forge's page is open or her light is out
    std::array<PlayHelpLine, play_view_max_help> help = {};
    std::int32_t help_count = 0;
};

struct PlayView {
    bool on = false;                      // the lab's chapter has its combat switch on and the fight began
    std::int32_t region = 0;
    std::string_view look;                // her region's look ("street", "memory")
    float view_x0 = 0.0f;                 // the x range kept (the camera's, widened)
    float view_x1 = 0.0f;
    std::int32_t part_count = 0;
    std::array<PlayPart, play_view_max_parts> parts = {};
    std::int32_t glow_count = 0;
    std::array<PlayGlow, play_view_max_glows> glows = {};
    std::int32_t light_count = 0;
    std::array<PlayLight, play_view_max_lights> lights = {};
    std::int32_t slash_count = 0;
    std::array<PlaySlash, play_view_max_slashes> slashes = {};
    std::int32_t ring_count = 0;
    std::array<PlayRing, play_view_max_rings> rings = {};
    PlayLokum lokum;
    PlayHud hud;
    // counted, never silent
    std::int32_t culled = 0;              // things outside the camera's reach
    std::int32_t dropped = 0;             // things a full list could not hold (the shell logs it)
};

// The frame's view of the lab's fight (nothing when the chapter's combat switch is off: view.on false, every count 0).
void play_view(const FeelLab& lab, PlayView& view);

// One line of a panel or the help strip: Turkish first, English under it (either may be empty).
enum class PlayLineRole : std::uint8_t { Title, Wallet, Slots, Row, RowSelected, Detail, Reason, Help };

struct PlayLine {
    PlayLineRole role = PlayLineRole::Row;
    std::string tr;
    std::string en;
    bool can_act = true;                  // a row: Enter would do something now
};

// The forge page as the panel draws it, top to bottom: the title, the wallet, the slots, then per row its name (the
// selected one marked) and its details (the sentence; the level and the price; what the next level brings or a charm's
// state), the selected row's reason when it cannot act, and the keys line. A line "TR <middle dot> EN" is split at its
// " <middle dot> " (UTF-8 C2 B7; the forge's words keep it for joining the two languages only: gear.json's rule); an
// English-only page fills `en`.
void play_forge_lines(const st::ForgePage& page, std::vector<PlayLine>& out);
// Every verb's keys (design 2's, a combat chapter's), one verb a line: the pause screen's list (ruling 22). The play's
// strip is PlayHud::help (the moment's lines only).
void play_help_lines(std::vector<PlayLine>& out);
std::string_view play_help_why_name(PlayHelpWhy w);

// The asset ids of design 16 (static text), for the shell's log and tests: "" for a part a kind does not have.
std::string_view play_foe_part_asset(st::FoeKind kind, std::int32_t part);
std::string_view play_keeper_part_asset(std::int32_t keeper, std::int32_t part);   // keeper 1 .. 5
std::string_view play_part_role_name(PlayPartRole r);
std::string_view play_lokum_pose_name(PlayLokumPose p);

// The stand-in box of an asset this view emits (engineer C: metres, in the part's own frame about its pivot, before
// PlayPart::scale; x toward its head, y up, z away from the camera): what the shell draws in grey, named in its log as a
// stand-in, while the generated piece is not imported (design 12: never a glowing sphere). The creatures' from the parts
// specs' sizes (keeper n at its height in the data), the props' and the solid projectiles' from their sidecars
// (native/demo/draw_play.py draws the same boxes). False: not an asset of this view, or an effect of light (the slash arc,
// the shock ring, the sun crescent: a missing light effect is not drawn at all).
bool play_part_box(const st::CombatData& d, std::string_view asset, st::Vec3& lo, st::Vec3& hi);
// A breakable's own prop by its kind (the repair after the integration's review, the content pass's request: the view
// draws niches and cracked floors as it draws crates): pk_prop_crate, pk_prop_niche, pk_prop_cracked_slab. Static text.
std::string_view play_breakable_asset(st::BreakableKind kind);

// The seam house that opens a region (engineer C, the director after content stage 2a: a chapter's memory dungeon may
// open from any of its houses, Kyoto's from its second): the index in PlayChapter::seams of the seam whose "dungeon"
// names the region, -1 for a region no house opens (the street) or a region out of range. The shell parts that house as
// she goes in, counts the dungeon's Memory Bell as that house's memory, and draws it as the dungeon's door (no small
// room's bell or relic in it: ruling 21, the other house keeps its small room).
std::int32_t play_dungeon_house(const PlayChapter& c, std::int32_t region);

// One warm column of air that lifts her now (a heat shimmer over it in the shell: SunturnProbeSeams.cpp).
struct PlayColumn {
    st::ArenaUpdraft column;
    bool arena = false;                   // her region's arena's (only while its fight is on), else the chapter's
};
constexpr std::int32_t play_max_columns = 8;

// Every warm column that lifts her now, as the lab steps them (ruling 28): each of the chapter's ("updrafts", every
// chapter, combat or not), then her region's arena's while its fight is on (content stage 2a: the two inside Kizil
// Ruzgar's arena). Writes at most play_max_columns into out and counts the rest in dropped (never a silent cap); returns
// how many it wrote.
std::int32_t play_warm_columns(const FeelLab& lab, std::array<PlayColumn, play_max_columns>& out, std::int32_t& dropped);

}  // namespace stdemo
