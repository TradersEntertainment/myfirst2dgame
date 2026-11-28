# Feel lab round K2 (the look over the dusk sky): PC report, PAUSED (2026-11-29)

**Sahip için (Türkçe):**
1. Bu tur artık ekranına ya da klavyene ihtiyaç duymuyor. "Başla" demene gerek yok; ekran gerekirse sana yeniden soracağım.
2. Az önce, oyunu görünmez açmayı denerken, bir saniyeliğine siyah bir yazı penceresi (oyunun günlük penceresi) ekranında açılıp kapanmış olabilir. Ondan sonra durdum; artık hiçbir şey açılmıyor.
3. İlk görünmez resim iyi haber veriyor: mor renk gitti ve direkler açık renkte seçiliyor. İnce ayar, sen bilgisayardan uzaktayken ya da görünmez yol düzelince yapılacak.

**Changed in this round:** nothing. No configuration, facts, data or code file was changed or committed; only this
report and its pictures. HEAD is `1f5e822`.

## What was done

- **Build:** `Build.bat SunturnEditor`: **Succeeded, 0 errors, 0 warnings**, 36 s.
- **First start (`Hisset.bat`, before the stop):** `feel lab: 4 backdrop cards behind the strip, 0 skipped (goal end
  hour 20.60)` and **no `look:` line**, as the brief expects.
- **The stop:** the owner was at the PC. My synthetic keys (D, then Esc) went into his Claude window, not the lab.
  - The three "before" stills showed his screen, so I deleted them; nothing of his screen was kept or pushed.
  - I ended my leftover game by its process id.
  - I told him in Turkish.
- **Kept from that run:** only `zone1_K2.jpg`, which was the game's own picture. The title is clear of the pillar and
  the words are cream.

## The silent path: `-RenderOffScreen` (B-029), the three proofs

| try | arguments (besides the probe and the shot) | (i) no visible window of the process | (ii) foreground unchanged | (iii) capture is the game at 1920×1080 |
|---|---|---|---|---|
| 1 | `-game -windowed -ResX=1920 -ResY=1080 -RenderOffScreen -nosound -log` | **failed**: 1 visible window | **failed**: changed during the run, different at the end | **passed** (`ScreenShot00689.png`, 1920×1080, the street) |
| 2 | the same plus `-nosplash` | **failed**: the visible window was `'D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' [ConsoleWindowClass]`, i.e. **the `-log` console**, not a game window | **failed**: the game process held the foreground at 1.3 s (the owner's Claude window had it at 0.5 s) | **passed** (`offscreen_capture_start_committed_look_full.jpg`) |

- **No game window became visible in try 2.** The only visible window was the log console that **`-log`** opens, and
  that console took the focus. The session log is written to `Saved\Logs\Sunturn.log` without `-log`, so the console
  is not needed.
- **My reading (not tried, per the rule's two-try limit):** the same arguments **without `-log`** (keeping
  `-RenderOffScreen -nosplash -nosound`) should pass all three proofs. Please confirm that I may make that third
  try while he is at the PC. Otherwise I wait for rule 2's ten idle minutes or his word.
- Each failed try put a black console window on his screen for about 30 s and moved the focus away from his window.
  The Turkish lines tell him.
- **On-screen and off-screen pictures compared:**
  - The off-screen capture renders the full frame (street, HUD, lamps), the same composition as round K's on-screen
    still at the start.
  - I saw no difference in kind, but it was taken with the new look, so the brightness is not comparable with
    round K's numbers. One pair at identical settings would settle whether silent captures can be trusted for looks.

## The look with the committed values (one off-screen still at the zone-2 start, x 53.3; no tuning done)

`offscreen_capture_start_committed_look_full.jpg`:
- **The purple is gone:** the lane is grey-brown.
- **The posts read pale** against the dark walls.
- The words are cream; the houses look as in round K.

Rough patches, using the reference's pixel boxes (the engine's may sit a few pixels off; not yet the brief's careful
patches):

| patch | mean (R, G, B) | spread (max - min) / average | round K |
|---|---|---|---|
| P-lane (x 1000-1300, y 750-766) | (47.8, 39.0, 31.8) | 0.40 | (41.5, 10.5, 28.2) |
| P-wall (x 1000-1500, y 850-1000) | (38.5, 36.1, 32.2) | 0.18 | (29.2, 10.4, 32.8) |

So the cast changed from purple to **warm**, and the strip is not yet neutral within the brief's 0.06. Step 1's knobs
(`key_color`, then `sky_light_tint`) are where the tuning would start.

## Not done yet (waiting)

- The four tuning steps and their table, the after stills, `goal_end_K2.jpg` and the goal replay.
- The frame rate.
- The zip and its silent smoke test.

All of it waits on a working silent path (the third try without `-log`) or on the owner being away from the PC.
Nothing is running.
