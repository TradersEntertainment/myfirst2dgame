// st_breath_show.cpp - see st_breath_show.h (feel lab pass M, stage M-2: presentation only).
#include "st_breath_show.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

namespace stdemo {

namespace show_detail {

constexpr float two_pi = 6.28318531f;
constexpr float path_spacing = 0.04f;    // m between the tip's kept points
constexpr float mote_spacing = 0.0625f;  // m between motes along the ribbon
constexpr std::int32_t swell_gap = 16;   // steps between one lamp's swell and the next (the order she lit them)
constexpr std::int32_t swell_len = 44;   // one lamp's swell

// The hour's colour (the lab's own: R7.2, evening deep amber, morning pale rose-gold), linear.
void hour_colour(std::int32_t hour_min, float& r, float& g, float& b) {
    const std::int32_t h = hour_min < 0 ? 0 : (hour_min / 60) % 24;
    if (h >= 21 || h < 4) {
        r = 0.55f; g = 0.62f; b = 1.0f;
    } else if (h < 10) {
        r = 1.0f; g = 0.78f; b = 0.52f;     // morning: pale gold (a little paler than a lamp's, so a mote reads)
    } else if (h < 16) {
        r = 1.0f; g = 0.90f; b = 0.70f;
    } else {
        r = 1.0f; g = 0.50f; b = 0.18f;     // evening: deep amber
    }
}

// Deterministic value noise in [0, 1) from two integers.
float noise(std::uint32_t a, std::uint32_t b) {
    std::uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return static_cast<float>(h & 0xFFFFFFu) / 16777216.0f;
}

float bump(float t) {   // 0 at 0, 1 at its middle, 0 at 1
    if (t <= 0.0f || t >= 1.0f) return 0.0f;
    return std::sin(3.14159265f * t);
}

// The ground under x at or below `from_y` (the highest floor segment there); `fallback` if none.
float ground_under(const st::Collision* c, float x, float from_y, float fallback) {
    if (c == nullptr) return fallback;
    bool found = false;
    float best = fallback;
    for (const st::CollisionSegment& s : c->segments) {
        if (s.kind != st::SegmentKind::Ground && s.kind != st::SegmentKind::OneWay) continue;
        const float x0 = st::min_of(s.a.x, s.b.x);
        const float x1 = st::max_of(s.a.x, s.b.x);
        if (x1 - x0 < 0.01f || x < x0 || x > x1) continue;
        const float t = (x - s.a.x) / (s.b.x - s.a.x);
        const float y = s.a.y + (s.b.y - s.a.y) * t;
        if (y > from_y + 0.02f) continue;
        if (!found || y > best) {
            best = y;
            found = true;
        }
    }
    return best;
}

}  // namespace show_detail

void BreathShow::reset() {
    *this = BreathShow();
}

void BreathShow::push_path(st::Vec2 at, float r, float g, float b, bool grey) {
    path_head_ = (path_head_ + 1) % show_path_points;
    PathPoint& p = path_[static_cast<std::size_t>(path_head_)];
    p.at = at;
    p.r = r;
    p.g = g;
    p.b = b;
    p.grey = grey;
    if (path_count_ < show_path_points) ++path_count_;
}

void BreathShow::add_spark(st::Vec2 at, st::Vec2 v, float r, float g, float b, float floor, float fall) {
    Spark& s = sparks_[static_cast<std::size_t>(spark_next_)];
    spark_next_ = (spark_next_ + 1) % show_max_sparks;
    s.at = at;
    s.v = v;
    s.r = r;
    s.g = g;
    s.b = b;
    s.floor = floor;
    s.age = 0;
    s.dead_at = 0;
    s.fall = fall;
    s.on = true;
}

ShowMote BreathShow::spark(std::int32_t i) const {
    ShowMote m;
    const Spark& s = sparks_[static_cast<std::size_t>(i)];
    if (!s.on) return m;
    m.pos = st::Vec3{s.at.x, s.at.y, -0.22f};
    m.r = s.r;
    m.g = s.g;
    m.b = s.b;
    const float flick = 0.75f + 0.25f * show_detail::noise(static_cast<std::uint32_t>(i), static_cast<std::uint32_t>(s.age));
    if (s.dead_at > 0) {
        // on the stone: a last glow that goes out over a quarter of a second
        const float k = 1.0f - st::clamp01(static_cast<float>(s.age - s.dead_at) / 60.0f);
        m.size = 0.05f;
        m.intensity = 2.8f * k * k * flick * show_glow_gain;
    } else {
        m.size = 0.060f;
        const float out = s.fall < 1.0f ? 1.0f - st::smoothstep(200.0f, 300.0f, static_cast<float>(s.age)) : 1.0f;
        m.intensity = 4.0f * flick * (1.0f - 0.35f * st::clamp01(static_cast<float>(s.age) / 120.0f)) * out * show_glow_gain;
    }
    return m;
}

ShowMote BreathShow::streak(std::int32_t j) const {
    ShowMote m;
    if (streak_k_ < 0.02f || j < 1 || j >= streak_n_) return m;
    const st::Vec2 p = streak_[static_cast<std::size_t>(j)];
    const float u = static_cast<float>(j) / static_cast<float>(show_streak);
    m.pos = st::Vec3{p.x, p.y, -0.21f};
    m.r = streak_r_;
    m.g = streak_g_;
    m.b = streak_b_;
    m.size = st::lerp(0.10f, 0.04f, u);
    m.intensity = 3.2f * streak_k_ * (1.0f - u) * show_glow_gain;
    return m;
}

ShowMote BreathShow::spark_tail(std::int32_t i) const {
    // round 2 (the engine: sparks read as still white dots): a spark in flight has a direction: a fainter, smaller
    // glow behind it along its velocity (where it was 1/40 s ago)
    ShowMote m;
    const Spark& s = sparks_[static_cast<std::size_t>(i)];
    if (!s.on || s.dead_at > 0) return m;
    const float sp = st::length(s.v);
    if (sp < 0.4f) return m;
    const float back = st::min_of(0.025f * sp, 0.09f);
    m.pos = st::Vec3{s.at.x - s.v.x / sp * back, s.at.y - s.v.y / sp * back, -0.215f};
    m.r = s.r;
    m.g = st::lerp(s.g, 0.45f, 0.4f);
    m.b = st::lerp(s.b, 0.12f, 0.4f);
    m.size = 0.045f;
    m.intensity = 2.0f * (1.0f - 0.35f * st::clamp01(static_cast<float>(s.age) / 120.0f)) * show_glow_gain;
    return m;
}

ShowMote BreathShow::exhale_glow() const {
    ShowMote m;
    constexpr std::int32_t len = 54;   // 0.45 s
    if (flash_age_ >= len || flash_links_ <= 0) return m;
    const float t = static_cast<float>(flash_age_) / static_cast<float>(len);
    const float n = static_cast<float>(st::clamp_of(flash_links_, 1, 12));
    m.pos = st::Vec3{flash_at_.x, flash_at_.y + 0.08f, -0.22f};
    m.size = 0.30f + 0.10f * n;
    m.r = flash_r_;
    m.g = flash_g_;
    m.b = flash_b_;
    const float rise = st::clamp01(static_cast<float>(flash_age_) / 4.0f);
    m.intensity = (1.2f + 0.55f * n) * rise * (1.0f - t) * (1.0f - t);
    return m;
}

// ---- pass N: the hit read with the sound off ----
void BreathShow::begin_hit(const st::StrikeEvent& e, const BreathShowInput& in) {
    using namespace show_detail;
    if (in.world == nullptr || e.point < 0 || static_cast<std::size_t>(e.point) >= in.world->points.size()) return;
    const st::StrikePoint& p = in.world->points[static_cast<std::size_t>(e.point)];
    Hit& h = hits_[static_cast<std::size_t>(hit_next_)];
    hit_next_ = (hit_next_ + 1) % show_max_hits;
    ++hits_shown_;
    h = Hit{};
    h.point = e.point;
    h.kind = 4;
    if (p.kind == st::StrikeKind::Port) h.kind = 0;
    if (p.kind == st::StrikeKind::Bell) h.kind = 1;
    if (p.kind == st::StrikeKind::Sign) h.kind = 2;
    if (p.kind == st::StrikeKind::Iron && p.id.rfind("bollard", 0) == 0) h.kind = 3;
    h.at = p.at;
    h.floor = ground_under(in.collision, p.at.x, p.at.y + 0.05f, in.feet.y);
    // the way the pole was going: its tip's travel over the last step (a plant: her run)
    st::Vec2 travel = have_tip_ ? in.pole_tip - last_tip_ : st::Vec2{};
    if (st::length(travel) < 0.004f) travel = st::Vec2{in.vel.x >= 0.0f ? 1.0f : -1.0f, -0.2f};
    travel = st::normalized(travel);
    h.side = travel.x >= 0.0f ? 1.0f : -1.0f;
    h.lit = in.strike != nullptr && in.strike->pole.lit;
    if (h.lit) {
        hour_colour(in.strike->pole.hour_min, h.r, h.g, h.b);
    } else {
        h.r = 0.85f;   // a capped pole's tock: iron's own pale light, no hour
        h.g = 0.85f;
        h.b = 0.80f;
    }
    h.on = true;
    // the sparks of the contact thrown along the pole's travel (a fan of 40 degrees about it), the iron's own
    // pale ones with them
    const std::int32_t n = h.lit ? 9 : 5;
    for (std::int32_t s = 0; s < n; ++s) {
        const std::uint32_t k = static_cast<std::uint32_t>(s) + 700u;
        const float a = (noise(k, in.step) - 0.5f) * 0.70f;
        const float sp = 1.4f + 2.4f * noise(k + 40u, in.step);
        const float ca = std::cos(a);
        const float sa = std::sin(a);
        const st::Vec2 d{travel.x * ca - travel.y * sa, travel.x * sa + travel.y * ca};
        const bool iron = s % 3 == 2 || !h.lit;
        add_spark(h.at, st::Vec2{d.x * sp, d.y * sp + 0.6f}, iron ? 1.0f : h.r, iron ? 0.92f : h.g, iron ? 0.80f : h.b, h.floor);
    }
}

ShowMote BreathShow::hit_glow(std::int32_t hi, std::int32_t j) const {
    using namespace show_detail;
    ShowMote m;
    if (hi < 0 || hi >= show_max_hits) return m;
    const Hit& h = hits_[static_cast<std::size_t>(hi)];
    if (!h.on) return m;
    const float a = static_cast<float>(h.age);
    const float lit_k = h.lit ? 1.0f : 0.55f;
    constexpr std::int32_t ring_n = 16;   // (a ring of sixteen motes: it reads as a ring at the game camera's 21 m)
    if (j < ring_n) {
        // the ring: it opens from the contact and is gone within a fifth of a second (24 steps)
        constexpr float ring_len = 24.0f;
        if (a >= ring_len) return m;
        const float t = a / ring_len;
        const float open = 1.0f - (1.0f - t) * (1.0f - t);
        // (round 2: it starts open, so sixteen motes never pile into one white blob at the point)
        const float rad = 0.24f + 0.55f * open;
        const float ang = 6.28318531f * (static_cast<float>(j) + 0.5f) / static_cast<float>(ring_n);
        m.pos = st::Vec3{h.at.x + rad * std::cos(ang), h.at.y + rad * std::sin(ang), -0.30f};
        m.size = 0.085f - 0.035f * t;
        m.r = h.r;
        m.g = h.g;
        m.b = h.b;
        m.intensity = 6.5f * lit_k * (1.0f - t) * show_glow_gain;
        return m;
    }
    if (j == ring_n) {
        // the flash at the contact itself (the first 8 steps)
        if (a >= 8.0f) return m;
        const float t = a / 8.0f;
        m.pos = st::Vec3{h.at.x, h.at.y, -0.31f};
        m.size = 0.08f + 0.10f * (1.0f - t);
        m.r = st::lerp(1.0f, h.r, 0.7f);
        m.g = st::lerp(1.0f, h.g, 0.7f);
        m.b = st::lerp(1.0f, h.b, 0.7f);
        m.intensity = 4.0f * lit_k * (1.0f - t) * show_glow_gain;
        return m;
    }
    if (h.kind == 3 && j > ring_n) {
        // a bollard: a ring of dust opens at its foot (three puffs each way, the far ones smaller), 0.4 s
        constexpr float dust_len = 48.0f;
        if (a >= dust_len) return m;
        const float t = a / dust_len;
        const std::int32_t q = j - ring_n - 1;   // 0 .. 2
        const float side = q == 1 ? -1.0f : 1.0f;
        const float spread = (0.12f + 0.55f * (1.0f - (1.0f - t) * (1.0f - t))) * (q == 2 ? 0.55f : 1.0f);
        m.pos = st::Vec3{h.at.x + side * spread * (q == 2 ? 0.0f : 1.0f), h.floor + 0.05f + 0.06f * t, q == 2 ? -0.35f : -0.25f};
        m.size = 0.20f + 0.25f * t;
        m.r = 0.75f;
        m.g = 0.72f;
        m.b = 0.68f;
        m.intensity = 0.9f * (1.0f - t);
        m.dust = true;
        return m;
    }
    return m;
}

float BreathShow::point_flare(std::int32_t point) const {
    float best = 0.0f;
    for (const Hit& h : hits_) {
        if (!h.on || h.point != point) continue;
        const float a = static_cast<float>(h.age);
        // a lamp's glass flares and settles to its hour's glow over a quarter of a second; a bell's mouth shows and
        // a bollard's brass cap flashes a little shorter
        const float len = h.kind == 0 ? 32.0f : 20.0f;
        if (a >= len) continue;
        const float t = a / len;
        best = st::max_of(best, (1.0f - t) * (1.0f - t) * (h.lit ? 1.0f : 0.6f));
    }
    return best;
}

void BreathShow::build_motes(const BreathShowInput& in, st::Vec2 head, bool hanging) {
    using namespace show_detail;
    mote_count_ = 0;
    shown_len_ = 0.0f;
    const float rule_len = hanging ? hang_len_ : (in.breath != nullptr ? in.breath->ribbon : 0.0f);
    if (rule_len <= 0.0f || path_count_ == 0) return;
    // pass N: past the rule's length the ribbon runs on as a fading wake (0.5 m): one link's ribbon is then a
    // stroke that reads for what it is, not a spark at the pole's end
    const float wake = 0.5f;
    const float want = rule_len + wake;
    // round 2: the ribbon grows brighter and thicker with every link (the jury: growth must read), its head flares
    // on each link, and at the exhale a wave of light runs down it from the tip to its tail (the chain cashed in).
    // Pass N: it also grows in steps (tier_, at links 4, 8, 12, 16): wider at the root, then a second strand, a
    // third; each step is announced by a pulse that runs it from tip to tail. Never by hue: a mote's colour is the
    // hour of the flame that shed it.
    const float grow = st::clamp01(static_cast<float>(glow_links_) / 8.0f);
    const float size_k = 1.15f + 0.30f * grow;
    const float int_k = 1.3f + 0.5f * grow;
    const float tier = static_cast<float>(tier_);
    const float flare = (!hanging && link_age_ < 16) ? 1.0f - static_cast<float>(link_age_) / 16.0f : 0.0f;
    // walk back from the head (the tip now; the newest kept point while it hangs) along the kept points
    st::Vec2 prev = head;
    float walked = 0.0f;
    float next_mote = 0.0f;
    std::int32_t idx = path_head_;
    for (std::int32_t n = 0; n < path_count_ && mote_count_ < show_max_motes; ++n) {
        const PathPoint& p = path_[static_cast<std::size_t>(idx)];
        const st::Vec2 d = p.at - prev;
        const float seg = st::length(d);
        while (next_mote <= walked + seg && next_mote <= want && mote_count_ < show_max_motes) {
            const float t = seg > 1.0e-5f ? (next_mote - walked) / seg : 0.0f;
            const st::Vec2 at = prev + d * t;
            const float u = st::min_of(next_mote / st::max_of(rule_len, 0.01f), 1.0f);   // 0 at the tip .. 1 at the rule's end
            const float fade = next_mote > rule_len ? 1.0f - (next_mote - rule_len) / wake : 1.0f;   // the wake
            ShowMote& m = motes_[static_cast<std::size_t>(mote_count_)];
            const std::uint32_t k = static_cast<std::uint32_t>(mote_count_);
            const float flick = 0.7f + 0.3f * noise(k * 7u + 3u, in.step / 2u);
            // the motes shimmer and drift a hair off the line (the air they hang in), the more toward the end
            const float jx = (noise(k, in.step / 3u) - 0.5f) * 0.03f * u;
            const float jy = (noise(k + 97u, in.step / 3u) - 0.5f) * 0.03f * u;
            m.pos = st::Vec3{at.x + jx, at.y + jy, -0.21f};
            m.r = p.r;
            m.g = p.g;
            m.b = p.b;
            m.dust = false;
            if (p.grey) {
                m.size = 0.035f;
                m.intensity = 0.30f * (1.0f - 0.6f * u) * fade;
            } else {
                float boost = 1.0f + 1.2f * flare * st::max_of(0.0f, 1.0f - u / 0.4f);
                if (pulse_age_ < 36) {
                    // the step's pulse: a bright band that runs the ribbon from tip to tail in a sixth of a second
                    const float w = static_cast<float>(pulse_age_) / 20.0f;
                    const float dw = (next_mote / st::max_of(want, 0.01f) - w) / 0.13f;
                    boost += 3.0f * std::exp(-dw * dw);
                }
                if (hanging) {
                    boost += 0.15f;
                    if (flash_age_ < 40) {
                        const float w = static_cast<float>(flash_age_) / 22.0f;   // the wave's place (0 tip .. 1 tail)
                        const float dw = (u - w) / 0.16f;
                        boost += 2.2f * std::exp(-dw * dw);
                    }
                }
                // wider at the root from the first step on (the root: where it leaves the pole)
                const float root = hanging ? 1.0f : 1.0f + 0.12f * tier * (1.0f - u) * (1.0f - u);
                // (round 2, the engine: 1.5 times the size merges the beads into one band; the levels come down so a
                // core keeps its hour's hue instead of burning to white)
                m.size = 1.5f * st::lerp(0.08f, 0.05f, u) * size_k * root * (1.0f + 0.12f * (boost - 1.0f)) * (0.6f + 0.4f * fade);
                m.intensity = st::min_of(st::lerp(4.6f, 1.7f, u) * flick * int_k * boost * fade * fade, 9.0f) * show_glow_gain;
            }
            ++mote_count_;
            if (next_mote <= rule_len) shown_len_ = next_mote;
            next_mote += mote_spacing;
        }
        walked += seg;
        prev = p.at;
        if (walked > want) break;
        idx = (idx - 1 + show_path_points) % show_path_points;
    }
    add_strand_motes(in, mote_count_);
}

// Pass N: from link 8 a second fine strand winds about the ribbon, from link 12 a third (on the other phase); each
// mote of a strand takes the colour of the ribbon's mote it winds about.
void BreathShow::add_strand_motes(const BreathShowInput& in, std::int32_t main_count) {
    if (tier_ < 2 || main_count < 4) return;
    const std::int32_t strands = tier_ >= 3 ? 2 : 1;
    for (std::int32_t s = 0; s < strands; ++s) {
        for (std::int32_t q = 0; q < show_max_strand; ++q) {
            const std::int32_t i = 1 + q * 2;   // every other mote of the ribbon
            if (i + 1 >= main_count) break;
            const ShowMote& a = motes_[static_cast<std::size_t>(i)];
            const ShowMote& b = motes_[static_cast<std::size_t>(i + 1)];
            if (a.intensity < 0.5f) continue;
            st::Vec2 along{b.pos.x - a.pos.x, b.pos.y - a.pos.y};
            if (st::length(along) < 1.0e-4f) continue;
            along = st::normalized(along);
            const st::Vec2 n{-along.y, along.x};
            const float u = static_cast<float>(i) / static_cast<float>(main_count);
            const float phase = show_detail::two_pi * (3.0f * u - static_cast<float>(in.step) / 50.0f) + 3.14159265f * static_cast<float>(s);
            const float amp = (0.09f + 0.08f * u) * std::sin(phase);
            ShowMote& m = motes_[static_cast<std::size_t>(mote_count_)];
            m = a;
            m.pos = st::Vec3{a.pos.x + n.x * amp, a.pos.y + n.y * amp, a.pos.z - 0.01f};
            m.intensity = a.intensity * 0.55f;
            m.size = 0.045f;
            ++mote_count_;
            if (mote_count_ >= show_max_motes + 2 * show_max_strand) return;
        }
    }
}

void BreathShow::shed_sparks(const BreathShowInput& in) {
    using namespace show_detail;
    // the hanging ribbon lets go: every other mote becomes a spark that drifts down and dies on the stone
    for (std::int32_t i = 0; i < mote_count_; ++i) {
        const ShowMote& m = motes_[static_cast<std::size_t>(i)];
        if (m.intensity < 1.0f) continue;   // a grey trail sheds no fire
        const std::uint32_t k = static_cast<std::uint32_t>(i);
        const st::Vec2 at{m.pos.x, m.pos.y};
        // it lets go with a small crack: each mote kicks out a little before it drifts down
        const st::Vec2 v{(noise(k, in.step) - 0.5f) * 1.3f, 0.25f + 0.7f * noise(k + 11u, in.step)};
        add_spark(at, v, m.r, m.g, m.b, ground_under(in.collision, at.x, at.y, in.feet.y));
    }
    mote_count_ = 0;
}

void BreathShow::begin_answer(std::int32_t links, const BreathShowInput& in) {
    ++answers_shown_;
    const std::int32_t which = links >= 16 ? 0 : ((links / 4 - 1) % 3) + 1;   // 1 signs, 2 pigeons, 3 bells, 0 all
    if (which == 1 || which == 0) {
        sign_age_ = 0;
        sign_from_x_ = in.feet.x;
    }
    if (which == 3 || which == 0) bell_age_ = 0;
    if (which == 2 || which == 0) {
        // the pigeons lift off the wall's top behind her (z 1.4 m behind the play plane), ahead and behind
        bird_age_ = 0;
        for (std::int32_t i = 0; i < show_max_birds; ++i) {
            const std::uint32_t k = static_cast<std::uint32_t>(i);
            ShowBird& bd = birds_[static_cast<std::size_t>(i)];
            const float dx = -3.2f + 6.4f * (static_cast<float>(i) + 0.5f) / static_cast<float>(show_max_birds) +
                             0.4f * (show_detail::noise(k, in.step) - 0.5f);
            bd.pos = st::Vec3{in.feet.x + dx, in.feet.y + 2.55f + 0.15f * show_detail::noise(k + 5u, in.step), 0.9f};
            bd.dir = (i % 3 == 0) ? -1.0f : 1.0f;
            bd.wing = show_detail::two_pi * show_detail::noise(k + 9u, in.step);
            bd.on = true;
            bird_v_[static_cast<std::size_t>(i)] = st::Vec2{bd.dir * (0.6f + 0.5f * show_detail::noise(k + 3u, in.step)), 1.6f + 0.6f * show_detail::noise(k + 7u, in.step)};
        }
    }
}

// Sparks drift down (slower than a stone: they are light) and die on the stone.
void BreathShow::step_sparks() {
    for (Spark& s : sparks_) {
        if (!s.on) continue;
        ++s.age;
        if (s.dead_at == 0) {
            s.v.y -= s.fall * st::body_step_dt;
            s.v.x *= 0.985f;
            s.v.y *= 0.985f;
            s.at = s.at + s.v * st::body_step_dt;
            s.at.x += 0.002f * std::sin(0.13f * static_cast<float>(s.age) + s.floor * 7.0f);
            if (s.at.y <= s.floor + 0.02f) {
                s.at.y = s.floor + 0.02f;
                s.dead_at = s.age;
            }
            if (s.age > 900 || (s.fall < 1.0f && s.age > 300)) s.on = false;   // (round 2: a floating ember goes out in 2.5 s: no haze)
        } else if (s.age - s.dead_at > 60) {
            s.on = false;
        }
    }
}

void BreathShow::step(const BreathShowInput& in) {
    using namespace show_detail;
    if (in.breath == nullptr) return;
    const st::BreathState& br = *in.breath;
    // ---- the lamps lit in this breath, in order (a lamp newly lit, or given a new hour, while a breath lives) ----
    if (in.world != nullptr) {
        const std::size_t n = st::min_of(in.world->lamps.size(), lamp_hour_.size());
        for (std::size_t i = 0; i < n; ++i) {
            const st::StrikeLamp& L = in.world->lamps[i];
            const std::int32_t now = L.lit ? L.hour_min : -1;
            if (lamps_seen_ && now >= 0 && now != lamp_hour_[i] && br.alive) {
                bool have = false;
                for (std::int32_t c = 0; c < chain_count_; ++c) have = have || chain_[static_cast<std::size_t>(c)] == static_cast<std::int32_t>(i);
                if (!have && chain_count_ < show_max_chain) chain_[static_cast<std::size_t>(chain_count_++)] = static_cast<std::int32_t>(i);
            }
            lamp_hour_[i] = now;
        }
        lamps_seen_ = true;
    }
    // ---- the breath's events ----
    if (in.breath_events != nullptr) {
        for (std::int32_t i = 0; i < in.breath_events->count; ++i) {
            const st::BreathEvent& e = in.breath_events->items[static_cast<std::size_t>(i)];
            if (e.kind == st::BreathEventKind::Start) {
                chain_count_ = 0;
                hanging_ = false;
                tier_ = 0;
                pulse_age_ = 1000;
            } else if (e.kind == st::BreathEventKind::Link) {
                glow_links_ = e.links;
                link_age_ = 0;
                if (in.strike != nullptr && in.strike->pole.lit) {
                    // the tip spits a few sparks on each link, more and harder the longer the breath
                    float r = 1.0f;
                    float g = 0.6f;
                    float b = 0.3f;
                    hour_colour(in.strike->pole.hour_min, r, g, b);
                    const std::int32_t n = st::clamp_of(4 + e.links / 2, 5, 10);
                    const float hard = 0.9f + 0.18f * static_cast<float>(st::clamp_of(e.links, 1, 8));
                    // pass N: thrown along the pole's travel (a fan of 50 degrees about it), not round the tip
                    st::Vec2 travel = have_tip_ ? in.pole_tip - last_tip_ : st::Vec2{};
                    if (st::length(travel) < 0.004f) travel = st::Vec2{in.vel.x >= 0.0f ? 1.0f : -1.0f, 0.3f};
                    travel = st::normalized(travel);
                    for (std::int32_t s = 0; s < n; ++s) {
                        const std::uint32_t k = static_cast<std::uint32_t>(s) + 200u;
                        const float a = (noise(k, in.step) - 0.5f) * 0.87f;
                        const float sp = hard * (1.0f + 1.4f * noise(k + 40u, in.step));
                        const float ca = std::cos(a);
                        const float sa = std::sin(a);
                        add_spark(in.pole_tip, st::Vec2{(travel.x * ca - travel.y * sa) * sp, (travel.x * sa + travel.y * ca) * sp + 0.5f}, r, g, b,
                                  ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y));
                    }
                }
            } else if (e.kind == st::BreathEventKind::Answer) {
                begin_answer(e.links, in);
                // pass N: the ribbon steps up (4: wider at the root, more embers; 8: a second strand; 12: a third;
                // 16: all of it, brightest), announced by a pulse from its tip to its tail
                tier_ = st::clamp_of(e.links / 4, 1, 4);
                pulse_age_ = 0;
            } else if (e.kind == st::BreathEventKind::End) {
                exhale_size_ = e.links >= 6 ? 3 : (e.links >= 3 ? 2 : 1);
                exhale_age_ = 0;
                exhale_links_ = e.links;
                if (e.links >= 3 && chain_count_ > 0) {
                    swell_count_ = chain_count_;
                    for (std::int32_t c = 0; c < chain_count_; ++c) swell_[static_cast<std::size_t>(c)] = chain_[static_cast<std::size_t>(c)];
                    swell_age_ = 0;
                }
                chain_count_ = 0;
                if (e.links > 0) {
                    hanging_ = true;
                    hang_len_ = br.ribbon;
                    glow_links_ = e.links;
                    // the payoff (round 2): a flash on the stone where she came down, a wave of light down the
                    // hanging ribbon, and from three links a burst from the tip, bigger the longer the breath
                    flash_age_ = 0;
                    flash_links_ = e.links;
                    flash_at_ = in.feet;
                    float r = 1.0f;
                    float g = 0.5f;
                    float b = 0.18f;
                    const bool fire = in.strike != nullptr && in.strike->pole.lit;
                    if (fire) hour_colour(in.strike->pole.hour_min, r, g, b);
                    flash_r_ = r;
                    flash_g_ = g;
                    flash_b_ = b;
                    if (!fire) flash_links_ = 0;
                    if (fire && e.links >= 1 && e.links < 3) {
                        // pass N: the first strike's promise: a small exhale of sparks when she lands, up and out of
                        // the tip, slow, lingering
                        for (std::int32_t s = 0; s < 12; ++s) {
                            const std::uint32_t k = static_cast<std::uint32_t>(s) + 900u;
                            const float a = 3.14159265f * (0.18f + 0.64f * (static_cast<float>(s) + noise(k, in.step)) / 12.0f);
                            const float sp = 0.7f + 1.1f * noise(k + 40u, in.step);
                            add_spark(in.pole_tip, st::Vec2{std::cos(a) * sp, std::sin(a) * sp + 0.3f}, r, g, b,
                                      ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y), 1.1f);
                        }
                    }
                    if (fire && e.links >= 3) {
                        const std::int32_t n = st::clamp_of(6 + 2 * e.links, 12, 36);
                        for (std::int32_t s = 0; s < n; ++s) {
                            const std::uint32_t k = static_cast<std::uint32_t>(s) + 500u;
                            const float a = 3.14159265f * (0.08f + 0.84f * (static_cast<float>(s) + noise(k, in.step)) / static_cast<float>(n));
                            const float sp = 1.6f + 2.2f * noise(k + 40u, in.step);
                            add_spark(in.pole_tip, st::Vec2{std::cos(a) * sp, std::sin(a) * sp}, r, g, b,
                                      ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y));
                        }
                    }
                }
            }
        }
    }
    links_now_ = br.alive ? br.links : 0;
    // ---- the vault ----
    vault_step_ = 0;
    if (in.strike != nullptr && in.strike->phase == st::StrikePhase::Vault) {
        vault_step_ = in.strike->phase_steps;
        if (vault_step_ <= 1) {
            vault_perfect_ = false;
            const float dir = in.strike->vault_vx != 0.0f ? (in.strike->vault_vx > 0.0f ? 1.0f : -1.0f) : (in.vel.x >= 0.0f ? 1.0f : -1.0f);
            vault_point_ = st::Vec2{in.feet.x + dir * 0.9f, in.feet.y};
        }
        const std::int32_t vertical = in.numbers != nullptr ? in.numbers->vault_plant_steps + in.numbers->vault_vertical_step : 20;
        const std::int32_t window = in.numbers != nullptr ? in.numbers->vault_perfect_steps : 5;
        const std::int32_t j = in.strike->vault_jump;
        vault_perfect_ = j >= 0 && j - vertical <= window && vertical - j <= window;
    }
    if (in.strike_events != nullptr) {
        for (std::int32_t i = 0; i < in.strike_events->count; ++i) {
            const st::StrikeEvent& e = in.strike_events->items[static_cast<std::size_t>(i)];
            if ((e.kind == st::StrikeEventKind::Contact || e.kind == st::StrikeEventKind::PlantLatch) && e.point >= 0) begin_hit(e, in);
            if (e.kind == st::StrikeEventKind::VaultPlant) {
                vault_point_ = st::Vec2{e.at.x, e.at.y};
                vault_perfect_ = false;
            } else if (e.kind == st::StrikeEventKind::VaultRelease) {
                release_age_ = 0;
                release_perfect_ = e.perfect;
                // the whip: the bend lets go past straight
                bend_v_ = -(e.perfect ? 9.0f : 6.0f);
                if (e.perfect) {
                    // a burst of sparks at the tip (the body and the pole say "perfect", never a word)
                    float r = 1.0f;
                    float g = 0.8f;
                    float b = 0.5f;
                    if (in.strike != nullptr && in.strike->pole.lit) hour_colour(in.strike->pole.hour_min, r, g, b);
                    for (std::int32_t s = 0; s < 12; ++s) {
                        const float a = two_pi * (static_cast<float>(s) + noise(static_cast<std::uint32_t>(s), in.step)) / 12.0f;
                        const float sp = 1.2f + 1.4f * noise(static_cast<std::uint32_t>(s) + 40u, in.step);
                        add_spark(in.pole_tip, st::Vec2{std::cos(a) * sp, std::sin(a) * sp + 0.8f}, r, g, b,
                                  ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y));
                    }
                }
            }
        }
    }
    // pass N: the hits answer on every step, a hit-stop's too (the ring is the sound made visible: it opens through
    // the freeze)
    for (Hit& h : hits_) {
        if (!h.on) continue;
        ++h.age;
        if (h.age > 120) h.on = false;
    }
    if (pulse_age_ < 1000) ++pulse_age_;
    if (in.frozen) {
        // a hit-stop: only the fire lives (the motes shimmer where they are; round 2: the sparks fly on through it,
        // the contact's sparks would otherwise pile into one white blob at the point)
        step_sparks();
        last_tip_ = in.pole_tip;
        have_tip_ = true;
        build_motes(in, hanging_ ? path_[static_cast<std::size_t>(path_head_)].at : in.pole_tip, hanging_);
        return;
    }
    // ---- the ribbon: the tip's path, each point in the hour of the flame that shed it ----
    if (!hanging_ && (br.alive || br.ribbon > 0.0f)) {
        bool grey = true;
        float r = 0.55f;
        float g = 0.55f;
        float b = 0.55f;
        if (in.strike != nullptr && in.strike->pole.lit) {
            grey = false;
            hour_colour(in.strike->pole.hour_min, r, g, b);
        }
        const PathPoint& last = path_[static_cast<std::size_t>(path_head_)];
        if (path_count_ == 0 || st::length(in.pole_tip - last.at) >= path_spacing) push_path(in.pole_tip, r, g, b, grey);
    } else if (!br.alive && br.ribbon <= 0.0f && !hanging_) {
        path_count_ = 0;
    }
    if (hanging_) {
        // it hangs for the breath's hang, then lets go as sparks
        if (br.ribbon_hang <= 0 || br.alive) {
            build_motes(in, path_[static_cast<std::size_t>(path_head_)].at, true);
            shed_sparks(in);
            hanging_ = false;
            path_count_ = 0;
        } else {
            build_motes(in, path_[static_cast<std::size_t>(path_head_)].at, true);
        }
    } else {
        build_motes(in, in.pole_tip, false);
    }
    step_sparks();
    // ---- pass N: from link 4 on the ribbon sheds embers as it goes, more at each step, and they linger (they float) ----
    if (br.alive && tier_ >= 1 && mote_count_ > 4 && in.strike != nullptr && in.strike->pole.lit) {
        const std::int32_t every = st::max_of(14 - 3 * tier_, 3);
        if (in.step % static_cast<std::uint32_t>(every) == 0u) {
            const std::int32_t i = 2 + static_cast<std::int32_t>(noise(in.step, 77u) * static_cast<float>(st::min_of(mote_count_, show_max_motes) - 3));
            const ShowMote& m = motes_[static_cast<std::size_t>(i)];
            const st::Vec2 at{m.pos.x, m.pos.y};
            add_spark(at, st::Vec2{(noise(in.step, 78u) - 0.5f) * 0.4f, 0.15f + 0.25f * noise(in.step, 79u)}, m.r, m.g, m.b,
                      ground_under(in.collision, at.x, at.y, in.feet.y), 0.45f);
        }
    }
    // ---- round 2: after an exhale, a lit pole that wheels streaks its flame and flings embers off it ----
    {
        const float sp = have_tip_ ? st::length(in.pole_tip - last_tip_) / st::body_step_dt : 0.0f;
        const bool lit = in.strike != nullptr && in.strike->pole.lit;
        const bool after = exhale_age_ < 200 && !br.alive;
        float want = (lit && after) ? st::smoothstep(1.2f, 3.0f, sp) : 0.0f;
        streak_k_ += (want - streak_k_) * 0.25f;
        for (std::int32_t i = show_streak - 1; i > 0; --i) streak_[static_cast<std::size_t>(i)] = streak_[static_cast<std::size_t>(i - 1)];
        streak_[0] = in.pole_tip;
        streak_n_ = st::min_of(streak_n_ + 1, show_streak);
        if (lit) hour_colour(in.strike->pole.hour_min, streak_r_, streak_g_, streak_b_);
        if (want > 0.5f && in.step % 4u == 0u) {
            const st::Vec2 v = have_tip_ ? (in.pole_tip - last_tip_) * (1.0f / st::body_step_dt) : st::Vec2{};
            add_spark(in.pole_tip, st::Vec2{v.x * 0.45f + (noise(in.step, 91u) - 0.5f) * 0.6f, v.y * 0.45f + 0.4f}, streak_r_, streak_g_, streak_b_,
                      ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y), 1.4f);
        }
    }
    last_tip_ = in.pole_tip;
    have_tip_ = true;
    // ---- the answers ----
    if (sign_age_ < 100000) ++sign_age_;
    if (bell_age_ < 100000) ++bell_age_;
    if (swell_age_ < 100000) ++swell_age_;
    if (exhale_age_ < 100000) ++exhale_age_;
    if (release_age_ < 1000) ++release_age_;
    if (link_age_ < 1000) ++link_age_;
    if (flash_age_ < 1000) ++flash_age_;
    if (bird_age_ < 100000) {
        ++bird_age_;
        for (std::int32_t i = 0; i < show_max_birds; ++i) {
            ShowBird& bd = birds_[static_cast<std::size_t>(i)];
            if (!bd.on) continue;
            st::Vec2& v = bird_v_[static_cast<std::size_t>(i)];
            // up off the wall, then they wheel: a turn toward the far side and away, out of the frame
            const float t = static_cast<float>(bird_age_) * st::body_step_dt;
            const float wheel = st::smoothstep(0.5f, 1.6f, t);
            v.x += bd.dir * 2.2f * wheel * st::body_step_dt;
            v.y += (-0.9f * wheel) * st::body_step_dt;
            bd.pos.x += v.x * st::body_step_dt;
            bd.pos.y += v.y * st::body_step_dt;
            bd.pos.z += 0.6f * wheel * st::body_step_dt;
            bd.wing += (t < 0.8f ? 0.62f : 0.42f);
            if (bird_age_ > 480) bd.on = false;
        }
    }
    // ---- heat: links / 8, eased in; it cools over 0.8 s after the exhale ----
    heat_target_ = br.alive ? st::clamp01(static_cast<float>(br.links) / 8.0f) : 0.0f;
    if (heat_target_ > heat_) {
        heat_ = st::min_of(heat_target_, heat_ + st::body_step_dt / 0.25f * 0.5f);
    } else {
        heat_ = st::max_of(heat_target_, heat_ - st::body_step_dt / 0.8f);
    }
    // ---- the pole's bend through the pivot, the whip after the release ----
    {
        float target = 0.0f;
        if (vault_step_ > 0 && in.numbers != nullptr) {
            const float plant = static_cast<float>(in.numbers->vault_plant_steps);
            const float total = static_cast<float>(in.numbers->vault_plant_steps + in.numbers->vault_pivot_steps);
            const float k = static_cast<float>(vault_step_);
            // it loads from the plant, bends deepest a little after the vertical, unloads into the release
            const float load = st::smoothstep(plant - 2.0f, plant + 8.0f, k) * (1.0f - 0.55f * st::smoothstep(total - 8.0f, total, k));
            target = load * (vault_perfect_ ? 0.30f : 0.20f);
            bend_ = st::lerp(bend_, target, 0.35f);
            bend_v_ = 0.0f;
        } else {
            // a spring that overshoots straight (the whip), and settles
            const float w = 38.0f;
            bend_v_ += (-w * w * bend_ - 2.0f * 0.28f * w * bend_v_) * st::body_step_dt;
            bend_ += bend_v_ * st::body_step_dt;
            if (std::fabs(bend_) < 1.0e-4f && std::fabs(bend_v_) < 1.0e-3f) {
                bend_ = 0.0f;
                bend_v_ = 0.0f;
            }
        }
    }
    // ---- the camera's breath (6.3): the dolly from link 3, the frame rising to hold her apex ----
    {
        const float want = 1.0f + 0.02f * static_cast<float>(st::clamp_of(links_now_ - 2, 0, 2));
        dolly_ += (want - dolly_) * 0.02f;
        float rise_target = 0.0f;
        if (links_now_ >= 3 && !in.grounded) {
            apex_hold_ = st::max_of(apex_hold_, in.feet.y);
            rise_target = 1.0f;
        } else if (in.grounded) {
            apex_hold_ = in.feet.y;
        }
        const float k = 1.0f - std::exp(-st::body_step_dt / 0.18f);
        rise_ += (rise_target * 0.55f - rise_) * k;   // the frame lifts up to 0.55 m over the ground she left
        (void)rise_v_;
    }
}

