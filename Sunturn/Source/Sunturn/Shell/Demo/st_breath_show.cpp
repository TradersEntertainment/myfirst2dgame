// st_breath_show.cpp - see st_breath_show.h (feel lab pass M, stage M-2: presentation only).
#include "st_breath_show.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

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

void BreathShow::add_spark(st::Vec2 at, st::Vec2 v, float r, float g, float b, float floor) {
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
        m.intensity = 2.8f * k * k * flick;
    } else {
        m.size = 0.065f;
        m.intensity = 5.0f * flick * (1.0f - 0.35f * st::clamp01(static_cast<float>(s.age) / 120.0f));
    }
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

void BreathShow::build_motes(const BreathShowInput& in, st::Vec2 head, bool hanging) {
    using namespace show_detail;
    mote_count_ = 0;
    shown_len_ = 0.0f;
    const float want = hanging ? hang_len_ : (in.breath != nullptr ? in.breath->ribbon : 0.0f);
    if (want <= 0.0f || path_count_ == 0) return;
    // round 2: the ribbon grows brighter and thicker with every link (the jury: growth must read), its head flares
    // on each link, and at the exhale a wave of light runs down it from the tip to its tail (the chain cashed in)
    const float grow = st::clamp01(static_cast<float>(glow_links_) / 8.0f);
    const float size_k = 0.95f + 0.35f * grow;
    const float int_k = 1.0f + 0.6f * grow;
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
            const float u = next_mote / st::max_of(want, 0.01f);   // 0 at the tip .. 1 at the ribbon's end
            ShowMote& m = motes_[static_cast<std::size_t>(mote_count_)];
            const std::uint32_t k = static_cast<std::uint32_t>(mote_count_);
            const float flick = 0.7f + 0.3f * noise(k * 7u + 3u, in.step / 2u);
            // the motes shimmer and drift a hair off the line (the air they hang in), the more toward the end
            const float jx = (noise(k, in.step / 3u) - 0.5f) * 0.03f * u;
            const float jy = (noise(k + 97u, in.step / 3u) - 0.5f) * 0.03f * u + (hanging ? 0.0f : 0.0f);
            m.pos = st::Vec3{at.x + jx, at.y + jy, -0.21f};
            m.r = p.r;
            m.g = p.g;
            m.b = p.b;
            if (p.grey) {
                m.size = 0.035f;
                m.intensity = 0.30f * (1.0f - 0.6f * u);
            } else {
                float boost = 1.0f + 1.8f * flare * st::max_of(0.0f, 1.0f - u / 0.4f);
                if (hanging) {
                    boost += 0.15f;
                    if (flash_age_ < 40) {
                        const float w = static_cast<float>(flash_age_) / 22.0f;   // the wave's place (0 tip .. 1 tail)
                        const float dw = (u - w) / 0.16f;
                        boost += 2.2f * std::exp(-dw * dw);
                    }
                }
                m.size = st::lerp(0.12f, 0.05f, u) * size_k * (1.0f + 0.12f * (boost - 1.0f));
                m.intensity = st::lerp(7.0f, 2.4f, u) * flick * int_k * boost;
            }
            ++mote_count_;
            shown_len_ = next_mote;
            next_mote += mote_spacing;
        }
        walked += seg;
        prev = p.at;
        if (walked > want) break;
        idx = (idx - 1 + show_path_points) % show_path_points;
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
                    for (std::int32_t s = 0; s < n; ++s) {
                        const std::uint32_t k = static_cast<std::uint32_t>(s) + 200u;
                        const float a = two_pi * (static_cast<float>(s) + noise(k, in.step)) / static_cast<float>(n);
                        const float sp = hard * (0.6f + 0.8f * noise(k + 40u, in.step));
                        add_spark(in.pole_tip, st::Vec2{std::cos(a) * sp, std::sin(a) * sp + 0.5f}, r, g, b,
                                  ground_under(in.collision, in.pole_tip.x, in.pole_tip.y, in.feet.y));
                    }
                }
            } else if (e.kind == st::BreathEventKind::Answer) {
                begin_answer(e.links, in);
            } else if (e.kind == st::BreathEventKind::End) {
                exhale_size_ = e.links >= 6 ? 3 : (e.links >= 3 ? 2 : 1);
                exhale_age_ = 0;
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
    if (in.frozen) {
        // a hit-stop: only the fire lives (the motes shimmer where they are)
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
    // ---- sparks: drift down (slower than a stone: they are light), die on the stone ----
    for (Spark& s : sparks_) {
        if (!s.on) continue;
        ++s.age;
        if (s.dead_at == 0) {
            s.v.y -= 2.6f * st::body_step_dt;
            s.v.x *= 0.985f;
            s.v.y *= 0.985f;
            s.at = s.at + s.v * st::body_step_dt;
            s.at.x += 0.002f * std::sin(0.13f * static_cast<float>(s.age) + s.floor * 7.0f);
            if (s.at.y <= s.floor + 0.02f) {
                s.at.y = s.floor + 0.02f;
                s.dead_at = s.age;
            }
            if (s.age > 600) s.on = false;
        } else if (s.age - s.dead_at > 60) {
            s.on = false;
        }
    }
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

float BreathShow::point_swing(const st::StrikeWorld& w, std::int32_t point) const {
    if (point < 0 || static_cast<std::size_t>(point) >= w.points.size()) return 0.0f;
    const st::StrikePoint& p = w.points[static_cast<std::size_t>(point)];
    if (p.kind == st::StrikeKind::Sign && sign_age_ < 600) {
        // the wave runs outward from her: 0.09 s a metre
        const float delay = std::fabs(p.at.x - sign_from_x_) * 0.09f / st::body_step_dt;
        const float t = (static_cast<float>(sign_age_) - delay) * st::body_step_dt;
        if (t <= 0.0f) return 0.0f;
        const float side = p.at.x >= sign_from_x_ ? 1.0f : -1.0f;
        return side * 0.42f * std::sin(show_detail::two_pi * 0.95f * t) * std::exp(-t / 0.9f);
    }
    if (p.kind == st::StrikeKind::Bell && bell_age_ < 700) {
        const float t = static_cast<float>(bell_age_) * st::body_step_dt;
        const float grow = st::smoothstep(0.0f, 0.5f, t);
        return 0.30f * grow * std::sin(show_detail::two_pi * 0.8f * t + 0.6f * p.at.x) * std::exp(-t / 1.6f);
    }
    return 0.0f;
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
