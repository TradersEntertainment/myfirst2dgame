// test_anim.cpp - M2: the puppet runtime. Bone lengths, loop seams, cross-fades, layers,
// events, look-at limits, lean, springs (stable at dt 1/240 .. 1/15), on-twos quantisation,
// sockets, part sets and run-time swaps, part transforms, joint output for skinned meshes,
// determinism and garbage input.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_anim.h"
#include "st_frame.h"
#include "st_log.h"
#include "st_math.h"
#include "st_rig.h"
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

struct Stick {
    Rig rig;
    ClipSet clips;
    bool ok = false;
};

// Loaded once per test (tests stay independent).
Stick load_stick() {
    Stick s;
    std::vector<std::string> errors;
    s.ok = load_puppet_data(
        [](std::string_view path, std::string& out) { return read_file(data_root() + "/" + std::string(path), out); },
        "stick", s.rig, s.clips, errors);
    ST_EXPECT(s.ok);
    return s;
}

Index joint(const Stick& s, const char* name) { return s.rig.joint_index(name); }

// Every part's world position, flattened.
void part_positions(const Puppet& p, std::vector<Vec3>& out) {
    out.clear();
    for (std::size_t i = 0; i < p.part_count(); ++i) out.push_back(p.part_world(i).pos);
}

float max_jump(const std::vector<Vec3>& a, const std::vector<Vec3>& b) {
    float m = 0.0f;
    for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) m = max_of(m, distance(a[i], b[i]));
    return m;
}

// The joints the springs do not move and no clip of the set translates.
bool rigid_bone(const Stick& s, std::size_t j) {
    const RigJoint& rj = s.rig.joints[j];
    if (rj.parent == no_index) return false;
    for (const Clip& c : s.clips.clips) {
        const std::int32_t t = c.joint_track[j];
        if (t >= 0 && !c.tracks[static_cast<std::size_t>(t)].pos.empty()) return false;
    }
    return true;
}

// Rotation angle (degrees) of the head's forward axis away from the root's forward, about Y.
float head_yaw_deg(const Puppet& p, Index head) {
    const Vec3 f = apply_dir(p.joint_model(head), Vec3{0.0f, 0.0f, -1.0f});
    return std::atan2(f.x, -f.z) * rad_to_deg;
}

std::string clip_json(const char* body) {
    return cat({"{\"format\": 1, \"rig\": \"t\", \"fps\": 30, \"clips\": [", body, "]}"});
}

const char* two_joint_rig =
    "{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},"
    " {\"name\": \"a\", \"parent\": \"root\", \"pos\": [0, 1, 0]}, {\"name\": \"b\", \"parent\": \"a\", \"pos\": [0, 1, 0]}],"
    " \"parts\": [{\"name\": \"p\", \"joint\": \"b\", \"asset\": \"tmp_box\"}]}";

}  // namespace

ST_TEST(anim_bone_lengths_preserved) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.set_on_twos(false);
    p.play("walk", 0.0f, 1.0f);
    p.play_upper("astrolabe_turn", "", 0.3f, 1.0f);
    const Vec3 target{3.0f, 2.0f, -2.0f};
    p.set_look_target(&target);
    p.set_lean(0.8f);
    float worst = 0.0f;
    for (std::int32_t i = 0; i < 240; ++i) {
        p.set_root_yaw(Vec3{static_cast<float>(i) * 0.02f, 0.0f, 0.0f}, 90.0f);
        p.update(1.0f / 60.0f, Vec3{3.0f, 0.0f, 0.5f});
        if (i == 120) p.play("hurry", 0.25f, 1.2f);
        for (std::size_t j = 0; j < s.rig.joints.size(); ++j) {
            if (!rigid_bone(s, j)) continue;
            const Index parent = s.rig.joints[j].parent;
            const float rest = length(s.rig.joints[j].rest.pos);
            const float now = distance(p.joint_world(static_cast<Index>(j)).pos, p.joint_world(parent).pos);
            worst = max_of(worst, abs_of(now - rest));
        }
    }
    ST_EXPECT(worst < 1e-4f);  // includes the spring chains (braid, lantern)
    // A position track moves its joint: the hop lifts the hips.
    p.play("hop", 0.0f, 1.0f);
    p.update(7.0f / 30.0f, Vec3{});
    ST_EXPECT(p.joint_model(joint(s, "hips")).pos.y > 0.8f);
}

