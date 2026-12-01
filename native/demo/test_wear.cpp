// test_wear.cpp - body stage 2: the figure the game wears (st_lab_wear.h) and the pose the lab hands the shell.
//
//   wear_tests --data <Content/Sunturn/Data> --repo <repository root> --test-rest <pipeline/body/rest_h1.json>
//
// - the data file (Data/body.json) names a figure whose rest file is in Data, byte-equal to the one Blender wrote
//   (pipeline/body/rest_<tag>.json), and whose sidecar (SourceAssets/bodies/<asset>.asset.json) lists exactly its bones
//   and both routes, each file there with its bytes;
// - the world view's bones are, step for step, what the solve, the coat's springs and the braid give for the lab's
//   figure (the calls of feel_tool dump-bones, made here apart from the lab): her figure (no skirt, no braid) and the
//   test body h1 (a skirt of 24 bones: the springs' state carried across every step, a hit-stop included);
// - the fallback: with her mesh not imported (or no data file) the lab is exactly the lab of before: its pose's parts,
//   its world view and its digest equal those of a lab never given a body, step for step, and the view lists no bone;
//   a body worn and then taken away gives pass O's measures back;
// - nothing moves the rule: the four records replay to their four digests with her body worn;
// - with her body worn the shell keeps, of the lab's pose, exactly the pole's parts (the figure's ids 36..42);
// - the limits: a rest file over lab_body_max_bones is refused and changes nothing; the budgets are printed.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_json.h"
#include "Core/st_str.h"
#include "st_feel_lab.h"
#include "st_lab_body.h"
#include "st_lab_figure.h"
#include "st_lab_wear.h"

