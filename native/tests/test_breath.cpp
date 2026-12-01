// test_breath.cpp - the breath (Core/st_breath, ACTION A7.1-A7.6, A7.10, A7.12; A2.6) and the vault
// (Core/st_strike, ACTION A4, 2.5's vault row), pass M stage M-1. Every test is named by its rule.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <string>
#include <vector>

#include "st_body.h"
#include "st_breath.h"
#include "st_feel.h"
#include "st_math.h"
#include "st_str.h"
#include "st_strike.h"
#include "st_strike_events.h"
#include "st_test.h"

using namespace st;

namespace breath_test {

Collision flat() {
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-200.0f, 0.0f};
    g.b = Vec2{400.0f, 0.0f};
    g.safe = true;
    c.segments.push_back(g);
    return c;
}

// A 3 m high terrace west of x 0 and the floor east of it (the roll's walk-off).
Collision terrace() {
    Collision c;
    CollisionSegment top;
    top.a = Vec2{-200.0f, 3.0f};
    top.b = Vec2{0.0f, 3.0f};
    top.safe = true;
    c.segments.push_back(top);
    CollisionSegment wall;
    wall.a = Vec2{0.0f, 3.0f};
    wall.b = Vec2{0.0f, 0.0f};
    c.segments.push_back(wall);
    CollisionSegment floor;
    floor.a = Vec2{0.0f, 0.0f};
    floor.b = Vec2{400.0f, 0.0f};
    floor.safe = true;
    c.segments.push_back(floor);
    return c;
}

BodyInput none() { return BodyInput{}; }

BodyInput run(float move = 1.0f) {
    BodyInput in;
    in.move = move;
    return in;
}

BodyInput jump(float move = 0.0f) {
    BodyInput in;
    in.move = move;
    in.jump_pressed = true;
    in.jump_held = true;
    return in;
}

BodyInput strike(float move = 0.0f, bool down = false) {
    BodyInput in;
    in.move = move;
    in.down = down;
    in.strike_pressed = true;
    in.strike_held = true;
    return in;
}

StrikeEvent contact_on(std::int32_t point, StrikeContact c = StrikeContact::Iron) {
    StrikeEvent e;
    e.kind = StrikeEventKind::Contact;
    e.target = StrikeTargetKind::Iron;
    e.contact = c;
    e.point = point;
    e.airborne = true;
    return e;
}

StrikeEvent event_of(StrikeEventKind k, std::int32_t point = -1) {
    StrikeEvent e;
    e.kind = k;
    e.point = point;
    return e;
}

struct Rig {
    FeelStrike p;
    BodyTuning bt;
    Collision c;
    BodyMotion b;
    StrikeWorld w;
    StrikeState s;
    BreathState br;
    BodyEvents bev;
    StrikeEvents sev;
    BreathEvents brev;
    std::vector<BreathEvent> log;
    std::vector<StrikeEvent> slog;
    Rig() : bt(derive_body_tuning(FeelBody{})), c(flat()) {}
    void place(float x, float y) {
        place_body(b, Vec2{x, y}, bt, c);
        init_strike(s, w);
        init_breath(br);
    }
    // One step of the whole chain: the vault's input filter, the body, the strike, the breath.
    void step(BodyInput in) {
        strike_filter_input(s, in);
        step_body(b, in, bt, c, bev);
        step_strike(s, b, in, bt, p, w, bev, sev, &c);
        step_breath(br, b, bev, sev, s, bt.p, p, brev);
        keep();
    }
    // The body and the breath only, with strike events made up by the test (the breath's rules alone).
    void step_with(const BodyInput& in, std::initializer_list<StrikeEvent> made) {
        step_body(b, in, bt, c, bev);
        sev.clear();
        for (const StrikeEvent& e : made) sev.push(e);
        step_breath(br, b, bev, sev, s, bt.p, p, brev);
        keep();
    }
    void keep() {
        for (std::int32_t i = 0; i < brev.count; ++i) log.push_back(brev.items[static_cast<std::size_t>(i)]);
        for (std::int32_t i = 0; i < sev.count; ++i) slog.push_back(sev.items[static_cast<std::size_t>(i)]);
    }
    bool had(BreathEventKind k) const {
        for (std::int32_t i = 0; i < brev.count; ++i) {
            if (brev.items[static_cast<std::size_t>(i)].kind == k) return true;
        }
        return false;
    }
    bool had_strike(StrikeEventKind k) const {
        for (std::int32_t i = 0; i < sev.count; ++i) {
            if (sev.items[static_cast<std::size_t>(i)].kind == k) return true;
        }
        return false;
    }
    const StrikeEvent* strike_event(StrikeEventKind k) const {
        for (std::int32_t i = 0; i < sev.count; ++i) {
            if (sev.items[static_cast<std::size_t>(i)].kind == k) return &sev.items[static_cast<std::size_t>(i)];
        }
        return nullptr;
    }
    bool took_off(TakeoffKind kind) const {
        for (std::int32_t i = 0; i < bev.count; ++i) {
            const BodyEvent& e = bev.items[static_cast<std::size_t>(i)];
            if (e.kind == BodyEventKind::TookOff && e.detail == static_cast<std::uint8_t>(kind)) return true;
        }
        return false;
    }
    std::int32_t logged(BreathEventKind k) const {
        std::int32_t n = 0;
        for (const BreathEvent& e : log) n += e.kind == k ? 1 : 0;
        return n;
    }
    // Steps with `in` until she is on the ground (Grounded or Roll); returns the steps taken, -1 if never.
    std::int32_t until_grounded(const BodyInput& in, std::int32_t limit = 600) {
        for (std::int32_t n = 1; n <= limit; ++n) {
            step(in);
            if (body_grounded(b)) return n;
        }
        return -1;
    }
    std::int32_t until_grounded_with(const BodyInput& in, std::int32_t limit = 600) {
        for (std::int32_t n = 1; n <= limit; ++n) {
            step_with(in, {});
            if (body_grounded(b)) return n;
        }
        return -1;
    }
    // After a launch: the highest feet until vy <= 0.
    float apex_after(const BodyInput& in) {
        float top = b.pos.y;
        for (std::int32_t n = 0; n < 600; ++n) {
            step(in);
            top = max_of(top, b.pos.y);
            if (b.vel.y <= 0.0f && n > 2) break;
        }
        return top;
    }
    // Runs right from a stand to full speed on flat ground.
    void run_up(std::int32_t steps = 90) {
        for (std::int32_t n = 0; n < steps; ++n) step(run());
    }
};

