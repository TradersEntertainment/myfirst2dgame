// st_feedback.cpp - hit-stop, the rumble mixer, camera kicks and shake, keyboard substitutes. See
// st_feedback.h. Rule numbers are ACTION.md's (A8.x hit-stop; 6.1 rumble; 6.2 table; 6.3 camera; 6.5).
#include "st_feedback.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace feedback_detail {

constexpr float step_hz = 120.0f;

// Delivered milliseconds to whole steps (rounded to nearest): 67 -> 8, 33 -> 4.
std::int32_t ms_to_steps(std::int32_t ms) { return (ms * 120 + 500) / 1000; }

const RumblePattern& table_pattern(const FeelFeedback& t, RumblePatternId id) {
    return t.patterns[static_cast<std::size_t>(id)];
}

// The silences of 6.1: "then 36 steps in which classes 0-1 are silent" (the peak, the exhale).
bool forces_silence(RumblePatternId id, bool landing) {
    return !landing && (id == RumblePatternId::ActionPeak || id == RumblePatternId::Exhale);
}

void push_cue(FeedbackState& s, const FeedbackCue& c) {
    if (s.cue_count < feedback_max_cues) {
        s.cues[static_cast<std::size_t>(s.cue_count)] = c;
        ++s.cue_count;
    } else {
        ++s.cues_dropped;
    }
}

// One pattern into the mixer. `landing`: the pattern is not from the table (id is then ignored for
// de-duplication and silences).
bool start_voice(FeedbackState& s, const FeelFeedback& t, RumblePattern p, RumblePatternId id, bool landing,
                 RumbleCategory category, bool contact, std::int32_t links, float strength, std::int32_t point, Vec2 at) {
    if (p.piece_count <= 0) return false;
    const std::int32_t cls = p.rumble_class;
    // 6.1: a forced silence mutes classes 0-1; a class 0-1 pattern started inside one is dropped whole
    // (so it never sounds its tail when the silence ends). Class 2 and 3 always sound.
    if (cls <= 1 && s.silence_left > 0) return false;
    // One start per (pattern, point) per step: a strike that reports a refusal twice in one step rumbles once.
    const std::int32_t key = (landing ? 1000 : static_cast<std::int32_t>(id)) * 4096 + (point + 1);
    for (std::int32_t k = 0; k < s.started_count; ++k) {
        if (s.started_key[static_cast<std::size_t>(k)] == key) return false;
    }
    if (s.started_count < feedback_max_cues) {
        s.started_key[static_cast<std::size_t>(s.started_count)] = key;
        ++s.started_count;
    }
    // 6.1 link bonus (contacts only, sound and rumble only), capped per motor. The low motor (the weight)
    // is never lifted above the socket release's low level (Appendix B T13: links never outrank the
    // peaks; with ACTION's numbers this bites only a perfect plant from link 6: 0.38 + 0.08 > 0.45).
    const RumblePattern& ceiling = table_pattern(t, RumblePatternId::SocketRelease);
    const float scale = 1.0f - t.strength_weight * (1.0f - clamp01(strength));
    for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
        RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
        if (contact && cls <= 2) {
            const float b = link_bonus(t, q.motor, links);
            if (b > 0.0f) {
                const float raised = q.peak + b;
                if (q.motor == FeedbackMotor::Low) {
                    const float top = rumble_pattern_peak(ceiling, FeedbackMotor::Low);
                    const float limit = q.peak > top ? q.peak : top;
                    q.peak = raised < limit ? raised : limit;
                } else {
                    q.peak = raised;
                }
            }
        }
        if (t.strength_weight > 0.0f) q.peak = q.peak * scale;
    }
    const std::int32_t length = rumble_pattern_length(p);
    // a voice: the first free one, else the lowest class, oldest first
    std::size_t slot = feedback_max_voices;
    for (std::size_t v = 0; v < s.voices.size(); ++v) {
        if (!s.voices[v].active) {
            slot = v;
            break;
        }
    }
    if (slot == feedback_max_voices) {
        slot = 0;
        for (std::size_t v = 1; v < s.voices.size(); ++v) {
            const RumbleVoice& a = s.voices[v];
            const RumbleVoice& b = s.voices[slot];
            if (a.rumble_class < b.rumble_class || (a.rumble_class == b.rumble_class && a.started < b.started)) slot = v;
        }
    }
    RumbleVoice& voice = s.voices[slot];
    voice.active = true;
    voice.pattern = p;
    voice.rumble_class = cls;
    voice.category = category;
    voice.age = 0;
    voice.length = length;
    voice.started = s.clock;
    if (cls >= 3) s.duck_left = t.duck_steps;  // 6.1: class 3 ducks classes 0-1 for 18 steps
    if (forces_silence(id, landing)) {
        const std::int32_t until = length + t.silence_steps;
        if (until > s.silence_left) s.silence_left = until;
    }

    // cues: the log line, and the keyboard substitutes of 6.5 (on for pad players too)
    const float low_peak = rumble_pattern_peak(p, FeedbackMotor::Low);
    const float high_peak = rumble_pattern_peak(p, FeedbackMotor::High);
    FeedbackCue c;
    c.kind = FeedbackCueKind::Pattern;
    c.pattern = id;
    c.landing = landing;
    c.point = point;
    c.at = at;
    c.low_peak = low_peak;
    c.high_peak = high_peak;
    push_cue(s, c);
    if (!landing && (id == RumblePatternId::PlantOrdinary || id == RumblePatternId::PlantPerfect)) {
        s.spring_low = low_peak;   // R2: the spring's own pulse, as played
        s.spring_high = high_peak;
    }
    if (low_peak > 0.0f) {
        // the sub-bass layer: 40-80 Hz (heavier = lower), as long as the low pulse, held to 60..150 ms
        std::int32_t low_end = 0;
        for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
            const RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
            if (q.motor != FeedbackMotor::Low) continue;
            const std::int32_t end = q.start + q.attack + q.hold + q.release;
            if (end > low_end) low_end = end;
        }
        std::int32_t ms = (low_end * 1000 + 60) / 120;
        if (ms < t.sub_bass_min_ms) ms = t.sub_bass_min_ms;
        if (ms > t.sub_bass_max_ms) ms = t.sub_bass_max_ms;
        FeedbackCue b = c;
        b.kind = FeedbackCueKind::SubBass;
        b.strength = clamp01(low_peak);
        b.hz = t.sub_bass_hz_light + (t.sub_bass_hz_heavy - t.sub_bass_hz_light) * b.strength;
        b.duration_ms = ms;
        push_cue(s, b);
    }
    if (high_peak > 0.0f && point >= 0 && t.flash_frames > 0) {
        // each high-motor edge: the 2-frame emissive flash on the struck polished spot, when its piece
        // starts (6.5). The refusal's two high pulses give two flashes, a give or a tock one.
        for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
            const RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
            if (q.motor != FeedbackMotor::High || !(q.peak > 0.0f)) continue;
            FeedbackCue f = c;
            f.kind = FeedbackCueKind::Flash;
            f.frames = t.flash_frames;
            f.delay = q.start;
            push_cue(s, f);
        }
    }
    for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
        if (q.motor != FeedbackMotor::Low || q.attack <= 1) continue;
        // a swell: a warm bloom on the flame and a faint vignette breath
        FeedbackCue w = c;
        w.kind = FeedbackCueKind::Swell;
        w.strength = clamp01(q.peak);
        w.attack = q.attack;
        w.hold = q.hold;
        w.release = q.release;
        push_cue(s, w);
        break;
    }
    return true;
}

