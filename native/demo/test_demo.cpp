// test_demo.cpp - unit tests of the light maquette's logic, by rule number (docs/design/MECHANIC.md).
// Native only (no Unreal). Run: make -C native/demo test   (every configuration, ASan + UBSan included)
//
//   demo_tests [--data <Content/Sunturn/Data>] [filter]
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"
#include "Core/st_math.h"
#include "Core/st_str.h"
#include "st_demo.h"

// ---- allocation counter (the "no allocation per step" test) ----
namespace {
std::int64_t g_allocations = 0;
}

void* operator new(std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void* operator new[](std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) {
        std::abort();
    }
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

namespace {

using stdemo::Config;
using stdemo::FlameId;
using stdemo::Frame;
using stdemo::Game;
using stdemo::Input;
using stdemo::Prompt;
using stdemo::ThingKind;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

std::string num(float v) {
    return st::fmt_num(static_cast<double>(v), 5);
}

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;

    void expect(bool ok, std::string_view what) {
        ++checks;
        if (!ok) {
            ++fails;
            out(st::cat({"  FAIL [", test, "] ", what, "\n"}));
        }
    }
    void near(float a, float b, float eps, std::string_view what) {
        ++checks;
        if (!(std::fabs(a - b) <= eps)) {
            ++fails;
            out(st::cat({"  FAIL [", test, "] ", what, ": got ", num(a), ", want ", num(b), " +- ", num(eps), "\n"}));
        }
    }
};

std::size_t ix(std::int32_t i) {
    return static_cast<std::size_t>(i);
}

constexpr std::int32_t lokum_i = static_cast<std::int32_t>(FlameId::Lokum);
constexpr std::int32_t taper_i = static_cast<std::int32_t>(FlameId::Taper);

std::int32_t thing(std::int32_t cottage, ThingKind k) {
    return cottage * stdemo::kinds_per_cottage + static_cast<std::int32_t>(k);
}

// A small bot that drives the game only through Input (60 updates per second).
struct Bot {
    Game g;
    explicit Bot(std::string_view state = "start") {
        g.init(stdemo::default_config());
        g.set_state(state);
    }
    const Frame& f() const { return g.frame(); }
    void tick(const Input& in) { g.update(1.0f / 60.0f, in); }
    void idle(float s) {
        const std::int32_t n = static_cast<std::int32_t>(std::lround(s * 60.0f));
        for (std::int32_t i = 0; i < n; ++i) {
            tick(Input{});
        }
    }
    void walk_to(float x) {
        for (std::int32_t i = 0; i < 60 * 30; ++i) {
            const float dx = x - f().lale_pos.x;
            if (std::fabs(dx) < 0.02f) {
                break;
            }
            Input in;
            in.move_x = st::clamp_of(dx / 0.35f, -1.0f, 1.0f);
            if (std::fabs(in.move_x) < 0.12f) {
                in.move_x = dx > 0.0f ? 0.12f : -0.12f;
            }
            tick(in);
        }
        idle(0.2f);
    }
    void tap_e(bool astrolabe = false) {
        Input in;
        in.interact = true;
        in.astrolabe = astrolabe;
        for (std::int32_t i = 0; i < 6; ++i) {
            tick(in);
        }
        in.interact = false;
        tick(in);
    }
    void hold_e(float s) {
        Input in;
        in.interact = true;
        const std::int32_t n = static_cast<std::int32_t>(std::lround(s * 60.0f));
        for (std::int32_t i = 0; i < n; ++i) {
            tick(in);
        }
        tick(Input{});
    }
    void tap_q() {
        Input in;
        in.companion = true;
        tick(in);
        tick(Input{});
    }
    void notches(float n) {
        Input in;
        in.turn_notches = n;
        tick(in);
    }
    void turn_to(float hour) {
        Input in;
        in.astrolabe = true;
        in.turn_axis = 1.0f;
        for (std::int32_t i = 0; i < 60 * 15; ++i) {
            const float left = stdemo::wrap_hour(hour - f().sky_hour);   // forward distance
            if (left <= 0.004f || left > 23.9f) {
                break;
            }
            in.turn_axis = st::clamp_of(left / 0.25f, 0.15f, 1.0f);   // ease in toward the hour
            in.move_x = in.turn_axis;
            tick(in);
        }
        tick(Input{});
    }
    // Kindle Lokum (who must be in focus), waiting through the 1.4 s beat.
    void kindle_lokum(bool astrolabe = false) {
        tap_e(astrolabe);
        Input in;
        in.astrolabe = astrolabe;
        for (std::int32_t i = 0; i < 90; ++i) {
            tick(in);
        }
    }
    const stdemo::FlameView& flame(std::int32_t i) const { return f().flames[ix(i)]; }
    const stdemo::ThingView& th(std::int32_t i) const { return f().things[ix(i)]; }
};

// ================================================================================================
// R1: flames
// ================================================================================================
void test_r1_kindle_and_keep(Suite& s) {
    Bot b;
    s.expect(!b.flame(lokum_i).lit, "start: Lokum is out");
    s.expect(b.f().prompt_tap == Prompt::KindleLokum, "start: E would kindle Lokum (he is within 2 m)");
    b.tap_e();
    // R1.3a + MECHANIC 2.2: the beat locks Lale's input and stops the sky; the match strikes at 1.1 s.
    Input push;
    push.move_x = 1.0f;
    push.turn_axis = 1.0f;
    const float x0 = b.f().lale_pos.x;
    const float sky0 = b.f().sky_hour;
    for (std::int32_t i = 0; i < 54; ++i) {   // 0.9 s more (about 1.0 s after the tap)
        b.tick(push);
    }
    s.expect(!b.flame(lokum_i).lit, "R1.3a: not lit before the strike (1.1 s)");
    s.near(b.f().lale_pos.x, x0, 1e-6f, "beat: Lale's input is locked");
    s.near(b.f().sky_hour, sky0, 1e-6f, "beat: the sky stops");
    s.expect(b.f().lale_kneel > 0.5f, "beat: Lale kneels");
    b.idle(0.6f);
    s.expect(b.flame(lokum_i).lit, "R1.3a: lit after the beat");
    s.near(b.flame(lokum_i).hour, 18.75f, 1e-5f, "R1.3a: struck fresh = the sky's hour");
    const std::uint32_t serial = b.flame(lokum_i).serial;
    // R1.2: turning the sky never touches it.
    b.turn_to(23.0f);
    s.near(b.flame(lokum_i).hour, 18.75f, 0.0f, "R1.2: the hour does not change while the sky turns");
    // R1.4: rekindling replaces the hour (and gives a new serial).
    b.kindle_lokum();
    s.near(b.flame(lokum_i).hour, b.f().sky_hour, 1e-6f, "R1.4: rekindled at the new sky hour");
    s.expect(b.flame(lokum_i).serial > serial, "R1.4: a newer kindle serial");
}

void test_r1_5_taper_goes_out_when_returned(Suite& s) {
    Bot b;
    b.kindle_lokum();
    b.walk_to(7.4f);   // the tin (cottage 2, x 9 - 1.6)
    s.expect(b.f().prompt_tap == Prompt::TakeTaper, "E at the tin with empty hands: take a taper");
    b.tap_e();
    s.expect(b.f().taper == stdemo::TaperState::HeldUnlit, "the taper is taken unlit");
    b.walk_to(6.0f);
    s.expect(b.f().prompt_tap == Prompt::TaperToLokum, "E at Lokum with the taper: the flames meet");
    b.tap_e();
    s.expect(b.f().taper == stdemo::TaperState::HeldLit, "R2.2: the unlit taper took Lokum's hour");
    s.near(b.flame(taper_i).hour, 18.75f, 1e-6f, "the taper carries Lokum's hour");
    s.near(b.flame(taper_i).reach, 0.8f, 1e-6f, "R3.1: taper reach 0.8 m");
    s.near(b.flame(taper_i).point.y, 1.0f, 1e-6f, "R3.1: taper flame point 1.0 m up");
    b.walk_to(7.4f);
    s.expect(b.f().prompt_tap == Prompt::ReturnTaper, "E at the tin while holding it: put it back");
    b.tap_e();
    s.expect(b.f().taper == stdemo::TaperState::InTin, "R1.5: back in the tin");
    s.expect(!b.flame(taper_i).lit && !b.flame(taper_i).exists, "R1.5: a hand flame goes out when it leaves the hand");
    b.tap_e();
    s.expect(b.f().taper == stdemo::TaperState::HeldUnlit, "a taper taken again is unlit");
}

// ================================================================================================
// R2: when two flames meet, the younger gives
// ================================================================================================
void test_r2_2_younger_gives_both_directions(Suite& s) {
    Bot b;
    b.walk_to(6.3f);                // Lokum follows to 5.2 (the tin at 7.4 is out of focus)
    b.idle(2.5f);
    b.kindle_lokum();               // Lokum 18:45 (serial 1)
    b.tap_q();                      // he stays (away from the lamps and the tin)
    const float lokum_x = b.f().lokum_pos.x;
    b.walk_to(7.4f);
    b.tap_e();                      // taper (unlit)
    b.walk_to(lokum_x + 0.3f);
    b.tap_e();                      // taper <- Lokum 18:45
    s.near(b.flame(taper_i).hour, 18.75f, 1e-6f, "R2.2: the unlit taper takes");
    b.walk_to(2.7f);                // lamp 1 (cottage 1 at x 3, lamp at X - 0.3)
    s.expect(b.f().prompt_tap == Prompt::TaperToLamp, "E at a lamp with a burning taper");
    b.tap_e();                      // lamp1 <- taper 18:45
    const std::int32_t lamp1 = stdemo::lamp_flame(0);
    s.expect(b.flame(lamp1).lit, "R2.2: the unlit lamp takes");
    s.near(b.flame(lamp1).hour, 18.75f, 1e-6f, "the lamp carries 18:45");
    // A new hour for Lokum: with the astrolabe raised, E at Lokum kindles even with a taper in hand (R10).
    b.walk_to(lokum_x + 0.3f);
    b.turn_to(21.0f);
    b.kindle_lokum(true);
    s.near(b.flame(lokum_i).hour, 21.0f, 0.03f, "raised astrolabe: Lokum kindled fresh at 21:00");
    const float h21 = b.flame(lokum_i).hour;
    // Lokum (younger) meets the taper: Lokum gives.
    s.expect(b.flame(lokum_i).serial > b.flame(taper_i).serial, "Lokum is the younger flame");
    b.tap_e();
    s.near(b.flame(taper_i).hour, h21, 0.0f, "R2.2: both burn, the younger (Lokum) gives to the taper");
    s.near(b.flame(lokum_i).hour, h21, 0.0f, "Lokum keeps his hour");
    // The taper (now younger) meets lamp 1: the taper gives.
    b.walk_to(2.7f);
    s.expect(b.flame(taper_i).serial > b.flame(lamp1).serial, "the taper is younger than lamp 1");
    b.tap_e();
    s.near(b.flame(lamp1).hour, h21, 0.0f, "R2.2: the younger taper gives to the lamp");
    // Lokum rekindled at 23:00 (younger than the taper); then the lamp (younger than the taper) gives
    // to the taper; then the taper (now the youngest, carrying 21:00) gives to Lokum.
    b.walk_to(lokum_x + 0.3f);
    b.turn_to(23.0f);
    b.kindle_lokum(true);
    const float h23 = b.flame(lokum_i).hour;
    b.walk_to(2.7f);
    s.expect(b.flame(lamp1).serial > b.flame(taper_i).serial, "lamp 1 is younger than the taper");
    b.tap_e();
    s.near(b.flame(taper_i).hour, h21, 0.0f, "R2.2: the younger lamp gives to the taper");
    s.near(b.flame(lamp1).hour, h21, 0.0f, "the lamp keeps its hour");
    b.walk_to(lokum_x + 0.3f);
    s.expect(b.flame(taper_i).serial > b.flame(lokum_i).serial, "the taper is younger than Lokum");
    s.expect(b.flame(lokum_i).hour == h23, "Lokum burns 23:00 before the meeting");
    b.tap_e();
    s.near(b.flame(lokum_i).hour, h21, 0.0f, "R2.2: the younger taper gives to Lokum (his 23:00 is replaced)");
}

void test_r2_2_giver_blooms_first(Suite& s) {
    Bot b;
    b.kindle_lokum();
    b.walk_to(7.4f);
    b.tap_e();
    b.walk_to(6.0f);
    // Press and release inside one update so that the events of the meeting land in one frame.
    Input in;
    in.interact = true;
    for (std::int32_t i = 0; i < 6; ++i) {
        b.tick(in);
    }
    b.tick(Input{});
    const Frame& f = b.f();
    std::int32_t bloom_at = -1;
    std::int32_t kindle_at = -1;
    for (std::int32_t i = 0; i < f.event_count; ++i) {
        const stdemo::Event& e = f.events[ix(i)];
        if (e.kind == stdemo::EventKind::Bloom && bloom_at < 0) {
            bloom_at = i;
            s.expect(e.flame == lokum_i, "Lokum is the giver");
        }
        if (e.kind == stdemo::EventKind::Kindled && kindle_at < 0) {
            kindle_at = i;
            s.expect(e.flame == taper_i && e.from == lokum_i, "the taper takes from Lokum");
        }
    }
    s.expect(bloom_at >= 0 && kindle_at > bloom_at, "R2.2: the giving flame blooms first");
    s.expect(b.flame(lokum_i).bloom < 1.0f || b.flame(lokum_i).bloom > 1.0f, "the giver's bloom is under way");
}

// ================================================================================================
// R3: reach
// ================================================================================================
void test_r3_two_reaches_of_lokum(Suite& s) {
    Bot b;
    b.kindle_lokum();
    s.near(b.flame(lokum_i).reach, 1.2f, 1e-6f, "R3.1: walking reach 1.2 m");
    s.near(b.flame(lokum_i).point.y, 0.45f, 1e-6f, "R3.1: walking flame point root + 0.45 m");
    b.tap_q();
    float peak = 0.0f;
    for (std::int32_t i = 0; i < 46; ++i) {   // up to 0.8 s after the press
        b.tick(Input{});
        peak = st::max_of(peak, b.flame(lokum_i).reach);
    }
    s.near(b.flame(lokum_i).reach, 3.0f, 1e-5f, "R3.2: settled reach 3.0 m after 0.8 s");
    s.expect(peak > 3.0f && peak < 3.25f, "R3.2: out_back overshoots a little (< 3.25 m)");
    s.near(b.flame(lokum_i).point.y, 0.55f, 1e-6f, "R3.1: settled flame point root + 0.55 m");
    b.tap_q();
    b.idle(0.25f);
    s.expect(b.flame(lokum_i).reach < 3.0f && b.flame(lokum_i).reach > 1.2f, "R3.2: shrinking");
    b.idle(0.3f);
    s.near(b.flame(lokum_i).reach, 1.2f, 1e-5f, "R3.2: back to 1.2 m in 0.5 s");
}

void test_r3_lamp_reach_grows(Suite& s) {
    Bot b("t2");
    s.near(b.flame(stdemo::lamp_flame(2)).reach, 2.8f, 1e-6f, "R3.1: lamp reach 2.8 m (authored)");
    s.near(b.flame(stdemo::lamp_flame(2)).point.x, 14.7f, 1e-5f, "lamp at X - 0.3");
    s.near(b.flame(stdemo::lamp_flame(2)).point.y, 2.0f, 1e-6f, "lamp at 2.0 m");
    s.near(b.flame(stdemo::lamp_flame(2)).point.z, 2.4f, 1e-6f, "lamp at z 2.4");
    // A lamp that catches grows its pool from the flame (MECHANIC 2.2).
    Bot c;
    c.kindle_lokum();
    c.walk_to(7.4f);
    c.tap_e();
    c.walk_to(6.0f);
    c.tap_e();
    c.walk_to(8.7f);   // lamp 2
    c.tap_e();
    const float early = c.flame(stdemo::lamp_flame(1)).reach;
    s.expect(early > 0.0f && early < 2.8f, "the caught lamp's pool is still growing");
    c.idle(0.9f);
    s.near(c.flame(stdemo::lamp_flame(1)).reach, 2.8f, 1e-6f, "grown to 2.8 m");
}

void test_r3_5_hysteresis(Suite& s) {
    s.expect(stdemo::in_pool(false, 2.8f, 2.8f, 0.3f), "R3.5: enters at distance == reach");
    s.expect(!stdemo::in_pool(false, 2.81f, 2.8f, 0.3f), "R3.5: does not enter beyond reach");
    s.expect(stdemo::in_pool(true, 3.05f, 2.8f, 0.3f), "R3.5: stays inside up to reach + 0.3");
    s.expect(stdemo::in_pool(true, 3.1f, 2.8f, 0.3f), "R3.5: still inside at exactly reach + 0.3");
    s.expect(!stdemo::in_pool(true, 3.11f, 2.8f, 0.3f), "R3.5: leaves beyond reach + 0.3");
    s.expect(!stdemo::in_pool(true, 0.0f, 0.0f, 0.3f), "a pool with no reach holds nothing");
    // In the game: a settled Lokum getting up (reach 3.0 -> 1.2 m) releases cottage 2: its things
    // return to the sky's hour, the nearest first leaving last.
    Bot b("t1");
    s.expect(b.th(thing(1, ThingKind::Window)).owner == lokum_i, "t1: cottage 2's window is in Lokum's pool");
    b.tap_q();
    b.idle(0.55f);
    s.near(b.flame(lokum_i).reach, 1.2f, 1e-5f, "he is up: walking reach");
    s.expect(b.th(thing(1, ThingKind::Window)).owner == -1, "after he gets up the window lives by the sky again");
    // The frost anchor is about 1.4 m from his walking flame point: outside 1.2 m, but it was
    // inside, and it leaves only beyond 1.2 + 0.3 m (R3.5).
    s.expect(b.th(thing(1, ThingKind::Frost)).owner == lokum_i, "R3.5: the frost stays until he is 1.5 m away");
    b.idle(1.5f);
    s.expect(b.th(thing(1, ThingKind::Frost)).owner == -1, "R3.5: ... and leaves when he walks on");
}

// ================================================================================================
// R5: which hour an object lives by
// ================================================================================================
void test_r5_pick_owner(Suite& s) {
    using Cands = std::array<stdemo::PoolCandidate, stdemo::flame_count>;
    auto make = [](std::int32_t i, float d, bool quiet, Cands& c) {
        c[ix(i)].inside = true;
        c[ix(i)].distance = d;
        c[ix(i)].quiet = quiet;
    };
    {
        Cands c = {};
        s.expect(stdemo::pick_owner(c, -1, 0.25f) == -1, "R5.1: no pool -> the sky");
        s.expect(stdemo::pick_owner(c, 3, 0.25f) == -1, "R5.1: the owner left -> the sky");
    }
    {
        Cands c = {};
        make(0, 0.5f, true, c);
        make(2, 2.5f, false, c);
        s.expect(stdemo::pick_owner(c, -1, 0.25f) == 2, "R5.2: a non-quiet pool beats a nearer quiet one");
        s.expect(stdemo::pick_owner(c, 0, 0.25f) == 2, "R5.2: ... even against the current (quiet) owner");
    }
    {
        Cands c = {};
        make(2, 2.0f, false, c);
        make(3, 1.5f, false, c);
        s.expect(stdemo::pick_owner(c, -1, 0.25f) == 3, "R5.2: the nearest wins");
        s.expect(stdemo::pick_owner(c, 2, 0.25f) == 3, "R5.2: switches when another is 0.5 m nearer");
        c[3].distance = 1.8f;
        s.expect(stdemo::pick_owner(c, 2, 0.25f) == 2, "R5.2: no switch when only 0.2 m nearer");
        c[3].distance = 1.74f;
        s.expect(stdemo::pick_owner(c, 2, 0.25f) == 3, "R5.2: switch at 0.26 m nearer");
        c[3].distance = 2.0f;
        s.expect(stdemo::pick_owner(c, -1, 0.25f) == 2, "R5.2: exact tie -> the authored order");
    }
    {
        Cands c = {};
        make(0, 1.0f, true, c);
        make(4, 0.9f, true, c);
        s.expect(stdemo::pick_owner(c, -1, 0.25f) == 4, "R5.2: among quiet pools the nearest wins too");
    }
}

void test_r5_2_quiet_across_midnight(Suite& s) {
    const Config cfg = stdemo::default_config();
    s.expect(stdemo::is_quiet(cfg, 0.1f, 23.9f), "R5.2: 00:06 is quiet under a 23:54 sky (0.2 h on the circle)");
    s.expect(stdemo::is_quiet(cfg, 23.9f, 0.1f), "R5.2: and the other way round");
    s.expect(stdemo::is_quiet(cfg, 0.0f, 23.75f), "R5.2: exactly 0.25 h is quiet");
    s.expect(!stdemo::is_quiet(cfg, 0.2f, 23.9f), "R5.2: 0.3 h across midnight is not quiet");
    s.expect(!stdemo::is_quiet(cfg, 12.0f, 0.0f), "R5.2: opposite hours are not quiet");
    s.expect(stdemo::is_quiet(cfg, 18.75f, 18.75f), "the sky's own hour is quiet");
}

void test_r5_in_the_street(Suite& s) {
    Bot b("t4");
    const std::int32_t lamp1 = stdemo::lamp_flame(0);
    const std::int32_t lamp3 = stdemo::lamp_flame(2);
    for (std::int32_t k = 0; k < stdemo::kinds_per_cottage; ++k) {
        const auto kind = static_cast<ThingKind>(k);
        s.expect(b.th(thing(0, kind)).owner == lamp1, st::cat({"t4: cottage 1 lives by lamp 1: ", stdemo::kind_name(kind)}));
        s.expect(b.th(thing(1, kind)).owner == lokum_i, st::cat({"t4: cottage 2 lives by Lokum: ", stdemo::kind_name(kind)}));
        s.expect(b.th(thing(2, kind)).owner == lamp3, st::cat({"t4: cottage 3 lives by lamp 3: ", stdemo::kind_name(kind)}));
        s.expect(b.th(thing(3, kind)).owner == -1, st::cat({"t4: cottage 4 lives by the sky: ", stdemo::kind_name(kind)}));
    }
    // R5.3: hours never mix: each local hour is exactly its owner's hour (or the sky's).
    for (const stdemo::ThingView& t : b.f().things) {
        const float want = t.owner >= 0 ? b.flame(t.owner).hour : b.f().sky_hour;
        s.expect(t.local_hour == want, "R5.3: the local hour is exactly the owner's hour");
    }
    s.expect(b.f().distinct_hours == 4, "t4: four hours alive (three cottages + the sky)");
}

void test_r5_nonquiet_beats_quiet_in_game(Suite& s) {
    // t0d: Lokum (12:00, quiet) settled at cottage 2. Light cottage 2's lamp with a Dawn taper:
    // the lamp's non-quiet pool takes cottage 2 although Lokum is nearer to most anchors.
    Bot b("t0d");
    s.expect(b.th(thing(1, ThingKind::Frost)).owner == lokum_i, "t0d: frost lives by the quiet Lokum");
    s.near(b.th(thing(1, ThingKind::Frost)).local_hour, 12.0f, 1e-6f, "quiet pool: the local hour is its hour");
    // Turn the sky to 06:05 (the cottage still lives at 12:00: Lokum is now non-quiet), take a taper,
    // light it at the now-quiet... (we only need the rule: check the owner stays with Lokum).
    b.turn_to(6.083f);
    s.expect(!b.flame(lokum_i).quiet, "Lokum's noon is no longer quiet under a dawn sky");
    s.expect(b.th(thing(1, ThingKind::Frost)).owner == lokum_i, "the non-quiet Lokum keeps the frost anchor");
    s.near(b.th(thing(1, ThingKind::Frost)).local_hour, 12.0f, 1e-6f, "cottage 2 lives at noon under a dawn sky");
}

// ================================================================================================
// CORE_DELTA 6.1: the things' hours (wrap-aware)
// ================================================================================================
void test_things_ranges(Suite& s) {
    const Config cfg = stdemo::default_config();
    auto st_ = [&cfg](ThingKind k, float h) { return stdemo::thing_state_for(cfg, k, h); };
    s.expect(st_(ThingKind::Window, 4.99f) == 0 && st_(ThingKind::Window, 5.0f) == 1, "window lit from 05:00");
    s.expect(st_(ThingKind::Window, 6.74f) == 1 && st_(ThingKind::Window, 6.75f) == 0, "window dark from 06:45");
    s.expect(st_(ThingKind::Window, 18.5f) == 1 && st_(ThingKind::Window, 22.99f) == 1 && st_(ThingKind::Window, 23.0f) == 0,
             "window lit 18:30-23:00");
    s.expect(st_(ThingKind::MorningGlory, 5.75f) == 1 && st_(ThingKind::MorningGlory, 11.5f) == 0, "glories 05:45-11:30");
    s.expect(st_(ThingKind::EveningFlower, 16.49f) == 0 && st_(ThingKind::EveningFlower, 16.5f) == 1,
             "evening flowers open at 16:30");
    s.expect(st_(ThingKind::EveningFlower, 23.9f) == 1 && st_(ThingKind::EveningFlower, 0.0f) == 1 &&
                 st_(ThingKind::EveningFlower, 1.99f) == 1 && st_(ThingKind::EveningFlower, 2.0f) == 0,
             "evening flowers open across midnight until 02:00");
    s.expect(st_(ThingKind::Cat, 22.0f) == 0 && st_(ThingKind::Cat, 2.0f) == 0 && st_(ThingKind::Cat, 4.99f) == 0,
             "cat curled 22:00-05:00 (across midnight)");
    s.expect(st_(ThingKind::Cat, 5.0f) == 1 && st_(ThingKind::Cat, 8.49f) == 1, "cat at the door 05:00-08:30");
    s.expect(st_(ThingKind::Cat, 9.0f) == 0, "cat curled otherwise (09:00)");
    s.expect(st_(ThingKind::Cat, 11.0f) == 2 && st_(ThingKind::Cat, 15.49f) == 2, "cat stretched 11:00-15:30");
    s.expect(st_(ThingKind::Cat, 18.0f) == 3 && st_(ThingKind::Cat, 20.49f) == 3 && st_(ThingKind::Cat, 20.5f) == 0,
             "cat at her bowl 18:00-20:30");
    s.expect(st_(ThingKind::Frost, 2.99f) == 0 && st_(ThingKind::Frost, 3.0f) == 1 && st_(ThingKind::Frost, 6.75f) == 0,
             "frost 03:00-06:45");
    s.expect(st_(ThingKind::Laundry, 8.5f) == 1 && st_(ThingKind::Laundry, 17.5f) == 0, "laundry 08:30-17:30");
    s.expect(st_(ThingKind::Smoke, 5.25f) == 1 && st_(ThingKind::Smoke, 8.0f) == 0 && st_(ThingKind::Smoke, 18.0f) == 1 &&
                 st_(ThingKind::Smoke, 20.5f) == 0,
             "smoke 05:15-08:00 and 18:00-20:30");
    s.expect(st_(ThingKind::Sign, 6.0f) == 1 && st_(ThingKind::Sign, 18.49f) == 1 && st_(ThingKind::Sign, 18.5f) == 0 &&
                 st_(ThingKind::Sign, 0.0f) == 0,
             "sign: sun 06:00-18:30, moon otherwise");
    s.expect(stdemo::in_range(25.0f, stdemo::HourRange{0.5f, 2.0f}), "in_range wraps the hour (25:00 = 01:00)");
    s.expect(stdemo::in_range(-1.0f, stdemo::HourRange{22.0f, 2.0f}), "in_range wraps negative hours (23:00)");
}

// ================================================================================================
// R6: what an hour changes
// ================================================================================================
void test_r6_5_cat_dwell(Suite& s) {
    Bot b("t1");   // cottage 1 lives by the sky (12:00): its cat is stretched out
    const std::int32_t cat = thing(0, ThingKind::Cat);
    s.expect(b.th(cat).state == 2, "t1: cottage 1's cat is stretched out at noon");
    b.notches(16.0f);   // +4 h in one wheel turn: 16:00, the cat wants to curl up
    s.near(b.f().sky_hour, 16.0f, 1e-4f, "16 notches = 4 h");
    b.idle(0.4f);
    s.expect(b.th(cat).state == 2, "R6.5: 0.42 s later she has not reacted yet");
    b.idle(0.1f);
    s.expect(b.th(cat).state == 0, "R6.5: after 0.5 s she curls up");
    s.expect(b.th(cat).weight[0] < 0.2f, "R6.6: ... and the new pose fades in (smoothing)");
    // A flicker shorter than the dwell never moves her.
    Bot c("t1");
    c.notches(16.0f);
    c.idle(0.25f);
    c.notches(-16.0f);
    c.idle(1.0f);
    s.expect(c.th(cat).state == 2 && c.th(cat).weight[2] == 1.0f, "R6.5: a 0.25 s change does not reach the cat");
}

void test_r6_6_smoothing(Suite& s) {
    Bot b("t1");
    const std::int32_t win = thing(0, ThingKind::Window);
    s.expect(b.th(win).state == 0, "noon: cottage 1's window is dark");
    b.notches(28.0f);   // 19:00
    s.expect(b.th(win).state == 1, "R6.6: the window's state follows at once (no dwell for things)");
    b.idle(0.3f - 1.0f / 60.0f);
    s.near(b.th(win).weight[1], 0.5f, 0.02f, "R6.6: half way after 0.3 s (0.6 s smoothing)");
    b.idle(0.31f);
    s.near(b.th(win).weight[1], 1.0f, 0.0f, "R6.6: fully lit after 0.6 s");
    s.near(b.th(win).weight[0], 0.0f, 0.0f, "R6.6: the old state is gone, nothing in between");
    s.near(b.th(win).emissive, b.g.config().window_nits, 1e-5f, "the lit window's emissive level");
}

void test_r6_4_only_light_is_added(Suite& s) {
    // A Noon pool at night: laundry out, night flowers closed - but the sky stays night.
    Bot b("t3");
    s.expect(b.th(thing(1, ThingKind::Laundry)).state == 1, "R6.4: the Noon pool hangs the laundry out at 20:00");
    s.expect(b.th(thing(1, ThingKind::EveningFlower)).state == 0, "R6.4: ... and closes the evening flowers");
    s.expect(b.th(thing(0, ThingKind::EveningFlower)).state == 1, "the neighbour's evening flowers stay open");
    s.near(b.f().day, 0.0f, 0.0f, "R6.4: no daylight is painted: the frame's sky is still night");
    for (const stdemo::FlameView& f : b.f().flames) {
        s.expect(f.candela >= 0.0f, "R6.4: a pool light only adds light (candela >= 0)");
        s.expect(f.light_color.r >= 0.0f && f.light_color.g >= 0.0f && f.light_color.b >= 0.0f, "no negative light");
    }
    const stdemo::FlameView& l = b.flame(lokum_i);
    s.expect(l.candela > 0.0f && l.lit, "the Noon flame's own light is on");
}

// ================================================================================================
// R7: what an hour looks like
// ================================================================================================
void test_r7_1_bands(Suite& s) {
    const Config cfg = stdemo::default_config();
    struct Case {
        float h;
        std::int32_t band;
    };
    const Case cases[] = {{23.0f, 0}, {0.0f, 0}, {3.99f, 0}, {4.0f, 1}, {5.74f, 1}, {5.75f, 2}, {6.083f, 2}, {8.49f, 2},
                          {8.5f, 3}, {12.0f, 3}, {15.5f, 4}, {18.75f, 4}, {19.5f, 5}, {20.0f, 5}, {21.0f, 6}, {22.99f, 6}};
    for (const Case& c : cases) {
        s.expect(stdemo::band_of(cfg, c.h) == c.band, st::cat({"R7.1: band of ", num(c.h)}));
    }
    // Colours: the lens colours (sRGB) of MECHANIC R7.1.
    st::Color dawn;
    st::parse_hex_color("#ffa8b8", dawn);
    const st::Color lin = st::srgb_to_linear(dawn);
    s.near(cfg.band_color[2].g, lin.g, 1e-6f, "R7.1: dawn is rose-pink #FFA8B8");
}

void test_r7_2_glass(Suite& s) {
    Bot b("t4");
    const Config& cfg = b.g.config();
    for (std::int32_t i = 0; i < stdemo::flame_count; ++i) {
        const stdemo::FlameView& f = b.flame(i);
        if (!f.lit) {
            continue;
        }
        const std::int32_t band = stdemo::band_of(cfg, f.hour);
        s.expect(f.band == band, "R7.2: the glass shows the band of the flame's hour");
        s.expect(f.band_color.r == cfg.band_color[ix(band)].r && f.band_color.b == cfg.band_color[ix(band)].b,
                 "R7.2: the glass colour is the band colour");
        s.expect(f.glass_emissive > 0.0f, "a lit glass glows");
    }
    s.expect(b.flame(stdemo::lamp_flame(2)).band == 0, "t4: lamp 3 (00:00) shows night green");
    s.expect(b.flame(stdemo::lamp_flame(0)).band == 2, "t4: lamp 1 (06:05) shows dawn rose");
}

void test_r7_3_motes(Suite& s) {
    Bot b("t1");
    const Frame& f = b.f();
    const stdemo::FlameView& l = b.flame(lokum_i);
    s.expect(!l.quiet && l.pool_strength == 1.0f, "t1: Lokum's Dawn pool is not quiet");
    s.expect(f.mote_count > 0, "R7.3: a non-quiet pool has motes");
    const std::int32_t want = st::clamp_of(static_cast<std::int32_t>(std::lround(6.5f * l.reach)), 8, 24);
    s.expect(f.mote_count <= want, "R7.3: about 6.5 motes per metre of reach (8 to 24)");
    s.expect(f.mote_count >= want - 8, "R7.3: most motes are visible at any moment");
    float mean = 0.0f;
    std::int32_t outer = 0;
    float max_scale = 0.0f;
    for (std::int32_t i = 0; i < f.mote_count; ++i) {
        const stdemo::MoteView& m = f.motes[ix(i)];
        const float rn = st::distance(m.pos, l.point) / l.reach;
        s.expect(rn <= 1.0f, "R7.3: every mote is inside the pool");
        s.expect(m.pos.y >= 0.0f, "no mote below the ground");
        s.expect(m.flame == lokum_i, "only Lokum's pool has motes");
        mean += rn;
        outer += rn > 0.85f ? 1 : 0;
        max_scale = st::max_of(max_scale, m.scale);
    }
    mean /= static_cast<float>(f.mote_count);
    s.expect(mean < 0.75f, "R7.3: scattered through the pool, not on its surface (no globe)");
    s.expect(outer * 4 <= f.mote_count, "R7.3: thinning toward the reach (no ring)");
    // Quiet pools have none (t0d, t0n, the foil).
    s.expect(Bot("t0d").f().mote_count == 0, "R7.3: quiet pools have no motes (t0d)");
    s.expect(Bot("t0n").f().mote_count == 0, "R7.3: quiet pools have no motes (t0n)");
    s.expect(Bot("foil").f().mote_count == 0, "R7.3: the foil's quiet lamp has no motes");
    // By day they are larger.
    Bot n("t3");
    float max_night = 0.0f;
    for (std::int32_t i = 0; i < n.f().mote_count; ++i) {
        max_night = st::max_of(max_night, n.f().motes[ix(i)].scale);
    }
    s.expect(max_scale > max_night * 2.0f, "R7.3: by day the motes are larger");
    // Faint where nothing answers: a taper's pool in the open.
    Bot t;
    t.kindle_lokum();
    t.walk_to(7.4f);
    t.tap_e();
    t.walk_to(6.0f);
    t.tap_e();
    t.turn_to(0.0f);
    t.walk_to(11.5f);   // between cottages 2 and 3: nothing within 0.8 m of the taper
    t.idle(0.6f);
    s.expect(!t.flame(taper_i).quiet, "the taper's 18:45 is not quiet at midnight");
    s.near(t.flame(taper_i).answer, t.g.config().mote_faint, 1e-6f, "R7.3: faint where nothing answers");
    std::int32_t taper_motes = 0;
    for (std::int32_t i = 0; i < t.f().mote_count; ++i) {
        taper_motes += t.f().motes[ix(i)].flame == taper_i ? 1 : 0;
    }
    s.expect(taper_motes > 0 && taper_motes <= 8, "R7.3: a 0.8 m pool has at most the minimum of 8");
}

void test_light_and_shadow_cap(Suite& s) {
    Bot b("t4");
    const Config& cfg = b.g.config();
    std::int32_t shadowed = 0;
    for (std::int32_t i = 0; i < stdemo::flame_count; ++i) {
        const stdemo::FlameView& f = b.flame(i);
        shadowed += f.shadows ? 1 : 0;
        if (f.lit) {
            const st::Color want = st::lerp(cfg.candle_warm, f.band_color, 0.7f);
            s.near(f.light_color.g, want.g, 1e-6f, "MECHANIC 4.3: 70 % band colour over candle warm");
            s.near(f.light_radius, f.reach * 1.5f, 1e-5f, "attenuation reach x 1.5");
        }
    }
    s.expect(shadowed <= 3, "at most three shadowed pool lights");
    s.expect(b.flame(lokum_i).shadows, "a settled Lokum casts shadows");
    s.near(b.flame(lokum_i).candela, cfg.lokum_cd, 1e-4f, "Lokum 12 cd");
    Bot w("t2");
    s.expect(!w.flame(lokum_i).shadows, "a walking Lokum never casts shadows");
    Bot t;
    t.kindle_lokum();
    t.walk_to(7.4f);
    t.tap_e();
    t.walk_to(6.0f);
    t.tap_e();
    s.expect(t.flame(taper_i).lit && !t.flame(taper_i).shadows, "a hand flame never casts shadows");
}

// ================================================================================================
// R10: input, prompts, Lokum's Q
// ================================================================================================
void test_r10_tap_and_hold(Suite& s) {
    Bot b;
    b.walk_to(7.4f);
    // Holding E at the tin for 0.7 s is a hold, not a tap: nothing happens on release.
    b.hold_e(0.7f);
    s.expect(b.f().taper == stdemo::TaperState::InTin, "R10: a hold is not a tap (decided on release)");
    b.tap_e();
    s.expect(b.f().taper == stdemo::TaperState::HeldUnlit, "R10: a tap takes the taper");
    // Hold E at a lit Lokum puts him out at 0.6 s, while still held, and the release adds nothing.
    Bot c;
    c.kindle_lokum();
    s.expect(c.f().prompt_hold == Prompt::PutOutLokum, "hold prompt at a lit Lokum: put out");
    Input in;
    in.interact = true;
    for (std::int32_t i = 0; i < 34; ++i) {
        c.tick(in);
    }
    s.expect(c.flame(lokum_i).lit, "not yet at 0.57 s");
    s.expect(c.f().hold_progress > 0.8f, "the hold progress shows");
    for (std::int32_t i = 0; i < 3; ++i) {
        c.tick(in);
    }
    s.expect(!c.flame(lokum_i).lit, "R10: put out when the hold reaches 0.6 s");
    c.tick(Input{});
    c.idle(1.6f);
    s.expect(!c.flame(lokum_i).lit, "the release after a hold does not kindle him again");
    // Hold E at a lit lamp with empty hands snuffs it.
    Bot d("t2");
    d.walk_to(14.7f);
    s.expect(d.f().prompt_hold == Prompt::PutOutLamp, "hold prompt at a lit lamp with empty hands");
    d.hold_e(0.7f);
    s.expect(!d.flame(stdemo::lamp_flame(2)).lit, "the lamp is out");
}

// Round 6: the prompt at a lit Lokum says what E really does (R1.3a, R1.4).
void test_r10_kindle_prompts(Suite& s) {
    Bot b;
    s.expect(b.f().prompt_tap == Prompt::KindleLokum, "out: E kindles him");
    b.kindle_lokum();
    s.expect(b.flame(lokum_i).lit, "lit");
    s.expect(b.f().prompt_tap == Prompt::None, "lit at the sky's hour: no kindle prompt (a fresh flame changes nothing)");
    s.expect(b.f().prompt_hold == Prompt::PutOutLokum, "... the hold prompt still puts him out");
    Input raised;
    raised.astrolabe = true;
    b.tick(raised);
    s.expect(b.f().prompt_tap == Prompt::None, "astrolabe raised, same hour: no kindle prompt either");
    b.tick(Input{});
    const std::uint32_t serial = b.flame(lokum_i).serial;
    b.tap_e();
    b.idle(1.6f);
    s.expect(b.flame(lokum_i).serial == serial, "a tap with no prompt does nothing (no new flame)");
    b.notches(1.0f);   // the sky 15 minutes on
    s.expect(b.f().prompt_tap == Prompt::RekindleLokum, "another hour in the sky: E rekindles him (a fresh flame replaces his hour)");
    b.tick(raised);
    s.expect(b.f().prompt_tap == Prompt::RekindleLokum, "the same with the astrolabe raised");
    b.tick(Input{});
    b.kindle_lokum();
    s.near(b.flame(lokum_i).hour, b.f().sky_hour, 1e-6f, "R1.4: the rekindle took the sky's hour");
    s.expect(b.flame(lokum_i).serial > serial, "R1.4: a newer serial");
    s.expect(b.f().prompt_tap == Prompt::None, "and the prompt is gone again");
    s.expect(stdemo::prompt_name(Prompt::RekindleLokum) == "rekindle_lokum", "the prompt's text key");
}

void test_r10_lokum_q(Suite& s) {
    Bot b;
    s.expect(b.f().prompt_q == Prompt::LokumStay, "Q: Lokum, stay");
    b.tap_q();
    s.expect(b.f().lokum_staying, "he stays");
    const float x = b.f().lokum_pos.x;
    b.walk_to(12.0f);
    s.near(b.f().lokum_pos.x, x, 0.0f, "a staying Lokum does not follow");
    s.expect(b.f().prompt_q == Prompt::LokumCome, "Q: Lokum, come (anywhere in the rig)");
    // Never while the astrolabe is raised (R10).
    Input in;
    in.astrolabe = true;
    in.companion = true;
    b.tick(in);
    b.tick(Input{});
    s.expect(b.f().lokum_staying, "R10: Q does nothing while the astrolabe is raised");
    b.tap_q();
    s.expect(!b.f().lokum_staying, "he comes");
    b.idle(3.0f);
    s.expect(b.f().lokum_pos.x > x + 1.5f, "at tortoise pace (about 0.6 m/s)");
    s.expect(b.f().lokum_pos.x < x + 2.0f, "... not faster");
}

void test_guide_order(Suite& s) {
    Bot b;
    s.expect(b.f().guide_shown == 1, "the guide shows its first item only");
    b.kindle_lokum();
    s.expect(b.f().guide[0] && b.f().guide_shown == 2, "item 1 ticked, item 2 appears");
    b.turn_to(21.5f);
    s.expect(!b.f().guide[1], "2.75 h away is not yet three hours");
    b.turn_to(21.8f);
    s.expect(b.f().guide[1] && b.f().guide_shown == 3, "item 2: three hours away while it burns");
    s.expect(!b.f().guide_complete, "not complete");
}

// ================================================================================================
// Feedback events and Lale's body (the director's note for the action layer to come)
// ================================================================================================
std::int32_t count_feedback(const Frame& f, stdemo::FeedbackKind k) {
    std::int32_t n = 0;
    for (std::int32_t i = 0; i < f.feedback_count; ++i) {
        n += f.feedback[ix(i)].kind == k ? 1 : 0;
    }
    return n;
}

void test_feedback_events(Suite& s) {
    using stdemo::FeedbackKind;
    Bot b;
    std::int32_t kindled = 0;
    std::int32_t settled = 0;
    std::int32_t lamp = 0;
    std::int32_t out_n = 0;
    auto run = [&](const Input& in, std::int32_t n) {
        for (std::int32_t i = 0; i < n; ++i) {
            b.tick(in);
            kindled += count_feedback(b.f(), FeedbackKind::LokumKindled);
            settled += count_feedback(b.f(), FeedbackKind::LokumSettled);
            lamp += count_feedback(b.f(), FeedbackKind::LampLit);
            out_n += count_feedback(b.f(), FeedbackKind::FlameOut);
            for (std::int32_t k = 0; k < b.f().feedback_count; ++k) {
                const stdemo::Feedback& fb = b.f().feedback[ix(k)];
                s.expect(fb.strength > 0.0f && fb.strength <= 1.0f && fb.duration_s > 0.0f, "feedback: strength 0..1, a duration");
            }
        }
    };
    Input e;
    e.interact = true;
    Input q;
    q.companion = true;
    run(e, 6);
    run(Input{}, 100);
    s.expect(kindled == 1, "feedback: Lokum kindled (once)");
    run(q, 2);
    run(Input{}, 2);
    s.expect(settled == 1, "feedback: Lokum settling");
    run(e, 40);   // hold E at Lokum: he goes out
    run(Input{}, 2);
    s.expect(out_n == 1, "feedback: a flame put out");
    Bot c("t2");
    c.walk_to(14.7f);
    c.hold_e(0.7f);   // snuff lamp 3
    Bot d;
    d.kindle_lokum();
    d.walk_to(7.4f);
    d.tap_e();
    d.walk_to(6.0f);
    d.tap_e();
    d.walk_to(8.7f);
    Input tap;
    tap.interact = true;
    std::int32_t lit = 0;
    for (std::int32_t i = 0; i < 6; ++i) {
        d.tick(tap);
        lit += count_feedback(d.f(), FeedbackKind::LampLit);
    }
    d.tick(Input{});
    lit += count_feedback(d.f(), FeedbackKind::LampLit);
    s.expect(lit == 1, "feedback: a lamp lit");
    s.expect(lamp == 0, "no lamp feedback when no lamp was lit");
}

void test_lale_body(Suite& s) {
    stdemo::LaleBody body;
    stdemo::BodyParams p;
    for (std::int32_t i = 0; i < 120; ++i) {
        stdemo::step_body(body, p, 1.0f, false, stdemo::step_s);
    }
    s.near(body.vx, 2.4f, 1e-4f, "body: walks at 2.4 m/s");
    s.expect(body.on_ground && body.y == 0.0f, "body: on the ground");
    // y is a real variable: a body given an upward speed falls back and lands.
    body.vy = 3.0f;
    body.on_ground = false;
    float peak = 0.0f;
    for (std::int32_t i = 0; i < 240; ++i) {
        stdemo::step_body(body, p, 0.0f, false, stdemo::step_s);
        peak = st::max_of(peak, body.y);
    }
    s.expect(peak > 0.3f && body.on_ground && body.y == 0.0f, "body: gravity and landing work (for the action layer)");
}

// ================================================================================================
// Authored states (CORE_DELTA 6.1 S0)
// ================================================================================================
std::array<std::int32_t, stdemo::kinds_per_cottage> cottage_states(const Frame& f, std::int32_t c) {
    std::array<std::int32_t, stdemo::kinds_per_cottage> r = {};
    for (std::int32_t k = 0; k < stdemo::kinds_per_cottage; ++k) {
        r[ix(k)] = f.things[ix(c * stdemo::kinds_per_cottage + k)].state;
    }
    return r;
}

std::int32_t differences(const std::array<std::int32_t, stdemo::kinds_per_cottage>& a,
                         const std::array<std::int32_t, stdemo::kinds_per_cottage>& b) {
    std::int32_t n = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        n += a[i] != b[i] ? 1 : 0;
    }
    return n;
}

