// st_lab_body.cpp - the heroine's skinned body driven by the lab (body stage 1). See st_lab_body.h.
// The solve mirrors pipeline/body/solve.py line by line (the names of its functions are kept in the comments).
#include "st_lab_body.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): the figure's rest file (body stage 1)
#include "Core/st_str.h"  // lint-allow(header): the rest file's messages (body stage 1)

namespace stdemo {

namespace body_detail {

constexpr double pi = 3.14159265358979323846;

BodyV3 add(BodyV3 a, BodyV3 b) {
    return BodyV3{a.x + b.x, a.y + b.y, a.z + b.z};
}

BodyV3 sub(BodyV3 a, BodyV3 b) {
    return BodyV3{a.x - b.x, a.y - b.y, a.z - b.z};
}

BodyV3 mul(BodyV3 a, double s) {
    return BodyV3{a.x * s, a.y * s, a.z * s};
}

double dot(BodyV3 a, BodyV3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

BodyV3 cross(BodyV3 a, BodyV3 b) {
    return BodyV3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

double length(BodyV3 a) {
    return std::sqrt(dot(a, a));
}

// norm(a, fallback): a unit vector, or the fallback when a is (nearly) zero
BodyV3 norm_or(BodyV3 a, BodyV3 fallback) {
    const double n = length(a);
    return n > 1.0e-9 ? mul(a, 1.0 / n) : fallback;
}

BodyV3 norm(BodyV3 a) {
    return norm_or(a, BodyV3{0.0, 1.0, 0.0});
}

BodyV3 lerp(BodyV3 a, BodyV3 b, double t) {
    return add(a, mul(sub(b, a), t));
}

// v without its component along the unit axis
BodyV3 perp(BodyV3 v, BodyV3 axis) {
    return sub(v, mul(axis, dot(v, axis)));
}

BodyV3 v3(st::Vec3 v) {
    return BodyV3{static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z)};
}

BodyM3 cols(BodyV3 x, BodyV3 y, BodyV3 z) {
    BodyM3 r;
    r.m = {x.x, y.x, z.x, x.y, y.y, z.y, x.z, y.z, z.z};
    return r;
}

BodyV3 col(const BodyM3& a, std::size_t c) {
    return BodyV3{a.m[c], a.m[3 + c], a.m[6 + c]};
}

// delta(target aim, target hint, rest aim, rest hint)
BodyM3 delta(BodyV3 aim, BodyV3 hint, BodyV3 rest_aim, BodyV3 rest_hint) {
    return body_mul(body_frame(aim, hint), body_transpose(body_frame(rest_aim, rest_hint)));
}

// bend_dir: which way a limb bends (its middle joint's offset from the root-end line, plus a 2 mm lean)
BodyV3 bend_dir(BodyV3 root, BodyV3 mid, BodyV3 end, BodyV3 lean) {
    const BodyV3 dh = norm(sub(end, root));
    return add(perp(sub(mid, root), dh), mul(lean, 0.002));
}

// Rodrigues: v turned by angle about the unit axis
BodyV3 turn(BodyV3 v, BodyV3 axis, double angle) {
    const double c = std::cos(angle);
    const double s = std::sin(angle);
    return add(add(mul(v, c), mul(cross(axis, v), s)), mul(axis, dot(axis, v) * (1.0 - c)));
}

struct TwoBone {
    BodyV3 mid;
    BodyV3 end;
    BodyV3 k;
    double short_by = 0.0;
};

// two_bone: the middle joint and the reached end of a limb of lengths l1, l2 from root toward target, bending toward
// bend_hint; an unreachable target is clamped and reported by short_by
TwoBone two_bone(BodyV3 root, BodyV3 target, double l1, double l2, BodyV3 bend_hint) {
    const BodyV3 d = sub(target, root);
    const double dist = length(d);
    const BodyV3 dh = norm_or(d, BodyV3{0.0, -1.0, 0.0});
    const double lo = std::fabs(l1 - l2) + 1.0e-4;
    const double hi = l1 + l2 - 1.0e-6;
    const double reach = dist < lo ? lo : (dist > hi ? hi : dist);
    const double a = (l1 * l1 - l2 * l2 + reach * reach) / (2.0 * reach);
    const double hh = l1 * l1 - a * a;
    const double h = std::sqrt(hh > 0.0 ? hh : 0.0);
    const BodyV3 pk = perp(bend_hint, dh);
    BodyV3 k = norm_or(pk, BodyV3{});
    if (length(pk) <= 1.0e-9) k = norm(perp(BodyV3{1.0, 0.0, 0.0}, dh));
    TwoBone out;
    out.mid = add(add(root, mul(dh, a)), mul(k, h));
    out.end = add(root, mul(dh, reach));
    out.k = k;
    out.short_by = dist - hi > 0.0 ? dist - hi : 0.0;
    return out;
}

bool read_v3(const st::json::Value* v, BodyV3& out) {
    if (v == nullptr || !v->is_array() || v->size() != 3) return false;
    for (std::size_t i = 0; i < 3; ++i) {
        if (!v->at(i).is_number()) return false;
    }
    out = BodyV3{v->at(0).as_double(0.0), v->at(1).as_double(0.0), v->at(2).as_double(0.0)};
    return true;
}

// the torso's bones and the frame each takes (solve.py's TORSO)
constexpr std::array<std::string_view, 9> torso_names = {"pelvis", "spine_01", "spine_02", "spine_03", "spine_04",
                                                         "spine_05", "neck_01", "neck_02", "head"};
constexpr std::array<std::int32_t, 9> torso_keys = {body_key_pelvis, body_key_waist, body_key_waist, body_key_waist,
                                                    body_key_chest, body_key_chest, body_key_neck, body_key_neck,
                                                    body_key_head};

}  // namespace body_detail

// ------------------------------------------------------------------------------------------------- small maths

BodyM3 body_mul(const BodyM3& a, const BodyM3& b) {
    BodyM3 r;
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j];
        }
    }
    return r;
}

BodyM3 body_transpose(const BodyM3& a) {
    BodyM3 r;
    r.m = {a.m[0], a.m[3], a.m[6], a.m[1], a.m[4], a.m[7], a.m[2], a.m[5], a.m[8]};
    return r;
}