void add_kick(FeedbackState& s, Vec2 offset) {
    std::size_t slot = feedback_max_kicks;
    for (std::size_t k = 0; k < s.kicks.size(); ++k) {
        if (!s.kicks[k].active) {
            slot = k;
            break;
        }
    }
    if (slot == feedback_max_kicks) {
        // replace the oldest
        slot = 0;
        for (std::size_t k = 1; k < s.kicks.size(); ++k) {
            if (s.kicks[k].age > s.kicks[slot].age) slot = k;
        }
    }
    s.kicks[slot].active = true;
    s.kicks[slot].offset = offset;
    s.kicks[slot].age = 0;
}

Vec2 kick_offset(const FeelFeedback& t, KickKind kind, Vec2 origin, Vec2 at) {
    switch (kind) {
        case KickKind::Plant: return Vec2{0.0f, -t.kick_plant};
        case KickKind::HardLanding: return Vec2{0.0f, -t.kick_hard_landing};
        case KickKind::Sweep: {
            const float dx = at.x - origin.x;
            const float dy = at.y - origin.y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (!(len > 1e-4f)) return Vec2{0.0f, 0.0f};
            return Vec2{dx / len * t.kick_sweep, dy / len * t.kick_sweep};
        }
        case KickKind::VaultRelease: {
            // "back": against the strike's direction (origin -> at gives her facing for a vault's pole)
            const float dx = at.x - origin.x;
            const float sx = dx < 0.0f ? 1.0f : -1.0f;
            return Vec2{sx * t.kick_vault_release, 0.0f};
        }
        case KickKind::None: break;
    }
    return Vec2{0.0f, 0.0f};
}

// Integer hash -> [-1, 1] (deterministic value noise for the trauma shake, 6.3).
float hash_unit(std::uint32_t channel, std::int32_t i) {
    std::uint32_t h = static_cast<std::uint32_t>(i) * 0x9E3779B1u + channel * 0x85EBCA77u + 0x165667B1u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return static_cast<float>(h & 0xFFFFu) / 32767.5f - 1.0f;
}

float value_noise(std::uint32_t channel, std::uint32_t clock, float hz) {
    const float x = static_cast<float>(clock % 1048576u) * hz / step_hz;
    const float fl = std::floor(x);
    const std::int32_t i = static_cast<std::int32_t>(fl);
    const float f = x - fl;
    const float a = hash_unit(channel, i);
    const float b = hash_unit(channel, i + 1);
    const float smooth = f * f * (3.0f - 2.0f * f);
    return a + (b - a) * smooth;
}

// Frozen steps among clocks [from, to] that are already recorded (to <= s.clock - 1 or the current step
// once recorded).
std::int32_t frozen_between(const FeedbackState& s, std::int64_t from, std::int64_t to) {
    if (from < 0) from = 0;
    std::int32_t n = 0;
    for (std::int64_t c = from; c <= to; ++c) {
        const std::size_t idx = static_cast<std::size_t>(c % static_cast<std::int64_t>(feedback_history_steps));
        n += s.frozen_history[idx] != 0 ? 1 : 0;
    }
    return n;
}