// A vault from full run: the press on vault step 1, the jump pressed on vault step `jump_at` (0: never).
// Returns the vault step she left the ground on (0: never), the release's grade and the apex.
struct VaultResult {
    std::int32_t left_on = 0;
    std::int32_t tick_on = 0;
    bool released = false;
    bool perfect = false;
    float apex = 0.0f;
    float vx = 0.0f;
    float plant_vx = 0.0f;
    bool grounded_until_release = true;
};

VaultResult vault_with_jump_at(std::int32_t jump_at) {
    Rig r;
    r.place(0.0f, 0.0f);
    r.run_up();
    VaultResult out;
    out.plant_vx = r.b.vel.x;
    r.step(strike(1.0f, true));
    if (!r.had_strike(StrikeEventKind::VaultPlant)) return out;
    for (std::int32_t k = 2; k <= 40; ++k) {
        BodyInput in = run();
        if (k == jump_at) {
            in.jump_pressed = true;
            in.jump_held = true;
        }
        r.step(in);
        if (r.had_strike(StrikeEventKind::VaultTick)) out.tick_on = k;
        if (const StrikeEvent* e = r.strike_event(StrikeEventKind::VaultRelease)) {
            out.released = true;
            out.perfect = e->perfect;
            out.left_on = r.took_off(TakeoffKind::Launch) ? k : 0;
            out.vx = r.b.vel.x;
            out.apex = r.apex_after(run());
            break;
        }
        if (r.b.phase != BodyPhase::Grounded) out.grounded_until_release = false;
    }
    return out;
}

}  // namespace breath_test

using breath_test::Rig;

// ---- A7.2 / A7.3 links ----

ST_TEST(breath_A7_2_links_count_only_different_things) {
    Rig r;
    r.place(0.0f, 20.0f);   // in the air
    r.step_with(breath_test::none(), {});
    ST_EXPECT(r.had(BreathEventKind::Start));   // A7.1: her feet are off anything standable
    ST_EXPECT(r.br.alive && r.br.links == 0);
    r.step_with(breath_test::none(), {breath_test::contact_on(3)});
    ST_EXPECT(r.br.links == 1);
    r.step_with(breath_test::none(), {breath_test::contact_on(5, StrikeContact::Bell)});
    ST_EXPECT(r.br.links == 2);
    // a plant resolve and a refusal are links; a whiff, a wrong-hour pass, a cap, a check-swing and the vault are not
    StrikeEvent plant = breath_test::event_of(StrikeEventKind::PlantResolve, 7);
    r.step_with(breath_test::none(), {plant, breath_test::event_of(StrikeEventKind::Refuse, 9)});
    ST_EXPECT(r.br.links == 4);
    r.step_with(breath_test::none(), {breath_test::event_of(StrikeEventKind::Whiff), breath_test::contact_on(11, StrikeContact::KaraltiWrongHour),
                                       breath_test::event_of(StrikeEventKind::Cap), breath_test::event_of(StrikeEventKind::CheckSwing),
                                       breath_test::event_of(StrikeEventKind::VaultPlant), breath_test::event_of(StrikeEventKind::VaultRelease),
                                       breath_test::event_of(StrikeEventKind::Hitch, 12)});
    ST_EXPECT(r.br.links == 4);
    // a dry tock, a copy and a give on ports are links (each a different port)
    r.step_with(breath_test::none(), {breath_test::contact_on(20, StrikeContact::DryTock), breath_test::contact_on(21, StrikeContact::PoleTakesCopy),
                                       breath_test::contact_on(22, StrikeContact::FlameGives)});
    ST_EXPECT(r.br.links == 7);
}

