// st_player.cpp - the PlayerBody defaults and today's body, the RailBody. Owner: M3.
// The state machine on top of the body lives in st_world.cpp (it needs the rules, items and
// flames); nothing outside this file knows that Lale walks on the rail.
#include "st_player.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "st_curve.h"

namespace st {

// ---------------------------------------------------------------- GuardedBody

namespace {
constexpr float guard_max_pos = 1.0e6f;   // metres: beyond this a position is a fault
constexpr float guard_max_vel = 1.0e4f;   // m/s

bool sane(Vec3 v, float limit) {
    return is_finite(v.x) && is_finite(v.y) && is_finite(v.z) && abs_of(v.x) <= limit && abs_of(v.y) <= limit &&
           abs_of(v.z) <= limit;
}
}  // namespace

GuardedBody::GuardedBody(std::unique_ptr<PlayerBody> inner) : inner_(std::move(inner)) {}

void GuardedBody::refresh() {
    const float f = inner_->facing();
    if (f > 0.0f) facing_ = 1.0f;
    else if (f < 0.0f) facing_ = -1.0f;
    const Vec3 p = inner_->position();
    if (sane(p, guard_max_pos)) {
        pos_ = p;
    } else {
        ++faults_;
        inner_->place(pos_, facing_);  // back to the last good position (the body may still refuse)
        const Vec3 q = inner_->position();
        if (sane(q, guard_max_pos)) pos_ = q;
    }
    const Vec3 v = inner_->velocity();
    if (sane(v, guard_max_vel)) {
        vel_ = v;
    } else {
        if (sane(p, guard_max_pos)) ++faults_;  // counted once per refresh
        vel_ = Vec3{};
    }
}

void GuardedBody::init(const Chapter& chapter) {
    inner_->init(chapter);
    refresh();
}

void GuardedBody::place(Vec3 pos, float face) {
    inner_->place(sane(pos, guard_max_pos) ? pos : pos_, face);
    refresh();
}

void GuardedBody::place_rail(RailPos pos, float face) {
    inner_->place_rail(pos, face);
    refresh();
}

void GuardedBody::step(const BodyIntent& in, float dt, const std::vector<std::uint8_t>& open) {
    inner_->step(in, dt, open);
    refresh();
}

void GuardedBody::attach(Vec3 pos, float face) {
    inner_->attach(sane(pos, guard_max_pos) ? pos : pos_, face);
    refresh();
}

void GuardedBody::detach() {
    inner_->detach();
    refresh();
}

bool GuardedBody::navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out) {
    const bool arrived = inner_->navigate(target, arrive_radius, open, out);
    refresh();
    return arrived;
}

void GuardedBody::hold(const BodyIntent& in) { inner_->hold(in); }

float GuardedBody::lift() const {
    const float v = inner_->lift();
    return is_finite(v) ? clamp_of(v, -100.0f, 100.0f) : 0.0f;
}

float GuardedBody::landing_speed() const {
    const float v = inner_->landing_speed();
    return is_finite(v) ? clamp_of(v, 0.0f, guard_max_vel) : 0.0f;
}

// ---------------------------------------------------------------- PlayerBody defaults

void PlayerBody::place_rail(RailPos pos, float face) {
    (void)pos;
    place(position(), face);
}

RailPos PlayerBody::rail_pos() const { return RailPos{}; }

float PlayerBody::lift() const { return 0.0f; }

float PlayerBody::landing_speed() const { return 0.0f; }

void PlayerBody::hold(const BodyIntent& in) { (void)in; }

bool PlayerBody::navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out) {
    (void)open;
    out = BodyIntent{};
    const float dx = target.x - position().x;
    if (abs_of(dx) <= arrive_radius) return true;
    out.move_x = clamp_of(dx / 0.8f, -1.0f, 1.0f);
    if (abs_of(out.move_x) < 0.3f) out.move_x = dx > 0.0f ? 0.3f : -0.3f;
    return false;
}

// ---------------------------------------------------------------- RailBody

