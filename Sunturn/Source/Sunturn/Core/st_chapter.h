// st_chapter.h - the in-memory chapter: everything in chapters/<id>.json after parsing,
// validation and id resolution. Immutable after load; runtime state lives elsewhere.
// Owner: M1 (loader in st_chapter_load.cpp). This header is a cross-module CONTRACT: every
// other module reads these structs. Change it only with a note in native/INTEGRATION_NOTES.md.
//
// The JSON format is specified in docs/DATA_FORMATS.md; field comments below give the JSON key.
// All references are resolved to indices at load; no runtime code looks ids up by string.
// Hour-light additions (docs/design/CORE_DELTA.md 1; DATA_FORMATS 5.12-5.14): FlameSpec on props
// and items, PlaceSpec (of_place / hour_anchor / lale_shade) on props, lights, actors, particle
// emitters and sound emitters, Binding::input Here, ScheduleClock, rooms, the flame and place
// tables, integrators per sky_forward, the new actions, hints with hour / lens / spot, beams in
// the x/z plane with an hour, the notebook.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_curve.h"
#include "st_expr.h"
#include "st_math.h"
#include "st_mood.h"
#include "st_types.h"

namespace st {

// ------------------------------------------------------------------ positions

enum class AnchorKind : std::uint8_t { World, Rail, Entity };

// "at": [x,y,z] | "node_id" | {"seg": id, "s": m} | {"seg": id, "x": x} |
//       {"on": entity_id, "socket": name?, "offset": [x,y,z]?}
struct Anchor {
    AnchorKind kind = AnchorKind::World;
    Vec3 pos;                 // World: scene position. Entity: local offset. Rail: extra offset.
    RailPos rail;             // Rail
    EntityRef entity;         // Entity: prop, actor, item, lale, lokum
    StrId socket = no_str;    // Entity: rig socket (actors, lale, lokum) or asset socket (props)
};

// ------------------------------------------------------------------ bindings (hour tracks)

enum class BindMode : std::uint8_t { Set, Mul, Add };

// What a binding's curve reads: the sky hour ("by" absent or exactly "hour"), the owner's LOCAL
// hour ("by": "here", MECHANIC R6.3; legal only on objects authored of_place), or an expression.
enum class BindInput : std::uint8_t { Hour, Here, Expr };

// "binds": [{"param": name, "by": expr = "hour" | "here", "keys": [[x, y], ...]?, "interp": "cubic",
//            "mode": "set", "smooth": seconds, "cycle": period, "blink": seconds}]
// Value = curve(input) if keys are given, else input. Hour and here inputs are cyclic over
// "cycle" hours (default 24: keys may wrap past midnight); a clock's minute hand uses cycle 1
// (keys over one hour), an hour hand cycle 12. For expressions cycle 0 (default) clamps.
// Keys spanning less than a cycle: curve.period() == cycle (wraps last -> first + cycle). Keys
// spanning EXACTLY one cycle (a clock hand [[0, 0], [1, -360]]): curve.period() == 0 and the
// evaluator wraps the input into [first key, first key + cycle) (st_bind.h eval_binding).
// R6.6: a here binding smooths its OUTPUT (default here_smooth_s = 0.6 s) and never sweeps
// through the hours between (the curve is evaluated at the new hour; only the output value
// is eased). A clock hand jumps instead: "smooth": 0 with "blink": 0.15 - when the local hour
// jumps by more than a minute in one step the owner is hidden for blink seconds and reappears
// at the new value. (The curve's interp keeps its usual meaning, see DATA_FORMATS appendix B.)
struct Binding {
    std::int32_t param = 0;   // index into the owner kind's parameter enum (PropParam, ...)
    ExprId by = no_expr;      // Expr input; no_expr for Hour / Here
    BindInput input = BindInput::Hour;
    Track curve;              // empty = identity
    BindMode mode = BindMode::Set;
    float smooth = 0.0f;      // critically damped OUTPUT smoothing time (s), 0 = none
    float cycle = 0.0f;       // period of the input (Hour/Here: 24 unless given; Expr: 0 = clamp)
    float blink = 0.0f;       // seconds hidden when the input jumps (here bindings, smooth 0)
};

// ------------------------------------------------------------------ hour-light (CORE_DELTA 1)

// How a flame is kindled (MECHANIC R1.3): struck fresh at the sky hour, through a lens, from
// another flame (it takes that flame's hour), or at a fixed hour (tests and scripts only).
enum class KindleFrom : std::uint8_t { Out, Sky, Lens, Flame, Hour };

// start.lokum_flame / flame "lit" + "hour" / "from" / the kindle action's "from".
//   false | {"from": "sky"} (true is read as this) | {"from": {"lens": id}} | {"hour": h} |
//   (kindle action only) {"from": flame_id}
struct FlameInit {
    KindleFrom from = KindleFrom::Out;
    StrId lens = no_str;      // Lens: lens id (game.json)
    EntityRef flame;          // Flame: lokum, a flame prop or a flame item
    float hour = 0.0f;        // Hour
};

enum class SnuffMode : std::uint8_t { Hold, Never };

// "flame": {...} on props (lamps, lanterns) and items (taper, pole). CORE_DELTA 1.3.
// Defaults: props reach = hour_light prop_reach (1.5), items hand_reach (0.8); light_by =
// every flame item of the chapter and lokum. An item's flame point is always the hand flame
// point (R3.1); a prop's is its world position + point (scene axes), default the asset's
// "flame" socket, else the top centre of its bounds.
struct FlameSpec {
    bool present = false;                // the owner has a "flame" block
    Vec3 point;                          // "point"
    bool has_point = false;
    float reach = -1.0f;                 // "reach": the loader fills the default for the owner kind (hour_light
                                         // prop_reach / hand_reach); 0 = carries / lights only
    FlameInit init;                      // "lit": true + "hour" | "from"
    bool fixed = false;                  // "fixed": never takes another hour (R1.6)
    ExprId snuff_if = no_expr;           // "snuff_if": a fixed flame may be put out only while true
    std::vector<Index> light_by_items;   // "light_by": flame item ids that may meet it ...
    bool light_by_lokum = true;          // ... and "lokum" (companion interactable at its wick)
    ExprId catch_if = no_expr;           // "catch_if": expression over kindle_hour (refusal when false)
    SnuffMode snuff = SnuffMode::Hold;   // "snuff": "hold" | "never" (never needs a lighter: V3)
    bool glass = true;                   // "glass": the shell tints the asset's glass slot by band
    float cd = -1.0f;                    // "cd": pool light candela (the loader fills lamp_cd / taper_cd by kind)
    float radius = 0.8f;                 // "radius": meet / put-out focus: |x(Lale) - x(flame point)|
                                         // (a lamp over a door is reached up to; UNDER REDESIGN with ACTION.md)
    ListId on_lit = no_list;             // "do_lit"
    ListId on_refused = no_list;         // "do_refused"
    ListId on_snuffed = no_list;         // "do_snuffed"
};

// Opting in (R6.1): "of_place": true, "hour_anchor": [x,y,z] (actors: "anchor"), "lale_shade".
// The anchor is an absolute scene position fixed for the chapter; default the owner's base
// placement (actors: their default "at", their home spot, R3.4).
struct PlaceSpec {
    bool of_place = false;
    bool has_anchor = false;
    Vec3 anchor;
    bool lale_shade = false;             // R4.2 (a toy: never read by progress, V10)
};

// The chapter's flames, built at load in this order: lokum (always entry 0), flame props in
// authored order, flame items in authored order. Pool ids (FrameView): lokum 1, a prop 100 +
// prop index, the item in Lale's hand 2 (an item flame burns only in her hand, R1.5).
enum class FlameOwner : std::uint8_t { Lokum, Prop, Item };
struct FlameRef {
    FlameOwner owner = FlameOwner::Lokum;
    Index index = no_index;              // prop / item index (no_index for lokum)
    VarId lit_var = no_var;              // "lokum.flame" / "<id>.lit" (VarKind::FlameLit)
    VarId hour_var = no_var;             // "lokum.flame_hour" / "<id>.hour" (Output, -1 when out)
};

// The chapter's of_place objects = the anchors of the hour field, built at load in this
// order: props, lights, actors, particle emitters, sound emitters (each in authored order).
enum class PlaceKind : std::uint8_t { Prop, Light, Actor, Emitter, Sound };
struct PlaceRef {
    PlaceKind kind = PlaceKind::Prop;
    Index index = no_index;              // into the table of that kind
    Vec3 anchor;                         // hour_anchor / actor anchor, else the base placement resolved by
                                         // the loader (rail: point + offset; entity: the parent's base
                                         // placement, its asset socket and the offset)
    bool anchor_resolved = false;        // true when the loader resolved it (always, today)
    bool lale_shade = false;
};

// Extra hour voices of a place (CORE_DELTA 4.4: X adds its temple chime to evening pools).
// "hour_light": {"voices": [{"band": "evening", "sound": "x_temple_chime", "gain": 0.5}]}
struct HourVoiceExtra {
    std::int32_t band = 0;
    StrId sound = no_str;
    float gain = 1.0f;
};

// ------------------------------------------------------------------ the notebook (DIRECTION_V2 3)

// "notebook": {"open": page_id, "pages": [{"id": "p_open", "hand": "grandpa" | "lale",
//   "sketch": image_id, "lines": [{"text": loc_key, "voice": audio_stem, "at": 0.8, "ink": 1.6}],
//   "hold": 3.0, "close": "input" | "auto", "duck": 0.5}]}
// The only words of the game. A page shows its lines one after another in handwriting (font
// "hand") in the VOICE language; each line's voice-over starts with it ("<voice>_<lang>", falling
// back to "<voice>_tr"; a missing sound keeps the timing). When the voice language differs from
// the text language a subtitle in the text language appears under the page (Settings).
enum class NotebookHand : std::uint8_t { Grandpa, Lale };
enum class NotebookClose : std::uint8_t { Input, Auto };
struct NotebookLine {
    StrId text = no_str;                 // loc key
    StrId voice = no_str;                // audio id stem ("" = no voice)
    float at = 0.0f;                     // seconds after the page opened (strictly increasing)
    float ink = 1.6f;                    // seconds the handwriting takes to appear
};
struct NotebookPage {
    std::string id;
    NotebookHand hand = NotebookHand::Grandpa;
    StrId sketch = no_str;               // optional image id (Grandpa's sketch of the place)
    std::vector<NotebookLine> lines;
    float hold = 3.0f;                   // seconds after the last line ended before it may close
    NotebookClose close = NotebookClose::Input;
    float duck = 0.5f;                   // music and ambience gain factor while open
};
struct NotebookSpec {
    std::vector<NotebookPage> pages;
    Index open = no_index;               // "open": page shown on arrival (after the title card)
};

enum class PropParam : std::uint8_t { X, Y, Z, Yaw, Pitch, Roll, Scale, ScaleX, ScaleY, ScaleZ, Emissive, Visible, Opacity, Count };
enum class LightParam : std::uint8_t { Intensity, R, G, B, Radius, X, Y, Z, Count };
enum class EmitterParam : std::uint8_t { Rate, Size, Opacity, Emissive, SpeedX, SpeedY, Count };
enum class ActorParam : std::uint8_t { X, Y, Z, Yaw, Visible, Speed, Count };  // offsets on top of the schedule position

// ------------------------------------------------------------------ meta / time / sky

struct ChapterMeta {
    std::string id;           // "id"
    StrId title = no_str;     // "title": loc key, e.g. "ch_kapadokya_title"
    StrId place = no_str;     // "place": loc key of the place line
    std::string numeral;      // "numeral": "I", "IV", "P", "F"
    std::string hour_label;   // "hour_label": "06:05"
    StrId lens = no_str;      // "lens": lens id granted on completion (game.json)
    std::string next;         // "next": next chapter id (journal route), "" for none
    std::vector<std::pair<StrId, StrId>> outfit;  // "outfit": {"hat": "cold"} part-set variants for Lale
};

enum class TimeMode : std::uint8_t { Fixed, Arc, Loop };

// "time": {"mode": "arc", "arc": [4.75, 7.25], "start": 5.0, "goal": 6.083, "turn_rate": 0.6,
//          "inertia": 0.35, "astrolabe": true}
struct TimeSpec {
    TimeMode mode = TimeMode::Arc;
    float arc_lo = 0.0f;      // continuous hours; arc_hi may exceed 24 (22.5 .. 25.5)
    float arc_hi = 24.0f;
    float start = 12.0f;      // initial t (within the arc)
    float goal = 12.0f;       // the chapter's hour (lens / finale alignment), continuous like t
    float turn_rate = 0.6f;   // hours per second at full input
    float inertia = 0.35f;    // smoothing time (s) of the turning speed
    bool astrolabe = true;    // false in the prologue
};

// "sun": {"rise": 5.5, "set": 19.5, "peak_elev": 62, "az_rise": -70, "az_set": 70,
//         "night_depth": 30}
// Direction toward the sun: elevation e and azimuth az (degrees, from +Z toward +X):
// d = (cos e sin az, sin e, cos e cos az). Day phase p = (h - rise)/(set - rise):
// e = peak_elev * sin(pi p), az = lerp(az_rise, az_set, p). At night e = -night_depth * sin(pi q)
// with q the night phase, az continues back. Shadows therefore fall along the path and
// slightly toward the camera (negative z) when |az| < 90.
struct BodyPath {
    float rise = 6.0f;
    float set = 18.0f;
    float peak_elev = 60.0f;
    float az_rise = -70.0f;
    float az_set = 70.0f;
    float night_depth = 30.0f;
};

// One mood keyframe: preset plus overrides. "keys": [{"hour": 5.0, "preset": "blue_hour",
// "set": {"fog_density": 0.05, "sun_color": "#ffb070"}}]
struct MoodKey {
    float hour = 0.0f;
    StrId preset = no_str;
    std::vector<std::pair<SkyField, float>> overrides;
};

struct SkySpec {
    BodyPath sun;                       // "sun"
    BodyPath moon;                      // "moon" (rise/set of the moon)
    float moon_phase = 0.5f;            // "moon_phase"
    std::vector<MoodKey> keys;          // "keys" (cyclic over 24 h, monotone cubic per field)
    std::vector<Binding> binds;         // "binds": param = SkyField index; applied after keys
    float gust_rate = 0.25f;            // "gust_rate": gust noise frequency (Hz)
};

// ------------------------------------------------------------------ rail graph

enum class SegKind : std::uint8_t { Walk, Stairs, Ladder, Ride, Hidden };

// "rail": {"nodes": [{"id": "n0", "pos": [x,y,z]}], "segments": [...]}
struct RailNode {
    std::string id;
    Vec3 pos;
    std::vector<Index> segments;        // incident segments (filled at load)
};

// {"id": "s0", "a": "n0", "b": "n1", "via": [[x,y,z], ...], "who": "both"|"player"|"companion",
//  "kind": "walk", "open_if": expr, "speed": 1.0, "priority": 0, "drop": true,
//  "surface": "stone"}
struct RailSegment {
    std::string id;
    bool follow = true;                 // "follow": false = a FOLLOWING Lokum stops at its start;
                                        // a sent Lokum passes (X3 hall)
    Index a = no_index;
    Index b = no_index;
    Polyline path;                      // a.pos, via..., b.pos
    Who who = Who::Both;
    SegKind kind = SegKind::Walk;
    ExprId open_if = no_expr;           // checked on ENTRY only; never strands someone on it
    float speed = 1.0f;                 // walking speed multiplier
    std::int32_t priority = 0;          // junction default preference (higher wins)
    bool drop = true;                   // items may be dropped here (false: they return home)
    StrId surface = no_str;             // footstep sound set
};

// Doors: "portals": [{"id": "door_in", "at": "n5", "to": "door_out", "open_if": expr,
//                     "fade": 0.4, "key": "up", "icon": "door"}]
struct Portal {
    std::string id;
    Index node = no_index;
    Index to = no_index;                // the paired portal
    ExprId open_if = no_expr;
    float fade = 0.4f;                  // seconds out + seconds in
    PromptKey key = PromptKey::Up;
    StrId icon = no_str;
    ListId on_enter = no_list;          // optional actions when used ("do")
};

// Rides: "rides": [{"id": "balloon", "path": ["s_r1", "s_r2"], "who": "both", "vehicle": "balloon",
//   "seat": [0, 0.4, 0], "lokum_seat": [0.3, 0.4, 0], "speed": 1.2, "ease": "in_out_sine",
//   "lale_clip": "ride_stand", "lokum_clip": "ride_sit", "shot": "balloon_shot", "do_end": [...]}]
struct Ride {
    std::string id;
    std::vector<Index> path;            // consecutive ride segments
    Who who = Who::Both;                // who rides (companion-only rides exist: bucket lift)
    Index vehicle = no_index;           // prop moved along the path (may be none)
    Vec3 seat;                          // Lale's offset in the vehicle frame
    Vec3 lokum_seat;
    float speed = 1.0f;                 // m/s along the path
    Ease ease = Ease::InOutSine;        // speed profile over the whole ride
    StrId lale_clip = no_str;
    StrId lokum_clip = no_str;
    Index shot = no_index;              // camera shot during the ride
    ListId on_end = no_list;
};

// ------------------------------------------------------------------ scene content

// "static": [{"asset": "cal_board", "at": [0,0,3], "yaw": 0, "scale": 1, "layer": "close"},
//            {"asset": "tmp_grass", "scatter": [[x,y,z,yaw,scale], ...]}]
struct StaticItem {
    Index asset = no_index;             // into Chapter::assets
    Xform xform;
    std::uint8_t layer = 1;             // Layer enum value
    bool cast_shadows = true;
};

// Pose positions: for a prop with a World anchor ("at": [x,y,z]) xform.pos is the absolute
// position (base pose = at). For rail / entity anchors xform.pos is relative to the resolved
// anchor point (base pose = 0; the anchor's own offset is in Anchor::pos). Rotation and scale
// are absolute in the parent frame. Fields a pose omits are copied from the base pose.
struct PropPose {
    StrId name = no_str;
    Xform xform;
    float emissive = 1.0f;
    bool visible = true;
    float opacity = 1.0f;
};

// "props": [{"id": "door", "asset": "tmp_door", "at": ..., "yaw": 0, "rot": [x,y,z,w]?,
//   "scale": 1 | [x,y,z], "emissive": 1, "visible": true, "shadows": true,
//   "poses": {"open": {"pos": [..], "yaw": 90, "emissive": 0, "visible": true}},
//   "pose": "closed", "binds": [...]}]
struct Prop {
    std::string id;
    Index asset = no_index;             // no_index: invisible pivot (useful as a parent)
    Anchor at;                          // base placement (Entity anchors attach to a parent)
    std::vector<PropPose> poses;        // [0] is always the base pose "base"
    Index initial_pose = 0;
    std::vector<Binding> binds;         // PropParam
    bool cast_shadows = true;
    FlameSpec flame;                    // "flame": a flame prop (lamp, lantern)
    PlaceSpec place;                    // "of_place", "hour_anchor", "lale_shade"
};

// "lights": [{"id": "lamp1", "kind": "point", "at": ..., "dir": [0,-1,0], "color": "#ffc070",
//   "cd": 20, "radius": 8, "cone": [20, 35], "shadows": false, "flicker": 0.1, "binds": [...]}]
struct LightSpec {
    std::string id;
    std::uint8_t kind = 0;              // LightKind value
    Anchor at;
    Vec3 dir = {0.0f, -1.0f, 0.0f};
    Color color;                        // linear
    float cd = 10.0f;
    float radius = 8.0f;
    float cone_inner = 20.0f;
    float cone_outer = 35.0f;
    float source_radius = 0.05f;
    bool shadows = false;
    float flicker = 0.0f;               // 0..1 noise amplitude on intensity
    std::vector<Binding> binds;         // LightParam
    PlaceSpec place;
};

// Actors -----------------------------------------------------------------
enum class Transition : std::uint8_t { Walk, Fade, Snap };

// Which hour a schedule reads: the sky's, or ("clock": "here") the actor's local hour at its
// home spot, after it held hour_light.actor_dwell_s (R6.5; needs of_place).
enum class ScheduleClock : std::uint8_t { Sky, Here };

// "schedule": [{"from": 5.5, "to": 6.2, "if": expr, "at": ..., "yaw": 0, "clip": "sleep",
//               "idle": ["peck", "look"], "transition": "walk", "state": "asleep"}]
struct ScheduleEntry {
    float from = 0.0f;                  // hour window, wrap-aware (hour_between)
    float to = 24.0f;
    ExprId when = no_expr;              // "if": extra condition
    Anchor at;
    float yaw = 0.0f;
    StrId clip = no_str;                // looping clip while there (overrides idle playlist)
    std::vector<StrId> idle;            // idle playlist while there
    Transition transition = Transition::Walk;
    StrId state = no_str;               // name for state(actor, name)
};

enum class ReactionKind : std::uint8_t { LookAt, Scatter, Hide };
// "reactions": [{"kind": "look_at", "radius": 3}, {"kind": "scatter", "radius": 2,
//   "offset": [3, 4, 2], "time": 1.2, "return_after": 6, "clip": "fly", "sound": "pigeon_flap"}]
struct Reaction {
    ReactionKind kind = ReactionKind::LookAt;
    float radius = 3.0f;
    Vec3 offset;
    float time = 1.0f;
    float return_after = 5.0f;
    StrId clip = no_str;
    StrId sound = no_str;
};

// "actors": [{"id": "cat", "rig": "cat", "at": ..., "yaw": 0, "speed": 0.8,
//   "outfit": {...}, "idle": ["sit", "blink"], "schedule": [...], "reactions": [...],
//   "bubble_offset": [0, 0.6, 0], "weight": 0, "binds": [...]}]
struct ActorSpec {
    std::string id;
    StrId rig = no_str;
    Anchor at;                          // default position when no schedule entry is active
    float yaw = 0.0f;
    float speed = 1.0f;                 // walking speed m/s
    std::vector<std::pair<StrId, StrId>> outfit;
    std::vector<StrId> idle;
    std::vector<ScheduleEntry> schedule;  // first matching entry wins
    std::vector<Reaction> reactions;
    Vec3 bubble_offset = {0.0f, 1.0f, 0.0f};
    float weight = 0.0f;                // for weight(zone)
    bool visible = true;
    std::vector<Binding> binds;         // ActorParam
    ScheduleClock clock = ScheduleClock::Sky;  // "clock": "sky" | "here"
    PlaceSpec place;                    // "of_place", "anchor" (people: chest height), "lale_shade"
};

// Items, slots, interactables -----------------------------------------
enum class ItemCarry : std::uint8_t { Hand, Both, Back };

// What consuming an item means (an interactable with keep: false, the take action).
enum class ItemConsume : std::uint8_t { Gone, ReturnHome };

// "items": [{"id": "taper", "asset": "cmn_taper", "icon": "taper", "at": ... | "hidden",
//   "weight": 0.2, "carry": "hand", "flame": {"reach": 0.8}, "consume": "return_home",
//   "home_on_swap": true}]   ("flammable": true is read as "flame": {})
struct ItemSpec {
    std::string id;
    Index asset = no_index;
    StrId icon = no_str;
    bool starts_hidden = false;         // "at": "hidden" -> appears through give / place_item
    Anchor home;                        // where it lies initially and where it returns when lost
    Index home_slot = no_index;         // "at": {"slot": id}
    float weight = 0.0f;
    ItemCarry carry = ItemCarry::Hand;
    FlameSpec flame;                    // a hand flame (taper, pole): burns only in Lale's hand (R1.5)
    ItemConsume consume = ItemConsume::Gone;  // "consume": "return_home" = a spent taper goes back to its bundle, out
    bool home_on_swap = false;          // "home_on_swap": a swapped-out item returns home, not to the new item's spot
};

// "slots": [{"id": "hook1", "at": ..., "accepts": ["puppet_a", "puppet_b"], "item": "puppet_a"?,
//   "radius": 0.8, "icon": "hook", "if": expr, "lock_if": expr, "do_put": [...], "do_take": [...]}]
struct SlotSpec {
    std::string id;
    Anchor at;                          // item is shown at this transform
    float yaw = 0.0f;
    std::vector<Index> accepts;         // empty = any item
    Index initial = no_index;
    float radius = 0.8f;
    StrId icon = no_str;
    ExprId avail_if = no_expr;
    ExprId lock_if = no_expr;           // true: the item can no longer be taken back
    ListId on_put = no_list;
    ListId on_take = no_list;
};

enum class PressMode : std::uint8_t { Press, Hold };

// "interactables": [{"id": "perch", "at": ..., "radius": 1.0, "icon": "hand", "key": "interact",
//   "if": expr, "needs": "corn", "keep": false, "needs_if": "taper.lit", "who": "player",
//   "mode": "press", "hold_time": 0.8, "do": [...], "do_hold": [...], "do_missing": [...],
//   "once": true, "clip": "reach", "hint": true}]
struct InteractableSpec {
    std::string id;
    Anchor at;
    float radius = 1.0f;
    StrId icon = no_str;
    PromptKey key = PromptKey::Interact;
    ExprId avail_if = no_expr;          // prompt shown only when true
    Index needs = no_index;             // item that must be held
    bool keep = true;                   // false: the item is consumed
    ExprId needs_if = no_expr;          // extra condition on the held item (e.g. "taper.lit")
    Who who = Who::Player;              // Companion: Lokum triggers it on arrival (no prompt)
    PressMode mode = PressMode::Press;
    float hold_time = 0.8f;
    ListId on_use = no_list;            // "do"
    ListId on_hold = no_list;           // "do_hold": with mode press, a long hold runs this instead
    ListId on_missing = no_list;        // "do_missing": pressed without the needed item
    bool once = true;
    StrId clip = no_str;                // Lale's clip, default "reach"
};

enum class SpotKind : std::uint8_t { Send, Stay };

// "spots": [{"id": "paw1", "kind": "send", "at": ... (where Lale stands), "goal": ... (where
//   Lokum goes), "radius": 0.8, "if": expr, "icon": "paw"}]
struct SpotSpec {
    std::string id;
    SpotKind kind = SpotKind::Send;
    Anchor at;                          // rail anchor where Lale presses Q
    Anchor goal;                        // rail anchor Lokum walks to (companion-usable segments)
    float radius = 0.8f;
    ExprId avail_if = no_expr;
    StrId icon = no_str;
};

// "zones": [{"id": "plate", "box": [[x0,y0,z0],[x1,y1,z1]], "room": true}]  (axis-aligned box in S)
// A room partitions hour-light (R4.1): light reaches an anchor only in the flame's own room
// (everything outside every room is one room, outdoors). Rooms may not overlap (V12).
struct ZoneSpec {
    std::string id;
    Vec3 lo;
    Vec3 hi;
    bool room = false;
};

// ------------------------------------------------------------------ rules

// Automatic variables (declared by the loader, never in "vars"):
//   lokum.flame        FlameLit: Lokum's candle burns (initial from start.lokum_flame). Writable:
//                      "set lokum.flame 1" = kindle from the sky, "0" = put out (R10 semantics)
//   lokum.flame_hour   Output: his flame's hour, -1 when out
//   lokum.settled      Output: 1 while he is settled (sent and arrived, staying, riding, asleep)
//   lale.matches       Plain, writable: she has her matchbox (initial start.matches; V5)
//   <flame>.lit        FlameLit, writable like lokum.flame, for every flame prop and flame item
//   <flame>.hour       Output: the flame's hour, -1 when out
//   <ride>.progress    Output 0..1 along the ride path; <ride>.active Output 0/1
//   <puzzle>.<field>   Output: evaluator state (see each evaluator; beams: <beam>.<target> hit flags)
// FlameLit and Output variables are written only by the world (Rules::set_output); a set or
// add action on a FlameLit variable is forwarded to the world as kindle-from-sky / snuff.
enum class VarKind : std::uint8_t { Plain, Computed, Integrator, Output, FlameLit };

// What an integrator's rate is per: real seconds (default), or forward sky time in HOURS
// ("per": "sky_forward", R6.7): value += rate * max(0, t - t_previous) while "while" holds.
// Turning the sky back, real seconds and jumps on load / checkpoint never count.
enum class IntegratorPer : std::uint8_t { Seconds, SkyForward };

struct VarSpec {
    std::string name;                   // dotted name
    VarKind kind = VarKind::Plain;
    float initial = 0.0f;
    ExprId expr = no_expr;              // Computed: value; Integrator: rate
    std::int8_t hold = 0;               // Computed: 0 none, +1 keep maximum, -1 keep minimum
    float lo = -float_big;              // Integrator clamp
    float hi = float_big;
    IntegratorPer per = IntegratorPer::Seconds;  // Integrator "per"
    ExprId while_expr = no_expr;        // Integrator "while" (no_expr = always)
};

// "triggers": [{"id": "crow", "when": expr, "do": [...], "rearm": false, "delay": 0, "cosmetic": false}]
struct TriggerSpec {
    std::string id;
    ExprId when = no_expr;
    ListId on_fire = no_list;
    bool rearm = false;                 // fires again after when becomes false then true
    float delay = 0.0f;                 // when must stay true this long (s)
    bool cosmetic = false;              // V2: may read local hours without latching (looks only)
};

// "hints": [{"if": expr, "target": entity_id, "spot": paw_spot, "hour": h | "lens": id}]
// first true entry wins. L1 Lokum looks / cranes at target; L2 the hint walk to target (only
// while following, his pool off: R11.3); L3 within 6 m with the astrolabe raised: the lens
// socket pulses ("lens") or a notch glows on the arc at "hour". spot names the paw mark that
// delivers the hour (the validator's witness, V7). No preview (DIRECTOR_NOTES 1).
struct HintSpec {
    ExprId when = no_expr;
    EntityRef target;
    Index spot = no_index;
    float hour = -1.0f;                 // < 0 = none
    StrId lens = no_str;
};

enum class ActionKind : std::uint8_t {
    // flow
    Wait, WaitUntil, Parallel, Run, Stop,
    // variables
    Set, Add, TweenVar,
    // items
    Give, Take, PlaceItem,
    // puzzles
    SeqPush, SeqReset,
    // props
    Pose, Show, Hide,
    // actors and speech
    ActorGo, ActorPlay, ActorFace, ActorShow, ActorHide, ActorResume, Bubble,
    // companion
    LokumCome, LokumStay, LokumGo, LokumSleep, LokumWake, LokumPlay,
    // player
    LalePlay, LaleFace, LaleGo,
    // presentation
    Sound, Music, Shot, ShotEnd, LockInput, UnlockInput, Fade, Teleport, StartRide,
    Title, Caption, Burst, Checkpoint, Hint, HintClear, Lens, Journal, HourTo, Complete, Credits,
    // hour-light and the notebook (CORE_DELTA 1.6; DIRECTION_V2 3)
    Kindle, Snuff, FlameReach, TimeUnlock, Reset, Notebook,
    Count
};

std::string_view action_name(ActionKind k);  // JSON "do" value, e.g. "tween_var"

// Per-kind field use (the loader fills exactly these; DATA_FORMATS R.2 lists the JSON keys):
//   wait: time | wait_until: value | parallel: list_first/list_count (Chapter::child_lists)
//   run, stop: target=Script | set: var, value | add: var, value, f1=mod (0 = none)
//   tween_var: var, value=to, time, ease | give, take: target=Item
//   place_item: target=Item, at (World/Rail/Entity) or target2=Slot
//   seq_push: target=Puzzle, name=token | seq_reset: target=Puzzle
//   pose: target=Prop, name=pose name, time, ease | show, hide: target=Prop/Light/Emitter
//   actor_go: target=Actor, at, f0=speed (0 = the actor's speed)
//   actor_play: target=Actor, name=clip, loop | actor_face: target=Actor, target2=entity or f0=yaw
//   actor_show, actor_hide: target=Actor, time | actor_resume: target=Actor
//   bubble: target=Actor/Player/Companion, list_first/list_count (Chapter::str_pool icons), time
//   lokum_stay: has_at, at | lokum_go: at | lokum_play, lale_play: name=clip
//   lale_face: target2=entity or f0=dir (+1/-1) | lale_go: at
//   sound: name=sound id, has_at/at, f0=gain, f1=pitch | music: name=state
//   shot: target=Shot, time=blend (< 0: the shot's blend) | shot_end: time=blend
//   fade: f0=to (0 clear..1 covered), time, color | teleport: at, who (Player/Companion/Both)
//   ride: target=Ride | caption: name=loc key, time | burst: target=Emitter, f0=count
//   checkpoint: name=id | hint: target=entity | lens: name=lens id
//   journal: mode 0 sketch (name=sketch id), 1 postcard, 2 open (name=page)
//   hour_to: f0=to (continuous hours), time, ease
//   kindle: target=flame (lokum / flame prop / flame item), mode=KindleFrom (Sky, Lens: name=lens,
//           Flame: target2=source flame, Hour: f0=hour). Obeys fixed / catch_if like a meet.
//   snuff: target=flame (also a fixed flame: scripts may, R1.5)
//   flame_reach: target=flame, f0=to (m), time, ease (F shutters close: to 0)
//   time_unlock: mode=TimeMode (Arc: f0, f1 = new arc; Loop) - F2
//   reset: var (Plain or Integrator, never a latch: V1), value (expr; no_expr = the initial value)
//   notebook: target=Page (blocks until the page closed unless async)
// async is only meaningful for timed actions.
struct Action {
    ActionKind kind = ActionKind::Wait;
    std::uint32_t line = 0;             // source position for runtime diagnostics
    std::uint32_t col = 0;
    VarId var = no_var;
    ExprId value = no_expr;             // set/add value, tween target, wait_until condition
    EntityRef target;                   // main object (prop, actor, item, slot, puzzle, emitter, shot, ride, script ...)
    EntityRef target2;                  // face target, place destination
    Anchor at;                          // positions (teleport, actor_go, lale_go, sound, burst, lokum_go)
    StrId name = no_str;                // pose / clip / token / music state / loc key / lens / checkpoint / icon
    std::int32_t list_first = 0;        // Parallel: range in Chapter::child_lists; Bubble: range in Chapter::str_pool
    std::int32_t list_count = 0;
    float time = 0.0f;                  // duration (s) or hold time
    float f0 = 1.0f;                    // gain / speed / count / fade target / letterbox
    float f1 = 1.0f;                    // pitch / second parameter
    Ease ease = Ease::InOutSine;
    Who who = Who::Player;
    bool async = false;                 // true: do not block the list on a timed action
    bool loop = false;                  // clips
    bool has_at = false;                // at is given (optional for sound / lokum_stay)
    std::uint8_t mode = 0;              // journal: 0 sketch, 1 postcard, 2 open; kindle: KindleFrom; time_unlock: TimeMode
    Color color = {0.0f, 0.0f, 0.0f, 1.0f};  // fade colour (linear)
};

struct ActionList {
    std::int32_t first = 0;             // range in Chapter::actions
    std::int32_t count = 0;
};

// ------------------------------------------------------------------ puzzles

enum class PuzzleKind : std::uint8_t { Shadow, Beam, Sequence, Gears };

// Shadow: "gnomon" anchor (tip), "plane": {"point": [..], "normal": [..]}, "target": [..],
// "tolerance": 0.25, "light": "sun"|"moon"|light_id.
// Outputs: <id>.x .y .z (shadow tip), <id>.dist (to target), <id>.on (1 within tolerance and lit).
struct ShadowSpec {
    Anchor gnomon;
    Vec3 plane_point;
    Vec3 plane_normal = {0.0f, 1.0f, 0.0f};
    Vec3 target;
    float tolerance = 0.25f;
    EntityRef light;                    // None = sun, Light = local point light; moon via name
    bool use_moon = false;
};

// Beam: 2D ray in the plane z = "plane_z" ("plane": "xy", default; coordinates are (x, y)) or
// in the horizontal plane y = "plane_y" ("plane": "xz"; coordinates are (x, z); XII's sweep).
enum class BeamPlane : std::uint8_t { Upright, Ground };  // "xy" (upright, z = plane_z) | "xz" (horizontal, y = plane_y)
struct BeamSource {
    Vec2 pos;
    bool from_sun = false;              // "dir": "sun" -> direction of sunlight projected on x/y
    float dir_deg = 0.0f;               // fixed direction otherwise (0 = +x, 90 = +y)
    VarId dir_var = no_var;             // "dir_var": adds var * step_deg (aimable lenses)
    float step_deg = 0.0f;
    float accept_lo = -180.0f;          // "accept": [lo, hi] direction window (slit), degrees
    float accept_hi = 180.0f;
    ExprId when = no_expr;              // "if"
};
struct BeamMirror {
    std::string id;
    Vec2 pos;
    float length = 0.8f;
    float angle0 = 0.0f;                // mirror line angle at step 0 (degrees)
    float step_deg = 22.5f;
    std::int32_t steps = 8;
    VarId var = no_var;                 // "var": step index variable (wraps mod steps)
    bool two_sided = true;
};
struct BeamBlocker {
    Vec2 a;
    Vec2 b;
    ExprId when = no_expr;              // blocks while true (absent = always)
};
struct BeamTarget {
    std::string id;
    Vec2 pos;
    float radius = 0.25f;
};
// "hour": {"from": flame_prop, "half_width": 0.5, "spread": 0.035}: the beam carries that flame's
// hour while it burns (R9.1); its band is a source of the hour field (pool id 900 + puzzle
// index); "color": "band" tints the drawn beam by the band.
struct BeamHour {
    bool present = false;
    Index from_prop = no_index;         // a flame prop
    float half_width = 0.5f;
    float spread = 0.0f;
};
// Outputs: <id>.<target> (1 when hit), <id>.<mirror> (1 when lit), <id>.bounces, <id>.lit.
struct BeamSpec {
    BeamPlane plane = BeamPlane::Upright;
    float plane_z = 0.0f;               // Upright: plane position
    float plane_y = 0.0f;               // Ground: plane height
    BeamHour hour;
    bool color_band = false;            // "color": "band"
    BeamSource source;
    std::vector<BeamMirror> mirrors;
    std::vector<BeamBlocker> blockers;
    std::vector<BeamTarget> targets;
    std::int32_t max_bounces = 8;
    float max_length = 60.0f;
    Color color;
    float width = 0.12f;
    float intensity = 12.0f;
};

// Sequence: "tokens": ["sun", "moon", "key"], "reset_on_wrong": true.
// Tokens are pushed by the seq_push action. Outputs: <id>.progress, <id>.done, <id>.errors.
struct SequenceSpec {
    std::vector<StrId> tokens;
    bool reset_on_wrong = true;
};

// Gears: pegs are slots; gear items have tooth counts.
// "pegs": [{"id": "drive", "pos": [x,y], "teeth": 12} (fixed gear) | {"id": "pa", "slot": "peg_a",
// "pos": [x,y]}], "gears": {"gear_small": 8, "gear_big": 16}, "module": 0.05 (radius = teeth *
// module / 2), "drive": peg id, "output": peg id, "speed": expr (drive turns per second),
// "tolerance": 0.04, "plane_z": 0.
// Outputs: <id>.connected, <id>.ratio, <id>.speed, <id>.<peg>.angle (degrees, for binds),
// <id>.<peg>.teeth (mounted tooth count, 0 = empty).
struct GearPeg {
    Index slot = no_index;              // slot index (drive/output pegs may be fixed gears without a slot)
    std::string id;
    Vec2 pos;
    std::int32_t fixed_teeth = 0;       // > 0: a permanently mounted gear
};
struct GearsSpec {
    std::vector<GearPeg> pegs;
    std::vector<std::pair<Index, std::int32_t>> gear_teeth;  // item -> teeth
    float module = 0.05f;
    std::int32_t drive = 0;             // index into pegs
    std::int32_t output = 0;
    ExprId speed = no_expr;
    float tolerance = 0.04f;
    float plane_z = 0.0f;
};

struct PuzzleSpec {
    std::string id;
    PuzzleKind kind = PuzzleKind::Shadow;
    ShadowSpec shadow;
    BeamSpec beam;
    SequenceSpec sequence;
    GearsSpec gears;
};

// ------------------------------------------------------------------ camera, audio, particles

// Every field optional in zones/shots ("set" mask). Defaults: TECH_SPEC 8.
struct CameraParams {
    float distance = 16.0f;             // from the play plane (z of the followed point) to the camera
    float height = 2.6f;                // camera y above the followed rail point
    float look_height = 1.6f;           // look-at y above the followed rail point
    float fov = 24.7f;
    float lookahead = 1.2f;             // metres ahead in the walking direction
    float smooth = 0.6f;                // follow smoothing time (s)
    float offset_x = 0.0f;
    float aperture = 5.6f;              // a film camera, not a miniature (DIRECTION_V2 4.5)
    float sensor = 36.0f;               // mm
    float focus_offset = 0.0f;          // added to the focus distance
    float letterbox = 0.0f;
    float x_lo = -float_big;            // clamp of the camera x (chapter ends)
    float x_hi = float_big;
};
enum class CamField : std::uint8_t { Distance, Height, LookHeight, Fov, Lookahead, Smooth, OffsetX, Aperture, Sensor, FocusOffset, Letterbox, XLo, XHi, Count };

struct CameraZone {                     // "zones": [{"box": [[..],[..]] | "zone": id, "set": {...}, "blend": 1.0, "priority": 0}]
    Vec3 lo;
    Vec3 hi;
    CameraParams params;
    std::uint32_t set_mask = 0;         // bit per CamField
    float blend = 1.0f;
    std::int32_t priority = 0;
};

struct ShotSpec {                       // "shots": [{"id": .., "pos": [..], "look": [..] | entity, "fov": .., ...}]
    std::string id;
    Vec3 pos;
    Anchor look;
    EntityRef follow;                   // optional: shot keeps its offset relative to this entity
    float fov = 24.7f;
    float aperture = 2.8f;
    float focus = 0.0f;                 // 0 = distance to look point
    float letterbox = 0.0f;
    float blend = 1.0f;                 // seconds to blend in / out
};

struct CameraSpec {
    CameraParams defaults;
    std::vector<CameraZone> zones;
    std::vector<ShotSpec> shots;
};

struct MusicState {                     // "music": {"default": "theme", "states": {"theme": {"sound": .., "gap": [20, 60], "gain": 1}}}
    StrId name = no_str;
    StrId sound = no_str;               // no_str = silence
    float gap_lo = 20.0f;               // seconds of silence between plays
    float gap_hi = 60.0f;
    float gain = 1.0f;
    float fade = 2.0f;
};
struct AmbienceLayer {                  // "ambience": [{"sound": .., "gain": 1, "binds": gain curve, "zone": id?, "if": expr, "smooth": 2}]
    StrId sound = no_str;
    float gain = 1.0f;
    std::vector<Binding> binds;         // param 0 = gain
    Index zone = no_index;              // only inside this zone (smoothed)
    ExprId when = no_expr;
    float smooth = 2.0f;
};
struct SoundEmitter {                   // "emitters": [{"id": .., "sound": .., "at": .., "radius": 12, "gain": 1, "if": expr, "binds": ...}]
    std::string id;
    StrId sound = no_str;
    Anchor at;
    float radius = 12.0f;
    float gain = 1.0f;
    float pitch = 1.0f;
    ExprId when = no_expr;
    std::vector<Binding> binds;         // param 0 = gain, 1 = pitch
    PlaceSpec place;
};
struct AudioSpec {
    StrId music_default = no_str;
    std::vector<MusicState> music;
    std::vector<AmbienceLayer> ambience;
    std::vector<SoundEmitter> emitters;
};

// "particles": [{"id": "dust", "kind": "dust", "at": anchor (box centre), "box": [sx, sy, sz]
//   (full size, m), "rate": 20, "life": 4, "particle_size": 0.02, "color": "#fff0d0",
//   "emissive": 0, "velocity": [0,0.1,0], "wind": 1, "if": expr, "binds": [...]}]
struct EmitterSpec {
    std::string id;
    StrId kind = no_str;
    Anchor at;                          // box centre
    Vec3 half_extent = {1.0f, 1.0f, 1.0f};
    float rate = 10.0f;
    float lifetime = 3.0f;
    float size = 0.02f;
    Color color;
    float emissive = 0.0f;
    Vec3 velocity;
    float wind = 1.0f;
    ExprId when = no_expr;
    std::vector<Binding> binds;         // EmitterParam
    PlaceSpec place;
};

// "postcard": {"shot": id, "hour": 6.08, "caption": loc key}
struct PostcardSpec {
    Index shot = no_index;
    float hour = 12.0f;
    StrId caption = no_str;
};

enum class CompanionStart : std::uint8_t { Follow, Asleep, Absent };

// "start": {"at": anchor, "facing": 1, "lokum": "follow"|"asleep"|"absent", "lokum_at": anchor,
//           "holding": item?, "lokum_flame": false | true | {"from": "sky"} | {"from": {"lens": id}} | {"hour": h}}
struct StartSpec {
    Anchor at;
    float facing = 1.0f;                // +1 right, -1 left
    CompanionStart lokum = CompanionStart::Follow;
    Anchor lokum_at;
    Index holding = no_index;
    bool has_lokum_at = false;
    FlameInit lokum_flame;              // default out (R11.1: each chapter says)
    bool matches = true;                // "matches": Lale has her matchbox (automatic var lale.matches,
                                        // Plain, writable: P1 sets it when she pockets the box; V5)
};

// ------------------------------------------------------------------ the chapter

struct Chapter {
    ChapterMeta meta;
    TimeSpec time;
    SkySpec sky;
    StartSpec start;

