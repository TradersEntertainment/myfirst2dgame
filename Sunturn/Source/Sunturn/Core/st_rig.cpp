// st_rig.cpp - Owner: M2. Rig and clip parsing / validation and lookups.
#include "st_rig.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_json.h"
#include "st_math.h"
#include "st_platform.h"
#include "st_str.h"

namespace st {

namespace {

constexpr std::size_t max_joints = 256;
constexpr std::size_t max_parts = 256;
constexpr std::size_t max_chain = 32;
constexpr std::int32_t max_frames = 100000;

bool all_finite(const float* v, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (!is_finite(v[i])) return false;
    }
    return true;
}

// "pos": [x, y, z] (optional, default zero).
void read_pos(json::Fields& f, Vec3& out) {
    const json::Value* v = f.opt("pos");
    if (v == nullptr) return;
    float p[3] = {0.0f, 0.0f, 0.0f};
    if (!json::read_floats(*v, p, 3, &f.diag())) return;
    if (!all_finite(p, 3)) {
        f.diag().error(*v, "pos must be finite");
        return;
    }
    out = Vec3{p[0], p[1], p[2]};
}

// "rot": [x, y, z, w] or "yaw" / "pitch" / "roll" degrees (applied yaw * pitch * roll).
void read_rot(json::Fields& f, Quat& out) {
    const json::Value* r = f.opt("rot");
    const bool has_euler = f.has("yaw") || f.has("pitch") || f.has("roll");
    if (r != nullptr) {
        if (has_euler) f.diag().error(*r, "use either \"rot\" or \"yaw\"/\"pitch\"/\"roll\", not both");
        float q[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        if (!json::read_floats(*r, q, 4, &f.diag())) return;
        const float len_sq = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
        if (!all_finite(q, 4) || !(len_sq > 1e-8f)) {
            f.diag().error(*r, "rot must be a finite non-zero quaternion [x, y, z, w]");
            return;
        }
        out = normalized(Quat{q[0], q[1], q[2], q[3]});
        return;
    }
    if (has_euler) {
        const float yaw = f.num("yaw", 0.0f);
        const float pitch = f.num("pitch", 0.0f);
        const float roll = f.num("roll", 0.0f);
        if (!is_finite(yaw) || !is_finite(pitch) || !is_finite(roll)) return;
        out = quat_from_ypr_deg(yaw, pitch, roll);
    }
}

// "scale": number or [x, y, z], every component > 0.
void read_scale(json::Fields& f, Vec3& out) {
    const json::Value* v = f.opt("scale");
    if (v == nullptr) return;
    float s[3] = {1.0f, 1.0f, 1.0f};
    if (v->is_number()) {
        s[0] = s[1] = s[2] = v->as_float(1.0f);
    } else if (!json::read_floats(*v, s, 3, &f.diag())) {
        return;
    }
    if (!all_finite(s, 3) || !(s[0] > 0.0f) || !(s[1] > 0.0f) || !(s[2] > 0.0f)) {
        f.diag().error(*v, "scale must be finite and > 0");
        return;
    }
    out = Vec3{s[0], s[1], s[2]};
}

// Number in [lo, hi] (reported, clamped) with a default.
float read_ranged(json::Fields& f, std::string_view key, float fallback, float lo, float hi) {
    const json::Value* v = f.opt(key);
    if (v == nullptr) return fallback;
    const float x = v->as_float(fallback);
    if (!v->is_number() || !is_finite(x) || x < lo || x > hi) {
        f.diag().error(*v, cat({key, " must be a number in ", fmt_num(static_cast<double>(lo)), "..",
                                fmt_num(static_cast<double>(hi))}));
        return fallback;
    }
    return x;
}

Index joint_ref(json::Fields& f, const Rig& rig, std::string_view key, bool required) {
    const json::Value* v = required ? f.req(key) : f.opt(key);
    if (v == nullptr) return no_index;
    const Index j = v->is_string() ? rig.joint_index(v->as_string()) : no_index;
    if (j == no_index) f.diag().error(*v, cat({key, ": unknown joint \"", v->as_string(), "\""}));
    return j;
}

void collect(const json::Diag& diag, std::vector<std::string>& errors) {
    for (const std::string& e : diag.errors()) errors.push_back(e);
    for (const std::string& w : diag.warnings()) errors.push_back(w);
}

// Reads exactly n finite numbers from an array into out.
bool read_flat(const json::Value& v, std::size_t n, std::vector<float>& out, json::Diag& diag, std::string_view what) {
    if (!v.is_array() || v.size() != n) {
        diag.error(v, cat({what, " must be an array of ", fmt_int(static_cast<std::int64_t>(n)), " numbers (",
                           v.is_array() ? fmt_int(static_cast<std::int64_t>(v.size())) : std::string("not an array"),
                           " given)"}));
        return false;
    }
    out.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        const json::Value& e = v.at(i);
        const float x = e.as_float(0.0f);
        if (!e.is_number() || !is_finite(x)) {
            diag.error(e, cat({what, ": expected a finite number"}));
            return false;
        }
        out[i] = x;
    }
    return true;
}

}  // namespace

