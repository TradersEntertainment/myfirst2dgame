// st_lokum.cpp - Lokum, an active partner (see st_lokum.h). Builder 4 of the gameplay rework
// (docs/handoff/reports/gameplay__PROGRESS.md): following, the hidden catch-up, the springboard, the sent shell (withdraw,
// slide, walls, ground lamps, buttons, weight plates), gathering, the golden shell, the view.
#include "st_lokum.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_body.h"
#include "st_boss.h"
#include "st_combat.h"
#include "st_combat_types.h"
#include "st_foes.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"
#include "st_strike.h"
#include "st_strike_events.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace lokum_detail {

constexpr std::string_view mode_names[] = {"follow", "hurry", "wait", "withdraw", "slide", "stopped", "on_plate", "hidden"};
constexpr std::string_view event_names[] = {"withdrew",    "sent",       "shell_stopped", "plate_held",
                                            "plate_left",  "button",     "lamp_lit",      "springboard",
                                            "caught_up",   "returned",   "golden_ready",  "golden_used"};
static_assert(sizeof(event_names) / sizeof(event_names[0]) == static_cast<std::size_t>(LokumEventKind::Count),
              "one name per Lokum event");

constexpr float dt = body_step_dt;
constexpr float contact_tol = 1.0e-4f;
constexpr float plate_tol = 0.05f;    // m: the shell's feet on a plate's top area (its floor) within this
constexpr float walk_probe = 0.3f;    // m: the catch-up samples the floor between him and her this often
constexpr float unbounded = 1.0e8f;   // a view edge beyond this is "no camera" (tests, tools): nothing is out of view

std::size_t idx(std::int32_t i) { return static_cast<std::size_t>(i); }

void push(LokumOut& out, LokumEventKind k, std::uint32_t step, Vec2 at, std::int32_t subject, std::int32_t value) {
    LokumEvent e;
    e.kind = k;
    e.step = step;
    e.at = at;
    e.subject = subject;
    e.value = value;
    out.push(e);
}

void set_mode(LokumState& s, LokumMode m) {
    s.mode = m;
    s.mode_steps = 0;
}

float half_width(const FacingBox& b) { return 0.5f * (b.x1 - b.x0); }

bool visible_mode(LokumMode m) { return m != LokumMode::Hidden; }

bool walking_mode(LokumMode m) { return m == LokumMode::Follow || m == LokumMode::Hurry || m == LokumMode::Wait; }

// The floor under x within step_up of y (no terrain: y itself).
bool floor_at(const TerrainView& terrain, const LokumTuning& t, float x, float y, float& floor_y) {
    if (terrain.collision == nullptr) {
        floor_y = y;
        return true;
    }
    return terrain_floor_below(terrain, TerrainUser::Lokum, x, y, t.step_up, t.step_up, floor_y);
}

// Moves him (or his shell: `who`) dx along his floor: walls stop it (hit), it follows steps of step_up, off an edge it
// falls (still moving sideways), landing on the floor under it. Returns the distance moved sideways.
float move_on_terrain(LokumState& s, const LokumTuning& t, const TerrainView& terrain, TerrainUser who, float hw, float h, float dx,
                      bool& hit) {
    hit = false;
    float moved = dx;
    if (dx != 0.0f) moved = terrain_sweep_x(terrain, who, s.feet, hw, h, t.step_up, dx, hit);
    s.feet.x += moved;
    if (terrain.collision == nullptr) {
        s.grounded = true;
        s.vel.y = 0.0f;
        return moved;
    }
    float floor_y = 0.0f;
    if (s.grounded) {
        if (terrain_floor_below(terrain, who, s.feet.x, s.feet.y, t.step_up, t.step_up, floor_y)) {
            s.feet.y = floor_y;
            s.vel.y = 0.0f;
            return moved;
        }
        s.grounded = false;   // off an edge
        s.vel.y = 0.0f;
    }
    s.vel.y -= t.gravity * dt;
    const float drop = max_of(0.0f, -s.vel.y * dt);
    if (s.vel.y <= 0.0f && terrain_floor_below(terrain, who, s.feet.x, s.feet.y, contact_tol, drop + contact_tol, floor_y)) {
        s.feet.y = floor_y;
        s.grounded = true;
        s.vel.y = 0.0f;
    } else {
        s.feet.y += s.vel.y * dt;
    }
    return moved;
}