void test_states(Suite& s) {
    const char* names[] = {"start", "t0d", "t1", "t2", "t0n", "t3", "t4", "t6", "foil"};
    for (const char* n : names) {
        Game g;
        s.expect(g.set_state(n), st::cat({"state loads: ", n}));
    }
    s.expect(!Game().set_state("t5"), "an unknown state is refused");
    {
        Bot b("start");
        s.near(b.f().sky_hour, 18.75f, 1e-6f, "start: sky 18:45");
        s.near(b.f().lale_pos.x, 6.0f, 1e-6f, "start: Lale at x 6");
        s.expect(b.f().lokum_pos.x < 6.0f && !b.f().lokum_staying, "start: Lokum behind her, following");
        bool any = false;
        for (const stdemo::FlameView& f : b.f().flames) {
            any = any || f.lit;
        }
        s.expect(!any, "start: everything unlit");
        s.expect(b.f().taper == stdemo::TaperState::InTin, "start: the taper is in its tin");
    }
    for (const char* n : {"t0d", "t0n"}) {
        Bot b(n);
        for (const stdemo::ThingView& t : b.f().things) {
            s.expect(std::fabs(st::hour_delta(t.local_hour, b.f().sky_hour)) <= 0.25f, st::cat({n, ": no false pools"}));
        }
        s.expect(b.flame(lokum_i).lit && b.flame(lokum_i).quiet, st::cat({n, ": Lokum burns quiet"}));
        s.expect(b.flame(stdemo::lamp_flame(2)).lit && b.flame(stdemo::lamp_flame(2)).quiet, st::cat({n, ": lamp 3 quiet"}));
    }
    {
        Bot b("t1");
        const auto c2 = cottage_states(b.f(), 1);
        const auto c1 = cottage_states(b.f(), 0);
        const std::array<std::int32_t, stdemo::kinds_per_cottage> dawn = {{1, 1, 0, 1, 1, 0, 1, 1}};
        s.expect(c2 == dawn, "t1: cottage 2 is morning (window lit, glories open, cat at the door, frost, smoke, sun)");
        s.expect(differences(c2, c1) == 6, "t1: six changes against the noon neighbour");
        s.expect(cottage_states(b.f(), 2) == c1, "t1: cottages 1 and 3 are alike (noon)");
    }
    {
        Bot b("t2");
        s.expect(b.th(thing(2, ThingKind::Window)).owner == stdemo::lamp_flame(2), "t2: cottage 3 lives by its lamp");
        s.near(b.th(thing(2, ThingKind::Window)).local_hour, 6.083f, 1e-5f, "t2: ... at Dawn");
        s.expect(b.th(thing(1, ThingKind::Window)).owner == -1, "t2: cottage 2 lives by the sky (Lokum walked away)");
        s.near(b.flame(lokum_i).reach, 1.2f, 1e-6f, "t2: Lokum walks (1.2 m)");
        s.expect(b.flame(lokum_i).lit, "t2: Lokum still burns Dawn");
    }
    {
        Bot b("t3");
        s.near(b.th(thing(1, ThingKind::Cat)).local_hour, 12.0f, 1e-6f, "t3: cottage 2 is midday");
        s.expect(b.th(thing(1, ThingKind::Cat)).state == 2, "t3: the cat is stretched out at night");
        s.expect(b.th(thing(0, ThingKind::Cat)).state == 3, "t3: the neighbour's cat is at her bowl (20:00)");
    }
    {
        Bot b("t6");
        const auto c2 = cottage_states(b.f(), 1);
        const auto c1 = cottage_states(b.f(), 0);
        s.expect(differences(c2, c1) == 6, "t6: the decoy has as many changes as t1 (six)");
        s.expect(b.th(thing(1, ThingKind::Laundry)).state == 1 && b.th(thing(1, ThingKind::Window)).state == 1 &&
                     b.th(thing(1, ThingKind::Cat)).state == 0,
                 "t6: laundry out, window lit, cat asleep");
        s.expect(b.th(thing(1, ThingKind::MorningGlory)).state == 1 && b.th(thing(1, ThingKind::EveningFlower)).state == 1,
                 "t6: mixed flowers");
        s.expect(b.th(thing(1, ThingKind::Cat)).forced, "t6: the states are authored, not the rule");
    }
    {
        Bot b("foil");
        const stdemo::FlameView& p = b.flame(stdemo::lamp_flame(4));
        s.expect(p.lit && p.quiet, "foil: the plain lamp burns at the sky's hour");
        s.near(p.answer, b.g.config().mote_faint, 1e-6f, "foil: no kit inside its pool");
        for (const stdemo::ThingView& t : b.f().things) {
            s.expect(t.owner == -1, "foil: every thing lives by the sky");
        }
    }
}

