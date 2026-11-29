# The silent path: how every PC round runs the game (binding since B-029, proved in round K2)

From the creative director, 2026-11-28. Every PC brief cites this page. It exists because a helper's synthetic keys
once went into the owner's chat window while he sat at the PC (`docs/BUGS.md` B-029).

## The rules
1. **No synthetic key, click or focus change** unless, immediately before EACH one, the foreground window is
   verified to belong to the game process the helper started. If it does not: stop, send nothing more (no Esc),
   end the game by its process id.
2. **No visible game window and no input while the owner is at the PC.** Before any step that shows a window: no
   keyboard or mouse input for at least ten minutes (`GetLastInputInfo`), or his own words in the helper's session
   that he has left the screen.
3. **The silent path first.** A round is written so that it needs no key, no window and no sound. What cannot be
   checked that way is listed in the brief under "needs the screen" and waits for rule 2.

## The launch line (round K2's report, proved: no visible window, foreground unchanged, a true 1920x1080 capture)
```
Start-Process -WindowStyle Hidden -FilePath "<engine>\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"<project>\Sunturn\Sunturn.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffScreen -nosplash -nosound -ExecCmds="r.SetRes 1920x1080w" -SunturnProbeFile=probe_feel <switches>'
```
- **Never `-log`**: its console window is visible and takes the focus. Read `Saved\Logs\Sunturn.log` afterwards.
- Always under the **watchdog** (the helper's local `.render-scratch\silent.ps1`): poll every 100 ms; if any
  top-level window of the game process becomes visible, or the foreground window comes to belong to it, end the
  process at once by its id. That run has failed; no further try while he is there.
- Without `-ForceRes -ExecCmds="r.SetRes 1920x1080w"` the off-screen frame is 888x500.

## What the shell offers without a key
| need | switches |
|---|---|
| a still of the start, nothing pressed | `-SunturnShot=<seconds> -SunturnShotName=<tag> -SunturnShotQuit` (10 s lets the exposure settle) |
| a play-through and its check | `-SunturnDemoReplay=<record in Content/Sunturn/Data>` (never with `-SunturnDemoReplayKeys`); the log ends `digest <a> expected <b> RESULT OK` |
| stills along a play-through | the replay's own pictures at its marks (the goal record has 8) |
| a changed value | edit the data file and start again, one start per value (in place of F5) |
| the other zone | `-SunturnFeelPhase=A` |

## What still needs the screen (and so waits for rule 2)
A human hand on the keys or the pad; rumble; the frame-rate line (F1); a real full-screen start; the packaged
exe's first start as a friend would see it.

**Off-screen captures can be trusted for looks** (PC round L, 2026-11-29,
`docs/handoff/pc_runs/2026-11-29/feel_lab_roundL/SCREEN.md`): one on-screen still beside an off-screen one at
identical settings gave the same lane, wall, house row, posts and figure to the first decimal.

**When a round uses the screen** (rule 2 met): every start with `-nosound` at night; a test folder is deleted
only after the game has exited (a partial delete under a running game left a crash report in round L); a waiter
on `GetLastInputInfo` (ten idle minutes, at most 110 minutes) can start the window without anyone telling the
helper, and the idle time is read again before every step.
