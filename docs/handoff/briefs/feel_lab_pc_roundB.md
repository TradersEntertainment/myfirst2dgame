# PC round brief, feel lab phase B: the strike and the plant in the owner's hands

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-28 by the lab-strip
engineer of feel lab phase B; revised the same day by the phase's lead after two reviews (report:
`docs/handoff/reports/feel_lab__B_final.md`); revised again for the short pass B.1 (the designer's rulings 2, 3 and 5,
`DIRECTOR_NOTES.md` section 22; the same report, section "B.1"). Background: `docs/handoff/briefs/feel_lab.md` ("Phase B - strike and
plant", "The PC round after each phase", "What to ask the owner"), `docs/design/ACTION.md` 2.5, 2.6, A2, A3, A8, A9,
A10.3 and 6 (every number), `docs/handoff/briefs/feel_lab_pc_roundA.md` (phase A's round: same build). **Do not open
those background documents before you have written your still lines (section 3)**: they describe the strip.

**Nothing below has run in the engine.** The new core code and the lab are portable C++ tested natively (the core in
six configurations, the lab in five: `make -C native/demo test`); the shell parts compile against the stubs
(`bash native/mock_compile.sh`).

**Read in this order: sections 1 to 3, take the two stills and write your still lines (section 3), and only then read
on.** Sections 4 to 9 describe the strip and what the owner is meant to find; your still lines are only useful as
evidence if you wrote them before you knew that.

**Rounds 0 and A first, as their own sessions.** If round 0 (the rumble page) or round A (the body) has not been done,
do them first with the same build, but start the lab for them with **`Sunturn\Hisset.bat A`** (in a command window
`Hisset.bat A`; the batch file passes `-SunturnFeelPhase=A`). That opens the lab as rounds 0 and A expect it: at the
strip's start in zone 1, the new layer off, format-1 records. Their briefs' manual command lines need
`-SunturnFeelPhase=A` added for the same reason (round A's unattended still and its gate measure, the falls into the
2.4 m gap, are in zone 1). Ask round A's questions after round A's session. Round B's owner session is a **separate**
start of plain `Sunturn\Hisset.bat`, after round A's questions. Round 0's brief names the floors
`rumble.pulse_floor_low_ms` etc.; they live in `feel.json` as **`feedback.pulse_floor_low_ms`,
`feedback.pulse_floor_high_ms` and `feedback.level_floor`**.

## 0. Where rounds 0 and A stand, and the first check of this round (added by the director, 2026-11-28 13:40 UTC)

Rounds 0 and A were run on this PC today on the sources of `9ae78f1`: the build was clean (52 s), the replay
without keys passed all 17 marks (digest `e06ff4bfe487ebf8`), the garden's keys replay passed, `Hisset.bat` opens.
No pad was connected, so nothing was felt and round 0's gate is still open. **If their reports are still
uncommitted in the working tree** (`docs/handoff/pc_runs/2026-11-28/feel_lab_round0/` and `feel_lab_roundA/`,
`docs/ue_api_facts.json`, `docs/UE_API_FACTS.md`), commit and push exactly those paths first, then pull.

Round A's replay WITH KEYS failed twice at mark `sec8_gap_jump`: update 2218, right after the 1.5 s picture hold
of `sec7_second_pass`, got the hands' level without their press. That was the test rig, not the body
(`docs/BUGS.md` B-023): the director handed the next levels over at the mark, the controller made the press on a
held frame, and the director cleared it there. **This pull carries the fix** (`Shell/SunturnDirectorDemo.cpp`,
`SunturnDirector.h`: no levels are handed over while a picture is held). It compiled against the stubs only.
**First check after the build, before anything else in this brief:** round A's run (b) again, with the same
command line as this morning. Expect `replay: RESULT OK`, digest `e06ff4bfe487ebf8`, **no** `replay keys:`
warning, and a `frames waited` count of about one per mark (it was near zero before; that is the fix working).
If it fails again, report the first eight `replay keys:` lines and the first bad mark, fix nothing, and go on
with the runs without keys.

## 1. What is new (files only; what they do is in section 9)

| File | |
|---|---|
| `Core/st_strike.h/.cpp`, `Core/st_strike_events.h` | **new** portable core |
| `Core/st_feedback.h/.cpp` | **new** portable core |
| `Core/st_feel.h/.cpp`, `Content/Sunturn/Data/feel.json` | the file gains `"strike"` and `"feedback"` sections |
| `Shell/Demo/st_feel_lab.h/.cpp` | the lab's second zone |
| `Content/Sunturn/Data/probe_feel.json` | the lab's probe file, regenerated |
| `Content/Sunturn/Data/feel_playthrough_B_replay.txt` | **new**: the phase B play-through's record |
| `Content/Sunturn/Data/feel_playthrough_A_replay.txt` | one line: the information-only `feel` hash (feel.json grew; B.1 added two rows, so it changed again: `4d6ca1564a585ba7`); every digest is unchanged |
| `Shell/SunturnProbe.h`, `SunturnProbeDemo.cpp`, `Shell/SunturnDirector.cpp` | thin shell edits (section 9) |
| `Shell/SunturnPlayerController.cpp` | the stick's down cone calls a core function |
| `Sunturn/Hisset.bat` | `Hisset.bat A` passes `-SunturnFeelPhase=A`; the keys line grows |
| B.1: `Core/st_body.*`, `st_strike.*`, `st_feedback.*`, `st_feel.*`, `feel.json`, `st_feel_lab.*`, `SunturnProbeDemo.cpp` | three rulings of the designer (section 9); the records become format 3; the play-through B's record and every digest of section 4 are new |

No new engine API: `PlayUi` and `FParse::Value` are already used by the shell.

## 2. Pull and build

Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**.

You may fix a compile error with the **smallest change** that makes it compile; report **every** error and warning
(text, file, line) and every change (a diff). Most likely places, first: MSVC warnings in the new portable files
(`st_strike.cpp`, `st_feedback.cpp`, `st_feel.cpp`'s longer field tables, `st_feel_lab.cpp`: C4244 narrowing, C4456
shadowing, C4127 constant conditions); a unity-build clash of a helper name (`lab_detail::hang`, `shape_part`,
`hour_colour`, the template `enum_from`, `strike_detail::Fnv`, `feedback_detail::Fnv`) with another file. Do not
change a number, a rule or a test to make something pass.

**The floating-point switches.** The replay digests below assume the compiler does not fuse a multiply and an add
and keeps IEEE single precision (`docs/CORE_STATUS.md` item 8). Find the response file UBT wrote for one core file
(search `Sunturn\Intermediate\Build\Win64\` for `st_strike.cpp.obj.rsp` or `st_strike.cpp.obj.response`) and copy
every `/fp:` and `/arch:` switch it contains into the report, word for word (or write "none present").

## 3. Two stills, and your blind lines (before you read any further)

Two stills without HUD at the real camera (21 m), the live lab at its start:

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnProbeFile=probe_feel -SunturnNoHud -SunturnShot=20 -SunturnShotName=feel_b_start -SunturnShotQuit
```

and the same once with the probe file's `"start_hour": 10.5` changed to `19.5` (in your working copy only; put it
back afterwards, never commit it) and `-SunturnShotName=feel_b_dusk`. Bring both back as 1920x1080 JPEG q90 into
`docs/handoff/pc_runs/<date>/feel_lab_roundB/`.

**Now, before reading any further,** write for each of the two stills, from the picture alone: what you see, and
**every thing in the picture you think she could strike, in the order you would strike them, and where each is** (left
of her / right of her, high / low). Then read on. Section 9 says what is there; compare only afterwards and say what
you named and what you missed. The director judges readability from these two stills himself; the owner's answer to
question 4 (section 7) is the binding one. Your lines are a second, weaker witness.

## 4. Unattended: the phase B play-through replays in the engine (digest check at every mark)

Two runs, as in round A. Each plays the 4784 recorded steps (one per rendered frame: about 80 s at 60 fps;
hit-stop steps are recorded steps too) and stops 1.5 s at each of the 19 marks to capture the picture at the real
camera (21 m):

```
(a) UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
      -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_B_replay.txt
(b) the same with -SunturnDemoReplayKeys   (the levels go through the controller's key reading)
```

Expected in `Saved/Logs/Sunturn.log` (both runs):

```
LogSunturn: replay: feel_playthrough_B_replay.txt loaded (feel lab record, session script): 4784 steps, 19 marks, 63 events, 0 retunes
LogSunturn: replay mark b0_start digest e9f6199f00361917 expected e9f6199f00361917 OK (after 0 updates)
...
LogSunturn: lab 0.5xs: contact port pole_takes_copy (post_1.port) hour 18:30 at x 54.00 y 1.74
LogSunturn: lab feedback: pattern pole_takes_copy low 0.22 high 0.25
...
LogSunturn: replay finished: 4784 updates, 19 marks, events 97/97 matched, digest cbc7a8223cfa5e66 expected cbc7a8223cfa5e66 RESULT OK
```

The 19 marks and their digests (from the record, B.1): `b0_start e9f6199f00361917`, `b1_copy e97d9ea2bad2be67`, `b2_bounce_give 25283cb1541e9118`, `b3_take_younger 39592aa99373f9c8`, `b4_iron fa423c6b1a188daf`, `b5_check_swing b733b37a1f62b6bf`, `b6_give c9c1fc45c4c793e3`, `b7_bell 300672e613851ced`, `b8_overwrite 86ce5852bb17ecff`, `b9_perfect_refused d86f7623734521f2`, `b10_put_out 85735d033816cfb2`, `b11_cap e2925f97c443f35d`, `b12_dry_tock 6a6125ae8398f19a`, `b13_high_bell b1537aa8ea2c966d`, `b14_staircase 2f6e16e03ae82c68`, `b15_sign 02f66425c145c44b`, `b16_seek 92b4226a7d4f975a`, `b17_whiff 1cb8f8818577b457`, `b18_end befe884550c83cc6`; end `cbc7a8223cfa5e66`. (Before B.1 they were other digests, ending `f686f6fec081f832`: a build that prints those has not taken B.1.)

**Tolerance.** The digest is integers only: positions and speeds in millimetres, every flame's hour and kindle step,
the strike's phase and counters, the hit-stop clock (the freeze to come, the remembered contacts and the frozen steps
of the last 120), the pigeon in millimetres with its pause and direction. A compiler that rounds a float differently
should still match; body events are compared within 2 mm, strike events by kind, target, contact, point and grade
exactly and by position within 2 mm. The strike's angles do not use the C library (they are computed with plain
arithmetic, the same bits on every compiler that keeps the switches above), but a different float rounding elsewhere
can still move a decision at an arc's edge: if a mark is MISMATCHED, report the first bad mark and the `replay event
MISMATCH` lines around it (they name the strike event expected and got) and fix nothing.

- Run (b) must also log **no** `replay keys:` warning. A warning there means the controller did not read the
  levels the record has: report the first eight lines as they are.
- Run phase A's record once more too (its digests are unchanged; only its `feel` line changed):
  `-SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_A_replay.txt` -> `RESULT OK`, digest
  `e06ff4bfe487ebf8`. A format-1 record replays with the new layer off.
- And the garden's regression: round 8's keys replay, `-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt
  -SunturnDemoReplayKeys` -> `replay: RESULT OK`.

**The replay pictures.** The engine writes `replay_<nn>_<mark>.png` beside its `ScreenShotNNNNN.png` files. Bring
back, as 1920x1080 JPEG q90, run (a)'s `00` (start), `02`, `05`, `07`, `09`, `13`, `14`, `15` and run (b)'s `18`,
into `docs/handoff/pc_runs/<date>/feel_lab_roundB/`. Their names say what the play-through does there, so they are
**not** blind evidence: for each, say only whether the thing section 9's table names is visible and recognisable at
this camera (yes / hard / no, and why).

## 5. The owner plays (15 minutes on the pad, then 5 on the keyboard)

Note the time (clock) when the owner starts `Sunturn\Hisset.bat`, the keyboard layout (Türkçe Q or Türkçe F) and the
pad. Connect the pad **before** starting. Start plain `Sunturn\Hisset.bat` (no `A`); it opens at the start of the
strip's second zone. **Do not explain anything, do not point at anything, do not name a key**: the gate's first
measures are whether the owner strikes a lamp within 30 s and bounces within 60 s **unprompted** (the record measures
both from the first input). Let them play **15 minutes** with the pad in their hands. Then, only if they agree, **5
more minutes on the keyboard** (say only "biraz da klavyeyle dener misin?"): the gate compares perfect-plant rates on
the pad and on the keyboard. Ask the questions of section 7 **after the keyboard minutes, or right away if the owner
declines them**, never between the two: a question names things the keyboard minutes must find unprompted.

The keys (for you, never read to the owner):

| Key | |
|---|---|
| J / left mouse, pad X | the strike |
| K / right mouse / F, pad LB | the cap |
| S, stick down (within 35 degrees) | down |
| Space, pad A | jump |
| A / D, left stick; Shift | run; walk |
| E, pad B | back to where the session began (zone 2's west end) |
| 1-5, Up arrow, T, F1, F5 | as in round A (blind choices, camera 21 / 15 m, the rumble page, live numbers, reload `feel.json`) |

**The session record.** As in round A: `Saved\SunturnFeel_<yyyy.mm.dd-hh.mm.ss>.txt`, every 10 s, on F5 and at quit.
Phase B records are format 3 (`sunturn_feel_replay 3`): format 2 plus the pad stick (its angle and magnitude) at every
strike and plant press. Bring back every such file **whose name is later than the
time the owner started `Hisset.bat`** into `docs/handoff/pc_runs/<date>/feel_lab_roundB/records/` (the unattended
stills leave idle files of their own: keep them apart in `records/unattended/`). On Linux, `feel_tool replay <file>`
plays a session back and prints the gate's measures: time to the first strike, the first lamp struck and the first
bounce (from the start and from the first input), strike / plant confusions per 10 minutes and every air sweep pressed
over plantable iron, the presses whose stick was within 10 degrees of the plant cone's edge (inside and outside it),
perfect plants on the pad and on the keyboard, the landings after a bounce, hit-stops, and the motor levels of every
pattern.

**Sound.** The strike has no sounds of its own yet. A stand-in click (the garden's `ui_select`) plays on every contact
and once more for the refusal's second pulse; the sub-bass layer and the swell are logged only. So questions 3 and 5
below (the freeze as weight; telling the rumbles apart) and the keyboard comparison are answered **without the real
sound**: write that beside the answers. Watch the log (`lab ...` lines name every strike event; `lab feedback: ...`
lines name the pattern with its two peaks, the sub-bass cue and the flash). If the owner says anything about the
**landing after a bounce**, write it down word for word: since B.1 a bounce that comes down within 1.6 m of its
height (every bollard bounce) lands light, with a thump at most 0.6 of a plain landing's and always under the bounce's
own pulse; a bounce off a ladder bar falls further and still lands hard. The owner's hands judge those two numbers.

## 6. If something feels wrong: tune live with F5 (never edit code on the PC)

`Content\Sunturn\Data\feel.json` holds every number. Change a value in `"strike"` or `"feedback"`, save, press **F5**:
the new numbers act at once and are written into the session record. A broken edit is refused with a log line and
the old numbers stay. Hit-stop lengths must be **even and 4 or more, or 0** (A8.4; anything else is refused). Only
tune if the owner asks for it after the questions; write every change (key, old, new, why) into the report; **do not
commit `feel.json`**. The player's hit-stop option (On / Reduced / Off) is not in `feel.json`; Reduced halves every
freeze and the 16-in-120 cap (at most 8 in any 120; on 32 random barrages it never froze more than On), and Off never
holds the world.

| The owner says | Try |
|---|---|
| the freeze stutters / is too long | `feedback.hitstop_plant_perfect` 8 -> 6, `hitstop_bell` 8 -> 6, `hitstop_flame_gives` / `hitstop_pole_takes` 6 -> 4 |
| the freeze looks like a dropped frame (nothing moves in it) | `feedback.shiver_amplitude` 0.006 -> 0.02 (0.7 px -> 2.3 px at 21 m), `feedback.kick_sweep` 0.01 -> 0.02 |
| no weight in a hit | `feedback.hitstop_iron` / `hitstop_dry_tock` 4 -> 6 |
| the landing after a bounce is still too heavy / now too soft | `feedback.spring_landing_factor` 0.6 (below 1; the thump is this times the smaller of a plain landing's and the bounce's own pulse) |
| a bounce off a ladder bar should land light too / a bollard bounce should land hard | `strike.spring_light_fall` 1.6 m (the fall below the bounce's top that still lands light; a perfect bounce's extra 0.35 m is not counted) |
| the pad buzzes too much / too little | `feedback.level_floor` 0.12 (round 0's floor), the patterns' peaks in `feedback.patterns` |
| round 0 named the shortest felt pulses | `feedback.pulse_floor_low_ms` 67, `pulse_floor_high_ms` 33 (delivered ms) |
| the wrong thing gets struck | `strike.ahead_bonus_deg` 10, `strike.ground_radius` 1.75 (never above 2.0) |
| the bounce misses the iron | `strike.plant_half_width` 0.45 -> 0.55, `strike.plant_depth` 1.10 -> 1.25 |
| a perfect plant is too hard | `strike.plant_perfect_steps` 10 -> 12 |
| the camera jolts | `feedback.kick_sweep` 0.01 / `kick_plant` 0.025 down; `feedback.trauma_bell` 0.15 -> 0.08 |

## 7. The questions (Turkish, word for word, in this order)

After the keyboard minutes (or right away if the owner declined them). If rounds 0 and A were done today, their
questions were asked after their own sessions.

Phase B:
1. "Neler yapabildiğini kendi sözlerinle anlatır mısın?"
2. "Fenere vurmak ve demire çakıp sıçramak elinde nasıl? Karıştırdın mı?"
3. "Vuruştaki kısa donma ağırlık gibi mi, takılma gibi mi?"
4. "Bir sonraki vurulabilecek şeyi uzaktan görebiliyor musun?"
   (At the real camera, 21 m. If the owner hesitates, press the Up arrow once for the 15 m camera and ask once more:
   "Peki şimdi?" Write down both answers.)
5. "Titreşimler birbirinden ayrılıyor mu? Kaç farklı titreşim fark ettin, her biri sana ne söyledi?"
   (If the owner wants to feel them again: the rumble page, T, plays every pattern of 6.1 by number, never by name;
   the log names each one as it plays, so note which numbers the owner tried.)

Always last:
6. "En iyi an neydi? En kötü an neydi? Bir saat daha oynamak ister miydin?"

Bring back the answers **word for word** (Turkish). Do not paraphrase, do not translate in place of the original.
Question 1 is open on purpose: write down every verb the owner names, before question 2 names any.

**The gate of phase B** (binding, the owner plus the records): the owner strikes a lamp within 30 s and bounces within
60 s **unprompted**; the records show **at most 1 strike / plant confusion per 10 minutes** and **pad and keyboard
perfect-plant rates within 15 %**; at the real camera the owner can name the next strikable thing when asked; the
freeze reads as weight, not stutter (asked); the patterns on the owner's pad are told apart (the "no" of a refusal, a
give, a take).

## 8. Bring back (what round B must prove first)

First, in this order: (1) the build is clean, its `/fp:` and `/arch:` switches, and runs (a) and (b) say `RESULT OK`
with the digests above, and phase A's record still says `RESULT OK`; (2) your blind lines for the two stills, written
before you read sections 4 to 9, with what you named and missed; (3) the owner's session records (pad, then keyboard if
they agreed), the last one written at quit; (4) the owner's answers word for word, marked "without the real sound";
(5) the keyboard layout and the pad.

`docs/handoff/pc_runs/<date>/feel_lab_roundB/REPORT.md`: the build result (errors, warnings, changes, the switches);
runs (a) and (b) (the `replay mark` lines, the `replay finished` line, the measures, any `replay keys:` warning); the
two stills with your blind lines, and the replay pictures with your yes / hard / no; the regressions (phase A, the
garden); the session records; the F5 changes, if any; the owner's answers word for word; what you would change. Never
change code beyond the smallest compile fix; never commit `feel.json` or `probe_feel.json` changes from the PC.

## 9. The strip, the aim, and what the play-through struck next (read only after writing your still lines)

What the new files do:

| File | What |
|---|---|
| `Core/st_strike.h/.cpp`, `Core/st_strike_events.h` | the sweep (ground and air arcs, the choice by category then angle, A2.3's margins), the plant (seek, latch, resolve, the absolute apex, perfect 0-10 steps before the resolve), the cap and the put-out (cap held 0.6 s), the meeting grammar of the lamps (R2, R1.4), the check-swing (A10.3); its angles use its own deterministic functions, not the C library's |
| `Core/st_feedback.h/.cpp` | hit-stop (A8: even lengths, repeats, at most 16 frozen steps in any 120; the flame keeps moving), the rumble mixer (6.1: max per motor, classes, ducking, silences, the 0.12 floor, the link bonus cap), two motor levels per frame, camera kicks and the bell's shake (6.3), the keyboard substitutes (6.5: sub-bass cue, a 2-frame flash per high-motor edge: the refusal's "no" flashes twice) |
| `Core/st_feel.h/.cpp`, `feel.json` | every number of 2.5 and 6; the 25 rumble patterns of 6.1 |
| `Shell/Demo/st_feel_lab.h/.cpp` | zone 2 of the strip as strike points (below); the strike and the feedback stepped after the body; in a hit-stop the camera's follow and the coat tail hold too; format-3 records (`sunturn_feel_replay 3`: format 2 plus the stick at every strike press; formats 1 and 2 still replay); the phase B measures |
| `probe_feel.json` | zone 2's still iron as statics, its strike points and lamps (`"strike"`), new looks; HUD keys `J · K · S` (bare: no verb) |
| `feel_playthrough_B_replay.txt` | 4784 steps, 19 marks, 63 body and 34 strike events |
| `Shell/SunturnProbe.h`, `SunturnProbeDemo.cpp` | a phase B session starts at zone 2's west end (x 53.3), `-SunturnFeelPhase=A` keeps rounds 0 and A as they were; zone 2's moving parts, glows and lights drawn with the shapes, glow quads and point lights the garden already uses; strike events and feedback cues logged; a stand-in contact click |
| `Shell/SunturnDirector.cpp` | plays the stand-in contact click (`ui_select`) through `USunturnAudio::PlayUi`, the garden's verified one-shot path |
| `Shell/SunturnPlayerController.cpp` | the stick's down cone calls the core's `st::stick_in_down_cone` (one formula, tested natively) |
| `Sunturn/Hisset.bat` | the keys line gains `J (sol fare), K (sag fare, F), S` and `Kol: A, X, LB, sol cubuk` |

Zone 2, west to east: post 1 burns 18:30 (the first flame the pole can take); bollard 1; post 2 (unlit); bollard 2;
post 3 (unlit); the pigeon walks east of post 3; the cold bell; post 4 burns 07:10; bollard 3; post 5 (unlit; it
takes only a morning hour, and wears a small rose-gold sun above its lantern: an evening pole gets a dry "no", two
flashes and two clicks); bollard 4; the high bell, hung far up between bollard 4 and post 6; post 6 (unlit); two
swinging signs. Posts 1 to 4 carry a brass crown and a sign arm; posts 5 and 6 are plain (ladder bar and lantern only).
Every bollard stands so that an ordinary bounce at a run comes down on the next post's ladder bar. **The high bell is
out of reach of every ordinary bounce on the strip, even with the small lift a strike in the air gives; a perfect
bounce off post 5's ladder bar (from bollard 3 at a run) rises into its reach**: the strip's one reward for a perfect
plant.

The aim is automatic: a sweep takes a lamp first, then a bell, then iron; in the air with down held, the strike is a
plant on iron (ordinary: she springs 1.00 m above the iron; perfect, pressed within 10 steps of the meeting: 1.35 m).
The cap: a tap closes the pole's hood (its flame is out); held 0.6 s standing at a lit lamp, it puts the lamp out.
A cap pressed **before** a strike closes the hood first: the pole meets the lamp capped and copies it. With a lit pole,
a cap pressed **with or after** the strike (up to the contact) waits for the meeting: the flame gives, then the hood
closes (B.1, the designer's ruling: a rolled chord never eats the pole's hour). A bounce that comes down within 1.6 m
of its height lands light (B.1).

| Still | What she struck next, and where |
|---|---|
| `feel_b_start`, `feel_b_dusk` | post 1's lamp (lit, 18:30 at the play-through's start), the post just right of her, above her head |
| `00` b0_start | the same |
| `02` b2_bounce_give | bollard 1 (the low brass cap on the floor ahead), then post 2's lamp from the air |
| `05` b5_check_swing | nothing: the pigeon on the floor right of her makes her gather the pole; then post 3's lamp |
| `07` b7_bell | the cold bell hanging from its gallows ahead, high |
| `09` b9_perfect_refused | bollard 3 (a perfect plant), then post 5's lamp from the ground (it refuses) |
| `13` b13_high_bell | bollard 3, then post 5's ladder bar (a perfect plant), then the high bell, far up ahead |
| `14` b14_staircase | bollard 4, then post 6's ladder bar (the brass sleeve at mid height) |
| `15` b15_sign | the first swinging sign ahead, high |
| `18` b18_end | nothing (the end of zone 2) |
