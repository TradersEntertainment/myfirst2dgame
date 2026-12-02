# PC: the rework's generation round A (Tripo) — chapter I's street and workshop pieces and the props of every chapter

From the pipeline engineer (generation round preparation) for the creative director, 2026-12-02. For the session on
the owner's PC (Windows 11, UE 5.8.4, the render venv `C:\Sunturn\.render-venv`, Node). One round: generate 21 pieces
one at a time, fit each with cozykit, import only the round's sets, let chapter I place them, build, look. Report to
`Sunturn/SourceAssets/meshes/tripo_rework/REPORT.md` (the round's own report, as the plan asks) and
`docs/handoff/pc_runs/<date>/gen_roundA/REPORT.md` (the import, build, records and stills, every picture beside it);
**three plain Turkish lines for the owner first** in both. Commit locally; **push only on the owner's word.**

The plan: `docs/design/env/rework_generation_plan.md` (section 2: round A piece by piece; 11: the checks before a
round; 12: after each round; 15: prompts, settings, Gate 0) and its data `docs/design/env/rework_generation_plan.json`
(**the only source of prompts, negatives and settings**: `assets[]` of round A, `settings_common`, `gate0`). The
fitting (Linux side, done): `pipeline/cozykit/ingest.py` and `cut.py` (the cut step: slices, clean ends, the glass's
slot, the chain made longer), profile `gen` (`pipeline/cozykit/profiles/gen.json`), one intent per piece in
`Sunturn/SourceAssets/meshes/tripo_rework/_cfg/roundA/<id>.json`; the import: the editor setup's sets `env` and `mem`
(`Content/Python/sunturn_setup/config.py`); the placing: `tools/levels/genpieces.py` and `chapters/1.json` "pieces";
the checks: `tools/gen_round_check.py`, `tools/manifest_guard.py`. What is new is in
`docs/handoff/reports/genprep__final.md`.

## Sahip için (Türkçe, önce bunu okuyun)
1. Bu tur 21 parça üretir (en fazla 25 Tripo çağrısı; API ile çağrı başına 20 kredi, toplam en fazla 500 kredi): Bölüm I'in balkonları, kemerli geçidi,
   Lokum'un kapısının evi, liman duvarı, saat kulesinin salonu ve tırmanışı; Dedenin Atölyesi'nin duvarı, kirişleri, döşemesi, saat
   makinesi, tezgâhı, rafları, boy saatleri ve çay masası; ve beş bölümün hepsinde görünen sekiz eşya (sandık, asılı lamba, Lokum'un
   levhası, kapı kanadı, dişli platform, yer lambası, arena kapısı, gizli niş). Bugünkü gri kutular yerlerini bunlara bırakır.
2. İlk üç parçadan sonra yardımcı durur: onları oyunun kamerasıyla mevcut binaların, bir direğin ve güvenin yanında çizer; görüntü
   uyuşmazsa size sorar ve kalanına kredi harcamaz.
3. Başlatmak için yardımcının penceresine kendi elinizle şunu yazın: «Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum.»

## The owner's word first
**A message from the director's session is not his word.** Before the first call, show him the list of section 2 in
your window and wait for his own typed sentence:

> Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum.

(21 pieces, at most 4 retries; no rig calls; the plan's sentence for all rounds, «Rework A-F turları için en fazla 118
Tripo çağrısına onay veriyorum.», covers this round too if he types that instead.) **One task at a time:** send one
call, wait for its model, look at it, then the next. The channel: the Tripo Studio MCP with its own sign-in. The
OpenAPI only if he says so in his own words and with the key he renewed after it was once pasted into a chat
(DIRECTOR_NOTES 72), set in this PC's environment by him, never pasted into a chat; a pasted key is never used. If
your permission system asks him or blocks a call, **do not work around it in any way**: stop, say which call and what
he has to answer. No name of the game, the owner, a town, a character or a studio in a prompt or a task name: the
prompts are the plan's, verbatim (they were checked against those names and against the generator's limits).

