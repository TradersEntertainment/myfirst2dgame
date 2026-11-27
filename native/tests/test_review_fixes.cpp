// test_review_fixes.cpp - regression tests for the core review of 2026-11-27 (portability, logic,
// authoring lenses). Each test reproduces one finding with the real Game on the sample data (a
// chapter text may be patched in memory: an extra trigger) or on a small fixture chapter
// (native/tests/fixtures/review/), and fails on the code before the fix.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "m1_fixtures.h"
#include "m3_fixtures.h"
#include "st_game.h"
#include "st_loc.h"
#include "st_player.h"
#include "st_test.h"
#include "st_ui.h"
#include "st_validate.h"

namespace {

// A loader over the sample data that serves chapters/<chapter>.json with extra triggers spliced
// in, and chapters/street.json (+ solutions) from the review fixtures.
st::FileLoader patched_loader(const std::string& chapter, const std::string& extra_triggers) {
    return [chapter, extra_triggers](std::string_view path, std::string& out) {
        if (path == "chapters/street.json") return m1::read_file(m1::fixture_root() + "/review/street.json", out);
        if (!m1::read_file(m1::data_root() + "/" + std::string(path), out)) return false;
        if (!extra_triggers.empty() && path == "chapters/" + chapter + ".json") {
            const std::string key = "\"triggers\": [";
            const std::size_t k = out.find(key);
            if (k == std::string::npos) return false;
            out.insert(k + key.size(), extra_triggers + ",");
        }
        return true;
    };
}

bool make_patched(st::Game& g, std::uint64_t seed, const st::FileLoader& loader, const std::string& save = "",
                  std::unique_ptr<st::PlayerBody> (*body)(const st::Chapter&) = nullptr) {
    st::PlatformHooks hooks;
    hooks.load_file = loader;
    hooks.log = [](st::LogLevel level, std::string_view msg) {
        if (level == st::LogLevel::Error) std::fprintf(stderr, "  [core error] %.*s\n", static_cast<int>(msg.size()), msg.data());
    };
    st::LaunchOptions launch;
    launch.seed = seed;
    const std::string text = save.empty() ? std::string("{\"format\": 1, \"language_chosen\": true}") : save;
    if (!g.init(hooks, st::Settings{}, text, launch)) return false;
    g.set_auto_next(false);
    if (body != nullptr) g.set_body_factory(body);
    return true;
}

// The sandbox up to the Dawn lens (the logic reviewer's ride / serial scripts).
const char* sandbox_to_dawn_lens =
    "wait 0.1\nwait_until !locked() timeout 10\nwait_until locked() timeout 10\nwait 10\npress interact\n"
    "wait_until !locked() timeout 5\ngoto bell\npress interact\nwait_until state(lokum, follow) timeout 5\n"
    "goto corn\npress interact\ngoto perch_use\npress interact\nwait_until state(rooster, perched) timeout 30\n"
    "turn_to 6.0\nwait_until crowed timeout 10\ngoto lens_case\npress interact\nwait_until has_lens(dawn) timeout 3\n";

}  // namespace

// Logic finding: kindle serials were step_index * 16 + n; step_index restarts at 0 on a load
// while the restored serials keep their size, so after a reload the older flame gave (R2.2).
ST_TEST(review_R2_2_a_flame_kindled_after_a_reload_is_younger_than_every_restored_flame) {
    const std::string trig =
        "{\"id\": \"t_review_cp\", \"when\": \"foil_lamp.lit && !holding(taper)\", \"do\": [{\"do\": \"checkpoint\", \"id\": \"cp_review\"}]}";
    const st::FileLoader loader = patched_loader("sandbox_hour", trig);
    st::Game g;
    ST_EXPECT(make_patched(g, 1, loader));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    // the lamp is lit late (a large serial under the old formula), at the sky's 20:00
    const bool ok = m3::play(g,
                             "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\nwait 25\n"
                             "meet foil_lamp\nexpect foil_lamp.lit\ngoto taper_tin\npress interact\nwait 1\n",
                             &err);
    if (!ok) std::fprintf(stderr, "  part 1: %s\n", err.c_str());
    ST_EXPECT(ok);
    ST_EXPECT_STR(g.probe().checkpoint, "cp_review");
    const std::string save = g.save_text();
    st::Game h;
    ST_EXPECT(make_patched(h, 1, loader, save));
    ST_EXPECT(h.load_chapter(""));
    m3::frames(h, 30);
    ST_EXPECT(m3::eval(h, "foil_lamp.lit") > 0.5f);
    ST_EXPECT_NEAR(m3::eval(h, "flame_hour(foil_lamp)"), 20.0f, 0.05f);
    // a fresh noon taper meets the restored 20:00 lamp: the taper is younger and gives
    const bool ok2 = m3::play(h,
                              "turn_to 12.0\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\n"
                              "expect flame_hour(taper) > 11.9 && flame_hour(taper) < 12.1\nmeet foil_lamp\n",
                              &err);
    if (!ok2) std::fprintf(stderr, "  part 2: %s\n", err.c_str());
    ST_EXPECT(ok2);
    ST_EXPECT_NEAR(m3::eval(h, "flame_hour(foil_lamp)"), 12.0f, 0.1f);
    ST_EXPECT_NEAR(m3::eval(h, "flame_hour(taper)"), 12.0f, 0.1f);
}

