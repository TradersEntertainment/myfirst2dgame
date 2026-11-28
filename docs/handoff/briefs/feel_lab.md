# Brief: the FEEL LAB — the action layer in the owner's hands, on the white test rig

From the lead designer, 2026-11-27 (night), under the owner's standing brief. You are a senior gameplay engineer on
SUNTURN (Gündöndü), an atmospheric 2.5D game for adults (Unreal Engine 5 shell, portable C++ core). This is a real,
wanted, multi-day job, built in **phases**; each phase ends in the owner's hands and nothing of the next phase is
built until its gate passes (or the director decides). Do one phase per session unless told otherwise, and say how
big each step is before you start it.

## Why
The owner's instruction (translated): *"Jumping, bouncing, hitting and so on — these can have combos, rumble and the
like. Focus on it being FUN."* `docs/design/ACTION.md` is the binding design of that layer (the lamplighter's pole:
sweep, plant, vault, socket, cap; "tek nefes", the breath, as the combo; rumble written like audio; the karaltılar
lifted, never struck). Feel cannot be judged on paper or on this Linux machine. The lab is the smallest place where
the owner can hold it: a strip beside the chalk-white maquette "Saat Bahçesi", in the same look (white forms, brass
strike points, the only colour is light). It is a **test rig**, never called a demo of the game.

**The lab's code is the game's code.** The body, the strike, the breath, the feedback and the karaltı agent are
written once, directly in the core, with native tests of every number. The demo only builds the strip, feeds input,
calls them and maps their output to what the shell already draws.

## Read first
1. `docs/design/ACTION.md` — all of it; you implement §2, §3 (A1–A14) and §6 exactly and cite rule numbers (`A3.5`)
   in comments and test names. Appendix B tells you why each number is what it is.
2. `docs/design/MECHANIC.md` (rules marked *[action, 2026-11-27]* especially R1.4, R1.5, R2, R3.1, R3.6, R6.5a,
   R7.5, R10) and `docs/design/CORE_DELTA.md` §10 (the movement model, data shapes, the build order L0–L5).
3. `docs/TECH_SPEC.md` §3 (coordinates), **§4.1 (hard rules for portable C++: no Unreal includes, no exceptions /
   RTTI / locale functions, no macros, no ALL_CAPS, snake_case, explicit casts, no file-scope dynamic init)**, §8
   (camera: 21 m, 117 px/m), §9 and §9.6 (shell rules, `requires` checks, the mock compile gate).
4. `docs/handoff/briefs/demo1_hour_garden.md` and `demo1_replay.md` (how the maquette was built and replays), and
   ALL of `Sunturn/Source/Sunturn/Shell/Demo/` (`st_demo.h`, `st_demo_game.cpp`, `st_demo_rules.cpp`,
   `st_demo_replay.*`) plus `Shell/SunturnProbeDemo.cpp`, `SunturnDirectorDemo.cpp`, `SunturnPlayerController.*`,
   `SunturnHUD.*`; `native/demo/Makefile`, `native/demo/playthrough.txt`.
5. `Sunturn/Source/Sunturn/Core/st_frame.h` (`FeedbackEvent`), `st_validate.h` (the `StandSet` interface),
   `st_math.h`, `st_json.h`; `native/Makefile` (it compiles `Core/*.cpp` and `tests/*.cpp` by wildcard).
6. `docs/design/action/research_feel.md`, `research_haptics.md` (§0.2 motor inertia, §7 keyboard substitutes,
   §9 engine calls) for the reasons behind the numbers.
7. `docs/UE_API_FACTS.md`, `docs/ue_api_facts.json`, `native/ue_stubs/README.md`;
   `docs/handoff/pc_runs/2026-11-27/REPORT.md` (what the real engine has verified).

