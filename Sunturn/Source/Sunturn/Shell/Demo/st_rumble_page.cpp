// st_rumble_page.cpp - the rumble test page of feel lab phase 0. See st_rumble_page.h.
// The Turkish text is UTF-8 written as \x escapes (the shell tree is pure ASCII; uht_lint "ascii").
// Every pattern cites its row of docs/design/ACTION.md section 6.1 ("L" = low motor, "H" = high motor,
// "strength, hold steps, release steps", steps of 1/120 s).
#include "st_rumble_page.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace stdemo {

// Helpers live in a named namespace (not an anonymous one): Unreal may compile this file in one
// unity blob with the other Shell/Demo files, whose helpers would clash.
namespace rumble_detail {

constexpr std::array<float, rumble_floor_count> floors = {0.12f, 0.08f, 0.05f};
constexpr std::int32_t silent_length = 60;      // a silent row is shown for half a second
constexpr std::int32_t level_length = 120;      // a level rung plays one second
constexpr std::int32_t pulse_every = 60;        // pulses: three, half a second apart
constexpr float pulse_level = 0.5f;

RumbleSegment seg(RumbleMotor motor, std::int32_t start, float peak, std::int32_t hold, std::int32_t release,
                  std::int32_t attack, float from) {
    RumbleSegment s;
    s.motor = motor;
    s.start = start;
    s.from = from;
    s.peak = peak;
    s.attack = attack;
    s.hold = hold;
    s.release = release;
    return s;
}

RumbleSegment low(std::int32_t start, float peak, std::int32_t hold, std::int32_t release = 0) {
    return seg(RumbleMotor::Low, start, peak, hold, release, 0, 0.0f);
}

RumbleSegment high(std::int32_t start, float peak, std::int32_t hold, std::int32_t release = 0) {
    return seg(RumbleMotor::High, start, peak, hold, release, 0, 0.0f);
}

// A swell: from 0 (or `from`) up to `peak` over `attack` steps, then hold, then release.
RumbleSegment swell(RumbleMotor motor, std::int32_t start, float peak, std::int32_t attack, std::int32_t hold,
                    std::int32_t release) {
    return seg(motor, start, peak, hold, release, attack, 0.0f);
}

void add(RumbleItem& item, const RumbleSegment& s) {
    if (item.segment_count >= rumble_max_segments) {
        return;
    }
    item.segments[static_cast<std::size_t>(item.segment_count)] = s;
    ++item.segment_count;
    const std::int32_t end = s.start + s.attack + s.hold + s.release;
    if (end > item.length) {
        item.length = end;
    }
}

RumbleItem make(RumbleItemKind kind, const char* name_tr, const char* name_en, const char* shape,
                RumblePhase phase = RumblePhase::A) {
    RumbleItem item;
    item.kind = kind;
    item.phase = phase;
    item.name_tr = name_tr;
    item.name_en = name_en;
    item.shape = shape;
    if (kind == RumbleItemKind::Silent) {
        item.length = silent_length;
    }
    return item;
}

// "0.40" for a value in [0, 100): two decimals by integer arithmetic (no locale, no printf).
// comma: the Turkish decimal comma ("0,40").
std::string fixed2(float v, bool comma = false) {
    if (!(v > 0.0f)) {
        v = 0.0f;
    }
    if (v > 99.99f) {
        v = 99.99f;
    }
    const std::int32_t hundredths = static_cast<std::int32_t>(v * 100.0f + 0.5f);
    std::string s;
    const std::int32_t whole = hundredths / 100;
    const std::int32_t frac = hundredths % 100;
    if (whole >= 10) {
        s += static_cast<char>('0' + static_cast<char>(whole / 10));
    }
    s += static_cast<char>('0' + static_cast<char>(whole % 10));
    s += comma ? ',' : '.';
    s += static_cast<char>('0' + static_cast<char>(frac / 10));
    s += static_cast<char>('0' + static_cast<char>(frac % 10));
    return s;
}

std::string int_text(std::int32_t v);

// "50,0 ms (3 kare)" / "50.0 ms (3 frames)"; "-" before the first pulse.
std::string ms_text(const RumbleDelivered& d, bool tr) {
    if (d.frames <= 0) {
        return "-";
    }
    const std::int64_t tenths = (d.us + 50) / 100;
    std::string s;
    std::int64_t whole = tenths / 10;
    std::string digits;
    do {
        digits.insert(digits.begin(), static_cast<char>('0' + static_cast<char>(whole % 10)));
        whole /= 10;
    } while (whole != 0);
    s = digits + (tr ? "," : ".") + static_cast<char>('0' + static_cast<char>(tenths % 10)) + " ms (" + int_text(d.frames) +
        (tr ? " kare)" : (d.frames == 1 ? " frame)" : " frames)"));
    return s;
}

std::string int_text(std::int32_t v) {
    if (v < 0) {
        return "-" + int_text(-v);
    }
    std::string s;
    do {
        s.insert(s.begin(), static_cast<char>('0' + static_cast<char>(v % 10)));
        v /= 10;
    } while (v != 0);
    return s;
}

// The ladder: each motor alone at 0.10 ... 0.90 (brief phase 0, point 2).
void add_levels(std::vector<RumbleItem>& items, RumbleMotor motor) {
    for (std::int32_t k = 1; k <= 9; ++k) {
        const float level = static_cast<float>(k) / 10.0f;
        const std::string value = fixed2(level);
        const bool is_low = motor == RumbleMotor::Low;
        RumbleItem item;
        item.kind = RumbleItemKind::Level;
        // "Agir motor" / "Ince motor": the words of the owner's question ("agir olani ve ince olani").
        item.name_tr = std::string(is_low ? "A\xc4\x9f\xc4\xb1r motor tek ba\xc5\x9f\xc4\xb1na " : "\xc4\xb0nce motor tek ba\xc5\x9f\xc4\xb1na ") + fixed2(level, true);
        item.name_en = std::string(is_low ? "Low motor (heavy) alone at " : "High motor (thin) alone at ") + value;
        item.shape = std::string(is_low ? "L " : "H ") + value + " hold 120";
        add(item, is_low ? low(0, level, level_length) : high(0, level, level_length));
        items.push_back(item);
    }
}

// Pulses of 33 / 45 / 67 / 90 ms: 4 / 5 / 8 / 11 steps (33.3 / 41.7 / 66.7 / 91.7 ms).
void add_pulses(std::vector<RumbleItem>& items, RumbleMotor motor) {
    const std::array<std::int32_t, 4> steps = {4, 5, 8, 11};
    const std::array<const char*, 4> asked = {"33", "45", "67", "90"};
    const std::array<const char*, 4> real = {"33.3", "41.7", "66.7", "91.7"};
    const std::array<const char*, 4> real_tr = {"33,3", "41,7", "66,7", "91,7"};
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const bool is_low = motor == RumbleMotor::Low;
        RumbleItem item;
        item.kind = RumbleItemKind::Pulse;
        item.name_tr = std::string(is_low ? "A\xc4\x9f\xc4\xb1r motor darbesi " : "\xc4\xb0nce motor darbesi ") + asked[i] + " ms (" +
                       int_text(steps[i]) + " ad\xc4\xb1m = " + real_tr[i] + " ms), 3 kez";
        item.name_en = std::string(is_low ? "Low motor pulse " : "High motor pulse ") + asked[i] + " ms (" +
                       int_text(steps[i]) + " steps = " + real[i] + " ms), 3 times";
        item.shape = std::string(is_low ? "L " : "H ") + fixed2(pulse_level) + " hold " + int_text(steps[i]) +
                     ", three times, every " + int_text(pulse_every) + " steps";
        for (std::int32_t n = 0; n < 3; ++n) {
            add(item, is_low ? low(n * pulse_every, pulse_level, steps[i]) : high(n * pulse_every, pulse_level, steps[i]));
        }
        items.push_back(item);
    }
}

