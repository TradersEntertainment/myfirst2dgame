# PC round brief, feel lab phase A: the body in the owner's hands (and the rumble page, if round 0 is not done)

> **Since feel lab phase B (2026-11-28):** the same build opens the lab in zone 2 with the strike layer on. For this
> round start it with **`Sunturn\Hisset.bat A`** (a command window), and add **`-SunturnFeelPhase=A`** to every manual
> command line below that has `-SunturnProbeFile=probe_feel` and no `-SunturnDemoReplay=` (a record chooses its own
> layer). That gives this round's lab: zone 1's start, the strike layer off, format-1 records. See
> `feel_lab_pc_roundB.md` (the top).

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-27 (night) by the
lab-strip engineer of feel lab phase A; brought up to date by the phase's close-out (the director's decisions on
the review: two independent blind choices on keys 1-2 and 3-5, no teaching text, the stick filter, the minimum
jump for a running tap, the foothold set back from the brink, the record flushed at quit; the final report is
`docs/handoff/reports/feel_lab__0A_final.md`). Background: `docs/handoff/briefs/feel_lab.md` ("Phase A - the body",
"The PC round after each phase", "What to ask the owner"), `docs/design/ACTION.md` 2.3 and A1 (every number),
`docs/handoff/briefs/feel_lab_pc_round0.md` (the rumble page and the force-feedback headers).

**Nothing below has run in the engine.** The lab's logic (the body `Core/st_body`, `Core/st_feel`, the strip
`Shell/Demo/st_feel_lab`, the rumble page) is portable C++ tested natively in five configurations
(`make -C native/demo test`); the shell parts compile against the stubs (`bash native/mock_compile.sh`: all passed).

**If round 0 has not been done yet, do it first** (`feel_lab_pc_round0.md`): the same build serves both; its page
now lives in the lab (T / pad View). Do round 0's sections 3, 4 and 6 inside this round's session.

## 1. What is new (this phase)