BodyV3 body_apply(const BodyM3& a, BodyV3 v) {
    return BodyV3{a.m[0] * v.x + a.m[1] * v.y + a.m[2] * v.z, a.m[3] * v.x + a.m[4] * v.y + a.m[5] * v.z,
                  a.m[6] * v.x + a.m[7] * v.y + a.m[8] * v.z};
}

double body_det(const BodyM3& a) {
    const std::array<double, 9>& m = a.m;
    return m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]);
}

BodyM3 body_frame(BodyV3 aim, BodyV3 hint) {
    using namespace body_detail;
    const BodyV3 y = norm(aim);
    const BodyV3 px = perp(hint, y);
    BodyV3 x;
    if (length(px) > 1.0e-9) {
        x = norm(px);
    } else {   // the hint lies along the aim: any perpendicular will do
        x = norm(perp(std::fabs(y.x) < 0.9 ? BodyV3{1.0, 0.0, 0.0} : BodyV3{0.0, 0.0, 1.0}, y));
    }
    return cols(x, y, cross(x, y));
}

BodyQuat body_quat(const BodyM3& a) {
    const std::array<double, 9>& m = a.m;
    const double tr = m[0] + m[4] + m[8];
    BodyQuat q;
    if (tr > 0.0) {
        const double s = std::sqrt(tr + 1.0) * 2.0;
        q = BodyQuat{0.25 * s, (m[7] - m[5]) / s, (m[2] - m[6]) / s, (m[3] - m[1]) / s};
    } else if (m[0] > m[4] && m[0] > m[8]) {
        const double s = std::sqrt(1.0 + m[0] - m[4] - m[8]) * 2.0;
        q = BodyQuat{(m[7] - m[5]) / s, 0.25 * s, (m[1] + m[3]) / s, (m[2] + m[6]) / s};
    } else if (m[4] > m[8]) {
        const double s = std::sqrt(1.0 + m[4] - m[0] - m[8]) * 2.0;
        q = BodyQuat{(m[2] - m[6]) / s, (m[1] + m[3]) / s, 0.25 * s, (m[5] + m[7]) / s};
    } else {
        const double s = std::sqrt(1.0 + m[8] - m[0] - m[4]) * 2.0;
        q = BodyQuat{(m[3] - m[1]) / s, (m[2] + m[6]) / s, (m[5] + m[7]) / s, 0.25 * s};
    }
    if (q.w < 0.0) q = BodyQuat{-q.w, -q.x, -q.y, -q.z};
    return q;
}

void body_to_unreal(BodyV3 p, const BodyM3& r, BodyV3& p_out, BodyM3& r_out) {
    BodyM3 mp;
    mp.m = {1.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 1.0, 0.0};
    p_out = body_detail::mul(body_apply(mp, p), 100.0);
    r_out = body_mul(body_mul(mp, r), body_transpose(mp));
}

// ------------------------------------------------------------------------------------------------- the rest file

std::int32_t body_bone(const BodyRest& rest, std::string_view name) {
    for (std::size_t i = 0; i < rest.bones.size(); ++i) {
        if (rest.bones[i].name == name) return static_cast<std::int32_t>(i);
    }
    return -1;
}

