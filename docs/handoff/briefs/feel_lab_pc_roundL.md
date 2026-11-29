# PC round brief, feel lab pass L: the living body (the mannequin's drawing replaced); the friends' zip again

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 by the pass L verifier.
Linux report: `docs/handoff/reports/feel_lab__L_final.md` (read only when a step needs it).
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its three rules, its launch line, its
watchdog, never `-log`). Previous round: `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md`.
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundL/REPORT.md`, stills next to it.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda kutu mankenin yerine "canlı beden" geldi: omurgası eğilen, ayakları yere basan, saçı örgülü, kırmızı atkılı
   bir kadın; sırığı elinde taşıyor, dururken nefes alıyor. Oyunun kuralları ve kayıtları değişmedi.
2. Yardımcı oyunu derleyecek, üç kaydı yeniden oynatacak, bedenin sekiz resmini bizim hesapladığımız resimlerle
   karşılaştıracak (motor aynı bedeni çiziyor mu, eksik ya da yerinden çıkmış parça var mı), kare hızını okuyacak ve zip'i
   yeniden hazırlayacak. Bunların hepsi ekranınıza, klavyenize ve hoparlörünüze dokunmadan yapılır. Elle çekilecek dört
   resim, on saniyelik ekran kaydı ve zip'in tuşla denenmesi ancak siz ekranın başında değilken yapılır.
3. Bilmeniz gereken: Linux'taki jüri bu bedene 10 üzerinden 7 verdi, 8 değil; beden henüz "bitti" sayılmıyor. Zip sizin
   kendi gözünüzle bakmanız için; arkadaşlara gidip gitmeyeceğine siz karar verin. Bir tur oynayıp tek cümle yazın:
   "yürürken, koşarken, zıplarken ona bakmak istiyor muyum?"

**Three Turkish lines for the owner first** in your report (the zip's path and size; whether the build and the replays
were clean; whether the engine draws the whole body, and what he should look at). If a part is missing or out of
place, say so in those lines.

**Status when this was written:** the Linux jury gave the body 7 of 10 in each of three rounds; the pass was held
to 8. **The director's word (2026-11-29): the round runs as written, and its zip is for the owner alone.**

**Nothing below has run in the engine.** Pass L changes only how she is drawn: a new portable file computes a
skeleton and hands the shell 40 shapes instead of 18; the shell itself gained two lines. Linux: the lab's suite in
five configurations, the mock compile and the whole gate are green; the three records replay to their old digests.

## 1. What is new

| File | |
|---|---|
| `Shell/Demo/st_lab_figure.h`, `.cpp` (new, portable; **never compiled by MSVC**) | the living body: skeleton, gait, planted feet, the air's poses, the pole in her hands, braid, scarf and coat on springs; 40 fixed parts |
| `Shell/Demo/st_feel_lab.h`, `.cpp` | the part types moved to the new header (`lab_max_parts` 24 -> 40); `step_figure`; the old drawing kept as `LabFigureStyle::Mannequin` (the shell never selects it) |
| `Shell/SunturnProbeDemo.cpp` (**unverified**) | `FeelTintKey`: two new lines, `LabTint::Dark` -> `"dark"`, `LabTint::Scarf` -> `"scarf"` |
| `Content/Sunturn/Data/probe_feel.json` | `"looks"` gained `"dark": "#4A423A"` (hair, boots) and `"scarf": "#922B2F"` |
| `docs/handoff/briefs/feel_lab_pc_roundL_stills_replay.txt` | step 4: record B with five more marks (not game data: you copy it in and delete it again) |
| `previews/feel_lab/motion/pc_reference_L.png` | step 4: what the engine should draw |
| `native/**`, `docs/**`, `previews/feel_lab/motion/**` | Linux side only |

The records, their digests and the strip's shapes did not change.

**Added by the director after the verifier (2026-11-29), all in the pull you get:**
- **Your round K2 values (run t8) are now the committed ones**, regenerated on Linux: `key_color` `[0.6, 0.75, 1]`,
  `sky_light_tint` `[0.75, 0.85, 1]`, the lane's top `#313D44` (17 statics), all four cards 1.1 nits. Do not edit the
  file. In step 2.3's still measure your patches P-lane, P-wall and P-house once more and give the three numbers
  beside run t8's (0.03, 0.04, 30.6): they should be the same within noise.
- **A dark plate behind the words at the top left** (your finding at the goal's end): `BuildFeelLabUi` draws one
  rounded rectangle before the title when a backdrop is present (**unverified**: eleven lines, no new engine call).
  Check it in step 3's goal replay: its last picture must show "Hepsi yandı" readable on the plate. Say how wide
  the plate is against the words (it is 904 pixels wide by guess: too wide, too narrow, right).
- **The coat's colour is open.** The engine's `looks.coat` is pale (`#C9C1B3`); our sheets paint the coat dark. In
  step 4, after the eight stills, make ONE more silent start at the zone-2 start with `"coat"` changed in your
  working copy only to `#7F8791` (a mid blue-grey), still `coat_trial.jpg`, then `git checkout` the file. Say in
  one line each, for the pale coat and the trial: can her arms and the coat's panels be told from her trunk and
  legs, and does her whole body still stand out from the street? Commit neither value.

**The zip of this round is for the owner's own eyes.** The jury held the body at 7, not 8; the pass is not
signed. Build the zip as written below, name it as before, and say in your Turkish lines that it is his to try
and not yet one to send on.

## 2. Pull, build
1. Close the editor. Pull. No asset changed: no import is needed (if the editor's setup runs anyway, let it finish).
2. `Sunturn\Derle.bat` (or `Build.bat SunturnEditor`, as in round K). Expected **0 errors, 0 warnings**. Report every
   error and warning (text, file, line). The likeliest place by far is `Shell/Demo/st_lab_figure.cpp` (3465 lines
   that only gcc and clang have seen: a narrowing conversion, a shadowed name, an unused local), then
   `st_lab_figure.h` and `st_feel_lab.h`. Fix a compile error only with the smallest change and report it as a
   diff; do not change a number, a rule or a test.
3. One silent start at the zone-2 start: `-SunturnShot=10 -SunturnShotName=L_start -SunturnShotQuit`. Copy from
   `Saved\Logs\Sunturn.log` every line starting `feel lab:` (expect the cards' line as in round K2 and no new
   line) and any `bad tint colour` warning. Keep the still as `body_start.jpg` and the report
   `Saved\SunturnDiagnostics-L_start.txt` for step 5.

## 3. The three replays against their digests (silent)
`-SunturnDemoReplay=<record>`, never with `-SunturnDemoReplayKeys` (round J-2's runs (a), (c) and (e)):
- A (`feel_playthrough_A_replay.txt`): `loaded ... 5564 steps, 17 marks, 137 events, 5 retunes`; ends
  `digest 687493cdf1204f21 expected 687493cdf1204f21 RESULT OK`.
- B (`feel_playthrough_B_replay.txt`): `4122 steps, 19 marks, 60 events, 0 retunes`; ends `events 95/95 matched,
  digest e8476e68a6db4556 expected e8476e68a6db4556 RESULT OK`.
- Goal (`feel_playthrough_goal_replay.txt`): `2974 steps, 8 marks, 36 events, 0 retunes`; ends `events 50/50
  matched, digest 34c1bfed92fb8254 expected 34c1bfed92fb8254 RESULT OK`.
The marks are those listed in `feel_lab_pc_roundJ2.md`, section 3. The drawing is not part of any digest, so a
mismatch is a real fault: report the first bad mark and the `replay event MISMATCH` lines around it; fix nothing.

## 4. Does the engine draw the same body? Eight exact stills (silent)
A replay stands still for 1.5 s on each of its marks and writes `replay_<nn>_<mark>.png`. The stills record is
record B with five more marks on the moments we want; Linux replays it in five configurations (`marks 24 OK`,
`events 95/95`, the same end digest) and drew the figure on exactly those steps.
1. Move older `replay_*.png` out of the screenshot folder. Copy
   `docs\handoff\briefs\feel_lab_pc_roundL_stills_replay.txt` into `Sunturn\Content\Sunturn\Data\`.
2. Silent line with `-SunturnDemoReplay=feel_lab_pc_roundL_stills_replay.txt`. Expected: `loaded ... 4122 steps,
   24 marks, 60 events, 0 retunes`; ends `events 95/95 matched, digest e8476e68a6db4556 expected e8476e68a6db4556
   RESULT OK`. The new marks: `l1_run f0b72c4f67ac2458`, `l2_apex 6f99d103c73a642f`, `l3_plant 43c37c31228fff7c`,
   `l4_spring 11ee8420650496a5`, `l5_landing 847b630713307640`.
3. **Delete the copied record from `Data` again** (it must not be in the zip and must not be committed).
4. Keep these eight as JPEG q90, `body_<nn>_<mark>.jpg`, each beside its panel of
   `previews/feel_lab/motion/pc_reference_L.png` (rows B and C; row A shows the same four kinds of moment as the
   motion sheets draw them: `new_4.png` cell 5, `new_1.png` cell 75, `new_3.png` cells 54 and 61):

| still | lab step | the moment | panel |
|---|---:|---|---|
| `replay_00_b0_start.png` | 0 | standing as she spawns, the staff beside her | B1 |
| `replay_03_l1_run.png` | 198 | at a run | B2 |
| `replay_04_l2_apex.png` | 234 | the apex of a running jump | B3 |
| `replay_07_l5_landing.png` | 323 | the landing | B4 |
| `replay_02_b2_bounce_give.png` | 104 | the wheel of the pole after a strike | C1 |
| `replay_05_l3_plant.png` | 250 | the pole planted, its butt on the bollard's top | C2 |
| `replay_06_l4_spring.png` | 270 | the spring off the pole, feet first | C3 |
| `replay_08_b3_take_younger.png` | 344 | the fold after the landing | C4 |

The reference is a straight side view, flat and unlit (its pale discs at her feet are dust); the engine's camera
has perspective and the scene is lit at dusk. The same shapes in the same places is the question, not the same
pixels. Answer per still, one line each:
- **Is she the new body** (braid, red scarf, coat panels, dark boots, a nose), not the blocky mannequin?
- **Is every part there?** Name a missing one by the legend's numbers at the bottom of the reference (40 parts).
- **Is any part out of place:** detached, left at another spot (the world's origin, her feet), turned the wrong
  way, the wrong size, or the wrong shape (a box where the reference has a stretched sphere)?
- **The pole:** in her hands, one piece with its hood and two sleeves; at `l3_plant` its butt on the bollard.
- **Colours:** hair, braid and boots dark, the scarf and the braid's tie red. If they come out cream, the shell did
  not find `"dark"` / `"scarf"` in `"looks"`: say so. The coat is **pale** in the engine (`#C9C1B3`) and dark in
  our sheets: that difference is expected. Say whether her arms and the coat's panels can be told from her trunk
  and legs, and whether the dark hair reads against the street.
- **Shadows** of her parts on the lane: there, whole? Anything black or untextured?

## 5. The frame rate and the part count (silent)
From `Saved\SunturnDiagnostics-L_start.txt` (step 2.3): the `fps:` line with its viewport, and the line under
`== scenery ==`. Expected there: **72 props** (her 40 parts and zone 2's 32); before pass L it was 50. If one of
round K2's `SunturnDiagnostics-<tag>.txt` files from the same start is still on the PC, give both pairs of lines
side by side: that is the cost of 22 more shadow-casting parts. (An off-screen number: provisional, like the
brightness ones.)

## 6. The friends' zip, as round K made it (the silent part)
`feel_lab_pc_roundK.md` section 5, steps 1 to 4, 6 and 7: `Gen/Meshes` and the 11 `mus_*` out (count both sides),
`Gen/Backdrops` stays, `Paketle.bat arkadas` (BASARILI, 0 errors, 0 warnings; the cook, stage and BuildCookRun
times), back (count again), the proof table from the container listings, the zip's full path, size (MB and bytes)
and build id, older zips renamed `GONDERME_...`. Plus:
- before packaging, `git status` shows nothing under `Content/Sunturn/Data` (the stills record is gone,
  `probe_feel.json` is the committed one);
- check in the loose data files that `probe_feel.json` has `"dark"` and `"scarf"` in `"looks"`;
- if the packaged exe honours the silent line (the same switches without `-game` and the project path), one still
  of its start with `-SunturnShot=10 -SunturnShotName=zip_L -SunturnShotQuit`: she must be the new body. If you
  are not sure it stays hidden, do not try: it waits for step 7.

## 7. Needs the screen (waits for rule 2 of the silent path; keys only under rule 1)
Do these only when rule 2 is met; otherwise list them in your report as not done.
1. **The zip's smoke test** (round K, section 5 step 5): a fresh folder, a start with no arguments: the lab opens
   in zone 2 at dusk with the street, **she is the new body**, Space jumps, J strikes, Esc quits; `OKU_BENI.txt` and
   `THIRD_PARTY.txt` as before; delete the test folder.
2. **Four stills by hand:** `Sunturn\Hisset.bat` (zone 2), F1 off (it draws a box round her): standing (touch
   nothing for 3 s), at a run (hold D two seconds), the apex of a running jump (Space while running), the landing;
   `hand_<moment>.jpg`, each beside row A of the reference. If you capture with F9: its notice box covers the
   middle of the screen from 0.5 s after an F9 for ten seconds, so one F9 per pass. Then by eye, one line each: at
   rest, do you see her breathe and shift her weight; in a turn at a run (D, then A) and in an about-face out of
   a stand (tap A), do her feet look planted or do they spin on the spot; do her arms and the pole move with her
   stride at a run?
3. **The frame-rate line:** F1 at x 54, as in round K (139 fps at 2560x1440).
4. **A ten-second screen recording**, only if the PC already has a way to record the screen (install nothing; name
   what you used): stand two seconds, run right, a running jump, a turn at a run, a stop, one strike (J). Keep it
   next to the report as `body_L_10s.mp4` (or as the tool names it); over 20 MB do not commit it, give its full
   path. No such way: say so.
5. One on-screen still beside `body_start.jpg` at the same settings (the pair the silent path still lacks).

## 8. The report
`REPORT.md`: the three Turkish lines; the build card; the `feel lab:` lines; the three replays; the eight stills
with their lines; the frame rate and the props line; the zip steps with the proof table; which look values
`probe_feel.json` had; what of section 7 was done and what waits; every deviation from this brief. Leave nothing
running.