// Whether he can walk from from_x to to_x on the floor near y: no wall between, a floor all along (steps of step_up).
bool walkable(const LokumTuning& t, const TerrainView& terrain, float from_x, float to_x, float y) {
    if (terrain.collision == nullptr) return true;
    float fy = 0.0f;
    if (!floor_at(terrain, t, from_x, y, fy)) return false;
    bool hit = false;
    terrain_sweep_x(terrain, TerrainUser::Lokum, Vec2{from_x, fy}, half_width(t.body), t.body.y1, t.step_up, to_x - from_x, hit);
    if (hit) return false;
    const float d = to_x - from_x;
    const std::int32_t n = max_of(1, static_cast<std::int32_t>(std::ceil(std::fabs(d) / walk_probe)));
    float prev = fy;
    for (std::int32_t k = 1; k <= n; ++k) {
        const float x = from_x + d * static_cast<float>(k) / static_cast<float>(n);
        float next = 0.0f;
        if (!terrain_floor_below(terrain, TerrainUser::Lokum, x, prev, t.step_up, t.step_up, next)) return false;
        prev = next;
    }
    return true;
}

void hide(LokumState& s) {
    set_mode(s, LokumMode::Hidden);
    s.vel = Vec2{};
    s.her_still_steps = 0;
}

// He is placed behind her at her stop (st_lokum.h: just out of view when a clear floor leads in, else catch_up_offset
// behind her, else at her feet).
void catch_up(LokumState& s, const LokumTuning& t, const LokumStepIn& in, LokumOut& out) {
    const BodyMotion& her = *in.body;
    const std::int32_t behind = her.facing < 0 ? 1 : -1;
    const float dest = her.pos.x + static_cast<float>(behind) * t.follow_near;   // where he walks to
    float x = her.pos.x;
    float y = her.pos.y;
    LokumMode mode = LokumMode::Wait;
    bool placed = false;
    if (in.view_x0 > -unbounded && in.view_x1 < unbounded) {
        const float ex = behind < 0 ? in.view_x0 - t.view_margin - t.body.x1 : in.view_x1 + t.view_margin - t.body.x0;
        float fy = 0.0f;
        // nearer than catch_up_behind by the margin, or he would be hidden again at once (a very wide view)
        if (std::fabs(ex - her.pos.x) < t.catch_up_behind - t.view_margin && floor_at(in.terrain, t, ex, her.pos.y, fy) &&
            walkable(t, in.terrain, ex, dest, fy)) {
            x = ex;
            y = fy;
            mode = LokumMode::Hurry;
            placed = true;
        }
    }
    if (!placed) {
        const float ox = her.pos.x + static_cast<float>(behind) * t.catch_up_offset;
        float fy = 0.0f;
        if (floor_at(in.terrain, t, ox, her.pos.y, fy) && walkable(t, in.terrain, ox, her.pos.x, fy)) {
            x = ox;
            y = fy;
            placed = true;
        }
    }
    if (!placed) {
        float fy = 0.0f;
        if (floor_at(in.terrain, t, her.pos.x, her.pos.y, fy)) y = fy;
    }
    s.feet = Vec2{x, y};
    s.prev_feet = s.feet;
    s.vel = Vec2{};
    s.grounded = true;
    s.facing = x <= her.pos.x ? 1 : -1;
    set_mode(s, mode);
    s.her_still_steps = 0;
    push(out, LokumEventKind::CaughtUp, s.step, s.feet, -1, 0);
}

