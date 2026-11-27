// test_rig.cpp - M2: rig and clip loading / validation. The stick puppet passes and covers the
// clip contract; malformed rigs and clips are rejected with file:line:col + JSON path messages;
// random corruption never crashes; load_puppet_data degrades instead of failing.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "st_anim.h"
#include "st_platform.h"
#include "st_player.h"
#include "st_rig.h"
#include "st_rng.h"
#include "st_str.h"
#include "st_test.h"

using namespace st;

namespace {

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

FileLoader disk_loader() {
    return [](std::string_view path, std::string& out) { return read_file(data_root() + "/" + std::string(path), out); };
}

bool has_error(const std::vector<std::string>& errors, std::string_view needle) {
    for (const std::string& e : errors) {
        if (contains(e, needle)) return true;
    }
    return false;
}

// A minimal valid rig; tests splice faults into it.
const char* small_rig =
    "{\"format\": 1, \"id\": \"t\",\n"
    " \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
    "            {\"name\": \"a\", \"parent\": \"root\", \"pos\": [0, 1, 0]},\n"
    "            {\"name\": \"b\", \"parent\": \"a\", \"pos\": [0, 0.5, 0]}],\n"
    " \"parts\": [{\"name\": \"p\", \"joint\": \"a\", \"asset\": \"tmp_box\"}]}\n";

Rig parse_small() {
    Rig r;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("t.json", small_rig, r, errors));
    ST_EXPECT(errors.empty());
    return r;
}

}  // namespace

ST_TEST(rig_stick_loads_and_covers_the_contract) {
    Rig rig;
    ClipSet clips;
    std::vector<std::string> errors;
    ST_EXPECT(load_puppet_data(disk_loader(), "stick", rig, clips, errors));
    for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, e);
    ST_EXPECT_STR(rig.id, "stick");
    ST_EXPECT_EQ(rig.joints.size(), static_cast<std::size_t>(17));
    ST_EXPECT_EQ(rig.springs.size(), static_cast<std::size_t>(2));
    ST_EXPECT(rig.look.head != no_index && rig.look.neck != no_index);
    ST_EXPECT(rig.breath.joint != no_index);
    ST_EXPECT(rig.lean.joint == rig.joint_index("spine"));
    ST_EXPECT(rig.upper == rig.joint_index("spine"));
    for (const char* s : {"hand_r", "hand_l", "back", "head_top", "lantern", "hip"}) {
        ST_EXPECT(rig.socket_index(s) != no_index);
    }
    std::size_t glass = 0;
    for (const RigPart& p : rig.parts) glass += p.set == "glass" ? 1u : 0u;
    ST_EXPECT_EQ(glass, static_cast<std::size_t>(7));  // one glass per hour band
    std::vector<std::string> missing;
    missing_clips(clips, player_clip_names, sizeof(player_clip_names) / sizeof(player_clip_names[0]), "", missing);
    missing_clips(clips, companion_clip_names, sizeof(companion_clip_names) / sizeof(companion_clip_names[0]), "cold",
                  missing);
    const std::string_view kindling[] = {"kneel_kindle_match", "kneel_kindle_lens", "blow_lantern", "pinch_taper",
                                         "reach_up_lamp",      "settle_bloom",      "rise_lower",   "flame_sneeze",
                                         "crane_flicker"};
    missing_clips(clips, kindling, sizeof(kindling) / sizeof(kindling[0]), "", missing);
    for (const std::string& m : missing) ::st_test::fail(__FILE__, __LINE__, "missing clip " + m);
    // Variant lookup: walk_cold replaces walk in the cold outfit, idle has no variant.
    ST_EXPECT_STR(clips.find("walk", "cold")->name, "walk_cold");
    ST_EXPECT_STR(clips.find("walk", "")->name, "walk");
    ST_EXPECT_STR(clips.find("idle", "cold")->name, "idle");
    ST_EXPECT(clips.find("moonwalk", "") == nullptr);
    std::vector<std::string> gaps;
    const std::string_view wanted[] = {"walk", "moonwalk"};
    missing_clips(clips, wanted, 2, "", gaps);
    ST_EXPECT_EQ(gaps.size(), static_cast<std::size_t>(1));
    // Clip data: events sorted, joint_track filled, quaternions unit and in one hemisphere.
    const Clip* walk = clips.find("walk", "");
    ST_EXPECT(walk->loop && walk->root_speed > 0.0f);
    ST_EXPECT_EQ(walk->events.size(), static_cast<std::size_t>(2));
    ST_EXPECT(walk->joint_track[static_cast<std::size_t>(rig.joint_index("hips"))] >= 0);  // hip bob (pos track)
    ST_EXPECT_NEAR(walk->duration(), 1.0f, 1e-6);
    const Clip* reach = clips.find("reach", "");
    ST_EXPECT(!reach->loop);
    ST_EXPECT_NEAR(reach->duration(), 17.0f / 30.0f, 1e-6);
    for (const Clip& c : clips.clips) {
        for (const ClipTrack& t : c.tracks) {
            for (std::size_t k = 0; k < t.rot.size(); ++k) {
                ST_EXPECT_NEAR(dot(t.rot[k], t.rot[k]), 1.0f, 1e-5);
                if (k > 0) ST_EXPECT(dot(t.rot[k], t.rot[k - 1]) >= 0.0f);
            }
        }
        for (std::size_t e = 1; e < c.events.size(); ++e) ST_EXPECT(c.events[e - 1].frame <= c.events[e].frame);
    }
    ST_EXPECT(rig.is_descendant(rig.joint_index("lantern_body"), rig.joint_index("spine")));
    ST_EXPECT(!rig.is_descendant(rig.joint_index("leg_l"), rig.joint_index("spine")));
}