// ACTION 6.1 "Landing (by fall speed)": L = 0.15 + 0.55k, hold 8 + 8k, release 6; H 0.20 hold 4 from
// 7.2 m/s; k = clamp((v - 6) / 3.5, 0, 1); nothing below 4 m/s.
void add_landing(std::vector<RumbleItem>& items, float speed, const char* name_tr, const char* name_en) {
    if (speed < 4.0f) {
        items.push_back(make(RumbleItemKind::Silent, name_tr, name_en, "nothing below 4 m/s"));
        return;
    }
    float k = (speed - 6.0f) / 3.5f;
    k = k < 0.0f ? 0.0f : (k > 1.0f ? 1.0f : k);
    const float level = 0.15f + 0.55f * k;
    const std::int32_t hold = static_cast<std::int32_t>(8.0f + 8.0f * k + 0.5f);
    RumbleItem item = make(RumbleItemKind::Pattern, name_tr, name_en, "", RumblePhase::A);
    item.shape = "L = 0.15 + 0.55k = " + fixed2(level) + ", hold 8 + 8k = " + int_text(hold) + ", release 6" +
                 (speed >= 7.2f ? std::string("; H 0.20 hold 4 (from 7.2 m/s)") : std::string()) + "; k = " +
                 fixed2(k);
    add(item, low(0, level, hold, 6));
    if (speed >= 7.2f) {
        add(item, high(0, 0.20f, 4));
    }
    items.push_back(item);
}

