# PC round: the rework's phase 1 (movement, camera, scale, the staff in her hand)

From the creative director, 2026-12-01. For the session on the owner's PC. Report to
`docs/handoff/pc_runs/2026-12-01/rework_phase1/REPORT.md`; three plain Turkish lines for the owner first.
`docs/handoff/briefs/pc_silent_path.md` is binding (hidden, off-screen, never `-log`, `-nosound`, the watchdog, no key
or window or sound while the owner is at the PC), with the owner's rules of the v1.0 sprint (`SUNTURN_SETUP_DISABLE=1`
before every Unreal command except the setup run this brief names, `-game` checks hidden and off-screen, never
`-unattended` or a map path, test switches only in non-shipping builds). Push only on the owner's word.

## What this build is
The owner's rework order (`docs/handoff/briefs/rework_2026_12_order.md`) asked first for: a permanent wide camera
that W never changes, the ground in view during a jump, her at about 15 % of the screen, the staff locked in her hand,
and crisp movement. Phase 1 does exactly that (`docs/handoff/reports/phase1__final.md`). **It has no fights:** the
combat prototype made on this PC today (kept as `docs/handoff/wip/combat_prototype_pc.patch`) is replaced by the
rebuilt combat in the next round; tell the owner so in your first line.

## 0. The prototype out of the way (nothing of it is lost)
Its text is kept in your local commits `d670605` and `4035980` (the patch file, the `.gitignore` line for
`tripo_enemies/_raw/`, `GENERATIONS.md` §9). Before pulling: restore the eight tracked files the prototype modified to
HEAD, and move the untracked `Shell/SunturnProbeCombat.cpp` out of the source tree (to `.render-scratch/prototype/`,
not deleted). **Keep** `SourceAssets/meshes/tripo_enemies/` and the four imported creatures in
`/Game/Sunturn/Gen/TripoEnemies`: they become the art of the moth, the beetle, the crow and keeper I. Then pull
(merge, never rebase or force), with your two commits on top.

## 1. Build and import
- `Derle.bat`: 0 errors expected; report every warning. New in the shell: the body's picture scale and grip
  (`SunturnBody.cpp`), the dash and pad-walk inputs, the camera (no toggle), `FMath::Sqrt` (first use).
- The editor setup once, headless (`sunturn_setup.run_blocking()`, the road of earlier rounds): it must import the
  ingested staff `Sunturn/SourceAssets/meshes/kit/pk_staff_r3.glb` into `/Game/Sunturn/Gen/Kit/pk_staff_r3/` and point
  `gen_manifest.json` "meshes" "pk_staff_r3" there. If the hand-made `pk_staff_r3` of the v1.0 sprint sits elsewhere,
  say where and leave it (unused). Then `use_hero_buildings.py --check` and `use_npcs.py --check`.

## 2. The log lines to copy (one silent start of chapter I)
`body picture: scale 0.78`, `body staff: pk_staff_r3 grip from ...: lantern (tip) 80.2 cm`, `body anims: N/10`, and the
three `ground speed measured` lines (the run clips' real ground speeds: the director puts them into
`Data/body.json`).

## 3. The records
The four lab records replay to the digests written in `phase1__final.md` (A, B, goal, the showpiece), and B once more
with `-SunturnDemoReplayKeys` (0 key warnings).

## 4. The stills (1600 × 900, silent, each looked at by you and described)
- `verify_wide_camera_jump.png`: chapter I and chapter II, a full jump's apex near the start: is the ground under her
  in view, is she about 15 % of the frame's height (measure her height in pixels), is any backdrop card's edge visible?
  Also one still each at the start of chapters III, IV and V for card edges.
- `verify_hand_grip_macro.png`: `-SunturnMacroHand -SunturnMacroHandPose=idle,run,jump,strike` (non-shipping) facing
  right, and once facing left: does the fist close round the shaft, does the staff slide, are the wrists strained?
- Two stills of a run at full speed 0.1 s apart: do her feet slide?

## 5. The owner's copy and a smoke test
`Paketle.bat oyna` (the director's mode; the music and `Gen/Meshes` parked and brought back as in every round), the
container listing proof (`Gen/Kit/pk_staff_r3` present), one silent start of the installed Shipping exe, exit 0.

## Report
Three Turkish lines first (what the owner will feel and see; that the old fights are gone until the next build), the
build, the log lines, the replays, the stills with your reading, the zip-less install, what you could not do.
