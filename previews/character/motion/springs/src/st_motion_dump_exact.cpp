// st_motion_dump.cpp - character-motion tool (charmotion, 2026-11-27): plays a SEQUENCE of clips on a
// puppet with the real core runtime (st::Puppet: clips, cross-fades, walk sync, lean, breathing,
// spring chains) while moving the root along a scripted path (ground speed with acceleration limits,
// a ballistic arc for jumps, hit-stop freezes), and dumps every joint's world AND parent-relative
// transform per frame. Format: docs/DATA_FORMATS.md section 9 "P" (puppet dump) plus "l" (one
// parent-relative transform per joint, Puppet::emit_joints' local output) and per-sample "clip",
// "speed" and "wind". Native tool only (never compiled inside Unreal); nothing in the core changes.
//
//   build/st_motion_dump --rig lale_draft --script seq.txt [--fps 60] [--yaw 90] [--x0 0]
//       [--wind X,Y,Z] [--drag K] [--on-twos] [--data DIR] [--out FILE]
//
// Script: one segment per line, '#' starts a comment. Fields are whitespace separated:
//   <clip> <seconds> [speed=V] [accel=A] [fade=S] [sync=0|1] [lean=K] [profile=t:v,t:v,...]
//                    [arc=V0,GUP,GDOWN] [hitstop=T,STEPS]
//   speed   target ground speed (m/s) along the facing; reached with accel (m/s^2, default instant)
//   profile ground speed by segment time (piecewise linear), overrides speed/accel
//   sync    1 = playback speed follows the ground speed (Puppet::sync_speed); default 1 when the
//           clip has a root_speed and the ground speed is > 0
//   arc     a jump starting at the segment start: vy0, rising gravity, falling gravity (m/s, m/s^2);
//           the root height follows it until it is back on the ground (y = 0)
//   hitstop freeze the whole puppet (no update, no root motion: ACTION A8 "freezes the world step")
//           for STEPS steps of 1/120 s at segment time T
//   lean    lean input = acceleration / K (clamped -1..1 by the core), default K = 30
// Wind: the field (--wind, m/s) plus, with --drag K, the apparent wind of her own motion
// (-K * root velocity): the core's springs have no drag term, so the tool feeds the relative air
// through the core's own wind input (SpringChain::wind scales it per chain).
// Exit codes: 0 ok, 1 data problems (dump still written), 2 usage / IO.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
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
    std::fputs("usage: st_motion_dump --rig ID --script FILE [--fps N] [--yaw DEG] [--x0 X] [--wind X,Y,Z]\n"
               "       [--drag K] [--on-twos] [--data DIR] [--out FILE]\n",
               stderr);
}

struct Segment {
    std::string clip;
    float seconds = 1.0f;
    float speed = 0.0f;
    float accel = 0.0f;  // 0 = instant
    float fade = 0.2f;
    int sync = -1;       // -1 auto
    float lean_k = 30.0f;
    std::vector<float> prof_t;
    std::vector<float> prof_v;
    bool arc = false;
    float vy0 = 0.0f;
    float g_up = 9.81f;
    float g_down = 9.81f;
    float hit_t = -1.0f;
    int hit_steps = 0;
    bool turn = false;      // lale-body scratch: yaw=Y1,T0,T1 turns the facing to Y1 between T0 and T1 (smoothstep)
    float yaw1 = 0.0f;
    float yaw_t0 = 0.0f;
    float yaw_t1 = 0.0f;
};

bool parse_floats(std::string_view s, char sep, std::vector<float>& out) {
    std::vector<std::string_view> parts;
    st::split(s, sep, parts);
    out.clear();
    for (std::string_view p : parts) {
        float v = 0.0f;
        if (!st::parse_float(st::trim(p), v)) return false;
        out.push_back(v);
    }
    return true;
}