// Logic finding: a ride started by a trigger on the kneel's kindle was overwritten by Walk when
// the kneel beat ended; the ride never advanced again (soft-lock).
ST_TEST(review_a_ride_started_by_the_kneels_kindle_completes) {
    const std::string trig =
        "{\"id\": \"t_review_ride\", \"when\": \"lokum.flame_hour > 6.07 && lokum.flame_hour < 6.09\", "
        "\"do\": [{\"do\": \"ride\", \"ride\": \"balloon_ride\"}]}";
    st::Game g;
    ST_EXPECT(make_patched(g, 7, patched_loader("sandbox", trig)));
    ST_EXPECT(g.load_chapter("sandbox"));
    std::string err;
    const bool ok = m3::play(g, std::string(sandbox_to_dawn_lens) + "kindle dawn\n", &err);
    if (!ok) std::fprintf(stderr, "  %s\n", err.c_str());
    ST_EXPECT(ok);
    bool rode = false;
    for (int i = 0; i < 60 * 20; ++i) {
        g.update(1.0f / 60.0f, st::InputState{});
        g.frame();
        if (g.probe().lale_mode == "ride") rode = true;
    }
    ST_EXPECT(rode);
    ST_EXPECT(m3::eval(g, "balloon_ride.progress") > 0.99f);
    ST_EXPECT(m3::eval(g, "balloon_ride.active") < 0.5f);
    ST_EXPECT_STR(g.probe().lale_mode, "walk");
    ST_EXPECT(!g.probe().input_locked);
}

// Logic finding: the cap held at a lit Lokum in focus but beyond 1.2 m fell through and pinched
// the carried taper (R10 [action] / ACTION 2.2: the taper is pinched only with nothing in focus).
ST_TEST(review_cap_held_beyond_reach_of_a_focused_flame_does_nothing) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 1));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g,
                       "wait_until arrived timeout 5\nkindle sky\ngoto paw_2\npress companion\nwait_until lokum.settled timeout 20\n"
                       "goto taper_tin\npress interact\nmeet lokum\nexpect taper.lit\n",
                       &err));
    bool tested = false;
    for (int k = 0; k < 120 && !tested; ++k) {
        st::InputState in;
        in.move_x = 0.6f;
        g.update(1.0f / 60.0f, in);
        g.frame();
        m3::frames(g, 12);
        const st::GameProbe p = g.probe();
        if (p.fire_focus == "lokum" && p.fire_focus_dist > 1.3f && p.fire_focus_dist < 1.95f) {
            st::InputState c;
            c.down = st::button_bit(st::Button::Cap);
            c.pressed = c.down;
            g.update(1.0f / 60.0f, c);
            g.frame();
            c.pressed = 0;
            for (int i = 0; i < 50; ++i) {
                g.update(1.0f / 60.0f, c);
                g.frame();
            }
            m3::frames(g, 5);
            ST_EXPECT(m3::eval(g, "taper.lit") > 0.5f);
            ST_EXPECT(m3::eval(g, "lokum.flame") > 0.5f);
            tested = true;
        }
    }
    ST_EXPECT(tested);
}

