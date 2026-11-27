// test_world.cpp - M3: the rail, the rail body, the companion, the hour field in the step and the
// flame interactions, rule by rule (MECHANIC R..., K...). Chapters are the sample data played
// through st::Game (inputs only) or the World directly.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m3_fixtures.h"
#include "st_camera.h"
#include "st_particles.h"
#include "st_rail.h"
#include "st_test.h"
#include "st_world.h"

namespace {

st::Index seg(const st::Chapter& c, const char* id) { return st::find_entity(c, id).index; }
st::Index node(const st::Chapter& c, const char* id) { return st::find_entity(c, id).index; }

const st::HourPoolView* pool(const st::FrameView& f, std::uint32_t id) {
    for (const st::HourPoolView& p : f.hour_pools) {
        if (p.id == id) return &p;
    }
    return nullptr;
}

}  // namespace

// ---------------------------------------------------------------- rail

ST_TEST(rail_junction_by_intent_and_priority) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::RailGraph g;
    g.init(c);
    const std::vector<std::uint8_t> open;
    // at n_a walking right: the priority-1 path continues; with Up: the stairs
    ST_EXPECT_EQ(g.choose_next(node(c, "n_a"), seg(c, "s_start"), st::Vec2{1.0f, 0.0f}, 1.0f, st::Who::Player, open), seg(c, "s_ab"));
    ST_EXPECT_EQ(g.choose_next(node(c, "n_a"), seg(c, "s_start"), st::Vec2{1.0f, 1.0f}, 1.0f, st::Who::Player, open), seg(c, "s_stairs"));
    // the companion-only tunnel is never a player junction
    ST_EXPECT(g.choose_next(node(c, "n_c"), seg(c, "s_bc"), st::Vec2{0.0f, 1.0f}, 1.0f, st::Who::Player, open) != seg(c, "s_tunnel"));
    ST_EXPECT_EQ(g.choose_next(node(c, "n_c"), seg(c, "s_bc"), st::Vec2{0.0f, 1.0f}, 1.0f, st::Who::Companion, open), seg(c, "s_tunnel"));
    // advance crosses the node and continues
    st::RailPos p{seg(c, "s_start"), 9.5f};
    const st::RailMove m = g.advance(p, 1.0f, 1.0f, st::Vec2{1.0f, 0.0f}, st::Who::Player, open);
    ST_EXPECT_EQ(m.pos.segment, seg(c, "s_ab"));
    ST_EXPECT_NEAR(m.pos.s, 0.5f, 1e-4);
    ST_EXPECT_EQ(m.node_crossed, node(c, "n_a"));
}

ST_TEST(rail_gate_tested_on_entry_R6_9_K6) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::RailGraph g;
    g.init(c);
    std::vector<std::uint8_t> open(c.segments.size(), 1);
    open[static_cast<std::size_t>(seg(c, "s_gate"))] = 0;  // latch_open false
    // walking right on s_bc stops at n_c: nothing to enter
    st::RailMove m = g.advance(st::RailPos{seg(c, "s_bc"), 9.0f}, 1.0f, 3.0f, st::Vec2{1.0f, 0.0f}, st::Who::Player, open);
    ST_EXPECT(m.blocked);
    ST_EXPECT_EQ(m.pos.segment, seg(c, "s_bc"));
    // someone already on the gated segment is never stranded when it closes
    m = g.advance(st::RailPos{seg(c, "s_gate"), 1.0f}, 1.0f, 1.0f, st::Vec2{1.0f, 0.0f}, st::Who::Player, open);
    ST_EXPECT(!m.blocked);
    ST_EXPECT_NEAR(m.pos.s, 2.0f, 1e-4);
    m = g.advance(st::RailPos{seg(c, "s_gate"), 1.0f}, 1.0f, -3.0f, st::Vec2{-1.0f, 0.0f}, st::Who::Player, open);
    ST_EXPECT_EQ(m.pos.segment, seg(c, "s_bc"));
}