## Where you write (and nowhere else)
- **New core files** (core code, owned jointly with the core team; coordinate through the director, never edit
  another team's existing file): `Core/st_body.{h,cpp}`, `Core/st_strike.{h,cpp}`, `Core/st_breath.{h,cpp}`,
  `Core/st_feedback.{h,cpp}`, and in phase D `Core/st_karalti.{h,cpp}`; a shared `Core/st_feel.{h,cpp}` that loads
  `feel.json` into one plain struct. Tests: **new** files `native/tests/test_body.cpp`, `test_strike.cpp`,
  `test_breath.cpp`, `test_feedback.cpp`, `test_karalti.cpp` (picked up by the existing wildcard; do not edit
  `native/Makefile`, `st_frame.h`, `st_player.h`, `st_rail.h` or any existing core file — list what they need in
  your report, the core team makes those edits).
- **The lab strip** (demo side): `Shell/Demo/st_feel_lab.{h,cpp}` (namespace `stdemo`), `native/demo/` (add the
  new demo file and the five core files to the demo's own build; a `feel_tool` with `play` and `replay`; a scripted
  play-through per phase), `previews/feel_lab/`.
- **Data:** `Sunturn/Content/Sunturn/Data/feel.json` (every tunable; the single source) and `probe_feel.json` (the
  strip's layout and drawing), loaded with `-SunturnProbeFile=probe_feel`; `Sunturn/Hisset.bat` beside `Oyna.bat`.
- **Shell:** the smallest possible edits to `SunturnProbe*`, `SunturnDirector*`, `SunturnPlayerController.*`,
  `SunturnHUD.*`; facts in `docs/ue_api_facts.json`, `docs/UE_API_FACTS.md`, `native/ue_stubs/`, `pipeline/tests/`
  only where a new engine API is needed; one section each in `docs/KURULUM.md` and `docs/SHELL_PROBE_STATUS.md`;
  your PC-round briefs `docs/handoff/briefs/feel_lab_pc_round<N>.md`.
- No state-changing git command. 4 shared cores: `-j2`, `nice -n 5` for long runs, leave nothing running.

## The strip (x 30 to 90, east of the garden's cottages; scene metres, +X right, +Y up)
Chalk white `#ECE7DD`, a pale stone ground, **brass for every strike point** and a brighter bare-metal patch of
**at least 0.12 m** for each polished spot (ACTION A9.2). One play plane (z 0 for the strip; draw depth set
dressing behind it only).
- **Zone 1, body (x 30–45):** a 0.6 m wall; garden steps (3 × 0.18 m); a 1.2 m ledge (mantle); a 2.4 m gap with a
  lower path under it; a 1.6 m drop and a 2.2 m drop onto flat floor (light / hard / roll); a void (a dark
  channel) with a safe foothold before it.
- **Zone 2, iron (x 45–72):** six lamp posts (bar 1.4 plant-only, port 2.2, crown 2.6 plant-only, sign bracket 2.1
  plant-only); four bollards 0.6; one cold hanging bell; two swinging signs; two houses whose **awning arms**
  follow their local hour (out 08:30–19:30) as the routine fixture, read from settled sources only; a **3.0 m**
  vault gap with a lower path and an upper landing at 3.6 m; one socket; Lokum settled near x 50 with a lit candle
  and the Noon and Dawn lenses; sky hour adjustable with the garden's astrolabe. Two hook brackets exist only
  behind the phase E switch.
- **Zone 3, evening (x 72–90):** two houses with door lamps, sun/moon signs and an occupied window each (no strike
  point within 1.5 m of it); Lokum's second paw mark; sky at 20:00; **one person-shaped karaltı stand-in** (phase
  D): a dark figure of a person's height and proportions built from basic shapes, a pale face plane hidden under
  it, never a column, with an authored loop (home ↔ want) and its own door lamp; a second for the third-encounter
  test.
- **The mannequin:** the garden's stand-in with the Tier 0 blocked poses (idle, run, the air 3-pose set, land,
  sweep layer + aim additive, plant extend, spring, vault pivot, socket hold, gather) and **one spring-chain coat
  tail** so weight can be judged. The pole is a 1.8 m brass-tipped rod that slides along its axis to meet the strike
  point on the contact step (ACTION §9.2). Its look is not judged.
- **Camera:** the real game camera (21 m, FOV 24.7°, ACTION §6.3 framing) with a switch for the 14–16 m action
  zone. Never tune at a closer debug camera.

## Phase 0 — rumble, before anything else (one PC round)
Nothing in the repository has ever called a force-feedback API; the facts files have none.
1. Prepare the shell side behind a C++20 `requires` check (TECH_SPEC §9.6) for **two motor levels per frame**,
   with two candidates and a silent fallback: (a) `APlayerController::PlayDynamicForceFeedback` used with a handle
   and per-motor flags (large = low, small = high), updated each frame; (b) the input interface's per-channel call
   (`IInputInterface::SetForceFeedbackChannelValues` with `FForceFeedbackValues`). Both unverified [?]. Add them as
   **UNVERIFIED candidates** to the stub generator so both branches compile in the mock compile.
2. A **rumble test page** in the lab (a key toggles it; Turkish first): each motor alone at 0.1, 0.2 … 0.9; pulses of
   33 / 45 / 67 / 90 ms on each motor; the patterns of ACTION §6.1 played one by one with their names.