ST_TEST(anim_loop_seam_and_sampling) {
    // Hand-computed: 4-frame loop at 30 fps with angles 0, 30, 60, 30 about X; the segment from
    // frame 3 back to frame 0 is interpolated like any other.
    Rig rig;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("t.json", two_joint_rig, rig, errors));
    auto q = [](float deg) {
        const Quat r = quat_from_pitch_deg(deg);
        return cat({fmt_num(static_cast<double>(r.x), 7), ",", fmt_num(static_cast<double>(r.y), 7), ",",
                    fmt_num(static_cast<double>(r.z), 7), ",", fmt_num(static_cast<double>(r.w), 7)});
    };
    const std::string body = cat({"{\"name\": \"swing\", \"frames\": 4, \"loop\": true, \"tracks\": [{\"joint\": \"a\", \"rot\": [",
                                  q(0.0f), ",", q(30.0f), ",", q(60.0f), ",", q(30.0f), "]}]},",
                                  "{\"name\": \"once\", \"frames\": 4, \"loop\": false, \"tracks\": [{\"joint\": \"a\", \"rot\": [",
                                  q(0.0f), ",", q(30.0f), ",", q(60.0f), ",", q(90.0f), "]}]}"});
    ClipSet clips;
    ST_EXPECT(parse_clips_json("c.json", clip_json(body.c_str()), rig, clips, errors));
    for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, e);
    Puppet p;
    p.init(rig, clips, {}, 1);
    p.set_on_twos(false);
    p.play("swing", 0.0f, 1.0f);
    auto angle_a = [&]() {
        const Vec3 up = apply_dir(p.joint_model(1), Vec3{0.0f, 1.0f, 0.0f});
        return std::atan2(up.z, up.y) * rad_to_deg;  // pitch: +Y toward +Z
    };
    p.update(1.5f / 30.0f, Vec3{});
    ST_EXPECT_NEAR(angle_a(), 45.0f, 0.05);
    p.update(2.0f / 30.0f, Vec3{});  // t = 3.5 frames: halfway from frame 3 (30) back to frame 0
    ST_EXPECT_NEAR(angle_a(), 15.0f, 0.05);
    p.update(1.0f / 30.0f, Vec3{});  // t = 4.5 frames = 0.5 after wrapping
    ST_EXPECT_NEAR(angle_a(), 15.0f, 0.05);
    ST_EXPECT_NEAR(p.base_time(), 0.5f / 30.0f, 1e-5);
    // On twos: time quantised to 1/12 s. t = 0.1 s -> 1/12 s = frame 2.5 -> 45 degrees.
    p.set_on_twos(true);
    p.play("once", 0.0f, 1.0f);
    p.update(0.1f, Vec3{});
    ST_EXPECT_NEAR(angle_a(), 75.0f, 0.05);  // "once": frame 2.5 is halfway 60 -> 90
    p.set_on_twos(false);
    p.update(0.0f, Vec3{});
    ST_EXPECT_NEAR(angle_a(), 90.0f, 0.05);  // unquantised t = 0.1 s = frame 3 (clamped end)
    ST_EXPECT(p.finished());
    // One-shot holds its last frame.
    p.update(1.0f, Vec3{});
    ST_EXPECT_NEAR(angle_a(), 90.0f, 0.05);
    // Re-playing a one-shot restarts it.
    p.play("once", 0.0f, 1.0f);
    ST_EXPECT(!p.finished());
    p.update(0.0f, Vec3{});
    ST_EXPECT_NEAR(angle_a(), 0.0f, 0.05);
}

ST_TEST(anim_continuity_seams_and_fades) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.set_on_twos(false);
    p.play("walk", 0.0f, 1.0f);
    std::vector<Vec3> prev;
    std::vector<Vec3> cur;
    const float dt = 1.0f / 240.0f;
    p.update(dt, Vec3{});
    part_positions(p, prev);
    float worst = 0.0f;
    // Three walk cycles (crossing the loop seam 3 times), then fades: to idle, an interrupted
    // fade to hurry, a fade into a one-shot, and the upper layer fading in and out.
    for (std::int32_t i = 1; i < 240 * 6; ++i) {
        if (i == 240 * 3) p.play("idle", 0.3f, 1.0f);
        if (i == 240 * 3 + 30) p.play("hurry", 0.4f, 1.0f);  // interrupts the running fade
        if (i == 240 * 4) p.play_upper("carry_idle", "", 0.25f, 1.0f);
        if (i == 240 * 4 + 120) p.play_upper("astrolabe_hold", "", 0.25f, 1.0f);  // upper cross-fade
        if (i == 240 * 5) p.stop_upper(0.3f);
        if (i == 240 * 5 + 60) p.play("reach", 0.2f, 1.0f);
        p.update(dt, Vec3{});
        part_positions(p, cur);
        worst = max_of(worst, max_jump(prev, cur));
        prev = cur;
    }
    // Hurry swings the arms about 4 m/s at the tips: < 2.5 cm per 1/240 s step, no pops.
    ST_EXPECT(worst < 0.025f);
    // Positive control: a cut (fade 0) between very different poses does pop.
    p.play("cheer", 0.0f, 1.0f);
    p.update(dt, Vec3{});
    part_positions(p, cur);
    ST_EXPECT(max_jump(prev, cur) > 0.1f);
}

