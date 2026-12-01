// test_feedback.cpp - st_feedback: hit-stop (ACTION A8, 6.2), the rumble mixer (6.1), camera kicks and
// shake (6.3), the keyboard substitutes (6.5), and the feedback section of feel.json. Test names carry the
// rule they prove. The trace equality test pins one hash in every compiler configuration.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "st_body.h"
#include "st_feedback.h"
#include "st_feel.h"
#include "st_str.h"
#include "st_strike.h"
#include "st_strike_events.h"
#include "st_test.h"

using namespace st;

namespace feedback_test {

std::string data_root() {
    const char* env = std::getenv("ST_DATA_DIR");
    if (env != nullptr && env[0] != 0) return env;
    return "../Sunturn/Content/Sunturn/Data";
}

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

bool contains(const std::string& s, const char* p) { return s.find(p) != std::string::npos; }

StrikeEvent contact(StrikeContact c, std::int32_t point = 0, Vec2 at = Vec2{1.0f, 1.4f}) {
    StrikeEvent e;
    e.kind = StrikeEventKind::Contact;
    e.contact = c;
    e.target = StrikeTargetKind::Port;
    e.point = point;
    e.at = at;
    e.strength = 1.0f;
    return e;
}

StrikeEvent plant(bool perfect, std::int32_t point = 0) {
    StrikeEvent e;
    e.kind = StrikeEventKind::PlantResolve;
    e.target = StrikeTargetKind::Iron;
    e.perfect = perfect;
    e.point = point;
    e.at = Vec2{2.0f, 0.6f};
    e.strength = 1.0f;
    return e;
}

StrikeEvent of_kind(StrikeEventKind k) {
    StrikeEvent e;
    e.kind = k;
    e.strength = 1.0f;
    e.point = 1;
    return e;
}

StrikeEvents events_of(const StrikeEvent& a) {
    StrikeEvents ev;
    ev.push(a);
    return ev;
}

// A driver: one step at a time, events only on steps that are not frozen (as the game does).
struct Rig {
    FeedbackState s;
    FeelFeedback t;
    FeedbackOptions opt;
    FeedbackStepInput in;
    FeedbackContext ctx;
    bool last_frozen = false;

    Rig() { ctx.origin = Vec2{0.0f, 1.38f}; }

    FeedbackOut step(const StrikeEvents* ev = nullptr) {
        last_frozen = feedback_begin_step(s);
        if (!last_frozen && ev != nullptr) feedback_strike_events(s, t, *ev, ctx);
        FeedbackOut o;
        feedback_end_step(s, t, opt, in, o);
        return o;
    }
    FeedbackOut hit(const StrikeEvent& e) {
        const StrikeEvents ev = events_of(e);
        return step(&ev);
    }
    // Steps until the clock reaches `clock` (that step not yet run).
    void run_to(std::uint32_t clock) {
        while (s.clock < clock) step();
    }
};

// The levels of a pattern played alone through the mixer, step by step, until silent.
std::vector<FeedbackOut> play_alone(const FeelFeedback& t, RumblePatternId id, std::int32_t links = 0) {
    Rig r;
    r.t = t;
    std::vector<FeedbackOut> outs;
    feedback_begin_step(r.s);
    feedback_play(r.s, r.t, id, RumbleCategory::Strike, true, links, 1.0f, 0, Vec2{0.0f, 0.0f});
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    outs.push_back(o);
    for (std::int32_t k = 0; k < 400; ++k) outs.push_back(r.step());
    return outs;
}

float max_low(const std::vector<FeedbackOut>& v) {
    float m = 0.0f;
    for (const FeedbackOut& o : v) m = o.low > m ? o.low : m;
    return m;
}
float max_high(const std::vector<FeedbackOut>& v) {
    float m = 0.0f;
    for (const FeedbackOut& o : v) m = o.high > m ? o.high : m;
    return m;
}

std::uint64_t fnv(const std::string& s) {
    std::uint64_t h = 14695981039346656037ull;
    for (char c : s) {
        h ^= static_cast<std::uint64_t>(static_cast<std::uint8_t>(c));
        h *= 1099511628211ull;
    }
    return h;
}

}  // namespace feedback_test

using namespace feedback_test;

// ---------------------------------------------------------------------------------------------
// feel.json "feedback"
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_6_1_defaults_equal_file) {
    std::string text;
    ST_EXPECT(read_file(data_root() + "/feel.json", text));
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "", f, rep));
    for (const std::string& e : rep.errors) ::st_test::fail(__FILE__, __LINE__, e);
    for (const std::string& w : rep.warnings) {
        if (contains(w, "feedback")) ::st_test::fail(__FILE__, __LINE__, w);  // every feedback key present
    }
    const Feel d = feel_defaults();
    ST_EXPECT_STR(feel_feedback_diff(f.feedback, d.feedback), "");
    ST_EXPECT(feel_feedback_equal(f.feedback, d.feedback));
    // the overlay lists every scalar
    std::string lines;
    append_feel_feedback_lines(lines, d.feedback);
    ST_EXPECT(contains(lines, "hitstop_cap 16\n"));
    ST_EXPECT(contains(lines, "level_floor 0.12\n"));
}

ST_TEST(feedback_6_1_pattern_table_is_action_6_1) {
    const FeelFeedback t;
    // classes of 6.1
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::Cap)].rumble_class, 1);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::DryTock)].rumble_class, 1);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::Iron)].rumble_class, 1);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::Refused)].rumble_class, 2);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::PlantPerfect)].rumble_class, 2);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::SocketRelease)].rumble_class, 3);
    ST_EXPECT_EQ(t.patterns[static_cast<std::size_t>(RumblePatternId::ActionPeak)].rumble_class, 3);
    // plant perfect: H 0.40 hold 5 + L 0.38 hold 10 release 6
    const RumblePattern& pp = t.patterns[static_cast<std::size_t>(RumblePatternId::PlantPerfect)];
    ST_EXPECT(rumble_pattern_peak(pp, FeedbackMotor::High) == 0.40f);
    ST_EXPECT(rumble_pattern_peak(pp, FeedbackMotor::Low) == 0.38f);
    ST_EXPECT_EQ(rumble_pattern_length(pp), 16);
    // the "no" shape: H 0.45 hold 4, gap 4, H 0.20 hold 4
    const RumblePattern& no = t.patterns[static_cast<std::size_t>(RumblePatternId::Refused)];
    ST_EXPECT(rumble_pattern_level(no, FeedbackMotor::High, 3) == 0.45f);
    ST_EXPECT(rumble_pattern_level(no, FeedbackMotor::High, 4) == 0.0f);
    ST_EXPECT(rumble_pattern_level(no, FeedbackMotor::High, 7) == 0.0f);
    ST_EXPECT(rumble_pattern_level(no, FeedbackMotor::High, 8) == 0.20f);
    ST_EXPECT(rumble_pattern_level(no, FeedbackMotor::Low, 0) == 0.0f);
    // every key has a name and they are distinct
    for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
        ST_EXPECT(!rumble_pattern_key(static_cast<RumblePatternId>(i)).empty());
        for (std::size_t j = 0; j < i; ++j) {
            ST_EXPECT(rumble_pattern_key(static_cast<RumblePatternId>(i)) != rumble_pattern_key(static_cast<RumblePatternId>(j)));
        }
    }
}

// The envelope arithmetic is the phase 0 rumble page's (st_rumble_page.cpp rumble_item_level).
ST_TEST(feedback_6_1_envelope_is_the_rumble_page_arithmetic) {
    const FeelFeedback t;
    const RumblePattern& give = t.patterns[static_cast<std::size_t>(RumblePatternId::FlameGives)];
    // H 0.30 hold 4 -> L swell 0 -> 0.18 over 24, release 36
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::High, 0) == 0.30f);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::High, 4) == 0.0f);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 3) == 0.0f);
    const float a1 = 0.0f + (0.18f - 0.0f) * static_cast<float>(1) / static_cast<float>(24);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 4) == a1);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 27) == 0.18f);
    const float r0 = 0.18f * static_cast<float>(36) / static_cast<float>(37);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 28) == r0);
    const float r35 = 0.18f * static_cast<float>(1) / static_cast<float>(37);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 63) == r35);
    ST_EXPECT(rumble_pattern_level(give, FeedbackMotor::Low, 64) == 0.0f);
    ST_EXPECT_EQ(rumble_pattern_length(give), 64);
}