bool parse_script(const std::string& text, std::vector<Segment>& segs, std::string& err) {
    std::vector<std::string_view> lines;
    st::split(text, '\n', lines);
    int line_no = 0;
    for (std::string_view raw : lines) {
        ++line_no;
        std::string_view line = raw;
        const std::size_t hash = line.find('#');
        if (hash != std::string_view::npos) line = line.substr(0, hash);
        line = st::trim(line);
        if (line.empty()) continue;
        std::vector<std::string_view> tok;
        std::string_view rest = line;
        while (!rest.empty()) {
            std::size_t i = 0;
            while (i < rest.size() && !st::ascii_is_space(rest[i])) ++i;
            tok.push_back(rest.substr(0, i));
            rest = st::trim(rest.substr(i));
        }
        if (tok.size() < 2) {
            err = "line " + std::to_string(line_no) + ": need <clip> <seconds>";
            return false;
        }
        Segment s;
        s.clip = std::string(tok[0]);
        if (!st::parse_float(tok[1], s.seconds) || s.seconds <= 0.0f) {
            err = "line " + std::to_string(line_no) + ": bad seconds";
            return false;
        }
        for (std::size_t k = 2; k < tok.size(); ++k) {
            const std::size_t eq = tok[k].find('=');
            if (eq == std::string_view::npos) {
                err = "line " + std::to_string(line_no) + ": expected key=value";
                return false;
            }
            const std::string_view key = tok[k].substr(0, eq);
            const std::string_view val = tok[k].substr(eq + 1);
            std::vector<float> v;
            bool ok = true;
            if (key == "speed") {
                ok = st::parse_float(val, s.speed);
            } else if (key == "accel") {
                ok = st::parse_float(val, s.accel);
            } else if (key == "fade") {
                ok = st::parse_float(val, s.fade);
            } else if (key == "lean") {
                ok = st::parse_float(val, s.lean_k) && s.lean_k > 0.0f;
            } else if (key == "sync") {
                std::int32_t iv = 0;
                ok = st::parse_int32(val, iv);
                s.sync = iv;
            } else if (key == "profile") {
                std::vector<std::string_view> pairs;
                st::split(val, ',', pairs);
                for (std::string_view p : pairs) {
                    ok = ok && parse_floats(p, ':', v) && v.size() == 2;
                    if (ok) {
                        s.prof_t.push_back(v[0]);
                        s.prof_v.push_back(v[1]);
                    }
                }
            } else if (key == "arc") {
                ok = parse_floats(val, ',', v) && v.size() == 3;
                if (ok) {
                    s.arc = true;
                    s.vy0 = v[0];
                    s.g_up = v[1];
                    s.g_down = v[2];
                }
            } else if (key == "yaw") {
                ok = parse_floats(val, ',', v) && v.size() == 3 && v[2] > v[1];
                if (ok) {
                    s.turn = true;
                    s.yaw1 = v[0];
                    s.yaw_t0 = v[1];
                    s.yaw_t1 = v[2];
                }
            } else if (key == "hitstop") {
                ok = parse_floats(val, ',', v) && v.size() == 2;
                if (ok) {
                    s.hit_t = v[0];
                    s.hit_steps = static_cast<int>(v[1] + 0.5f);
                }
            } else {
                ok = false;
            }
            if (!ok) {
                err = "line " + std::to_string(line_no) + ": bad field " + std::string(tok[k]);
                return false;
            }
        }
        segs.push_back(s);
    }
    return !segs.empty();
}

float profile_at(const Segment& s, float t) {
    if (s.prof_t.empty()) return s.speed;
    if (t <= s.prof_t.front()) return s.prof_v.front();
    for (std::size_t i = 1; i < s.prof_t.size(); ++i) {
        if (t <= s.prof_t[i]) {
            const float a = (t - s.prof_t[i - 1]) / std::fmax(s.prof_t[i] - s.prof_t[i - 1], 1e-6f);
            return s.prof_v[i - 1] + (s.prof_v[i] - s.prof_v[i - 1]) * a;
        }
    }
    return s.prof_v.back();
}