ST_TEST(breath_A7_3_repeated_target_adds_none) {
    Rig r;
    r.place(0.0f, 20.0f);
    r.step_with(breath_test::none(), {breath_test::contact_on(3)});
    r.step_with(breath_test::none(), {breath_test::contact_on(3)});
    ST_EXPECT(r.br.links == 1);
    ST_EXPECT(r.had(BreathEventKind::Repeat));
    // the same point by another verb (a plant on the iron it rang) is the same thing
    r.step_with(breath_test::none(), {breath_test::event_of(StrikeEventKind::PlantResolve, 3)});
    ST_EXPECT(r.br.links == 1);
    r.step_with(breath_test::none(), {breath_test::contact_on(4)});
    ST_EXPECT(r.br.links == 2);
    ST_EXPECT(breath_visited(r.br, 3) && breath_visited(r.br, 4) && !breath_visited(r.br, 5));
}

ST_TEST(breath_A7_7_answer_at_4_8_12_16_only) {
    Rig r;
    r.place(0.0f, 200.0f);
    std::vector<std::int32_t> answers;
    for (std::int32_t i = 0; i < 18; ++i) {
        r.step_with(breath_test::none(), {breath_test::contact_on(i)});
        r.step_with(breath_test::none(), {breath_test::contact_on(i)});   // a repeat never answers
    }
    for (const BreathEvent& e : r.log) {
        if (e.kind == BreathEventKind::Answer) answers.push_back(e.links);
    }
    ST_EXPECT(r.br.links == 18);
    ST_EXPECT(answers.size() == 4u);
    if (answers.size() == 4u) ST_EXPECT(answers[0] == 4 && answers[1] == 8 && answers[2] == 12 && answers[3] == 16);
    ST_EXPECT(r.logged(BreathEventKind::Answer) == 4);
}

// ---- A7.4 the step, A7.5 the end ----

namespace breath_test {
// Starts in the air 1.2 m above flat ground, links one thing, lands (light), stays k-1 steps and jumps on
// the k-th step after the landing step. Returns the take-off step - landing step, and whether the breath was
// kept (true) or ended and a new one began (false).
struct StepResult {
    std::int32_t took_off_after = -1;
    bool kept = false;
    bool ended = false;
    std::int32_t links_after = -1;
};
StepResult land_and_jump_after(std::int32_t k, bool link) {
    Rig r;
    r.place(0.0f, 1.2f);
    if (link) {
        r.step_with(none(), {contact_on(1)});
    } else {
        r.step_with(none(), {});
    }
    StepResult out;
    if (r.until_grounded_with(none()) < 0) return out;
    const std::uint32_t landed = r.b.step;
    if (!link) {
        out.ended = r.had(BreathEventKind::End);   // no link before it: it dies on the landing step
        return out;
    }
    while (r.b.step + 1u < landed + static_cast<std::uint32_t>(k)) {
        r.step_with(none(), {});
        if (r.had(BreathEventKind::End)) out.ended = true;
    }
    r.step_with(jump(), {});
    if (r.took_off(TakeoffKind::Jump)) out.took_off_after = static_cast<std::int32_t>(r.b.step - landed);
    out.kept = r.had(BreathEventKind::Kept);
    if (r.had(BreathEventKind::End)) out.ended = true;
    out.links_after = r.br.links;
    return out;
}
}  // namespace breath_test

ST_TEST(breath_A7_4_landing_survives_rejump_at_24_dies_at_25) {
    const breath_test::StepResult a = breath_test::land_and_jump_after(24, true);
    ST_EXPECT(a.took_off_after == 24);
    ST_EXPECT(a.kept && !a.ended);
    ST_EXPECT(a.links_after == 1);   // the step adds no link and keeps the one
    const breath_test::StepResult b = breath_test::land_and_jump_after(25, true);
    ST_EXPECT(b.took_off_after == 25);
    ST_EXPECT(!b.kept && b.ended);
    ST_EXPECT(b.links_after == 0);   // a new breath
    const breath_test::StepResult c = breath_test::land_and_jump_after(3, true);
    ST_EXPECT(c.took_off_after == 3 && c.kept && !c.ended);
}

ST_TEST(breath_A7_4_without_a_link_it_dies_at_once) {
    const breath_test::StepResult a = breath_test::land_and_jump_after(1, false);
    ST_EXPECT(a.ended);
}

ST_TEST(breath_A7_5_ends_when_she_lands_and_does_not_step) {
    Rig r;
    r.place(0.0f, 1.2f);
    r.step_with(breath_test::none(), {breath_test::contact_on(1)});
    ST_EXPECT(r.until_grounded_with(breath_test::none()) > 0);
    const std::uint32_t landed = r.b.step;
    std::uint32_t ended_at = 0;
    for (std::int32_t n = 0; n < 60 && ended_at == 0; ++n) {
        r.step_with(breath_test::none(), {});
        if (r.had(BreathEventKind::End)) ended_at = r.b.step;
    }
    ST_EXPECT(ended_at == landed + 25u);
    ST_EXPECT(!r.br.alive && r.br.last_links == 1 && r.br.breaths == 1);
    // A7.10: nothing is lost: the end only returns (no state carries a count forward)
    ST_EXPECT(r.br.links == 0 && r.br.visited_count == 0);
}

ST_TEST(breath_A7_5_her_hands_end_it) {
    Rig r;
    r.place(0.0f, 20.0f);
    r.step_with(breath_test::none(), {breath_test::contact_on(1)});
    BreathEvents ev;
    end_breath(r.br, r.b, r.s, r.p, BreathEnd::Hands, r.b.step, ev);
    ST_EXPECT(ev.count == 1 && ev.items[0].kind == BreathEventKind::End && ev.items[0].why == BreathEnd::Hands);
    ST_EXPECT(ev.items[0].links == 1 && !r.br.alive);
}