ST_TEST(feedback_load_errors_change_nothing) {
    std::string text;
    ST_EXPECT(read_file(data_root() + "/feel.json", text));
    Feel f = feel_defaults();
    f.feedback.level_floor = 0.5f;  // a marker: a refused load leaves the output as it was
    FeelReport rep;
    auto refused = [&](const std::string& from, const std::string& to, const char* expect) {
        std::string bad = text;
        const std::size_t at = bad.find(from);
        ST_EXPECT(at != std::string::npos);
        if (at == std::string::npos) return;
        bad.replace(at, from.size(), to);
        Feel out = f;
        ST_EXPECT(!parse_feel(bad, "", out, rep));
        ST_EXPECT(out.feedback.level_floor == 0.5f);
        bool found = false;
        for (const std::string& e : rep.errors) found = found || contains(e, expect);
        if (!found) ::st_test::fail(__FILE__, __LINE__, std::string("no error with '") + expect + "'");
    };
    refused("\"hitstop_bell\": 8", "\"hitstop_bell\": 5", "A8.4");          // odd
    refused("\"hitstop_bell\": 8", "\"hitstop_bell\": 2", "A8.4");          // below 4
    refused("\"hitstop_min\": 4", "\"hitstop_min\": 3", "hitstop_min");     // odd minimum
    refused("\"plant_perfect\": {\"class\": 2, \"pieces\": [[\"H\", 0, 0.4,",
            "\"plant_perfect\": {\"class\": 2, \"pieces\": [[\"X\", 0, 0.4,", "motor");
    refused("[\"L\", 0, 0.38, 0, 10, 6]", "[\"L\", 0, 1.38, 0, 10, 6]", "range");
    refused("\"plant_perfect\": {\"class\": 2", "\"plant_perfect\": {\"class\": 7", "class");
    refused("\"exhale\":", "\"exhale_typo\":", "unknown pattern");
    refused("\"duck_level\": 0.3", "\"duck_lvl\": 0.3", "unknown key");
    // a many-count the contact memory (8) could never reach is refused (review finding 17)
    refused("\"hitstop_many_count\": 3", "\"hitstop_many_count\": 10", "hitstop_many_count");
    ST_EXPECT(feedback_contact_memory + 1 >= feel_hitstop_many_count_max);
    // a hit-stop of 0 is allowed
    std::string ok = text;
    const std::size_t at = ok.find("\"hitstop_bell\": 8");
    ok.replace(at, 17, "\"hitstop_bell\": 0");
    Feel out;
    ST_EXPECT(parse_feel(ok, "", out, rep));
    ST_EXPECT_EQ(out.feedback.hitstop_bell, 0);
}

// ---------------------------------------------------------------------------------------------
// Hit-stop (A8, 6.2)
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_A8_4_hitstop_table_6_2) {
    const FeelFeedback t;
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::DryTock), t).hitstop, 4);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::Iron), t).hitstop, 4);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::Sign), t).hitstop, 4);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::Refused), t).hitstop, 4);
    ST_EXPECT_EQ(feedback_row(of_kind(StrikeEventKind::Refuse), t).hitstop, 4);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::FlameGives), t).hitstop, 6);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::PoleTakesCopy), t).hitstop, 6);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::PoleTakesFromYounger), t).hitstop, 6);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::Bell), t).hitstop, 8);
    ST_EXPECT_EQ(feedback_row(plant(false), t).hitstop, 6);
    ST_EXPECT_EQ(feedback_row(plant(true), t).hitstop, 8);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::PlantOrdinary), t).hitstop, 6);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::PlantPerfect), t).hitstop, 8);
    // karaltı lifted / wrong hour: 0 / 0 (A11.6, A11.8), no kick (no body contact)
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::KaraltiLift), t).hitstop, 0);
    ST_EXPECT(feedback_row(contact(StrikeContact::KaraltiLift), t).kick == KickKind::None);
    ST_EXPECT_EQ(feedback_row(contact(StrikeContact::KaraltiWrongHour), t).hitstop, 0);
    ST_EXPECT(!feedback_row(contact(StrikeContact::KaraltiWrongHour), t).contact);
    // cap, put-out: the hood flick, no freeze; whiff, check-swing, latch, kindle, hitch: nothing (A2.7, A10.3)
    ST_EXPECT(feedback_row(of_kind(StrikeEventKind::Cap), t).rumble);
    ST_EXPECT_EQ(feedback_row(of_kind(StrikeEventKind::Cap), t).hitstop, 0);
    ST_EXPECT_EQ(feedback_row(of_kind(StrikeEventKind::PutOut), t).hitstop, 0);
    const StrikeEventKind none[] = {StrikeEventKind::Whiff, StrikeEventKind::CheckSwing, StrikeEventKind::PlantLatch,
                                    StrikeEventKind::Kindle, StrikeEventKind::Hitch};
    for (StrikeEventKind k : none) {
        const FeedbackRow r = feedback_row(of_kind(k), t);
        ST_EXPECT(!r.rumble && r.hitstop == 0 && r.kick == KickKind::None);
    }
    // the table itself (the socket and hook rows of later phases)
    ST_EXPECT_EQ(t.hitstop_vault_plant, 4);
    ST_EXPECT_EQ(t.hitstop_hook_catch, 4);
    ST_EXPECT_EQ(t.hitstop_socket_release, 12);
    ST_EXPECT_EQ(t.hitstop_perfect_hold_release, 16);
}

// A8.1: the contact step moves; the freeze begins on the next step and lasts exactly its duration.
ST_TEST(feedback_A8_1_freeze_begins_after_the_contact_step) {
    Rig r;
    const FeedbackOut c = r.hit(plant(true));
    ST_EXPECT(!c.frozen);
    ST_EXPECT_EQ(c.freeze_started, 8);
    std::int32_t frozen = 0;
    for (std::int32_t k = 0; k < 20; ++k) {
        const FeedbackOut o = r.step();
        if (o.frozen) {
            ++frozen;
            ST_EXPECT(k < 8);
            ST_EXPECT(!o.world_advanced);
        }
    }
    ST_EXPECT_EQ(frozen, 8);
    ST_EXPECT_EQ(r.s.clock, 21u);
    ST_EXPECT_EQ(r.s.world_steps, 13u);
}

// A8.1 / A8.2: every gameplay step is held, but the rumble envelope, the presentation clock (the flame)
// and the camera keep their own time.
ST_TEST(feedback_A8_2_envelopes_and_flame_run_through_the_freeze) {
    Rig r;
    std::vector<FeedbackOut> outs;
    outs.push_back(r.hit(plant(true)));
    for (std::int32_t k = 0; k < 20; ++k) outs.push_back(r.step());
    // presentation steps 0, 1, 2 ... with no gap, frozen or not
    for (std::size_t i = 0; i < outs.size(); ++i) ST_EXPECT_EQ(outs[i].presentation_step, static_cast<std::uint32_t>(i));
    // L 0.38 hold 10 release 6 plays straight through the 8 frozen steps
    for (std::size_t i = 0; i < 10; ++i) ST_EXPECT(outs[i].low == 0.38f);
    ST_EXPECT(outs[1].frozen && outs[8].frozen && !outs[9].frozen);
    ST_EXPECT(outs[10].low == 0.38f * 6.0f / 7.0f);
}

ST_TEST(feedback_A8_3_shiver_sideways_for_a_sweep_vertical_for_a_plant) {
    {
        Rig r;
        r.hit(contact(StrikeContact::Bell, 4));
        float prev = 1.0f;
        for (std::int32_t k = 0; k < 8; ++k) {
            const FeedbackOut o = r.step();
            ST_EXPECT(o.frozen);
            ST_EXPECT(o.shiver.y == 0.0f);
            ST_EXPECT_EQ(o.shiver_point, 4);
            const float a = o.shiver.x < 0.0f ? -o.shiver.x : o.shiver.x;
            ST_EXPECT(a <= 0.006f && a < prev + 1e-9f);
            ST_EXPECT((k % 2 == 0) == (o.shiver.x > 0.0f));
            prev = a;
        }
        ST_EXPECT_NEAR(prev, 0.006f / 8.0f, 1e-7);  // decaying toward 0
        const FeedbackOut after = r.step();
        ST_EXPECT(after.shiver.x == 0.0f && after.shiver.y == 0.0f);
    }
    {
        Rig r;
        r.hit(plant(false, 2));
        const FeedbackOut o = r.step();
        ST_EXPECT(o.shiver.x == 0.0f);
        ST_EXPECT_NEAR(o.shiver.y, 0.006, 1e-7);
    }
}

// A8.4: a second contact within 30 steps gets max(4, half rounded down to even); at 31 the full row.
ST_TEST(feedback_A8_4_second_contact_within_30_steps_halves) {
    {
        Rig r;
        ST_EXPECT_EQ(r.hit(contact(StrikeContact::Bell)).freeze_started, 8);
        r.run_to(30);
        ST_EXPECT_EQ(r.hit(contact(StrikeContact::Bell)).freeze_started, 4);   // 30 steps later: within
    }
    {
        Rig r;
        r.hit(contact(StrikeContact::Bell));
        r.run_to(31);
        ST_EXPECT_EQ(r.hit(contact(StrikeContact::Bell)).freeze_started, 8);   // 31: a fresh contact
    }
    {
        Rig r;
        r.hit(plant(true));
        r.run_to(20);
        ST_EXPECT_EQ(r.hit(contact(StrikeContact::FlameGives)).freeze_started, 4);  // half of 6 is 3 -> 2 -> max 4
    }
}

