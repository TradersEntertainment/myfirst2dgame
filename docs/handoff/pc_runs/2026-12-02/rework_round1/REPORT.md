# PC round 1 of the rework: the fights, the forge, Lokum's tasks and the memory dungeon in the engine (2026-12-02)

1. Yeni sürüm kurulu (`0.1.0+f89366e`): dövüşler, demirci, Lokum'un görevleri ve ilk bölümün anı zindanı ilk kez motorda çalıştı. 11 kaydın hepsi doğru oynadı (biri iki kez); ilerleme dosyan ve ayarların bayt bayt yerinde, faz 1 kopyası da `Sunturn\Saved\Builds\Oyun_faz1_0.1.0+27e869c` içinde duruyor.
2. Güve, karga ve birinci bekçi kendi parçalarından çiziliyor (günlüklere göre; fotoğraflarda yalnız birinci bekçi görünüyor). Böceği önce ters yönde kesmiştim; doğru yönde de kıskaçları kabuktan ayrılamadığı için şimdilik gri kutular olarak görünüyor. Düzeltmek için yönetmenin böceğin ayar dosyasına bir yükseklik sınırı eklemesi, sonra böceğin bu bilgisayarda yeniden kesilip oyuna eklenmesi gerekiyor.
3. Dikkat: anı zindanı oynanamayacak kadar karanlık, birinci bekçiye vuruşta beyaz-altın parlama görünmüyor ve yakın çekimde el asayı kavramıyor. Senden istenen: `C:\Sunturn\GUNDONDU.bat` ile bir kez oynayıp şu soruya tek cümle yaz: "Dövüş elimde mi, ekran okunuyor mu?" Raporun yönetmene gitmesi için de "push et" de.

From the PC helper, for the director. Brief: `docs/handoff/briefs/rework_pc_round1.md` (as at `c1f8532`; unchanged at
`6816ade`). The owner started the round with "Evet, başlat" after a preflight of the PC against the brief (section 11).
That preflight changed nothing on the PC except the fetched remote ref (07:35:35, section 0).

**How it ran.**
- The setup run and every game start were hidden and off-screen under a 100 ms watchdog
  (`.render-scratch\round1\r1_run.ps1`, section 12). That makes 27 watched runs, one line each in `runs\watch.txt`: the
  setup run and 26 starts. No watched run showed a window.
- `Derle.bat` and the three `Paketle.bat oyna` runs went windowless through `cmd /c ... < NUL`, without the watchdog.
- No key was sent, and every Unreal command ran with `SUNTURN_SETUP_DISABLE=1`.
- PC time: about two and a half hours, 07:46 to 10:20 local time, the corrections below included.

**Nothing is pushed.** Two local commits wait for the owner's word:
- `f89366e`: the 12 parts. It replaces two local commits, `b155aa0` and `27859cd`, squashed so that the withdrawn
  beetle's 23 MB never enter the branch's history. Those two stay in the PC's reflog.
- This report's commit.

A push adds about 46 MB of new blobs: the 12 part GLBs (43.5 MB) and this folder's pictures.

**What went wrong and was put right in the round.**
- I first cut the beetle back to front. Its face and pincers are at the file's `-z`, as the preflight said; I took
  `+z`. A read-only verification of this report caught it.
- With its head at `-z`, the spec's x and z slabs cannot cut its pincers off cleanly either. So, as section 1 of the
  brief allows, the beetle is **left uncut** and the game draws it as grey stand-in boxes.
- Writing the fitted frames and params into the four specs, as section 1 asks, **broke `pipeline/tests/test_parts.py`**.
  The specs are back as written (16/16 pass), and the fitted values are in the parts' sidecars and in
  `parts_fit.json`.
- The owner's copy was packaged three times. The last package (`0.1.0+f89366e`) is the one installed.

