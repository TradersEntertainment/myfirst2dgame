// st_validate.cpp - the static chapter validator: structure (reachability, items, gates,
// completion) and the hour-light obligations V1..V18 of docs/DATA_FORMATS.md 6.2. Owner: M1.
// Every hour-light message starts with its code. Where an obligation needs to know where Lale can
// stand it reads a StandSet (UNDER REDESIGN with ACTION.md; today rail_stand_set()).
//
// Definitions (DATA_FORMATS 6.2):
//  * Progress: conditions read by gates (segment / portal open_if) and the conditions guarding the
//    action lists of the "complete chain": a list that contains complete, writes a progress
//    variable or gives a needed item is a progress list; the condition that starts it (trigger
//    when, interactable if / needs_if, slot if) is a progress condition; its variables (through
//    computed ones) are progress variables. Iterated to a fixpoint. Puzzle outputs are results:
//    the triggers that latch them are progress, the puzzle's inputs (mirror steps ...) are not.
//  * Hour conditions: hour_at(e, a, b) (window [a, b)), in_sky(e) and lit_by(e, f) inside progress
//    conditions (through computed variables); e is a progress anchor.
//  * Producible hours H: the arc sampled every 5 minutes, lenses caught in earlier chapters
//    (game.json order) or granted in this chapter, fixed flame hours, initial flame hours.
//  * Deliveries of an anchor: the sky; a paw mark's settled pool (spot goal + settled_y, settled
//    reach); a lightable flame prop's pool; a stand point whose hand flame point (both facings) is
//    within the hand reach; a beam carrying an hour; same room only.
#include "st_validate.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_catalog.h"
#include "st_curve.h"
#include "st_hourlight.h"
#include "st_puzzle.h"
#include "st_str.h"

namespace st {

namespace {

std::string fmt_f(float v, std::int32_t decimals = 6) { return fmt_num(static_cast<double>(v), decimals); }

// ---------------------------------------------------------------- small helpers

std::string hfmt(float h) {
    const float w = wrap(h, 24.0f);
    std::int32_t m = static_cast<std::int32_t>(std::lround(w * 60.0f));
    if (m >= 24 * 60) m -= 24 * 60;
    std::string s;
    const std::int32_t hh = m / 60;
    const std::int32_t mm = m % 60;
    if (hh < 10) s.push_back('0');
    append_int(s, hh);
    s.push_back(':');
    if (mm < 10) s.push_back('0');
    append_int(s, mm);
    return s;
}

Vec3 rail_point(const Chapter& c, const Anchor& a) {
    if (a.kind == AnchorKind::Rail && a.rail.segment >= 0 && static_cast<std::size_t>(a.rail.segment) < c.segments.size()) {
        return c.segments[static_cast<std::size_t>(a.rail.segment)].path.point_at(a.rail.s) + a.pos;
    }
    return a.pos;
}

struct UnionFind {
    std::vector<std::int32_t> p;
    explicit UnionFind(std::size_t n) : p(n) {
        for (std::size_t i = 0; i < n; ++i) p[i] = static_cast<std::int32_t>(i);
    }
    std::int32_t find(std::int32_t x) {
        while (p[static_cast<std::size_t>(x)] != x) {
            p[static_cast<std::size_t>(x)] = p[static_cast<std::size_t>(p[static_cast<std::size_t>(x)])];
            x = p[static_cast<std::size_t>(x)];
        }
        return x;
    }
    void join(std::int32_t a, std::int32_t b) {
        a = find(a);
        b = find(b);
        if (a != b) p[static_cast<std::size_t>(a < b ? b : a)] = a < b ? a : b;
    }
};

// An hour condition found in a progress expression.
enum class HourNeed : std::uint8_t { Window, Sky, LitBy };
struct HourCond {
    HourNeed need = HourNeed::Window;
    std::int32_t place = -1;   // Chapter::places index
    float a = 0.0f;            // window [a, b) (Window)
    float b = 0.0f;
    bool negated = false;      // !hour_at(...): the complement window
    EntityRef flame;           // LitBy
    std::int32_t group = -1;   // the progress condition it belongs to (conjunctions, V8, V14)
};

// One way an hour reaches an anchor.
enum class DeliveryKind : std::uint8_t { Sky, Paw, Prop, Hand, Beam };
struct Delivery {
    DeliveryKind kind = DeliveryKind::Sky;
    Index index = no_index;    // spot / prop / stand point / puzzle
    Vec3 point;
    float reach = 0.0f;
    float dist = 0.0f;
    std::vector<float> hours;  // the hours it can bring
};

struct ProgressCond {
    ExprId expr = no_expr;
    std::string where;
};

// ---------------------------------------------------------------- the validator

class Validator {
public:
    Validator(const Chapter& c, const Catalog& cat, const StandSet& stand)
        : c_(c), cat_(cat), hp_(cat.game().hour_light), stand_(stand) {}

    ValidationReport run();

private:
    void e(std::string_view code, std::string_view msg) { r_.errors.push_back(code.empty() ? std::string(msg) : cat({code, ": ", msg})); }
    void w(std::string_view code, std::string_view msg) { r_.warnings.push_back(code.empty() ? std::string(msg) : cat({code, ": ", msg})); }

    std::string_view id_of(EntityRef ref) const { return entity_id(c_, ref); }
    std::string place_name(std::int32_t p) const;
    const Program* prog(ExprId x) const {
        return (x >= 0 && static_cast<std::size_t>(x) < c_.exprs.size()) ? &c_.exprs[static_cast<std::size_t>(x)] : nullptr;
    }

    // ---- analysis
    void collect_list_info(ListId l, std::vector<std::uint8_t>& seen, std::vector<ListId>& out) const;
    template <typename F>
    void each_action(ListId l, F&& f) const {
        std::vector<std::uint8_t> seen(c_.lists.size(), 0);
        std::vector<ListId> lists;
        collect_list_info(l, seen, lists);
        for (ListId li : lists) {
            const ActionList& al = c_.lists[static_cast<std::size_t>(li)];
            for (std::int32_t k = 0; k < al.count; ++k) f(c_.actions[static_cast<std::size_t>(al.first + k)]);
        }
    }
    void expand_reads(ExprId x, std::vector<VarId>& out, std::vector<std::uint8_t>& seen) const;
    bool reads_local(ExprId x, std::vector<std::uint8_t>& seen) const;
    bool expr_is_constant(ExprId x) const;  // no variable, builtin or world query
    void hour_conds(ExprId x, std::int32_t group, std::vector<HourCond>& out, std::vector<std::uint8_t>& seen) const;
    void find_progress();
    bool list_is_progress(ListId l) const;
    void classify_latches();
    void build_hours();
    void build_deliveries();
    std::int32_t room_of(Vec3 p) const;
    bool window_has(const HourCond& hc, float h) const;
    bool flame_can_be_lit_from_lokum(Index prop) const;
    // A teaching anchor: the target of a hint (Lokum's attention points the player at it).
    bool is_teaching(std::int32_t p) const {
        const PlaceRef& pr = c_.places[static_cast<std::size_t>(p)];
        for (const HintSpec& h : c_.hints) {
            if ((pr.kind == PlaceKind::Prop && h.target == EntityRef{EntityKind::Prop, pr.index}) ||
                (pr.kind == PlaceKind::Actor && h.target == EntityRef{EntityKind::Actor, pr.index})) {
                return true;
            }
        }
        return false;
    }
    std::vector<float> catch_filter(const FlameSpec& f, const std::vector<float>& hours) const;

    // ---- checks
    void check_structure();
    void check_v1();
    void check_v2();
    void check_v3_v5();
    void check_v4();
    void check_v6_v7_v9_v15();
    void check_v8();
    void check_v10();
    void check_v11();
    void check_v12();
    void check_v13();
    void check_v14();
    void check_v16();
    void check_v17();
    void check_v18();
    void check_places_change();

    const Chapter& c_;
    const Catalog& cat_;
    const HourParams& hp_;
    const StandSet& stand_;
    ValidationReport r_;