// A8.4: three or more contacts within 60 steps get 4 each.
ST_TEST(feedback_A8_4_three_contacts_within_60_get_4) {
    Rig r;
    ST_EXPECT_EQ(r.hit(plant(false)).freeze_started, 6);
    r.run_to(40);
    ST_EXPECT_EQ(r.hit(plant(false)).freeze_started, 6);   // 40 after: not a repeat, the second of the 60
    r.run_to(59);
    ST_EXPECT_EQ(r.hit(plant(true)).freeze_started, 4);    // the third within 60 steps
    // the many-rule on its own (review finding 5): contacts at 0, 20 and 55. The third is more than 30
    // after the second (no repeat) but within 60 of the first: 4. Without the many-rule it would get the
    // perfect plant's 8, held by the rolling cap to 6 (6 + 4 already frozen in the window).
    Rig m;
    ST_EXPECT_EQ(m.hit(plant(false)).freeze_started, 6);
    m.run_to(20);
    ST_EXPECT_EQ(m.hit(plant(false)).freeze_started, 4);   // a repeat: half of 6 -> max(4, 2)
    m.run_to(55);
    ST_EXPECT_EQ(m.hit(plant(true)).freeze_started, 4);
    FeelFeedback no_many;
    no_many.hitstop_many_count = feel_hitstop_many_count_max;   // the rule switched off for this run
    Rig n;
    n.t = no_many;
    n.hit(plant(false));
    n.run_to(20);
    n.hit(plant(false));
    n.run_to(55);
    ST_EXPECT_EQ(n.hit(plant(true)).freeze_started, 6);
}

// A8.4: at most 16 frozen steps in any rolling 120; a freeze the cap cannot hold whole is shortened to
// an even length of at least 4, or dropped.
ST_TEST(feedback_A8_4_rolling_cap_16_per_120) {
    Rig r;
    std::vector<std::int32_t> granted;
    std::vector<std::uint8_t> frozen;
    for (std::int32_t n = 0; n < 6; ++n) {
        r.run_to(static_cast<std::uint32_t>(n * 35));
        const FeedbackOut o = r.hit(contact(StrikeContact::Bell));
        frozen.push_back(o.frozen ? 1 : 0);
        granted.push_back(o.freeze_started);
    }
    ST_EXPECT_EQ(granted[0], 8);
    ST_EXPECT_EQ(granted[1], 8);
    ST_EXPECT_EQ(granted[2], 0);   // 16 already frozen in the window
    ST_EXPECT_EQ(granted[3], 0);
    ST_EXPECT_EQ(granted[4], 8);
    // the remainder rule (review finding 6). A bell (8) at 0, an ordinary plant (6) at 31, a bell at 62:
    // 14 frozen in the window leave room for 2, and 2 is below the minimum: no freeze at all.
    {
        Rig c;
        ST_EXPECT_EQ(c.hit(contact(StrikeContact::Bell)).freeze_started, 8);
        c.run_to(31);
        ST_EXPECT_EQ(c.hit(plant(false)).freeze_started, 6);
        c.run_to(62);
        ST_EXPECT_EQ(c.hit(contact(StrikeContact::Bell)).freeze_started, 0);
    }
    // with every freeze even and an even cap the room left is always even; an odd cap (the loader allows
    // one) leaves odd room, which rounds down to even: cap 15, a bell (8) at 0, a bell at 40 -> 7 -> 6
    {
        Rig c;
        c.t.hitstop_cap = 15;
        ST_EXPECT_EQ(c.hit(contact(StrikeContact::Bell)).freeze_started, 8);
        c.run_to(40);
        ST_EXPECT_EQ(c.hit(contact(StrikeContact::Bell)).freeze_started, 6);
    }
    // a long scripted barrage: every window of 120 holds at most 16 frozen steps, every freeze is even and >= 4
    Rig b;
    std::vector<std::uint8_t> f;
    std::uint32_t lcg = 12345u;
    for (std::int32_t k = 0; k < 3000; ++k) {
        lcg = lcg * 1664525u + 1013904223u;
        FeedbackOut o;
        if ((lcg >> 24) < 40u) {
            const StrikeContact cs[] = {StrikeContact::Bell, StrikeContact::Iron, StrikeContact::FlameGives, StrikeContact::DryTock};
            o = b.hit(contact(cs[(lcg >> 8) % 4u]));
        } else if ((lcg >> 24) < 60u) {
            o = b.hit(plant(((lcg >> 4) & 1u) != 0u));
        } else {
            o = b.step();
        }
        ST_EXPECT(o.freeze_started == 0 || (o.freeze_started >= 4 && o.freeze_started % 2 == 0));
        f.push_back(o.frozen ? 1 : 0);
    }
    std::int32_t worst = 0;
    for (std::size_t start = 0; start + 120 <= f.size(); ++start) {
        std::int32_t n = 0;
        for (std::size_t i = start; i < start + 120; ++i) n += f[i];
        worst = n > worst ? n : worst;
    }
    ST_EXPECT(worst <= 16);
    ST_EXPECT(worst >= 12);   // the barrage does reach the cap's neighbourhood
    // and the frozen-step counter agrees
    ST_EXPECT(feedback_frozen_in_window(b.s, 120) <= 16);
}

// A8.4: the link count never lengthens a freeze; 0 inside a hush volume.
ST_TEST(feedback_A8_4_links_never_lengthen_and_hush_is_0) {
    for (std::int32_t links = 0; links <= 12; links += 4) {
        Rig r;
        r.ctx.links = links;
        ST_EXPECT_EQ(r.hit(plant(true)).freeze_started, 8);
    }
    Rig h;
    h.ctx.hush = true;
    const FeedbackOut o = h.hit(contact(StrikeContact::Bell));
    ST_EXPECT_EQ(o.freeze_started, 0);
    ST_EXPECT(o.low == 0.0f && o.high == 0.0f);   // A7.11: no rumble either
    ST_EXPECT_EQ(o.cue_count, 0);
    ST_EXPECT(o.camera_offset.x == 0.0f && o.camera_offset.y == 0.0f);
}

// A8.5 / 6.6: the setting changes only how long the world holds (Reduced: half, even, >= 4; Off: none),
// never the rumble of the contact step.
ST_TEST(feedback_A8_5_setting_changes_only_the_freeze) {
    const HitstopSetting settings[] = {HitstopSetting::On, HitstopSetting::Reduced, HitstopSetting::Off};
    const std::int32_t expect_bell[] = {8, 4, 0};
    float low0 = -1.0f;
    float high0 = -1.0f;
    for (std::size_t i = 0; i < 3; ++i) {
        Rig r;
        r.opt.hitstop = settings[i];
        const FeedbackOut o = r.hit(contact(StrikeContact::Bell));
        ST_EXPECT_EQ(o.freeze_started, expect_bell[i]);
        if (low0 < 0.0f) {
            low0 = o.low;
            high0 = o.high;
        }
        ST_EXPECT(o.low == low0 && o.high == high0);
    }
    ST_EXPECT(hitstop_setting_name(HitstopSetting::Reduced) == "reduced");
    // Reduced on the long rows: 12 -> 6, 16 -> 8; 4 stays 4
    FeelFeedback t;
    Rig r;
    r.opt.hitstop = HitstopSetting::Reduced;
    feedback_begin_step(r.s);
    feedback_request_hitstop(r.s, t.hitstop_perfect_hold_release, false, -1, Vec2{});
    FeedbackOut o;
    feedback_end_step(r.s, t, r.opt, r.in, o);
    ST_EXPECT_EQ(o.freeze_started, 8);
    Rig q;
    q.opt.hitstop = HitstopSetting::Reduced;
    ST_EXPECT_EQ(q.hit(contact(StrikeContact::Iron)).freeze_started, 4);
}

