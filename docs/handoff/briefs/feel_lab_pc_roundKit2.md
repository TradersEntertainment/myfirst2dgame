# PC round brief Kit2: the kit's ground repaired (the rubble wall seen whole, her feet on the slabs, the strike marks)

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 for the director by the
engineer of the ground fix (progress `docs/handoff/reports/playkit__ground_fix_PROGRESS.md`). Modelled on
`feel_lab_pc_roundKit.md`; previous round `docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit/` (its REPORT, its stills
`kit_<x>.jpg`, its frame rate 101.5).
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). The zip follows `feel_lab_pc_roundK.md` section 5 as round Kit
was told to.
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundKit2/REPORT.md`, stills next to it. **Push the report as
soon as sections 2 to 4 are done**; the zip and the screen items follow in later pushes of the same file.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Geçen turda yolun altındaki duvar neredeyse siyah görünüyordu: duvarın önünde eski bir kutu duruyordu ve taşların
   çoğunu örtüyordu. Kutu artık çizilmiyor; taş duvar bütün olarak görünmeli. Yol taşları da kuralın yüksekliğine indi.
2. Vuruş yerlerindeki soluk kareler gitti; yerlerinde direğin kendi üstünde küçük, yıpranmış pirinç parıltıları var.
3. Sizden istenen: yeni zip gelince bir tur oynayın ve tek cümle yazın: "duvar ve yol bu sokağın taşı mı?"

**Three Turkish lines for the owner first** in your report (the zip's path and size, or why there is none; whether the
import, the build and the four replays were clean; whether the wall reads as one stone wall under the lamps).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations, the mock compile and the gate
are green; the four records replay byte for byte to the digests below. **No Unreal-side line changed** in this round
(`Shell/` and `Content/Python/` are untouched): the shell already places what the lab's data gives it.

## 1. What is new
| where | what |
|---|---|
| `Content/Sunturn/Data/probe_feel.json` | the strip's block under the kit's ground (x 52.4 to 93.0, its front face at z -0.80, which hid 82 % of the wall's rubble) and its lane skin moved out of `"statics"` into `"kit"."ground_stand_in"`: drawn only when a ground piece is missing (with the two cards). When the ground is complete `"kit"."ground_bed"` is drawn instead: the same block set back behind the wall (front at z -0.27) and under the slabs, dark (#24211E), seen only through the few gaps between stones. The top tiles stand 0.4 to 3.2 cm lower (their walking surface on the rule's lane top), the wall tiles 4 cm higher and laid closer (no open joints). Every piece names its **strike marks**; the old 12 cm pale patches of the posts and bollards moved into their stand-ins |
| `Sunturn/SourceAssets/meshes/kit/` | **23 changed GLBs**: the 21 top tiles (`pk_top_step*`, `pk_top_tread*`: single stone crowns more than 2.5 cm above the slab baked down), and two new wall tiles `pk_wall_garden_my_wn462` (the first, cut at the void's lip) and `pk_wall_garden_mx_w122` (the last, ending on its pier at x 93). `pk_wall_garden_mx_en301` is gone. 51 kit assets (was 50). All 51 sidecars rewritten (their source hash) |
| `Shell/Demo/st_feel_lab.*` (portable, compiled into the shell) | the ground's stand-in and bed, the strike marks (a flat worn-brass disc, 5 cm, `shape_sphere`, tint #9A7840, on the piece's own surface; the hung ones swing with their piece) |
No rule and no number of `feel.json` changed; the collision, the strike points and the four records' digests are unchanged.

## 2. Pull, import, build
1. Close the editor. Pull.
2. **The import, silent (no editor window)**, exactly as round Kit (`feel_lab_pc_roundKit.md` section 2.2, the hidden
   `UnrealEditor-Cmd.exe ... -run=pythonscript -script="import sunturn_setup; sunturn_setup.run_blocking()" -unattended
   -nosplash -nosound` under the watchdog, never `-log`). Expect in `Saved/Logs/SunturnSetup.log`:
   `found 158 meshes and <s> sounds in ...; 23 to import`, then for each of the 23 pieces its `kit piece pk_<id>: ...`,
   `kit textures pk_<id>: ...` and `mesh pk_<id> ...: imported as /Game/Sunturn/Gen/Kit/pk_<id>/...` lines. The **last
   line** must be exactly `... INFO  SunturnSetup: blocking run done, 23 imported, 0 failed`, the line before it
   `Sunturn setup finished: 158 meshes, <s> sounds, 0 errors (...)`. Any other last line: copy the log's last 40 lines
   and every `ERROR` line, and stop before the build. (If other assets changed on the PC since round Kit, N may be larger:
   say which.)
3. **The orphan.** The setup does not delete assets: `Sunturn/Content/Sunturn/Gen/Kit/pk_wall_garden_mx_en301/` stays on
   disk though nothing names it any more (it would only add 1.5 MB to the zip). With the editor closed, delete that one
   folder and say so.
4. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings** (`st_feel_lab.cpp` changed); report every one.
5. **Three** silent starts at the zone-2 start: `-SunturnShot=10 -SunturnShotName=Kit2_start_<n> -SunturnShotQuit`,
   n = 1, 2, 3. From each `Saved\Logs\Sunturn.log` copy every `feel lab:` line; expect, among them:
   `feel lab: kit: 134 of 134 pieces drawn as meshes; the ground complete (its cards and blocks hidden, its bed drawn)`,
   `feel lab: kit: 25 moving pieces drawn as meshes by the lab`,
   `feel lab: 42 backdrop cards behind the strip, 0 skipped`. No warning.
   **The frame rate is the median of the three** (give all three), beside round Kit's median **101.5** (106.6, 94.7,
   101.5) and round O's 118.1.

## 3. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys`. A `687493cdf1204f21` (17 marks,
events 137/137), B `e8476e68a6db4556` (19 marks, 95/95), goal `34c1bfed92fb8254` (8 marks, 50/50), the showpiece
`feel_playthrough_breath_replay.txt` `8425b391d40eb753` (29 marks, 128/128). A mismatch is a real fault: report the
first bad mark and the `replay event MISMATCH` lines around it; fix nothing.

