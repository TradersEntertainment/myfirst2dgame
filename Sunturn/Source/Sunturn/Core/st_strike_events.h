// st_strike_events.h - the plain events the strike emits (the seam between st_strike and st_feedback).
// Owner: feel lab phase B, core engineer 1 (st_strike). st_feedback consumes exactly these structs and
// never changes them; nothing else is in this file. Design: docs/design/ACTION.md A2, A3, A6, A10.3,
// 6.1 (rumble), 6.2 (hit-stop), R1.4 / R10 of docs/design/MECHANIC.md.
//
// Contract:
// - One StrikeEvent per thing that happened, emitted on the step it happened (input beats animation:
//   a meeting resolves on the contact step, a plant on its resolve step). Events of one step are in
//   the order they happened; StrikeEvents has a fixed capacity and counts what did not fit.
// - Plain data: no behaviour, no allocation, no globals. Positions are scene metres (+X right, +Y up)
//   in the play plane.
// - strength is 0..1, the strike's own grade of the event (feel.json strike.*_strength); st_feedback
//   scales its patterns by it. It is never read by a rule (A7.12, K7).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "st_math.h"

namespace st {

// What happened.
enum class StrikeEventKind : std::uint8_t {
    Contact,       // a sweep met a target (A2.4, A2.5): see StrikeContact for what it was
    PlantLatch,    // a plant found plantable iron and holds it (A3.2)
    PlantResolve,  // a plant resolved: she springs off the iron (A3.3); perfect says the grade (A3.5)
    Refuse,        // a meeting refused by the lamp (A6 last row: catch_if / light_by), a dry "no"
    Cap,           // the pole's hood closed (2.2 tap); the pole's flame is out
    PutOut,        // the cap held put out a lamp (2.2, R10): the lamp's flame is out
    Kindle,        // a flame took an hour and was kindled on this step (R1.4 as changed, A6.1)
    CheckSwing,    // a living thing in the arc / capsule: she gathers the pole, no contact (A10.3)
    Whiff,         // a sweep that met nothing: cloth and air only, no rumble, no hit-stop (A2.7)
    Hitch,         // an air sweep connected with a fixture: the hitch lift (A2.6, 2.5)
    // pass M, the vault (A4; a move, not a contact: none of these is a link, A4.3)
    VaultPlant,    // running, down + X on the ground: the pole's tip goes down ahead (6.1 vault plant, 6.2: 4)
    VaultTick,     // the pole's vertical (pivot step 12): the tick and the wood creak (A4.2)
    VaultRelease,  // she leaves the ground (step 32); perfect: the held jump came within +- 5 of the vertical
    VaultPlainJump,  // A4.5: a living thing near the vault's path: a plain jump instead
};

// What was struck (or would have been).
enum class StrikeTargetKind : std::uint8_t {
    None,
    Karalti,       // A11 (phase D answers it; phase B only chooses it, A2.2)
    Port,          // a lamp's flame port (A9.1)
    Bell,          // A9.1
    Iron,          // bars, crowns, brackets, bollards, sign irons (A9.1)
    Sign,          // a swinging sign (iron that swings; ACTION 2.6 / brief zone 2)
    Pole,          // her own pole (Cap, Kindle of the pole)
    Living,        // a living thing (CheckSwing only)
};

// The class of a contact: which feedback pattern and hit-stop row it is (ACTION 6.1, 6.2).
enum class StrikeContact : std::uint8_t {
    None,
    FlameGives,            // lit pole meets an unlit or older lit lamp: the pole gives (6.1 "flame gives")
    PoleTakesCopy,         // capped pole meets a lit lamp: a deliberate copy ("weight then click")
    PoleTakesFromYounger,  // lit pole meets a younger lit lamp: the lamp gives ("edge then swell")
    DryTock,               // unlit meets unlit: nothing passes
    Refused,               // the lamp refuses the hour (the "no" shape)
    Iron,                  // a sweep on iron: it rings
    Bell,                  // a sweep on a bell: it sings
    Sign,                  // a sweep on a swinging sign: iron that swings away
    KaraltiLift,           // right hour over a karaltı's head (A11.6; phase D)
    KaraltiWrongHour,      // wrong hour: the pole passes as through smoke (A11.8; phase D)
    PlantOrdinary,         // PlantResolve, ordinary grade
    PlantPerfect,          // PlantResolve, perfect grade
};

struct StrikeEvent {
    StrikeEventKind kind = StrikeEventKind::Whiff;
    StrikeTargetKind target = StrikeTargetKind::None;
    StrikeContact contact = StrikeContact::None;
    std::uint32_t step = 0;        // the world step it happened on (BodyMotion::step)
    Vec2 at;                       // where: the strike point, the plant tip, the pole tip, the living thing
    float strength = 0.0f;         // 0..1 (see the header comment)
    std::int32_t point = -1;       // index of the strike point (StrikeWorld::points), -1 none
    bool perfect = false;          // PlantResolve: the perfect grade (A3.5)
    bool airborne = false;         // she was in the air when it happened
    std::int32_t hour_min = -1;    // Kindle / Contact on a port: the hour that passed, minutes 0..1439; -1 none
};

constexpr std::int32_t strike_max_events = 8;

// The events of one step, in order. Fixed capacity; extra events are counted in dropped.
struct StrikeEvents {
    std::array<StrikeEvent, strike_max_events> items = {};
    std::int32_t count = 0;
    std::int32_t dropped = 0;
    void clear() { count = 0; dropped = 0; }
    void push(const StrikeEvent& e) {
        if (count < strike_max_events) {
            items[static_cast<std::size_t>(count)] = e;
            ++count;
        } else {
            ++dropped;
        }
    }
};

}  // namespace st