// A8.5 / 6.6 (round 2 review note): Reduced never freezes more than On for the same play. Contacts are
// scheduled in WORLD steps (a frozen step delivers nothing and the world waits), as in the game. Random
// barrages over several seeds and densities: Reduced's frozen total <= On's, and Reduced keeps its own
// rolling cap ([lab] half of hitstop_cap, even, >= hitstop_min: 8 in any 120).
ST_TEST(feedback_A8_5_reduced_never_freezes_more_than_on) {
    struct Run {
        std::int32_t total = 0;
        std::int32_t worst = 0;
    };
    auto run = [](HitstopSetting setting, std::uint32_t seed, std::uint32_t max_gap) {
        Rig r;
        r.opt.hitstop = setting;
        std::uint32_t x = seed;
        std::uint32_t world = 0;
        std::uint32_t next = 1;
        std::uint32_t kind = 0;
        std::vector<std::uint8_t> f;
        while (world < 6000u) {
            const bool due = world == next;
            StrikeEvents ev;
            if (due) {
                const StrikeEvent es[] = {contact(StrikeContact::Bell), plant(true), contact(StrikeContact::Iron),
                                          contact(StrikeContact::FlameGives)};
                ev = events_of(es[kind]);
            }
            const FeedbackOut o = r.step(due ? &ev : nullptr);
            f.push_back(o.frozen ? 1 : 0);
            if (r.last_frozen) continue;   // the world waits; the contact is delivered on the next live step
            if (due) {
                x = x * 1103515245u + 12345u;
                next = world + 1u + (x >> 16) % max_gap;
                kind = (x >> 8) % 4u;
            }
            ++world;
        }
        Run out;
        for (std::size_t start = 0; start < f.size(); ++start) {
            std::int32_t n = 0;
            for (std::size_t i = start; i < f.size() && i < start + 120; ++i) n += f[i];
            out.worst = n > out.worst ? n : out.worst;
            out.total += f[start];
        }
        return out;
    };
    std::int32_t more = 0;
    std::int32_t over_cap = 0;
    for (std::uint32_t seed = 1; seed <= 8; ++seed) {
        for (const std::uint32_t gap : {12u, 25u, 40u, 80u}) {
            const Run on = run(HitstopSetting::On, seed * 7919u, gap);
            const Run red = run(HitstopSetting::Reduced, seed * 7919u, gap);
            if (red.total > on.total) {
                ++more;
                std::printf("  reduced froze more than on: seed %u gap %u: on %d reduced %d\n", seed, gap, on.total, red.total);
            }
            if (red.worst > 8) ++over_cap;
            ST_EXPECT(on.worst <= 16 && red.total > 0);
        }
    }
    ST_EXPECT_EQ(more, 0);
    ST_EXPECT_EQ(over_cap, 0);
}

// ---------------------------------------------------------------------------------------------
// The mixer (6.1)
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_6_1_max_per_motor_never_a_sum) {
    Rig r;
    StrikeEvents ev;
    ev.push(contact(StrikeContact::Iron, 1));     // H 0.20 + L 0.12
    ev.push(contact(StrikeContact::DryTock, 2));  // H 0.18
    const FeedbackOut o = r.step(&ev);
    ST_EXPECT(o.high == 0.20f);
    ST_EXPECT(o.low == 0.12f);
    // one freeze for the step: the longest asked (4), counted as one contact
    ST_EXPECT_EQ(o.freeze_started, 4);
    ST_EXPECT_EQ(r.s.contact_count, 1);
}

ST_TEST(feedback_6_1_class_3_ducks_classes_0_1_to_30_percent_for_18_steps) {
    Rig r;
    // a long class-1 high pulse (an edited cap) against a class-3 low-only pattern
    RumblePattern& cap = r.t.patterns[static_cast<std::size_t>(RumblePatternId::Cap)];
    cap.pieces[0].peak = 0.5f;
    cap.pieces[0].hold = 40;
    feedback_begin_step(r.s);
    feedback_play(r.s, r.t, RumblePatternId::Cap, RumbleCategory::World, false, 0, 1.0f, -1, Vec2{});
    feedback_play(r.s, r.t, RumblePatternId::KaraltiCloses, RumbleCategory::Strike, true, 0, 1.0f, -1, Vec2{});
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    ST_EXPECT(o.high == 0.5f * 0.30f);
    ST_EXPECT(o.low == 0.45f);
    for (std::int32_t k = 1; k < 18; ++k) ST_EXPECT(r.step().high == 0.5f * 0.30f);
    ST_EXPECT(r.step().high == 0.5f);   // step 18: the duck is over
}

// 6.1: forced silences (after a peak, an exhale) mute classes 0-1 only, never a class-2 contact.
ST_TEST(feedback_6_1_silence_never_mutes_class_2) {
    Rig r;
    feedback_begin_step(r.s);
    ST_EXPECT(feedback_play(r.s, r.t, RumblePatternId::Exhale, RumbleCategory::World, false, 0, 1.0f, -1, Vec2{}));
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    ST_EXPECT(o.low == 0.25f);
    r.run_to(40);   // the exhale (32 steps) is over; its 36-step silence runs
    ST_EXPECT(r.s.silence_left > 0);
    // a class-1 dry tock: silenced (no high motor at all)
    const FeedbackOut tock = r.hit(contact(StrikeContact::DryTock));
    ST_EXPECT(tock.high == 0.0f);
    r.run_to(50);
    // a class-2 contact: an ordinary plant sounds whole (H 0.28, L 0.30)
    const FeedbackOut p = r.hit(plant(false));
    ST_EXPECT(p.high == 0.28f);
    ST_EXPECT(p.low == 0.30f);
    // and the action peak's silence too
    Rig q;
    feedback_begin_step(q.s);
    feedback_play(q.s, q.t, RumblePatternId::ActionPeak, RumbleCategory::Story, false, 0, 1.0f, -1, Vec2{});
    feedback_end_step(q.s, q.t, q.opt, q.in, o);
    q.run_to(30);
    ST_EXPECT(q.hit(contact(StrikeContact::Iron)).high == 0.0f);          // class 1: silent
    q.run_to(60);
    ST_EXPECT(q.hit(contact(StrikeContact::Refused, 3)).high == 0.45f);   // class 2: the "no" still says no
}

// 6.1: nothing below the floor 0.12 is ever sent (every pattern, every step, several strengths).
ST_TEST(feedback_6_1_nothing_below_the_floor_is_sent) {
    const float strengths[] = {1.0f, 0.5f, 1.5f, 0.3f};
    for (float st : strengths) {
        for (std::size_t i = 0; i < rumble_pattern_count; ++i) {
            Rig r;
            r.opt.rumble_strength = st;
            feedback_begin_step(r.s);
            feedback_play(r.s, r.t, static_cast<RumblePatternId>(i), RumbleCategory::Strike, true, 6, 1.0f, 0, Vec2{});
            FeedbackOut o;
            feedback_end_step(r.s, r.t, r.opt, r.in, o);
            for (std::int32_t k = 0; k < 300; ++k) {
                ST_EXPECT(o.low == 0.0f || (o.low >= 0.12f && o.low <= 1.0f));
                ST_EXPECT(o.high == 0.0f || (o.high >= 0.12f && o.high <= 1.0f));
                o = r.step();
            }
        }
    }
    // the iron's L 0.12 is exactly the floor and is sent; at 50 % strength the dry tock (0.09) is not
    Rig a;
    ST_EXPECT(a.hit(contact(StrikeContact::Iron)).low == 0.12f);
    Rig b;
    b.opt.rumble_strength = 0.5f;
    ST_EXPECT(b.hit(contact(StrikeContact::DryTock)).high == 0.0f);
    // a release tail below the floor is cut (the ordinary plant's L: 0.30 x 4/5, 3/5, 2/5 -> 0.12, then 0.06)
    const std::vector<FeedbackOut> v = play_alone(FeelFeedback{}, RumblePatternId::PlantOrdinary);
    ST_EXPECT(v[8].low == 0.30f * 4.0f / 5.0f);
    ST_EXPECT(v[11].low == 0.0f);   // 0.30 x 1/5 = 0.06
}

// 6.1 / phase 0: the pulse floors are delivered milliseconds (67 -> 8 steps low, 33 -> 4 steps high);
// a motor once on stays on at least that long.
ST_TEST(feedback_6_1_pulse_floors_hold_a_short_pulse) {
    {
        const std::vector<FeedbackOut> v = play_alone(FeelFeedback{}, RumblePatternId::DryTock);  // H 0.18 hold 4
        std::int32_t on = 0;
        for (const FeedbackOut& o : v) on += o.high > 0.0f ? 1 : 0;
        ST_EXPECT_EQ(on, 4);
    }
    {
        FeelFeedback t;
        t.pulse_floor_high_ms = 67;   // the owner feels nothing shorter than 8 steps on the high motor
        const std::vector<FeedbackOut> v = play_alone(t, RumblePatternId::DryTock);
        std::int32_t on = 0;
        for (const FeedbackOut& o : v) {
            if (o.high > 0.0f) {
                ++on;
                ST_EXPECT(o.high == 0.18f);
            }
        }
        ST_EXPECT_EQ(on, 8);
    }
    {
        FeelFeedback t;
        t.pulse_floor_low_ms = 100;   // 12 steps: the iron's L 0.12 hold 8 is held to 12
        const std::vector<FeedbackOut> v = play_alone(t, RumblePatternId::Iron);
        std::int32_t on = 0;
        for (const FeedbackOut& o : v) on += o.low > 0.0f ? 1 : 0;
        ST_EXPECT_EQ(on, 12);
    }
}

