// test_body.cpp - body stage 1: the heroine's skinned body (st_lab_body.h) and the lab's frames and measures.
//
//   body_tests --data <Content/Sunturn/Data> --rest <pipeline/body/rest_h1.json> --poses <pipeline/body/test_poses.json>
//
// - the rest file reads; her measures come out of it as the study's table says (lale_r2_h1 at 1.66 m);
// - the C++ solve gives pipeline/body/solve.py's three test poses (steps 31, 126, 280 of the showpiece; the
//   frames derived from the joints, the lab of pass O's measures) to 1e-4: positions, rotations, changes from rest,
//   one bone in Unreal's axes, the pelvis' lowering and the limbs' shortfalls;
// - every rotation proper and orthonormal, every bone its rest length; the rest pose in gives the rest pose out;
// - the lab's frames (LabFigure::frames) are orthonormal and agree with its joints over the whole showpiece; with
//   her measures in the lab, the solve lowers nothing and no limb falls short when she stands;
// - the coat skirt's springs: deterministic, lengths kept, out of the thighs, the hem round, a bell with speed, a
//   figure without a skirt passed through untouched; a free braid aimed along the lab's braid.
// - items 6-8 (r3_e): a coat open in front (chains only where there is cloth) whose tails fly behind her at a run; her
//   hands, free arm and gaze after the solve (lengths kept, a free hand off her face, the head onto the point).
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "st_feel_lab.h"
#include "st_lab_body.h"

namespace {

using stdemo::BodyM3;
using stdemo::BodyPose;
using stdemo::BodyRest;
using stdemo::BodyV3;

std::string g_data_dir;
std::string g_rest_path;
std::string g_poses_path;

void out(const std::string& s) {
    std::fwrite(s.data(), 1, s.size(), stdout);
}

struct Suite {
    std::int32_t checks = 0;
    std::int32_t fails = 0;
    std::string test;
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok) {
            ++fails;
            out("  FAIL [" + test + "] " + what + "\n");
        }
    }
};

std::string f6(double v) {
    return st::fmt_fixed(v, 6);
}

bool read_file(const std::string& path, std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    text.clear();
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return true;
}

bool load_rest(BodyRest& rest) {
    std::string text;
    std::vector<std::string> msgs;
    return read_file(g_rest_path, text) && stdemo::parse_body_rest(text, rest, msgs);
}

BodyV3 sub(BodyV3 a, BodyV3 b) {
    return BodyV3{a.x - b.x, a.y - b.y, a.z - b.z};
}

double len(BodyV3 a) {
    return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}

double angle_deg(const BodyM3& a) {   // the angle of a rotation
    const double c = (a.m[0] + a.m[4] + a.m[8] - 1.0) * 0.5;
    return std::acos(c > 1.0 ? 1.0 : (c < -1.0 ? -1.0 : c)) * 180.0 / 3.14159265358979323846;
}

st::Vec3 v3f(const st::json::Value& v) {
    return st::Vec3{v.at(0).as_float(0.0f), v.at(1).as_float(0.0f), v.at(2).as_float(0.0f)};
}

BodyV3 v3d(const st::json::Value& v) {
    return BodyV3{v.at(0).as_double(0.0), v.at(1).as_double(0.0), v.at(2).as_double(0.0)};
}

// every rotation proper and orthonormal, every bone (but the root's child) its rest length
void check_pose(Suite& s, const BodyRest& rest, const BodyPose& pose, const std::string& what) {
    double worst_o = 0.0;
    double worst_l = 0.0;
    for (std::size_t i = 0; i < rest.bones.size(); ++i) {
        const BodyM3 rr = stdemo::body_mul(pose.rot[i], stdemo::body_transpose(pose.rot[i]));
        const BodyM3 id;
        for (std::size_t k = 0; k < 9; ++k) worst_o = std::fmax(worst_o, std::fabs(rr.m[k] - id.m[k]));
        worst_o = std::fmax(worst_o, std::fabs(stdemo::body_det(pose.rot[i]) - 1.0));
        const std::int32_t p = rest.bones[i].parent;
        if (p > 0) {
            const std::size_t pi = static_cast<std::size_t>(p);
            const double l0 = len(sub(rest.bones[i].head, rest.bones[pi].head));
            const double l1 = len(sub(pose.pos[i], pose.pos[pi]));
            worst_l = std::fmax(worst_l, std::fabs(l0 - l1));
        }
    }
    s.expect(worst_o < 1.0e-9, what + ": every rotation proper and orthonormal (worst " + f6(worst_o) + ")");
    s.expect(worst_l < 1.0e-9, what + ": every bone keeps its rest length (worst " + f6(worst_l) + " m)");
}

