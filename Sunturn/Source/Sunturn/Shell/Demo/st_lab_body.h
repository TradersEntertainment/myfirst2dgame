// st_lab_body.h - the heroine's skinned body driven by the lab (body stage 1): the C++ twin of pipeline/body/solve.py.
//
// The lab's living body (st_lab_figure.h) is a skeleton of joints and torso frames; the game shows a generated,
// rigged figure (the UE-mannequin's 80 bones and, from pipeline/body/rig_extras.py, the coat skirt's 24 bones and a
// free braid's chain when she has one). This file turns one into the other, line by line as solve.py does:
//   - the figure's REST file (pipeline/body/rest_<tag>.json, written by wear.py rest and rig_extras.py: every bone's
//     parent, head and rest orientation in scene space) is read once (parse_body_rest); her MEASURES for the lab come
//     out of the same file (figure_measures_of), so the lab's joints fall where her bones are;
//   - each frame: the lab's joints and frames in, every bone's world position and rotation out, and each bone's
//     change from rest (body_delta: what the engine applies to the bone's own reference pose);
//   - the coat skirt (body_skirt_step): eight chains of three bones round the pelvis, each bone a damped angular
//     spring toward its rest direction in the pelvis' frame, opened outward with her speed and in the air (the
//     bell), pushed out of her thighs, its hem held round by a ring of distances. Stepped with the lab, every lab
//     step (a freeze included: it settles through it as the lab's cloth does), deterministic, outside the rule and
//     every digest;
//   - a free braid (body_hair_apply): its bones aimed along the lab's own braid chain.
// Scene space: metres, +X right, +Y up, +Z into the screen (her left when she faces +X). Unreal = 100 (x, -z, y).
// Doubles inside (the reference is Python's floats); presentation only: nothing here is read back by the lab.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_lab_figure.h"

