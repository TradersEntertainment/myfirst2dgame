// st_items.h - item and slot runtime. Owner: M3.
// Invariants (the validator and soak rely on them):
//  - Lale holds at most one item. Picking up while holding swaps: the held item is put where
//    the picked one was (or goes home with home_on_swap).
//  - An item is never lost: dropping on a segment with drop:false, a ride, a companion-only
//    segment, or anywhere not reachable by the player returns it to its home anchor/slot.
//  - Consumed items are gone for good ("used") unless consume is return_home (a spent taper
//    goes back to its bundle, out: K8). Only interactables with keep:false and the take action
//    consume.
//  - A hand flame burns only in Lale's hand: whenever an item leaves the hand its flame goes out
//    (R1.5).
#pragma once

#include <cstdint>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

enum class ItemWhere : std::uint8_t { Hidden, World, Held, Slot, Used };

struct ItemState {
    ItemWhere where = ItemWhere::World;
    Vec3 pos;                        // World: resting position (also the drawn position)
    float yaw = 0.0f;
    Index slot = no_index;           // Slot
    Xform world;                     // drawn transform (resolved each step)
};

struct SlotState {
    Index item = no_index;
    Vec3 pos;                        // resolved anchor
};

}  // namespace st