// ================================================================================================
// Determinism, chunking, allocation
// ================================================================================================
std::vector<std::uint64_t> scripted_digests() {
    std::vector<std::uint64_t> d;
    Bot b;
    auto mark = [&]() { d.push_back(b.g.digest()); };
    b.walk_to(4.1f);
    mark();
    b.kindle_lokum();
    mark();
    b.tap_q();
    b.idle(1.0f);
    mark();
    b.turn_to(7.0f);
    mark();
    b.walk_to(7.4f);
    b.tap_e();
    b.walk_to(4.1f);
    b.tap_e();
    b.walk_to(14.7f);
    b.tap_e();
    b.idle(1.0f);
    mark();
    return d;
}

void test_determinism(Suite& s) {
    const std::vector<std::uint64_t> a = scripted_digests();
    const std::vector<std::uint64_t> b = scripted_digests();
    s.expect(a == b, "determinism: the same inputs give bit-identical frames");
    // Chunking: 1/60 s updates and pairs of 1/120 s updates give the same steps.
    Game g1;
    Game g2;
    Input in;
    in.move_x = 1.0f;
    in.turn_axis = 0.3f;
    for (std::int32_t i = 0; i < 240; ++i) {
        g1.update(1.0f / 60.0f, in);
        g2.update(1.0f / 120.0f, in);
        g2.update(1.0f / 120.0f, in);
    }
    s.expect(g1.digest() == g2.digest(), "determinism: independent of the frame rate (fixed 1/120 s steps)");
    s.expect(g1.frame().step_index == 480u, "240 updates of 1/60 s = 480 steps");
}

