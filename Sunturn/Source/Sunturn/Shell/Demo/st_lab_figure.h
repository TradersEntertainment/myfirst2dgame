// st_lab_figure.h - the feel lab's LIVING BODY (pass L): a procedural skeleton drawn from the body's own
// state, every lab step, deterministically. It replaces the DRAWING of the blocked-pose mannequin (which stays
// reachable as LabFigureStyle::Mannequin, for the before / after motion sheets). Presentation only: nothing here
// is read by a rule, an event, a record or a digest; the figure reads the body (Core/st_body.h), the strike
// (Core/st_strike.h) and the strip's collision and writes engine shapes (LabPart).
//
// What it is:
// - A skeleton in three dimensions seen from the side: pelvis, a spine of two segments that bends (arch, crunch,
//   side lean, twist), chest, neck, head (with a nose: it shows where she looks), two-bone arms and legs solved
//   by IK, hands, feet. Her facing is a real yaw, never wrapped (the head leads, the chest follows, the pelvis
//   last), so a turn is a rotation, never a mirror: her left and right stay her own, and the pole stays in her
//   right hand.
// - A gait from DISTANCE travelled: one cycle for walk, run and sprint whose stride, bounce, flight phase, arm
//   swing, hip sway, hip and shoulder counter-rotation, lean and head stabilisation grow with speed; locked to
//   the body's own footstep events (the sound and the foot meet). Feet PLANT: a foot on the ground keeps its
//   contact point (heel, then ball) until it lifts; FigureFoot::slide measures it.
// - A start drives from its first step (low, leaning, pushing: no step is spent standing while the body goes);
//   landings are folded by the impact speed (a hard one puts a hand down; a light one comes up onto the balls of
//   her feet and settles); the mantle, the roll.
// - A turn at speed is a plant and pivot (round 3): the body itself reverses in a sixth of a second, so the foot
//   that is ahead (or soonest will be) is put out as a brake, and it is her OUTSIDE foot: she opens toward her
//   free leg, through the front or the back as her feet fall. She leans into the new way from the first step
//   (back against her speed, into the turn, forward into the drive), dips low over the planted leg, her hips come
//   round on an S over about twenty steps with the free knee leading, and the carried pole keeps its line in the
//   world and swings over the top into its new carry on a spring with an overshoot: one arc, never seen end on.
// - A stop is a brace that is never held (rounds 2 and 3): one foot out ahead with its heel in (dust rises there),
//   the other under her on its ball; her hips go on down into it after the body has stopped (it stops within a
//   hand's width), her trunk back against her speed a little after them, the pole's butt dug into the ground
//   ahead of her and held off with a straight arm; then what is left of her speed takes her trunk on over her
//   front foot, the rear foot steps up (the catch step), the front foot comes back under her (the recovery), and
//   she rises a little past standing. Out of breath she leans on the staff with both hands until she has it back.
// - At rest she stands turned toward the camera (her hips two thirds of a radian, her chest less, her head
//   hardly: she looks along the lane), the far foot leading: both arms show and a shift of her weight is seen.
//   The staff stands beside her, never across her face. Moving, striking, braced or folded she is in profile.
// - The air is an arc of poses keyed along it, never a held pose (round 2): a jump off the ground begins with a
//   push-off (the body has left on the press step, no input is spent: the drawn feet still hold the ground for a
//   few steps while the hips dip toward it, then the legs are long and the feet leave); a standing jump
//   stretches, gathers, tucks at the top with the pole across her in both hands, opens and reaches; a running
//   jump is pushed off one leg, the free knee drives up, she sails, the back leg comes through; the spring off
//   the planted pole is thrown feet first and opens over the top; a long fall treads the air.
// - The pole is held in her hands: one-hand carries (a staff at rest, low and trailing at a run), two-hand grips
//   for the sweep (a thrust straight to what it will meet; its aim stays exact: ACTION 9.2), the plant's vault
//   and the gather; after a flame passed, one wheel of the pole led by its own weight, and a settle.
// - An idle that breathes and, before her first act, looks up to the nearest lamp; then the run of her acts
//   (pass L2, below).
// - Secondary chains on springs with drag and follow-through: a long braid, the coat's skirt as three panels (the
//   back tail and one front flap over each thigh), a scarf end.
//
// Pass L2 (2026-11-29; what the blind jury still named after pass L, and the verifier's finding):
// - The idle is a person waiting, drawn for the side view: a run of ACTS (figure_act_*), each a posture of her
//   whole body that reads as a black silhouette: a hand to her scarf while a gust lifts its end and the braid by
//   itself; a look back along the street (the head, then the chest; the staff set behind her, her free hand on
//   her waist, the braid swung over her shoulder); a lean on the staff with both hands, one foot crossed behind
//   the other on its toe; the staff across her shoulders behind her neck, both arms hung over it, her back
//   arching, turned to the camera; a crouch with her forearm on her raised knee and a hand down to the stone;
//   the staff turned once in a small wheel; the staff changed to her other side with a step. Each is held one to
//   two seconds after an eased move of a third to half a second; the first begins within 1.2 s of her standing
//   still; small ones come first; the order has no chance in it, no act follows itself and no rest begins as the
//   last did; ANY INPUT ENDS AN ACT ON THAT STEP (no rule reads the drawing: the body answers as ever).
// - At a run and a sprint nothing glides level: the pole is carried in one hand near its balance point and
//   see-saws about that hand with her stride (more, and lower, at a sprint); the hand that carries it pumps; the
//   free arm pumps fully from the shoulder; hips and shoulders turn against each other; she bounces.
// - The turn at a run is three beats, each long enough for two cells of a strip: the BRAKE (her hips in their old
//   profile, the braking foot out ahead, her body back), the PIVOT (her hips square to the camera, her front or
//   her back as her feet fell; both feet down, wide apart, knees over her turned-out feet; nearly upright between
//   them, low; the pole's butt planted at her right hand's side as her post; her hands out on either side of her
//   trunk; hair and scarf whipped round after her), the DRIVE (she pushes off the braking foot and leans into the
//   new way). The body itself has reversed within twenty steps: the beats fit what its motion leaves.
// - The stop's first steps are a brace she chooses: the lead foot planted, her hips sinking, her trunk a little
//   back and never at a stroke, no twist, the pole swinging forward and through. Its end is as it was.
// - A PLANTED FOOT KEEPS ITS DIRECTION until it lifts (FigureFoot::yaw): her hips turn over her feet only as far
//   as hips do; further, her feet step round. So the about-face at rest is a step round, never a spin: the foot
//   that will lead steps first, then the other; her head leads; the staff goes round with her (it is drawn behind
//   her while it passes her: it never stands across her face).
//
// The part list is fixed: 40 parts, every id keeps one shape for good (the shell recreates a component whose
// shape changes). Id 3 is her nose since round 3 (it drew her neck, which is under the scarf's wrap: the same
// shape, a cylinder). Portable C++17/20 (TECH_SPEC 4.1). Tests: native/demo/test_feel_lab.cpp (figure_*).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "Core/st_body.h"  // lint-allow(header): the figure is drawn from the core body's state
#include "Core/st_feel.h"  // lint-allow(header): see above
#include "Core/st_math.h"  // lint-allow(header): see above
#include "Core/st_strike.h"  // lint-allow(header): see above (the pole follows the strike)