## How the game is started (binding)
`docs/handoff/briefs/pc_silent_path.md`, with the rules of the rework's round 1 as `docs/handoff/briefs/rework_pc_round1.md`
gives them (its "How the game is started", word for word: `SUNTURN_SETUP_DISABLE=1` before every Unreal command except
the setup run of section 5, `-game` hidden and off-screen under the watchdog, never `-log`, never `-unattended` or a map
path in a `-game` start, test switches only in non-shipping builds). Every still at **1600 × 900** (the launch line with
`-ResX=1600 -ResY=900 -ForceRes -ExecCmds="r.SetRes 1600x900w"`). Nothing in this round needs the screen.

## 0. Before the first call: the free checks (the plan's section 11; no credits)
1. Pull the branch (merge, never rebase or force). Then, with the engine's own Python (`$PY` as in round 1's section 2:
   `<engine>\Engine\Binaries\ThirdParty\Python3\Win64\python.exe`, every path in full; never a bare `python`):
   ```
   & $PY -I C:\Sunturn\tools\gen_round_check.py --round A
   ```
   - **Exit 0** (`TAMAM ...`): none of the round's 28 ids (21 pieces and 7 slices the cut step makes) is anywhere else.
     **Exit 2** (`DUR ...`): an id of the round is already a `.glb` in another meshes folder (`kit_scenery`, `kit_organic`,
     `kit_world`, ...) or `gen_manifest.json` already places it outside its own folder: the setup would keep that one and
     the generated piece would never show. **Stop before the first call** and report its `COLLISION` lines.
   - **Check 1 (is round Z needed?):** its second table lists every scenery id the five chapters place (the walkway
     `pk_<cc>_terrace_4m`, the bridge arches, the cliff ends, the low stairs, parapets, planters, trees, the pavilion, the
     waterfall, the torii...): the meshes folder it lies in, its cozykit sidecar's generator, whether that says `standin`,
     and its manifest folder. Read also, for these ids and for `pk_dio_bell`, `pk_light_bridge`, the rooms
     `pk_dio_<cc>_in` and `pk_lokum_tortoise`: their import records (the scripts that made and imported them,
     `.render-scratch\generate_all_chapters.py` and `import_scenery_plus.py`, and any `manifest.json` or `REPORT.md`
     beside them) and `docs/legal/GENERATIONS.md` (no Tripo call names them there today). Write in the report, per
     group, **generated (which call) or built by code (which script)**. Built by code means a stand-in (DIRECTOR_NOTES
     54), the ground first: the plan's round Z (about 35 - 40 calls) is then proposed by the director with its own
     sentence. Do not start round Z.
2. The wallet (check 3): which channel pays this round (the Studio MCP shows no cost; the API key reads its balance).
   Write the reading before the first call and after the last.