    std::vector<std::string> strings;   // interned (StrId)
    std::vector<std::string> assets;    // asset ids referenced by this chapter (Index)

    std::vector<RailNode> nodes;
    std::vector<RailSegment> segments;
    std::vector<Portal> portals;
    std::vector<Ride> rides;

    std::vector<StaticItem> statics;
    std::vector<Prop> props;
    std::vector<LightSpec> lights;
    std::vector<ActorSpec> actors;
    std::vector<ItemSpec> items;
    std::vector<SlotSpec> slots;
    std::vector<InteractableSpec> interactables;
    std::vector<SpotSpec> spots;
    std::vector<ZoneSpec> zones;
    std::vector<Index> rooms;           // zone indices with room: true; room number = position + 1

    std::vector<VarSpec> vars;          // VarId; evaluation order of computed vars is topological
    std::vector<VarId> computed_order;
    std::vector<TriggerSpec> triggers;
    std::vector<std::string> script_names;  // Script entity index -> ListId via scripts
    std::vector<ListId> scripts;
    std::vector<HintSpec> hints;
    std::vector<PuzzleSpec> puzzles;

    std::vector<Program> exprs;         // ExprId
    std::vector<Action> actions;
    std::vector<ActionList> lists;      // ListId
    std::vector<ListId> child_lists;    // Parallel children
    std::vector<StrId> str_pool;        // Bubble icon lists

