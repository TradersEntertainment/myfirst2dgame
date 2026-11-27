// test_chapter.cpp - the chapter loader (M1): the sample chapters load, every section and
// hour-light feature lands in the right structure, references resolve, and malformed data is
// reported with file:line:col and a JSON path instead of crashing.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_catalog.h"
#include "st_chapter.h"
#include "st_rng.h"
#include "st_test.h"

using namespace st;

ST_TEST(chapter_samples_load) {
    for (const char* id : {"sandbox", "sandbox_hour", "calibration"}) {
        Chapter c;
        LoadResult r;
        const bool ok = m1::load_sample(id, c, &r);
        if (!ok) ::st_test::fail(__FILE__, __LINE__, std::string(id) + " failed to load:\n" + m1::joined(r.errors));
        ST_EXPECT_EQ(c.meta.id, std::string(id));
    }
}

namespace {

const Prop* prop(const Chapter& c, const char* id) {
    const EntityRef e = find_entity(c, id);
    return e.kind == EntityKind::Prop ? &c.props[static_cast<std::size_t>(e.index)] : nullptr;
}

std::size_t count_actions(const Chapter& c, ActionKind k) {
    std::size_t n = 0;
    for (const Action& a : c.actions) n += a.kind == k ? 1u : 0u;
    return n;
}

}  // namespace

ST_TEST(chapter_sandbox_flames_and_flame_variables) {
    Chapter c;
    if (!m1::load_sample("sandbox", c)) {
        ::st_test::fail(__FILE__, __LINE__, "sandbox does not load");
        return;
    }
    // Chapter::flames: lokum first, then flame props in file order, then flame items (R1.1).
    ST_EXPECT(c.flames.size() == 5u);
    ST_EXPECT(c.flames[0].owner == FlameOwner::Lokum);
    ST_EXPECT(c.flames[1].owner == FlameOwner::Prop && c.props[static_cast<std::size_t>(c.flames[1].index)].id == "brazier");
    ST_EXPECT(c.flames[2].owner == FlameOwner::Prop && c.props[static_cast<std::size_t>(c.flames[2].index)].id == "dawn_lamp");
    ST_EXPECT(c.flames[3].owner == FlameOwner::Prop && c.props[static_cast<std::size_t>(c.flames[3].index)].id == "old_lantern");
    ST_EXPECT(c.flames[4].owner == FlameOwner::Item && c.items[static_cast<std::size_t>(c.flames[4].index)].id == "taper");
    ST_EXPECT_EQ(flame_pool_id(c.flames[0]), 1u);
    ST_EXPECT_EQ(flame_pool_id(c.flames[4]), 2u);
    ST_EXPECT_EQ(find_flame(c, find_entity(c, "dawn_lamp")), 2);
    // Automatic variables (DATA_FORMATS R.1).
    const VarId lf = find_var(c, "lokum.flame");
    ST_EXPECT(lf != no_var && c.vars[static_cast<std::size_t>(lf)].kind == VarKind::FlameLit);
    ST_EXPECT_EQ(c.vars[static_cast<std::size_t>(lf)].initial, 1.0f);  // start.lokum_flame {"from": "sky"}
    ST_EXPECT(c.start.lokum_flame.from == KindleFrom::Sky);
    ST_EXPECT(find_var(c, "lokum.flame_hour") != no_var && find_var(c, "lokum.settled") != no_var);
    ST_EXPECT(c.vars[static_cast<std::size_t>(find_var(c, "lale.matches"))].kind == VarKind::Plain);
    ST_EXPECT(c.vars[static_cast<std::size_t>(find_var(c, "taper.lit"))].kind == VarKind::FlameLit);
    ST_EXPECT(c.vars[static_cast<std::size_t>(find_var(c, "taper.hour"))].kind == VarKind::Output);
    ST_EXPECT_EQ(c.vars[static_cast<std::size_t>(find_var(c, "old_lantern.lit"))].initial, 1.0f);
    ST_EXPECT_NEAR(c.vars[static_cast<std::size_t>(find_var(c, "old_lantern.hour"))].initial, 18.783f, 1e-4f);
    ST_EXPECT(find_var(c, "balloon_ride.progress") != no_var && find_var(c, "relay.disc") != no_var);
    ST_EXPECT(find_var(c, "train.pa.angle") != no_var && find_var(c, "sweep.buoy") != no_var && find_var(c, "code.done") != no_var);
    // Flame blocks (CORE_DELTA 1.3).
    const Prop* lantern = prop(c, "old_lantern");
    ST_EXPECT(lantern != nullptr && lantern->flame.fixed && lantern->flame.init.from == KindleFrom::Hour);
    ST_EXPECT(lantern != nullptr && lantern->flame.snuff_if != no_expr && lantern->flame.light_by_items.empty() &&
              !lantern->flame.light_by_lokum);
    const Prop* lamp = prop(c, "dawn_lamp");
    ST_EXPECT(lamp != nullptr && lamp->flame.catch_if != no_expr);
    if (lamp != nullptr && lamp->flame.catch_if != no_expr) ST_EXPECT(c.exprs[static_cast<std::size_t>(lamp->flame.catch_if)].reads_kindle_hour);
    ST_EXPECT(lamp != nullptr && lamp->flame.on_lit != no_list && lamp->flame.on_refused != no_list && lamp->flame.on_snuffed != no_list);
    ST_EXPECT(lamp != nullptr && lamp->flame.reach == 2.0f && lamp->flame.light_by_items.size() == 1u && !lamp->flame.light_by_lokum);
    const Prop* brazier = prop(c, "brazier");
    ST_EXPECT(brazier != nullptr && brazier->flame.light_by_lokum && brazier->flame.cd == 14.0f);
    const ItemSpec& taper = c.items[static_cast<std::size_t>(find_entity(c, "taper").index)];
    ST_EXPECT(taper.flame.present && taper.flame.reach == 0.8f && taper.consume == ItemConsume::ReturnHome && taper.home_on_swap);
}