bool parse_body_rest(std::string_view text, BodyRest& out, std::vector<std::string>& messages) {
    using namespace body_detail;
    out = BodyRest{};
    st::json::Value root;
    st::json::ParseError pe;
    if (!st::json::parse(text, root, pe)) {
        messages.push_back(pe.format("rest"));
        return false;
    }
    const st::json::Value* bones = root.find("bones");
    if (!root.is_object() || bones == nullptr || !bones->is_array() || bones->size() == 0) {
        messages.push_back("rest: no \"bones\" list");
        return false;
    }
    if (const st::json::Value* src = root.find("source")) out.source = std::string(src->as_string());
    for (std::size_t i = 0; i < bones->size(); ++i) {
        const st::json::Value& b = bones->at(i);
        BodyBone bone;
        const st::json::Value* name = b.find("name");
        const st::json::Value* parent = b.find("parent");
        const st::json::Value* rot = b.find("rot");
        if (name == nullptr || parent == nullptr || !read_v3(b.find("head"), bone.head) || rot == nullptr || !rot->is_array() ||
            rot->size() != 9) {
            messages.push_back("rest: bone " + st::fmt_int(static_cast<std::int64_t>(i)) + " is incomplete");
            return false;
        }
        bone.name = std::string(name->as_string());
        bone.parent = static_cast<std::int32_t>(std::lround(parent->as_double(-1.0)));
        if (bone.parent >= static_cast<std::int32_t>(i)) {
            messages.push_back("rest: bone " + bone.name + " comes before its parent");
            return false;
        }
        std::array<double, 9> r = {};
        for (std::size_t k = 0; k < 9; ++k) r[k] = rot->at(k).as_double(0.0);
        // the file's rotations are rounded: made orthonormal again (columns Y, X kept as the frame's aim and hint)
        bone.rot = body_frame(BodyV3{r[1], r[4], r[7]}, BodyV3{r[0], r[3], r[6]});
        out.bones.push_back(bone);
    }
    const st::json::Value* hip_h = root.find("hip_h");
    const st::json::Value* ankle_h = root.find("ankle_h");
    if (hip_h == nullptr || ankle_h == nullptr) {
        messages.push_back("rest: hip_h and ankle_h are needed");
        return false;
    }
    out.hip_h = hip_h->as_double(0.0);
    out.ankle_h = ankle_h->as_double(0.0);
    bool ok = true;
    auto need = [&](std::string_view n) {
        const std::int32_t i = body_bone(out, n);
        if (i < 0) {
            messages.push_back("rest: the solve drives the bone " + std::string(n) + ", which the figure lacks");
            ok = false;
        }
        return i;
    };
    for (std::size_t k = 0; k < torso_names.size(); ++k) out.torso[k] = need(torso_names[k]);
    out.pelvis = out.torso[0];
    const std::array<std::string_view, 2> sfx = {"_l", "_r"};
    for (std::size_t k = 0; k < 2; ++k) {
        const std::string s(sfx[k]);
        out.clavicle[k] = need("clavicle" + s);
        BodyLimb& lg = out.leg[k];
        lg.a = need("thigh" + s);
        lg.b = need("calf" + s);
        lg.c = need("foot" + s);
        lg.tip = need("ball" + s);
        BodyLimb& am = out.arm[k];
        am.a = need("upperarm" + s);
        am.b = need("lowerarm" + s);
        am.c = need("hand" + s);
        am.tip = need("middle_01" + s);
        am.knuck_from = need("pinky_metacarpal" + s);
        am.knuck_to = need("index_metacarpal" + s);
    }
    if (!ok) return false;
    auto head = [&](std::int32_t i) { return out.bones[static_cast<std::size_t>(i)].head; };
    out.hip_mid = mul(add(head(out.leg[0].a), head(out.leg[1].a)), 0.5);
    for (std::size_t k = 0; k < 2; ++k) {
        BodyLimb& lg = out.leg[k];
        lg.l1 = length(sub(head(lg.b), head(lg.a)));
        lg.l2 = length(sub(head(lg.c), head(lg.b)));
        lg.bend = bend_dir(head(lg.a), head(lg.b), head(lg.c), BodyV3{1.0, 0.0, 0.0});
        BodyLimb& am = out.arm[k];
        am.l1 = length(sub(head(am.b), head(am.a)));
        am.l2 = length(sub(head(am.c), head(am.b)));
        am.bend = bend_dir(head(am.a), head(am.b), head(am.c), BodyV3{-1.0, 0.0, 0.0});
    }
    // the coat skirt (rig_extras.py): eight chains of three bones, or none
    if (const st::json::Value* sk = root.find("skirt")) {
        const st::json::Value* chains = sk->find("chains");
        if (chains == nullptr || !chains->is_array() || chains->size() < 2 || chains->size() > static_cast<std::size_t>(body_skirt_chains)) {
            messages.push_back("rest: \"skirt\" needs two to eight chains");
            return false;
        }
        if (const st::json::Value* r = sk->find("thigh_radius")) out.skirt.thigh_radius = r->as_double(0.09);
        for (std::size_t c = 0; c < chains->size(); ++c) {
            const st::json::Value& ch = chains->at(c);
            const st::json::Value* names = ch.find("bones");
            const st::json::Value* pts = ch.find("points");
            if (names == nullptr || !names->is_array() || names->size() != static_cast<std::size_t>(body_skirt_bones) || pts == nullptr ||
                !pts->is_array() || pts->size() != static_cast<std::size_t>(body_skirt_bones + 1)) {
                messages.push_back("rest: skirt chain " + st::fmt_int(static_cast<std::int64_t>(c)) + " needs 3 bones and 4 points");
                return false;
            }
            if (const st::json::Value* a = ch.find("angle_deg")) out.skirt.angle_deg[c] = a->as_double(0.0);
            for (std::size_t j = 0; j < static_cast<std::size_t>(body_skirt_bones); ++j) {
                const std::int32_t bi = body_bone(out, names->at(j).as_string());
                if (bi < 0) {
                    messages.push_back("rest: the skirt's bone " + std::string(names->at(j).as_string()) + " is not among the bones");
                    return false;
                }
                out.skirt.bone[c][j] = bi;
            }
            for (std::size_t j = 0; j < static_cast<std::size_t>(body_skirt_bones + 1); ++j) {
                if (!read_v3(&pts->at(j), out.skirt.point[c][j])) {
                    messages.push_back("rest: a skirt point is not [x, y, z]");
                    return false;
                }
            }
        }
        out.skirt.count = static_cast<std::int32_t>(chains->size());
        out.skirt.present = true;
    }
    // a free braid / ponytail (rig_extras.py), or none
    if (const st::json::Value* hr = root.find("hair")) {
        const st::json::Value* names = hr->find("bones");
        if (names == nullptr || !names->is_array() || names->size() > static_cast<std::size_t>(body_hair_max)) {
            messages.push_back("rest: \"hair\" needs a list of at most 8 bones");
            return false;
        }
        for (std::size_t j = 0; j < names->size(); ++j) {
            const std::int32_t bi = body_bone(out, names->at(j).as_string());
            if (bi < 0) {
                messages.push_back("rest: the hair's bone " + std::string(names->at(j).as_string()) + " is not among the bones");
                return false;
            }
            out.hair.bone[j] = bi;
        }
        out.hair.count = static_cast<std::int32_t>(names->size());
    }
    return true;
}

FigureMeasures figure_measures_of(const BodyRest& rest) {
    using namespace body_detail;
    auto h = [&](std::string_view n) {
        const std::int32_t i = body_bone(rest, n);
        return i >= 0 ? rest.bones[static_cast<std::size_t>(i)].head : BodyV3{};
    };
    auto dist = [&](std::string_view a, std::string_view b) { return length(sub(h(a), h(b))); };
    auto f = [](double v) { return static_cast<float>(v); };
    FigureMeasures m;
    const double thigh = 0.5 * (dist("thigh_l", "calf_l") + dist("thigh_r", "calf_r"));
    m.thigh_len = f(thigh);
    m.shin_len = f(rest.hip_h - thigh - rest.ankle_h);
    m.ankle_h = f(rest.ankle_h);
    m.hip_half = f(0.5 * std::fabs(h("thigh_l").z - h("thigh_r").z));
    const double ua_l = dist("upperarm_l", "lowerarm_l");
    const double ua_r = dist("upperarm_r", "lowerarm_r");
    const double fa_l = dist("lowerarm_l", "hand_l");
    const double fa_r = dist("lowerarm_r", "hand_r");
    m.upper_arm_len = f(ua_l < ua_r ? ua_l : ua_r);
    m.forearm_len = f(fa_l < fa_r ? fa_l : fa_r);
    m.pelvis_up = f(h("spine_01").y - rest.hip_h);
    m.waist_len = f(h("spine_04").y - h("spine_01").y);
    m.chest_len = f(h("neck_01").y - h("spine_04").y);
    m.neck_len = f(h("head").y - h("neck_01").y);
    const double sh_y = 0.5 * (h("upperarm_l").y + h("upperarm_r").y);
    const double sh_x = 0.5 * (h("upperarm_l").x + h("upperarm_r").x);
    m.shoulder_half = f(0.5 * std::fabs(h("upperarm_l").z - h("upperarm_r").z));
    m.shoulder_down = f(h("neck_01").y - sh_y);
    m.shoulder_back = f(h("spine_04").x - sh_x);
    return m;
}

// ------------------------------------------------------------------------------------------------- the frames