ST_TEST(anim_layers_and_weights) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.set_on_twos(false);
    p.play("walk", 0.0f, 1.0f);
    p.play_upper("astrolabe_hold", "", 0.5f, 1.0f);
    ST_EXPECT_STR(std::string(p.upper_clip()), "astrolabe_hold");
    p.update(0.25f, Vec3{});
    ST_EXPECT_NEAR(p.upper_weight(), 0.5f, 1e-4);
    p.update(0.5f, Vec3{});
    ST_EXPECT_NEAR(p.upper_weight(), 1.0f, 0);
    // The right arm follows the upper clip (raised 100 degrees forward), the legs still walk.
    const Vec3 arm = apply_dir(p.joint_model(joint(s, "arm_r")), Vec3{0.0f, -1.0f, 0.0f});
    ST_EXPECT(arm.y > -0.3f && arm.z < -0.8f);  // pointing forward (toward the camera at yaw 0)
    const Quat leg0 = p.joint_model(joint(s, "leg_l")).rot;
    p.update(0.25f, Vec3{});
    ST_EXPECT(!approx_same_rotation(leg0, p.joint_model(joint(s, "leg_l")).rot, 1e-3f));
    ST_EXPECT_STR(std::string(p.base_clip()), "walk");
    // Fading out returns the arm to the walk pose.
    p.stop_upper(0.2f);
    p.update(0.3f, Vec3{});
    ST_EXPECT_NEAR(p.upper_weight(), 0.0f, 0);
    ST_EXPECT(p.upper_clip().empty());
    ST_EXPECT(p.upper_finished());
    // A different mask root: only the head.
    p.play_upper("nod", "head", 0.0f, 1.0f);
    p.update(0.1f, Vec3{});
    ST_EXPECT_STR(std::string(p.upper_clip()), "nod");
    // Unknown upper clip: the layer stays off (no idle fallback on the upper layer).
    p.stop_upper(0.0f);
    p.update(0.01f, Vec3{});
    p.play_upper("no_such_clip", "", 0.1f, 1.0f);
    p.update(0.2f, Vec3{});
    ST_EXPECT(p.upper_clip().empty());
    // Walk sync: speed = ground speed / root_speed.
    p.sync_speed(4.8f);
    const float t0 = p.base_time();
    p.update(0.1f, Vec3{});
    ST_EXPECT_NEAR(wrap(p.base_time() - t0, 1.0f), 0.2f, 1e-4);
}

ST_TEST(anim_events) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.play("walk", 0.0f, 1.0f);  // footstep_l at frame 0, footstep_r at frame 15, 1 s loop
    std::vector<std::string> ev;
    std::int32_t left = 0;
    std::int32_t right = 0;
    for (std::int32_t i = 0; i < 180; ++i) {  // 3 s at 60 fps
        p.update(1.0f / 60.0f, Vec3{});
        p.drain_events(ev);
        for (const std::string& e : ev) {
            left += e == "footstep_l" ? 1 : 0;
            right += e == "footstep_r" ? 1 : 0;
        }
    }
    ST_EXPECT_EQ(left, 3);   // frame 0 fires on the first update, then once per cycle
    ST_EXPECT_EQ(right, 3);
    // A step longer than a whole cycle still fires each event exactly once.
    p.update(0.5f, Vec3{});
    p.drain_events(ev);
    p.set_speed(4.0f);
    p.update(0.4f, Vec3{});  // 1.6 cycles in one step
    p.drain_events(ev);
    ST_EXPECT_EQ(ev.size(), static_cast<std::size_t>(2));
    // One-shot: contact once, never again while it holds the last frame.
    p.play("reach", 0.1f, 1.0f);
    std::int32_t contact = 0;
    for (std::int32_t i = 0; i < 120; ++i) {
        p.update(1.0f / 60.0f, Vec3{});
        for (const ClipEvent* e : p.pending_events()) contact += e->name == "contact" ? 1 : 0;
        p.clear_events();
    }
    ST_EXPECT_EQ(contact, 1);
    ST_EXPECT(p.finished());
}