ST_TEST(chapter_sandbox_places_rooms_bindings) {
    Chapter c;
    if (!m1::load_sample("sandbox", c)) return;
    // Places: of_place props (file order), lights, actors, emitters, sound emitters.
    std::vector<std::string> names;
    for (const PlaceRef& p : c.places) {
        if (p.kind == PlaceKind::Prop) names.push_back(c.props[static_cast<std::size_t>(p.index)].id);
        if (p.kind == PlaceKind::Actor) names.push_back(c.actors[static_cast<std::size_t>(p.index)].id);
        if (p.kind == PlaceKind::Emitter) names.push_back(c.emitters[static_cast<std::size_t>(p.index)].id);
        ST_EXPECT(p.anchor_resolved);
    }
    const std::vector<std::string> expected = {"incense", "flower_box", "garden_clock_hand", "old_sign", "buoy",
                                               "room_clock_hand", "cat", "incense_smoke"};
    ST_EXPECT(names == expected);
    const std::int32_t cat_place = find_place(c, PlaceKind::Actor, find_entity(c, "cat").index);
    ST_EXPECT(cat_place >= 0);
    if (cat_place >= 0) ST_EXPECT(approx_eq(c.places[static_cast<std::size_t>(cat_place)].anchor, Vec3{6.5f, 1.2f, 1.2f}, 1e-5f));
    const std::int32_t sign = find_place(c, PlaceKind::Prop, find_entity(c, "old_sign").index);
    if (sign >= 0) ST_EXPECT(approx_eq(c.places[static_cast<std::size_t>(sign)].anchor, Vec3{26.6f, 1.6f, 1.3f}, 1e-5f));  // default: base
    // Rooms (R4.1).
    ST_EXPECT(c.rooms.size() == 1u && c.zones[static_cast<std::size_t>(c.rooms[0])].id == "room_zone");
    // by "here" bindings (R6.6): default output smoothing, and the clock hand that jumps with a blink.
    const Prop* flowers = prop(c, "flower_box");
    ST_EXPECT(flowers != nullptr && flowers->binds.size() == 1u && flowers->binds[0].input == BindInput::Here);
    if (flowers != nullptr) ST_EXPECT_NEAR(flowers->binds[0].smooth, m1::catalog().game().hour_light.here_smooth_s, 1e-6f);
    const Prop* hand = prop(c, "garden_clock_hand");
    ST_EXPECT(hand != nullptr && hand->binds[0].smooth == 0.0f && hand->binds[0].blink == 0.15f && hand->binds[0].cycle == 12.0f);
    ST_EXPECT(hand != nullptr && hand->binds[0].param == static_cast<std::int32_t>(PropParam::Roll));
    // A clock hand's keys span exactly one cycle: the curve itself is not cyclic (input wrapped).
    if (hand != nullptr) ST_EXPECT(!hand->binds[0].curve.empty() && hand->binds[0].curve.period() == 0.0f);
    ST_EXPECT(c.actors[static_cast<std::size_t>(find_entity(c, "cat").index)].clock == ScheduleClock::Here);
    // Integrators per forward sky hour with while (R6.7).
    const VarSpec& ember = c.vars[static_cast<std::size_t>(find_var(c, "ember"))];
    ST_EXPECT(ember.kind == VarKind::Integrator && ember.per == IntegratorPer::SkyForward && ember.while_expr != no_expr);
    if (ember.while_expr != no_expr) ST_EXPECT(c.exprs[static_cast<std::size_t>(ember.while_expr)].reads_local_hour);
    ST_EXPECT(ember.lo == 0.0f && ember.hi == 1.0f);
    // Rail: follow false (X3 hall), computed order, gates.
    ST_EXPECT(!c.segments[static_cast<std::size_t>(find_entity(c, "s_stairs").index)].follow);
    ST_EXPECT(c.computed_order.size() == 2u);
    ST_EXPECT(c.segments[static_cast<std::size_t>(find_entity(c, "s_gate").index)].open_if != no_expr);
}