| File | What |
|---|---|
| `Core/st_feel.h/.cpp`, `Core/st_body.h/.cpp` | **new** core files: the body (ACTION 2.3, A1) and `feel.json` |
| `Content/Sunturn/Data/feel.json` | **new**: every tunable of the body, and the two blind choices: presets "1" "2" (group `runup`: 0.11 / 0.14 s) and "3" "4" "5" (group `length`: 2.25 / 2.5 / 2.8 m) |
| `Shell/Demo/st_feel_lab.h/.cpp` | **new**, portable: the strip, the update loop, the mannequin's blocked poses and coat tail, the camera, the F1 lines, records |
| `Content/Sunturn/Data/probe_feel.json` | **new**: the strip (statics, collision, camera, Turkish texts) |
| `Content/Sunturn/Data/feel_playthrough_A_replay.txt` | **new**: the scripted play-through's record (6132 steps, 17 marks, 5 retunes) |
| `Shell/SunturnProbe.h`, `SunturnProbeDemo.cpp` | the lab runs through the garden's demo entry points when the probe file says `"demo": "feel_lab"` |
| `Shell/SunturnDirectorDemo.cpp` | a lab record's levels go to the controller under `-SunturnDemoReplayKeys` |
| `Shell/SunturnDirector.cpp` | `EndPlay` and `QuitThroughEngine` (Esc, `-SunturnShotQuit`) write the session record once more (a quit keeps the last seconds; a session shorter than 10 s still leaves a file) |
| `Shell/SunturnPlayerController.cpp`, `SunturnFrame.h` | the raw stick and the keyboard's A / D go to the lab separately; the lab applies ACTION 2.2's circular 0.30 deadzone, the length clamp and the 3-step blowback filter (portable `stdemo::StickShaper`, tested natively); keys 1-5 (`EKeys::Four`, `Five` are new, KNOWN) |
| `Shell/Demo/st_demo_replay.h/.cpp` | additive: the number / line helpers are declared in the header (the lab's records use them) |
| `Sunturn/Hisset.bat` | **new**: starts the lab (`-game -fullscreen -SunturnProbeFile=probe_feel`) |

No new engine API beyond `EKeys::Four` / `Five` (KNOWN, the same family as `One`-`Three`). The first shell uses of `FDateTime::Now().ToString()` (KNOWN) and `FPaths::ProjectSavedDir`
from the probe (VERIFIED elsewhere); `FFileHelper::SaveStringToFile` and `LoadFileToArray` as the shell already uses them.

## 2. Pull and build

Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**.

You may fix a compile error with the **smallest change** that makes it compile; report **every** error and warning
(text, file, line) and every change (a diff). Most likely places, first: MSVC warnings in the new portable files
(`st_feel.cpp`'s table of member pointers, `st_body.cpp`, `st_feel_lab.cpp`: C4244 narrowing, C4456 shadowing); a
unity-build clash between the anonymous helpers of `SunturnProbeDemo.cpp` (`FeelToLabInput`, `FeelShapeAsset` ...)
and another shell file. Do not change a number, a rule or a test to make something pass.

## 3. Unattended: the scripted play-through replays in the engine (digest check at every mark)

Two runs, as round 8 did for the garden. Each plays the 6132 recorded body steps (one per rendered frame, so about
100 s at 60 fps) and stops 1.5 s at each of the 17 marks to capture the picture at the real camera (21 m):

```
(a) UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
      -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_A_replay.txt
(b) the same with -SunturnDemoReplayKeys   (the levels go through the controller's key reading)
```

Expected in `Saved/Logs/Sunturn.log` (both runs):

```
LogSunturn: replay: feel_playthrough_A_replay.txt loaded (feel lab record, session script): 6132 steps, 17 marks, 129 events, 5 retunes
LogSunturn: replay mark sec0_start digest efa5ee5a60f9ba33 expected efa5ee5a60f9ba33 OK (after 0 updates)
...
LogSunturn: replay finished: 6132 updates, 17 marks, events 129/129 matched, digest e06ff4bfe487ebf8 expected e06ff4bfe487ebf8 RESULT OK
```

The 17 marks and their digests (from the record): `sec0_start efa5ee5a60f9ba33`, `sec1_run_stop_turn 2f3ebfcadd7fae33`,
`sec2_jumps cb4dbf3cf187141e`, `sec3_wall_steps 7b5070996c799728`, `sec4_ledge_mantle 4a29620887f8eacc`,
`sec5_gap_fall 51b52dc5138f3de1`, `sec6_ceiling d6de3e47037a8538`, `sec7_second_pass eaca99fd3192aa10`,
`sec8_gap_jump 26b585aeed8244f4`, `sec9_drop_roll e342464037dbf7ab`, `sec10_mantle_cancel 5e8e41e3f375e9c7`,
`sec11_drop_hard f092be79c64f2e19`, `sec12_void_cut 9c4b60da860b3692`, `sec13_coyote c93e4e5f44134297`,
`sec14_buffer 776f232d7cd6dfa2`, `sec15_choices f4f421d704c97555`, `sec16_end c4607b5f1d3b7506`.
The digest rounds positions and speeds to millimetres, so a compiler that rounds a float differently should
still match; the events are compared within 2 mm. The log also prints the measures at the end (`replay measures ...`).

- Run (b) must also log **no** `replay keys:` warning. A warning there means the controller did not read the
  levels the record has: report the first eight lines as they are.
- On a MISMATCH: report the first bad mark, the `replay event MISMATCH` lines around it, and fix nothing.
- Pictures: the engine writes `replay_<nn>_<mark>.png` beside its `ScreenShotNNNNN.png` files. Bring back, as
  1920x1080 JPEG q90, run (a)'s `00` (start), `04` (the ledge mantle), `08` (the gap jump), `09` (the roll),
  `12` (the void), `15` (the blind choices), and run (b)'s `16`, into `docs/handoff/pc_runs/<date>/feel_lab_roundA/`.
  Look at each and say in one line what you see: the white strip, the mannequin (a white figure with a darker
  coat tail and a brass-tipped pole), the camera at 21 m (about 16 m of the strip across the picture).

Also one still of the strip without HUD at the start, at the real camera:

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnProbeFile=probe_feel -SunturnNoHud -SunturnShot=20 -SunturnShotName=feel_start -SunturnShotQuit
```

And the garden's regression (the input and replay changes must not change it): round 8's keys replay,
`-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys` -> `replay: RESULT OK`.

## 4. The owner plays (at least 10 minutes, without help)

Note the time (clock) when the owner starts `Sunturn\Hisset.bat`, and the keyboard layout the owner uses
(**Türkçe Q or Türkçe F**: the keys are bound by letter, so on an F keyboard A / D / S / E / T sit elsewhere).
Start `Sunturn\Hisset.bat` (its window prints that this is a test rig and not the game's picture, and the keys;
the HUD shows the keys at the bottom right, keys only, never what the body can do: the director's decision 3). **Do not explain anything before they play**: the gate's first
measure is whether the owner jumps and lands within 10 s of their first input without instructions. Let them play
at least 10 minutes. The table below is for you, not to be read to the owner:

| Key | What |
|---|---|
| A / D, left stick | run (Shift or a light stick: walk) |
| Space, pad A | jump (held: higher; a tap, running or standing, is a 0.35 m hop) |
| S, stick down | down (on the ground it never brakes; not on the owner's screen) |
| E, pad B | back to the start of the strip (only on the ground) |
| 1, 2 | the first blind choice: the run-up, 0.11 s (1) or 0.14 s (2); nothing else changes |
| 3, 4, 5 | the second blind choice: the running jump's length, 2.25 m (3), 2.5 m (4), 2.8 m (5); the same 0.95 m apex, the same falls light; nothing else changes. The lab starts on 1 + 4. The screen only says "ayar seçildi"; F1 names both choices |
| Up arrow, d-pad up | camera 21 m <-> 15 m (the action-zone camera) |
| T, pad View | the rumble test page (phase 0) |
| F1 | the live numbers (the body box drawn around her, the last landing's speed and class, the timers) |
| F5 | reload `feel.json` |
| Esc | quit |

Ask the owner to try each setting for a while: first keys 1 and 2 (say only "1 ve 2 iki ayar"), later keys 3, 4
and 5 ("3, 4 ve 5 üç ayar"). Do not tell them what a key changes or which one is which; the two choices are
independent, so a key of one never changes the other. If they open F1, that is fine, but it names the choices:
for the blind choice, ask them to close it. The log writes every switch (`lab <t>s (step <n>): key <k> -> blind
choices '<runup>+<length>'`) and the session record stores the choices at the start and every switch with its step.

**The session record.** The lab writes everything the owner does to
`Saved\SunturnFeel_<yyyy.mm.dd-hh.mm.ss>.txt` (every 10 s, on F5, and once more at quit: Esc, closing the window,
`-SunturnShotQuit`). Bring back every such file
**whose name is later than the time the owner started `Hisset.bat`** into
`docs/handoff/pc_runs/<date>/feel_lab_roundA/records/`. The unattended still of section 3 also runs the live lab
for about 20 s and leaves an idle `SunturnFeel_*` file of its own: leave that one out (or put it in a separate
`records/unattended/` folder and say so). On Linux, `native/demo/build/gcc20/feel_tool replay <file>` plays a
session back within 2 mm (a record written by MSVC may round floats differently from the Linux compilers; the
byte-for-byte rewrite is printed as information only for a session) and prints the gate's measures (time from
the first input to the first jump and landing, falls into the 2.4 m gap split into "after a jump" and "walked or
dropped in", landings by class, time per blind choice, pad vs keyboard). Run
`feel_tool` only if you have it; otherwise just bring the files.

## 5. If something feels wrong: tune live with F5 (never edit code on the PC)

`Content\Sunturn\Data\feel.json` holds every number of the body. Open it in Notepad, change a value in `"body"` (or in
a preset's `"body"`), save, press **F5** in the lab: the new numbers act at once, the body stays where it is, the
change is written into the session record. A broken edit (a typo, a value out of range) is refused with a line in
the log (`F5: feel.json NOT applied ...`) and the old numbers stay. Only tune if the owner asks for it after the
questions, and write every change (key, old value, new value, why) into the report. **Do not commit `feel.json`**;
the director decides. Useful knobs (ACTION 2.3):

| The owner says | Try |
|---|---|
| floaty, slow in the air | `jump_apex_steps` 47 -> 43, or `fall_gravity` 22.5 -> 25 (in `body`; keys 3 and 5 override these four length numbers with their own) |
| stiff, heavy | `jump_apex_steps` 47 -> 50, `hang_gravity_mult` 0.65 -> 0.55 |
| the jump is too low / too high | `jump_apex_run` 0.95 (and `jump_apex_stand` 0.50); **never below 0.90**: the 1.2 m ledge from the terrace (y 0.54 to 1.74) needs the feet within `mantle_reach_below` 0.30 of its lip, and at 0.85 or lower the platform, the 2.4 m gap, F and the 2.2 m roll cannot be reached at all |
| the stop is too abrupt / slides | `stop_skid` 0.10 -> 0.14 / 0.07 |
| sluggish start | `run_accel_time` 0.11 -> 0.09 (while key 2 is chosen its 0.14 overrides `body`: tune preset "2" too) |
| landings feel punishing | `hard_landing_speed` 7.2 -> 8.0, `hard_recovery_steps` 12 -> 8 |
| cannot steer in the air | `air_control` 0.40 -> 0.55 |

## 6. The questions (Turkish, word for word, in this order, after at least 10 minutes without help)

If round 0 is done in this session, ask its two questions first, after the rumble page:
1. "Kolu iki ayrı motor gibi hissediyor musun, ağır olanı ve ince olanı?"
2. "En kısa hangi titreşimi hâlâ hissediyorsun?"
   If the answer names only one motor, ask once: "Ağır motorda da, ince motorda da en kısa hangisi?" (the phase 0
   gate needs one floor per motor; record the delivered milliseconds of round 0 section 4).

Phase A:
3. "Zıplama senin mi, yoksa yüzüyor mu, yoksa taş gibi mi?"
4. "Bu iki ayardan (1, 2) hangisi daha iyi?"
5. "Bu üç ayardan (3, 4, 5) hangisi daha iyi?"
   (The brief's single question "Bu üç ayardan (1, 2, 3) hangisi daha iyi?" became these two with the director's
   decision 2: the blind choice is two independent choices.)
6. "Yere inişte bir şey seni rahatsız etti mi?"

Always last:
7. "En iyi an neydi? En kötü an neydi? Bir saat daha oynamak ister miydin?"

Bring back the answers **word for word** (Turkish). Do not paraphrase, do not translate in place of the original.

**The gate of phase A** (binding, the owner plus the records): the owner jumps and lands within 10 s without
instructions (the record shows it: `first input to first jump`, measured from the first input, not from the
load); calls the jump "hers" (not floaty, not stiff); picks a run-up (1 / 2) and a length (3 / 4 / 5) blind;
the record shows **no more than two falls into the 2.4 m gap** (the lab counts every landing on the lower path
from the lips and, apart, those whose stretch began with a jump, i.e. missed jumps: report both counts, and say if
a fall was deliberate; which count the gate reads is the designer's call, see the final report). Optional: two or three people the owner chooses play
the same 10 minutes; they can only raise a concern.

## 7. Bring back (what round A must prove first)

First, in this order: (1) the build is clean and runs (a) and (b) say `RESULT OK` with the digests above;
(2) the session records of the owner's play, every one written after `Hisset.bat` started, the last one written at
quit (its `end` line's step count should match the session's length); (3) the owner's answers word for word,
questions 4 and 5 included; (4) the keyboard layout and the pad used. Then the rest:


`docs/handoff/pc_runs/<date>/feel_lab_roundA/REPORT.md`: the build result (errors, warnings, changes); runs (a) and
(b) (the `replay mark` lines, the `replay finished` line, the measures, any `replay keys:` warning); the start still
and the replay pictures with one line each about what you see; the garden regression; the session records; the F5
changes, if any; the owner's answers word for word; what you would change. Never change code beyond the smallest
compile fix; never commit `feel.json` or `probe_feel.json` changes from the PC.