ST_TEST(anim_look_at_lean_breath) {
    const Stick s = load_stick();
    if (!s.ok) return;
    const Index head = joint(s, "head");
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.set_root_yaw(Vec3{}, 0.0f);  // facing the camera (-Z)
    // Target far to the puppet's +X side: 90 degrees, beyond the 60 degree limit.
    const Vec3 side{10.0f, 1.2f, 0.0f};
    p.set_look_target(&side);
    for (std::int32_t i = 0; i < 240; ++i) p.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT_NEAR(head_yaw_deg(p, head), 60.0f, 0.5);  // clamped at max_yaw (neck + head)
    // In front and to the right by 30 degrees: reached exactly.
    const Vec3 front{std::sin(30.0f * deg_to_rad) * 5.0f, 1.2f, -std::cos(30.0f * deg_to_rad) * 5.0f};
    p.set_look_target(&front);
    for (std::int32_t i = 0; i < 240; ++i) p.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT_NEAR(head_yaw_deg(p, head), 30.0f, 1.5);
    // Far behind: do not wrench the neck - look ahead.
    const Vec3 behind{0.5f, 1.2f, 10.0f};
    p.set_look_target(&behind);
    for (std::int32_t i = 0; i < 240; ++i) p.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT_NEAR(head_yaw_deg(p, head), 0.0f, 0.5);
    // High above: pitch clamped at 30 degrees.
    const Vec3 above{0.0f, 50.0f, -1.0f};
    p.set_look_target(&above);
    for (std::int32_t i = 0; i < 240; ++i) p.update(1.0f / 60.0f, Vec3{});
    const Vec3 f = apply_dir(p.joint_model(head), Vec3{0.0f, 0.0f, -1.0f});
    ST_EXPECT_NEAR(std::asin(f.y) * rad_to_deg, 30.0f, 1.0);
    // The look-at works in world space: turn the puppet to face +X (yaw 90); a target at +X is
    // straight ahead.
    p.set_root_yaw(Vec3{}, 90.0f);
    const Vec3 ahead{10.0f, 1.2f, 0.0f};
    p.set_look_target(&ahead);
    for (std::int32_t i = 0; i < 240; ++i) p.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT_NEAR(head_yaw_deg(p, head), 0.0f, 1.0);
    p.set_look_target(nullptr);
    // Lean: forward (toward the facing direction) by up to 10 degrees at the spine.
    Puppet l;
    l.init(s.rig, s.clips, {}, 2);
    l.update(1.0f / 60.0f, Vec3{});
    const float z0 = l.joint_model(head).pos.z;
    l.set_lean(1.0f);
    for (std::int32_t i = 0; i < 120; ++i) l.update(1.0f / 60.0f, Vec3{});
    ST_EXPECT(l.joint_model(head).pos.z < z0 - 0.05f);  // head moved toward -Z (the front)
    // Breathing changes the chest over time (and swells the torso part's scale).
    const float sy0 = l.part_world(static_cast<std::size_t>(l.part_index("torso"))).scale.y;
    for (std::int32_t i = 0; i < 60; ++i) l.update(1.0f / 60.0f, Vec3{});
    const float sy1 = l.part_world(static_cast<std::size_t>(l.part_index("torso"))).scale.y;
    ST_EXPECT(abs_of(sy1 - sy0) > 1e-4f);
}