ST_TEST(rig_malformed_rigs) {
    struct Case {
        const char* text;
        const char* expect;
    };
    const Case cases[] = {
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [", "t.json:1:"},  // not JSON
        {"[1, 2]", "rig must be an object"},
        {"{\"format\": 2, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}]}", "rig.format must be 1"},
        {"{\"format\": 1, \"id\": \"t\", \"jionts\": []}", "unknown field \"jionts\""},
        {"{\"format\": 1, \"id\": \"T\", \"joints\": [{\"name\": \"root\", \"parent\": null}]}", "rig.id must be an id"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": []}", "rig.joints must be an array of 1..256"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"a\", \"parent\": \"root\", \"pso\": [0, 1, 0]}]}",
         "t.json:2:41: joints[1]: unknown field \"pso\""},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"a\", \"parent\": \"b\"}, {\"name\": \"b\", \"parent\": \"root\"}]}",
         "joints[1].parent: \"b\" must name a joint listed before this one"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"x\", \"parent\": null}]}",
         "joints[1].parent: only the first joint may be a root"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"root\", \"parent\": \"root\"}]}",
         "joints[1]: duplicate joint name \"root\""},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null, \"rot\": [0, 0, 0, 0]}]}",
         "rot must be a finite non-zero quaternion"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"parts\": [{\"name\": \"p\", \"joint\": \"hand\", \"asset\": \"tmp_box\"}]}",
         "joint: unknown joint \"hand\""},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"parts\": [{\"name\": \"p\", \"joint\": \"root\", \"asset\": \"tmp_box\", \"set\": \"hat\"}]}",
         "parts[0]: \"set\" and \"variant\" go together"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"parts\": [{\"name\": \"p\", \"joint\": \"root\", \"asset\": \"tmp_a\", \"set\": \"hat\", \"variant\": \"x\"},\n"
         " {\"name\": \"q\", \"joint\": \"root\", \"asset\": \"tmp_b\", \"set\": \"hat\", \"variant\": \"x\"}]}",
         "parts[1]: set \"hat\" already has a variant \"x\""},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"parts\": [{\"name\": \"p\", \"joint\": \"root\", \"asset\": \"tmp_a\", \"scale\": [1, -1, 1]}]}",
         "scale must be finite and > 0"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"a\", \"parent\": \"root\"}, {\"name\": \"b\", \"parent\": \"root\"}],\n"
         " \"springs\": [{\"name\": \"s\", \"joints\": [\"a\", \"b\"]}]}",
         "springs[0].joints[1]: \"b\" must be the child of the previous chain joint"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"springs\": [{\"name\": \"s\", \"joints\": [\"root\"]}]}",
         "the root joint cannot be in a spring"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"a\", \"parent\": \"root\"}],\n"
         " \"springs\": [{\"name\": \"s\", \"joints\": [\"a\"], \"stiffness\": -5}]}",
         "stiffness must be a number in 0.1..10000"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},\n"
         " {\"name\": \"a\", \"parent\": \"root\"}, {\"name\": \"b\", \"parent\": \"root\"}],\n"
         " \"look\": {\"head\": \"a\", \"neck\": \"b\"}}",
         "look.head must be the neck joint or one of its descendants"},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}],\n"
         " \"outfit\": {\"hat\": \"straw\"}}",
         "outfit.hat: no part has set \"hat\" and variant \"straw\""},
        {"{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}], \"upper\": \"spine\"}",
         "upper: unknown joint \"spine\""},
    };
    for (const Case& c : cases) {
        Rig r;
        std::vector<std::string> errors;
        const bool ok = parse_rig_json("t.json", c.text, r, errors);
        ST_EXPECT(!ok);
        if (!has_error(errors, c.expect)) {
            ::st_test::fail(__FILE__, __LINE__, std::string("expected an error containing: ") + c.expect);
            for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, "  got: " + e);
        }
    }
    // A rig with no parts at all is valid (skinned meshes drive joints, not parts).
    Rig bare;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("t.json", "{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null}]}",
                             bare, errors));
    ST_EXPECT(bare.parts.empty());
    ST_EXPECT_STR(bare.clips, "t");  // the clip set defaults to the rig id
}