BodyFrames body_frames_derived(const FigureSkeleton& sk) {
    using namespace body_detail;
    const BodyV3 up_p = sub(v3(sk.waist), v3(sk.pelvis));
    const BodyV3 side_p = sub(v3(sk.hip[0]), v3(sk.hip[1]));              // toward her left
    const BodyV3 side_c = sub(v3(sk.shoulder[0]), v3(sk.shoulder[1]));
    const BodyV3 fwd_p = cross(norm(up_p), norm(side_p));                  // up x left = forward
    const BodyV3 fwd_c = cross(norm(sub(v3(sk.neck), v3(sk.chest))), norm(side_c));
    const double yaw = static_cast<double>(sk.head_yaw);
    const BodyV3 fwd_h{std::cos(yaw), 0.0, std::sin(yaw)};
    BodyFrames fr;
    fr.aim[body_key_pelvis] = up_p;
    fr.hint[body_key_pelvis] = fwd_p;
    fr.aim[body_key_waist] = sub(v3(sk.chest), v3(sk.waist));
    fr.hint[body_key_waist] = norm(add(norm(fwd_p), norm(fwd_c)));
    fr.aim[body_key_chest] = sub(v3(sk.neck), v3(sk.chest));
    fr.hint[body_key_chest] = fwd_c;
    fr.aim[body_key_neck] = sub(v3(sk.head), v3(sk.neck));
    fr.hint[body_key_neck] = norm(add(norm(fwd_c), fwd_h));
    fr.aim[body_key_head] = sub(v3(sk.head), v3(sk.neck));
    fr.hint[body_key_head] = fwd_h;
    return fr;
}

BodyFrames body_frames_exact(const FigureSkeleton& sk, const FigureFrames& f) {
    using namespace body_detail;
    BodyFrames fr;
    fr.aim[body_key_pelvis] = v3(f.pelvis[1]);
    fr.hint[body_key_pelvis] = v3(f.pelvis[0]);
    fr.aim[body_key_waist] = v3(f.waist[1]);
    fr.hint[body_key_waist] = v3(f.waist[0]);
    fr.aim[body_key_chest] = v3(f.chest[1]);
    fr.hint[body_key_chest] = v3(f.chest[0]);
    fr.aim[body_key_neck] = sub(v3(f.neck_top), v3(sk.neck));
    fr.hint[body_key_neck] = norm(add(norm(v3(f.chest[0])), norm(v3(f.head[0]))));
    fr.aim[body_key_head] = v3(f.head[1]);
    fr.hint[body_key_head] = v3(f.head[0]);
    return fr;
}

// ------------------------------------------------------------------------------------------------- the solve

void body_solve(const BodyRest& rest, const FigureSkeleton& sk, const BodyFrames& fr, double lab_leg, double lab_ankle,
                BodyPose& out) {
    using namespace body_detail;
    const std::size_t n = rest.bones.size();
    out.pos.assign(n, BodyV3{});
    out.rot.assign(n, BodyM3{});
    out.short_leg = {};
    out.short_arm = {};
    // < 0: the figure's legs are shorter than the lab's; the pelvis comes down in proportion to how high the lab holds
    // it above her feet (0 when the lab has her measures)
    const double hh = static_cast<double>(sk.hip_height);
    const double drop = (rest.hip_h / lab_leg - 1.0) * (hh > 0.0 ? hh : 0.0);
    const BodyV3 dv{0.0, drop, 0.0};
    const BodyV3 up_shift{0.0, rest.ankle_h - lab_ankle, 0.0};   // the ankle sits higher above the sole on the figure
    std::vector<BodyM3> dl(n);                                     // each bone's delta (has: driven)
    std::vector<bool> has(n, false);
    for (std::size_t k = 0; k < rest.torso.size(); ++k) {
        const std::size_t i = static_cast<std::size_t>(rest.torso[k]);
        const std::size_t key = static_cast<std::size_t>(torso_keys[k]);
        dl[i] = delta(fr.aim[key], fr.hint[key], BodyV3{0.0, 1.0, 0.0}, BodyV3{1.0, 0.0, 0.0});
        has[i] = true;
    }
    const std::size_t sp5 = static_cast<std::size_t>(rest.torso[5]);
    for (std::size_t k = 0; k < 2; ++k) {                          // the clavicles ride the chest
        const std::size_t c = static_cast<std::size_t>(rest.clavicle[k]);
        dl[c] = dl[sp5];
        has[c] = true;
    }
    auto rest_head = [&](std::int32_t i) { return rest.bones[static_cast<std::size_t>(i)].head; };
    auto rest_rot = [&](std::size_t i) -> const BodyM3& { return rest.bones[i].rot; };
    auto aim = [&](std::int32_t a, std::int32_t b) { return sub(rest_head(b), rest_head(a)); };
    auto place = [&](std::size_t i) {
        const std::int32_t p = rest.bones[i].parent;
        BodyM3 d;
        if (p < 0) {
            out.pos[i] = rest.bones[i].head;
            if (has[i]) d = dl[i];
        } else {
            const std::size_t pi_ = static_cast<std::size_t>(p);
            const BodyM3 dp = body_mul(out.rot[pi_], body_transpose(rest_rot(pi_)));   // the parent's delta
            out.pos[i] = add(out.pos[pi_], body_apply(dp, sub(rest.bones[i].head, rest.bones[pi_].head)));
            d = has[i] ? dl[i] : dp;
        }
        out.rot[i] = body_mul(d, rest_rot(i));
    };
    // 1. the root and the pelvis: the figure's hip midpoint goes to the lab's pelvis (lowered by drop)
    const std::size_t pelvis_i = static_cast<std::size_t>(rest.pelvis);
    for (std::size_t i = 0; i < pelvis_i; ++i) place(i);
    const BodyV3 target_mid = add(v3(sk.pelvis), dv);
    out.pos[pelvis_i] = add(target_mid, body_apply(dl[pelvis_i], sub(rest.bones[pelvis_i].head, rest.hip_mid)));
    out.rot[pelvis_i] = body_mul(dl[pelvis_i], rest_rot(pelvis_i));
    // 2. the torso and everything without IK, parent first; limbs are solved when their root is placed
    const BodyV3 pelvis_hint = norm(fr.hint[body_key_pelvis]);
    const BodyV3 chest_back = mul(norm(fr.hint[body_key_chest]), -1.0);
    for (std::size_t i = pelvis_i + 1; i < n; ++i) {
        const std::int32_t ii = static_cast<std::int32_t>(i);
        std::int32_t kind = -1;   // 0 a leg, 1 an arm
        std::size_t k = 0;
        for (std::size_t s = 0; s < 2; ++s) {
            if (rest.leg[s].a == ii) {
                kind = 0;
                k = s;
            } else if (rest.arm[s].a == ii) {
                kind = 1;
                k = s;
            }
        }
        place(i);                                                  // (a limb's root: its head by FK)
        if (kind < 0) continue;
        const BodyLimb& lb = kind == 0 ? rest.leg[k] : rest.arm[k];
        BodyV3 target;
        BodyV3 bend;
        if (kind == 0) {
            target = add(v3(sk.ankle[k]), up_shift);
            bend = bend_dir(v3(sk.hip[k]), v3(sk.knee[k]), v3(sk.ankle[k]), pelvis_hint);
        } else {
            target = add(v3(sk.on_pole[k] ? sk.grip[k] : sk.hand[k]), dv);
            bend = bend_dir(v3(sk.shoulder[k]), v3(sk.elbow[k]), v3(sk.hand[k]), chest_back);
        }
        const TwoBone tb = two_bone(out.pos[i], target, lb.l1, lb.l2, bend);
        if (kind == 0) {
            out.short_leg[k] = tb.short_by;
        } else {
            out.short_arm[k] = tb.short_by;
        }
        dl[i] = delta(sub(tb.mid, out.pos[i]), tb.k, aim(lb.a, lb.b), lb.bend);
        has[i] = true;
        out.rot[i] = body_mul(dl[i], rest_rot(i));
        const std::size_t bi = static_cast<std::size_t>(lb.b);
        const std::size_t ci = static_cast<std::size_t>(lb.c);
        dl[bi] = delta(sub(tb.end, tb.mid), tb.k, aim(lb.b, lb.c), lb.bend);
        has[bi] = true;
        if (kind == 0) {
            // the foot aims at the lab's toe; its roll from the shin (a pointed foot keeps its sole under it)
            const BodyV3 toe = sub(v3(sk.toe[k]), v3(sk.ankle[k]));
            dl[ci] = delta(toe, sub(tb.mid, tb.end), aim(lb.c, lb.tip), aim(lb.c, lb.b));
            has[ci] = true;
        } else if (sk.on_pole[k]) {
            // a hand on the pole: turned about the wrist so that its knuckle line lies along the pole
            const BodyM3& d_fore = dl[bi];
            const BodyV3 aim_now = body_apply(d_fore, aim(lb.c, lb.tip));
            const BodyV3 knuck_now = body_apply(d_fore, aim(lb.knuck_from, lb.knuck_to));
            BodyV3 pd = norm(sub(v3(sk.pole_tip), v3(sk.pole_foot)));
            if (dot(pd, knuck_now) < 0.0) pd = mul(pd, -1.0);
            const BodyV3 aim_t = perp(aim_now, pd);
            if (length(aim_t) > 1.0e-4) {
                dl[ci] = delta(aim_t, pd, aim(lb.c, lb.tip), aim(lb.knuck_from, lb.knuck_to));
                has[ci] = true;
            }
        }
    }
    out.drop = drop;
}

