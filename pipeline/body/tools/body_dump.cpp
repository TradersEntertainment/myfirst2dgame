// body_dump.cpp - the body-wear study's own dumper (pipeline/body). Replays a feel-lab record exactly as
// `feel_tool dump-breath` does (style on, the breath camera off) and writes, for every n-th step, the living
// figure's FULL 3D skeleton (st_lab_figure.h FigureSkeleton: every joint in scene metres), its feet, its braid,
// scarf and coat-tail chains, the camera, and the lab's own capsule parts (for the side-by-side strips).
// It reads the lab's sources and changes none of them; it is built into /tmp by pipeline/body/tools/build_dump.sh.
//
// usage: body_dump <record> --from <step> --to <step> [--every n]
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "Core/st_str.h"
#include "st_feel_lab.h"

namespace {

bool read_file(const char* path, std::string& text) {
    std::FILE* f = std::fopen(path, "rb");
    if (f == nullptr) return false;
    char buf[65536];
    std::size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
    std::fclose(f);
    return true;
}

std::string num(double v) { return st::fmt_num(v, 5); }
std::string fv(float v) { return num(static_cast<double>(v)); }
std::string v3(const st::Vec3& p) { return "[" + fv(p.x) + ", " + fv(p.y) + ", " + fv(p.z) + "]"; }
std::string v2(const st::Vec2& p) { return "[" + fv(p.x) + ", " + fv(p.y) + "]"; }
std::string pair3(const std::array<st::Vec3, 2>& a) { return "[" + v3(a[0]) + ", " + v3(a[1]) + "]"; }

std::string arg_value(int argc, char** argv, const char* key, const char* fallback) {
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == key) return argv[i + 1];
    }
    return fallback;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: body_dump <record> --from <step> --to <step> [--every n]\n");
        return 2;
    }
    std::string rtext;
    stdemo::FeelRecord record;
    stdemo::ReplayError err;
    if (!read_file(argv[1], rtext) || !stdemo::parse_feel_record(rtext, record, err)) {
        std::fprintf(stderr, "body_dump: could not read the record %s\n", argv[1]);
        return 2;
    }
    const int from = std::atoi(arg_value(argc, argv, "--from", "0").c_str());
    const int to = std::atoi(arg_value(argc, argv, "--to", "0").c_str());
    int every = std::atoi(arg_value(argc, argv, "--every", "1").c_str());
    if (every < 1) every = 1;
    stdemo::FeelLab lab;
    lab.init(stdemo::default_strip(), st::feel_defaults(), "");
    lab.set_breath_style(stdemo::LabBreathStyle::On);
    lab.set_breath_camera(false);
    stdemo::FeelReplay rp;
    std::string why;
    if (!rp.begin(record, lab, 0.0f, why)) {
        std::fprintf(stderr, "body_dump: replay refused: %s\n", why.c_str());
        return 1;
    }
    std::string s = "{\"frames\": [";
    bool first = true;
    int step = 0;
    while (!rp.finished()) {
        rp.step(lab, nullptr);
        ++step;
        if (step < from || step > to || (step - from) % every != 0) continue;
        const stdemo::LabFigure& fig = lab.figure();
        const stdemo::FigureSkeleton& k = fig.skeleton();
        const stdemo::LabCameraView& c = lab.camera();
        const stdemo::LabPose& pose = lab.pose();
        s += std::string(first ? "\n" : ",\n") + "{\"step\": " + st::fmt_int(step);
        first = false;
        s += ", \"frozen\": " + st::fmt_int(lab.feedback_out().frozen ? 1 : 0);
        s += ", \"cam\": [" + v3(c.pos) + ", " + v3(c.target) + ", " + fv(c.fov_v) + "]";
        s += ", \"body\": " + v2(st::Vec2{lab.body().pos.x, lab.body().pos.y});
        s += ", \"vel\": " + v2(lab.body().vel) + ", \"phase\": [" + st::fmt_int(static_cast<std::int32_t>(lab.body().phase)) + ", " +
             st::fmt_int(static_cast<std::int32_t>(lab.strike().phase)) + ", " + st::fmt_int(lab.strike().phase_steps) + "]";
        s += ", \"pelvis_drop\": " + fv(pose.pelvis_drop) + ", \"root\": " + v2(pose.root);
        s += ", \"sk\": {\"pelvis\": " + v3(k.pelvis) + ", \"waist\": " + v3(k.waist) + ", \"chest\": " + v3(k.chest) +
             ", \"neck\": " + v3(k.neck) + ", \"head\": " + v3(k.head) + ", \"hip\": " + pair3(k.hip) + ", \"knee\": " + pair3(k.knee) +
             ", \"ankle\": " + pair3(k.ankle) + ", \"toe\": " + pair3(k.toe) + ", \"shoulder\": " + pair3(k.shoulder) +
             ", \"elbow\": " + pair3(k.elbow) + ", \"hand\": " + pair3(k.hand) + ", \"grip\": " + pair3(k.grip) +
             ", \"on_pole\": [" + st::fmt_int(k.on_pole[0] ? 1 : 0) + ", " + st::fmt_int(k.on_pole[1] ? 1 : 0) + "]" +
             ", \"pole_foot\": " + v3(k.pole_foot) + ", \"pole_tip\": " + v3(k.pole_tip) + ", \"spine_bend\": " + fv(k.spine_bend) +
             ", \"chest_twist\": " + fv(k.chest_twist) + ", \"pelvis_yaw\": " + fv(k.pelvis_yaw) + ", \"head_yaw\": " + fv(k.head_yaw) +
             ", \"hip_height\": " + fv(k.hip_height) + "}";
        s += ", \"feet\": [";
        for (int i = 0; i < 2; ++i) {
            const stdemo::FigureFoot& ft = fig.foot(i);
            s += std::string(i ? ", " : "") + "{\"planted\": " + st::fmt_int(ft.planted ? 1 : 0) + ", \"sliding\": " + st::fmt_int(ft.sliding ? 1 : 0) +
                 ", \"pitch\": " + fv(ft.pitch) + ", \"yaw\": " + fv(ft.yaw) + ", \"plant\": [" + fv(ft.plant_x) + ", " + fv(ft.plant_y) + ", " +
                 fv(ft.plant_z) + "]}";
        }
        s += "]";
        const stdemo::FigureChain* chains[2] = {&fig.braid(), &fig.scarf()};
        const char* names[2] = {"braid", "scarf"};
        for (int ci = 0; ci < 2; ++ci) {
            s += std::string(", \"") + names[ci] + "\": {\"z\": " + fv(chains[ci]->z) + ", \"p\": [";
            for (std::size_t i = 0; i < chains[ci]->p.size(); ++i) s += std::string(i ? ", " : "") + v2(chains[ci]->p[i]);
            s += "]}";
        }
        s += ", \"coat\": [";
        const stdemo::CoatTail& t = fig.tail();
        for (std::size_t i = 0; i < t.p.size(); ++i) s += std::string(i ? ", " : "") + v2(t.p[i]);
        s += "], \"parts\": [";
        for (std::int32_t i = 0; i < pose.count; ++i) {
            const stdemo::LabPart& q = pose.parts[static_cast<std::size_t>(i)];
            s += std::string(i ? ", " : "") + "[" + st::fmt_int(static_cast<std::int32_t>(q.shape)) + ", " +
                 st::fmt_int(static_cast<std::int32_t>(q.tint)) + ", " + fv(q.base.x) + ", " + fv(q.base.y) + ", " + fv(q.base.z) + ", " +
                 fv(q.size.x) + ", " + fv(q.size.y) + ", " + fv(q.roll_deg) + "]";
        }
        s += "], \"world\": [";
        stdemo::LabWorldView wv;
        lab.world_view(wv);
        for (std::int32_t i = 0; i < wv.part_count; ++i) {
            const stdemo::LabPart& q = wv.parts[static_cast<std::size_t>(i)];
            s += std::string(i ? ", " : "") + "[" + st::fmt_int(static_cast<std::int32_t>(q.shape)) + ", " +
                 st::fmt_int(static_cast<std::int32_t>(q.tint)) + ", " + fv(q.base.x) + ", " + fv(q.base.y) + ", " + fv(q.base.z) + ", " +
                 fv(q.size.x) + ", " + fv(q.size.y) + ", " + fv(q.roll_deg) + "]";
        }
        s += "]}";
    }
    const bool ok = rp.finish(lab);
    s += std::string("\n], \"replay_ok\": ") + (ok ? "true" : "false") + "}\n";
    std::fwrite(s.data(), 1, s.size(), stdout);
    return ok ? 0 : 1;
}