ST_TEST(breath_A7_4_a_roll_keeps_the_breath) {
    Rig r;
    r.c = breath_test::terrace();
    r.place(-6.0f, 3.0f);
    r.run_up(80);   // runs off the 3 m terrace at full speed (a walk-off starts the breath)
    std::int32_t guard = 0;
    while (r.b.phase != BodyPhase::Airborne && guard++ < 200) r.step(breath_test::run());
    ST_EXPECT(r.br.alive);
    r.step_with(breath_test::run(), {breath_test::contact_on(1)});
    ST_EXPECT(r.br.links == 1);
    guard = 0;
    while (r.b.phase == BodyPhase::Airborne && guard++ < 300) r.step_with(breath_test::run(), {});
    ST_EXPECT(r.b.phase == BodyPhase::Roll);
    ST_EXPECT(r.br.alive && r.br.holding);
    // through the whole roll
    guard = 0;
    while (r.b.phase == BodyPhase::Roll && guard++ < 100) {
        r.step_with(breath_test::run(), {});
        ST_EXPECT(r.br.alive);
    }
    const std::uint32_t rolled = r.b.step;   // the first step on her feet again
    // plus 24 steps: alive on the 24th, ended on the 25th
    std::uint32_t ended_at = 0;
    for (std::int32_t n = 0; n < 40 && ended_at == 0; ++n) {
        r.step_with(breath_test::none(), {});
        if (r.had(BreathEventKind::End)) ended_at = r.b.step;
    }
    ST_EXPECT(ended_at == rolled + 25u);
}

ST_TEST(breath_A7_4_a_roll_cancelled_by_a_jump_keeps_the_breath) {
    Rig r;
    r.c = breath_test::terrace();
    r.place(-6.0f, 3.0f);
    r.run_up(80);
    std::int32_t guard = 0;
    while (r.b.phase != BodyPhase::Airborne && guard++ < 200) r.step(breath_test::run());
    guard = 0;
    while (r.b.phase == BodyPhase::Airborne && guard++ < 300) r.step_with(breath_test::run(), {});
    ST_EXPECT(r.b.phase == BodyPhase::Roll);
    for (std::int32_t n = 0; n < 12; ++n) r.step_with(breath_test::run(), {});
    r.step_with(breath_test::jump(1.0f), {});
    ST_EXPECT(r.b.phase == BodyPhase::Airborne);
    ST_EXPECT(r.had(BreathEventKind::Kept) && !r.had(BreathEventKind::End));
}

// ---- A2.6 the hitch memory ends with the breath ----

ST_TEST(breath_A2_6_hitch_memory_ends_with_the_breath) {
    Rig r;
    add_bell(r.w, "bell", Vec2{0.9f, 2.4f});
    r.place(0.0f, 0.0f);
    auto jump_and_strike = [&r]() {
        r.step(breath_test::jump());
        for (std::int32_t n = 0; n < 4; ++n) r.step(BodyInput{});
        r.step(breath_test::strike());
        bool contact = false;
        bool hitch = false;
        for (std::int32_t n = 0; n < 14; ++n) {
            r.step(BodyInput{});
            contact = contact || r.had_strike(StrikeEventKind::Contact);
            hitch = hitch || r.had_strike(StrikeEventKind::Hitch);
        }
        return std::pair<bool, bool>(contact, hitch);
    };
    const std::pair<bool, bool> first = jump_and_strike();
    ST_EXPECT(first.first && first.second);
    ST_EXPECT(r.br.links == 1);
    ST_EXPECT(r.until_grounded(breath_test::none()) > 0);
    for (std::int32_t n = 0; n < 5; ++n) r.step(breath_test::none());
    // re-jump inside the step: the same breath; the same bell rings but gives no second hitch
    const std::pair<bool, bool> second = jump_and_strike();
    ST_EXPECT(second.first && !second.second);
    ST_EXPECT(r.br.alive && r.br.links == 1);
    ST_EXPECT(r.until_grounded(breath_test::none()) > 0);
    for (std::int32_t n = 0; n < 40; ++n) r.step(breath_test::none());
    ST_EXPECT(!r.br.alive);
    // a new breath: the bell hitches again
    const std::pair<bool, bool> third = jump_and_strike();
    ST_EXPECT(third.first && third.second);
}

// ---- A7.6 power in the body ----