    std::vector<HourRoom> rooms_;
    std::vector<std::uint8_t> prog_var_;     // per var
    std::vector<std::uint8_t> latch_var_;    // per var: never lowered by any action
    std::vector<ProgressCond> prog_conds_;
    std::vector<std::uint8_t> needed_item_;
    std::vector<HourCond> conds_;            // hour conditions of progress
    std::vector<std::uint8_t> prog_place_;   // per place: a progress anchor
    // producible hours
    std::vector<float> sky_hours_;
    std::vector<float> lens_hours_;          // owned (earlier chapters or granted here)
    std::vector<float> later_lens_hours_;    // lenses of later chapters (V9)
    std::vector<float> fixed_hours_;
    std::vector<float> all_hours_;           // H
    std::vector<float> lokum_hours_;         // what Lokum's candle can carry
    std::vector<std::vector<Delivery>> deliveries_;  // per place
};

std::string Validator::place_name(std::int32_t p) const {
    if (p < 0 || static_cast<std::size_t>(p) >= c_.places.size()) return "?";
    const PlaceRef& pr = c_.places[static_cast<std::size_t>(p)];
    const std::size_t i = static_cast<std::size_t>(pr.index < 0 ? 0 : pr.index);
    switch (pr.kind) {
        case PlaceKind::Prop: return i < c_.props.size() ? c_.props[i].id : "?";
        case PlaceKind::Light: return i < c_.lights.size() ? c_.lights[i].id : "?";
        case PlaceKind::Actor: return i < c_.actors.size() ? c_.actors[i].id : "?";
        case PlaceKind::Emitter: return i < c_.emitters.size() ? c_.emitters[i].id : "?";
        case PlaceKind::Sound: return i < c_.audio.emitters.size() ? c_.audio.emitters[i].id : "?";
    }
    return "?";
}

void Validator::collect_list_info(ListId l, std::vector<std::uint8_t>& seen, std::vector<ListId>& out) const {
    if (l < 0 || static_cast<std::size_t>(l) >= c_.lists.size() || seen[static_cast<std::size_t>(l)] != 0) return;
    seen[static_cast<std::size_t>(l)] = 1;
    out.push_back(l);
    const ActionList& al = c_.lists[static_cast<std::size_t>(l)];
    for (std::int32_t k = 0; k < al.count; ++k) {
        const Action& a = c_.actions[static_cast<std::size_t>(al.first + k)];
        if (a.kind == ActionKind::Parallel) {
            for (std::int32_t i = 0; i < a.list_count; ++i) {
                const std::size_t ci = static_cast<std::size_t>(a.list_first + i);
                if (ci < c_.child_lists.size()) collect_list_info(c_.child_lists[ci], seen, out);
            }
        } else if (a.kind == ActionKind::Run && a.target.index >= 0 && static_cast<std::size_t>(a.target.index) < c_.scripts.size()) {
            collect_list_info(c_.scripts[static_cast<std::size_t>(a.target.index)], seen, out);
        }
    }
}

void Validator::expand_reads(ExprId x, std::vector<VarId>& out, std::vector<std::uint8_t>& seen) const {
    const Program* p = prog(x);
    if (p == nullptr) return;
    for (VarId v : p->reads) {
        if (v < 0 || static_cast<std::size_t>(v) >= c_.vars.size()) continue;
        if (seen[static_cast<std::size_t>(v)] != 0) continue;
        seen[static_cast<std::size_t>(v)] = 1;
        out.push_back(v);
        const VarSpec& s = c_.vars[static_cast<std::size_t>(v)];
        if (s.kind == VarKind::Computed) expand_reads(s.expr, out, seen);
    }
}

bool Validator::expr_is_constant(ExprId x) const {
    const Program* p = prog(x);
    if (p == nullptr) return true;
    for (const Op& op : p->ops) {
        if (op.code == OpCode::LoadVar || op.code == OpCode::LoadBuiltin || op.code == OpCode::Call) return false;
    }
    return true;
}

bool Validator::reads_local(ExprId x, std::vector<std::uint8_t>& seen) const {
    const Program* p = prog(x);
    if (p == nullptr) return false;
    if (p->reads_local_hour) return true;
    for (const Op& op : p->ops) {
        if (op.code == OpCode::Call && op.func == Func::State && op.r0.kind == EntityKind::Actor && op.r0.index >= 0 &&
            static_cast<std::size_t>(op.r0.index) < c_.actors.size() &&
            c_.actors[static_cast<std::size_t>(op.r0.index)].clock == ScheduleClock::Here) {
            return true;  // a clock "here" state reads the local hour
        }
    }
    for (VarId v : p->reads) {
        if (v < 0 || static_cast<std::size_t>(v) >= c_.vars.size() || seen[static_cast<std::size_t>(v)] != 0) continue;
        seen[static_cast<std::size_t>(v)] = 1;
        const VarSpec& s = c_.vars[static_cast<std::size_t>(v)];
        if (s.kind == VarKind::Computed && reads_local(s.expr, seen)) return true;
    }
    return false;
}

void Validator::hour_conds(ExprId x, std::int32_t group, std::vector<HourCond>& out, std::vector<std::uint8_t>& seen) const {
    const Program* p = prog(x);
    if (p == nullptr) return;
    for (std::size_t i = 0; i < p->ops.size(); ++i) {
        const Op& op = p->ops[i];
        if (op.code != OpCode::Call) continue;
        if (op.func != Func::HourAt && op.func != Func::InSky && op.func != Func::LitBy) continue;
        HourCond hc;
        hc.group = group;
        hc.place = -1;
        switch (op.r0.kind) {
            case EntityKind::Prop: hc.place = find_place(c_, PlaceKind::Prop, op.r0.index); break;
            case EntityKind::Light: hc.place = find_place(c_, PlaceKind::Light, op.r0.index); break;
            case EntityKind::Actor: hc.place = find_place(c_, PlaceKind::Actor, op.r0.index); break;
            case EntityKind::Emitter: hc.place = find_place(c_, PlaceKind::Emitter, op.r0.index); break;
            default: break;
        }
        if (hc.place < 0) continue;
        hc.negated = i + 1 < p->ops.size() && p->ops[i + 1].code == OpCode::Not;
        if (op.func == Func::HourAt) {
            if (i < 2 || p->ops[i - 1].code != OpCode::Const || p->ops[i - 2].code != OpCode::Const) continue;  // not constant: not analysed
            hc.need = HourNeed::Window;
            hc.a = p->ops[i - 2].k;
            hc.b = p->ops[i - 1].k;
        } else if (op.func == Func::InSky) {
            hc.need = HourNeed::Sky;
        } else {
            hc.need = HourNeed::LitBy;
            hc.flame = op.r1;
        }
        out.push_back(hc);
    }
    for (VarId v : p->reads) {
        if (v < 0 || static_cast<std::size_t>(v) >= c_.vars.size() || seen[static_cast<std::size_t>(v)] != 0) continue;
        seen[static_cast<std::size_t>(v)] = 1;
        const VarSpec& s = c_.vars[static_cast<std::size_t>(v)];
        if (s.kind == VarKind::Computed) hour_conds(s.expr, group, out, seen);
    }
}

bool Validator::list_is_progress(ListId l) const {
    bool yes = false;
    each_action(l, [&](const Action& a) {
        switch (a.kind) {
            case ActionKind::Complete: yes = true; break;
            case ActionKind::Set:
            case ActionKind::Add:
            case ActionKind::TweenVar:
                if (a.var >= 0 && prog_var_[static_cast<std::size_t>(a.var)] != 0) yes = true;
                break;
            case ActionKind::Give:
            case ActionKind::PlaceItem:
                if (a.target.index >= 0 && static_cast<std::size_t>(a.target.index) < needed_item_.size() &&
                    needed_item_[static_cast<std::size_t>(a.target.index)] != 0) {
                    yes = true;
                }
                break;
            default: break;
        }
    });
    return yes;
}

void Validator::find_progress() {
    prog_var_.assign(c_.vars.size(), 0);
    needed_item_.assign(c_.items.size(), 0);
    prog_conds_.clear();
    std::vector<std::uint8_t> trig(c_.triggers.size(), 0);
    std::vector<std::uint8_t> inter(c_.interactables.size(), 0);
    std::vector<std::uint8_t> slot(c_.slots.size(), 0);
    auto add_cond = [&](ExprId x, std::string where) {
        if (x == no_expr) return;
        for (const ProgressCond& pc : prog_conds_) {
            if (pc.expr == x) return;
        }
        prog_conds_.push_back(ProgressCond{x, std::move(where)});
        std::vector<VarId> reads;
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        expand_reads(x, reads, seen);
        for (VarId v : reads) prog_var_[static_cast<std::size_t>(v)] = 1;
    };
    for (std::size_t i = 0; i < c_.segments.size(); ++i) add_cond(c_.segments[i].open_if, cat({"segment \"", c_.segments[i].id, "\" open_if"}));
    for (std::size_t i = 0; i < c_.portals.size(); ++i) add_cond(c_.portals[i].open_if, cat({"portal \"", c_.portals[i].id, "\" open_if"}));
    bool changed = true;
    std::int32_t rounds = 0;
    while (changed && rounds < 64) {
        changed = false;
        ++rounds;
        for (std::size_t i = 0; i < c_.triggers.size(); ++i) {
            if (trig[i] != 0 || !list_is_progress(c_.triggers[i].on_fire)) continue;
            trig[i] = 1;
            changed = true;
            add_cond(c_.triggers[i].when, cat({"trigger \"", c_.triggers[i].id, "\""}));
        }
        for (std::size_t i = 0; i < c_.interactables.size(); ++i) {
            const InteractableSpec& s = c_.interactables[i];
            if (inter[i] != 0 || !(list_is_progress(s.on_use) || list_is_progress(s.on_hold))) continue;
            inter[i] = 1;
            changed = true;
            add_cond(s.avail_if, cat({"interactable \"", s.id, "\" if"}));
            add_cond(s.needs_if, cat({"interactable \"", s.id, "\" needs_if"}));
            if (s.needs >= 0) needed_item_[static_cast<std::size_t>(s.needs)] = 1;
        }
        for (std::size_t i = 0; i < c_.slots.size(); ++i) {
            if (slot[i] != 0 || !list_is_progress(c_.slots[i].on_put)) continue;
            slot[i] = 1;
            changed = true;
            add_cond(c_.slots[i].avail_if, cat({"slot \"", c_.slots[i].id, "\" if"}));
        }
    }
    // Items accepted by gear pegs of a gears puzzle whose outputs are progress.
    for (const PuzzleSpec& p : c_.puzzles) {
        if (p.kind != PuzzleKind::Gears) continue;
        const VarId conn = find_var(c_, cat({p.id, ".connected"}));
        if (conn < 0 || prog_var_[static_cast<std::size_t>(conn)] == 0) continue;
        for (const auto& gt : p.gears.gear_teeth) needed_item_[static_cast<std::size_t>(gt.first)] = 1;
    }
    // Hour conditions of progress (through computed variables).
    conds_.clear();
    for (std::size_t g = 0; g < prog_conds_.size(); ++g) {
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        hour_conds(prog_conds_[g].expr, static_cast<std::int32_t>(g), conds_, seen);
    }
    prog_place_.assign(c_.places.size(), 0);
    for (const HourCond& hc : conds_) prog_place_[static_cast<std::size_t>(hc.place)] = 1;
}

void Validator::classify_latches() {
    latch_var_.assign(c_.vars.size(), 0);
    std::vector<std::uint8_t> lowered(c_.vars.size(), 0);
    std::vector<float> first_const(c_.vars.size(), -1.0e30f);
    for (const Action& a : c_.actions) {
        if (a.var < 0) continue;
        const std::size_t v = static_cast<std::size_t>(a.var);
        const Program* p = prog(a.value);
        const bool is_const = p != nullptr && p->ops.size() == 1 && p->ops[0].code == OpCode::Const;
        const float k = is_const ? p->ops[0].k : 0.0f;
        switch (a.kind) {
            case ActionKind::Set:
                if (!is_const || k < c_.vars[v].initial) lowered[v] = 1;
                if (is_const && first_const[v] > -1.0e29f && first_const[v] != k) lowered[v] = 1;
                if (is_const) first_const[v] = k;
                break;
            case ActionKind::Add:
                if (!is_const || k < 0.0f || a.f1 > 0.0f) lowered[v] = 1;
                break;
            case ActionKind::Reset:
            case ActionKind::TweenVar: lowered[v] = 1; break;
            default: break;
        }
    }
    for (std::size_t v = 0; v < c_.vars.size(); ++v) latch_var_[v] = (c_.vars[v].kind == VarKind::Plain && lowered[v] == 0) ? 1 : 0;
}

std::int32_t Validator::room_of(Vec3 p) const {
    return hour_room_of(rooms_.empty() ? nullptr : rooms_.data(), static_cast<std::int32_t>(rooms_.size()), p);
}

bool Validator::window_has(const HourCond& hc, float h) const {
    const bool in = hour_in_window(h, hc.a, hc.b);
    return hc.negated ? !in : in;
}

void Validator::build_hours() {
    sky_hours_.clear();
    const TimeSpec& t = c_.time;
    if (t.mode == TimeMode::Fixed) {
        sky_hours_.push_back(wrap(t.start, 24.0f));
    } else {
        const float lo = t.mode == TimeMode::Loop ? 0.0f : t.arc_lo;
        const float hi = t.mode == TimeMode::Loop ? 24.0f - 1.0f / 12.0f : t.arc_hi;
        const std::int32_t n = static_cast<std::int32_t>(std::floor((hi - lo) * 12.0f + 1e-4f));
        for (std::int32_t i = 0; i <= n; ++i) sky_hours_.push_back(wrap(lo + static_cast<float>(i) / 12.0f, 24.0f));
        if (t.mode == TimeMode::Arc) sky_hours_.push_back(wrap(hi, 24.0f));
    }
    // Lenses: of chapters before this one in game.json order, and granted here.
    lens_hours_.clear();
    later_lens_hours_.clear();
    const std::vector<ChapterEntry>& order = cat_.game().chapters;
    std::int32_t here = -1;
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i].id == c_.meta.id) here = static_cast<std::int32_t>(i);
    }
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i].lens.empty()) continue;
        const LensInfo* l = cat_.lens(order[i].lens);
        if (l == nullptr) continue;
        if (here >= 0 && static_cast<std::int32_t>(i) < here) {
            lens_hours_.push_back(l->hour);
        } else if (static_cast<std::int32_t>(i) != here) {
            later_lens_hours_.push_back(l->hour);
        }
    }
    for (const Action& a : c_.actions) {
        if (a.kind != ActionKind::Lens) continue;
        if (const LensInfo* l = cat_.lens(str_of(c_, a.name))) lens_hours_.push_back(l->hour);
    }
    if (!c_.time.astrolabe) lens_hours_.clear();  // no astrolabe: no lens kindling (R10)
    fixed_hours_.clear();
    std::vector<float> initial;
    for (const Prop& p : c_.props) {
        if (!p.flame.present) continue;
        if (p.flame.init.from == KindleFrom::Hour) {
            (p.flame.fixed ? fixed_hours_ : initial).push_back(p.flame.init.hour);
        } else if (p.flame.init.from == KindleFrom::Lens) {
            if (const LensInfo* l = cat_.lens(str_of(c_, p.flame.init.lens))) initial.push_back(l->hour);
        }
    }
    if (c_.start.lokum_flame.from == KindleFrom::Hour) initial.push_back(c_.start.lokum_flame.hour);
    if (c_.start.lokum_flame.from == KindleFrom::Lens) {
        if (const LensInfo* l = cat_.lens(str_of(c_, c_.start.lokum_flame.lens))) initial.push_back(l->hour);
    }
    // What Lokum's candle can carry: struck from the sky (a match, or Gok on the astrolabe), a lens,
    // and any hour another flame brings him (fixed and initial flames meet him through a hand flame).
    bool has_hand = false;
    for (const ItemSpec& it : c_.items) has_hand = has_hand || it.flame.present;
    lokum_hours_ = sky_hours_;
    lokum_hours_.insert(lokum_hours_.end(), lens_hours_.begin(), lens_hours_.end());
    lokum_hours_.insert(lokum_hours_.end(), initial.begin(), initial.end());
    if (has_hand) lokum_hours_.insert(lokum_hours_.end(), fixed_hours_.begin(), fixed_hours_.end());
    all_hours_ = sky_hours_;
    all_hours_.insert(all_hours_.end(), lens_hours_.begin(), lens_hours_.end());
    all_hours_.insert(all_hours_.end(), fixed_hours_.begin(), fixed_hours_.end());
    all_hours_.insert(all_hours_.end(), initial.begin(), initial.end());
}