// Following (Follow / Hurry / Wait): st_lokum.h's reading of "2 - 6 m behind at a tortoise's walk".
void follow(LokumState& s, const LokumTuning& t, const LokumStepIn& in) {
    const BodyMotion& her = *in.body;
    const float dxh = her.pos.x - s.feet.x;
    const float dist = std::fabs(dxh);
    const std::int32_t dir = dxh > 0.0f ? 1 : (dxh < 0.0f ? -1 : s.facing);
    LokumMode m = s.mode;
    if (dist > t.hurry_from) {
        m = LokumMode::Hurry;
    } else if (m == LokumMode::Hurry && dist <= t.follow_far) {
        m = LokumMode::Follow;
    }
    if (m == LokumMode::Wait && dist > t.follow_far) m = LokumMode::Follow;
    if (m == LokumMode::Follow && dist <= t.follow_near) m = LokumMode::Wait;
    if (m != s.mode) set_mode(s, m);
    const float speed = m == LokumMode::Hurry ? t.hurry_speed : (m == LokumMode::Follow ? t.walk_speed : 0.0f);
    const float room = max_of(0.0f, dist - t.follow_near);   // never nearer than 2 m by walking
    const float dx = static_cast<float>(dir) * min_of(speed * dt, room);
    bool hit = false;
    const float moved = move_on_terrain(s, t, in.terrain, TerrainUser::Lokum, half_width(t.body), t.body.y1, dx, hit);
    s.vel.x = moved / dt;
    s.facing = dir;
    if (t.walk_stride > 0.0f) {
        s.walked += std::fabs(moved);
        if (s.walked >= t.walk_stride) s.walked -= t.walk_stride * std::floor(s.walked / t.walk_stride);
    }
    if (!s.grounded && -s.vel.y > t.lost_fall_speed) {
        hide(s);   // no floor under him: lost, there at her next stop
        return;
    }
    const float after = std::fabs(her.pos.x - s.feet.x);
    if (after > t.catch_up_behind && lokum_out_of_view(s, t, in.view_x0, in.view_x1)) hide(s);
}

// The sliding shell's box over this step (from where it was to where it is).
Box2 swept_shell_box(const LokumState& s, const LokumTuning& t) {
    const Box2 a = facing_box_world(t.shell_box, s.prev_feet, s.shell_dir);
    const Box2 b = facing_box_world(t.shell_box, s.feet, s.shell_dir);
    Box2 u;
    u.lo = Vec2{min_of(a.lo.x, b.lo.x), min_of(a.lo.y, b.lo.y)};
    u.hi = Vec2{max_of(a.hi.x, b.hi.x), max_of(a.hi.y, b.hi.y)};
    return u;
}

// REWORK 15.13: an unlit ground lamp the shell passes takes his candle's hour through the meeting rule (a lamp that
// refuses the hour stays dark; a lit lamp keeps its hour: the shell lights, it never overwrites; his candle never takes).
void light_ground_lamps(LokumState& s, const LokumTuning& t, const LokumStepIn& in, const Box2& swept, LokumOut& out) {
    if (in.lamps == nullptr || !s.candle.lit) return;
    StrikeWorld& w = *in.lamps;
    for (std::size_t i = 0; i < w.points.size(); ++i) {
        const StrikePoint& pt = w.points[i];
        if (pt.kind != StrikeKind::Port || !pt.present || pt.lamp < 0 || idx(pt.lamp) >= w.lamps.size()) continue;
        if (pt.at.x < swept.lo.x || pt.at.x > swept.hi.x) continue;
        const float up = pt.at.y - s.feet.y;
        if (up < 0.0f || up > t.ground_lamp_height) continue;
        StrikeLamp& lamp = w.lamps[idx(pt.lamp)];
        if (lamp.lokum || lamp.lit || preview_meeting(s.candle, lamp) != MeetingKind::PoleGives) continue;
        PoleFlame candle = s.candle;   // a copy: his candle keeps its hour
        const MeetingResult r = apply_meeting(candle, lamp, s.step);
        if (!r.lamp_kindled) continue;
        if (in.strike_events != nullptr) {
            StrikeEvent k;
            k.kind = StrikeEventKind::Kindle;
            k.target = StrikeTargetKind::Port;
            k.contact = StrikeContact::None;
            k.step = s.step;
            k.at = lamp.flame;
            k.strength = 1.0f;
            k.point = static_cast<std::int32_t>(i);
            k.airborne = false;
            k.hour_min = r.hour_min;
            in.strike_events->push(k);
        }
        out.lamp_lit = pt.lamp;
        push(out, LokumEventKind::LampLit, s.step, lamp.flame, pt.lamp, r.hour_min);
    }
}

bool on_plate(const LokumPlate& p, Vec2 feet) {
    return feet.x >= p.box.lo.x && feet.x <= p.box.hi.x && feet.y >= p.box.lo.y - plate_tol && feet.y <= p.box.hi.y + plate_tol;
}

