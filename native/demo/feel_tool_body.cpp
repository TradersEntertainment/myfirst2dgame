// feel_tool_body.cpp - body stage 1: the heroine's skinned body in feel_tool (registered in feel_tool.cpp by two lines).
//
//   feel_tool dump-bones <record> --from <step> --to <step> [--every n] [--body <rest.json>] [--lab body|passO]
//                        [--style on|off] [--frames exact|derived]
//       replays a record exactly as dump-breath does and writes, for every n-th step, every bone of the figure as the
//       game poses it (st_lab_body.h: the C++ twin of pipeline/body/solve.py): world head, world rotation and change
//       from rest (quaternions w, x, y, z), the coat skirt from its springs (stepped on every lab step, a freeze
//       included), a free braid from the lab's braid; plus the pelvis' lowering and each limb's shortfall, the
//       camera, the pole as the lab draws it and the lights of the lit lamps. --lab passO keeps the lab's own figure
//       (pass O's measures: the "before" numbers); by default the lab takes the figure's measures from --body.
//       The Blender strips are driven by this dump only (pipeline/body/pose_cells.py, native/demo/draw_body.py).
//   --body <rest.json> on dump-breath and figure-measures: the lab's figure takes that figure's measures.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_body.h"
#include "Core/st_feel.h"
#include "Core/st_str.h"
#include "st_feel_lab.h"
#include "st_lab_body.h"

namespace {

bool read_text(const std::string& path, std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    text.clear();
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return true;
}

std::string arg_of(int argc, char** argv, const char* key, const char* fallback) {
    for (int i = 2; i + 1 < argc; ++i) {
        if (std::string_view(argv[i]) == key) return argv[i + 1];
    }
    return fallback;
}

std::string n5(double v) {
    return st::fmt_num(v, 5);
}

std::string n5f(float v) {
    return n5(static_cast<double>(v));
}

bool load_rest(const std::string& path, stdemo::BodyRest& rest) {
    std::string text;
    std::vector<std::string> msgs;
    if (!read_text(path, text)) {
        std::fprintf(stderr, "feel_tool: cannot read the figure's rest file %s\n", path.c_str());
        return false;
    }
    if (!stdemo::parse_body_rest(text, rest, msgs)) {
        for (const std::string& m : msgs) std::fprintf(stderr, "feel_tool: %s: %s\n", path.c_str(), m.c_str());
        return false;
    }
    return true;
}

}  // namespace

// --body <rest.json> given: the lab's figure takes that figure's measures. False only when the file is broken.
bool body_arg(stdemo::FeelLab& lab, int argc, char** argv) {
    const std::string path = arg_of(argc, argv, "--body", "");
    if (path.empty()) return true;
    stdemo::BodyRest rest;
    if (!load_rest(path, rest)) return false;
    lab.set_figure_measures(stdemo::figure_measures_of(rest));
    return true;
}