bool Validator::flame_can_be_lit_from_lokum(Index prop) const {
    const FlameSpec& f = c_.props[static_cast<std::size_t>(prop)].flame;
    if (f.fixed) return false;
    if (f.light_by_lokum) return true;
    for (Index it : f.light_by_items) {
        if (it >= 0 && static_cast<std::size_t>(it) < c_.items.size() && c_.items[static_cast<std::size_t>(it)].flame.present) return true;
    }
    return false;
}

std::vector<float> Validator::catch_filter(const FlameSpec& f, const std::vector<float>& hours) const {
    if (f.catch_if == no_expr) return hours;
    std::vector<float> out;
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    std::vector<float> vars(c_.vars.size(), 0.0f);
    for (std::size_t i = 0; i < c_.vars.size(); ++i) vars[i] = c_.vars[i].initial;
    EvalContext ctx;
    ctx.vars = vars.data();
    ctx.var_count = static_cast<std::int32_t>(vars.size());
    ctx.builtins = builtins;
    for (float h : hours) {
        builtins[static_cast<std::size_t>(Builtin::KindleHour)] = h;
        if (truthy(eval_chapter_expr(c_, f.catch_if, ctx, 1.0f))) out.push_back(h);
    }
    return out;
}

void Validator::build_deliveries() {
    deliveries_.assign(c_.places.size(), std::vector<Delivery>{});
    bool has_hand = false;
    float hand_reach = 0.0f;
    for (const ItemSpec& it : c_.items) {
        if (it.flame.present && it.flame.reach > 0.0f) {
            has_hand = true;
            hand_reach = max_of(hand_reach, it.flame.reach);
        }
    }
    for (std::size_t p = 0; p < c_.places.size(); ++p) {
        if (prog_place_[p] == 0 && !is_teaching(static_cast<std::int32_t>(p))) continue;
        const Vec3 a = c_.places[p].anchor;
        const std::int32_t room = room_of(a);
        std::vector<Delivery>& out = deliveries_[p];
        Delivery sky;
        sky.kind = DeliveryKind::Sky;
        sky.hours = sky_hours_;
        out.push_back(sky);
        // Paw marks: Lokum settled at a spot's goal (sent and arrived, or staying).
        if (c_.start.lokum != CompanionStart::Absent) {
            for (std::size_t s = 0; s < c_.spots.size(); ++s) {
                Delivery d;
                d.kind = DeliveryKind::Paw;
                d.index = static_cast<Index>(s);
                d.point = rail_point(c_, c_.spots[s].goal) + Vec3{0.0f, hp_.lokum.settled_y, 0.0f};
                d.reach = hp_.lokum.settled_reach;
                d.dist = distance(d.point, a);
                if (d.dist > d.reach || room_of(d.point) != room) continue;
                d.hours = lokum_hours_;
                out.push_back(std::move(d));
            }
        }
        // Flame props.
        for (std::size_t i = 0; i < c_.props.size(); ++i) {
            const Prop& pr = c_.props[i];
            if (!pr.flame.present || !(pr.flame.reach > 0.0f)) continue;
            Delivery d;
            d.kind = DeliveryKind::Prop;
            d.index = static_cast<Index>(i);
            Vec3 base = pr.poses.empty() ? Vec3{} : pr.poses[0].xform.pos;
            if (pr.at.kind == AnchorKind::Rail) base = rail_point(c_, pr.at);
            d.point = base + pr.flame.point;
            d.reach = pr.flame.reach;
            d.dist = distance(d.point, a);
            if (d.dist > d.reach || room_of(d.point) != room) continue;
            if (pr.flame.fixed) {
                if (pr.flame.init.from == KindleFrom::Hour) d.hours.push_back(pr.flame.init.hour);
            } else {
                if (flame_can_be_lit_from_lokum(static_cast<Index>(i))) d.hours = catch_filter(pr.flame, lokum_hours_);
                if (pr.flame.init.from == KindleFrom::Hour) d.hours.push_back(pr.flame.init.hour);
            }
            if (!d.hours.empty()) out.push_back(std::move(d));
        }
        // The hand flame: the best stand point (both facings).
        if (has_hand) {
            float best = float_big;
            std::int32_t best_i = -1;
            Vec3 best_point;
            for (std::size_t i = 0; i < stand_.points.size(); ++i) {
                if (stand_.points[i].region_open < 0) continue;
                for (float facing : {1.0f, -1.0f}) {
                    const Vec3 fp = hand_flame_point(hp_, stand_.points[i].pos, facing);
                    const float dd = distance(fp, a);
                    if (dd < best && room_of(fp) == room) {
                        best = dd;
                        best_i = static_cast<std::int32_t>(i);
                        best_point = fp;
                    }
                }
            }
            if (best_i >= 0 && best <= hand_reach) {
                Delivery d;
                d.kind = DeliveryKind::Hand;
                d.index = best_i;
                d.point = best_point;
                d.reach = hand_reach;
                d.dist = best;
                d.hours = lokum_hours_;
                out.push_back(std::move(d));
            }
        }
    }
}

// ====================================================================== structure (6.1)

void Validator::check_structure() {
    // Rail reachability with all gates open.
    if (c_.start.at.kind == AnchorKind::Rail && c_.start.at.rail.segment >= 0) {
        const std::vector<bool> reach = reachable_nodes(c_, c_.start.at.rail.segment, Who::Player, nullptr);
        const std::vector<bool> reach_lokum = reachable_nodes(c_, c_.start.at.rail.segment, Who::Both, nullptr);
        for (std::size_t i = 0; i < c_.nodes.size(); ++i) {
            if (!reach[i] && !reach_lokum[i]) e("", cat({"node \"", c_.nodes[i].id, "\" cannot be reached from the start even with every gate open"}));
        }
        for (std::size_t i = 0; i < c_.segments.size(); ++i) {
            const RailSegment& s = c_.segments[i];
            if (s.who == Who::Companion && s.a >= 0 && s.b >= 0 && !reach[static_cast<std::size_t>(s.a)] && !reach[static_cast<std::size_t>(s.b)]) {
                e("", cat({"companion-only segment \"", s.id, "\" starts at no node Lale can reach (she must be able to send Lokum there)"}));
            }
        }
    } else {
        e("", "start.at is not on the rail");
    }
    // Items: a source for every needed item; consumed items needed twice.
    std::vector<std::uint8_t> given(c_.items.size(), 0);
    for (const Action& a : c_.actions) {
        if ((a.kind == ActionKind::Give || a.kind == ActionKind::PlaceItem) && a.target.index >= 0) given[static_cast<std::size_t>(a.target.index)] = 1;
    }
    std::vector<std::int32_t> consumers(c_.items.size(), 0);
    for (const InteractableSpec& s : c_.interactables) {
        if (s.needs < 0) continue;
        const ItemSpec& it = c_.items[static_cast<std::size_t>(s.needs)];
        if (it.starts_hidden && given[static_cast<std::size_t>(s.needs)] == 0) {
            e("", cat({"item \"", it.id, "\" is needed by \"", s.id, "\" but starts hidden and no action gives or places it"}));
        }
        if (!s.keep && it.consume == ItemConsume::Gone) ++consumers[static_cast<std::size_t>(s.needs)];
    }
    for (std::size_t i = 0; i < c_.items.size(); ++i) {
        if (consumers[i] > 1) w("", cat({"item \"", c_.items[i].id, "\" is consumed by ", fmt_int(consumers[i]), " interactables but exists once"}));
        if (needed_item_[i] != 0 && c_.items[i].starts_hidden && given[i] == 0) {
            e("", cat({"needed item \"", c_.items[i].id, "\" starts hidden and no action gives or places it"}));
        }
    }
    // Completion reachable from something that starts lists.
    bool complete = false;
    auto has_complete = [&](ListId l) {
        bool yes = false;
        each_action(l, [&](const Action& a) { yes = yes || a.kind == ActionKind::Complete; });
        return yes;
    };
    for (const TriggerSpec& t : c_.triggers) complete = complete || has_complete(t.on_fire);
    for (const InteractableSpec& s : c_.interactables) complete = complete || has_complete(s.on_use) || has_complete(s.on_hold);
    for (const SlotSpec& s : c_.slots) complete = complete || has_complete(s.on_put) || has_complete(s.on_take);
    for (const Portal& p : c_.portals) complete = complete || has_complete(p.on_enter);
    for (const Ride& r : c_.rides) complete = complete || has_complete(r.on_end);
    for (const Prop& p : c_.props) complete = complete || has_complete(p.flame.on_lit);
    if (!complete) e("", "no action list that a trigger, interactable, slot, portal, ride or flame starts contains \"complete\"");
    // Possible strands: a re-closable gate between the start and a needed thing.
    for (std::size_t i = 0; i < c_.segments.size(); ++i) {
        if (gate_class(c_, static_cast<Index>(i)) != GateClass::Reclosable) continue;
        w("", cat({"possible strand: segment \"", c_.segments[i].id,
                   "\" has a state gate that can close again (its variables are lowered by some action or read the world); make it a latch"}));
    }
    // between(hour, a, b) bounds.
    for (std::size_t x = 0; x < c_.exprs.size(); ++x) {
        const Program& p = c_.exprs[x];
        for (std::size_t i = 3; i < p.ops.size(); ++i) {
            const Op& op = p.ops[i];
            if (op.code != OpCode::Call || op.func != Func::Between) continue;
            const Op& xa = p.ops[i - 3];
            const Op& oa = p.ops[i - 2];
            const Op& ob = p.ops[i - 1];
            if (xa.code != OpCode::LoadBuiltin || xa.a != static_cast<std::int32_t>(Builtin::Hour)) continue;
            if (oa.code != OpCode::Const || ob.code != OpCode::Const) continue;
            if (oa.k < 0.0f || oa.k > 24.0f || ob.k < 0.0f || ob.k > 24.0f) {
                w("", cat({"between(hour, ", fmt_f(oa.k), ", ", fmt_f(ob.k), ") uses bounds outside 0..24 in \"", p.source, "\""}));
            }
        }
    }
}