RailBody::RailBody(PlayerTuning tuning) : tuning_(tuning) {}

void RailBody::init(const Chapter& chapter) {
    chapter_ = &chapter;
    rail_.init(chapter);
    pos_ = RailPos{};
    dir_along_ = 1.0f;
    speed_ = 0.0f;
    facing_ = 1.0f;
    hop_t_ = -1.0f;
    attached_ = false;
    nav_valid_ = false;
    path_.reserve(chapter.segments.size() + 2);
    refresh_world();
    prev_world_ = world_;
    velocity_ = Vec3{};
}

void RailBody::refresh_world() {
    world_ = rail_.point(pos_);
    world_.y += lift();
}

float RailBody::lift() const {
    if (hop_t_ < 0.0f || tuning_.hop_time <= 0.0f) return 0.0f;
    const float k = clamp01(hop_t_ / tuning_.hop_time);
    return tuning_.hop_height * 4.0f * k * (1.0f - k);
}

void RailBody::place(Vec3 p, float face) {
    pos_ = rail_.nearest(p, Who::Player);
    facing_ = face < 0.0f ? -1.0f : 1.0f;
    dir_along_ = 1.0f;
    speed_ = 0.0f;
    hop_t_ = -1.0f;
    attached_ = false;
    nav_valid_ = false;
    refresh_world();
    prev_world_ = world_;
    velocity_ = Vec3{};
}

void RailBody::place_rail(RailPos p, float face) {
    if (chapter_ == nullptr || p.segment < 0 || static_cast<std::size_t>(p.segment) >= chapter_->segments.size()) {
        place(world_, face);
        return;
    }
    pos_ = p;
    pos_.s = clamp_of(p.s, 0.0f, rail_.length(p.segment));
    facing_ = face < 0.0f ? -1.0f : 1.0f;
    speed_ = 0.0f;
    hop_t_ = -1.0f;
    attached_ = false;
    nav_valid_ = false;
    refresh_world();
    prev_world_ = world_;
    velocity_ = Vec3{};
}

void RailBody::attach(Vec3 p, float face) {
    attached_ = true;
    world_ = p;
    if (face != 0.0f) facing_ = face < 0.0f ? -1.0f : 1.0f;
    speed_ = 0.0f;
    hop_t_ = -1.0f;
}

void RailBody::detach() {
    if (!attached_) return;
    attached_ = false;
    pos_ = rail_.nearest(world_, Who::Player);
    nav_valid_ = false;
    refresh_world();
    prev_world_ = world_;
    velocity_ = Vec3{};
}

StandState RailBody::stand() const {
    if (attached_) return StandState::Attached;
    if (hop_t_ >= 0.0f) return StandState::Airborne;
    return abs_of(speed_) < 0.5f ? StandState::Standing : StandState::Moving;
}

