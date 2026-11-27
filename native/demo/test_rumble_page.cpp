// test_rumble_page.cpp - native tests of the feel lab's rumble test page (Shell/Demo/st_rumble_page.h),
// phase 0 of docs/handoff/briefs/feel_lab.md: the ladder (each motor alone at 0.1 ... 0.9), the pulses
// (33 / 45 / 67 / 90 ms), every pattern of docs/design/ACTION.md 6.1 with its name, the floor (nothing
// below it is ever sent), keys (open / close / choose / play / play all / floor), text lines (Turkish
// first) and determinism at 1/120 s steps. Run: make -C native/demo test (every configuration).
//
//   rumble_tests [filter]
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "st_rumble_page.h"

namespace {

using stdemo::RumbleItem;
using stdemo::RumbleItemKind;
using stdemo::RumbleMotor;
using stdemo::RumbleOutput;
using stdemo::RumblePage;
using stdemo::RumblePageKeys;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

std::string num(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6g", v);
    return std::string(buf);
}

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok) {
            ++fails;
            out("  FAIL [" + test + "] " + what + "\n");
        }
    }
};

const float step = stdemo::rumble_step_s;
const RumblePageKeys no_keys;

RumblePageKeys key_toggle() {
    RumblePageKeys k;
    k.toggle = true;
    return k;
}
RumblePageKeys key_next() {
    RumblePageKeys k;
    k.next = true;
    return k;
}
RumblePageKeys key_prev() {
    RumblePageKeys k;
    k.prev = true;
    return k;
}
RumblePageKeys key_play() {
    RumblePageKeys k;
    k.play = true;
    return k;
}
RumblePageKeys key_all() {
    RumblePageKeys k;
    k.play_all = true;
    return k;
}
RumblePageKeys key_floor() {
    RumblePageKeys k;
    k.floor = true;
    return k;
}

std::int32_t find_item(std::string_view name_en) {
    const std::vector<RumbleItem>& items = stdemo::rumble_items();
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].name_en == name_en) {
            return static_cast<std::int32_t>(i);
        }
    }
    return -1;
}

// Opens a fresh page on item `index` (keys only, as a player would).
void open_at(RumblePage& page, std::int32_t index) {
    page.reset();
    page.update(0.0f, key_toggle());
    for (std::int32_t i = 0; i < index; ++i) {
        page.update(0.0f, key_next());
    }
}

// Plays the current item at 1/120 s frames and returns the per-step levels of one motor.
std::vector<float> play_steps(RumblePage& page, RumbleMotor motor, std::int32_t frames) {
    std::vector<float> levels;
    RumbleOutput o = page.update(step, key_play());
    levels.push_back(motor == RumbleMotor::Low ? o.low : o.high);
    for (std::int32_t i = 1; i < frames; ++i) {
        o = page.update(step, no_keys);
        levels.push_back(motor == RumbleMotor::Low ? o.low : o.high);
    }
    return levels;
}

std::int32_t count_nonzero(const std::vector<float>& v) {
    std::int32_t n = 0;
    for (float x : v) {
        if (x != 0.0f) {
            ++n;
        }
    }
    return n;
}

// ---- the items ----
void test_items_ladder(Suite& s) {
    const std::vector<RumbleItem>& items = stdemo::rumble_items();
    std::int32_t levels = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].kind != RumbleItemKind::Level) {
            continue;
        }
        const std::int32_t k = levels % 9 + 1;
        const RumbleMotor motor = levels < 9 ? RumbleMotor::Low : RumbleMotor::High;
        const RumbleMotor other = levels < 9 ? RumbleMotor::High : RumbleMotor::Low;
        const float want = static_cast<float>(k) / 10.0f;
        s.expect(stdemo::rumble_item_level(items[i], motor, 0) == want &&
                     stdemo::rumble_item_level(items[i], motor, 119) == want,
                 "ladder item " + num(static_cast<double>(levels)) + " plays " + num(static_cast<double>(want)));
        s.expect(stdemo::rumble_item_level(items[i], other, 50) == 0.0f, "ladder: the other motor stays at 0");
        s.expect(items[i].length == 120, "ladder: one second (120 steps)");
        ++levels;
    }
    s.expect(levels == 18, "18 ladder items (0.1 ... 0.9 on each motor), got " + num(static_cast<double>(levels)));
    s.expect(items[0].name_en == "Low motor (heavy) alone at 0.10", "first rung named: " + items[0].name_en);
    s.expect(items[17].name_en == "High motor (thin) alone at 0.90", "last rung named: " + items[17].name_en);
    // UTF-8 written as escapes in the shell tree reads back as Turkish text.
    // "Ağır" / "ince": the words of the owner's phase 0 question; the Turkish decimal comma.
    s.expect(items[0].name_tr == "Ağır motor tek başına 0,10", "Turkish name of the first rung: " + items[0].name_tr);
    s.expect(items[17].name_tr == "İnce motor tek başına 0,90", "Turkish name of the last rung: " + items[17].name_tr);
}