namespace {
// A body that reports a NaN position (and an infinite velocity) every step.
class NanBody final : public st::PlayerBody {
public:
    void init(const st::Chapter&) override {}
    void place(st::Vec3 p, float face) override {
        pos_ = p;
        facing_ = face;
    }
    void step(const st::BodyIntent&, float, const std::vector<std::uint8_t>&) override {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        pos_ = st::Vec3{nan, pos_.y, pos_.z};
        facing_ = nan;
    }
    void attach(st::Vec3 p, float) override { pos_ = p; }
    void detach() override {}
    st::Vec3 position() const override { return pos_; }
    st::Vec3 velocity() const override { return st::Vec3{std::numeric_limits<float>::infinity(), 0.0f, 0.0f}; }
    bool grounded() const override { return true; }
    float facing() const override { return facing_; }
    st::StandState stand() const override { return st::StandState::Standing; }

private:
    st::Vec3 pos_;
    float facing_ = 1.0f;
};
std::unique_ptr<st::PlayerBody> make_nan_body(const st::Chapter&) { return std::unique_ptr<st::PlayerBody>(new NanBody()); }
bool finite3(st::Vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
}  // namespace

// Logic finding: the PlayerBody seam trusted the body: NaN reached the camera, Lokum and the save.
ST_TEST(review_a_body_reporting_nan_never_reaches_the_camera_lokum_or_the_save) {
    st::Game g;
    ST_EXPECT(make_patched(g, 3, m1::data_loader(), "", &make_nan_body));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    bool all_finite = true;
    for (int i = 0; i < 600; ++i) {
        st::InputState in;
        in.move_x = (i / 60) % 2 == 0 ? 1.0f : -1.0f;
        if (i % 97 == 0) in.pressed = st::button_bit(st::Button::Strike) | st::button_bit(st::Button::Companion);
        g.update(1.0f / 60.0f, in);
        const st::FrameView& f = g.frame();
        const st::GameProbe p = g.probe();
        if (!finite3(f.camera.pos) || !finite3(f.camera.target) || !finite3(p.lale) || !finite3(p.lokum) ||
            !std::isfinite(p.lale_facing) || std::fabs(p.lale_facing) != 1.0f) {
            all_finite = false;
        }
    }
    ST_EXPECT(all_finite);
    const std::string save = g.save_text();
    ST_EXPECT(save.find("[null") == std::string::npos);
    ST_EXPECT(save.find("nan") == std::string::npos);
}

// The guard passes a well-behaved body through unchanged (the rail body: same values).
ST_TEST(review_the_body_guard_passes_a_good_body_through_bit_for_bit) {
    std::unique_ptr<st::RailBody> a(new st::RailBody());
    st::GuardedBody b(std::unique_ptr<st::PlayerBody>(new st::RailBody()));
    st::Chapter c;
    const st::LoadResult lr = m1::load_text(m1::chapter_with(""), c);
    ST_EXPECT(lr.ok);
    a->init(c);
    b.init(c);
    a->place(st::Vec3{1.0f, 0.0f, 0.0f}, 1.0f);
    b.place(st::Vec3{1.0f, 0.0f, 0.0f}, 1.0f);
    std::vector<std::uint8_t> open(c.segments.size(), 1);
    for (int i = 0; i < 240; ++i) {
        st::BodyIntent in;
        in.move_x = i < 120 ? 1.0f : -0.5f;
        a->step(in, 1.0f / 120.0f, open);
        b.step(in, 1.0f / 120.0f, open);
        ST_EXPECT(a->position().x == b.position().x && a->position().y == b.position().y && a->position().z == b.position().z);
        ST_EXPECT(a->velocity().x == b.velocity().x);
        ST_EXPECT(a->facing() == b.facing());
    }
    ST_EXPECT_EQ(b.faults(), 0u);
}

// Authoring finding: while Lokum rides in the pack he was always the fire focus, so a lamp up a
// player-only ladder could never be met (soft-lock), and goto could not climb the ladder. The
// street fixture (the authoring reviewer's chapter) is played without the stay-spot workaround.
ST_TEST(review_a_lamp_up_a_ladder_is_met_with_lokum_in_the_pack) {
    std::string text;
    ST_EXPECT(m1::read_file(m1::fixture_root() + "/review/street_pack.sol", text));
    std::vector<sol::Command> cmds;
    std::vector<std::string> errors;
    ST_EXPECT(sol::parse("street_pack.sol", text, cmds, errors));
    st::Game g;
    ST_EXPECT(make_patched(g, 3, patched_loader("", "")));
    ST_EXPECT(g.load_chapter("street"));
    sol::Runner r(g, sol::Options{});
    const bool ok = r.run(cmds);
    if (!ok) std::fprintf(stderr, "%s\n  street_pack: %s\n", r.timeline().c_str(), r.error().c_str());
    ST_EXPECT(ok);
    ST_EXPECT(g.probe().complete);
}

namespace {
// Centre x of every on-canvas text command equal to label in the frame's UI list.
std::vector<float> glyph_xs(const st::FrameView& f, std::string_view label) {
    std::vector<float> xs;
    for (const st::UiCmd& c : f.ui.cmds) {
        if (c.kind != st::UiKind::Text || f.ui.text_of(c) != label || !(c.color.a > 0.05f)) continue;
        if (c.x < 0.0f || c.x > st::ui_width || c.y < 0.0f || c.y > st::ui_height) continue;
        xs.push_back(c.x);
    }
    return xs;
}
}  // namespace

// Authoring findings: the kindle prompt was hidden by any hands / Up / companion focus (a paw
// mark), and update() projected prompts with the camera of the previous frame() call (prompts at
// -1000 when frame() was not called). Two games, one calling frame() every tick and one never:
// the strike glyph "J" is on the canvas beside the companion's "Q" in both, at the same place.
ST_TEST(review_kindle_prompt_beside_the_paw_mark_prompt_and_independent_of_frame_calls) {
    std::vector<float> xs[2];
    std::vector<float> qs[2];
    for (int run = 0; run < 2; ++run) {
        st::Game g;
        ST_EXPECT(m3::make_game(g, 1));
        ST_EXPECT(g.load_chapter("sandbox_hour"));
        std::string err;
        ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto paw_2\npress companion\nwait_until lokum.settled timeout 20\n"
                              "goto paw_2\n",
                           &err));
        for (int i = 0; i < 40; ++i) {
            g.update(1.0f / 60.0f, st::InputState{});
            if (run == 0) g.frame();
        }
        ST_EXPECT_STR(g.probe().fire_focus, "lokum");
        // frame() has no side effects on the UI list built by update()
        const st::FrameView& f = g.frame();
        xs[run] = glyph_xs(f, "J");
        qs[run] = glyph_xs(f, "Q");
    }
    ST_EXPECT(!xs[0].empty() && !qs[0].empty());
    ST_EXPECT(xs[0] == xs[1]);
    ST_EXPECT(qs[0] == qs[1]);
}