BodyM3 body_delta(const BodyRest& rest, const BodyPose& pose, std::int32_t bone) {
    const std::size_t i = static_cast<std::size_t>(bone);
    return body_mul(pose.rot[i], body_transpose(rest.bones[i].rot));
}

// ------------------------------------------------------------------------------------------------- the skirt

namespace body_detail {

// the chain's spring frequency by where it hangs round her (front 1.1 Hz, sides 1.25, back 1.4; blended between)
double chain_freq(const BodySkirtTuning& t, double angle_deg) {
    const double c = std::cos(angle_deg * pi / 180.0);       // 1 front, 0 side, -1 back
    return c >= 0.0 ? t.freq_side + (t.freq_front - t.freq_side) * c : t.freq_side + (t.freq_back - t.freq_side) * (-c);
}

// push p out of the capsule a-b of radius r (toward `away` when p lies on its axis)
void push_out(BodyV3& p, BodyV3 a, BodyV3 b, double r, BodyV3 away) {
    const BodyV3 ab = sub(b, a);
    const double l2 = dot(ab, ab);
    double t = l2 > 1.0e-12 ? dot(sub(p, a), ab) / l2 : 0.0;
    t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
    const BodyV3 q = add(a, mul(ab, t));
    const BodyV3 d = sub(p, q);
    const double dl = length(d);
    if (dl >= r) return;
    const BodyV3 dir = dl > 1.0e-6 ? mul(d, 1.0 / dl) : norm(perp(away, norm(ab)));
    p = add(q, mul(dir, r));
}

}  // namespace body_detail