ST_TEST(rig_malformed_clips) {
    const Rig rig = parse_small();
    struct Case {
        const char* text;
        const char* expect;
    };
    const Case cases[] = {
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 2,\n"
         " \"tracks\": [{\"joint\": \"a\", \"rot\": [0, 0, 0, 1]}]}]}",
         "clips[0] \"walk\".tracks[0].rot (frames x 4) must be an array of 8 numbers (4 given)"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1,\n"
         " \"tracks\": [{\"joint\": \"a\", \"rot\": [0, 0, 0, 0]}]}]}",
         "rot: zero quaternion at frame 0"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1,\n"
         " \"tracks\": [{\"joint\": \"zz\", \"rot\": [0, 0, 0, 1]}]}]}",
         "joint: unknown joint \"zz\""},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 2, \"tracks\": [],\n"
         " \"events\": [{\"frame\": 2, \"name\": \"step\"}]}]}",
         "clips[0] \"walk\".events[0].frame must be 0..frames-1"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1, \"tracks\": []},\n"
         " {\"name\": \"walk\", \"frames\": 1, \"tracks\": []}]}",
         "clips[1] \"walk\": duplicate clip name \"walk\""},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1, \"tracks\": [\n"
         " {\"joint\": \"a\", \"rot\": [0, 0, 0, 1]}, {\"joint\": \"a\", \"pos\": [0, 0, 0]}]}]}",
         "tracks[1]: a second track for joint \"a\""},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 0, \"tracks\": []}]}",
         "frames must be 1..100000"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1, \"tracks\": [], \"lopo\": true}]}",
         "clips[0] \"walk\": unknown field \"lopo\""},
        {"{\"format\": 1, \"rig\": \"t\", \"fps\": 0, \"clips\": []}", "fps must be a number in 1..240"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1, \"loop\": 1, \"tracks\": []}]}",
         "loop must be true or false"},
        {"{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": \"walk\", \"frames\": 1,\n"
         " \"tracks\": [{\"joint\": \"a\", \"pos\": [0, \"x\", 0]}]}]}",
         "expected a finite number"},
    };
    for (const Case& c : cases) {
        ClipSet set;
        std::vector<std::string> errors;
        ST_EXPECT(!parse_clips_json("c.json", c.text, rig, set, errors));
        if (!has_error(errors, c.expect)) {
            ::st_test::fail(__FILE__, __LINE__, std::string("expected an error containing: ") + c.expect);
            for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, "  got: " + e);
        }
    }
    // Warnings do not fail the load: a track with nothing in it, clips authored for another rig.
    ClipSet set;
    std::vector<std::string> errors;
    ST_EXPECT(parse_clips_json("c.json",
                               "{\"format\": 1, \"rig\": \"other\", \"clips\": [{\"name\": \"walk\", \"frames\": 2,\n"
                               " \"tracks\": [{\"joint\": \"a\"}, {\"joint\": \"b\", \"rot\": [0,0,0,1, 0,0,0,-1]}]}]}",
                               rig, set, errors));
    ST_EXPECT_EQ(errors.size(), static_cast<std::size_t>(2));
    ST_EXPECT(has_error(errors, "warning: clips were authored for rig \"other\""));
    ST_EXPECT(has_error(errors, "warning: clips[0] \"walk\".tracks[0]: track without rot or pos ignored"));
    // The second key was re-signed into the first one's hemisphere (same rotation, short path).
    ST_EXPECT_NEAR(set.clips[0].tracks[0].rot[1].w, 1.0f, 0);
}

