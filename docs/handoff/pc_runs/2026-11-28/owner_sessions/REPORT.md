# The owner's feel lab sessions on this PC (2026-11-28): none found

- **How long he played, on this PC: 0 s.** There is no session record that is not mine, and no engine launch that is
  not mine.
- **What he did and what stands out about his jumps:** cannot be read here: nothing of his play was recorded on
  this PC.
- Most likely he played somewhere this search cannot see: the zip on another computer, or a Windows account whose
  folders my session cannot read. Please ask him where he played. If it was another computer, the records are in
  `%LOCALAPPDATA%\Sunturn\Saved\SunturnFeel_*.txt` **there**.

## Where I looked (read-only)

- `C:\Sunturn\Sunturn\Saved\SunturnFeel_*.txt` (`Hisset.bat`, the editor) and
  `%LOCALAPPDATA%\Sunturn\Saved\SunturnFeel_*.txt` (the packaged exe).
- A recursive search for `SunturnFeel_*.txt` over `C:\Users`, `C:\Sunturn` and `D:\`. Other accounts' profile
  folders under `C:\Users` are not readable from this session: the search reported access errors there and
  skipped them.
- The engine logs `Sunturn\Saved\Logs\Sunturn*.log`. The first command line of every launch today is mine:
  14:55, 14:58, 17:03-17:15 and 18:47 (the replays, stills, rumble page and Hisset checks). The 18:37-18:47 files
  without a header are UnrealPak / packaging logs.

## Every record found, and why each is mine

| file (local start) | where | seconds | whose |
|---|---|---:|---|
| 14.25.26 | editor | about 25 | mine: round A's unattended still (`-SunturnShotQuit`) |
| 14.55.41 | editor | about 130 | mine: round 0's rumble page (driven by SendKeys) |
| 14.58.39 | editor | about 245 | mine: round A's `Hisset.bat` check (idle, one jump, Esc) |
| 17.06.46, 17.07.28 | editor | about 25 each | mine: round B's two stills |
| 17.15.31 | editor | about 10 | mine: round B's `Hisset.bat` check (one J, Esc) |
| 18.48.02 | editor | about 10 | mine: the editor-path check after the plugin change (one J, Esc) |
| 18.17.13, 18.18.23 | packaged | under 120 | mine: M0-F's first launches (the firewall dialog took the focus) |
| 18.19.44 | packaged | about 30 | mine: M0-F's F-key test |
| 18.29.30 | packaged | about 15 | mine: M0-F's key test (Space, K, E, J) |
| 18.39.35 | packaged | about 10 | mine: M0-F2's smoke test of the 98632c1 zip (one J) |
| 18.42.59 | packaged | about 10 | mine: M0-F2's smoke test of the 498f270 zip (J, Space) |

Every one of them is a few kilobytes, starts and ends at times my reports name, and holds only the few inputs I sent.
No record was copied: `records/` stays empty until his records are found.