namespace stdemo {

struct BodyV3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

// Row-major 3x3; a bone's rotation has its local axes as columns.
struct BodyM3 {
    std::array<double, 9> m = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
};

struct BodyQuat {
    double w = 1.0;
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct BodyBone {
    std::string name;
    std::int32_t parent = -1;     // index (parents come first), -1 for the root
    BodyV3 head;                  // the joint, scene metres, rest pose
    BodyM3 rot;                   // its rest orientation (made orthonormal from the file's rounded numbers)
};

// One two-bone limb of the rest figure.
struct BodyLimb {
    std::int32_t a = -1;          // thigh / upperarm
    std::int32_t b = -1;          // calf / lowerarm
    std::int32_t c = -1;          // foot / hand
    std::int32_t tip = -1;        // ball (a leg) / middle_01 (an arm): the end's own aim
    std::int32_t knuck_from = -1; // an arm: pinky_metacarpal -> index_metacarpal (the knuckle line)
    std::int32_t knuck_to = -1;
    double l1 = 0.0;
    double l2 = 0.0;
    BodyV3 bend;                  // its rest bend direction (bend_dir)
};

constexpr std::int32_t body_skirt_chains = 8;     // round the waist, 45 degrees apart
constexpr std::int32_t body_skirt_bones = 3;      // per chain, belt to hem
constexpr std::int32_t body_hair_max = 8;         // bones of a free braid's chain

// The skirt's bones as the rest file gives them ("skirt" block, rig_extras.py). present false: the figure has no
// skirt (a short jacket, a waistcoat) and every skirt call passes her through untouched. A closed skirt has eight
// chains; a coat open in front (tails) has chains only where there is cloth (count < 8, in order round her): two chains
// further apart than 50 degrees are the two edges of an opening and are not tied by the ring.
struct BodySkirtRest {
    bool present = false;
    std::int32_t count = 0;       // chains in use (the first `count` of the arrays)
    std::array<std::array<std::int32_t, body_skirt_bones>, body_skirt_chains> bone = {};
    // rest points per chain: [0] the root (the belt), [1..3] the ends of its three bones (the hem last)
    std::array<std::array<BodyV3, body_skirt_bones + 1>, body_skirt_chains> point = {};
    std::array<double, body_skirt_chains> angle_deg = {};   // round her from her forward (0 front, 90 her left, 180 back)
    double thigh_radius = 0.09;   // the thighs' capsules the skirt is pushed out of (the file may say)
};

struct BodyHairRest {
    std::int32_t count = 0;       // 0: no free hair (a bun rides the head)
    std::array<std::int32_t, body_hair_max> bone = {};
};

struct BodyRest {
    std::string source;
    std::vector<BodyBone> bones;
    double hip_h = 0.0;           // the hip joints above the soles at rest
    double ankle_h = 0.0;         // the ankle joints above the soles
    BodyV3 hip_mid;
    std::int32_t pelvis = -1;
    std::array<std::int32_t, 9> torso = {};           // pelvis, spine_01..05, neck_01, neck_02, head
    std::array<std::int32_t, 2> clavicle = {};        // index 0 her left, as the lab's pairs
    std::array<BodyLimb, 2> leg = {};
    std::array<BodyLimb, 2> arm = {};
    BodySkirtRest skirt;
    BodyHairRest hair;
};

// Reads a rest file. False (and messages) when it is broken or a bone the solve drives is missing.
bool parse_body_rest(std::string_view text, BodyRest& out, std::vector<std::string>& messages);
// The index of a bone by name, -1 when absent.
std::int32_t body_bone(const BodyRest& rest, std::string_view name);
// Her measures for the lab (the rules of pipeline/body/measures.py): thigh = |calf - thigh|; the lab's shin = her
// rest hip height - thigh - ankle (the lab's straight leg is her hip height); arms = her shorter side; the trunk from
// spine_01 / spine_04 / neck_01 / head; the shoulders' spacing, how far below the neck's base and behind spine_04.
FigureMeasures figure_measures_of(const BodyRest& rest);

// The five torso frames the solve turns her by, as (aim, hint) pairs: pelvis, waist, chest, neck, head.
constexpr std::int32_t body_key_pelvis = 0;
constexpr std::int32_t body_key_waist = 1;
constexpr std::int32_t body_key_chest = 2;
constexpr std::int32_t body_key_neck = 3;
constexpr std::int32_t body_key_head = 4;
struct BodyFrames {
    std::array<BodyV3, 5> aim = {};
    std::array<BodyV3, 5> hint = {};
};
// solve.py's lab_frames: derived from the joints alone (the study's way; the three test poses are made so).
BodyFrames body_frames_derived(const FigureSkeleton& sk);
// The lab's own frames (LabFigure::frames(): exact); the neck aims from its base to its top.
BodyFrames body_frames_exact(const FigureSkeleton& sk, const FigureFrames& fr);

struct BodyPose {
    std::vector<BodyV3> pos;      // per bone, world (scene) head
    std::vector<BodyM3> rot;      // per bone, world rotation
    double drop = 0.0;            // m the pelvis was lowered (< 0: her legs are shorter than the lab's)
    std::array<double, 2> short_leg = {};   // m a leg could not reach its ankle (index 0 her left)
    std::array<double, 2> short_arm = {};   // m an arm could not reach its wrist / grip
};

// One frame. lab_leg / lab_ankle: the lab figure's straight leg and ankle height (FigureMeasures::leg(), ankle_h):
// when they are hers, drop is 0 and nothing is shifted.
void body_solve(const BodyRest& rest, const FigureSkeleton& sk, const BodyFrames& fr, double lab_leg, double lab_ankle,
                BodyPose& out);
// A bone's change from rest (world rotation x rest rotation transposed).
BodyM3 body_delta(const BodyRest& rest, const BodyPose& pose, std::int32_t bone);

// ---- the coat skirt's springs ----
struct BodySkirtTuning {
    double freq_front = 1.1;      // Hz (LALE's coat: the front swings slowest)
    double freq_side = 1.25;
    double freq_back = 1.4;
    double zeta = 0.5;            // one damping ratio per chain (not per bone)
    double bell_rest_deg = 6.0;   // the tilt outward at rest ...
    double bell_run_deg = 14.0;   // ... plus this at her run speed ...
    double bell_air_deg = 4.0;    // ... plus this in the air (round 2: 10 -> 4: with the drag below, 10 stood the hem
                                  // out as a flat disc round her hips in the air: "a skirt on a doll")
    double trail_run_deg = 28.0;  // every chain tilted toward her back by this at her run speed (the tails fly behind
                                  // her; the drag of the air on the cloth)
    double run_speed = 4.8;       // m/s
    double drag_lift = 0.35;      // round 2: the trail is against her MOTION (her pelvis' eased velocity), its up-down
                                  // part taken at this share: rising, the tails hang lower; falling, they lift a little
    double world_drag = 0.15;     // round 2: this share of the damping is against the world, not her pelvis: the cloth
                                  // lags her starts and runs on past her stops (it swings forward and settles at a
                                  // landing), where a damping against the pelvis alone moved it as one stiff piece
    double hang = 0.5;            // 0 rigid with the pelvis .. 1 hangs as at rest in the world whatever her pelvis does
    double ring_slack = 0.25;     // the hem's neighbours stay within this part of their rest spacing
    double swing_max_deg = 40.0;  // a bone never swings further than this from its target direction (the weight of the
                                  // cloth: without gravity in the springs a turn would throw a panel up over the belt)
    double thigh_margin = 0.02;   // m beyond the thighs' radius
    bool ring = true;             // the ring pass on (off: for looking at the springs alone)
    bool thighs = true;           // the thighs' collision on
};
struct BodySkirt {
    bool ready = false;
    std::array<std::array<BodyV3, body_skirt_bones + 1>, body_skirt_chains> x = {};      // world, [0] the root
    std::array<std::array<BodyV3, body_skirt_bones + 1>, body_skirt_chains> prev = {};
    double speed = 0.0;           // her eased ground speed (m/s)
    double bell_deg = 0.0;        // the bell's tilt now
    BodyV3 vel;                   // her pelvis' eased velocity (m/s, world)
    BodyV3 last_pelvis;
    double ring_worst = 0.0;      // after the step: the hem's worst neighbour spacing off its spacing in the bell's shape (0.1 = 10 %)
};
// One lab step (dt s): the pose's skirt bones (placed rigidly with the pelvis by body_solve) are set from the springs.
// speed: her ground speed (m/s); air: off the ground. No skirt in the rest: nothing happens.
void body_skirt_step(const BodyRest& rest, const BodySkirtTuning& t, double speed, bool air, double dt, BodySkirt& state,
                     BodyPose& pose);

// ---- a free braid ----
// The braid's bones aimed, by the solve's rule, along the lab's braid chain (points world, nape first, count >= 2):
// bone k turns toward the chain's segment k (the last segment is held by the bones beyond it). No chain in the rest:
// nothing happens.
void body_hair_apply(const BodyRest& rest, const std::array<BodyV3, figure_chain_points>& chain, std::int32_t count,
                     BodyPose& pose);

// ---- her hands, her free arm and her gaze (body stage 1, item 7): presentation after the solve ----
// With fused fingers a hand has two attitudes: on the pole its fingers close round it (the finger bones curl toward the
// palm), off it they are relaxed, a little curled, in line with the forearm. A free arm is a counterweight with a soft
// elbow: it never reaches its full length (its wrist is drawn in to `free_reach` of the arm), and it keeps its hand
// off her face (`face_clear` from it). From the snap to the contact her head turns onto the point she
// strikes (`look_weight` 0..1 toward `look_at`, at most `look_most_deg` from where the lab holds it). Every bone keeps
// its length; the arm's chain, the fingers and the head turn as rigid subtrees. Call after body_skirt_step and before
// body_hair_apply (a braid hangs from the head as it is then).
struct BodyPresent {
    bool hands = true;
    bool free_arm = true;
    double curl_held_deg = 62.0;  // per finger joint, on the pole
    double curl_free_deg = 22.0;  // per finger joint, off it
    double free_reach = 0.86;     // of the arm's length
    double face_clear = 0.22;     // m from her face (9 cm ahead of the head joint, 7 cm above it)
    BodyV3 look_at;
    double look_weight = 0.0;
    double look_most_deg = 40.0;
};
void body_present_apply(const BodyRest& rest, const FigureSkeleton& sk, const BodyPresent& in, BodyPose& pose);

// ---- small maths the tests and tools use ----
BodyM3 body_mul(const BodyM3& a, const BodyM3& b);
BodyM3 body_transpose(const BodyM3& a);
BodyV3 body_apply(const BodyM3& a, BodyV3 v);
double body_det(const BodyM3& a);
BodyQuat body_quat(const BodyM3& m);           // w >= 0
BodyM3 body_frame(BodyV3 aim, BodyV3 hint);    // Y = aim, X = hint made perpendicular, Z = X x Y
// scene -> Unreal: position 100 (x, -z, y) cm, rotation M r M^T
void body_to_unreal(BodyV3 p, const BodyM3& r, BodyV3& p_out, BodyM3& r_out);

}  // namespace stdemo
