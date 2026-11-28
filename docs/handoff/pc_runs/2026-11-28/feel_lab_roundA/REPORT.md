# Feel lab, round A (the body on the white strip) + round 0: PC report, 2026-11-28

**Sahip için (Türkçe):**
1. `C:\Sunturn\Sunturn` klasöründeki **`Hisset.bat`** dosyasına çift tıkla (önce kolunu bağla). 30-60 saniye içinde tam
   ekran açılır: beyaz bir şerit, üzerinde ucu pirinç bir sırık tutan gri bir figür. Bu bir hareket denemesi, oyunun görüntüsü değil.
2. Kolun sol çubuğuyla (ya da A / D) koş, A tuşuyla (ya da Boşluk) zıpla. 1-2 ve 3-4-5 tuşları iki ayrı ayar seçer,
   T titreşim sayfasını açar, **Esc ile çıkarsın**. En az 10 dakika kendi kendine oyna.
3. Sonra yardımcıya söyle. O sana yedi kısa soru soracak ve senin oyununun kaydını (`Saved\SunturnFeel_...txt`) yönetmene götürecek.

Built commit `2af2916` (branch `claude/quirky-pascal-11u958`). `git diff --stat 9ae78f1..HEAD -- Sunturn native`
printed **nothing**: only documents and pictures have changed since the gate's commit. Round 0's own report is
`../feel_lab_round0/REPORT.md`.

## Summary first (section 7 of the brief)

1. **Build:** clean, **0 errors, 0 warnings, 52 s**; no change to code.
2. **Run (a)** (levels straight into the lab): **RESULT OK**.
   - 17/17 marks, events 129/129, every digest as in the brief.
   - Final digest `e06ff4bfe487ebf8`. Exit 0.
3. **Run (b)** (`-SunturnDemoReplayKeys`): **RESULT FAILED**, twice, identically. One key press is lost; details below.
4. **Owner's session records and answers:** none. The owner was not at the PC, and **no pad is connected**.
   This is the owner's next step.
5. **`Hisset.bat` works from a double-click:**
   - it opens a full-screen window titled "Sunturn";
   - the keyboard's Space made her jump and land (in the record);
   - Esc closed it in 1.6 s, and the session record was written at quit.
   Pad input could not be tested (no pad).

## 1. Build

`Build.bat SunturnEditor Win64 Development -Project=...Sunturn.uproject -WaitMutex` (Derle.bat's own call, without its
`pause`): `Result: Succeeded`, total 52.09 s, 17 actions, **no warning, no error** (the log has no line with
"warning"). The new files compiled as they are:
- `st_body.cpp`, `st_feel.cpp`, `st_feel_lab.cpp`;
- `SunturnProbeDemo.cpp`, `SunturnPlayerController.cpp`, `SunturnDirector.cpp`, `SunturnDirectorDemo.cpp`;
- the two flagged files `SunturnProbeKf1.cpp` and `SunturnSkelTest.cpp`.

No unity clash.

## 2. Run (a): RESULT OK

`UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_A_replay.txt`
- Exit code 0. Wall time 144 s, of which 73.5 s is the replay.
- Log (the LogSunturn lines): `replay_a_log.txt`.

```
replay: feel_playthrough_A_replay.txt loaded (feel lab record, session script): 6132 steps, 17 marks, 129 events, 5 retunes
replay mark sec0_start digest efa5ee5a60f9ba33 expected efa5ee5a60f9ba33 OK (after 0 updates)
... all 17 OK (sec1 2f3ebfcadd7fae33 ... sec16_end c4607b5f1d3b7506) ...
replay marks: 17 OK, 0 MISMATCH; event mismatches: 0
replay finished: 6132 updates, 17 marks, events 129/129 matched, digest e06ff4bfe487ebf8 expected e06ff4bfe487ebf8 RESULT OK
```

Measures as logged:
- played 51.10 s, standing still 7.30 s;
- first input to first jump **2.77 s**;
- jumps 21, coyote 1, walk-offs 6, take-off latency at most 0 steps;
- landings light / hard / roll 18 / 2 / 1, fastest 9.50 m/s;
- mantles 5 (1 cancelled), rolls 1, turn skids 1, head bumps 1, corner corrections 1;
- **falls into the 2.4 m gap 1 (after a jump 0, walked or dropped in 1)**, crossings 1, void cuts 1, E 1;
- presses keyboard / pad 23 / 0, retunes 5.

