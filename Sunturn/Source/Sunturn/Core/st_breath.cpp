// st_breath.cpp - see st_breath.h. ACTION A7.1-A7.6, A7.10, A7.12; A2.6; A4.3.
#include "st_breath.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "st_math.h"
#include "st_str.h"

namespace st {

namespace breath_detail {

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

bool standable_phase(const BodyMotion& b) {
    // A7.1: "anything standable" - ground, and the body's own grounded moves on it (a roll, a mantle's climb, a dash
    // along the ground: body_grounded)
    return body_grounded(b) || b.phase == BodyPhase::Mantle;
}

void push(BreathEvents& out, BreathEventKind kind, std::uint32_t step, std::int32_t links, std::int32_t point, Vec2 at,
          BreathEnd why = BreathEnd::None) {
    BreathEvent e;
    e.kind = kind;
    e.step = step;
    e.links = links;
    e.point = point;
    e.at = at;
    e.why = why;
    out.push(e);
}

void clear_breath(BreathState& s) {
    s.alive = false;
    s.links = 0;
    s.visited_count = 0;
    s.visited.fill(0);
    s.stretch_linked = false;
    s.window = false;
    s.window_from = 0;
    s.window_steps = 0;
    s.holding = false;
    s.vaulting = false;
    s.started = 0;
    s.answered = 0;
}

void start_breath(BreathState& s, StrikeState& strike, std::uint32_t step, Vec2 at, BreathEvents& out) {
    clear_breath(s);
    s.alive = true;
    s.started = step;
    strike_end_breath(strike);   // a fresh breath begins with no hitch memory (A2.6)
    push(out, BreathEventKind::Start, step, 0, -1, at);
}

// The thing a link event touched (its key in the visited set), or false when the event links nothing.
bool link_key(const StrikeEvent& e, const StrikeState& strike, std::int32_t& key) {
    if (!breath_event_links(e)) return false;
    if (e.point >= 0) {
        key = e.point;
        return true;
    }
    if (e.target == StrikeTargetKind::Karalti && strike.last_choice.karalti >= 0) {
        key = -2 - strike.last_choice.karalti;   // karaltilar never share a key with a point
        return true;
    }
    return false;
}

struct Fnv {
    std::uint64_t h = 1469598103934665603ull;
    void byte(std::uint8_t b) {
        h ^= b;
        h *= 1099511628211ull;
    }
    void u32(std::uint32_t v) {
        for (std::int32_t i = 0; i < 4; ++i) byte(static_cast<std::uint8_t>((v >> (8 * i)) & 0xffu));
    }
    void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
    void b(bool v) { byte(v ? 1u : 0u); }
    void f(float v) {
        std::uint32_t u = 0;
        std::memcpy(&u, &v, sizeof u);
        u32(u);
    }
};

void put_hex32(std::string& out, float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    constexpr char digits[] = "0123456789abcdef";
    for (std::int32_t i = 7; i >= 0; --i) out += digits[(u >> (4 * i)) & 0xfu];
}

}  // namespace breath_detail

void init_breath(BreathState& s) { s = BreathState{}; }

bool breath_visited(const BreathState& s, std::int32_t point) {
    for (std::int32_t i = 0; i < s.visited_count && i < breath_max_visited; ++i) {
        if (s.visited[breath_detail::idx(i)] == point) return true;
    }
    return false;
}

bool breath_event_links(const StrikeEvent& e) {
    // A7.2: a sweep on a port (a dry tock and a refusal included), on iron, a bell, a sign, a right-hour lift on a
    // karalti, a plant resolve. A vault, a cap, a whiff, a check-swing and a wrong-hour pass add nothing.
    if (e.kind == StrikeEventKind::PlantResolve || e.kind == StrikeEventKind::Refuse) return true;
    if (e.kind != StrikeEventKind::Contact) return false;
    return e.contact != StrikeContact::None && e.contact != StrikeContact::KaraltiWrongHour;
}

float breath_ribbon_length(const FeelStrike& p, std::int32_t links) {
    if (links <= 0) return 0.0f;
    return min_of(static_cast<float>(links) * p.ribbon_per_link, p.ribbon_max);
}

void end_breath(BreathState& s, BodyMotion& body, StrikeState& strike, const FeelStrike& p, BreathEnd why,
                std::uint32_t step, BreathEvents& out) {
    if (!s.alive) return;
    breath_detail::push(out, BreathEventKind::End, step, s.links, -1, body.pos, why);
    if (s.links > 0) {
        ++s.breaths;
        s.last_links = s.links;
    }
    breath_detail::clear_breath(s);
    strike_end_breath(strike);   // A2.6: the hitch memory ends with the breath
    // A7.6: everything returns over breath_return_steps after the exhale; the ribbon hangs as long
    s.return_from = s.cap_bonus;
    s.return_left = p.breath_return_steps;
    s.ribbon_hang = p.breath_return_steps;
    if (s.ribbon_hang <= 0) s.ribbon = 0.0f;
}

void step_breath(BreathState& s, BodyMotion& body, const BodyEvents& body_events, const StrikeEvents& strike_events,
                 StrikeState& strike, const FeelBody& bp, const FeelStrike& p, BreathEvents& out) {
    using breath_detail::push;
    out.clear();
    const std::uint32_t step = body.step;
    const bool ground_now = breath_detail::standable_phase(body);
    bool ended_now = false;
    auto finish = [&](BreathEnd why) {
        if (!s.alive) return;
        end_breath(s, body, strike, p, why, step, out);
        ended_now = true;
    };

    // A7.5 / A14.2: a void cut places her again: the breath ends
    bool cut = body.phase == BodyPhase::VoidCut;
    for (std::int32_t i = 0; i < body_events.count && i < body_max_events; ++i) {
        const BodyEventKind k = body_events.items[breath_detail::idx(i)].kind;
        if (k == BodyEventKind::VoidCut || k == BodyEventKind::Respawned) cut = true;
    }
    if (cut) finish(BreathEnd::VoidCut);

    // A7.1 / A7.4: her feet leave standable ground
    if (!cut && s.on_ground && !ground_now) {
        if (s.alive) {
            const bool in_window = s.window && step - s.window_from <= static_cast<std::uint32_t>(max_of(0, s.window_steps));
            if (in_window || s.holding || s.vaulting) {
                push(out, BreathEventKind::Kept, step, s.links, -1, body.pos);
                s.window = false;
                s.holding = false;
                s.vaulting = false;
                s.stretch_linked = false;
            } else {
                finish(BreathEnd::Landed);
            }
        }
        if (!s.alive) breath_detail::start_breath(s, strike, step, body.pos, out);
    }

    // A7.2 / A7.3 links (this step's connects, in order); A7.7 the answer at every completed fourth
    if (s.alive) {
        for (std::int32_t i = 0; i < strike_events.count && i < strike_max_events; ++i) {
            const StrikeEvent& e = strike_events.items[breath_detail::idx(i)];
            if (e.kind == StrikeEventKind::VaultPlant && s.window && !s.holding &&
                step - s.window_from <= static_cast<std::uint32_t>(max_of(0, s.window_steps))) {
                s.vaulting = true;   // A4.3 / A7.4: a vault begun inside the window bridges the landing
            }
            std::int32_t key = 0;
            if (!breath_detail::link_key(e, strike, key)) continue;
            if (breath_visited(s, key)) {
                push(out, BreathEventKind::Repeat, step, s.links, key, e.at);
                continue;
            }
            if (s.visited_count < breath_max_visited) {
                s.visited[breath_detail::idx(s.visited_count)] = key;
                ++s.visited_count;
            }
            ++s.links;
            if (!ground_now) s.stretch_linked = true;
            push(out, BreathEventKind::Link, step, s.links, key, e.at);
            const std::int32_t every = max_of(1, p.breath_answer_every);
            if (s.links % every == 0 && s.links > s.answered) {
                s.answered = s.links;
                push(out, BreathEventKind::Answer, step, s.links, key, e.at);
            }
        }
    }

    // A7.4 landings: kept by a link in the stretch before; a roll (and a mantle's climb) holds it
    if (s.alive && !s.on_ground && ground_now) {
        if (body.phase == BodyPhase::Roll) {
            s.holding = true;   // "a roll keeps the breath alive for its whole length plus 24 steps"
        } else if (s.stretch_linked) {
            if (body.phase == BodyPhase::Mantle) {
                s.holding = true;
            } else {
                s.window = true;
                s.window_from = step;
                s.window_steps = p.breath_step_steps;
            }
        } else {
            finish(BreathEnd::Landed);   // A7.5: no link before it: it ends at once
        }
    }
    if (s.alive && ground_now && s.holding && body.phase == BodyPhase::Grounded) {
        s.holding = false;   // the roll or the climb is over: the step's window counts from here
        s.window = true;
        s.window_from = step;
        s.window_steps = p.breath_roll_keep_steps;   // a roll: its whole length plus 24 (a mantle's climb: the same)
        s.stretch_linked = true;
    }
    if (s.vaulting && strike.phase != StrikePhase::Vault && ground_now) s.vaulting = false;   // put away unflown
    if (s.alive && ground_now && !s.holding && !s.vaulting) {
        if (!s.window || step - s.window_from > static_cast<std::uint32_t>(max_of(0, s.window_steps))) {
            finish(BreathEnd::Landed);   // A7.5: lands and does not step
        }
    }
    s.on_ground = ground_now;

    // A7.6 the run cap's growth on top of the body's present cap, and its return after the exhale
    if (s.return_left > 0 && !ended_now) --s.return_left;
    const float len = static_cast<float>(max_of(1, p.breath_return_steps));
    const float returning = s.return_left > 0 ? s.return_from * static_cast<float>(s.return_left) / len : 0.0f;
    s.cap_bonus = s.alive ? max_of(run_cap_bonus_for_links(bp, s.links), returning) : returning;
    body.run_cap_bonus = s.cap_bonus;

    // presentation: the ribbon (A7.6)
    if (s.alive) {
        s.ribbon = breath_ribbon_length(p, s.links);
        s.ribbon_hang = 0;
    } else if (s.ribbon_hang > 0 && !ended_now) {
        --s.ribbon_hang;
        if (s.ribbon_hang == 0) s.ribbon = 0.0f;
    }
}

void breath_link_external(BreathState& s, BodyMotion& body, std::int32_t key, Vec2 at, bool airborne, const FeelBody& bp,
                          const FeelStrike& p, BreathEvents& out) {
    using breath_detail::push;
    if (!s.alive || !airborne) return;   // REWORK 15.11: grounded hits are never links
    const std::uint32_t step = body.step;
    if (breath_visited(s, key)) {
        push(out, BreathEventKind::Repeat, step, s.links, key, at);   // A7.3: the same thing again
        return;
    }
    if (s.visited_count < breath_max_visited) {
        s.visited[breath_detail::idx(s.visited_count)] = key;
        ++s.visited_count;
    }
    ++s.links;
    s.stretch_linked = true;
    push(out, BreathEventKind::Link, step, s.links, key, at);
    const std::int32_t every = max_of(1, p.breath_answer_every);
    if (s.links % every == 0 && s.links > s.answered) {
        s.answered = s.links;
        push(out, BreathEventKind::Answer, step, s.links, key, at);
    }
    // A7.6: the run cap grows with the count, as step_breath computes it (the return, if one is still running, under it)
    const float len = static_cast<float>(max_of(1, p.breath_return_steps));
    const float returning = s.return_left > 0 ? s.return_from * static_cast<float>(s.return_left) / len : 0.0f;
    s.cap_bonus = max_of(run_cap_bonus_for_links(bp, s.links), returning);
    body.run_cap_bonus = s.cap_bonus;
    s.ribbon = breath_ribbon_length(p, s.links);
    s.ribbon_hang = 0;
}

std::string_view breath_event_name(BreathEventKind k) {
    switch (k) {
        case BreathEventKind::Start: return "start";
        case BreathEventKind::Link: return "link";
        case BreathEventKind::Repeat: return "repeat";
        case BreathEventKind::Answer: return "answer";
        case BreathEventKind::Kept: return "kept";
        case BreathEventKind::End: return "end";
    }
    return "?";
}

std::string_view breath_end_name(BreathEnd e) {
    switch (e) {
        case BreathEnd::None: return "none";
        case BreathEnd::Landed: return "landed";
        case BreathEnd::Hands: return "hands";
        case BreathEnd::Placed: return "placed";
        case BreathEnd::VoidCut: return "void_cut";
    }
    return "?";
}

void append_breath_trace(std::string& out, const BreathState& s, const BreathEvents& ev) {
    out += "breath ";
    out += s.alive ? 'A' : '-';
    out += ' ';
    append_int(out, s.links);
    out += ' ';
    out += s.window ? 'w' : '-';
    out += s.holding ? 'h' : '-';
    out += s.vaulting ? 'v' : '-';
    out += ' ';
    breath_detail::put_hex32(out, s.cap_bonus);
    for (std::int32_t i = 0; i < ev.count && i < breath_max_events; ++i) {
        const BreathEvent& e = ev.items[breath_detail::idx(i)];
        out += ' ';
        out += breath_event_name(e.kind);
        out += ':';
        append_int(out, e.links);
        out += ':';
        append_int(out, e.point);
        if (e.kind == BreathEventKind::End) {
            out += ':';
            out += breath_end_name(e.why);
        }
    }
    out += '\n';
}

std::uint64_t breath_digest(const BreathState& s) {
    breath_detail::Fnv h;
    h.b(s.alive);
    h.i32(s.links);
    h.i32(s.visited_count);
    for (std::int32_t i = 0; i < s.visited_count && i < breath_max_visited; ++i) h.i32(s.visited[breath_detail::idx(i)]);
    h.b(s.on_ground);
    h.b(s.stretch_linked);
    h.b(s.window);
    h.u32(s.window_from);
    h.i32(s.window_steps);
    h.b(s.holding);
    h.b(s.vaulting);
    h.u32(s.started);
    h.i32(s.answered);
    h.f(s.cap_bonus);
    h.f(s.return_from);
    h.i32(s.return_left);
    return h.h;
}

}  // namespace st
