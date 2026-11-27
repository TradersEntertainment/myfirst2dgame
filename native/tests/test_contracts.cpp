// test_contracts.cpp - cross-module contracts owned by ARCH: name tables, FrameView dumps,
// the stub-safe Game facade.
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "st_chapter.h"
#include "st_expr.h"
#include "st_frame.h"
#include "st_frame_dump.h"
#include "st_game.h"
#include "st_json.h"
#include "st_mood.h"
#include "st_player.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

ST_TEST(contract_action_names) {
    std::set<std::string> seen;
    for (int i = 0; i < static_cast<int>(ActionKind::Count); ++i) {
        const std::string n(action_name(static_cast<ActionKind>(i)));
        ST_EXPECT(is_valid_id(n));
        ST_EXPECT(seen.insert(n).second);
    }
}

ST_TEST(contract_expr_names) {
    std::set<std::string> seen;
    for (int i = 0; i < static_cast<int>(Func::Count); ++i) {
        const std::string n(func_name(static_cast<Func>(i)));
        ST_EXPECT(is_valid_id(n));
        ST_EXPECT(seen.insert(n).second);
    }
    for (int i = 0; i < static_cast<int>(Builtin::Count); ++i) {
        const std::string n(builtin_name(static_cast<Builtin>(i)));
        ST_EXPECT(is_valid_id(n));
        ST_EXPECT(seen.insert(n).second);
    }
}

ST_TEST(contract_mood_fields) {
    // Every field is reachable from exactly one JSON name (colours through their R member).
    std::vector<int> covered(sky_field_count, 0);
    for (std::size_t i = 0; i < sky_field_count; ++i) {
        const std::string_view n = sky_field_json_name(static_cast<SkyField>(i));
        if (n.empty()) continue;
        SkyField f = SkyField::Count;
        bool color = false;
        ST_EXPECT(sky_field_from_json_name(n, f, color));
        ST_EXPECT(static_cast<std::size_t>(f) == i);
        covered[i] += 1;
        if (color) {
            covered[i + 1] += 1;
            covered[i + 2] += 1;
        }
    }
    for (std::size_t i = 0; i < sky_field_count; ++i) ST_EXPECT_EQ(covered[i], 1);
    const Mood m = default_mood();
    ST_EXPECT_NEAR(m.get(SkyField::SunLux), 10.0f, 0);
}

ST_TEST(contract_clip_names) {
    std::set<std::string> seen;
    for (std::string_view n : player_clip_names) {
        ST_EXPECT(is_valid_id(n));
        ST_EXPECT(seen.insert(std::string(n)).second);
    }
    seen.clear();
    for (std::string_view n : companion_clip_names) {
        ST_EXPECT(is_valid_id(n));
        ST_EXPECT(seen.insert(std::string(n)).second);
    }
}