// A8.4: the freeze a contact gets at step `now` (its frozen steps are now + 1 .. now + g), given the
// freeze contacts before it. Records the contact.
std::int32_t grant_hitstop(FeedbackState& s, const FeelFeedback& t, HitstopSetting setting, std::int32_t asked) {
    const std::uint32_t now = s.clock;
    std::int32_t d = asked;
    if (setting == HitstopSetting::Reduced && d > 0) {
        // [lab] Reduced: half, even, never below the minimum (6.6 names the option, not the number)
        const std::int32_t half = even_down(d / 2);
        d = half > t.hitstop_min ? half : t.hitstop_min;
    }
    if (setting == HitstopSetting::Off) d = 0;
    // repeats: a second contact within the repeat window gets max(min, half rounded down to even);
    // with hitstop_many_count or more contacts within the many window, the minimum each
    std::int32_t recent_many = 0;
    bool recent_repeat = false;
    for (std::int32_t k = 0; k < s.contact_count; ++k) {
        const std::uint32_t c = s.contact_clock[static_cast<std::size_t>(k)];
        const std::uint32_t ago = now - c;
        if (ago <= static_cast<std::uint32_t>(t.hitstop_many_window)) ++recent_many;
        if (ago <= static_cast<std::uint32_t>(t.hitstop_repeat_window)) recent_repeat = true;
    }
    if (d > 0) {
        if (recent_many + 1 >= t.hitstop_many_count) {
            d = t.hitstop_min;
        } else if (recent_repeat) {
            const std::int32_t half = even_down(d / 2);
            d = half > t.hitstop_min ? half : t.hitstop_min;
        }
    }
    // remember the contact (newest first)
    for (std::int32_t k = feedback_contact_memory - 1; k > 0; --k) {
        s.contact_clock[static_cast<std::size_t>(k)] = s.contact_clock[static_cast<std::size_t>(k - 1)];
    }
    s.contact_clock[0] = now;
    if (s.contact_count < feedback_contact_memory) ++s.contact_count;
    if (d <= 0) return 0;
    // the rolling cap: in every window of hitstop_cap_window steps at most hitstop_cap frozen steps.
    // The window ending at now + j holds the past frozen steps in [now + j - W + 1, now] plus j new ones.
    // [lab] Reduced halves the cap too (even, >= the minimum): with the full cap, Reduced's shorter freezes
    // still fit under dense contacts where On's are cut to 0, and Reduced could freeze more than On.
    std::int32_t cap = t.hitstop_cap;
    if (setting == HitstopSetting::Reduced) {
        const std::int32_t half = even_down(cap / 2);
        cap = half > t.hitstop_min ? half : t.hitstop_min;
    }
    const std::int64_t w = t.hitstop_cap_window;
    std::int32_t g = 0;
    for (std::int32_t j = 1; j <= d; ++j) {
        const std::int64_t from = static_cast<std::int64_t>(now) + j - w + 1;
        const std::int32_t past = frozen_between(s, from, static_cast<std::int64_t>(now));
        if (past + j > cap) break;
        g = j;
    }
    g = even_down(g);
    if (g < t.hitstop_min) g = 0;  // A8.4: 4 or more, or 0 (a 2-step freeze reads as a dropped frame)
    return g;
}

struct Fnv {
    std::uint64_t h = 14695981039346656037ull;
    void byte(std::uint8_t c) {
        h ^= static_cast<std::uint64_t>(c);
        h *= 1099511628211ull;
    }
    void u32(std::uint32_t v) {
        for (std::uint32_t k = 0; k < 4u; ++k) byte(static_cast<std::uint8_t>((v >> (8u * k)) & 0xFFu));
    }
    void i32(std::int32_t v) { u32(static_cast<std::uint32_t>(v)); }
    void f(float v) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof bits);
        u32(bits);
    }
    void b(bool v) { byte(v ? 1u : 0u); }
    void v2(Vec2 v) {
        f(v.x);
        f(v.y);
    }
};

void hash_pattern(Fnv& h, const RumblePattern& p) {
    h.i32(p.rumble_class);
    h.i32(p.piece_count);
    for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
        h.i32(static_cast<std::int32_t>(q.motor));
        h.i32(q.start);
        h.f(q.peak);
        h.i32(q.attack);
        h.i32(q.hold);
        h.i32(q.release);
    }
}

void hash_cue(Fnv& h, const FeedbackCue& c) {
    h.i32(static_cast<std::int32_t>(c.kind));
    h.i32(static_cast<std::int32_t>(c.pattern));
    h.b(c.landing);
    if (c.spring != 0) h.byte(c.spring);   // R2 (a cue without a spring hashes as before)
    h.i32(c.point);
    h.v2(c.at);
    h.f(c.strength);
    h.f(c.low_peak);
    h.f(c.high_peak);
    h.f(c.hz);
    h.i32(c.duration_ms);
    h.i32(c.frames);
    h.i32(c.delay);
    h.i32(c.attack);
    h.i32(c.hold);
    h.i32(c.release);
}