namespace stdemo {

constexpr std::int32_t lab_max_parts = 43;                   // figure parts per frame (pass L: 24 -> 40, the living body's fixed list; pass O: 43, the pole drawn as a bow of four parts)
constexpr std::int32_t lab_coat_links = 4;                   // the coat's back tail (a spring chain)

// (the rework, ruling 31: Dash, the body's dash phase as a pose of its own - neither the run nor the air, nor the void
// cut's key it fell into before; appended, so the earlier kinds keep their numbers)
// The rework (ruling 31): her poses for the new verbs of a combat chapter are appended (the earlier kinds keep their
// numbers): the hurt, focus's kneel, her light out (the kneel), the up-slash, the pogo, combo 2 and 3, the wave, the
// parry. The lab reads them from the fight (FeelLab::read_pose_kind); presentation only.
enum class PoseKind : std::uint8_t {
    Idle, Walk, Run, Skid, Rise, Apex, Fall, LandLight, LandHard, Roll, Mantle, VoidCut, Dash,
    Hurt, Focus, LightOut, UpSlash, Pogo, Combo2, Combo3, Wave, Parry
};
// Whether a kind is one of the fight's (ruling 31).
bool pose_kind_combat(PoseKind k);

enum class LabShape : std::uint8_t { Box, Cylinder, Sphere };
// Dark (hair, boots) and Scarf (her madder-red scarf) came with pass L, at the end: the earlier values keep
// their numbers (the diagrams and probe_feel.json "looks" key on them).
enum class LabTint : std::uint8_t { Body, BodyFar, Coat, Pole, Brass, Chalk, Iron, Glass, Polish, Pigeon, Dark, Scarf };

// One engine shape of the figure: base = the bottom centre of the shape in its own frame (the
// shell lifts centred shapes along their up axis), size in metres, roll = rotation in the play plane
// (degrees, +X toward +Y: the shape's up axis points along (-sin roll, cos roll)).
struct LabPart {
    std::int32_t id = 0;
    LabShape shape = LabShape::Box;
    LabTint tint = LabTint::Body;
    // Stage 2 of the play line from generated pieces: >= 0, this part is a generated piece of the kit (an index into
    // the LabKit the shell gave FeelLab::set_kit): drawn with that piece's mesh at unit scale, its origin at base,
    // turned by roll; shape, tint and size are then unused. -1: an engine shape as before. (It sits in the padding
    // after shape and tint: LabPart keeps its 36 bytes.)
    std::int16_t kit = -1;
    st::Vec3 base;
    st::Vec3 size;
    float roll_deg = 0.0f;
};

struct LabPose {
    PoseKind kind = PoseKind::Idle;
    st::Vec2 root;                // always the body's feet (no pose moves or delays the body)
    float pelvis_drop = 0.0f;     // 2.3 landing pelvis drop shown now
    std::int32_t count = 0;
    std::array<LabPart, lab_max_parts> parts = {};
};

struct CoatTail {
    std::array<st::Vec2, lab_coat_links + 1> p = {};     // p[0] = the anchor at the back of the pelvis
    std::array<st::Vec2, lab_coat_links + 1> prev = {};
    bool ready = false;
};

// Which drawing the lab makes of her. Living: this file. Mannequin: the Tier 0 blocked poses with the J-2
// motion layer, exactly as they were before pass L (kept for the before / after sheets).
enum class LabFigureStyle : std::uint8_t { Living, Mannequin };

// =================================================================================================
// The figure
// =================================================================================================

constexpr std::int32_t figure_channels = 40;          // the pose's channels (angles in radians, lengths in metres)
constexpr std::int32_t figure_chain_points = 6;       // the longest spring chain (the braid: 5 links)
constexpr std::int32_t figure_part_count = 43;        // every frame has exactly these, in this order

// The fixed part list (LabPart::id).
constexpr std::int32_t figure_part_pelvis = 0;
constexpr std::int32_t figure_part_waist = 1;
constexpr std::int32_t figure_part_chest = 2;
constexpr std::int32_t figure_part_nose = 3;          // (her neck is under the scarf's wrap; before round 3 this id drew it: the same shape, a cylinder)
constexpr std::int32_t figure_part_head = 4;
constexpr std::int32_t figure_part_hair = 5;
constexpr std::int32_t figure_part_leg = 6;           // thigh, shin, foot of leg 0 (her left), then of leg 1
constexpr std::int32_t figure_part_arm = 12;          // upper arm, forearm, hand of arm 0 (her left), then of arm 1
constexpr std::int32_t figure_part_braid = 18;        // 5 links, then the tie (23)
constexpr std::int32_t figure_part_scarf = 24;        // the wrap, then 3 links of the free end
constexpr std::int32_t figure_part_tail = 28;         // the coat's back tail, 4 links
constexpr std::int32_t figure_part_flap = 32;         // the coat's front flaps: 2 links over thigh 0, 2 over thigh 1
constexpr std::int32_t figure_part_pole = 36;         // the pole (its first quarter), its hood, its two brass sleeves
constexpr std::int32_t figure_part_pole_bow = 40;     // pass O: the pole's three other quarters (a bowed pole is a chain of four along its bow)

// The idle's acts (pass L2): each a posture of the whole body that reads as a silhouette, held one to three
// seconds, joined to the next by an eased move of a third to half a second. 0: her plain stance.
constexpr std::int32_t figure_act_none = 0;
constexpr std::int32_t figure_act_scarf = 1;          // a hand to the scarf; a gust lifts the scarf's end and the braid by itself
constexpr std::int32_t figure_act_look_back = 2;      // a look back along the street: the head, then the chest; the braid swings over her shoulder
constexpr std::int32_t figure_act_lean = 3;           // leaning on the staff with both hands, one knee soft, the other foot crossed behind at the ankle
constexpr std::int32_t figure_act_stretch = 4;        // the staff across her shoulders behind her neck, both arms hung over it, her back arching
constexpr std::int32_t figure_act_crouch = 5;         // a crouch, a forearm on her knee, a look at the stone (and up again: the next act's move)
constexpr std::int32_t figure_act_wheel = 6;          // the staff turned once in a small, practised wheel
constexpr std::int32_t figure_act_side = 7;           // the staff changed to the other side, with a step
constexpr std::int32_t figure_act_count = 8;

// What the figure reads on one lab step. Every pointer is owned by the lab; nothing is written back.
struct FigureFrame {
    const st::BodyMotion* body = nullptr;
    const st::BodyTuning* tuning = nullptr;
    const st::BodyEvents* events = nullptr;            // this step's body events (null: none)
    const st::Collision* collision = nullptr;          // the ground under her feet
    const st::StrikeState* strike = nullptr;           // null: no strike layer (phase A): the pole is only carried
    const st::FeelStrike* strike_numbers = nullptr;
    const st::StrikeWorld* world = nullptr;
    const st::StrikeEvents* strike_events = nullptr;   // this step's strike events (null: none)
    PoseKind kind = PoseKind::Idle;                    // the lab's reading of her state (ACTION 9.1)
    float move = 0.0f;                                 // the step's move input (-1..1): a stop is a released stick
    bool run = false;                                  // the input asks for a run (the stick past the walk threshold, no walk modifier)
    // Pass M-2, the breath's layer (st_breath_show.h). All at their defaults when the layer is off: the body is then
    // exactly pass L's (FeelLab::set_breath_style).
    float heat = 0.0f;                                 // 0 .. 1 from the links: her lean, stride, cloth and how the pole is carried
    std::int32_t vault_step = 0;                       // 1 .. 32 inside a vault (A4: plant 8, pivot 24): its four silhouettes
    st::Vec2 vault_point;                              // where the pole's butt is planted (on the ground ahead)
    bool vault_perfect = false;                        // judged perfect so far: more bend, a harder whip
    float pole_bend = 0.0f;                            // m of bow at the pole's middle (negative: the whip past straight)
    std::int32_t release_age = 1000;                   // steps since a vault's release
    std::int32_t exhale_size = 0;                      // A7.9: 1 (0-2 links), 2 (3-5), 3 (6 and more)
    std::int32_t exhale_age = 100000;                  // steps since that exhale
    std::int32_t exhale_links = 0;                     // pass N: its links (1 or 2: the first strike's small sigh)
    bool hit_answer = false;                           // pass N round 2: her body takes each hit (the recoil after the freeze)
    std::int32_t breath_links = 0;                     // pass O: the links of the breath alive now (0: none): the landing's size
};

// Pass O (the strike as a move): a pose of her whole body as the side view draws it. Every segment of the skeleton
// is an angle in the picture's plane (radians, world: atan2 of its y over its x), its length in that plane and its
// depth; her pelvis is kept relative to her feet (the rule's body), so a pose held or blended goes along with her.
// Two poses blend angle by angle (no limb ever shortens in a blend); the move layer authors its keys as these.
constexpr std::int32_t figure_kin_segs = 13;
constexpr std::int32_t figure_watch = 17;              // joints the move layer keeps from popping (pelvis .. hands)           // 0..4 the spine to the head, 5..8 the legs, 9..12 the arms
struct FigureKin {
    st::Vec3 pelvis;                                   // relative to her feet
    std::array<float, figure_kin_segs> ang = {};
    std::array<float, figure_kin_segs> len = {};
    std::array<float, figure_kin_segs> dz = {};
    std::array<float, 2> hip_ang = {};                 // the hip joints from the pelvis (relative to segment 0's angle)
    std::array<float, 2> hip_len = {};
    std::array<float, 2> hip_dz = {};
    std::array<float, 2> sh_ang = {};                  // the shoulders from the neck's base (relative to segment 2's angle)
    std::array<float, 2> sh_len = {};
    std::array<float, 2> sh_dz = {};
    std::array<st::Vec3, 2> toe_off = {};              // the toe from the ankle
    std::array<float, 2> pitch = {};                   // the boots' pitch (FigureFoot::pitch's sense)
    std::array<bool, 2> on_pole = {};
    float pole_ang = 1.6f;                             // the pole's angle in the plane (butt to tip)
    float pole_tilt = 0.0f;                            // its direction's depth part
    float pole_grip = 0.8f;                            // her right hand's place along it (m from the butt)
    st::Vec3 pole_off;                                 // her right hand off the pole's line (0 when she holds it)
};

// The move layer's phases (pass O; LabFigure::move_phase()).
constexpr std::int32_t figure_move_none = 0;
constexpr std::int32_t figure_move_snap = 1;           // the press to the contact: the pole whips along an arc, her body after it
constexpr std::int32_t figure_move_contact = 2;        // the contact and the freeze (and the aim's last steps): THE picture
constexpr std::int32_t figure_move_recoil = 3;         // thrown back off the point
constexpr std::int32_t figure_move_coil = 4;           // the recoil's end coiled away from the next point (the next wind-up)
constexpr std::int32_t figure_move_out = 5;            // back into the solve's own pose
constexpr std::int32_t figure_move_latch = 6;          // a plant's latch: the butt driven down on the iron, stacked over it
constexpr std::int32_t figure_move_catch = 7;          // the landing that ends a breath: one knee down, the pole struck down
constexpr std::int32_t figure_move_rise = 8;           // she stands up along the pole
constexpr std::int32_t figure_move_vault = 9;          // pass O round 2: the vault's plant (a lunge, both hands high, the pole bowed) and pivot (she rides it up)

struct FigureSpring {
    float x = 0.0f;
    float v = 0.0f;
};

struct FigureChain {
    std::array<st::Vec2, figure_chain_points> p = {};
    std::array<st::Vec2, figure_chain_points> prev = {};
    st::Vec2 drift;               // its anchor's last step (a part of the anchor's change of speed is given to the chain)
    float z = 0.0f;               // depth of the chain (follows its anchor, eased)
    bool ready = false;
    std::int32_t loose = 0;       // steps it is still free to swing past her (a stop or a turn threw it)
    std::int32_t free_for = 0;    // steps it has been free in a row (it is never left free for long)
    std::int32_t held = 1000;     // steps since her back took it again (it is combed back gently at first)
};

// One foot. While `planted` and not `sliding` its contact point (the heel while the toe is up, the ball of the
// foot while the heel is up) holds still in the world; `slide` is how far the drawn contact point is from where
// it took the weight (the planted-foot measure of pass L; 0 by construction unless the leg could not reach).
struct FigureFoot {
    bool planted = false;
    bool sliding = false;         // on the ground but carried with the body by design (a skid stop)
    bool fresh = false;           // planted on this step (its reference is taken when the leg is solved)
    bool overreach = false;       // the leg could not reach its plant on the last step: it is let go
    float plant_x = 0.0f;         // the flat ankle's ground point while planted (world x)
    float plant_y = 0.0f;         // the ground under it
    float plant_z = 0.0f;         // depth
    float pitch = 0.0f;           // radians: + toe up (the heel is the contact), - heel up (the ball is)
    float pitch_from = 0.0f;      // its pitch when it lifted
    float toe = 1.0f;             // the toe's direction along x (the cosine of the foot's yaw; < 1 turned toward or away from the camera)
    float yaw = 0.0f;             // the toe's direction in the world (radians, measured like her own yaw): a planted foot keeps it until it lifts (pass L2)
    float yaw_from = 0.0f;        // ... when it lifted
    float yaw_to = 0.0f;          // ... that a timed swing sets it down with
    float contact_at = 0.0f;      // the cycle count of its last contact
    float lift_at = 0.0f;         // ... of its last lift
    float land_at = 0.0f;         // ... of its next contact (while it swings in the gait)
    st::Vec3 from;                // the ankle where the swing began
    float from_ground = 0.0f;     // the ground under it there
    st::Vec3 ankle;               // the ankle joint now (world, after the leg was solved)
    st::Vec2 contact;             // the contact point as drawn now (the heel's or the ball's ground point)
    st::Vec2 contact_ref;         // the flat ankle's ground point where it took the weight
    float slide = 0.0f;           // metres the drawn foot is off its plant, now
    float skid = 0.0f;            // metres it has slid over the ground in this skid (by design; 0 otherwise)
    std::int32_t air_steps = 0;   // steps since it last left the ground
    std::int32_t swing_kind = 0;  // 0 the gait's swing, 1 a quick placement, 2 a settling step, 3 in the air (the pose's leg)
    std::int32_t swing_steps = 0; // steps into a timed swing
    std::int32_t swing_len = 0;   // its length in steps
    float swing_to = 0.0f;        // its target x (a placement: relative to her feet)
    float swing_lift = 0.0f;      // its height
    float swing_u = 0.0f;         // 0 .. 1 through its swing (1 while planted)
    float swing_pitch = 0.0f;     // the pitch a timed swing arrives with (a brace's front foot comes down on its heel)
    float arc = 1.0f;             // the part of the gait's swing height it takes (a hurried step stays low)
    float need = 0.0f;            // how far the pelvis had to come down for this foot alone on the last step
};

// The joints of the last advance: world metres (x, y in the play plane, z depth).
struct FigureSkeleton {
    st::Vec3 pelvis;              // the middle of the hip joints
    st::Vec3 waist;               // the lumbar joint (pelvis top)
    st::Vec3 chest;               // the thoracic joint (waist top)
    st::Vec3 neck;                // the neck's base
    st::Vec3 head;                // the head's centre
    std::array<st::Vec3, 2> hip = {};
    std::array<st::Vec3, 2> knee = {};
    std::array<st::Vec3, 2> ankle = {};
    std::array<st::Vec3, 2> toe = {};
    std::array<st::Vec3, 2> shoulder = {};
    std::array<st::Vec3, 2> elbow = {};
    std::array<st::Vec3, 2> hand = {};          // the wrists
    std::array<st::Vec3, 2> grip = {};          // where each hand holds the pole (when on_pole)
    std::array<bool, 2> on_pole = {};           // the hand is on the pole
    st::Vec3 pole_foot;                         // the pole's butt
    st::Vec3 pole_tip;                          // its hooded end (the flame)
    float spine_bend = 0.0f;                    // radians: the angle between the two spine segments plus the pelvis' to the first (+ a crunch)
    float chest_twist = 0.0f;                   // radians: the chest's yaw against the pelvis'
    float pelvis_yaw = 0.0f;                    // radians: 0 facing +x, pi facing -x
    float head_yaw = 0.0f;                      // radians: her head's own yaw (it leads a turn)
    float hip_height = 0.0f;                    // the hip joints above her feet
};

// Body stage 1: the figure's torso frames as drawn on the last advance (what the skinned body's solve turns her by,
// st_lab_body.h). Each is {forward, up, side} as unit vectors in scene space, the side toward HER LEFT (index 0 of
// the pairs above); the neck's top is the head's base. Presentation only (nothing reads it back).
struct FigureFrames {
    std::array<st::Vec3, 3> pelvis = {};
    std::array<st::Vec3, 3> waist = {};
    std::array<st::Vec3, 3> chest = {};
    std::array<st::Vec3, 3> head = {};
    st::Vec3 neck_top;
};

// Dust the figure asks for (a heel dug in at a stop): the lab draws it with its own (the J-2 layer's puffs).
struct FigurePuff {
    st::Vec2 at;
    float strength = 0.0f;        // 0.2 .. 1
    float drift = 0.0f;           // m/s along x
};

// Body stage 1: the figure's measures (metres). The defaults are pass O's own figure (an adult of 1.70 m, long in the
// leg: the capsules the juries of passes N and O saw); a generated figure's are read from its rest file
// (st_lab_body.h: figure_measures_of), so that the lab's joints fall where her skinned body's joints are and her
// solve neither lowers her pelvis nor loses a limb's reach. Presentation only: no digest reads them.
struct FigureMeasures {
    float thigh_len = 0.46f;      // hip joint to knee
    float shin_len = 0.45f;       // knee to ankle
    float ankle_h = 0.08f;        // the ankle joint above the sole
    float hip_half = 0.085f;      // half the spacing of the hip joints
    float pelvis_up = 0.09f;      // the lumbar joint above the hip joints
    float waist_len = 0.15f;      // lumbar joint to thoracic joint
    float chest_len = 0.21f;      // thoracic joint to the neck's base
    float neck_len = 0.09f;       // the neck's base to its top
    float shoulder_half = 0.17f;  // half the spacing of the shoulders
    float shoulder_down = 0.04f;  // the shoulders below the neck's base
    float shoulder_back = 0.0f;   // ... and behind the chest's axis
    float upper_arm_len = 0.28f;  // shoulder to elbow
    float forearm_len = 0.25f;    // elbow to wrist
    // the straight leg, the sole to the hip joint
    float leg() const { return thigh_len + shin_len + ankle_h; }
    // her leg over the leg the lab's poses were authored for (pass O: 0.99 m): the pose channels of hip height and
    // hip ahead are authored in pass O's metres and are scaled by it as they leave the pose's targets
    float leg_scale() const { return leg() / 0.99f; }
};

class LabFigure {
public:
    // Body stage 1: the figure's measures. Setting them resets the figure (the next advance starts from her state);
    // a reset keeps them.
    void set_measures(const FigureMeasures& m);
    const FigureMeasures& measures() const { return ms_; }
    // The next advance starts from her state as it is (a start, E, a void cut's return): no blend, the chains hang.
    void reset();
    bool started() const { return ready_; }
    // One lab step. Not called in a hit-stop (A8.2: everything holds but the fire).
    void advance(const FigureFrame& f);
    // A step on which she is not advanced (a hit-stop): the next advances come out of the freeze at an easing pace
    // (pass N: a hand that leaves a held pose at full speed is a pop).
    void hold() { held_ = 1; }
    // Pass O: a held step with the breath's style on: the freeze is held but not dead (she and the pole shake, dying
    // out by its last step; her cloth and hair go on moving). freeze_left: the frozen steps still to come after this
    // one. With the style off it is hold().
    void hold_step(const FigureFrame& f, std::int32_t freeze_left);
    std::int32_t move_phase() const { return mv_phase_; }
    float strike_bow() const { return bow_; }               // pass O round 2: m of the strike's bow at the pole's middle (tests)   // figure_move_* (pass O; tests and the strips)
    // The snap's steps, from the press to the contact step: her hands may move fast there (the pops measure leaves
    // them out on these steps, as the brief allows; nothing else)
    bool snap_step() const { return mv_phase_ == figure_move_snap || (mv_phase_ == figure_move_contact && mv_age_ == 0); }
    // The frame's parts: out.count and out.parts (kind, root and pelvis_drop are the caller's).
    void write_parts(LabPose& out) const;