3. The tools (the render farm's set-up, `docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`): `C:\Sunturn\.render-venv`
   (Python 3.13, bpy 5.3.0, numpy, pillow), Node 18+ on PATH, the decoder packages in
   `C:\Sunturn\.render-scratch\tripo-tools`. In the PowerShell window of every cozykit command below:
   ```
   $PYR = 'C:\Sunturn\.render-venv\Scripts\python.exe'
   $env:SUNTURN_TRIPO_TOOLS = 'C:\Sunturn\.render-scratch\tripo-tools'
   $env:COZYKIT_CACHE = 'C:\Sunturn\.render-scratch\cozykit'
   Set-Location C:\Sunturn\pipeline
   ```
   (Unset, the two folders would fall to `C:\tmp\...` at the drive's root.) Prove the venv once: `& $PYR -m cozykit.ingest`
   prints its usage.

## 1. The raw folder and the ledger
Every download goes to `Sunturn\SourceAssets\meshes\tripo_rework\_raw\<id>\` (**git-ignored**: never pushed) as
`.<id>_tripo_raw.glb` (a leading dot: the editor setup never imports it), beside the call's own `task.json` (task id,
model version, created and completed times, the full prompt and negative, every setting, credits) and its preview
(WebP or JPEG). After **every** call, before the next:
- a row in `Sunturn\SourceAssets\meshes\tripo_rework\manifest.json` (in git): id, task id, channel, model version,
  created (UTC), prompt, negative, settings, seconds, credits, the raw file's size and SHA-1, retried (and why);
- a row in `docs/legal/GENERATIONS.md`: a new section `## 10. Tripo, <date>: the rework's round A
  (Sunturn/SourceAssets/meshes/tripo_rework/)` (the next number if another round, the keepers', took 10 first), in
  the form of its sections 7 - 9 (a short paragraph: whose order, the owner's sentence and when he typed it, the
  channel, credits; then the table `# | asset | step / tool | task_id | model version | created (UTC) | file | on
  disk | in git`, the file being `_raw/<id>/.<id>_tripo_raw.glb`, on disk yes, in git no). The fitted pieces are
  made from them by our code (not generations): say so under the table, as section 8 does.

## 2. Generate, one at a time, in the plan's order
`rounds[A].order` of the JSON (the plan's section 2):

| # | id | what |
|---:|---|---|
| 1 | `pk_ege_balcony` | the wooden balcony of every street storey |
| 2 | `pk_mem_clockwork_wall` | the back wall of the five memory dungeons |
| 3 | `pk_prop_crate` | the breakable crate |
| — | **the pilot gate (section 3)** | |
| 4 - 10 | `pk_prop_pogo_bulb`, `pk_prop_weight_plate`, `pk_prop_plate_door`, `pk_prop_gear_platform`, `pk_prop_ground_lamp`, `pk_prop_arena_gate`, `pk_prop_niche` | the props every chapter draws |
| 11 - 14 | `pk_ege_gateway`, `pk_ege_arcade`, `pk_ege_quay_wall`, `pk_ege_tower_bay` | chapter I's street |
| 15 - 21 | `pk_mem_beams`, `pk_mem_floor`, `pk_mem_clock_movement`, `pk_mem_ege_tea_table`, `pk_mem_ege_workbench`, `pk_mem_ege_clock_shelf`, `pk_mem_ege_longcase` | the workshop |

Each call: `text_to_model` with the asset's `prompt` and `negative_prompt` **verbatim**, `settings_common` (HD; model
v3.1-20260211 or the newest HD the server lists: record it; texture and PBR on; texture quality standard; delight on;
quad off) and the asset's `face_limit`. Look at the server's preview; **Gate 0** as the plan's section 15 says (one retry
at most per piece, four in the round: not one object; a base slab that cannot be cut off; a toy or a cartoon; lettering,
a cross, a crescent or a star; a front that came back as a whole building seen from a corner; an opening asked empty
that came back filled; a balcony with a railing along its long front edge). Only noted, never retried: hands on a
dial, a white pane, a size off by less than a third. Then fit it (section 4) before the next call, so a bad fit is
seen while the generator is still at hand.

## 3. The pilot gate (after the first three: stop here first)
Fit `pk_ege_balcony`, `pk_mem_clockwork_wall` and `pk_prop_crate` (section 4), then draw them **at the game camera** (the
lab's: 19 m, 2.59 m up, aimed 2.11 m up, 25 degrees; `pipeline/cozykit/lineup.py`) beside what the game already shows:
the hero building, a kit post and the moth:
```
$env:SUNTURN_RENDER_DEVICE = 'GPU'
$M = 'C:\Sunturn\Sunturn\SourceAssets\meshes'
& $PYR -m cozykit.lineup --out C:\Sunturn\docs\handoff\pc_runs\<date>\gen_roundA\pilot.jpg `
    "$M\tripo_diorama\pk_dio_ege_L.glb" "$M\kit\pk_post_full_a.glb" "$M\tripo_enemies\pk_enemy_moth.glb" `
    "$M\env\pk_ege_balcony.glb" "$M\mem\pk_mem_clockwork_wall.glb" "$M\props\pk_prop_crate.glb"
```
It writes `pilot.jpg`, `pilot_2.jpg`, ... (the camera panned along the row at 19 m, as it pans along the street) and the
same in a dusk light (`pilot_dusk.jpg`, ...); the grey figure at the left is about her height. A file whose lowest
point lies under its origin is stood on the floor: the hero building's half stands on its ground skirt, which in the
game reaches 3.2 m under the walkway (`tripo_diorama/REPORT.md`), so judge its finish and the size of its door and
windows beside her, not its height above the floor. **Look at every one.**
The hero buildings and the creatures were made with a painted (gouache) finish, the kit and these prompts naturalistic:
if the three new pieces' finish clashes with the hero building and the moth (a photograph beside a painting, a toy
beside a sculpture), **stop**: send no further call, put the pictures in the report with your reading, and ask the
owner (a matter of taste: in Turkish, with the pictures). If they sit together, say why in one line and go on.

## 4. Fit each piece (cozykit; the plan's section 12 item 2)
For each id, from `C:\Sunturn\pipeline` with the variables of section 0:
```
$I = '..\Sunturn\SourceAssets\meshes\tripo_rework\_cfg\roundA'
$R = '..\Sunturn\SourceAssets\meshes\tripo_rework\_raw'
& $PYR -m cozykit.ingest "$R\pk_ege_balcony\.pk_ege_balcony_tripo_raw.glb" --intent "$I\pk_ege_balcony.json" --preview
```
It decodes the download (meshopt) with Node, turns it by the intent's `yaw`, scales it from the plan's measure, cuts what
the intent asks (section 4.2), sets its origin, rebuilds its materials into the contract's slots with the generator's
own pictures (base colour, ORM, normal; 2048 px), writes `Sunturn\SourceAssets\meshes\<set>\<id>.glb` and its sidecar,
validates it (profile `gen`: every file under 8 MB), renders its preview (`previews\assets\<set>\<id>.jpg`, and
`.night.jpg` for a piece with a light) and, for a `pk_` piece, merges its entry into `Content\Sunturn\Data\assets.json`.
The piece and each of its slices have their line `validate <id> [gen]: OK`, then the catalogue's line `assets.json:
...`. Each also prints `warn  V04 id prefix 'pk' does not match the set folder 'env'` (or `mem`, `props`): expected,
the code-built props print it today; a file over 6 MB adds `warn  V17 ... (reason: ...)`. Report any other warning.
A piece whose download and intent are unchanged is skipped (`skip`).

### 4.1 The yaw (every piece)
The intents start at `"yaw": 0`. **Look at the first preview**: the studio camera looks at the piece's front (Blender -Y;
the game camera's side). If the piece shows its side or its back, edit `"yaw"` in its intent and ingest again (a few
seconds, no credit): its front facing screen right: `-90`; screen left: `90`; away: `180`. The intents also carry
`"expect"`: the size the game needs (scene space: across, up, depth) with a tolerance per axis; a fit that misses it is
**refused** (`FAIL <id>: size ... off on x ...: check the yaw`) and nothing is written. Report every `yaw` you set.

### 4.2 The cut step and what each piece needs
The cut boxes are fractions of the fitted piece's bounds as the front preview shows it: x from its left (0) to its right
(1), y from its front (0) to its back (1), z from its foot (0) to its top (1). They are first guesses written before
the pieces existed: **look at each slice's own preview** and move its box so the cut falls in a clean place, then
ingest again. Every slice is a piece of its own (`slice <id>: ...` lines), placed by chapter I.

| id | its intent asks | look for, and say in the report |
|---|---|---|
| `pk_ege_balcony` | slice `pk_ege_balcony_crop` (its middle 70 %: the 2.0 - 2.4 m ledges) | a railing along the long front edge (Gate 0); the crop ends between two brackets |
| `pk_mem_clockwork_wall` | `trim` (clean ends for tiling); slices `_strip` (a vertical strip: the end walls) and `_panel` (about 0.9 x 2 m: the partition over the plate door) | the trimmed ends straight; the strip and the panel cut through plain wall, not through a clock face |
| `pk_prop_crate` | replaces the code-built crate (`"replaces_standin": true`); expect 0.77 x 0.76 x 0.77 | the line `replaces the code-built stand-in (pipeline/cozykit/fxprops.py, glb ...)` |
| `pk_prop_pogo_bulb` | origin at its top (the ring she hangs it from); `slot_boxes`: the glass into `emit_bulb` (4 nits); `repeat`: a band of its chain copied until the glass is 1.2 m under the ring (`slot_at_m`); the light socket at the glass | the night preview: only the glass glows (move the slot box if the cage glows); the chain band covers whole links (`repeat: band ... copied N times`); the sidecar's `light_bulb` y about -1.2 |
| `pk_prop_weight_plate` | origin on the ground (the view lays its top 8 cm over the floor: the plan's "top middle" is not what the view does); expect 1.2 x 0.08 x 1.2 | its thickness in the `expect:` line (above about 0.12 m it stands proud of the floor) |
| `pk_prop_plate_door` | expect 0.31 x 2.99 x 1.24: **the view draws the leaf edge-on** (it is a door seen from the side, swung down into a bridge); **add 90 to the yaw that turns its face to the camera** | its hinge side at the foot; the `expect:` line passes only when it is edge-on |
| `pk_prop_gear_platform` | origin at its top middle (walked on its top; it turns about its upright axis); expect 2.38 x 0.32 x 2.38 | a flat gear, teeth all round, its top walkable |
| `pk_prop_ground_lamp` | the `light_port` socket 0.45 m up (the shell draws its flame there) | the cup's mouth near 0.45 m (the preview's light sits there): say how far off |
| `pk_prop_arena_gate` | one 1.2 m module facing the camera (the view repeats it); expect 1.2 x 4.5 x 0.25 | bars, no wall, no base slab |
| `pk_prop_niche` | a new id (the view draws a grey box today); expect 1.0 x 1.2 x 0.6 | |
| `pk_ege_gateway` | its opening must stay empty (the plate door's leaf stands in it) | the opening's height (the leaf is 2.99 m) |
| `pk_ege_arcade` | at true size over the alley (opening about 2.2 m), at 0.8 on the sea wall (about 1.6 m) | the openings' height |
| `pk_ege_quay_wall` | `trim` (it is tiled along 27 m) | both ends straight |
| `pk_ege_tower_bay` | slices `_band` (its top 12 %: the hall's vault) and `_pier` (a pilaster's upper half: the walls over the hall's gates) | the band is the vault band, the pier a pilaster from its capital down |
| `pk_mem_beams`, `pk_mem_floor` | `trim`; the floor's slice `_thin` (its upper half) | straight ends |
| `pk_mem_ege_clock_shelf` | `trim`; slice `_ledge` (one shelf with its clocks: the one-way ledges she climbs) | the ledge's board at its bottom, the clocks standing on it |
| the others | as generated (one uniform scale from the plan's measure) | the tea table's two glasses readable; the longcase's door open |

If a fitted file is over 8 MB, validate fails (`V17`): set `"texture_px": 1024` in its intent and ingest again (say so).
`FAIL <id>: <id> holds a code-built stand-in ...` means an intent lost its `"replaces_standin"`: report it, do not add it
to another id. Commit the fitted pieces locally as you go (sources, sidecars, previews, intents you changed, the
catalogue).

## 5. Import: only the round's sets, the manifest guarded (as round 1's section 2)
After all 21 are fitted (or the pilot gate stopped the round: then import the three, for the stills):
1. Close the editor; never open it in this round; never `run_blocking()` without its sets.
2. `Copy-Item Sunturn\Content\Sunturn\Data\gen_manifest.json .render-scratch\genA\gen_manifest_before.json` (from
   `C:\Sunturn`, the folder made first).
3. The setup, hidden, under the watchdog, never `-log` (the one Unreal command without `SUNTURN_SETUP_DISABLE=1`):
   ```
   Start-Process -WindowStyle Hidden -Wait -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking(sets=''props,env,mem'')" -unattended -nosplash -nosound'
   ```
   In `Saved\Logs\SunturnSetup.log` expect: `starting (force=False, engine 5.8.4, only the sets env, mem, props)`;
   `found N meshes and 0 sounds ... (only meshes/env, meshes/mem, meshes/props); 28 to import` (21 pieces, 7 slices;
   the barrel unchanged); for each code-built prop replaced, `cleared /Game/Sunturn/Gen/Props/<id> (...)` and
   `mesh <id> (meshes/props/<id>.glb): strategy ... (changed)`; one line per piece
   `props|env|mem <id>: 3 textures (...), materials opaque (parent ...)` (the bulb: `opaque_brass (...), emit_bulb
   (parent ..., emissive, EmissiveStrength 4.0)`) and one `props|env|mem textures <id>: <id>_<slot>_normal (compression
   ..., srgb False, flip_green ...; wanted TC_NORMALMAP, srgb False, flip_green True), <id>_<slot>_orm (...)`;
   `enhancement materials not touched (a run of named sets)`; `only the sets env, mem, props: 28 imported, 1 already in
   place`; the last line `SunturnSetup: blocking run done, 28 imported, 0 failed`. No line may name `Gen/Meshes`, a card,
   a townsperson or a hero building. Copy the textures lines: a normal map with `srgb True` is a bug to report.
4. **The guard** (as round 1):
   ```
   & $PY -I C:\Sunturn\tools\manifest_guard.py --before C:\Sunturn\.render-scratch\genA\gen_manifest_before.json --sets props,env,mem
   ```
   Exit 0 (`TAMAM ...`, `28 entries of the named sets changed`): copy its output. **Exit 2 (`DUR ...`): stop the round**,
   put the copy back (`Copy-Item ...\gen_manifest_before.json ...\Data\gen_manifest.json`), report its lines and the
   setup's log, do nothing further.

## 6. Chapter I places them (`tools/levels`, plain Python)
```
& $PY -I C:\Sunturn\tools\levels\build.py 1
& $PY -I C:\Sunturn\tools\levels\build.py 1 --pieces --bare --check
& $PY -I C:\Sunturn\tools\levels\build.py 2 --check      (and 3, 4, 5)
```
The builder places a piece where its stand-in stood once the piece's sidecar is on disk (`chapters/1.json` "pieces",
`tools/levels/genpieces.py`): the first command rewrites `Content\Sunturn\Data\probe_feel.json` (its statics only:
collision, foes, lamps and the record's world are unchanged); `--pieces` prints the table of places a piece now fills
(28 rows' worth: balconies, the arcades, the gateway, the quay walls, the gear teeth, the hall and the tower, the
workshop), `--bare` the places still drawn by stand-ins (8 kinds: the house fronts, the stair and the landing, the roof
run's houses, the tower's shaft and belfry, the workshop's door, the water); `--check` must say
`probe_feel.json is what chapters/1.json builds` (and the same for 2 - 5). Copy both tables into the report.
A piece you could not make leaves its places as stand-ins: say which.

## 7. The guards before any packaging, the build, the records
1. The three guards, each exit 0, with `$PY` and full paths (round 1's section 2.5): `use_hero_buildings.py --check`,
   `use_npcs.py --check`, `use_enemies.py --check`.
2. `Derle.bat`: 0 errors (nothing in the shell changed; report every warning).
3. Chapter I's record, silent, against its digest: `-SunturnProbeFile=probe_feel -SunturnDemoReplay=chapter1_replay.txt`;
   the log ends `digest <a> expected f0aec0be1b0e640f RESULT OK` (the pieces are presentation: the digest does not
   move; the Linux side replayed the record on chapter I with every round A piece placed and got the same digest).
   Copy the log's lines `asset <id> missing - showing a placeholder box` (there must be none for a round A id) and
   `combat: <asset> is not imported: ...` (none may name a `pk_prop_` of this round: the niche too is a piece now).

## 8. The stills of chapter I (1600 × 900, silent; round 1's steps and five more where the pieces stand)
One start, the replay's own pictures (round 1's section 5: held and captured like a mark's, copied to `<name>.png`):
`-SunturnProbeFile=probe_feel -SunturnDemoReplay=chapter1_replay.txt -SunturnReplayStills="812:genA_street_jump,1830:genA_gateway,3140:genA_roofs,4000:genA_workshop_entry,4600:genA_workshop_shelves,7412:genA_workshop_loft,10200:genA_sea_wall,12896:genA_tower_hall"`
(the list in double quotes; the log has one `-SunturnReplayStills: a still at step N as <name>.png` line per still:
eight). Where she is at each step was read on Linux from the record's own replay (its body trace); 812, 7412 and 12896
are round 1's. Copy each into the report folder; **look at each** and answer:

| still | where she is | the round's pieces in the frame (19 m, about 15 m wide) |
|---|---|---|
| `genA_street_jump` (812) | in the air at x 28.7, near the square | the square's balcony (23.8 - 26.8) on its house, its top on the ledge; the alley's arcade (30.2 - 36.8) standing on the street (does its arch sit near the alley's low ceiling, 2.2 m?); crates, pogo bulbs |
| `genA_gateway` (1830) | on the street at x 46.7, through Lokum's door | the gateway's house (44.9 - 48.1) and the leaf (`pk_prop_plate_door`) in or by its opening, the weight plate (43 - 44), the door's balcony (39.4 - 42.6): does the leaf fit the opening, edge-on as a door seen from the side? |
| `genA_roofs` (3140) | on the roofs at x 98, 5.2 m up | the quay walls (73 - 100) behind the inlet's water slab (a stand-in until the shell draws water) and between the roof houses; the awning's crop (100.6 - 102.8) |
| `genA_workshop_entry` (4000) | in the air at x 289.4, in the workshop | the tea table (280.4 - 283.4), the clock movement on the wall (286, 7 m), the partition over the plate door (289.25 - 289.95), the workbench (292 - 295) and the mirrored lathe bench (297 - 299.4), the floor, the clockwork wall's tiles |
| `genA_workshop_shelves` (4600) | on the second shelf at x 305.8, 3.6 m up | the wall of shelves (300 - 317) and its ledges (her ledge is a shelf piece), the great movement (6.8 m, 305 - 311.8) behind the turning gear, the long bench (306 - 320) |
| `genA_workshop_loft` (7412) | on the loft at x 337.2, 10.4 m up (the guardian's fight) | the loft's boards and shelves, the beams and the work lamps (the generated pogo bulbs, their light in the glass), the clock cases under the loft, the clocks on the wall (332, 337) |
| `genA_sea_wall` (10200) | on the street at x 143.4 | the sea wall's low arcade (137.5 - 145.5, two copies at 0.8: does its opening sit near the 1.62 m ceiling?), the gear's teeth along the floor (three, on edge, sunk) |
| `genA_tower_hall` (12896) | in the air at x 166.9 (keeper I's duel) | the hall's back wall of tower bays, the vault band, the wall over the east gate, the arena gates (`pk_prop_arena_gate`) |

For each: is every piece at a believable size beside her (she is about 15 % of the frame's height), does any float,
sink or cut through her plane (nothing but the props may stand in front of her plane), does a placeholder box remain,
does a tiled wall's repetition read, is any copy dark or see-through (a mirrored copy drawn inside out: the workshop's
wall, floor, benches and beams alternate mirrored copies; the east pier and the lathe are mirrored)? A still that misses
its moment: say what it shows. A piece wrong in place goes in the report with its still (the director moves it in
`chapters/1.json`); a piece wrong in itself, with its preview.

## 9. What to push (on the owner's word), and what never
Push: `Sunturn/SourceAssets/meshes/props|env|mem/<id>.glb` and `.asset.json` (the pieces and their slices),
`previews/assets/props|env|mem/`, the intents you changed in `tripo_rework/_cfg/roundA/`,
`Sunturn/SourceAssets/meshes/tripo_rework/manifest.json` and `REPORT.md`, `Content/Sunturn/Data/assets.json` (the
catalogue the ingest merged), `Content/Sunturn/Data/probe_feel.json` (chapter I with the pieces), `docs/legal/GENERATIONS.md`,
the report folder `docs/handoff/pc_runs/<date>/gen_roundA/` (the pilot pictures, the eight stills, the logs' lines).
**Never:** `tripo_rework/_raw/` (git-ignored: the downloads), anything under `Saved`, `Binaries`, `Intermediate`,
`DerivedDataCache`, `Content/Sunturn/Gen`, `gen_manifest.json`, `.render-venv`, `.render-scratch`. Session branch, no
force-push.

## Report
`tripo_rework/REPORT.md`: three Turkish lines for the owner first (what was made; how many calls and credits, in which
time window; which pieces are weak), then the table (id, task id, channel, seconds, triangles as fitted, retried and
why, yaw, your honest reading of the preview: what matches the prompt, what does not, anything fused, any lettering or
symbol), the pilot gate's pictures and verdict, the calls and credits against the 25 and the wallet before and after.
`pc_runs/<date>/gen_roundA/REPORT.md`: three Turkish lines first, check 1's table and your verdict on round Z, the
setup's lines, the guard's output, the builder's two tables, the three guards, the build card, the record, the eight
stills with your answers, every deviation, the commit ids. Leave nothing running.