// "0x" + 8 hex digits of a float's bits.
void append_bits(std::string& out, float v) {
    std::uint32_t u = 0;
    std::memcpy(&u, &v, sizeof u);
    const char* digits = "0123456789abcdef";
    for (std::int32_t k = 7; k >= 0; --k) {
        out += digits[(u >> (static_cast<std::uint32_t>(k) * 4u)) & 0xFu];
    }
}

}  // namespace feedback_detail

std::string_view hitstop_setting_name(HitstopSetting s) {
    switch (s) {
        case HitstopSetting::On: return "on";
        case HitstopSetting::Reduced: return "reduced";
        case HitstopSetting::Off: return "off";
    }
    return "on";
}

std::int32_t even_down(std::int32_t v) { return v <= 0 ? 0 : v - (v % 2); }

float rumble_pattern_level(const RumblePattern& p, FeedbackMotor m, std::int32_t step) {
    float best = 0.0f;
    if (step < 0) return best;
    for (std::int32_t i = 0; i < p.piece_count && i < rumble_max_pieces; ++i) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(i)];
        if (q.motor != m) continue;
        const std::int32_t t = step - q.start;
        if (t < 0) continue;
        float v = 0.0f;
        if (t < q.attack) {
            // the rumble page's attack from 0 (its `from` is 0 for every pattern)
            v = 0.0f + (q.peak - 0.0f) * static_cast<float>(t + 1) / static_cast<float>(q.attack);
        } else if (t < q.attack + q.hold) {
            v = q.peak;
        } else if (t < q.attack + q.hold + q.release) {
            // linear release that never repeats the peak and never reaches 0 inside the release
            const std::int32_t r = t - q.attack - q.hold;
            v = q.peak * static_cast<float>(q.release - r) / static_cast<float>(q.release + 1);
        }
        if (v > best) best = v;
    }
    return best;
}

std::int32_t rumble_pattern_length(const RumblePattern& p) {
    std::int32_t len = 0;
    for (std::int32_t i = 0; i < p.piece_count && i < rumble_max_pieces; ++i) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(i)];
        const std::int32_t end = q.start + q.attack + q.hold + q.release;
        if (end > len) len = end;
    }
    return len;
}

float rumble_pattern_peak(const RumblePattern& p, FeedbackMotor m) {
    float best = 0.0f;
    for (std::int32_t i = 0; i < p.piece_count && i < rumble_max_pieces; ++i) {
        const RumblePiece& q = p.pieces[static_cast<std::size_t>(i)];
        if (q.motor == m && q.peak > best) best = q.peak;
    }
    return best;
}

float link_bonus(const FeelFeedback& t, FeedbackMotor m, std::int32_t links) {
    if (links < t.link_bonus_from) return 0.0f;
    const float n = static_cast<float>(links - t.link_bonus_from + 1);
    const bool low = m == FeedbackMotor::Low;
    const float b = (low ? t.link_bonus_low : t.link_bonus_high) * n;
    const float cap = low ? t.link_bonus_low_cap : t.link_bonus_high_cap;
    return b < cap ? b : cap;
}

RumblePattern landing_pattern(const FeelFeedback& t, float speed, bool hard) {
    RumblePattern p;
    p.rumble_class = 2;
    p.piece_count = 0;
    if (!(speed >= t.landing_min_speed)) return p;
    float k = (speed - t.landing_k_from) / t.landing_k_span;
    k = k < 0.0f ? 0.0f : (k > 1.0f ? 1.0f : k);
    const float level = t.landing_low_base + t.landing_low_gain * k;
    const std::int32_t hold = static_cast<std::int32_t>(t.landing_hold_base + t.landing_hold_gain * k + 0.5f);
    RumblePiece l;
    l.motor = FeedbackMotor::Low;
    l.start = 0;
    l.peak = level;
    l.attack = 0;
    l.hold = hold;
    l.release = t.landing_release;
    p.pieces[0] = l;
    p.piece_count = 1;
    if (hard) {
        RumblePiece h;
        h.motor = FeedbackMotor::High;
        h.peak = t.landing_high;
        h.hold = t.landing_high_hold;
        p.pieces[1] = h;
        p.piece_count = 2;
    }
    return p;
}

RumblePattern spring_landing_pattern(const FeelFeedback& t, float speed, float spring_low, float spring_high) {
    RumblePattern p = landing_pattern(t, speed, false);
    const float f = t.spring_landing_factor;
    for (std::int32_t k = 0; k < p.piece_count && k < rumble_max_pieces; ++k) {
        RumblePiece& q = p.pieces[static_cast<std::size_t>(k)];
        const float spring = q.motor == FeedbackMotor::Low ? spring_low : spring_high;
        q.peak = f * min_of(q.peak, max_of(0.0f, spring));
    }
    return p;
}

