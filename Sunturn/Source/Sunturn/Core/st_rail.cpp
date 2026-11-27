// st_rail.cpp - Owner: M3. STUB (ARCH): geometry queries work, movement does not move.
#include "st_rail.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace st {

void RailGraph::init(const Chapter& chapter) { chapter_ = &chapter; }

namespace {
const RailSegment* seg(const Chapter* c, Index i) {
    if (c == nullptr || i < 0 || static_cast<std::size_t>(i) >= c->segments.size()) return nullptr;
    return &c->segments[static_cast<std::size_t>(i)];
}
}  // namespace

Vec3 RailGraph::point(RailPos p) const {
    const RailSegment* s = seg(chapter_, p.segment);
    return s == nullptr ? Vec3{} : s->path.point_at(p.s);
}
Vec3 RailGraph::tangent(RailPos p) const {
    const RailSegment* s = seg(chapter_, p.segment);
    return s == nullptr ? Vec3{1.0f, 0.0f, 0.0f} : s->path.tangent_at(p.s);
}
float RailGraph::length(Index segment) const {
    const RailSegment* s = seg(chapter_, segment);
    return s == nullptr ? 0.0f : s->path.length();
}
Index RailGraph::node_at(RailPos, float) const { return no_index; }
RailPos RailGraph::at_node(Index) const { return RailPos{}; }
RailMove RailGraph::advance(RailPos from, float dir_along, float, Vec2, Who, const std::vector<std::uint8_t>&) const {
    RailMove m;
    m.pos = from;
    m.dir = dir_along;
    m.blocked = true;
    return m;
}
Index RailGraph::choose_next(Index, Index, Vec2, float, Who, const std::vector<std::uint8_t>&) const { return no_index; }
bool RailGraph::find_path(RailPos, RailPos, Who, const std::vector<std::uint8_t>&, std::vector<Index>& segments_out,
                          float* length_out) const {
    segments_out.clear();
    if (length_out != nullptr) *length_out = 0.0f;
    return false;
}
RailPos RailGraph::resolve(const Anchor& a, Who) const { return a.rail; }
RailPos RailGraph::nearest(Vec3, Who) const { return RailPos{}; }

}  // namespace st