ST_TEST(breath_A7_6_run_cap_growth_per_link_and_ceiling) {
    const FeelBody bp;
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 0), 0.0f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 1), 0.15f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 4), 0.60f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 5), 0.675f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 8), 0.90f, 1e-6);
    ST_EXPECT_NEAR(run_cap_bonus_for_links(bp, 16), 0.90f, 1e-6);   // 2.3: at most +0.9 (5.7 m/s)
    Rig r;
    r.place(0.0f, 200.0f);
    const float expect[] = {0.15f, 0.30f, 0.45f, 0.60f, 0.675f, 0.75f, 0.825f, 0.90f, 0.90f, 0.90f};
    for (std::int32_t i = 0; i < 10; ++i) {
        r.step_with(breath_test::none(), {breath_test::contact_on(i)});
        ST_EXPECT_NEAR(r.b.run_cap_bonus, expect[i], 1e-5);
    }
    // the return over 0.6 s (72 steps) after the exhale, on top of the body's present cap
    BreathEvents ev;
    end_breath(r.br, r.b, r.s, r.p, BreathEnd::Hands, r.b.step, ev);
    for (std::int32_t n = 1; n <= 72; ++n) {
        r.step_with(breath_test::none(), {});
        ST_EXPECT_NEAR(r.b.run_cap_bonus, 0.9f * static_cast<float>(72 - n) / 72.0f, 1e-5);
    }
    ST_EXPECT(r.b.run_cap_bonus == 0.0f);
}

ST_TEST(breath_A7_6_the_body_runs_at_the_grown_cap) {
    Rig r;
    r.place(0.0f, 0.0f);
    r.run_up(90);
    ST_EXPECT_NEAR(r.b.vel.x, r.bt.p.run_speed, 1e-3);
    r.b.run_cap_bonus = run_cap_bonus_for_links(r.bt.p, 8);
    for (std::int32_t n = 0; n < 30; ++n) step_body(r.b, breath_test::run(), r.bt, r.c, r.bev);
    ST_EXPECT_NEAR(r.b.vel.x, r.bt.p.run_speed + 0.9f, 1e-3);
}

ST_TEST(breath_A7_6_ribbon_length_per_link_and_cap) {
    const FeelStrike p;
    ST_EXPECT_NEAR(breath_ribbon_length(p, 0), 0.0f, 1e-6);
    ST_EXPECT_NEAR(breath_ribbon_length(p, 1), 0.35f, 1e-6);
    ST_EXPECT_NEAR(breath_ribbon_length(p, 7), 2.45f, 1e-5);
    ST_EXPECT_NEAR(breath_ribbon_length(p, 8), 2.5f, 1e-6);
    ST_EXPECT_NEAR(breath_ribbon_length(p, 16), 2.5f, 1e-6);
    Rig r;
    r.place(0.0f, 200.0f);
    for (std::int32_t i = 0; i < 3; ++i) r.step_with(breath_test::none(), {breath_test::contact_on(i)});
    ST_EXPECT_NEAR(r.br.ribbon, 1.05f, 1e-5);
    BreathEvents ev;
    end_breath(r.br, r.b, r.s, r.p, BreathEnd::Hands, r.b.step, ev);
    for (std::int32_t n = 1; n < 72; ++n) {
        r.step_with(breath_test::none(), {});
        ST_EXPECT_NEAR(r.br.ribbon, 1.05f, 1e-5);   // it hangs 0.6 s after the exhale
    }
    r.step_with(breath_test::none(), {});
    ST_EXPECT(r.br.ribbon == 0.0f);
}

// ---- A7.12 nothing in the breath writes a trigger ----

ST_TEST(breath_A7_12_writes_no_trigger) {
    // The breath's only writes outside its own state are the body's run cap and the strike's hitch memory: over a
    // play with links, a landing kept, a breath ended and a lamp lit, every other bit of the body, the strike and
    // the world is the same before and after each step_breath. (It is given no world, no flags, no triggers.)
    Rig r;
    StrikeLamp lamp;
    lamp.lit = false;
    add_lamp_post(r.w, "post", 1.0f, 0.0f, lamp);
    add_bell(r.w, "bell", Vec2{0.9f, 2.4f});
    r.place(0.0f, 0.0f);
    r.s.pole.lit = true;
    r.s.pole.hour_min = 18 * 60;
    std::int32_t checked = 0;
    for (std::int32_t n = 0; n < 900; ++n) {
        BodyInput in;
        in.move = (n / 200) % 2 == 0 ? 0.0f : 0.4f;
        in.jump_pressed = n % 50 == 3;
        in.jump_held = n % 50 < 25;
        in.strike_pressed = n % 50 == 9 || n % 50 == 30;
        in.strike_held = in.strike_pressed;
        strike_filter_input(r.s, in);
        step_body(r.b, in, r.bt, r.c, r.bev);
        step_strike(r.s, r.b, in, r.bt, r.p, r.w, r.bev, r.sev, &r.c);
        BodyMotion body_before = r.b;
        StrikeState strike_before = r.s;
        const std::uint64_t world_before = strike_digest(StrikeState{}, r.w);
        step_breath(r.br, r.b, r.bev, r.sev, r.s, r.bt.p, r.p, r.brev);
        r.keep();
        body_before.run_cap_bonus = r.b.run_cap_bonus;
        strike_before.hitched = r.s.hitched;
        ST_EXPECT(body_digest(body_before) == body_digest(r.b));
        ST_EXPECT(strike_digest(strike_before, r.w) == strike_digest(r.s, r.w));
        ST_EXPECT(world_before == strike_digest(StrikeState{}, r.w));
        ++checked;
    }
    ST_EXPECT(checked == 900);
    ST_EXPECT(r.logged(BreathEventKind::Link) > 0 && r.logged(BreathEventKind::End) > 0);
}

// ---- A4 the vault ----