ST_TEST(chapter_sandbox_puzzles_hints_actions_notebook) {
    Chapter c;
    if (!m1::load_sample("sandbox", c)) return;
    const PuzzleSpec& sweep = c.puzzles[static_cast<std::size_t>(find_entity(c, "sweep").index)];
    ST_EXPECT(sweep.kind == PuzzleKind::Beam && sweep.beam.plane == BeamPlane::Ground && sweep.beam.plane_y == 4.0f);
    ST_EXPECT(sweep.beam.hour.present && sweep.beam.hour.from_prop == find_entity(c, "dawn_lamp").index && sweep.beam.color_band);
    ST_EXPECT(sweep.beam.source.dir_var == find_var(c, "sweep_step") && sweep.beam.source.step_deg == 15.0f);
    const PuzzleSpec& relay = c.puzzles[static_cast<std::size_t>(find_entity(c, "relay").index)];
    ST_EXPECT(relay.beam.source.from_sun && relay.beam.mirrors.size() == 2u && relay.beam.blockers.size() == 1u);
    const PuzzleSpec& train = c.puzzles[static_cast<std::size_t>(find_entity(c, "train").index)];
    ST_EXPECT(train.gears.pegs.size() == 4u && train.gears.drive == 0 && train.gears.output == 3 && train.gears.gear_teeth.size() == 2u);
    // Hints with spot / lens / hour (CORE_DELTA 1.10).
    bool spot = false, lens = false, hour = false;
    for (const HintSpec& h : c.hints) {
        spot = spot || h.spot != no_index;
        lens = lens || h.lens != no_str;
        hour = hour || h.hour >= 0.0f;
    }
    ST_EXPECT(spot && lens && hour);
    // The new actions.
    for (ActionKind k : {ActionKind::Kindle, ActionKind::Snuff, ActionKind::FlameReach, ActionKind::TimeUnlock, ActionKind::Reset,
                         ActionKind::Notebook, ActionKind::Parallel, ActionKind::Bubble}) {
        ST_EXPECT(count_actions(c, k) >= 1u);
    }
    for (const Action& a : c.actions) {
        if (a.kind == ActionKind::Kindle) ST_EXPECT(a.mode == static_cast<std::uint8_t>(KindleFrom::Sky) && a.target.kind == EntityKind::Prop);
        if (a.kind == ActionKind::Add && a.var == find_var(c, "m1_step")) ST_EXPECT_EQ(a.f1, 8.0f);
        if (a.kind == ActionKind::Set && a.var == find_var(c, "corn_placed")) ST_EXPECT(a.value != no_expr);
        if (a.kind == ActionKind::TimeUnlock) ST_EXPECT(a.mode == static_cast<std::uint8_t>(TimeMode::Loop));
    }
    // The notebook (DIRECTION_V2 3).
    ST_EXPECT(c.notebook.pages.size() == 2u && c.notebook.open == 0);
    ST_EXPECT(c.notebook.pages[1].hand == NotebookHand::Lale && c.notebook.pages[1].close == NotebookClose::Auto);
    ST_EXPECT(c.hour_voices.size() == 1u && c.hour_voices[0].band == 2);
    // Triggers: cosmetic, parallel lists contiguous in child_lists.
    ST_EXPECT(c.triggers[static_cast<std::size_t>(find_entity(c, "flowers_open").index)].cosmetic);
    for (const Action& a : c.actions) {
        if (a.kind != ActionKind::Parallel) continue;
        ST_EXPECT_EQ(a.list_count, 3);
        for (std::int32_t i = 0; i < a.list_count; ++i) {
            const ListId l = c.child_lists[static_cast<std::size_t>(a.list_first + i)];
            ST_EXPECT(l >= 0 && c.lists[static_cast<std::size_t>(l)].count >= 1);
        }
    }
    // Lookup tables are sorted and complete.
    for (std::size_t i = 1; i < c.ids.size(); ++i) ST_EXPECT(c.ids[i - 1].first < c.ids[i].first);
    ST_EXPECT(find_entity(c, "lale") == lale_ref() && find_entity(c, "lokum") == lokum_ref());
    ST_EXPECT(is_state_name(c, find_entity(c, "gate"), "open") && !is_state_name(c, find_entity(c, "gate"), "ajar"));
    ST_EXPECT(is_state_name(c, find_entity(c, "rooster"), "perched"));
}