ST_TEST(rail_find_path_by_who) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::RailGraph g;
    g.init(c);
    const std::vector<std::uint8_t> open;
    std::vector<st::Index> path;
    float len = 0.0f;
    const st::RailPos tunnel = g.at_node(node(c, "n_tunnel"));
    ST_EXPECT(g.find_path(st::RailPos{seg(c, "s_bc"), 5.0f}, tunnel, st::Who::Companion, open, path, &len));
    ST_EXPECT(!path.empty() && path.back() == seg(c, "s_tunnel"));
    ST_EXPECT(len > 5.0f && len < 9.0f);
    ST_EXPECT(!g.find_path(st::RailPos{seg(c, "s_bc"), 5.0f}, tunnel, st::Who::Player, open, path, &len));
    // follow:false (the stairs) is skipped when asked
    const st::RailPos terrace{seg(c, "s_terrace"), 1.0f};
    ST_EXPECT(g.find_path(st::RailPos{seg(c, "s_start"), 1.0f}, terrace, st::Who::Companion, open, path, &len, false));
    ST_EXPECT(!g.find_path(st::RailPos{seg(c, "s_start"), 1.0f}, terrace, st::Who::Companion, open, path, &len, true));
    // nearest and bad input never crash
    const st::RailPos nr = g.nearest(st::Vec3{12.0f, 0.1f, 0.0f}, st::Who::Player);
    ST_EXPECT_EQ(nr.segment, seg(c, "s_ab"));
    ST_EXPECT(!g.find_path(st::RailPos{-5, 0.0f}, nr, st::Who::Player, open, path, &len));
    const st::RailMove bad = g.advance(st::RailPos{999, 0.0f}, 1.0f, 2.0f, st::Vec2{}, st::Who::Player, open);
    ST_EXPECT_EQ(bad.pos.segment, 999);
}

// ---------------------------------------------------------------- the rail body

ST_TEST(rail_body_walks_stops_and_is_never_stuck) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::RailBody b;
    b.init(c);
    b.place(st::Vec3{0.5f, 0.0f, 0.0f}, 1.0f);
    const std::vector<std::uint8_t> open(c.segments.size(), 1);
    st::BodyIntent in;
    in.move_x = -1.0f;  // walk off the chapter's left end: blocked, not stuck
    for (int i = 0; i < 240; ++i) b.step(in, 1.0f / 120.0f, open);
    ST_EXPECT_NEAR(b.position().x, 0.0f, 1e-3);
    ST_EXPECT(b.facing() < 0.0f);
    in.move_x = 1.0f;
    for (int i = 0; i < 240; ++i) b.step(in, 1.0f / 120.0f, open);
    ST_EXPECT(b.position().x > 3.0f);  // she leaves the wall at once
    ST_EXPECT(b.stand() == st::StandState::Moving);
    // smooth acceleration: no speed jump in one step
    st::RailBody b2;
    b2.init(c);
    b2.place(st::Vec3{2.0f, 0.0f, 0.0f}, 1.0f);
    b2.step(in, 1.0f / 120.0f, open);
    ST_EXPECT(b2.speed() > 0.0f && b2.speed() < 0.2f);
    // Up at a node enters the stairs; walking up them climbs
    st::RailBody b3;
    b3.init(c);
    b3.place(st::Vec3{10.0f, 0.0f, 0.0f}, 1.0f);
    st::BodyIntent up;
    up.move_y = 1.0f;
    for (int i = 0; i < 360; ++i) b3.step(up, 1.0f / 120.0f, open);
    ST_EXPECT(b3.position().y > 0.5f);
    // NaN input is ignored
    st::BodyIntent nan_in;
    nan_in.move_x = std::nanf("");
    b3.step(nan_in, 1.0f / 120.0f, open);
    ST_EXPECT(std::isfinite(b3.position().x));
}

