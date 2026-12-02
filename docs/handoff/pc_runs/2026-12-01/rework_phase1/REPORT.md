# PC round: the rework's phase 1 — report

Bugünkü dövüşler bu sürümde yok, yeniden yazılan savaş bir sonraki sürümle gelecek; dövüşlü eski sürüm `Sunturn\Saved\Builds\Oyun_savas_prototipi_0.1.0+75d53b1.dirty` klasöründe yedekte, ilerleme dosyan da yerinde.

Yeni sürümde (`0.1.0+27e869c`) kamera hep geniş ve W artık onu değiştirmiyor; Lale ekran yüksekliğinin yaklaşık %15'i, zıplarken zemin görünür kalıyor, asa elinde ve sol Shift ile atılıyor.

Dikkat: 5. bölümün başında Lale köprü kemerinin arkasında kalıyor, yakın çekimde asa eldivenin içine giriyor ve tam hızda koşarken yerdeki ayak biraz kayıyor (yönetmen ölçülen hızları `body.json`'a işleyince düzelmesi bekleniyor).

---

Brief: `docs/handoff/briefs/rework_pc_round_phase1.md`. Run on the owner's PC on 2026-12-01 and 02 by the PC session
(Opus 5.5), on the owner's words "Evet, yedekleyip başlat". Silent path throughout (`docs/handoff/briefs/pc_silent_path.md`):
- every game start was hidden and off-screen, with `-nosound`;
- a watchdog polled every 100 ms;
- no `-log`, no key, no visible window.

**The check of the first package found that the setup had also undone the chapter cards' 2K pictures** (section 1).
They were put back and the package was made again. Every number below is from the second package unless it says
otherwise.

## 0. The prototype out of the way (nothing lost)

**The owner's install was kept first.**
- `C:\Sunturn\Oyun` (0.1.0+75d53b1.dirty, the fights of 1 Dec) was copied to `Sunturn/Saved/Builds/Oyun_savas_prototipi_0.1.0+75d53b1.dirty`: 85 files, 740 MB, git-ignored, the Shipping exe byte-identical.
- `Paketle.bat oyna` later replaced the install as designed.
- The owner had played that build at 15:21 (a real `%LOCALAPPDATA%\Sunturn\Saved\SunturnProgress.json`, 131 B). It was copied to `.render-scratch/prototype/owner_SunturnProgress_2026-12-01_1521.json`. After each of the two Shipping starts it was put back byte for byte (same SHA-256, `46E4FE74FFFB…`).

**Put aside, nothing deleted**, into `.render-scratch/prototype/` (git-ignored):
- copies of the eight tracked files the prototype modified;
- the untracked `Shell/SunturnProbeCombat.cpp`, moved;
- the untracked hand-made `SourceAssets/meshes/kit/pk_staff_r3.glb` of the v1.0 sprint (blob `be4535e`, 2,496,208 B, 29 Nov), moved as `pk_staff_r3_handmade_v1.0_be4535e.glb`. It differed from the branch's tracked staff (`9690edc`) and would have blocked the merge.

**Kept:**
- `SourceAssets/meshes/tripo_enemies/`;
- the four creatures in `/Game/Sunturn/Gen/TripoEnemies`.

The text of the prototype is also in git (`docs/handoff/wip/combat_prototype_pc.patch`).

**Merged exactly `27e869c`**, as the director pinned it.
- The eight files were restored to HEAD, then `git merge --ff-only 27e869c` ran: a fast-forward, no rebase, no force.
- origin was already at `4b9b4ef` (the combat effects and props, the next round). Those 10 commits were left out.

## 1. Build and import

**Build.** `Derle.bat` gave `Result: Succeeded`, 35 actions in 1.4 min, **0 errors, 0 warnings**.

**The editor setup, once, headless:**
- Command: `UnrealEditor-Cmd.exe ... -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound`.
- Hidden, under the watchdog. This is the one run without `SUNTURN_SETUP_DISABLE`, as the brief allows.
- It ran 184 s by its own log. Its last line: "blocking run done, 93 imported, 0 failed (3 setup errors)".

**The staff:**
- `pk_staff_r3.glb` was imported to `/Game/Sunturn/Gen/Kit/pk_staff_r3/pk_staff_r3/StaticMeshes/pk_staff_r3`, with its 3 textures and the `opaque_staff` material.
- `gen_manifest.json` "pk_staff_r3" points there.
- The v1.0 hand-made staff's assets sat in that same folder. The setup cleared them first (MaterialInstanceConstant x1, StaticMesh x1, Texture2D x3); its GLB is kept, see 0.

### What the setup broke, and the repairs

**The manifest.** The setup rewrote `gen_manifest.json`:
- It **dropped the five townspeople.** Their GLBs are dot-files (`.pk_npc_*.glb`), which the setup skips, so it no longer knew them and removed their entries.
- It **moved 74 entries into `/Game/Sunturn/Gen/Meshes`**, a folder that is never cooked:
  - the ten hero halves;
  - the dioramas' interiors, gear and bell;
  - the country kit pieces (`pk_ege_*`, `pk_jpn_*`, `pk_kap_*`, `pk_kzy_*`, `pk_prg_*`, `pk_light_bridge`, `pk_lokum_tortoise`, `pk_saatli_cat` …);
  - the four creatures.
  - Its state file `Saved/SunturnImportState.json` routes 138 sources there.
- It **added an entry `model`.** It had scanned the git-ignored `tripo_enemies/_raw/*/model.glb`; its three "setup errors" are that id appearing three times.

A package made then would have drawn stand-ins or nobody. The repair, from a copy taken before the setup (both copies are in `.render-scratch/prototype/`):
- every entry that was dropped or moved into `Gen/Meshes` was put back: 79 entries, each only after its `.uasset` was found on disk;
- `model` was removed;
- every id the game had before now has its old path again, and `pk_staff_r3` keeps the new import.

Checks after the repair, and again before the second package:
- `use_hero_buildings.py --check` gives 0: 10 slots on their buildings, and all 109 other `Gen/Kit` ids are there.
- `use_npcs.py --check`: 5 townspeople, 0 problems.
- `use_enemies.py --check`: 4 OK.

The three `model` lines stay in the manifest's "errors" list, so every start prints them as 3 warnings (harmless).

**The chapter cards.** The setup also re-imported the 17 `bkd_ch*` cards from their GLBs.
- That swapped each card's material `MI_<id>_Card` for the importer's own `emit_card`. (`MI_<id>_Card` is `M_Sunturn_Card` with the 2K picture `T_<id>`, made on this PC on 30 Nov; the v1.0 build draws it.)
- For 11 cards the picture stayed the same.
- For six (chapters I and II: west, mid and east) the GLB still carries the older 1376 × 768 painting of 30 Nov 07:50, not the 2K painting of 09:12. Those backdrops went back to the older pictures.
- Found after the first package: its diagnostics named `.../bkd_ch1_far/Materials/emit_card` where the v1.0 build's named `MI_bkd_ch1_far_Card`.

The repair:
- Part 1 of the PC helper's own `.render-scratch/fix_cards_and_glow.py`, widened to all 17 cards as `.render-scratch/fix_cards_all17_phase1.py`.
- Run headless with `SUNTURN_SETUP_DISABLE=1`: 37 s, 17 of 17, 0 errors.
- Each `T_<id>` comes from `.render-scratch/chapter_cards_png/<id>.jpg`. Each `MI_<id>_Card` takes that picture and is set on the card's slot.
- The glow material was not touched.
- Every chapter start now names `MI_bkd_*_Card` for all its cards, and so does the Shipping start (section 5).

**For the director:**
- `sunturn_setup` should leave alone the manifest entries it did not import. Today it drops the ones it no longer knows (the townspeople, whose dot-file GLBs it skips), and re-routes the kit pieces that the other helpers' scripts import (`SunturnImportState.json`).
- It should skip `_raw/` folders.
- It should not undo `MI_<id>_Card` on the chapter cards, or the cards' GLBs should carry the 2K paintings.
- Until then, every brief that runs the setup should follow it with the three tools in fix mode and the card script.

**A warning to know about.**
- Every start logs between 33 and 51 `LogMaterial` warnings "missing usage flag Nanite! Default Material will be used in game".
- Chapter I names 51 materials: 47 `Gen/Kit` materials and its four cards' `MI_bkd_*_Card`.
- The stills show those pieces drawn with their own textures and pictures, in the editor build and in the Shipping build. So it has no visible effect here.
- For the director to settle: the flag on `M_Sunturn_Card` and the importer's materials, or no Nanite on those meshes.

## 2. The log lines (a silent start of chapter I)

```
body picture: scale 0.78 (Data/body.json); clip ground speeds Walk 2.20, Run 4.60, Sprint 5.80 m/s at her full size (TO BE CONFIRMED on the PC: see 'ground speed measured'); sweep 25 steps
body staff: pk_staff_r3 grip from C:/Sunturn/Sunturn/Content/Sunturn/Data/body/pk_staff_r3.asset.json: lantern (tip) 80.2 cm up the staff, shaft 80 cm below and 28 cm above the grip, drawn at 0.78
body staff: pk_staff_r3 attached to hand bone (/Game/Sunturn/Gen/Kit/pk_staff_r3/pk_staff_r3/StaticMeshes/pk_staff_r3.pk_staff_r3), scale 0.78
body anims: 10/10 UAnimSequence clips loaded for body_r3_e (real animation active)
body anims: Anim_Lale_Walk ground speed measured 1.06 m/s at her full size (Data/body.json "picture" "clips" says 2.20; 58 of 60 samples planted; 0: the clip carries its own motion)
body anims: Anim_Lale_Run ground speed measured 3.60 m/s at her full size (Data/body.json "picture" "clips" says 4.60; 30 of 60 samples planted; 0: the clip carries its own motion)
body anims: Anim_Lale_Sprint ground speed measured 2.42 m/s at her full size (Data/body.json "picture" "clips" says 5.80; 7 of 60 samples planted; 0: the clip carries its own motion)
```

- The Sprint figure rests on 7 planted samples of 60, so it is not to be trusted.
- Walk and Run rest on 58 and 30.
- The run stills of section 4 bear on this.

## 3. The records (`-SunturnProbeFile=probe_lab`, silent)

| record | updates | marks | events | digest | result |
|---|---:|---|---|---|---|
| A | 5568 | 18 OK, 0 mismatch | 174/174 | `d7c27cca8c3a693b` = expected | RESULT OK |
| B | 3942 | 19 OK, 0 mismatch | 105/105 | `49e19c47460284cd` = expected | RESULT OK |
| the goal | 2774 | 8 OK, 0 mismatch | 62/62 | `3b3a1a6e86e4e6de` = expected | RESULT OK |
| the showpiece (`feel_playthrough_breath_replay.txt`) | 3102 | 25 OK, 0 mismatch | 131/131 | `a497135f402f0e0f` = expected | RESULT OK |
| B with `-SunturnDemoReplayKeys` | 3942 | 19 OK | 105/105 | `49e19c47460284cd` = expected | RESULT OK |

- The keys run printed no key warning.
- Its only `LogSunturn` warnings were the three manifest lines of section 1.

**Two pages disagree here:**
- `pc_silent_path.md` says a replay never runs with `-SunturnDemoReplayKeys`; this brief asks for B once with it.
- It was run once, as the brief asks, hidden and off-screen like every other start.
- Nothing showed on the desktop and the watchdog did not fire.
- The director should say which page holds.

## 4. The stills (1600 x 900, silent, each looked at)

The sheets are JPEG, as in earlier rounds (the brief names them `.png`).

**Step timing on the lab strip.**
- A still on the lab strip is aimed at a step of a record with `-UseFixedTimeStep -FPS=120` (engine switches, non-shipping).
- Each replay mark holds the game for 180 frames. The first aim assumed 179, so it landed one step early for every mark passed.
- That made the jump about 3 steps early and the first run pair 8.
- The run stills below are aimed with 180. Where she stands in them agrees with the record's own footstep events.

**`verify_wide_camera_jump.jpg`: chapters I and II cannot be driven to a jump silently.**
- Their starts refuse the lab records.
  - Chapter I with record A logs "Error: replay: this strip is not the default strip (segment count 21 vs 55): probe_feel.json's collision was changed".
  - Chapter II logs the same with "28 vs 55".
  - No switch makes her jump there.
- **The starts of chapters I and II (no HUD, the 2K cards back):**
  - she is about 140 px tall in both, 15.5 % of 900;
  - the ground is in view;
  - no card edge shows.
- **Record A's first full jump on the lab strip, near its apex (about step 450):**
  - the light that rides with her puts her 2.37 m above the floor;
  - the camera has not moved: the frame equals the pre-jump mark beside it;
  - the floor stays in view.
- The lab strip carries its own older cards and lens, not chapter I/II's.
- The tall flat black slab left of her is a plain box of the lab strip; it stands there before the jump too.

**`verify_card_edges_ch3_ch4_ch5.jpg` (taken again with the 2K cards back): no card edge at the starts of III, IV and V.**
- **Chapter IV:** at the top, just right of the clock house's roof, two of the backdrop's windows overlap. It is a doubled window, probably where two cards meet. The first package's still shows it too, so it comes from the cards' layout, not the repair.
- **Chapter V:** she starts behind the snowy bridge arch; only her head and staff show.
  - The v1.0 build's still of the same start has it too: the arch piece stands in front of her plane.
  - The wider camera only makes it plainer.
  - This is a layout matter for the content pass.

**`verify_hand_grip_macro.jpg`.**
- **The brief's switch does not work as written.**
  - `-SunturnMacroHandPose=idle,run,jump,strike` is read as `idle` only. `SunturnDirector.cpp` reads it with `FParse::Value`, which stops at a comma by default.
  - The log says "-SunturnMacroHandPose=idle: 1 still(s)".
  - Fix: pass `false` as the shell's `ReadTriple` does, or quote the list.
  - Worked around here with one moment per run, each driven by a record.
- **What was taken:**
  - idle, facing right;
  - run, facing left (record A);
  - jump, facing right (record B) and facing left (record A);
  - strike, facing right (record B).
- **Not taken: run facing right.**
  - Record A's first run is to the left, and the macro moment takes only the first time.
  - With records B, the goal and the showpiece, the run moment never fired: no still was written.
- **The idle moment comes right at the level's start, while shaders are still being prepared.**
  - The first idle stills showed her in grey stand-in material, under "Preparing Shaders".
  - The sheet's idle is the same run's next still, 10 s later, with the same camera and the shaders ready. The sixth tile shows the earlier one.
- **Reading:**
  - In idle, run and both jumps the fist is closed and the wrist natural. But the shaft passes into the front of the glove (the knuckles and fingers) instead of through a closed grip; most in the jump facing right.
  - In the strike the glove is deformed: stretched open across the shaft, not a fist.
  - The staff does not leave her hand in any still.
  - At game size (her figure about 140 px tall) none of this shows. In a close-up it does.

**`verify_run_pair.jpg`: do her feet slide? Yes, a little.**
- **The run.**
  - Record A runs right from step 1766 and jumps at 1812. Its footstep events at 1787 and 1806 log 6.0 m/s.
  - Four stills were taken at a fixed 120 fps, 6 steps (0.05 s) apart: about steps 1788, 1794, 1800 and 1806.
  - The camera stands still on the lab strip.
- **The pair.** The top row is the brief's pair, 0.1 s apart: about steps 1788 and 1800. Between them her body moves about 62 px (0.6 m).
- **The foot.** One foot is landing at 1788, on the ground at 1794 and 1800, and lifting at 1806.
  - Its toe goes from x 420 to 428 to 437, about 17 px (0.16 m) in the 0.1 s.
  - So the foot on the ground creeps forward at about a quarter of her speed. Her feet cover about three quarters of the ground her body does.
- **The log's numbers.**
  - The Run clip's measured ground speed is 3.60 m/s against `body.json`'s 4.60, 22 % short.
  - The Sprint clip's is 2.42 against 5.80, 58 % short, from 7 planted samples.
  - The creep seen, about 27 %, is close to the Run figure and far from the Sprint one. If the Sprint clip is the one playing at 6.0 m/s, its measurement is off.
- **The fix is the director's:** put the measured speeds into `body.json`, after a second measure of the Sprint clip.
- The first pair of this round (shots at 36.788 and 36.888 s) came 8 steps early, see the step timing above. This pair replaces it.

**Also seen:** the HUD's controls strip has no "Shift: atıl"; the data's help line has it. The Shipping still shows the same.

## 5. The owner's copy and the smoke test

**`Paketle.bat oyna`, twice.** Both ran with `SUNTURN_SETUP_DISABLE=1`, after the three checks of section 1 at 0 errors:
- The first ran in 3.1 min. The second ran after the card repair, in 1.5 min.
- Both gave version **`0.1.0+27e869c`**, no `.dirty`: the tracked tree equals the commit (`Gen/` is git-ignored).
- Installed in `C:\Sunturn\Oyun`, no zip.
- The guard passed both times: 10 hero slots and 5 townspeople.
- `cook-check`: 505 string-loaded paths, **0 missing**, read from the shipped `.utoc`. 63 more are in folders that are never cooked, by design.

**The music was not parked.**
- `docs/legal/MUSIC_VERDICT.md` §4 point 3 lets the owner's own test copies carry the 11 pieces; public builds may not.
- The director agreed to this before the round. The container holds the 11 `mus_*` pieces.
- The brief's "parked as in every round" says otherwise; noted for the director.
- `Gen/Meshes` needed no parking: it has 0 packages in the container.

**The container**, from the installed `Sunturn-Windows.utoc` (1,890 packages):

| set | packages | static meshes |
|---|---:|---:|
| `Gen/Kit/pk_staff_r3` | 5 | 1 |
| `Gen/TripoNpcs` | 25 | 5 |
| `Gen/TripoDiorama` | 65 | 10 |
| `Gen/TripoEnemies` | 20 | 4 |
| `Gen/Backdrops/bkd_ch*` (the 17 chapter cards) | 85 | 17 |
| `Gen/Meshes` | 0 | 0 |

All 17 `MI_<id>_Card` and all 17 `T_<id>` are in it.

**Silent starts of the installed Shipping exe**, chapter I:
- One per package: exit 0, 17 s each, no window.
- The second one's diagnostics show:
  - `build: Shipping`;
  - `body picture: scale 0.78`;
  - the staff attached;
  - the four chapter I cards drawn with `MI_bkd_ch1_*_Card`;
  - 3 warnings (the manifest lines), 0 errors.
- Its still shows the wide camera, the 2K backdrop and her with the staff.
- The HUD reads the owner's own progress file, which was put back byte for byte afterwards.

## What could not be done

- **A jump apex in chapters I and II:** see section 4.
- **The run grip facing right:** see section 4.
- **What only a hand on the keys or the screen can check:**
  - the dash on Left Shift and the walk on the trigger;
  - the camera's feel during play;
  - the lamps' level 1.5 at 60 fps;
  - the dash pose;
  - the turn without its post.

## Files

- This report and the four sheets: `verify_wide_camera_jump.jpg`, `verify_card_edges_ch3_ch4_ch5.jpg`, `verify_hand_grip_macro.jpg`, `verify_run_pair.jpg`.
- On the PC only (git-ignored):
  - every full-size still, run log and diagnostics in `.render-scratch/phase1_pc_round/` (540 files);
  - the prototype's files, the two manifest copies and the owner's progress copies in `.render-scratch/prototype/`;
  - the card script and its result in `.render-scratch/`.