ST_TEST(chapter_sandbox_hour_garden_places) {
    Chapter c;
    if (!m1::load_sample("sandbox_hour", c)) return;
    ST_EXPECT(c.time.mode == TimeMode::Loop && c.start.lokum_flame.from == KindleFrom::Out);
    ST_EXPECT(c.places.size() >= 30u);  // four cottages x one kit
    std::size_t lamps = 0;
    for (const FlameRef& f : c.flames) lamps += f.owner == FlameOwner::Prop ? 1u : 0u;
    ST_EXPECT(lamps >= 5u);  // four bracket lamps and the foil
}

namespace {

// JSON written with single quotes (expressions contain ")\"" and would end a raw string).
std::string q(std::string s) {
    for (char& ch : s) {
        if (ch == '\'') ch = '"';
    }
    return s;
}

void expect_error(const std::string& extra, const char* needle, const char* file, int line) {
    Chapter c;
    const LoadResult r = m1::load_text(m1::chapter_with(extra), c);
    if (r.ok) {
        ::st_test::fail(file, line, std::string("expected a load error containing \"") + needle + "\"");
    } else if (!m1::has_message(r.errors, needle)) {
        ::st_test::fail(file, line, std::string("no error contains \"") + needle + "\":\n" + m1::joined(r.errors));
    }
}

}  // namespace

ST_TEST(chapter_base_fixture_loads) {
    Chapter c;
    const LoadResult r = m1::load_text(m1::chapter_with(""), c);
    if (!r.ok) ::st_test::fail(__FILE__, __LINE__, m1::joined(r.errors));
    // A chapter without "moon" gets a night path, not the sun's default (M2's request).
    ST_EXPECT(c.sky.moon.rise == 18.0f && c.sky.moon.set == 6.0f);
}

ST_TEST(chapter_errors_are_precise) {
    // Unknown keys (typos) with the JSON path and a position.
    expect_error(q("'props': [{'id': 'p', 'asset': 'tmp_box', 'at': [1, 0, 0], 'radious': 2}]"), "props[0]: unknown field \"radious\"", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'flame': {'reech': 2}}]"), "props[0].flame: unknown field \"reech\"", __FILE__, __LINE__);
    // Positions are file:line:col.
    {
        Chapter c;
        const LoadResult r = m1::load_text(m1::chapter_with(q("'vars': {'a': 'x'}")), c);
        ST_EXPECT(!r.ok && m1::has_message(r.errors, "t.json:"));
    }
    expect_error(q("'vars': {'s0': 1}"), "already used by rail.segments[0]", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'lokum', 'at': [1, 0, 0]}]"), "reserved", __FILE__, __LINE__);
    expect_error(q("'triggers': [{'id': 't1', 'when': 'nope > 1', 'do': []}]"), "unknown name 'nope'", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': {'seg': 's0', 'x': 40}}]"), "is not on segment", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': {'seg': 's9', 'x': 4}}]"), "unknown id \"s9\"", __FILE__, __LINE__);
    expect_error(q("'computed': {'a': 'b + 1', 'b': 'a * 2'}"), "cycle", __FILE__, __LINE__);
    expect_error(q("'computed': {'a': '1'}, 'triggers': [{'id': 't1', 'when': '1', 'do': [{'do': 'set', 'var': 'a', 'value': 2}]}]"),
                 "cannot be written", __FILE__, __LINE__);
    expect_error(q("'triggers': [{'id': 't1', 'when': '1', 'do': [{'do': 'fly'}]}]"), "unknown action \"fly\"", __FILE__, __LINE__);
    expect_error(q("'triggers': [{'id': 't1', 'when': '1', 'do': [{'do': 'wait'}]}]"), "missing required field \"time\"", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'binds': [{'param': 'rol', 'keys': [[0, 1]]}]}]"), "unknown parameter \"rol\"", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'binds': [{'param': 'roll', 'keys': [[2, 1], [1, 0]]}]}]"), "increase strictly", __FILE__, __LINE__);
    expect_error(q("'time': {'mode': 'arc', 'arc': [5, 8], 'start': 9}"), "inside the arc", __FILE__, __LINE__);
}

