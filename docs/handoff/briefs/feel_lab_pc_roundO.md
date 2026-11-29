# PC round brief, feel lab pass O: the strike as a move (poses, the burst at the contact, the landing, the vault's bow), one gain on every glow

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-29 for the director.
How the game is started: `docs/handoff/briefs/pc_silent_path.md` (**binding**: its rules, its launch line, its
watchdog, never `-log`, `-nosound` on every start). Previous round: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/`
(its `REPORT.md` sections "How a hit looks now" and A, and its stills `hit_*.jpg` and `K_0.12_*.jpg`, are what this
round is measured against).
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundO/REPORT.md`, stills next to it. **Push the report
as soon as sections 2 to 4 are done** (the director waits on that file); the zip and the screen items follow in later
pushes of the same file.

**The director may add another pass's items to this same round (for example the street's east end, pass S stage
2a); if so they come as a section of their own after section 6, and nothing below changes.**

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda vuruş bir hareket: sırık omzun üstünden savrulup lambaya iner, beden tek bir yay gibi uzanır, geri teper,
   bir sonraki vuruşa hazırlanır. Temas anında kısa, parlak bir patlama (krem-beyaz bir çekirdek ve çepeçevre kıvılcım
   çizgileri) ve sırığın ucunun arkasında ince bir ışık çizgisi var. Uzun koşunun sonunda bir dizinin üstüne iner,
   sırığa dayanarak kalkar. Bütün parıltılar tek bir kısıcıyla (0,12) kısıldı ki alevlerin rengi beyaza yanmasın.
2. Yardımcı oyunu derleyecek, dört kaydı yeniden oynatacak, yeni anların motorda nasıl göründüğüne bakacak ve
   zip'i yeniden hazırlayacak. Hepsi ekranınıza, klavyenize, hoparlörünüze dokunmadan yapılır.
3. Bilmeniz gereken: iki jüri bu geçişin iki halini gördü; ilki yeniyi tercih etti (10 üzerinden 6), ikincisi eskiyi
   ("vuruşlar sessiz"). Üçüncü hali (bu) henüz jüri görmedi. Zip yine yalnızca sizin bakmanız için.

**Three Turkish lines for the owner first** in your report (the zip's path and size; whether the build and the four
replays were clean; whether a hit now shows as a brief bright burst in the engine, and whether the flames keep their
colour).

**Nothing below has run in the engine.** Linux: the lab's suite in five configurations, the mock compile and the
whole gate are green; four records replay byte for byte under both styles of the breath's layer.

## 1. What is new (the commit that merges pass O)
Presentation only, and the showpiece's marks. In `Shell/Demo/`: `st_lab_figure.h`, `.cpp` (her strike authored as
poses: snap, contact, press through the freeze, recoil, coil, the vault's plant and pivot, the landing's catch and
rise; the pole drawn as four parts along its bow: `lab_max_parts` 40 -> **43**, so the probe's `LabPose` holds three
parts more), `st_breath_show.h`, `.cpp` (the burst at the contact, its sparks, the trail, the taken flame's tongue,
the landing's line of light), `st_feel_lab.h`, `.cpp` (**`lab_glow_gain` 0.12, line 76 of `st_feel_lab.h`, on every
glow the lab hands the shell**; `show_glow_gain` stays 1.0). `Shell/SunturnProbeDemo.cpp`: **one line**, the
director's: a lab glow's `SizeY` is its own height when it has one (`Glow.SizeY = G.height > 0.0f ? G.height :
G.size;`, the landing's line of light on the lane). No rule and no number of `feel.json` changed: **no import**;
`feel.json`'s record line is still `8ad66e329df63af0`. `probe_feel.json` did not change. The showpiece's record gained
8 marks (stills); its play, its events and its digest are byte for byte pass N's.

## 2. Pull, build
1. Close the editor. Pull. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**; report every one (text, file,
   line). The likeliest places: `st_lab_figure.cpp` (about a thousand new lines) and `st_breath_show.cpp` (a narrowing
   conversion, a shadowed name, an unused local or parameter, a same-named helper in the unnamed namespaces of two
   files that the unity build puts together). Fix a compile error only with the smallest change and report it as a
   diff; do not change a number, a rule or a test.
2. **Three** silent starts at the zone-2 start: `-SunturnShot=10 -SunturnShotName=O_start_<n> -SunturnShotQuit`,
   n = 1, 2, 3. From each `Saved\Logs\Sunturn.log`: the `feel.json 8ad66e329df63af0` record line, every `feel lab:`
   line, any warning. Keep `O_start_1.jpg` and the three `Saved\SunturnDiagnostics-O_start_<n>.txt`. **The frame rate
   is the median of the three** (give all three), beside round N's median of three repeats, **122.9** (round N: 125.2,
   122.9, 122.5; its first start 111.7). The still must equal round N's `N_start.jpg`: say if anything differs.

