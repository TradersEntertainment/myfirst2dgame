// st_rail.cpp - rail graph: geometry, movement with junctions, gates on entry, path finding.
// Owner: M3. See st_rail.h for the movement and junction rules.
#include "st_rail.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace st {

namespace {

const RailSegment* seg_of(const Chapter* c, Index i) {
    if (c == nullptr || i < 0 || static_cast<std::size_t>(i) >= c->segments.size()) return nullptr;
    return &c->segments[static_cast<std::size_t>(i)];
}

bool is_open(const std::vector<std::uint8_t>& open, Index i) {
    if (open.empty()) return true;
    if (i < 0 || static_cast<std::size_t>(i) >= open.size()) return false;
    return open[static_cast<std::size_t>(i)] != 0;
}

float screen_up(Vec3 d) { return d.y + 0.5f * d.z; }

constexpr float inf_dist = 3.0e38f;

}  // namespace

bool rail_usable(const RailSegment& s, Who who) {
    if (s.kind == SegKind::Ride || s.kind == SegKind::Hidden) return false;
    return allows(s.who, who);
}

void RailGraph::init(const Chapter& chapter) {
    chapter_ = &chapter;
    dist_.assign(chapter.nodes.size(), inf_dist);
    prev_seg_.assign(chapter.nodes.size(), no_index);
    done_.assign(chapter.nodes.size(), 0);
}

Vec3 RailGraph::point(RailPos p) const {
    const RailSegment* s = seg_of(chapter_, p.segment);
    return s == nullptr ? Vec3{} : s->path.point_at(p.s);
}

Vec3 RailGraph::tangent(RailPos p) const {
    const RailSegment* s = seg_of(chapter_, p.segment);
    return s == nullptr ? Vec3{1.0f, 0.0f, 0.0f} : s->path.tangent_at(p.s);
}

float RailGraph::length(Index segment) const {
    const RailSegment* s = seg_of(chapter_, segment);
    return s == nullptr ? 0.0f : s->path.length();
}

Index RailGraph::node_at(RailPos p, float tolerance) const {
    const RailSegment* s = seg_of(chapter_, p.segment);
    if (s == nullptr) return no_index;
    if (p.s <= tolerance) return s->a;
    if (s->path.length() - p.s <= tolerance) return s->b;
    return no_index;
}

RailPos RailGraph::at_node(Index node) const {
    RailPos r;
    if (chapter_ == nullptr || node < 0 || static_cast<std::size_t>(node) >= chapter_->nodes.size()) return r;
    const RailNode& n = chapter_->nodes[static_cast<std::size_t>(node)];
    if (n.segments.empty()) return r;
    r.segment = n.segments.front();
    const RailSegment* s = seg_of(chapter_, r.segment);
    r.s = (s != nullptr && s->a == node) ? 0.0f : length(r.segment);
    return r;
}

Vec3 RailGraph::departure(Index segment, Index node) const {
    const RailSegment* s = seg_of(chapter_, segment);
    if (s == nullptr) return Vec3{1.0f, 0.0f, 0.0f};
    if (s->a == node) return s->path.tangent_at(0.0f);
    return -s->path.tangent_at(s->path.length());
}

Index RailGraph::choose_next(Index node, Index from_segment, Vec2 intent, float travel_sign, Who who,
                             const std::vector<std::uint8_t>& open) const {
    if (chapter_ == nullptr || node < 0 || static_cast<std::size_t>(node) >= chapter_->nodes.size()) return no_index;
    const RailNode& n = chapter_->nodes[static_cast<std::size_t>(node)];
    Vec3 incoming = {travel_sign, 0.0f, 0.0f};
    if (const RailSegment* fs = seg_of(chapter_, from_segment)) {
        incoming = fs->b == node ? fs->path.tangent_at(fs->path.length()) : -fs->path.tangent_at(0.0f);
    }
    // vertical intent first
    if (abs_of(intent.y) > 0.5f) {
        const float sy = sign_of(intent.y);
        Index best = no_index;
        float best_v = 0.35f;
        for (Index e : n.segments) {
            if (e == from_segment) continue;
            const RailSegment* s = seg_of(chapter_, e);
            if (s == nullptr || !rail_usable(*s, who) || !is_open(open, e)) continue;
            const float v = screen_up(departure(e, node)) * sy;
            if (v > best_v) {
                best_v = v;
                best = e;
            }
        }
        if (best != no_index) return best;
    }
    if (travel_sign == 0.0f) return no_index;
    Index best = no_index;
    std::int32_t best_pri = 0;
    float best_dot = -2.0f;
    for (Index e : n.segments) {
        if (e == from_segment) continue;
        const RailSegment* s = seg_of(chapter_, e);
        if (s == nullptr || !rail_usable(*s, who) || !is_open(open, e)) continue;
        const Vec3 d = departure(e, node);
        if (d.x * travel_sign <= 0.2f) continue;
        const float straight = dot(d, normalized(incoming));
        if (best == no_index || s->priority > best_pri || (s->priority == best_pri && straight > best_dot)) {
            best = e;
            best_pri = s->priority;
            best_dot = straight;
        }
    }
    return best;
}

