# Feel lab round K2 (the look over the dusk sky): PC report, 2026-11-29

**The silent path (B-029; proved here, use it in every brief):**

```
Start-Process -WindowStyle Hidden -FilePath "D:\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList '"C:\Sunturn\Sunturn\Sunturn.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffScreen -nosplash -nosound -ExecCmds="r.SetRes 1920x1080w" -SunturnProbeFile=probe_feel <-SunturnDemoReplay=... | -SunturnShot=10 -SunturnShotName=<tag> -SunturnShotQuit>'
```

This line runs under a watchdog that polls every 100 ms and ends the process by its id if any of its windows becomes
visible or it takes the foreground. My script for it is `.render-scratch\silent.ps1` (local, not committed). No `-log`.

**Sahip için (Türkçe):**
1. Bu tur ekranına, klavyene ya da hoparlörüne hiç dokunmadan bitti. Oyun görünmez bir pencerede, tuşsuz ve sessiz çalıştı.
2. Akşam sokağındaki mor renk gitti. Şerit artık nötr gri, direkler açık renkte seçiliyor, evler resimdeki parlaklıkta.
3. Yeni zip bu turda yapılmadı. Bu ayarlar bir sonraki yapıyla (canlı beden turu) gelecek.

**Changed in this round:** no configuration, facts, data or code file was committed. `probe_feel.json` was changed
only in the working copy for the trials and restored with `git checkout` after each batch; git shows it clean. HEAD is
`1f5e822` (the earlier paused part of this report: build clean, the stop when the owner was at the PC).

## The silent path: the proofs

| try | arguments | (i) no visible window | (ii) foreground unchanged | (iii) the game at 1920×1080 |
|---|---|---|---|---|
| 1 | `-RenderOffScreen -nosound -log` | failed (the `-log` console) | failed | passed |
| 2 | + `-nosplash` | failed (the `-log` console, `ConsoleWindowClass`) | failed | passed |
| 3 | no `-log`, `-WindowStyle Hidden`, watchdog | **passed** (watchdog clean) | **passed** (same window before and after) | the game, but **888×500** |
| 4 | + `-ForceRes -ExecCmds="r.SetRes 1920x1080w"` | **passed** | **passed** | **passed: 1920×1080** |

- **After the proofs:** every later run of this round (8 trials, 2 goal replays) went through the same watchdog, and
  it never fired.
- **On-screen and off-screen pairs at identical settings:** not taken. The owner was at the PC the whole time, and
  rule 2 allowed no visible window. So I cannot yet say whether silent captures match on-screen ones for looks.
  - The off-screen frames show the same composition, HUD, lamps and cards as round K's on-screen stills.
  - The house row measured 24.3 off-screen at nits 0.8, where round K's on-screen still at nits 0.8 measured 34.3 on
    a slightly different box. That difference is more likely the new look's exposure than the capture path, but it
    is **unproven**.

## Tuning (one silent start per value; stills at the zone-2 start, x 53.3, captured at 10 s, no input)

**Patches in the engine frame:**
- P-lane: x 1100-1380, y 758-770.
- P-wall: x 1100-1600, y 820-940.
- P-post2: x 1418-1424, y 610-740; P-behind2: x 1441-1481.
- P-post3: x 1798-1804; P-behind3: x 1821-1861.
- P-house: x 800-1330, y 120-430.
- P-figure: x 952-975, y 600-690; P-behind-fig: x 995-1028.