namespace {

std::string g_data_dir;
std::string g_repo;
std::string g_test_rest;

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

std::string f4(double v) {
    return st::fmt_fixed(v, 4);
}

bool load_wear(stdemo::LabWear& wear, std::string& rest_text) {
    std::string text;
    std::vector<std::string> msgs;
    if (!read_file(g_data_dir + "/body.json", text) || !stdemo::parse_lab_wear(text, wear, msgs)) return false;
    return read_file(g_data_dir + "/" + wear.rest, rest_text);
}

bool parse_rest(const std::string& text, stdemo::BodyRest& rest) {
    std::vector<std::string> msgs;
    return stdemo::parse_body_rest(text, rest, msgs);
}

void init_lab(stdemo::FeelLab& lab) {
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
}

const char* const records[4] = {"feel_playthrough_A_replay.txt", "feel_playthrough_B_replay.txt", "feel_playthrough_goal_replay.txt",
                                "feel_playthrough_breath_replay.txt"};
// Re-pinned once by the rework of 2026-12-01 (REWORK_2026_12.md 1.2, ruling 1: the v1.0 sprint's ungated body change and
// the rework's movement pass; the scripts re-authored, the records written again; the reasons beside the pins in
// native/demo/Makefile). Pass J's: 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753.
const char* const record_digests[4] = {"d7c27cca8c3a693b", "49e19c47460284cd", "3b3a1a6e86e4e6de", "a497135f402f0e0f"};

bool load_record(const std::string& name, stdemo::FeelRecord& record) {
    std::string text;
    stdemo::ReplayError err;
    return read_file(g_data_dir + "/" + name, text) && stdemo::parse_feel_record(text, record, err);
}

std::string hex(std::uint64_t v) {
    const char* digits = "0123456789abcdef";
    std::string s(16, '0');
    for (std::int32_t i = 15; i >= 0; --i) {
        s[static_cast<std::size_t>(i)] = digits[v & 15u];
        v >>= 4u;
    }
    return s;
}

// ---- 1. the data file, the rest file and the sidecar ----
void test_data_file(Suite& s) {
    stdemo::LabWear wear;
    std::string rest_text;
    s.expect(load_wear(wear, rest_text), "Data/body.json and the rest file it names read");
    s.expect(wear.tag == "r3_e", "the game wears r3_e (tag " + wear.tag + ")");
    s.expect(wear.asset == "body_" + wear.tag, "the asset is body_<tag> (" + wear.asset + ")");
    std::string source;
    s.expect(!wear.rest_source.empty() && read_file(g_repo + "/" + wear.rest_source, source), "the rest file Blender wrote reads: " + wear.rest_source);
    s.expect(!source.empty() && source == rest_text, "Data/" + wear.rest + " is a byte copy of " + wear.rest_source + " (" +
                                                       st::fmt_int(static_cast<std::int64_t>(rest_text.size())) + " / " +
                                                       st::fmt_int(static_cast<std::int64_t>(source.size())) + " bytes)");
    stdemo::BodyRest rest;
    s.expect(parse_rest(rest_text, rest), "her rest file parses (every bone the solve drives is there)");
    const std::string bodies = g_repo + "/Sunturn/SourceAssets/bodies/";
    std::string sc_text;
    s.expect(read_file(bodies + wear.asset + ".asset.json", sc_text), "her sidecar " + wear.asset + ".asset.json reads");
    st::json::Value sc;
    st::json::ParseError pe;
    s.expect(st::json::parse(sc_text, sc, pe) && sc.is_object(), "the sidecar parses");
    if (!sc.is_object()) return;
    const st::json::Value* fmt = sc.find("format");
    const st::json::Value* aid = sc.find("assetId");
    const st::json::Value* tag = sc.find("tag");
    s.expect(fmt != nullptr && fmt->as_string() == "cozykit-body/1", "the sidecar's format is cozykit-body/1");
    s.expect(aid != nullptr && aid->as_string() == wear.asset, "the sidecar's assetId is the data file's asset");
    s.expect(tag != nullptr && tag->as_string() == wear.tag, "the sidecar's tag is the data file's tag");
    const st::json::Value* bones = sc.find("bones");
    bool same = bones != nullptr && bones->is_array() && bones->size() == rest.bones.size();
    for (std::size_t i = 0; same && i < rest.bones.size(); ++i) {
        const st::json::Value* n = bones->at(i).find("name");
        same = n != nullptr && n->as_string() == rest.bones[i].name;
    }
    s.expect(same, "the sidecar lists exactly the rest file's " + st::fmt_int(static_cast<std::int64_t>(rest.bones.size())) + " bones, in order");
    const st::json::Value* routes = sc.find("routes");
    std::vector<std::string> names;
    for (std::size_t i = 0; routes != nullptr && i < routes->size(); ++i) {
        const st::json::Value* r = routes->at(i).find("route");
        const st::json::Value* f = routes->at(i).find("file");
        const st::json::Value* b = routes->at(i).find("bytes");
        if (r == nullptr || f == nullptr || b == nullptr) continue;
        names.emplace_back(r->as_string());
        std::string bytes;
        s.expect(read_file(bodies + std::string(f->as_string()), bytes), "route " + std::string(r->as_string()) + ": its file is there");
        s.expect(static_cast<double>(bytes.size()) == b->as_double(-1.0), "route " + std::string(r->as_string()) + ": its bytes are the sidecar's");
    }
    s.expect(names == std::vector<std::string>{"fbx", "glb"}, "both routes shipped, the FBX first");
}

// ---- 2. the world view's bones = the solve, the springs and the braid for the same step ----
struct Reference {
    stdemo::BodyPose pose;
    stdemo::BodySkirt skirt;
    stdemo::BodySkirtTuning tuning;
};

// The calls of feel_tool dump-bones (native/demo/feel_tool_body.cpp), made apart from the lab.
void reference_step(const stdemo::FeelLab& lab, const stdemo::BodyRest& rest, Reference& r, bool springs) {
    const stdemo::LabFigure& fig = lab.figure();
    const stdemo::FigureSkeleton& sk = fig.skeleton();
    const stdemo::FigureMeasures ms = fig.measures();
    stdemo::body_solve(rest, sk, stdemo::body_frames_exact(sk, fig.frames()), static_cast<double>(ms.leg()), static_cast<double>(ms.ankle_h), r.pose);
    if (springs) {
        const bool air = lab.body().phase == st::BodyPhase::Airborne;
        stdemo::body_skirt_step(rest, r.tuning, std::fabs(static_cast<double>(lab.body().vel.x)), air, static_cast<double>(st::body_step_dt), r.skirt,
                                r.pose);
    }
    const stdemo::FigureChain& br = fig.braid();
    std::array<stdemo::BodyV3, stdemo::figure_chain_points> chain = {};
    for (std::size_t k = 0; k < chain.size(); ++k) {
        chain[k] = stdemo::BodyV3{static_cast<double>(br.p[k].x), static_cast<double>(br.p[k].y) + r.pose.drop, static_cast<double>(br.z)};
    }
    stdemo::body_hair_apply(rest, chain, br.ready ? stdemo::figure_chain_points : 0, r.pose);
}

std::int32_t view_mismatch(const stdemo::LabWorldView& v, const stdemo::BodyRest& rest, const Reference& r) {
    if (v.body.count != static_cast<std::int32_t>(rest.bones.size())) return 1000;
    std::int32_t bad = 0;
    const stdemo::BodyV3 p = r.pose.pos[static_cast<std::size_t>(rest.pelvis)];
    if (v.body.pelvis.x != static_cast<float>(p.x) || v.body.pelvis.y != static_cast<float>(p.y) || v.body.pelvis.z != static_cast<float>(p.z)) ++bad;
    for (std::size_t i = 0; i < rest.bones.size(); ++i) {
        const stdemo::BodyQuat q = stdemo::body_quat(stdemo::body_delta(rest, r.pose, static_cast<std::int32_t>(i)));
        const std::array<float, 4>& d = v.body.delta[i];
        if (d[0] != static_cast<float>(q.w) || d[1] != static_cast<float>(q.x) || d[2] != static_cast<float>(q.y) || d[3] != static_cast<float>(q.z)) ++bad;
    }
    return bad;
}

// One bone in Unreal's axes (Unreal = 100 (x, -z, y); a rotation's quaternion axis likewise), for the log.
std::string unreal_line(const stdemo::BodyRest& rest, const stdemo::BodyPose& pose, std::string_view name) {
    const std::int32_t b = stdemo::body_bone(rest, name);
    if (b < 0) return std::string(name) + ": absent";
    stdemo::BodyV3 pu;
    stdemo::BodyM3 ru;
    stdemo::body_to_unreal(pose.pos[static_cast<std::size_t>(b)], stdemo::body_delta(rest, pose, b), pu, ru);
    const stdemo::BodyQuat q = stdemo::body_quat(ru);
    return std::string(name) + " at (" + f4(pu.x) + ", " + f4(pu.y) + ", " + f4(pu.z) + ") cm, change from rest (w, x, y, z) (" + f4(q.w) + ", " +
           f4(q.x) + ", " + f4(q.y) + ", " + f4(q.z) + ")";
}

void view_equals_solve_for(Suite& s, const stdemo::BodyRest& rest, const std::string& label) {
    stdemo::FeelRecord record;
    s.expect(load_record(records[3], record), "the showpiece record reads");
    stdemo::FeelLab lab;
    init_lab(lab);
    std::string why;
    s.expect(lab.set_body(&rest, why), label + ": the lab wears the body (" + why + ")");
    stdemo::FeelReplay rp;
    s.expect(rp.begin(record, lab, 0.0f, why), label + ": the showpiece begins (" + why + ")");
    Reference ref;
    stdemo::LabWorldView v;
    std::int32_t step = 0;
    std::int32_t bad_steps = 0;
    std::int32_t frozen = 0;
    std::int32_t first_bad = -1;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        ++step;
        reference_step(lab, rest, ref, true);
        lab.world_view(v);
        if (lab.frozen()) ++frozen;
        if (view_mismatch(v, rest, ref) != 0) {
            ++bad_steps;
            if (first_bad < 0) first_bad = step;
        }
        if (step == 126) {
            out("    [" + label + "] step 126: pelvis (" + f4(static_cast<double>(v.body.pelvis.x)) + ", " + f4(static_cast<double>(v.body.pelvis.y)) +
                ", " + f4(static_cast<double>(v.body.pelvis.z)) + ") m; " + unreal_line(rest, ref.pose, "hand_r") + "\n");
        }
    }
    s.expect(step > 3000, label + ": the showpiece ran (" + st::fmt_int(step) + " steps)");
    s.expect(frozen > 0, label + ": the showpiece has hit-stop steps (" + st::fmt_int(frozen) + ")");
    s.expect(bad_steps == 0, label + ": the world view's bones equal the solve's every step (" + st::fmt_int(bad_steps) + " steps differ, the first " +
                                 st::fmt_int(first_bad) + ")");
    s.expect(rp.finish(lab), label + ": the showpiece ends on its digest with the body worn");
}