// ====================================================================== V1..V18

void Validator::check_v1() {
    for (const Action& a : c_.actions) {
        if (a.var < 0 || prog_var_[static_cast<std::size_t>(a.var)] == 0) continue;
        const VarSpec& s = c_.vars[static_cast<std::size_t>(a.var)];
        if (s.kind != VarKind::Plain) continue;
        const Program* p = prog(a.value);
        const bool is_const = p != nullptr && p->ops.size() == 1 && p->ops[0].code == OpCode::Const;
        switch (a.kind) {
            case ActionKind::Set:
                if (!is_const) {
                    e("V1", cat({"progress variable \"", s.name, "\" is set from an expression (\"", p != nullptr ? p->source : std::string(),
                                 "\"): latches take constants"}));
                } else if (p->ops[0].k < s.initial) {
                    e("V1", cat({"an action lowers the progress latch \"", s.name, "\" to ", fmt_f(p->ops[0].k), " (K1: latches move forward)"}));
                }
                break;
            case ActionKind::Add:
                if (!is_const || p->ops[0].k < 0.0f || a.f1 > 0.0f) {
                    e("V1", cat({"progress variable \"", s.name, "\" is changed by an add that can lower it (negative, computed or with mod)"}));
                }
                break;
            case ActionKind::Reset:
                e("V1", cat({"reset touches the progress latch \"", s.name, "\" (retries reset only non-latch values)"}));
                break;
            case ActionKind::TweenVar:
                e("V1", cat({"tween_var animates the progress variable \"", s.name, "\" (latches move forward in one step)"}));
                break;
            default: break;
        }
    }
    // Two different constants written to one progress latch can move it back.
    for (std::size_t v = 0; v < c_.vars.size(); ++v) {
        if (prog_var_[v] == 0 || c_.vars[v].kind != VarKind::Plain) continue;
        std::vector<float> ks;
        for (const Action& a : c_.actions) {
            if (a.kind != ActionKind::Set || a.var != static_cast<VarId>(v)) continue;
            const Program* p = prog(a.value);
            if (p != nullptr && p->ops.size() == 1 && p->ops[0].code == OpCode::Const) ks.push_back(p->ops[0].k);
        }
        std::sort(ks.begin(), ks.end());
        ks.erase(std::unique(ks.begin(), ks.end()), ks.end());
        if (ks.size() > 1) e("V1", cat({"the progress latch \"", c_.vars[v].name, "\" is set to different values (", fmt_int(static_cast<std::int64_t>(ks.size())), "): a later set may lower it"}));
    }
}

void Validator::check_v2() {
    for (const TriggerSpec& t : c_.triggers) {
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        if (!reads_local(t.when, seen) || t.cosmetic) continue;
        if (t.rearm) e("V2", cat({"trigger \"", t.id, "\" reads a local hour and re-arms: local-hour results must latch (rearm false) or be cosmetic"}));
        bool latch = false;
        each_action(t.on_fire, [&](const Action& a) {
            if ((a.kind == ActionKind::Set || a.kind == ActionKind::Add) && a.var >= 0 && latch_var_[static_cast<std::size_t>(a.var)] != 0) latch = true;
        });
        if (!latch) e("V2", cat({"trigger \"", t.id, "\" reads a local hour but writes no latch (set a plain variable that is never lowered), or mark it cosmetic"}));
    }
    // Other progress conditions that read local hours directly must go through such a trigger.
    for (const ProgressCond& pc : prog_conds_) {
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        if (!reads_local(pc.expr, seen)) continue;
        if (starts_with(pc.where, "trigger")) continue;
        e("V2", cat({pc.where, " reads a local hour directly; latch the result through a trigger (R6.8)"}));
    }
}

void Validator::check_v3_v5() {
    // Lokum: the matchbox (V5) and that come cannot be disabled.
    bool matches = c_.start.matches;
    for (const Action& a : c_.actions) {
        if (a.kind != ActionKind::Set || a.var != find_var(c_, "lale.matches")) continue;
        const Program* p = prog(a.value);
        if (p == nullptr || !(p->ops.size() == 1 && p->ops[0].code == OpCode::Const && p->ops[0].k == 0.0f)) matches = true;
    }
    if (!matches) e("V5", "Lale never owns a matchbox (start.matches false and no action sets lale.matches): Lokum cannot be rekindled from the sky");
    if (c_.start.lokum == CompanionStart::Absent && !conds_.empty()) {
        e("V5", "Lokum is absent but progress needs hour conditions: he is the hearth (R2.3)");
    }
    bool sleeps = false, wakes = c_.start.lokum != CompanionStart::Asleep;
    for (const Action& a : c_.actions) {
        sleeps = sleeps || a.kind == ActionKind::LokumSleep;
        wakes = wakes || a.kind == ActionKind::LokumWake;
    }
    if (!wakes) w("V5", "Lokum starts asleep and no action wakes him (the kindle wakes him only if a trigger does)");
    if (sleeps) w("V5", "a script puts Lokum to sleep: he cannot answer \"come\" until something wakes him (R11.2)");
    // Lamps: put out (snuff hold) or rekindled by a younger flame (a lighter in light_by).
    for (std::size_t i = 0; i < c_.props.size(); ++i) {
        const FlameSpec& f = c_.props[i].flame;
        if (!f.present || f.fixed) continue;
        bool lighter = f.light_by_lokum;
        for (Index it : f.light_by_items) lighter = lighter || c_.items[static_cast<std::size_t>(it)].flame.present;
        if (f.snuff == SnuffMode::Never && !lighter) {
            e("V3", cat({"lamp \"", c_.props[i].id, "\" can be neither put out (snuff: never) nor rekindled (empty light_by): K3"}));
            continue;
        }
        // Its put-out / meet focus must stay reachable: stand points in front of it (|x| <= radius)
        // in every region Lale can be in after lighting it, i.e. in a region that no re-closable
        // gate separates from the rest (region_kept).
        const Vec3 base = c_.props[i].at.kind == AnchorKind::Rail ? rail_point(c_, c_.props[i].at)
                                                                   : (c_.props[i].poses.empty() ? Vec3{} : c_.props[i].poses[0].xform.pos);
        const Vec3 fp = base + f.point;
        bool kept = false, any = false;
        for (const StandPoint& sp : stand_.points) {
            if (sp.region_open < 0 || std::fabs(sp.pos.x - fp.x) > f.radius) continue;
            any = true;
            kept = kept || (sp.region_kept >= 0 && sp.region_kept == stand_.start_region_kept);
        }
        if (!any && !c_.props[i].flame.light_by_lokum) {
            e("V3", cat({"lamp \"", c_.props[i].id, "\" has no place where Lale can stand within its radius (", fmt_f(f.radius), " m along x)"}));
        } else if (any && !kept) {
            e("V3", cat({"lamp \"", c_.props[i].id, "\" can be reached only through a gate that may close again: once lit it may stay out of reach (K3)"}));
        }
    }
}

void Validator::check_v4() {
    for (std::size_t i = 0; i < c_.props.size(); ++i) {
        const Prop& pr = c_.props[i];
        if (!pr.flame.present || !pr.flame.fixed || pr.flame.init.from != KindleFrom::Hour) continue;
        const Vec3 fp = (pr.at.kind == AnchorKind::Rail ? rail_point(c_, pr.at) : (pr.poses.empty() ? Vec3{} : pr.poses[0].xform.pos)) + pr.flame.point;
        const float h = pr.flame.init.hour;
        for (const HourCond& hc : conds_) {
            const Vec3 a = c_.places[static_cast<std::size_t>(hc.place)].anchor;
            if (room_of(a) != room_of(fp) || distance(a, fp) > pr.flame.reach + hp_.exit_margin) continue;
            bool satisfies = false;
            if (hc.need == HourNeed::Window) satisfies = window_has(hc, h);
            if (hc.need == HourNeed::LitBy) satisfies = hc.flame == EntityRef{EntityKind::Prop, static_cast<Index>(i)};
            if (!satisfies) {
                e("V4", cat({"fixed flame \"", pr.id, "\" (", hfmt(h), ") reaches the progress anchor of \"", place_name(hc.place), "\" (",
                             fmt_f(distance(a, fp), 2), " m <= ", fmt_f(pr.flame.reach + hp_.exit_margin, 2), " m) and does not give the hour it needs"}));
            }
        }
    }
}