**Frame pacing:** 6132 updates in 73.5 s of real time, which is 83 per second with the still pictures included. In
the windowed lab without a frame cap the rumble page ran at 126-151 fps (round 0's log). I did not measure frame
times beyond that.

## 3. Run (b): RESULT FAILED, one lost press (reported, nothing fixed)

The same command plus `-SunturnDemoReplayKeys`. Exit 0, 108 s. Log: `replay_b_log.txt`. A second run, `replay_b2_log.txt`,
gave **identical** lines and final digest.

```
replay mark sec7_second_pass digest eaca99fd3192aa10 expected eaca99fd3192aa10 OK (after 2218 updates)
Warning: replay keys: update 2218 got [move 0.0000 h], the record has [move 0.0000 H h]
Warning: replay event MISMATCH step 2282: expected nothing, got footstep detail 1 speed 3.6000 at (43.053, -0.460) segment 17
Warning: replay event MISMATCH step 2303: expected footstep detail 0 speed 3.6000 at (31.657, 0.000) segment 3, got nothing
Warning: replay event MISMATCH step 2324: expected nothing, got footstep detail 0 speed 3.6000 at (44.313, -0.460) segment 17
Warning: replay event MISMATCH step 2336: expected took_off ... at (32.617, 0.000) ..., got took_off ... at (44.643, -0.460) ...
replay mark sec8_gap_jump digest 6b488b5dbdc671e6 expected 26b585aeed8244f4 MISMATCH (after 2550 updates)
... sec9 to sec16 MISMATCH ...
Warning: replay keys: 1 updates got other levels than the record
replay marks: 8 OK, 9 MISMATCH; event mismatches: 62
replay finished: 6132 updates, 17 marks, events 73/129 matched, digest c576b4fa8047515e expected e06ff4bfe487ebf8 RESULT FAILED
replay keys: 0 frames waited for the controller to read the levels
```

- **First bad mark:** `sec8_gap_jump`, which is `6b488b5dbdc671e6` against `26b585aeed8244f4`.
- **The only `replay keys:` warning:** update 2218 (the first line above), plus the summary line. There are no other
  key lines.
- **What it is:**
  - The record's step right after mark `sec7_second_pass` is `in 1 0 Hh`: a *press* of hands (E / pad B, "back to
    the start").
  - The controller delivered only the held level `h`. So the body never went back to the start (it stayed at
    x ≈ 43 instead of 31), and everything after differs.
  - `sec7_second_pass` is the **only** mark in the record followed directly by a press step, and it is the only place
    that fails. Every other input level matched (6131 of 6132 updates).
- **My reading (not verified, for the director):**
  - In `SunturnPlayerController.cpp` the replay edge is `bHandsEdge = bHandsNow && !bReplayHandsPrev`, which sets
    `Pending.bHandsPressed` (:476-505).
  - `ConsumeInput()` clears `bHandsPressed` (:653).
  - During the mark's 1.5 s picture pause the director already hands the controller the *next* step's levels
    (`SetReplayKeys(ToFeelReplayKeys(...NextStep))`, `SunturnDirectorDemo.cpp:397`). The rising edge then probably
    happens on a paused frame and is consumed without a lab step; after the pause only "held" remains.
  - The garden's keys replay is unaffected (below), which fits: the bug needs a press on the first step after a mark.
- Run (a) proves the body itself replays bit for bit on MSVC; this is a fault of the key-replay harness, not of the
  body. Per the brief I changed nothing.

## 4. Pictures (run a, 1920×1080, JPEG q90; camera at 21 m, about 16 m of strip across)

| file | what I see |
|---|---|
| `feel_start_nohud.jpg` | **The still from `-SunturnNoHud -SunturnShot=20 ... -SunturnShotQuit`.** The strip without HUD: the tall wall at left, the figure at its foot with the brass-tipped pole over the shoulder, steps and the high block to the right. **Note:** `-SunturnShotName=feel_start` did not rename the file; it stayed `ScreenShot00322.png`. |
| `a_00_start.jpg` | the same start with the HUD: the title "His laboratuvarı — hareket denemesi", "kayıt oynatılıyor — dokunma", and the key panel at the bottom right |
| `a_04_ledge_mantle.jpg` | the figure standing on top of the high block after the mantle, arm and pole raised |
| `a_08_gap_jump.jpg` | the figure on the small floating platform, coat tail flying out to the left |
| `a_09_drop_roll.jpg` | further right: the figure walking away from the steps; the dark slot of the void in the floor below her right |
| `a_12_void_cut.jpg` | the posts and the big block; the void cut, a dark shaft, at the lower left |
| `a_15_choices.jpg` | the three big blocks of the choice section; the figure between the first two |
| `b_16_end.jpg` | run (b)'s end. Because (b) diverged, this is **not** the recorded end position: it is where (b)'s body was |

- The mannequin reads as a **charcoal-grey** figure on the light strip, not white. The body is grey, the coat tail
  darker, and the pole dark with a brass tip.
- In `a_15` and `b_16` there is faint dark text at the lower left (probably the "ayar seçildi" line) that is
  almost unreadable against the dark floor.

## 5. Garden regression

`-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys`: **RESULT OK**.
- 10 marks OK, events 71/71, digest `a94078ac4b25c0dc` (the same as round 8); exit 0.
- No `rumble: on` line.
- Log: `garden_keys_log.txt`.

## 6. `Hisset.bat` for the owner

- I ran `cmd /c Sunturn\Hisset.bat`, as a double-click would. The log's command line was
  `-fullscreen -SunturnProbeFile=probe_feel -game`.
- The window "Sunturn (64-bit Development PCD3D_SM6)" opened full screen; the feel lab was ready in under a minute.
- With keys sent to the window:
  - Space gave `lab 242.11s: took_off jump vy 3.81`, and the record has `took_off` / `landed`.
  - Esc ended the process in 1.6 s, and the record ends with `end 29297 1f7c22db40ba9197`.
- My synthetic D taps were too short to move her (`move 0` in the record), so running from the keyboard was not shown
  by this test. Jumping was.
- **No pad was connected, so pad input is untested.** The engine sees XInput pads through the "XBOX Synthetic Gamepad
  Bus" driver, which is installed.
- The .bat's console prints its keys and returns at once; the game stays open. This is correct for a double-click.

## 7. Session records

The owner did not play, so there are no owner records. My own three sessions are in `records/unattended/` (not the
owner's; leave them out of the gate):
- `14.25.26`: the start still;
- `14.55.41`: the rumble page run;
- `14.58.39`: the `Hisset.bat` test.

## 8. Not done in this round, and why

- **The owner's 10 minutes, the seven questions, the blind choices, and round 0's two questions.** The owner was not
  at the PC and no pad is connected. These are the next step, below.
- **F5 tuning:** none. `feel.json` and `probe_feel.json` are unchanged.
- **`feel_tool`:** not on this PC.

## 9. What the owner does next (and the helper with him)

1. Connect the pad. Say which one: maker, model, wired or Bluetooth.
2. Start `Sunturn\Hisset.bat`. The helper notes the time and the keyboard layout (Türkçe Q or F) and explains
   **nothing**.
3. Round 0 first: T / View opens the rumble page; play the ladder and the pulses; then ask the two round-0 questions
   word for word. Do the stop-at-quit step (item 9, Space, Esc at once) and Alt+Tab while an item plays.
4. Then at least 10 minutes of play, and the questions 3-7 of the round A brief, word for word.
5. Bring back every `Saved\SunturnFeel_*.txt` newer than the start time.

## 10. What I would change

1. **The key-replay edge across a mark pause (section 3).** Either do not hand the next step's levels to the
   controller while a mark pauses, or keep a press edge pending until a lab step consumes it. Then run (b) again.
2. `-SunturnShotName` is not applied to the feel lab's still.
3. The faint lower-left text in the choice section could use the HUD's light colour.

## Files

- `REPORT.md` (this file); `feel_start_nohud.jpg`; `a_00`, `a_04`, `a_08`, `a_09`, `a_12`, `a_15`, `b_16` `.jpg`.
- `replay_a_log.txt`, `replay_b_log.txt`, `replay_b2_log.txt`, `garden_keys_log.txt`: the LogSunturn lines only, with
  the profile path shown as `%USERPROFILE%`.
- `records/unattended/*.txt`.
- Round 0: `../feel_lab_round0/REPORT.md`, `rumble_log.txt`.
- The edited `docs/ue_api_facts.json` and `docs/UE_API_FACTS.md`.