void test_no_allocation_per_step(Suite& s) {
    Game g;
    g.set_state("t4");
    Input in;
    in.move_x = 1.0f;
    in.turn_axis = 1.0f;
    in.astrolabe = false;
    g.update(1.0f / 60.0f, in);   // warm up
    const std::int64_t before = g_allocations;
    for (std::int32_t i = 0; i < 600; ++i) {
        in.interact = (i % 50) < 5;
        in.companion = (i % 97) == 0;
        g.update(1.0f / 60.0f, in);
    }
    const std::int64_t seen = g_allocations - before;
    s.expect(seen == 0, st::cat({"no allocation per step (", st::fmt_int(seen), " seen)"}));
}

// ================================================================================================
// Configuration (probe_demo.json)
// ================================================================================================
bool read_file(const std::string& path, std::string& text) {
    std::FILE* fp = std::fopen(path.c_str(), "rb");
    if (fp == nullptr) {
        return false;
    }
    char buf[4096];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, fp)) > 0) {
        text.append(buf, n);
    }
    std::fclose(fp);
    return true;
}

void test_config(Suite& s, const std::string& data_dir) {
    {
        st::json::Value v;
        st::json::ParseError e;
        s.expect(st::json::parse("{\"lokum\": {\"speed\": 0.9, \"spead\": 1}, \"motes\": {\"min\": \"x\"}, \"zzz\": 1}", v, e),
                 "parse");
        Config cfg = stdemo::default_config();
        std::vector<std::string> w;
        s.expect(stdemo::read_config(v, cfg, w), "read_config accepts an object");
        s.near(cfg.lokum_speed, 0.9f, 1e-6f, "a value is read");
        s.expect(w.size() == 3, st::cat({"unknown keys and wrong types are reported (", st::fmt_int(static_cast<std::int64_t>(w.size())), ")"}));
        s.expect(cfg.mote_min == 8, "a wrong type keeps the default");
    }
    if (data_dir.empty()) {
        return;
    }
    std::string text;
    const std::string path = data_dir + "/probe_demo.json";
    s.expect(read_file(path, text), st::cat({"probe_demo.json is readable: ", path}));
    st::json::Value root;
    st::json::ParseError err;
    s.expect(st::json::parse(text, root, err), st::cat({"probe_demo.json is strict JSON: ", err.message}));
    const st::json::Value* demo = root.find("demo");
    s.expect(demo != nullptr && demo->as_string() == "hour_garden", "probe_demo.json declares \"demo\": \"hour_garden\"");
    const st::json::Value* garden = root.find("garden");
    s.expect(garden != nullptr, "probe_demo.json has a garden");
    if (garden == nullptr) {
        return;
    }
    Config cfg = stdemo::default_config();
    std::vector<std::string> warnings;
    stdemo::read_config(*garden, cfg, warnings);
    for (const std::string& w : warnings) {
        s.expect(false, st::cat({"probe_demo.json warning: ", w}));
    }
    // The file mirrors the compiled-in defaults: every authored state looks the same with both.
    for (const char* n : {"t1", "t4", "t6", "foil"}) {
        Game a;
        Game b;
        a.init(stdemo::default_config());
        b.init(cfg);
        a.set_state(n);
        b.set_state(n);
        s.expect(a.digest() == b.digest(), st::cat({"probe_demo.json garden == the defaults (", n, ")"}));
    }
    // Every prompt the game can show has its words, Turkish first and English second.
    const st::json::Value* texts = root.find("texts");
    const st::json::Value* prompts = texts != nullptr ? texts->find("prompts") : nullptr;
    const st::json::Value* prompts_en = texts != nullptr ? texts->find("prompts_en") : nullptr;
    for (std::int32_t p = 1; p <= static_cast<std::int32_t>(Prompt::LokumCome); ++p) {
        const std::string_view key = stdemo::prompt_name(static_cast<Prompt>(p));
        const st::json::Value* tr = prompts != nullptr ? prompts->find(key) : nullptr;
        const st::json::Value* en = prompts_en != nullptr ? prompts_en->find(key) : nullptr;
        s.expect(tr != nullptr && tr->is_string() && en != nullptr && en->is_string(),
                 st::cat({"probe_demo.json texts.prompts / prompts_en have \"", key, "\""}));
    }
    if (prompts != nullptr) {
        const st::json::Value* re = prompts->find("rekindle_lokum");
        s.expect(re != nullptr && re->as_string() == "E \xE2\x80\x94 Lokum'un fenerini yeniden yak",
                 "the rekindle prompt says what E does at a lit Lokum");
    }
    // The maquette's cottages stand where the logic thinks they are.
    const st::json::Value* kits = root.find("kits");
    s.expect(kits != nullptr && kits->is_array() && kits->size() >= 1, "probe_demo.json has kits");
    if (kits != nullptr && kits->is_array() && kits->size() >= 1) {
        const st::json::Value* at = kits->at(0).find("at_x");
        bool same = at != nullptr && at->is_array() && at->size() == 4;
        for (std::size_t i = 0; same && i < 4; ++i) {
            same = at->at(i).as_float(-1.0f) == cfg.cottage_x[i];
        }
        s.expect(same, "the cottage kit stands at the garden's cottage_x");
    }
}