void begin_slide(LokumState& s, LokumOut& out) {
    set_mode(s, LokumMode::Slide);
    s.shell_from = s.feet;
    s.shell_travel = 0.0f;
    s.shell_blocked = false;
    s.shell_hits = 0;
    ++s.slide;
    push(out, LokumEventKind::Sent, s.step, s.feet, -1, s.shell_dir);
}

// One step of the sent shell.
void slide(LokumState& s, LokumWorld& world, const LokumTuning& t, const LokumStepIn& in, LokumOut& out) {
    float dx = 0.0f;
    if (!s.shell_blocked && s.shell_travel < t.shell_range) {
        dx = static_cast<float>(s.shell_dir) * min_of(t.shell_speed * dt, t.shell_range - s.shell_travel);
    }
    bool hit = false;
    const float moved = move_on_terrain(s, t, in.terrain, TerrainUser::Shell, half_width(t.shell_box), t.shell_box.y1, dx, hit);
    s.shell_travel += std::fabs(moved);
    if (hit) s.shell_blocked = true;
    s.vel.x = moved / dt;
    s.facing = s.shell_dir;
    const Box2 swept = swept_shell_box(s, t);
    light_ground_lamps(s, t, in, swept, out);
    for (std::size_t i = 0; i < world.buttons.size(); ++i) {
        LokumButton& b = world.buttons[i];
        if (b.pressed || !boxes_overlap(swept, b.box)) continue;
        b.pressed = true;
        push(out, LokumEventKind::ButtonPressed, s.step, box_centre(b.box), static_cast<std::int32_t>(i), 0);
    }
    for (std::size_t i = 0; i < world.plates.size(); ++i) {
        LokumPlate& p = world.plates[i];
        if (p.held || !s.grounded || !on_plate(p, s.feet)) continue;
        // on its middle when nothing stands between
        const float mid = 0.5f * (p.box.lo.x + p.box.hi.x);
        bool wall = false;
        const float to_mid =
            terrain_sweep_x(in.terrain, TerrainUser::Shell, s.feet, half_width(t.shell_box), t.shell_box.y1, t.step_up, mid - s.feet.x, wall);
        if (!wall) s.feet.x += to_mid;
        s.vel = Vec2{};
        p.held = true;
        s.plate = static_cast<std::int32_t>(i);
        set_mode(s, LokumMode::OnPlate);
        out.plates_changed = true;
        push(out, LokumEventKind::PlateHeld, s.step, s.feet, static_cast<std::int32_t>(i), 0);
        return;
    }
    if (!s.grounded && -s.vel.y > t.lost_fall_speed) {
        hide(s);   // the shell fell where there is no floor: he is there at her next stop
        return;
    }
    if (s.grounded && (s.shell_blocked || s.shell_travel >= t.shell_range - contact_tol)) {
        s.vel = Vec2{};
        set_mode(s, LokumMode::Stopped);
        push(out, LokumEventKind::ShellStopped, s.step, s.feet, -1, s.shell_blocked ? 1 : 0);
    }
}

bool foe_near(const LokumState& s, const LokumTuning& t, const CombatWorld* w) {
    if (w == nullptr) return false;
    const Vec2 centre{s.feet.x, s.feet.y + 0.5f * (t.body.y0 + t.body.y1)};
    for (std::int32_t i = 0; i < w->foe_count && i < combat_max_foes; ++i) {
        const Foe& f = w->foes[idx(i)];
        if (foe_alive(f) && length(f.pos - centre) <= t.gather_foe_clear) return true;
    }
    return w->keeper.def >= 0 && keeper_fight_on(w->keeper) && length(w->keeper.feet - centre) <= t.gather_foe_clear;
}