void test_view_equals_solve(Suite& s) {
    stdemo::LabWear wear;
    std::string text;
    stdemo::BodyRest hers;
    s.expect(load_wear(wear, text) && parse_rest(text, hers), "her rest file");
    view_equals_solve_for(s, hers, wear.tag);
    std::string h1_text;
    stdemo::BodyRest h1;
    s.expect(read_file(g_test_rest, h1_text) && parse_rest(h1_text, h1) && h1.skirt.present, "the test body h1 with its skirt");
    view_equals_solve_for(s, h1, "h1 (skirt springs)");
}

// ---- 3. the fallback: exactly the lab of before ----
bool same_part(const stdemo::LabPart& a, const stdemo::LabPart& b) {
    return a.id == b.id && a.shape == b.shape && a.tint == b.tint && a.kit == b.kit && a.base.x == b.base.x && a.base.y == b.base.y &&
           a.base.z == b.base.z && a.size.x == b.size.x && a.size.y == b.size.y && a.size.z == b.size.z && a.roll_deg == b.roll_deg;
}

bool same_view(const stdemo::FeelLab& a, const stdemo::FeelLab& b, stdemo::LabWorldView& va, stdemo::LabWorldView& vb) {
    if (a.pose().count != b.pose().count) return false;
    for (std::int32_t i = 0; i < a.pose().count; ++i) {
        if (!same_part(a.pose().parts[static_cast<std::size_t>(i)], b.pose().parts[static_cast<std::size_t>(i)])) return false;
    }
    a.world_view(va);
    b.world_view(vb);
    if (va.part_count != vb.part_count || va.glow_count != vb.glow_count || va.light_count != vb.light_count || va.body.count != 0 || vb.body.count != 0) {
        return false;
    }
    for (std::int32_t i = 0; i < va.part_count; ++i) {
        if (!same_part(va.parts[static_cast<std::size_t>(i)], vb.parts[static_cast<std::size_t>(i)])) return false;
    }
    for (std::int32_t i = 0; i < va.glow_count; ++i) {
        const stdemo::LabGlow& g = va.glows[static_cast<std::size_t>(i)];
        const stdemo::LabGlow& h = vb.glows[static_cast<std::size_t>(i)];
        if (g.id != h.id || g.pos.x != h.pos.x || g.pos.y != h.pos.y || g.pos.z != h.pos.z || g.size != h.size || g.intensity != h.intensity) return false;
    }
    return true;
}