void test_rest_and_measures(Suite& s) {
    BodyRest rest;
    std::string text;
    std::vector<std::string> msgs;
    s.expect(read_file(g_rest_path, text), "the rest file is readable: " + g_rest_path);
    s.expect(stdemo::parse_body_rest(text, rest, msgs), "the rest file reads " + (msgs.empty() ? std::string() : msgs[0]));
    s.expect(rest.bones.size() >= 80, "her 80 bones (and her extras) are there");
    const stdemo::FigureMeasures m = stdemo::figure_measures_of(rest);
    // the study's table (lale_r2_h1 at 1.66 m): thigh 0.357, ankle 0.113, hip joints 0.827, upper arm 0.229, forearm
    // 0.222 (her shorter right side), hips 0.20 apart, shoulders 0.305 apart
    auto near = [&](float v, double want, double tol, const char* what) {
        s.expect(std::fabs(static_cast<double>(v) - want) < tol, std::string(what) + " " + f6(static_cast<double>(v)) + " (want " + f6(want) + ")");
    };
    near(m.thigh_len, 0.357, 0.001, "thigh");
    near(m.ankle_h, 0.1135, 0.001, "ankle");
    near(m.leg(), 0.8268, 0.0005, "the straight leg = her hip height");
    near(m.upper_arm_len, 0.2296, 0.001, "upper arm");
    near(m.forearm_len, 0.2227, 0.001, "forearm");
    near(m.hip_half * 2.0f, 0.201, 0.002, "hips apart");
    near(m.shoulder_half * 2.0f, 0.305, 0.002, "shoulders apart");
    s.expect(std::fabs(static_cast<double>(m.leg()) - rest.hip_h) < 1.0e-6, "the lab's leg is exactly her rest hip height");
    // a broken file is refused with a message
    BodyRest bad;
    std::vector<std::string> m2;
    s.expect(!stdemo::parse_body_rest("{\"bones\": []}", bad, m2) && !m2.empty(), "a rest file without bones is refused");
    const stdemo::FigureMeasures pass_o;
    s.expect(std::fabs(static_cast<double>(pass_o.leg()) - 0.99) < 1.0e-6 && std::fabs(static_cast<double>(pass_o.leg_scale()) - 1.0) < 1.0e-6,
             "the default figure is pass O's (a leg of 0.99 m, leg_scale 1)");
}

// solve.py's three test poses to 1e-4
void test_reference_poses(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    std::string text;
    s.expect(read_file(g_poses_path, text), "test_poses.json is readable: " + g_poses_path);
    st::json::Value root;
    st::json::ParseError pe;
    s.expect(st::json::parse(text, root, pe), "test_poses.json parses");
    const st::json::Value* poses = root.find("poses");
    s.expect(poses != nullptr && poses->size() == 3, "three test poses");
    if (poses == nullptr || rest.bones.empty()) return;
    for (std::size_t pi = 0; pi < poses->size(); ++pi) {
        const st::json::Value& p = poses->at(pi);
        const st::json::Value& lab = *p.find("lab");
        const st::json::Value& ex = *p.find("expect");
        const std::string step = st::fmt_int(static_cast<std::int64_t>(p.find("step")->as_double(0.0)));
        stdemo::FigureSkeleton sk;
        sk.pelvis = v3f(*lab.find("pelvis"));
        sk.waist = v3f(*lab.find("waist"));
        sk.chest = v3f(*lab.find("chest"));
        sk.neck = v3f(*lab.find("neck"));
        sk.head = v3f(*lab.find("head"));
        for (std::size_t k = 0; k < 2; ++k) {
            sk.hip[k] = v3f(lab.find("hip")->at(k));
            sk.knee[k] = v3f(lab.find("knee")->at(k));
            sk.ankle[k] = v3f(lab.find("ankle")->at(k));
            sk.toe[k] = v3f(lab.find("toe")->at(k));
            sk.shoulder[k] = v3f(lab.find("shoulder")->at(k));
            sk.elbow[k] = v3f(lab.find("elbow")->at(k));
            sk.hand[k] = v3f(lab.find("hand")->at(k));
            sk.grip[k] = v3f(lab.find("grip")->at(k));
            sk.on_pole[k] = lab.find("on_pole")->at(k).as_bool(false);
        }
        sk.pole_foot = v3f(*lab.find("pole_foot"));
        sk.pole_tip = v3f(*lab.find("pole_tip"));
        sk.head_yaw = lab.find("head_yaw")->as_float(0.0f);
        sk.hip_height = lab.find("hip_height")->as_float(0.0f);
        // (the reference was made from these numbers as floats in Python: the floats here carry them to 1e-7)
        BodyPose pose;
        stdemo::body_solve(rest, sk, stdemo::body_frames_derived(sk), 0.99, 0.08, pose);
        check_pose(s, rest, pose, "step " + step);
        double worst = 0.0;
        std::string worst_at;
        for (std::size_t m = 0; m < ex.size(); ++m) {
            const st::json::Member& mb = ex.member(m);
            if (mb.key == "drop" || mb.key == "short" || mb.key == "hand_r_unreal") continue;
            const std::int32_t bi = stdemo::body_bone(rest, mb.key);
            s.expect(bi >= 0, "bone " + mb.key);
            if (bi < 0) continue;
            const std::size_t b = static_cast<std::size_t>(bi);
            const BodyV3 want_p = v3d(*mb.value.find("pos"));
            const stdemo::BodyQuat q = stdemo::body_quat(pose.rot[b]);
            const stdemo::BodyQuat d = stdemo::body_quat(stdemo::body_delta(rest, pose, bi));
            const st::json::Value& wq = *mb.value.find("quat_wxyz");
            const st::json::Value& wd = *mb.value.find("delta_wxyz");
            const std::array<double, 11> got = {pose.pos[b].x, pose.pos[b].y, pose.pos[b].z, q.w, q.x, q.y, q.z, d.w, d.x, d.y, d.z};
            const std::array<double, 11> want = {want_p.x, want_p.y, want_p.z, wq.at(0).as_double(0.0), wq.at(1).as_double(0.0), wq.at(2).as_double(0.0),
                                                 wq.at(3).as_double(0.0), wd.at(0).as_double(0.0), wd.at(1).as_double(0.0), wd.at(2).as_double(0.0),
                                                 wd.at(3).as_double(0.0)};
            for (std::size_t k = 0; k < 11; ++k) {
                const double e = std::fabs(got[k] - want[k]);
                if (e > worst) {
                    worst = e;
                    worst_at = mb.key;
                }
            }
        }
        s.expect(worst < 1.0e-4, "step " + step + ": every checked bone as solve.py has it to 1e-4 (worst " + f6(worst) + " at " + worst_at + ")");
        // one bone in Unreal's axes
        const std::int32_t hr = stdemo::body_bone(rest, "hand_r");
        BodyV3 pu;
        BodyM3 ru;
        stdemo::body_to_unreal(pose.pos[static_cast<std::size_t>(hr)], stdemo::body_delta(rest, pose, hr), pu, ru);
        const stdemo::BodyQuat qu = stdemo::body_quat(ru);
        const st::json::Value& hu = *ex.find("hand_r_unreal");
        const BodyV3 wpu = v3d(*hu.find("pos_cm"));
        const st::json::Value& wqu = *hu.find("delta_wxyz");
        s.expect(len(sub(pu, wpu)) < 1.0e-2 && std::fabs(qu.w - wqu.at(0).as_double(0.0)) < 1.0e-4 && std::fabs(qu.x - wqu.at(1).as_double(0.0)) < 1.0e-4 &&
                     std::fabs(qu.y - wqu.at(2).as_double(0.0)) < 1.0e-4 && std::fabs(qu.z - wqu.at(3).as_double(0.0)) < 1.0e-4,
                 "step " + step + ": hand_r in Unreal's axes as solve.py has it");
        s.expect(std::fabs(pose.drop - ex.find("drop")->as_double(0.0)) < 1.0e-4, "step " + step + ": the pelvis' lowering " + f6(pose.drop));
        const st::json::Value& sh = *ex.find("short");
        const double want_short[4] = {sh.find("thigh_l")->as_double(0.0), sh.find("thigh_r")->as_double(0.0), sh.find("upperarm_l")->as_double(0.0),
                                      sh.find("upperarm_r")->as_double(0.0)};
        const double got_short[4] = {pose.short_leg[0], pose.short_leg[1], pose.short_arm[0], pose.short_arm[1]};
        bool ok = true;
        for (std::size_t k = 0; k < 4; ++k) ok = ok && std::fabs(want_short[k] - got_short[k]) < 1.0e-4;
        s.expect(ok, "step " + step + ": the limbs' shortfalls as solve.py has them");
    }
}