void body_skirt_step(const BodyRest& rest, const BodySkirtTuning& t, double speed, bool air, double dt, BodySkirt& state,
                     BodyPose& pose) {
    using namespace body_detail;
    if (!rest.skirt.present || pose.pos.size() != rest.bones.size()) return;
    const BodySkirtRest& sr = rest.skirt;
    const std::size_t nc = static_cast<std::size_t>(sr.count > 0 ? sr.count : body_skirt_chains);
    // the ring ties chain c to the next one round her unless they are the two edges of an opening (> 50 degrees apart)
    auto tied = [&](std::size_t c) {
        if (nc == static_cast<std::size_t>(body_skirt_chains)) return true;
        const std::size_t e = (c + 1) % nc;
        const double gap = std::fmod(sr.angle_deg[e] - sr.angle_deg[c] + 720.0, 360.0);
        return gap > 0.0 && gap <= 50.0;
    };
    const std::size_t nj = static_cast<std::size_t>(body_skirt_bones);
    const std::size_t pel = static_cast<std::size_t>(rest.pelvis);
    const BodyM3 dp = body_delta(rest, pose, rest.pelvis);
    auto world = [&](BodyV3 p) { return add(pose.pos[pel], body_apply(dp, sub(p, rest.bones[pel].head))); };
    // her heading only (a turn about the world's up): what "hanging as at rest" means while her pelvis tilts
    const BodyV3 fw = body_apply(dp, BodyV3{1.0, 0.0, 0.0});
    const BodyV3 fwh = norm_or(BodyV3{fw.x, 0.0, fw.z}, BodyV3{1.0, 0.0, 0.0});
    const BodyM3 yaw_only = cols(fwh, BodyV3{0.0, 1.0, 0.0}, cross(fwh, BodyV3{0.0, 1.0, 0.0}));
    // the bell: eased speed and tilt
    const double ease_s = 1.0 - std::exp(-dt / 0.15);
    state.speed += (speed - state.speed) * ease_s;
    const double run = state.speed / t.run_speed;
    const double bell = t.bell_rest_deg + t.bell_run_deg * (run < 1.0 ? (run > 0.0 ? run : 0.0) : 1.0) + (air ? t.bell_air_deg : 0.0);
    state.bell_deg += (bell - state.bell_deg) * (state.ready ? 1.0 - std::exp(-dt / 0.10) : 1.0);
    const double tilt = state.bell_deg * pi / 180.0;
    // the drag: against her motion (round 2: her pelvis' eased velocity, its up-down part at drag_lift), growing with
    // her eased speed; with no motion to speak of, toward her back as before
    if (state.ready) {
        const BodyV3 v_now = mul(sub(pose.pos[pel], state.last_pelvis), 1.0 / dt);
        state.vel = add(state.vel, mul(sub(v_now, state.vel), 1.0 - std::exp(-dt / 0.10)));
    }
    state.last_pelvis = pose.pos[pel];
    const BodyV3 mv{state.vel.x, state.vel.y * t.drag_lift, state.vel.z};
    const double mv_len = length(mv);
    const double run_mv = mv_len / t.run_speed;
    const double drag_k = t.drag_lift > 0.0 ? run_mv : run;
    const double trail = t.trail_run_deg * (drag_k < 1.0 ? (drag_k > 0.0 ? drag_k : 0.0) : 1.0) * pi / 180.0;
    const BodyV3 against = (t.drag_lift > 0.0 && mv_len > 0.05) ? mul(mv, -1.0 / mv_len) : mul(fwh, -1.0);
    const BodyV3 back_axis = norm_or(cross(BodyV3{0.0, -1.0, 0.0}, against), norm(cross(BodyV3{0.0, -1.0, 0.0}, mul(fwh, -1.0))));
    // each bone's target direction in the world now
    std::array<std::array<BodyV3, body_skirt_bones>, body_skirt_chains> dir = {};
    std::array<std::array<double, body_skirt_bones>, body_skirt_chains> len = {};
    for (std::size_t c = 0; c < nc; ++c) {
        const BodyV3 r0 = sr.point[c][0];
        const BodyV3 rad = norm_or(BodyV3{r0.x - rest.hip_mid.x, 0.0, r0.z - rest.hip_mid.z},
                                   BodyV3{std::cos(sr.angle_deg[c] * pi / 180.0), 0.0, std::sin(sr.angle_deg[c] * pi / 180.0)});
        const BodyV3 axis = norm(cross(BodyV3{0.0, -1.0, 0.0}, rad));   // turns down toward outward
        for (std::size_t j = 0; j < nj; ++j) {
            const BodyV3 seg = sub(sr.point[c][j + 1], sr.point[c][j]);
            len[c][j] = length(seg);
            const BodyV3 r = turn(norm(seg), axis, tilt);
            dir[c][j] = norm(lerp(body_apply(dp, r), body_apply(yaw_only, r), t.hang));
            if (trail != 0.0) dir[c][j] = norm(turn(dir[c][j], back_axis, trail));
        }
    }
    // the roots ride the pelvis
    std::array<BodyV3, body_skirt_chains> root = {};
    for (std::size_t c = 0; c < nc; ++c) root[c] = world(sr.point[c][0]);
    // the bell's shape now (each chain laid along its target directions from its root): the ring's spacing
    std::array<std::array<BodyV3, body_skirt_bones + 1>, body_skirt_chains> shape = {};
    for (std::size_t c = 0; c < nc; ++c) {
        shape[c][0] = root[c];
        for (std::size_t j = 0; j < nj; ++j) shape[c][j + 1] = add(shape[c][j], mul(dir[c][j], len[c][j]));
    }
    if (!state.ready) {
        for (std::size_t c = 0; c < nc; ++c) {
            state.x[c][0] = root[c];
            for (std::size_t j = 0; j < nj; ++j) state.x[c][j + 1] = add(state.x[c][j], mul(dir[c][j], len[c][j]));
            state.prev[c] = state.x[c];
        }
        state.ready = true;
    }
    // 1. the springs (semi-implicit Euler on each bone's end, toward its target direction from its root; damped against
    //    the root's motion): a damped angular spring, its length kept, its swing held within a cone round its target
    const double cmax = std::cos(t.swing_max_deg * pi / 180.0);
    const double smax = std::sin(t.swing_max_deg * pi / 180.0);
    for (std::size_t c = 0; c < nc; ++c) {
        const double w = 2.0 * pi * chain_freq(t, sr.angle_deg[c]);
        const BodyV3 v_root = mul(sub(root[c], state.x[c][0]), 1.0 / dt);
        std::array<BodyV3, body_skirt_bones + 1> nx = state.x[c];
        nx[0] = root[c];
        for (std::size_t j = 1; j <= nj; ++j) {
            const BodyV3 v = mul(sub(state.x[c][j], state.prev[c][j]), 1.0 / dt);
            const BodyV3 target = add(nx[j - 1], mul(dir[c][j - 1], len[c][j - 1]));
            const BodyV3 acc = sub(mul(sub(target, state.x[c][j]), w * w), mul(sub(v, mul(v_root, 1.0 - t.world_drag)), 2.0 * t.zeta * w));
            const BodyV3 v1 = add(v, mul(acc, dt));
            nx[j] = add(state.x[c][j], mul(v1, dt));
            BodyV3 dj = norm(sub(nx[j], nx[j - 1]));
            const BodyV3 tj = dir[c][j - 1];
            const double cs = dot(dj, tj);
            if (cs < cmax) {                                     // the cone: held within swing_max of its target
                const BodyV3 side = norm_or(perp(dj, tj), norm(perp(BodyV3{1.0, 0.0, 0.0}, tj)));
                dj = add(mul(tj, cmax), mul(side, smax));
            }
            nx[j] = add(nx[j - 1], mul(dj, len[c][j - 1]));
        }
        state.prev[c] = state.x[c];
        state.x[c] = nx;
    }
    auto keep_lengths = [&]() {
        for (std::size_t c = 0; c < nc; ++c) {
            for (std::size_t j = 1; j <= nj; ++j) {
                state.x[c][j] = add(state.x[c][j - 1], mul(norm(sub(state.x[c][j], state.x[c][j - 1])), len[c][j - 1]));
            }
        }
    };
    // 2. the hem stays one bell: neighbouring chains' joints within the slack of their spacing in the bell's shape now
    //    (three passes: round 2, with the drag against the world a sudden start parts them further)
    for (std::int32_t it = 0; it < (t.ring ? 3 : 0); ++it) {
        for (std::size_t j = 1; j <= nj; ++j) {
            for (std::size_t c = 0; c < nc; ++c) {
                if (!tied(c)) continue;
                const std::size_t e = (c + 1) % nc;
                const double d0 = length(sub(shape[e][j], shape[c][j]));
                const BodyV3 d = sub(state.x[e][j], state.x[c][j]);
                const double dl = length(d);
                const double lo = d0 * (1.0 - t.ring_slack);
                const double hi = d0 * (1.0 + t.ring_slack);
                if (dl < 1.0e-9 || (dl >= lo && dl <= hi)) continue;
                const double want = dl < lo ? lo : hi;
                const BodyV3 corr = mul(d, 0.5 * (dl - want) / dl);
                state.x[c][j] = add(state.x[c][j], corr);
                state.x[e][j] = sub(state.x[e][j], corr);
            }
        }
        keep_lengths();
    }
    // 3. the legs part it: every joint out of the thighs' capsules (hip to knee), then the lengths again (three passes)
    const double r = sr.thigh_radius + t.thigh_margin;
    for (std::int32_t it = 0; it < (t.thighs ? 3 : 0); ++it) {
        for (std::size_t c = 0; c < nc; ++c) {
            const BodyV3 out_dir = sub(state.x[c][1], root[c]);
            for (std::size_t j = 1; j <= nj; ++j) {
                for (std::size_t k = 0; k < 2; ++k) {
                    const std::size_t a = static_cast<std::size_t>(rest.leg[k].a);
                    const std::size_t b = static_cast<std::size_t>(rest.leg[k].b);
                    push_out(state.x[c][j], pose.pos[a], pose.pos[b], r, out_dir);
                }
            }
        }
        keep_lengths();
    }
    state.ring_worst = 0.0;
    for (std::size_t c = 0; c < nc; ++c) {
        if (!tied(c)) continue;
        const std::size_t e = (c + 1) % nc;
        const double d0 = length(sub(shape[e][nj], shape[c][nj]));
        if (d0 > 1.0e-9) state.ring_worst = std::fmax(state.ring_worst, std::fabs(length(sub(state.x[e][nj], state.x[c][nj])) / d0 - 1.0));
    }
    // 4. the bones: each aims from its joint to the next, its roll from the ring's tangent there
    for (std::size_t c = 0; c < nc; ++c) {
        // (the roll from the ring's tangent; at an opening's edge from the one neighbour it has)
        const std::size_t cn = tied(c) ? (c + 1) % nc : c;
        const std::size_t cp = tied((c + nc - 1) % nc) ? (c + nc - 1) % nc : c;
        for (std::size_t j = 0; j < nj; ++j) {
            const std::size_t bi = static_cast<std::size_t>(sr.bone[c][j]);
            const BodyV3 aim_now = sub(state.x[c][j + 1], state.x[c][j]);
            const BodyV3 hint_now = sub(state.x[cn][j], state.x[cp][j]);
            const BodyV3 aim_rest = sub(sr.point[c][j + 1], sr.point[c][j]);
            const BodyV3 hint_rest = sub(sr.point[cn][j], sr.point[cp][j]);
            pose.pos[bi] = state.x[c][j];
            pose.rot[bi] = body_mul(delta(aim_now, hint_now, aim_rest, hint_rest), rest.bones[bi].rot);
        }
    }
}