std::vector<RumbleItem> build_items() {
    std::vector<RumbleItem> items;
    add_levels(items, RumbleMotor::Low);
    add_levels(items, RumbleMotor::High);
    add_pulses(items, RumbleMotor::Low);
    add_pulses(items, RumbleMotor::High);

    // ---- ACTION 6.1, in the order of its table ----
    items.push_back(make(RumbleItemKind::Silent, "Ayak sesleri, ko\xc5\x9fu, bo\xc5\x9f" "a savuru\xc5\x9f, z\xc4\xb1plama kalk\xc4\xb1\xc5\x9f\xc4\xb1: titre\xc5\x9fim yok",
                         "Footsteps, running, whiffs, jump take-off: none", "none"));
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Z\xc4\xb1plama kalk\xc4\xb1\xc5\x9f\xc4\xb1 (laboratuvar varyant\xc4\xb1)",
                             "Jump take-off (lab variant)", "H 0.15 hold 4");
        add(it, high(0, 0.15f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Kapak (ba\xc5\x9fl\xc4\xb1k fiskesi)", "Cap (hood flick)", "H 0.15 hold 4", RumblePhase::B);
        add(it, high(0, 0.15f, 4));
        items.push_back(it);
    }
    add_landing(items, 3.5f, "\xc4\xb0ni\xc5\x9f 3.5 m/s: titre\xc5\x9fim yok (4 m/s alt\xc4\xb1)", "Landing at 3.5 m/s: nothing (below 4 m/s)");
    add_landing(items, 5.0f, "\xc4\xb0ni\xc5\x9f 5.0 m/s (hafif)", "Landing at 5.0 m/s (light)");
    add_landing(items, 7.2f, "\xc4\xb0ni\xc5\x9f 7.2 m/s (sert)", "Landing at 7.2 m/s (hard)");
    add_landing(items, 9.5f, "\xc4\xb0ni\xc5\x9f 9.5 m/s (en sert)", "Landing at 9.5 m/s (hardest)");
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Yuvarlanma", "Roll", "L 0.20 hold 10 release 10");
        add(it, low(0, 0.20f, 10, 10));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Savuru\xc5\x9f \xe2\x86\x92 alev verir", "Sweep -> the flame gives",
                             "H 0.30 hold 4 -> L swell 0 -> 0.18 over 24, release 36", RumblePhase::B);
        add(it, high(0, 0.30f, 4));
        add(it, swell(RumbleMotor::Low, 4, 0.18f, 24, 0, 36));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Savuru\xc5\x9f \xe2\x86\x92 s\xc4\xb1r\xc4\xb1k al\xc4\xb1r, bilerek kopya (\xc3\xb6nce a\xc4\x9f\xc4\xb1rl\xc4\xb1k, sonra t\xc4\xb1k)",
                             "Sweep -> the pole takes, deliberate copy (weight then click)",
                             "L 0.22 hold 8 -> H 0.25 hold 4", RumblePhase::C);
        add(it, low(0, 0.22f, 8));
        add(it, high(8, 0.25f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Savuru\xc5\x9f \xe2\x86\x92 yanan s\xc4\xb1r\xc4\xb1k daha gen\xc3\xa7 bir fenerden al\xc4\xb1r",
                             "Sweep -> a lit pole takes from a younger lamp",
                             "H 0.25 hold 4 -> L swell 0 -> 0.15 over 24 (release 36 as in the give shape: assumed)", RumblePhase::C);
        add(it, high(0, 0.25f, 4));
        add(it, swell(RumbleMotor::Low, 4, 0.15f, 24, 0, 36));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Kuru t\xc4\xb1k", "Dry tock", "H 0.18 hold 4", RumblePhase::B);
        add(it, high(0, 0.18f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Reddedildi ('hay\xc4\xb1r' \xc5\x9f" "ekli)", "Refused (the 'no' shape)",
                             "H 0.45 hold 4, gap 4, H 0.20 hold 4", RumblePhase::B);
        add(it, high(0, 0.45f, 4));
        add(it, high(8, 0.20f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Demire savuru\xc5\x9f (\xc3\xa7\xc4\xb1nlama + tak\xc4\xb1lma)", "Sweep on iron (ring + hitch)",
                             "H 0.20 hold 4 + L 0.12 hold 8", RumblePhase::B);
        add(it, high(0, 0.20f, 4));
        add(it, low(0, 0.12f, 8));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "\xc3\x87" "akma, s\xc4\xb1radan", "Plant, ordinary",
                             "H 0.28 hold 4 + L 0.30 hold 8 release 4", RumblePhase::B);
        add(it, high(0, 0.28f, 4));
        add(it, low(0, 0.30f, 8, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "\xc3\x87" "akma, kusursuz", "Plant, perfect",
                             "H 0.40 hold 5 + L 0.38 hold 10 release 6", RumblePhase::B);
        add(it, high(0, 0.40f, 5));
        add(it, low(0, 0.38f, 10, 6));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "S\xc4\xb1r\xc4\xb1kla atlama: \xc3\xa7" "akma", "Vault plant", "L 0.25 hold 8", RumblePhase::C);
        add(it, low(0, 0.25f, 8));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "S\xc4\xb1r\xc4\xb1kla atlama: dikey t\xc4\xb1k", "Vault: vertical tick", "H 0.15 hold 4", RumblePhase::C);
        add(it, high(0, 0.15f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "S\xc4\xb1r\xc4\xb1kla atlama: kusursuz b\xc4\xb1rak\xc4\xb1\xc5\x9f", "Vault: perfect release",
                             "+ H 0.30 hold 4", RumblePhase::C);
        add(it, high(0, 0.30f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "\xc3\x87" "an", "Bell", "L 0.25 attack 4 hold 10 release 40 + H 0.20 hold 4", RumblePhase::B);
        add(it, swell(RumbleMotor::Low, 0, 0.25f, 4, 10, 40));
        add(it, high(0, 0.20f, 4));
        items.push_back(it);
    }
    {
        // Link bonus: + 0.02 H and + 0.016 L per link from link 2; cap + 0.10 / + 0.08. At link 6 both are
        // at their cap, shown on the perfect plant.
        RumbleItem it = make(RumbleItemKind::Pattern, "Ba\xc4\x9f bonusu: kusursuz \xc3\xa7" "akma, 6. halka (tavanda: +0.10 H, +0.08 L)",
                             "Link bonus: plant, perfect, at link 6 (at the cap: +0.10 H, +0.08 L)",
                             "H 0.40 + 0.10 hold 5 + L 0.38 + 0.08 hold 10 release 6", RumblePhase::C);
        add(it, high(0, 0.50f, 5));
        add(it, low(0, 0.46f, 10, 6));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Karalt\xc4\xb1, yanl\xc4\xb1\xc5\x9f saat (so\xc4\x9fuk cevap)",
                             "Karalti, wrong hour (the cold answer)", "H 0.16 hold 6", RumblePhase::D);
        add(it, high(0, 0.16f, 6));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Karalt\xc4\xb1 kald\xc4\xb1r\xc4\xb1ld\xc4\xb1 (\xc3\xb6rt\xc3\xbc a\xc3\xa7\xc4\xb1l\xc4\xb1r)", "Karalti lifted (unveil)",
                             "L swell 0 -> 0.22 over 30, release 30; no H", RumblePhase::D);
        add(it, swell(RumbleMotor::Low, 0, 0.22f, 30, 0, 30));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Karalt\xc4\xb1 uzan\xc4\xb1r (\xc3\xb6nceden haber)", "Karalti reaches (telegraph)",
                             "H 0.14 hold 4 at the lean", RumblePhase::D);
        add(it, high(0, 0.14f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Karalt\xc4\xb1 ate\xc5\x9fine kapan\xc4\xb1r", "Karalti closes on her fire",
                             "L 0.45 hold 10 release 10, no H", RumblePhase::D);
        add(it, low(0, 0.45f, 10, 10));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Karalt\xc4\xb1 sakinle\xc5\x9fti (\xc3\xb6rnek; asla zafer de\xc4\x9fil)",
                             "Karalti calmed (an example; never a victory)",
                             "authored per person, no stronger than L 0.30, a swell: example L swell 0 -> 0.30 over 60, release 60", RumblePhase::D);
        add(it, swell(RumbleMotor::Low, 0, 0.30f, 60, 0, 60));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Yuva: \xc3\xa7" "akma", "Socket plant", "L 0.30 hold 8", RumblePhase::C);
        add(it, low(0, 0.30f, 8));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Yuva: ba\xc5\x9fl\xc4\xb1k a\xc3\xa7\xc4\xb1l\xc4\xb1r", "Socket: hood open", "H 0.15 hold 4", RumblePhase::C);
        add(it, high(0, 0.15f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Yuva bas\xc4\xb1nc\xc4\xb1 (yar\xc4\xb1m saniyede bir nab\xc4\xb1z, 0.10 \xe2\x86\x92 0.30)",
                             "Socket pressure (a pulse every 0.5 s, 0.10 -> 0.30)",
                             "a pulse every 0.5 s: L 0.10 rising to 0.30 by the press time, hold 8, release 6 (five pulses)", RumblePhase::C);
        const std::array<float, 5> levels = {0.10f, 0.15f, 0.20f, 0.25f, 0.30f};
        for (std::size_t n = 0; n < levels.size(); ++n) {
            add(it, low(static_cast<std::int32_t>(n) * 60, levels[n], 8, 6));
        }
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Kusursuz tutu\xc5\x9f t\xc4\xb1k\xc4\xb1", "Perfect hold click", "H 0.35 hold 4", RumblePhase::C);
        add(it, high(0, 0.35f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Yuva b\xc4\xb1rak\xc4\xb1\xc5\x9f\xc4\xb1 (s\xc4\xb1radan)", "Socket release (ordinary)",
                             "L 0.45 hold 10 release 10 + H 0.30 hold 4", RumblePhase::C);
        add(it, low(0, 0.45f, 10, 10));
        add(it, high(0, 0.30f, 4));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "B\xc3\xb6l\xc3\xbcm\xc3\xbcn aksiyon doru\xc4\x9fu", "The chapter's action peak",
                             "L 0.75 attack 1 hold 14 release 12 + H 0.55 hold 6", RumblePhase::Game);
        add(it, swell(RumbleMotor::Low, 0, 0.75f, 1, 14, 12));
        add(it, high(0, 0.55f, 6));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Nefes veri\xc5\x9fi (3 halka ya da daha \xc3\xa7ok)",
                             "Breath exhale (3 links or more)", "L 0.25 hold 8 release 24", RumblePhase::C);
        add(it, low(0, 0.25f, 8, 24));
        items.push_back(it);
    }
    items.push_back(make(RumbleItemKind::Silent, "Birine \xc3\xa7" "arpmak: titre\xc5\x9fim yok", "Bumping a person: nothing", "nothing", RumblePhase::Game));
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Kavu\xc5\x9fma (\xc3\xb6rnek)", "A reunion (an example)",
                             "authored per person, below L 0.75: example L swell 0 -> 0.50 over 60, hold 30, release 90", RumblePhase::Game);
        add(it, swell(RumbleMotor::Low, 0, 0.50f, 60, 30, 90));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "Sakl\xc4\xb1 doruk (oyunda bir kez)", "The reserved peak (once in the game)",
                             "L 0.9 swell over 60, hold 30, release 90", RumblePhase::Game);
        add(it, swell(RumbleMotor::Low, 0, 0.90f, 60, 30, 90));
        items.push_back(it);
    }
    {
        RumbleItem it = make(RumbleItemKind::Pattern, "F: saatin t\xc4\xb1k\xc4\xb1rt\xc4\xb1s\xc4\xb1 (saniyede bir)", "F: the clock ticking (once a second)",
                             "H 0.15 hold 4 once a second (four ticks)", RumblePhase::Game);
        for (std::int32_t n = 0; n < 4; ++n) {
            add(it, high(n * 120, 0.15f, 4));
        }
        items.push_back(it);
    }
    items.push_back(make(RumbleItemKind::Silent, "F: dedenin feneri: hi\xc3\xa7" "bir \xc5\x9f" "ey", "F: grandfather's lantern: nothing at all",
                         "nothing at all", RumblePhase::Game));
    return items;
}

}  // namespace rumble_detail