ST_TEST(rail_body_navigates_through_junctions) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::RailBody b;
    b.init(c);
    b.place(st::Vec3{1.0f, 0.0f, 0.0f}, 1.0f);
    const std::vector<std::uint8_t> open(c.segments.size(), 1);
    bool arrived = false;
    for (int i = 0; i < 120 * 20 && !arrived; ++i) {
        st::BodyIntent in;
        arrived = b.navigate(st::Vec3{17.0f, 2.4f, 0.6f}, 0.1f, open, in);  // up the stairs to the terrace
        b.step(in, 1.0f / 120.0f, open);
    }
    ST_EXPECT(arrived);
    ST_EXPECT_NEAR(b.position().y, 2.4f, 0.05);
    ST_EXPECT_EQ(b.rail_pos().segment, seg(c, "s_terrace"));
}

// ---------------------------------------------------------------- camera, particles

ST_TEST(camera_default_view_is_tech_spec_8_and_zones_blend) {
    st::CameraParams p;
    p.distance = 21.0f;
    p.height = 2.6f;
    p.look_height = 1.9f;
    p.lookahead = 1.6f;
    const st::CameraView v = st::default_camera_view(st::Vec3{10.0f, 0.0f, 0.0f}, p, 1.0f);
    ST_EXPECT_NEAR(v.pos.z, -21.0f, 1e-5);
    ST_EXPECT_NEAR(v.target.x, 11.6f, 1e-5);
    ST_EXPECT_NEAR(v.target.y, 1.9f, 1e-5);
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::CameraDirector d;
    d.init(c);
    d.update(0.0f, st::Vec3{205.0f, 0.0f, 0.0f}, 1.0f);  // inside room_zone (priority 2, blend 0)
    ST_EXPECT_NEAR(d.state().params.distance, 9.0f, 1e-4);
    st::CameraView out;
    d.fill(out);
    ST_EXPECT(out.cut);
    d.clear_cut();
    d.fill(out);
    ST_EXPECT(!out.cut);
    // a shot blends in over its blend time and settles
    d.start_shot(st::find_entity(c, "finale_shot").index, 0.5f);
    ST_EXPECT(!d.shot_settled());
    for (int i = 0; i < 70; ++i) d.update(1.0f / 120.0f, st::Vec3{205.0f, 0.0f, 0.0f}, 1.0f);
    ST_EXPECT(d.shot_settled());
}

ST_TEST(particles_are_deterministic_and_budgeted) {
    st::Chapter c;
    ST_EXPECT(m1::load_sample("sandbox", c));
    st::ParticleSystem a;
    st::ParticleSystem b;
    a.init(c, 42);
    b.init(c, 42);
    std::vector<st::EmitterLive> live(c.emitters.size());
    for (st::EmitterLive& l : live) l.rate = 400.0f;  // far beyond the budget
    for (int i = 0; i < 240; ++i) {
        a.update(1.0f / 120.0f, live, st::Vec3{0.5f, 0.0f, 0.0f});
        b.update(1.0f / 120.0f, live, st::Vec3{0.5f, 0.0f, 0.0f});
    }
    ST_EXPECT(a.count() <= st::particle_budget);
    std::vector<st::EmitterView> ea, eb;
    std::vector<st::CpuParticle> pa, pb;
    const std::vector<st::NameId> kinds(c.emitters.size(), 0);
    a.fill(live, kinds, ea, pa);
    b.fill(live, kinds, eb, pb);
    ST_EXPECT_EQ(pa.size(), pb.size());
    bool same = pa.size() == pb.size();
    for (std::size_t i = 0; same && i < pa.size(); ++i) same = pa[i].pos.x == pb[i].pos.x && pa[i].pos.y == pb[i].pos.y;
    ST_EXPECT(same);
}

// ---------------------------------------------------------------- the hour-light in the world

