// st_companion.h - Lokum: follows on the rail with his own slow gait, rides in Lale's pack when
// left behind, can be sent from a spot along companion-only segments, can stay, carries the
// flame that is the hearth of the mechanic (MECHANIC 5), and his attention is the hint system.
// Owner: M3. The behaviour runs in st_world.cpp (it needs the rules and the hour field); his
// candle's state is World::flames[0] (Chapter::flames[0] is always Lokum).
//
// Behaviour summary (tunable constants in CompanionTuning):
//  Follow : walks the rail toward Lale's nearest companion-usable rail point keeping follow_gap
//           behind along the path; walk 1.1 m/s, trot 1.6 m/s when more than trot_distance
//           behind. A segment with follow:false is not entered: he waits at its start (X3).
//  Pack   : more than pack_distance behind along the rail, or no companion path to Lale at all
//           (a ladder, a ride without him) -> he pops into the pack (drawn on Lale's back). He
//           hops off after Lale stands still for hop_off_delay where he can walk.
//  Sent   : Q within a send spot's radius -> he walks (slow, 0.6 m/s: "the pool arrives where he
//           arrives") to spot.goal over companion-usable segments, follow:false segments
//           included; companion interactables within their radius trigger on arrival; he then
//           waits there (AtGoal, settled) until Q (come).
//  Stay   : Q within a stay spot -> he walks to the goal and sits (settled; weight counts).
//  Asleep : chapter start option; lokum_wake action. Settled (his flame stands up, R3.1).
//  Hints  : R11.3 - he looks at the hint target; after crane_after s without progress near it
//           he cranes; after hint_walk_after s, only while following, the hint walk: he plods to
//           stand beside the target with his flame dipped to a bead (pool 0, R3.3), stays
//           hint_stay s and walks back. A hint walk in progress is cancelled by Q, progress,
//           a load or a checkpoint (K2).
//  Settled (R3.1): AtGoal, Stay (arrived), Ride, Asleep. Reach 1.2 <-> 3.0 m (R3.2).
#pragma once

#include <cstdint>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

enum class CompanionMode : std::uint8_t { Follow, Pack, Sent, AtGoal, Stay, Asleep, Ride, Scripted, HintWalk, Absent };

struct CompanionTuning {
    float walk_speed = 1.1f;        // following
    float trot_speed = 1.6f;        // following, far behind
    float slow_speed = 0.6f;        // sent, staying, hint walk (MECHANIC 5: "slow, about 0.6 m/s")
    float follow_gap = 1.2f;
    float trot_distance = 3.0f;
    float pack_distance = 9.0f;
    float hop_off_delay = 1.0f;
    float crane_after = 20.0f;      // R11.3
    float hint_walk_after = 45.0f;  // R11.3
    float hint_stay = 5.0f;         // R11.3
    float hint_near = 8.0f;         // "near the target": Lale within this distance for the timers
    float hint_stop_distance = 1.0f;
    float l3_radius = 6.0f;         // L3: astrolabe raised within this distance of the target
};

struct CompanionState {
    CompanionMode mode = CompanionMode::Follow;
    RailPos pos;
    float dir_along = 1.0f;
    float facing = 1.0f;
    float speed = 0.0f;
    float mode_time = 0.0f;
    std::vector<Index> path;        // segments to traverse (Sent / Stay / HintWalk / scripted go)
    RailPos goal;
    bool arrived = false;           // Sent / Stay / scripted go reached the goal
    Index spot = no_index;
    bool settled = false;           // R3.1 (written in step 5)
    float still_time = 0.0f;        // Pack: Lale standing still
    float replan = 0.0f;            // Follow: seconds until the path to Lale is recomputed
    // hints (R11.3)
    float no_progress_time = 0.0f;
    std::uint32_t last_progress_serial = 0;
    bool hint_walked = false;       // L3 becomes available after a hint walk
    float hint_left = 0.0f;         // HintWalk: seconds left at the target
    bool hint_returning = false;
    float crane_time = 0.0f;        // seconds until the next crane
    EntityRef hint_target;
    Vec3 look_target;
    bool has_look_target = false;
    // scripted (lokum_go / lokum_come)
    std::uint32_t go_task = 0;
    bool come_task = false;
    std::uint32_t play_task = 0;
    Vec3 world_pos;
    Vec3 prev_world;
    std::int32_t interact_arrival = 0;  // arrivals counted for companion interactables
};

}  // namespace st