void test_items_pulses(Suite& s) {
    const std::vector<RumbleItem>& items = stdemo::rumble_items();
    const std::int32_t want_steps[4] = {4, 5, 8, 11};
    std::int32_t pulses = 0;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].kind != RumbleItemKind::Pulse) {
            continue;
        }
        const RumbleMotor motor = pulses < 4 ? RumbleMotor::Low : RumbleMotor::High;
        const std::int32_t w = want_steps[pulses % 4];
        std::int32_t on = 0;
        for (std::int32_t t = 0; t < items[i].length; ++t) {
            if (stdemo::rumble_item_level(items[i], motor, t) > 0.0f) {
                ++on;
            }
        }
        s.expect(on == 3 * w, "pulse item " + items[i].name_en + ": three pulses of " + num(static_cast<double>(w)) +
                                  " steps, got " + num(static_cast<double>(on)) + " steps on");
        s.expect(stdemo::rumble_item_level(items[i], motor, w - 1) > 0.0f &&
                     stdemo::rumble_item_level(items[i], motor, w) == 0.0f,
                 "pulse ends after exactly " + num(static_cast<double>(w)) + " steps");
        ++pulses;
    }
    s.expect(pulses == 8, "8 pulse items (33 / 45 / 67 / 90 ms on each motor)");
    s.expect(find_item("High motor pulse 33 ms (4 steps = 33.3 ms), 3 times") >= 0, "the 33 ms high pulse is named");
    const std::int32_t p33 = find_item("High motor pulse 33 ms (4 steps = 33.3 ms), 3 times");
    s.expect(p33 >= 0 && items[static_cast<std::size_t>(p33)].name_tr == "İnce motor darbesi 33 ms (4 adım = 33,3 ms), 3 kez",
             "its Turkish name: " + (p33 >= 0 ? items[static_cast<std::size_t>(p33)].name_tr : std::string()));
}