// One list of fields: R is TuningReader (the loader) or TuningFields (the diff). "candle_hour" ("HH:MM") is read apart.
template <typename R>
void fields_lokum(R& r, LokumTuning& o) {
    r.num("scale", o.scale, 0.1f, 4.0f);
    r.box("body", o.body, -5.0f, 5.0f);
    r.num("follow_near", o.follow_near, 0.0f, 100.0f);
    r.num("follow_far", o.follow_far, 0.0f, 100.0f);
    r.num("walk_speed", o.walk_speed, 0.0f, 50.0f);
    r.num("hurry_from", o.hurry_from, 0.0f, 200.0f);
    r.num("hurry_speed", o.hurry_speed, 0.0f, 50.0f);
    r.num("step_up", o.step_up, 0.0f, 2.0f);
    r.num("gravity", o.gravity, 0.0f, 200.0f);
    r.num("lost_fall_speed", o.lost_fall_speed, 1.0f, 1000.0f);
    r.num("walk_stride", o.walk_stride, 0.01f, 10.0f);
    r.num("catch_up_behind", o.catch_up_behind, 0.0f, 500.0f);
    r.steps("stop_steps", o.stop_steps, 1, 12000);
    r.num("stop_speed", o.stop_speed, 0.0f, 50.0f);
    r.num("catch_up_offset", o.catch_up_offset, 0.0f, 100.0f);
    r.num("view_margin", o.view_margin, 0.0f, 50.0f);
    r.num("springboard_min_fall", o.springboard_min_fall, 0.0f, 100.0f);
    r.num("springboard_apex", o.springboard_apex, 0.0f, 50.0f);
    r.num("send_range", o.send_range, 0.0f, 200.0f);
    r.steps("withdraw_steps", o.withdraw_steps, 0, 12000);
    r.num("shell_speed", o.shell_speed, 0.1f, 200.0f);
    r.num("shell_range", o.shell_range, 0.0f, 500.0f);
    r.box("shell_box", o.shell_box, -5.0f, 5.0f);
    r.steps("come_out_steps", o.come_out_steps, 0, 12000);
    r.num("ground_lamp_height", o.ground_lamp_height, 0.0f, 5.0f);
    r.num("gather_radius", o.gather_radius, 0.0f, 200.0f);
    r.num("gather_foe_clear", o.gather_foe_clear, 0.0f, 200.0f);
    r.steps("golden_flash_steps", o.golden_flash_steps, 0, 12000);
}

}  // namespace lokum_detail

// =============================================================================================
// Data
// =============================================================================================

LokumTuning lokum_defaults() { return LokumTuning{}; }

bool parse_lokum(std::string_view combat_json_text, LokumTuning& out, CombatReport& report, std::string_view file_name) {
    report.errors.clear();
    report.warnings.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(combat_json_text, root, perr)) {
        report.errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    LokumTuning next = lokum_defaults();
    if (!root.is_object()) {
        diag.error(root, "the file must be a JSON object");
    } else if (const json::Value* v = root.find("lokum"); v == nullptr) {
        diag.warn(root, "\"lokum\" is missing (compiled defaults used)");
    } else {
        TuningReader r(*v, diag, "lokum");
        if (r.valid()) {
            lokum_detail::fields_lokum(r, next);
            if (const json::Value* h = r.member("candle_hour")) {
                if (!h->is_string() || !parse_hour_min(h->as_string(), next.candle_hour_min)) {
                    diag.error(*h, "lokum.candle_hour must be \"HH:MM\" (00:00 .. 23:59)");
                }
            }
            r.finish();
            if (!(next.follow_near <= next.follow_far && next.follow_far <= next.hurry_from)) {
                diag.error(*v, "lokum: follow_near <= follow_far <= hurry_from must hold");
            }
            if (next.body.y1 <= next.body.y0 || next.shell_box.y1 <= next.shell_box.y0) {
                diag.error(*v, "lokum: body and shell_box need a height");
            }
        }
    }
    for (const std::string& e : diag.errors()) report.errors.push_back(e);
    for (const std::string& w : diag.warnings()) report.warnings.push_back(w);
    if (!report.ok()) return false;
    out = next;
    return true;
}

std::string lokum_tuning_diff(const LokumTuning& a, const LokumTuning& b) {
    TuningFields fa("lokum");
    TuningFields fb("lokum");
    LokumTuning ca = a;
    LokumTuning cb = b;
    lokum_detail::fields_lokum(fa, ca);
    lokum_detail::fields_lokum(fb, cb);
    std::string out = tuning_fields_diff(fa, fb);
    if (a.candle_hour_min != b.candle_hour_min) {
        out += cat({"lokum.candle_hour ", hour_min_text(a.candle_hour_min), " != ", hour_min_text(b.candle_hour_min), "; "});
    }
    return out;
}

