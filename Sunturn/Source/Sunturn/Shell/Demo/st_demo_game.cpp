// st_demo_game.cpp - the light maquette's game: one fixed 1/120 s step, the authored states and
// the plain output frame. Rules are cited as in docs/design/MECHANIC.md. See st_demo.h.
#include "st_demo.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

#include "Core/st_math.h"  // lint-allow(header): core foundation allowed for the demo (brief)

namespace stdemo {

namespace {

std::size_t idx(std::int32_t i) {
    return static_cast<std::size_t>(i);
}

// Deterministic hash -> [0, 1) (motes; no random state anywhere).
float hash01(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    std::uint32_t x = a * 747796405u + b * 2891336453u + c * 1181783497u + 0x9E3779B9u;
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return static_cast<float>(x & 0x00FFFFFFu) / 16777216.0f;
}

float frac(float v) {
    return v - std::floor(v);
}

float ease_in_out(float t) {
    const float x = st::clamp01(t);
    return x * x * (3.0f - 2.0f * x);
}

float ease_out_cubic(float t) {
    const float u = 1.0f - st::clamp01(t);
    return 1.0f - u * u * u;
}

// The bloom of a flame (MECHANIC 2.2: 1 -> 0.3 -> 1.25 -> 1) over `dur` seconds.
float bloom_curve(float t, float dur) {
    if (t < 0.0f || t > dur || dur <= 0.0f) {
        return 1.0f;
    }
    const float u = t / dur;
    if (u < 0.25f) {
        return st::lerp(1.0f, 0.3f, ease_in_out(u / 0.25f));
    }
    if (u < 0.65f) {
        return st::lerp(0.3f, 1.25f, ease_in_out((u - 0.25f) / 0.4f));
    }
    return st::lerp(1.25f, 1.0f, ease_in_out((u - 0.65f) / 0.35f));
}

// Mote drift per band (R7.1): an offset for life phase p in [0, 1) and a per-mote seed s.
Vec3 mote_drift(std::int32_t band, float p, float s) {
    const float tau = st::two_pi_f;
    const float c = p - 0.5f;
    switch (band) {
        case 0:  // night: sparse, hanging almost still
            return Vec3{0.04f * std::sin(tau * (p + s)), 0.03f * std::sin(tau * (2.0f * p + s)), 0.0f};
        case 1:  // before dawn: slow, settling
            return Vec3{0.03f * std::sin(tau * (p + s)), -0.30f * c, 0.0f};
        case 2:  // dawn: rising slowly
            return Vec3{0.05f * std::sin(tau * (p + s)), 0.40f * c, 0.0f};
        case 3:  // day: dense, shimmering in place
            return Vec3{0.03f * std::sin(tau * (5.0f * p + s)), 0.03f * std::cos(tau * (7.0f * p + s)), 0.0f};
        case 4:  // sunset: long, sideways
            return Vec3{0.50f * c, 0.05f * std::sin(tau * (p + s)), 0.0f};
        case 5:  // blue hour: slow spirals
            return Vec3{0.22f * std::cos(tau * (p + s)), 0.25f * c, 0.22f * std::sin(tau * (p + s))};
        default:  // evening: sinking
            return Vec3{0.03f * std::sin(tau * (p + s)), -0.40f * c, 0.0f};
    }
}

float mote_rate(std::int32_t band) {
    switch (band) {
        case 0: return 0.05f;
        case 1: return 0.08f;
        case 2: return 0.10f;
        case 3: return 0.25f;
        case 4: return 0.12f;
        case 5: return 0.10f;
        default: return 0.10f;
    }
}

// ---- digest (FNV-1a 64 over the bit patterns) ----
struct Digest {
    std::uint64_t h = 1469598103934665603ull;
    void bytes(const void* p, std::size_t n) {
        const unsigned char* b = static_cast<const unsigned char*>(p);
        for (std::size_t i = 0; i < n; ++i) {
            h ^= static_cast<std::uint64_t>(b[i]);
            h *= 1099511628211ull;
        }
    }
    void f(float v) {
        std::uint32_t u = 0;
        std::memcpy(&u, &v, sizeof u);
        bytes(&u, sizeof u);
    }
    void i(std::int64_t v) { bytes(&v, sizeof v); }
    void v3(Vec3 v) {
        f(v.x);
        f(v.y);
        f(v.z);
    }
    void c(Color v) {
        f(v.r);
        f(v.g);
        f(v.b);
    }
};

}  // namespace

// ------------------------------------------------------------------------------------------------
// Setup
// ------------------------------------------------------------------------------------------------
Game::Game() {
    init(default_config());
}

void Game::init(const Config& cfg) {
    cfg_ = cfg;
    set_state("start");
}

void Game::set_config(const Config& cfg) {
    cfg_ = cfg;
    place_things();
    for (std::int32_t l = 0; l < lamp_count; ++l) {
        flames_[idx(lamp_flame(l))].base_reach = (l < cottage_count) ? cfg_.lamp_reach : cfg_.post_reach;
    }
    const float r = (lokum_mode_ == LokumMode::Stay) ? cfg_.settled_reach : cfg_.walk_reach;
    reach_from_ = r;
    reach_to_ = r;
    reach_t_ = 1.0f;
    reach_dur_ = 1.0f;
}

void Game::place_things() {
    for (std::int32_t c = 0; c < cottage_count; ++c) {
        for (std::int32_t k = 0; k < kinds_per_cottage; ++k) {
            Thing& t = things_[idx(c * kinds_per_cottage + k)];
            t.kind = static_cast<ThingKind>(k);
            t.cottage = c;
            const Vec3 a = cfg_.anchor[idx(k)];
            t.anchor = Vec3{cfg_.cottage_x[idx(c)] + a.x, a.y, a.z};
        }
    }
}

void Game::reset_world() {
    flames_ = {};
    things_ = {};
    place_things();
    for (std::int32_t l = 0; l < lamp_count; ++l) {
        Flame& f = flames_[idx(lamp_flame(l))];
        f.base_reach = (l < cottage_count) ? cfg_.lamp_reach : cfg_.post_reach;
        f.grow = 1.0f;
    }
    flames_[idx(static_cast<std::int32_t>(FlameId::Taper))].exists = false;
    sky_hour_ = wrap_hour(cfg_.start_hour);
    time_s_ = 0.0f;
    step_index_ = 0;
    next_serial_ = 1;
    accumulator_ = 0.0f;
    pending_notches_ = 0.0f;
    body_.x = cfg_.lale_start_x;
    body_.vx = 0.0f;
    body_.facing = 1.0f;
    body_.y = 0.0f;
    body_.vy = 0.0f;
    body_.on_ground = true;
    astrolabe_ = false;
    beat_t_ = -1.0f;
    beat_struck_ = false;
    taper_ = TaperState::InTin;
    lokum_x_ = body_.x - cfg_.follow_gap;
    lokum_facing_ = 1.0f;
    lokum_mode_ = LokumMode::Follow;
    reach_from_ = cfg_.walk_reach;
    reach_to_ = cfg_.walk_reach;
    reach_t_ = 1.0f;
    reach_dur_ = 1.0f;
    reach_out_back_ = false;
    lokum_moving_ = false;
    e_down_ = false;
    e_held_ = 0.0f;
    e_hold_fired_ = false;
    q_down_ = false;
    guide_ = {};
    guide_complete_ = false;
    distinct_hours_ = 1;
    cam_follow_ = true;
    cam_x_ = body_.x;
    cam_v_ = 0.0f;
    look_ahead_ = 0.0f;
    cam_fixed_x_ = body_.x;
    cam_fixed_dist_ = cfg_.cam_distance;
    has_moved_ = false;
    event_count_ = 0;
    feedback_count_ = 0;
}

bool Game::is_state_name(std::string_view name) {
    return name == "start" || name == "t0d" || name == "t1" || name == "t2" || name == "t0n" || name == "t3" ||
           name == "t4" || name == "t6" || name == "foil";
}

std::string_view Game::state_list() {
    return "start t0d t1 t2 t0n t3 t4 t6 foil";
}

bool Game::set_state(std::string_view name) {
    if (!is_state_name(name)) {
        return false;
    }
    reset_world();
    const float dawn = 6.083f;    // the Dawn lens hour (MECHANIC 8.1), used as "Lokum with Dawn"
    const std::int32_t lokum = static_cast<std::int32_t>(FlameId::Lokum);
    const float cottage2 = cfg_.cottage_x[1];
    // Lokum settled at (X, 0, 0.8) of a cottage (CORE_DELTA 6.1).
    auto settle_lokum_at = [this](float x) {
        lokum_x_ = x;
        lokum_mode_ = LokumMode::Stay;
        reach_from_ = cfg_.settled_reach;
        reach_to_ = cfg_.settled_reach;
        reach_t_ = 1.0f;
        reach_dur_ = 1.0f;
    };
    auto frame_at = [this](float x, float dist) {
        cam_follow_ = false;
        cam_fixed_x_ = x;
        cam_fixed_dist_ = dist;
    };
    if (name == "start") {
        // The playable start: sky 18:45, everything unlit, Lale at x 6, Lokum behind her.
    } else if (name == "t0d" || name == "t0n") {
        // Quiet pools only: Lokum and cottage 3's lamp kindled at the sky's own hour (R5.2).
        sky_hour_ = (name == "t0d") ? 12.0f : 20.0f;
        settle_lokum_at(cottage2);
        kindle(lokum, sky_hour_, -1);
        kindle(lamp_flame(2), sky_hour_, -1);
        frame_at(cottage2 + 1.5f, 17.0f);
    } else if (name == "t1") {
        sky_hour_ = 12.0f;   // Lokum with Dawn at cottage 2: cottage 2 is morning
        settle_lokum_at(cottage2);
        kindle(lokum, dawn, -1);
        frame_at(cottage2, 16.0f);
    } else if (name == "t2") {
        sky_hour_ = 12.0f;   // cottage 3's lamp lit Dawn; Lokum walked away (following Lale, walking reach)
        kindle(lokum, dawn, -1);
        kindle(lamp_flame(2), dawn, lokum);
        frame_at(11.0f, 18.0f);
    } else if (name == "t3") {
        sky_hour_ = 20.0f;   // Lokum with Noon at cottage 2: cottage 2 is midday
        settle_lokum_at(cottage2);
        kindle(lokum, 12.0f, -1);
        frame_at(cottage2, 16.0f);
    } else if (name == "t4") {
        sky_hour_ = 20.0f;   // three cottages at three hours, the fourth at the sky
        settle_lokum_at(cottage2);
        kindle(lamp_flame(0), dawn, -1);
        kindle(lokum, 12.0f, -1);
        kindle(lamp_flame(2), 0.0f, -1);
        frame_at(12.0f, 25.0f);
    } else if (name == "t6") {
        // The decoy: the same staging as t1 (Lokum with Dawn at cottage 2), but cottage 2 shows an
        // incoherent set with as many changes against its noon neighbours as t1 has (six).
        sky_hour_ = 12.0f;
        settle_lokum_at(cottage2);
        kindle(lokum, dawn, -1);
        const std::array<std::int32_t, kinds_per_cottage> decoy = {{1, 1, 1, 0, 0, 1, 1, 0}};
        for (std::int32_t k = 0; k < kinds_per_cottage; ++k) {
            things_[idx(1 * kinds_per_cottage + k)].forced = decoy[idx(k)];
        }
        frame_at(cottage2, 16.0f);
    } else if (name == "foil") {
        sky_hour_ = 20.0f;   // a plain scenery lamp, quiet, with no kit inside
        kindle(lamp_flame(4), sky_hour_, -1);
        frame_at(2.5f, 14.0f);
    }
    snap();
    event_count_ = 0;   // the authored kindles are not "events" of play
    feedback_count_ = 0;
    guide_ = {};
    build_frame();
    return true;
}

void Game::set_sky_hour(float h) {
    // Used for -SunturnHour: a jump, so everything resolves fresh (K2), without smoothing.
    sky_hour_ = wrap_hour(h);
    snap();
    build_frame();
}

void Game::snap() {
    // K2: the hysteresis memory is cleared and resolved fresh with entry thresholds; smoothing,
    // dwell and animations jump to their end.
    for (Thing& t : things_) {
        t.inside = {};
        t.owner = -1;
    }
    for (std::int32_t l = 0; l < lamp_count; ++l) {
        flames_[idx(lamp_flame(l))].grow = 1.0f;
    }
    for (Flame& f : flames_) {
        f.bloom_t = 99.0f;
    }
    reach_t_ = reach_dur_;
    step_flames(0.0f);
    resolve_things(0.0f, true);
    step_pools(0.0f, true);
    step_camera(0.0f, true);
    distinct_hours_ = count_hours();
}

// ------------------------------------------------------------------------------------------------
// Flames (R1, R2)
// ------------------------------------------------------------------------------------------------
void Game::push_event(EventKind kind, std::int32_t flame, std::int32_t from, std::int32_t index, std::int32_t flag, float hour) {
    if (event_count_ >= max_events) {
        return;   // a full buffer drops the rest of this update's events (display only)
    }
    Event& e = events_[idx(event_count_)];
    e.kind = kind;
    e.step = step_index_;
    e.flame = flame;
    e.from = from;
    e.index = index;
    e.flag = flag;
    e.hour = hour;
    ++event_count_;
}

void Game::start_bloom(std::int32_t flame, float delay_s) {
    flames_[idx(flame)].bloom_t = -delay_s;
}

void Game::kindle(std::int32_t flame, float hour, std::int32_t from) {
    // R1.2-R1.4: a kindled flame stores one hour and a fresh kindle serial; rekindling replaces both.
    Flame& f = flames_[idx(flame)];
    const bool was_lit = f.lit;
    f.lit = true;
    f.hour = wrap_hour(hour);
    f.serial = next_serial_++;
    if (is_lamp(flame) && !was_lit) {
        f.grow = 0.0f;   // MECHANIC 2.2: a lamp's pool grows from the flame
    }
    start_bloom(flame, from >= 0 ? cfg_.taker_delay_s : 0.0f);
    push_event(EventKind::Kindled, flame, from, -1, was_lit ? 1 : 0, f.hour);
    if (flame == static_cast<std::int32_t>(FlameId::Lokum)) {
        push_feedback(FeedbackKind::LokumKindled, 0.6f, 0.35f, f.point);
    } else if (is_lamp(flame)) {
        push_feedback(FeedbackKind::LampLit, was_lit ? 0.4f : 0.7f, 0.3f, f.point);
    }
}

void Game::put_out(std::int32_t flame) {
    Flame& f = flames_[idx(flame)];
    if (!f.lit) {
        return;
    }
    f.lit = false;
    push_event(EventKind::PutOut, flame, -1, -1, 0, f.hour);
    push_feedback(FeedbackKind::FlameOut, 0.3f, 0.2f, f.point);
}

void Game::meet(std::int32_t a, std::int32_t b) {
    // R2.2: an unlit flame takes the other's hour; if both burn, the one kindled more recently
    // (the higher serial) gives. No fixed flames in the rig.
    const Flame& fa = flames_[idx(a)];
    const Flame& fb = flames_[idx(b)];
    std::int32_t giver = -1;
    std::int32_t taker = -1;
    if (fa.lit && !fb.lit) {
        giver = a;
        taker = b;
    } else if (!fa.lit && fb.lit) {
        giver = b;
        taker = a;
    } else if (fa.lit && fb.lit) {
        giver = (fa.serial > fb.serial) ? a : b;
        taker = (giver == a) ? b : a;
    } else {
        return;   // two cold wicks: nothing happens
    }
    start_bloom(giver, 0.0f);   // the giving flame blooms first, so the direction is visible
    push_event(EventKind::Bloom, giver, -1, -1, 0, flames_[idx(giver)].hour);
    kindle(taker, flames_[idx(giver)].hour, giver);
    // Guide item 3: a door lamp lit with the taper.
    if (giver == static_cast<std::int32_t>(FlameId::Taper) && taker >= lamp_flame(0) && taker <= lamp_flame(3)) {
        if (!guide_[2]) {
            guide_[2] = true;
            push_event(EventKind::GuideDone, -1, -1, 2, 0, 0.0f);
        }
    }
}

// ------------------------------------------------------------------------------------------------
// Focus and prompts (R10)
// ------------------------------------------------------------------------------------------------
std::int32_t Game::focus_target() const {
    // 0 = Lokum, 1 = the tin, 2 + l = lamp l. The nearest along the path wins; ties keep this order.
    std::int32_t best = -1;
    float best_dx = st::float_big;
    const float dlx = lokum_x_ - body_.x;
    const float dlz = cfg_.lokum_z;
    if (std::sqrt(dlx * dlx + dlz * dlz) <= cfg_.kindle_range) {
        best = 0;
        best_dx = st::abs_of(dlx);
    }
    const float tin_x = cfg_.cottage_x[idx(cfg_.tin_cottage)] + cfg_.tin_offset.x;
    const float dtin = st::abs_of(tin_x - body_.x);
    if (dtin <= cfg_.interact_dx && dtin < best_dx) {
        best = 1;
        best_dx = dtin;
    }
    for (std::int32_t l = 0; l < lamp_count; ++l) {
        const float d = st::abs_of(flames_[idx(lamp_flame(l))].point.x - body_.x);
        if (d <= cfg_.interact_dx && d < best_dx) {
            best = 2 + l;
            best_dx = d;
        }
    }
    return best;
}

void Game::compute_prompts() {
    prompt_tap_ = Prompt::None;
    prompt_hold_ = Prompt::None;
    prompt_q_ = Prompt::None;
    if (beat_t_ >= 0.0f) {
        return;   // the kindling beat: Lale's input is locked
    }
    const Flame& lokum = flames_[idx(static_cast<std::int32_t>(FlameId::Lokum))];
    const Flame& taper = flames_[idx(static_cast<std::int32_t>(FlameId::Taper))];
    const bool held = taper_ != TaperState::InTin;
    const std::int32_t focus = focus_target();
    // E at Lokum strikes a fresh flame at the sky's hour (R1.3a). When he already burns, that
    // replaces the hour he carries (R1.4): a prompt of its own; none when his hour is the sky's
    // (a fresh flame would change nothing).
    Prompt strike = Prompt::KindleLokum;
    if (lokum.lit) {
        strike = (st::abs_of(st::hour_delta(lokum.hour, sky_hour_)) < same_hour_h) ? Prompt::None : Prompt::RekindleLokum;
    }
    if (astrolabe_) {
        // Raised: E at Lokum kindles with the chosen light (the rig has only Gok, the sky); no
        // meeting, no sending (R10).
        const float dlx = lokum_x_ - body_.x;
        if (std::sqrt(dlx * dlx + cfg_.lokum_z * cfg_.lokum_z) <= cfg_.kindle_range) {
            prompt_tap_ = strike;
        }
        return;
    }
    prompt_q_ = (lokum_mode_ == LokumMode::Stay) ? Prompt::LokumCome : Prompt::LokumStay;
    if (focus == 0) {
        if (held) {
            if (taper.lit || lokum.lit) {
                prompt_tap_ = Prompt::TaperToLokum;
            }
        } else {
            prompt_tap_ = strike;
        }
        if (lokum.lit) {
            prompt_hold_ = Prompt::PutOutLokum;
        }
    } else if (focus == 1) {
        prompt_tap_ = held ? Prompt::ReturnTaper : Prompt::TakeTaper;
    } else if (focus >= 2) {
        const Flame& lamp = flames_[idx(lamp_flame(focus - 2))];
        if (held && (taper.lit || lamp.lit)) {
            prompt_tap_ = Prompt::TaperToLamp;
        }
        if (!held && lamp.lit) {
            prompt_hold_ = Prompt::PutOutLamp;
        }
    } else if (held && taper.lit) {
        prompt_hold_ = Prompt::PinchTaper;
    }
}

void Game::do_tap() {
    const std::int32_t lokum = static_cast<std::int32_t>(FlameId::Lokum);
    const std::int32_t taper = static_cast<std::int32_t>(FlameId::Taper);
    switch (prompt_tap_) {
        case Prompt::KindleLokum:
        case Prompt::RekindleLokum:
            // MECHANIC 2.2: the kindling beat (Lale kneels, the sky stops); the match strikes at 1.1 s.
            beat_t_ = 0.0f;
            beat_struck_ = false;
            break;
        case Prompt::TakeTaper:
            taper_ = TaperState::HeldUnlit;
            flames_[idx(taper)].exists = true;
            flames_[idx(taper)].lit = false;
            push_event(EventKind::TaperTaken, taper, -1, -1, 0, 0.0f);
            break;
        case Prompt::ReturnTaper: {
            // R1.5: a hand flame goes out when it leaves Lale's hand.
            const bool was_lit = flames_[idx(taper)].lit;
            put_out(taper);
            taper_ = TaperState::InTin;
            flames_[idx(taper)].exists = false;
            push_event(EventKind::TaperReturned, taper, -1, -1, was_lit ? 1 : 0, 0.0f);
            break;
        }
        case Prompt::TaperToLokum:
            meet(taper, lokum);
            break;
        case Prompt::TaperToLamp: {
            const std::int32_t focus = focus_target();
            if (focus >= 2) {
                meet(taper, lamp_flame(focus - 2));
            }
            break;
        }
        default:
            break;
    }
}

void Game::do_hold() {
    switch (prompt_hold_) {
        case Prompt::PutOutLokum:
            put_out(static_cast<std::int32_t>(FlameId::Lokum));
            break;
        case Prompt::PutOutLamp: {
            const std::int32_t focus = focus_target();
            if (focus >= 2) {
                put_out(lamp_flame(focus - 2));
            }
            break;
        }
        case Prompt::PinchTaper:
            put_out(static_cast<std::int32_t>(FlameId::Taper));
            break;
        default:
            break;
    }
}

// ------------------------------------------------------------------------------------------------
// The step
// ------------------------------------------------------------------------------------------------
void Game::update(float dt, const Input& in) {
    event_count_ = 0;
    feedback_count_ = 0;
    const float d = st::clamp_of(dt, 0.0f, 0.25f);
    pending_notches_ += in.turn_notches;
    accumulator_ += d;
    while (accumulator_ >= step_s - 1.0e-6f) {
        step_once(in);
        accumulator_ -= step_s;
    }
    if (accumulator_ < 0.0f) {
        accumulator_ = 0.0f;
    }
    build_frame();
}

void Game::step_once(const Input& in) {
    const float dt = step_s;
    const bool in_beat = beat_t_ >= 0.0f;
    astrolabe_ = in.astrolabe && !in_beat;
    compute_prompts();

    // ---- E: tap decided on release, hold fires at hold_s while held (R10) ----
    if (in_beat) {
        if (in.interact) {
            e_hold_fired_ = true;   // a press during the beat never becomes a tap afterwards
        }
        e_down_ = in.interact;
    } else {
        if (in.interact && !e_down_) {
            e_held_ = 0.0f;
            e_hold_fired_ = false;
        }
        if (in.interact) {
            e_held_ += dt;
            if (!e_hold_fired_ && e_held_ >= cfg_.hold_s) {
                e_hold_fired_ = true;
                do_hold();
            }
        } else if (e_down_ && !e_hold_fired_) {
            do_tap();
        }
        e_down_ = in.interact;
    }
    // ---- Q: on the press (never while the astrolabe is raised; R10) ----
    if (in.companion && !q_down_ && beat_t_ < 0.0f) {
        if (prompt_q_ == Prompt::LokumStay) {
            lokum_mode_ = LokumMode::Stay;
            lokum_moving_ = false;
            reach_from_ = lokum_reach_target();
            reach_to_ = cfg_.settled_reach;
            reach_dur_ = cfg_.bloom_s;
            reach_out_back_ = true;
            reach_t_ = 0.0f;
            push_event(EventKind::LokumStays, 0, -1, -1, 0, 0.0f);
            push_feedback(FeedbackKind::LokumSettled, 0.5f, 0.25f, Vec3{lokum_x_, 0.0f, cfg_.lokum_z});
        } else if (prompt_q_ == Prompt::LokumCome) {
            lokum_mode_ = LokumMode::Follow;
            reach_from_ = lokum_reach_target();
            reach_to_ = cfg_.walk_reach;
            reach_dur_ = cfg_.shrink_s;
            reach_out_back_ = false;
            reach_t_ = 0.0f;
            push_event(EventKind::LokumComes, 0, -1, -1, 0, 0.0f);
        }
    }
    q_down_ = in.companion;

    // ---- the kindling beat ----
    if (beat_t_ >= 0.0f) {
        beat_t_ += dt;
        if (!beat_struck_ && beat_t_ >= cfg_.kindle_strike_s) {
            beat_struck_ = true;
            kindle(static_cast<std::int32_t>(FlameId::Lokum), sky_hour_, -1);   // R1.3a: struck fresh
        }
        if (beat_t_ >= cfg_.kindle_beat_s) {
            beat_t_ = -1.0f;
        }
    }

    // ---- the sky turns with the astrolabe (it stops during the beat) ----
    if (beat_t_ < 0.0f) {
        const float turned = in.turn_axis * cfg_.turn_rate_h * dt + pending_notches_ * cfg_.notch_h;
        sky_hour_ = wrap_hour(sky_hour_ + turned);
    }
    pending_notches_ = 0.0f;

    step_lale(in, dt);
    step_lokum(dt);
    step_flames(dt);
    resolve_things(dt, false);
    step_pools(dt, false);
    step_guide();
    step_camera(dt, false);
    time_s_ += dt;
    ++step_index_;
}

void Game::step_lale(const Input& in, float dt) {
    const bool locked = beat_t_ >= 0.0f || astrolabe_;
    const float move = locked ? 0.0f : st::clamp_of(in.move_x, -1.0f, 1.0f);
    BodyParams p;
    p.walk = cfg_.lale_walk;
    p.hurry = cfg_.lale_hurry;
    p.accel = cfg_.lale_accel;
    p.x0 = cfg_.path_x0;
    p.x1 = cfg_.path_x1;
    if (step_body(body_, p, move, in.hurry, dt)) {
        has_moved_ = true;
    }
}

void Game::push_feedback(FeedbackKind kind, float strength, float duration_s, Vec3 pos) {
    if (feedback_count_ >= max_feedback) {
        return;
    }
    Feedback& f = feedback_[idx(feedback_count_)];
    f.kind = kind;
    f.strength = st::clamp01(strength);
    f.duration_s = duration_s;
    f.pos = pos;
    ++feedback_count_;
}

float Game::lokum_reach_target() const {
    const float k = (reach_dur_ > 0.0f) ? st::clamp01(reach_t_ / reach_dur_) : 1.0f;
    const float e = reach_out_back_ ? out_back(k) : ease_in_out(k);
    return reach_from_ + (reach_to_ - reach_from_) * e;
}

void Game::step_lokum(float dt) {
    // MECHANIC 5: slow (about 0.6 m/s); he follows Lale or stays where he was told to.
    if (lokum_mode_ == LokumMode::Follow && beat_t_ < 0.0f) {
        const float target = body_.x - body_.facing * cfg_.follow_gap;
        const float d = target - lokum_x_;
        if (lokum_moving_) {
            if (st::abs_of(d) <= 0.05f) {
                lokum_moving_ = false;
            }
        } else if (st::abs_of(d) > 0.3f) {
            lokum_moving_ = true;
        }
        if (lokum_moving_) {
            const float stride = st::min_of(st::abs_of(d), cfg_.lokum_speed * dt);
            lokum_x_ += st::sign_of(d) * stride;
            lokum_facing_ = d > 0.0f ? 1.0f : -1.0f;
        }
    } else {
        lokum_moving_ = false;
    }
    lokum_x_ = st::clamp_of(lokum_x_, cfg_.path_x0, cfg_.path_x1);
    reach_t_ = st::min_of(reach_t_ + dt, reach_dur_);
}

void Game::step_flames(float dt) {
    const std::int32_t lokum = static_cast<std::int32_t>(FlameId::Lokum);
    const std::int32_t taper = static_cast<std::int32_t>(FlameId::Taper);
    // R3.1 flame points: fixed offsets.
    Flame& lf = flames_[idx(lokum)];
    const bool staying = lokum_mode_ == LokumMode::Stay;
    lf.point = Vec3{lokum_x_, staying ? cfg_.settled_y : cfg_.walk_y, cfg_.lokum_z};
    lf.reach = lf.lit ? lokum_reach_target() : 0.0f;   // R3.2: gameplay uses the animated value
    Flame& tf = flames_[idx(taper)];
    tf.point = Vec3{body_.x + cfg_.hand_forward * body_.facing, cfg_.hand_up, 0.0f};
    tf.reach = (tf.exists && tf.lit) ? cfg_.taper_reach : 0.0f;
    for (std::int32_t l = 0; l < lamp_count; ++l) {
        Flame& f = flames_[idx(lamp_flame(l))];
        if (l < cottage_count) {
            f.point = Vec3{cfg_.cottage_x[idx(l)] + cfg_.lamp_offset.x, cfg_.lamp_offset.y, cfg_.lamp_offset.z};
        } else {
            f.point = cfg_.post_lamp;
        }
        if (f.lit) {
            f.grow = (cfg_.lamp_grow_s > 0.0f) ? st::min_of(1.0f, f.grow + dt / cfg_.lamp_grow_s) : 1.0f;
            f.reach = f.base_reach * ease_out_cubic(f.grow);
        } else {
            f.reach = 0.0f;
        }
    }
    for (Flame& f : flames_) {
        if (f.bloom_t < 50.0f) {
            f.bloom_t += dt;
        }
        f.quiet = f.lit && is_quiet(cfg_, f.hour, sky_hour_);
    }
}

void Game::resolve_things(float dt, bool snap_now) {
    for (std::int32_t i = 0; i < thing_count; ++i) {
        Thing& t = things_[idx(i)];
        // R3.5 + R5.1: which pools reach the anchor.
        std::array<PoolCandidate, flame_count> cand = {};
        for (std::int32_t f = 0; f < flame_count; ++f) {
            const Flame& fl = flames_[idx(f)];
            PoolCandidate& c = cand[idx(f)];
            if (!fl.lit || !fl.exists || fl.reach <= 0.0f) {
                t.inside[idx(f)] = false;
                continue;
            }
            c.distance = st::distance(t.anchor, fl.point);
            c.inside = in_pool(t.inside[idx(f)], c.distance, fl.reach, cfg_.exit_margin);
            c.quiet = fl.quiet;
            t.inside[idx(f)] = c.inside;
        }
        // R5.2 owner, R5.3 local hour (hours never mix).
        t.owner = pick_owner(cand, t.owner, cfg_.switch_margin);
        t.local_hour = (t.owner >= 0) ? flames_[idx(t.owner)].hour : sky_hour_;
        t.target = (t.forced >= 0) ? t.forced : thing_state_for(cfg_, t.kind, t.local_hour);
        const std::int32_t before = t.shown;
        if (snap_now || t.forced >= 0 || t.kind != ThingKind::Cat) {
            t.shown = t.target;
            t.pending = t.target;
            t.pending_t = 0.0f;
        } else {
            // R6.5: an actor reacts after the hour at its home spot has held actor_dwell_s.
            if (t.target == t.shown) {
                t.pending = t.shown;
                t.pending_t = 0.0f;
            } else {
                if (t.target != t.pending) {
                    t.pending = t.target;
                    t.pending_t = 0.0f;
                }
                t.pending_t += dt;
                if (t.pending_t >= cfg_.actor_dwell_s - 1.0e-6f) {
                    t.shown = t.pending;
                    t.pending_t = 0.0f;
                }
            }
        }
        // R6.6: outputs are smoothed (never sweeping through the hours between: weights per state).
        const std::int32_t n = kind_state_count(t.kind);
        for (std::int32_t s = 0; s < max_states; ++s) {
            const float goal = (s < n && s == t.shown) ? 1.0f : 0.0f;
            float& w = t.weight[idx(s)];
            w = snap_now ? goal : st::move_toward(w, goal, (cfg_.smooth_s > 0.0f) ? dt / cfg_.smooth_s : 1.0f);
        }
        if (!snap_now && t.shown != before) {
            push_event(EventKind::ThingChanged, t.owner, t.owner, i, t.shown, t.local_hour);
        }
    }
}

void Game::step_pools(float dt, bool snap_now) {
    for (std::int32_t f = 0; f < flame_count; ++f) {
        Flame& fl = flames_[idx(f)];
        const float target = (fl.lit && fl.exists && !fl.quiet && fl.reach > 0.0f) ? 1.0f : 0.0f;
        fl.pool_strength = snap_now ? target
                                    : st::move_toward(fl.pool_strength, target,
                                                      (cfg_.pool_fade_s > 0.0f) ? dt / cfg_.pool_fade_s : 1.0f);
        bool answered = false;
        for (const Thing& t : things_) {
            answered = answered || t.inside[idx(f)];
        }
        // R7.3: full strength only where something of the place answers, faintly otherwise.
        fl.answer = answered ? 1.0f : cfg_.mote_faint;
        if (fl.lit && fl.exists) {
            fl.mote_point = fl.point;
            fl.mote_reach = fl.reach;
            fl.mote_band = band_of(cfg_, fl.hour);
        }
    }
}

std::int32_t Game::count_hours() const {
    // Hours alive on the street: the things' local hours, those within quiet_h counting as one.
    std::array<float, thing_count> seen = {};
    std::int32_t count = 0;
    for (const Thing& t : things_) {
        bool same = false;
        for (std::int32_t j = 0; j < count; ++j) {
            same = same || st::abs_of(st::hour_delta(seen[idx(j)], t.local_hour)) <= cfg_.quiet_h;
        }
        if (!same) {
            seen[idx(count)] = t.local_hour;
            ++count;
        }
    }
    return count;
}

void Game::step_guide() {
    const Flame& lokum = flames_[idx(static_cast<std::int32_t>(FlameId::Lokum))];
    // 1: kindle Lokum.
    if (!guide_[0] && lokum.lit) {
        guide_[0] = true;
        push_event(EventKind::GuideDone, -1, -1, 0, 0, 0.0f);
    }
    // 2: turn the sky at least three hours away from his flame while it burns.
    if (!guide_[1] && lokum.lit && st::abs_of(st::hour_delta(lokum.hour, sky_hour_)) >= 3.0f) {
        guide_[1] = true;
        push_event(EventKind::GuideDone, -1, -1, 1, 0, 0.0f);
    }
    // 3: set in meet().
    // 4: three different hours alive on the street at once (hours within quiet_h count as one).
    const std::int32_t count = count_hours();
    distinct_hours_ = count;
    if (!guide_[3] && count >= 3) {
        guide_[3] = true;
        push_event(EventKind::GuideDone, -1, -1, 3, 0, 0.0f);
    }
    if (!guide_complete_ && guide_[0] && guide_[1] && guide_[2] && guide_[3]) {
        guide_complete_ = true;
        push_event(EventKind::GuideComplete, -1, -1, -1, 0, 0.0f);
    }
}

void Game::step_camera(float dt, bool snap_now) {
    if (!cam_follow_ && has_moved_) {
        cam_follow_ = true;   // an authored framing holds until the player walks
        cam_x_ = cam_fixed_x_;
        cam_v_ = 0.0f;
    }
    if (!cam_follow_) {
        cam_x_ = cam_fixed_x_;
        cam_v_ = 0.0f;
        return;
    }
    look_ahead_ = st::move_toward(look_ahead_, has_moved_ ? body_.facing * cfg_.cam_look_ahead : 0.0f, 1.5f * dt);
    const float target = body_.x + look_ahead_;
    if (snap_now) {
        cam_x_ = target;
        cam_v_ = 0.0f;
        return;
    }
    const float w = cfg_.cam_omega;
    const float accel = w * w * (target - cam_x_) - 2.0f * w * cam_v_;
    cam_v_ += accel * dt;
    cam_x_ += cam_v_ * dt;
}

// ------------------------------------------------------------------------------------------------
// The frame
// ------------------------------------------------------------------------------------------------
void Game::build_frame() {
    compute_prompts();
    Frame& o = frame_;
    o.time_s = time_s_;
    o.step_index = step_index_;
    o.sky_hour = sky_hour_;
    o.sky_band = band_of(cfg_, sky_hour_);
    o.sun_lux = sun_lux_at(cfg_, sky_hour_);
    o.day = st::smoothstep(cfg_.mote_day_lux0, cfg_.mote_day_lux1, o.sun_lux);

    o.lale_pos = Vec3{body_.x, body_.y, 0.0f};
    o.lale_facing = body_.facing;
    if (beat_t_ >= 0.0f) {
        const float down = st::clamp01(beat_t_ / 0.3f);
        const float up = st::clamp01((cfg_.kindle_beat_s - beat_t_) / 0.3f);
        o.lale_kneel = ease_in_out(st::min_of(down, up));
    } else {
        o.lale_kneel = 0.0f;
    }
    o.astrolabe = astrolabe_;
    o.lokum_pos = Vec3{lokum_x_, 0.0f, cfg_.lokum_z};
    o.lokum_facing = lokum_facing_;
    o.lokum_staying = lokum_mode_ == LokumMode::Stay;
    o.lokum_settled = o.lokum_staying;
    o.taper = (taper_ == TaperState::InTin)
                  ? TaperState::InTin
                  : (flames_[idx(static_cast<std::int32_t>(FlameId::Taper))].lit ? TaperState::HeldLit : TaperState::HeldUnlit);
    o.tin_pos = Vec3{cfg_.cottage_x[idx(cfg_.tin_cottage)] + cfg_.tin_offset.x, cfg_.tin_offset.y, cfg_.tin_offset.z};

    // ---- things ----
    for (std::int32_t i = 0; i < thing_count; ++i) {
        const Thing& t = things_[idx(i)];
        ThingView& v = o.things[idx(i)];
        v.kind = t.kind;
        v.cottage = t.cottage;
        v.anchor = t.anchor;
        v.local_hour = t.local_hour;
        v.owner = t.owner;
        v.state = t.shown;
        v.state_count = kind_state_count(t.kind);
        v.weight = t.weight;
        v.forced = t.forced >= 0;
        if (t.kind == ThingKind::Window) {
            v.color = cfg_.window_color;
            v.emissive = t.weight[1] * cfg_.window_nits;
        } else {
            v.color = st::rgb(1.0f, 1.0f, 1.0f);
            v.emissive = 0.0f;
        }
    }

    // ---- flames, pool lights and the shadow cap (MECHANIC 4 layer 3) ----
    std::int32_t shadowed = 0;
    const std::int32_t lokum = static_cast<std::int32_t>(FlameId::Lokum);
    for (Flame& f : flames_) {
        f.shadows = false;
    }
    if (flames_[idx(lokum)].lit && lokum_mode_ == LokumMode::Stay && cfg_.max_shadowed > 0) {
        flames_[idx(lokum)].shadows = true;   // a settled Lokum
        ++shadowed;
    }
    // ...and the prop flames nearest the frame centre (walking Lokum and hand flames never).
    const std::int32_t lamp_slots = st::max_of(std::int32_t{0}, cfg_.max_shadowed - 1);
    for (std::int32_t n = 0; n < lamp_slots && shadowed < cfg_.max_shadowed; ++n) {
        std::int32_t pick = -1;
        float pick_d = st::float_big;
        for (std::int32_t l = 0; l < lamp_count; ++l) {
            const Flame& f = flames_[idx(lamp_flame(l))];
            const float d = st::abs_of(f.point.x - cam_x_);
            if (f.lit && !f.shadows && d < pick_d) {
                pick = lamp_flame(l);
                pick_d = d;
            }
        }
        if (pick < 0) {
            break;
        }
        flames_[idx(pick)].shadows = true;
        ++shadowed;
    }
    for (std::int32_t fi = 0; fi < flame_count; ++fi) {
        const Flame& f = flames_[idx(fi)];
        FlameView& v = o.flames[idx(fi)];
        v.point = f.point;
        v.exists = f.exists;
        v.lit = f.lit && f.exists;
        v.hour = f.hour;
        v.serial = f.serial;
        v.band = band_of(cfg_, f.hour);
        v.band_color = cfg_.band_color[idx(v.band)];
        v.reach = f.reach;
        v.quiet = f.quiet;
        v.pool_strength = f.pool_strength;
        v.answer = f.answer;
        v.bloom = bloom_curve(f.bloom_t, cfg_.flame_bloom_s);
        float cd = cfg_.lamp_cd;
        if (fi == lokum) {
            cd = cfg_.lokum_cd;
        } else if (fi == static_cast<std::int32_t>(FlameId::Taper)) {
            cd = cfg_.taper_cd;
        } else if (fi == lamp_flame(cottage_count)) {
            cd = cfg_.post_cd;
        }
        const float grow = is_lamp(fi) ? ease_out_cubic(f.grow) : 1.0f;
        v.candela = v.lit ? cd * grow * v.bloom : 0.0f;
        v.light_color = st::lerp(cfg_.candle_warm, v.band_color, cfg_.light_blend);
        v.light_radius = st::max_of(0.5f, f.reach * cfg_.attenuation_k);
        v.shadows = v.lit && f.shadows;
        v.glass_emissive = v.lit ? cfg_.glass_nits * v.bloom : 0.0f;
    }

    build_motes();

    o.guide = guide_;
    std::int32_t shown = 1;
    while (shown < guide_count && guide_[idx(shown - 1)]) {
        ++shown;
    }
    o.guide_shown = shown;
    o.guide_complete = guide_complete_;
    o.prompt_tap = prompt_tap_;
    o.prompt_hold = prompt_hold_;
    o.prompt_q = prompt_q_;
    o.hold_progress = (e_down_ && !e_hold_fired_ && prompt_hold_ != Prompt::None && cfg_.hold_s > 0.0f)
                          ? st::clamp01(e_held_ / cfg_.hold_s)
                          : 0.0f;
    o.distinct_hours = distinct_hours_;

    // ---- camera (TECH_SPEC 8 numbers; wider framings rise a little) ----
    const float dist = cam_follow_ ? cfg_.cam_distance : cam_fixed_dist_;
    const float extra = dist - cfg_.cam_distance;
    const float height = cfg_.cam_height + 0.1f * extra;
    const float target_y = cfg_.cam_target_y + 0.04f * extra;
    o.camera.pos = Vec3{cam_x_, height, -dist};
    o.camera.target = Vec3{cam_x_, target_y, 0.0f};
    o.camera.fov_v = cfg_.cam_fov_v;
    o.camera.focus_m = std::sqrt(dist * dist + (height - target_y) * (height - target_y));
    o.camera.fstop = cfg_.cam_fstop;

    o.events = events_;
    o.event_count = event_count_;
    o.feedback = feedback_;
    o.feedback_count = feedback_count_;
    o.lale_on_ground = body_.on_ground;
    o.lale_velocity = Vec3{body_.vx, body_.vy, 0.0f};
}

void Game::build_motes() {
    // R7.3: dust turning in the light, scattered through the pool and thinning to nothing at its
    // reach (no ring, no globe); only non-quiet pools; deterministic phases; larger by day.
    Frame& o = frame_;
    o.mote_count = 0;
    const float size = st::lerp(cfg_.mote_size_night, cfg_.mote_size_day, o.day);
    const float bright = st::lerp(cfg_.mote_intensity_night, cfg_.mote_intensity_day, o.day);
    for (std::int32_t fi = 0; fi < flame_count; ++fi) {
        const Flame& f = flames_[idx(fi)];
        if (f.pool_strength <= 0.001f || f.mote_reach <= 0.05f) {
            continue;
        }
        const float reach = f.mote_reach;
        const std::int32_t n = st::clamp_of(static_cast<std::int32_t>(std::lround(cfg_.mote_per_m * reach)),
                                            cfg_.mote_min, cfg_.mote_max);
        const std::int32_t band = f.mote_band;
        const Color color = cfg_.band_color[idx(band)];
        const float fade = std::sqrt(f.pool_strength);
        for (std::int32_t k = 0; k < n && o.mote_count < max_motes; ++k) {
            const std::uint32_t a = static_cast<std::uint32_t>(fi) + 1u;
            const std::uint32_t b = static_cast<std::uint32_t>(k);
            const float h1 = hash01(a, b, 1u);
            const float h2 = hash01(a, b, 2u);
            const float h3 = hash01(a, b, 3u);
            const float h4 = hash01(a, b, 4u);
            const float h5 = hash01(a, b, 5u);
            const float theta = st::two_pi_f * h1;
            const float cos_phi = 2.0f * h2 - 1.0f;
            const float sin_phi = std::sqrt(st::max_of(0.0f, 1.0f - cos_phi * cos_phi));
            const float r = reach * std::pow(h3, 0.55f);   // denser inside than at the edge
            Vec3 base = f.mote_point + Vec3{r * sin_phi * std::cos(theta), r * cos_phi, r * sin_phi * std::sin(theta)};
            if (base.y < 0.05f) {
                base.y = 0.05f + (0.05f - base.y) * 0.5f;   // never below the ground
            }
            const float p = frac(h4 + time_s_ * mote_rate(band) * (0.7f + 0.6f * h5));
            Vec3 pos = base + mote_drift(band, p, h5);
            pos.y = st::max_of(pos.y, 0.02f);   // drift never takes a mote into the ground
            const float rn = st::distance(pos, f.mote_point) / reach;
            const float edge = 1.0f - st::smoothstep(0.55f, 1.0f, rn);
            const float life = std::sin(st::pi_f * p);
            const float scale = size * (0.6f + 0.8f * h5) * life * edge * fade;
            if (scale < 0.002f) {
                continue;
            }
            MoteView& m = o.motes[idx(o.mote_count)];
            m.pos = pos;
            m.scale = scale;
            m.intensity = bright * f.answer * edge * fade;
            m.band = band;
            m.flame = fi;
            m.color = color;
            ++o.mote_count;
        }
    }
}

std::uint64_t Game::digest() const {
    Digest d;
    const Frame& o = frame_;
    d.f(o.time_s);
    d.i(o.step_index);
    d.f(o.sky_hour);
    d.v3(o.lale_pos);
    d.f(o.lale_facing);
    d.f(o.lale_kneel);
    d.v3(o.lokum_pos);
    d.i(o.lokum_staying ? 1 : 0);
    d.i(static_cast<std::int64_t>(o.taper));
    for (const ThingView& t : o.things) {
        d.f(t.local_hour);
        d.i(t.owner);
        d.i(t.state);
        for (float w : t.weight) {
            d.f(w);
        }
        d.f(t.emissive);
    }
    for (const FlameView& f : o.flames) {
        d.v3(f.point);
        d.i(f.lit ? 1 : 0);
        d.f(f.hour);
        d.i(f.serial);
        d.f(f.reach);
        d.f(f.pool_strength);
        d.f(f.candela);
        d.c(f.light_color);
        d.i(f.shadows ? 1 : 0);
        d.f(f.bloom);
    }
    d.i(o.mote_count);
    for (std::int32_t m = 0; m < o.mote_count; ++m) {
        d.v3(o.motes[idx(m)].pos);
        d.f(o.motes[idx(m)].scale);
        d.f(o.motes[idx(m)].intensity);
    }
    for (bool g : o.guide) {
        d.i(g ? 1 : 0);
    }
    d.i(static_cast<std::int64_t>(o.prompt_tap));
    d.i(static_cast<std::int64_t>(o.prompt_hold));
    d.i(static_cast<std::int64_t>(o.prompt_q));
    d.v3(o.camera.pos);
    return d.h;
}

}  // namespace stdemo