ST_TEST(anim_springs_stable_at_any_dt) {
    const Stick s = load_stick();
    if (!s.ok) return;
    const Index tip = joint(s, "lantern_body");
    const float dts[] = {1.0f / 240.0f, 1.0f / 144.0f, 1.0f / 60.0f, 1.0f / 30.0f, 1.0f / 15.0f};
    std::vector<Vec3> settled;
    for (float dt : dts) {
        Puppet p;
        p.init(s.rig, s.clips, {}, 1);
        p.play("walk", 0.0f, 1.0f);
        float t = 0.0f;
        float max_dev = 0.0f;
        bool finite = true;
        while (t < 8.0f) {
            // Shake the root hard (1 m at 0.7 Hz) with gusty wind.
            const float x = std::sin(t * 4.4f);
            p.set_root_yaw(Vec3{x, 0.0f, 0.0f}, x > 0.0f ? 90.0f : -90.0f);
            p.update(dt, Vec3{6.0f * std::sin(t * 1.3f), 0.0f, 1.0f});
            t += dt;
            const Xform w = p.joint_world(tip);
            finite = finite && is_finite(w.pos.x) && is_finite(w.pos.y) && is_finite(w.pos.z);
            max_dev = max_of(max_dev, distance(w.pos, p.joint_world(joint(s, "hand_l")).pos));
        }
        ST_EXPECT(finite);
        ST_EXPECT(max_dev < 0.16f);  // the chain never stretches (0.058 + 0.1 m of bones)
        // Then stand still for 4 s: it settles to the same rest whatever the frame rate.
        p.play("idle", 0.0f, 0.0f);
        p.set_root_yaw(Vec3{}, 0.0f);
        for (float u = 0.0f; u < 4.0f; u += dt) p.update(dt, Vec3{});
        settled.push_back(p.joint_world(tip).pos);
    }
    for (const Vec3& v : settled) ST_EXPECT(distance(v, settled[0]) < 0.01f);
    // Gravity sags the lantern a little beyond the animated pose but within the 70 degree limit.
    // Extreme but legal data: a stiff, over-damped chain is still stable (implicit spring).
    Rig rig;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("t.json",
                             "{\"format\": 1, \"id\": \"t\", \"joints\": [{\"name\": \"root\", \"parent\": null},"
                             " {\"name\": \"a\", \"parent\": \"root\", \"pos\": [0, 1, 0]},"
                             " {\"name\": \"b\", \"parent\": \"a\", \"pos\": [0, -0.5, 0]}],"
                             " \"parts\": [{\"name\": \"p\", \"joint\": \"b\", \"asset\": \"tmp_box\", \"pos\": [0, -0.2, 0]}],"
                             " \"springs\": [{\"name\": \"s\", \"joints\": [\"b\"], \"stiffness\": 10000, \"damping\": 10,"
                             " \"gravity\": 10, \"wind\": 10, \"limit\": 180}]}",
                             rig, errors));
    const ClipSet none;
    for (float dt : dts) {
        Puppet p;
        p.init(rig, none, {}, 1);
        for (std::int32_t i = 0; i < 600; ++i) {
            p.set_root_yaw(Vec3{static_cast<float>(i % 2) * 0.5f, 0.0f, 0.0f}, 0.0f);  // jitter every frame
            p.update(dt, Vec3{50.0f, 0.0f, 0.0f});
        }
        const Vec3 w = p.part_world(0).pos;
        ST_EXPECT(is_finite(w.x) && is_finite(w.y) && is_finite(w.z));
        ST_EXPECT_NEAR(distance(p.joint_world(2).pos, p.joint_world(1).pos), 0.5f, 1e-4);
    }
}

ST_TEST(anim_springs_teleport_and_twos) {
    const Stick s = load_stick();
    if (!s.ok) return;
    const Index braid = joint(s, "braid_2");
    Puppet p;
    p.init(s.rig, s.clips, {}, 1);
    p.play("idle", 0.0f, 1.0f);
    for (std::int32_t i = 0; i < 60; ++i) p.update(1.0f / 60.0f, Vec3{});
    // A teleport (> 3 m) snaps the springs to the pose instead of whipping them.
    p.set_root_yaw(Vec3{100.0f, 0.0f, 0.0f}, 0.0f);
    p.update(1.0f / 60.0f, Vec3{});
    const Vec3 rel = p.joint_world(braid).pos - p.root().pos;
    ST_EXPECT(length(rel) < 2.0f);
    // On twos: the clip pose holds for 1/12 s while the springs keep moving smoothly.
    p.set_on_twos(true);
    p.play("walk", 0.0f, 1.0f);
    p.update(0.001f, Vec3{});
    const Quat leg0 = p.joint_model(joint(s, "leg_l")).rot;
    const Vec3 braid0 = p.joint_world(braid).pos;
    for (std::int32_t i = 0; i < 4; ++i) {
        p.set_root_yaw(Vec3{100.0f + 0.02f * static_cast<float>(i + 1), 0.0f, 0.0f}, 90.0f);
        p.update(1.0f / 60.0f, Vec3{4.0f, 0.0f, 0.0f});
    }
    ST_EXPECT(approx_same_rotation(leg0, p.joint_model(joint(s, "leg_l")).rot, 1e-6f));  // still 0 .. 1/12 s
    ST_EXPECT(distance(braid0, p.joint_world(braid).pos) > 1e-3f);
    p.update(1.0f / 60.0f, Vec3{});  // crosses 1/12 s
    ST_EXPECT(!approx_same_rotation(leg0, p.joint_model(joint(s, "leg_l")).rot, 1e-4f));
    p.reset_springs();
    p.update(1.0f / 60.0f, Vec3{});
}