// ---------------------------------------------------------------- lookups

Index Rig::joint_index(std::string_view name) const {
    for (std::size_t i = 0; i < joints.size(); ++i) {
        if (joints[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

Index Rig::socket_index(std::string_view name) const {
    for (std::size_t i = 0; i < sockets.size(); ++i) {
        if (sockets[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

Index Rig::part_index(std::string_view name) const {
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

bool Rig::is_descendant(Index j, Index ancestor) const {
    const Index n = static_cast<Index>(joints.size());
    if (ancestor < 0 || ancestor >= n) return false;
    std::size_t guard = 0;
    while (j >= 0 && j < n && guard <= joints.size()) {
        if (j == ancestor) return true;
        j = joints[static_cast<std::size_t>(j)].parent;
        ++guard;
    }
    return false;
}

float Clip::duration() const {
    if (!(fps > 0.0f) || frames < 1) return 0.0f;
    const std::int32_t spans = loop ? frames : frames - 1;
    return static_cast<float>(spans) / fps;
}

const Clip* ClipSet::find(std::string_view name, std::string_view variant) const {
    if (!variant.empty()) {
        for (const Clip& c : clips) {
            const std::string_view n = c.name;
            if (n.size() == name.size() + 1 + variant.size() && starts_with(n, name) && n[name.size()] == '_' &&
                ends_with(n, variant)) {
                return &c;
            }
        }
    }
    for (const Clip& c : clips) {
        if (c.name == name) return &c;
    }
    return nullptr;
}

void missing_clips(const ClipSet& clips, const std::string_view* names, std::size_t count, std::string_view variant,
                   std::vector<std::string>& out) {
    if (names == nullptr) return;
    for (std::size_t i = 0; i < count; ++i) {
        if (clips.find(names[i], variant) == nullptr) out.emplace_back(names[i]);
    }
}

// ---------------------------------------------------------------- rig

namespace {

std::string path_of(std::string_view base, std::size_t i) {
    return cat({base, "[", fmt_int(static_cast<std::int64_t>(i)), "]"});
}

// Reads an optional array member; reports a non-array. Returns nullptr when absent or bad.
const json::Value* opt_array(json::Fields& f, std::string_view key, std::string_view where) {
    const json::Value* v = f.opt(key);
    if (v != nullptr && !v->is_array()) {
        f.diag().error(*v, cat({where, ".", key, " must be an array"}));
        return nullptr;
    }
    return v;
}

}  // namespace

bool parse_rig_json(std::string_view file_name, std::string_view text, Rig& out, std::vector<std::string>& errors) {
    out = Rig{};
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    json::Fields f(root, diag, "rig");
    if (!f.valid()) {
        collect(diag, errors);
        return false;
    }
    if (f.int32("format", 0) != 1) diag.error(root, "rig.format must be 1");
    out.id = f.id("id");
    out.clips = f.id("clips", false);
    if (out.clips.empty()) out.clips = out.id;
    out.height = read_ranged(f, "height", 1.0f, 0.01f, 100.0f);

    // Joints: parents before children; exactly one root, first.
    const json::Value* joints = f.req("joints");
    if (joints != nullptr && (!joints->is_array() || joints->size() == 0 || joints->size() > max_joints)) {
        diag.error(*joints, "rig.joints must be an array of 1..256 joints");
    } else if (joints != nullptr) {
        out.joints.reserve(joints->size());
        for (std::size_t i = 0; i < joints->size(); ++i) {
            const std::string where = path_of("joints", i);
            json::Fields jf(joints->at(i), diag, where);
            if (!jf.valid()) continue;
            RigJoint j;
            j.name = jf.id("name");
            const json::Value* parent = jf.req("parent");
            if (parent != nullptr && !parent->is_null()) {
                j.parent = parent->is_string() ? out.joint_index(parent->as_string()) : no_index;
                if (j.parent == no_index) {
                    diag.error(*parent, cat({where, ".parent: \"", parent->as_string(),
                                             "\" must name a joint listed before this one (or be null for the root)"}));
                }
            } else if (i > 0 && parent != nullptr) {
                diag.error(*parent, cat({where, ".parent: only the first joint may be a root (parent null)"}));
            }
            if (i == 0 && j.parent != no_index) diag.error(joints->at(i), "joints[0] must be the root (\"parent\": null)");
            read_pos(jf, j.rest.pos);
            read_rot(jf, j.rest.rot);
            jf.finish();
            if (!j.name.empty() && out.joint_index(j.name) != no_index) {
                diag.error(joints->at(i), cat({where, ": duplicate joint name \"", j.name, "\""}));
            }
            out.joints.push_back(std::move(j));
        }
    }

    // Parts.
    // Optional: a rig for a skinned mesh may have no rigid parts at all (Puppet::emit_joints).
    const json::Value* parts = f.opt("parts");
    if (parts != nullptr && (!parts->is_array() || parts->size() > max_parts)) {
        diag.error(*parts, "rig.parts must be an array of at most 256 parts");
    } else if (parts != nullptr) {
        out.parts.reserve(parts->size());
        for (std::size_t i = 0; i < parts->size(); ++i) {
            const std::string where = path_of("parts", i);
            json::Fields pf(parts->at(i), diag, where);
            if (!pf.valid()) continue;
            RigPart p;
            p.name = pf.id("name");
            p.joint = joint_ref(pf, out, "joint", true);
            p.asset = pf.id("asset");
            read_pos(pf, p.local.pos);
            read_rot(pf, p.local.rot);
            read_scale(pf, p.local.scale);
            p.set = pf.id("set", false);
            p.variant = pf.id("variant", false);
            if (p.set.empty() != p.variant.empty()) {
                diag.error(parts->at(i), cat({where, ": \"set\" and \"variant\" go together"}));
            }
            pf.finish();
            if (!p.name.empty() && out.part_index(p.name) != no_index) {
                diag.error(parts->at(i), cat({where, ": duplicate part name \"", p.name, "\""}));
            }
            for (const RigPart& q : out.parts) {
                if (!p.set.empty() && q.set == p.set && q.variant == p.variant) {
                    diag.error(parts->at(i), cat({where, ": set \"", p.set, "\" already has a variant \"", p.variant,
                                                  "\" (part ", q.name, ")"}));
                }
            }
            out.parts.push_back(std::move(p));
        }
    }

    // Sockets.
    if (const json::Value* sockets = opt_array(f, "sockets", "rig")) {
        out.sockets.reserve(sockets->size());
        for (std::size_t i = 0; i < sockets->size(); ++i) {
            const std::string where = path_of("sockets", i);
            json::Fields sf(sockets->at(i), diag, where);
            if (!sf.valid()) continue;
            RigSocket s;
            s.name = sf.id("name");
            s.joint = joint_ref(sf, out, "joint", true);
            read_pos(sf, s.local.pos);
            read_rot(sf, s.local.rot);
            sf.finish();
            if (!s.name.empty() && out.socket_index(s.name) != no_index) {
                diag.error(sockets->at(i), cat({where, ": duplicate socket name \"", s.name, "\""}));
            }
            out.sockets.push_back(std::move(s));
        }
    }

    // Springs: chains of joints, each the child of the previous one; a joint in one chain only.
    if (const json::Value* springs = opt_array(f, "springs", "rig")) {
        std::vector<std::uint8_t> used(out.joints.size(), 0);
        for (std::size_t i = 0; i < springs->size(); ++i) {
            const std::string where = path_of("springs", i);
            json::Fields sf(springs->at(i), diag, where);
            if (!sf.valid()) continue;
            SpringChain c;
            c.name = sf.id("name");
            const json::Value* js = sf.req("joints");
            if (js != nullptr && (!js->is_array() || js->size() == 0 || js->size() > max_chain)) {
                diag.error(*js, cat({where, ".joints must be an array of 1..32 joint names"}));
            } else if (js != nullptr) {
                for (std::size_t k = 0; k < js->size(); ++k) {
                    const json::Value& jv = js->at(k);
                    const std::string jw = cat({where, ".joints[", fmt_int(static_cast<std::int64_t>(k)), "]"});
                    const Index j = jv.is_string() ? out.joint_index(jv.as_string()) : no_index;
                    if (j == no_index) {
                        diag.error(jv, cat({jw, ": unknown joint \"", jv.as_string(), "\""}));
                        continue;
                    }
                    const std::size_t ju = static_cast<std::size_t>(j);
                    if (used[ju] != 0) {
                        diag.error(jv, cat({jw, ": joint \"", jv.as_string(), "\" is already in a spring chain"}));
                    }
                    used[ju] = 1;
                    if (!c.joints.empty() && out.joints[ju].parent != c.joints.back()) {
                        diag.error(jv, cat({jw, ": \"", jv.as_string(), "\" must be the child of the previous chain joint"}));
                    }
                    if (out.joints[ju].parent == no_index) {
                        diag.error(jv, cat({jw, ": the root joint cannot be in a spring"}));
                    }
                    c.joints.push_back(j);
                }
            }
            c.stiffness = read_ranged(sf, "stiffness", 60.0f, 0.1f, 10000.0f);
            c.damping = read_ranged(sf, "damping", 0.5f, 0.0f, 10.0f);
            c.gravity = read_ranged(sf, "gravity", 1.0f, -10.0f, 10.0f);
            c.wind = read_ranged(sf, "wind", 0.3f, -10.0f, 10.0f);
            c.limit_deg = read_ranged(sf, "limit", 45.0f, 0.0f, 180.0f);
            sf.finish();
            out.springs.push_back(std::move(c));
        }
    }

    if (const json::Value* look = f.opt("look")) {
        json::Fields lf(*look, diag, "look");
        if (lf.valid()) {
            out.look.head = joint_ref(lf, out, "head", true);
            out.look.neck = joint_ref(lf, out, "neck", false);
            out.look.max_yaw_deg = read_ranged(lf, "max_yaw", 60.0f, 0.0f, 180.0f);
            out.look.max_pitch_deg = read_ranged(lf, "max_pitch", 30.0f, 0.0f, 89.0f);
            out.look.neck_share = read_ranged(lf, "neck_share", 0.35f, 0.0f, 1.0f);
            out.look.speed = read_ranged(lf, "speed", 6.0f, 0.01f, 100.0f);
            lf.finish();
            if (out.look.neck != no_index && out.look.head != no_index &&
                !out.is_descendant(out.look.head, out.look.neck)) {
                diag.error(*look, "look.head must be the neck joint or one of its descendants");
            }
        }
    }
    if (const json::Value* breath = f.opt("breath")) {
        json::Fields bf(*breath, diag, "breath");
        if (bf.valid()) {
            out.breath.joint = joint_ref(bf, out, "joint", true);
            out.breath.amplitude = read_ranged(bf, "amplitude", 0.01f, 0.0f, 0.2f);
            out.breath.rate = read_ranged(bf, "rate", 0.25f, 0.0f, 5.0f);
            bf.finish();
        }
    }
    if (const json::Value* lean = f.opt("lean")) {
        json::Fields lf(*lean, diag, "lean");
        if (lf.valid()) {
            out.lean.joint = joint_ref(lf, out, "joint", true);
            out.lean.max_deg = read_ranged(lf, "max", 12.0f, 0.0f, 60.0f);
            lf.finish();
        }
    }
    if (f.has("upper")) {
        out.upper = joint_ref(f, out, "upper", true);
    } else {
        out.upper = out.joint_index("spine");
    }

    // Outfit: {"set": "variant"} - each must name an existing alternative.
    if (const json::Value* outfit = f.opt("outfit")) {
        if (!outfit->is_object()) {
            diag.error(*outfit, "rig.outfit must be an object {\"set\": \"variant\"}");
        } else {
            for (std::size_t i = 0; i < outfit->size(); ++i) {
                const json::Member& m = outfit->member(i);
                if (!m.value.is_string() || !is_valid_id(m.value.as_string())) {
                    diag.error(m.value, cat({"outfit.", m.key, " must be a variant id"}));
                    continue;
                }
                bool exists = false;
                for (const RigPart& p : out.parts) {
                    if (p.set == m.key && p.variant == m.value.as_string()) exists = true;
                }
                if (!exists) {
                    diag.error(m.value, cat({"outfit.", m.key, ": no part has set \"", m.key, "\" and variant \"",
                                             m.value.as_string(), "\""}));
                }
                out.outfit.emplace_back(m.key, std::string(m.value.as_string()));
            }
        }
    }
    f.finish();
    collect(diag, errors);
    return diag.ok();
}

// ---------------------------------------------------------------- clips

bool parse_clips_json(std::string_view file_name, std::string_view text, const Rig& rig, ClipSet& out,
                      std::vector<std::string>& errors) {
    out = ClipSet{};
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        errors.push_back(perr.format(file_name));
        return false;
    }
    json::Diag diag{std::string(file_name)};
    json::Fields f(root, diag, "clips");
    if (!f.valid()) {
        collect(diag, errors);
        return false;
    }
    if (f.int32("format", 0) != 1) diag.error(root, "clips.format must be 1");
    out.id = f.id("id", false);
    out.rig = f.id("rig");
    if (!out.rig.empty() && out.rig != rig.id) {
        diag.warn(root, cat({"clips were authored for rig \"", out.rig, "\" but are loaded for \"", rig.id,
                             "\" (joints are matched by name)"}));
    }
    const float fps = read_ranged(f, "fps", 30.0f, 1.0f, 240.0f);
    const json::Value* clips = f.req("clips");
    std::vector<float> flat;
    if (clips != nullptr && !clips->is_array()) {
        diag.error(*clips, "clips.clips must be an array");
    } else if (clips != nullptr) {
        out.clips.reserve(clips->size());
        for (std::size_t ci = 0; ci < clips->size(); ++ci) {
            // The path names the clip when it has a readable name: clips[3] "walk".tracks[1] ...
            std::string where = path_of("clips", ci);
            const json::Value* peek = clips->at(ci).is_object() ? clips->at(ci).find("name") : nullptr;
            if (peek != nullptr && peek->is_string() && is_valid_id(peek->as_string())) {
                where = cat({where, " \"", peek->as_string(), "\""});
            }
            json::Fields cf(clips->at(ci), diag, where);
            if (!cf.valid()) continue;
            Clip c;
            c.fps = fps;
            c.name = cf.id("name");
            c.frames = cf.int32("frames", 1);
            if (c.frames < 1 || c.frames > max_frames) {
                diag.error(clips->at(ci), cat({where, ".frames must be 1..100000"}));
                c.frames = 1;
            }
            c.loop = cf.flag("loop", true);
            c.root_speed = read_ranged(cf, "root_speed", 0.0f, 0.0f, 100.0f);
            c.joint_track.assign(rig.joints.size(), -1);
            const std::size_t frames = static_cast<std::size_t>(c.frames);
            const json::Value* tracks = cf.req("tracks");
            if (tracks != nullptr && !tracks->is_array()) {
                diag.error(*tracks, cat({where, ".tracks must be an array"}));
            } else if (tracks != nullptr) {
                for (std::size_t ti = 0; ti < tracks->size(); ++ti) {
                    const std::string tw = cat({where, ".tracks[", fmt_int(static_cast<std::int64_t>(ti)), "]"});
                    json::Fields tf(tracks->at(ti), diag, tw);
                    if (!tf.valid()) continue;
                    ClipTrack t;
                    t.joint = joint_ref(tf, rig, "joint", true);
                    if (const json::Value* rot = tf.opt("rot")) {
                        if (read_flat(*rot, frames * 4, flat, diag, cat({tw, ".rot (frames x 4)"}))) {
                            t.rot.resize(frames);
                            for (std::size_t k = 0; k < frames; ++k) {
                                Quat q{flat[4 * k], flat[4 * k + 1], flat[4 * k + 2], flat[4 * k + 3]};
                                if (!(dot(q, q) > 1e-8f)) {
                                    diag.error(*rot, cat({tw, ".rot: zero quaternion at frame ",
                                                          fmt_int(static_cast<std::int64_t>(k))}));
                                    q = Quat{};
                                }
                                q = normalized(q);
                                // Same hemisphere as the previous frame: interpolation takes the short way.
                                if (k > 0 && dot(q, t.rot[k - 1]) < 0.0f) q = Quat{-q.x, -q.y, -q.z, -q.w};
                                t.rot[k] = q;
                            }
                        }
                    }
                    if (const json::Value* pos = tf.opt("pos")) {
                        if (read_flat(*pos, frames * 3, flat, diag, cat({tw, ".pos (frames x 3)"}))) {
                            t.pos.resize(frames);
                            for (std::size_t k = 0; k < frames; ++k) {
                                t.pos[k] = Vec3{flat[3 * k], flat[3 * k + 1], flat[3 * k + 2]};
                            }
                        }
                    }
                    tf.finish();
                    if (t.joint == no_index) continue;
                    if (t.rot.empty() && t.pos.empty()) {
                        diag.warn(tracks->at(ti), cat({tw, ": track without rot or pos ignored"}));
                        continue;
                    }
                    const std::size_t ju = static_cast<std::size_t>(t.joint);
                    if (c.joint_track[ju] >= 0) {
                        diag.error(tracks->at(ti), cat({tw, ": a second track for joint \"", rig.joints[ju].name, "\""}));
                        continue;
                    }
                    c.joint_track[ju] = static_cast<std::int32_t>(c.tracks.size());
                    c.tracks.push_back(std::move(t));
                }
            }
            if (const json::Value* events = opt_array(cf, "events", where)) {
                for (std::size_t ei = 0; ei < events->size(); ++ei) {
                    const std::string ew = cat({where, ".events[", fmt_int(static_cast<std::int64_t>(ei)), "]"});
                    json::Fields ef(events->at(ei), diag, ew);
                    if (!ef.valid()) continue;
                    ClipEvent e;
                    e.frame = ef.int32("frame", 0);
                    e.name = ef.id("name");
                    ef.finish();
                    if (e.frame < 0 || e.frame >= c.frames) {
                        diag.error(events->at(ei), cat({ew, ".frame must be 0..frames-1"}));
                        continue;
                    }
                    if (e.name.empty()) continue;
                    // Keep sorted by frame (stable).
                    std::size_t pos = c.events.size();
                    while (pos > 0 && c.events[pos - 1].frame > e.frame) --pos;
                    c.events.insert(c.events.begin() + static_cast<std::ptrdiff_t>(pos), std::move(e));
                }
            }
            cf.finish();
            for (const Clip& other : out.clips) {
                if (!c.name.empty() && other.name == c.name) {
                    diag.error(clips->at(ci), cat({where, ": duplicate clip name \"", c.name, "\""}));
                }
            }
            out.clips.push_back(std::move(c));
        }
    }
    f.finish();
    collect(diag, errors);
    return diag.ok();
}

// ---------------------------------------------------------------- loading with fallbacks

void make_placeholder_rig(std::string_view id, Rig& out) {
    out = Rig{};
    out.id = is_valid_id(id) ? std::string(id) : std::string("placeholder");
    out.clips = out.id;
    out.height = 1.0f;
    RigJoint root;
    root.name = "root";
    out.joints.push_back(root);
    RigPart body;
    body.name = "body";
    body.joint = 0;
    body.asset = "tmp_puppet";
    body.local.pos = Vec3{0.0f, 0.5f, 0.0f};
    body.local.scale = Vec3{0.4f, 1.0f, 0.3f};
    out.parts.push_back(body);
}

bool load_puppet_data(const FileLoader& loader, std::string_view rig_id, Rig& rig, ClipSet& clips,
                      std::vector<std::string>& errors) {
    clips = ClipSet{};
    std::string text;
    const std::string rig_path = cat({"rigs/", rig_id, ".json"});
    bool ok = true;
    if (!is_valid_id(rig_id) || !loader || !loader(rig_path, text)) {
        errors.push_back(cat({rig_path, ": cannot read the rig (placeholder puppet used)"}));
        make_placeholder_rig(rig_id, rig);
        return false;
    }
    if (!parse_rig_json(rig_path, text, rig, errors)) {
        errors.push_back(cat({rig_path, ": rig rejected (placeholder puppet used)"}));
        make_placeholder_rig(rig_id, rig);
        return false;
    }
    const std::string clip_path = cat({"clips/", rig.clips, ".json"});
    text.clear();
    if (!loader(clip_path, text)) {
        errors.push_back(cat({clip_path, ": cannot read the clips (rest pose used)"}));
        ok = false;
    } else if (!parse_clips_json(clip_path, text, rig, clips, errors)) {
        errors.push_back(cat({clip_path, ": clips rejected (rest pose used)"}));
        clips = ClipSet{};
        ok = false;
    }
    if (clips.id.empty()) clips.id = rig.clips;
    if (clips.rig.empty()) clips.rig = rig.id;
    return ok;
}

}  // namespace st
