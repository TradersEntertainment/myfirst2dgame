# PC round brief: play Lale's core motion dump on her skinned FBX in the real engine

From the motion R&D (charmotion), 2026-11-27 night. For the helper on the owner's PC. One experiment, no
new game code: a **variant of the existing experiment `Shell/SunturnSkelTest.*`** (round 7) that reads a
file of bone transforms computed by the core and writes them into the poseable mesh every frame. You write
the shell code; this brief only says what the file is, what to do with it, and what to capture.

> **Sahip için tek cümle:** Lale'nin koşusu, zıplaması ve vuruşu oyunun çekirdeğinde hesaplandı; bu turda
> aynı hareketi gerçek motorda, onun derili modeli üzerinde oynatıp fotoğraflıyoruz.

## 1. Files (copy to the PC with the repository)

| File | What |
|---|---|
| `pipeline/_explore/lale/motion/lale_draft_rigged.fbx` | her skinned figure, **111 bones** (the generator's 80 + ours: braid 4, temple strands 4, coat 16, bag 2, astrolabe 2, watch 1, pole prop 2), meshes for body, braid, pole, astrolabe, bag (the bag is morning-only: it is in the file; hide its material slot `bag_*` or ignore it), ~55k triangles, 6.4 MB, embedded textures, **real size in metres** (1.66 m) |
| `pipeline/_explore/lale/motion/lale_motion_test_01.engine.json` | the motion: 479 frames at **60 Hz** (7.98 s), one JSON (2.6 MB), format below |
| `previews/character/motion/*.png`, `lale_motion_test_01.mp4` | what it must look like (the same dump rendered in Blender) |

## 2. Import

As in round 7 (`AssetImportTask`, Interchange, headless) into the git-ignored `Content/Sunturn/Gen/Exp/LaleMotion/`.
Check and log:
- SkeletalMesh with **111 bones**, names exactly as `bones` in the JSON (all lowercase: `root, pelvis, spine_01 … braid_01 … coat_fl_01 … pole, hood`).
- Height **≈ 166 cm** in the component (our FBX is in metres: run SkelTest with **`-SunturnSkelScale=1`**, not the round-7 default 1.66). If the import gives 1.66 cm or 16600 cm, fix the import scale, not the data.
- Reference pose orientation (component space): her **front = UE +Y**, her **left = UE +X**, up = +Z. Check with three
  bones: `head` ≈ (1, 0, 147) cm, `hand_l` ≈ (+52, −2, 100), `hand_r` ≈ (−52, −1, 99), `foot_l` ≈ (+8, −5, 13) (sums of
  `rest_local_cm` along the parents give every bone's expected component position). If the import rotated the mesh
  (e.g. front = +X), find that rotation G once (it is a multiple of 90° about Z) and use it in §3, step 4.

## 3. The file and how to apply it (`-SunturnSkelTest=dump -SunturnSkelDump=<path>`)

```json
{"format": "sunturn-engine-pose/1", "fps": 60, "frame_count": 479,
 "conversion": "ue_pos = 100 * (x, -z, y); ue_quat = (qx, -qz, qy, qw)",
 "actor_rotation": [qx, qy, qz, qw], "actor_yaw_deg_ue": -90,
 "bones": ["root", "pelvis", ...], "parents": [-1, 0, ...], "rest_local_cm": [[x, y, z], ...],
 "frames": [{"t": 0.0, "clip": "idle", "frozen": false, "events": [], "actor": [x, y, z],
             "bones": [tx, ty, tz, qx, qy, qz, qw,  tx, ty, tz, qx, qy, qz, qw, ...]}]}
```
- Units and axes are already the engine's: **centimetres, UE axes**. The conversion was done on our side with
  exactly `st_coords.h`'s `to_ue_pos` / `to_ue_quat` (scene S: metres, +X right, +Y up, +Z into the screen;
  engine = 100·(x, −z, y); quaternion (x, −z, y, w)).
- `bones` order = the core's joint order (parents before children; index 0 = `root`). Map each name to the
  mesh's bone index **once** at load (`GetBoneIndex`); log any name not found (there should be none).
- `frames[i].bones` = 7 floats per bone: the **parent-relative** translation (cm) and rotation, in the core's
  joint frames. The core's joint frames have **identity rest rotation** (at rest every joint frame is aligned
  with the component axes); the FBX bones have their own axes. Map them with the reference pose, per bone b
  with parent p (for `root`, p = the component):
  1. once: `Rb` = component-space rotation of bone b in the reference pose (compose `GetRefBonePose()` from the root down);
  2. each frame: `t_b, q_b` from the file;
  3. **engine local rotation = Rp⁻¹ · q_b · Rb ; engine local translation = Rp⁻¹ · t_b** (Rp = `Rb` of the parent; for the root, identity);
  4. only if §2 found an import rotation G: use `G⁻¹·q_b·G` and `G⁻¹·t_b` in place of `q_b`, `t_b`.
  Write all 111 into `BoneSpaceTransforms` (scale 1), then `MarkRefreshTransformDirty()` — exactly the round-7 path.
  (Equivalent check: in component space, bone b = (component position from the chain, q_world_b · Rb).)