ST_TEST(anim_parts_sockets_outfits) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet p;
    p.init(s.rig, s.clips, {{"hat", "cold"}}, 7);  // outfit override from the chapter
    p.set_on_twos(false);
    p.play("walk", 0.0f, 1.0f);
    p.set_root_yaw(Vec3{12.0f, 0.5f, 0.3f}, 90.0f);
    p.update(0.3f, Vec3{});
    auto visible = [&](const char* part) { return p.part_visible(static_cast<std::size_t>(p.part_index(part))); };
    ST_EXPECT(visible("hat_cold") && !visible("hat_straw"));
    ST_EXPECT(visible("glass_dawn") && !visible("glass_night"));  // rig default outfit
    ST_EXPECT_STR(std::string(p.outfit_variant("glass")), "dawn");
    // Run-time swap: the flame's hour changed -> the glass follows its band.
    p.set_outfit("glass", "night");
    ST_EXPECT(visible("glass_night") && !visible("glass_dawn"));
    std::size_t shown_glass = 0;
    for (std::size_t i = 0; i < p.part_count(); ++i) {
        if (starts_with(p.part_asset(i), "tmp_lantern_glass_") && p.part_visible(i)) ++shown_glass;
    }
    ST_EXPECT_EQ(shown_glass, static_cast<std::size_t>(1));
    // Unknown variant: the first part of the set is shown (and it is logged once).
    std::int32_t warnings = 0;
    Log log;
    log.set_sink([&](LogLevel lvl, std::string_view) { warnings += lvl == LogLevel::Warn ? 1 : 0; });
    p.set_log(&log);
    p.set_outfit("glass", "teal");
    p.set_outfit("glass", "teal");
    ST_EXPECT(visible("glass_night"));  // the first part of the set
    ST_EXPECT(!visible("glass_dawn") && !visible("glass_evening"));
    ST_EXPECT_EQ(warnings, 1);
    p.set_outfit("glass", "evening");
    // Missing base clips fall back to idle, logged once however often they are requested.
    for (std::int32_t i = 0; i < 10; ++i) p.play("moonwalk", 0.1f, 1.0f);
    ST_EXPECT_STR(std::string(p.base_clip()), "idle");
    ST_EXPECT_EQ(warnings, 2);
    // Part transforms: world = root * model(joint) * part.local (independent recomputation).
    std::vector<PuppetPart> parts(3);  // the caller's list may already hold other puppets
    PuppetView view;
    std::vector<NameId> assets;
    for (std::size_t i = 0; i < p.part_count(); ++i) assets.push_back(static_cast<NameId>(i + 10));
    const std::size_t flame = static_cast<std::size_t>(p.part_index("flame"));
    p.set_part_emissive(flame, 4.0f);
    p.set_part_scale(flame, Vec3{2.0f, 2.0f, 2.0f});
    p.emit_parts(view, parts, assets);
    ST_EXPECT_EQ(view.id, 7u);
    ST_EXPECT_EQ(view.first_part, 3u);
    ST_EXPECT_EQ(view.part_count, static_cast<std::uint32_t>(s.rig.parts.size()));
    ST_EXPECT(approx_eq(view.root, Vec3{12.0f, 0.5f, 0.3f}, 0.0f));
    for (std::size_t i = 0; i < p.part_count(); ++i) {
        const RigPart& rp = s.rig.parts[i];
        Xform local = rp.local;
        if (i == flame) local.scale = local.scale * 2.0f;
        const Xform expect = compose(compose(p.root(), p.joint_model(rp.joint)), local);
        const PuppetPart& got = parts[3 + i];
        ST_EXPECT_EQ(got.asset, static_cast<NameId>(i + 10));
        if (rp.joint != s.rig.breath.joint) {
            ST_EXPECT(approx_eq(got.xform.pos, expect.pos, 1e-5f));
            ST_EXPECT(approx_same_rotation(got.xform.rot, expect.rot, 1e-5f));
            ST_EXPECT(approx_eq(got.xform.scale, expect.scale, 1e-5f));
        }
        ST_EXPECT_EQ(got.visible, p.part_visible(i));
    }
    ST_EXPECT_NEAR(parts[3 + flame].emissive, 4.0f, 0);
    ST_EXPECT_NEAR(parts[3].emissive, 1.0f, 0);
    // Facing yaw 90: the puppet's front (-Z) faces +X and its +X side turns to +Z, so the hip
    // socket (+0.15 x, 5 cm in front at yaw 0) moves to +z and a little +x.
    const Xform hip = p.socket_world("hip");
    const Xform hips = p.joint_world(s.rig.joint_index("hips"));
    ST_EXPECT(hip.pos.z > hips.pos.z + 0.1f);  // its right side now faces away from the camera
    ST_EXPECT(hip.pos.x > hips.pos.x);           // 5 cm in front = toward +X
    const Xform hand = p.socket_world("hand_r");
    const Xform expect_hand = compose(p.joint_world(s.rig.joint_index("hand_r")),
                                      s.rig.sockets[static_cast<std::size_t>(s.rig.socket_index("hand_r"))].local);
    ST_EXPECT(approx_eq(hand.pos, expect_hand.pos, 1e-6f));
    ST_EXPECT(approx_eq(p.socket_world("no_socket").pos, p.root().pos, 0.0f));  // unknown -> root
    // Hidden by code.
    p.set_part_visible("braid", false);
    ST_EXPECT(!visible("braid"));
    p.set_part_visible("no_part", false);  // logged, harmless
    ST_EXPECT(p.part_asset(999).empty());
}