// the figure's own rest joints as a lab skeleton (her measures, upright frames): the rest comes back
void test_rest_in_rest_out(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    if (rest.bones.empty()) return;
    auto hd = [&](const char* n) {
        const BodyV3 h = rest.bones[static_cast<std::size_t>(stdemo::body_bone(rest, n))].head;
        return st::Vec3{static_cast<float>(h.x), static_cast<float>(h.y), static_cast<float>(h.z)};
    };
    stdemo::FigureSkeleton sk;
    sk.pelvis = st::Vec3{static_cast<float>(rest.hip_mid.x), static_cast<float>(rest.hip_mid.y), static_cast<float>(rest.hip_mid.z)};
    sk.waist = hd("spine_01");
    sk.chest = hd("spine_04");
    sk.neck = hd("neck_01");
    sk.head = hd("head");
    const char* sfx[2] = {"_l", "_r"};
    for (std::size_t k = 0; k < 2; ++k) {
        const std::string x = sfx[k];
        sk.hip[k] = hd(("thigh" + x).c_str());
        sk.knee[k] = hd(("calf" + x).c_str());
        sk.ankle[k] = hd(("foot" + x).c_str());
        sk.toe[k] = hd(("ball" + x).c_str());
        sk.shoulder[k] = hd(("upperarm" + x).c_str());
        sk.elbow[k] = hd(("lowerarm" + x).c_str());
        sk.hand[k] = hd(("hand" + x).c_str());
        sk.grip[k] = sk.hand[k];
    }
    sk.hip_height = static_cast<float>(rest.hip_h);
    stdemo::BodyFrames fr;
    for (std::size_t k = 0; k < 5; ++k) {
        fr.aim[k] = BodyV3{0.0, 1.0, 0.0};
        fr.hint[k] = BodyV3{1.0, 0.0, 0.0};
    }
    BodyPose pose;
    stdemo::body_solve(rest, sk, fr, rest.hip_h, rest.ankle_h, pose);
    check_pose(s, rest, pose, "rest");
    s.expect(std::fabs(pose.drop) < 1.0e-9, "rest: nothing lowered");
    double worst_torso = 0.0;
    double worst_limb = 0.0;
    double worst_p = 0.0;
    for (const char* n : {"pelvis", "spine_03", "spine_05", "neck_02", "head", "thigh_l", "calf_l", "foot_l", "thigh_r", "calf_r", "foot_r"}) {
        const std::int32_t b = stdemo::body_bone(rest, n);
        worst_torso = std::fmax(worst_torso, angle_deg(stdemo::body_delta(rest, pose, b)));
        worst_p = std::fmax(worst_p, len(sub(pose.pos[static_cast<std::size_t>(b)], rest.bones[static_cast<std::size_t>(b)].head)));
    }
    for (const char* n : {"upperarm_l", "lowerarm_l", "hand_l", "upperarm_r", "lowerarm_r", "hand_r"}) {
        worst_limb = std::fmax(worst_limb, angle_deg(stdemo::body_delta(rest, pose, stdemo::body_bone(rest, n))));
    }
    s.expect(worst_torso < 0.01, "rest in, rest out: the torso and the legs turned " + f6(worst_torso) + " deg");
    s.expect(worst_p < 1.0e-5, "rest in, rest out: the torso's and the legs' joints where they rest (" + f6(worst_p) + " m)");
    s.expect(worst_limb < 0.2, "rest in, rest out: the arms within 0.2 deg (" + f6(worst_limb) + ")");
    s.expect(pose.short_leg[0] < 1.0e-6 && pose.short_leg[1] < 1.0e-6 && pose.short_arm[0] < 1.0e-6 && pose.short_arm[1] < 1.0e-6,
             "rest: every limb reaches");
}