const std::vector<RumbleItem>& rumble_items() {
    static const std::vector<RumbleItem> items = rumble_detail::build_items();
    return items;
}

float rumble_item_level(const RumbleItem& item, RumbleMotor motor, std::int32_t step) {
    float best = 0.0f;
    if (step < 0 || step >= item.length) {
        return best;
    }
    for (std::int32_t i = 0; i < item.segment_count; ++i) {
        const RumbleSegment& s = item.segments[static_cast<std::size_t>(i)];
        if (s.motor != motor) {
            continue;
        }
        const std::int32_t t = step - s.start;
        if (t < 0) {
            continue;
        }
        float v = 0.0f;
        if (t < s.attack) {
            v = s.from + (s.peak - s.from) * static_cast<float>(t + 1) / static_cast<float>(s.attack);
        } else if (t < s.attack + s.hold) {
            v = s.peak;
        } else if (t < s.attack + s.hold + s.release) {
            // Linear release that never repeats the peak and never reaches 0 inside the release.
            const std::int32_t r = t - s.attack - s.hold;
            v = s.peak * static_cast<float>(s.release - r) / static_cast<float>(s.release + 1);
        }
        if (v > best) {
            best = v;
        }
    }
    return best;
}

bool rumble_item_named_on_page(const RumbleItem& item) {
    // The director's decision 3 (2026-11-27): only the ladder and the pulses (motor, level, duration)
    // are named on the page; every ACTION 6.1 pattern, the body's included, is a number with its motor
    // levels and duration, so the page never tells the owner what a verb is or that it exists.
    return item.kind == RumbleItemKind::Level || item.kind == RumbleItemKind::Pulse;
}