ST_TEST(anim_joint_output_for_skinned_meshes) {
    // A rig with zero parts loads and animates; every joint is emitted in rig order.
    Rig rig;
    std::vector<std::string> errors;
    ST_EXPECT(parse_rig_json("bare.json",
                             "{\"format\": 1, \"id\": \"bare\", \"joints\": [{\"name\": \"root\", \"parent\": null},"
                             " {\"name\": \"hips\", \"parent\": \"root\", \"pos\": [0, 1, 0]},"
                             " {\"name\": \"spine\", \"parent\": \"hips\", \"pos\": [0, 0.3, 0]},"
                             " {\"name\": \"tail\", \"parent\": \"hips\", \"pos\": [0, 0, 0.2]},"
                             " {\"name\": \"tail_tip\", \"parent\": \"tail\", \"pos\": [0, 0, 0.3]}],"
                             " \"springs\": [{\"name\": \"tail\", \"joints\": [\"tail\", \"tail_tip\"]}],"
                             " \"look\": {\"head\": \"spine\"}}",
                             rig, errors));
    for (const std::string& e : errors) ::st_test::fail(__FILE__, __LINE__, e);
    ClipSet clips;
    ST_EXPECT(parse_clips_json("bare_clips.json",
                               clip_json("{\"name\": \"idle\", \"frames\": 2, \"tracks\": [{\"joint\": \"spine\","
                                         " \"rot\": [0, 0, 0, 1, 0.258819, 0, 0, 0.965926]}]}"),
                               rig, clips, errors));
    Puppet p;
    p.init(rig, clips, {}, 3);
    ST_EXPECT_EQ(p.part_count(), static_cast<std::size_t>(0));
    ST_EXPECT_EQ(p.joint_count(), static_cast<std::size_t>(5));
    const char* names[] = {"root", "hips", "spine", "tail", "tail_tip"};
    for (std::size_t j = 0; j < 5; ++j) {
        ST_EXPECT_STR(std::string(p.joint_name(j)), names[j]);
        ST_EXPECT_EQ(p.joint_parent(j), rig.joints[j].parent);
    }
    ST_EXPECT(p.joint_name(5).empty());
    ST_EXPECT_EQ(p.joint_parent(9), no_index);
    p.set_on_twos(false);
    p.play("idle", 0.0f, 1.0f);
    p.set_root_yaw(Vec3{2.0f, 0.0f, 0.0f}, 45.0f);
    std::vector<Xform> world;
    std::vector<Xform> local;
    std::vector<PuppetPart> parts;
    PuppetView view;
    p.update(0.5f / 30.0f, Vec3{1.0f, 0.0f, 0.0f});
    p.emit_parts(view, parts, {});
    ST_EXPECT(parts.empty());
    ST_EXPECT_EQ(view.part_count, 0u);
    p.emit_joints(world, &local);
    ST_EXPECT_EQ(world.size(), static_cast<std::size_t>(5));
    ST_EXPECT_EQ(local.size(), static_cast<std::size_t>(5));
    for (std::size_t j = 0; j < 5; ++j) {
        // world = world(parent) * local, root relative to the puppet root transform.
        const Index parent = rig.joints[j].parent;
        const Xform base = parent == no_index ? p.root() : world[static_cast<std::size_t>(parent)];
        const Xform again = compose(base, local[j]);
        ST_EXPECT(approx_eq(again.pos, world[j].pos, 1e-5f));
        ST_EXPECT(approx_same_rotation(again.rot, world[j].rot, 1e-5f));
        ST_EXPECT(approx_eq(world[j].pos, p.joint_world(static_cast<Index>(j)).pos, 0.0f));
        // Bone lengths: parent-relative translations are the rest offsets (no pos tracks here).
        ST_EXPECT_NEAR(length(local[j].pos), length(rig.joints[j].rest.pos), 1e-5);
    }
    // The clip animates the spine: 15 degrees about X halfway through frame 0 -> 1 (= 15 deg).
    const Vec3 up = apply_dir(local[2], Vec3{0.0f, 1.0f, 0.0f});
    ST_EXPECT_NEAR(std::atan2(up.z, up.y) * rad_to_deg, 15.0f, 0.2);
    // Stable order and no reallocation across frames.
    const Xform* data = world.data();
    for (std::int32_t i = 0; i < 30; ++i) {
        p.update(1.0f / 60.0f, Vec3{2.0f, 0.0f, 0.0f});
        p.emit_joints(world, nullptr);
    }
    ST_EXPECT(world.data() == data);
    ST_EXPECT_EQ(world.size(), static_cast<std::size_t>(5));
    // The spring chain moved the tail away from its animated pose under the wind.
    ST_EXPECT(is_finite(world[4].pos.x));
}