void Validator::check_v6_v7_v9_v15() {
    for (const HourCond& hc : conds_) {
        const std::string name = place_name(hc.place);
        if (hc.need == HourNeed::Window) {
            const std::string wtxt = cat({hc.negated ? "not " : "", "[", hfmt(hc.a), ", ", hfmt(hc.b), ")"});
            bool any = false;
            for (float h : all_hours_) any = any || window_has(hc, h);
            if (!any) {
                bool later = false;
                for (float h : later_lens_hours_) later = later || window_has(hc, h);
                if (later) {
                    e("V9", cat({"\"", name, "\" needs ", wtxt, ": only a lens of a LATER chapter brings that hour (R8.3)"}));
                } else {
                    e("V6", cat({"\"", name, "\" needs ", wtxt, ": no producible hour (arc, earlier lenses, fixed flames) lies in it"}));
                }
                continue;
            }
            bool placed = false;
            for (const Delivery& d : deliveries_[static_cast<std::size_t>(hc.place)]) {
                for (float h : d.hours) placed = placed || window_has(hc, h);
            }
            if (!placed) {
                e("V7", cat({"\"", name, "\" needs ", wtxt, ": no delivery (the sky, a paw mark, a lamp, the hand flame) can bring such an hour to its anchor"}));
            }
            // V15: within each band, the producible hours are all inside or all outside the window.
            for (std::int32_t band = 0; band < hour_band_count; ++band) {
                bool in = false, out = false;
                for (float h : all_hours_) {
                    if (hour_band(hp_, h) != band) continue;
                    (window_has(hc, h) ? in : out) = true;
                }
                if (in && out) {
                    e("V15", cat({"\"", name, "\" needs ", wtxt, ": the band \"", hp_.bands[band].id,
                                  "\" has producible hours on both sides of the window, so the glass colour cannot tell (put the window edges on band edges)"}));
                }
            }
        } else if (hc.need == HourNeed::Sky) {
            // in_sky: the sky delivers unless a fixed flame always covers it (V4 reports that).
        } else {
            // lit_by(e, f): f must be able to reach e.
            bool can = false;
            for (const Delivery& d : deliveries_[static_cast<std::size_t>(hc.place)]) {
                if (hc.flame.kind == EntityKind::Prop && d.kind == DeliveryKind::Prop && d.index == hc.flame.index) can = true;
                if (hc.flame.kind == EntityKind::Companion && d.kind == DeliveryKind::Paw) can = true;
                if (hc.flame.kind == EntityKind::Item && d.kind == DeliveryKind::Hand) can = true;
            }
            if (hc.flame.kind == EntityKind::Puzzle) can = true;  // beams: V17
            if (!can) e("V7", cat({"\"", name, "\" needs lit_by(", id_of(hc.flame), "): that flame's pool can never reach its anchor"}));
        }
    }
    // Hints with a lens must name a lens caught earlier (V9).
    for (const HintSpec& h : c_.hints) {
        if (h.lens == no_str) continue;
        const LensInfo* l = cat_.lens(str_of(c_, h.lens));
        if (l == nullptr) continue;
        bool owned = false;
        for (float x : lens_hours_) owned = owned || x == l->hour;
        if (!owned) e("V9", cat({"a hint pulses the lens \"", l->id, "\" which is not caught before or in this chapter"}));
    }
}

void Validator::check_v8() {
    for (std::size_t i = 0; i < conds_.size(); ++i) {
        for (std::size_t j = i + 1; j < conds_.size(); ++j) {
            const HourCond& a = conds_[i];
            const HourCond& b = conds_[j];
            if (a.group != b.group || a.place == b.place || a.need != HourNeed::Window || b.need != HourNeed::Window) continue;
            bool shared = false;  // one hour that satisfies both
            for (float h : all_hours_) shared = shared || (window_has(a, h) && window_has(b, h));
            if (shared) continue;
            const Vec3 pa = c_.places[static_cast<std::size_t>(a.place)].anchor;
            const Vec3 pb = c_.places[static_cast<std::size_t>(b.place)].anchor;
            auto separable = [&](const HourCond& x, const Vec3& other, const HourCond& y) {
                for (const Delivery& d : deliveries_[static_cast<std::size_t>(x.place)]) {
                    if (d.kind == DeliveryKind::Sky) continue;
                    bool fits = false;
                    for (float h : d.hours) fits = fits || window_has(x, h);
                    if (!fits || distance(d.point, other) <= d.reach + hp_.exit_margin) continue;
                    // y must then get its hour some way: the sky, or another delivery.
                    for (const Delivery& e2 : deliveries_[static_cast<std::size_t>(y.place)]) {
                        for (float h : e2.hours) {
                            if (window_has(y, h)) return true;
                        }
                    }
                }
                return false;
            };
            if (!separable(a, pb, b) && !separable(b, pa, a)) {
                e("V8", cat({"\"", place_name(a.place), "\" and \"", place_name(b.place),
                             "\" need different hours, but every delivery that brings one also covers the other"}));
            }
        }
    }
}

void Validator::check_v10() {
    for (const HourCond& hc : conds_) {
        if (c_.places[static_cast<std::size_t>(hc.place)].lale_shade) {
            e("V10", cat({"\"", place_name(hc.place), "\" is lale_shade (a toy) but progress reads its hour (K7)"}));
        }
    }
    for (const ProgressCond& pc : prog_conds_) {
        const Program* p = prog(pc.expr);
        if (p == nullptr) continue;
        for (const Op& op : p->ops) {
            if (op.code != OpCode::Call || op.func != Func::LocalHour) continue;
            std::int32_t place = -1;
            if (op.r0.kind == EntityKind::Prop) place = find_place(c_, PlaceKind::Prop, op.r0.index);
            if (op.r0.kind == EntityKind::Actor) place = find_place(c_, PlaceKind::Actor, op.r0.index);
            if (place >= 0 && c_.places[static_cast<std::size_t>(place)].lale_shade) {
                e("V10", cat({"\"", place_name(place), "\" is lale_shade (a toy) but ", pc.where, " reads its local hour (K7)"}));
            }
        }
    }
}

void Validator::check_v11() {
    // Every hour gate is an entry-tested open_if (segments, portals) and has an hour that opens it.
    float builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    std::vector<float> vars(c_.vars.size(), 0.0f);
    EvalContext ctx;
    ctx.vars = vars.data();
    ctx.var_count = static_cast<std::int32_t>(vars.size());
    ctx.builtins = builtins;
    for (std::size_t i = 0; i < c_.segments.size(); ++i) {
        const RailSegment& s = c_.segments[i];
        if (s.open_if == no_expr || !expr_is_time_only(c_, s.open_if)) continue;
        bool opens = false;
        for (float h : sky_hours_) {
            builtins[static_cast<std::size_t>(Builtin::Hour)] = h;
            builtins[static_cast<std::size_t>(Builtin::T)] = h;
            opens = opens || truthy(eval_chapter_expr(c_, s.open_if, ctx, 0.0f));
        }
        if (!opens) e("V11", cat({"segment \"", s.id, "\" has an hour gate that no hour of the arc opens"}));
    }
    // MECHANIC R6.2 / R6.9 as marked [action, 2026-11-27] (binding): no hour changes any
    // collision in v1, and Lale's free body changes depth only through portals. An hour gate on a
    // way Lale may walk (who player or both) is an error; a portal's hour gate stays legal (tested
    // on entry); a constant open_if reads no hour and is not a gate.
    for (std::size_t i = 0; i < c_.segments.size(); ++i) {
        const RailSegment& s = c_.segments[i];
        if (s.open_if == no_expr || (static_cast<std::uint8_t>(s.who) & static_cast<std::uint8_t>(Who::Player)) == 0) continue;
        if (expr_is_constant(s.open_if)) continue;
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        if (expr_is_time_only(c_, s.open_if) || reads_local(s.open_if, seen)) {
            e("V11", cat({"segment \"", s.id, "\": Lale's way opens by an hour; no hour changes collision (R6.2 [action]) - "
                          "gate a portal or latch the hour through a trigger"}));
        }
    }
    // Interactables / slots / spots whose availability reads a local hour are hour gates that are
    // not entry-tested: a pool walking away would take the prompt with it (R6.9).
    for (const InteractableSpec& s : c_.interactables) {
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        if (reads_local(s.avail_if, seen)) e("V11", cat({"interactable \"", s.id, "\" is available only under a local hour; latch it through a trigger first (R6.9)"}));
    }
    for (const SpotSpec& s : c_.spots) {
        std::vector<std::uint8_t> seen(c_.vars.size(), 0);
        if (reads_local(s.avail_if, seen)) e("V11", cat({"spot \"", s.id, "\" is available only under a local hour (R6.9)"}));
    }
}

void Validator::check_v12() {
    for (std::size_t i = 0; i < c_.rooms.size(); ++i) {
        const ZoneSpec& a = c_.zones[static_cast<std::size_t>(c_.rooms[i])];
        for (std::size_t j = i + 1; j < c_.rooms.size(); ++j) {
            const ZoneSpec& b = c_.zones[static_cast<std::size_t>(c_.rooms[j])];
            const bool overlap = a.lo.x < b.hi.x && b.lo.x < a.hi.x && a.lo.y < b.hi.y && b.lo.y < a.hi.y && a.lo.z < b.hi.z && b.lo.z < a.hi.z;
            if (overlap) e("V12", cat({"rooms \"", a.id, "\" and \"", b.id, "\" overlap"}));
        }
    }
    for (std::size_t i = 0; i < c_.portals.size(); ++i) {
        const Portal& p = c_.portals[i];
        if (p.node < 0 || p.to < 0 || static_cast<Index>(i) > p.to) continue;
        const Portal& q = c_.portals[static_cast<std::size_t>(p.to)];
        if (q.node < 0) continue;
        const std::int32_t ra = room_of(c_.nodes[static_cast<std::size_t>(p.node)].pos);
        const std::int32_t rb = room_of(c_.nodes[static_cast<std::size_t>(q.node)].pos);
        if (ra == rb) {
            e("V12", cat({"portals \"", p.id, "\" and \"", q.id, "\" join two places of one room (",
                          ra == 0 ? std::string("outdoors") : c_.zones[static_cast<std::size_t>(c_.rooms[static_cast<std::size_t>(ra - 1)])].id,
                          "): light would cross a door"}));
        }
    }
}

void Validator::check_v13() {
    std::int32_t flames = 1;  // Lokum
    bool hand = false;
    for (const Prop& p : c_.props) flames += p.flame.present ? 1 : 0;
    for (const ItemSpec& it : c_.items) hand = hand || it.flame.present;
    flames += hand ? 1 : 0;
    if (flames > hp_.max_lit_flames) e("V13", cat({fmt_int(flames), " flames can burn at once (budget ", fmt_int(hp_.max_lit_flames), ")"}));
    if (static_cast<std::int32_t>(c_.places.size()) > hp_.max_anchors) {
        e("V13", cat({fmt_int(static_cast<std::int64_t>(c_.places.size())), " things of the place (budget ", fmt_int(hp_.max_anchors), ")"}));
    }
    if (static_cast<std::int32_t>(c_.rooms.size()) > hp_.max_rooms) {
        e("V13", cat({fmt_int(static_cast<std::int64_t>(c_.rooms.size())), " rooms (budget ", fmt_int(hp_.max_rooms), ")"}));
    }
    for (std::size_t z = 0; z < c_.camera.zones.size(); ++z) {
        const CameraZone& cz = c_.camera.zones[z];
        auto inside = [&](Vec3 p) { return p.x >= cz.lo.x && p.x <= cz.hi.x && p.y >= cz.lo.y - 50.0f && p.y <= cz.hi.y + 50.0f; };
        std::int32_t lights = 0, shadowed = 0;
        for (const LightSpec& l : c_.lights) {
            Vec3 pos = l.at.pos;
            if (l.at.kind == AnchorKind::Rail) pos = rail_point(c_, l.at);
            if (l.at.kind == AnchorKind::Entity) continue;  // attached lights move with their parent
            if (!inside(pos)) continue;
            ++lights;
            shadowed += l.shadows ? 1 : 0;
        }
        for (const Prop& p : c_.props) {
            if (p.flame.present && p.flame.reach > 0.0f && inside(p.poses.empty() ? Vec3{} : p.poses[0].xform.pos)) ++lights;
        }
        lights += 1;  // Lokum's pool light
        if (lights > 12) e("V13", cat({"camera zone ", fmt_int(static_cast<std::int64_t>(z)), " holds ", fmt_int(lights), " local lights (budget 12)"}));
        if (shadowed > hp_.light.max_shadowed) {
            e("V13", cat({"camera zone ", fmt_int(static_cast<std::int64_t>(z)), " has ", fmt_int(shadowed), " shadowed lights (budget ", fmt_int(hp_.light.max_shadowed), ")"}));
        }
    }
}