// 6.1: + 0.02 H and + 0.016 L per link from link 2, capped + 0.10 / + 0.08; a link-5 perfect plant never
// exceeds the socket release (the bonus never lifts a motor above the release's level on that motor).
// "A link-5 perfect plant never exceeds the socket release" is built for the LOW (weight) motor: on the
// high motor a perfect plant (0.40) already exceeds the release (0.30) at link 0, so the brief's sentence
// cannot hold there (review finding 7, needs the designer). The low motor is clamped from link 6.
ST_TEST(feedback_6_1_link_bonus_cap_and_link_5_plant_under_the_socket_release_on_the_low_motor) {
    const FeelFeedback t;
    ST_EXPECT(link_bonus(t, FeedbackMotor::High, 1) == 0.0f);
    ST_EXPECT(link_bonus(t, FeedbackMotor::High, 2) == 0.02f);
    ST_EXPECT(link_bonus(t, FeedbackMotor::Low, 2) == 0.016f);
    ST_EXPECT_NEAR(link_bonus(t, FeedbackMotor::High, 5), 0.08, 1e-6);
    ST_EXPECT_NEAR(link_bonus(t, FeedbackMotor::High, 6), 0.10, 1e-6);
    ST_EXPECT(link_bonus(t, FeedbackMotor::High, 20) == 0.10f);
    ST_EXPECT(link_bonus(t, FeedbackMotor::Low, 20) == 0.08f);
    const RumblePattern& rel = t.patterns[static_cast<std::size_t>(RumblePatternId::SocketRelease)];
    const float rel_low = rumble_pattern_peak(rel, FeedbackMotor::Low);
    const std::vector<FeedbackOut> base = play_alone(t, RumblePatternId::PlantPerfect, 0);
    for (std::int32_t links = 2; links <= 16; ++links) {
        const std::vector<FeedbackOut> v = play_alone(t, RumblePatternId::PlantPerfect, links);
        ST_EXPECT(max_low(v) <= rel_low);
        // the high motor (the edge) takes the plain capped bonus
        ST_EXPECT(max_high(v) <= max_high(base) + 0.10f + 1e-6f);
    }
    const std::vector<FeedbackOut> five = play_alone(t, RumblePatternId::PlantPerfect, 5);
    ST_EXPECT_NEAR(max_low(five), 0.38 + 0.064, 1e-6);   // under 0.45
    ST_EXPECT_NEAR(max_high(five), 0.40 + 0.08, 1e-6);
    const std::vector<FeedbackOut> eight = play_alone(t, RumblePatternId::PlantPerfect, 8);
    ST_EXPECT(max_low(eight) == rel_low);                  // 0.46 held to the release's 0.45
    // an ordinary plant at link 6 gets the whole bonus on both motors
    const std::vector<FeedbackOut> ord = play_alone(t, RumblePatternId::PlantOrdinary, 6);
    ST_EXPECT_NEAR(max_high(ord), 0.38, 1e-6);
    ST_EXPECT_NEAR(max_low(ord), 0.38, 1e-6);
    // a landing never takes the bonus (not a contact)
    Rig r;
    r.ctx.links = 8;
    BodyEvents be;
    BodyEvent land;
    land.kind = BodyEventKind::Landed;
    land.detail = static_cast<std::uint8_t>(LandingClass::Light);
    land.speed = 10.5f;  // the rework: between landing_min_speed 8.6 and landing_k_from 13.1 (pass J: 7.5)
    be.push(land);
    feedback_begin_step(r.s);
    feedback_body_events(r.s, r.t, be, r.ctx);
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    ST_EXPECT(o.low == 0.15f);
}

ST_TEST(feedback_6_1_zero_at_once_on_pause_focus_loss_and_hush) {
    bool FeedbackStepInput::* const flags[] = {&FeedbackStepInput::paused, &FeedbackStepInput::focus_lost,
                                              &FeedbackStepInput::in_hush};
    for (const auto flag : flags) {
        Rig r;
        ST_EXPECT(r.hit(contact(StrikeContact::Bell)).high > 0.0f);
        r.in.*flag = true;
        const FeedbackOut o = r.step();
        ST_EXPECT(o.low == 0.0f && o.high == 0.0f);
        r.in.*flag = false;
        const FeedbackOut after = r.step();   // the envelope was dropped, not paused
        ST_EXPECT(after.low == 0.0f && after.high == 0.0f);
    }
}

ST_TEST(feedback_6_1_landing_by_fall_speed) {
    const FeelFeedback t;
    // the rework (2026-12-01): pass J's fall heights under the fall of 107 m/s^2 and the terminal 18 m/s: nothing
    // below a 0.355 m fall (8.6 m/s), k from a 0.80 m fall (13.1), full at the terminal speed (13.1 + 4.9 = 18.0);
    // the probes move with them: 6.0 -> 8.5, 7.5 -> 10.5, the hard landing 12.7 -> 15 (hard_landing_speed), the full
    // level 15 -> 18
    ST_EXPECT(t.landing_min_speed == 8.6f && t.landing_k_from == 13.1f && t.landing_k_span == 4.9f);
    ST_EXPECT_NEAR(t.landing_k_from + t.landing_k_span, FeelBody{}.terminal_speed, 1e-5);
    ST_EXPECT_EQ(landing_pattern(t, 8.5f, false).piece_count, 0);   // nothing below 8.6 m/s
    const RumblePattern l5 = landing_pattern(t, 10.5f, false);
    ST_EXPECT_EQ(l5.piece_count, 1);
    ST_EXPECT(l5.pieces[0].peak == 0.15f && l5.pieces[0].hold == 8 && l5.pieces[0].release == 6);
    const RumblePattern l72 = landing_pattern(t, 15.0f, true);
    ST_EXPECT_EQ(l72.piece_count, 2);
    const float k = (15.0f - t.landing_k_from) / t.landing_k_span;
    ST_EXPECT(l72.pieces[0].peak == 0.15f + 0.55f * k);
    ST_EXPECT_EQ(l72.pieces[0].hold, static_cast<std::int32_t>(8.0f + 8.0f * k + 0.5f));
    ST_EXPECT(l72.pieces[1].motor == FeedbackMotor::High && l72.pieces[1].peak == 0.20f && l72.pieces[1].hold == 4);
    const RumblePattern l95 = landing_pattern(t, 18.0f, true);
    ST_EXPECT_NEAR(l95.pieces[0].peak, 0.70, 1e-6);
    ST_EXPECT_EQ(l95.pieces[0].hold, 16);
    // through the body's events: a hard landing also kicks the camera 3 cm down
    Rig r;
    BodyEvents be;
    BodyEvent land;
    land.kind = BodyEventKind::Landed;
    land.detail = static_cast<std::uint8_t>(LandingClass::Hard);
    land.speed = 16.0f;
    be.push(land);
    feedback_begin_step(r.s);
    feedback_body_events(r.s, r.t, be, r.ctx);
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    ST_EXPECT(o.high == 0.20f);
    ST_EXPECT(o.camera_offset.y == -0.03f);
    ST_EXPECT_EQ(o.freeze_started, 0);   // landings never freeze
    // the take-off: none by default, H 0.15 hold 4 in the lab variant
    BodyEvents to;
    BodyEvent up;
    up.kind = BodyEventKind::TookOff;
    up.detail = static_cast<std::uint8_t>(TakeoffKind::Jump);
    to.push(up);
    Rig a;
    feedback_begin_step(a.s);
    feedback_body_events(a.s, a.t, to, a.ctx);
    feedback_end_step(a.s, a.t, a.opt, a.in, o);
    ST_EXPECT(o.high == 0.0f);
    Rig b;
    b.t.takeoff_rumble = 1;
    feedback_begin_step(b.s);
    feedback_body_events(b.s, b.t, to, b.ctx);
    feedback_end_step(b.s, b.t, b.opt, b.in, o);
    ST_EXPECT(o.high == 0.15f);
}