ST_TEST(world_R1_3a_match_takes_the_sky_hour_and_R1_2_keeps_it) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "lokum.flame_hour"), 20.0f, 0.01);
    // R1.2: turning the sky never touches a burning flame's hour
    ST_EXPECT(m3::play(g, "turn_to 12.0\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "lokum.flame_hour"), 20.0f, 0.01);
    ST_EXPECT(m3::eval(g, "kept(lokum)") == 1.0f);
}

ST_TEST(world_R2_2_younger_flame_gives_and_R1_4_rekindling) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(taper)"), 20.0f, 0.01);  // R2.2: an unlit wick takes
    // Lokum kindled through Dawn is now the younger flame: he gives
    ST_EXPECT(m3::play(g, "kindle dawn\nmeet lokum\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(taper)"), 6.083f, 0.01);
    // the taper lights the foil lamp (unlit: it takes), then Lokum is rekindled from the sky (R1.4)
    ST_EXPECT(m3::play(g, "meet foil_lamp\nkindle sky\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(foil_lamp)"), 6.083f, 0.01);
    ST_EXPECT_NEAR(m3::eval(g, "lokum.flame_hour"), 20.0f, 0.01);
    // the taper (older) meets Lokum (younger): Lokum gives 20.0; the lamp keeps its Dawn
    ST_EXPECT(m3::play(g, "meet lokum\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(taper)"), 20.0f, 0.01);
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(foil_lamp)"), 6.083f, 0.01);
    // now the taper is younger than the lamp: meeting the lamp, the taper gives
    ST_EXPECT(m3::play(g, "meet foil_lamp\n", &err));
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(foil_lamp)"), 20.0f, 0.01);
}

ST_TEST(world_R1_5_hand_flame_goes_out_when_it_leaves_the_hand_K8) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\n", &err));
    ST_EXPECT(m3::eval(g, "taper.lit") == 1.0f);
    ST_EXPECT(m3::play(g, "goto taper_tin\npress interact\n", &err));  // put back
    ST_EXPECT(m3::eval(g, "taper.lit") == 0.0f);
    ST_EXPECT(m3::eval(g, "holds(taper_tin, taper)") == 1.0f);
    ST_EXPECT(m3::eval(g, "flame_hour(taper)") == -1.0f);
}

ST_TEST(world_K3_every_player_flame_can_be_put_out_R10_tap_and_hold) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\nmeet foil_lamp\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 1.0f);
    // a short press (under 0.6 s) is a tap: no put out
    ST_EXPECT(m3::play(g, "hold strike for 0.3\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 1.0f);
    // hold 0.6 s at the lamp: snuffed
    ST_EXPECT(m3::play(g, "put_out foil_lamp\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 0.0f);
    // with nothing in focus: pinch the taper
    ST_EXPECT(m3::play(g, "goto paw_1\npress companion\ngoto n_e\nput_out taper\n", &err));
    ST_EXPECT(m3::eval(g, "taper.lit") == 0.0f);
    // Lokum: blown out with a hold at him
    ST_EXPECT(m3::play(g, "put_out lokum\n", &err));
    ST_EXPECT(m3::eval(g, "lokum.flame") == 0.0f);
    // and rekindled with a match (K4)
    ST_EXPECT(m3::play(g, "kindle sky\n", &err));
    ST_EXPECT(m3::eval(g, "lokum.flame") == 1.0f);
}

// MECHANIC R10 / K3 as marked [action, 2026-11-27] (ACTION 2.2): the strike acts on press and
// never puts out; the cap held 0.6 s within 1.2 m puts out a lamp or Lokum; the cap tapped with
// no lit flame in focus pinches the taper.
ST_TEST(world_R10_action_marks_strike_never_puts_out_cap_does) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\nmeet foil_lamp\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 1.0f);
    // the strike held for 1.5 s at a lit lamp: still lit
    ST_EXPECT(m3::play(g, "hold strike for 1.5\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 1.0f);
    ST_EXPECT(m3::eval(g, "taper.lit") == 1.0f);
    // the cap tapped with a lit lamp in focus pinches nothing
    ST_EXPECT(m3::play(g, "hold cap for 0.2\nwait 0.2\n", &err));
    ST_EXPECT(m3::eval(g, "taper.lit") == 1.0f);
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 1.0f);
    // the cap held 0.6 s at the lamp puts it out
    ST_EXPECT(m3::play(g, "put_out foil_lamp\n", &err));
    ST_EXPECT(m3::eval(g, "foil_lamp.lit") == 0.0f);
    // far from every flame, a cap tap pinches the taper
    ST_EXPECT(m3::play(g, "goto paw_1\npress companion\ngoto n_e\nhold cap for 0.2\nwait 0.2\n", &err));
    ST_EXPECT(m3::eval(g, "taper.lit") == 0.0f);
    ST_EXPECT(err.empty());
}

// MECHANIC R3.1 as marked [action, 2026-11-27]: a hand flame counts only while Lale is grounded.
ST_TEST(world_R3_1_action_mark_hand_pool_only_while_grounded) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\nwait 0.5\n", &err));
    ST_EXPECT(m3::eval(g, "taper.lit") == 1.0f);
    const std::int32_t pools_ground = g.probe().pools;
    st::InputState jump;
    jump.pressed = jump.down = st::button_bit(st::Button::Jump);
    m3::frames(g, 1, jump);
    bool dropped = false;
    for (int i = 0; i < 30; ++i) {
        m3::frames(g, 1);
        if (g.probe().pools < pools_ground) dropped = true;
    }
    ST_EXPECT(dropped);
    m3::frames(g, 60);
    ST_EXPECT(g.probe().pools == pools_ground);
}

ST_TEST(world_R1_6_fixed_flame_never_takes_and_snuff_if) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox"));
    // the old lantern is fixed at 18:47 with snuff_if finale_started
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(old_lantern)"), 18.783f, 0.001);
    std::string err;
    ST_EXPECT(m3::play(g, "wait 0.1\nwait_until !locked() timeout 10\nwait_until locked() timeout 10\nwait 10\npress interact\n"
                          "wait_until !locked() timeout 5\nteleport n_c\nput_out old_lantern\n", &err));
    ST_EXPECT(m3::eval(g, "old_lantern.lit") == 1.0f);  // refused: snuff_if is false
    ST_EXPECT_NEAR(m3::eval(g, "flame_hour(old_lantern)"), 18.783f, 0.001);
}