void test_items_action_table(Suite& s) {
    // Every row of ACTION 6.1 is on the page with its name (rows with "none" / "nothing" as silent items).
    const char* names[] = {
        "Footsteps, running, whiffs, jump take-off: none",
        "Jump take-off (lab variant)",
        "Cap (hood flick)",
        "Landing at 3.5 m/s: nothing (below 4 m/s)",
        "Landing at 5.0 m/s (light)",
        "Landing at 7.2 m/s (hard)",
        "Landing at 9.5 m/s (hardest)",
        "Roll",
        "Sweep -> the flame gives",
        "Sweep -> the pole takes, deliberate copy (weight then click)",
        "Sweep -> a lit pole takes from a younger lamp",
        "Dry tock",
        "Refused (the 'no' shape)",
        "Sweep on iron (ring + hitch)",
        "Plant, ordinary",
        "Plant, perfect",
        "Vault plant",
        "Vault: vertical tick",
        "Vault: perfect release",
        "Bell",
        "Link bonus: plant, perfect, at link 6 (at the cap: +0.10 H, +0.08 L)",
        "Karalti, wrong hour (the cold answer)",
        "Karalti lifted (unveil)",
        "Karalti reaches (telegraph)",
        "Karalti closes on her fire",
        "Karalti calmed (an example; never a victory)",
        "Socket plant",
        "Socket: hood open",
        "Socket pressure (a pulse every 0.5 s, 0.10 -> 0.30)",
        "Perfect hold click",
        "Socket release (ordinary)",
        "The chapter's action peak",
        "Breath exhale (3 links or more)",
        "Bumping a person: nothing",
        "A reunion (an example)",
        "The reserved peak (once in the game)",
        "F: the clock ticking (once a second)",
        "F: grandfather's lantern: nothing at all",
    };
    std::int32_t last = -1;
    for (const char* n : names) {
        const std::int32_t at = find_item(n);
        s.expect(at >= 0, std::string("ACTION 6.1 item present: ") + n);
        s.expect(at > last, std::string("ACTION 6.1 items in table order: ") + n);
        last = at;
    }
    const std::vector<RumbleItem>& items = stdemo::rumble_items();
    s.expect(static_cast<std::int32_t>(items.size()) == 18 + 8 + 38, "64 items in all, got " + num(static_cast<double>(items.size())));
    for (const RumbleItem& it : items) {
        s.expect(!it.name_tr.empty() && !it.name_en.empty() && !it.shape.empty(), "every item has both names and a shape");
        s.expect(it.length > 0, "every item has a length: " + it.name_en);
        float peak = 0.0f;
        for (std::int32_t t = 0; t < it.length; ++t) {
            const float l = stdemo::rumble_item_level(it, RumbleMotor::Low, t);
            const float h = stdemo::rumble_item_level(it, RumbleMotor::High, t);
            peak = l > peak ? l : peak;
            peak = h > peak ? h : peak;
            s.expect(l >= 0.0f && l <= 1.0f && h >= 0.0f && h <= 1.0f, "levels stay in 0..1: " + it.name_en);
        }
        s.expect((it.kind == RumbleItemKind::Silent) == (peak == 0.0f), "silent exactly when nothing plays: " + it.name_en);
    }
}

void test_item_shapes(Suite& s) {
    const std::vector<RumbleItem>& items = stdemo::rumble_items();
    // Refused: H 0.45 hold 4, gap 4, H 0.20 hold 4.
    const RumbleItem& no = items[static_cast<std::size_t>(find_item("Refused (the 'no' shape)"))];
    const float want_no[12] = {0.45f, 0.45f, 0.45f, 0.45f, 0, 0, 0, 0, 0.20f, 0.20f, 0.20f, 0.20f};
    bool ok = no.length == 12;
    for (std::int32_t t = 0; t < 12; ++t) {
        ok = ok && stdemo::rumble_item_level(no, RumbleMotor::High, t) == want_no[t] &&
             stdemo::rumble_item_level(no, RumbleMotor::Low, t) == 0.0f;
    }
    s.expect(ok, "refused: H 0.45 x4, gap 4, H 0.20 x4, no L");
    // Give: H 0.30 hold 4 -> L swell 0 -> 0.18 over 24 (from step 4), release 36.
    const RumbleItem& give = items[static_cast<std::size_t>(find_item("Sweep -> the flame gives"))];
    s.expect(stdemo::rumble_item_level(give, RumbleMotor::Low, 3) == 0.0f, "give: no L before the H click ends");
    s.expect(stdemo::rumble_item_level(give, RumbleMotor::Low, 27) == 0.18f, "give: L reaches 0.18 at the end of the swell");
    s.expect(stdemo::rumble_item_level(give, RumbleMotor::Low, 16) < 0.18f, "give: L rises during the swell");
    s.expect(give.length == 4 + 24 + 36, "give: 64 steps long");
    // Landing at 9.5 m/s: k = 1 -> L 0.70 hold 16 release 6 + H 0.20 hold 4.
    const RumbleItem& land = items[static_cast<std::size_t>(find_item("Landing at 9.5 m/s (hardest)"))];
    s.expect(stdemo::rumble_item_level(land, RumbleMotor::Low, 15) == 0.15f + 0.55f, "landing 9.5 m/s: L 0.70 held");
    s.expect(stdemo::rumble_item_level(land, RumbleMotor::Low, 16) < 0.70f && stdemo::rumble_item_level(land, RumbleMotor::Low, 16) > 0.0f,
             "landing 9.5 m/s: release after 16 steps");
    s.expect(stdemo::rumble_item_level(land, RumbleMotor::High, 3) == 0.20f, "landing 9.5 m/s: H 0.20 hold 4");
    const RumbleItem& light = items[static_cast<std::size_t>(find_item("Landing at 5.0 m/s (light)"))];
    s.expect(stdemo::rumble_item_level(light, RumbleMotor::High, 0) == 0.0f, "landing 5.0 m/s: no H below 7.2 m/s");
    s.expect(light.length == 8 + 6, "landing 5.0 m/s: k = 0 -> hold 8 release 6");
    // Release: linear, never reaches 0 inside the release, 0 after it.
    const RumbleItem& roll = items[static_cast<std::size_t>(find_item("Roll"))];
    s.expect(stdemo::rumble_item_level(roll, RumbleMotor::Low, 19) > 0.0f && stdemo::rumble_item_level(roll, RumbleMotor::Low, 20) == 0.0f,
             "roll: hold 10 + release 10, then 0");
}