RailMove RailGraph::advance_along(RailPos from, float dir, float dist, Vec2 intent, Who who,
                                  const std::vector<std::uint8_t>& open) const {
    RailMove m;
    m.pos = from;
    m.dir = dir >= 0.0f ? 1.0f : -1.0f;
    float remaining = abs_of(dist);
    if (!is_finite(remaining)) remaining = 0.0f;
    for (std::int32_t iter = 0; iter < 16 && remaining > 1e-7f; ++iter) {
        const RailSegment* s = seg_of(chapter_, m.pos.segment);
        if (s == nullptr) {
            m.blocked = true;
            break;
        }
        const float len = s->path.length();
        m.pos.s = clamp_of(m.pos.s, 0.0f, len);
        const float room = m.dir > 0.0f ? len - m.pos.s : m.pos.s;
        if (remaining <= room) {
            m.pos.s += m.dir * remaining;
            m.moved += remaining;
            remaining = 0.0f;
            break;
        }
        m.pos.s = m.dir > 0.0f ? len : 0.0f;
        m.moved += room;
        remaining -= room;
        const Index node = m.dir > 0.0f ? s->b : s->a;
        const Vec3 travel = m.dir > 0.0f ? s->path.tangent_at(len) : -s->path.tangent_at(0.0f);
        const float travel_sign = abs_of(travel.x) > 0.05f ? sign_of(travel.x) : sign_of(intent.x);
        const Index next = choose_next(node, m.pos.segment, intent, travel_sign, who, open);
        if (next == no_index) {
            m.blocked = true;
            break;
        }
        const RailSegment* ns = seg_of(chapter_, next);
        m.node_crossed = node;
        m.pos.segment = next;
        if (ns->a == node) {
            m.pos.s = 0.0f;
            m.dir = 1.0f;
        } else {
            m.pos.s = ns->path.length();
            m.dir = -1.0f;
        }
    }
    return m;
}

RailMove RailGraph::advance(RailPos from, float dir_along, float dist, Vec2 intent, Who who,
                            const std::vector<std::uint8_t>& open) const {
    const RailSegment* s = seg_of(chapter_, from.segment);
    if (s == nullptr || dist == 0.0f || !is_finite(dist)) {
        RailMove m;
        m.pos = from;
        m.dir = dir_along >= 0.0f ? 1.0f : -1.0f;
        return m;
    }
    const Vec3 t = s->path.tangent_at(from.s);
    float dir = dir_along >= 0.0f ? 1.0f : -1.0f;
    if (abs_of(t.x) >= 0.2f) {
        dir = sign_of(dist) * sign_of(t.x);
    } else if (abs_of(intent.y) > 0.5f) {
        // steep: up = toward the end that is higher on screen
        const float up_b = screen_up(s->path.point_at(s->path.length())) - screen_up(s->path.point_at(0.0f));
        dir = (up_b >= 0.0f ? 1.0f : -1.0f) * sign_of(intent.y);
    }
    return advance_along(from, dir, dist, intent, who, open);
}