ST_TEST(vault_A4_1_running_down_x_vaults_and_leaves_on_step_32) {
    const breath_test::VaultResult v = breath_test::vault_with_jump_at(0);
    ST_EXPECT(v.released);
    ST_EXPECT(v.left_on == 32);      // plant 8 + pivot 24
    ST_EXPECT(v.tick_on == 20);      // the vertical: pivot step 12
    ST_EXPECT(v.grounded_until_release);
    ST_EXPECT(!v.perfect);
    ST_EXPECT_NEAR(v.apex, FeelStrike{}.vault_apex, 0.01);   // 2.5: the vault's apex (2.08 m since the rework), never cut
    ST_EXPECT_NEAR(v.vx, v.plant_vx, 1e-4);        // forward speed kept
}

ST_TEST(vault_A4_2_jump_during_plant_or_pivot_never_cancels) {
    for (std::int32_t at : {2, 5, 8, 9, 30, 31}) {
        const breath_test::VaultResult v = breath_test::vault_with_jump_at(at);
        ST_EXPECT(v.released && v.left_on == 32 && v.grounded_until_release);
        ST_EXPECT(!v.perfect);
    }
}

ST_TEST(vault_A4_2_perfect_window_pm5_at_the_vertical) {
    // the vertical is vault step 20 (plant 8 + pivot step 12): presses on 15..25 are perfect
    const std::int32_t at[] = {14, 15, 20, 25, 26};
    const bool want[] = {false, true, true, true, false};
    for (std::size_t i = 0; i < 5; ++i) {
        const breath_test::VaultResult v = breath_test::vault_with_jump_at(at[i]);
        ST_EXPECT(v.released && v.left_on == 32);
        ST_EXPECT(v.perfect == want[i]);
        if (v.perfect != want[i]) ::st_test::fail(__FILE__, __LINE__, cat({"jump on vault step ", fmt_int(at[i])}));
        ST_EXPECT_NEAR(v.apex, want[i] ? FeelStrike{}.vault_apex_perfect : FeelStrike{}.vault_apex, 0.01);
        ST_EXPECT_NEAR(v.vx, v.plant_vx + (want[i] ? 0.3f : 0.0f), 1e-4);
    }
}

ST_TEST(vault_A4_2_only_the_first_press_is_judged) {
    // an early press is held: a later press inside the window does not make it perfect (no mashing for the grade)
    Rig r;
    r.place(0.0f, 0.0f);
    r.run_up();
    r.step(breath_test::strike(1.0f, true));
    bool perfect = true;
    for (std::int32_t k = 2; k <= 32; ++k) {
        BodyInput in = breath_test::run();
        in.jump_pressed = k == 4 || k == 20;
        r.step(in);
        if (const StrikeEvent* e = r.strike_event(StrikeEventKind::VaultRelease)) perfect = e->perfect;
    }
    ST_EXPECT(!perfect);
}

ST_TEST(vault_A4_4_slower_than_2_6_is_an_ordinary_sweep) {
    Rig r;
    r.place(0.0f, 0.0f);
    BodyInput walk = breath_test::run();
    walk.walk = true;
    for (std::int32_t n = 0; n < 60; ++n) r.step(walk);
    ST_EXPECT(r.b.vel.x < 2.6f && r.b.vel.x > 1.0f);
    BodyInput in = breath_test::strike(1.0f, true);
    in.walk = true;
    r.step(in);
    ST_EXPECT(r.s.phase == StrikePhase::Sweep);
    ST_EXPECT(!r.had_strike(StrikeEventKind::VaultPlant));
}

ST_TEST(vault_A4_1_no_vault_volume_and_2_5_headroom) {
    {
        Rig r;
        CollisionBox box;
        box.lo = Vec2{-5.0f, -1.0f};
        box.hi = Vec2{30.0f, 3.0f};
        r.c.no_vault.push_back(box);
        r.place(0.0f, 0.0f);
        r.run_up();
        ST_EXPECT(r.b.in_no_vault);
        r.step(breath_test::strike(1.0f, true));
        ST_EXPECT(r.s.phase == StrikePhase::Sweep);
    }
    {
        Rig r;
        CollisionSegment roof;   // 2.2 m over the floor: under the 2.4 m the vault needs
        roof.a = Vec2{4.0f, 2.2f};
        roof.b = Vec2{12.0f, 2.2f};
        r.c.segments.push_back(roof);
        r.place(0.0f, 0.0f);
        r.run_up(60);
        ST_EXPECT(r.b.pos.x < 4.0f);
        r.step(breath_test::strike(1.0f, true));
        ST_EXPECT(r.s.phase == StrikePhase::Sweep);
    }
    {
        Rig r;
        CollisionSegment roof;   // 2.5 m: enough
        roof.a = Vec2{4.0f, 2.5f};
        roof.b = Vec2{12.0f, 2.5f};
        r.c.segments.push_back(roof);
        r.place(0.0f, 0.0f);
        r.run_up(60);
        r.step(breath_test::strike(1.0f, true));
        ST_EXPECT(r.s.phase == StrikePhase::Vault);
    }
}