PoleFlame lokum_candle(const LokumTuning& t, std::int32_t chapter_hour_min) {
    PoleFlame c;
    const std::int32_t hour = chapter_hour_min >= 0 && chapter_hour_min < 24 * 60 ? chapter_hour_min : t.candle_hour_min;
    c.lit = hour >= 0 && hour < 24 * 60;
    c.hour_min = c.lit ? hour : -1;
    c.kindled = 0;
    return c;
}

std::int32_t add_ground_lamp(StrikeWorld& w, std::string_view id, float x, float ground_y, const StrikeLamp& lamp,
                             float port_height) {
    const std::int32_t index = static_cast<std::int32_t>(w.lamps.size());
    StrikeLamp l = lamp;
    if (l.id.empty()) l.id = std::string(id);
    l.flame = Vec2{x, ground_y + port_height};
    w.lamps.push_back(l);
    StrikePoint p;
    p.id = cat({id, ".port"});
    p.kind = StrikeKind::Port;
    p.at = l.flame;
    p.sweep = true;
    p.plant = false;
    p.polish = true;
    p.lamp = index;
    p.material = "brass";
    w.points.push_back(p);
    return index;
}

// =============================================================================================
// The step
// =============================================================================================

void init_lokum(LokumState& s, Vec2 feet, const PoleFlame& candle) {
    s = LokumState{};
    s.feet = feet;
    s.prev_feet = feet;
    s.candle = candle;
}

void step_lokum(LokumState& s, LokumWorld& world, const LokumTuning& t, const ShellStats& shell, const LokumStepIn& in,
                LokumOut& out) {
    using namespace lokum_detail;
    out.clear();
    if (in.body == nullptr || in.body_tuning == nullptr) return;
    const BodyMotion& her = *in.body;
    s.step = her.step;
    ++s.mode_steps;
    s.prev_feet = s.feet;
    // the timers
    if (s.cooldown_left > 0) --s.cooldown_left;
    if (s.golden_left > 0) {
        --s.golden_left;
        if (s.golden_left == 0) push(out, LokumEventKind::GoldenReady, s.step, s.feet, -1, 0);
    }
    if (s.golden_flash > 0) --s.golden_flash;
    if (s.golden_pending) {
        s.golden_pending = false;
        s.golden_flash = t.golden_flash_steps;
        push(out, LokumEventKind::GoldenUsed, s.step, s.feet, -1, 0);
    }
    const bool q = in.input.send_pressed || s.send_pending;
    s.send_pending = false;

    switch (s.mode) {
        case LokumMode::Hidden: {
            const bool still = body_grounded(her) && std::fabs(her.vel.x) <= t.stop_speed;
            s.her_still_steps = still ? s.her_still_steps + 1 : 0;
            if (s.her_still_steps >= t.stop_steps) catch_up(s, t, in, out);
            break;
        }
        case LokumMode::OnPlate:
            if (q) {
                if (s.plate >= 0 && idx(s.plate) < world.plates.size()) {
                    world.plates[idx(s.plate)].held = false;
                    out.plates_changed = true;
                    push(out, LokumEventKind::PlateLeft, s.step, s.feet, s.plate, 0);
                }
                s.plate = -1;
                set_mode(s, LokumMode::Follow);
                push(out, LokumEventKind::Returned, s.step, s.feet, -1, 0);
            }
            break;
        case LokumMode::Withdraw:
            if (s.mode_steps >= t.withdraw_steps) {
                begin_slide(s, out);
                slide(s, world, t, in, out);
            }
            break;
        case LokumMode::Slide:
            slide(s, world, t, in, out);
            break;
        case LokumMode::Stopped:
            if (s.mode_steps >= t.come_out_steps) {
                set_mode(s, LokumMode::Follow);
                push(out, LokumEventKind::Returned, s.step, s.feet, -1, 0);
            }
            break;
        case LokumMode::Follow:
        case LokumMode::Hurry:
        case LokumMode::Wait:
            if (q && s.cooldown_left <= 0 && s.grounded && length(her.pos - s.feet) <= t.send_range) {
                // Q: he withdraws, she sends the shell her way (her facing at the press)
                set_mode(s, LokumMode::Withdraw);
                s.shell_dir = her.facing < 0 ? -1 : 1;
                s.facing = s.shell_dir;
                s.vel = Vec2{};
                s.cooldown_left = max_of(0, shell.cooldown_steps);
                push(out, LokumEventKind::Withdrew, s.step, s.feet, -1, s.shell_dir);
            } else {
                follow(s, t, in);
            }
            break;
    }

    // the springboard: her feet came down onto his shell's top from above, falling faster than 2 m/s
    if (visible_mode(s.mode)) {
        const Box2 top = lokum_shell_top(s, t);
        Vec2 lo;
        Vec2 hi;
        body_box(her, *in.body_tuning, lo, hi);
        const bool over = hi.x >= top.lo.x && lo.x <= top.hi.x;
        const bool came_down = s.her_above && her.pos.y <= top.hi.y + contact_tol;
        if (over && came_down && her.phase == BodyPhase::Airborne && -her.vel.y > t.springboard_min_fall) {
            out.springboard = true;
            push(out, LokumEventKind::Springboard, s.step, Vec2{her.pos.x, top.hi.y}, -1, 0);
        }
        s.her_above = her.pos.y >= top.hi.y - contact_tol;
    } else {
        s.her_above = false;
    }

    // gathering: he draws sparks while he is about (not in his shell) and no foe is near him
    out.gather = (walking_mode(s.mode) || s.mode == LokumMode::OnPlate) && !foe_near(s, t, in.combat);
}