void RailBody::step(const BodyIntent& in, float dt, const std::vector<std::uint8_t>& open) {
    if (!(dt > 0.0f) || !is_finite(dt)) return;
    prev_world_ = world_;
    if (attached_) {
        velocity_ = Vec3{};
        return;
    }
    const float mx = is_finite(in.move_x) ? clamp_of(in.move_x, -1.0f, 1.0f) : 0.0f;
    const float my = is_finite(in.move_y) ? clamp_of(in.move_y, -1.0f, 1.0f) : 0.0f;
    float seg_speed = 1.0f;
    if (chapter_ != nullptr && pos_.segment >= 0 && static_cast<std::size_t>(pos_.segment) < chapter_->segments.size()) {
        const RailSegment& s = chapter_->segments[static_cast<std::size_t>(pos_.segment)];
        seg_speed = s.speed > 0.0f ? s.speed : 1.0f;
        if (s.kind == SegKind::Stairs || s.kind == SegKind::Ladder) seg_speed *= tuning_.stairs_speed;
    }
    const float scale = clamp_of(is_finite(in.speed_scale) ? in.speed_scale : 1.0f, 0.0f, 2.0f);
    const float top = (in.hurry ? tuning_.hurry_speed : tuning_.walk_speed) * seg_speed * scale;
    const bool climb = abs_of(mx) < 0.1f && abs_of(my) > 0.5f;
    float target = in.brake ? 0.0f : mx * top;
    if (climb) target = 0.0f;
    float rate = tuning_.decel;
    if (in.brake) rate = tuning_.brake_decel;
    else if (abs_of(target) > abs_of(speed_) && target * speed_ >= 0.0f) rate = tuning_.accel;
    speed_ = move_toward(speed_, target, rate * dt);
    if (abs_of(mx) > 0.1f && !in.brake) facing_ = mx > 0.0f ? 1.0f : -1.0f;
    const Vec2 intent = {mx, my};
    if (climb && !in.brake) {
        // Up / Down with no sideways input: along the current segment toward its higher (lower)
        // end, or onto stairs / a pier at a node (st_rail.h junction rule).
        Index node = rail_.node_at(pos_, tuning_.node_snap);
        bool moved = false;
        if (node != no_index) {
            const Index next = rail_.choose_next(node, no_index, intent, 0.0f, Who::Player, open);
            if (next != no_index && next != pos_.segment) {
                const RailSegment& ns = chapter_->segments[static_cast<std::size_t>(next)];
                RailPos np;
                np.segment = next;
                np.s = ns.a == node ? 0.0f : ns.path.length();
                const float dir = ns.a == node ? 1.0f : -1.0f;
                const RailMove m = rail_.advance_along(np, dir, tuning_.walk_speed * tuning_.stairs_speed * dt, intent,
                                                       Who::Player, open);
                pos_ = m.pos;
                dir_along_ = m.dir;
                moved = true;
            }
        }
        if (!moved && chapter_ != nullptr && pos_.segment >= 0) {
            const RailSegment& s = chapter_->segments[static_cast<std::size_t>(pos_.segment)];
            const Vec3 a = s.path.point_at(0.0f);
            const Vec3 b = s.path.point_at(s.path.length());
            const float up_b = (b.y + 0.5f * b.z) - (a.y + 0.5f * a.z);
            if (abs_of(up_b) > 0.3f) {
                const float dir = (up_b > 0.0f ? 1.0f : -1.0f) * (my > 0.0f ? 1.0f : -1.0f);
                const RailMove m = rail_.advance_along(pos_, dir, top * dt, intent, Who::Player, open);
                pos_ = m.pos;
                dir_along_ = m.dir;
            }
        }
    } else if (speed_ != 0.0f) {
        const float d = speed_ * dt;
        const RailMove m = rail_.advance(pos_, dir_along_, d, intent, Who::Player, open);
        pos_ = m.pos;
        dir_along_ = m.dir;
        if (m.blocked && m.moved < abs_of(d) * 0.5f) speed_ = 0.0f;
    }
    if (in.jump && hop_t_ < 0.0f) hop_t_ = 0.0f;
    if (hop_t_ >= 0.0f) {
        hop_t_ += dt;
        if (hop_t_ >= tuning_.hop_time) hop_t_ = -1.0f;
    }
    refresh_world();
    velocity_ = (world_ - prev_world_) / dt;
    velocity_.y = 0.0f;
    nav_age_ += dt;
}