| Step | Result |
|---|---|
| 0. His saves, the pull | Copied with SHA-256. One prototype file moved aside. Pinned fast-forward to `6816ade`. |
| 1. Creatures into parts | Moth 3, crow 4, keeper I 5 parts, 0 errors. Beetle uncut (above). |
| 2. Import of the named sets | 34 imported, 0 failed, guard `TAMAM`. Afterwards the 5 beetle entries were taken out by hand (section 2). |
| 3. Build | `Derle.bat`: 0 errors, 0 warnings, 2.3 min. |
| 4. Records | 11 records, 12 replays: all `RESULT OK` against the brief's digests, no progress write. |
| 5. Stills | All seven, plus the brief's second choices. The four stills that show the beetle (812, 1300, 1302, 3140) were retaken after the correction; `second_choices_chapter1.jpg` is from before it. |
| 6. Log lines | Every cut part has `EmissiveFactor`. The grey boxes are the beetle, keepers II-V, niche, cracked slab and pendulum rod. No missing sound. |
| 7. Package and smoke | `0.1.0+f89366e`, cook-check 0 missing. The container has the 12 parts, `Gen/CombatFx` and `Gen/Props`. Shipping start: exit 0. |
| 8. Saves | Both progress files and `GameUserSettings.ini` are byte for byte as in section 0. |
| 9. Needs the screen | Not done (the owner's zero-window rule). |

## 0. His saves, then the pull

**His saves.** Section 0 ran at 07:46:17, before any start. The files went to `.render-scratch\round1\saves\`
(`project\`, `installed\`), and their list is in `saves\SHA256_section0.txt`:

| file | bytes | SHA-256 |
|---|---|---|
| `%LOCALAPPDATA%\Sunturn\Saved\SunturnProgress.json` (his, the installed copy's) | 131 | `46E4FE74FFFB28AC6187EB6196BF5405BD8A58B67C6E334EE2B3CCAEC7439FBD` |
| `C:\Sunturn\Sunturn\Saved\SunturnProgress.json` (the project's) | 110 | `B5DE8C464BFF77586108C1326699944952C061432CC6CDAD32A3CC4FBCA033C0` |
| `%LOCALAPPDATA%\Sunturn\Saved\Config\Windows\GameUserSettings.ini` | 1381 | `C78898F9F17C1C677045F0BF332F2CBC40868D826DED7AEE70891F8C5ED6739A` |

Neither folder had a `SunturnSettings.json` or a `.tmp`.

**The phase 1 install** (`0.1.0+27e869c`, 87 files, 739.8 MiB) was copied at 07:46:28, right after his saves and
before the pull, to `Sunturn\Saved\Builds\Oyun_faz1_0.1.0+27e869c`. The reason: `Paketle.bat oyna` deletes the old
copy (`Oyun_eski`) once it installs. The copy's `Sunturn-Win64-Shipping.exe` is 167,097,344 B, SHA-256
`92879027...5903EC`. It matched the original at the time; the original's hash was not written down, and the original
is gone now.

**Moved, never deleted.** `Sunturn\SourceAssets\meshes\tripo_enemies\_tools\use_enemies.py` was the prototype's
untracked copy: 1,838 B, blob `64ed0b7`, its text also kept in `docs/handoff/wip/combat_prototype_pc.patch`. It went to
`.render-scratch\prototype\use_enemies.py` at 07:46:48.
- It was the only one of the 287 paths the merge adds (257 up to `c1f8532`, as the preflight counted, and 30 more up
  to `6816ade`) that was already on disk.
- `SunturnProbeCombat.cpp` had been moved there in phase 1.
- `tripo_enemies\` was kept: the four fitted GLBs, `_raw`, `verify`, `manifest.json` and the other tools. The four
  imported creatures in `/Game/Sunturn/Gen/TripoEnemies` were kept too.

**The pull.**
- `6816ade` had been fetched at 07:35:35, before section 0. One more `git fetch` at 07:46:38 showed the branch still at
  `6816ade` and changed no ref.
- The merge was `git merge --ff-only 6816ade` at 07:46:49: a fast-forward pinned to a reviewed commit.
- The preflight reviewed `c1f8532`. The delta `c1f8532..6816ade` (generation round A's Linux side) was checked by hand.
  It does not change the brief, `Source`, `Content/Sunturn/Data`, `Derle.bat`, `Paketle.bat` or `manifest_guard.py`.
- For round 1, the setup's delta only adds the props' texture lines (`props textures <id>: no normal or ORM
  texture`). The new `env` and `mem` sets are not named, so they do nothing.
- After the merge, `HEAD` was `6816ade`, with no tracked change (the untracked files named above stayed). `use_enemies.py`
  was the branch's (blob `2f82e57`), and `run_blocking(force=False, sets=None)` was in place.

## 1. The creatures cut into their parts

**How the cut ran.** `cozykit.parts` ran through the farm's venv (`C:\Sunturn\.render-venv\Scripts\python.exe -m
cozykit.parts`, numpy and Pillow), which `fx__final.md` section 5 allows. So no Blender process ran, and there was no
window risk.
- 22 fit runs of 15-24 s each. The pictures are in `.render-scratch\parts\`: moth 4, beetle 11, crow 3, keeper I 4.
- Then the splits, each exit 0 with `0 errors`. The parts pictures are `previews/assets/foes/<prefix>_parts.jpg`.
- **The fitted frames and params are not in the specs** (section 12). They are in each part's sidecar (`part.frame`,
  `part.params`) and in `parts_fit.json` beside this report. Re-cut with
  `python -m cozykit.parts split <fitted GLB> <kind> --front F --up U --param k=v ...`.

| creature | frame (in the file) | params changed | triangles per part | what I saw in its parts picture |
|---|---|---|---|---|
| moth (`pk_enemy_moth`) | front `+y`, up `-z` | `wing_root` 0.08 | wing_l 20182, wing_r 20741, body 14077 | Wings clean, the bell and thorax on the body. **The file lies pitched about 40-45 degrees between two 90-degree frames**, so after the turn the moth's body points about 45 degrees nose-down (`+z/+y` would point it nose-up). The antennae's outer curls ride on the wings. |
| crow (`pk_enemy_crow`) | no turn (`+x/+y`) | `wing_root` 0.15, `head_half` 0.11 | wing_l 12172, wing_r 12639, head 3387, body 26801 | At 0.11 the feet went with the wings. 0.15 keeps the feet and most of the tail on the body, so the body holds each wing's first 18 cm from the middle (0.15 × 1.2 m: 4.8 cm more than at 0.11, 10.8 cm more than the spec's 0.06). The head is wider than 0.08. Two outer tail tips ride on the wings. |
| keeper I (`pk_boss_warden`) | front `-z`, up `+y` | halberd box x 0.62-0.85, y 0-1, z 0-0.205; `arm_split` 0.12 | arm_r 22639, arm_l 6003, head 5197, cloak 32710, body 18450 | The lantern staff goes whole with arm_r, with the right sleeve (at z 0.23 the box took a few hem triangles, so 0.205). arm_l is the left sleeve. **No bell is visible in the model**, so the bell box stays empty. The staff's top (3.48 m) is just under the clock's crown (3.63 m), so no `--size`. |
| beetle (`pk_enemy_crab`) | its head is at `-z` | none kept | **uncut** | See the beetle paragraph below. |

**The beetle.**
- **The first cut** (`+z`, in the local `b155aa0`, withdrawn) **was back to front.** I read two protrusions at the
  file's `+z` as its pincers. The face (two round eyes under the shell's rim, mandibles below) and its two pincers are
  at `-z`, as the preflight said and as the prototype's still shows
  (`tripo_enemies\verify\combat_trio_saatli.png`: the golden pincers under the orange eyes).
- In that cut the real pincers sat at its tail, split between the body and the legs, and "claw_l/claw_r" were hooks
  on its hind legs. In the game it walked tail first: see `withdrawn_beetle_reversed_cut.jpg`.
- **The second try** (`-z`): the pincers hang under the face, below the shell's front rim. Every `claw_root_x` /
  `claw_inner` tried (0.85-0.90 with 0.25-0.40) either takes a slice of the shell's front into a claw or leaves a claw
  empty (fits `beetle_6` to `beetle_10`).
- **So, as section 1 of the brief allows, it is left uncut.**
  - Its five parts, sidecars, picture and `assets.json` entries are not in `f89366e`. The files are kept on the PC in
    `.render-scratch\round1\beetle_reversed_cut\`.
  - The game draws it as grey stand-in boxes.
  - `use_enemies.py --check` gives five `UYARI pk_foe_beetle_*: henuz parcalara bolunmedi ...` lines and a summary
    `UYARI` line, and exits 0, so packaging goes on.
- **What would cut it** (tested in a scratch copy of the spec by the second verifier, not in the repo): a height band
  on the claw regions, about 0.25 ≤ y ≤ 0.5 (under the shell's rim), with `claw_root_x` about 0.80, `claw_inner` about
  0.15 and `--front -z --up +y`. That gave two whole pincers (1208 and 1205 triangles) with no shell triangle in them
  (`.render-scratch\round1\verify2\s5_12\beetle_band_25_50.jpg`).

**The parts.** 12 GLBs of 2.3-4.5 MB, 43.5 MB in all, because each part carries its creature's three 2K pictures.
They sit in `Sunturn/SourceAssets/meshes/foes/` with their sidecars. `assets.json` gains exactly their 12 entries.

## 2. The import: only the named sets, the manifest guarded

**Run with `combatfx,props,foes`, not the brief's `...,kit`** (section 12). The setup line was
`UnrealEditor-Cmd ... -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking(sets='combatfx,props,foes')" -unattended -nosplash -nosound -RenderOffScreen`.
- `SUNTURN_SETUP_DISABLE=1` was set; the engine log has `automatic setup disabled by SUNTURN_SETUP_DISABLE`.
- Hidden, 238 s (the import itself 33 s), exit 0, watchdog clean.
- Before the run, the manifest went to `.render-scratch\round1\gen_manifest_before.json` (112193 B).
  `SunturnImportState.json`, `SunturnSetupDetails.json` and `SunturnSetup.log` went to `round1\before_setup\`, and a
  SHA-256 list of all 2277 files under `Content\Sunturn\Gen` went to `gen_hashes_before.txt`.

`Saved\Logs\SunturnSetup.log` (copy: `runs\setup_sets.SunturnSetup.log`):
- `Sunturn setup 1.0.0 starting (force=False, engine 5.8.4, only the sets combatfx, foes, props)`
- `found 34 meshes and 0 sounds in C:\Sunturn\Sunturn\SourceAssets (only meshes/combatfx, meshes/foes, meshes/props); 34 to import`
- One line per asset: combatfx 9, props 8, foes 17 (the beetle's five included; this ran before the correction).
  For example:
  - `combatfx pk_fx_slash_arc: 1 textures (pk_fx_slash_arc_light...), materials emit_slash (parent /InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque..., emissive, EmissiveStrength 8.0)`
  - `props pk_prop_crate: 2 textures (...), materials opaque_wood (parent ...), opaque_iron (parent ...)` and `props textures pk_prop_crate: no normal or ORM texture`
  - `foes pk_foe_moth_body: 3 textures (BaseColor_moth_1..., NormalGL_moth_0..., ORM_moth_2...), materials opaque (parent ...)`
  - `foes textures pk_foe_moth_body: NormalGL_moth_0 (compression TC_NORMALMAP, srgb False, flip_green True; wanted TC_NORMALMAP, srgb False, flip_green True), ORM_moth_2 (compression TC_DEFAULT, srgb False, flip_green False; wanted TC_MASKS, ...)`.
    **On every part the ORM picture is `TC_DEFAULT`, not the wanted `TC_MASKS`**; sRGB is off as wanted.
- **17 `foes emissive add <part>: opaque (EmissiveFactor black, EmissiveTexture white)` lines**, one per part. None
  says `no EmissiveFactor` or `EmissiveTexture unchanged`. The full list is in the log copy.
- `enhancement materials not touched (a run of named sets)`
- `Sunturn setup finished: 289 meshes, 239 sounds, 0 errors, 1 skeletal (body_r3_e), only the sets combatfx, foes, props: 34 imported, 0 already in place (33 s)`
- `SunturnSetup: blocking run done, 34 imported, 0 failed`
- No line names `Gen/Meshes`, a card, a townsperson or a hero building. The manifest's `3 errors` are the three stale
  `'model'` lines from phase 1 (section 6).

**The guard** (`runs\manifest_guard.txt`, condensed here; its exit code 0 follows from the `TAMAM` line):
```
manifest_guard.py --before ...gen_manifest_before.json --sets combatfx,props,foes
  sets combatfx, foes, props: 34 ids in C:\Sunturn\Sunturn\SourceAssets\meshes
  34 entries of the named sets changed:
    (34 lines "meshes.<id> added (- -> /Game/Sunturn/Gen/Foes|CombatFx|Props/<id>/...)")
  TAMAM: adlandirilmis kumelerin disinda hicbir kayit degismedi. / OK: nothing outside the named sets changed.
```

**`Gen` before and after.** 2277 files before, 2430 after: +153 (CombatFx 30, Foes 85, Props 38), 0 removed, 0
changed anywhere else. So the 17 cards, the kit, the staff and the hero buildings are untouched.

**The beetle taken out (after the correction).** The setup never drops an entry (`runner.py` `_assemble`), so this was
done by hand, with the editor closed:
- the five `meshes.pk_foe_beetle_*` entries out of `gen_manifest.json` (289 → 284 meshes; the copy with them is in
  `beetle_reversed_cut\`);
- the five `Gen\Foes\pk_foe_beetle_*` folders moved out of `Content` into `beetle_reversed_cut\gen_foes\`.

**The three checks.**
- After the setup, each printed its clean last line. The exit codes were not kept; 0 follows from those lines.
  - `use_hero_buildings.py --check`: `nothing to change (all 10 slots asked for are on their hero buildings)`, and all
    109 other kit ids are still there.
  - `use_npcs.py --check`: `5 townspeople checked, 0 problems`.
  - `use_enemies.py --check`: `17 creature parts checked ..., 0 errors, 0 not split yet`.
- After the beetle came out: `use_enemies.py --check` gives five `UYARI pk_foe_beetle_*` lines and a summary `UYARI`
  line, then `17 creature parts checked (moth, beetle, crow, keeper I), 0 errors, 5 not split yet`
  (`runs\guards_after_beetle_uncut.txt`).
- The same three passed again inside every package (`runs\SunturnPackage.log`, `_2.log`, `_3.log`).

## 3. Build

`Derle.bat` was run as `cmd /c "...Derle.bat" < NUL` with `SUNTURN_SETUP_DISABLE=1`: exit 0 in 2.3 min.
- UnrealBuildTool ran 43 actions: 40 compiles (`SunturnProbeCombat.cpp` and the core's combat, foes, boss, gear and
  Lokum files among them), 2 links and the target's metadata write.
- `Result: Succeeded`, `Total execution time: 139.51 seconds`, `Build.bat exit code: 0`.
- **0 warning lines and 0 error lines** in `Saved\Logs\SunturnBuild.log` (copy: `runs\SunturnBuild.log`).
- `EKeys::U` compiled.
- No code changed after it, so it was not run again.

## 4. The records (11 records, 12 replays)

Every start used the 1600 × 900 launch line under the watchdog:
`-game -windowed -ResX=1600 -ResY=900 -ForceRes -RenderOffScreen -nosplash -nosound -ExecCmds="r.SetRes 1600x900w" -SunturnProbeFile=<probe> -SunturnDemoReplay=<record>`.

| record | probe | digest (= the brief's) | result | seconds |
|---|---|---|---|---|
| `feel_playthrough_A_replay.txt` | probe_lab | `d7c27cca8c3a693b` | RESULT OK | 219 (the first start: shaders) |
| `feel_playthrough_B_replay.txt` | probe_lab | `49e19c47460284cd` | RESULT OK | 96 |
| `feel_playthrough_goal_replay.txt` | probe_lab | `3b3a1a6e86e4e6de` | RESULT OK | 68 |
| `feel_playthrough_breath_replay.txt` | probe_lab | `a497135f402f0e0f` | RESULT OK | 96 |
| `combat_lab_foes_replay.txt` | probe_combat_lab | `12b9f61ab39320b8` (12263 updates, events 213/213) | RESULT OK | 152 |
| `combat_lab_keeper_replay.txt` | probe_combat_lab | `edfb2726b63c6292` | RESULT OK | 135 |
| `combat_lab_lokum_replay.txt` | probe_combat_lab | `3843236d0bfed623` | RESULT OK | 70 |
| `combat_lab_forge_replay.txt` | probe_combat_lab | `ec66d89d7fe848a7` | RESULT OK | 37 |
| `combat_lab_death_replay.txt` | probe_combat_lab | `53ecae4ea9175513` | RESULT OK | 53 |
| `combat_lab_dungeon_replay.txt` | probe_combat_lab | `28f46c662a41fde6` | RESULT OK | 102 |
| `chapter1_replay.txt` | probe_feel | `f0aec0be1b0e640f` (14924 updates, 21 marks, events 633/633) | RESULT OK | 221 |
| B again with `-SunturnDemoReplayKeys` | probe_lab | `49e19c47460284cd`, 0 key warnings | RESULT OK | 103 |

- **Before the beetle came out.** These replays ran then. A digest is the simulation's, so the meshes do not touch it.
  The three retaken stills' starts (chapter I, foes, Lokum) gave the same digests after the correction.
- **The progress file in replays.** Every log has
  `gear: a replay run - the progress file is neither read nor written (the record's gear is played)`, and none has a
  `progress written:` or `gear saved:` line (a non-shipping start logs every write).
- **The project's progress file.** `r1_game.ps1` held its bytes and wrote them back after every start, and its byte
  comparison printed no change. That comparison went to the console only. The file's time is now 09:43:27 (the last
  retake), with section 0's hash.
- **His file** was `46E4FE74...` after the last replay.
- **Per-start warnings.** Each start logs 3 `LogSunturn` warnings, all the stale `'model'` lines of section 6. The
  combat lab's starts add a fourth: `feel lab: look: ignored (no backdrop behind the strip)`. No `LogSunturn` errors.
  The `LogMaterial` Nanite warnings are in section 6.

## 5. The owner's seven stills (1600 × 900)

**The brief's seven** are `verify_wide_camera_jump`, `verify_memory_dungeon`, `verify_boss_duel_rework`,
`verify_combat_slash_poise`, `verify_forge_upgrade_ui`, `verify_lokum_action` and `verify_hand_grip_macro`.
`verify_lokum_plate` is the extra at 3140.

**The log lines.**
- The first chapter I start had eight `-SunturnReplayStills: a still at step N as <name>.png` lines: the three, plus
  the brief's second choices 628, 6360, 8300, 12988 and 14090, taken in the same start (`second_choices_chapter1.jpg`).
- The foes, forge and Lokum starts had 1, 1 and 2 (Lokum: 1302 and 3140).
- The macro start had `-SunturnMacroHandPose=idle,run,jump,strike: 4 still(s) of her grip, then the game ends`, so
  both list switches now read the whole value.
- **The four stills that show the beetle were retaken after the correction** (`st2_*` starts: 812, 1300, 1302 and
  3140), and the beetle is grey boxes in them.
  - The withdrawn cut's 812, 1300 and 1302 are in `withdrawn_beetle_reversed_cut.jpg`.
  - The 628 panel of `second_choices_chapter1.jpg` is from before the correction and still shows the withdrawn cut.

**`verify_wide_camera_jump.jpg`** (step 812, retaken)
- She is at the apex of the jump: about 119 px from her hair to her boots in the jump pose, 13% of 900. Standing at
  chapter I's start in the Shipping still she is about 140-142 px (15.6-15.8%).
- The street and the ground under her are in view, and no card edge is visible.
- The beetle ahead on the street is **grey stand-in boxes**. The balcony storey is a plain brown box at the top right.
  Lokum is at the far left edge, cut by the frame. The three help lines: parry, run, `R güneş hilali · sun crescent`.
- **A broken ring of large pale crescents surrounds the lamp she lit**: four pieces (top, upper left, lower left,
  right), about 6.6 m across. She kindled that lamp in the air 0.23 s earlier, as the log shows:
  `lab 6.54s: kindle port (post_1.port) hour 18:47 in the air at x 27.60 y 2.20`, followed on that frame by
  `part look: pk_fx_shock_ring ...` (st2_ch1.log:1802-1811; the first take's st_ch1.log:1817-1826).
- It is the lamp's ring of light, `pk_fx_shock_ring`. The shell stands it in the play plane facing the camera, with a
  30-step life and a radius growing to 4 m, and scales its emissive by its fade (`st_play_view.cpp:1335-1365`,
  `SunturnProbeCombat.cpp:847-853`). So late in its life it shows **matte, not glowing**, and it is the largest shape
  in the frame.

**`verify_memory_dungeon.jpg`** (step 7412)
- She leaps over the Memory Guardian, a flat amber silhouette with no surface detail.
- Its bar reads `Saatli'nin Anı Muhafızı / The Memory Guardian of Saatli`: health 0.90 (512 of 566 px, as the Linux
  replay has it), poise 0.13.
- Both gates are up. The left one reads; the right one (x 1440-1555) is too dark to see here and shows at 8300.
- The lamp burns at the left edge, and there is no help line.
- No card, sky or sunlight shows through. The log has the four `statics: bkd_ch1_west/mid/far/east hidden (a region's
  own look)` lines (`shown` again on the way out; full text in `runs\st_ch1.log`) and
  `feel lab: region_looks.json: 1 region look(s)`.
- **It is far too dark to play.** Over the playfield (rows 150-750), mean luminance (Rec.709) is 10.1 of 255,
  median 8, 90th percentile 12.9. 81.7% of the pixels are below 10 and 97.3% below 25. The street jump has a mean of
  110.9 and the boss arena 111.3.
- At step 6360 the mean is 8.1, with 97.9% of the pixels below 10.
- The benches, the loft and the storeys cannot be read. Only her staff light, that lamp and a few floor glints show.
- By how much: a linear gain of about 7.5 would bring the mean to a third of the street's, and about 10 to 40% of it.

**`verify_boss_duel_rework.jpg`** (step 12896)
- Keeper I is made of its parts: purple robe, the lantern staff raised.
- Its bars are at the bottom centre: health 0.57 (323/566 px), poise 0.72 (408/566), as the Linux replay has them. Her
  flames are 4 of 5 and her energy is at the top left. Nothing overlaps.
- She is in the air at the right, striking. Both are in the arena's frame, and the gates (iron bars) are up on both
  sides.
- Lokum is at the arena's west end, behind the left gate's bars, with his candle lit. One help line:
  `F basılı odaklan · focus`.
- **No white-gold flash is visible on the keeper**, here or at 12988.
- Behind them are plain flat walls (stand-ins). The white, blade-like shapes at the bottom left are most likely keeper
  I's floor wave: its leap's shock wave, drawn as the shock ring raised to 0.7 m (`st_play_view.cpp:984-989`).
- At 14090 the keeper turns pale and its health is spent, with dark smoke orbs over it.

**`verify_combat_slash_poise.jpg`** (step 1300, retaken)
- The slash is a crisp warm golden crescent, not a neon bar.
- The struck beetle, **grey stand-in boxes** now, turns warm white-gold. That is the boxes' stand-in tint, not ruling
  30's emissive flash. In the withdrawn cut the beetle's own parts flashed white through `EmissiveFactor`, so bright
  that their detail was lost.
- Her pose is mid-swing, and Lokum (the golden tortoise) is at the left.
- The flyer at the top right is not identified in this still: it may be the moth or the street's bird. The moth's
  three parts are logged in this start (`part look: pk_foe_moth_body/wing_l/wing_r`); the crow's come later in the
  record. No still shows the moth or the crow.

**`verify_forge_upgrade_ui.jpg`** (step 120)
- `Atölye / The Forge`, Turkish first with the English under it.
- The wallet: `140 kıvılcım, 0 çekirdek, 0/3 parça / Sparks 140, cores 0, fragments 0/3`. Slots: `Yuvalar 0 / 3`,
  `Slots 0 / 3`.
- Ten rows; the selected `Ağır Çekiç Çarkı` shows its red `Bu tılsım satılmaz: III. bölümde bulunur.` box. The footer
  lists the keys in both languages.
- Legible at 1600 × 900, and I see no glyph outside the Turkish and English letters and the allowed marks.
- **The panel's left edge covers part of the top-left HUD box**, cutting `3 / 7 Fe…` and `Asa: Sönük · Yanan bir fen…`.

**`verify_lokum_action.jpg`** (step 1302, retaken)
- Lokum's shell has slid on past the beetle (grey boxes now, so "flipped onto its back" cannot be read). A faint
  dotted golden trail runs between them.
- Her staff is blue (`05:17 · Sabah Mavisi`), and a townsman with a lantern stands at the left.
- **The shell is too small and dark to read as his**, and the trail reads as sparks rather than fire. In the withdrawn
  cut the beetle read as flipped.

**`verify_lokum_plate.jpg`** (step 3140, retaken)
- Lokum is clearly on his round golden plate with his candle lit.
- **The door is open**, swung down flat along the floor, as the shell draws an open door
  (`st_play_view.cpp:1140-1145`): a low dark leaf from about x 1210, 3 m past the plate, to the right edge. It barely
  reads as a door against the dark floor.

**`verify_hand_grip_macro.jpg`** (2 × 2; the four stills `macro_hand_*.jpg` beside it). The ten `macro hand:` lines, as
logged:
```
st_macro (chapter I):  idle (facing right, her fist on the near side, grip at 3.16, 0.88, -0.28 m, camera 0.67 m from it)
st_macro (chapter I):  run (facing right, her fist on the near side, grip at 295.21, 1.72, -0.18 m, camera 0.67 m from it)
st_macro (chapter I):  jump (facing right, her fist on the near side, grip at 300.93, 3.28, -0.03 m, camera 0.67 m from it)
st_macro (chapter I):  strike (facing right, her fist on the near side, grip at 311.46, 9.65, -0.02 m, camera 0.67 m from it)
st_macroB (lab, B):    idle (facing right, her fist on the near side, grip at 53.46, 0.42, -0.28 m, camera 0.67 m from it)
st_macroA (lab, A):    idle (facing right, her fist on the near side, grip at 53.46, 0.42, -0.28 m, camera 0.67 m from it)
st_macroA (lab, A):    run (facing left, her fist on the far side, grip at 27.13, 0.83, 0.15 m, camera 0.67 m from it)
st_macroA (lab, A):    jump (facing left, her fist on the far side, grip at 27.69, 1.04, 0.10 m, camera 0.67 m from it)
st_macroA2 (lab, A):   run (facing left, her fist on the far side, grip at 26.87, 0.73, 0.14 m, camera 0.67 m from it)
st_macroA2 (lab, A):   idle (facing right, her fist on the near side, grip at 65.38, 0.43, -0.28 m, camera 0.67 m from it)
```
- **Idle at a level start always lands under "Preparing Shaders":**
  - Chapter I's idle was taken at frame 4, with the chapter title up, `Preparing Shaders (5)` on screen and a grey
    glove. Its copy failed (`replay capture: macro_hand_idle.png was not found in time`).
  - Record B logged only the idle, under `Preparing Shaders (10)`, and its copy failed too, so B gave no usable
    still. B's run never fires (as in phase 1). Moments are taken in list order and one is dropped only after 120 s,
    so B's jump and strike were never reached before the replay ended. Phase 1 took B's jump and strike one moment per
    start.
  - Record A's first start did the same at frame 5 (`Preparing Shaders (5)`), then took run and jump, and never framed
    the strike before the replay ended.
- **The idle in the sheet** comes from record A with `"run,idle"`. Moments are taken in list order
  (`SunturnDirector.cpp:688-730`), so idle came after the run, 80 s in, with shaders ready.
- **Facing left:** record A's run and jump face left (`verify_hand_grip_left.jpg`). Chapter I's run, jump and strike
  were framed inside the memory dungeon (x 295-311 m), hence their dark backgrounds.
- **The fist never closes round the shaft.** In idle and run the shaft passes through the knuckles' outer edge, in
  front of part of the glove. In the jump and in record A's two left-facing moments it runs through the fist's right
  half. In the strike it lies under the fist. The grip point moves along the fist from moment to moment, so the staff
  slides in the hand.
- The wrists do not look strained.

**The controls strip.** On the lab strip's starts (records A and B) it now lists `Shift Atıl` (phase 1's lacked it).
Chapter I, a combat chapter, shows the moment's help lines instead, in Shipping too.

## 6. The log lines (`runs\rec_ch1.log`, `runs\rec_foes.log`; after the correction `runs\st2_*.log`)

**Part look, one line per part.** Every cut part logs
`part look: <part>: 1 opaque slot(s) EmissiveFactor, EmissiveStrength, BaseColorFactor; 0 emit slot(s) EmissiveFactor (slots opaque; vector parameters EmissiveFactor)`.
- Those are the moth's body and wings, the crow's body, head and wings, and keeper I's arm_l, arm_r, body, cloak and
  head (and the beetle's five, before the correction).
- So every cut part can flash.
- `BaseColorFactor` is not among their listed vector parameters. The tint's emissive share still reaches them through
  `EmissiveFactor`; only its base-colour pull has no parameter to land on (`SunturnScenery.cpp:341-342, :367`).

**The effects.** By design, the shell colours only the slash's and the rings' emit slots
(`SunturnProbeCombat.cpp:832-853`).
- `pk_fx_slash_arc` (emit_slash) logs `1 emit slot(s)`.
- `pk_fx_shock_ring` (emit_ring) logs 1, except in the keeper record (`rec_keeper.log:1666`). There its first draw is
  keeper I's floor wave, a projectile the shell never colours, and the line is written once per asset at its first
  look (`SunturnScenery.cpp:370-375`). So the floor waves keep the setup's own `emit_ring` (EmissiveStrength 5.0).
- `pk_fx_sun_crescent` (emit_wave) and `pk_fx_ember` (emit_ember) log `0 emit slot(s)`. They keep the emissive the setup
  gave them (4.0 and 6.0); the crescent glows at 8300.
- `pk_prop_crate` lists no vector parameter, and `pk_fx_feather` lists only `BaseColorFactor`. So neither can flash or
  glow out, and a crate cannot take a tint.

**Grey boxes.** Every combat start logs the summary line. After the correction:
`combat: 30 of 55 combat meshes imported; the others are drawn as grey stand-in boxes (a light effect: not drawn): ...`.
Before it, `35 of 55`.
- The boxes are the beetle's five parts, the 17 parts of keepers II-V (not generated yet), and `pk_prop_niche`,
  `pk_prop_cracked_slab` and `pk_prop_pendulum_rod`, as the brief expects. None is a `pk_fx_` or `pk_keeper1_` id, or a
  moth or crow part.
- Per-asset lines: `combat: pk_prop_niche is not imported: a grey stand-in box` (chapter I) and, after the correction,
  the beetle's five.

**The other lines:**
- The progress file: `gear: a replay run - the progress file is neither read nor written (the record's gear is played)`,
  and no `progress written:` line.
- `combat: she is in region 1 (dungeon_1), through house 0`, then `combat: the Memory Bell of region 1 rang: ability 0,
  the gear changed`, and `combat: she is in region 0 (street), through house -1` on the way out.
- No `sound ... not found` line in any log; the music is silent on purpose.
- The chapter I cards keep their `MI_bkd_ch1_*_Card` materials (`slot emission: bkd_ch1_west slot 0 'emit_card' ...
  EmissiveStrength 0.86 (material .../MI_bkd_ch1_west_Card...)`). Three of their pictures are 2048 × 1152; the far
  card's is 1376 × 768.
- **The stale `'model'` lines.** Every start logs `import error (from manifest): mesh id 'model' appears twice
  (meshes/tripo_enemies/_raw/...)` three times. These are phase 1's lines still in `gen_manifest.json`'s `errors`;
  there is no `model` mesh entry.
- **Nanite warnings.** The 23 editor-start logs hold 1196 `LogMaterial` warnings
  `missing usage flag Nanite! Default Material will be used in game`.
  - The lab strip's 8 starts log 66-70 each, all older `Gen/Kit` materials, as phase 1's lab replays did (70 each;
    phase 1's report gave "33-51", for its chapter starts only).
  - The combat lab's 11 starts log 20-36.
  - Chapter I's 4 starts log 79-89, against 51 in phase 1: that growth is the round's new parts', props' and effects'
    materials, and the four `MI_bkd_ch1_*_Card`.
  - 826 of the 1196 are older kit materials.
  - The commandlet import skips the Nanite-off and collision fix-ups. No part, prop or card is seen drawn in the
    default material.

## 7. The owner's copy and a smoke test

`Paketle.bat oyna` was run as `cmd /c "...Paketle.bat" oyna < NUL` with `SUNTURN_SETUP_DISABLE=1`, each time after
`use_hero_buildings.py --check` reported `nothing to change`. `Paketle.bat` runs the same check itself. Nothing was
parked by hand (section 12).

| package | version | when | note |
|---|---|---|---|
| 1 | `0.1.0+b155aa0` | 08:53:05-08:57:37, 4.5 min | the withdrawn beetle cut; replaced |
| 2 | `0.1.0+27859cd` | 09:44:11-09:45:42, 1.5 min | the beetle uncut; replaced after the squash, same content |
| **3** | **`0.1.0+f89366e`** | **10:18:04-10:19:30, 1.4 min** | **the owner's copy** |

| proof (package 3) | result |
|---|---|
| guard lines (`runs\SunturnPackage_3.log`) | 10 hero slots on their buildings; `5 townspeople checked, 0 problems`; five `UYARI pk_foe_beetle_*` lines, a summary `UYARI`, and `17 creature parts checked ..., 0 errors, 5 not split yet` |
| build and cook | `Result: Succeeded`, `BUILD SUCCESSFUL`, `RunUAT exit code: 0` |
| cook-check | `534 string-loaded paths (gen_manifest.json + Shell literals), 0 missing, read from the shipped container`; 63 more in folders never cooked (`Gen/Exp`, `Gen/Meshes`), by design |
| container (`Oyun\Sunturn\Content\Paks\Sunturn-Windows.utoc`, 2018 packages) | `Gen/Foes` 60 packages: the 12 cut parts; the beetle's five are absent, as meant. `Gen/CombatFx` 30 (9 effects); `Gen/Props` 38 (8 props); `Gen/Kit/pk_staff_r3` 5; the 17 cards' `MI_<id>_Card` and `T_<id>` all 17; `Gen/Meshes` 0; `Gen/Audio` 239, among them the 11 `mus_*` music pieces (section 11) |
| install | `C:\Sunturn\Oyun`, `Gündöndü — arkadaş denemesi 0.1.0+f89366e`; `Oyun_eski` removed by the script; the phase 1 copy and the 1 December prototype copy in `Saved\Builds` untouched |

**The read-me is out of date.** The install's `OKU_BENI.txt` is still the movement test's
(`tools/version.py` README_EDITIONS):
- "Hareket denemesi", `Shift yürü / Shift walk`;
- none of the new keys F, Q, U and E, and R only as the old `R'ye uzun bas: başa dön / hold R restart`, not as the
  sun crescent;
- "zip dosyasını bir klasöre çıkarın", though there is no zip.

**The Shipping start.**
`Sunturn-Win64-Shipping.exe -game -windowed -ResX=1600 -ResY=900 -ForceRes -RenderOffScreen -nosplash -nosound -SunturnProbeFile=probe_feel -SunturnShot=10 -SunturnShotName=<tag> -SunturnShotQuit`
ran once after each package: exit 0 in 17 s all three times, watchdog clean.
- The still: chapter I's street, her standing about 140-142 px, Lokum beside her, help lines `A / D koş · run` and
  `Boşluk zıpla · jump`.
- **Each start rewrote his progress file**, with nothing played. `r1_ship.ps1` logged
  `owner progress CHANGED by the start (...): put back` each time. The second and third starts' lines, both with
  `01A6349D45B8E65A...`, are kept in `runs\r1_ship2.txt` and `runs\r1_ship3.txt`; the first start's console line was
  not kept.
- The diagnostics read `gear: SunturnProgress.json: no gear yet: a fresh start (no gear)`. Such a write adds her gear,
  so the file grew; its size was not kept. Whether the write came at the start or at the quit is not known, since
  Shipping logs nothing.
- His copy was put back at once each time, and it is byte for byte his again.

## 8. His saves

**The saves are as in section 0.** At the end, both progress files and his `GameUserSettings.ini` have the hashes of
section 0. There is no settings file and no `.tmp`.

**Moved (not deleted)** to `.render-scratch\round1\written\installed\`: what the three Shipping starts wrote in his
Saved folder, all newer than 07:46:17.
- Their session records, `SunturnFeel_2026.12.02-08.58.06.txt`, `-09.46.03.txt` and `-10.19.33.txt`.
- Their diagnostics, `SunturnDiagnostics-r1_ship_ch1.txt`, `-r1_ship2_ch1.txt` and `-r1_ship3_ch1.txt`.
- Their screenshots.

**Left in place:**
- Everything section 0 listed: the same 70 top-level names. Among them are his own session records
  (`2026.12.01-15.18.10` and `15.20.24`), and the earlier PC rounds' Shipping records, diagnostics and three
  screenshots (`ScreenShot00000-00002`).
- `Config\Windows\GameUserSettings.ini`, which the starts rewrote with the same bytes (SHA-256 as in section 0).
- Engine files: the pipeline cache and three new crash-reporter folders (`Config\CrashReportClient\UECC-Windows-...`,
  one per start, each with a 260 B `CrashReportClient.ini`).
- `SunturnDiagnostics.txt`, which the game rewrites on every start.

No replay wrote a session record in the project's Saved: a replay disables the recorder.

## 9. Needs the screen

**Not done.** The owner's standing rule is zero desktop windows ("SIFIR MASAÜSTÜ PENCERESİ"). Nothing waits on idle
time. Open:
1. One fight in the combat lab by hand: F, R, Q, U at a lit lamp, Left Shift, W only up, the pad's column. Does the
   help strip show only the moment's lines?
2. Chapter I's memory dungeon entered from its house and left by its door, by hand. The record covers that path
   silently (section 6).

His own play of the installed copy, with his one sentence, is the only hands-on check.

## 10. For the director

1. **The beetle.** Its claw regions need a height band. About 0.25 ≤ y ≤ 0.5, with `claw_root_x` about 0.80 and
   `claw_inner` about 0.15, cut two whole pincers in a scratch copy of the spec (section 1). Then it is cut on the PC
   with `--front -z --up +y`, imported and packaged. Until then it is grey boxes in the owner's copy.
2. **Section 1 step 4 and `test_parts.py` disagree.** Writing the PC's fitted `input` and `params` into the specs breaks
   `pipeline/tests/test_parts.py`, because the tests build their synthetic creatures in the spec's frame with the
   params as written.
   - With the first cut's values: 3 failures and 3 errors. The failures are
     `test_every_spec_cuts_its_own_creature_with_the_params_as_written`, the keeper's counts in
     `test_fit_writes_the_picture_and_the_counts`, and the moth in `test_size_keep`. The errors are 3 in `EveryKind`,
     all from no triangle in the beetle's claws.
   - With the moth's, the crow's and keeper I's values alone, 3 tests still fail (the second verifier's scratch run).
   - Where should the PC's fits live: a block the tests ignore, or the sidecars as now?
3. **The memory dungeon is far too dark** (section 5): mean luminance 10 of 255 against 111 on the street, and 82% of
   the pixels below 10. `region_looks.json`'s "memory" look needs roughly 7.5-10 times the light before the dungeon can
   be read.
4. **Keeper I shows no white-gold flash** at 12896 or 12988, though its parts list `EmissiveFactor`. A part's flash was
   seen this round only on the withdrawn beetle cut (1300, blown out white). The retake's grey boxes turn white-gold
   through their stand-in tint, not through `EmissiveFactor`.
5. **The tint and the base colour.** The parts' materials have no `BaseColorFactor` parameter, so an elder's or
   guardian's tint can only add emissive to their parts, never pull the base colour (`SunturnScenery.cpp:341-342,
   :367`). Should the import add the parameter, or should the tint go through emissive only?
6. **The lamp's ring at step 812** (`pk_fx_shock_ring`) reads as four big matte crescents late in its life, the largest
   shape in the frame. Is that the look you want?
7. **The textures.** The ORM pictures of every part come in as `TC_DEFAULT` (wanted `TC_MASKS`). Each part also carries
   its creature's three 2K pictures (43.5 MB for the 12 parts, and copies in `Gen/Foes` and the package): share them?
8. **The moth lies pitched about 40-45 degrees.** It needs a free tilt in the tool or a compensation in the shell.
9. **The crow and the keeper.** The crow's body holds each wing's first 18 cm, so that its feet stay on the body.
   Keeper I has no visible bell, so arm_l is the left sleeve.
10. **The grip at hand's length.** The fist never closes round the shaft, and the grip point slides between moments.
    The idle still at a level start always lands under `Preparing Shaders`, so a wait or a minimum time would fix it.
11. **A live Shipping start writes his progress file** during a 17 s start with nothing played, as the preflight
    expected. Any smoke test needs the restore this round did.
12. **The forge panel covers part of the top-left HUD box.**
13. **Lokum's tasks.** His shell at 1302 is too small and dark to read as his, and the trail reads as sparks. At 3140
    the open door lies flat and barely reads.
14. **The stale lines in the manifest.** `gen_manifest.json` still carries phase 1's three `'model'` error lines, which
    give three warnings at every start. The setup could drop error lines whose sources sit in `_` folders.
15. **Nanite and the read-me.** Chapter I's Nanite warnings grew from 51 to 79-89 with the round's new materials (the
    lab starts' 66-70 are kit materials, as in phase 1). The commandlet skips the Nanite-off and collision fix-ups:
    commandlet, or `ue_silent.ps1`'s editor-proper import? The install's `OKU_BENI.txt` still describes the movement
    test.
16. **Not checked here:** the pad's column, and that the pad's rumble test page (T) is gone in Shipping (keys and a pad
    needed).

## 11. The preflight's findings (before the owner's yes; full output on the PC: `.render-scratch\round1\preflight_result.json`)

The direct message to the director's session failed (`session ... not found`), so they are written here.
- **The setup run's exception.** The brief exempts the setup run from `SUNTURN_SETUP_DISABLE=1`, but only
  `init_unreal.py:91` reads that variable (to gate the automatic full run). So the run kept it.
- **The `kit` set.** It had no change since `053cc38`. With it named, the guard cannot see a change to
  `pk_staff_r3`'s entry (simulated: exit 0 with kit, exit 2 without).
- **Section 9 and the owner's rule.** Section 9 breaks his zero-window rule, and Turkish line 2 of the brief promises
  "ekranınıza, klavyenize dokunmadan" and "başka hiçbir şeye dokunulmayacak".
- **Out of date or contradictory steps:**
  - Section 7's "Gen/Meshes and the music parked" is out of date: `DefaultGame.ini:15` never cooks `Gen/Meshes`.
  - The music was not parked, as in phase 1. His own copy may carry the 11 pieces (MUSIC_VERDICT §4.3), but they must
    leave the cook before a copy goes to anyone else.
  - `Paketle.bat` ends every path in `pause`, so it needs `< nul`, as the owner's order writes it.
  - `-SunturnDemoReplayKeys`: `pc_silent_path.md:30` and the brief disagree.
  - The brief's base launch line is 1920 × 1080; the owner's is 1600 × 900.
- **Two facts in the brief are wrong.** The `_raw` downloads are not meshopt-compressed, so the parts tool would accept
  them (only the four fitted files were used). A Blender run took 15-21 s in the preflight, not "a few seconds"; this
  round's venv fits took 15-24 s.
- **Local helpers.**
  - `.render-scratch\silent.ps1`, which the brief names as the watchdog, has a fixed 1920 × 1080 / `probe_feel` line,
    so this round used new wrappers (section 12).
  - `importBody.ps1` defaults to the full `run_blocking()`.
  - `blender.exe` is a console program (PE subsystem 3).
- **Disk space.** C: is nearly full: 37 GB free at the preflight, 32 GB after the round.
- **Test switches in Shipping.** `-SunturnShot`, `-SunturnProbeFile` and others are still read in Shipping, which
  predates the round. The smoke start relies on them; whether they count as test switches under his rule is for you
  to rule.

## 12. Every deviation from the brief

1. **`SUNTURN_SETUP_DISABLE=1` stayed on for the setup run too**: his rule; the named-set run does not read it. The
   setup line gained `-RenderOffScreen`.
2. **The sets were `combatfx,props,foes`, without `kit`.** Kit had no change since `053cc38`, and leaving it out keeps
   `pk_staff_r3` under the guard. The setup log's `0 already in place` follows.
3. **The pull was `git merge --ff-only 6816ade`**, pinned and reviewed. A fetch beforehand only confirmed the head.
4. **The cut ran in the farm's venv**, which `fx__final.md` section 5 allows, not in Blender 5.0. Same tool, no Blender
   process.
5. **The specs keep their values as written**, against section 1 step 4: the PC's values broke `test_parts.py`
   (section 10). The fits are in the sidecars and `parts_fit.json`.
6. **The beetle.** It was first cut back to front, then left uncut, as section 1 allows: the spec's x and z slabs
   cannot cut it cleanly. Its five manifest entries and `Gen\Foes` folders were taken out by hand (section 2).
7. **The two local parts commits were squashed into `f89366e`** before any push, and the owner's copy was packaged a
   third time for its version.
8. **The watchdog was not `silent.ps1`** but new scripts: `.render-scratch\round1\r1_run.ps1`, with `r1_game.ps1`,
   `r1_ship.ps1`, `r1_records.ps1` and `r1_stills.ps1`.
   - It polls every 100 ms and ends the run on a visible window of the process itself, or of a crash reporter,
     WerFault, a shader worker, or another Unreal, game or Blender process started after it.
   - It also ends the run when one of them takes the foreground, or at the time limit, and then kills the whole tree.
9. **One launch line at 1600 × 900 for every start**, the owner's line; the brief's base line is 1920 × 1080.
10. **`r1_game.ps1` held the project's `SunturnProgress.json`** and wrote the same bytes back after every start.
11. **Extra stills in the same starts.** The chapter I stills start also took the brief's five second choices, and
    the Lokum start took 3140 as well.
12. **The grip stills.** Record B gives no usable still, so record A was used for the left-facing moments, and the
    clean idle comes from record A with `"run,idle"` (section 5).
13. **The four beetle stills were retaken** after the correction (`st2_*` starts).
14. **Nothing was parked by hand**; `Paketle.bat oyna < nul` ran from a windowless cmd.
15. **`-SunturnDemoReplayKeys` ran once**, on record B, hidden, as the brief asks, against `pc_silent_path.md:30`,
    which the brief calls binding (section 11): 0 key warnings.
16. **The Shipping smoke start used `-SunturnProbeFile`, `-SunturnShot`, `-SunturnShotName` and `-SunturnShotQuit`**
    in Shipping, as phase 1 did (section 11).
17. **Section 8 moved the round's files rather than deleting them**, and only files newer than section 0.
18. **Section 9 was not done.**
19. **The stills are committed as JPEG.** The eleven single stills are quality 90 at 1600 × 900. The sheets
    (quality 88) hold 800 × 450 copies, and the second choices, the left-facing grips and the withdrawn cut appear
    only in the sheets. The full PNGs stay on the PC.
20. **Some lines the brief asks to copy are condensed**: the guard's 34 `added` lines, the 17 emissive-add lines and
    the four statics lines. The full text is in `runs\manifest_guard.txt`, `runs\setup_sets.SunturnSetup.log` and
    `runs\st_ch1.log`.
21. **The phase 1 install was copied aside before packaging.**
22. **One wrapper was cut short.** Piping into `Select-Object -First 2` stopped the run `st_macroA2` before it copied
    its log and stills. Both were recovered by hand from `Saved\`, and the log's own command line confirms them.

## Files

**In this folder:**
- The stills: `verify_wide_camera_jump.jpg`, `verify_memory_dungeon.jpg`, `verify_boss_duel_rework.jpg`,
  `verify_combat_slash_poise.jpg`, `verify_forge_upgrade_ui.jpg`, `verify_lokum_action.jpg` and the extra
  `verify_lokum_plate.jpg`.
- The grip: `verify_hand_grip_macro.jpg` (2 × 2) with `macro_hand_idle/run/jump/strike.jpg` beside it, and
  `verify_hand_grip_left.jpg`.
- `second_choices_chapter1.jpg`: from before the correction; its 628 panel shows the withdrawn beetle cut, and its
  sixth panel is the failed chapter I idle at frame 4.
- `withdrawn_beetle_reversed_cut.jpg`.
- `parts_fit.json`.

**In the local commit `f89366e`** (it reaches the branch with the owner's push): the 12 parts with their sidecars, the
moth's, crow's and keeper I's parts pictures in `previews/assets/foes/`, and `assets.json`'s 12 entries.

**On the PC** (`C:\Sunturn\.render-scratch\round1\`; `.render-scratch` is excluded from git):
- `notes.md`, the running record.
- `runs\`: every log, every PNG, `watch.txt`, `records_summary.txt`, `manifest_guard.txt`, `container.txt` to
  `container_3.txt`, `paketle_oyna*.txt`, `SunturnPackage*.log`, `SunturnBuild.log`, the guards' outputs and
  `r1_ship2.txt` and `r1_ship3.txt`.
- `saves\`, `written\`, `before_setup\`, `gen_manifest_before.json` and the two `gen_hashes_*.txt` lists.
- `beetle_reversed_cut\`: the withdrawn parts, their `Gen/Foes` folders, their picture and the manifest with them.
- The two verifications: `verify_report_problems.txt` (the first's 51 problems), `verify2_problems.txt` (the second's
  42), and their scratch folders `verify\` and `verify2\`.
- The scripts `r1_run.ps1`, `r1_game.ps1`, `r1_records.ps1`, `r1_stills.ps1`, `r1_ship.ps1` and `r1_container.py`.
- `rework_pc_round1_at_c1f8532.md`, `preflight_result.json` and `director_note.md`.
- The fit pictures in `.render-scratch\parts\`.
- Also kept: `.render-scratch\prototype\use_enemies.py`, `Sunturn\Saved\Builds\Oyun_faz1_0.1.0+27e869c`, and the
  withdrawn commits `b155aa0` and `27859cd` in the reflog.

**Running:** nothing. No waiter was left.