void Validator::check_v16() {
    auto tagged = [&](Index asset) {
        if (asset < 0 || static_cast<std::size_t>(asset) >= c_.assets.size()) return false;
        const AssetInfo* a = cat_.asset(c_.assets[static_cast<std::size_t>(asset)]);
        return a != nullptr && asset_has_tag(*a, "open_flame");
    };
    for (const StaticItem& s : c_.statics) {
        if (tagged(s.asset)) e("V16", cat({"static mesh \"", c_.assets[static_cast<std::size_t>(s.asset)], "\" shows an open flame: make it a flame prop (R1.1)"}));
    }
    for (const Prop& p : c_.props) {
        if (tagged(p.asset) && !p.flame.present) e("V16", cat({"prop \"", p.id, "\" shows an open flame but has no flame block (R1.1)"}));
    }
}

void Validator::check_v17() {
    for (std::size_t i = 0; i < c_.puzzles.size(); ++i) {
        const PuzzleSpec& p = c_.puzzles[i];
        if (p.kind != PuzzleKind::Beam || p.beam.source.from_sun) continue;
        const BeamSpec& b = p.beam;
        for (std::size_t t = 0; t < b.targets.size(); ++t) {
            const VarId hit = find_var(c_, cat({p.id, ".", b.targets[t].id}));
            if (hit < 0 || prog_var_[static_cast<std::size_t>(hit)] == 0) continue;
            // The wheel steps the player can reach: a dir_var cycled by add with mod m -> 0..m-1;
            // otherwise its initial value and every constant it is set to.
            std::vector<float> steps;
            if (b.source.dir_var != no_var) {
                steps.push_back(c_.vars[static_cast<std::size_t>(b.source.dir_var)].initial);
                for (const Action& a : c_.actions) {
                    if (a.var != b.source.dir_var) continue;
                    if (a.kind == ActionKind::Add && a.f1 > 0.0f) {
                        for (std::int32_t k = 0; k < static_cast<std::int32_t>(a.f1) && k < 360; ++k) steps.push_back(static_cast<float>(k));
                    }
                    const Program* pv = prog(a.value);
                    if (a.kind == ActionKind::Set && pv != nullptr && pv->ops.size() == 1 && pv->ops[0].code == OpCode::Const) steps.push_back(pv->ops[0].k);
                }
            } else {
                steps.push_back(0.0f);
            }
            std::vector<Segment2> segs;
            for (std::size_t m = 0; m < b.mirrors.size(); ++m) {
                const BeamMirror& mr = b.mirrors[m];
                const float v = mr.var != no_var ? c_.vars[static_cast<std::size_t>(mr.var)].initial : 0.0f;
                const float ang = mr.angle0 + mr.step_deg * static_cast<float>(mod_pos(static_cast<std::int32_t>(std::lround(v)), mr.steps));
                const Vec2 half = dir_from_deg(ang) * (0.5f * mr.length);
                segs.push_back(Segment2{mr.pos - half, mr.pos + half, true, mr.two_sided, static_cast<std::int32_t>(m)});
            }
            std::vector<Vec2> tp;
            std::vector<float> tr;
            for (const BeamTarget& bt : b.targets) {
                tp.push_back(bt.pos);
                tr.push_back(bt.radius);
            }
            bool any = false;
            BeamHit h;
            for (float st : steps) {
                trace_beam(b.source.pos, dir_from_deg(b.source.dir_deg + b.source.step_deg * st), segs, tp, tr, b.max_bounces, b.max_length, h);
                if (h.target == static_cast<std::int32_t>(t)) {
                    any = true;
                    // Every progress anchor that needs the beam (lit_by) lies in its band at that step.
                    for (const HourCond& hc : conds_) {
                        if (hc.need != HourNeed::LitBy || hc.flame != EntityRef{EntityKind::Puzzle, static_cast<Index>(i)}) continue;
                        const Vec3 a = c_.places[static_cast<std::size_t>(hc.place)].anchor;
                        const Vec2 pa{a.x, a.z};
                        bool in = false;
                        float d0 = 0.0f;
                        for (std::size_t k = 1; k < h.points.size(); ++k) {
                            const Vec2 sa = h.points[k - 1];
                            const Vec2 sb = (k + 1 == h.points.size()) ? h.target_far : h.points[k];
                            const Vec2 ab = sb - sa;
                            const float len2 = length_sq(ab);
                            const float u = len2 > 0.0f ? clamp01(dot(pa - sa, ab) / len2) : 0.0f;
                            const float dist = length(pa - (sa + ab * u));
                            in = in || dist <= b.hour.half_width + b.hour.spread * (d0 + u * std::sqrt(len2));
                            d0 += length(h.points[k] - h.points[k - 1]);
                        }
                        if (!in) e("V17", cat({"\"", place_name(hc.place), "\" needs the beam \"", p.id, "\" but lies outside its band when it hits \"", b.targets[t].id, "\""}));
                    }
                    break;
                }
            }
            if (!any) e("V17", cat({"beam \"", p.id, "\" never hits its progress target \"", b.targets[t].id, "\" at any reachable wheel step"}));
        }
    }
}

void Validator::check_v18() {
    const float band = 0.2f;
    for (std::size_t p = 0; p < c_.places.size(); ++p) {
        if (prog_place_[p] == 0 && !is_teaching(static_cast<std::int32_t>(p))) continue;
        for (const Delivery& d : deliveries_[p]) {
            if (d.kind == DeliveryKind::Sky || d.kind == DeliveryKind::Beam) continue;
            const float edge_in = d.reach - d.dist;                 // inside by this much
            const float edge_out = d.reach + hp_.exit_margin - d.dist;
            if (edge_in < band || std::fabs(edge_out) < band) {
                std::string what;
                switch (d.kind) {
                    case DeliveryKind::Paw: what = cat({"Lokum settled at \"", c_.spots[static_cast<std::size_t>(d.index)].id, "\""}); break;
                    case DeliveryKind::Prop: what = cat({"the lamp \"", c_.props[static_cast<std::size_t>(d.index)].id, "\""}); break;
                    case DeliveryKind::Hand: what = "the hand flame at its nearest stand point"; break;
                    default: what = "a delivery"; break;
                }
                e("V18", cat({"\"", place_name(static_cast<std::int32_t>(p)), "\" is ", fmt_f(d.dist, 2), " m from ", what, " (reach ",
                              fmt_f(d.reach, 2), " m): within 0.2 m of the pool's edge, the result could flicker; move the anchor"}));
            }
        }
        // Pools that just miss (outside by less than 0.2 m) also jitter.
        for (std::size_t s = 0; s < c_.spots.size() && prog_place_[p] != 0; ++s) {
            const Vec3 fp = rail_point(c_, c_.spots[s].goal) + Vec3{0.0f, hp_.lokum.settled_y, 0.0f};
            const float d = distance(fp, c_.places[p].anchor);
            const float out = d - hp_.lokum.settled_reach;
            if (out > 0.0f && out < band) {
                e("V18", cat({"\"", place_name(static_cast<std::int32_t>(p)), "\" is ", fmt_f(out, 2), " m outside the pool of Lokum settled at \"",
                              c_.spots[s].id, "\": within 0.2 m of the edge"}));
            }
        }
    }
}

void Validator::check_places_change() {
    // An of_place owner whose here bindings change at no producible hour is useless (warning).
    std::vector<float> builtins(static_cast<std::size_t>(Builtin::Count), 0.0f);
    std::vector<float> vars(c_.vars.size(), 0.0f);
    EvalContext ctx;
    ctx.vars = vars.data();
    ctx.var_count = static_cast<std::int32_t>(vars.size());
    ctx.builtins = builtins.data();
    std::vector<float> hours = all_hours_;
    hours.insert(hours.end(), lokum_hours_.begin(), lokum_hours_.end());
    for (std::size_t p = 0; p < c_.places.size(); ++p) {
        const PlaceRef& pr = c_.places[p];
        const std::vector<Binding>* binds = nullptr;
        bool schedule = false;
        switch (pr.kind) {
            case PlaceKind::Prop: binds = &c_.props[static_cast<std::size_t>(pr.index)].binds; break;
            case PlaceKind::Light: binds = &c_.lights[static_cast<std::size_t>(pr.index)].binds; break;
            case PlaceKind::Emitter: binds = &c_.emitters[static_cast<std::size_t>(pr.index)].binds; break;
            case PlaceKind::Sound: binds = &c_.audio.emitters[static_cast<std::size_t>(pr.index)].binds; break;
            case PlaceKind::Actor: {
                const ActorSpec& a = c_.actors[static_cast<std::size_t>(pr.index)];
                binds = &a.binds;
                schedule = a.clock == ScheduleClock::Here && a.schedule.size() > 1;
                break;
            }
        }
        if (schedule) continue;
        bool any_here = false, changes = false;
        for (const Binding& b : *binds) {
            if (b.input != BindInput::Here && !(b.input == BindInput::Expr && b.by >= 0 && c_.exprs[static_cast<std::size_t>(b.by)].reads_here)) continue;
            any_here = true;
            float first = 0.0f;
            bool primed = false;
            for (float h : hours) {
                builtins[static_cast<std::size_t>(Builtin::Here)] = h;
                const float v = b.input == BindInput::Expr ? eval_chapter_expr(c_, b.by, ctx, 0.0f) : h;
                float out = v;
                if (!b.curve.empty()) {
                    float x = v;
                    if (b.cycle > 0.0f) x = b.curve.keys().front().x + wrap(v - b.curve.keys().front().x, b.cycle);
                    out = b.curve.eval(x);
                }
                if (!primed) {
                    first = out;
                    primed = true;
                } else if (std::fabs(out - first) > 1e-4f) {
                    changes = true;
                }
            }
        }
        // Owners that are only read by conditions (hour_at) need no binding.
        if (any_here && !changes) w("", cat({"\"", place_name(static_cast<std::int32_t>(p)), "\" is of the place but changes at no producible hour"}));
    }
}

// ====================================================================== V14: canonical reset