bool default_measures(const stdemo::FeelLab& lab) {
    const stdemo::FigureMeasures d;
    const stdemo::FigureMeasures& m = lab.figure().measures();
    return std::memcmp(&d, &m, sizeof d) == 0;
}

void test_fallback(Suite& s) {
    stdemo::LabWear wear;
    std::string text;
    s.expect(load_wear(wear, text), "the data file");
    for (std::int32_t mode = 0; mode < 3; ++mode) {
        // 0: her mesh not imported; 1: no data file; 2: worn first, then her mesh gone (F5 after a failed import)
        const std::string label = mode == 0 ? "mesh missing" : (mode == 1 ? "no data file" : "worn, then the mesh gone");
        stdemo::FeelRecord record;
        s.expect(load_record(records[0], record), "record A reads");
        stdemo::FeelLab before;
        stdemo::FeelLab lab;
        init_lab(before);
        init_lab(lab);
        std::vector<std::string> msgs;
        if (mode == 2) {
            s.expect(stdemo::lab_wear_body(lab, true, wear, text, true, msgs), label + ": worn first");
            s.expect(!default_measures(lab), label + ": her measures in the lab while worn");
        }
        const bool worn = stdemo::lab_wear_body(lab, mode != 1, wear, text, false, msgs);
        s.expect(!worn && !lab.has_body(), label + ": not worn");
        s.expect(default_measures(lab), label + ": pass O's measures");
        s.expect(!msgs.empty() && msgs.back().find("the capsule figure, pass O's measures") != std::string::npos, label + ": the log says why");
        stdemo::FeelReplay ra;
        stdemo::FeelReplay rb;
        std::string why;
        s.expect(ra.begin(record, before, 0.0f, why) && rb.begin(record, lab, 0.0f, why), label + ": record A begins on both");
        stdemo::LabWorldView va;
        stdemo::LabWorldView vb;
        std::int32_t differ = 0;
        std::int32_t steps = 0;
        while (!ra.finished() && !rb.finished()) {
            ra.step(before, nullptr);
            rb.step(lab, nullptr);
            ++steps;
            if (!same_view(before, lab, va, vb) || stdemo::lab_digest(before) != stdemo::lab_digest(lab)) ++differ;
        }
        s.expect(steps > 100 && differ == 0, label + ": pose parts, world view and digest equal a lab never given a body, every step (" +
                                                 st::fmt_int(differ) + " of " + st::fmt_int(steps) + " differ)");
    }
    // the parse refuses what is not the data file
    stdemo::LabWear w;
    std::vector<std::string> msgs;
    s.expect(!stdemo::parse_lab_wear("{\"format\": \"sunturn-body/1\", \"tag\": \"x\"}", w, msgs), "a data file without asset and rest is refused");
    s.expect(!stdemo::parse_lab_wear("[1]", w, msgs), "not an object: refused");
    // a broken rest file: not worn, pass O's measures
    stdemo::FeelLab lab;
    init_lab(lab);
    s.expect(!stdemo::lab_wear_body(lab, true, wear, "{\"bones\": []}", true, msgs) && !lab.has_body() && default_measures(lab),
             "a broken rest file: not worn, pass O's measures");
}

