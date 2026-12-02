# native/demo — the light maquette's logic, natively

Builds and tests the portable logic of the light maquette "Saat Bahçesi"
(`Sunturn/Source/Sunturn/Shell/Demo/`, namespace `stdemo`) without Unreal. Briefs:
`docs/handoff/briefs/demo1_hour_garden.md` (the maquette), `docs/handoff/briefs/demo1_replay.md` (the replay).

| file | what |
|---|---|
| `Makefile` | `make -C native/demo test` (lint + five configurations: gcc17 gcc20 clang17 clang20 asan), `playthrough`, `replay`, `previews`, `clean` |
| `test_demo.cpp` | unit tests of the rules, by rule number (`demo_tests`) |
| `test_replay.cpp` | replay round trips (`replay_tests`): record → parse → replay, flipped inputs, corrupt records, the committed record |
| `demo_script.h/.cpp` | the scripted play-through (driven only through `stdemo::Input`), shared by the tool and the tests |
| `demo_tool.cpp` | `demo_tool play [--record <file>]`, `states`, `dump <state>`, `dump-play` |
| `playthrough.txt` | what `demo_tool play` prints (the test fails if it changes) |
| `make_probe_demo.py` | writes `Content/Sunturn/Data/probe_demo.json` (looks, texts, the `garden` numbers) |
| `draw_state.py` | side-view diagrams of the authored states (`make previews`) |
| `test_rumble_page.cpp` | the feel lab's rumble test page, phase 0 (`rumble_tests`) |
| `test_feel_lab.cpp` | the feel lab strip, phase A (`feel_tests`): the strip's measures and seamless collision, `probe_feel.json`, the update loop, take-off within a step and poses that never touch the body, the coat tail, the rumble page as a mode, the camera, the two blind choices (keys 1-2 run-up, 3-5 length) and F5, the measures (gap falls after a jump apart, first input), records, a ten-second session's record, no teaching text in the owner's words |
| `feel_script.h/.cpp` | the scripted play-through of the strip (driven only through `stdemo::LabInput`) |
| `feel_tool.cpp` | `feel_tool play [--record <file>] [--trace feel <file>]`, `replay <file> [--tolerance <m>] [--trace feel <file>]` (a record from the PC: replayed and checked, events within 2 mm by default for a session, bit for bit for the script record; written again and compared byte for byte, a failure only for the script record; prints the measures), `probe-json`, `dump-strip / dump-route / dump-arcs / dump-landings`. `--trace feel` writes one `st::append_body_trace` line per body step: `make test` runs the play-through twice and its record once and requires byte-equal traces (the brief's determinism check) |
| `feel_playthrough_A.txt` | what `feel_tool play` prints (the test fails if it changes); its record is `Content/Sunturn/Data/feel_playthrough_A_replay.txt` (`make feel_playthrough` regenerates both; `make probe_feel` regenerates `probe_feel.json`) |
| `test_play.cpp` | the playable loop of a combat chapter (`play_tests`; the integration, `Shell/Demo/st_play.h`): the seam's order, the body's dash, checkpoints and her wake, the probe's play data, the changing geometry, the inputs and screens, record format 5, and the first combat record (`play_first_record.txt` on `probe_play_test.json`, compared and replayed by `feel_tool` in every configuration; `make play_record` writes both) |
| `draw_feel.py` | the side-view diagrams of phase A (`make feel_previews` -> `previews/feel_lab/`): `strip.png` the strip with its collision; `arcs.png` the running jump of each jump-length choice (keys 3 / 4 / 5) and a running tap; `landings.png` the landing classes on the strip's real drops; `route.png` the route of the play-through. The brief's "capsules" diagram belongs to phase B (the director's decision 8, 2026-11-27): for phase A this set is complete, nothing is missing |

## The replay record

`demo_tool play --record <file>` writes, while it plays the scripted play-through, everything needed to
play it again and check it: the exact `stdemo::Input` and `dt` of every `Game::update` call, named marks
(capture points), the events the game emitted and state digests. The committed record is
`Sunturn/Content/Sunturn/Data/probe_demo_replay.txt`; `make -C native/demo replay` regenerates it and
`make -C native/demo test` fails when it differs from what the tool writes now (as for `playthrough.txt`).
The reader and the digest are portable (`Shell/Demo/st_demo_replay.h/.cpp`), so the engine uses the same
code: `-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt` (add `-SunturnDemoReplayKeys` to send the
levels through the player controller's key reading).

Format 1 (plain text, one item per line; `#` starts a comment to the end of the line; blank lines are
ignored; updates are numbered from 0):

```
sunturn_demo_replay 1                       format and version (the first line that is not a comment)
config defaults                             the numbers: stdemo::default_config() (== probe_demo.json "garden")
state start                                 Game::set_state() before the first update
counts <updates> <marks> <events>           checked against the data and the end line
in <n> <dt> <move_x> <turn_axis> <turn_notches> <buttons>
                                            the next n updates get this dt and input (run-length);
                                            buttons: H hurry, A astrolabe, E interact, Q companion, - none
ev <update> <kind> <flame> <from> <index> <flag> <hour>
                                            an event of that update, in emission order (Frame::events);
                                            kinds: kindled put_out taper_taken taper_returned lokum_stays
                                            lokum_comes bloom guide_done guide_complete thing_changed
mark <at> <name> <digest>                   a capture point after <at> updates (0 = the start)
end <updates> <digest>                      the last line: the update count and the final digest
```

- **Floats** read back bit for bit: a small integer (`0`, `1`, `-1`) or the IEEE-754 bit pattern as `x` and 8
  hex digits (`x3c888889` = 1/60). No decimal float text, no locale.
- **Digest** (`stdemo::replay_digest`): FNV-1a 64 over integers of the frame: step count; sky hour and every
  flame hour in thousandths of an hour; Lale's and Lokum's positions in millimetres, Lale's facing; Lokum
  staying; the taper's state; each flame's exists / lit / serial; each thing's state and owner; the guide
  ticks and "complete"; the hours alive; the three prompts. Light values, motes and the camera are left out,
  so tuning lamps or exposure on the PC does not invalidate the record.
- `ev` and `mark` lines follow the `in` line that contains their update; the reader checks order, ranges
  and every count, and reports errors as values with the line number (a truncated record: "the record
  ends without its 'end' line", on the line after the last). A Windows checkout (CRLF) and a UTF-8
  byte-order mark are accepted.
- Marks of the standard record: `sec<N>_...` at every section heading of the play-through and
  `street<N>_...` at every "street (...)" summary (section marks fall on the same update as the street
  summary before them, so the engine takes one picture for both).
- Events are compared exactly natively; the engine compares hours within 0.001 h
  (`replay_engine_hour_tolerance`), in case its compiler rounds a float differently.

`replay_tests` proves: the in-process record replays on a fresh game with every mark digest, every event and
the final digest bit for bit (also on a used game put back with `set_state`, and with probe_demo.json's
garden); the committed record equals what the play-through records now and replays; one flipped input
fails at the first mark after it (and every mark before it matches); truncated and corrupt records are
refused with the right line; a replay update allocates nothing.

## The feel lab's records (`sunturn_feel_replay 1`)

The same line grammar and number helpers as above (`#` comments, blank lines, floats as small integers or `x` +
8 hex digits, 16-hex-digit digests, CRLF and a byte-order mark accepted), but one item is one **body step of
1/120 s**, not one frame, so a record does not depend on the frame rate it was played at:

```
sunturn_feel_replay 1
strip defaults                      stdemo::default_strip() (== probe_feel.json "collision")
session <word>                      "script", or the date of the owner's session
feel <digest>                       feel_text_hash of feel.json at the start (information)
preset <keys>                       the blind choices '<run-up>+<length>' (1 or 2, then 3, 4 or 5; the lab starts on 1+4), or '-'
start <x> <y>                       her feet at the start
tunes <n>  + n x  tune <key> <value>    the numbers: feel_defaults() with these fields changed
counts <steps> <marks> <events> <retunes>
in <n> <move> <buttons>             w walk, d down, J/j jump pressed/held, S/s strike, C/c cap, H/h hands, P pad
ev <step> <kind> <detail> <speed> <x> <y> <segment>
retune <at> <preset> <n>  + n tune lines    a switch of keys 1-5 (both choices from then on) or F5, after <at> steps
mark <at> <name> <digest>           stdemo::lab_digest (positions and speeds in mm, the numbers in 1/10000)
end <steps> <digest>
```

The owner's session on the PC is written to `Saved/SunturnFeel_<date>.txt` every 10 s with a mark every 10 s
(`t10s`, `t20s`, ...), on F5, and once more when the lab quits (Esc, closing the window, `-SunturnShotQuit`:
`ASunturnDirector::QuitThroughEngine` and `EndPlay` call `FlushFeelSession`; a ten-second session leaves a whole
record, test `ten_second_session`); `feel_tool replay <file>` replays it, checks every mark, event (within 2 mm: the PC's MSVC
may round floats differently) and the end, writes the record again from the replay and compares it byte for byte
(information only for a session), and prints the measures of phase A.

## The feel lab's blind choice and owner-facing words (the director's decisions, 2026-11-27)

- **Two independent blind choices** (`feel.json` presets with a `group`): keys 1 / 2 the run-up (0.11 / 0.14 s,
  nothing else), keys 3 / 4 / 5 the running jump's length (2.25 / 2.5 / 2.8 m: the same 0.95 m apex, the fall
  gravity in the base ratio to the rise gravity, the landing threshold scaled so the same falls stay light and
  hard). A combination is the preset string `"1+4"` (`st::parse_feel` applies the listed presets in order, at
  most one per group, never a field twice). Nothing on screen names the active choice unless F1 is open; the
  record stores both at the start and every switch with its step; the measures print the time per choice.
- **No teaching text**: the HUD, `Hisset.bat` and KURULUM section 13 name the keys, say that this is a test rig and
  not the game's picture and how to quit, never what the body can do (test `no_teaching_text`). The rumble page
  shows every ACTION 6.1 pattern as a number with its motor levels and length; the names go to the log only
  (`rumble_tests` `later_phase_names_hidden`).