void hold_lokum(LokumState& s, const LokumInput& in) {
    if (in.send_pressed) s.send_pending = true;
}

CombatAllies lokum_allies(const LokumState& s, const LokumTuning& t, const ShellStats& shell, const LokumOut& out) {
    CombatAllies a;
    a.present = true;
    a.lokum_feet = s.feet;
    a.golden_ready = s.golden_left <= 0;
    a.shell_active = s.mode == LokumMode::Slide;
    if (a.shell_active) a.shell_box = lokum_detail::swept_shell_box(s, t);
    a.shell_dir = s.shell_dir;
    a.shell_slide = s.slide;
    a.shell_damage = shell.damage;
    a.shell_poise = shell.poise;
    a.shell_pogo = lokum_detail::visible_mode(s.mode);
    a.shell_top = lokum_shell_top(s, t);
    a.springboard_apex = t.springboard_apex;
    a.springboard_bounce = out.springboard;
    a.gather = out.gather;
    a.gather_radius = shell.gather_radius > 0.0f ? shell.gather_radius : t.gather_radius;
    return a;
}

void lokum_after_combat(LokumState& s, const ShellStats& shell, const CombatOut& out) {
    if (out.golden_used) {
        s.golden_left = max_of(1, shell.shield_steps);   // 25 / 22 / 19 / 16 s by the shell's level
        s.golden_pending = true;
    }
    s.shell_hits += out.shell_hits;
}

void place_lokum(LokumState& s, LokumWorld& world, Vec2 feet) {
    for (LokumPlate& p : world.plates) p.held = false;
    s.mode = LokumMode::Follow;
    s.mode_steps = 0;
    s.feet = feet;
    s.prev_feet = feet;
    s.vel = Vec2{};
    s.grounded = true;
    s.shell_travel = 0.0f;
    s.shell_blocked = false;
    s.plate = -1;
    s.her_above = false;
    s.her_still_steps = 0;
    s.send_pending = false;
}

Box2 lokum_shell_top(const LokumState& s, const LokumTuning& t) { return facing_box_world(t.body, s.feet, s.facing); }

bool lokum_holding_plate(const LokumState& s, const LokumWorld& world, std::string_view plate_id) {
    if (s.mode != LokumMode::OnPlate || s.plate < 0 || static_cast<std::size_t>(s.plate) >= world.plates.size()) return false;
    return world.plates[static_cast<std::size_t>(s.plate)].id == plate_id;
}

bool lokum_out_of_view(const LokumState& s, const LokumTuning& t, float view_x0, float view_x1) {
    if (view_x0 <= -lokum_detail::unbounded || view_x1 >= lokum_detail::unbounded) return false;
    return s.feet.x + t.body.x1 < view_x0 - t.view_margin || s.feet.x + t.body.x0 > view_x1 + t.view_margin;
}