3. PC-round brief: the helper builds, runs the test page with the owner's pad connected, **reads the real 5.8.4
   headers** for the chosen call and records the exact signature into `docs/ue_api_facts.json` /
   `docs/UE_API_FACTS.md` and the stubs (status VERIFIED), and asks the owner the phase 0 questions below.
**Gate:** the owner says "I feel both motors" and names the shortest pulse they feel on each. Those two numbers
become `feel.json`'s pulse floors (ACTION §6.1 defaults 33 / 67 ms, floor 0.12).

## Phase A — the body (`st_body`)
Build: ACTION §2.3 and A1 in full: run and walk, jump with the release cut (A1.4) and apex hang on every arc
(A1.5), air control, coyote, buffers, corner correction, ceiling grace, mantle, the three landing classes and the
roll, the void cut, held-down velocity (A1.6), momentum storage, the apex table. Camera framing. F5 reloads
`feel.json`; an F1 overlay shows the live tunables, the body box, the landing speed of the last landing and the
active timers.

Native tests (every number, by rule): 0 → 3.6 m/s in 13 ± 1 steps; stop in 14 ± 1 with a 0.10 ± 0.02 m skid;
running jump apex 0.95 ± 0.01 m at step 47 ± 1 and length 2.5 ± 0.1 m; standing jump 0.50 ± 0.01; minimum jump
0.35 ± 0.02 when released at step 6; **jump + strike pressed at step 10 + release at 12 → apex 0.95** (A1.4);
coyote 14 steps with the ×0.3 gravity for 10; buffer 13 steps through a landing; mantle at 0.30 m below a lip,
43 steps, jump-cancel from 24; landing from 0.95 m → light (4 steps), from 1.6 m → hard (12), from 1.6 m with the
stick forward at ≥ 2.6 m/s → roll (38, cancel from 8); void cut ≤ 60 steps to the last ≥ 6-step safe landing;
held-down velocity kept 16 steps; the apex table hits every target 0.5–2.5 m within 0.01; determinism: the same
input stream twice gives byte-equal traces (`--trace feel`).
**Gate (binding: the owner + the replays):** the owner jumps and lands within 10 s without instructions and calls
the jump "hers" (not floaty, not stiff); picks between 0.11 / 0.14 s acceleration and 2.25 / 2.5 / 2.8 m jump blind
(three `feel.json` presets on keys 1–3, unlabelled); the replay shows no more than two falls into the 2.4 m gap.
Optional tier: two or three people the owner chooses play the same 10 minutes; they can only raise a concern.

## Phase B — strike and plant (`st_strike`, `st_feedback`)
Build: A2 (ground and air arcs; target choice by category then angle; the margins of A2.3), A3 (seek, latch,
resolve, absolute apex, perfect 0–10 steps before resolve), A9 (strike points per asset, plant-only flags,
polished patches, glints), A10.3 (check-swing; a pigeon walks near one lamp post to test it), the cap and the
**put-out on the cap held 0.6 s**, lamps with the R2 subset including R1.4 (the taker is kindled on that step), the
bell and the swinging signs, A8 hit-stop (even durations, repeats, rolling cap 16/120; the flame keeps animating as
presentation while every gameplay timer is held), the rumble mixer (§6.1: max per motor, classes, ducking, silences
that never mute class 2, floor, link bonus cap) producing two levels per frame, camera kicks, keyboard substitutes
(sub-bass layer, 2-frame emissive flash). Keyboard map: J / LMB strike, **K / RMB cap** (F also), S down, Space jump;
pad: X, LB, the stick-down cone of ACTION §2.2 (y ≤ −0.5 and |x| ≤ 0.7·|y|), A.

Native tests: on the lamp-post layout of ACTION §2.6, from 1.2 m away at rest, the sweep chooses the **port**
(never bar, crown or bracket); with a karaltı stand-in in the arc it chooses the karaltı; the overwrite margin is
measured only against other ports; a lit pole at a younger lit lamp is chosen only with 10° and ahead of motion;
the air arc contains a 1.7 m-tall figure's head from an ordinary bounce off a 0.6 m bollard at 1.2 m horizontal
(the old failure); plant: iron latched at 1.0 m below the feet resolves at ≤ 0.15 m and reaches top + 1.00 ± 0.01;
press 0 / 10 / 11 / 40 steps before resolve → perfect / perfect / ordinary / ordinary; perfect reaches top + 1.35;
seeking with no iron for 30 steps ends with the strike usable on step 31; a diagonal stick at 45° does **not**
plant; bollard → bar ordinary, bar → crown only perfect; hit-stop table and repeat rules; mixer: a link-5 perfect
plant never exceeds the socket release; a class-2 contact during a forced silence still sounds; nothing below 0.12
is sent; a cap held 72 steps within 1.2 m of a lamp puts it out with **no** meeting first; a tap caps.
**Gate:** the owner strikes a lamp within 30 s and bounces within 60 s unprompted; replay: ≤ 1 strike/plant
confusion per 10 minutes and pad vs keyboard perfect-plant rates within 15 %; at the real camera the owner can name
the next strikable thing when asked; the freeze reads as weight, not stutter (asked); the patterns on the owner's
pad are told apart (the "no" of a refusal vs a give vs a take).

