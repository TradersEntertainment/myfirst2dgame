# PC round brief, the heroine's body (stage 2): she stands in the game as one posed skeletal mesh

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 for the director by the
engineer of body stage 2 (`docs/handoff/briefs/body_stage2_in_engine.md`; report `docs/handoff/reports/body__stage2_final.md`).
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). The import and the zip follow `docs/handoff/briefs/feel_lab_pc_roundK.md`
(sections 2.2 and 5) as round S did. Previous round: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit/` (its frame
rate, its replays, its import lines).
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundBody/REPORT.md`, stills next to it. **Push the report
as soon as sections 2 to 5 are done**; the zip and the screen items follow in later pushes of the same file.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Oyundaki beyaz kapsül kukla yerine sizin seçtiğiniz Lale (r3_e: pirinç ve deri, uzun turkuaz palto) geliyor: tek
   bir iskeletli beden, laboratuvarın her adımda hesapladığı duruşla oynatılıyor. Sırık, alevi ve kurdele aynı kalıyor.
2. Yardımcı onu motora alacak, oyunu derleyecek, önce iki fotoğrafla yönlerin doğru olduğunu kanıtlayacak (dik mi,
   sağa mı bakıyor, ayakları taşta mı), sonra dört kaydı oynatacak; hepsi ekranınıza, klavyenize dokunmadan.
3. Zip yalnızca o doğru görünürse hazırlanır. Sizden istenen: zip gelince bir tur oynayın ve tek cümle yazın:
   "bu kadın benim seçtiğim Lale mi, akşamda okunuyor mu?"