// ---- 4. nothing moves the rule: the four digests with her body worn ----
void test_digests_with_body(Suite& s) {
    stdemo::LabWear wear;
    std::string text;
    s.expect(load_wear(wear, text), "the data file");
    for (std::size_t r = 0; r < 4; ++r) {
        stdemo::FeelRecord record;
        s.expect(load_record(records[r], record), std::string(records[r]) + " reads");
        stdemo::FeelLab lab;
        init_lab(lab);
        std::vector<std::string> msgs;
        s.expect(stdemo::lab_wear_body(lab, true, wear, text, true, msgs), "worn");
        stdemo::FeelReplay rp;
        std::string why;
        s.expect(rp.begin(record, lab, 0.0f, why), std::string(records[r]) + " begins");
        while (!rp.finished()) rp.step(lab, nullptr);
        const bool ok = rp.finish(lab);
        const std::string d = hex(stdemo::lab_digest(lab));
        s.expect(ok && d == record_digests[r], std::string(records[r]) + ": " + d + " (expected " + record_digests[r] + ")");
    }
}

// ---- 5. the pole's parts are what the shell keeps of the lab's pose ----
void test_parts_with_body(Suite& s) {
    stdemo::LabWear wear;
    std::string text;
    s.expect(load_wear(wear, text), "the data file");
    stdemo::FeelRecord record;
    s.expect(load_record(records[3], record), "the showpiece reads");
    stdemo::FeelLab lab;
    init_lab(lab);
    std::vector<std::string> msgs;
    s.expect(stdemo::lab_wear_body(lab, true, wear, text, true, msgs), "worn");
    stdemo::FeelReplay rp;
    std::string why;
    s.expect(rp.begin(record, lab, 0.0f, why), "begins");
    std::int32_t wrong = 0;
    std::int32_t kept_max = 0;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        std::int32_t kept = 0;
        for (std::int32_t i = 0; i < lab.pose().count; ++i) {
            const stdemo::LabPart& p = lab.pose().parts[static_cast<std::size_t>(i)];
            const bool pole_id = p.id >= stdemo::figure_part_pole && p.id < stdemo::figure_part_count;
            if (stdemo::lab_part_drawn_with_body(p) != pole_id) ++wrong;
            if (stdemo::lab_part_drawn_with_body(p)) ++kept;
        }
        kept_max = st::max_of(kept_max, kept);
    }
    s.expect(wrong == 0, "the parts the shell keeps with the body are exactly the pole's (ids 36..42), every step (" + st::fmt_int(wrong) + " wrong)");
    s.expect(kept_max == stdemo::figure_part_count - stdemo::figure_part_pole, "all seven of the pole's parts are kept");
}

