// st_rail.h - rail graph queries, movement along segments, junction choice, path finding.
// Owner: M3. The rail carries Lokum, people and animals for good, and Lale until the action
// layer's body (M3b) replaces her RailBody (st_player.h).
//
// Movement model: positions are RailPos (segment, s). Moving by a distance walks along the
// current segment; on reaching an end node the next segment is chosen (choose_next) from the
// segments the mover may use (who mask, kind, open flags checked on ENTRY: R6.9, nobody is ever
// stranded on a segment that closes). If nothing can be entered the mover stops at the node
// (blocked). No falling, no physics.
//
// Screen direction: on a segment whose tangent has |t.x| >= 0.2 a positive screen distance moves
// toward increasing x; on a steeper segment (a ladder, a pier going into the screen) it moves the
// way the mover is already travelling, or by intent.y (up = toward the higher / farther end).
//
// Junction choice (intent = input direction, x right, y up), from the departure direction d
// (unit, from the node along the candidate): screen_up = d.y + 0.5 * d.z, screen_x = d.x
//  - if |intent.y| > 0.5 and some candidate has sign(screen_up) == sign(intent.y) and
//    |screen_up| > 0.35, take the one with the largest screen_up * sign(intent.y);
//  - otherwise take candidates continuing horizontally in the travel direction
//    (screen_x * travel_sign > 0.2), highest priority first, then smallest turn;
//  - Up/Down at a node while standing still also enters stairs / piers (same rule).
#pragma once

#include <cstdint>
#include <vector>

#include "st_chapter.h"
#include "st_math.h"
#include "st_types.h"

namespace st {

struct RailMove {
    RailPos pos;
    bool blocked = false;          // stopped at a node: nothing to enter in that direction
    Index node_crossed = no_index; // last node passed through this move
    float moved = 0.0f;            // distance actually travelled (>= 0)
    float dir = 1.0f;              // +1: now moving toward increasing s, -1: decreasing
};

// May who walk on this segment at all (who mask and kind)? Rides move only vehicles.
bool rail_usable(const RailSegment& s, Who who);

class RailGraph {
public:
    void init(const Chapter& chapter);
    const Chapter* chapter() const { return chapter_; }

    Vec3 point(RailPos p) const;
    Vec3 tangent(RailPos p) const;          // toward increasing s
    float length(Index segment) const;
    Index node_at(RailPos p, float tolerance) const;  // node within tolerance of p, else none
    RailPos at_node(Index node) const;       // a position on any incident segment at that node
    // Departure direction of segment seg leaving node (unit).
    Vec3 departure(Index segment, Index node) const;

    // Moves along the rail by |dist| metres. dist is signed in SCREEN terms (+ = toward +X on
    // mostly horizontal segments; on steep segments + continues dir_along). intent selects
    // branches. open[segment] != 0 if the segment may be entered now (empty = all open).
    RailMove advance(RailPos from, float dir_along, float dist, Vec2 intent, Who who,
                     const std::vector<std::uint8_t>& open) const;
    // Moves |dist| metres along s in direction dir (+1 / -1) with junctions by intent: the
    // primitive under advance (used for steep segments and by followers on a path).
    RailMove advance_along(RailPos from, float dir, float dist, Vec2 intent, Who who,
                           const std::vector<std::uint8_t>& open) const;

    Index choose_next(Index node, Index from_segment, Vec2 intent, float travel_sign, Who who,
                      const std::vector<std::uint8_t>& open) const;

    // Shortest path (Dijkstra by length) for who. segments_out lists the segments to traverse in
    // order, starting with from's segment and ending with to's. Segments that are not open may
    // not be entered (from's own segment is always allowed). ignore_follow: a sent Lokum passes
    // follow:false segments; a following one does not (pass false to stop at them).
    bool find_path(RailPos from, RailPos to, Who who, const std::vector<std::uint8_t>& open,
                   std::vector<Index>& segments_out, float* length_out, bool respect_follow = false) const;

    // Resolves a rail or node anchor; World / Entity anchors snap to the nearest usable segment.
    RailPos resolve(const Anchor& a, Who who) const;
    RailPos nearest(Vec3 p, Who who, float* dist_out = nullptr) const;

private:
    const Chapter* chapter_ = nullptr;
    // Dijkstra scratch (mutable: queries are logically const; no allocation once warm).
    mutable std::vector<float> dist_;
    mutable std::vector<Index> prev_seg_;
    mutable std::vector<std::uint8_t> done_;
};

}  // namespace st