## 4. Six stills beside the drafts (silent: the replays' own pictures at their marks)
Keep the replays' stills as JPEG q90. The drafts are `previews/feel_lab/kit_engine/frame_<x>.jpg` (draw_street: drawn,
not lit; **new this round: the ground is drawn with a depth test against the lab's boxes, as the engine draws it**: the
same draft before the fix, `frame_60_before_fix.jpg`, shows the dark block face with scattered stones that round Kit
saw). Put each still beside its draft in one picture `kit2_<x>.jpg` (engine left), and for x 60 also round Kit's
`kit_60.jpg` (the before):
| draft | the mark nearest to it (camera x on Linux) | record |
|---|---|---|
| `frame_52.jpg` | `sec13_coyote` (52.36) | A |
| `frame_54.jpg` | `sec14_buffer` (54.4) | A |
| `frame_60.jpg` | `g4_post6` (60.12) | goal |
| `frame_72.jpg` | `s3_answer_12` (72.19) | showpiece |
| `frame_79.jpg` | `s3_answer_16` (79.3) | showpiece |
| `frame_93.jpg` and `frame_95.3.jpg` | `s4_perfect_plant` (95.29; the east join at x 93 is 2.3 m left of the middle) | showpiece |
Also keep `b3_take_younger` (B, 58.1) and `b4_iron` (B, 59.1): the dark stretch at x 58 to 61.