// ------------------------------------------------------------------------------------------------- hands, free arm, gaze

namespace body_detail {

bool in_subtree(const BodyRest& rest, std::size_t j, std::size_t i) {
    std::int32_t q = static_cast<std::int32_t>(j);
    while (q >= 0) {
        if (static_cast<std::size_t>(q) == i) return true;
        q = rest.bones[static_cast<std::size_t>(q)].parent;
    }
    return false;
}

BodyM3 axis_angle(BodyV3 axis, double ang) {
    const BodyV3 a = norm(axis);
    return cols(turn(BodyV3{1.0, 0.0, 0.0}, a, ang), turn(BodyV3{0.0, 1.0, 0.0}, a, ang), turn(BodyV3{0.0, 0.0, 1.0}, a, ang));
}

// the bone i and everything hanging from it turned by r about i's head
void turn_subtree(const BodyRest& rest, BodyPose& pose, std::size_t i, const BodyM3& r) {
    const BodyV3 pivot = pose.pos[i];
    for (std::size_t j = i; j < rest.bones.size(); ++j) {
        if (!in_subtree(rest, j, i)) continue;
        pose.pos[j] = add(pivot, body_apply(r, sub(pose.pos[j], pivot)));
        pose.rot[j] = body_mul(r, pose.rot[j]);
    }
}

}  // namespace body_detail