ST_TEST(rig_load_puppet_degrades) {
    Rig rig;
    ClipSet clips;
    std::vector<std::string> errors;
    // Missing rig file -> placeholder (one box), never a crash.
    ST_EXPECT(!load_puppet_data(disk_loader(), "no_such_rig", rig, clips, errors));
    ST_EXPECT(has_error(errors, "rigs/no_such_rig.json: cannot read the rig"));
    ST_EXPECT_STR(rig.id, "no_such_rig");
    ST_EXPECT_EQ(rig.joints.size(), static_cast<std::size_t>(1));
    ST_EXPECT_EQ(rig.parts.size(), static_cast<std::size_t>(1));
    ST_EXPECT_STR(rig.parts[0].asset, "tmp_puppet");
    ST_EXPECT(clips.clips.empty());
    errors.clear();
    ST_EXPECT(!load_puppet_data(disk_loader(), "../etc", rig, clips, errors));  // not an id: never read
    ST_EXPECT_STR(rig.id, "placeholder");
    ST_EXPECT(!load_puppet_data(FileLoader(), "stick", rig, clips, errors));    // no loader at all
    // Bad clips -> a good rig with an empty clip set (rest pose).
    const FileLoader fake = [](std::string_view path, std::string& out) {
        if (path == "rigs/t.json") {
            out = small_rig;
            return true;
        }
        if (path == "clips/t.json") {
            out = "{\"format\": 1, \"rig\": \"t\", \"clips\": [{\"name\": 5}]}";
            return true;
        }
        return false;
    };
    errors.clear();
    ST_EXPECT(!load_puppet_data(fake, "t", rig, clips, errors));
    ST_EXPECT_STR(rig.id, "t");
    ST_EXPECT_EQ(rig.joints.size(), static_cast<std::size_t>(3));
    ST_EXPECT(clips.clips.empty());
    ST_EXPECT(has_error(errors, "clips/t.json: clips rejected (rest pose used)"));
    // The placeholder animates (rest pose) and emits its part.
    Puppet p;
    make_placeholder_rig("x", rig);
    clips = ClipSet{};
    p.init(rig, clips, {}, 1);
    p.play("walk", 0.2f, 1.0f);
    p.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT(p.finished());
    std::vector<PuppetPart> parts;
    PuppetView view;
    p.emit_parts(view, parts, {3});
    ST_EXPECT_EQ(parts.size(), static_cast<std::size_t>(1));
    ST_EXPECT_EQ(parts[0].asset, 3);
}

ST_TEST(rig_corrupted_files_never_crash) {
    // Random byte corruption of the real stick files: parsing must report (or accept) and never
    // crash; anything accepted must animate with finite output. ASan/UBSan run this too.
    std::string rig_text;
    std::string clip_text;
    ST_EXPECT(read_file(data_root() + "/rigs/stick.json", rig_text));
    ST_EXPECT(read_file(data_root() + "/clips/stick.json", clip_text));
    if (rig_text.empty() || clip_text.empty()) return;
    Rig good;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("rigs/stick.json", rig_text, good, errors));
    Rng rng(1234, 7);
    const char alphabet[] = "{}[],:\"0123456789.-eE abcxyz_\n";
    std::int32_t accepted = 0;
    for (std::int32_t round = 0; round < 120; ++round) {
        const bool clip_round = (round % 2) == 1;
        std::string text = clip_round ? clip_text : rig_text;
        const std::uint32_t edits = 1u + rng.below(4u);
        for (std::uint32_t e = 0; e < edits; ++e) {
            const std::size_t at = rng.below(static_cast<std::uint32_t>(text.size()));
            const std::uint32_t kind = rng.below(3u);
            const char ch = alphabet[rng.below(static_cast<std::uint32_t>(sizeof(alphabet) - 1))];
            if (kind == 0) {
                text[at] = ch;
            } else if (kind == 1) {
                text.erase(at, 1 + rng.below(8u));
            } else {
                text.insert(at, 1, ch);
            }
        }
        Rig r;
        ClipSet c;
        errors.clear();
        bool ok = false;
        if (clip_round) {
            r = good;
            ok = parse_clips_json("clips/stick.json", text, r, c, errors);
        } else {
            ok = parse_rig_json("rigs/stick.json", text, r, errors);
        }
        if (!ok) {
            ST_EXPECT(!errors.empty());
            continue;
        }
        ++accepted;
        Puppet p;
        p.init(r, c, {}, 1);
        p.play("walk", 0.2f, 1.0f);
        p.play_upper("astrolabe_hold", "", 0.2f, 1.0f);
        for (std::int32_t i = 0; i < 20; ++i) p.update(1.0f / 30.0f, Vec3{2.0f, 0.0f, 0.0f});
        for (std::size_t i = 0; i < p.part_count(); ++i) {
            const Xform x = p.part_world(i);
            ST_EXPECT(is_finite(x.pos.x) && is_finite(x.pos.y) && is_finite(x.pos.z) && is_finite(x.rot.w));
        }
    }
    ST_EXPECT(accepted > 0);  // some corruptions land in numbers and stay valid
}