    const CoatTail& tail() const { return tail_; }           // the coat's back tail (the lab's coat())
    st::Vec2 pole_tip() const { return st::Vec2{sk_.pole_tip.x, sk_.pole_tip.y}; }
    float pelvis_drop() const { return crouch_.x > 0.0f ? crouch_.x : 0.0f; }
    // Her breath as drawn now (-1 out .. 1 in at rest, deeper when she is out of breath) and how far out of breath
    // she is (0 rested .. 1): tests and measures.
    float breath() const { return breath_now_; }
    float exertion() const { return exert_; }
    const FigureSkeleton& skeleton() const { return sk_; }
    // Body stage 1: the pelvis, waist, chest and head frames that go with skeleton() (the lab's own bases, no
    // derivation). Each is turned by the least rotation that lays its up along the segment the lab drew (pelvis to
    // waist, waist to chest, chest to neck, the neck's top to the head): the move layer (pass O) blends the drawn
    // segments in the picture's plane and turns the bases about the depth axis only, which leaves a base's up up to
    // 33 degrees off its drawn segment while a move hands back to the solve; its forward and side are kept otherwise.
    FigureFrames frames() const;
    const FigureFoot& foot(std::int32_t i) const { return feet_[static_cast<std::size_t>(i == 0 ? 0 : 1)]; }
    const FigureChain& braid() const { return braid_; }
    const FigureChain& scarf() const { return scarf_; }
    // The largest slide of a planted foot since the last reset (metres); and, apart, the furthest a foot slid
    // over the ground in one skid stop (by design: the body itself skids, the feet go into a brace).
    float max_plant_slide() const { return max_slide_; }
    float max_skid_slide() const { return max_skid_; }
    float cycle() const { return cycle_; }                   // the gait's cycle count (one per two steps)
    // The puff of dust the last advance asked for, if any (a stop's heel; presentation only).
    bool puff(FigurePuff& out) const {
        out = puff_;
        return puff_.strength > 0.0f;
    }
    // 0 a staff at rest, 1 carried, 2 sweep, 3 plant, 4 gather, 5 flourish, 6 across (the tuck), 7 a walking staff
    std::int32_t pole_mode() const { return pole_mode_; }
    // The idle's act now (figure_act_*; 0: her plain stance, or she is not at rest), the steps since it began, the
    // steps its move into it takes, and how many acts this rest has had (pass L2; tests and the sheets).
    std::int32_t idle_act() const { return act_; }
    std::int32_t idle_act_age() const { return act_age_; }
    std::int32_t idle_act_move() const { return act_move_; }
    std::int32_t idle_act_count() const { return act_n_; }
    std::int32_t rest_steps() const { return stand_steps_; }  // steps since she came to rest (0 while she moves)
    bool pole_aimed() const { return pole_aimed_; }          // the pole's end is put exactly on a point this step

private:
    struct Situation;
    struct Rig;
    void read_situation(const FigureFrame& f, Situation& s);
    void begin_yaw(const Situation& s);
    void step_yaw(const Situation& s);
    void step_feet(const FigureFrame& f, const Situation& s);
    void start_cycle(const FigureFrame& f, const Situation& s, std::int32_t first, float first_step, bool either_foot);
    void plant_foot(const FigureFrame& f, std::int32_t i, float x, float z);
    void begin_timed_swing(std::int32_t i, float to_x, std::int32_t steps, float lift, std::int32_t kind);
    void pose_targets(const FigureFrame& f, const Situation& s, Rig& t);
    void blend_channels(const Situation& s, const Rig& t);
    void solve(const FigureFrame& f, const Situation& s);
    void step_chains(const FigureFrame& f, const Situation& s);
    void emit_parts(const FigureFrame& f, const Situation& s);
    void settle_pops();
    void apply_recoil(const FigureFrame& f, const Situation& s);
    void apply_vault_flight(const FigureFrame& f, const Situation& s);
    void apply_move(const FigureFrame& f, const Situation& s);
    void begin_move(std::int32_t phase, std::int32_t len);
    FigureKin kin_now(st::Vec2 feet) const;
    void watch_joints(std::array<st::Vec3, figure_watch>& out) const;
    void put_kin(const FigureKin& q, st::Vec2 feet);