FeedbackRow feedback_row(const StrikeEvent& e, const FeelFeedback& t) {
    FeedbackRow r;
    auto set = [&r](RumblePatternId id, RumbleCategory cat, std::int32_t hitstop, KickKind kick) {
        r.rumble = true;
        r.pattern = id;
        r.category = cat;
        r.contact = true;
        r.hitstop = hitstop;
        r.kick = kick;
    };
    StrikeContact contact = e.contact;
    if (e.kind == StrikeEventKind::PlantResolve) {
        contact = e.perfect ? StrikeContact::PlantPerfect : StrikeContact::PlantOrdinary;
    } else if (e.kind == StrikeEventKind::Refuse) {
        contact = StrikeContact::Refused;
    } else if (e.kind == StrikeEventKind::Cap || e.kind == StrikeEventKind::PutOut) {
        // the hood flick (6.1 class 1); the put-out brings the same hood down [lab: no row of its own]
        r.rumble = true;
        r.pattern = RumblePatternId::Cap;
        r.category = RumbleCategory::World;
        return r;
    } else if (e.kind == StrikeEventKind::VaultPlant) {
        // 6.1 vault plant L 0.25 hold 8; 6.2 a 4-step hit-stop. A move, not a contact (A4.3): no link bonus
        r.rumble = true;
        r.pattern = RumblePatternId::VaultPlant;
        r.category = RumbleCategory::Strike;
        r.hitstop = t.hitstop_vault_plant;
        return r;
    } else if (e.kind == StrikeEventKind::VaultTick) {
        // A4.2 the vertical's tick (H 0.15 hold 4)
        r.rumble = true;
        r.pattern = RumblePatternId::VaultTick;
        r.category = RumbleCategory::Strike;
        return r;
    } else if (e.kind == StrikeEventKind::VaultRelease) {
        // 6.3 the release kick (2 cm back); 6.1 a perfect release adds H 0.30 hold 4
        r.kick = KickKind::VaultRelease;
        if (e.perfect) {
            r.rumble = true;
            r.pattern = RumblePatternId::VaultPerfectRelease;
            r.category = RumbleCategory::Strike;
        }
        return r;
    } else if (e.kind != StrikeEventKind::Contact) {
        return r;  // PlantLatch, Kindle, Hitch, CheckSwing, Whiff, VaultPlainJump: nothing of their own (A2.7, A10.3)
    }
    switch (contact) {
        case StrikeContact::FlameGives: set(RumblePatternId::FlameGives, RumbleCategory::World, t.hitstop_flame_gives, KickKind::Sweep); break;
        case StrikeContact::PoleTakesCopy: set(RumblePatternId::PoleTakesCopy, RumbleCategory::World, t.hitstop_pole_takes, KickKind::Sweep); break;
        case StrikeContact::PoleTakesFromYounger:
            set(RumblePatternId::PoleTakesFromYounger, RumbleCategory::World, t.hitstop_pole_takes, KickKind::Sweep);
            break;
        case StrikeContact::DryTock: set(RumblePatternId::DryTock, RumbleCategory::Strike, t.hitstop_dry_tock, KickKind::Sweep); break;
        case StrikeContact::Refused: set(RumblePatternId::Refused, RumbleCategory::Strike, t.hitstop_refused, KickKind::Sweep); break;
        case StrikeContact::Iron:
        case StrikeContact::Sign: set(RumblePatternId::Iron, RumbleCategory::Strike, t.hitstop_iron, KickKind::Sweep); break;
        case StrikeContact::Bell:
            set(RumblePatternId::Bell, RumbleCategory::World, t.hitstop_bell, KickKind::Sweep);
            r.trauma = t.trauma_bell;
            break;
        case StrikeContact::KaraltiLift:
            // A11.6: no contact with its body, no hit-stop, a rising low swell instead of a thump; no kick
            set(RumblePatternId::KaraltiLift, RumbleCategory::Strike, 0, KickKind::None);
            break;
        case StrikeContact::KaraltiWrongHour:
            // A11.8: no hit-stop, no hitch, no link (st_breath decides links; the bonus needs links)
            set(RumblePatternId::KaraltiWrongHour, RumbleCategory::Strike, 0, KickKind::None);
            r.contact = false;
            break;
        case StrikeContact::PlantOrdinary:
            set(RumblePatternId::PlantOrdinary, RumbleCategory::Strike, t.hitstop_plant_ordinary, KickKind::Plant);
            r.vertical_shiver = true;
            break;
        case StrikeContact::PlantPerfect:
            set(RumblePatternId::PlantPerfect, RumbleCategory::Strike, t.hitstop_plant_perfect, KickKind::Plant);
            r.vertical_shiver = true;
            break;
        case StrikeContact::None: break;
    }
    return r;
}

void feedback_reset(FeedbackState& s) { s = FeedbackState{}; }

bool feedback_begin_step(FeedbackState& s) {
    s.frozen_now = s.freeze_left > 0;
    return s.frozen_now;
}

bool feedback_play(FeedbackState& s, const FeelFeedback& t, RumblePatternId id, RumbleCategory category, bool contact,
                   std::int32_t links, float strength, std::int32_t point, Vec2 at) {
    if (static_cast<std::size_t>(id) >= rumble_pattern_count) return false;
    return feedback_detail::start_voice(s, t, feedback_detail::table_pattern(t, id), id, false, category, contact, links,
                                        strength, point, at);
}

void feedback_request_hitstop(FeedbackState& s, std::int32_t steps, bool vertical, std::int32_t point, Vec2 at) {
    if (steps > s.pending_hitstop) {
        s.pending_hitstop = steps;
        s.pending_vertical = vertical;
        s.pending_point = point;
        s.pending_at = at;
    }
}