bool unit_basis(const std::array<st::Vec3, 3>& b) {
    auto d = [](st::Vec3 a, st::Vec3 c) { return static_cast<double>(a.x * c.x + a.y * c.y + a.z * c.z); };
    return std::fabs(d(b[0], b[0]) - 1.0) < 1.0e-3 && std::fabs(d(b[1], b[1]) - 1.0) < 1.0e-3 && std::fabs(d(b[2], b[2]) - 1.0) < 1.0e-3 &&
           std::fabs(d(b[0], b[1])) < 1.0e-3 && std::fabs(d(b[0], b[2])) < 1.0e-3 && std::fabs(d(b[1], b[2])) < 1.0e-3;
}

// the showpiece replayed with her measures in the lab: frames exact and sound, no lowering, standing reaches
void test_lab_frames_and_her_measures(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    std::string rtext;
    stdemo::FeelRecord record;
    stdemo::ReplayError err;
    s.expect(!g_data_dir.empty() && read_file(g_data_dir + "/feel_playthrough_breath_replay.txt", rtext) && stdemo::parse_feel_record(rtext, record, err),
             "the showpiece record reads");
    if (rest.bones.empty() || record.runs.empty()) return;
    for (std::int32_t pass = 0; pass < 2; ++pass) {
        stdemo::FeelLab lab;
        lab.init(stdemo::default_strip(), st::feel_defaults(), "");
        lab.set_breath_style(stdemo::LabBreathStyle::On);
        if (pass == 1) lab.set_figure_measures(stdemo::figure_measures_of(rest));
        const stdemo::FigureMeasures ms = lab.figure().measures();
        stdemo::FeelReplay rp;
        std::string why;
        s.expect(rp.begin(record, lab, 0.0f, why), "the replay begins " + why);
        std::int32_t bad_basis = 0;
        double worst_up = 1.0;
        double worst_drop = 0.0;
        double stand_short = 0.0;
        std::int32_t stand_steps = 0;
        BodyPose pose;
        while (!rp.finished()) {
            rp.step(lab, nullptr);
            const stdemo::LabFigure& fig = lab.figure();
            if (!fig.started()) continue;
            const stdemo::FigureFrames fr = fig.frames();
            const stdemo::FigureSkeleton& sk = fig.skeleton();
            if (!unit_basis(fr.pelvis) || !unit_basis(fr.waist) || !unit_basis(fr.chest) || !unit_basis(fr.head)) ++bad_basis;
            // the chest's up agrees with its joints (the thoracic joint to the neck's base)
            const st::Vec3 cn = st::normalized(sk.neck - sk.chest);
            worst_up = std::fmin(worst_up, static_cast<double>(st::dot(cn, fr.chest[1])));
            stdemo::body_solve(rest, sk, stdemo::body_frames_exact(sk, fr), static_cast<double>(ms.leg()), static_cast<double>(ms.ankle_h), pose);
            worst_drop = std::fmax(worst_drop, std::fabs(pose.drop));
            if (fig.rest_steps() > 60) {
                ++stand_steps;
                for (std::size_t k = 0; k < 2; ++k) stand_short = std::fmax(stand_short, std::fmax(pose.short_leg[k], pose.short_arm[k]));
            }
        }
        s.expect(rp.finish(lab), "the showpiece replays to its digest with " + std::string(pass == 0 ? "pass O's" : "her") + " measures");
        s.expect(bad_basis == 0, "every frame of the lab is orthonormal (" + st::fmt_int(bad_basis) + " steps not)");
        s.expect(worst_up > 0.99999, "the chest's frame agrees with its joints (worst cosine " + f6(worst_up) + ")");
        if (pass == 1) {
            s.expect(worst_drop < 1.0e-6, "with her measures in the lab the solve never lowers her pelvis (" + f6(worst_drop) + " m)");
            s.expect(stand_steps > 50 && stand_short < 1.0e-3,
                     "with her measures, standing (" + st::fmt_int(stand_steps) + " steps) no limb falls short (" + f6(stand_short) + " m)");
        } else {
            s.expect(worst_drop > 0.1, "with pass O's measures the solve lowers her pelvis (" + f6(worst_drop) + " m: the study's P1)");
        }
    }
}