## Phase C — the breath and the hour (`st_breath`; vault; sockets)
Build: A7 (links, the visited set, the step link, the roll keeping the breath, the run-cap growth tapered to link 8,
the **ember ribbon** 0.35 m per link capped 2.5 m and hanging 0.6 s, the place's answer every fourth link, the
iron-phrase notes, her held breath, ducking, the breath camera, the exhale), hush volumes (one around a pretend ★
anchor in zone 2), copy and paste (A6), the collar's "weight then click" only on a deliberate copy, the vault (A4:
plant 8, pivot 24, held jump evaluated at pivot step 12 ± 5, the tick and creak), sockets (A12: ring preview, plant,
48-step growth, pressure pulses, perfect hold ±15 steps, release), the awning arms (routine fixture, settled
sources only, 0.2 + 0.15 s), a "his round" line of sixteen fixtures that opens a small door in the strip.

Native tests: links count only different things; a repeated target adds none; a landing with a link before it
survives a re-jump at 24 steps and dies at 25; a roll keeps the breath; the ribbon length per link and its cap; the
answer fires at links 4, 8, 12, 16 only; copy: capped pole + lit lamp → the pole's hour is the lamp's and its kindle
serial is the current step; paste: then a second lit, older lamp takes it; a lit pole + younger lamp without the
margin is not chosen; vault: a jump pressed during the plant never cancels; perfect window ±5 at pivot step 12; the
3.0 m gap is cleared by an ordinary vault and the 3.6 m landing only by a perfect one; awning arms ignore a walking
Lokum's pool and follow a settled one; nothing in the breath writes a trigger; the hush zeroes rumble, hit-stop and
notes inside its radius; trace equality per hit-stop setting, and identical latches and flame hours across settings
after re-aligning the same contacts (A8.5).
**Gate:** the owner finds copy and paste **without the rules card** within 20 minutes; replay: fewer than one
overwrite per 10 minutes, **lamp and pole overwrites logged separately**; the vault is found unprompted; asked, the
owner says whether the ribbon, the answers and the notes feel like a "kombo".

## Phase D — the karaltı (`st_karalti`)
Build: A11 in full on the person-shaped stand-in: the loop toward its want, morning pools as walls (R6.5a), its own
door lamp wrapped (R3.6), the reach (2.5 m, telegraph 42, lunge 36 at 2.6 m/s) and closing (0.9 m for 30 steps)
against an evening-side pole flame, **the lift** (the hook end passes over its head; no body contact; no hit-stop; a
rising low swell; the face plane shown 0.6 s turned to its window; unveiled 480 steps; +240 on a second right-hour
lift), the wrong hour as smoke (no growth), calming by pools and positions only, the follow at her speed up to
1.6 m/s, Lokum's withdraw-and-peek. Set it up as the slice does (ACTION §8.4): its lamp burns a **wrong** morning
hour, so the lift must be followed by laying the right hour inside the unveil. Switches: *Karaltılar beklesin*
(untimed unveil), *Karaltılar ateşe uzanmasın*, and **variant B** (three right-hour lifts needed) for the comparison.

Native tests: it stops at a non-quiet morning-side pool edge (reach + 0.3) and walks through an evening-side or
quiet one; it wraps only its own lamp and only while that lamp burns a morning-side hour; it never puts out or
rekindles anything; reach and closing timings; a closed hood is the **only** state it changes on Lale; a wrong hour
changes nothing; calmed exactly when unveiled and within reach + 0.3 of a non-quiet right-band pool; a second lift
never calms by itself; a calmed karaltı is never un-calmed; follow distance holds at 1.4 and 1.6 m/s and waits above;
every timer freezes during hit-stop.
**Gate:** ask the owner **first, before any other question**, to describe in their own words what they did to the
dark figure. Binding: none of *vurmak, dövmek, dayak, düşman, canavar, öldürmek* (nor hitting, beating, killing,
enemy); "did the third figure tell you something the first two didn't?"; one lift + the rule versus variant B,
chosen by the owner. If possible, a short capture goes to two or three people the owner chooses, who answer the
same first question (optional tier: a concern, never a veto).