void xform_row(st::json::Writer& w, const st::Xform& x) {
    const float v[10] = {x.pos.x, x.pos.y, x.pos.z, x.rot.x, x.rot.y, x.rot.z, x.rot.w, x.scale.x, x.scale.y, x.scale.z};
    w.begin_array();
    for (float f : v) w.value(static_cast<double>(f));
    w.end_array();
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "../Sunturn/Content/Sunturn/Data";
    std::string rig_id;
    std::string script_path;
    std::string out_path;
    float fps = 60.0f;
    float yaw = 90.0f;
    float x0 = 0.0f;
    float drag = 0.0f;
    bool on_twos = false;
    st::Vec3 wind_field;
    float gust = 0.0f;   // lale-body scratch: wind(t) = wind_field * (1 + gust * g(t)), g a fixed two-sine gust in [-1, 1]
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--on-twos") {
            on_twos = true;
            continue;
        }
        if (i + 1 >= argc) {
            usage();
            return 2;
        }
        const std::string_view v = argv[++i];
        bool ok = true;
        if (a == "--data") {
            data = std::string(v);
        } else if (a == "--rig") {
            rig_id = std::string(v);
        } else if (a == "--script") {
            script_path = std::string(v);
        } else if (a == "--out") {
            out_path = std::string(v);
        } else if (a == "--fps") {
            ok = st::parse_float(v, fps) && fps >= 1.0f && fps <= 480.0f;
        } else if (a == "--yaw") {
            ok = st::parse_float(v, yaw);
        } else if (a == "--x0") {
            ok = st::parse_float(v, x0);
        } else if (a == "--drag") {
            ok = st::parse_float(v, drag);
        } else if (a == "--gust") {
            ok = st::parse_float(v, gust);
        } else if (a == "--wind") {
            std::vector<float> f;
            ok = parse_floats(v, ',', f) && f.size() == 3;
            if (ok) wind_field = st::Vec3{f[0], f[1], f[2]};
        } else {
            ok = false;
        }
        if (!ok) {
            std::fprintf(stderr, "st_motion_dump: bad argument %s %s\n", argv[i - 1], argv[i]);
            usage();
            return 2;
        }
    }
    if (rig_id.empty() || script_path.empty()) {
        usage();
        return 2;
    }
    std::string script;
    if (!read_file(script_path, script)) {
        std::fprintf(stderr, "st_motion_dump: cannot read %s\n", script_path.c_str());
        return 2;
    }
    std::vector<Segment> segs;
    std::string err;
    if (!parse_script(script, segs, err)) {
        std::fprintf(stderr, "st_motion_dump: %s: %s\n", script_path.c_str(), err.c_str());
        return 2;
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
        std::fprintf(stderr, "st_motion_dump: %.*s\n", static_cast<int>(m.size()), m.data());
    });
    for (const std::string& e : errors) std::fprintf(stderr, "%s\n", e.c_str());

    st::Puppet p;
    p.init(rig, clips, {}, 1);
    p.set_log(&log);
    p.set_on_twos(on_twos);
    const st::Vec3 forward = st::rotate(st::quat_from_yaw_deg(yaw), st::Vec3{0.0f, 0.0f, -1.0f});

    std::string out;
    st::json::Writer w(out, 5);
    w.begin_object();
    w.kv_int("format", 1);
    w.kv_str("kind", "puppet_dump");
    w.kv_str("tool", "st_motion_dump");
    w.kv_str("rig", rig.id);
    w.kv_str("clip", "");
    w.kv_str("upper", "");
    w.kv("fps", static_cast<double>(fps));
    w.kv_bool("on_twos", on_twos);
    w.kv("yaw", static_cast<double>(yaw));
    w.kv("drag", static_cast<double>(drag));
    {
        const float wf[3] = {wind_field.x, wind_field.y, wind_field.z};
        w.kv_floats("wind_field", wf, 3);
    }
    w.key("segments");
    w.begin_array();
    for (const Segment& s : segs) {
        w.begin_object();
        w.kv_str("clip", s.clip);
        w.kv("seconds", static_cast<double>(s.seconds));
        w.end_object();
    }
    w.end_array();
    w.key("parts");
    w.begin_array();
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

    // ---- simulate
    float total = 0.0f;
    for (const Segment& s : segs) total += s.seconds;
    const std::int32_t frames = static_cast<std::int32_t>(std::floor(total * fps + 0.5f));
    w.kv_int("frames", frames);
    w.key("samples");
    w.begin_array();
    const float dt = 1.0f / fps;
    std::size_t seg_i = 0;
    float seg_t = 0.0f;   // time into the current segment (world time, excludes freezes)
    float x = x0;         // distance along the facing
    float y = 0.0f;       // root height
    float vx = 0.0f;
    float vy = 0.0f;
    bool airborne = false;
    bool started = false;
    std::int32_t freeze = 0;  // output frames left to hold
    bool hit_done = false;
    std::vector<st::Xform> jw;
    std::vector<st::Xform> jl;
    float prev_vx = 0.0f;
    float yaw_now = yaw;
    float yaw_from = yaw;
    for (std::int32_t f = 0; f < frames; ++f) {
        const float t = static_cast<float>(f) * dt;
        const Segment* seg = &segs[seg_i];
        if (!started) {
            p.play(seg->clip, 0.0f, 1.0f);
            started = true;
        }
        st::Vec3 wind_used;
        if (freeze > 0) {
            --freeze;  // hit-stop: the world step is frozen, the puppet holds its pose
            wind_used = wind_field;
        } else {
            float step = f == 0 ? 0.0f : dt;
            // segment switch
            if (f > 0 && seg_t + step > seg->seconds + 1e-6f && seg_i + 1 < segs.size()) {
                step = seg_t + step - seg->seconds;
                ++seg_i;
                seg = &segs[seg_i];
                seg_t = 0.0f;
                p.play(seg->clip, seg->fade, 1.0f);
                hit_done = false;
                yaw_from = yaw_now;
                if (seg->arc) {
                    airborne = true;
                    vy = seg->vy0;
                }
            }
            seg_t += step;
            // ground speed
            // lale-body scratch copy: the root path integrated in 256 micro-steps per frame, so that x(t) is the
            // same function of time at every frame rate (the original integrates once per frame)
            for (int k = 0; k < 256; ++k) {
                const float hs = step / 256.0f;
                const float tm = seg_t - step + hs * static_cast<float>(k + 1);
                const float target = profile_at(*seg, tm);
                if (!seg->prof_t.empty() || seg->accel <= 0.0f) {
                    vx = target;
                } else {
                    const float dv = seg->accel * hs;
                    vx = vx < target ? std::fmin(vx + dv, target) : std::fmax(vx - dv, target);
                }
                x += vx * hs;
            }
            if (airborne) {
                const float g = vy > 0.0f ? seg->g_up : seg->g_down;
                vy -= g * step;
                y += vy * step;
                if (y <= 0.0f && vy < 0.0f) {
                    y = 0.0f;
                    vy = 0.0f;
                    airborne = false;
                }
            }
            const bool can_sync = seg->sync == 1 || (seg->sync == -1 && std::fabs(vx) > 0.05f);
            if (seg->turn) {
                float u = (seg_t - seg->yaw_t0) / (seg->yaw_t1 - seg->yaw_t0);
                u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
                u = u * u * (3.0f - 2.0f * u);
                yaw_now = yaw_from + (seg->yaw1 - yaw_from) * u;
            }
            p.set_root_yaw(forward * x + st::Vec3{0.0f, y, 0.0f}, yaw_now);
            if (can_sync) {
                p.sync_speed(std::fabs(vx));
            } else {
                p.set_speed(1.0f);
            }
            const float accel = step > 0.0f ? (vx - prev_vx) / step : 0.0f;
            prev_vx = vx;
            p.set_lean(accel / seg->lean_k);
            const st::Vec3 vel = forward * vx + st::Vec3{0.0f, vy, 0.0f};
            const float tw = t;
            const float g = 0.6f * std::sin(6.2831853f * 0.35f * tw) + 0.4f * std::sin(6.2831853f * 1.1f * tw + 1.3f);
            wind_used = wind_field * (1.0f + gust * g) - vel * drag;
            p.update(step, wind_used);
            if (seg->hit_steps > 0 && !hit_done && seg_t >= seg->hit_t) {
                hit_done = true;
                freeze = static_cast<std::int32_t>(std::floor(static_cast<float>(seg->hit_steps) / 120.0f * fps + 0.5f));
            }
        }
        w.begin_object();
        w.kv("t", static_cast<double>(t));
        w.kv_str("clip", seg->clip);
        w.kv("speed", static_cast<double>(vx));
        w.kv_bool("frozen", freeze > 0);
        {
            const float wv[3] = {wind_used.x, wind_used.y, wind_used.z};
            w.kv_floats("wind", wv, 3);
        }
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
        w.end_array();
        p.emit_joints(jw, &jl);
        w.key("j");
        w.begin_array();
        for (const st::Xform& xf : jw) xform_row(w, xf);
        w.end_array();
        w.key("l");
        w.begin_array();
        for (const st::Xform& xf : jl) xform_row(w, xf);
        w.end_array();
        w.end_object();
    }
    w.end_array();
    w.end_object();
    out.push_back('\n');

    std::FILE* fo = out_path.empty() ? stdout : std::fopen(out_path.c_str(), "wb");
    if (fo == nullptr) {
        std::fprintf(stderr, "st_motion_dump: cannot write %s\n", out_path.c_str());
        return 2;
    }
    const bool wrote = std::fwrite(out.data(), 1, out.size(), fo) == out.size();
    if (fo != stdout) std::fclose(fo);
    if (!wrote) return 2;
    return (clean && warnings == 0) ? 0 : 1;
}