// ---- the page ----
void test_floor_never_below(Suite& s) {
    // Play every item in order at 1/120 s frames: every sent level is 0 or at least the floor.
    RumblePage page;
    open_at(page, 0);
    RumbleOutput o = page.update(step, key_all());
    std::int32_t frames = 0;
    std::int32_t sent = 0;
    bool ok = true;
    while ((page.is_playing() || page.is_playing_all()) && frames < 100000) {
        ok = ok && (o.low == 0.0f || (o.low >= 0.12f && o.low <= 1.0f));
        ok = ok && (o.high == 0.0f || (o.high >= 0.12f && o.high <= 1.0f));
        sent += (o.low != 0.0f || o.high != 0.0f) ? 1 : 0;
        o = page.update(step, no_keys);
        ++frames;
    }
    s.expect(ok, "floor 0.12: nothing in (0, 0.12) is ever sent over the whole page");
    s.expect(sent > 1000, "the whole page sends something (" + num(static_cast<double>(sent)) + " frames)");
    s.expect(!page.is_playing_all() && page.current_item() == static_cast<std::int32_t>(stdemo::rumble_items().size()) - 1,
             "play all ends on the last item");
    // Total steps = sum of lengths + a gap between items.
    std::int32_t want = 0;
    for (const RumbleItem& it : stdemo::rumble_items()) {
        want += it.length;
    }
    want += stdemo::rumble_gap_steps * (static_cast<std::int32_t>(stdemo::rumble_items().size()) - 1);
    s.expect(frames + 1 == want, "play all runs " + num(static_cast<double>(want)) + " steps, ran " + num(static_cast<double>(frames + 1)));
}

void test_floor_rung_and_cycle(Suite& s) {
    // The 0.10 rung is silent at the default floor, sent once the floor is cycled to 0.08.
    RumblePage page;
    open_at(page, 0);
    std::vector<float> lows = play_steps(page, RumbleMotor::Low, 130);
    s.expect(count_nonzero(lows) == 0, "0.10 rung: silent at floor 0.12");
    s.expect(page.current_floor() == 0.12f, "default floor 0.12");
    page.update(0.0f, key_floor());
    s.expect(page.current_floor() == 0.08f, "floor key: 0.12 -> 0.08");
    lows = play_steps(page, RumbleMotor::Low, 130);
    s.expect(count_nonzero(lows) == 120 && lows[0] == 0.1f, "0.10 rung: 120 steps at 0.10 with floor 0.08");
    page.update(0.0f, key_floor());
    s.expect(page.current_floor() == 0.05f, "floor key: 0.08 -> 0.05");
    page.update(0.0f, key_floor());
    s.expect(page.current_floor() == 0.12f, "floor key: 0.05 -> 0.12 (wraps)");
    // At the floor exactly: the iron hitch's L 0.12 is sent at floor 0.12.
    open_at(page, find_item("Sweep on iron (ring + hitch)"));
    lows = play_steps(page, RumbleMotor::Low, 10);
    s.expect(count_nonzero(lows) == 8 && lows[0] == 0.12f, "L 0.12 hold 8 is sent at floor 0.12 (not below it)");
    // Socket pressure: the first 0.10 pulse is cut, the 0.15 ... 0.30 ones are sent.
    open_at(page, find_item("Socket pressure (a pulse every 0.5 s, 0.10 -> 0.30)"));
    lows = play_steps(page, RumbleMotor::Low, 300);
    s.expect(lows[0] == 0.0f && lows[60] == 0.15f && lows[240] == 0.30f, "socket pressure: 0.10 cut, 0.15 and 0.30 sent");
}

