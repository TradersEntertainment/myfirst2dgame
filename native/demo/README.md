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