### The questions the engine must answer
One plain line each, with the still's name where you saw it, and whether the draft agrees:
1. **The wall** (all six): under real light, is the wall under the lane **one continuous rubble wall** (stones and their
   joints, from the slabs down to the frame's bottom), or **still dark between the stones** (lit stones on a near-black
   ground)? Either way give **the mean brightness of the wall patch beside the lane's slabs** in `kit2_60`'s engine
   still (`g4_post6`): the rectangle of pixel columns 700 to 1000 and rows 800 to 920 of the 1920 x 1080 still (just
   under the slabs' front edge, between post 2 and post 3), as the mean of 0.2126 R + 0.7152 G + 0.0722 B over its sRGB
   values 0..255; the same rectangle of round Kit's still (`kit_60.jpg`'s engine third, scaled back to 1920 x 1080) for
   the before (round Kit reported 30.3 for its wall patch); and the mean of the lane's slab tops just above (columns 700
   to 900, rows 745 to 765: left of her feet) for scale. The director decides about a fill light from these numbers: give them even if
   the wall looks right. Are the wall tiles' joints (x 61.7, 71.0, 80.3 and 89.6) visible as lines or gaps?
2. **Her feet on the slabs** (`sec14_buffer`, `g4_post6`; crop her feet at full size, keep the crops): do her soles stand
   on the slabs' top (neither sunk into the stone nor floating above it)? The slabs now stand with their mean surface on
   the rule's lane (within 0.1 cm; single stones at most 2.5 cm above it).
3. **The strike marks** (`b3_take_younger`, `b4_iron`, `g4_post6`, one crop at full size around post 2 or 3 and a
   bollard): the pale 12 cm squares beside the lanterns, bars and crowns are gone. Do the small warm glints (5 cm, on the
   end of the bar, the front of the crown, the end of the bracket arm, the lantern's frame, the bollard cap's front edge,
   the bell, the board) read as **metal worn bright** on the piece itself, or as dots or squares floating beside it? Can
   you still find each strike point by eye in the dark stretch? A glint that sits off its piece: name the piece.
4. **The joins.** x 52.4 (`sec13_coyote`): the kit's wall now begins with the garden wall's own pier at the void's lip,
   across the void from the old card's coursed stone: a hard step or a wall's end? x 93 (`s4_perfect_plant`): the kit's
   wall ends on its pier against the card `bkd_serit_17`'s coursed stone: a hard step or a wall's end? Is there a dark
   slot, a hollow or a pale line at either?
5. Anything that looks **worse than round O's zip** (`Gundondu_0.1.0_978e0bf.zip`) anywhere in the stills: name it. This
   decides section 6.

## 5. Not this round
The fallback test (round Kit proved it; the ground's fallback now also brings the strip's block back, proved on Linux by
`kit_fallback`), the axes (proved in round Kit), the normal maps' flip (round Kit: none needed).

## 6. The owner's zip, only if nothing looks worse than round O's zip (silent)
If any answer of section 4 says worse than round O (the wall still dark, her feet sunk, glints floating as squares, a
join that breaks the picture), **make no zip**, say why, and leave round O's zip as the owner's.
Otherwise `feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7): `Gen/Meshes` and the 11 `mus_*` out and back (count
both sides), **`Gen/Backdrops` and `Gen/Kit` stay** (count the files in `Gen/Kit`: expect **51 meshes**, about 61
material instances and about 183 textures, with the orphan of 2.3 deleted), `Paketle.bat arkadas`, the proof table with
the rows **`Gen/Kit/pk_` > 0 (report the count)** and `/InterchangeAssets/gltf` > 0, **proved from the container
listing**; the zip's full path, size and build id; older zips renamed `GONDERME_...`. Smoke test as round S (the lab
opens at dusk, the posts are iron, the wall under the lane is stone). **The zip is for the owner's own eyes.**

## 7. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.
1. F1's frame-rate line at x 54 and x 72 beside round Kit's.
2. The new zip's first start from a fresh folder (Space, J, Esc). Delete the folder after the game has exited.

## 8. The report
`REPORT.md`: the three Turkish lines; the import's lines and its last line; the orphan; the build card; the three
starts' lines and the median frame rate; the four replays; section 4's stills, the five answers and the brightness
numbers; the zip with its proof table, or why there is none; what of section 7 was done and what waits; every
deviation. Leave nothing running except a waiter you say you left.