## Phase E — the hook (optional)
A5 on the two brackets, only if the owner or the replays show the verbs going stale by the end of phase C/D (plants
used less after 20 minutes of free play).

## Records and measures
Every session writes its input stream and the `feel.json` hash; `native/demo` replays it byte for byte and prints:
time to first jump, strike, plant, vault, copy, paste; perfect-grade rates per 10 minutes (pad vs keyboard);
breath-length distribution; caps used; lamp and pole overwrites; strike/plant confusions; check-swings; karaltı
encounters to calm; time standing still in zone 3 (must stay at least a third); the motor levels of every event.

## Gates you leave green each phase (on this machine)
`make -C native JOBS=2 test` (with your new core files and tests, every configuration), `make -C native/demo test`,
`bash native/mock_compile.sh` and `--selftest`, `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`, plus a
scripted play-through per phase committed as `native/demo/feel_playthrough_<phase>.txt` and side-view diagrams in
`previews/feel_lab/` (strip, arcs, capsules, the route of the play-through) that you LOOK at.

## The PC round after each phase
Write `docs/handoff/briefs/feel_lab_pc_round<N>.md` for the helper on the owner's PC: the build command (as
`Derle.bat`); `Hisset.bat` (ASCII, CRLF, the same engine discovery as `Oyna.bat`; starts
`-game -SunturnProbeFile=probe_feel`, says in two Turkish lines "his laboratuvarı: hareket ve vuruş denemesi; oyunun
görüntüsü değildir" and the keys); unattended captures (`-SunturnShot` …) of the strip at the real camera; the replay
files to bring back; what to tune live with F5 if something is wrong (and never to edit code on the PC); and the
questions below, asked **in Turkish, in this order, after the owner has played at least 10 minutes without help**.
Bring back their answers word for word.

## What to ask the owner after playing (Turkish first)
- **Phase 0:** "Kolu iki ayrı motor gibi hissediyor musun, ağır olanı ve ince olanı?" · "En kısa hangi titreşimi
  hâlâ hissediyorsun?"
- **Phase A:** "Zıplama senin mi, yoksa yüzüyor mu, yoksa taş gibi mi?" · "Bu üç ayardan (1, 2, 3) hangisi daha
  iyi?" · "Yere inişte bir şey seni rahatsız etti mi?"
- **Phase B** (as in `feel_lab_pc_roundB.md` §7, in this order, asked after the keyboard minutes, or at once if the
  owner declines them, never between the pad and the keyboard minutes): 1. "Neler yapabildiğini kendi sözlerinle
  anlatır mısın?" (open on purpose: every verb the owner names is written down before question 2 names any) ·
  2. "Fenere vurmak ve demire çakıp sıçramak elinde nasıl? Karıştırdın mı?" · 3. "Vuruştaki kısa donma ağırlık gibi
  mi, takılma gibi mi?" · 4. "Bir sonraki vurulabilecek şeyi uzaktan görebiliyor musun?" (at 21 m; if the owner
  hesitates, once more at 15 m: "Peki şimdi?") · 5. "Titreşimler birbirinden ayrılıyor mu? Kaç farklı titreşim fark
  ettin, her biri sana ne söyledi?" (the list of kinds is not read out: the question must not name them).
- **Phase C:** "Kopyala-yapıştırı kendin buldun mu? Ne zaman?" · "Tek nefes bir 'kombo' gibi hissettiriyor mu?
  Peşindeki kıvılcım izi, sokağın cevabı yeter mi, yoksa bir şey eksik mi?" · "Sırıkla atlamak (koşarken aşağı +
  vur) yetişkin işi mi, çocuksu mu?" · "Bir yerde istemeden bir fenerin ya da sırığın saatini bozdun mu?"
- **Phase D (the first question before all others):** "Karanlık figüre ne yaptın? Kendi sözlerinle anlat." ·
  "Üçüncüsü sana ilk ikisinin söylemediği bir şey söyledi mi?" · "Tek dokunuş mu, üç dokunuş mu daha iyi?" ·
  "Hiç kendini birine vuruyormuş gibi hissettin mi?"
- **Always last:** "En iyi an neydi? En kötü an neydi? Bir saat daha oynamak ister miydin?"

## Final answer of each phase (plain text, complete; saved as your report)
What you built (files); every rule implemented with its test name; test counts and the exact passing commands; the
play-through in ten lines; what you saw in the diagrams; every engine API you added to the facts and its status;
what is unverified; the edits the core team must make to files you may not touch (`st_frame.h` `RumbleView` /
`BreathView`, `st_player.h` clip contract, `st_rail.h` withdrawn player contract); the PC round brief's path.