namespace rumble_detail {

// The highest raw level of one motor over the item.
float item_peak(const RumbleItem& item, RumbleMotor motor) {
    float best = 0.0f;
    for (std::int32_t k = 0; k < item.length; ++k) {
        const float v = rumble_item_level(item, motor, k);
        if (v > best) {
            best = v;
        }
    }
    return best;
}

// "0,45 s" / "0.45 s" (hundredths of a second, rounded down from whole steps)
std::string seconds_text(std::int32_t steps, bool comma) {
    const std::int32_t hundredths = steps * 100 / 120;
    const std::int32_t frac = hundredths % 100;
    std::string s = int_text(hundredths / 100);
    s += comma ? "," : ".";
    s += static_cast<char>('0' + static_cast<char>(frac / 10));
    s += static_cast<char>('0' + static_cast<char>(frac % 10));
    s += " s";
    return s;
}

// The envelope as numbers only (the page's shape line; the ACTION 6.1 notation, which carries words
// such as "the give shape", goes to the log with the names): "agir 0,25 @0: 4 / 10 / 40 adim".
std::string segments_text(const RumbleItem& item, bool tr) {
    if (item.segment_count <= 0) {
        return "-";
    }
    std::string s;
    for (std::int32_t i = 0; i < item.segment_count && i < rumble_max_segments; ++i) {
        const RumbleSegment& g = item.segments[static_cast<std::size_t>(i)];
        if (i > 0) {
            s += " \xc2\xb7 ";
        }
        if (tr) {
            s += g.motor == RumbleMotor::Low ? "a\xc4\x9f\xc4\xb1r " : "ince ";
        } else {
            s += g.motor == RumbleMotor::Low ? "heavy " : "thin ";
        }
        if (g.attack > 0 && g.from != g.peak) {
            s += fixed2(g.from, tr) + "\xe2\x86\x92";
        }
        s += fixed2(g.peak, tr);
        s += " @" + int_text(g.start) + ": " + int_text(g.attack) + " / " + int_text(g.hold) + " / " + int_text(g.release);
    }
    s += tr ? " ad\xc4\xb1m (y\xc3\xbckselme / tutma / s\xc3\xb6nme)" : " steps (attack / hold / release)";
    return s;
}

std::string pattern_label(std::int32_t index, bool tr) {
    const RumbleItem& item = rumble_items()[static_cast<std::size_t>(index)];
    std::string s = (tr ? "Desen " : "Pattern ") + int_text(index + 1);
    if (item.kind == RumbleItemKind::Silent) {
        s += tr ? " \xc2\xb7 titre\xc5\x9fim yok" : " \xc2\xb7 no rumble";
        return s;
    }
    s += tr ? " \xc2\xb7 a\xc4\x9f\xc4\xb1r en \xc3\xa7ok " : " \xc2\xb7 heavy (low) peak ";
    s += fixed2(item_peak(item, RumbleMotor::Low), tr);
    s += tr ? " \xc2\xb7 ince en \xc3\xa7ok " : " \xc2\xb7 thin (high) peak ";
    s += fixed2(item_peak(item, RumbleMotor::High), tr);
    s += " \xc2\xb7 ";
    s += seconds_text(item.length, tr);
    return s;
}

}  // namespace rumble_detail