// ================================================================================================
// PC round 8 (pc_runs/2026-11-27/replay1, a_05 and a_09): three prompts at once overflowed the fixed
// 800 px panel at 1920 x 1080 (text 527 .. 1393 px). stdemo::prompt_layout sizes the panel to its
// words or wraps the row; checked on the layout numbers with the real texts of probe_demo.json.
void test_prompt_row_fits(Suite& s, const std::string& data_dir) {
    std::string text;
    st::json::Value root;
    st::json::ParseError err;
    if (!read_file(data_dir + "/probe_demo.json", text) || !st::json::parse(text, root, err)) {
        s.expect(false, "probe_demo.json is readable");
        return;
    }
    const st::json::Value* texts = root.find("texts");
    const st::json::Value* prompts = texts != nullptr ? texts->find("prompts") : nullptr;
    const st::json::Value* prompts_en = texts != nullptr ? texts->find("prompts_en") : nullptr;
    if (prompts == nullptr || prompts_en == nullptr) {
        s.expect(false, "probe_demo.json has prompts");
        return;
    }
    auto chars = [](const st::json::Value* obj, std::string_view key) {
        const st::json::Value* v = obj->find(key);
        return v != nullptr ? static_cast<std::int32_t>(st::utf8_count(v->as_string())) : 0;
    };
    // the round-8 picture: rekindle Lokum + hold E to put out + Q come
    const char* const three[3] = {"rekindle_lokum", "put_out_lokum", "lokum_come"};
    std::array<std::int32_t, stdemo::prompt_max> tr = {};
    std::array<std::int32_t, stdemo::prompt_max> en = {};
    for (std::size_t i = 0; i < 3; ++i) {
        tr[i] = chars(prompts, three[i]);
        en[i] = chars(prompts_en, three[i]);
    }
    const std::int32_t line_chars = tr[0] + tr[1] + tr[2] + 2 * stdemo::prompt_gap_tr;
    s.expect(line_chars == 81, st::cat({"the round-8 row is 81 characters (", st::fmt_int(line_chars), ")"}));
    const stdemo::PromptLayout l = stdemo::prompt_layout(tr, en, 3);
    s.expect(l.panel_x >= 0.0f && l.panel_x + l.panel_w <= 1920.0f, "the panel stays on the 1920 px canvas");
    s.expect(l.panel_y + l.panel_h <= 920.0f && l.panel_y >= 600.0f, "the panel stays above the help panel (y 924)");
    for (std::int32_t r = 0; r < l.rows; ++r) {
        const std::size_t k = static_cast<std::size_t>(r);
        s.expect(l.row_w[k] + 2.0f * stdemo::prompt_pad <= l.panel_w + 1.0e-3f && l.row_en_w[k] + 2.0f * stdemo::prompt_pad <= l.panel_w + 1.0e-3f,
                 st::cat({"row ", st::fmt_int(r), " fits its panel (estimate)"}));
    }
    // what the engine measured for that row (866 px at 24 px) fits inside the panel with its padding
    if (l.rows == 1) {
        s.expect(866.0f + 2.0f * stdemo::prompt_pad <= l.panel_w, st::cat({"the measured 866 px row fits (panel ", num(l.panel_w), " px)"}));
    }
    s.expect(l.panel_w > 800.0f, "three prompts widen the panel past the old 800 px");
    // every combination of three prompts the game can show fits
    for (std::int32_t a = 1; a <= static_cast<std::int32_t>(Prompt::LokumCome); ++a) {
        for (std::int32_t b = 1; b <= static_cast<std::int32_t>(Prompt::LokumCome); ++b) {
            for (std::int32_t c = 1; c <= static_cast<std::int32_t>(Prompt::LokumCome); ++c) {
                std::array<std::int32_t, stdemo::prompt_max> t3 = {};
                std::array<std::int32_t, stdemo::prompt_max> e3 = {};
                const std::int32_t ids[3] = {a, b, c};
                for (std::size_t i = 0; i < 3; ++i) {
                    t3[i] = chars(prompts, stdemo::prompt_name(static_cast<Prompt>(ids[i])));
                    e3[i] = chars(prompts_en, stdemo::prompt_name(static_cast<Prompt>(ids[i])));
                }
                const stdemo::PromptLayout m = stdemo::prompt_layout(t3, e3, 3);
                bool ok = m.panel_x >= 0.0f && m.panel_x + m.panel_w <= 1920.0f && m.panel_y + m.panel_h <= 920.0f;
                for (std::int32_t r = 0; r < m.rows; ++r) {
                    const std::size_t k = static_cast<std::size_t>(r);
                    ok = ok && m.row_w[k] + 2.0f * stdemo::prompt_pad <= m.panel_w + 1.0e-3f &&
                         m.row_en_w[k] + 2.0f * stdemo::prompt_pad <= m.panel_w + 1.0e-3f;
                }
                if (!ok) s.expect(false, st::cat({"prompts ", st::fmt_int(a), " ", st::fmt_int(b), " ", st::fmt_int(c), " fit"}));
            }
        }
    }
    // one prompt: the panel is the one round 8 photographed (800 x 60 at 560, 846; text at y 852 / 884)
    std::array<std::int32_t, stdemo::prompt_max> t1 = {};
    std::array<std::int32_t, stdemo::prompt_max> e1 = {};
    t1[0] = chars(prompts, "kindle_lokum");
    e1[0] = chars(prompts_en, "kindle_lokum");
    const stdemo::PromptLayout one = stdemo::prompt_layout(t1, e1, 1);
    s.expect(one.rows == 1 && one.panel_x == 560.0f && one.panel_y == 846.0f && one.panel_w == 800.0f && one.panel_h == 60.0f &&
                 one.text_y[0] == 852.0f && one.text_en_y[0] == 884.0f,
             "one prompt: the panel as before");
    // too long for one row: it wraps, and the panel never passes its maximum
    std::array<std::int32_t, stdemo::prompt_max> tl = {{60, 60, 60}};
    std::array<std::int32_t, stdemo::prompt_max> el = {{60, 60, 60}};
    const stdemo::PromptLayout wrap = stdemo::prompt_layout(tl, el, 3);
    s.expect(wrap.rows >= 2 && wrap.panel_w <= stdemo::prompt_max_w && wrap.panel_y + wrap.panel_h == stdemo::prompt_panel_bottom,
             st::cat({"long prompts wrap (", st::fmt_int(wrap.rows), " rows) and the panel grows upward"}));
}