bool RailGraph::find_path(RailPos from, RailPos to, Who who, const std::vector<std::uint8_t>& open,
                          std::vector<Index>& segments_out, float* length_out, bool respect_follow) const {
    segments_out.clear();
    if (length_out != nullptr) *length_out = 0.0f;
    const RailSegment* fs = seg_of(chapter_, from.segment);
    const RailSegment* ts = seg_of(chapter_, to.segment);
    if (fs == nullptr || ts == nullptr) return false;
    const std::size_t n = chapter_->nodes.size();
    if (dist_.size() != n) {
        dist_.assign(n, inf_dist);
        prev_seg_.assign(n, no_index);
        done_.assign(n, 0);
    }
    for (std::size_t i = 0; i < n; ++i) {
        dist_[i] = inf_dist;
        prev_seg_[i] = no_index;
        done_[i] = 0;
    }
    const float flen = fs->path.length();
    const float s0 = clamp_of(from.s, 0.0f, flen);
    // from-start nodes are marked with prev_seg = -2
    auto seed = [&](Index node, float d) {
        if (node < 0 || static_cast<std::size_t>(node) >= n) return;
        if (d < dist_[static_cast<std::size_t>(node)]) {
            dist_[static_cast<std::size_t>(node)] = d;
            prev_seg_[static_cast<std::size_t>(node)] = -2;
        }
    };
    seed(fs->a, s0);
    seed(fs->b, flen - s0);
    for (;;) {
        Index u = no_index;
        float best = inf_dist;
        for (std::size_t i = 0; i < n; ++i) {
            if (done_[i] == 0 && dist_[i] < best) {
                best = dist_[i];
                u = static_cast<Index>(i);
            }
        }
        if (u == no_index) break;
        done_[static_cast<std::size_t>(u)] = 1;
        for (Index e : chapter_->nodes[static_cast<std::size_t>(u)].segments) {
            const RailSegment* s = seg_of(chapter_, e);
            if (s == nullptr || !rail_usable(*s, who) || !is_open(open, e)) continue;
            if (respect_follow && !s->follow) continue;
            const Index v = s->a == u ? s->b : s->a;
            if (v < 0 || static_cast<std::size_t>(v) >= n) continue;
            const float nd = best + s->path.length();
            if (nd < dist_[static_cast<std::size_t>(v)]) {
                dist_[static_cast<std::size_t>(v)] = nd;
                prev_seg_[static_cast<std::size_t>(v)] = e;
            }
        }
    }
    const float tlen = ts->path.length();
    const float st = clamp_of(to.s, 0.0f, tlen);
    float best_len = inf_dist;
    Index end_node = no_index;
    if (from.segment == to.segment) best_len = abs_of(st - s0);
    const bool enter_t = from.segment == to.segment ||
                         (rail_usable(*ts, who) && is_open(open, to.segment) && (!respect_follow || ts->follow));
    if (enter_t) {
        if (ts->a >= 0 && dist_[static_cast<std::size_t>(ts->a)] + st < best_len) {
            best_len = dist_[static_cast<std::size_t>(ts->a)] + st;
            end_node = ts->a;
        }
        if (ts->b >= 0 && dist_[static_cast<std::size_t>(ts->b)] + (tlen - st) < best_len) {
            best_len = dist_[static_cast<std::size_t>(ts->b)] + (tlen - st);
            end_node = ts->b;
        }
    }
    if (best_len >= inf_dist) return false;
    if (length_out != nullptr) *length_out = best_len;
    if (end_node == no_index) {
        segments_out.push_back(from.segment);
        return true;
    }
    // reconstruct backwards: to.segment, ..., from.segment
    segments_out.push_back(to.segment);
    Index node = end_node;
    for (std::size_t guard = 0; guard <= n + 1; ++guard) {
        const Index e = prev_seg_[static_cast<std::size_t>(node)];
        if (e == -2) {
            segments_out.push_back(from.segment);
            break;
        }
        if (e < 0) return false;
        segments_out.push_back(e);
        const RailSegment* s = seg_of(chapter_, e);
        node = s->a == node ? s->b : s->a;
    }
    // reverse and drop consecutive duplicates
    for (std::size_t i = 0, j = segments_out.size() - 1; i < j; ++i, --j) {
        const Index tmp = segments_out[i];
        segments_out[i] = segments_out[j];
        segments_out[j] = tmp;
    }
    std::size_t w = 0;
    for (std::size_t i = 0; i < segments_out.size(); ++i) {
        if (w > 0 && segments_out[w - 1] == segments_out[i]) continue;
        segments_out[w++] = segments_out[i];
    }
    segments_out.resize(w);
    return true;
}

RailPos RailGraph::nearest(Vec3 p, Who who, float* dist_out) const {
    RailPos best;
    float best_d2 = inf_dist;
    if (chapter_ != nullptr) {
        for (std::size_t i = 0; i < chapter_->segments.size(); ++i) {
            const RailSegment& s = chapter_->segments[i];
            if (!rail_usable(s, who)) continue;
            float d2 = 0.0f;
            const float sp = s.path.project(p, &d2);
            if (d2 < best_d2 - 1e-9f) {
                best_d2 = d2;
                best.segment = static_cast<Index>(i);
                best.s = sp;
            }
        }
    }
    if (dist_out != nullptr) *dist_out = best_d2 >= inf_dist ? inf_dist : std::sqrt(best_d2);
    return best;
}

RailPos RailGraph::resolve(const Anchor& a, Who who) const {
    if (a.kind == AnchorKind::Rail && seg_of(chapter_, a.rail.segment) != nullptr) return a.rail;
    return nearest(a.pos, who);
}

}  // namespace st