// a skirt of eight chains round her hips, made here so that the springs are tested whatever the figure file holds
void add_test_skirt(BodyRest& rest) {
    const std::int32_t pel = rest.pelvis;
    for (std::size_t c = 0; c < 8; ++c) {
        const double a = static_cast<double>(c) * 45.0;
        const double ar = a * 3.14159265358979323846 / 180.0;
        const BodyV3 rad{std::cos(ar), 0.0, std::sin(ar)};
        rest.skirt.angle_deg[c] = a;
        for (std::size_t j = 0; j < 4; ++j) {
            const double drop = 0.16 * static_cast<double>(j);
            const double r = 0.15 + 0.03 * static_cast<double>(j);
            rest.skirt.point[c][j] = BodyV3{rest.hip_mid.x + rad.x * r, rest.hip_mid.y + 0.05 - drop, rest.hip_mid.z + rad.z * r};
        }
        for (std::size_t j = 0; j < 3; ++j) {
            stdemo::BodyBone b;
            b.name = "skirt_" + st::fmt_int(static_cast<std::int64_t>(c)) + "_" + st::fmt_int(static_cast<std::int64_t>(j + 1));
            b.parent = j == 0 ? pel : static_cast<std::int32_t>(rest.bones.size()) - 1;
            b.head = rest.skirt.point[c][j];
            b.rot = stdemo::body_frame(sub(rest.skirt.point[c][j + 1], rest.skirt.point[c][j]), BodyV3{-rad.z, 0.0, rad.x});
            rest.skirt.bone[c][j] = static_cast<std::int32_t>(rest.bones.size());
            rest.bones.push_back(b);
        }
    }
    rest.skirt.present = true;
}

// her rest skeleton, moved by dx and with the hips bent so (a stand-in for the lab in the springs' tests)
stdemo::FigureSkeleton stand_at(const BodyRest& rest, double dx) {
    stdemo::FigureSkeleton sk;
    auto hd = [&](const char* n) {
        const BodyV3 h = rest.bones[static_cast<std::size_t>(stdemo::body_bone(rest, n))].head;
        return st::Vec3{static_cast<float>(h.x + dx), static_cast<float>(h.y), static_cast<float>(h.z)};
    };
    sk.pelvis = st::Vec3{static_cast<float>(rest.hip_mid.x + dx), static_cast<float>(rest.hip_mid.y), static_cast<float>(rest.hip_mid.z)};
    sk.waist = hd("spine_01");
    sk.chest = hd("spine_04");
    sk.neck = hd("neck_01");
    sk.head = hd("head");
    const char* sfx[2] = {"_l", "_r"};
    for (std::size_t k = 0; k < 2; ++k) {
        const std::string x = sfx[k];
        sk.hip[k] = hd(("thigh" + x).c_str());
        sk.knee[k] = hd(("calf" + x).c_str());
        sk.ankle[k] = hd(("foot" + x).c_str());
        sk.toe[k] = hd(("ball" + x).c_str());
        sk.shoulder[k] = hd(("upperarm" + x).c_str());
        sk.elbow[k] = hd(("lowerarm" + x).c_str());
        sk.hand[k] = hd(("hand" + x).c_str());
        sk.grip[k] = sk.hand[k];
    }
    sk.hip_height = static_cast<float>(rest.hip_h);
    return sk;
}

stdemo::BodyFrames upright() {
    stdemo::BodyFrames fr;
    for (std::size_t k = 0; k < 5; ++k) {
        fr.aim[k] = BodyV3{0.0, 1.0, 0.0};
        fr.hint[k] = BodyV3{1.0, 0.0, 0.0};
    }
    return fr;
}

