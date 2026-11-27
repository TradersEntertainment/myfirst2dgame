// test_game.cpp - M3: the Game facade and st_sim's runner. D1 (the sample chapters complete by
// their solution scripts), D5 (save / load), determinism, the readiness seams for the action
// layer (a second body behind the same interface; the hold of N steps), the slice frames,
// robustness on bad input, and a micro-benchmark of update + frame.
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "m3_fixtures.h"
#include "st_frame_dump.h"
#include "st_rng.h"
#include "st_test.h"

namespace {

// Simulation state that must match between two runs (no presentation clocks).
std::string sim_digest(st::Game& g) {
    const st::GameProbe p = g.probe();
    std::string s;
    auto num = [&s](double v) {
        s += st::fmt_num(v, 5);
        s += ' ';
    };
    num(static_cast<double>(p.t));
    num(static_cast<double>(p.lale.x));
    num(static_cast<double>(p.lale.y));
    num(static_cast<double>(p.lokum.x));
    num(static_cast<double>(p.lokum.z));
    num(static_cast<double>(p.lokum_flame_hour));
    s += p.lale_mode + " " + p.lokum_mode + " " + p.held_item + " " + p.held_flame + " ";
    const st::FrameView& f = g.frame();
    for (const st::DynamicInstance& d : f.dynamics) {
        num(static_cast<double>(d.xform.pos.x));
        num(static_cast<double>(d.xform.pos.y));
        s += d.visible ? "v" : "h";
    }
    for (const st::HourPoolView& pv : f.hour_pools) {
        num(static_cast<double>(pv.id));
        num(static_cast<double>(pv.hour));
        num(static_cast<double>(pv.reach_m));
    }
    for (const st::Xform& j : f.puppet_joints) {
        num(static_cast<double>(j.pos.x));
        num(static_cast<double>(j.pos.y));
    }
    return s;
}

}  // namespace

ST_TEST(game_boots_without_a_chapter_and_rejects_bad_ids) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(!g.load_chapter("no_such_chapter"));
    m3::frames(g, 3);  // no world: still a valid empty frame
    ST_EXPECT(g.frame().chapter.empty());
    std::vector<st::AudioCmd> a;
    std::vector<st::PlatformCmd> p;
    g.drain_events(a, p);
    bool ok = false;
    g.eval("1 + 1", &ok, nullptr);
    ST_EXPECT(!ok);
    // a game without a file loader refuses to start
    st::Game bad;
    ST_EXPECT(!bad.init(st::PlatformHooks{}, st::Settings{}, "", st::LaunchOptions{}));
}

ST_TEST(game_first_run_language_menu_freezes_the_world) {
    st::Game g;
    st::PlatformHooks hooks;
    hooks.load_file = m1::data_loader();
    ST_EXPECT(g.init(hooks, st::Settings{}, "", st::LaunchOptions{}));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    const float t0 = g.probe().t;
    st::InputState in;
    in.move_x = 1.0f;
    m3::frames(g, 30, in);
    ST_EXPECT(g.frame().paused);
    ST_EXPECT(std::fabs(g.probe().lale.x - 6.0f) < 1e-4f);  // nothing moved under the menu
    ST_EXPECT(g.probe().t == t0);
    st::InputState ok;
    ok.pressed = ok.down = st::button_bit(st::Button::Interact);
    m3::frames(g, 1, ok);
    m3::frames(g, 30, in);
    ST_EXPECT(!g.frame().paused);
    ST_EXPECT(g.probe().lale.x > 6.2f);
    ST_EXPECT(g.save_text().find("\"language_chosen\": true") != std::string::npos);
}

ST_TEST(game_survives_nan_huge_dt_and_garbage_input) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("sandbox"));
    st::InputState in;
    in.move_x = std::nanf("");
    in.turn = 1.0e30f;
    in.turn_notches = std::nanf("");
    in.pressed = 0xffffffffu;
    in.down = 0xffffffffu;
    g.update(std::nanf(""), in);
    g.update(1.0e9f, in);
    g.update(-5.0f, in);
    for (int i = 0; i < 120; ++i) g.update(1.0f / 30.0f, in);
    const st::FrameView& f = g.frame();
    ST_EXPECT(std::isfinite(f.camera.pos.x) && std::isfinite(f.t));
    const st::GameProbe p = g.probe();
    ST_EXPECT(std::isfinite(p.lale.x) && std::isfinite(p.lokum.x));
}