    CameraSpec camera;
    AudioSpec audio;
    std::vector<EmitterSpec> emitters;
    std::vector<FlameRef> flames;       // [0] = lokum, then flame props, then flame items
    std::vector<PlaceRef> places;       // the hour field's anchors (of_place objects)
    std::vector<HourVoiceExtra> hour_voices;  // "hour_light": {"voices": [...]}
    NotebookSpec notebook;              // "notebook"
    PostcardSpec postcard;
    std::string solution;               // "solution": path of the st_sim script

    // id -> entity (one namespace for all ids). Sorted by name for binary search.
    std::vector<std::pair<std::string, EntityRef>> ids;
    // variable name (dotted) -> VarId, sorted by name for binary search.
    std::vector<std::pair<std::string, VarId>> var_index;
    // Data the static validator / tools report (not needed at runtime).
    std::vector<StrId> loc_keys;        // every loc key referenced (meta, captions, postcard)
    std::vector<StrId> sound_ids;       // every sound id referenced
};

// Lookup helpers (binary search over Chapter::ids / strings).
EntityRef find_entity(const Chapter& c, std::string_view id);
StrId find_string(const Chapter& c, std::string_view s);
std::string_view str_of(const Chapter& c, StrId id);
std::string_view entity_id(const Chapter& c, EntityRef r);  // "" if none
VarId find_var(const Chapter& c, std::string_view name);    // no_var if none
std::string_view var_name(const Chapter& c, VarId v);       // "" if none
// Whether name is a state the entity can be in, for state(entity, name) (st_expr.h).
bool is_state_name(const Chapter& c, EntityRef e, std::string_view name);
// Index of a prop's pose by name (no_index if none).
Index find_pose(const Chapter& c, Index prop, StrId name);
// Index into Chapter::flames of a flame entity (lokum, a flame prop, a flame item); -1 if the
// entity has no flame.
std::int32_t find_flame(const Chapter& c, EntityRef e);
// Index into Chapter::places of an of_place entity; -1 if it is not of the place.
std::int32_t find_place(const Chapter& c, PlaceKind kind, Index index);
// Pool id of a flame (FlameRef order): lokum 1, prop 100 + prop index, item 2.
std::uint32_t flame_pool_id(const FlameRef& f);

class Catalog;

// Compiles an expression against a loaded chapter (Game::eval, solution scripts, tools).
// Names that need interning (state names) must already exist in the chapter's string table;
// lens ids are checked against the catalog when given.
bool compile_chapter_expr(const Chapter& c, const Catalog* catalog, std::string_view source, Program& out,
                          CompileError& err);
// Evaluates a compiled chapter expression (no_expr -> fallback).
float eval_chapter_expr(const Chapter& c, ExprId e, const EvalContext& ctx, float fallback);

// Loading ------------------------------------------------------------------
struct LoadResult {
    bool ok = false;
    std::vector<std::string> errors;    // "file:line:col: message"
    std::vector<std::string> warnings;
};

// Parses chapters/<id>.json text into out (resolving and validating everything that can be
// checked locally: ids, references, expressions, types, ranges). Deeper checks (reachability,
// item obtainability, softlocks) are in st_validate.h.
LoadResult load_chapter_json(std::string_view file_name, std::string_view text, const Catalog& catalog, Chapter& out);

}  // namespace st