void feedback_strike_events(FeedbackState& s, const FeelFeedback& t, const StrikeEvents& events, const FeedbackContext& ctx) {
    for (std::int32_t i = 0; i < events.count && i < strike_max_events; ++i) {
        const StrikeEvent& e = events.items[static_cast<std::size_t>(i)];
        const FeedbackRow row = feedback_row(e, t);
        // R2: a new spring forgets the last one's pulse (start_voice records this one's if it sounds)
        if (e.kind == StrikeEventKind::PlantResolve) {
            s.spring_low = 0.0f;
            s.spring_high = 0.0f;
        }
        if (!row.rumble && row.hitstop == 0 && row.kick == KickKind::None) continue;
        // A7.11 / A8.4: inside a hush volume cloth and wood only: no rumble, no hit-stop (and no kick,
        // no shake, no flash: every shiver arrives in quiet)
        if (ctx.hush) continue;
        if (row.rumble) feedback_play(s, t, row.pattern, row.category, row.contact, ctx.links, e.strength, e.point, e.at);
        // A8.4: the link count never lengthens a freeze (the row's duration does not read it)
        if (row.hitstop > 0) feedback_request_hitstop(s, row.hitstop, row.vertical_shiver, e.point, e.at);
        if (row.kick != KickKind::None) {
            const Vec2 k = feedback_detail::kick_offset(t, row.kick, ctx.origin, e.at);
            if (k.x != 0.0f || k.y != 0.0f) feedback_detail::add_kick(s, k);
        }
        if (row.trauma > 0.0f) {
            s.trauma += row.trauma;
            if (s.trauma > 1.0f) s.trauma = 1.0f;
        }
    }
}

void feedback_body_events(FeedbackState& s, const FeelFeedback& t, const BodyEvents& events, const FeedbackContext& ctx) {
    if (ctx.hush) return;
    for (std::int32_t i = 0; i < events.count && i < body_max_events; ++i) {
        const BodyEvent& e = events.items[static_cast<std::size_t>(i)];
        if (e.kind == BodyEventKind::Landed) {
            const bool hard = e.detail != static_cast<std::uint8_t>(LandingClass::Light);
            // R2: a landing the body made light because it follows a spring thumps under the spring
            const bool after_spring = e.spring != 0 && !hard;
            const RumblePattern p = after_spring ? spring_landing_pattern(t, e.speed, s.spring_low, s.spring_high)
                                                 : landing_pattern(t, e.speed, hard);
            const std::int32_t first_cue = s.cue_count;
            feedback_detail::start_voice(s, t, p, RumblePatternId::Cap, true, RumbleCategory::Body, false, 0, 1.0f, -1, e.at);
            if (after_spring) {
                for (std::int32_t k = first_cue; k < s.cue_count; ++k) s.cues[static_cast<std::size_t>(k)].spring = e.spring;
            }
            if (hard && t.kick_hard_landing > 0.0f) feedback_detail::add_kick(s, Vec2{0.0f, -t.kick_hard_landing});
        } else if (e.kind == BodyEventKind::Rolled) {
            feedback_play(s, t, RumblePatternId::Roll, RumbleCategory::Body, false, 0, 1.0f, -1, e.at);
        } else if (e.kind == BodyEventKind::TookOff && t.takeoff_rumble != 0 &&
                   (e.detail == static_cast<std::uint8_t>(TakeoffKind::Jump) ||
                    e.detail == static_cast<std::uint8_t>(TakeoffKind::CoyoteJump))) {
            feedback_play(s, t, RumblePatternId::Takeoff, RumbleCategory::Body, false, 0, 1.0f, -1, e.at);
        }
    }
}

std::int32_t feedback_frozen_in_window(const FeedbackState& s, std::int32_t window) {
    if (window <= 0 || s.clock == 0) return 0;
    const std::int64_t to = static_cast<std::int64_t>(s.clock) - 1;
    return feedback_detail::frozen_between(s, to - window + 1, to);
}