ST_TEST(world_R3_2_lokum_settles_and_his_pool_grows) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\n", &err));
    const st::HourPoolView* p = pool(g.frame(), 1);
    ST_EXPECT(p != nullptr && std::fabs(p->reach_m - 1.2f) < 0.01f);  // walking: kisik alev
    ST_EXPECT(m3::play(g, "goto paw_2\npress companion\nwait_until lokum.settled timeout 20\n", &err));
    // growing over 0.8 s (out_back): not yet full right at settling
    p = pool(g.frame(), 1);
    ST_EXPECT(p != nullptr && p->reach_m < 2.9f);
    m3::frames(g, 60);
    p = pool(g.frame(), 1);
    ST_EXPECT(p != nullptr && std::fabs(p->reach_m - 3.0f) < 0.01f);  // settled: acik alev
    // called back: it shrinks to the walking reach
    ST_EXPECT(m3::play(g, "goto n_view\npress companion\nwait 1.0\n", &err));
    p = pool(g.frame(), 1);
    ST_EXPECT(p != nullptr && std::fabs(p->reach_m - 1.2f) < 0.01f);
}

ST_TEST(world_R6_5_actor_dwell_and_R6_3_clock_here) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nturn_to 12.0\nkindle sky\ngoto paw_2\npress companion\n"
                          "wait_until lokum.settled timeout 20\nwait 1\n", &err));
    ST_EXPECT(m3::eval(g, "state(c2_cat, sprawled)") == 1.0f);
    // kindle Dawn; measure the time between the anchor's hour change and the cat's answer
    std::vector<sol::Command> cmds;
    std::vector<std::string> errors;
    sol::parse("f", "select dawn\n", cmds, errors, true);
    sol::Runner r(g, sol::Options{});
    ST_EXPECT(r.run(cmds));
    st::InputState in;
    in.pressed = in.down = st::button_bit(st::Button::Strike) | st::button_bit(st::Button::Astrolabe);
    r.frame(in);
    double hour_changed = -1.0;
    double state_changed = -1.0;
    for (int i = 0; i < 300; ++i) {
        st::InputState hold;
        if (i < 120) hold.down = st::button_bit(st::Button::Astrolabe);
        r.frame(hold);
        if (hour_changed < 0.0 && m3::eval(g, "hour_at(c2_cat, 5.75, 8.5)") != 0.0f) hour_changed = r.sim_seconds();
        if (state_changed < 0.0 && m3::eval(g, "state(c2_cat, at_door)") != 0.0f) state_changed = r.sim_seconds();
    }
    ST_EXPECT(hour_changed > 0.0 && state_changed > 0.0);
    ST_EXPECT_NEAR(state_changed - hour_changed, 0.5, 0.06);  // actor_dwell_s
}