| run | change from the committed values | P-lane (R,G,B) spread | P-wall spread | post2 / post3 ratio | P-house L | figure ratio |
|---|---|---|---|---|---|---|
| base | committed | (36.2, 29.7, 25.0) 0.37 | (34.9, 31.7, 26.0) 0.29 | 58 / 108 | 24.3 | 5.9 |
| t1 | `key_color` [0.65, 0.8, 1.0] | (32.8, 27.7, 24.8) 0.28 | 0.12 | 55 / 103 | 24.3 | 5.7 |
| t2 | `key_color` [0.6, 0.75, 1.0], `sky_light_tint` [0.75, 0.85, 1.0] | (31.0, 26.1, 24.7) 0.23 | **0.04** | 53 / 98 | 24.3 | 5.5 |
| t3 | t2 + wall `#45474B`, lane `#393C42` | 0.14 | 0.32 (too blue) | 53 / 98 | 24.3 | 5.5 |
| t4 | t2 + wall `#424650`, lane `#373B44` | 0.12 | 0.48 (too blue) | 54 / 98 | 24.3 | 5.5 |
| t5 | t2 + lane `#343A46`, nits 1.0 | (28.3, 25.8, 28.5) 0.10 | 0.04 | 41 / 75 | 28.6 | 4.7 |
| t6 | t2 + lane `#30384A`, nits 1.1 | (26.4, 24.8, 30.6) 0.21 (blue) | 0.04 | 36 / 65 | 30.6 | 4.4 |
| t7 | t2 + lane `#333C41`, nits 1.1 | (27.9, 26.9, 26.3) 0.06 | 0.04 | 36 / 65 | 30.6 | 4.4 |
| **t8 (kept)** | t2 + lane **`#313D44`**, nits **1.1** | **(27.0, 27.4, 27.7) 0.03** | **(25.9, 26.5, 25.4) 0.04** | **36 / 65** | **30.6** | **4.4** |

**All four steps pass with t8:**
1. **Neutral:** lane 0.03 and wall 0.04 (≤ 0.06).
   - `key_color` and `sky_light_tint` make the wall neutral without any channel under 0.6.
   - The lane stayed warm under any light, so its own tint is the knob there. It is changed, kept dark and slightly
     cool.
   - The wall tint `#4B4741` stays as it is: cooling it over-blues the wall (t3, t4).
2. **Posts:** 36 and 65 (≥ 1.6), already at the committed `key_lux` 1.4. No key change was needed.
3. **Houses:** 30.6 against the reference's 30.9, inside the band 27.8-34.0.
   - **The key does not light the cards:** P-house stayed at exactly 24.3 through every light change (t1-t4).
   - **Auto-exposure moved:** the committed look's exposure left the cards darker than round K. It is corrected
     with the cards' `nits`, 0.8 → 1.1, no exposure bias needed.
4. **Figure:** 4.4 (≥ 1.6).

**The values to regenerate (not committed):**
- **`"look"`:** as committed except two fields:
  - `"key_color": [0.6, 0.75, 1.0]`;
  - `"sky_light_tint": [0.75, 0.85, 1.0]`;
  - unchanged: `fog_density_scale` 0.1, `fog_color` [0.2, 0.21, 0.23], `sky_light_intensity` 1.2, grade 6500 K /
    tint 0 / saturation 1 / contrast 1 / gain [1, 1, 1] / shadow and highlight tints 0, `key_lux` 1.4,
    `key_elevation_deg` 32, `key_azimuth_deg` -20.
- **Statics:** the lane's top `"#3A3B3E"` → **`"#313D44"`** (all 17 uses); the wall and blocks stay `"#4B4741"`.
- **Cards:** **`nits` 1.1** for all four, front and far.

## Stills (before = committed values, after = t8; all off-screen)

| pair | files |
|---|---|
| zone-2 start, x 53.3 | `street_K2_before_start_x53.jpg` / `street_K2_after_start_x53.jpg` |
| goal mark `g3_post3` (about x 60) | `street_K2_before_g3_post3.jpg` / `street_K2_after_g3_post3.jpg` |
| goal mark `g4_post6` (about x 70) | `street_K2_before_g4_post6.jpg` / `street_K2_after_g4_post6.jpg` |
| goal end | `street_K2_before_goal_end.jpg` / **`goal_end_K2.jpg`** |

- These are the goal replay's own pictures at its marks.
- After tuning, the lane reads grey, not brown or purple; the posts and the figure are pale; the houses are a little
  brighter.
- **One problem at the goal's end, before and after:** "Hepsi yandı · 0:20" sits over FIRIN's bright lit window at
  the top left, and the cream word is hard to read on that yellow. The words need a dark backing, or the line needs
  to move.

## Regression

The goal replay ran silently twice, once with the committed values and once with t8. Both:
`replay finished: 2974 updates, 8 marks, events 50/50 matched, digest 34c1bfed92fb8254 expected 34c1bfed92fb8254
RESULT OK`.

## Not done (as instructed or not possible silently)

- **No zip and no cook** (the director's instruction).
- **Frame rate:** not measured. F1 needs a key, and no key is sent while he is at the PC.
- **The on-screen / off-screen pair:** not taken (see above).

Nothing is running.
