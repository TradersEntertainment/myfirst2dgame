# The play line from generated pieces, stage 2 — the pieces stand in the game

From the creative director, 2026-11-29. One engineer (portable C++, the Unreal shell, the editor's Python, the
asset pipeline). Working copy: the one the director names. A reviewer reads the Unreal side after you.

## Why
The owner watched the game on his PC and ordered (`docs/design/DIRECTOR_NOTES.md` §54): **every object on the
screen is made from generated pieces**: "today the lamps are lines, the posts too; everything, the ground we step
on included". Stage 1 (`docs/handoff/reports/playkit__fit_study.md`; open
`previews/feel_lab/kit/frame_60_ground_vs_engine.jpg` and `frame_72_ground.jpg` before anything else) cut and
joined the generated pieces we own so that they stand on the rule's points: 32 meshes and a manifest under
`pipeline/playkit/out/`. Nothing of it is in the game. Two blind juries and the owner say the same thing in
different words: what looks like a box or a wallpaper is what code built; what they praise is generated.
This stage puts the pieces into the game, under real light.

## The rule that does not move
The lab's rules, its collision, every strike point and the four records' digests stay byte for byte. This stage
is presentation: what is drawn where the rule already has its things.

## What to build
1. **The kit as assets of the project.** The meshes reach the engine by the road the backdrop cards already take
   (`pipeline/cozykit/cards.py` writes a GLB and a sidecar under `Sunturn/SourceAssets/meshes/bkd/`;
   `Sunturn/Content/Python/sunturn_setup/` imports them; `tools/` and the pack step carry them into the owner's
   zip): a set of their own (`Sunturn/SourceAssets/meshes/kit/`), a sidecar profile of their own, and **lit
   materials** (base colour, normal, roughness and metal from the piece's own textures; the cards stay emissive).
   Each file under 8 MB. **The import must run with no editor window** (added by the director after PC round O,
   `docs/handoff/pc_runs/2026-11-29/feel_lab_roundO/REPORT.md` section 7): the helper could not import stage 2a's
   new cards while the owner was at his PC, because `sunturn_setup.run()` schedules its work on the editor's tick
   and the command-line commandlet (`UnrealEditor-Cmd.exe <project> -run=pythonscript -script="..."`) never
   ticks: only the header line was written and nothing was imported. Give `sunturn_setup` a second entry point
   that does the same import synchronously, start to end, in one call, for that commandlet; keep the ticked one
   as it is; the PC brief's import step uses the synchronous one on the silent path and says what its log must
   end with. The mirrored and turned ground tiles are **baked as assets of their own** in the pipeline:
   no negative scale reaches the engine. While you are in `pipeline/playkit/`: run `build.sh` end to end once (it
   never ran as one) and repair it; darken the bell from verdigris to an old dark bronze by code; cut the burner's
   leftover fragment out of `pk_lantern_a`.
2. **The lab's data.** Every iron thing of the strip and the ground between the manifest's limits names its asset
   and the origin it is drawn at (a moving part's origin is its pivot), from `pipeline/playkit/out/manifest.json`,
   in the way the backdrop cards are named in the lab's data. The primitive stays: it is the rule's truth and the
   fallback (a missing mesh draws the pale shape, never nothing). The seeded choice of variants is the manifest's.
   The 8.9 m sign gallows (a post at x 76.5 with a long arm: a leftover of pass M) is no longer drawn; the three
   sign posts and the bell posts of the manifest are. The lab's polish glints at the strike points stay until the
   meshes carry worn metal themselves. Budgets: say what you need (`lab_max_world_parts` is 96) and mind
   `docs/BUGS.md` B-030 (the probe's state and the 64 KB limit; the lint rule `uht-offset` guards it).
3. **Struck things move.** A lantern, a bell and a board already swing about their pivots: they now swing as
   meshes. A struck post's column rings a few millimetres at its top and a struck bollard jolts, for the length
   of their answer (pass N could not: they were statics).
4. **The shell, thin and conservative** (`Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp`; Unreal cannot run
   here, so every line follows a pattern the file already uses, and `bash native/mock_compile.sh` must pass):
   a static or a moving part that names an asset is drawn with that static mesh at unit scale at the lab's
   transform, else as today. The lamps' point lights light the meshes; say what you decide about shadows and why
   (the lab's lights have shadows off today; her feet on real stone are the reason to ask). **A glow gains an
   angle** (one number): PC round O showed that a spark is two discs and a ring of sparks a ring of dots; with an
   angle the lab emits one long thin quad along the spark's velocity. Keep the square default.
5. **The drafts show what the engine will show.** `native/demo/draw_street.py --dressed` and
   `native/demo/draw_breath.py` place stage 1's renders of the pieces (`previews/feel_lab/kit/pieces/`), moving
   parts turned about their pivots, instead of outlines; a missing render falls back to the outline.
6. **Tests and data.** The lab's suite gains: every named asset exists in the kit's set with its sidecar; no rule
   point moved (the table of stage 1 against the lab's own points); the fallback path. `probe_feel.json`
   regenerated. Five configurations green, the mock compile green, the four digests unchanged, then the whole gate
   (`GATE_JOBS=2 GATE_TMP=<an empty folder of your own under /tmp> bash tools/ci/gate.sh` in the mode that fits an
   uncommitted tree; the director runs `--head` on the commit).
7. **The PC brief** `docs/handoff/briefs/feel_lab_pc_roundKit.md`, modelled on
   `docs/handoff/briefs/feel_lab_pc_roundO.md` (its silent-path rules and its rule that a capture is proved to be
   the game's own frame before the first key, word for word): the import and what its log must say for the kit;
   **the axes proved with one still** (a lamp post stands up, its arm toward +X, its foot on the lane); stills at
   camera x 54, 60, 72 and 79 beside stage 1's drafts; the four replays and their digests; the frame rate as the
   median of three starts beside round O's 118.1; a missing mesh proved to fall back (one asset renamed for one
   start, then put back); the questions the engine must answer: does a lit lamp show its flame through the
   lantern's frame and no white box; do the lamps light the iron and the stones; does the ground read as stone or
   as tiles with seams; are the strike points findable in the dark stretch at x 58 to 61; do sparks draw as
   streaks; the owner's zip with the kit inside, proved from the container listing.
8. **Reports.** `docs/handoff/reports/playkit__engine_PROGRESS.md` kept current after every step;
   `docs/handoff/reports/playkit__engine_final.md` at the end: what stands where, what the shell does now in ten
   lines, every Unreal call you added with the place in the file whose pattern it follows, what is unverified
   until the PC round, what is weak. Three Turkish lines for the owner first.

## Not in this stage
Her figure (another study is on it). New generation (the owner has said none for now). The street behind the lane
and its cards. The east end's ground beyond the manifest's limits (it stays as stage 2a left it; say where the
join is and how it looks in a draft).

## Rules
Portable code rules of `docs/TECH_SPEC.md` for everything under `Core/` and `Shell/Demo/`. Assets only through the
pipeline; look at every picture you produce. Never run a state-changing git command. At most 2 build jobs; every
Blender command under `nice -n 10` with at most 2 threads, one at a time.