std::string rumble_item_label_tr(std::int32_t index) {
    const std::vector<RumbleItem>& items = rumble_items();
    if (index < 0 || index >= static_cast<std::int32_t>(items.size())) {
        return std::string();
    }
    const RumbleItem& item = items[static_cast<std::size_t>(index)];
    if (rumble_item_named_on_page(item)) {
        return item.name_tr;
    }
    return rumble_detail::pattern_label(index, true);
}

std::string rumble_item_label_en(std::int32_t index) {
    const std::vector<RumbleItem>& items = rumble_items();
    if (index < 0 || index >= static_cast<std::int32_t>(items.size())) {
        return std::string();
    }
    const RumbleItem& item = items[static_cast<std::size_t>(index)];
    if (rumble_item_named_on_page(item)) {
        return item.name_en;
    }
    return rumble_detail::pattern_label(index, false);
}

float rumble_floor_value(std::int32_t index) {
    if (index < 0 || index >= rumble_floor_count) {
        return rumble_default_floor;
    }
    return rumble_detail::floors[static_cast<std::size_t>(index)];
}

RumblePage::RumblePage() {
    reset();
}

void RumblePage::reset() {
    open_ = false;
    playing_ = false;
    play_all_ = false;
    item_ = 0;
    step_ = 0;
    gap_left_ = 0;
    floor_index_ = 0;
    carry_ticks_ = 0;
    out_ = RumbleOutput();
    on_ = {};
    delivered_ = {};
    ended_ = {};
}

void RumblePage::start_item(std::int32_t index) {
    item_ = index;
    step_ = 0;
    gap_left_ = 0;
    playing_ = true;
}