    bool ready_ = false;
    std::uint32_t age_ = 0;                  // steps since the reset (the flutter's clock)
    // ---- her state last step ----
    st::Vec2 prev_pos_;
    st::Vec2 prev_vel_;
    float prev_speed_ = 0.0f;
    std::int32_t prev_phase_ = 0;            // 0 ground, 1 air, 2 mantle, 3 roll, 4 void cut
    std::int32_t prev_strike_phase_ = 0;
    std::int32_t body_mode_ = 0;             // the key of her state: a change of it is blended
    float travel_ = 1.0f;                    // the direction of travel, +1 / -1 (the last one she moved in)
    FigureSpring accel_;                     // her x acceleration, eased (m/s^2)
    FigureSpring lean_;                      // the world lean it gives (radians, + toward +x)
    FigureSpring speed_;                     // her ground speed, eased (the gait's style follows it)
    FigureSpring moving_;                    // 0 standing .. 1 moving, eased
    FigureSpring root_lift_;                 // a step up or down is climbed over a few steps (her feet stay exact)
    // ---- the yaw ----
    FigureSpring yaw_;                       // the pelvis (unwrapped: a turn adds or takes pi, by its sense)
    FigureSpring yaw_chest_;
    FigureSpring yaw_head_;
    float yaw_base_ = 0.0f;                  // her facing as an unwrapped yaw (0 or pi, plus whole turns)
    float yaw_goal_ = 0.0f;                  // where the pelvis' yaw is going (the base, turned out at rest)
    float facing_was_ = 1.0f;
    bool flipped_ = false;                   // her facing changed on this step
    float turn_from_ = 0.0f;                 // the base before the last change of facing
    std::int32_t turn_age_ = 1000;           // steps since a plant and pivot began to turn her (1000: none)
    std::int32_t pivot_age_ = 1000;          // steps since a plant and pivot began (its poses; 1000: none)
    float pivot_speed_ = 0.0f;               // how fast she was going when it began
    st::Vec2 post_at_;                       // the pivot's post: where the pole's butt is planted, at her right hand's side (world)
    std::int32_t post_from_ = 5;             // the pivot's step on which it stands there (before it, it is on its way down under her hand)
    bool post_set_ = false;                  // the pole is the pivot's post now
    st::Vec3 post_h0_;                       // her right hand (relative to her feet) and
    float post_a0_ = 1.6f;                   // the pole's angle in the picture's plane when it was taken out of the carry to be the post
    float pivot_square_ = 0.0f;              // 0 .. 1: she stands square to the camera in the pivot's middle beat (her knees over her turned-out feet)
    FigureSpring turnout_;                   // 0 in profile .. 1 at rest: she stands turned a little toward the camera
    std::int32_t about_age_ = 1000;          // steps since her facing changed while she stood (the about-face at rest: a step round; 1000: none)
    float about_from_ = 0.0f;                // her hips' yaw when it began
    float about_staff_z_ = 0.0f;             // the staff's depth when it began (its place: staff_from_)
    float pole_far_ = 0.0f;                  // metres the pole is DRAWN behind where it is (an about-face passes it behind her, never across her face)
    // ---- the gait ----
    float cycle_ = 0.0f;                     // unwrapped: foot 0 meets the ground at whole numbers, foot 1 at halves
    std::array<FigureFoot, 2> feet_ = {};
    std::int32_t ground_state_ = 0;          // 0 stand, 1 move, 2 skid stop, 3 turn brake
    std::int32_t stand_steps_ = 0;           // steps standing
    std::int32_t move_steps_ = 0;
    float lock_from_ = 0.0f;                 // the cycle count from which the gait is held to the body's footsteps
    float start_dist_ = 100.0f;              // metres run since the last start from rest (the drive of the first two strides)
    FigureSpring drive_;                     // 1 low and driving .. 0 the upright run
    FigureSpring skid_;                      // the skid stop's pose (the brace)
    std::int32_t skid_hold_ = 0;             // steps the brace is still held after she has stopped
    std::int32_t skid_front_ = 0;            // the brace's front foot (the other is under her, on its ball)
    float skid_speed_ = 0.0f;                // how fast she was going when the stop began (the brace's depth)
    FigureSpring rock_;                      // the stop's end: what is left of her speed takes her trunk on over her feet, and back
    FigureSpring skid_trunk_;                // the brace as her trunk takes it: a little after her hips (overlap)
    std::int32_t stop_age_ = 1000;           // steps since a stop began (1000: none): the brace, the catch step, the recovery
    std::int32_t settle_stage_ = 2;          // after a stop: 0 the brace's rear foot has yet to step up, 1 the front foot has yet to come back, 2 done
    std::int32_t stance_lead_ = 0;           // the foot that stands ahead at rest (a stop leaves its front foot there)
    FigureSpring brake_;                     // the turn's plant
    std::int32_t turn_foot_ = 0;             // the foot planted for the pivot
    float turn_dir_ = 1.0f;                  // the direction she was travelling in when the turn began
    std::int32_t lead_ = 0;                  // the leg that leads in the air and lands first
    // ---- the air and the landing ----
    std::int32_t air_kind_ = 0;              // 0 a jump, 1 a fall (walked off), 2 a spring (a plant's launch)
    float run_jump_ = 0.0f;                  // 0 a standing jump .. 1 a running jump (by the take-off's speed)
    float air_v0_ = 6.0f;                    // the launch's vertical speed
    float fall_from_ = 0.0f;                 // the highest feet of this stretch
    float takeoff_y_ = 0.0f;                 // her feet where the stretch began
    float air_u_ = 0.0f;                     // where she is along the arc: 0 the take-off .. 0.5 the top .. 1 the ground
    std::int32_t apex_steps_ = 0;            // steps since she began to come down
    std::int32_t push_steps_ = 0;            // a jump off the ground: steps her feet may still hold the ground (the push-off)
    bool launch_ground_ = false;             // this stretch began on the ground (the take-off's squash is whole)
    float launch_floor_ = 0.0f;              // her feet on the last step before it (the ground she left)
    float launch_hip_ = 0.98f;               // her hips above it then
    std::array<bool, 2> leg_freed_ = {};     // a pushing foot left the ground on the last step: its leg blends into the air pose
    FigureSpring crouch_;                    // the landing's fold (metres of pelvis drop), a spring with an overshoot
    float crouch_omega_ = 23.0f;
    float crouch_zeta_ = 0.5f;
    FigureSpring hand_down_;                 // a hard landing: the free hand on the ground
    FigureSpring lip_hold_;                  // the mantle: her left hand on the ledge's lip (eased on and off)
    st::Vec3 lip_at_;                        // where (world)
    std::int32_t land_age_ = 1000;           // steps since the last landing
    bool land_hard_ = false;
    // ---- the idle ----
    float breath_ = 0.0f;                    // the breathing's phase, 0..1
    float breath_now_ = 0.0f;                // the breath as drawn now (-1 out .. 1 in, larger when she is out of breath)
    float exert_ = 0.0f;                     // 0 rested .. 1 out of breath (a run, a jump; it fades in a few seconds)
    float dist_ = 0.0f;                      // metres she has travelled on the ground (no two strides are drawn alike)
    std::int32_t idle_steps_ = 0;
    FigureSpring weight_;                    // -1 on the back leg .. +1 on the front
    float weight_target_ = -0.9f;
    std::int32_t settle_wait_ = 0;           // steps before the next foot may step to its place at rest (one at a time)
    bool stance_flipped_ = false;            // she has moved since her last stance: the next one is the other
    FigureSpring look_yaw_;                  // the head toward the nearest thing she could strike, or back along the lane
    FigureSpring look_pitch_;
    std::int32_t tap_age_ = 1000;
    FigureSpring akimbo_;                    // she leans on the staff with both hands for a while
    FigureSpring tiptoe_;                    // she rises on her toes (reaching up with the pole, the flourish)
    FigureSpring winded_;                    // out of a stop, out of breath: she leans on the staff with both hands until she has it back
    float winded_by_ = 0.0f;                 // how far out of breath she was when she stopped (0 .. 1)
    FigureSpring tidy_;                      // her free hand goes to the scarf at her throat, and comes away
    // ---- the idle's acts (pass L2) ----
    std::int32_t act_ = 0;                   // the act now (figure_act_*)
    std::int32_t act_prev_ = 0;              // the one before it (its posture is what the move into this one starts from)
    std::int32_t act_age_ = 0;               // steps since it began
    std::int32_t act_len_ = 60;              // its length: the move into it and its hold (the move out of it is the next one's move in)
    std::int32_t act_move_ = 48;             // steps of the eased move into it
    std::int32_t act_n_ = 0;                 // acts begun in this rest (small ones first, the larger the longer she waits)
    std::int32_t act_small_ = 0;             // which small act comes next (kept from rest to rest: no rest begins as the last did)
    std::int32_t act_mid_ = 0;
    std::int32_t act_big_ = 0;
    std::array<float, figure_act_count> act_w_ = {};      // each act's weight in her posture now (0 .. 1, eased)
    float gust_ = 0.0f;                      // the gust now (0 .. 1): it lifts the scarf's end, the braid, the coat
    float staff_side_ = 1.0f;                // +1 the staff stands ahead of her, -1 behind her (the change of side)
    bool wheel_idle_ = false;                // the wheel now turning is the idle's small one (not a strike's flourish)
    bool wheel_ask_ = false;                 // the idle asks for its small wheel on this step
    // pass M-2 (the breath's layer)
    float heat_ = 0.0f;                      // the frame's heat (FigureFrame::heat)
    float vault_lift_ = 0.0f;                // the pivot swings her body up over the pole: her pelvis above her feet's line (m)
    bool exhale_wheel_ = false;              // a long exhale's pole round has been asked for
    float yoke_ = 0.0f;                      // 0 .. 1: the staff is across her shoulders (eased with its act)
    float braid_front_ = 0.0f;               // 0 .. 1: her head is turned back: the braid lies over her shoulder, down her front
    float touch_ = 0.0f;                     // 0 .. 1: crouched, her free hand goes down to the stone and comes back to her knee
    // ---- the pose ----
    std::array<float, figure_channels> shown_ = {};
    std::array<float, figure_channels> shown_v_ = {};     // its change per second
    std::array<float, figure_channels> offset_ = {};      // what is left of the last change of state, decaying
    std::array<float, figure_channels> offset_v_ = {};
    std::array<float, figure_channels> target_prev_ = {}; // last step's targets (a leap of a target is carried as an offset)
    std::int32_t quick_steps_ = 0;           // a take-off opens fast: the blend's half life is halved for these steps
    std::int32_t arm_quick_ = 0;             // a stop's first steps: her arms take the brace's pose briskly (the pole is out before her at once)
    bool regait_ = false;                    // the gait's cycle was begun anew on this step: its poses are blended like a change of state
    // ---- the pole ----
    std::int32_t pole_mode_ = 0;
    bool pole_aimed_ = false;
    st::Vec3 pole_foot_;                     // its butt as shown last step (relative to her feet)
    float pole_angle_ = 1.6f;                // its angle as shown last step (radians in its plane, 0 forward, pi/2 up)
    st::Vec3 pole_foot_pace_;                // how its butt and
    float pole_angle_pace_ = 0.0f;           // its angle were moving on the last step (per second): a change of grip takes its pace on (pass L2)
    float pole_yaw_ = 0.0f;                  // the yaw of that plane
    st::Vec3 pole_dir_{0.0f, 1.0f, 0.0f};
    st::Vec3 pole_off_;                      // the decaying offsets of a change of grip
    st::Vec3 pole_off_v_;
    float pole_ang_off_ = 0.0f;
    float pole_ang_off_v_ = 0.0f;
    std::array<float, 2> grip_ = {1.15f, 0.80f};        // her hands' places along the pole as shown last step (left, right; m from the butt)
    std::array<float, 2> grip_off_ = {};                // the decaying offsets of a change of grip along the pole
    std::array<float, 2> grip_off_v_ = {};
    float slid_ = 0.0f;                                 // how far the pole has slid through her hand to stay off the floor (eased)
    std::array<st::Vec3, 2> elbow_side_ = {};           // the side her elbows bent to last step (they come round, never flip)
    FigureSpring pole_lag_;                  // the carried pole swings behind her hand
    FigureSpring pole_turn_;                 // a change of facing under a carried pole: it keeps its line and swings over the top (radians left)
    st::Vec2 staff_at_;                      // where the staff's butt stands at rest (world)
    float staff_z_ = 0.0f;                   // its depth: a hand's width off the play plane on her right, eased
    float staff_calm_ = 0.0f;                // 0 .. 1: settled, her hand has its stance's place on the staff (eased)
    float staff_push_ = 0.0f;                // metres her hand is put out so that the staff stands clear of her face (eased)
    bool staff_set_ = false;
    bool brake_staff_ = false;               // a stop dug the pole in ahead of her: it stands there until she takes it home
    std::int32_t staff_hop_ = 0;             // steps of the staff's hop to her side still to come
    std::int32_t staff_hop_len_ = 44;        // its length in steps
    float staff_to_ = 0.0f;                  // where it hops to (world x)
    bool staff_hop_far_ = false;             // it passes her on the camera's side: it is drawn behind her for the hop
    float staff_back_ = 0.0f;                // 0 .. 1: the staff stands behind her (eased: her arm hangs back to it)
    st::Vec2 staff_from_;                    // where it hops from
    st::Vec2 walk_butt_;                     // the walking staff's butt: where it stands, or where it lifted from (world)
    bool walk_planted_ = false;
    float walk_from_ = 0.0f;                 // her x when the walking staff last lifted
    float walk_ground_ = 0.0f;               // the ground its butt swings toward (eased over a step's edge)
    std::int32_t flourish_left_ = 0;         // steps of the flourish still to come (one heavy wheel of the pole)
    std::int32_t flourish_len_ = 1;
    bool flame_passed_ = false;              // this sweep lit a lamp or took a flame
    bool wheel_ = false;                     // this sweep's flourish has begun (it begins when the aim lets go)
    float wheel_from_ = 0.0f;                // the pole's angle where the wheel began (radians, in the sweep's plane)
    float wheel_fs_ = 1.0f;                  // the sweep's facing (the wheel's plane)
    std::int32_t contact_k_ = 0;             // the sweep's step on which it met its target (0: not yet)
    float aim_deg_ = 60.0f;                  // the aimed pole's angle (degrees in the sweep's plane): its recovery begins there
    FigureSpring settle_;                    // the pole set down after a strike: her knees give a little and she stands (m)
    // ---- the chains ----
    CoatTail tail_;
    st::Vec2 tail_drift_;
    std::int32_t tail_loose_ = 0;            // steps the coat's tail is still free to swing on past her legs (a stop threw it)
    std::int32_t tail_held_ = 1000;          // steps since her legs took it again (it is combed back gently at first)
    FigureChain braid_;
    FigureChain scarf_;
    std::array<FigureChain, 2> flap_ = {};
    // ---- pass N: the pop filter (a pose, a hold or a mode that changes in one step is carried as an offset that
    // eases out: the drawn hands and pole never jump; the solve's own state is kept apart in raw_sk_) ----
    struct PopTrack {
        st::Vec3 last;                       // the solve's point last step (relative to her pelvis)
        st::Vec3 vel;                        // its pace per step, as it was before any jump
        st::Vec3 off;                        // what is left of the jumps, easing out
        st::Vec3 off_v;
        st::Vec3 drawn;                      // the point as drawn last step
        bool have = false;
    };
    std::array<PopTrack, 4> pop_ = {};
    st::Vec3 pop_foot_was_;                  // the solve's pole butt last step (a butt that stands is kept)
    bool pop_stood_ = false;
    std::int32_t pop_mode_ = 0;              // the hold last step: the pole's mode, its aim, the hands on it
    bool pop_aimed_ = false;
    std::array<bool, 2> pop_on_ = {};
    std::int32_t held_ = 0;                  // 1: the last step was held (a hit-stop); then 2 .. 4 the steps since (0: long ago)       // 0, 1 her hands; 2 the pole's butt; 3 its tip
    std::array<st::Vec3, 2> pop_side_ = {};  // the side her drawn elbows bent to last step
    // ---- pass N round 2: the hit in her body. After the freeze her trunk snaps back from what she struck (a turn
    // about the waist, the arms and the pole with it) and rebounds past her pose; in the air all of her is thrown
    // back off it a little. Drawn only: raw_sk_ never sees it. ----
    FigureSpring recoil_turn_;               // radians about the waist (+: counter-clockwise as the camera sees it)
    FigureSpring vault_tuck_;                // round 2: the vault's flight, 0 .. 1 her legs gathered and leading
    FigureSpring recoil_wheel_;              // 0 .. 1: the pole's wheel after a port leads the pole, not her trunk
    FigureSpring recoil_kick_;               // the pole's own kick about her right hand (radians)
    FigureSpring recoil_x_;                  // metres (in the air only)
    FigureSpring recoil_y_;
    float recoil_turn_to_ = 0.0f;
    st::Vec2 recoil_push_;
    std::int32_t recoil_left_ = 0;           // advanced steps the snap is still held out before it rebounds
    FigureSkeleton raw_sk_;                  // the skeleton as the solve left it (the next solve starts from it)
    // ---- pass O: the strike as a move (apply_move). Her body is authored key by key over the solve: the snap, the
    // contact, the recoil, the coil that is the next wind-up, a plant's latch, the landing's catch and rise. Drawn
    // only: raw_sk_ never sees it. ----
    std::int32_t mv_phase_ = 0;              // figure_move_*
    std::int32_t mv_age_ = 0;                // steps since the phase began
    std::int32_t mv_len_ = 1;                // the steps its blend in (or out) takes
    bool mv_have_ = false;                   // mv_last_ holds a drawn pose
    FigureKin mv_from_;                      // the pose drawn when the phase began (relative to her feet)
    FigureKin mv_last_;                      // the pose drawn last step
    st::Vec2 mv_at_;                         // the point struck or aimed at
    std::int32_t mv_point_ = -1;
    std::int32_t mv_kind_ = 0;               // 0 a lamp's port, 1 a bell, 2 a sign, 3 iron, 4 nothing (a whiff)
    float mv_fx_ = 1.0f;                     // the strike's facing
    float mv_pole_from_ = 0.0f;              // the pole's local angle when the snap began
    std::int32_t mv_snap_ = 4;               // the sweep's step on which the contact is expected
    st::Vec2 mv_next_;                       // the coil: the point she is coiled away from
    std::int32_t land_size_ = 0;             // the catch: 1 a small one (1 or 2 links), 2 the whole
    std::int32_t land_front_ = 0;            // its front foot (planted, exact)
    float land_ground_ = 0.0f;
    st::Vec3 land_knee_;                     // the rear knee on the stone, the rear foot behind it (world, held)
    st::Vec3 land_rear_;
    st::Vec3 land_butt_;                     // the pole's butt struck down beside her (world, held)
    std::array<st::Vec3, figure_watch> watch_ = {};      // the joints as drawn last step, and how far each moved then
    std::array<float, figure_watch> watch_d_ = {};
    bool watch_have_ = false;
    std::array<float, 2> pin_ = {1.0f, 1.0f};   // how far each foot is held to the solve's place on the ground (0 .. 1: three steps after a landing)
    bool mv_retarget_ = false;               // the contact met another point than the snap swung at (its pose comes over the next steps)
    bool mv_done_ = false;                   // what was drawn last step is the solve's own pose (an out may end)
    FigureSkeleton held_base_;               // the freeze: the pose it shakes about
    std::int32_t held_steps_ = 0;
    std::int32_t held_total_ = 1;
    // pass O round 2: the hit's weight in the pole and in her body (the jury: "a freeze looks like a stall"): through the
    // freeze she presses on into the blow (her hips driven on, her arm folding, her knee up) and the pole bows under the
    // push; out of it the pole springs back straight and past it (the snap) and throws her off the point
    FigureKin press_kin_;                    // the contact's pose pressed all the way in (authored on the contact step)
    FigureKin held_kin_;                     // the contact's pose as the freeze began (it presses from there)
    bool press_have_ = false;
    float press_ = 0.0f;                     // 0 .. 1 how far she has pressed in
    float bow_ = 0.0f;                       // m of the strike's bow at the pole's middle (+ under the push; - past straight)
    float bow_v_ = 0.0f;
    st::Vec3 last_root_;                     // the last advance's root, facing and ground (a held step draws with them)
    float last_facing_ = 1.0f;
    bool last_grounded_ = true;
    bool last_roll_ = false;
    // ---- the result ----
    FigureSkeleton sk_;
    FigureMeasures ms_;                      // body stage 1: the figure's measures
    std::array<st::Vec3, 3> pelvis_b_ = {};  // forward, up, side of the pelvis, the waist, the chest, the head
    std::array<st::Vec3, 3> waist_b_ = {};
    std::array<st::Vec3, 3> chest_b_ = {};
    std::array<st::Vec3, 3> head_b_ = {};
    st::Vec3 neck_top_;
    std::array<float, 2> foot_pitch_ = {};
    float sink_ = 0.0f;                      // how far the pelvis came down to reach the planted feet on the last step
    float max_slide_ = 0.0f;
    float max_skid_ = 0.0f;
    FigurePuff puff_;                        // this step's dust (strength 0: none)
    std::int32_t part_count_ = 0;
    std::array<LabPart, lab_max_parts> parts_ = {};
};

}  // namespace stdemo
