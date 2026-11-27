// st_types.h - small shared vocabulary types used across modules. Owner: ARCH.
#pragma once

#include <cstdint>

namespace st {

// Index into one of the chapter's tables (nodes, props, ...). -1 = none.
using Index = std::int32_t;
constexpr Index no_index = -1;

// Index into Chapter::strings (interned names: poses, clips, icons, loc keys, sound ids...).
using StrId = std::int32_t;
constexpr StrId no_str = -1;

// Compiled expression id (index into Chapter::exprs). -1 = none (treated as "true" where an
// expression is an availability condition, and as 0 where it is a value).
using ExprId = std::int32_t;
constexpr ExprId no_expr = -1;

// Action list id (index into Chapter::lists). -1 = none.
using ListId = std::int32_t;
constexpr ListId no_list = -1;

// Variable id (index into the variable table built at load). -1 = none.
using VarId = std::int32_t;
constexpr VarId no_var = -1;

// Every named thing in a chapter has a kind; all ids share ONE namespace per chapter
// (the validator rejects the same id used for two things), so a bare identifier in an
// expression or action resolves unambiguously.
enum class EntityKind : std::uint8_t {
    None,
    Player,       // "lale"
    Companion,    // "lokum"
    Node,
    Segment,
    Portal,
    Ride,
    Zone,
    Spot,         // companion send / stay spot
    Prop,
    Light,
    Actor,
    Item,
    Slot,
    Interactable,
    Trigger,
    Script,       // named action list
    Puzzle,
    Emitter,
    Shot,
    Var,          // plain / computed / integrator variable
    Page,         // notebook page ("notebook": {"pages": [...]}), target of the notebook action
    Count
};

struct EntityRef {
    EntityKind kind = EntityKind::None;
    Index index = no_index;
};

inline bool operator==(EntityRef a, EntityRef b) { return a.kind == b.kind && a.index == b.index; }
inline bool operator!=(EntityRef a, EntityRef b) { return !(a == b); }
inline bool is_none(EntityRef r) { return r.kind == EntityKind::None; }

// Who may use / is meant by something. Bit mask.
enum class Who : std::uint8_t { Nobody = 0, Player = 1, Companion = 2, Both = 3 };
inline bool allows(Who mask, Who who) {
    return (static_cast<std::uint8_t>(mask) & static_cast<std::uint8_t>(who)) != 0;
}

// Which key a prompt asks for (interact E/X, up W, down S, companion Q/Y).
enum class PromptKey : std::uint8_t { Interact, Up, Down, Companion };

// A position on the rail graph: segment index and arc length s (metres from the segment's
// start node a toward b).
struct RailPos {
    Index segment = no_index;
    float s = 0.0f;
};

}  // namespace st