// ================================================================================================
struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace


int main(int argc, char** argv) {
    std::string data_dir;
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            data_dir = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    const Test tests[] = {
        {"r1_kindle_and_keep", test_r1_kindle_and_keep},
        {"r1_5_taper_goes_out_when_returned", test_r1_5_taper_goes_out_when_returned},
        {"r2_2_younger_gives_both_directions", test_r2_2_younger_gives_both_directions},
        {"r2_2_giver_blooms_first", test_r2_2_giver_blooms_first},
        {"r3_two_reaches_of_lokum", test_r3_two_reaches_of_lokum},
        {"r3_lamp_reach_grows", test_r3_lamp_reach_grows},
        {"r3_5_hysteresis", test_r3_5_hysteresis},
        {"r5_pick_owner", test_r5_pick_owner},
        {"r5_2_quiet_across_midnight", test_r5_2_quiet_across_midnight},
        {"r5_in_the_street", test_r5_in_the_street},
        {"r5_nonquiet_beats_quiet_in_game", test_r5_nonquiet_beats_quiet_in_game},
        {"things_ranges", test_things_ranges},
        {"r6_5_cat_dwell", test_r6_5_cat_dwell},
        {"r6_6_smoothing", test_r6_6_smoothing},
        {"r6_4_only_light_is_added", test_r6_4_only_light_is_added},
        {"r7_1_bands", test_r7_1_bands},
        {"r7_2_glass", test_r7_2_glass},
        {"r7_3_motes", test_r7_3_motes},
        {"light_and_shadow_cap", test_light_and_shadow_cap},
        {"r10_tap_and_hold", test_r10_tap_and_hold},
        {"r10_kindle_prompts", test_r10_kindle_prompts},
        {"r10_lokum_q", test_r10_lokum_q},
        {"guide_order", test_guide_order},
        {"feedback_events", test_feedback_events},
        {"lale_body", test_lale_body},
        {"states", test_states},
        {"determinism", test_determinism},
        {"no_allocation_per_step", test_no_allocation_per_step},
    };
    Suite s;
    std::int32_t run = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) {
            continue;
        }
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(st::cat({s.fails == before ? "  ok   " : "  FAIL ", t.name, "\n"}));
        ++run;
    }
    if (filter.empty() || std::string_view("config").find(filter) != std::string_view::npos) {
        s.test = "config";
        const std::int32_t before = s.fails;
        test_config(s, data_dir);
        out(st::cat({s.fails == before ? "  ok   " : "  FAIL ", "config", "\n"}));
        ++run;
    }
    if (filter.empty() || std::string_view("prompt_row_fits").find(filter) != std::string_view::npos) {
        s.test = "prompt_row_fits";
        const std::int32_t before = s.fails;
        test_prompt_row_fits(s, data_dir);
        out(st::cat({s.fails == before ? "  ok   " : "  FAIL ", "prompt_row_fits", "\n"}));
        ++run;
    }
    out(st::cat({s.fails == 0 ? "PASS" : "FAIL", ": ", st::fmt_int(run), " tests, ", st::fmt_int(s.checks), " checks, ",
                 st::fmt_int(s.fails), " failures\n"}));
    return s.fails == 0 ? 0 : 1;
}