- **Root motion** is in `actor`: the component's location per frame (cm, UE axes) — add the probe offset you use
  (round 7 put the figure at (−300, 50, 0)); rotation = `actor_rotation` (constant: she faces the direction of
  travel, UE +X, `actor_yaw_deg_ue` = −90 as a yaw; do not also apply SkelTest's yaw 90). She travels from x = −600
  to about +904 cm over the 8 s: frame the probe camera on her (a follow camera, or a wide fixed one) or subtract
  `actor.x` and leave her running on the spot (say which).
- **Frame rate:** frame i is at t = i / 60. Advance by real time (`i = floor(t·60)`, hold the last); or one frame per
  tick at a fixed 60 fps. `frozen: true` frames are the game's hit-stop (8 steps at the strike's contact): they repeat
  the pose on purpose. `events` (`footstep_l`, `land`, `contact`, `pole_tap`) may be logged.
- What it contains: the core (st_anim) computed every joint: clips, cross-fades, walk sync, lean, breathing and the
  spring chains; on top, **two prototypes of our tool** (labelled in the file's `prototype`): a one-line fix of the
  spring limit clamp and a capsule push-out of the coat panels and braid. Nothing is computed in the engine.

## 4. Captures (high-resolution stills, the figure ≥ 600 px tall, plus one wide game-camera still of each)

| # | When (t, frame) | What it must show |
|---|---|---|
| 1 | run burst: t 3.00 → 3.70, every 5th frame (frames 180–222, 9 shots) | the skin follows 111 bones with **no stray or exploded vertices**; the coat opens at the front round the leading thigh and the two back tails part at the **vent**; the braid loop hangs back over the red scarf knot; the pole in the right hand, flame end low behind; feet flat on the floor at contact (no floating, no sinking) — compare with `previews/character/motion/lale_strip_run.png` |
| 2 | jump apex: t ≈ 4.30 (frame 258) and 4.50 (frame 270) | knees drawn, the coat bell open, the braid lifted; nothing passes through the legs |
| 3 | landing: t 4.58 → 4.75, every frame (frames 275–285) | feet down first, the hem coming down 2–4 frames later, deep compression, head dipping late; no coat panel inside a thigh — compare `lale_slowmo_landing.png` |
| 4 | strike: t 6.28 → 6.42, every frame (frames 377–385; the hit-stop holds frames 381–384, t 6.35–6.40) | wind-up, the long contact line, the held contact, the follow-through; both hands on the shaft; the pole never through her head — compare `lale_slowmo_strike.png` |
| 5 | the whole 8 s as a screen recording if the PC can (or every 10th frame) | pops at clip changes (t 0.80 walk, 2.30 run, 3.91 jump, 4.94 run, 5.98 stop, 6.28 strike, 6.56 idle); jelly after the stop |
| 6 | **mirror test** (LALE v2 §5.8: the whole character mirrors with her facing): one frame of the run (frame 200) with the component's relative scale **X = −1** | does a negative-scale skeletal mesh render correctly in this engine version (normals / winding / shadows)? If not, say what you see: the fallback is a mirrored skeleton asset |

Log per frame cost of the pose write (as round 7: µs for 111 bones, averaged), the import warnings, and the three
reference-pose bone positions of §2.

## 5. What we will learn
That the same 111-joint pose the core computes plays unchanged on the engine's skinned mesh (the direction
decided in DIRECTOR_NOTES §8), what the coat's re-weighted skirt does under the real skinning, and whether the
mirror is free. Report back as `docs/handoff/pc_runs/<date>/REPORT.md`, "Round 8 — Lale's motion dump".