ST_TEST(vault_A4_5_a_living_thing_near_the_path_makes_a_plain_jump) {
    Rig r;
    r.place(0.0f, 0.0f);
    r.run_up();
    StrikeLiving bird;
    bird.id = "pigeon";
    bird.at = Vec2{r.b.pos.x + 4.5f, 0.12f};
    bird.radius = 0.12f;
    r.w.living.push_back(bird);
    init_strike(r.s, r.w);
    ST_EXPECT(vault_path_has_living(r.w, r.b.pos, 1, r.b.vel.x, r.p));
    r.step(breath_test::strike(1.0f, true));
    ST_EXPECT(r.had_strike(StrikeEventKind::VaultPlainJump));
    ST_EXPECT(!r.had_strike(StrikeEventKind::VaultPlant));
    ST_EXPECT(r.b.phase == BodyPhase::Airborne);
    ST_EXPECT_NEAR(r.apex_after(breath_test::run()), r.bt.p.jump_apex_run, 0.01);   // the running jump's apex
    // farther than 1.0 m beyond the path: a vault
    Rig q;
    q.place(0.0f, 0.0f);
    q.run_up();
    // beyond the path (the plant and the pivot at her speed, then vault_path_clear) and vault_living_clear past it
    const float ground = q.b.vel.x * static_cast<float>(q.p.vault_plant_steps + q.p.vault_pivot_steps) / 120.0f;
    bird.at = Vec2{q.b.pos.x + ground + q.p.vault_path_clear + q.p.vault_living_clear + 0.3f, 0.12f};
    q.w.living.push_back(bird);
    init_strike(q.s, q.w);
    q.step(breath_test::strike(1.0f, true));
    ST_EXPECT(q.had_strike(StrikeEventKind::VaultPlant));
}

ST_TEST(vault_A4_3_adds_no_link_and_bridges_a_landing) {
    Rig r;
    add_bell(r.w, "bell", Vec2{0.9f, 2.4f});
    r.place(0.0f, 0.0f);
    r.step(breath_test::jump());
    for (std::int32_t n = 0; n < 4; ++n) r.step(BodyInput{});
    r.step(breath_test::strike());
    for (std::int32_t n = 0; n < 14; ++n) r.step(BodyInput{});
    ST_EXPECT(r.br.links == 1);
    ST_EXPECT(r.until_grounded(breath_test::run()) > 0);
    // she lands running; the vault is pressed inside the step's 24 steps once she is fast enough
    std::int32_t n = 0;
    while (r.b.vel.x < 2.7f && n++ < 20) r.step(breath_test::run());
    r.step(breath_test::strike(1.0f, true));
    ST_EXPECT(r.had_strike(StrikeEventKind::VaultPlant));
    ST_EXPECT(r.br.vaulting);
    bool kept = false;
    bool ended = false;
    for (std::int32_t k = 0; k < 40; ++k) {
        r.step(breath_test::run());
        kept = kept || r.had(BreathEventKind::Kept);
        ended = ended || r.had(BreathEventKind::End);
    }
    ST_EXPECT(kept && !ended);
    ST_EXPECT(r.br.alive && r.br.links == 1);   // the vault itself added nothing
}

// ---- 2.5 the vault's clears, lip to lip (measured; written into ACTION 2.5) ----

namespace breath_test {
// A gap [0, w) between two floors at the same height (a pit 10 m deep under it). She runs at full speed (plus a
// run-cap bonus) and plants when her feet pass plant_x; perfect: the jump on vault step 20 (the vertical).
// Whether she comes down on the far floor.
bool vault_clears(float w, float plant_x, bool perfect, float bonus) {
    Rig r;
    r.c = Collision();
    auto seg = [&r](Vec2 a, Vec2 b, bool safe) {
        CollisionSegment g;
        g.a = a;
        g.b = b;
        g.safe = safe;
        r.c.segments.push_back(g);
    };
    seg(Vec2{-200.0f, 0.0f}, Vec2{0.0f, 0.0f}, true);
    seg(Vec2{0.0f, 0.0f}, Vec2{0.0f, -10.0f}, false);
    seg(Vec2{0.0f, -10.0f}, Vec2{w, -10.0f}, false);
    seg(Vec2{w, -10.0f}, Vec2{w, 0.0f}, false);
    seg(Vec2{w, 0.0f}, Vec2{200.0f, 0.0f}, true);
    r.place(plant_x - 12.0f, 0.0f);
    r.b.run_cap_bonus = bonus;
    std::int32_t k = 0;
    for (std::int32_t n = 0; n < 2000; ++n) {
        BodyInput in = run();
        if (k == 0 && r.b.pos.x >= plant_x) {
            in.down = true;
            in.strike_pressed = true;
            in.strike_held = true;
            k = 1;
        } else if (k > 0) {
            ++k;
            if (perfect && k == 20) {
                in.jump_pressed = true;
                in.jump_held = true;
            }
        }
        strike_filter_input(r.s, in);
        step_body(r.b, in, r.bt, r.c, r.bev);
        r.b.run_cap_bonus = bonus;   // no breath here: the bonus is held as given
        step_strike(r.s, r.b, in, r.bt, r.p, r.w, r.bev, r.sev, &r.c);
        for (std::int32_t i = 0; i < r.bev.count; ++i) {
            const BodyEvent& e = r.bev.items[static_cast<std::size_t>(i)];
            if (e.kind == BodyEventKind::Landed && k > 1) return e.at.y > -0.5f && e.at.x > 0.1f;
        }
    }
    return false;
}
bool vault_clears_somewhere(float w, bool perfect, float bonus) {
    for (std::int32_t i = 0; i <= 200; ++i) {
        if (vault_clears(w, -3.0f + 0.02f * static_cast<float>(i), perfect, bonus)) return true;
    }
    return false;
}
}  // namespace breath_test