void test_skirt_springs(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    if (rest.bones.empty()) return;
    // a figure without a skirt passes through untouched
    {
        BodyRest plain = rest;
        plain.skirt = stdemo::BodySkirtRest{};
        plain.hair = stdemo::BodyHairRest{};
        BodyPose a;
        stdemo::body_solve(plain, stand_at(plain, 0.0), upright(), plain.hip_h, plain.ankle_h, a);
        BodyPose b = a;
        stdemo::BodySkirt st;
        stdemo::body_skirt_step(plain, stdemo::BodySkirtTuning{}, 3.0, true, 1.0 / 120.0, st, b);
        bool same = true;
        for (std::size_t i = 0; i < a.pos.size(); ++i) {
            same = same && len(sub(a.pos[i], b.pos[i])) == 0.0;
            for (std::size_t k = 0; k < 9; ++k) same = same && a.rot[i].m[k] == b.rot[i].m[k];
        }
        s.expect(same && !st.ready, "a figure without a skirt passes through the skirt's springs untouched");
    }
    if (!rest.skirt.present) add_test_skirt(rest);
    const stdemo::BodySkirtTuning tun;
    const double dt = static_cast<double>(st::body_step_dt);
    // 2 s standing, then a run at 4.8 m/s for 1.5 s, then a stop: twice (determinism)
    auto run = [&](std::vector<double>& trace, double& bell_stand, double& bell_run, double& open_stand, double& open_run, double& worst_in,
                   double& worst_ring, double& worst_len) {
        stdemo::BodySkirt st;
        BodyPose pose;
        double x = 0.0;
        double v = 0.0;
        worst_in = 1.0;
        worst_ring = 0.0;
        worst_len = 0.0;
        for (std::int32_t i = 0; i < 600; ++i) {
            const double want = i >= 240 && i < 420 ? 4.8 : 0.0;
            v += (want - v) * 0.05;
            x += v * dt;
            stdemo::body_solve(rest, stand_at(rest, x), upright(), rest.hip_h, rest.ankle_h, pose);
            stdemo::body_skirt_step(rest, tun, v, false, dt, st, pose);
            // how far the hem stands out from her hips' axis, on average
            double open = 0.0;
            for (std::size_t c = 0; c < 8; ++c) {
                const BodyV3 h = st.x[c][3];
                open += std::sqrt((h.x - rest.hip_mid.x - x) * (h.x - rest.hip_mid.x - x) + (h.z - rest.hip_mid.z) * (h.z - rest.hip_mid.z)) / 8.0;
                for (std::size_t j = 1; j <= 3; ++j) {
                    trace.push_back(st.x[c][j].x);
                    trace.push_back(st.x[c][j].y);
                    trace.push_back(st.x[c][j].z);
                    worst_len = std::fmax(worst_len, std::fabs(len(sub(st.x[c][j], st.x[c][j - 1])) -
                                                               len(sub(rest.skirt.point[c][j], rest.skirt.point[c][j - 1]))));
                    // out of the thighs
                    for (std::size_t k = 0; k < 2; ++k) {
                        const BodyV3 a = pose.pos[static_cast<std::size_t>(rest.leg[k].a)];
                        const BodyV3 b = pose.pos[static_cast<std::size_t>(rest.leg[k].b)];
                        const BodyV3 ab = sub(b, a);
                        double t = (sub(st.x[c][j], a).x * ab.x + sub(st.x[c][j], a).y * ab.y + sub(st.x[c][j], a).z * ab.z) / (len(ab) * len(ab));
                        t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
                        const BodyV3 q{a.x + ab.x * t, a.y + ab.y * t, a.z + ab.z * t};
                        worst_in = std::fmin(worst_in, len(sub(st.x[c][j], q)) / (rest.skirt.thigh_radius + tun.thigh_margin));
                    }
                }
            }
            worst_ring = std::fmax(worst_ring, st.ring_worst);
            if (i == 230) {
                bell_stand = st.bell_deg;
                open_stand = open;
            }
            if (i == 410) {
                bell_run = st.bell_deg;
                open_run = open;
            }
        }
        // the skirt's bones are proper rotations of their own length
        check_pose(s, rest, pose, "the skirt");
    };
    std::vector<double> t1;
    std::vector<double> t2;
    double bs = 0.0;
    double br = 0.0;
    double os = 0.0;
    double orun = 0.0;
    double win = 0.0;
    double wring = 0.0;
    double wlen = 0.0;
    run(t1, bs, br, os, orun, win, wring, wlen);
    double bs2 = 0.0;
    double br2 = 0.0;
    double os2 = 0.0;
    double or2 = 0.0;
    double w2 = 0.0;
    double r2 = 0.0;
    double l2 = 0.0;
    run(t2, bs2, br2, os2, or2, w2, r2, l2);
    s.expect(t1 == t2, "the skirt's springs are deterministic (the same steps twice, the same numbers)");
    s.expect(std::fabs(bs - tun.bell_rest_deg) < 0.5 && std::fabs(br - (tun.bell_rest_deg + tun.bell_run_deg)) < 1.0,
             "the bell: " + f6(bs) + " deg standing, " + f6(br) + " deg at a run");
    s.expect(orun > os + 0.02, "at a run the hem stands further out (" + f6(os) + " -> " + f6(orun) + " m)");
    s.expect(wlen < 1.0e-6, "the skirt's bones keep their lengths (" + f6(wlen) + ")");
    s.expect(win > 0.97, "nothing of the skirt inside her thighs (closest " + f6(win) + " of the radius)");
    s.expect(wring < tun.ring_slack + 0.05, "the hem stays one bell: neighbours within their slack of the bell's spacing (worst " + f6(wring) + ")");
}

void test_hair_chain(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    if (rest.bones.empty()) return;
    // a braid of four bones hanging from the head down her back (made here: lale_r2_h1 has a bun, no free hair)
    const std::int32_t head = stdemo::body_bone(rest, "head");
    const BodyV3 h0 = rest.bones[static_cast<std::size_t>(head)].head;
    BodyRest br = rest;
    for (std::int32_t k = 0; k < 4; ++k) {
        stdemo::BodyBone b;
        b.name = "braid_0" + st::fmt_int(k + 1);
        b.parent = k == 0 ? head : static_cast<std::int32_t>(br.bones.size()) - 1;
        b.head = BodyV3{h0.x - 0.08, h0.y - 0.05 - 0.1 * static_cast<double>(k), h0.z};
        b.rot = stdemo::body_frame(BodyV3{0.0, -1.0, 0.0}, BodyV3{1.0, 0.0, 0.0});
        br.hair.bone[static_cast<std::size_t>(k)] = static_cast<std::int32_t>(br.bones.size());
        br.bones.push_back(b);
    }
    br.hair.count = 4;
    BodyPose pose;
    stdemo::body_solve(br, stand_at(br, 0.0), upright(), br.hip_h, br.ankle_h, pose);
    std::array<BodyV3, stdemo::figure_chain_points> chain = {};
    for (std::size_t k = 0; k < chain.size(); ++k) {   // the lab's braid thrown back and up, as in a run
        chain[k] = BodyV3{h0.x - 0.08 - 0.09 * static_cast<double>(k), h0.y - 0.05 - 0.04 * static_cast<double>(k), h0.z};
    }
    stdemo::body_hair_apply(br, chain, stdemo::figure_chain_points, pose);
    check_pose(s, br, pose, "the braid");
    double worst = 1.0;
    for (std::int32_t k = 0; k < 4; ++k) {
        const std::size_t b = static_cast<std::size_t>(br.hair.bone[static_cast<std::size_t>(k)]);
        const BodyV3 y{pose.rot[b].m[1], pose.rot[b].m[4], pose.rot[b].m[7]};
        const BodyV3 seg = sub(chain[static_cast<std::size_t>(k + 1)], chain[static_cast<std::size_t>(k)]);
        worst = std::fmin(worst, (y.x * seg.x + y.y * seg.y + y.z * seg.z) / len(seg));
    }
    s.expect(worst > 0.9999, "each braid bone lies along its segment of the lab's braid (worst cosine " + f6(worst) + ")");
    BodyPose plain;
    stdemo::body_solve(rest, stand_at(rest, 0.0), upright(), rest.hip_h, rest.ankle_h, plain);
    BodyPose b2 = plain;
    stdemo::body_hair_apply(rest, chain, stdemo::figure_chain_points, b2);
    bool same = true;
    for (std::size_t i = 0; i < plain.pos.size(); ++i) same = same && len(sub(plain.pos[i], b2.pos[i])) == 0.0;
    s.expect(rest.hair.count > 0 || same, "a figure without free hair passes through untouched");
}