void test_ladder_on_the_page(Suite& s) {
    RumblePage page;
    open_at(page, 3);   // low 0.40
    std::vector<float> lows = play_steps(page, RumbleMotor::Low, 130);
    s.expect(count_nonzero(lows) == 120 && lows[0] == 0.4f && lows[119] == 0.4f && lows[120] == 0.0f,
             "low 0.40 rung: 120 frames at exactly 0.40, then 0");
    open_at(page, 3);
    std::vector<float> highs = play_steps(page, RumbleMotor::High, 130);
    s.expect(count_nonzero(highs) == 0, "low rung: the high motor sends nothing");
    open_at(page, 9 + 8);   // high 0.90
    highs = play_steps(page, RumbleMotor::High, 130);
    s.expect(count_nonzero(highs) == 120 && highs[5] == 0.9f, "high 0.90 rung: 120 frames at 0.90");
}

void test_pulses_never_lost(Suite& s) {
    // The 33 ms high pulse (4 steps), three times: 4 frames each at 120 fps, 2 at 60 fps, never lost at 30 fps.
    const std::int32_t at = find_item("High motor pulse 33 ms (4 steps = 33.3 ms), 3 times");
    const float rates[3] = {120.0f, 60.0f, 30.0f};
    const std::int32_t want_frames[3] = {12, 6, 3};
    for (std::int32_t r = 0; r < 3; ++r) {
        RumblePage page;
        open_at(page, at);
        const float dt = 1.0f / rates[r];
        RumbleOutput o = page.update(dt, key_play());
        std::int32_t on = (o.high > 0.0f) ? 1 : 0;
        for (std::int32_t i = 0; i < 200; ++i) {
            o = page.update(dt, no_keys);
            on += (o.high > 0.0f) ? 1 : 0;
        }
        s.expect(on == want_frames[r], "33 ms pulses at " + num(static_cast<double>(rates[r])) + " fps: " +
                                           num(static_cast<double>(want_frames[r])) + " frames on, got " +
                                           num(static_cast<double>(on)));
    }
}

// Above 120 fps a frame can run no step: while an item plays the level of the step about to run is sent, never
// a 0 / 0 that would stop and restart the motors mid-pattern (the owner's PC ran at 122 fps, MaxFPS 0).
void test_no_gaps_above_120_fps(Suite& s) {
    const float rates[3] = {122.0f, 144.0f, 240.0f};
    for (std::int32_t r = 0; r < 3; ++r) {
        RumblePage page;
        open_at(page, 4);   // low 0.50, one second
        const float dt = 1.0f / rates[r];
        RumbleOutput o = page.update(dt, key_play());
        std::int32_t zero = 0;
        std::int32_t frames = 0;
        while (page.is_playing() && frames < 1000) {
            if (o.low == 0.0f) ++zero;
            o = page.update(dt, no_keys);
            ++frames;
        }
        s.expect(zero == 0, "a 0.50 rung at " + num(static_cast<double>(rates[r])) + " fps: no 0 / 0 frame while it plays (" +
                                num(static_cast<double>(zero)) + " of " + num(static_cast<double>(frames)) + ")");
        o = page.update(dt, no_keys);
        o = page.update(dt, no_keys);
        s.expect(o.low == 0.0f && !page.is_playing(), "and 0 once it ended");
    }
}

// What the pad really receives: whole frames. The page measures each delivered pulse.
void test_pulse_delivered(Suite& s) {
    const std::int32_t at = find_item("Low motor pulse 45 ms (5 steps = 41.7 ms), 3 times");
    RumblePage page;
    open_at(page, at);
    const float dt = 1.0f / 60.0f;
    page.update(dt, key_play());
    bool ended = false;
    for (std::int32_t i = 0; i < 40 && !ended; ++i) {
        page.update(dt, no_keys);
        ended = page.pulse_ended(RumbleMotor::Low);
    }
    const stdemo::RumbleDelivered& d = page.last_delivered(RumbleMotor::Low);
    s.expect(ended && d.frames == 3, "at 60 fps the 5-step (41.7 ms) pulse is sent for 3 frames (" + num(static_cast<double>(d.frames)) + ")");
    s.expect(d.us >= 49990 && d.us <= 50010, "which is 50 ms delivered (" + num(static_cast<double>(d.us)) + " us)");
    std::vector<std::string> lines;
    page.text_lines(lines);
    bool shown = false;
    for (const std::string& l : lines) shown = shown || l == "Son darbe kola giden: ağır 50,0 ms (3 kare) · ince -";
    s.expect(shown, "the page shows what was delivered, Turkish first");
}

