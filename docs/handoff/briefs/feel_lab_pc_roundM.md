# PC round brief, feel lab pass M: one breath (chained strikes), the pole vault, the ember ribbon

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 by the director.
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). Previous round: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundS/`.
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundM/REPORT.md`, stills next to it. **Push the report
as soon as sections 2 to 5 are done** (the director waits on that file); the zip and the screen items follow in
later pushes of the same file.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda oyuna "tek nefes" geldi: yere değmeden art arda fenere, tabelaya, çana, babaya vurdukça sırığın
   ucundaki kor arkanda bir ışık şeridi bırakır; şerit her vuruşta uzar, yere inince dağılır. Bir de sırıkla
   atlama var: koşarken S+J.
2. Yardımcı oyunu derleyecek, dört kaydı yeniden oynatacak, yeni ışıkların motorda nasıl göründüğüne bakacak ve
   zip'i yeniden hazırlayacak. Hepsi ekranınıza, klavyenize, hoparlörünüze dokunmadan yapılır.
3. Bilmeniz gereken: Linux'taki jüri bu tura 10 üzerinden 7 verdi (ışıksız hâline 4), 8 değil. Sokağın en doğu
   ucu (sırıkla atlanan boşluk) henüz çıplak kutu; taşı ve arkası sıradaki adımda geliyor. Zip yine yalnızca sizin
   bakmanız için.