ST_TEST(world_R4_1_rooms_stop_hour_light_V12) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox"));
    std::string err;
    // Lokum (lit from the sky at the start, asleep at x 2) never reaches the interior room's clock
    ST_EXPECT(m3::eval(g, "in_sky(room_clock_hand)") == 1.0f);
    ST_EXPECT(m3::eval(g, "lit(lokum)") == 1.0f);
    (void)err;
}

ST_TEST(world_input_table_action_2_2_hands_and_strike) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\ngoto taper_tin\n", &err));
    // Strike (pad X / J) near the tin does not pick the taper up (fire acts only)
    ST_EXPECT(m3::play(g, "press strike\n", &err));
    ST_EXPECT(m3::eval(g, "holding(taper)") == 0.0f);
    // Hands (pad B) picks it up and never kindles
    ST_EXPECT(m3::play(g, "press hands\n", &err));
    ST_EXPECT(m3::eval(g, "holding(taper)") == 1.0f);
    ST_EXPECT(m3::eval(g, "lokum.flame") == 0.0f);
    // keyboard E (Interact) still does the fire act when no hand target is in focus (R10)
    ST_EXPECT(m3::play(g, "goto lokum\npress interact\nwait 2\n", &err));
    ST_EXPECT(m3::eval(g, "lokum.flame") == 1.0f);
}

ST_TEST(world_R11_3_hint_walk_dips_the_pool_and_K2_load_cancels_it) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait 0.1\nwait_until !locked() timeout 10\nwait_until locked() timeout 10\nwait 10\npress interact\n"
                          "goto bell\npress interact\nwait_until state(lokum, follow) timeout 5\n", &err));
    // no progress near the hint target (the corn) for 45 s: the hint walk, his pool switched off
    bool walked = false;
    bool pool_off = false;
    for (int i = 0; i < 60 * 60 && !walked; ++i) {
        m3::frames(g, 1);
        if (m3::eval(g, "state(lokum, hint_walk)") != 0.0f) {
            walked = true;
            m3::frames(g, 40);
            const st::HourPoolView* p = pool(g.frame(), 1);
            pool_off = p == nullptr || p->reach_m < 0.05f;
        }
    }
    ST_EXPECT(walked);
    ST_EXPECT(pool_off);
    // progress cancels it (R11.3: it cannot undo a setup)
    ST_EXPECT(m3::play(g, "goto corn\npress interact\nwait 0.5\n", &err));
    ST_EXPECT(m3::eval(g, "state(lokum, hint_walk)") == 0.0f);
}

ST_TEST(world_joints_of_lale_and_lokum_in_every_frame_in_stable_order) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::vector<std::uint32_t> counts;
    for (int k = 0; k < 3; ++k) {
        m3::frames(g, 10);
        const st::FrameView& f = g.frame();
        ST_EXPECT(f.puppets.size() >= 2);
        ST_EXPECT_EQ(f.puppets[0].id, 1u);
        ST_EXPECT_EQ(f.puppets[1].id, 2u);
        ST_EXPECT(f.puppets[0].joint_count > 1u);
        ST_EXPECT(f.puppets[1].joint_count > 1u);
        counts.push_back(f.puppets[0].joint_count);
        // joint names once per rig, in the rig's order
        ST_EXPECT(!f.rigs.empty() && f.rigs[0].count == f.puppets[0].joint_count);
        const st::Xform& root = f.puppet_joints[f.puppets[0].first_joint];
        ST_EXPECT(std::isfinite(root.pos.x));
    }
    ST_EXPECT(counts[0] == counts[1] && counts[1] == counts[2]);
}