RumbleOutput RumblePage::update(float dt, const RumblePageKeys& keys) {
    const std::int32_t count = static_cast<std::int32_t>(rumble_items().size());
    if (keys.toggle) {
        open_ = !open_;
        playing_ = false;
        play_all_ = false;
        gap_left_ = 0;
        carry_ticks_ = 0;
    }
    if (open_) {
        if (keys.floor) {
            floor_index_ = (floor_index_ + 1) % rumble_floor_count;
        }
        if (keys.next || keys.prev) {
            // Choosing another item stops what plays (so the motors never run under another name).
            const std::int32_t delta = (keys.next ? 1 : 0) - (keys.prev ? 1 : 0);
            item_ = ((item_ + delta) % count + count) % count;
            playing_ = false;
            play_all_ = false;
            gap_left_ = 0;
            step_ = 0;
        }
        if (keys.play) {
            if (playing_ || play_all_) {
                playing_ = false;
                play_all_ = false;
                gap_left_ = 0;
            } else {
                start_item(item_);
            }
        }
        if (keys.play_all) {
            if (play_all_) {
                playing_ = false;
                play_all_ = false;
                gap_left_ = 0;
            } else {
                play_all_ = true;
                start_item(item_);
            }
        }
    }

    out_ = RumbleOutput();
    out_.item = item_;
    ended_ = {};
    const std::int64_t frame_us = dt > 0.0f && dt < 1000.0f ? static_cast<std::int64_t>(std::round(dt * 1000000.0f)) : 0;
    if (!open_) {
        note_delivered(0.0f, 0.0f, frame_us);
        return out_;
    }
    if (dt > 0.0f && dt < 1000.0f) {
        carry_ticks_ += static_cast<std::int64_t>(std::round(dt * static_cast<float>(rumble_ticks_per_second)));
    }
    float max_low = 0.0f;
    float max_high = 0.0f;
    std::int32_t steps = 0;
    while (carry_ticks_ >= rumble_ticks_per_step && steps < rumble_max_steps_per_update) {
        carry_ticks_ -= rumble_ticks_per_step;
        step_once(max_low, max_high);
        ++steps;
    }
    if (steps >= rumble_max_steps_per_update) {
        carry_ticks_ = 0;   // a very long frame (a hitch) is cut, never caught up
    }
    if (steps == 0 && playing_) {
        // Above 120 fps a frame can end before the next 1/120 s step: send the level of the step
        // about to run (what the motors already have mid-pattern), never a 0 / 0 that would stop and
        // restart them; an item started on such a frame starts at once.
        const RumbleItem& item = rumble_items()[static_cast<std::size_t>(item_)];
        const float floor_level = current_floor();
        const float raw_low = rumble_item_level(item, RumbleMotor::Low, step_);
        const float raw_high = rumble_item_level(item, RumbleMotor::High, step_);
        max_low = raw_low >= floor_level ? (raw_low > 1.0f ? 1.0f : raw_low) : 0.0f;
        max_high = raw_high >= floor_level ? (raw_high > 1.0f ? 1.0f : raw_high) : 0.0f;
        out_.held = true;
    }
    out_.low = max_low;
    out_.high = max_high;
    out_.steps = steps;
    out_.playing = playing_;
    out_.item = item_;
    note_delivered(max_low, max_high, frame_us);
    return out_;
}

void RumblePage::note_delivered(float low, float high, std::int64_t frame_us) {
    const std::array<float, 2> level = {low, high};
    for (std::size_t m = 0; m < 2; ++m) {
        if (level[m] > 0.0f) {
            ++on_[m].frames;
            on_[m].us += frame_us;
        } else if (on_[m].frames > 0) {
            delivered_[m] = on_[m];
            on_[m] = RumbleDelivered();
            ended_[m] = true;
        }
    }
}

void RumblePage::step_once(float& max_low, float& max_high) {
    const std::vector<RumbleItem>& items = rumble_items();
    const std::int32_t count = static_cast<std::int32_t>(items.size());
    if (!playing_) {
        if (play_all_ && gap_left_ > 0) {
            --gap_left_;
            if (gap_left_ == 0) {
                start_item(item_);
            }
        }
        return;
    }
    const RumbleItem& item = items[static_cast<std::size_t>(item_)];
    const float floor_level = current_floor();
    // Nothing below the floor is ever sent; nothing above 1.
    const float raw_low = rumble_item_level(item, RumbleMotor::Low, step_);
    const float raw_high = rumble_item_level(item, RumbleMotor::High, step_);
    const float sent_low = raw_low >= floor_level ? (raw_low > 1.0f ? 1.0f : raw_low) : 0.0f;
    const float sent_high = raw_high >= floor_level ? (raw_high > 1.0f ? 1.0f : raw_high) : 0.0f;
    if (sent_low > max_low) {
        max_low = sent_low;
    }
    if (sent_high > max_high) {
        max_high = sent_high;
    }
    ++step_;
    if (step_ >= item.length) {
        playing_ = false;
        if (play_all_) {
            if (item_ + 1 < count) {
                item_ = item_ + 1;
                step_ = 0;
                gap_left_ = rumble_gap_steps;
            } else {
                play_all_ = false;
            }
        }
    }
}

std::string RumblePage::playing_name() const {
    if (!open_ || !playing_) {
        return std::string();
    }
    const RumbleItem& item = rumble_items()[static_cast<std::size_t>(item_)];
    return "item " + rumble_detail::int_text(item_ + 1) + ": " + item.name_tr + " / " + item.name_en + " [" + item.shape + "]";
}

