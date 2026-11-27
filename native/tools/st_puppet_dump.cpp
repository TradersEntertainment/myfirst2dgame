// st_puppet_dump.cpp - M2 tool: plays a clip on a puppet with the real core runtime and dumps
// every part's (and optionally every joint's) scene-space transform per frame as JSON, for the
// Blender previz to render frame strips of clips. Format: docs/DATA_FORMATS.md section 9 "P".
// Native tool only (never compiled inside Unreal): stdio is fine here; numbers go through the
// core's locale-free JSON writer.
//
//   build/st_puppet_dump --rig stick --clip walk [--upper astrolabe_hold] [--seconds 2] [--fps 30]
//       [--yaw 90] [--move 1.2] [--on-twos] [--outfit glass=night] [--wind 2] [--look x,y,z]
//       [--joints] [--data DIR] [--out FILE]
// Exit codes: 0 ok, 1 data problems (dump still written, rest pose / placeholder), 2 usage/IO.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_anim.h"
#include "st_json.h"
#include "st_math.h"
#include "st_platform.h"
#include "st_rig.h"
#include "st_str.h"

namespace {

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

void usage() {
    std::fputs("usage: st_puppet_dump --rig ID --clip NAME [--upper NAME] [--seconds S] [--fps N] [--yaw DEG]\n"
               "       [--move M_PER_S] [--on-twos] [--outfit SET=VARIANT]... [--wind M_PER_S] [--look X,Y,Z]\n"
               "       [--joints] [--data DIR] [--out FILE]\n",
               stderr);
}

bool num_arg(std::string_view s, float& out) { return st::parse_float(s, out); }

void xform_row(st::json::Writer& w, const st::Xform& x) {
    const float v[10] = {x.pos.x, x.pos.y, x.pos.z, x.rot.x, x.rot.y, x.rot.z, x.rot.w, x.scale.x, x.scale.y, x.scale.z};
    w.begin_array();
    for (float f : v) w.value(static_cast<double>(f));
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "../Sunturn/Content/Sunturn/Data";
    std::string rig_id = "stick";
    std::string clip = "idle";
    std::string upper;
    std::string out_path;
    float seconds = 2.0f;
    float fps = 30.0f;
    float yaw = 0.0f;
    float move = 0.0f;
    float wind = 0.0f;
    bool on_twos = false;
    bool joints = false;
    bool has_look = false;
    st::Vec3 look;
    std::vector<std::pair<std::string, std::string>> outfit;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const bool has_value = i + 1 < argc;
        const std::string_view v = has_value ? std::string_view(argv[i + 1]) : std::string_view();
        bool ok = true;
        if (a == "--on-twos") {
            on_twos = true;
            continue;
        }
        if (a == "--joints") {
            joints = true;
            continue;
        }
        if (!has_value) {
            usage();
            return 2;
        }
        ++i;
        if (a == "--data") {
            data = std::string(v);
        } else if (a == "--rig") {
            rig_id = std::string(v);
        } else if (a == "--clip") {
            clip = std::string(v);
        } else if (a == "--upper") {
            upper = std::string(v);
        } else if (a == "--out") {
            out_path = std::string(v);
        } else if (a == "--seconds") {
            ok = num_arg(v, seconds) && seconds > 0.0f && seconds <= 600.0f;
        } else if (a == "--fps") {
            ok = num_arg(v, fps) && fps >= 1.0f && fps <= 240.0f;
        } else if (a == "--yaw") {
            ok = num_arg(v, yaw);
        } else if (a == "--move") {
            ok = num_arg(v, move);
        } else if (a == "--wind") {
            ok = num_arg(v, wind);
        } else if (a == "--outfit") {
            const std::size_t eq = v.find('=');
            ok = eq != std::string_view::npos;
            if (ok) outfit.emplace_back(std::string(v.substr(0, eq)), std::string(v.substr(eq + 1)));
        } else if (a == "--look") {
            std::vector<std::string_view> parts;
            st::split(v, ',', parts);
            ok = parts.size() == 3 && num_arg(parts[0], look.x) && num_arg(parts[1], look.y) && num_arg(parts[2], look.z);
            has_look = ok;
        } else {
            ok = false;
        }
        if (!ok) {
            std::fprintf(stderr, "st_puppet_dump: bad argument %s %s\n", argv[i - 1], argv[i]);
            usage();
            return 2;
        }
    }