// Authoring finding: no tool checked rigs, clip names or loc keys (DATA_FORMATS 6.1).
ST_TEST(review_references_check_rigs_clips_and_loc_keys) {
    st::Chapter c;
    std::string extra =
        "'meta': {'title': 'no_such_title_key', 'place': 'lens_evening'},"
        "'actors': [{'id': 'ghost', 'rig': 'no_such_rig', 'at': [1, 0, 0]}],"
        "'interactables': [{'id': 'wave_spot', 'at': 'n0', 'do': [{'do': 'lale_play', 'clip': 'no_such_clip'}, {'do': 'lale_play', 'clip': 'idle'}]}]";
    for (char& ch : extra) {
        if (ch == '\'') ch = '"';
    }
    const st::LoadResult lr = m1::load_text(m1::chapter_with(extra), c);
    if (!lr.ok) std::fprintf(stderr, "%s\n", m1::joined(lr.errors).c_str());
    ST_EXPECT(lr.ok);
    st::Loc loc;
    std::string lt;
    std::vector<std::string> le;
    ST_EXPECT(m1::read_file(m1::data_root() + "/loc/tr.json", lt));
    ST_EXPECT(loc.load("tr", "loc/tr.json", lt, le));
    std::vector<std::string> w;
    st::check_chapter_references(c, m1::catalog(), m1::data_loader(), &loc, w);
    auto has = [&w](const std::string& s) {
        for (const std::string& x : w) {
            if (x.find(s) != std::string::npos) return true;
        }
        return false;
    };
    ST_EXPECT(has("R1: actor \"ghost\": rig \"no_such_rig\""));
    ST_EXPECT(has("R2: action lale_play"));
    ST_EXPECT(has("clip \"no_such_clip\""));
    ST_EXPECT(!has("clip \"idle\""));
    ST_EXPECT(has("R3: meta.title: loc key \"no_such_title_key\""));
    ST_EXPECT(!has("meta.place"));
}

// Authoring finding: pad LB means Cap while the astrolabe is lowered and TurnBack while it is
// raised, and the FrameView does not say which. The contract (CORE_STATUS 5): the shell sends Cap
// AND TurnBack together for LB; the core reads TurnBack only while raised and starts no cap act
// while raised, so the one that does not apply is ignored.
ST_TEST(review_pad_lb_sends_cap_and_turn_back_together_and_the_core_takes_the_one_that_applies) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 1));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\ngoto taper_tin\npress interact\nmeet lokum\nexpect taper.lit\nturn_to 12.0\n", &err));
    const std::uint32_t lb = st::button_bit(st::Button::Cap) | st::button_bit(st::Button::TurnBack);
    // lowered: LB held does not turn the sky
    const float h0 = g.probe().hour;
    st::InputState lowered;
    lowered.down = lb;
    lowered.pressed = lb;
    g.update(1.0f / 60.0f, lowered);
    lowered.pressed = 0;
    for (int i = 0; i < 10; ++i) g.update(1.0f / 60.0f, lowered);
    m3::frames(g, 10);
    ST_EXPECT_NEAR(g.probe().hour, h0, 0.01f);
    // raised: LB held turns the sky back and never pinches the taper
    st::InputState raise;
    raise.down = st::button_bit(st::Button::Astrolabe);
    m3::frames(g, 30, raise);
    ST_EXPECT(g.probe().astrolabe_raised);
    const float h1 = g.probe().hour;
    st::InputState turn = raise;
    turn.down |= lb;
    turn.pressed = lb;
    g.update(1.0f / 60.0f, turn);
    turn.pressed = 0;
    m3::frames(g, 90, turn);
    ST_EXPECT(g.probe().hour < h1 - 0.05f);
    ST_EXPECT(m3::eval(g, "taper.lit") > 0.5f);
}