void RumblePage::text_lines(std::vector<std::string>& out) const {
    out.clear();
    if (!open_) {
        out.push_back("Titre\xc5\x9fim deneme sayfas\xc4\xb1: T tu\xc5\x9fu ya da koldaki G\xc3\xb6r\xc3\xbcn\xc3\xbcm (View) d\xc3\xbc\xc4\x9fmesi");
        out.push_back("Rumble test page: the T key or the pad's View button");
        return;
    }
    const std::vector<RumbleItem>& items = rumble_items();
    const RumbleItem& item = items[static_cast<std::size_t>(item_)];
    const std::string number = rumble_detail::int_text(item_ + 1) + "/" +
                               rumble_detail::int_text(static_cast<std::int32_t>(items.size()));
    const std::string floor_text = rumble_detail::fixed2(current_floor());
    const std::string floor_tr = rumble_detail::fixed2(current_floor(), true);

    out.push_back("Titre\xc5\x9fim deneme sayfas\xc4\xb1 (his laboratuvar\xc4\xb1, a\xc5\x9f" "ama 0)");
    out.push_back("Rumble test page (feel lab, phase 0)");
    out.push_back(number + " \xc2\xb7 " + rumble_item_label_tr(item_));
    out.push_back(number + " \xc2\xb7 " + rumble_item_label_en(item_));
    // Numbers only (the director's decision 3): the ACTION 6.1 notation goes to the log with the names.
    out.push_back("\xc5\x9e" "ekil: " + rumble_detail::segments_text(item, true));
    out.push_back("Shape: " + rumble_detail::segments_text(item, false));

    const std::string low_text = rumble_detail::fixed2(out_.low);
    const std::string high_text = rumble_detail::fixed2(out_.high);
    const std::string low_tr = rumble_detail::fixed2(out_.low, true);
    const std::string high_tr = rumble_detail::fixed2(out_.high, true);
    if (item.kind == RumbleItemKind::Silent) {
        out.push_back("Bu olayda titre\xc5\x9fim yok (tablodaki gibi)");
        out.push_back("No rumble for this event (as in the table)");
    } else if (playing_) {
        const std::string progress = rumble_detail::int_text(step_) + " / " + rumble_detail::int_text(item.length);
        out.push_back(std::string("\xc3\x87" "al\xc4\xb1yor") + (play_all_ ? " (hepsi s\xc4\xb1rayla)" : "") + " \xc2\xb7 ad\xc4\xb1m " + progress +
                      " \xc2\xb7 a\xc4\x9f\xc4\xb1r " + low_tr + " \xc2\xb7 ince " + high_tr);
        out.push_back(std::string("Playing") + (play_all_ ? " (all in order)" : "") + " \xc2\xb7 step " + progress + " \xc2\xb7 heavy (low) " +
                      low_text + " \xc2\xb7 thin (high) " + high_text);
    } else if (play_all_) {
        out.push_back("S\xc4\xb1radakine ge\xc3\xa7iliyor (hepsi s\xc4\xb1rayla)");
        out.push_back("Moving on to the next one (all in order)");
    } else {
        out.push_back("Durdu \xc2\xb7 a\xc4\x9f\xc4\xb1r 0,00 \xc2\xb7 ince 0,00");
        out.push_back("Stopped \xc2\xb7 heavy (low) 0.00 \xc2\xb7 thin (high) 0.00");
    }
    out.push_back("Taban " + floor_tr + ": alt\xc4\xb1ndaki de\xc4\x9f" "erler g\xc3\xb6nderilmez");
    out.push_back("Floor " + floor_text + ": values below it are not sent");
    // What the pad really got: pulses last whole frames (at 60 fps a 5-step pulse is 3 frames, 50 ms).
    const RumbleDelivered& dl = delivered_[0];
    const RumbleDelivered& dh = delivered_[1];
    out.push_back("Son darbe kola giden: a\xc4\x9f\xc4\xb1r " + rumble_detail::ms_text(dl, true) + " \xc2\xb7 ince " + rumble_detail::ms_text(dh, true));
    out.push_back("Last pulse delivered: heavy " + rumble_detail::ms_text(dl, false) + " \xc2\xb7 thin " + rumble_detail::ms_text(dh, false));
    out.push_back("Se\xc3\xa7: sol/sa\xc4\x9f ok, y\xc3\xb6n tu\xc5\x9flar\xc4\xb1 \xc2\xb7 \xc3\x87" "al/durdur: Bo\xc5\x9fluk, Enter, A \xc2\xb7 Hepsi: yukar\xc4\xb1 \xc2\xb7 Taban: a\xc5\x9f" "a\xc4\x9f\xc4\xb1 \xc2\xb7 Kapat: T, G\xc3\xb6r\xc3\xbcn\xc3\xbcm");
    out.push_back("Choose: left/right arrow, d-pad \xc2\xb7 Play/stop: Space, Enter, A \xc2\xb7 All: up \xc2\xb7 Floor: down \xc2\xb7 Close: T, View");
}

}  // namespace stdemo