void feedback_end_step(FeedbackState& s, const FeelFeedback& t, const FeedbackOptions& options, const FeedbackStepInput& in,
                       FeedbackOut& out) {
    out = FeedbackOut{};
    out.presentation_step = s.clock;
    out.frozen = s.frozen_now;
    out.world_advanced = !s.frozen_now;

    // ---- hit-stop (A8) ----
    if (s.frozen_now) {
        if (s.freeze_left > 0) --s.freeze_left;
        if (s.shiver_left > 0 && s.shiver_total > 0) {
            // A8.3: 6 mm decaying to 0, alternating; sideways for a sweep, up and down for a plant
            const std::int32_t k = s.shiver_total - s.shiver_left;
            const float amp = t.shiver_amplitude * static_cast<float>(s.shiver_left) / static_cast<float>(s.shiver_total);
            const float v = (k % 2 == 0) ? amp : -amp;
            out.shiver = s.shiver_vertical ? Vec2{0.0f, v} : Vec2{v, 0.0f};
            out.shiver_point = s.shiver_point;
            --s.shiver_left;
        }
    }
    s.frozen_history[static_cast<std::size_t>(s.clock % static_cast<std::uint32_t>(feedback_history_steps))] =
        static_cast<std::uint8_t>(s.frozen_now ? 1 : 0);
    if (!s.frozen_now && s.pending_hitstop > 0) {
        const std::int32_t g = feedback_detail::grant_hitstop(s, t, options.hitstop, s.pending_hitstop);
        if (g > 0) {
            s.freeze_left = g;
            s.shiver_total = g;
            s.shiver_left = g;
            s.shiver_vertical = s.pending_vertical;
            s.shiver_point = s.pending_point;
            s.shiver_at = s.pending_at;
            out.freeze_started = g;
        }
    }
    s.pending_hitstop = 0;
    s.pending_vertical = false;
    s.pending_point = -1;

    // ---- the mixer (6.1): max per motor, never a sum ----
    const bool zero = in.paused || in.focus_lost || in.in_hush;
    if (zero) {
        // zero at once: the envelopes are dropped (a pattern never resumes after a pause)
        for (RumbleVoice& v : s.voices) v.active = false;
        s.on_steps = {};
        s.on_level = {};
    }
    std::array<float, 2> level = {0.0f, 0.0f};
    if (!zero) {
        for (std::size_t m = 0; m < 2; ++m) {
            const FeedbackMotor motor = m == 0 ? FeedbackMotor::Low : FeedbackMotor::High;
            float minor = 0.0f;  // classes 0-1
            float major = 0.0f;  // classes 2-3
            for (const RumbleVoice& v : s.voices) {
                if (!v.active) continue;
                if (!options.categories[static_cast<std::size_t>(v.category)]) continue;
                const float x = rumble_pattern_level(v.pattern, motor, v.age);
                if (v.rumble_class <= 1) {
                    if (x > minor) minor = x;
                } else if (x > major) {
                    major = x;
                }
            }
            if (s.duck_left > 0) minor = minor * t.duck_level;   // class 3 ducks classes 0-1
            if (s.silence_left > 0) minor = 0.0f;                // forced silences: classes 0-1 only
            float x = minor > major ? minor : major;
            if (!options.rumble_on) x = 0.0f;
            x = x * options.rumble_strength;
            if (x > 1.0f) x = 1.0f;
            if (x < t.level_floor) x = 0.0f;                     // nothing below the floor is sent
            // the pulse floors: a motor once on stays on at least its minimum pulse
            const std::int32_t min_steps =
                feedback_detail::ms_to_steps(m == 0 ? t.pulse_floor_low_ms : t.pulse_floor_high_ms);
            if (x > 0.0f) {
                ++s.on_steps[m];
                s.on_level[m] = x;
            } else if (options.rumble_on && s.on_steps[m] > 0 && s.on_steps[m] < min_steps) {
                x = s.on_level[m];
                ++s.on_steps[m];
            } else {
                s.on_steps[m] = 0;
            }
            level[m] = x;
        }
    }
    out.low = level[0];
    out.high = level[1];
    for (RumbleVoice& v : s.voices) {
        if (!v.active) continue;
        ++v.age;
        if (v.age >= v.length) v.active = false;
    }
    if (s.duck_left > 0) --s.duck_left;
    if (s.silence_left > 0) --s.silence_left;

    // ---- camera (6.3): kicks, not shake; trauma shake for bells and peaks ----
    Vec2 cam{0.0f, 0.0f};
    for (CameraKick& k : s.kicks) {
        if (!k.active) continue;
        const float f = 1.0f - static_cast<float>(k.age) / static_cast<float>(t.kick_steps);
        cam.x += k.offset.x * f;
        cam.y += k.offset.y * f;
        if (!s.frozen_now) {
            ++k.age;  // the impact pose holds through a freeze, then returns over kick_steps
            if (k.age >= t.kick_steps) k.active = false;
        }
    }
    float roll = 0.0f;
    if (s.trauma > 0.0f) {
        const float tt = s.trauma;  // [lab] linear in trauma: a bell (0.15) moves 6 mm, the peak (0.3) 12 mm
        cam.x += tt * t.shake_max_offset * feedback_detail::value_noise(1u, s.clock, t.shake_noise_hz);
        cam.y += tt * t.shake_max_offset * feedback_detail::value_noise(2u, s.clock, t.shake_noise_hz);
        roll = tt * t.shake_max_roll_deg * feedback_detail::value_noise(3u, s.clock, t.shake_noise_hz);
        s.trauma -= t.trauma_decay / feedback_detail::step_hz;
        if (s.trauma < 0.0f) s.trauma = 0.0f;
    }
    const float shake_opt = clamp01(options.camera_shake);
    cam.x *= shake_opt;
    cam.y *= shake_opt;
    roll *= shake_opt;
    const float len = std::sqrt(cam.x * cam.x + cam.y * cam.y);
    if (len > t.kick_cap && len > 0.0f) {
        cam.x = cam.x / len * t.kick_cap;
        cam.y = cam.y / len * t.kick_cap;
    }
    if (roll > t.shake_max_roll_deg) roll = t.shake_max_roll_deg;
    if (roll < -t.shake_max_roll_deg) roll = -t.shake_max_roll_deg;
    out.camera_offset = cam;
    out.camera_roll_deg = roll;

    // ---- cues, frame levels, clocks ----
    out.cues = s.cues;
    out.cue_count = s.cue_count;
    s.cue_count = 0;
    s.started_count = 0;
    if (out.low > s.frame_low) s.frame_low = out.low;
    if (out.high > s.frame_high) s.frame_high = out.high;
    ++s.frame_steps;
    if (!s.frozen_now) ++s.world_steps;
    ++s.clock;
    s.frozen_now = false;
}