// items 6-8 (the animator, r3_e): a coat open in front (chains only where there is cloth), its tails behind her at a run
void test_open_coat(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    if (rest.bones.empty()) return;
    if (!rest.skirt.present) add_test_skirt(rest);
    // drop the front chain: seven chains from 45 to 315 degrees, an opening in front
    BodyRest open = rest;
    for (std::size_t c = 0; c + 1 < 8; ++c) {
        open.skirt.bone[c] = rest.skirt.bone[c + 1];
        open.skirt.point[c] = rest.skirt.point[c + 1];
        open.skirt.angle_deg[c] = rest.skirt.angle_deg[c + 1];
    }
    open.skirt.count = 7;
    const stdemo::BodySkirtTuning tun;
    const double dt = static_cast<double>(st::body_step_dt);
    auto run = [&](std::vector<double>& trace, double& behind_stand, double& behind_run, double& worst_len) {
        stdemo::BodySkirt st;
        BodyPose pose;
        double x = 0.0;
        double v = 0.0;
        worst_len = 0.0;
        for (std::int32_t i = 0; i < 480; ++i) {
            const double want = i >= 240 ? 4.8 : 0.0;
            v += (want - v) * 0.05;
            x += v * dt;
            stdemo::body_solve(open, stand_at(open, x), upright(), open.hip_h, open.ankle_h, pose);
            stdemo::body_skirt_step(open, tun, v, false, dt, st, pose);
            double behind = 0.0;
            for (std::size_t c = 0; c < 7; ++c) {
                behind += (open.hip_mid.x + x - st.x[c][3].x) / 7.0;
                for (std::size_t j = 1; j <= 3; ++j) {
                    trace.push_back(st.x[c][j].x);
                    trace.push_back(st.x[c][j].z);
                    worst_len = std::fmax(worst_len, std::fabs(len(sub(st.x[c][j], st.x[c][j - 1])) -
                                                               len(sub(open.skirt.point[c][j], open.skirt.point[c][j - 1]))));
                }
            }
            if (i == 230) behind_stand = behind;
            if (i == 470) behind_run = behind;
        }
        check_pose(s, open, pose, "the open coat");
    };
    std::vector<double> t1;
    std::vector<double> t2;
    double bs = 0.0;
    double br = 0.0;
    double wl = 0.0;
    run(t1, bs, br, wl);
    double a = 0.0;
    double b = 0.0;
    double c = 0.0;
    run(t2, a, b, c);
    s.expect(t1 == t2, "the open coat's springs are deterministic");
    s.expect(wl < 1.0e-6, "the open coat's bones keep their lengths (" + f6(wl) + ")");
    s.expect(br > bs + 0.05, "at a run her tails fly behind her (the hem " + f6(bs) + " -> " + f6(br) + " m behind her hips)");
    // the figure of round 3 (pipeline/body/rest_r3_e.json, beside the test body's file): seven chains, a ponytail of two
    const std::size_t slash = g_rest_path.find_last_of('/');
    const std::string r3 = (slash == std::string::npos ? std::string() : g_rest_path.substr(0, slash + 1)) + "rest_r3_e.json";
    std::string text;
    if (read_file(r3, text)) {
        BodyRest e;
        std::vector<std::string> msgs;
        s.expect(stdemo::parse_body_rest(text, e, msgs), "rest_r3_e.json reads " + (msgs.empty() ? std::string() : msgs[0]));
        s.expect(e.skirt.present && e.skirt.count == 7 && e.hair.count == 2,
                 "r3_e: her open coat has seven chains (none in front) and her ponytail two bones (" + st::fmt_int(e.skirt.count) + ", " +
                     st::fmt_int(e.hair.count) + ")");
    }
}