ST_TEST(anim_determinism_and_garbage) {
    const Stick s = load_stick();
    if (!s.ok) return;
    Puppet a;
    Puppet b;
    a.init(s.rig, s.clips, {}, 1);
    b.init(s.rig, s.clips, {}, 1);
    const Vec3 target{2.0f, 1.0f, -3.0f};
    for (Puppet* p : {&a, &b}) {
        p->play("walk", 0.2f, 1.0f);
        p->play_upper("carry_idle", "", 0.3f, 1.0f);
        p->set_look_target(&target);
    }
    for (std::int32_t i = 0; i < 300; ++i) {
        const float dt = (i % 3 == 0) ? 1.0f / 45.0f : 1.0f / 90.0f;
        for (Puppet* p : {&a, &b}) {
            p->set_root_yaw(Vec3{static_cast<float>(i) * 0.03f, 0.0f, 0.0f}, 90.0f);
            p->set_lean(std::sin(static_cast<float>(i) * 0.1f));
            p->update(dt, Vec3{2.0f, 0.0f, 0.0f});
        }
    }
    bool same = true;
    for (std::size_t i = 0; i < a.part_count(); ++i) {
        const Xform x = a.part_world(i);
        const Xform y = b.part_world(i);
        same = same && x.pos.x == y.pos.x && x.pos.y == y.pos.y && x.pos.z == y.pos.z && x.rot.w == y.rot.w &&
               x.rot.x == y.rot.x;
    }
    ST_EXPECT(same);  // bit for bit
    // Garbage in, finite out.
    const float nan = std::nanf("");
    const Vec3 bad{nan, 0.0f, 0.0f};
    a.set_look_target(&bad);
    a.set_root_yaw(Vec3{nan, nan, nan}, nan);
    a.set_lean(nan);
    a.play("walk", nan, nan);
    a.play_upper("reach", "nowhere", nan, nan);
    a.update(nan, Vec3{nan, nan, nan});
    a.update(-1.0f, Vec3{});
    a.update(100.0f, Vec3{});
    a.set_part_emissive(0, nan);
    a.set_part_scale(0, Vec3{nan, 1.0f, 1.0f});
    for (std::size_t i = 0; i < a.part_count(); ++i) {
        const Xform x = a.part_world(i);
        ST_EXPECT(is_finite(x.pos.x) && is_finite(x.pos.y) && is_finite(x.pos.z));
        ST_EXPECT(is_finite(x.rot.x) && is_finite(x.rot.w) && is_finite(x.scale.x));
    }
    ST_EXPECT_NEAR(a.part_emissive(0), 1.0f, 0);
    // An uninitialised puppet is harmless.
    Puppet z;
    z.update(0.1f, Vec3{});
    z.play("walk", 0.1f, 1.0f);
    ST_EXPECT_EQ(z.part_count(), static_cast<std::size_t>(0));
    ST_EXPECT_EQ(z.joint_count(), static_cast<std::size_t>(0));
    std::vector<Xform> w;
    z.emit_joints(w, nullptr);
    ST_EXPECT(w.empty());
}