// R2 (the designer, 2026-11-28; DIRECTOR_NOTES 22): a landing that follows a spring (light by the body's R2
// rule: BodyEvent::spring 1 ordinary / 2 perfect) thumps at most spring_landing_factor (0.6) of an ordinary
// landing at the same speed, and always strictly under the spring's own pulse, on both motors.
ST_TEST(feedback_R2_spring_landing_thump_at_most_0_6_and_under_the_spring) {
    const FeelFeedback t;
    ST_EXPECT(t.spring_landing_factor == 0.6f);
    for (std::int32_t perfect = 0; perfect < 2; ++perfect) {
        // the rework: from landing_min_speed to the full level, 8.6 .. 18.0 m/s (pass J 6.03 .. 14.33)
        for (float speed = 8.75f; speed <= 17.75f; speed += 0.25f) {
            Rig r;
            // the spring's pulse (through the mixer, as the plant plays it)
            const FeedbackOut spring_out = r.hit(plant(perfect != 0));
            float spring_low = 0.0f;
            float spring_high = 0.0f;
            for (std::int32_t i = 0; i < spring_out.cue_count; ++i) {
                const FeedbackCue& c = spring_out.cues[static_cast<std::size_t>(i)];
                if (c.kind == FeedbackCueKind::Pattern && !c.landing) {
                    spring_low = c.low_peak;
                    spring_high = c.high_peak;
                }
            }
            ST_EXPECT(spring_low > 0.0f && spring_high > 0.0f);
            float spring_max_low = 0.0f;
            float spring_max_high = 0.0f;
            for (std::int32_t k = 0; k < 120; ++k) {
                const FeedbackOut o = r.step();
                spring_max_low = st::max_of(spring_max_low, o.low);
                spring_max_high = st::max_of(spring_max_high, o.high);
            }
            // the landing that follows it (the body marks it light, after a spring)
            BodyEvents be;
            BodyEvent land;
            land.kind = BodyEventKind::Landed;
            land.detail = static_cast<std::uint8_t>(LandingClass::Light);
            land.speed = speed;
            land.spring = static_cast<std::uint8_t>(perfect != 0 ? 2 : 1);
            be.push(land);
            feedback_begin_step(r.s);
            feedback_body_events(r.s, r.t, be, r.ctx);
            FeedbackOut o;
            feedback_end_step(r.s, r.t, r.opt, r.in, o);
            float land_low = -1.0f;
            float land_high = -1.0f;
            for (std::int32_t i = 0; i < o.cue_count; ++i) {
                const FeedbackCue& c = o.cues[static_cast<std::size_t>(i)];
                if (c.kind == FeedbackCueKind::Pattern && c.landing) {
                    land_low = c.low_peak;
                    land_high = c.high_peak;
                }
            }
            ST_EXPECT(land_low >= 0.0f);   // a landing pattern started
            float out_low = o.low;
            float out_high = o.high;
            for (std::int32_t k = 0; k < 120; ++k) {
                const FeedbackOut q = r.step();
                out_low = st::max_of(out_low, q.low);
                out_high = st::max_of(out_high, q.high);
            }
            // an ordinary landing at the same speed (hard from hard_landing_speed, as the body would class a deep one)
            const RumblePattern ordinary = landing_pattern(t, speed, speed >= FeelBody{}.hard_landing_speed);
            ST_EXPECT(land_low <= t.spring_landing_factor * rumble_pattern_peak(ordinary, FeedbackMotor::Low) + 1e-6f);
            ST_EXPECT(land_high <= t.spring_landing_factor * rumble_pattern_peak(ordinary, FeedbackMotor::High) + 1e-6f);
            // strictly under the spring's own pulse, on both motors (the pattern and what the motors got)
            ST_EXPECT(land_low < spring_low);
            ST_EXPECT(land_high < spring_high);
            ST_EXPECT(out_low < spring_max_low || out_low == 0.0f);
            ST_EXPECT(out_high < spring_max_high || out_high == 0.0f);
            // the pure function agrees
            const RumblePattern sp = spring_landing_pattern(t, speed, spring_low, spring_high);
            ST_EXPECT(rumble_pattern_peak(sp, FeedbackMotor::Low) == land_low);
            ST_EXPECT(rumble_pattern_peak(sp, FeedbackMotor::High) == land_high);
            // no kick: it is a light landing
            ST_EXPECT(o.camera_offset.y == 0.0f);
        }
    }
    // a landing with no spring is unchanged (the 6.1 row)
    Rig r;
    BodyEvents be;
    BodyEvent land;
    land.kind = BodyEventKind::Landed;
    land.detail = static_cast<std::uint8_t>(LandingClass::Hard);
    land.speed = 16.0f;
    be.push(land);
    feedback_begin_step(r.s);
    feedback_body_events(r.s, r.t, be, r.ctx);
    FeedbackOut o;
    feedback_end_step(r.s, r.t, r.opt, r.in, o);
    const RumblePattern ordinary = landing_pattern(t, 16.0f, true);
    ST_EXPECT(o.low == rumble_pattern_peak(ordinary, FeedbackMotor::Low) && o.high == 0.20f);
    // the loader: the factor is a feel.json row, refused at 1 or more (never "under the spring" then)
    std::string text;
    ST_EXPECT(read_file(data_root() + "/feel.json", text));
    Feel f;
    FeelReport rep;
    ST_EXPECT(parse_feel(text, "", f, rep));
    ST_EXPECT(f.feedback.spring_landing_factor == 0.6f && f.strike.spring_light_fall == 1.6f);
    std::string bad = text;
    st::replace_all(bad, "\"spring_landing_factor\": 0.6", "\"spring_landing_factor\": 1");
    ST_EXPECT(bad != text);
    Feel g = f;
    ST_EXPECT(!parse_feel(bad, "", g, rep));
}

// The phase B gate asks the owner to tell apart the "no" of a refusal, a give and a take: their motor
// traces differ in shape, not only in level.
ST_TEST(feedback_6_1_refusal_give_and_take_have_distinct_shapes) {
    const FeelFeedback t;
    const std::vector<FeedbackOut> no = play_alone(t, RumblePatternId::Refused);
    const std::vector<FeedbackOut> give = play_alone(t, RumblePatternId::FlameGives);
    const std::vector<FeedbackOut> take = play_alone(t, RumblePatternId::PoleTakesCopy);
    // the "no": two high pulses with a gap, no low motor
    ST_EXPECT(no[0].high == 0.45f && no[5].high == 0.0f && no[8].high == 0.20f);
    ST_EXPECT(max_low(no) == 0.0f);
    // the give: an edge, then a low swell rising over 24 steps
    ST_EXPECT(give[0].high == 0.30f && give[0].low == 0.0f);
    ST_EXPECT(give[27].low == 0.18f && give[27].high == 0.0f);
    // the take (a copy): weight first, then the click
    ST_EXPECT(take[0].low == 0.22f && take[0].high == 0.0f);
    ST_EXPECT(take[8].high == 0.25f && take[8].low == 0.0f);
}

ST_TEST(feedback_6_6_options_off_strength_and_categories) {
    Rig off;
    off.opt.rumble_on = false;
    const FeedbackOut o = off.hit(plant(true));
    ST_EXPECT(o.low == 0.0f && o.high == 0.0f);
    ST_EXPECT_EQ(o.freeze_started, 8);   // the freeze is identical on every device
    Rig loud;
    loud.opt.rumble_strength = 1.5f;
    ST_EXPECT_NEAR(loud.hit(plant(true)).high, 0.60, 1e-6);
    Rig nobody;
    nobody.opt.categories[static_cast<std::size_t>(RumbleCategory::Body)] = false;
    BodyEvents be;
    BodyEvent land;
    land.kind = BodyEventKind::Landed;
    land.speed = 6.0f;
    be.push(land);
    feedback_begin_step(nobody.s);
    feedback_body_events(nobody.s, nobody.t, be, nobody.ctx);
    FeedbackOut n;
    feedback_end_step(nobody.s, nobody.t, nobody.opt, nobody.in, n);
    ST_EXPECT(n.low == 0.0f);
    ST_EXPECT(nobody.hit(plant(false)).low == 0.30f);   // strikes still rumble
}

ST_TEST(feedback_6_1_one_rumble_per_thing_per_step) {
    Rig r;
    StrikeEvents ev;
    StrikeEvent refuse = of_kind(StrikeEventKind::Refuse);
    refuse.point = 5;
    StrikeEvent c = contact(StrikeContact::Refused, 5);
    ev.push(refuse);
    ev.push(c);
    const FeedbackOut o = r.step(&ev);
    std::int32_t patterns = 0;
    for (std::int32_t i = 0; i < o.cue_count; ++i) {
        patterns += o.cues[static_cast<std::size_t>(i)].kind == FeedbackCueKind::Pattern ? 1 : 0;
    }
    ST_EXPECT_EQ(patterns, 1);
    ST_EXPECT_EQ(o.freeze_started, 4);
}

ST_TEST(feedback_6_1_strength_weight_0_plays_the_pattern_as_written) {
    Rig r;
    StrikeEvent e = contact(StrikeContact::Bell);
    e.strength = 0.0f;   // a default-constructed strength must not silence the bell
    ST_EXPECT(r.hit(e).high == 0.20f);
    Rig w;
    w.t.strength_weight = 1.0f;
    e.strength = 0.5f;
    ST_EXPECT(w.hit(e).high == 0.0f);   // scaled to 0.10: below the floor, so nothing is sent
    ST_EXPECT(w.s.voices[0].pattern.pieces[1].peak == 0.20f * 0.5f);
}