RumbleLevels feedback_take_frame(FeedbackState& s) {
    RumbleLevels r;
    if (s.frame_steps == 0) {
        r.low = s.last_frame_low;
        r.high = s.last_frame_high;
        return r;
    }
    r.low = s.frame_low;
    r.high = s.frame_high;
    r.steps = s.frame_steps;
    s.last_frame_low = r.low;
    s.last_frame_high = r.high;
    s.frame_low = 0.0f;
    s.frame_high = 0.0f;
    s.frame_steps = 0;
    return r;
}

void append_feedback_trace(std::string& out, const FeedbackOut& o) {
    using feedback_detail::append_bits;
    append_int(out, static_cast<std::int64_t>(o.presentation_step));
    out += o.frozen ? " F" : " -";
    out += " g";
    append_int(out, o.freeze_started);
    out += " L";
    append_bits(out, o.low);
    out += " H";
    append_bits(out, o.high);
    out += " c";
    append_bits(out, o.camera_offset.x);
    out += ',';
    append_bits(out, o.camera_offset.y);
    out += " r";
    append_bits(out, o.camera_roll_deg);
    out += " s";
    append_bits(out, o.shiver.x);
    out += ',';
    append_bits(out, o.shiver.y);
    for (std::int32_t i = 0; i < o.cue_count && i < feedback_max_cues; ++i) {
        const FeedbackCue& c = o.cues[static_cast<std::size_t>(i)];
        out += " [";
        append_int(out, static_cast<std::int64_t>(c.kind));
        out += ':';
        if (c.landing) {
            out += "landing";
            if (c.spring != 0) {   // R2: a landing after a spring
                out += "_s";
                append_int(out, c.spring);
            }
        } else {
            out += rumble_pattern_key(c.pattern);
        }
        out += ':';
        append_int(out, c.point);
        out += ':';
        append_bits(out, c.low_peak);
        out += ':';
        append_bits(out, c.high_peak);
        out += ':';
        append_bits(out, c.strength);
        out += ':';
        append_int(out, c.duration_ms);
        if (c.kind == FeedbackCueKind::Flash) {
            out += ":d";
            append_int(out, c.delay);
        }
        out += ']';
    }
    out += '\n';
}

std::uint64_t feedback_digest(const FeedbackState& s) {
    feedback_detail::Fnv h;
    h.u32(s.clock);
    h.u32(s.world_steps);
    h.i32(s.freeze_left);
    h.b(s.frozen_now);
    for (const std::uint8_t b : s.frozen_history) h.byte(b);
    for (const std::uint32_t c : s.contact_clock) h.u32(c);
    h.i32(s.contact_count);
    h.i32(s.pending_hitstop);
    h.b(s.pending_vertical);
    h.i32(s.pending_point);
    h.v2(s.pending_at);
    h.i32(s.shiver_total);
    h.i32(s.shiver_left);
    h.b(s.shiver_vertical);
    h.i32(s.shiver_point);
    h.v2(s.shiver_at);
    for (const RumbleVoice& v : s.voices) {
        h.b(v.active);
        feedback_detail::hash_pattern(h, v.pattern);
        h.i32(v.rumble_class);
        h.i32(static_cast<std::int32_t>(v.category));
        h.i32(v.age);
        h.i32(v.length);
        h.u32(v.started);
    }
    h.i32(s.duck_left);
    h.i32(s.silence_left);
    for (const std::int32_t n : s.on_steps) h.i32(n);
    for (const float l : s.on_level) h.f(l);
    for (const std::int32_t k : s.started_key) h.i32(k);
    h.i32(s.started_count);
    if (s.spring_low != 0.0f || s.spring_high != 0.0f) {   // R2 (a state that never sprang hashes as before)
        h.f(s.spring_low);
        h.f(s.spring_high);
    }
    for (const CameraKick& k : s.kicks) {
        h.b(k.active);
        h.v2(k.offset);
        h.i32(k.age);
    }
    h.f(s.trauma);
    for (const FeedbackCue& c : s.cues) feedback_detail::hash_cue(h, c);
    h.i32(s.cue_count);
    h.i32(s.cues_dropped);
    h.f(s.frame_low);
    h.f(s.frame_high);
    h.i32(s.frame_steps);
    h.f(s.last_frame_low);
    h.f(s.last_frame_high);
    return h.h;
}

std::uint64_t feedback_hitstop_digest(const FeedbackState& s, std::int32_t window) {
    feedback_detail::Fnv h;
    h.i32(s.freeze_left);
    h.i32(s.contact_count);
    for (std::int32_t k = 0; k < s.contact_count && k < feedback_contact_memory; ++k) {
        h.u32(s.clock - s.contact_clock[static_cast<std::size_t>(k)]);   // ages, not absolute clocks
    }
    const std::int32_t w = window < 0 ? 0 : (window > feedback_history_steps ? feedback_history_steps : window);
    for (std::int32_t k = 1; k <= w; ++k) {
        if (static_cast<std::uint32_t>(k) > s.clock) break;
        const std::uint32_t c = s.clock - static_cast<std::uint32_t>(k);
        h.byte(s.frozen_history[static_cast<std::size_t>(c % static_cast<std::uint32_t>(feedback_history_steps))]);
    }
    return h.h;
}

}  // namespace st