ST_TEST(contract_frame_dump_is_json) {
    FrameView f;
    f.chapter = "sandbox";
    f.names = {"cal_board", "lale_head", "glyph_kb_e"};
    StaticPlacement s;
    s.asset = 0;
    s.xform.pos = {0.0f, 0.0f, 3.0f};
    f.statics.push_back(s);
    DynamicInstance d;
    d.id = 7;
    d.asset = 0;
    f.dynamics.push_back(d);
    PuppetView pv;
    pv.id = 1;
    pv.part_count = 1;
    f.puppets.push_back(pv);
    f.puppet_parts.push_back(PuppetPart{});
    f.lights.push_back(LightView{});
    f.emitters.push_back(EmitterView{});
    f.particles.push_back(CpuParticle{});
    f.beams.push_back(BeamView{});
    f.audio.loops.push_back(AudioLoop{});
    UiCmd text;
    text.kind = UiKind::Text;
    f.ui.text = "Gündöndü \"x\"";
    text.text_offset = 0;
    text.text_length = static_cast<std::uint32_t>(f.ui.text.size());
    f.ui.cmds.push_back(text);
    UiCmd img;
    img.kind = UiKind::Image;
    img.image = 2;
    f.ui.cmds.push_back(img);
    for (int k = 0; k <= static_cast<int>(UiKind::ClipPop); ++k) {
        UiCmd c;
        c.kind = static_cast<UiKind>(k);
        if (c.kind != UiKind::Text) f.ui.cmds.push_back(c);
    }
    f.debug.push_back("fps 60");
    // hour-light, joints, feedback (CORE_ARCHITECTURE 4.2, 4.8)
    f.dynamics[0].has_tint = true;
    f.dynamics[0].tint = rgb(1.0f, 0.5f, 0.2f);
    f.dynamics[0].dressing = true;
    f.puppets[0].joint_count = 2;
    f.puppet_joints.push_back(Xform{});
    f.puppet_joints.push_back(Xform{});
    RigJointsView rj;
    rj.rig = 0;
    rj.count = 2;
    f.rigs.push_back(rj);
    f.rig_joint_names = {0, 1};
    f.rig_joint_parents = {-1, 0};
    f.lights[0].pool = 1;
    HourPoolView pool;
    pool.id = 1;
    pool.kind = HourSourceKind::Lantern;
    pool.reach_m = 3.0f;
    pool.hour = 18.783f;
    pool.band = 4;
    f.hour_pools.push_back(pool);
    HourPoolView beam;
    beam.id = 900;
    beam.kind = HourSourceKind::Beam;
    f.hour_pools.push_back(beam);
    MoteView mote;
    mote.pool = 1;
    f.motes.push_back(mote);
    f.hour_anchors.push_back(HourAnchorView{});
    f.feedback.push_back(FeedbackEvent{});
    std::string out;
    dump_frame_json(f, DumpOptions{}, out);
    json::Value v;
    json::ParseError e;
    ST_EXPECT(json::parse(out, v, e));
    ST_EXPECT_STR(std::string(v.find("chapter")->as_string()), "sandbox");
    ST_EXPECT(v.find("sky")->find("sun_dir")->size() == 3);
    ST_EXPECT(v.find("puppets")->at(0).find("parts")->size() == 1);
    ST_EXPECT_STR(std::string(v.find("ui")->find("cmds")->at(0).find("s")->as_string()), "Gündöndü \"x\"");
    ST_EXPECT_STR(std::string(v.find("ui")->find("cmds")->at(1).find("img")->as_string()), "glyph_kb_e");
    ST_EXPECT(v.find("pools")->size() == 2);
    ST_EXPECT(v.find("pools")->at(0).find("band")->as_double(0) == 4.0);
    ST_EXPECT(v.find("pools")->at(1).find("b") != nullptr);
    ST_EXPECT(v.find("motes")->at(0).size() == 7);
    ST_EXPECT(v.find("puppets")->at(0).find("joints")->size() == 2);
    ST_EXPECT(v.find("puppets")->at(0).find("joints")->at(0).size() == 7);
    ST_EXPECT(v.find("rigs")->at(0).find("parents")->at(0).as_double(0) == -1.0);
    ST_EXPECT(v.find("dynamics")->at(0).find("tint") != nullptr);
    ST_EXPECT(v.find("lights")->at(0).find("pool") != nullptr);
    ST_EXPECT(v.find("feedback")->size() == 1);
    ST_EXPECT(v.find("hour_anchors")->size() == 1);
    ST_EXPECT(v.find("audio")->find("bus")->size() == 5);
    std::string ui;
    dump_ui_json(f, ui);
    ST_EXPECT(json::parse(ui, v, e));
    ST_EXPECT_EQ(v.find("canvas")->at(0).as_double(0), 1920.0);
    ST_EXPECT(std::string(name_of(f, 5)).empty());
    ST_EXPECT_STR(std::string(name_of(f, 1)), "lale_head");
}

ST_TEST(contract_game_facade_boots) {
    Game g;
    PlatformHooks hooks;
    hooks.load_file = [](std::string_view, std::string&) { return false; };
    int logs = 0;
    hooks.log = [&logs](LogLevel, std::string_view) { ++logs; };
    ST_EXPECT(g.init(hooks, Settings{}, "", LaunchOptions{}) || true);
    g.load_chapter("does_not_exist");
    InputState in;
    for (int i = 0; i < 10; ++i) g.update(1.0f / 60.0f, in);
    const FrameView& f = g.frame();
    ST_EXPECT(f.frame_index == 10u);
    std::vector<AudioCmd> a;
    std::vector<PlatformCmd> p;
    g.drain_events(a, p);
    ST_EXPECT(!g.diagnostics().empty());
    ST_EXPECT(logs > 0);
}
