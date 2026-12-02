# PC round 1 of the rework: the fights, the forge, Lokum's tasks and the memory dungeon in the engine

From integration engineer C for the creative director, 2026-12-02; repaired after its Unreal review the same day (the
review's findings: `docs/handoff/reports/integration__final.md`, "Repair after review"). For the helper session on the
owner's PC (Windows 11, UE 5.8.4). Report to `docs/handoff/pc_runs/<date>/rework_round1/REPORT.md`, every still beside
it; **three plain Turkish lines for the owner first**. Push only on the owner's word. Previous round: the rework's phase 1
(`docs/handoff/briefs/rework_pc_round_phase1.md`; its helper's notes of 2 December are folded in here: section 2).

**Nothing of this build has run in the engine.** Linux: the lab's suite in five configurations, the mock compile and
its self-test, the editor setup's tests and `native/lint_core.py` are green; every record below replays byte for
byte to its digest. What is new: `docs/handoff/reports/integration__final.md` (and its section "Repair after review": an
adversarial Unreal review of this brief and the shell, 2 December, and what was repaired before this round). Content
stage 2b is merged in (chapters IV and V, the dungeons of I - III rebuilt, every chapter record made again): chapter I's
record below is the new one, and its stills were found again on it (`integration__final.md` section 7.6).

## How the game is started (binding)
`docs/handoff/briefs/pc_silent_path.md` is binding, with the owner's rules of the v1.0 sprint as the phase 1 brief gave
them (`SUNTURN_SETUP_DISABLE=1` before every Unreal command except the setup run this brief names, `-game` checks hidden
and off-screen, never `-unattended` or a map path in a `-game` start, test switches only in non-shipping builds). The
`-unattended` rule is about the game's starts: section 2's setup run (`UnrealEditor-Cmd.exe -run=pythonscript`, no game,
no window) keeps the line proved in the phase 1 round, `-unattended` included. Its rules and its launch line, word for
word:

### The rules
1. **No synthetic key, click or focus change** unless, immediately before EACH one, the foreground window is
   verified to belong to the game process the helper started. If it does not: stop, send nothing more (no Esc),
   end the game by its process id.
2. **No visible game window and no input while the owner is at the PC.** Before any step that shows a window: no
   keyboard or mouse input for at least ten minutes (`GetLastInputInfo`), or his own words in the helper's session
   that he has left the screen.
3. **The silent path first.** A round is written so that it needs no key, no window and no sound. What cannot be
   checked that way is listed in the brief under "needs the screen" and waits for rule 2.

### The launch line (round K2's report, proved: no visible window, foreground unchanged, a true 1920x1080 capture)
```
Start-Process -WindowStyle Hidden -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffScreen -nosplash -nosound -ExecCmds="r.SetRes 1920x1080w" -SunturnProbeFile=probe_feel <switches>'
```
- **Never `-log`**: its console window is visible and takes the focus. Read `Saved\Logs\Sunturn.log` afterwards.
- Always under the **watchdog** (the helper's local `.render-scratch\silent.ps1`): poll every 100 ms; if any
  top-level window of the game process becomes visible, or the foreground window comes to belong to it, end the
  process at once by its id. That run has failed; no further try while he is there.
- Without `-ForceRes -ExecCmds="r.SetRes 1920x1080w"` the off-screen frame is 888x500.

Every still of this round is taken at **1600 × 900**: the launch line with `-ResX=1600 -ResY=900 -ForceRes
-ExecCmds="r.SetRes 1600x900w"` in place of its 1920 × 1080 values.

From round Body's brief (section 9), word for word, for anything that needs the screen:

**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.

## Sahip için (Türkçe, önce bunu okuyun)
1. Bu yapıda dövüşler geri geliyor ama yeniden kuruldu: güve, böcek ve karga parçalarından oynayan canlılar, 05:17 Gölge
   Bekçisi ile düello, demirci (U), Lokum'un görevleri ve ilk bölümün anı zindanı. Müzik bilerek sessiz (yeni tema
   gelene kadar); ortam ve dövüş sesleri çalar.
2. Yardımcı önce dört canlıyı Blender'da parçalarına ayıracak, sonra yalnızca yeni parçaları içe aktaracak (oyunun
   listesinin yedeği alınıp karşılaştırılarak: başka hiçbir şeye dokunulmayacak), derleyecek, kayıtları oynatacak ve
   istediğiniz yedi fotoğrafı çekecek; ekranınıza, klavyenize dokunmadan.
3. Sizden istenen: kurulan kopyayı (Paketle.bat oyna) bir kez oynayıp tek cümle yazmanız: "dövüş elimde mi, ekran okunuyor mu?"

## 0. Before anything starts: his saves out, then the prototype out of the way (nothing of either is lost)
**First, before any start of the game or the editor in this round**, copy the owner's `Saved\SunturnProgress.json` and
`Saved\SunturnSettings.json` (the project's `C:\Sunturn\Sunturn\Saved\`, and the installed copy's
`%LOCALAPPDATA%\Sunturn\Saved\` if it has them; a `SunturnProgress.json.tmp` beside one too) to
`.render-scratch\round1\saves\` (the project's and the installed copy's in two folders), and write down each file's
SHA-256 (`Get-FileHash`). Section 8 puts them back at the end. (The repair after the review: a start that skipped the
title used to rewrite the progress file without his gear; that is fixed, a replay now writes nothing and a live
non-shipping start logs every write, but his saves are copied first all the same.)

The branch now has its own `Sunturn/Source/Sunturn/Shell/SunturnProbeCombat.cpp` (the fight's drawing, its HUD, the
forge's panel, the death curtain) and its own `SourceAssets/meshes/tripo_enemies/_tools/use_enemies.py` (it checks the
creatures' **parts**). If your working copy still holds the combat prototype's untracked files of 1 December (the
phase 1 brief's section 0 moved them; check), git would refuse the pull:
1. `git status --porcelain --untracked-files=all`: move every untracked file that the pull brings in (at least those
   two names) to `.render-scratch\prototype\`, **never delete**; say in the report what you moved.
2. **Keep** `SourceAssets\meshes\tripo_enemies\` (the four fitted creatures are the source of section 1) and the four
   imported creatures in `/Game/Sunturn/Gen/TripoEnemies` (this build draws the parts, not them; they stay).
3. Pull (merge, never rebase or force). A conflict in `use_enemies.py`: take the branch's (the prototype's checked the
   whole creatures in `Gen/TripoEnemies`; its text is kept in `docs/handoff/wip/combat_prototype_pc.patch`).

## 1. The four creatures cut into their parts (Blender 5.0, in the background: no window)
The creatures and their kinds: `pk_enemy_moth` → `moth`, `pk_enemy_crab` → `beetle`, `pk_enemy_crow` → `crow`,
`pk_boss_warden` → `keeper1`. Their fitted GLBs are in `C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_enemies\`
(confirm the names with `dir`; a raw Tripo download is meshopt-compressed and is refused: use the fitted, Blender-exported
file). The whole method is `docs/handoff/reports/fx__final.md` section 5 (read it first); from `C:\Sunturn`:

```
$BL = 'C:\Program Files\Blender Foundation\Blender 5.0\blender.exe'
$RUN = @('-b', '--factory-startup', '--python-exit-code', '1', '--python', 'pipeline\cozykit\tools\blender_run.py', '--')
$SRC = 'Sunturn\SourceAssets\meshes\tripo_enemies'
New-Item -ItemType Directory -Force .render-scratch\parts | Out-Null
# 1. how the file faces (no frame given: the picture shows the file as it is)
& $BL @RUN cozykit.parts fit "$SRC\pk_enemy_moth.glb" moth --picture .render-scratch\parts\moth_0.jpg
# 2. turned (head and back as the picture showed them), then 3. the planes moved until every triangle wears its part's
#    colour (a few seconds a run; the fit exits 1 while a part has no triangle)
& $BL @RUN cozykit.parts fit "$SRC\pk_enemy_moth.glb" moth --front -z --up +y --param wing_root=0.11 --picture .render-scratch\parts\moth_2.jpg
# 4. the found front / up and params written into pipeline\cozykit\profiles\parts\moth.json ("input", "params"), then
& $BL @RUN cozykit.parts split "$SRC\pk_enemy_moth.glb" moth
#    the same for pk_enemy_crab.glb beetle, pk_enemy_crow.glb crow, pk_boss_warden.glb keeper1
```
- The pivots (the dots) on the joints: the game turns each part there. Keeper I: first `middle_x`, `middle_z`; if its
  halberd stands above its head, `--size y=<3.63 × the bounds' height / the figure's height>` (fx__final 5.4).
- `split` writes `Sunturn\SourceAssets\meshes\foes\pk_foe_<kind>_<part>.glb` + `.asset.json` (17 parts: moth 3, beetle 5,
  crow 4, keeper I 5), `previews\assets\foes\<prefix>_parts.jpg` and the catalogue entries; exit 0 only if every part is a
  valid asset. **Look at each parts picture** and put it in the report with one line on what you saw (is any wing tip
  left on the body, any claw on a leg?).
- Commit the parts, their sidecars, the pictures, the four specs and `assets.json` locally (the GLBs too).
- A creature that will not cut cleanly in 20 minutes: leave it, say why; the game draws its parts as grey stand-in
  boxes (logged `combat: <part> is not imported: a grey stand-in box`), never a glowing sphere. `use_enemies.py --check`
  then says `UYARI <part>: henuz parcalara bolunmedi ...` for each of its parts and still exits 0, so `Paketle.bat oyna`
  goes on (section 7); a creature cut only in part is an error (`HATA`, exit 2): cut it again or leave all of it uncut.

## 2. The import: only the named sets, the manifest guarded (the phase 1 round's findings)
The phase 1 round's full run of the setup rewrote `gen_manifest.json`: it dropped the townspeople (dot-files the scan
skips), moved hero buildings, rooms, kits and creatures that other tools had put in cooked folders into the never-cooked
`Gen/Meshes`, imported a bogus `model` from `tripo_enemies\_raw`, and gave the 17 chapter cards back the importer's
material in place of their 2K `MI_<id>_Card`. The setup now never does any of it (`docs/SETUP_SCRIPT.md`, "What a run
never does"), and this round uses **only its new mode for named sets**, guarded by a copy:
1. Close the editor. **Never open it in this round** (a normal editor start runs the full setup unless
   `SUNTURN_SETUP_DISABLE=1` is set) **and never run `run_blocking()` without its sets.**
2. The copy, from `C:\Sunturn`:
   ```
   New-Item -ItemType Directory -Force .render-scratch\round1 | Out-Null
   Copy-Item Sunturn\Content\Sunturn\Data\gen_manifest.json .render-scratch\round1\gen_manifest_before.json
   ```
3. The setup, hidden, under the watchdog, never `-log` (the one Unreal command of this round without
   `SUNTURN_SETUP_DISABLE=1`; `''` is one quote inside PowerShell's single quotes):
   ```
   Start-Process -WindowStyle Hidden -Wait -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking(sets=''combatfx,props,foes,kit'')" -unattended -nosplash -nosound'
   ```
   In `Saved\Logs\SunturnSetup.log` expect: `Sunturn setup 1.0.0 starting (force=False, engine 5.8.4, only the sets
   combatfx, foes, kit, props)`; `found N meshes and 0 sounds in ... (only meshes/combatfx, meshes/foes, meshes/kit,
   meshes/props); K to import`; one line per asset (`combatfx pk_fx_slash_arc: 1 textures (...), materials emit_slash
   (parent ..., emissive, EmissiveStrength 8.0)`, `props pk_prop_crate: ...`, `foes pk_foe_moth_body: ...`,
   `foes textures pk_foe_moth_body: NormalGL_... (compression ..., srgb False ...)`); **17 lines `foes emissive add
   <part>: opaque (EmissiveFactor black, EmissiveTexture white)`** (ruling 30; copy them all: if one says `no
   EmissiveFactor` or `EmissiveTexture unchanged`, the hit's flash will not show on that part); `enhancement materials not
   touched (a run of named sets)`; `Sunturn setup finished: ..., only the sets combatfx, foes, kit, props: N imported,
   M already in place (...)`; the last line `SunturnSetup: blocking run done, N imported, 0 failed`. No line may name
   `Gen/Meshes`, a card, a townsperson or a hero building.
4. **The guard** (plain Python: the engine's own `python.exe`, as `Paketle.bat` uses it, every path in full; never a
   bare `python`, whose Store alias opens a window; if that file is missing, `py -3` in its place):
   ```
   $PY = '<engine>\Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
   & $PY -I C:\Sunturn\tools\manifest_guard.py --before C:\Sunturn\.render-scratch\round1\gen_manifest_before.json --sets combatfx,props,foes,kit
   ```
   Exit 0 (`TAMAM ...`): copy its output into the report. **Exit 2 (`DUR ...`): stop the round.** Put the copy back
   (`Copy-Item C:\Sunturn\.render-scratch\round1\gen_manifest_before.json C:\Sunturn\Sunturn\Content\Sunturn\Data\gen_manifest.json`),
   report its lines and the setup's log, and do nothing further: an entry outside the named sets changed.
5. The three packaging guards, each exit 0, with the same `$PY` and full paths:
   ```
   & $PY -I C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_diorama\_tools\use_hero_buildings.py --check
   & $PY -I C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_npcs\_tools\use_npcs.py --check
   & $PY -I C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_enemies\_tools\use_enemies.py --check
   ```
   `use_enemies.py`: every one of the 17 parts in the manifest under `/Game/Sunturn/Gen/Foes/<id>/` and on disk. A
   creature you could not cut is its `UYARI` lines (exit 0: report them); a part that was cut but is not in place is a
   `HATA` line (exit 2: run the setup of step 3 again for it, then report).

## 3. Build
`Derle.bat`: 0 errors expected; report every warning. New in the shell: `Shell/SunturnProbeCombat.cpp` (the fight's
parts and glows, the HUD of ruling 22, the forge's panel, the death curtain, the gear's part of
`Saved/SunturnProgress.json` through a temp file and a rename), the per-part material instances of ruling 30
(`SunturnScenery.cpp` ApplyPartLook: `CreateDynamicMaterialInstance`, `EmissiveFactor`, `EmissiveStrength`,
`BaseColorFactor`), the controller of design 2 (F, R, Q, U, Left Shift for the dash, W up only; the pad's column; `EKeys::U`
is unverified in the facts), `-SunturnReplayStills`, the warm columns and the dungeon's house from the data.
From the repair after the review (no new engine name; every call one the shell already makes): the memory dungeon's own
look (`Content/Sunturn/Data/region_looks.json`: no sun, no sky, no moon key, a dark gold haze and grade, eased over 0.6 s
at its door; the street's backdrop cards hidden inside: `SunturnScenery.cpp` `SetStaticAssetsHidden` through
`SetVisibility`), the gear's save (read beside the progress before any write, at most every 2 s, at once at a lamp, the
forge, the bell, a charm, a keeper and the chapter's end and at a quit; a failed write waits 5 s doubling to 60), no
progress write at all in a replay run or after the combat test chapter (`"test_rig": true`), the stand-in boxes' tint
instances made once per slot, the niches and cracked floors drawn (grey boxes `pk_prop_niche`, `pk_prop_cracked_slab`
until their pieces exist), the gong her echo strikes (a button `"echo": true`), the help strip's slam and echo lines.
After stage 2b's merge: a swinging platform hangs on a rod (III's bell, IV's pendulum: `pk_prop_pendulum_rod`, a grey box
until its piece exists), the help strip's lines for the slow parry (IV) and the seal (V), a pogo bulb's light kept in its
glass while it swings (it was drawn half a metre to the other side).

## 4. The records (silent, each against its digest; the log ends `digest <a> expected <b> RESULT OK`)
One start per record: the launch line with its `-SunturnProbeFile=` set to the record's probe below (in place of the
launch line's `probe_feel`) and `-SunturnDemoReplay=<record>`. The four lab records are the lab's own strip's
(`probe_lab`, as `docs/handoff/reports/phase1__final.md` section 6 replays them): `FeelReplay::begin` refuses a record of
the default strip on any other collision, and `probe_feel` is chapter I now (101 segments against the lab's 55).

| record (`-SunturnDemoReplay=`) | probe (`-SunturnProbeFile=`) | digest |
|---|---|---|
| `feel_playthrough_A_replay.txt`, `..._B_...`, `..._goal_...`, `..._breath_...` | `probe_lab` | `d7c27cca8c3a693b`, `49e19c47460284cd`, `3b3a1a6e86e4e6de`, `a497135f402f0e0f` |
| `combat_lab_foes_replay.txt` | `probe_combat_lab` | `12b9f61ab39320b8` |
| `combat_lab_keeper_replay.txt` | `probe_combat_lab` | `edfb2726b63c6292` |
| `combat_lab_lokum_replay.txt` | `probe_combat_lab` | `3843236d0bfed623` |
| `combat_lab_forge_replay.txt` | `probe_combat_lab` | `ec66d89d7fe848a7` |
| `combat_lab_death_replay.txt` | `probe_combat_lab` | `53ecae4ea9175513` |
| `combat_lab_dungeon_replay.txt` | `probe_combat_lab` | `28f46c662a41fde6` |
| `chapter1_replay.txt` (chapter I, 124 s: the street, Dedenin Atölyesi, keeper I, the summit lamp) | `probe_feel` | `f0aec0be1b0e640f` |

Record B once more with `-SunturnDemoReplayKeys`, on `probe_lab` as above (0 key warnings). **Never
`-SunturnDemoReplayKeys` with a combat record** (a format-5 record replays through the lab only). A replay run neither
reads nor writes `Saved/SunturnProgress.json` (the director tells the game a replay was asked for before its first load):
its log has `gear: a replay run - the progress file is neither read nor written (the record's gear is played)` and no
`progress written:` or `gear saved:` line at all; report any. After each replay the file's SHA-256 is still the one of
section 0 (check after the last one). (The first combat record of the Linux suite is made on a test probe that is not in
`Content/Sunturn/Data`: it is not replayed here.)

## 5. The owner's seven stills (1600 × 900, silent, each looked at by you and described)
Each is a picture the replay takes after that many recorded steps (`-SunturnReplayStills=<step>:<name>,...`, non-shipping:
held and captured like a mark's, copied to `<name>.png` in the screenshot folder the log names; the log has one line
`-SunturnReplayStills: a still at step N as <name>.png` per still). Copy each into the report folder. One start per record.
The two list switches are written in double quotes (inside the launch line's single quotes, as `-ExecCmds="..."` is): the
engine's switch reader ends an unquoted value at its first comma, and both now read the whole value either way (the
repair after the review; before it, only the first item came through). **Check the log:** one
`-SunturnReplayStills: a still at step N as <name>.png` line per still (three for chapter I), and
`-SunturnMacroHandPose=idle,run,jump,strike: 4 still(s) of her grip`; fewer: stop and report the log's lines.

| start | stills |
|---|---|
| `-SunturnProbeFile=probe_feel -SunturnDemoReplay=chapter1_replay.txt -SunturnReplayStills="812:verify_wide_camera_jump,7412:verify_memory_dungeon,12896:verify_boss_duel_rework"` | three |
| `-SunturnProbeFile=probe_combat_lab -SunturnDemoReplay=combat_lab_foes_replay.txt -SunturnReplayStills="1300:verify_combat_slash_poise"` | one |
| `-SunturnProbeFile=probe_combat_lab -SunturnDemoReplay=combat_lab_forge_replay.txt -SunturnReplayStills="120:verify_forge_upgrade_ui"` | one |
| `-SunturnProbeFile=probe_combat_lab -SunturnDemoReplay=combat_lab_lokum_replay.txt -SunturnReplayStills="1302:verify_lokum_action"` | one |
| `-SunturnProbeFile=probe_feel -SunturnDemoReplay=chapter1_replay.txt -SunturnMacroHand -SunturnMacroHandPose="idle,run,jump,strike"` | `macro_hand_<moment>.png` × 4 → **`verify_hand_grip_macro.png`**: the four as one 2 × 2 sheet (keep the four beside it) |

Chapter I's three steps were found again on the new record (stage 2b's merge) by replaying it through the lab's loop,
as before: its street is the same run up to the dungeon's door (step 3978), so the jump is the same apex; 7412 and 12896
now fall in the new dungeon's guardian fight and in keeper I's (each frame drawn as a draft and looked at). If a still
misses its moment (say what it shows instead), the second choice: the wide jump at 628; the boss at 12988 (14090: its
smoke orbs over it, its health spent); the dungeon at 8300 (the guardian's leap, her sun crescent in the air) or 6360
(she rides the great movement's wheel up beside the high shelf); Lokum at 3140 (on his plate, holding the door open: take it
too if 1302 shows him sliding as it should, named `verify_lokum_plate`). Questions (the Linux replay's answer in brackets
where it has one):
- `verify_wide_camera_jump`: the apex of a full jump near chapter I's start (her feet 2.4 m over the street at x 28.5):
  is the ground under her in view; how tall is she in pixels (about 15 % of the frame's height is the aim: 15.4 % at the
  lab's 19 m); is any backdrop card's edge visible; are the foes ahead in the frame (the beetle at x 31.2; the balcony
  storey 6 m up at the frame's top right; Lokum behind her at the left; three help lines)?
- `verify_hand_grip_macro`: does the fist close round the shaft in all four; does the staff slide in the hand; are the
  wrists strained? Copy each `macro hand: <moment> (facing ..., her fist on the ... side ...)` line; if all four face
  right, take the same four once from record B on the lab's strip (`-SunturnProbeFile=probe_lab
  -SunturnDemoReplay=feel_playthrough_B_replay.txt -SunturnMacroHand -SunturnMacroHandPose="idle,run,jump,strike"`) and
  say whether any faces left.
- `verify_combat_slash_poise`: is the slash a crisp warm arc (never a neon bar); are the moth and the beetle made of
  their generated parts (or grey boxes: which); does the struck one flash white-gold (ruling 30); her pose?
- `verify_boss_duel_rework`: keeper I of its parts, its health and poise bars at the bottom centre, her flames and the
  energy top-left (ruling 22: nothing overlaps), both of them in the arena's frame (21 m), the gates up? (She strikes in
  the air at x 163.7, the keeper at 161.7 flashing white-gold, its health 0.57 and poise 0.72; her flames 4 of 5; Lokum at
  the arena's west end; one help line, F.)
- `verify_forge_upgrade_ui`: the forge's page: Turkish first and English under it, the wallet, the rows, legible at
  1600 × 900; only the Turkish and English letters and `· — … “ ”` (ruling 36: any other glyph is a bug)?
- `verify_memory_dungeon`: Dedenin Atölyesi, the grandfather's workshop (stage 2b: a diagonal climb from the benches
  to the loft) at its guardian's fight: she leaps over the Memory Guardian on the loft, 10.4 m up (its health 0.90), both
  in the arena's 21 m frame, its gates up, its bars at the bottom, the loft's lamp lit at the frame's left edge. The
  dungeon's own light (the repair after the review: `region_looks.json`'s "memory" over the street's sky, eased in over
  0.6 s at its door at step 3978, whole long before step 7412): no sun, no sky, no backdrop card, a dark gold haze; do
  her light and the lamps' lights carry the scene, are its storeys readable, is it too dark or too flat to play in? Does
  anything of the street show through (a card, the sky, the street's sunlight)? (No help line is due at this step.) Copy
  the log's `statics: bkd_... hidden (a region's own look)` lines (one per card of the street at the door in, `shown` at
  the door out) and `feel lab: region_looks.json: 1 region look(s)`. If it is too dark or too bright, say by how much; the
  numbers are first guesses in that file, and the director tunes them from your words.
- `verify_lokum_action`: at 1302 Lokum is mid-task: his shell sliding on (x 25, sent by her staff from behind it) past the
  beetle it has just struck (x 22.6, thrown up as it is flipped onto its back), his candle's flame trailing behind it;
  is the shell read as his, the trail as fire, the beetle as flipped? (On the plate, holding the door open: 3140, the
  plate at x 35 and the door at 38; the Linux replay of the record shows both moments.)

## 6. The log lines to copy (from the chapter I record's start and the foes record's)
- `part look: <asset>: N opaque slot(s) EmissiveFactor, EmissiveStrength, BaseColorFactor; ...` for one part of each
  creature (ruling 30: the hit's flash and the elders' tint go through these; a part with no `EmissiveFactor` among its
  vector parameters cannot flash: say which).
- Every `combat: <asset> is not imported: ...` line (after section 2 none should name a `pk_foe_`, `pk_keeper1_`,
  `pk_fx_` or `pk_prop_` asset, but `pk_prop_niche`, `pk_prop_cracked_slab` and `pk_prop_pendulum_rod`: the niches',
  cracked floors' and swinging platforms' pieces are not made yet, grey boxes until then; a creature you could not cut in
  section 1 is named too).
- From a replay start: `gear: a replay run - the progress file is neither read nor written ...` and no `progress written:`
  line (section 4). The combat lab's records are replays; were the combat lab ever started live, its log says
  `progress: a test rig ("test_rig": true) - nothing is written to Saved/SunturnProgress.json in this session`.
- `combat: she is in region 1 (dungeon_1), through house 0` (chapter I's dungeon opens from its first house; the house
  comes from the data, `seams[].dungeon`), and `combat: the Memory Bell of region 1 rang: ...`.
- Any `sound ... not found` warning. The music is silent on purpose (ruling 32: the retired music is unwired until its new
  theme); the fight's and the street's sounds play from existing files (no new sound in this build).

## 7. The owner's copy and a smoke test
`Paketle.bat oyna` (the director's mode; `Gen/Meshes` and the music parked and brought back as in every round): its
guard lines (the three `use_*.py --check`, `use_enemies.py` included: 0 errors; its `UYARI` lines for a creature not cut
yet are only warnings and the package goes on), the cook check (0 missing), the
container listing proof with the new rows **`Gen/Foes` (the 17 parts' folders), `Gen/CombatFx`, `Gen/Props`** > 0,
`Gen/Kit/pk_staff_r3` present; then one silent start of the installed Shipping exe, exit 0. In Shipping the pad's
rumble test page is gone (T was it; non-shipping keyboard only).

## 8. His saves back
His saves were copied in section 0, before the first start. At the end, delete what the round wrote in both `Saved`
folders (the progress, the settings, a `.tmp` beside them, the `SunturnFeel_*.txt` session records of live starts) and
put his back, byte for byte (compare the SHA-256 with section 0's); report both lists.

## 9. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list them as not done. A waiter on idle time may start them. The
capture proof above comes first.
1. One fight in the combat lab by hand: F (focus), R (wave), Q (Lokum), U (the forge at a lit lamp), Left Shift (the
   dash), W only up; the pad's column (design 2). Does the help strip show only the moment's lines?
2. Chapter I's memory dungeon entered from its house and left by its door.

## Report
The three Turkish lines; section 0 (his saves' hashes, what you moved); the parts pictures with your reading; the setup's lines, the guard's
output and the three checks; the build card; the records' table; the seven stills with your answers; the log lines;
the package's proof table; the saves; what of section 9 was done; every deviation. Leave nothing running except a
waiter you say you left.