## 3. The four replays against their digests (silent)
`-SunturnDemoReplay=<record>`, one start each, never with `-SunturnDemoReplayKeys`. A `687493cdf1204f21` (17 marks,
events 137/137), B `e8476e68a6db4556` (19 marks, 95/95), goal `34c1bfed92fb8254` (8 marks, 50/50), the showpiece
`feel_playthrough_breath_replay.txt` `8425b391d40eb753` (**29 marks**, 128/128): round N's lines, with the showpiece's
marks 21 -> 29 (its events and digest are pass N's). A mismatch is a real fault: report the
first bad mark and the `replay event MISMATCH` lines around it; fix nothing.

## 4. How does the strike look in the engine now? (the showpiece's 29 stills, silent)
Move older `replay_*.png` out of the screenshot folder first. Keep the 29 stills as JPEG q90
(`hit_<nn>_<mark>.jpg`). Hold each beside round N's still of the same mark where there is one
(`feel_lab_roundN/hit_<nn>_<mark>.jpg`; the numbers moved, match by name) and **beside the Linux drafts**
(`previews/feel_lab/hit/new_<n>.jpg`: drafts, **not** the game; the drafts' camera stands still, the engine's moves).

### The marks (the showpiece, as they are now)

| nn | mark | step | what the still should show | the draft beside it |
|---|---|---|---|---|
| 00 | `s0_start` | 0 | the start | - |
| 01 | `s1_beginner` | 60 | standing at post 1 | `new_1` cell 1 is step 116 |
| 02 | `s1_struck` | 122 | the snap: the pole cocked over her shoulder, four steps before the contact | `new_5` cell 4 (122) |
| 03 | `s1_contact_2` | 128 | **new: the first contact in the freeze**: the bow into the lamp, the burst full (a cream-white disc about 0.30 m across beside her hand), 16 spark streaks round it, the lantern kicked out | `new_5` cell 7 (128) |
| 04 | `s1_contact_8` | 134 | **new:** the freeze just let go: the burst already smaller and dimmer, about 12 sparks farther out, the tongue of the lamp's flame on the pole | `new_5` cell 10 (134) |
| 05 | `s1_contact_16` | 142 | **new:** the recoil: no burst, no sparks; the lantern swinging; the tip burning in the lamp's hour | `new_5` cell 14 (142) |
| 06 | `s1_exhale` | 188 | the small catch after one link | `new_1` cells 9 and 10 (180, 188) |
| 07 | `s2_vault` | 200 | the run to the vault | `new_2` |
| 08 | `s2_vault_plant` | 296 | the plant: a lunge, both hands high | `new_6` between cells 3 and 4 (294, 298) |
| 09 | `s2_vault_bow` | 314 | **new: the deepest bow of the pole under her** (drawn as four parts) | `new_6` cell 8 (314) |
| 10 | `s2_vault_release` | 330 | the release | `new_6` between cells 11 and 12 (326, 330) |
| 11 | `s2_bar` | 376 | the latch on post 2's bar (a burst on the bar) | `new_2` cell 14 (372) and 15 (380) |
| 12 | `s2_crown` | 422 | the latch on the crown | `new_2` cells 20 and 21 (420, 428) |
| 13 | `s2_upper_apex` | 464 | the apex of the upper route | `new_2` cell 25 (460) |
| 14 | `s3_long_line` | 538 | the long line begins | - |
| 15 | `s3_answer_4` | 1242 | link 4: the bell just struck (its burst), the signs' wave | `new_3` cell 7 (1244), `new_7` cell 23 (1242) |
| 16 | `s3_bollard_hit_2` | 1350 | **new:** a bollard's latch: the butt on the cap, her body stacked over it, the burst on the cap, low sparks along the lane | `new_3` cells 20 and 21 (1348, 1356) |
| 17 | `s3_answer_8` | 1442 | link 8: the pigeons; post 6's burst at its end | `new_3` cell 31 (1436) and 32 (1444) |
| 18 | `s3_answer_12` | 1542 | link 12: the ribbon, the bells | `new_3` cell 44 (1540) |
| 19 | `s3_answer_16` | 1722 | link 16 | `new_4` cell 1 (1716) |
| 20 | `s3_landing_2` | 1764 | **new: the catch**: one knee on the stone, the pole struck down beside her, upright back | `new_8` cells 5 and 6 (1761, 1765) |
| 21 | `s3_landing_10` | 1772 | **new:** the catch held; the line of light running out along the lane both ways | `new_8` cells 7 and 8 (1769, 1773) |
| 22 | `s3_exhale` | 1786 | the exhale (the rule's), still kneeling | `new_8` cell 11 (1785) |
| 23 | `s3_landing_30` | 1792 | **new:** the rise along the pole begins | `new_8` cells 12 and 13 (1789, 1793) |
| 24 | `s4_vault_gap` | 1798 | the walk-off | `new_8` cell 14 (1797) |
| 25 | `s4_ordinary_plant` | 2696 | an ordinary plant | - |
| 26 | `s4_perfect_plant` | 3532 | a perfect plant | - |
| 27 | `s4_upper_landing` | 3666 | the upper landing | - |
| 28 | `s9_end` | 3666 | the end | - |

### The questions the engine must answer
Answer in plain lines, with the still's name where you saw it; for each, **does the draft agree** (if the draft shows
something the engine does not, or the other way round, say exactly what: the drafts are corrected from your words).
1. **The burst** (`s1_contact_2`, `s1_contact_8`, `s3_bollard_hit_2`, `s2_bar`, `s2_crown`). Is it a bright disc
   about the size of her head or a little smaller, cream-white, with separate spark streaks round it? Or is it a ball
   that hides the lamp or her hand? In `s1_contact_8` is it visibly smaller and dimmer than in `s1_contact_2`, and in
   `s1_contact_16` gone? (Drafted: full for the freeze, eight steps on the first strike; gone six steps after.)
   Do the sparks draw as short streaks or as dots?
2. **Do glows draw over her body?** The drafts assume the engine does not depth-test glow quads (every glow over her).
   In any still where a glow and her body overlap (the burst beside her hand in `s1_contact_2`; the ribbon passing
   behind her; a lamp's flame behind her), say whether the glow is in front of her, hidden by her, or cut by her
   outline.
3. **The lamps at the lab's gain.** Does a lit lamp's flame keep its hour's colour now (which?) or is it white? The
   struck lamp's swell in `s1_contact_2`: brighter than the lamp beside it? The pole's tip: does it burn in the
   evening's amber after the first strike?
4. **The trail.** Behind the pole's tip, a thin line of light (which colour, how long against her height of about
   1.65 m) or beads or nothing? In `s3_answer_4`, `_8`, `_12`: the ribbon's band and the sparse embers past it.
5. **The landing** (`s3_landing_2`, `_10`, `s3_exhale`, `_30`): does she kneel on one knee with the pole upright
   beside her, or is she a heap, or standing? Is the light on the lane a line both ways or a row of blobs? Does
   anything hang over her head?
6. **The vault** (`s2_vault_plant`, `s2_vault_bow`, `s2_vault_release`): is the pole visibly bowed under her in
   `s2_vault_bow`, as one curve or as a broken line of four pieces?
7. **Her body.** Any part detached, left behind or stretched in any still? The strike's bow in `s1_contact_2`: one
   line from the trailing foot to the pole's tip?
8. **The caption at the bottom left** in the `s4_*` stills: it must read "Bölge 3" and nothing about "not built".

## 5. The owner's zip, as round N made it (silent)
`feel_lab_pc_roundK.md` section 5 (steps 1 to 4, 6, 7) as in round N: `Gen/Meshes` and the 11 `mus_*` out and back
(count both sides), `Gen/Backdrops` stays, `Paketle.bat arkadas`, the proof table, the zip's full path, size and
build id, older zips renamed `GONDERME_...`. **The zip is for the owner's own eyes** (no round of this pass is
signed).

## 6. Needs the screen (rule 2 of the silent path; keys only under rule 1; `-nosound` at night)
Only when the PC has been idle ten minutes; otherwise list as not done. A waiter on idle time may start them.
**New rule, from round M's screen run:** a window of the game's process is not yet the game. Before the first
key and before the first still that is kept, the capture itself must be proved to be the game's own frame (for
example the HUD's dark top band and the lane's pale top at the expected rows of the picture); a capture that
fails the proof is deleted unread and no key is sent. Wait for that proof up to 90 seconds, then give up.
1. With F1 on, one jump and one strike in the air at post 1: a capture every frame you can for a quarter of a second
   from the key; keep the frames that show the burst (how many frames is it there at full, how many fading?).
2. The new zip's first start from a fresh folder (Space, J, Esc). Delete the folder after the game has exited.

## 7. The report
`REPORT.md`: the three Turkish lines; the build card; the three starts' lines and the median frame rate; the four
replays; section 4's eight answers with the stills; the zip with its proof table; what of section 6 was done and what
waits; every deviation. Leave nothing running except a waiter you say you left.