ST_TEST(vault_2_5_clears_lip_to_lip_3_0_ordinary_3_6_only_perfect) {
    // measured (the rework, 2026-12-01: the 6.0 m/s run, the fall of 107 m/s^2, the vault's apexes re-derived to 2.08 /
    // 2.40 m): the ordinary vault clears 3.34 m lip to lip, the perfect 3.70 m; at the grown cap (+0.9, 6.9 m/s) 3.78 and
    // 4.18 m. Pass M-1 measured 3.32 / 3.71 (4.8 m/s, apexes 1.60 / 1.85). The original plan's gap: 3.0 m by an ordinary
    // vault, the landing 3.6 m out only by a perfect one.
    ST_EXPECT(breath_test::vault_clears_somewhere(3.0f, false, 0.0f));
    ST_EXPECT(breath_test::vault_clears_somewhere(3.30f, false, 0.0f));
    ST_EXPECT(!breath_test::vault_clears_somewhere(3.36f, false, 0.0f));
    ST_EXPECT(!breath_test::vault_clears_somewhere(3.6f, false, 0.0f));
    ST_EXPECT(breath_test::vault_clears_somewhere(3.6f, true, 0.0f));
    ST_EXPECT(breath_test::vault_clears_somewhere(3.69f, true, 0.0f));
    ST_EXPECT(!breath_test::vault_clears_somewhere(3.75f, true, 0.0f));
    ST_EXPECT(breath_test::vault_clears_somewhere(3.76f, false, 0.9f));
    ST_EXPECT(breath_test::vault_clears_somewhere(4.16f, true, 0.9f));
}

ST_TEST(vault_A4_1_running_off_a_lip_during_the_pivot_leaves_at_once) {
    // she never drops into the gap first: the pole carries her from the lip
    breath_test::Rig r;
    r.c = Collision();
    CollisionSegment a;
    a.a = Vec2{-200.0f, 0.0f};
    a.b = Vec2{0.0f, 0.0f};
    a.safe = true;
    r.c.segments.push_back(a);
    r.place(-12.0f, 0.0f);
    std::int32_t guard = 0;
    while (r.b.pos.x < -0.6f && guard++ < 400) r.step(breath_test::run());
    r.step(breath_test::strike(1.0f, true));
    ST_EXPECT(r.s.phase == StrikePhase::Vault);
    bool launched = false;
    float lowest = 0.0f;
    for (std::int32_t k = 2; k <= 32 && !launched; ++k) {
        r.step(breath_test::run());
        lowest = min_of(lowest, r.b.pos.y);
        launched = r.had_strike(StrikeEventKind::VaultRelease);
        if (launched) ST_EXPECT(k < 32);
    }
    ST_EXPECT(launched);
    ST_EXPECT(lowest > -0.01f);
}

// The integration (REWORK 15.11): an airborne hit on a foe and a pogo bounce are links of the breath (st_combat marks
// them; the loop hands them to breath_link_external after step_breath): a different thing links, the same thing again is
// a repeat (A7.3), a grounded hit never links, a dead breath takes nothing, the fourth link is an answer (A7.7) and the
// run cap grows with the count (A7.6).
ST_TEST(breath_15_11_the_fights_links) {
    const Feel f = feel_defaults();
    BreathState s;
    init_breath(s);
    BodyMotion body;
    BreathEvents out;
    breath_link_external(s, body, -1000, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);
    ST_EXPECT_EQ(s.links, 0);   // no breath alive: nothing
    ST_EXPECT_EQ(out.count, 0);
    s.alive = true;
    breath_link_external(s, body, -1000, Vec2{1.0f, 2.0f}, false, f.body, f.strike, out);
    ST_EXPECT_EQ(s.links, 0);   // grounded: never a link
    breath_link_external(s, body, -1000, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);
    ST_EXPECT_EQ(s.links, 1);
    ST_EXPECT(out.count == 1 && out.items[0].kind == BreathEventKind::Link && out.items[0].point == -1000);
    ST_EXPECT(s.stretch_linked);
    breath_link_external(s, body, -1000, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);
    ST_EXPECT_EQ(s.links, 1);   // A7.3: the same thing again
    ST_EXPECT(out.items[1].kind == BreathEventKind::Repeat);
    breath_link_external(s, body, -1001, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);
    breath_link_external(s, body, 5, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);   // a strike point's key is its own
    out.clear();
    breath_link_external(s, body, -2000, Vec2{1.0f, 2.0f}, true, f.body, f.strike, out);
    ST_EXPECT_EQ(s.links, 4);
    ST_EXPECT(out.count == 2 && out.items[1].kind == BreathEventKind::Answer && out.items[1].links == 4);
    ST_EXPECT(body.run_cap_bonus == run_cap_bonus_for_links(f.body, 4) && s.cap_bonus == body.run_cap_bonus);
    ST_EXPECT(s.ribbon == breath_ribbon_length(f.strike, 4));
}