void Validator::check_v14() {
    // Abstract search per progress condition with hour windows (K4). State: the band of each
    // relevant flame (or out), where Lokum is (following / at one of the paw marks that matter),
    // whether a hand flame is held and its band, the sky's band. Actions: kindle Lokum (sky bands
    // on the arc, owned lenses), meet (a lit flame gives its band to another: the younger gives,
    // and either can be made the younger by rekindling), put out (lamps with snuff hold, Lokum by
    // hold-E, the hand flame by pinching), send / call Lokum, turn the sky to any band on the arc.
    // Goal: every anchor of the condition gets a local band inside its window. Every state reachable
    // from the start must reach a goal state.
    std::vector<std::int32_t> sky_bands;
    for (float h : sky_hours_) {
        const std::int32_t b = hour_band(hp_, h);
        if (std::find(sky_bands.begin(), sky_bands.end(), b) == sky_bands.end()) sky_bands.push_back(b);
    }
    std::vector<std::int32_t> lokum_bands;
    for (float h : lokum_hours_) {
        const std::int32_t b = hour_band(hp_, h);
        if (std::find(lokum_bands.begin(), lokum_bands.end(), b) == lokum_bands.end()) lokum_bands.push_back(b);
    }
    std::sort(lokum_bands.begin(), lokum_bands.end());
    for (std::size_t g = 0; g < prog_conds_.size(); ++g) {
        std::vector<const HourCond*> cs;
        for (const HourCond& hc : conds_) {
            if (hc.group == static_cast<std::int32_t>(g) && hc.need == HourNeed::Window) cs.push_back(&hc);
        }
        if (cs.empty()) continue;
        // Relevant deliveries: paw marks and lamps that reach any anchor of the condition.
        std::vector<Index> paws, lamps;
        bool hand = false;
        for (const HourCond* hc : cs) {
            for (const Delivery& d : deliveries_[static_cast<std::size_t>(hc->place)]) {
                if (d.kind == DeliveryKind::Paw && std::find(paws.begin(), paws.end(), d.index) == paws.end()) paws.push_back(d.index);
                if (d.kind == DeliveryKind::Prop && std::find(lamps.begin(), lamps.end(), d.index) == lamps.end()) lamps.push_back(d.index);
                hand = hand || d.kind == DeliveryKind::Hand;
            }
        }
        if (paws.size() > 6 || lamps.size() > 3) {
            w("V14", cat({prog_conds_[g].where, ": ", fmt_int(static_cast<std::int64_t>(lamps.size())), " lamps and ",
                          fmt_int(static_cast<std::int64_t>(paws.size())),
                          " paw marks reach its anchors (the abstract search takes at most 3 and 6): canonical reset not proven"}));
            continue;
        }
        // Encoding: band values 0..6, 7 = out. Lokum place 0 = following, 1 + k = paw k.
        const std::int32_t nb = 8;
        const std::int32_t places = 1 + static_cast<std::int32_t>(paws.size());
        std::int64_t total = static_cast<std::int64_t>(nb) * places * (hand ? nb : 1) * static_cast<std::int64_t>(sky_bands.size());
        for (std::size_t k = 0; k < lamps.size(); ++k) total *= nb;
        if (total > 10000) {
            w("V14", cat({prog_conds_[g].where, ": ", fmt_int(total), " abstract states (more than 10^4): canonical reset not proven"}));
            continue;
        }
        struct S {
            std::int32_t lokum = 7, place = 0, hand = 7, sky = 0;
            std::int32_t lamp[3] = {7, 7, 7};
        };
        auto encode = [&](const S& s) {
            std::int64_t k = s.lokum;
            k = k * places + s.place;
            k = k * (hand ? nb : 1) + (hand ? s.hand : 0);
            k = k * static_cast<std::int64_t>(sky_bands.size()) + s.sky;
            for (std::size_t i = 0; i < lamps.size(); ++i) k = k * nb + s.lamp[i];
            return k;
        };
        auto decode = [&](std::int64_t k) {
            S s;
            for (std::size_t i = lamps.size(); i-- > 0;) {
                s.lamp[i] = static_cast<std::int32_t>(k % nb);
                k /= nb;
            }
            s.sky = static_cast<std::int32_t>(k % static_cast<std::int64_t>(sky_bands.size()));
            k /= static_cast<std::int64_t>(sky_bands.size());
            if (hand) {
                s.hand = static_cast<std::int32_t>(k % nb);
                k /= nb;
            }
            s.place = static_cast<std::int32_t>(k % places);
            k /= places;
            s.lokum = static_cast<std::int32_t>(k);
            return s;
        };
        // The local band of an anchor in a state: nearest non-quiet pool, else a quiet one, else the sky.
        auto goal = [&](const S& s) {
            const std::int32_t skyb = sky_bands[static_cast<std::size_t>(s.sky)];
            for (const HourCond* hc : cs) {
                std::int32_t band = skyb;
                float best = float_big;
                bool best_loud = false;
                for (const Delivery& d : deliveries_[static_cast<std::size_t>(hc->place)]) {
                    std::int32_t b = 7;
                    if (d.kind == DeliveryKind::Paw) {
                        const auto it = std::find(paws.begin(), paws.end(), d.index);
                        if (it != paws.end() && s.place == 1 + static_cast<std::int32_t>(it - paws.begin())) b = s.lokum;
                    } else if (d.kind == DeliveryKind::Prop) {
                        const auto it = std::find(lamps.begin(), lamps.end(), d.index);
                        if (it != lamps.end()) b = s.lamp[it - lamps.begin()];
                    } else if (d.kind == DeliveryKind::Hand) {
                        b = s.hand;
                    }
                    if (b == 7) continue;
                    const bool loud = b != skyb;
                    if ((loud && !best_loud) || (loud == best_loud && d.dist < best)) {
                        best = d.dist;
                        best_loud = loud;
                        band = b;
                    }
                }
                bool ok = false;
                for (float h : all_hours_) {
                    if (hour_band(hp_, h) == band && window_has(*hc, h)) ok = true;
                }
                if (!ok) return false;
            }
            return true;
        };
        // Lamp lightability and bands it accepts (catch_if).
        std::vector<std::vector<std::int32_t>> lamp_ok(lamps.size());
        std::vector<std::uint8_t> lamp_snuff(lamps.size(), 0);
        for (std::size_t i = 0; i < lamps.size(); ++i) {
            const FlameSpec& f = c_.props[static_cast<std::size_t>(lamps[i])].flame;
            lamp_snuff[i] = (!f.fixed && f.snuff == SnuffMode::Hold) ? 1 : 0;
            if (!flame_can_be_lit_from_lokum(lamps[i])) continue;
            const std::vector<float> ok_hours = catch_filter(f, lokum_hours_);
            for (float h : ok_hours) {
                const std::int32_t b = hour_band(hp_, h);
                if (std::find(lamp_ok[i].begin(), lamp_ok[i].end(), b) == lamp_ok[i].end()) lamp_ok[i].push_back(b);
            }
        }
        auto successors = [&](const S& s, std::vector<S>& out) {
            out.clear();
            for (std::int32_t b : lokum_bands) {  // kindle Lokum (match / lens / meet a fixed flame)
                S n = s;
                n.lokum = b;
                out.push_back(n);
            }
            { S n = s; n.lokum = 7; out.push_back(n); }  // hold-E: put Lokum out
            for (std::int32_t p = 0; p < places; ++p) { S n = s; n.place = p; out.push_back(n); }  // send / call
            for (std::size_t k = 0; k < sky_bands.size(); ++k) { S n = s; n.sky = static_cast<std::int32_t>(k); out.push_back(n); }
            if (hand) {
                if (s.lokum != 7) { S n = s; n.hand = s.lokum; out.push_back(n); }  // light the taper at Lokum
                { S n = s; n.hand = 7; out.push_back(n); }                          // pinch / put back
                if (s.hand != 7) { S n = s; n.lokum = s.hand; out.push_back(n); }   // the taper gives to Lokum
            }
            for (std::size_t i = 0; i < lamps.size(); ++i) {
                const std::int32_t giver[2] = {s.lokum, hand ? s.hand : 7};
                for (std::int32_t gb : giver) {
                    if (gb == 7 || std::find(lamp_ok[i].begin(), lamp_ok[i].end(), gb) == lamp_ok[i].end()) continue;
                    S n = s;
                    n.lamp[i] = gb;
                    out.push_back(n);
                }
                if (lamp_snuff[i] != 0) { S n = s; n.lamp[i] = 7; out.push_back(n); }
                if (hand && s.lamp[i] != 7) { S n = s; n.hand = s.lamp[i]; out.push_back(n); }  // the lamp gives to the taper
            }
        };
        S start;
        start.lokum = c_.start.lokum_flame.from == KindleFrom::Out ? 7 : hour_band(hp_, c_.time.start);
        start.sky = 0;
        for (std::size_t k = 0; k < sky_bands.size(); ++k) {
            if (sky_bands[k] == hour_band(hp_, c_.time.start)) start.sky = static_cast<std::int32_t>(k);
        }
        for (std::size_t i = 0; i < lamps.size(); ++i) {
            const FlameSpec& f = c_.props[static_cast<std::size_t>(lamps[i])].flame;
            start.lamp[i] = f.init.from == KindleFrom::Hour ? hour_band(hp_, f.init.hour) : 7;
        }
        // Forward reachability, then backward from the goal states over the reachable graph.
        std::vector<std::uint8_t> seen(static_cast<std::size_t>(total), 0);
        std::vector<std::int64_t> queue;
        queue.push_back(encode(start));
        seen[static_cast<std::size_t>(queue[0])] = 1;
        std::vector<std::vector<std::int64_t>> preds(static_cast<std::size_t>(total));
        std::vector<S> next;
        for (std::size_t qi = 0; qi < queue.size(); ++qi) {
            successors(decode(queue[qi]), next);
            for (const S& n : next) {
                const std::int64_t k = encode(n);
                preds[static_cast<std::size_t>(k)].push_back(queue[qi]);
                if (seen[static_cast<std::size_t>(k)] != 0) continue;
                seen[static_cast<std::size_t>(k)] = 1;
                queue.push_back(k);
            }
        }
        std::vector<std::uint8_t> to_goal(static_cast<std::size_t>(total), 0);
        std::vector<std::int64_t> back;
        for (std::int64_t k : queue) {
            if (goal(decode(k))) {
                to_goal[static_cast<std::size_t>(k)] = 1;
                back.push_back(k);
            }
        }
        if (back.empty()) {
            e("V14", cat({prog_conds_[g].where, ": no reachable configuration of flames, Lokum and the sky meets every hour it needs"}));
            continue;
        }
        for (std::size_t bi = 0; bi < back.size(); ++bi) {
            for (std::int64_t p : preds[static_cast<std::size_t>(back[bi])]) {
                if (to_goal[static_cast<std::size_t>(p)] != 0) continue;
                to_goal[static_cast<std::size_t>(p)] = 1;
                back.push_back(p);
            }
        }
        for (std::int64_t k : queue) {
            if (to_goal[static_cast<std::size_t>(k)] != 0) continue;
            const S s = decode(k);
            e("V14", cat({prog_conds_[g].where, ": from a reachable state (Lokum ", s.lokum == 7 ? std::string("out") : hp_.bands[s.lokum].id,
                          ", sky ", hp_.bands[sky_bands[static_cast<std::size_t>(s.sky)]].id,
                          ") no sequence of kindle / meet / put out / send / turn reaches its witness (K4)"}));
            break;
        }
    }
}

// ====================================================================== run