bool RailBody::navigate(Vec3 target, float arrive_radius, const std::vector<std::uint8_t>& open, BodyIntent& out) {
    out = BodyIntent{};
    if (chapter_ == nullptr || pos_.segment < 0) return false;
    if (attached_) return false;
    const RailPos goal = rail_.nearest(target, Who::Player);
    if (goal.segment < 0) return false;
    bool replan = !nav_valid_ || distance(target, nav_target_) > 0.01f || nav_age_ > 0.5f || path_.empty();
    if (!replan && path_.front() != pos_.segment) {
        if (path_.size() > 1 && path_[1] == pos_.segment) path_.erase(path_.begin());
        else replan = true;
    }
    if (replan) {
        float len = 0.0f;
        nav_valid_ = rail_.find_path(pos_, goal, Who::Player, open, path_, &len);
        nav_target_ = target;
        nav_goal_ = goal;
        nav_age_ = 0.0f;
        if (!nav_valid_) return false;
    }
    // remaining length along the path and the direction on the current segment
    const RailSegment& cs = chapter_->segments[static_cast<std::size_t>(pos_.segment)];
    float remaining = 0.0f;
    float dir = 1.0f;
    Index node = no_index;
    if (path_.size() == 1) {
        remaining = abs_of(nav_goal_.s - pos_.s);
        dir = nav_goal_.s >= pos_.s ? 1.0f : -1.0f;
    } else {
        const RailSegment& ns = chapter_->segments[static_cast<std::size_t>(path_[1])];
        node = (cs.b == ns.a || cs.b == ns.b) ? cs.b : cs.a;
        // both ends shared (a loop of two segments): prefer the nearer end
        if ((cs.a == ns.a || cs.a == ns.b) && (cs.b == ns.a || cs.b == ns.b)) {
            node = pos_.s > cs.path.length() * 0.5f ? cs.b : cs.a;
        }
        dir = node == cs.b ? 1.0f : -1.0f;
        remaining = dir > 0.0f ? cs.path.length() - pos_.s : pos_.s;
        Index at = node;
        for (std::size_t i = 1; i < path_.size(); ++i) {
            const RailSegment& s = chapter_->segments[static_cast<std::size_t>(path_[i])];
            if (i + 1 == path_.size()) {
                remaining += s.a == at ? nav_goal_.s : s.path.length() - nav_goal_.s;
            } else {
                remaining += s.path.length();
                at = s.a == at ? s.b : s.a;
            }
        }
    }
    if (remaining <= arrive_radius) return true;
    const Vec3 t = cs.path.tangent_at(pos_.s) * dir;
    float mx = 0.0f;
    float my = 0.0f;
    if (abs_of(t.x) >= 0.2f) {
        mx = t.x > 0.0f ? 1.0f : -1.0f;
    } else {
        my = (t.y + 0.5f * t.z) >= 0.0f ? 1.0f : -1.0f;
    }
    // near the junction: an intent that makes choose_next take the planned segment
    if (node != no_index) {
        const float to_node = dir > 0.0f ? cs.path.length() - pos_.s : pos_.s;
        if (to_node < 0.8f) {
            const float travel_sign = abs_of(t.x) > 0.05f ? sign_of(t.x) : mx;
            const Vec2 tries[] = {{mx, 0.0f}, {mx, 1.0f}, {mx, -1.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}};
            for (const Vec2& c : tries) {
                if (rail_.choose_next(node, pos_.segment, c, travel_sign, Who::Player, open) == path_[1]) {
                    my = c.y;
                    if (mx == 0.0f && c.x != 0.0f) mx = c.x;
                    break;
                }
            }
            // at the node itself, the junction rule of DATA_FORMATS 5.2: a steep next segment (a
            // ladder, steep stairs) is entered with Up / Down and no sideways input (the climb
            // branch of step); from a steep segment onto a level one, sideways toward it.
            // Review: goto timed out at a ladder's foot with speed 0.
            if (to_node <= tuning_.node_snap * 0.9f) {
                const RailSegment& ns = chapter_->segments[static_cast<std::size_t>(path_[1])];
                const float leave = ns.a == node ? 1.0f : -1.0f;
                const Vec3 nt = ns.path.tangent_at(ns.a == node ? 0.0f : ns.path.length()) * leave;
                if (abs_of(nt.x) < 0.2f) {
                    mx = 0.0f;
                    my = (nt.y + 0.5f * nt.z) >= 0.0f ? 1.0f : -1.0f;
                } else if (abs_of(t.x) < 0.2f) {
                    mx = nt.x > 0.0f ? 1.0f : -1.0f;
                    my = 0.0f;
                }
            }
        }
    }
    const float slow = clamp_of(remaining / 0.8f, 0.3f, 1.0f);
    out.move_x = mx * slow;
    out.move_y = my;
    out.hurry = remaining > 6.0f;
    return false;
}

}  // namespace st