// The names of later phases' patterns are not on the page (their gates ask for verbs found without
// instructions and for the figure described in the owner's own words); the log keeps them.
// The director's decision 3 (2026-11-27): no teaching text before a gate. The page shows every
// ACTION 6.1 pattern as a number with its motor levels and duration, and its shape as numbers only;
// the names (later phases' verbs, the body's own) go to the log only.
void test_later_phase_names_hidden(Suite& s) {
    const std::int32_t copy = find_item("Sweep -> the pole takes, deliberate copy (weight then click)");
    const std::int32_t lifted = find_item("Karalti lifted (unveil)");
    const std::int32_t landing = find_item("Landing at 9.5 m/s (hardest)");
    const std::int32_t roll = find_item("Roll");
    s.expect(copy >= 0 && lifted >= 0 && landing >= 0 && roll >= 0, "the rows exist");
    s.expect(stdemo::rumble_item_label_tr(copy) .find("Desen " + num(static_cast<double>(copy + 1)) + " · ") == 0,
             "a pattern is a number on the page: " + stdemo::rumble_item_label_tr(copy));
    s.expect(stdemo::rumble_item_label_tr(roll).find("Yuvarlan") == std::string::npos &&
                 stdemo::rumble_item_label_en(roll).find("Roll") == std::string::npos,
             "the body's own rows are numbers too (the roll is never named): " + stdemo::rumble_item_label_tr(roll));
    s.expect(stdemo::rumble_item_label_tr(landing).find("ağır en çok") != std::string::npos &&
                 stdemo::rumble_item_label_tr(landing).find(" s") != std::string::npos,
             "with its motor levels and its length: " + stdemo::rumble_item_label_tr(landing));
    std::int32_t hidden = 0;
    std::int32_t named = 0;
    const char* const words[] = {"Karalt", "kopya", "Sırık", "Savuruş", "Yuvarlan", "İniş", "Zıpla", "Çakma", "Yuva", "Çan",
                                 "Karalti", "copy", "pole", "Sweep", "Roll", "Landing", "Jump", "Plant", "Socket", "Bell",
                                 "give", "lean", "press", "person", "tick"};
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(stdemo::rumble_items().size()); ++i) {
        const RumbleItem& it = stdemo::rumble_items()[static_cast<std::size_t>(i)];
        if (stdemo::rumble_item_named_on_page(it)) {
            ++named;
            s.expect(it.kind == RumbleItemKind::Level || it.kind == RumbleItemKind::Pulse, "only the ladder and the pulses are named");
            continue;
        }
        ++hidden;
        RumblePage page;
        open_at(page, i);
        std::vector<std::string> lines;
        page.text_lines(lines);
        for (const std::string& l : lines) {
            for (const char* w : words) {
                s.expect(l.find(w) == std::string::npos, "no verb on the page (item " + num(static_cast<double>(i + 1)) + "): " + l);
            }
        }
    }
    s.expect(hidden == 38 && named == 26, "38 pattern rows are numbers, 26 ladder / pulse rows are named (" + num(static_cast<double>(hidden)) +
                                              ", " + num(static_cast<double>(named)) + ")");
    RumblePage page;
    open_at(page, copy);
    page.update(step, key_play());
    s.expect(page.playing_name().find("deliberate copy") != std::string::npos && page.playing_name().find("weight then click") != std::string::npos,
             "the log still names it: " + page.playing_name());
}

