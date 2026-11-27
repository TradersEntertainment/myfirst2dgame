// st_items.h - item and slot runtime. Owner: M3.
// Invariants (the validator and soak rely on them):
//  - Lale holds at most one item. Picking up while holding swaps: the held item is put where
//    the picked one was (or dropped at her feet).
//  - An item is never lost: dropping on a segment with drop:false, a ride, a companion-only
//    segment, or anywhere not reachable by the player returns it to its home anchor/slot.
//  - Consumed items are gone for good ("used"); only interactables with keep:false and the
//    take action consume.
#pragma once

#include <cstdint>
#include <vector>

#include "st_math.h"
#include "st_types.h"

namespace st {

enum class ItemWhere : std::uint8_t { Hidden, World, Held, Slot, Used };

struct ItemState {
    ItemWhere where = ItemWhere::World;
    Vec3 pos;                        // World: resting position
    RailPos rail;                    // World: rail position it lies at (for reachability)
    float yaw = 0.0f;
    Index slot = no_index;           // Slot
};

struct SlotState {
    Index item = no_index;
};

}  // namespace st