ST_TEST(chapter_r6_3_here_only_of_the_place_kindle_hour_only_in_catch_if) {
    // "here" only on things of the place (R6.3), kindle_hour only in catch_if.
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'binds': [{'param': 'y', 'by': 'here'}]}]"), "needs the owner authored \"of_place\"", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'binds': [{'param': 'y', 'by': 'here * 2'}]}]"), "\"here\"", __FILE__, __LINE__);
    expect_error(q("'triggers': [{'id': 't1', 'when': 'kindle_hour > 5', 'do': []}]"), "only legal inside a flame's catch_if", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0]}], 'triggers': [{'id': 't1', 'when': 'hour_at(p, 5, 6)', 'do': []}]"),
                 "not authored \"of_place\"", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0]}], 'triggers': [{'id': 't1', 'when': 'lit(p)', 'do': []}]"), "not a flame", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'hour_anchor': [1, 1, 1]}]"), "needs \"of_place\": true", __FILE__, __LINE__);
    expect_error(q("'actors': [{'id': 'a', 'rig': 'stick', 'at': [1, 0, 0], 'clock': 'here'}]"), "\"clock\": \"here\" needs", __FILE__, __LINE__);
    expect_error(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'flame': {'lit': true, 'fixed': false, 'light_by': ['candle']}}]"), "unknown id \"candle\"", __FILE__, __LINE__);
    expect_error(q("'items': [{'id': 'taper', 'asset': 'tmp_t', 'at': 'hidden', 'flame': {'lit': true}}]"), "starts out", __FILE__, __LINE__);
    expect_error(q("'start': {'at': 'n0', 'lokum_flame': {'from': {'lens': 'sunrise'}}}"), "unknown lens \"sunrise\"", __FILE__, __LINE__);
    // And the legal forms load.
    Chapter c;
    const LoadResult r = m1::load_text(
        m1::chapter_with(q("'props': [{'id': 'p', 'at': [1, 0, 0], 'of_place': true, 'binds': [{'param': 'y', 'by': 'here * 2'}]},"
               "                         {'id': 'lamp', 'at': [2, 0, 0], 'flame': {'point': [0, 2, 0], 'catch_if': 'between(kindle_hour, 19.5, 4)'}}],"
               "            'items': [{'id': 'taper', 'asset': 'tmp_t', 'at': 'hidden', 'flammable': true}],"
               "            'triggers': [{'id': 't1', 'when': 'hour_at(p, 5.75, 8.5) && lit(lamp) && kept(lokum) && band(flame_hour(taper)) == 2', 'do': []}],"
               "            'start': {'at': 'n0', 'lokum_flame': true, 'matches': false}")),
        c);
    if (!r.ok) {
        ::st_test::fail(__FILE__, __LINE__, m1::joined(r.errors));
        return;
    }
    ST_EXPECT(c.start.lokum_flame.from == KindleFrom::Sky);  // true = struck at the start hour
    ST_EXPECT_EQ(c.vars[static_cast<std::size_t>(find_var(c, "lale.matches"))].initial, 0.0f);
    ST_EXPECT(c.items.size() == 1u && c.items[0].flame.present);  // "flammable": true is read as "flame": {}
}

ST_TEST(chapter_fuzz_never_crashes) {
    // Random corruptions of the real sandbox: the loader reports and never crashes (ASan run).
    std::string text;
    if (!m1::read_file(m1::data_root() + "/chapters/sandbox.json", text)) return;
    Rng rng(12345u, 7u);
    const char junk[] = "{}[],:\"0-9.e+truefalsnul x_";
    std::int32_t failures = 0;
    for (int iter = 0; iter < 120; ++iter) {
        std::string t = text;
        const std::uint32_t edits = 1u + rng.next_u32() % 4u;
        for (std::uint32_t e = 0; e < edits; ++e) {
            const std::size_t at = static_cast<std::size_t>(rng.next_u32() % static_cast<std::uint32_t>(t.size()));
            switch (rng.next_u32() % 3u) {
                case 0: t.erase(at, 1u + rng.next_u32() % 8u); break;
                case 1: t.insert(at, 1, junk[rng.next_u32() % (sizeof junk - 1)]); break;
                default: t[at] = junk[rng.next_u32() % (sizeof junk - 1)]; break;
            }
        }
        Chapter fc;
        const LoadResult fr = load_chapter_json("fuzz.json", t, m1::catalog(), fc);
        if (!fr.ok) {
            ++failures;
            ST_EXPECT(!fr.errors.empty());
        }
    }
    ST_EXPECT(failures > 60);
}