**Three Turkish lines for the owner first** in your report (whether the import, the build and the four replays were
clean; whether she stands upright facing right with her feet on the stone; the zip's path and size if one was made).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations (with the new `wear_tests`), the
mock compile, the editor setup's tests (83) and the gate (working-tree mode, see the final report) are green; the four
records replay byte for byte to the digests below, with her body worn and without it.

## 1. What is new
| where | what |
|---|---|
| `Sunturn/SourceAssets/bodies/body_r3_e.fbx`, `.glb`, `.asset.json` | **her body in two routes**: the FBX of her rig written by Blender with round 11's settings (4.1 MB: base colour and normal pictures embedded; no ORM) and the glTF exactly as the recipe exported it (3.2 MB: base colour, normal, ORM); one sidecar (cozykit-body/1). 80 bones (UE mannequin names), 57 026 triangles, 1.66 m, no skirt or braid bones yet (the animator's coat tails and ponytail come with a later export: nothing in the code depends on how many) |
| `Content/Python/sunturn_setup/` (`config.py`, `scan.py`, `importer.py`, `bodies.py` new, `manifest.py`, `runner.py`, `cards.py`: `set_body_normal_flip`) | `SourceAssets/bodies/<id>.*` imports as a **SkeletalMesh** into **`/Game/Sunturn/Gen/Body/<id>/`**; the routes are tried **in this order: fbx, then glb**, each an `AssetImportTask` with the project's default Interchange stack (no options; how rounds 7 and 11 made a SkeletalMesh from a skinned FBX); the first that leaves a SkeletalMesh wins. `gen_manifest.json` gains `"skeletal": {"body_r3_e": {"path", "route", "bones", "skeleton"}}` (only when a body is imported) |
| `Content/Sunturn/Data/body.json`, `Data/body/rest_r3_e.json` | which figure the game wears (tag `r3_e`, asset `body_r3_e`) and her rest file (a byte copy of the one Blender wrote) |
| `Shell/Demo/st_feel_lab.*`, `st_lab_wear.*` (new) | the lab wears her when her mesh is imported: her measures, and every step her solve, coat springs and braid; its world view hands the shell her pelvis and each bone's change from rest |
| `Shell/SunturnBody.*` (new), `SunturnDirector.*`, `SunturnProbe.h`, `SunturnProbeDemo.cpp`, `SunturnAssetLibrary.*`, `SunturnFrame.h` | one `UPoseableMeshComponent` posed every frame exactly as SunturnSkelTest's dump mode posed a mesh in round 11 (against the mesh's own parents); with her mesh imported the lab's capsules are not drawn, the pole, its flame and the ribbon are; without it the capsules as before, **and also when her mesh loads but cannot be posed** (no `pelvis` bone or none of the lab's names: the log says `not posable, the capsule figure`). The posed mesh ticks after the director (`AddTickPrerequisiteActor`), so the pose of a frame is shown in that frame. Two switches for this round only: `-SunturnBodyRest` (the unposed mesh, only her place from the lab) and `-SunturnBodyYaw=<deg>` (a turn of the whole mesh, if the import turned her) |
| `tools/version.py cook-check` | also checks the `"skeletal"` paths are cooked |
No rule and no number of `feel.json` changed; `probe_feel.json` is unchanged; the four records' digests are unchanged.

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import, silent (no editor window).** Never open the editor for it while the owner is at the PC (round O: the
   ticked `run()` writes only its header in a commandlet). Hidden, under the watchdog of `pc_silent_path.md`, never `-log`:
   ```
   Start-Process -WindowStyle Hidden -Wait -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound'
   ```
   The **last line** of `Saved/Logs/SunturnSetup.log` must be `... INFO  SunturnSetup: blocking run done, <N> imported, 0 failed`
   with N >= 1; the line before it `Sunturn setup finished: <m> meshes, <s> sounds, 0 errors, 1 skeletal (body_r3_e) (...)`.
   Copy, for the body, every line that starts with `body body_r3_e` or names `body_r3_e`. Expect, in this order:
   - `body body_r3_e: routes fbx (body_r3_e.fbx), glb (body_r3_e.glb) (tried in this order)`;
   - `body body_r3_e (bodies/body_r3_e): strategy fbx (new)`;
   - **`body body_r3_e: route fbx made a SkeletalMesh with <n> bones (/Game/Sunturn/Gen/Body/body_r3_e/...); skeleton ...; <k> textures (...), <m> materials (...); colour <yes|no>, normal <yes|no>, ORM <yes|no>...`**
     (`<n>`: 81 expected for the FBX route, her 80 bones plus the armature's own bone `rig`, as round 11 saw `lale_rig`;
     if the line says `bones unknown`, the Python call that counts them did not answer: the game's log gives the count,
     section 3), then `body body_r3_e: bone count <how>` and `body body_r3_e: in the folder: <classes>` (expect
     SkeletalMesh x1, Skeleton x1, PhysicsAsset x1, MaterialInstanceConstant, Texture2D);
   - `kit textures body_r3_e: NormalGL_... (compression ..., srgb False, flip_green <v>; wanted ..., flip_green True)` (her
     normal picture as data, the kit's rule). **Report the `flip_green` value logged for her NormalGL_ picture**: it is
     OpenGL-green, and for the kit the glTF translator flipped it; the FBX route may not (section 6, question 5);
   - `body body_r3_e (bodies/body_r3_e): imported as ... by route fbx`.
   **Report which route made the mesh and the bone count** (the brief's question). If the FBX route failed, the log
   says `strategy fbx failed: <why>` and the glb route follows: copy both. If neither made one: the setup's error line,
   and stop before section 3 (the game then draws the capsules; section 7 still runs).
   Report the parent material path of her material instance(s) and the line's `colour / normal / ORM` words (the FBX
   route carries base colour and normal only: **`ORM no` is expected for it and is a known weakness**, her roughness
   and metal then come from the importer's defaults, so her brass may not read as metal; the glb route also carries
   the ORM picture).
3. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**; report every one (text, file, line). Fix a compile error
   only with the smallest change and report it as a diff; do not change a number, a rule or a test.

## 3. The axes, proved with two stills (before anything else is judged)
Two silent replays of the showpiece, `-SunturnDemoReplay=feel_playthrough_breath_replay.txt`:
1. **The rest still**: with `-SunturnBodyRest` added. Keep its picture at the mark `s0_start` as `body_rest.jpg`.
   The mark `s0_start` is step 0 (the idle) and the reference `pcref_rest.jpg` is step 1 (`body_pcref --rest-step 1`;
   its "2.6 cm under the lane" is step 1's): her pelvis and the lab's camera may differ by up to one step's motion.
2. **The posed still**: without it (this is also section 4's showpiece replay). Keep its picture at the mark
   `s1_contact_2` as `body_128.jpg` (the first strike's contact, held: step 128, two steps after the contact of 126).
From each start's `Saved\Logs\Sunturn.log` copy every line beginning `feel lab: body` and `body:`. Expect:
`feel lab: body.json names r3_e (asset body_r3_e, rest file ...: 21615 bytes)`,
`feel lab: body: the lab wears r3_e (body_r3_e, 80 bones, skirt no, braid bones 0); her measures in the lab`,
`body: body_r3_e, mesh /Game/Sunturn/Gen/Body/body_r3_e/..., <n> bones (rig, root, pelvis, ...)`,
`body: mesh <n> bones, the lab names 80, 80 found; lab bones not in the mesh: none; mesh bones the lab does not name: rig (...)`,
and six reference-pose lines. If instead the log says `feel lab: body: body_r3_e not posable, the capsule figure (pass
O's measures)` (her mesh loaded but has no `pelvis` bone or none of the lab's names, e.g. a route renamed the joints),
the game drew the capsules: copy the `body: mesh ... found; lab bones not in the mesh: ...` line, **stop sections 3 and
6**, run 4, 5 and 7 and report; the director fixes the names. **The reference pose in component space must read, within 1 cm** (Unreal = 100 (x, -z, y)
of her rest file; the FBX's armature bone at the origin):
| bone | expected X, Y, Z (cm) |
|---|---|
| pelvis | 2.3, -0.3, 87.2 |
| head | 3.6, -0.3, 148.8 |
| thigh_l | 2.3, -11.3, 85.9 |
| thigh_r | 2.3, 10.1, 85.9 |
| hand_r | -2.2, 37.8, 96.8 |
| foot_l | -1.0, -25.0, 15.2 |
(Her up is +Z, her front +X, her left -Y.) Then put each still beside its reference, one picture each, engine left:
`body_rest_vs.jpg` = `body_rest.jpg` (cropped round her) | `previews/character/body/r3_e/pcref_rest.jpg`, and
`body_128_vs.jpg` = `body_128.jpg` (cropped round her) | `previews/character/body/r3_e/pcref_128.jpg` (and
`pcref_126.jpg`, the contact itself, for the shape). **The references are rendered in Blender with real depth** (Cycles,
her alone, the lab's camera of that step, a plain studio light; posed from the same numbers the game gets, by the
shell's own rule); the numbers written under them are the Unreal-axes place and change from rest of pelvis, head and
hand_r. The `_draft.jpg` pictures beside them are the draft tool's, **painter's order** (her picture pasted over the
street): not a depth test, do not judge her against the lane from them.
The rest still must show: **she stands upright** (head up), **facing +X** (screen right: her face and the coat's front
toward the right), in the A-pose of the unposed mesh, **her soles about 2.6 cm under the lane's top** (the lab's idle
pelvis is that much lower than her rest pelvis; under the stone's edge is right, floating is wrong). The posed still
must show the reference's long bow: her right hand forward high on the pole, the left arm thrown back, the trailing leg
long, **the pole's head at the lamp** (the flame there).
If she lies down, stands on her head, faces the camera or away (you see her front or back, not her side) or faces left,
**stop and report**: the axes are wrong and nothing else can be judged. If she is upright but turned about the vertical
by a clean angle (90, 180 or 270 degrees), one more pair of starts with `-SunturnBodyYaw=<the angle that turns her back>`
(positive turns her front from +X toward +Y, the camera's side being +Y) and report both; the director changes the code.
If the reference-pose numbers above differ by more than 1 cm but the stills look right, report the numbers and go on.

## 4. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys` (the showpiece's is section 3's
second start). A `687493cdf1204f21` (17 marks, events 137/137), B `e8476e68a6db4556` (19 marks, 95/95), goal
`34c1bfed92fb8254` (8 marks, 50/50), the showpiece `feel_playthrough_breath_replay.txt` `8425b391d40eb753` (29 marks,
128/128). A mismatch is a real fault: report the first bad mark and the `replay event MISMATCH` lines around it; fix
nothing. Also copy one `body: <n> bones written, <x> us per frame ...` line of each (round 11: about 10 us).

## 5. The frame rate
**Three** silent starts at the zone-2 start: `-SunturnShot=10 -SunturnShotName=Body_start_<n> -SunturnShotQuit`,
n = 1, 2, 3. The frame rate is **the median of the three** (give all three), beside round Kit's median **101.5**
(106.6, 94.7, 101.5). From each `Sunturn.log` copy the `feel lab: body` lines (as section 3).

## 6. Stills at the showpiece's marks beside the drafts (silent: the replay's own pictures)
From section 3's posed replay keep, as JPEG q90, the pictures at `s1_contact_2`, `s2_vault_bow`, `s2_bar`,
`s3_answer_12`, `s3_landing_10`. Beside each (engine left) its draft `previews/character/body/r3_e/marks/<mark>_draft.jpg`
(draw_breath.py with her body: **painter's order, not depth**) in one picture `body_<mark>.jpg`.

### The questions the engine must answer
One plain line each, with the still's name where you saw it:
1. **Does she read at the game's size against the dusk?** Give the **mean brightness of her figure's patch** (the pixels
   of her coat and body in `Body_start_1.jpg`, 0-255 sRGB, the mean of R, G, B) **beside the mean of the lit lane's patch
   next to her** (the stone under the lamp nearest her), and the same two numbers at `s3_answer_12`. The director decides
   from them whether she needs a fill light of her own (round 11 needed one: the sun is behind the play plane).
2. **Do coat and hair move or tear?** Her coat has no bones of its own yet (the recipe found no skirt on her): it moves
   with her legs and hips through the generator's skin. In the run, the vault and the landing (`s2_vault_bow`,
   `s3_landing_10`), does the coat fold with her legs, or tear, stretch into long spikes or show the legs through it?
   Does the ponytail ride the head?
3. **Do her hands meet the pole?** At `s1_contact_2` and `s2_bar`: is the right hand on the shaft (within a hand's
   width), and where is the left? (Linux: her arms fall short of the lab's grip by up to 5.6 cm in the strips.)
4. **Anything torn, flipped or popping**: a limb bent backwards, a hand turned inside out, vertices pulled away, the
   figure jumping between frames? Name the still. At `s2_bar` (the run's speed) also say whether `hand_r` **leads or
   trails the shaft** along the run (a frame's travel: the pose shown one frame late). The posed mesh's tick is ordered
   after the director's (`AddTickPrerequisiteActor`, new on a component), so it should do neither.
5. **Is her normal map the right way up?** In `s1_contact_2` and `s3_answer_12` (lit from the lamp above): do the coat's
   folds and the leather's seams look lit from above, or from below (the green channel the wrong way round)? If from
   below: close the game and run section 2's silent import line once more with the script
   `import sunturn_setup.cards as c; c.set_body_normal_flip(True)` in place of the setup's (hidden, under the watchdog;
   it logs `body normal maps: 1 set to flip_green_channel True` and saves), then take that one still again; report both.

## 7. A missing body falls back (one start, silent)
Close the editor. In `Content/Sunturn/Data/gen_manifest.json` rename the key `"body_r3_e"` **inside `"skeletal"`** to
`"body_r3_e_off"` (the key only, its object unchanged). One start: `-SunturnShot=10 -SunturnShotName=Body_fallback
-SunturnShotQuit`. Expect in `Sunturn.log`: `feel lab: body: body_r3_e is not imported (gen_manifest.json "skeletal"
does not list it): the capsule figure, pass O's measures`, and no `body: body_r3_e, mesh ...` line. The still must
show the pale capsule figure of before, its pole and flame. Put the key back (check with `git diff` that the file is
unchanged), and say so.

## 8. The owner's zip, as round S made it (silent) - **only if she looks right**
Only when section 3 proved the axes and section 6's questions 2 and 4 found nothing torn. Otherwise list it as not done
and why. `feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7): `Gen/Meshes` and the 11 `mus_*` out and back (count
both sides), **`Gen/Backdrops`, `Gen/Kit` and `Gen/Body` stay**, `Paketle.bat arkadas`; the cook check
(`SunturnCookCheck.txt`) must list 0 missing (it now also checks the `"skeletal"` path); the proof table with the new
row **`Gen/Body/body_r3_e` > 0 (report the count of its files: expect a SkeletalMesh, a Skeleton, a PhysicsAsset, her
material instance(s) and textures)**, proved from the container listing; the zip's full path, size and build id; older
zips renamed `GONDERME_...`. Smoke test as round S (the lab opens at dusk, she stands at the start, not the capsules).
**The zip is for the owner's own eyes.**

## 9. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.
1. F1's frame-rate line at x 54 and x 72 beside round Kit's.
2. A run, a jump and one strike on post 1's bar, captured every frame for half a second: does her body follow the
   motion without a pop, the coat fold, the hands stay on the pole?
3. The new zip's first start from a fresh folder (Space, J, Esc). Delete the folder after the game has exited.

## 10. The report
`REPORT.md`: the three Turkish lines; the import lines (route, bone count); the build card; section 3's verdict on the
axes with the two pictures and the reference-pose numbers; the four replays; the frame rate; section 6's stills and
four answers (with the brightness numbers); section 7's fallback; the zip with its proof table, or why not; what of
section 9 was done and what waits; every deviation. Leave nothing running except a waiter you say you left.
