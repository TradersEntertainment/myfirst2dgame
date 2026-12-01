# The rework's integration: one playable loop with fights, the forge and Lokum (brief)

From the creative director, 2026-12-01. Follows phase 1 (movement, camera, scale, grip: `docs/handoff/reports/phase1__final.md`)
and the gameplay core (`docs/handoff/reports/gameplay__architecture.md`, `gameplay__PROGRESS.md`). Binding: `docs/design/REWORK_2026_12.md`
(§15 holds the director's rulings), the code map `docs/handoff/reports/rework__code_map.md`.

## What exists when this starts
- Phase 1: the movement (dash as a body phase, W as up, coyote, buffer, cancels), the camera (one wide camera, the
  dead zone, cards), her 0.78 picture and the grip, the four lab records re-pinned, the chapter switch `"combat"`.
- The gameplay core: `Core/st_combat*`, `st_foes`, `st_boss`, `st_gear`, `st_lokum`, `combat.json`, `gear.json`, a
  combat sandbox, tests. **One known overlap:** the core's architecture moves her for the dash by holding the body's
  velocity; phase 1 made the dash a phase of the body. **The body's dash wins** (ruling 6): the combat world asks for
  the dash and reads the body's dash phase for the ember dash's burn and invulnerability; it never writes the body's
  velocity for the dash.

## What to build
1. **The loop.** `FeelLab::step` (or a small portable glue it owns, e.g. `Shell/Demo/st_play.{h,cpp}`, to keep
   `st_feel_lab.cpp` from growing) steps, in a fixed order, with combat on: the body → the strike → the combat world
   (her strikes' second pass on foes, foes, projectiles, the keeper, sparks, breakables) → Lokum → the breath → the
   feedback. Hit-stop composes as §15 ruling 12 says. With combat off nothing of this runs and the four records replay
   to their phase-1 digests.
2. **The data.** A chapter's probe gains a `"combat"` block: foes (kind, elder, position, home, patrol, the hour they
   carry, drops), the keeper's arena (x range, gates, which keeper), guardians, breakables, hazards, pogo bulbs, ground
   lamps, weight plates with their doors or bridges, moving gear platforms (path, period, phase), Lokum's start and his
   `lokum_hour`, and **regions** (a street and its memory dungeon in the same file: each with its x range, camera clamp,
   look and its entry/exit; entering a seam house places her at the dungeon's entry, leaving places her back at the
   house; the chapter's live state is kept because it is one file). Seams and the townsperson move from C++ tables into
   the data. The gate's hard-coded x < 160 m (three places) goes.
3. **Checkpoints and death** (§7, rulings 15): the lamp she lit last; +2 flames once a lamp per life; death places her
   at its foot without laying the world out; the monotonic kindle clock.
4. **The inputs** (keys of §2): the lab's input gains focus (F), wave (R), Lokum (Q), forge (U) with record letters
   appended; the controller maps them; Tab/U open the forge page at a lit lamp or at the townsperson (E); the
   townsperson's E no longer also parts a house nearby (one E, one meaning, nearest first).
5. **The world view** for the shell (presentation, no digest): foes and keepers as **parts** (each part: asset id,
   position, rotation, scale, flash, tint) computed portably from their state (wing angle at 10 Hz, claws open, the
   cloak open, the weapon arm along its active box), projectiles (asset id and transform), sparks, slash arcs (kind,
   angle, age 0..14 steps, the staff level's colour), shock rings, gates, Lokum (pose: walk, withdrawn, sliding, on a
   plate, the golden shell's flash), and the HUD (flames and max, energy, the keeper's health and poise, the spark count
   for 3 s after it changes) and the forge page's lines. Raise or remove the silent caps of `world_view` that drop things,
   cull by the camera, and give the shell's own glow ids a range the lab cannot reach.
6. **The shell.** `Shell/SunturnProbeCombat.cpp` (new; the PC holds an untracked prototype with this name: it is
   replaced) draws the parts as static meshes by asset id through the dynamics list (the pattern every moving thing
   already uses), the slash arc and the rings as meshes (`pk_slash_arc`, `pk_shock_ring`), sparks as glow quads (they
   are light), the HUD with the HUD's vector and text commands (bars are rectangles), the forge panel with the menus'
   pattern (Turkish first, English under it). A part whose asset is missing is drawn as a grey box named in the log as a
   stand-in — **never a glowing sphere**. Saving: the gear's section of `Saved/SunturnProgress.json` with the progress
   writer's pattern (and a temp file then a rename), never in a replay.
7. **A combat test chapter** (`Content/Sunturn/Data/probe_combat_lab.json`): a flat 120 m strip with two storeys, every
   foe kind and an elder, a beetle behind a plate door, a pogo chain over a pit, ground lamps, Lokum, a forge lamp and
   05:17 Gölge Bekçisi's arena; and **records** on it: the foes (a competent scripted player), the keeper (a competent
   player wins in 60–120 s at staff level 1), Lokum's acts (springboard, shell, plate, shield), the forge (buy and wear),
   a death and a respawn. Their digests pinned.
8. **Tests and checks:** every suite green in all configurations, the mock compile and its self-test, lint_core, the
   gate. The PC brief `docs/handoff/briefs/rework_pc_round1.md` (silent path, capture-proof rule, the owner's seven
   stills as far as the test chapter can show them, the replays, `Paketle.bat oyna`, a smoke test).

## Not in this pass
The five real chapters and their dungeons (the content pass), the generated foe and keeper meshes (the assets pass:
until then the parts are stand-ins), the slash and ring meshes (the assets pass makes them in Blender through the
pipeline).
