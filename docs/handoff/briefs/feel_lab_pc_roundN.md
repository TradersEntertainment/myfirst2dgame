# PC round brief, feel lab pass N: the hit answers (ring, sparks with tails, the struck thing moves), the ribbon in steps, lower glow levels

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 by the director.
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). Previous round: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/`
(its `REPORT.md` section "How the breath looks" is what this round is measured against).
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundN/REPORT.md`, stills next to it. **Push the report
as soon as sections 2 to 4 are done** (the director and a running cloud pass wait on that file); the gain trials,
the zip and the screen items follow in later pushes of the same file.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda vuruşlar cevap veriyor: vurulan fener sallanıyor, tabela dönüyor, çan oynuyor, babanın başlığı
   parlıyor; temas noktasından alevin renginde bir halka açılıyor. Işık şeridi 4., 8., 12. ve 16. vuruşta
   basamak basamak büyüyor. Parlamalar kısıldı ki alevin rengi beyaza yanmasın.
2. Yardımcı oyunu derleyecek, dört kaydı yeniden oynatacak, yeni ışıkların motorda nasıl göründüğüne bakacak ve
   zip'i yeniden hazırlayacak. Hepsi ekranınıza, klavyenize, hoparlörünüze dokunmadan yapılır.
3. Bilmeniz gereken: jüri bu tura 10 üzerinden 6 verdi, 8 değil. Altı izleyicinin altısı da aynı şeyi söyledi:
   "ışık yanıyor ama beden vurmuyor". Bedenin vuruşu baştan kuran tur şu an bulutta çalışıyor. Zip yine yalnızca
   sizin bakmanız için.

**Three Turkish lines for the owner first** in your report (the zip's path and size; whether the build and the four
replays were clean; whether a hit now shows on the thing struck in the engine, and whether the flames keep their
colour).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations, the mock compile (with the
`uht-offset` rule you made necessary: thank you for the fix) and the whole gate are green; four records replay
byte for byte.

