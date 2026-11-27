// st_rail.h - rail graph queries, movement along segments, junction choice, path finding.
// Owner: M3.
//
// Movement model: positions are RailPos (segment, s). Moving by a signed distance d walks along
// the current segment; on reaching an end node the next segment is chosen (choose_next) from
// the segments the mover may use (who mask + open flags checked on ENTRY). If nothing can be
// entered the mover stops at the node (blocked). No falling, no physics.
//
// Junction choice (intent = input direction, x right, y up):
//  - classify each candidate by its departure direction d (unit, from the node):
//    screen_up = d.y + 0.5 * d.z, screen_x = d.x
//  - if |intent.y| > 0.5 and a candidate has sign(screen_up) == sign(intent.y) and
//    |screen_up| > 0.35, take the one with the largest screen_up * sign(intent.y);
//  - otherwise take candidates continuing horizontally in the travel direction
//    (screen_x * travel_sign > 0.2), highest priority first, then smallest turn angle;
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

class RailGraph {
public:
    void init(const Chapter& chapter);

    Vec3 point(RailPos p) const;
    Vec3 tangent(RailPos p) const;          // toward increasing s
    float length(Index segment) const;
    Index node_at(RailPos p, float tolerance) const;  // node within tolerance of p, else none
    RailPos at_node(Index node) const;       // a position on any incident segment at that node

    // Moves along the rail. dist is signed in SCREEN terms: + = toward screen right (+X) on
    // mostly-horizontal segments, and for vertical segments + = forward along the current
    // direction of travel. intent selects branches. open[segment] != 0 if the segment may be
    // entered now.
    RailMove advance(RailPos from, float dir_along, float dist, Vec2 intent, Who who,
                     const std::vector<std::uint8_t>& open) const;

    Index choose_next(Index node, Index from_segment, Vec2 intent, float travel_sign, Who who,
                      const std::vector<std::uint8_t>& open) const;

    // Shortest path (Dijkstra by length) for who; fills segments to traverse in order.
    bool find_path(RailPos from, RailPos to, Who who, const std::vector<std::uint8_t>& open,
                   std::vector<Index>& segments_out, float* length_out) const;

    // Resolves a rail or node anchor; World anchors snap to the nearest segment usable by who.
    RailPos resolve(const Anchor& a, Who who) const;
    RailPos nearest(Vec3 p, Who who) const;

private:
    const Chapter* chapter_ = nullptr;
};

}  // namespace st
