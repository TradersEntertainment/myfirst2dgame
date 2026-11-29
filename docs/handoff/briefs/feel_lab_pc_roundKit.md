# PC round brief, the play line from generated pieces (stage 2): the pieces stand in the game

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 for the director by the
engineer of stage 2 (`docs/handoff/briefs/play_line_kit_engine.md`; report `docs/handoff/reports/playkit__engine_final.md`).
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). The import and the zip follow `docs/handoff/briefs/feel_lab_pc_roundK.md`
(sections 2.2 and 5) as round S did. Previous round: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundO/` (its frame
rate, its replays) and round S (`feel_lab_roundS/`, its stills `strip_S_*.jpg`).
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundKit/REPORT.md`, stills next to it. **Push the report
as soon as sections 2 to 4 are done**; the zip and the screen items follow in later pushes of the same file.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Oyun çizgisindeki her demir şey (lamba direkleri, fenerler, babalıklar, çanlar, tabelalar, kapı lambaları) ve
   yürüdüğü taş zemin artık elimizdeki üretilmiş parçalardan; beyaz çubuklar ve kutular yalnızca bir parça eksikse
   yedek olarak görünür. Çan yeşil pastan eski koyu bronza boyandı; vurulan direk ve babalık titriyor.
2. Yardımcı parçaları içeri alacak, oyunu derleyecek, dört kaydı oynatacak, dört yerde fotoğraf çekip taslaklarımızla
   yan yana koyacak ve zip'i yeniden hazırlayacak. Hepsi ekranınıza, klavyenize, hoparlörünüze dokunmadan yapılır.
3. Sizden istenen: yeni zip gelince bir tur oynayın ve tek cümle yazın: "direkler ve taş bu sokağın mı, yapıştırılmış mı?"

**Three Turkish lines for the owner first** in your report (the zip's path and size; whether the import, the build and
the four replays were clean; whether the lamps and the stones read as one lit street).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations, the mock compile and the gate
(working-tree mode, see the final report) are green; the four records replay byte for byte to the digests below.

