// st_chapter_load.cpp - Owner: M1. STUB (ARCH): lookup helpers and the action name table are
// final; load_chapter_json is a placeholder that reports "not implemented".
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

#include "st_catalog.h"
#include "st_chapter.h"

namespace st {

namespace {
constexpr std::string_view action_names[] = {
    "wait", "wait_until", "parallel", "run", "stop",
    "set", "add", "tween_var",
    "give", "take", "place_item",
    "seq_push", "seq_reset",
    "pose", "show", "hide",
    "actor_go", "actor_play", "actor_face", "actor_show", "actor_hide", "actor_resume", "bubble",
    "lokum_come", "lokum_stay", "lokum_go", "lokum_sleep", "lokum_wake", "lokum_play",
    "lale_play", "lale_face", "lale_go",
    "sound", "music", "shot", "shot_end", "lock_input", "unlock_input", "fade", "teleport", "ride",
    "title", "caption", "burst", "checkpoint", "hint", "hint_clear", "lens", "journal", "hour_to", "complete", "credits",
    "kindle", "snuff", "flame_reach", "time_unlock", "reset", "notebook"};
static_assert(sizeof(action_names) / sizeof(action_names[0]) == static_cast<std::size_t>(ActionKind::Count),
              "action name table must match ActionKind");
}  // namespace

std::string_view action_name(ActionKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < static_cast<std::size_t>(ActionKind::Count) ? action_names[i] : std::string_view("?");
}

EntityRef find_entity(const Chapter& c, std::string_view id) {
    const auto it = std::lower_bound(c.ids.begin(), c.ids.end(), id,
                                     [](const std::pair<std::string, EntityRef>& e, std::string_view k) {
                                         return std::string_view(e.first) < k;
                                     });
    if (it != c.ids.end() && it->first == id) return it->second;
    return EntityRef{};
}

StrId find_string(const Chapter& c, std::string_view s) {
    for (std::size_t i = 0; i < c.strings.size(); ++i) {
        if (c.strings[i] == s) return static_cast<StrId>(i);
    }
    return no_str;
}

std::string_view str_of(const Chapter& c, StrId id) {
    if (id < 0 || static_cast<std::size_t>(id) >= c.strings.size()) return std::string_view();
    return c.strings[static_cast<std::size_t>(id)];
}

std::string_view entity_id(const Chapter& c, EntityRef r) {
    for (const auto& e : c.ids) {
        if (e.second == r) return e.first;
    }
    return std::string_view();
}

std::int32_t find_flame(const Chapter& c, EntityRef e) {
    for (std::size_t i = 0; i < c.flames.size(); ++i) {
        const FlameRef& f = c.flames[i];
        const bool match = (f.owner == FlameOwner::Lokum && e.kind == EntityKind::Companion) ||
                           (f.owner == FlameOwner::Prop && e.kind == EntityKind::Prop && f.index == e.index) ||
                           (f.owner == FlameOwner::Item && e.kind == EntityKind::Item && f.index == e.index);
        if (match) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::int32_t find_place(const Chapter& c, PlaceKind kind, Index index) {
    for (std::size_t i = 0; i < c.places.size(); ++i) {
        if (c.places[i].kind == kind && c.places[i].index == index) return static_cast<std::int32_t>(i);
    }
    return -1;
}

std::uint32_t flame_pool_id(const FlameRef& f) {
    switch (f.owner) {
        case FlameOwner::Lokum: return 1u;
        case FlameOwner::Item: return 2u;
        case FlameOwner::Prop: return 100u + static_cast<std::uint32_t>(f.index < 0 ? 0 : f.index);
    }
    return 0u;
}

LoadResult load_chapter_json(std::string_view file_name, std::string_view, const Catalog&, Chapter& out) {
    out = Chapter{};
    LoadResult r;
    r.ok = false;
    r.errors.push_back(std::string(file_name) + ": chapter loader not implemented yet (M1 stub)");
    return r;
}

}  // namespace st