// =============================================================================================
// What the shell draws, traces, digests
// =============================================================================================

void lokum_view(const LokumState& s, const LokumTuning& t, LokumView& out) {
    out = LokumView{};
    out.mode = s.mode;
    out.feet = s.feet;
    out.facing = s.facing;
    const float come_out = t.come_out_steps > 0 ? min_of(1.0f, static_cast<float>(s.mode_steps) / static_cast<float>(t.come_out_steps)) : 1.0f;
    switch (s.mode) {
        case LokumMode::Withdraw:
            out.withdraw = t.withdraw_steps > 0 ? min_of(1.0f, static_cast<float>(s.mode_steps) / static_cast<float>(t.withdraw_steps)) : 1.0f;
            break;
        case LokumMode::Slide: out.withdraw = 1.0f; break;
        case LokumMode::Stopped:
        case LokumMode::OnPlate: out.withdraw = 1.0f - come_out; break;
        case LokumMode::Follow:
        case LokumMode::Hurry:
        case LokumMode::Wait:
        case LokumMode::Hidden: out.withdraw = 0.0f; break;
    }
    out.walk = t.walk_stride > 0.0f ? clamp_of(s.walked / t.walk_stride, 0.0f, 1.0f) : 0.0f;
    out.candle_lit = s.candle.lit;
    out.candle_hour = s.candle.hour_min;
    out.trail = s.mode == LokumMode::Slide && s.candle.lit;
    out.golden = t.golden_flash_steps > 0 ? clamp_of(static_cast<float>(s.golden_flash) / static_cast<float>(t.golden_flash_steps), 0.0f, 1.0f) : 0.0f;
    out.golden_ready = s.golden_left <= 0;
    out.visible = s.mode != LokumMode::Hidden;
}

std::string_view lokum_mode_name(LokumMode m) {
    const std::size_t i = static_cast<std::size_t>(m);
    return i < 8 ? lokum_detail::mode_names[i] : std::string_view("?");
}

std::string_view lokum_event_name(LokumEventKind k) {
    const std::size_t i = static_cast<std::size_t>(k);
    return i < static_cast<std::size_t>(LokumEventKind::Count) ? lokum_detail::event_names[i] : std::string_view("?");
}

void append_lokum_trace(std::string& out, const LokumState& s, const LokumOut& o) {
    out += lokum_mode_name(s.mode);
    out += ' ';
    append_num(out, static_cast<double>(s.feet.x), 4);
    out += ',';
    append_num(out, static_cast<double>(s.feet.y), 4);
    out += ' ';
    append_num(out, static_cast<double>(s.shell_travel), 3);
    out += ' ';
    append_int(out, s.plate);
    out += ' ';
    append_int(out, s.cooldown_left);
    out += ' ';
    append_int(out, s.golden_left);
    if (o.gather) out += " gather";
    for (std::int32_t i = 0; i < o.event_count; ++i) {
        const LokumEvent& e = o.events[static_cast<std::size_t>(i)];
        out += ' ';
        out += lokum_event_name(e.kind);
        out += ':';
        append_int(out, e.subject);
    }
}

std::uint64_t lokum_digest(const LokumState& s) {
    CombatHash h;
    h.byte(static_cast<std::uint8_t>(s.mode));
    h.i32(s.mode_steps);
    h.v2(s.feet);
    h.v2(s.vel);
    h.i32(s.facing);
    h.flag(s.grounded);
    h.v2(s.prev_feet);
    h.f32(s.walked);
    h.v2(s.shell_from);
    h.i32(s.shell_dir);
    h.f32(s.shell_travel);
    h.flag(s.shell_blocked);
    h.u32(s.slide);
    h.i32(s.shell_hits);
    h.i32(s.plate);
    h.i32(s.cooldown_left);
    h.i32(s.golden_left);
    h.i32(s.golden_flash);
    h.flag(s.golden_pending);
    h.flag(s.send_pending);
    h.flag(s.candle.lit);
    h.i32(s.candle.hour_min);
    h.u32(s.candle.kindled);
    h.i32(s.her_still_steps);
    h.flag(s.her_above);
    h.u32(s.step);
    return h.h;
}

}  // namespace st