ValidationReport Validator::run() {
    for (Index z : c_.rooms) rooms_.push_back(HourRoom{c_.zones[static_cast<std::size_t>(z)].lo, c_.zones[static_cast<std::size_t>(z)].hi});
    classify_latches();
    find_progress();
    build_hours();
    build_deliveries();
    check_structure();
    check_v1();
    check_v2();
    check_v3_v5();
    check_v4();
    check_v6_v7_v9_v15();
    check_v8();
    check_v10();
    check_v11();
    check_v12();
    check_v13();
    check_v14();
    check_v16();
    check_v17();
    check_v18();
    check_places_change();
    return r_;
}

}  // namespace

// ====================================================================== public functions

bool expr_is_time_only(const Chapter& chapter, ExprId e) {
    if (e < 0 || static_cast<std::size_t>(e) >= chapter.exprs.size()) return false;
    const Program& p = chapter.exprs[static_cast<std::size_t>(e)];
    if (p.reads_world) return false;
    for (VarId v : p.reads) {
        const VarSpec& s = chapter.vars[static_cast<std::size_t>(v)];
        if (s.kind != VarKind::Computed || s.hold != 0 || s.expr == e) return false;
        if (!expr_is_time_only(chapter, s.expr)) return false;
    }
    return true;
}

GateClass gate_class(const Chapter& chapter, Index segment) {
    if (segment < 0 || static_cast<std::size_t>(segment) >= chapter.segments.size()) return GateClass::Open;
    const ExprId x = chapter.segments[static_cast<std::size_t>(segment)].open_if;
    if (x == no_expr) return GateClass::Open;
    if (expr_is_time_only(chapter, x)) return GateClass::Time;
    const Program& p = chapter.exprs[static_cast<std::size_t>(x)];
    if (p.reads_world) return GateClass::Reclosable;
    // Latch: every variable read (through computed) is a plain variable no action lowers.
    std::vector<VarId> stack(p.reads.begin(), p.reads.end());
    std::vector<std::uint8_t> seen(chapter.vars.size(), 0);
    while (!stack.empty()) {
        const VarId v = stack.back();
        stack.pop_back();
        if (seen[static_cast<std::size_t>(v)] != 0) continue;
        seen[static_cast<std::size_t>(v)] = 1;
        const VarSpec& s = chapter.vars[static_cast<std::size_t>(v)];
        if (s.kind == VarKind::Computed) {
            if (s.expr >= 0) {
                const Program& q = chapter.exprs[static_cast<std::size_t>(s.expr)];
                if (q.reads_world) return GateClass::Reclosable;
                stack.insert(stack.end(), q.reads.begin(), q.reads.end());
            }
            continue;
        }
        if (s.kind != VarKind::Plain) return GateClass::Reclosable;
        for (const Action& a : chapter.actions) {
            if (a.var != v) continue;
            const Program* pv = (a.value >= 0 && static_cast<std::size_t>(a.value) < chapter.exprs.size()) ? &chapter.exprs[static_cast<std::size_t>(a.value)] : nullptr;
            const bool is_const = pv != nullptr && pv->ops.size() == 1 && pv->ops[0].code == OpCode::Const;
            if (a.kind == ActionKind::Reset || a.kind == ActionKind::TweenVar) return GateClass::Reclosable;
            if (a.kind == ActionKind::Set && (!is_const || pv->ops[0].k < s.initial)) return GateClass::Reclosable;
            if (a.kind == ActionKind::Add && (!is_const || pv->ops[0].k < 0.0f || a.f1 > 0.0f)) return GateClass::Reclosable;
        }
    }
    return GateClass::Latch;
}

std::vector<bool> reachable_nodes(const Chapter& chapter, Index start_segment, Who who, const std::vector<bool>* segment_open) {
    std::vector<bool> reach(chapter.nodes.size(), false);
    if (start_segment < 0 || static_cast<std::size_t>(start_segment) >= chapter.segments.size()) return reach;
    const RailSegment& s0 = chapter.segments[static_cast<std::size_t>(start_segment)];
    std::vector<Index> stack;
    for (Index n : {s0.a, s0.b}) {
        if (n >= 0 && !reach[static_cast<std::size_t>(n)]) {
            reach[static_cast<std::size_t>(n)] = true;
            stack.push_back(n);
        }
    }
    auto visit = [&](Index n) {
        if (n >= 0 && !reach[static_cast<std::size_t>(n)]) {
            reach[static_cast<std::size_t>(n)] = true;
            stack.push_back(n);
        }
    };
    while (!stack.empty()) {
        const Index n = stack.back();
        stack.pop_back();
        for (Index si : chapter.nodes[static_cast<std::size_t>(n)].segments) {
            const RailSegment& s = chapter.segments[static_cast<std::size_t>(si)];
            if (!allows(s.who, who) && !(who == Who::Both && s.who != Who::Nobody)) continue;
            if (segment_open != nullptr && static_cast<std::size_t>(si) < segment_open->size() && !(*segment_open)[static_cast<std::size_t>(si)]) continue;
            if (s.kind == SegKind::Ride) continue;  // only rides move along ride segments
            visit(s.a == n ? s.b : s.a);
        }
        for (const Portal& p : chapter.portals) {
            if (p.node == n && p.to >= 0) visit(chapter.portals[static_cast<std::size_t>(p.to)].node);
        }
        for (const Ride& r : chapter.rides) {
            if (r.path.empty()) continue;
            const Index a = chapter.segments[static_cast<std::size_t>(r.path.front())].a;
            const Index b = chapter.segments[static_cast<std::size_t>(r.path.back())].b;
            if (a == n) visit(b);
            if (b == n) visit(a);
        }
    }
    return reach;
}

StandSet rail_stand_set(const Chapter& chapter, float spacing) {
    StandSet out;
    if (!(spacing > 0.01f)) spacing = 0.25f;
    const std::size_t n = chapter.nodes.size();
    UnionFind open(n), kept(n);
    for (std::size_t i = 0; i < chapter.segments.size(); ++i) {
        const RailSegment& s = chapter.segments[i];
        if (s.a < 0 || s.b < 0 || !allows(s.who, Who::Player) || s.kind == SegKind::Ride) continue;
        open.join(s.a, s.b);
        if (gate_class(chapter, static_cast<Index>(i)) != GateClass::Reclosable) kept.join(s.a, s.b);
    }
    for (const Portal& p : chapter.portals) {
        if (p.node < 0 || p.to < 0) continue;
        const Index q = chapter.portals[static_cast<std::size_t>(p.to)].node;
        if (q < 0) continue;
        open.join(p.node, q);
        kept.join(p.node, q);
    }
    for (const Ride& r : chapter.rides) {
        if (r.path.empty() || !allows(r.who, Who::Player)) continue;
        const Index a = chapter.segments[static_cast<std::size_t>(r.path.front())].a;
        const Index b = chapter.segments[static_cast<std::size_t>(r.path.back())].b;
        if (a >= 0 && b >= 0) {
            open.join(a, b);
            kept.join(a, b);
        }
    }
    Index start_node = no_index;
    if (chapter.start.at.kind == AnchorKind::Rail && chapter.start.at.rail.segment >= 0) {
        start_node = chapter.segments[static_cast<std::size_t>(chapter.start.at.rail.segment)].a;
    }
    if (start_node < 0) return out;
    out.start_region_open = open.find(start_node);
    out.start_region_kept = kept.find(start_node);
    for (std::size_t i = 0; i < chapter.segments.size(); ++i) {
        const RailSegment& s = chapter.segments[i];
        if (s.a < 0 || s.b < 0 || !allows(s.who, Who::Player) || s.kind == SegKind::Ride || s.kind == SegKind::Hidden) continue;
        const std::int32_t ro = open.find(s.a);
        if (ro != out.start_region_open) continue;  // not reachable even with every gate open
        const bool reclosable = gate_class(chapter, static_cast<Index>(i)) == GateClass::Reclosable;
        const float len = s.path.length();
        const std::int32_t steps = static_cast<std::int32_t>(std::floor(len / spacing));
        for (std::int32_t k = 0; k <= steps + 1; ++k) {
            const float sv = k <= steps ? static_cast<float>(k) * spacing : len;
            if (k == steps + 1 && len - static_cast<float>(steps) * spacing < 1e-3f) break;
            StandPoint p;
            p.pos = s.path.point_at(sv);
            p.segment = static_cast<Index>(i);
            p.s = sv;
            p.region_open = ro;
            p.region_kept = reclosable ? -1 : kept.find(s.a);
            out.points.push_back(p);
        }
    }
    return out;
}

ValidationReport validate_chapter(const Chapter& chapter, const Catalog& catalog) {
    const StandSet stand = rail_stand_set(chapter);
    return validate_chapter(chapter, catalog, stand);
}

ValidationReport validate_chapter(const Chapter& chapter, const Catalog& catalog, const StandSet& stand) {
    Validator v(chapter, catalog, stand);
    return v.run();
}

ValidationReport validate_catalog(const Catalog& catalog) {
    ValidationReport r;
    const GameInfo& g = catalog.game();
    const HourParams& hp = g.hour_light;
    std::string problem;
    if (!hour_bands_tile_circle(hp, problem)) r.errors.push_back(cat({"game.json: hour_light.bands do not tile the 24 h circle: ", problem}));
    for (const LensInfo& l : g.lenses) {
        const std::int32_t band = hour_band(hp, l.hour);
        const Color bc = linear_to_srgb(hour_band_color(hp, band));
        if (std::fabs(bc.r - l.color.r) > 0.01f || std::fabs(bc.g - l.color.g) > 0.01f || std::fabs(bc.b - l.color.b) > 0.01f) {
            r.errors.push_back(cat({"game.json: lens \"", l.id, "\" (", fmt_f(l.hour), " h) is not the colour of its band \"", hp.bands[band].id, "\""}));
        }
        if (!l.note.empty() && catalog.sound(l.note) == nullptr) {
            r.warnings.push_back(cat({"game.json: lens \"", l.id, "\" note \"", l.note, "\" is not in audio.json"}));
        }
    }
    for (std::int32_t b = 0; b < hour_band_count; ++b) {
        const std::string& v = hp.bands[b].voice;
        if (!v.empty() && catalog.sound(v) == nullptr) {
            r.warnings.push_back(cat({"game.json: the hour voice of band \"", hp.bands[b].id, "\" (\"", v, "\") is not in audio.json"}));
        }
    }
    const std::string* sounds[] = {&hp.sounds.knee, &hp.sounds.match, &hp.sounds.catch_wick, &hp.sounds.shimmer, &hp.sounds.settle,
                                   &hp.sounds.taper_catch, &hp.sounds.lamp_catch, &hp.sounds.refusal, &hp.sounds.snuff};
    for (const std::string* sp : sounds) {
        if (!sp->empty() && catalog.sound(*sp) == nullptr) r.warnings.push_back(cat({"game.json: hour_light sound \"", *sp, "\" is not in audio.json"}));
    }
    for (const ChapterEntry& c : g.chapters) {
        if (!c.lens.empty() && catalog.lens(c.lens) == nullptr) r.errors.push_back(cat({"game.json: chapter \"", c.id, "\" grants unknown lens \"", c.lens, "\""}));
    }
    return r;
}

}  // namespace st