void test_keys(Suite& s) {
    RumblePage page;
    s.expect(!page.is_open(), "the page starts closed");
    RumbleOutput o = page.update(step, key_play());
    s.expect(!page.is_playing() && o.low == 0.0f && o.high == 0.0f, "closed: play does nothing, motors 0");
    page.update(step, key_toggle());
    s.expect(page.is_open() && page.current_item() == 0, "toggle opens on item 0");
    page.update(step, key_prev());
    const std::int32_t count = static_cast<std::int32_t>(stdemo::rumble_items().size());
    s.expect(page.current_item() == count - 1, "prev from the first item wraps to the last");
    page.update(step, key_next());
    s.expect(page.current_item() == 0, "next from the last item wraps to the first");
    page.update(step, key_next());
    page.update(step, key_next());   // low 0.30
    o = page.update(step, key_play());
    s.expect(page.is_playing() && o.low == 0.3f, "play starts the item at once (low 0.30)");
    o = page.update(step, key_play());
    s.expect(!page.is_playing() && o.low == 0.0f, "play again stops at once");
    page.update(step, key_play());
    o = page.update(step, key_next());
    s.expect(!page.is_playing() && o.low == 0.0f && page.current_item() == 3, "choosing another item stops the motors");
    page.update(step, key_play());
    o = page.update(step, key_toggle());
    s.expect(!page.is_open() && !page.is_playing() && o.low == 0.0f && o.high == 0.0f, "closing the page stops the motors at once");
    page.update(step, key_toggle());
    s.expect(page.current_item() == 3 && !page.is_playing(), "reopening keeps the item and plays nothing");
    page.update(step, key_all());
    s.expect(page.is_playing_all(), "play all starts");
    page.update(step, key_all());
    s.expect(!page.is_playing_all() && !page.is_playing(), "play all again stops");
}

void test_text_and_names(Suite& s) {
    RumblePage page;
    std::vector<std::string> lines;
    page.text_lines(lines);
    s.expect(lines.size() == 2 && lines[0].find("Titreşim") == 0 && lines[1].find("Rumble") == 0,
             "closed: one Turkish line and its English line");
    page.update(step, key_toggle());
    page.text_lines(lines);
    s.expect(lines.size() == 14, "open: seven Turkish / English pairs, got " + num(static_cast<double>(lines.size())));
    s.expect(lines.size() >= 2 && lines[0] == "Titreşim deneme sayfası (his laboratuvarı, aşama 0)" &&
                 lines[1] == "Rumble test page (feel lab, phase 0)",
             "the title, Turkish first");
    s.expect(lines.size() >= 4 && lines[2] == "1/64 · Ağır motor tek başına 0,10" &&
                 lines[3] == "1/64 · Low motor (heavy) alone at 0.10",
             "the item line names the item: " + (lines.size() >= 3 ? lines[2] : std::string()));
    s.expect(page.playing_name().empty(), "nothing playing: no name");
    page.update(step, key_next());
    page.update(step, key_play());
    s.expect(page.playing_name() == "item 2: Ağır motor tek başına 0,20 / Low motor (heavy) alone at 0.20 [L 0.20 hold 120]",
             "the name of what plays (for the log): " + page.playing_name());
    page.text_lines(lines);
    s.expect(lines.size() >= 8 && lines[6].find("Çalıyor") == 0 && lines[7].find("Playing") == 0 &&
                 lines[7].find("heavy (low) 0.20") != std::string::npos && lines[6].find("ağır 0,20") != std::string::npos,
             "playing line with the levels: " + (lines.size() >= 8 ? lines[7] : std::string()));
    s.expect(lines.size() >= 10 && lines[8] == "Taban 0,12: altındaki değerler gönderilmez", "the floor line");
}

// The same frame times and the same keys give the same levels bit for bit.
std::vector<float> scripted_run(std::uint32_t seed) {
    RumblePage page;
    std::vector<float> trace;
    std::uint32_t x = seed;
    page.update(0.0f, key_toggle());
    for (std::int32_t f = 0; f < 6000; ++f) {
        x = x * 1664525u + 1013904223u;
        const float dt = (1.0f / 240.0f) + static_cast<float>(x >> 24) * (1.0f / 8192.0f);   // 4 ... 35 ms
        RumblePageKeys k;
        if (f % 700 == 5) {
            k.play_all = true;
        }
        if (f % 1300 == 900) {
            k.floor = true;
        }
        if (f % 2100 == 2000) {
            k.next = true;
        }
        const RumbleOutput o = page.update(dt, k);
        trace.push_back(o.low);
        trace.push_back(o.high);
        trace.push_back(static_cast<float>(o.steps));
        trace.push_back(static_cast<float>(o.item));
    }
    return trace;
}