// ---------------------------------------------------------------------------------------------
// Camera (6.3)
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_6_3_kicks_one_cycle_held_through_the_freeze) {
    Rig r;
    const FeedbackOut c = r.hit(plant(false));   // 2.5 cm down, 6 frozen steps
    ST_EXPECT(c.camera_offset.x == 0.0f && c.camera_offset.y == -0.025f);
    for (std::int32_t k = 0; k < 6; ++k) {
        const FeedbackOut o = r.step();
        ST_EXPECT(o.frozen);
        ST_EXPECT(o.camera_offset.y == -0.025f * (1.0f - 1.0f / 10.0f));   // held at its first step back
    }
    float prev = -1.0f;
    std::int32_t back = 0;
    for (std::int32_t k = 0; k < 12; ++k) {
        const FeedbackOut o = r.step();
        ST_EXPECT(o.camera_offset.y >= prev);
        prev = o.camera_offset.y;
        if (o.camera_offset.y == 0.0f) ++back;
    }
    ST_EXPECT(back >= 3);   // home within 10 steps of the contact (not counting the freeze)
    // a sweep: 1 cm along the strike (shoulder -> contact)
    Rig s;
    s.ctx.origin = Vec2{0.0f, 1.0f};
    const FeedbackOut o = s.hit(contact(StrikeContact::DryTock, 0, Vec2{3.0f, 5.0f}));
    ST_EXPECT_NEAR(o.camera_offset.x, 0.006, 1e-6);
    ST_EXPECT_NEAR(o.camera_offset.y, 0.008, 1e-6);
    // the cap: two kicks at once never exceed 4 cm
    Rig two;
    two.t.kick_plant = 0.03f;
    BodyEvents be;
    BodyEvent land;
    land.kind = BodyEventKind::Landed;
    land.detail = static_cast<std::uint8_t>(LandingClass::Hard);
    land.speed = 8.0f;
    be.push(land);
    feedback_begin_step(two.s);
    feedback_body_events(two.s, two.t, be, two.ctx);
    feedback_strike_events(two.s, two.t, events_of(plant(true)), two.ctx);
    FeedbackOut t2;
    feedback_end_step(two.s, two.t, two.opt, two.in, t2);
    ST_EXPECT_NEAR(t2.camera_offset.y, -0.04, 1e-6);
    // the option scales it to nothing
    Rig still;
    still.opt.camera_shake = 0.0f;
    ST_EXPECT(still.hit(plant(true)).camera_offset.y == 0.0f);
}

ST_TEST(feedback_6_3_bell_trauma_shake_is_deterministic_and_capped) {
    Rig a;
    Rig b;
    std::string ta;
    std::string tb;
    append_feedback_trace(ta, a.hit(contact(StrikeContact::Bell)));
    append_feedback_trace(tb, b.hit(contact(StrikeContact::Bell)));
    bool moved = false;
    for (std::int32_t k = 0; k < 240; ++k) {
        const FeedbackOut oa = a.step();
        const FeedbackOut ob = b.step();
        append_feedback_trace(ta, oa);
        append_feedback_trace(tb, ob);
        const float len = std::sqrt(oa.camera_offset.x * oa.camera_offset.x + oa.camera_offset.y * oa.camera_offset.y);
        ST_EXPECT(len <= 0.04f + 1e-7f);
        ST_EXPECT(oa.camera_roll_deg <= 0.3f && oa.camera_roll_deg >= -0.3f);
        moved = moved || (k > 30 && oa.camera_offset.x != 0.0f);
    }
    ST_EXPECT(ta == tb);
    ST_EXPECT(moved);                 // the bell's shake outlives its kick
    ST_EXPECT(a.s.trauma == 0.0f);    // 0.15 settles at 0.3 per second, within 0.5 s
}

// ---------------------------------------------------------------------------------------------
// Keyboard substitutes (6.5)
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_6_5_sub_bass_flash_and_swell_cues) {
    Rig r;
    const FeedbackOut o = r.hit(plant(true, 7));
    bool sub = false;
    bool flash = false;
    for (std::int32_t i = 0; i < o.cue_count; ++i) {
        const FeedbackCue& c = o.cues[static_cast<std::size_t>(i)];
        if (c.kind == FeedbackCueKind::SubBass) {
            sub = true;
            ST_EXPECT(c.duration_ms >= 60 && c.duration_ms <= 150);
            ST_EXPECT_EQ(c.duration_ms, 133);   // L hold 10 + release 6 = 16 steps
            ST_EXPECT(c.hz >= 40.0f && c.hz <= 80.0f);
        }
        if (c.kind == FeedbackCueKind::Flash) {
            flash = true;
            ST_EXPECT_EQ(c.point, 7);
            ST_EXPECT_EQ(c.frames, 2);
        }
    }
    ST_EXPECT(sub && flash);
    // a give: the swell's warm bloom
    Rig g;
    const FeedbackOut go = g.hit(contact(StrikeContact::FlameGives, 3));
    bool swell = false;
    for (std::int32_t i = 0; i < go.cue_count; ++i) {
        const FeedbackCue& c = go.cues[static_cast<std::size_t>(i)];
        if (c.kind == FeedbackCueKind::Swell) {
            swell = true;
            ST_EXPECT_EQ(c.attack, 24);
            ST_EXPECT_EQ(c.release, 36);
        }
    }
    ST_EXPECT(swell);
    // one flash per high-motor edge (review finding 22): the refusal's "no" (H 0.45 x4, gap 4, H 0.20 x4)
    // flashes on its steps 0 and 8; a dry tock (one high piece) flashes once
    {
        Rig nr;
        const FeedbackOut no = nr.hit(contact(StrikeContact::Refused, 5));
        Rig tr;
        const FeedbackOut tock = tr.hit(contact(StrikeContact::DryTock, 5));
        std::vector<std::int32_t> no_delays;
        std::vector<std::int32_t> tock_delays;
        for (std::int32_t i = 0; i < no.cue_count; ++i) {
            const FeedbackCue& c = no.cues[static_cast<std::size_t>(i)];
            if (c.kind == FeedbackCueKind::Flash) no_delays.push_back(c.delay);
        }
        for (std::int32_t i = 0; i < tock.cue_count; ++i) {
            const FeedbackCue& c = tock.cues[static_cast<std::size_t>(i)];
            if (c.kind == FeedbackCueKind::Flash) tock_delays.push_back(c.delay);
        }
        ST_EXPECT(no_delays.size() == 2 && no_delays[0] == 0 && no_delays[1] == 8);
        ST_EXPECT(tock_delays.size() == 1 && tock_delays[0] == 0);
    }
    // a cap: an edge but nothing struck -> no flash on a spot (point of the pole is -1 here)
    Rig cap;
    StrikeEvent ce = of_kind(StrikeEventKind::Cap);
    ce.point = -1;
    const FeedbackOut co = cap.hit(ce);
    ST_EXPECT(co.high == 0.15f);
    for (std::int32_t i = 0; i < co.cue_count; ++i) ST_EXPECT(co.cues[static_cast<std::size_t>(i)].kind != FeedbackCueKind::Flash);
    // the substitutes stay on with rumble off (6.5: on for pad players too, and for keyboard players)
    Rig kb;
    kb.opt.rumble_on = false;
    ST_EXPECT(kb.hit(plant(false, 1)).cue_count >= 3);
}

// ---------------------------------------------------------------------------------------------
// Frames and traces
// ---------------------------------------------------------------------------------------------

ST_TEST(feedback_6_1_two_levels_per_frame) {
    Rig r;
    r.hit(contact(StrikeContact::Refused));  // H 0.45 x4, gap 4, H 0.20 x4
    r.step();
    r.step();
    r.step();
    RumbleLevels f = feedback_take_frame(r.s);   // a 30 fps frame: steps 0..3
    ST_EXPECT(f.high == 0.45f && f.steps == 4);
    f = feedback_take_frame(r.s);                // a frame that ran no step: the levels held
    ST_EXPECT(f.high == 0.45f && f.steps == 0);
    for (std::int32_t k = 0; k < 4; ++k) r.step();   // steps 4..7 (frozen 1..4 then the gap)
    f = feedback_take_frame(r.s);
    ST_EXPECT(f.high == 0.0f && f.steps == 4);
}

namespace feedback_test {

// A scripted evening on iron: the same contacts on the same steps, with the body's landings.
std::string scripted_trace(HitstopSetting setting) {
    Rig r;
    r.opt.hitstop = setting;
    std::string trace;
    std::uint32_t lcg = 777u;
    for (std::int32_t k = 0; k < 1200; ++k) {
        lcg = lcg * 1664525u + 1013904223u;
        const std::uint32_t pick = lcg >> 22;   // 0..1023: a contact about every 57 steps
        const bool frozen = feedback_begin_step(r.s);
        if (!frozen) {
            StrikeEvents ev;
            if (pick < 4u) ev.push(contact(StrikeContact::Bell, 1, Vec2{2.0f, 2.2f}));
            else if (pick < 10u) ev.push(plant((pick & 1u) != 0u, 2));
            else if (pick < 14u) ev.push(contact(StrikeContact::FlameGives, 3, Vec2{-1.0f, 2.2f}));
            else if (pick < 16u) ev.push(contact(StrikeContact::Refused, 4));
            else if (pick < 18u) ev.push(of_kind(StrikeEventKind::Cap));
            r.ctx.links = static_cast<std::int32_t>(k / 150);
            feedback_strike_events(r.s, r.t, ev, r.ctx);
            if (pick >= 1010u) {
                BodyEvents be;
                BodyEvent land;
                land.kind = BodyEventKind::Landed;
                land.detail = static_cast<std::uint8_t>((pick & 1u) != 0u ? LandingClass::Hard : LandingClass::Light);
                land.speed = 3.0f + static_cast<float>(pick & 7u);
                be.push(land);
                feedback_body_events(r.s, r.t, be, r.ctx);
            }
        }
        FeedbackOut o;
        feedback_end_step(r.s, r.t, r.opt, r.in, o);
        append_feedback_trace(trace, o);
    }
    return trace;
}

}  // namespace feedback_test