st::Vec2 BreathShow::point_jolt(std::int32_t point) const {
    // pass N round 2: the struck thing jolts the way the pole went, a quick shudder that dies in a quarter of a
    // second (a lantern's head on its shaft, a bell on its bracket, a sign on its rods)
    st::Vec2 j;
    for (const Hit& h : hits_) {
        if (!h.on || h.point != point || h.kind > 2) continue;
        const float t = static_cast<float>(h.age) * st::body_step_dt;
        const float k = std::exp(-t / 0.16f);
        j.x += h.side * 0.075f * std::sin(show_detail::two_pi * 8.0f * t) * k;
        j.y += 0.030f * std::sin(show_detail::two_pi * 11.0f * t + 1.1f) * k;
    }
    return j;
}

float BreathShow::point_swing(const st::StrikeWorld& w, std::int32_t point) const {
    if (point < 0 || static_cast<std::size_t>(point) >= w.points.size()) return 0.0f;
    const st::StrikePoint& p = w.points[static_cast<std::size_t>(point)];
    // pass N: the struck thing's kick, by its kind (a sign kicks round its bracket and rattles back; a bell swings
    // out and shows its mouth; a lantern rocks on its shaft), the way the pole was going
    float kick = 0.0f;
    for (const Hit& h : hits_) {
        if (!h.on || h.point != point) continue;
        const float t = static_cast<float>(h.age) * st::body_step_dt;
        const float tau = show_detail::two_pi;
        if (h.kind == 2) kick += h.side * 0.80f * std::sin(tau * 3.0f * t) * std::exp(-t / 0.45f);
        if (h.kind == 1) kick += h.side * 0.55f * std::sin(tau * 1.25f * t) * std::exp(-t / 1.0f);
        // round 2: the lantern is knocked out on its shaft and swings back through (the juries: "the lamp itself
        // does not shake")
        if (h.kind == 0) kick += h.side * 0.50f * std::sin(tau * 1.35f * t) * std::exp(-t / 0.9f);
    }
    if (p.kind == st::StrikeKind::Sign && sign_age_ < 600) {
        // the wave runs outward from her: 0.09 s a metre
        const float delay = std::fabs(p.at.x - sign_from_x_) * 0.09f / st::body_step_dt;
        const float t = (static_cast<float>(sign_age_) - delay) * st::body_step_dt;
        if (t <= 0.0f) return 0.0f;
        const float side = p.at.x >= sign_from_x_ ? 1.0f : -1.0f;
        return kick + side * 0.42f * std::sin(show_detail::two_pi * 0.95f * t) * std::exp(-t / 0.9f);
    }
    if (p.kind == st::StrikeKind::Bell && bell_age_ < 700) {
        const float t = static_cast<float>(bell_age_) * st::body_step_dt;
        const float grow = st::smoothstep(0.0f, 0.5f, t);
        return kick + 0.30f * grow * std::sin(show_detail::two_pi * 0.8f * t + 0.6f * p.at.x) * std::exp(-t / 1.6f);
    }
    return kick;
}

float BreathShow::lamp_swell(std::int32_t lamp) const {
    using namespace show_detail;
    if (swell_age_ >= 100000) return 0.0f;
    for (std::int32_t i = 0; i < swell_count_; ++i) {
        if (swell_[static_cast<std::size_t>(i)] != lamp) continue;
        const float t = static_cast<float>(swell_age_ - 10 - i * swell_gap) / static_cast<float>(swell_len);
        return bump(t);
    }
    return 0.0f;
}

}  // namespace stdemo