    const st::FileLoader loader = [&data](std::string_view path, std::string& out) {
        return read_file(data + "/" + std::string(path), out);
    };
    st::Rig rig;
    st::ClipSet clips;
    std::vector<std::string> errors;
    const bool clean = st::load_puppet_data(loader, rig_id, rig, clips, errors);
    st::Log log;
    std::int32_t warnings = 0;
    log.set_sink([&warnings](st::LogLevel, std::string_view m) {
        ++warnings;
        std::fprintf(stderr, "st_puppet_dump: %.*s\n", static_cast<int>(m.size()), m.data());
    });
    for (const std::string& e : errors) std::fprintf(stderr, "%s\n", e.c_str());

    st::Puppet p;
    p.init(rig, clips, outfit, 1);
    p.set_log(&log);
    p.set_on_twos(on_twos);
    p.play(clip, 0.0f, 1.0f);
    if (move > 0.0f) p.sync_speed(move);
    if (!upper.empty()) p.play_upper(upper, "", 0.0f, 1.0f);
    if (has_look) p.set_look_target(&look);
    const st::Vec3 forward = st::rotate(st::quat_from_yaw_deg(yaw), st::Vec3{0.0f, 0.0f, -1.0f});

    std::string out;
    st::json::Writer w(out, 5);
    w.begin_object();
    w.kv_int("format", 1);
    w.kv_str("kind", "puppet_dump");
    w.kv_str("rig", rig.id);
    w.kv_str("clip", clip);
    w.kv_str("upper", upper);
    w.kv("fps", static_cast<double>(fps));
    w.kv_bool("on_twos", on_twos);
    w.kv("yaw", static_cast<double>(yaw));
    w.key("parts");
    w.begin_array();
    for (const st::RigPart& rp : rig.parts) {
        w.begin_object();
        w.kv_str("name", rp.name);
        w.kv_str("asset", rp.asset);
        w.kv_str("joint", rig.joints[static_cast<std::size_t>(rp.joint)].name);
        w.end_object();
    }
    w.end_array();
    w.key("joints");
    w.begin_array();
    for (const st::RigJoint& rj : rig.joints) {
        w.begin_object();
        w.kv_str("name", rj.name);
        w.kv_int("parent", rj.parent);
        w.end_object();
    }
    w.end_array();
    const std::int32_t frames = static_cast<std::int32_t>(seconds * fps + 0.5f);
    w.kv_int("frames", frames);
    w.key("samples");
    w.begin_array();
    std::vector<st::Xform> joint_world;
    const float dt = 1.0f / fps;
    for (std::int32_t i = 0; i < frames; ++i) {
        const float t = static_cast<float>(i) * dt;
        p.set_root_yaw(forward * (move * t), yaw);
        p.update(i == 0 ? 0.0f : dt, st::Vec3{wind, 0.0f, 0.0f});
        w.begin_object();
        w.kv("t", static_cast<double>(t));
        w.key("events");
        w.begin_array();
        for (const st::ClipEvent* e : p.pending_events()) w.value_str(e->name);
        w.end_array();
        p.clear_events();
        const st::Vec3 root = p.root().pos;
        const float r[3] = {root.x, root.y, root.z};
        w.kv_floats("root", r, 3);
        w.key("p");
        w.begin_array();
        for (std::size_t k = 0; k < p.part_count(); ++k) {
            xform_row(w, p.part_world(k));
            w.value_int(p.part_visible(k) ? 1 : 0);
            w.value(static_cast<double>(p.part_emissive(k)));
            w.end_array();
        }
        w.end_array();
        if (joints) {
            p.emit_joints(joint_world, nullptr);
            w.key("j");
            w.begin_array();
            for (const st::Xform& x : joint_world) {
                xform_row(w, x);
                w.end_array();
            }
            w.end_array();
        }
        w.end_object();
    }
    w.end_array();
    w.end_object();
    out.push_back('\n');

    std::FILE* f = out_path.empty() ? stdout : std::fopen(out_path.c_str(), "wb");
    if (f == nullptr) {
        std::fprintf(stderr, "st_puppet_dump: cannot write %s\n", out_path.c_str());
        return 2;
    }
    const bool wrote = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    if (f != stdout) std::fclose(f);
    if (!wrote) return 2;
    return (clean && warnings == 0) ? 0 : 1;
}