ST_TEST(game_D1_calibration_loads_and_dumps) {
    st::Game g;
    ST_EXPECT(m3::make_game(g));
    ST_EXPECT(g.load_chapter("calibration"));
    const st::FrameView& f = g.frame();
    ST_EXPECT(f.statics.size() == 7);
    ST_EXPECT(f.lights.size() == 1);
    std::string out;
    st::dump_frame_json(f, st::DumpOptions{}, out);
    ST_EXPECT(out.find("\"chapter\":\"calibration\"") != std::string::npos);
    std::string err;
    ST_EXPECT(m3::solve_file(g, "calibration", &err));
    ST_EXPECT(g.probe().complete);
}

ST_TEST(game_D1_sandbox_completes_by_its_solution_script) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 7));
    ST_EXPECT(g.load_chapter("sandbox"));
    std::string err;
    double secs = 0.0;
    const bool ok = m3::solve_file(g, "sandbox", &err, &secs);
    if (!ok) std::fprintf(stderr, "  sandbox: %s\n", err.c_str());
    ST_EXPECT(ok);
    ST_EXPECT(g.probe().complete);
    // the chapter flow: completion, lens grant, checkpoints, postcard
    const std::string save = g.save_text();
    ST_EXPECT(save.find("\"sandbox\"") != std::string::npos);
    ST_EXPECT(save.find("\"test\"") != std::string::npos);  // the finale's lens
}

ST_TEST(game_D1_hour_garden_completes_and_its_frames_are_deterministic) {
    std::string first;
    for (int run = 0; run < 2; ++run) {
        st::Game g;
        ST_EXPECT(m3::make_game(g, 1));
        ST_EXPECT(g.load_chapter("sandbox_hour"));
        std::string err;
        const bool ok = m3::solve_file(g, "sandbox_hour", &err);
        if (!ok) std::fprintf(stderr, "  sandbox_hour: %s\n", err.c_str());
        ST_EXPECT(ok);
        std::string dump;
        st::dump_frame_json(g.frame(), st::DumpOptions{}, dump);
        if (run == 0) first = dump;
        else ST_EXPECT(dump == first);  // byte-equal across runs
    }
}

ST_TEST(game_readiness_a_second_body_plays_the_sandbox_behind_the_same_interface) {
    // A point that teleports between authored stand points: no rail, no segments, no junctions.
    st::Game g;
    ST_EXPECT(m3::make_game(g, 7));
    int created = 0;
    m3::TeleportBody* body = nullptr;
    g.set_body_factory([&created, &body](const st::Chapter& c) {
        ++created;
        auto b = std::make_unique<m3::TeleportBody>(c);
        body = b.get();
        return std::unique_ptr<st::PlayerBody>(std::move(b));
    });
    ST_EXPECT(g.load_chapter("sandbox"));
    ST_EXPECT_EQ(created, 1);
    std::string err;
    const bool ok = m3::solve_file(g, "sandbox", &err);
    if (!ok) std::fprintf(stderr, "  sandbox with the teleport body: %s\n", err.c_str());
    ST_EXPECT(ok);
    ST_EXPECT(g.probe().complete);
    ST_EXPECT(body != nullptr && body->teleports > 10);
}