## 1. What is new
| where | what |
|---|---|
| `Sunturn/SourceAssets/meshes/kit/pk_*.glb` (+ `.asset.json`) | **50 new meshes**, set `kit`, profile `kit`: 23 iron pieces (posts, lanterns, bollards, the bell, gallows, boards, sign posts, door lamps) and 27 ground tiles (the garden wall's rubble, the stair's treads; mirrored / turned / cut variants baked as their own files). LIT: one or two slots each (`opaque_iron`, `opaque_bracket`, `opaque_bronze`, `opaque_sign`, `opaque_lantern`, `opaque_stone`), base colour + normal + metallic-roughness pictures (1024 px), **no emissive**. Each under 8 MB (largest about 3 MB). |
| `Content/Python/sunturn_setup/config.py`, `importer.py`, `manifest.py`, `cards.py`, `runner.py`, `__init__.py` | the set `kit` imports into **`/Game/Sunturn/Gen/Kit/<id>/`** (not `Meshes`), and two log lines per piece: `kit piece pk_<...>: N textures (...), materials opaque_<...> (parent ...); lit (...)` and `kit textures pk_<...>: NormalGL_... (compression .., srgb .., flip_green ..; wanted ...), ORM_... (...)` (the normal and ORM pictures' sRGB is cleared and saved; compression and the green flip are read back, not set). **New entry point `sunturn_setup.run_blocking()`**: the same import start to end in one call, for the command-line commandlet that never ticks (round O imported nothing that way). Console fallback `cards.set_kit_normal_flip(True/False)` |
| `Content/Sunturn/Data/probe_feel.json` | a new `"kit"` section (every piece, its origin, its strike point, its pale stand-in); the iron's pale shapes moved from `"statics"` into the pieces' stand-ins; the 8.9 m sign gallows is gone |
| `Content/Sunturn/Data/assets.json` | the 50 `pk_*` entries |
| `Shell/SunturnProbeDemo.cpp`, `SunturnProbe.h`, `SunturnDirectorDemo.cpp` | a static or moving part that names a piece is drawn with that mesh at unit scale, no tint; else the pale shape; a glow may carry an angle (a spark's streak) |
| `Shell/Demo/st_feel_lab.*`, `st_breath_show.*`, `st_lab_figure.h` | the kit's data, the stand-ins, the posts' ring and the bollards' jolt, the sparks as one long quad (also the sphere fallback without the glow material, turned along the spark); **the ground is all or nothing**: one wall or top tile missing and none of its tiles is drawn (the two cards alone) |
No rule and no number of `feel.json` changed; the four records' digests are unchanged.

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import, silent (no editor window).** Never open the editor for it while the owner is at the PC (round O: the
   ticked `run()` writes only its header in a commandlet). Hidden, under the watchdog of `pc_silent_path.md`, never `-log`:
   ```
   Start-Process -WindowStyle Hidden -Wait -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended -nosplash -nosound'
   ```
   It may take several minutes (50 kit pieces and whatever else changed). The **last line** of
   `Saved/Logs/SunturnSetup.log` must be exactly `... INFO  SunturnSetup: blocking run done, <N> imported, 0 failed`
   with N >= 50; the line before it is the usual `Sunturn setup finished: <m> meshes, <s> sounds, 0 errors (...)`.
   A `WARN` last line (`..., <M> failed (<e> setup errors)`) or any other last line: copy the log's last 40 lines and
   every `ERROR` line, and stop before the build. Also expect: `blocking run: no editor tick; ...`; `found ... meshes`
   with **50 more** than last time and `50 to import` (or more if other assets changed); for each piece
   `kit piece pk_<id>: <n> textures (...), materials opaque_<...> (parent /InterchangeAssets/gltf/...); lit ...`,
   `kit textures pk_<id>: ...` and `mesh pk_<id> ...: imported as /Game/Sunturn/Gen/Kit/pk_<id>/...`. Copy the lines of
   `pk_post_full_a`, `pk_bell`, `pk_lantern_a` and `pk_wall_garden_my`, and the count of the others. A post should
   report 6 textures and 2 materials, a lantern 3 and 1. Report the parent material path (Epic's glTF material: it is
   what makes the pieces lit). A failed piece: copy its error, go on.
   **The data textures** (from `kit textures pk_post_full_a:`): each `NormalGL_...` should read `compression
   TC_NORMALMAP, srgb False, flip_green True` and each `ORM_...` `srgb False` with `TC_MASKS` (or `TC_DEFAULT`,
   acceptable). The setup sets only sRGB; the rest is what Epic's glTF importer chose: report the values as read. If a
   normal map is not `TC_NORMALMAP`, say so and go on (section 3 judges whether it shows).
3. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**; report every one (text, file, line). Fix a compile error
   only with the smallest change and report it as a diff; do not change a number, a rule or a test.
4. **Three** silent starts at the zone-2 start: `-SunturnShot=10 -SunturnShotName=Kit_start_<n> -SunturnShotQuit`,
   n = 1, 2, 3. From each `Saved\Logs\Sunturn.log` copy every `feel lab:` line; expect, among them:
   `feel lab: kit: 134 of 134 pieces drawn as meshes; the ground complete (its cards hidden)`,
   `feel lab: kit: 25 moving pieces drawn as meshes by the lab`, and
   `feel lab: 42 backdrop cards behind the strip, 0 skipped` (two fewer than before: `bkd_serit_16` and `bkd_serit_26`,
   the wall and the top the kit's ground replaces). **The frame rate is the median of the three** (give all three),
   beside round O's median **118.1** (118.1, 120.4, 117.4).

## 3. The axes, proved with one still (before anything else is judged)
`Kit_start_1.jpg` shows post 1 (x 54) at the left of the frame. It must show: **the lamp post standing up** (its foot on
the lane, its finial on top), **its bracket arm reaching toward +X** (screen right), **its foot on the lane's stone**
(not floating, not sunk past its plinth). If the post lies down, stands on its head, faces sideways (you see it edge-on,
very thin) or its arm points left, stop and report: the glTF-to-Unreal axes are wrong and nothing else can be judged.
(Stage 1 wrote: scene (x, y, z) = (glTF x, glTF y, -glTF z); Unreal = 100 (x, -z, y) of the scene.)

**The normal maps, from the same still.** Crop `Kit_start_1.jpg` at full size around post 1's foot and the lane under
its lit lamp (keep it as `Kit_normals_crop.jpg`): the rounded stones of the wall and the slabs should be **lit on their
upper faces** (the lamp above, the dusk sky above). If they read as lit from below (dark tops, bright undersides, the
relief "inverted"), the GL normal maps' green channel is the wrong way round: one silent commandlet start with
`-script="import sunturn_setup.cards as c; c.set_kit_normal_flip(<the opposite of the flip_green the log read>)"`
(it logs `kit normal maps: <n> set to flip_green_channel <True|False>`), then one more start for a new crop. Report both.

## 4. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys`. A `687493cdf1204f21` (17 marks,
events 137/137), B `e8476e68a6db4556` (19 marks, 95/95), goal `34c1bfed92fb8254` (8 marks, 50/50), the showpiece
`feel_playthrough_breath_replay.txt` `8425b391d40eb753` (29 marks, 128/128). A mismatch is a real fault: report the
first bad mark and the `replay event MISMATCH` lines around it; fix nothing.

## 5. Four stills beside stage 1's drafts (silent: the replays' own pictures at their marks)
Keep the replays' stills as JPEG q90. The drafts are `previews/feel_lab/kit/frame_<x>_ground.jpg` (stage 1, Cycles over
the street's cards, from the uncut layout: **drafts, not the game**) and `previews/feel_lab/kit_engine/frame_<x>.png`
(stage 2's draw_street: the iron from stage 1's renders of the pieces; **the ground drawn from the kit's own GLBs**,
every triangle filled with its colour picture's colour at the dusk response round K2 measured, shaded by a fixed light:
drawn, not lit; the two cards the ground covers, `bkd_serit_16` and `bkd_serit_26`, hidden as the engine hides them; the
door lamps behind the lane's back card). `frame_93.png` is the east join; `K5.jpg` and `K7.jpg` are two strikes as
sheets. Put each still beside its two drafts in one picture `kit_<x>.jpg` (engine left):
| draft x | the mark nearest to it (camera x on Linux) | record |
|---|---|---|
| 54 | `sec14_buffer` (54.4) | A |
| 60 | `g4_post6` (60.1) | goal |
| 72 | `s3_answer_12` (72.2) | showpiece |
| 79 | `s3_answer_16` (79.3) | showpiece |
Also keep `b3_take_younger` (B, 58.1) and `b4_iron` (B, 59.1): the dark stretch at x 58 to 61.

### The questions the engine must answer
One plain line each, with the still's name where you saw it, and whether the draft agrees:
1. **The lit lamps** (x 54, 60): does a lit lamp show its flame through the lantern's frame, and is there **no white
   box** (the old glass box) anywhere? Is the lantern's frame dark iron with the flame inside, or does the flame float
   in front of it?
2. **Do the lamps light the iron and the stones?** Beside a lit lamp, is the post's shaft and the lane's stone under it
   warmer and brighter than the same things beside an unlit one? (The lamps' point lights have shadows off, as before.)
3. **The ground** (all four): does the wall under the lane read as one rubble wall of stone, or as tiles with seams
   (vertical joints every 9.7 m, at x 62.1, 71.8, 81.5 and 91.2; the tile at x 57.3 begins at 52.4)? **The drafts show
   a narrow gap at each of those joins** (the tiles' own rubble edges do not meet; the strip's block shows through): is
   there a gap or a dark line there in the engine? Does the lane's top read as worn slabs? Is there a pale card or a flat
   dark band showing through the stones anywhere between x 52.4 and 93?
4. **The strike points in the dark stretch** (`b3_take_younger`, `b4_iron`, `g4_post6`): can you find each post's bar,
   crown and bracket and the bollards' tops by eye at the game's size, against the dark stair? (The small pale squares
   on them are the lab's polished patches; they stay.)
5. **Sparks** (the showpiece's `s1_contact_2`, `s1_contact_8`, `s3_bollard_hit_2`, `s2_bar`): do they draw as short
   streaks along their flight, or as dots / pairs of discs?
6. **The bell** (x 60: the bell at 62.3; x 72: the high bell at 70): dark old bronze, or green?
7. **The joins**: x 52.4 (`sec14_buffer`: the void's east lip; the cards' stone left, the kit's right) and x 93 (east:
   the kit's rubble wall, now cut along a straight line at x 93.0, against the card `bkd_serit_17`'s coursed stone and
   the top card `bkd_serit_27`; the draft `frame_93.png` shows a sharp change of stone there). Not in the replays'
   stills: if any replay still shows x 90 to 96, look there; otherwise one silent still at the east end if the shell
   offers one, else list it as not seen. A visible step or line?

## 6. A missing mesh falls back (one start, silent)
Close the editor. In `Content/Sunturn/Data/gen_manifest.json` rename the key `"pk_post_full_c"` to
`"pk_post_full_c_off"` (the key only, its object unchanged). One start: `-SunturnShot=10 -SunturnShotName=Kit_fallback
-SunturnShotQuit`. Expect in `Sunturn.log`: `feel lab: kit: 133 of 134 pieces drawn as meshes; ...` and `feel lab:
kit: not imported, drawn as the pale shapes: pk_post_full_c`, `... 24 moving pieces ...`. The still must show post 1
(x 54) as the pale shapes of before (a shaft, a cross-bar, a sphere, an arm) and every other piece as before. Put the
key back (check with `git diff` that the file is unchanged), and say so.

## 7. The owner's zip, as round S made it (silent)
`feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7): `Gen/Meshes` and the 11 `mus_*` out and back (count both
sides), **`Gen/Backdrops` and `Gen/Kit` stay** (count the files in `Gen/Kit`: expect 50 meshes, 61 material
instances and 183 textures), `Paketle.bat arkadas`, the proof table with the new rows **`Gen/Kit/pk_` > 0 (report
the count)** and `/InterchangeAssets/gltf` > 0, proved from the container listing; the zip's full path, size (expect
about 80 MB more than round O's) and build id; older zips renamed `GONDERME_...`. Smoke test as round S (the lab opens
at dusk, the posts are iron, the lane is stone). **The zip is for the owner's own eyes.**

## 8. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.
1. F1's frame-rate line at x 54 and x 72 (all pieces in view) beside round O's.
2. One strike on post 1's bar and one on bollard 1: in a capture every frame for a quarter of a second, does the post's
   top ring (a few millimetres: maybe not visible) and the bollard jolt (2 cm)?
3. The new zip's first start from a fresh folder (Space, J, Esc). Delete the folder after the game has exited.

## 9. The report
`REPORT.md`: the three Turkish lines; the import lines; the build card; the three starts' lines and the median frame
rate; section 3's verdict on the axes; the four replays; section 5's stills and seven answers; section 6's fallback;
the zip with its proof table; what of section 8 was done and what waits; every deviation. Leave nothing running except a
waiter you say you left.