void body_present_apply(const BodyRest& rest, const FigureSkeleton& sk, const BodyPresent& in, BodyPose& pose) {
    using namespace body_detail;
    if (pose.pos.size() != rest.bones.size()) return;
    const std::int32_t head_i = body_bone(rest, "head");
    // 1. a free arm: a soft elbow, its hand off her face
    for (std::size_t k = 0; k < 2 && in.free_arm; ++k) {
        if (sk.on_pole[k]) continue;
        const BodyLimb& am = rest.arm[k];
        const std::size_t a = static_cast<std::size_t>(am.a);
        const std::size_t b = static_cast<std::size_t>(am.b);
        const std::size_t c = static_cast<std::size_t>(am.c);
        const BodyV3 root = pose.pos[a];
        BodyV3 target = pose.pos[c];
        if (head_i >= 0) {
            // (her face: ahead of and above the head joint, in the head's own frame)
            const BodyM3 dhd = body_delta(rest, pose, head_i);
            const BodyV3 hp = add(pose.pos[static_cast<std::size_t>(head_i)], add(body_apply(dhd, BodyV3{0.09, 0.0, 0.0}), body_apply(dhd, BodyV3{0.0, 0.07, 0.0})));
            const BodyV3 d = sub(target, hp);
            if (length(d) < in.face_clear) {
                // (out from her face and a little down: a hand near the mouth is brought to her collar's side)
                const BodyV3 out = norm_or(add(norm_or(d, BodyV3{0.0, -1.0, 0.0}), BodyV3{0.0, -0.6, 0.0}), BodyV3{0.0, -1.0, 0.0});
                target = add(hp, mul(out, in.face_clear));
            }
        }
        const double most = in.free_reach * (am.l1 + am.l2);
        const BodyV3 dr = sub(target, root);
        if (length(dr) > most) target = add(root, mul(norm(dr), most));
        if (length(sub(target, pose.pos[c])) < 1.0e-4) continue;
        const BodyV3 hint = sub(pose.pos[b], add(root, mul(norm(sub(pose.pos[c], root)), dot(sub(pose.pos[b], root), norm(sub(pose.pos[c], root))))));
        const TwoBone tb = two_bone(root, target, am.l1, am.l2, length(hint) > 1.0e-4 ? hint : body_apply(body_delta(rest, pose, am.a), am.bend));
        // the upper arm onto its new line (the whole arm with it), then the forearm (the hand with it)
        const BodyV3 ua_now = sub(pose.pos[b], root);
        const BodyV3 ua_new = sub(tb.mid, root);
        const BodyV3 ax1 = cross(ua_now, ua_new);
        const double s1 = length(ax1);
        if (s1 > 1.0e-9) turn_subtree(rest, pose, a, axis_angle(ax1, std::atan2(s1, dot(ua_now, ua_new))));
        const BodyV3 fa_now = sub(pose.pos[c], pose.pos[b]);
        const BodyV3 fa_new = sub(tb.end, pose.pos[b]);
        const BodyV3 ax2 = cross(fa_now, fa_new);
        const double s2 = length(ax2);
        if (s2 > 1.0e-9) turn_subtree(rest, pose, b, axis_angle(ax2, std::atan2(s2, dot(fa_now, fa_new))));
    }
    // 2. the fingers: closed round the pole, or relaxed
    static constexpr std::array<std::string_view, 4> fingers = {"index", "middle", "ring", "pinky"};
    for (std::size_t k = 0; k < 2 && in.hands; ++k) {
        const BodyLimb& am = rest.arm[k];
        if (am.knuck_from < 0 || am.knuck_to < 0 || am.c < 0) continue;
        const std::string side = k == 0 ? "_l" : "_r";
        const double per = (sk.on_pole[k] ? in.curl_held_deg : in.curl_free_deg) * pi / 180.0;
        const BodyM3 dh = body_delta(rest, pose, am.c);
        const BodyV3 knuck_rest = norm(sub(rest.bones[static_cast<std::size_t>(am.knuck_to)].head, rest.bones[static_cast<std::size_t>(am.knuck_from)].head));
        const BodyV3 hand_rest = rest.bones[static_cast<std::size_t>(am.c)].head;
        const BodyV3 tip_rest = rest.bones[static_cast<std::size_t>(am.tip)].head;
        const BodyV3 fdir = norm(sub(tip_rest, hand_rest));
        // the palm faces her thighs at rest (the generator's A-pose): toward her hips' middle
        const BodyV3 palm = norm_or(perp(sub(rest.hip_mid, hand_rest), fdir), BodyV3{0.0, -1.0, 0.0});
        const double sgn = dot(cross(knuck_rest, fdir), palm) >= 0.0 ? 1.0 : -1.0;
        const BodyV3 axis_w = body_apply(dh, knuck_rest);
        for (const std::string_view f : fingers) {
            for (std::int32_t j = 1; j <= 3; ++j) {
                const std::int32_t bi = body_bone(rest, std::string(f) + "_0" + st::fmt_int(static_cast<std::int64_t>(j)) + side);
                if (bi < 0) continue;
                turn_subtree(rest, pose, static_cast<std::size_t>(bi), axis_angle(axis_w, sgn * per * (j == 3 ? 0.7 : 1.0)));
            }
        }
    }
    // 3. her gaze onto the point she strikes
    if (head_i >= 0 && in.look_weight > 0.0) {
        const std::size_t hi = static_cast<std::size_t>(head_i);
        const BodyV3 fwd = body_apply(body_delta(rest, pose, head_i), BodyV3{1.0, 0.0, 0.0});
        const BodyV3 want = norm_or(sub(in.look_at, pose.pos[hi]), fwd);
        const BodyV3 ax = cross(fwd, want);
        const double sn = length(ax);
        if (sn > 1.0e-9) {
            double ang = std::atan2(sn, dot(fwd, want));
            const double most = in.look_most_deg * pi / 180.0;
            ang = (ang > most ? most : ang) * (in.look_weight > 1.0 ? 1.0 : in.look_weight);
            turn_subtree(rest, pose, hi, axis_angle(ax, ang));
        }
    }
}

// ------------------------------------------------------------------------------------------------- the braid

void body_hair_apply(const BodyRest& rest, const std::array<BodyV3, figure_chain_points>& chain, std::int32_t count,
                     BodyPose& pose) {
    using namespace body_detail;
    if (rest.hair.count <= 0 || count < 2 || pose.pos.size() != rest.bones.size()) return;
    for (std::int32_t k = 0; k < rest.hair.count; ++k) {
        const std::size_t bi = static_cast<std::size_t>(rest.hair.bone[static_cast<std::size_t>(k)]);
        const std::int32_t p = rest.bones[bi].parent;
        if (p < 0) continue;
        const std::size_t pi_ = static_cast<std::size_t>(p);
        const BodyM3 dp = body_mul(pose.rot[pi_], body_transpose(rest.bones[pi_].rot));
        pose.pos[bi] = add(pose.pos[pi_], body_apply(dp, sub(rest.bones[bi].head, rest.bones[pi_].head)));
        const std::int32_t seg = k + 1 < count ? k : count - 2;
        const BodyV3 aim_now = sub(chain[static_cast<std::size_t>(seg + 1)], chain[static_cast<std::size_t>(seg)]);
        const BodyM3& r0 = rest.bones[bi].rot;
        const BodyV3 aim_rest = col(r0, 1);
        const BodyV3 hint_rest = col(r0, 0);
        const BodyV3 hint_now = body_apply(dp, hint_rest);            // its roll follows its parent
        pose.rot[bi] = body_mul(delta(aim_now, hint_now, aim_rest, hint_rest), r0);
    }
}

}  // namespace stdemo