ST_TEST(game_readiness_hold_of_n_steps_freezes_the_simulation_A8) {
    // Run A: K frames, a hold of N steps, M frames. Run B: K frames, M frames. After the hold the
    // simulation must be exactly B shifted by N steps; during it only flicker and the UI move.
    const int k_frames = 90;
    const int m_frames = 150;
    const int hold_steps = 36;  // 18 frames of 1/60 s
    std::string digest_a;
    std::string digest_b;
    for (int run = 0; run < 2; ++run) {
        st::Game g;
        ST_EXPECT(m3::make_game(g, 3));
        ST_EXPECT(g.load_chapter("sandbox_hour"));
        std::string err;
        ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nturn_to 12.0\nkindle dawn\n", &err));
        st::InputState walk;
        walk.move_x = 1.0f;
        m3::frames(g, k_frames, walk);
        if (run == 0) {
            const st::GameProbe before = g.probe();
            const std::uint64_t steps0 = before.step_index;
            float light0 = -1.0f;
            for (const st::LightView& l : g.frame().lights) {
                if (l.pool == 1) light0 = l.intensity_cd;
            }
            g.request_hold(hold_steps);
            ST_EXPECT(!g.frame().feedback.empty());  // a Hitstop event for the platform
            for (int i = 0; i < hold_steps / 2; ++i) {
                g.update(1.0f / 60.0f, walk);
                g.frame();
            }
            const st::GameProbe during = g.probe();
            ST_EXPECT_EQ(during.step_index, steps0);       // the step stood still
            ST_EXPECT(during.lale.x == before.lale.x);     // the body
            ST_EXPECT(during.lokum.x == before.lokum.x);   // Lokum
            ST_EXPECT(during.t == before.t);               // the sky
            float light1 = -1.0f;
            for (const st::LightView& l : g.frame().lights) {
                if (l.pool == 1) light1 = l.intensity_cd;
            }
            ST_EXPECT(light0 > 0.0f && light1 > 0.0f && light0 != light1);  // the flame flickers on
            ST_EXPECT_EQ(during.hold_left, 0);
        }
        m3::frames(g, m_frames, walk);
        (run == 0 ? digest_a : digest_b) = sim_digest(g);
    }
    ST_EXPECT(digest_a == digest_b);
}

ST_TEST(game_D5_save_and_load_mid_puzzle_are_byte_equal) {
    // Play the sandbox up to the rooster's checkpoint, take the save, load it twice: both loads
    // give byte-equal dumps over the next seconds, and the restored state is the saved one.
    st::Game g;
    ST_EXPECT(m3::make_game(g, 7));
    ST_EXPECT(g.load_chapter("sandbox"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait 0.1\nwait_until !locked() timeout 10\nwait_until locked() timeout 10\nwait 10\npress interact\n"
                          "goto bell\npress interact\nwait_until state(lokum, follow) timeout 5\ngoto corn\npress interact\n"
                          "goto perch_use\npress interact\nwait_until state(rooster, perched) timeout 30\nturn_to 6.0\n"
                          "wait_until crowed timeout 10\ngoto lens_case\npress interact\nwait_until has_lens(dawn) timeout 3\n"
                          "kindle dawn\nwait 1\n", &err));
    ST_EXPECT_STR(g.probe().checkpoint, "cp_crow");
    const std::string save = g.save_text();
    std::string dumps[2];
    for (int k = 0; k < 2; ++k) {
        st::Game h;
        ST_EXPECT(m3::make_game(h, 7, -1.0f, save));
        ST_EXPECT(h.load_chapter(""));  // "" = continue from the save
        ST_EXPECT_STR(h.probe().chapter, "sandbox");
        ST_EXPECT(m3::eval(h, "crowed") == 1.0f);
        ST_EXPECT(m3::eval(h, "corn_placed") == 1.0f);
        ST_EXPECT(m3::eval(h, "lokum.flame") == 1.0f);
        st::InputState walk;
        walk.move_x = -1.0f;
        m3::frames(h, 240, walk);
        st::DumpOptions opt;
        opt.include_statics = false;
        st::dump_frame_json(h.frame(), opt, dumps[k]);
    }
    ST_EXPECT(!dumps[0].empty() && dumps[0] == dumps[1]);
}

ST_TEST(game_slice_layer_1_variant_drops_cue_layers_2_to_6) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 1));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nturn_to 12.0\nkindle dawn\ngoto paw_2\npress companion\n"
                          "wait_until lokum.settled timeout 20\ngoto n_view\nwait 1.5\n", &err));
    const st::FrameView& f = g.frame();
    ST_EXPECT(!f.motes.empty());        // layer 2
    bool pool_light = false;
    for (const st::LightView& l : f.lights) pool_light = pool_light || l.pool != 0;
    ST_EXPECT(pool_light);              // layer 3
    bool voice = false;
    for (const st::AudioLoop& l : f.audio.loops) voice = voice || (l.id >= 7000u && l.id < 8000u);
    ST_EXPECT(voice);                   // layer 4
    bool tint = false;
    for (const st::PuppetPart& p : f.puppet_parts) tint = tint || p.has_tint;
    ST_EXPECT(tint);                    // layer 5: Lokum's glass shows the band
    const std::size_t pools = f.hour_pools.size();
    g.set_safe_layers(true);
    const st::FrameView& l1 = g.frame();
    ST_EXPECT(l1.motes.empty());
    for (const st::LightView& l : l1.lights) ST_EXPECT(l.pool == 0);
    for (const st::AudioLoop& l : l1.audio.loops) ST_EXPECT(!(l.id >= 7000u && l.id < 8000u));
    for (const st::PuppetPart& p : l1.puppet_parts) ST_EXPECT(!p.has_tint);
    ST_EXPECT_EQ(l1.hour_pools.size(), pools);  // the pools stay as data (debug)
    g.set_safe_layers(false);
    // layer 1 itself is unchanged: the cat at cottage 2 is at her door at noon (Dawn)
    ST_EXPECT(m3::eval(g, "state(c2_cat, at_door)") == 1.0f);
}