// ---- 6. limits and budgets ----
void test_limits(Suite& s) {
    stdemo::LabWear wear;
    std::string text;
    stdemo::BodyRest hers;
    s.expect(load_wear(wear, text) && parse_rest(text, hers), "her rest file");
    stdemo::BodyRest big = hers;
    while (big.bones.size() <= static_cast<std::size_t>(stdemo::lab_body_max_bones)) {
        stdemo::BodyBone b = big.bones.back();
        b.name += "_x";
        b.parent = static_cast<std::int32_t>(big.bones.size()) - 1;
        big.bones.push_back(b);
    }
    stdemo::FeelLab lab;
    init_lab(lab);
    std::string why;
    s.expect(!lab.set_body(&big, why) && !lab.has_body() && default_measures(lab), "a rest file over lab_body_max_bones is refused, nothing changed (" + why + ")");
    // the budgets over the showpiece with her body worn
    stdemo::FeelRecord record;
    s.expect(load_record(records[3], record), "the showpiece reads");
    s.expect(lab.set_body(&hers, why), "worn");
    stdemo::FeelReplay rp;
    s.expect(rp.begin(record, lab, 0.0f, why), "begins");
    stdemo::LabWorldView v;
    std::int32_t parts = 0;
    std::int32_t glows = 0;
    std::int32_t lights = 0;
    std::int32_t bones = 0;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        lab.world_view(v);
        parts = st::max_of(parts, v.part_count);
        glows = st::max_of(glows, v.glow_count);
        lights = st::max_of(lights, v.light_count);
        bones = st::max_of(bones, v.body.count);
    }
    s.expect(bones == static_cast<std::int32_t>(hers.bones.size()) && bones <= stdemo::lab_body_max_bones, "the bones listed are hers, within the limit");
    out("    budgets over the showpiece with her body: world parts " + st::fmt_int(parts) + " / " + st::fmt_int(stdemo::lab_max_world_parts) + ", glows " +
        st::fmt_int(glows) + " / " + st::fmt_int(stdemo::lab_max_glows) + ", lights " + st::fmt_int(lights) + " / " + st::fmt_int(stdemo::lab_max_lights) +
        ", body bones " + st::fmt_int(bones) + " / " + st::fmt_int(stdemo::lab_body_max_bones) + "; sizeof LabWorldView " +
        st::fmt_int(static_cast<std::int64_t>(sizeof(stdemo::LabWorldView))) + " B (LabBodyView " +
        st::fmt_int(static_cast<std::int64_t>(sizeof(stdemo::LabBodyView))) + " B), sizeof FeelLab " +
        st::fmt_int(static_cast<std::int64_t>(sizeof(stdemo::FeelLab))) + " B\n");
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
        } else if (a == "--repo" && i + 1 < argc) {
            g_repo = argv[++i];
        } else if (a == "--test-rest" && i + 1 < argc) {
            g_test_rest = argv[++i];
        } else {
            filter = std::string(a);
        }
    }
    const Test tests[] = {
        {"data_file", test_data_file},
        {"view_equals_solve", test_view_equals_solve},
        {"fallback", test_fallback},
        {"digests_with_body", test_digests_with_body},
        {"parts_with_body", test_parts_with_body},
        {"limits", test_limits},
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
    out(std::string("wear ") + (s.fails == 0 ? "PASS" : "FAIL") + ": " + st::fmt_int(run) + " tests, " + st::fmt_int(s.checks) + " checks, " +
        st::fmt_int(s.fails) + " failures\n");
    return s.fails == 0 ? 0 : 1;
}