void test_determinism(Suite& s) {
    const std::vector<float> a = scripted_run(7u);
    const std::vector<float> b = scripted_run(7u);
    s.expect(a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) == 0,
             "the same dt sequence and keys give byte-equal levels");
    // Steps are exact: 120 frames of 1/120 s run 120 steps; 60 frames of 1/60 s run 120 steps.
    RumblePage p1;
    p1.update(0.0f, key_toggle());
    std::int32_t steps120 = 0;
    for (std::int32_t i = 0; i < 120; ++i) {
        steps120 += p1.update(1.0f / 120.0f, no_keys).steps;
    }
    RumblePage p2;
    p2.update(0.0f, key_toggle());
    std::int32_t steps60 = 0;
    for (std::int32_t i = 0; i < 60; ++i) {
        steps60 += p2.update(1.0f / 60.0f, no_keys).steps;
    }
    s.expect(steps120 == 120 && steps60 == 120, "one second is 120 steps at 120 and at 60 fps (" +
                                                    num(static_cast<double>(steps120)) + ", " +
                                                    num(static_cast<double>(steps60)) + ")");
    // An item ends on the same step whatever the frame rate.
    RumblePage q1;
    open_at(q1, find_item("Bell"));
    q1.update(1.0f / 120.0f, key_play());
    std::int32_t f120 = 1;
    while (q1.is_playing() && f120 < 1000) {
        q1.update(1.0f / 120.0f, no_keys);
        ++f120;
    }
    RumblePage q2;
    open_at(q2, find_item("Bell"));
    q2.update(1.0f / 60.0f, key_play());
    std::int32_t f60 = 1;
    while (q2.is_playing() && f60 < 1000) {
        q2.update(1.0f / 60.0f, no_keys);
        ++f60;
    }
    s.expect(f120 == 54 && f60 == 27, "the bell (54 steps) ends after 54 frames at 120 fps and 27 at 60 fps (" +
                                          num(static_cast<double>(f120)) + ", " + num(static_cast<double>(f60)) + ")");
    // A long hitch is cut to 240 steps, never caught up.
    RumblePage h;
    h.update(0.0f, key_toggle());
    s.expect(h.update(10.0f, no_keys).steps == stdemo::rumble_max_steps_per_update, "a 10 s frame runs 240 steps");
    s.expect(h.update(step, no_keys).steps == 1, "and the next frame runs one step");
}

struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace

int main(int argc, char** argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    const Test tests[] = {
        {"items_ladder", test_items_ladder},
        {"items_pulses", test_items_pulses},
        {"items_action_6_1_table", test_items_action_table},
        {"item_shapes_action_6_1", test_item_shapes},
        {"floor_never_below", test_floor_never_below},
        {"floor_rung_and_cycle", test_floor_rung_and_cycle},
        {"ladder_on_the_page", test_ladder_on_the_page},
        {"pulses_never_lost", test_pulses_never_lost},
        {"no_gaps_above_120_fps", test_no_gaps_above_120_fps},
        {"pulse_delivered", test_pulse_delivered},
        {"later_phase_names_hidden", test_later_phase_names_hidden},
        {"keys", test_keys},
        {"text_and_names", test_text_and_names},
        {"determinism_1_120", test_determinism},
    };
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::int32_t run = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string(t.name).find(filter) == std::string::npos) {
            continue;
        }
        Suite s;
        s.test = t.name;
        t.fn(s);
        checks += s.checks;
        fails += s.fails;
        ++run;
        out(std::string(s.fails == 0 ? "  ok   " : "  FAIL ") + t.name + " (" + num(static_cast<double>(s.checks)) + " checks)\n");
    }
    out("rumble page: " + num(static_cast<double>(run)) + " tests, " + num(static_cast<double>(checks)) + " checks, " +
        num(static_cast<double>(fails)) + " failed\n");
    return fails == 0 ? 0 : 1;
}
