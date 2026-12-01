// st_lokum.cpp - Lokum, an active partner (see st_lokum.h).
// STUB (ARCH): the architecture pass wrote the defaults, init / place, the shell's top box, the names, the trace and
// the digest; builder 4 implements parse_lokum, step_lokum (follow, hurry, the catch-up, the springboard test, the sent
// shell, plates and buttons, ground lamps, gathering), hold_lokum, lokum_allies, lokum_after_combat and the view, and
// deletes this marker.
#include "st_lokum.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "st_combat_types.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace lokum_detail {

constexpr std::string_view mode_names[] = {"follow", "hurry", "wait", "withdraw", "slide", "stopped", "on_plate", "hidden"};
constexpr std::string_view event_names[] = {"withdrew",    "sent",       "shell_stopped", "plate_held",
                                            "plate_left",  "button",     "lamp_lit",      "springboard",
                                            "caught_up",   "returned",   "golden_ready",  "golden_used"};
static_assert(sizeof(event_names) / sizeof(event_names[0]) == static_cast<std::size_t>(LokumEventKind::Count),
              "one name per Lokum event");

}  // namespace lokum_detail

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
    report.warnings.push_back(cat({file_name, ": lokum: not read yet (st_lokum STUB, builder 4): compiled defaults used"}));
    out = lokum_defaults();   // the contract: the defaults, then the file's "lokum" (the stub stops at the defaults)
    return true;
}

void init_lokum(LokumState& s, Vec2 feet, const PoleFlame& candle) {
    s = LokumState{};
    s.feet = feet;
    s.candle = candle;
}

void step_lokum(LokumState& s, LokumWorld& world, const LokumTuning& t, const ShellStats& shell, const LokumStepIn& in,
                LokumOut& out) {
    (void)world;
    (void)t;
    (void)shell;
    out.clear();
    ++s.mode_steps;
    if (in.body != nullptr) s.step = in.body->step;
}

void hold_lokum(LokumState& s, const LokumInput& in) {
    if (in.send_pressed) s.send_pending = true;
}

CombatAllies lokum_allies(const LokumState& s, const LokumTuning& t, const ShellStats& shell, const LokumOut& out) {
    (void)shell;
    CombatAllies a;
    a.present = true;
    a.lokum_feet = s.feet;
    a.springboard_apex = t.springboard_apex;
    a.springboard_bounce = out.springboard;
    a.gather_radius = t.gather_radius;
    return a;
}

void lokum_after_combat(LokumState& s, const ShellStats& shell, const CombatOut& out) {
    (void)s;
    (void)shell;
    (void)out;
}

void place_lokum(LokumState& s, LokumWorld& world, Vec2 feet) {
    for (LokumPlate& p : world.plates) p.held = false;
    s.mode = LokumMode::Follow;
    s.mode_steps = 0;
    s.feet = feet;
    s.vel = Vec2{};
    s.shell_travel = 0.0f;
    s.plate = -1;
    s.her_above = false;
    s.her_still_steps = 0;
}

Box2 lokum_shell_top(const LokumState& s, const LokumTuning& t) { return facing_box_world(t.body, s.feet, s.facing); }

bool lokum_holding_plate(const LokumState& s, const LokumWorld& world, std::string_view plate_id) {
    if (s.mode != LokumMode::OnPlate || s.plate < 0 || static_cast<std::size_t>(s.plate) >= world.plates.size()) return false;
    return world.plates[static_cast<std::size_t>(s.plate)].id == plate_id;
}

void lokum_view(const LokumState& s, const LokumTuning& t, LokumView& out) {
    (void)t;
    out = LokumView{};
    out.mode = s.mode;
    out.feet = s.feet;
    out.facing = s.facing;
    out.candle_lit = s.candle.lit;
    out.candle_hour = s.candle.hour_min;
    out.golden_ready = s.golden_left == 0;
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
    h.v2(s.shell_from);
    h.i32(s.shell_dir);
    h.f32(s.shell_travel);
    h.u32(s.slide);
    h.i32(s.plate);
    h.i32(s.cooldown_left);
    h.i32(s.golden_left);
    h.i32(s.golden_flash);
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