namespace feedback_test {

// The body, the strike and the feedback together, as the game loop runs them (st_feedback.h). The input
// script is indexed by WORLD step: a frozen step feeds no presses (hold_body / hold_strike), so the Off and
// Reduced runs get exactly the On run's presses re-aligned onto the same world steps (A8.5).
struct LoopRun {
    std::string strike_trace;     // one line per world step (append_strike_trace: events, latch, pole)
    std::string events;           // every strike event with its body step
    std::uint64_t strike_and_body = 0;
    std::uint64_t feedback = 0;
    std::int32_t frozen_steps = 0;
    std::int32_t contacts = 0;
    std::int32_t resolves = 0;
};

BodyInput loop_script(std::int32_t w) {
    BodyInput in;
    in.move = (w / 160) % 4 == 3 ? 0.0f : 1.0f;
    in.jump_pressed = w % 90 == 10;
    in.jump_held = w % 90 >= 10 && w % 90 < 40;
    in.strike_pressed = w % 90 == 40 || w % 90 == 75 || w % 37 == 5;
    in.strike_held = in.strike_pressed;
    in.down = w % 90 == 75;
    return in;
}

LoopRun run_loop(HitstopSetting setting) {
    const FeelFeedback ft;
    const FeelStrike sp;
    const BodyTuning bt = derive_body_tuning(FeelBody{});
    Collision c;
    CollisionSegment g;
    g.a = Vec2{-50.0f, 0.0f};
    g.b = Vec2{400.0f, 0.0f};
    g.safe = true;
    c.segments.push_back(g);
    StrikeWorld w;
    for (std::int32_t k = 0; k < 12; ++k) {
        const float x = 3.0f + 3.3f * static_cast<float>(k);
        StrikeLamp l;
        l.lit = k % 3 == 0;
        l.hour_min = l.lit ? 600 + 60 * k : -1;
        l.kindled = static_cast<std::uint32_t>(k);
        add_lamp_post(w, cat({"p", fmt_int(k)}), x, 0.0f, l);
        add_bollard(w, cat({"b", fmt_int(k)}), x - 1.15f, 0.0f);
    }
    add_bell(w, "bell", Vec2{20.0f, 2.5f});
    BodyMotion b;
    place_body(b, Vec2{0.0f, 0.0f}, bt, c);
    StrikeState s;
    init_strike(s, w);
    s.pole.lit = true;
    s.pole.hour_min = 1110;
    FeedbackState fs;
    FeedbackOptions opt;
    opt.hitstop = setting;
    LoopRun out;
    std::int32_t world = 0;
    while (world < 1400) {
        const bool frozen = feedback_begin_step(fs);
        StrikeEvents sev;
        BodyEvents bev;
        if (frozen) {
            BodyInput held = loop_script(world);
            held.jump_pressed = false;
            held.strike_pressed = false;
            held.cap_pressed = false;
            hold_body(b, held, bt);
            hold_strike(s, held);
            ++out.frozen_steps;
        } else {
            const BodyInput in = loop_script(world);
            step_body(b, in, bt, c, bev);
            step_strike(s, b, in, bt, sp, w, bev, sev);
            FeedbackContext ctx;
            ctx.origin = Vec2{b.pos.x, b.pos.y + sp.shoulder_height};
            feedback_strike_events(fs, ft, sev, ctx);
            feedback_body_events(fs, ft, bev, ctx);
            append_strike_trace(out.strike_trace, s, sev);
            for (std::int32_t i = 0; i < sev.count; ++i) {
                const StrikeEvent& e = sev.items[static_cast<std::size_t>(i)];
                out.events += cat({fmt_int(static_cast<std::int64_t>(e.step)), " ", strike_event_name(e.kind), " ",
                                   strike_contact_name(e.contact), " ", fmt_int(e.point), e.perfect ? " perfect\n" : "\n"});
                if (e.kind == StrikeEventKind::Contact) ++out.contacts;
                if (e.kind == StrikeEventKind::PlantResolve) ++out.resolves;
            }
            ++world;
        }
        FeedbackOut o;
        feedback_end_step(fs, ft, opt, FeedbackStepInput{}, o);
    }
    out.strike_and_body = strike_digest(s, w) ^ (body_digest(b) * 1099511628211ull);
    out.feedback = feedback_digest(fs);
    return out;
}

}  // namespace feedback_test

// A8.5 end to end (review finding 12): the body, the strike and the feedback run with hit-stop On,
// Reduced and Off on the same presses re-aligned onto world steps give byte-equal strike traces (every
// event, its body step, the latch, the pole's lit:hour:kindled), the same lamps and the same digests.
ST_TEST(feedback_A8_5_body_strike_and_flames_identical_on_reduced_off) {
    const LoopRun on = run_loop(HitstopSetting::On);
    const LoopRun reduced = run_loop(HitstopSetting::Reduced);
    const LoopRun off = run_loop(HitstopSetting::Off);
    ST_EXPECT(on.contacts >= 4 && on.resolves >= 1);   // the script does strike and plant
    ST_EXPECT(on.frozen_steps > reduced.frozen_steps && reduced.frozen_steps > 0 && off.frozen_steps == 0);
    ST_EXPECT(on.strike_trace == reduced.strike_trace && on.strike_trace == off.strike_trace);
    ST_EXPECT(on.events == reduced.events && on.events == off.events);
    ST_EXPECT(on.strike_and_body == reduced.strike_and_body && on.strike_and_body == off.strike_and_body);
    // the feedback's own state differs only through the freeze (its digest sees every field)
    const LoopRun on2 = run_loop(HitstopSetting::On);
    ST_EXPECT(on2.feedback == on.feedback && on2.strike_trace == on.strike_trace);
    ST_EXPECT(on.feedback != off.feedback);
}

ST_TEST(feedback_digest_sees_the_state_that_decides_the_next_freeze) {
    Rig a;
    a.hit(contact(StrikeContact::Bell));
    a.run_to(40);
    Rig b = a;
    ST_EXPECT(feedback_digest(a.s) == feedback_digest(b.s));
    ST_EXPECT(feedback_hitstop_digest(a.s, 120) == feedback_hitstop_digest(b.s, 120));
    b.s.contact_count = 0;   // forgets the bell: the next contact would freeze 8, not the repeat's half
    ST_EXPECT(feedback_digest(a.s) != feedback_digest(b.s));
    ST_EXPECT(feedback_hitstop_digest(a.s, 120) != feedback_hitstop_digest(b.s, 120));
    Rig c = a;
    c.s.frozen_history[3] = 0;   // one frozen step of the window forgotten: the cap would grant more
    ST_EXPECT(feedback_digest(a.s) != feedback_digest(c.s));
    ST_EXPECT(feedback_hitstop_digest(a.s, 120) != feedback_hitstop_digest(c.s, 120));
    Rig d = a;
    d.s.trauma = 0.5f;       // presentation only: the full digest sees it, the hit-stop digest does not
    ST_EXPECT(feedback_digest(a.s) != feedback_digest(d.s));
    ST_EXPECT(feedback_hitstop_digest(a.s, 120) == feedback_hitstop_digest(d.s, 120));
}

// Trace equality: the same contacts give byte-equal mixer output (levels, camera, cues as exact float
// bits) twice in one run and in every compiler configuration (the hash is pinned).
ST_TEST(feedback_trace_equality_pinned_across_configurations) {
    const std::string a = scripted_trace(HitstopSetting::On);
    const std::string b = scripted_trace(HitstopSetting::On);
    ST_EXPECT(a == b);
    ST_EXPECT(!a.empty());
    const std::uint64_t h_on = fnv(a);
    const std::uint64_t h_reduced = fnv(scripted_trace(HitstopSetting::Reduced));
    const std::uint64_t h_off = fnv(scripted_trace(HitstopSetting::Off));
    std::fprintf(stderr, "  feedback trace hashes: on %016llx reduced %016llx off %016llx\n",
                 static_cast<unsigned long long>(h_on), static_cast<unsigned long long>(h_reduced),
                 static_cast<unsigned long long>(h_off));
    ST_EXPECT(h_on != h_off);
    // the rework (2026-12-01): its body (the run, the jump, the fall, the box) and the landing speeds 8.6 / 13.1 / 4.9
    // moved all three (pass J: 8083a84e5c72d97b, a81f6e5733e7f428, 530e44421ac03027); the same in every configuration
    ST_EXPECT(h_on == 0x98c46715d15522f7ull);
    ST_EXPECT(h_reduced == 0x30c4f882c8a2e54cull);   // round 2: Reduced halves the rolling cap too
    ST_EXPECT(h_off == 0x8dbd9f30fb17ef89ull);
}