ST_TEST(game_notebook_opens_after_the_title_card_with_voices_and_closes_on_interact) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 7));
    ST_EXPECT(g.load_chapter("sandbox"));
    // the arrive trigger shows the title card at 1.5 s; the opening page follows it (5 s)
    m3::frames(g, 60 * 6);
    ST_EXPECT(g.probe().notebook_page.empty());
    m3::frames(g, 60);
    ST_EXPECT_STR(g.probe().notebook_page, "nb_open");
    ST_EXPECT(g.probe().input_locked);
    // closing before its hold does nothing
    st::InputState e;
    e.pressed = e.down = st::button_bit(st::Button::Interact);
    m3::frames(g, 1, e);
    ST_EXPECT_STR(g.probe().notebook_page, "nb_open");
    m3::frames(g, 60 * 10);
    m3::frames(g, 1, e);
    m3::frames(g, 2);
    ST_EXPECT(g.probe().notebook_page.empty());
}

ST_TEST(game_soak_random_input_keeps_invariants_D2) {
    st::Game g;
    ST_EXPECT(m3::make_game(g, 11));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    st::Rng rng(11, 3);
    for (int token = 0; token < 120; ++token) {
        st::InputState in;
        const std::uint32_t k = rng.below(8);
        if (k == 0) in.move_x = 1.0f;
        if (k == 1) in.move_x = -1.0f;
        if (k == 2) in.pressed = in.down = st::button_bit(st::Button::Interact);
        if (k == 3) in.pressed = in.down = st::button_bit(st::Button::Strike);
        if (k == 4) in.pressed = in.down = st::button_bit(st::Button::Companion);
        if (k == 5) {
            in.down = st::button_bit(st::Button::Astrolabe);
            in.turn = rng.signed_unit();
        }
        if (k == 6) in.down = st::button_bit(st::Button::Strike);
        const int n = 5 + static_cast<int>(rng.below(40));
        for (int i = 0; i < n; ++i) {
            g.update(1.0f / 60.0f, in);
            const st::FrameView& f = g.frame();
            in.pressed = 0;
            ST_EXPECT(std::isfinite(f.camera.pos.x) && f.hour >= 0.0f && f.hour < 24.0f);
            ST_EXPECT(f.motes.size() <= 256);
        }
    }
}

ST_TEST(game_micro_benchmark_update_and_frame) {
    // TECH_SPEC 4.1: update + frame < 0.5 ms for a chapter. Measured here on the Hour Garden (the
    // densest hour field of the samples: 32 places, up to 6 pools) with a walking input. The
    // assertion is generous (sanitizer and -O0 builds run this too); st_sim --bench is the
    // optimised measurement (see the M3 report).
    st::Game g;
    ST_EXPECT(m3::make_game(g, 1));
    ST_EXPECT(g.load_chapter("sandbox_hour"));
    std::string err;
    ST_EXPECT(m3::play(g, "wait_until arrived timeout 5\nkindle sky\n", &err));
    m3::frames(g, 30);
    const auto t0 = std::chrono::steady_clock::now();
    st::InputState in;
    for (int i = 0; i < 240; ++i) {
        in.move_x = (i / 60) % 2 == 0 ? 1.0f : -1.0f;
        g.update(1.0f / 60.0f, in);
        g.frame();
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / 240.0;
    std::fprintf(stderr, "  bench: update(1/60 s) + frame = %.1f us per frame in this build\n", us);
    ST_EXPECT(us < 20000.0);
}