## 1. What is new (commit "Feel lab pass N")
Presentation only. Five files, all in `Shell/Demo/`: `st_breath_show.h`, `.cpp` (the hit's ring, sparks with
tails, the struck thing's jolt and swing, the ribbon's pulse and strands, the exhale as low glows and one short
point light, pigeons with wings, **one gain on every glow of the breath's layer: `show_glow_gain`, line 45 of
`st_breath_show.h`, 1.0**), `st_lab_figure.h`, `.cpp` (her hands and the pole no longer jump between holds; a
recoil; the vault's flight), `st_feel_lab.cpp`. No rule, no number of `feel.json`, no record, no asset changed:
**no import**; `feel.json`'s record line is still `8ad66e329df63af0`. `Shell/SunturnProbeDemo.cpp` is not
changed. No drawing budget grew (`lab_max_glows` is still 256).

## 2. Pull, build
1. Close the editor. Pull. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**; report every one (text, file,
   line). The likeliest places: `st_breath_show.cpp` and `st_lab_figure.cpp` (a narrowing conversion, a shadowed
   name, an unused local or parameter, a same-named helper in the unnamed namespaces of two files that the unity
   build puts together). Fix a compile error only with the smallest change and report it as a diff; do not change
   a number, a rule or a test.
2. One silent start at the zone-2 start: `-SunturnShot=10 -SunturnShotName=N_start -SunturnShotQuit`. From
   `Saved\Logs\Sunturn.log`: the `feel.json 8ad66e329df63af0` record line, every `feel lab:` line, any warning.
   Keep `N_start.jpg` and `Saved\SunturnDiagnostics-N_start.txt` (its frame rate beside round M's 134.5). The
   still must equal round M's `M_start.jpg`: say if anything differs.

## 3. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys`. **Every line is the one of
round M** (pass N changed no rule): A `687493cdf1204f21` (17 marks, events 137/137), B `e8476e68a6db4556`
(19 marks, 95/95), goal `34c1bfed92fb8254` (8 marks, 50/50), the showpiece `feel_playthrough_breath_replay.txt`
`8425b391d40eb753` (21 marks, 128/128). A mismatch is a real fault: report the first bad mark and the
`replay event MISMATCH` lines around it; fix nothing.

## 4. How does a hit look in the engine now? (the showpiece's 21 stills, silent)
Move older `replay_*.png` out of the screenshot folder first. Keep the 21 stills as JPEG q90
(`hit_<nn>_<mark>.jpg`). Hold each **beside round M's still of the same mark** (`feel_lab_roundM/breath_<nn>_<mark>.jpg`)
and beside the Linux drafts `previews/feel_lab/hit/new_<n>.jpg` (drafts, **not** the game; its README gives each
strip's steps; the drafts' camera stands still, the engine's moves). The marks and their steps are round M's
table (brief `feel_lab_pc_roundM.md` section 4).

Answer in plain lines, with the still's name where you saw it. For each: **better, the same or worse than round
M's still**, and **does the draft agree** (if the draft shows something the engine does not, or the other way
round, say exactly what: the drafts are corrected from your words).
1. **The ribbon.** One smooth band now, or still beads? Does its core keep a colour (which?) or is it white?
   Its length in metres against her height (about 1.65 m) at `s3_answer_4`, `_8`, `_12`, `_16`. Do you see a
   second and a third fine strand beside it at `_8` and `_12`?
2. **The hit.** In any still taken within a few steps of a contact (`s1_struck`, `s2_bar`, `s2_crown`, the
   answers): a ring opening from the contact point? Its colour? Sparks: do they have short tails and a warm
   colour now, or are they still white dots? Is the thing struck visibly moved (a lantern off its vertical, a
   sign turned, a bell tilted)?
3. **The lamps.** Does a lit lamp's glass keep a colour now (which?) or is it white? The pole's tip?
4. **The exhale** (`s3_exhale`, and `s1_exhale` for the small one): the dome of round M is gone? What is there
   instead: low glows along the lane, a warm light on her body? Does anything look like a row of beads on the
   ground?
5. **The pigeons** (`s3_answer_8`): two wings each now, or still leaves?
6. **Her body.** Any part detached, left behind or stretched in any still? In `s3_exhale` and
   `s4_upper_landing`: how does she land (deep crouch with a hand down, or standing)?
7. **The caption at the bottom left** in the `s4_*` stills: it must read "Bölge 3" and nothing about "not built".

## 5. The gain of the breath's glows (two more silent replays of the showpiece)
ONE number changed in your working copy only (a rebuild each; commit neither; `git checkout` the file after):
`show_glow_gain` in `Shell/Demo/st_breath_show.h` line 45, **0.6**, then **1.6**. Stills at `s3_answer_12` and
`s3_exhale` for each (`gain_0.6_*.jpg`, `gain_1.6_*.jpg`) beside the unchanged ones. Say which of the three
keeps the flame's colour best while the ribbon still reads at a glance.

## 6. The owner's zip, as round M made it (silent)
`feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7) as in round M: `Gen/Meshes` and the 11 `mus_*` out and back
(count both sides), `Gen/Backdrops` stays, `Paketle.bat arkadas`, the proof table, the zip's full path, size and
build id, older zips renamed `GONDERME_...`. **The zip is for the owner's own eyes** (the jury held this pass at 6).

## 7. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.
1. The two items still open: F1's frame-rate line at x 54 and at the long line's busiest place (run the line by
   hand or stand at x 80), and the four hand stills with their eye checks.
2. With F1 on, one jump and one strike in the air: copy the breath's line from the numbers page.
3. The new zip's first start from a fresh folder (Space, J, Esc). Delete the folder after the game has exited.

## 8. The report
`REPORT.md`: the three Turkish lines; the build card; the start's lines; the four replays; section 4's seven
answers with the stills; section 5's verdict; the zip with its proof table; what of section 7 was done and what
waits; every deviation. Leave nothing running except a waiter you say you left.
