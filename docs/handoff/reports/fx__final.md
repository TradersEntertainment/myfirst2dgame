# The rework's assets pass (combat effects, props, the editor setup's routes, the parts splitter): final report

Brief: the director's brief of 2026-12-01 evening (finish and prove the pass of `docs/handoff/reports/fx__PROGRESS.md`;
design `docs/design/REWORK_2026_12.md` §5, §12, §13, §16). Working copy `/home/user/wt/fx` (branch `wt/fx`); "before
this pass" below means `be5b99d` (the branch without any of the fx work). No state-changing git command was run here
(the snapshot commits `e72bc97`, `7b571f7` on the branch are the director's backup loop).

**Sahip için (Türkçe):**
Savaşın 9 efekti (kesme yayı, şok halkası, güneş hilali, toz, kor, tüy, duman küresi, İngiliz anahtarı, testere çarkı) ve 8 eşya (arena kapısı, pogo ampulü, ağırlık plakası, kapı/köprü, çark platformu, sandık, fıçı, yer feneri) kodla yapıldı, her biri tek tek bakılıp ucuz neon görünenler yeniden yapıldı.
Kesme yayı artık kenarı akkor, gövdesi asa seviyesinin renginde (bakır → güneş beyazı) parlayan, kuyruğu ince izlere dağılan bir ışık şeridi; eşyalar ve mermi gibi katı şeyler Tripo parçaları gelene kadar "geçici" (stand-in) olarak işaretli.
Yaratıkları (güve, böcek, karga, 05:17 Bekçi) hareketli parçalara bölen araç hazır ve kodla yapılmış yaratıklarda kanıtlandı; senin PC'ndeki gerçek modeller Blender 5.0 ile aşağıdaki komutlarla bölünecek.

## 1. What is built (17 assets, every file under 0.35 MB)

Built by `python -m cozykit.fxprops all` (pipeline/, the venv's Python; numpy and Pillow only, no Blender in the build)
into `Sunturn/SourceAssets/meshes/<set>/`, previews in `previews/assets/<set>/`, the 17 entries merged into
`Content/Sunturn/Data/assets.json` (the catalogue is the base's plus these 17 entries, nothing else changed). Sizes in
metres (x, y, z of scene space); "fx" = the emissive profile (`profiles/fx.json`), "kit" = the kit's lit profile.

| asset | what it is | size | tris | file | slots (nits as authored) | stand-in |
|---|---|---|---:|---:|---|---|
| `pk_fx_slash_arc` | the slash: a curved band of light 2.2 m along its cutting edge (a circle of r 1.75 m about her grip, 72°), 0.35 m at its widest, tapering to sharp ends, the tail fraying into four thin streaks; bowed 6 cm toward the camera; u along the arc, v across from the cutting edge; tints for the five staff levels in the sidecar | 0.59 × 2.33 × 0.07 | 6 824 | 223 KB | emit_slash (8) | no |
| `pk_fx_shock_ring` | a ring of light on the floor, outer r 1.0 m, 0.12 m wide, a 6 cm crest at its leading edge, broken into 5 arcs (none at its ±x sides: the keeper's two floor waves seen from the side), low tongues trailing inward; scale y to raise the wave | 2.00 × 0.06 × 2.00 | 5 148 | 182 KB | emit_ring (5) | no |
| `pk_fx_sun_crescent` | her wave: a full crescent 1.2 m tall, 0.36 m across at its middle, convex toward +x (its travel), sharp tips | 0.62 × 1.20 × 0.09 | 2 880 | 102 KB | emit_wave (4) | no |
| `pk_fx_dust_puff` | a low bank of soft, uneven billows 0.93 m long, grit thrown out at its ends, flat underneath | 0.93 × 0.22 × 0.33 | 9 408 | 306 KB | opaque_dust | no |
| `pk_fx_ember` | the moth's ember: a broken coal 11 cm long, its char crust sunk along a web of cracks onto a glowing core | 0.11 × 0.08 × 0.09 | 7 296 | 326 KB | opaque_coal + emit_ember (6) | no |
| `pk_fx_feather` | the crow's soot feather, 0.45 m, ragged vane split along its barbs, tapering shaft | 0.45 × 0.09 × 0.03 | 10 812 | 341 KB | opaque_soot + opaque_quill | yes |
| `pk_fx_smoke_orb` | the keeper's shadow orb, 0.5 m: five billowing bands of turned smoke over a dim lit core (second slot) | 0.48 × 0.50 × 0.48 | 6 520 | 212 KB | opaque_smoke + emit_core (2) | no |
| `pk_fx_spanner` | the gear master's spanner, 0.5 m, double open-ended, worn steel | 0.48 × 0.10 × 0.02 | 980 | 51 KB | opaque_steel | yes |
| `pk_fx_saw_wheel` | a brass saw wheel 1.4 m across 36 hooked teeth, six spokes, iron hub; axle at the origin (z) | 1.39 × 1.39 × 0.10 | 3 196 | 175 KB | opaque_brass + opaque_iron | yes |
| `pk_prop_arena_gate` | one 1.2 m module of iron bars 4.5 m tall, 0.25 m deep: five 7 cm bars with spear points, three bolted cross straps, a sill | 1.20 × 4.50 × 0.25 | 2 468 | 142 KB | opaque_iron | yes |
| `pk_prop_pogo_bulb` | a glowing glass bulb in a six-ribbed brass cage on a 1 m chain; origin at the hang point | 0.22 × 1.43 × 0.19 | 4 976 | 216 KB | opaque_brass + emit_bulb (4) | yes |
| `pk_prop_weight_plate` | a brass plate engraved like a dial in an iron frame 1.2 m across with eight bolts | 1.20 × 0.08 × 1.20 | 3 280 | 178 KB | opaque_brass + opaque_iron | yes |
| `pk_prop_plate_door` | a riveted iron leaf 3 m long, 0.22 m thick, 1.2 m deep, three straps, a hinge along z at its foot (a door standing, a bridge turned) | 0.31 × 2.99 × 1.24 | 3 424 | 181 KB | opaque_iron + opaque_strap | yes |
| `pk_prop_gear_platform` | a brass gear 2.4 m across 16 teeth, 0.3 m thick, walked at y 0 (its top), turns about y | 2.38 × 0.32 × 2.38 | 5 664 | 292 KB | opaque_brass + opaque_iron | yes |
| `pk_prop_crate` | a 0.75 m crate of weathered planks, battens, braces, iron corner brackets | 0.77 × 0.76 × 0.77 | 2 284 | 198 KB | opaque_wood + opaque_iron | yes |
| `pk_prop_barrel` | a 0.86 m barrel of twenty staves, four iron hoops | 0.58 × 0.86 × 0.58 | 1 640 | 105 KB | opaque_wood + opaque_iron | yes |
| `pk_prop_ground_lamp` | a low lamp: iron foot and post, a brass burner cup whose port (`light_port` socket) is 0.45 m up, a cage of six ribs lit by the shell's flame | 0.34 × 0.79 × 0.34 | 1 812 | 88 KB | opaque_iron + opaque_brass | yes |

Every sidecar carries `standin` (true for every prop and the three solid projectiles, false for light, smoke and
dust, which are effects), notes saying what the shell does with it (scale, turn, fade, sockets, pivots), and for the
slash the `arc` block and the five `tints` (copper `#c8743a`, amber `#e3963f`, gold `#efbf4f`, pale gold `#f2db98`,
sun-white `#fff5e3`: ruling 19, the hour's hue is never touched).

## 2. What I saw in each preview and what I changed

All previews are rendered from the exported GLB re-imported into an empty Blender scene (Cycles, 2 threads,
`nice 10`, one Blender at a time), so each picture is also a round trip of what ships. The sheet of all of them:
`previews/assets/combatfx_props_sheet.jpg`; the slash at the five staff levels: `pk_fx_slash_arc.tints.jpg`.

- **slash arc** — inherited: a fat copper petal (a leaf: with 0.35 m of width bulging in the middle of a 72° arc of
  r 1.75 m the inner edge must bow the wrong way; a true crescent of that radius can be at most 0.33 m wide). Tried a
  flame-tongued inner edge: read as a serrated saw. Now: a curved band whose inner edge runs concentric with the
  cutting edge over 56–72 % of the arc, tapering slowly to the tail and quickly to the head, the tail fraying into
  four thin streaks; the light picture has a white-hot line inside the cutting edge, a hot zone, a body that glows all
  through but much dimmer (the mesh is opaque: it never falls to black, which would read as a solid blade), the tail
  fading, slow flicker and streaks. Front view added to the preview (the 35° view itself made it look like a leaf).
- **sun crescent** — inherited: a flat pale-cream banana (neon). Tried tongues (saw blade again) and speed lines
  behind the tips (comic): both removed. Now: a clean crescent, white-hot leading line, gold body dimmer toward the
  trailing edge and the tips, 4 nits instead of 5.5–6 (at those nits the AgX preview went white).
- **shock ring** — inherited: a thin wire hoop with bright beads. Now: five arcs with sharp ends (breaks only where
  the side view does not need the wave), a clean crest, low inner tongues, a body that stays lit; 5 nits.
- **ember** — inherited: an Easter egg with a jagged X. Then a lumpy coal with staircase cracks (whole triangles
  given to Voronoi plates). Now: a coal cut flat on a few sides, its crust sunk smoothly along the borders of 34
  plates below the core, so the light shows in a web of cracks with smooth edges.
- **dust puff** — inherited: cotton balls; my first try read as a rock. Now: soft, uneven, overlapping billows, taller
  in the middle, grit at the ends, dusty grey-brown.
- **smoke orb** — inherited: a twisted striped ball with a wood-grain texture (strokes along the bands). Now: the bands
  billow in uneven swellings and wander in width (the slits open and close), the texture is soft cloudy smoke, the
  core a dull ember at 2 nits.
- **feather** — rectangular notches became narrow splits running in along the barbs, with an uneven fringe.
- **plate door** — too dark to read: the iron and the straps lightened. **brass** (gear platform, weight plate, saw
  wheel, pogo cage, lamp cup): a deeper, less pink brass.
- **spanner, saw wheel, arena gate, barrel, crate, ground lamp, pogo bulb, gear platform, weight plate** — looked at,
  read as what they are; unchanged apart from the brass.

## 3. The editor setup (both sets cooked, like the kit's pieces)

`Content/Python/sunturn_setup/config.py`: `combatfx` → `/Game/Sunturn/Gen/CombatFx`, `props` → `/Game/Sunturn/Gen/Props`
(and the splitter's `foes` → `/Game/Sunturn/Gen/Foes`), one sub-folder per asset, through `SET_ROOTS`; all under
`Gen`, which `DefaultGame.ini` always cooks (only `Gen/Meshes` and `Gen/Exp` are never cooked). `importer.py` calls
`cards.after_rework_import`, one log line per asset with its textures and each slot's material and parent, an emit
slot with the `EmissiveStrength` it arrived with (the shell's `ApplySlotEmission` sets `EmissiveFactor` and
`EmissiveStrength` per slot). New this pass: for `foes` it also runs the kit's data-texture step (the splitter names a
generator's normal map `NormalGL_*` and its ORM `ORM_*`, so their sRGB is cleared at import and compression and flip
are logged against the wanted values). `manifest.py` accepts every set root. `pipeline/tests/test_setup.py`: the
`ReworkSetTests` (roots, cooked, routes with the slots and nits read from the files, the blocking run, a cut part with
a normal map into `Gen/Foes`, the manifest check): 89 of 89 green.

## 4. The parts splitter (`pipeline/cozykit/parts.py`)

- `fit` (a picture and the triangles each part would take, nothing written) and `split` (the parts, their sidecars,
  the picture, the catalogue entries); `synthetic` (a creature of each kind built by code, for the proof).
- The fitted file is turned into the spec's frame (`--front`/`--up`: where its head and back point in the file;
  head → +x, back → +y, its left side away from the camera), scaled to its size in the game (the spec's `size`: moth
  0.8 m span, crow 1.2 m span, beetle 1.1 m long, keeper I 3.63 m tall = 2.8 × her 1.295 m; `--size keep` keeps the
  file's) and grounded under the middle of its bounds; normals turn with it; node transforms applied, a skinned mesh
  taken in its bind pose.
- Every triangle goes by its centroid to the first region that holds it (slabs, boxes, half-spaces in fractions of
  the bounds, written with params); the body takes the rest. Nothing is re-triangulated; UVs, normals and picture
  bytes are kept; materials are renamed into the slot vocabulary (`tripo_material_0` → `opaque`, an emissive one →
  `emit_glow`), made OPAQUE and single-sided, the source's names kept in the sidecar; pictures named by role.
- Each part `pk_foe_<kind>_<part>` / `pk_keeper1_<part>` has its pivot at the origin; its sidecar `part` block gives the
  pivot in the creature, the hinge axis (a positive angle is right-handed in glTF/Blender: counter-clockwise seen from
  the axis' tip), what a positive angle does, the params, the frame (turn, scale, offset), the source's name and sha1.
- Specs `profiles/parts/{moth,beetle,crow,keeper1}.json` hold §16's parts and pivots: moth `body, wing_l, wing_r`;
  beetle `body, claw_l, claw_r, legs_l, legs_r`; crow `body, wing_l, wing_r, head`; keeper1 `body, head, arm_r` (with
  the halberd: a weapon slab and a halberd box), `arm_l` (with the bell: a bell box), `cloak`; keeper I's planes are
  measured from its own middle (`middle_x`, `middle_z`: the halberd and the bell make its bounds lopsided).
- New profile `profiles/foes.json` (lit like cinematic, 2048 px, up to 4 slots, 70 000 triangles a part, 8 MB cap).
- The picture (`previews/assets/foes/<id prefix>_parts.jpg`, or `--picture P`) is drawn by `cozykit/raster.py` (numpy;
  a 5 × 7 font of its own) and written through Pillow, else through bpy (Blender's own Python has no Pillow), else as
  PNG: four panels (from the camera, from above, from its head, pulled apart), each part in its colour, every plane
  dashed with its param, pivots and axes.
- `pipeline/cozykit/tools/blender_run.py` runs any `cozykit.<module>` main inside Blender.
- Proof, `pipeline/tests/test_parts.py` (16 green): the four code-built creatures, saved facing the camera with a
  Tripo-like double-sided material, are turned back, sized and cut with params fitted on them, and **every triangle
  lands in the part it was built as** (all four kinds, every part a valid asset); turn, size and ground; pivots and the
  record; vocabulary, single-sided, picture bytes unchanged, UVs kept and normals turned; byte-stable; nested node
  transforms and a skin; the picture through Pillow, through bpy, as PNG; the launcher in a subprocess; refusals (an
  empty region is named and the fit exits 1; bad direction, size, param, expression; a compressed file).

## 5. On the owner's PC: splitting the four real creatures with Blender 5.0

The creatures: `pk_enemy_moth` → kind `moth`, `pk_enemy_crab` → `beetle`, `pk_enemy_crow` → `crow`, `pk_boss_warden` →
`keeper1`; their fitted GLBs in `C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_enemies\` (confirm the file names with
`dir` there; a raw Tripo download is meshopt-compressed and is refused: use the fitted, Blender-exported file).
PowerShell, from `C:\Sunturn` (Blender in the background: no window, nothing to see):

```
$BL = 'C:\Program Files\Blender Foundation\Blender 5.0\blender.exe'
$RUN = @('-b', '--factory-startup', '--python-exit-code', '1', '--python', 'pipeline\cozykit\tools\blender_run.py', '--')
$SRC = 'Sunturn\SourceAssets\meshes\tripo_enemies'
New-Item -ItemType Directory -Force .render-scratch\parts | Out-Null

# 1. how does the file face? (no frame given: the picture shows the file as it is)
& $BL @RUN cozykit.parts fit "$SRC\pk_enemy_moth.glb" moth --picture .render-scratch\parts\moth_0.jpg
# 2. turned (example: a model fitted to face the camera, as the townspeople were): head -z, back +y in the file
& $BL @RUN cozykit.parts fit "$SRC\pk_enemy_moth.glb" moth --front -z --up +y --picture .render-scratch\parts\moth_1.jpg
# 3. move the planes until every triangle has its part's colour (repeat, a few seconds a run)
& $BL @RUN cozykit.parts fit "$SRC\pk_enemy_moth.glb" moth --front -z --up +y --param wing_root=0.11 --picture .render-scratch\parts\moth_2.jpg
# 4. write the found front / up and params into pipeline\cozykit\profiles\parts\moth.json ("input", "params"), then
& $BL @RUN cozykit.parts split "$SRC\pk_enemy_moth.glb" moth
#    (the same four steps: pk_enemy_crab.glb beetle, pk_enemy_crow.glb crow, pk_boss_warden.glb keeper1)
```

How the regions are fitted (each run prints the triangles per part; a part with none makes the fit exit 1):
1. **Frame.** In picture 0, find where the head points (the panels are labelled with their axes: "FROM ABOVE" has +x
   right and +z, away from the camera, up) and where its back points; give them as `--front` / `--up` (directions
   `+x -x +y -y +z -z`). In picture 1 the head must point right (+x) in "FROM THE CAMERA" and "FROM ABOVE", the left
   wing or claw (`_l`) at the top of "FROM ABOVE".
2. **Planes.** Each dashed line is a region's plane, labelled with its param (fractions of the bounds, 0 at the min, 1
   at the max). Move it until no body triangle wears a wing's (claw's, leg's, arm's) colour and no wing triangle the
   body's: moth `wing_root`; crow `wing_root`, `head_x`, `head_half`, `neck_y`; beetle `claw_root_x`, `claw_inner`,
   `leg_side`, `leg_top`; keeper I first `middle_x`, `middle_z` (its own middle: the halberd and bell make the bounds
   lopsided), then `arm_split`, `weapon_split` (a halberd held beside the cloak) or the `halberd_*` box (held in
   front of it), the `bell_*` box (a bell below the cloak line), `neck_y`, `head_half`, `cloak_top`.
3. **Pivots.** The dots are the hinges: put them on the joints (wing roots `wing_pivot_x/_y`, claws `claw_pivot_*`,
   legs `leg_pivot_x`, shoulders `shoulder_y/_z`, neck, hips) — they are where the game turns each part.
4. **Size.** The spec's size applies unless `--size keep`; for keeper I, if the halberd stands above the head, give
   `--size y=<3.63 × the bounds' height / the figure's height>` so the figure, not the blade, is 3.63 m.
5. **Split and look.** `split` writes `Sunturn\SourceAssets\meshes\foes\pk_foe_<kind>_<part>.glb` + `.asset.json`,
   `previews\assets\foes\<prefix>_parts.jpg` and the catalogue entries; exit 0 only if every part is a valid asset
   (each under 8 MB and 70 000 triangles; over that, decimate the fitted model first). Look at the picture.
6. **Keep and import.** Commit the parts, their sidecars, the picture, the spec and `assets.json` (commit the GLBs too:
   the Linux catalogue merge keeps entries only for sidecars on disk); push on the owner's word. The editor setup,
   run once by the silent path as in rounds Kit and Body (the one Unreal command without `SUNTURN_SETUP_DISABLE=1`),
   imports the effects into `/Game/Sunturn/Gen/CombatFx/<id>/`, the props into `/Game/Sunturn/Gen/Props/<id>/` and
   the parts into `/Game/Sunturn/Gen/Foes/<id>/`:

   ```
   Start-Process -WindowStyle Hidden -Wait -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList '"C:\Sunturn\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound'
   ```

   Its log (`Saved\Logs\SunturnSetup.log`) shows one line per asset: `combatfx pk_fx_slash_arc: 1 textures (...),
   materials emit_slash (parent ..., emissive, EmissiveStrength 8.0)`, `props pk_prop_crate: 2 textures (...)`,
   `foes pk_foe_moth_body: N textures (...), materials opaque (parent ...)` and `foes textures pk_foe_moth_body:
   NormalGL_moth_k (compression ..., srgb False ...)`; `gen_manifest.json` lists each under its root.

The same works with the farm's venv (`C:\Sunturn\.render-venv\Scripts\python.exe -m cozykit.parts ...` from
`pipeline\`), which has Pillow.

## 6. Checks

- **Twice the same bytes:** two builds into empty roots, each merging into the base's catalogue: the 35 files (17 GLB,
  17 sidecars, `assets.json`) identical; the repository's GLBs and sidecars equal a fresh build; the base's catalogue
  plus the merge equals the repository's `assets.json`. The splitter's parts, sidecars and picture: identical twice
  (`test_parts` `test_byte_stable`). `test_fxprops` repeats the double build.
- **Sizes:** largest GLB 341 KB (feather); previews 18–37 KB, the sheet 179 KB. `python -m cozykit.validate` on both
  sets: 17 files, 0 failed (the only warning is V04 "id prefix pk does not match the set folder", as for every kit
  piece).
- **Looked at:** every preview, the tints picture and the sheet, after each change; the four synthetic creatures' fit
  and parts pictures.
- **Tests** (run now; "before" = the same test files run in a `git archive` of `be5b99d` extracted to the scratchpad):

| test file | before this pass | now |
|---|---|---|
| `test_cozykit.py` | 23 run, 4 red | 23 run, the same 4 red |
| `test_cozykit_kf1.py` | 8 green | 8 green |
| `test_cozykit_staff.py` | 7 green | 7 green |
| `test_setup.py` | 83 green | 89 green |
| `test_fxprops.py` | (did not exist) | 7 green |
| `test_parts.py` | (did not exist) | 16 green |

The four that were red before and stay red: `ProfileTests.test_shipped_profiles` (expects only `cinematic` and
`storybook`; `backdrop` and `kit` were already there, `fx` and `foes` add to the list), `ValidatorTests.test_clean_probe_both_profiles`
and `ValidatorTests.test_selftest_catches_everything` (the self-test's probe is a `prop_small`, which only those two
profiles budget: `KeyError: 'prop_small'`), `SidecarCatalogTests.test_fragment_matches_sidecars` (the cozykit
fragment does not list the newer sets' sidecars). Fixing them belongs with the profiles' owners: give the self-test a
probe per profile (or restrict it to the two it was written for) and regenerate the fragment.

## 7. What is weak

- **The light effects are opaque meshes** (the contract's V09: emit slots OPAQUE). Their dim parts are kept lit so
  they never read black, but against a bright backdrop a slash or a wave still shows a solid silhouette. The best look
  needs an additive or translucent material chosen by the shell for `emit_slash`, `emit_wave`, `emit_ring` (the
  pictures are already shaped for it: black would be nothing); log it in `docs/quality/GAP_PLAN.md`.
- **The slash** is a compromise between the brief's numbers and a crescent: at r 1.75 m (her reach) 0.35 m of width
  cannot make a crescent, so it is a tapered band; up close its head still has a slight hook. If the shell may use a
  smaller radius (r 1.15 m gives a true crescent of the same length and width), it reads more like a classic slash.
- **The sun crescent** reads a little as a solid gold crescent; its streaks are faint.
- **Nits are guesses** from Cycles + AgX previews; the engine's auto exposure and bloom decide; tune on the PC.
- **Nothing Unreal-side ran:** the routes, log lines and the foes' data maps are proved on the fake engine only; no
  asset of these sets has been imported on the PC yet (Interchange bringing `KHR_materials_emissive_strength` in as
  `EmissiveStrength` is in the facts, round 5).
- **Dust and smoke as meshes** are stylised compromises (a particle or a flipbook would be better).
- **Every prop and the three solid projectiles are code-built stand-ins** until Tripo pieces replace them (CLAUDE.md:
  every object on screen from generated pieces; the arena gates are on §13's Tripo list).
- **The parts specs are guesses until fitted on the real models**; the cut is by centroid, so cut edges are jagged and
  open, and a part turned far shows a gap at its joint. Nothing here has seen the real creatures, the PC's fitted
  files or Blender 5.0 itself (the launcher ran here under the venv's Python and bpy 5.3).
- **The ember's** detail is invisible at the game's size (about 6–10 px); the shell's glow quad carries it.
- The pogo bulb is a prop in the `fx` profile (its glass glows); the ground lamp has no flame in the mesh (the shell
  draws it at `light_port`).
- Housekeeping: the shared disk filled once during this pass (my base extract), one preview batch died and was redone;
  my scratch is now in `scratchpad/fxpass/` only.
