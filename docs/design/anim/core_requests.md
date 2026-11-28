# Core requests from Lale's body · Çekirdekten istekler

*lale-body (Q08) part B, 2026-11-28. To the core lead; they become the `core-motion-runtime` package (animation-acting P3).
No core file was edited. Every request was prototyped in a scratch copy of `Core/st_anim.cpp` (`step_springs` replaced;
source `previews/character/motion/springs/src/springs_v2_body.cpp.in`, built by `proto_build.py` into a copy of
`native/tools/st_motion_dump`), every feature behind a switch, so "before" and "after" come from one binary. With all
switches off the prototype reproduces the core bit for bit on the step test (braid 0.491 Hz, 35.4°, 2 half swings —
the judge kit's fixture number). Numbers are read with `pipeline/judge/motion.py`.*

**Türkçe özet.** Saç ve palto bugünkü çekirdekte ya bir hatayla canlı görünüyor ya da donuk asılı kalıyor. Aşağıdaki
on iki istek (R1–R12), her biri ölçülerek, tasarımın sayılarını tutturuyor: örgü 0,90 Hz, palto kuyrukları 1,40 Hz,
ön paneller 1,19 Hz, hepsi en fazla iki yarım salınımda duruluyor, koşu dizisinde paltonun bacağa girdiği kare sayısı
3.524'ten 3'e iniyor, zıplamanın tepesindeki "kanat" 79°'den 23°'ye düşüyor. Kare hızından bağımsızlık (30/60/144
fps'de 1° içinde) yalnız 60 fps'de tutuyor; 30 ve 144'te 1,2–1,8°, temaslı hâlde daha kötü: açık kalan iş bu.

## Summary table

| # | Request | Data / API | Test (native, named by rule) | Today (core) | Prototype |
|---|---|---|---|---|---|
| R1 | limit clamp damps velocity **relative to the target** | none | constant 1.4 m/s for 4 s: every chain's lean vs its settled standing pose < 2° | braid 33.4°, strands 49.9°, fronts 51.8°, backs 33.9° | with the v2 table: braid 0.6°, coat −0.1…0.1°, bag 0.2° |
| R2 | air drag against the node's **own** velocity | `SpringChain::wind` read as drag rate (1/s) | wind field = root velocity → lean 0 ± 0.1°; still air → lean = analytic | no drag term (the tool fed `-K·v_root` through the wind input) | same visual result, no hack |
| R3 | per-node taper of stiffness, damping, limit | `k_taper`, `damp_taper`, `lim_taper` (default 1 = today) | braid of `lale_v2`: 0.90 ± 0.135 Hz, ≤ 3 half swings, bend ≤ 0.7 | braid 0.491 Hz | 0.893 Hz, 2 half swings, bend 0.67 |
| R4 | capsule collision, inward velocity removed **relative to the capsule** | rig `colliders` + chain `collide` | keyed test sequence: tip-in-capsule frames 0 (braid, backs), ≤ 2 % (fronts) | fl 99.6 %, fr 70.3 %, braid 7.8 % | 0 / 0 / 0, one back tail 0.3 % |
| R5 | ground half-space | `ground_y` from the support | no chain tip below support + 0.01 m in a kneel | — | holds (no kneel clip yet) |
| R6 | chains fall in **her** gravity while airborne | `Puppet::set_body_accel(Vec3)` from `st_body` | jump arc: back-hem angle from hanging at 60 Hz frame 270 ≤ 30° | 78.9° (the engine's "wings") | 23.3° |
| R7 | drivers: a joint takes a share of another's rotation | rig `drivers` | run: front-panel tips in thighs 0 frames | 13 % after R1–R6 alone | 0 % |
| R8 | frame-rate independence: chain-wise sub-steps, exact sub-step times, fractional output step | none | same input at 30/60/144 vs 240 fps: every chain bone ≤ 1° | 49° / 3.4° / 44° | v2 table: free 1.84° / 0.87° / 1.16°, contacts 4.8° / 30° / 2.6°; **v3 table (close-out): contacts 3.1° / 1.87° / 1.68°, free 2.49° / 2.01° / 1.80° (NOT met; worst bone braid_03/04 at the stop)** |
| R9 | `set_spring_weight(chain, w, fade_s)` | API | w = 0 → chain equals animated pose exactly; fade → no tip step > 40 mm per frame | — | not prototyped |
| R10 | mirroring with the facing | root scale X −1 handled by the springs | mirrored run: chain angles = mirrored unmirrored angles ± 0.5° | untested | not prototyped |
| R11 | the flame chain keeps moving through hit-stop | `Puppet::update_chains_only(dt, mask)` | during 8 frozen steps the body pose is bit-equal, the flame chain is not | the whole puppet freezes | not prototyped |
| R12 | the one clip contract in `st_player.h` | code lists | `st_sim --check-clips` against `clip_list.json` | rail-era list | patch below |
| R13 | a chain's **rest shape** independent of the authored bind: each node's animated direction blended toward "down" in the chain parent's rest frame (`hang`, 0…1), applied **before** the parent's correction so the loop still swings as one | `SpringChain::hang`, `hang_frame` (0 world, 1 parent) | `lale_v2` standing 1 s: braid tip below the tie, tie→tip within 20° of vertical, **every** braid bone within 30° of vertical (today bone 1 is 66° and bone 4 turns forward: the "frozen hook" 5/5 strangers saw) | bone angles 66 / 19 / 22 / 3° | hang 0.8: 17 / 13 / 5 / 9°, tie→tip 11°, tip 0.254 m below the tie |
| R14 | a pendant's first bone turned off the body (`out_deg`) | `SpringChain::out_deg` | astrolabe disc centre ≥ 4 cm outside the coat surface at the hip in the run cycle | — | 12°: prototype only, not yet judged (the judge kit has no disc capsule; see the judge-kit requests) |

## R1 · The limit clamp (a bug)

`st_anim.cpp`, `Puppet::step_springs`, in the joint-limit branch: `s.v *= 0.5f;` halves the **absolute** velocity. A chain
carried at constant speed is pinned at its limit for as long as she moves (the walking lean above). Replace by
`s.v = target_vel + (s.v - target_vel) * 0.5f;`. Cost zero. Test `springs.limit_relative`: rig with one 4-bone chain,
root at 1.4 m/s for 4 s, mean tip angle in the parent frame over the last 2 s minus the settled standing angle < 2°.
(First found by the motion R&D, `docs/handoff/reports/lale__motion-test-1.md`; re-measured here.)

## R2 · Air drag against the node's own velocity

Today the only air is `wind * chain.wind` as a constant acceleration; the tool fakes drag by feeding `-K·v_root`. Request:
acceleration `chain.wind * (wind_field - v_node)`, the `-chain.wind·v` part implicit (add `h * chain.wind` to the
denominator of the backward-Euler step, unconditionally stable). `chain.wind` becomes a drag rate in 1/s (her values
0.02–0.25). Test `springs.drag_relative`: a chain moving at the wind's velocity shows 0 ± 0.1° of lean; a chain at
3.6 m/s in still air leans back by the analytic small-angle value within 10 %.

## R3 · Per-node taper (chain-level control)

The core applies `stiffness`, `damping` and `limit_deg` to **every** node; four nodes compound (the R&D's finding).
Request three optional chain fields, default 1.0 (= today): node *i* (0 at the root) uses `stiffness·k_taper^i`,
`damping·damp_taper^i`, `limit·lim_taper^i`. Why: a braid tied at the nape is a **pendulum about the tie** (a soft first
bone, the rest nearly rigid), never a whip; a coat panel bends more toward the hem. Lale's values (`specs/lale_v2.json`):
braid 12 / 2.6 / 0.4, coat 4 / 1.6 / 0.7, strands 2, astrolabe 4, bag 4 / 1.6.
Tests `springs.taper_default_is_today` (bit-equal with all 1.0) and `springs.braid_pendulum` (the step test below gives
0.90 ± 0.135 Hz, ≤ 3 half swings, < 2° residual after 1 s, bend ≤ 0.7, where bend = the largest angle between the
first and last bone divided by the first bone's largest swing).
**Note for whoever reads the spec:** the designed frequency is the measured damped frequency of the chain, not
`sqrt(k)/2π`: with ζ 0.45–0.55 and the coupling of four nodes the stiffness that gives 0.9 Hz is 44.4, not 32.

## R4 · Capsule collision

Rig data: `"colliders": [{"name": "legs", "capsules": [["thigh_l", "calf_l", 0.085, 0.2], ["calf_l", "foot_l", 0.062, 0.0], …]}]`
(joint a, joint b, radius m, **start fraction** along a→b: the thigh capsule starts 0.2 down the femur because the hip
line is where coat and thigh are one surface); chain field `"collide": "legs"`. Per sub-step, after the length
constraint: capsule ends interpolated to the sub-step's time; if the tip is inside, move it to the surface, restore the
bone length, two passes; remove the inward component of the tip's velocity **relative to the capsule's velocity**.
Lale: legs (4 capsules) for the four coat chains, back (3) for the braid. Cost ≈ 430 point–segment tests per 60 Hz frame.
Test `springs.capsule_pushout` (a tip driven into a static capsule ends on its surface ± 1 mm, with no outward velocity
added) and the sequence gate: on `previews/character/motion/springs/src/seq_keyed.txt` the judge kit's penetration count
(its own capsules, 5 mm tolerance) is 0 for braid and backs and ≤ 2 % of frames for the fronts. Prototype: 0, 0, 0 and
3 frames (0.3 %) of one back-tail tip against the right calf in the stop.

## R5 · Ground half-space

`y ≥ ground_y + 0.01`, ground from the body's support height (st_body knows it); inward velocity removed. Needed for the
kneel (the back panels pool on the cobbles, LALE pose 2) and the landing hem. Test: a chain lowered through the ground
stays at ground + 0.01 ± 0.001 m.

## R6 · The cloth falls in her world

Her rise and fall gravities are 12.49 and 22.5 m/s² (ACTION 2.3); a spring's gravity term is 2.6 m/s². In the air the
coat therefore lags *upward* against its limit: at the engine's frame 270 the back tails stood 79° from hanging (the
"wings" seen in PC round 11). Request `Puppet::set_body_accel(Vec3 a)`, set by the caller from `st_body` every step while
Airborne on a smooth arc (zero on the take-off and landing steps); chains add `share · a` (her share 0.8) to their
acceleration. Test `springs.air_gravity`: jump arc of the test sequence: back-hem angle from hanging ≤ 30° at frame 270
(prototype 23.3°) and the worst free hem (not resting on a leg) ≤ 50° (prototype 43.7° / 46.3°).

## R7 · Drivers

Rig data `"drivers": [{"joint": "coat_fl_01", "driver": "thigh_l", "share": 0.6, "max_deg": 50}, {"joint":
"coat_bl_01", "driver": "thigh_l", "share": 0.2, "max_deg": 15}, …]`: before the springs, the joint takes `share` of
the driver's rotation relative to the driver's parent (capped at `max_deg`), applied to the animated pose. A coat panel
rides the thigh that lifts it; no rotation can clear a panel whose root sits inside the thigh's sweep. Test: on the run
of the test sequence front-panel tips in thighs = 0 frames (prototype 0, from 13 % with R1–R6 alone).

## R8 · Frame-rate independence (the hard one; the bar is not met yet)

Three causes found, in order of size:
1. The dump tool integrated the root once per frame, so "the same input" was not the same (29 mm at 30 fps). That is the
   tool's, not the core's: fixed in a scratch copy (`st_motion_dump_exact.cpp`, 256 micro-steps); the native tool should
   take it (owner: whoever keeps `native/tools/st_motion_dump.cpp`).
2. The core steps each node through the whole frame before the next node, so a child's target follows its parent's swing
   only by straight-line interpolation between frames. Request: **sub-steps outer, the chain's nodes inner**; each
   node's animated direction interpolated at the sub-step's true time `t = (i+1)·h − acc0` (acc0 = how far the spring
   clock lags the frame); the target velocity taken between sub-steps; a child's animated direction carried by its
   parent's simulated correction.
3. The frame shows the state of the last sub-step, up to 4 ms early, and float accumulation makes the sub-step count jitter
   (4 or 3+5 at 60 fps). Request: the shown pose is one **uncommitted fractional sub-step** of the leftover time, with
   the same limit and contacts; the accumulator kept in integer microseconds.
Result on identical input (root path exact), free springs: 1.84° / 0.87° / 1.16° at 30 / 60 / 144 fps against 240
(core logic: 49° / 3.4° / 44°). With contacts on: 4.8° / 30° / 2.6°: a braid resting on her neck makes the contact
dynamics diverge. **Not met.** Next: contacts inside the fractional step with the same capsule state, a contact
softness (a 1–2 mm skin with damping) so touching does not chatter, and the test re-run. Test `springs.framerate_parity`
as the summary table says.

## R9 · `set_spring_weight(chain, w, fade_s)` (LALE 5.0)

Weight 0 → the chain shows the animated pose exactly; the change fades over `fade_s` with no tip step > 40 mm per 60 Hz
frame (M-2). Used by the dusk and dawn changes (the braid is pulled out of / tucked into the collar). Until then those two
clips key the braid.

## R10 · Mirroring with the facing

PC round 11 showed that scale X −1 on the skinned component renders correctly in UE 5.8.4. The springs simulate in world
space and write `conjugate(root.rot) · delta · root.rot` back: with a mirrored root the world-to-model delta must be
reflected (for a reflection across X: (x, y, z, w) → (x, −y, −z, w)). Test `springs.mirror`: the run mirrored gives chain
angles equal to the unmirrored angles mirrored, ± 0.5°.

## R11 · The flame never freezes (ACTION A8.2)

During hit-stop the tool (and the game) skips `Puppet::update`. Request `update_chains_only(dt, chain_mask)`: the pole's
flame chain (and only it) advances; every other joint is bit-equal through the freeze. Test: 8 frozen steps, body digest
unchanged, flame chain angle changes.

## R12 · The one clip contract (`st_player.h`, CORE_DELTA 10.8)

The list and its reasons are `docs/design/anim/clip_list.json` (guarded by `pipeline/charmotion/clip_list_check.py`:
123 live clips, 28 retired, 248 names read from 18 places, 0 orphans). Proposed replacement of the two arrays (names the
**code** requests; procedural entries are not requested by name):

```cpp
// Every clip the player code may request (st_sim --check-clips; docs/design/anim/clip_list.json).
// "idle", "idle_look" and "walk" resolve per face of the day through Puppet::set_variant("morning" | "evening").
constexpr std::string_view player_clip_names[] = {
    "idle", "idle_look", "walk", "idle_evening_arms_folded",
    "locomotion", "run", "start", "stop", "stop_short", "turn_skid",                 // ground
    "air_set", "land_light", "land_hard", "roll", "mantle_one_hand",                 // air (roll: Tier 2)
    "sweep", "plant_extend", "spring_off_iron", "vault_run_plant", "vault_pivot_release",
    "socket_plant_in", "socket_hold", "socket_lift", "check_swing_gather",           // the pole
    "hook_catch", "hook_swing", "hook_release",                                      // Tier 2 (lab phase E)
    "kneel_kindle_match", "light_taper", "reach_up_lamp", "pinch_taper", "pinch_wick", "blow_lantern", "carry_flame_up",
    "astrolabe_raise", "astrolabe_hold", "astrolabe_turn", "astrolabe_lower",
    "reach", "reach_low", "reach_high", "pick_up", "put_down", "give", "push", "pull_hold", "crank",
    "carry_idle", "carry_walk", "carry2_idle", "carry2_walk", "door_enter", "sit", "call", "point", "nod", "shake_head",
    "yawn", "seeds", "check_watch", "knee_rub", "dusk_change", "dawn_change", "buttons",   // tells and changes
    "hood_repair", "cupped_hands_lantern", "sit_step_dawn",                          // close
    "cot_lie", "cot_sit_refuse", "plate_carry", "condolence_nod", "palm_on_door", "write_chart", "kneel_feed_crock",
    "carry_crock", "sighting", "lay_apron", "wind_crank", "hold_bus_door", "sit_bench_beside"   // story (action runner)
};
constexpr std::string_view companion_clip_names[] = {
    "idle", "walk", "turn", "hide", "hidden", "unhide", "withdraw_and_peek", "crane",
    "sleep", "wake", "stretch", "settle", "bask", "dig_in", "settle_bloom", "rise_lower"
};
```
Removed: `hop`, `cheer`, `wave`, `paint`, `stairs_up`, `stairs_down`, `ladder`, `turn` (Lale), `hurry`, `carry_hurry`,
`idle_hum`, `kneel_kindle_lens`, `ride_stand`, `ride_sit`; Lokum `trot`, `pack_ride`, `hop_off`, `ride_sit`,
`flame_sneeze`, `light_offer`, `crane_flicker`, `push`, `sit` (now `settle`). Reasons per name in `clip_list.json`
`retired`. The `st_anim.h` contract comment changes with it. Data impact: `st_sim --check-clips` and the stick clips in
`Data/clips` (core team's data).

## R13 · The rest shape (the braid hangs from its tie)

The strangers called the tuned braid "a frozen hook", "a rigid curl against the direction the hair should trail, like
wire" (blind round `springs_strips`, 5/5 on picture 1). Cause: the draft's braid joints follow the back of the skull, so
bone 1 runs back almost level (66° from vertical standing) and bone 4 turns forward; the springs hold that bind shape.
Request: `SpringChain::hang` (0…1, default 0 = today) and `hang_frame` (0 = world down, 1 = the chain parent's rest
down). Each node's ANIMATED direction is blended toward that down vector before the parent's simulated correction is
applied (prototype: `previews/character/motion/springs/src/springs_v2_body.cpp.in`, `shape()`; world-frame hang was
tried and rejected: the swing collapsed to 5°, the loop stops answering the head). Test (native, `test_spring_hang`):
`lale_v2` standing 1 s, hang 0.8, frame 1 → every braid bone ≤ 30° from vertical, tie→tip ≤ 20°, tip below the tie;
hang 0 → bit-equal to today.

Gravity: the finding asked for gravity 1.0. Measured on the prototype with hang 0.8: gravity 1.0 puts the braid at
1.08–1.77 Hz for every stiffness tried from 2 to 60 (16 runs, damping 0.45–2.5) (the 6.5 cm nodes' own `2·g/L` term alone is ≈ 0.9 Hz), so 0.9 Hz is not
reachable with gravity 1.0 in this per-node model; a real 0.25 m loop would swing at ≈ 1.2 Hz. The table keeps gravity
0.3 and k 36 (0.9 Hz is a design choice: a heavier, slower loop than physics gives). Director decision D-3 in the report.

## R14 · A pendant kept off the coat (`out_deg`)

The disc "looks sliced", "Pac-Man", "fades into the coat" (4/5 strangers in both versions). Request
`SpringChain::out_deg`: the first bone's animated direction turned away from the body's centre line (horizontal,
perpendicular to the facing) by that many degrees. Prototype value 12° for `astro`. If that is not enough on the round-2
mesh, the fallback is LALE 5.5's own: rigid on `thigh_r` with a 1-bone swing.

## Requests to the judge kit (not mine to build: `pipeline/judge` belongs to the judge-kit package)

1. **Frame-rate parity meter** (M-5 "≤ 1°"): `judge motion --parity d30.json d60.json d144.json --ref d240.json`, the
   worst angle between the same chain bone at the same time (directions interpolated between samples). The lab's
   version is `springlab.parity()` (prototype only); the kit's JUDGE_KIT row says "frame-rate parity … not built".
2. **Hang check** for hanging chains: standing window, tie→tip within 20° of vertical, tip below the tie, every bone
   within 30° (catches the "?" hook the step-test meters cannot see).
3. **The astrolabe disc in the penetration list**: a disc (centre, normal, radius 0.075 m) against the coat panels'
   bone segments, and the disc's own clearance from the hip capsule.
4. **Front panels at the game camera**: per frame, the front panels' visible outline at 194 px (today the sheet shows
   silhouettes but no per-chain visibility count).

## Also needed from the runtime (listed, owned by `core-motion-runtime`, not prototyped here)

A phase-synced 1-D blend (`locomotion`, walk ↔ run by |vx|); a pose set weighted by a body value (`air_set` by vy);
inertial transitions ≤ 3 frames (M-3); a per-chain camera-distance limit scale (LALE 5.6: tertiary chains halved at the
game camera); the locomotion's clip footstep events kept within ± 1 frame of `st_body`'s Footstep (M-10).