int cmd_dump_bones(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: feel_tool dump-bones <record> --from <step> --to <step> [--every n] [--body <rest.json>] "
                             "[--lab body|passO] [--style on|off] [--frames exact|derived]\n");
        return 2;
    }
    std::string rtext;
    stdemo::FeelRecord record;
    stdemo::ReplayError err;
    if (!read_text(argv[2], rtext) || !stdemo::parse_feel_record(rtext, record, err)) {
        std::fprintf(stderr, "feel_tool: could not read the record %s\n", argv[2]);
        return 2;
    }
    const std::string rest_path = arg_of(argc, argv, "--body", "../../pipeline/body/rest_h1.json");
    stdemo::BodyRest rest;
    if (!load_rest(rest_path, rest)) return 2;
    const std::int32_t from = std::atoi(arg_of(argc, argv, "--from", "0").c_str());
    const std::int32_t to = std::atoi(arg_of(argc, argv, "--to", "0").c_str());
    const std::int32_t every = st::max_of(std::atoi(arg_of(argc, argv, "--every", "1").c_str()), 1);
    const bool own = arg_of(argc, argv, "--lab", "body") != "passO";
    const bool exact = arg_of(argc, argv, "--frames", "exact") != "derived";
    const bool on = arg_of(argc, argv, "--style", "on") != "off";
    stdemo::FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    lab.set_breath_style(on ? stdemo::LabBreathStyle::On : stdemo::LabBreathStyle::Off);
    lab.set_breath_camera(false);
    if (own) lab.set_figure_measures(stdemo::figure_measures_of(rest));
    const stdemo::FigureMeasures ms = lab.figure().measures();
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(record, lab, 0.0f, why)) {
        std::fprintf(stderr, "feel_tool: replay refused: %s\n", why.c_str());
        return 1;
    }
    std::string s = "{\"body\": \"" + rest_path + "\", \"lab\": \"" + (own ? "body" : "passO") + "\", \"frames_from\": \"" +
                    (exact ? "exact" : "derived") + "\", \"lab_leg\": " + n5f(ms.leg()) + ", \"lab_ankle\": " + n5f(ms.ankle_h) +
                    ", \"skirt\": " + (rest.skirt.present ? "true" : "false") + ", \"hair\": " + st::fmt_int(rest.hair.count) + ", \"names\": [";
    for (std::size_t i = 0; i < rest.bones.size(); ++i) s += std::string(i ? ", " : "") + "\"" + rest.bones[i].name + "\"";
    s += "], \"frames\": [";
    bool first = true;
    std::int32_t step = 0;
    stdemo::BodyPose pose;
    stdemo::BodySkirt skirt;
    stdemo::BodySkirtTuning tuning;
    const std::string sk_parts = arg_of(argc, argv, "--skirt", "all");   // all | springs | ring | thighs (for looking)
    tuning.ring = sk_parts == "all" || sk_parts == "ring";
    tuning.thighs = sk_parts == "all" || sk_parts == "thighs";
    stdemo::LabWorldView wv;
    stdemo::BodyPresent present;
    double look_w = 0.0;
    const double dt = static_cast<double>(st::body_step_dt);
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        ++step;
        const stdemo::LabFigure& fig = lab.figure();
        const stdemo::FigureSkeleton& sk = fig.skeleton();
        const stdemo::BodyFrames fr = exact ? stdemo::body_frames_exact(sk, fig.frames()) : stdemo::body_frames_derived(sk);
        stdemo::body_solve(rest, sk, fr, static_cast<double>(ms.leg()), static_cast<double>(ms.ankle_h), pose);
        const bool air = lab.body().phase == st::BodyPhase::Airborne;
        const double speed = std::fabs(static_cast<double>(lab.body().vel.x));
        stdemo::body_skirt_step(rest, tuning, speed, air, dt, skirt, pose);
        // her hands, her free arm and her gaze (item 7): from the snap to the contact her head is on the point (the
        // pole's lit end, which the lab puts on it), eased in quickly and out slowly
        {
            const bool striking = lab.strike().phase == st::StrikePhase::Sweep && (fig.pole_aimed() || fig.snap_step());
            look_w += ((striking ? 1.0 : 0.0) - look_w) * (striking ? 0.35 : 0.08);
            present.look_weight = look_w;
            present.look_at = stdemo::BodyV3{static_cast<double>(sk.pole_tip.x), static_cast<double>(sk.pole_tip.y) + pose.drop, static_cast<double>(sk.pole_tip.z)};
            if (arg_of(argc, argv, "--present", "on") != "off") stdemo::body_present_apply(rest, sk, present, pose);
        }
        const stdemo::FigureChain& br = fig.braid();
        std::array<stdemo::BodyV3, stdemo::figure_chain_points> chain = {};
        for (std::size_t k = 0; k < chain.size(); ++k) {
            chain[k] = stdemo::BodyV3{static_cast<double>(br.p[k].x), static_cast<double>(br.p[k].y) + pose.drop, static_cast<double>(br.z)};
        }
        stdemo::body_hair_apply(rest, chain, br.ready ? stdemo::figure_chain_points : 0, pose);
        if (step < from || step > to || (step - from) % every != 0) continue;
        const stdemo::LabCameraView& c = lab.camera();
        lab.world_view(wv);
        s += std::string(first ? "\n" : ",\n") + "{\"step\": " + st::fmt_int(step) + ", \"frozen\": " + st::fmt_int(lab.feedback_out().frozen ? 1 : 0) +
             ", \"air\": " + st::fmt_int(air ? 1 : 0) + ", \"speed\": " + n5(speed) + ", \"cam\": [" + n5f(c.pos.x) + ", " + n5f(c.pos.y) + ", " +
             n5f(c.pos.z) + ", " + n5f(c.target.x) + ", " + n5f(c.target.y) + ", " + n5f(c.target.z) + ", " + n5f(c.fov_v) + "]";
        first = false;
        s += ", \"drop\": " + n5(pose.drop) + ", \"short\": [" + n5(pose.short_leg[0]) + ", " + n5(pose.short_leg[1]) + ", " + n5(pose.short_arm[0]) +
             ", " + n5(pose.short_arm[1]) + "], \"bell_deg\": " + n5(skirt.bell_deg);
        auto p3 = [&](st::Vec3 v) { return "[" + n5f(v.x) + ", " + n5f(v.y) + ", " + n5f(v.z) + "]"; };
        s += ", \"lab\": {\"pelvis\": " + p3(sk.pelvis) + ", \"shoulder\": [" + p3(sk.shoulder[0]) + ", " + p3(sk.shoulder[1]) + "], \"hand\": [" +
             p3(sk.hand[0]) + ", " + p3(sk.hand[1]) + "], \"grip\": [" + p3(sk.grip[0]) + ", " + p3(sk.grip[1]) + "], \"on_pole\": [" +
             st::fmt_int(sk.on_pole[0] ? 1 : 0) + ", " + st::fmt_int(sk.on_pole[1] ? 1 : 0) + "], \"ankle\": [" + p3(sk.ankle[0]) + ", " + p3(sk.ankle[1]) +
             "], \"head\": " + p3(sk.head) + ", \"pole_foot\": " + p3(sk.pole_foot) + ", \"pole_tip\": " + p3(sk.pole_tip) + "}";
        s += ", \"lights\": [";
        for (std::int32_t k = 0; k < wv.light_count; ++k) {
            const stdemo::LabLight& l = wv.lights[static_cast<std::size_t>(k)];
            s += std::string(k ? ", " : "") + "[" + n5f(l.pos.x) + ", " + n5f(l.pos.y) + ", " + n5f(l.pos.z) + ", " + n5f(l.r) + ", " + n5f(l.g) + ", " +
                 n5f(l.b) + ", " + n5f(l.candela) + ", " + n5f(l.radius) + "]";
        }
        // the pole as the lab draws it (pass O: up to four parts along its bow); each end's depth along the skeleton's
        // pole line (a part's own z is a drawing layer), lowered with her (drop: 0 when the lab has her measures)
        s += "], \"pole\": [";
        const stdemo::LabPose& lp = lab.pose();
        const st::Vec3 pa = sk.pole_foot;
        const st::Vec3 pb = sk.pole_tip;
        const float abx = pb.x - pa.x;
        const float aby = pb.y - pa.y;
        const float ab2 = st::max_of(abx * abx + aby * aby, 1.0e-9f);
        bool p0 = true;
        auto end3 = [&](float x, float y) {
            float t = ((x - pa.x) * abx + (y - pa.y) * aby) / ab2;
            t = st::clamp01(t);
            return "[" + n5f(x) + ", " + n5(static_cast<double>(y) + pose.drop) + ", " + n5f(pa.z + (pb.z - pa.z) * t) + "]";
        };
        for (std::int32_t k = 0; k < lp.count; ++k) {
            const stdemo::LabPart& q = lp.parts[static_cast<std::size_t>(k)];
            if (q.tint != stdemo::LabTint::Pole || q.shape != stdemo::LabShape::Cylinder) continue;
            const float r = q.roll_deg * 3.14159265f / 180.0f;
            s += std::string(p0 ? "" : ", ") + "[" + end3(q.base.x, q.base.y) + ", " +
                 end3(q.base.x - std::sin(r) * q.size.y, q.base.y + std::cos(r) * q.size.y) + "]";
            p0 = false;
        }
        if (p0) {
            s += "[" + end3(pa.x, pa.y) + ", " + end3(pb.x, pb.y) + "]";
        }
        s += "], \"b\": [";
        for (std::size_t i = 0; i < rest.bones.size(); ++i) {
            const stdemo::BodyQuat q = stdemo::body_quat(pose.rot[i]);
            const stdemo::BodyQuat d = stdemo::body_quat(stdemo::body_delta(rest, pose, static_cast<std::int32_t>(i)));
            const stdemo::BodyV3 p = pose.pos[i];
            s += std::string(i ? ", " : "") + "[" + n5(p.x) + ", " + n5(p.y) + ", " + n5(p.z) + ", " + n5(q.w) + ", " + n5(q.x) + ", " + n5(q.y) + ", " +
                 n5(q.z) + ", " + n5(d.w) + ", " + n5(d.x) + ", " + n5(d.y) + ", " + n5(d.z) + "]";
        }
        s += "]}";
    }
    const bool ok = rp.finish(lab);
    s += std::string("\n], \"digest\": \"") + stdemo::replay_hex(stdemo::lab_digest(lab)) + "\", \"replay_ok\": " + (ok ? "true" : "false") + "}\n";
    std::fwrite(s.data(), 1, s.size(), stdout);
    return ok ? 0 : 1;
}