// item 7: her hands, her free arm and her gaze, after the solve
void test_present(Suite& s) {
    BodyRest rest;
    s.expect(load_rest(rest), "the rest file reads");
    if (rest.bones.empty()) return;
    stdemo::FigureSkeleton sk = stand_at(rest, 0.0);
    // her left hand flung up to her mouth, her right on the pole
    const BodyV3 hd = rest.bones[static_cast<std::size_t>(stdemo::body_bone(rest, "head"))].head;
    sk.hand[0] = st::Vec3{static_cast<float>(hd.x + 0.10), static_cast<float>(hd.y + 0.02), static_cast<float>(hd.z + 0.03)};
    sk.on_pole = {false, true};
    BodyPose pose;
    stdemo::body_solve(rest, sk, upright(), rest.hip_h, rest.ankle_h, pose);
    const BodyPose before = pose;
    stdemo::BodyPresent in;
    in.look_at = BodyV3{hd.x + 1.0, hd.y + 1.0, hd.z};
    in.look_weight = 1.0;
    stdemo::body_present_apply(rest, sk, in, pose);
    check_pose(s, rest, pose, "hands, free arm and gaze");
    const std::int32_t hi = stdemo::body_bone(rest, "head");
    const BodyM3 dh = stdemo::body_delta(rest, pose, hi);
    const BodyV3 face{pose.pos[static_cast<std::size_t>(hi)].x + dh.m[0] * 0.09 + dh.m[1] * 0.07, pose.pos[static_cast<std::size_t>(hi)].y + dh.m[3] * 0.09 + dh.m[4] * 0.07,
                      pose.pos[static_cast<std::size_t>(hi)].z + dh.m[6] * 0.09 + dh.m[7] * 0.07};
    const BodyV3 wrist = pose.pos[static_cast<std::size_t>(rest.arm[0].c)];
    const BodyM3 db = stdemo::body_delta(rest, before, hi);
    const BodyV3 face0{before.pos[static_cast<std::size_t>(hi)].x + db.m[0] * 0.09 + db.m[1] * 0.07, before.pos[static_cast<std::size_t>(hi)].y + db.m[3] * 0.09 + db.m[4] * 0.07,
                       before.pos[static_cast<std::size_t>(hi)].z + db.m[6] * 0.09 + db.m[7] * 0.07};
    s.expect(len(sub(before.pos[static_cast<std::size_t>(rest.arm[0].c)], face0)) < in.face_clear &&
                 len(sub(wrist, face0)) > in.face_clear - 1.0e-6,
             "a free hand is kept off her face (" + f6(len(sub(before.pos[static_cast<std::size_t>(rest.arm[0].c)], face0))) + " -> " + f6(len(sub(wrist, face0))) + " m)");
    (void)face;
    // the head turned toward the point, at most look_most_deg
    auto fwd_of = [&](const BodyPose& p) {
        const BodyM3 d = stdemo::body_delta(rest, p, hi);
        return BodyV3{d.m[0], d.m[3], d.m[6]};
    };
    auto ang = [&](BodyV3 a, BodyV3 b) {
        const double c = (a.x * b.x + a.y * b.y + a.z * b.z) / (len(a) * len(b));
        return std::acos(c > 1.0 ? 1.0 : (c < -1.0 ? -1.0 : c)) * 180.0 / 3.14159265358979323846;
    };
    const BodyV3 to = sub(in.look_at, pose.pos[static_cast<std::size_t>(hi)]);
    const double a0 = ang(fwd_of(before), sub(in.look_at, before.pos[static_cast<std::size_t>(hi)]));
    const double a1 = ang(fwd_of(pose), to);
    s.expect(a1 < a0 - 20.0 && ang(fwd_of(before), fwd_of(pose)) <= in.look_most_deg + 1.0e-6,
             "her head turns onto the point (" + f6(a0) + " -> " + f6(a1) + " deg off it)");
    // the hand on the pole closes: its middle finger's tip comes toward the palm
    const std::int32_t m3 = stdemo::body_bone(rest, "middle_03_r");
    const std::int32_t m1 = stdemo::body_bone(rest, "middle_01_r");
    if (m3 >= 0 && m1 >= 0) {
        const double moved = len(sub(sub(pose.pos[static_cast<std::size_t>(m3)], pose.pos[static_cast<std::size_t>(m1)]),
                                     sub(before.pos[static_cast<std::size_t>(m3)], before.pos[static_cast<std::size_t>(m1)])));
        s.expect(moved > 0.01, "the hand on the pole curls its fingers (" + f6(moved) + " m)");
    }
    // nothing at all with everything off
    BodyPose same = before;
    stdemo::BodyPresent off;
    off.hands = false;
    off.free_arm = false;
    stdemo::body_present_apply(rest, sk, off, same);
    bool eq = true;
    for (std::size_t i = 0; i < same.pos.size(); ++i) eq = eq && len(sub(same.pos[i], before.pos[i])) == 0.0;
    s.expect(eq, "with hands, arm and gaze off the pose passes through untouched");
}

struct Test {
    const char* name;
    void (*fn)(Suite&);
};

}  // namespace

int main(int argc, char** argv) {
    std::string filter;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a(argv[i]);
        if (a == "--data" && i + 1 < argc) {
            g_data_dir = argv[++i];
        } else if (a == "--rest" && i + 1 < argc) {
            g_rest_path = argv[++i];
        } else if (a == "--poses" && i + 1 < argc) {
            g_poses_path = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    const Test tests[] = {
        {"rest_and_measures", test_rest_and_measures},
        {"reference_poses", test_reference_poses},
        {"rest_in_rest_out", test_rest_in_rest_out},
        {"lab_frames_and_her_measures", test_lab_frames_and_her_measures},
        {"skirt_springs", test_skirt_springs},
        {"hair_chain", test_hair_chain},
        {"open_coat", test_open_coat},
        {"present", test_present},
    };
    Suite s;
    std::int32_t run = 0;
    for (const Test& t : tests) {
        if (!filter.empty() && std::string_view(t.name).find(filter) == std::string_view::npos) continue;
        s.test = t.name;
        const std::int32_t before = s.fails;
        t.fn(s);
        out(std::string(s.fails == before ? "  ok   " : "  FAIL ") + t.name + "\n");
        ++run;
    }
    out(std::string("body ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run) + " tests, " + st::fmt_int(s.checks) + " checks, " +
        st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