**Three Turkish lines for the owner first** in your report (the zip's path and size; whether the build and the four
replays were clean; whether the ribbon reads as a ribbon in the engine, and what he should try: "koşarken zıpla,
havadayken J ile vur, yere değmeden bir sonrakine vur; koşarken S+J sırıkla atlama").

**Nothing below has run in the engine.** Linux: the core's suite in six configurations (397 tests), the lab's suite
in five, the mock compile and the whole gate are green; four records replay byte for byte.

## 1. What is new (commit "Feel lab pass M")

| File | |
|---|---|
| `Core/st_breath.h`, `.cpp` (**new; never compiled by MSVC**) | the breath: links, the bridged landing, the run cap that grows, the place's answers |
| `Core/st_strike.h`, `.cpp`, `st_strike_events.h`, `st_feedback.cpp`, `st_feel.h`, `.cpp` | the vault as a strike phase; 17 new numbers read from `feel.json` |
| `Shell/Demo/st_breath_show.h`, `.cpp` (**new; never compiled by MSVC**) | presentation only: the ribbon's motes, sparks, pigeons, the exhale's flash, the lamps' swell |
| `Shell/Demo/st_feel_lab.h`, `.cpp`, `st_lab_figure.h`, `.cpp` | the lab steps the breath and the show; her body under the breath (heat, the vault's poses, the exhale); `lab_max_glows` 64 -> 256, `lab_max_world_parts` 64 -> 96 |
| `Content/Sunturn/Data/feel.json`, `probe_feel.json`, four `feel_playthrough_*_replay.txt` | data; the strip is 10 m longer at its east end (a 3.0 m vault gap at x 97.5), five more iron points at x 76.8 to 80.8 |
| `Shell/SunturnProbeDemo.cpp` | **not changed**: it draws whatever `world_view` hands it (parts, glow quads, lights) |

No asset changed: **no import**. `feel.json`'s record line is now `8ad66e329df63af0`.

## 2. Pull, build
1. Close the editor. Pull. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**; report every one (text, file,
   line). The likeliest places: `Shell/Demo/st_breath_show.cpp` (524 lines) and `Core/st_breath.cpp` (326 lines),
   then the additions in `st_strike.cpp`, `st_feel_lab.cpp`, `st_lab_figure.cpp`. The likeliest kinds: a narrowing
   conversion, a shadowed name, an unused local, and **a helper of the same name in the unnamed namespaces of two
   files that the unity build puts together**. Fix a compile error only with the smallest change (for a name clash:
   rename it in the newer file) and report it as a diff; do not change a number, a rule or a test.
2. One silent start at the zone-2 start: `-SunturnShot=10 -SunturnShotName=M_start -SunturnShotQuit`. From
   `Saved\Logs\Sunturn.log`: the `feel.json 8ad66e329df63af0` record line, every `feel lab:` line (expect
   `22 backdrop cards behind the strip, 0 skipped`), any warning. Keep `M_start.jpg` and
   `Saved\SunturnDiagnostics-M_start.txt`. The still must look like round S2's `S2_start.jpg` (the same place):
   say if anything differs.

## 3. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys`:

| record | loaded | result |
|---|---|---|
| `feel_playthrough_A_replay.txt` | 5564 steps, 17 marks, 137 events, 5 retunes | marks 17 OK, events 137/137, digest `687493cdf1204f21` |
| `feel_playthrough_B_replay.txt` | 4122 steps, 19 marks, 60 events, 0 retunes | marks 19 OK, events 95/95, digest `e8476e68a6db4556` |
| `feel_playthrough_goal_replay.txt` | 2974 steps, 8 marks, 36 events, 0 retunes | marks 8 OK, events 50/50, digest `34c1bfed92fb8254` |
| `feel_playthrough_breath_replay.txt` (**new**) | 3726 steps, 21 marks, 75 events, 0 retunes | marks 21 OK, events 128/128, digest `8425b391d40eb753` |

The end digests of A, B and goal are the ones of round S. Six marks of B have new digests because a breath with a
link is now part of the state: `b3 a90c3a36dcded227`, `b6 fad99f9bb3bf1c77`, `b14 52d6fcc3ea7d9549`,
`b15 75b63da162a98a0d`, `b17 b06c6f455333da8e`, `b18 882cf7c23e97e5bd`. A mismatch is a real fault: report the
first bad mark and the `replay event MISMATCH` lines around it; fix nothing.

## 4. How does the breath look in the engine? (the new record's 21 stills, silent)
Move older `replay_*.png` out of the screenshot folder first. The replay of
`feel_playthrough_breath_replay.txt` stands still on each mark and writes `replay_<nn>_<mark>.png`. Keep these as
JPEG q90 (`breath_<nn>_<mark>.jpg`); the drafts to hold them against are `previews/feel_lab/breath/on_<n>.jpg`
(drawn on Linux, **not** the game; cells are 8 steps apart, the first cell's step is in the README there; the
engine's camera also moves with the breath, the drafts' camera does not):

| mark (step) | what it is | draft |
|---|---|---|
| `s1_struck` (122), `s1_exhale` (188) | the beginner: one jump, one strike in the air, the landing | `on_1` cells 2 and 10 |
| `s2_vault_plant` (296), `s2_vault_release` (330) | the vault over the bollard: both hands high on the planted pole; then her legs shoot forward | `on_2` cells 4-5 and 9 |
| `s2_bar` (376), `s2_crown` (422), `s2_upper_apex` (464) | the upper route: the post's bar, then its crown, feet 3.5 m up | `on_2` cells 14, 20, 25 |
| `s3_answer_4` (1242), `s3_answer_8` (1442), `s3_answer_12` (1542), `s3_answer_16` (1722) | the long line; at links 4, 8, 12, 16 the place answers (signs swing, pigeons lift, bells stir, all of them) | `on_3` cells 7, 32, 44; `on_4` cell 2 |
| `s3_exhale` (1786) | she lands after sixteen links: a warm flash on the stone, the ribbon hangs, then falls as sparks | `on_4` cell 10 |
| `s4_ordinary_plant` (2696), `s4_perfect_plant` (3532), `s4_upper_landing` (3666) | the vault gap at the east end | none: `previews/feel_lab/strip_dressed_96.jpg` shows the place |

Answer in plain lines, with the still's name where you saw it:
1. **The ribbon.** Is it one continuous band of light behind the pole's tip, or a row of separate dots or squares?
   Does it get longer from `s3_answer_4` to `s3_answer_16`? Its colour (warm gold as in the drafts)? Is it burnt out
   to white, or so faint that it is lost against the street? Does it hide her?
2. **Sparks and the flash.** Do sparks show at the links? At `s3_exhale`: the warm pool of light on the stone under
   her, and the ribbon hanging in the air?
3. **The place's answers.** Are the signs turned (swinging) at `s3_answer_4`? At `s3_answer_8`: do you see pigeons,
   and as what shape (they are plain shapes; say what they look like)? Bells at `s3_answer_12`?
4. **Her body.** At `s2_vault_plant` and `s2_vault_release`: is the pole in her hands, bowed, its butt on the
   ground? Is any part of her detached, left behind or stretched (a hand far from its arm)? In the long line: the
   same question in each still.
5. **The east end** (`s4_*`): the strip's new blocks are bare boxes and the street's picture ends at x 92; that is
   known. Is there anything else there: a stone card standing free, a black or untextured face, the wall at
   x 103 without its stone?
6. **The frame rate at the busiest moment.** Whatever this replay's start writes (`SunturnDiagnostics-*.txt`, or
   the `fps` line of its log): give it beside `M_start`'s. If a replay writes none, say so.

If the ribbon is NOT a continuous band, or is much thinner than in the drafts (question 1), make two more
silent replays of this record with ONE line changed in your working copy only (a rebuild each; commit neither;
`git checkout` the file after) and say which reads best. The ribbon's motes are 40 glow quads, one every
0.0625 m, sized in `Shell/Demo/st_breath_show.cpp` by the line
`m.size = st::lerp(0.12f, 0.05f, u) * size_k * (1.0f + 0.12f * (boost - 1.0f));` (about line 185): multiply that
expression by 1.5, then by 2. Stills `ribbon_x1.5.jpg`, `ribbon_x2.jpg` at `s3_answer_12`, beside the unchanged
one. Give for each the ribbon's visible thickness against her forearm (thinner, the same, thicker).

## 5. The owner's zip, as round S made it (silent)
`feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7) as in round S: `Gen/Meshes` and the 11 `mus_*` out and back
(count both sides), `Gen/Backdrops` stays, `Paketle.bat arkadas`, the proof table (it must also show
`feel_playthrough_breath` present in the staged data: it is game data now), the zip's full path, size and build
id, older zips renamed `GONDERME_...`. Before packaging `git status` shows nothing under `Content/Sunturn/Data`.
**The zip is for the owner's own eyes** (the jury held this pass at 7; the east end is bare).

## 6. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
1. The new zip's first start from a fresh folder, as you did for round S2 (Space, J, Esc), plus **one vault**:
   hold D two seconds, then S+J while running. Say what happened. Delete the folder after the game has exited.
2. The two items left from round S: F1's frame-rate line at x 54, and the four hand stills with their eye checks.
3. With F1 on, one jump and one strike in the air: copy the breath's line from the numbers page.

## 7. The report
`REPORT.md`: the three Turkish lines; the build card (errors, warnings, any fix as a diff); the start's lines; the
four replays; section 4's six answers with the stills; the zip with its proof table; what of section 6 was done
and what waits; every deviation. Leave nothing running except a waiter you say you left.
