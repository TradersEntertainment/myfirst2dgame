# PC round brief, feel lab pass K2: the dusk reads (the street's look as data, tuned by F5); the friends' zip again

Linux pass: `docs/handoff/briefs/feel_lab_passK2.md`, report `docs/handoff/reports/feel_lab__K2_final.md`.
Previous round: `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK/REPORT.md` (stills `street_54.jpg`, ...).
Write your report to `docs/handoff/pc_runs/<date>/feel_lab_roundK2/REPORT.md`, stills next to it.

**Three Turkish lines for the owner first** in your report (what to send, whether everything was clean, what to look at).

## 1. What is new (nothing here has run in the engine yet)
- `Content/Sunturn/Data/probe_feel.json` has a new top-level **`"look"`** object. With the street's cards present it
  is laid over the hour's sky every frame: fog (`fog_density_scale`, `fog_color`), sky light (`sky_light_intensity`,
  `sky_light_tint`), the grade (`grade_temperature_k`, `grade_tint`, `grade_saturation`, `grade_contrast`,
  `grade_gain`, `grade_shadow_tint`, `grade_highlight_tint`), optionally `exposure_bias_ev`, and the **key**: the sky
  rig's moon light moved to the camera's side (`key_lux`, `key_color`, `key_elevation_deg`, `key_azimuth_deg`:
  azimuth 0 = straight from the camera, negative = from screen left). Colours are linear `[r, g, b]`. Any field may
  be removed (then the hour's own value is used). Out-of-range values are clamped and named in ONE log line
  `feel lab: look: clamped ...`; a typo gives `feel lab: look: unknown field "..." (ignored)`. **F5** reloads.
- The first values (why: the report, section 2): fog x0.1 and grey, a neutral grade (6500 K, no shadow offset: the
  old dusk row's purple offset `(0.012, 0, 0.025)` is what made the lane purple), sky light 1.2 cool-neutral, key
  1.4 lux, colour `[0.8, 0.88, 1]`, 32 degrees up, azimuth -20.
- The lab's chalk (posts, bars, arms, bollards, sign plates, the zone-3 dressing posts) is paler: `#CFC9BD` (was
  `#C2BBAE`). Brass, polish, the body unchanged.
- The west end wall in zone 1 is drawn only up to 4 m (its collision is unchanged): it no longer runs through the title.
- The words (title, sub-line, top-right lines, the goal's lines, the hint) are cream whenever the sky is dark.
- References redrawn: `previews/feel_lab/street_behind_{35,54,62,70}.jpg` (the strip's shapes are still only a flat
  sketch x0.8 there; the cards are the picture's own values).

## 2. Pull, build
1. Close the editor. Pull. (No asset changed: no import is needed. If the editor's setup runs anyway, let it finish.)
2. `Sunturn\Derle.bat`. Expected **0 errors, 0 warnings**. Report every error and warning (text, file, line). The
   likeliest places: `DrawFeelLab` (the block after `SunturnProbeSky::Evaluate`, field assignments on `Out.Sky`), the
   helpers `ToLook` / `FromLook` at the top of `SunturnProbeDemo.cpp`, `BuildFeelLabUi` (the ink), and
   `stdemo::LabLook FeelLook` in `SunturnProbe.h`. Fix a compile error only with the smallest change; report it as a diff.
3. Start `Hisset.bat` once and copy from `Saved/Logs/Sunturn.log` every line starting `feel lab:` (expect the cards'
   line `4 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)` and **no** `look:` line).

## 3. Stills BEFORE tuning (the committed values)
`Sunturn\Hisset.bat` (zone 2). Walk her to x = **54, 62 and 70** (F1 shows x), stand still 2 s, take a 1920x1080
still each: `street_K2_before_<x>.jpg`. Put each beside `previews/feel_lab/street_behind_<x>.jpg`. Also one still at
the zone-1 start (`Hisset.bat A`, do not move): `zone1_K2.jpg` (the title must be clear of the pillar; the words cream).

## 4. Tuning by F5, in this order, each step with its number
Measure on 1920x1080 stills (JPEG, sRGB 0-255). **Mean** = the mean of each channel over the patch; **luminance**
= 0.2126 R + 0.7152 G + 0.0722 B of the patch's mean. Take every measuring still at **x = 54**, standing still.
Patches (the reference's pixel boxes at x 54 in brackets; in the engine take the same objects, the box may sit a few
pixels off):
- **P-lane**: the lane's top face right of her, between post 1 and post 2 (ref `x 1000-1300, y 750-766`).
- **P-wall**: the lane's front wall below that (ref `x 1000-1500, y 850-1000`).
- **P-post2**, **P-post3**: the shaft of post 2 (x 57.3) and of post 3 (x 60.6), from just below the ladder bar down
  to the lane, the middle 60 % of the shaft's width (ref post 2 `x 1337-1345, y 620-735`).
- **P-behind2**, **P-behind3**: the picture beside each shaft, the same rows, a band 4 shaft-widths wide starting 2
  shaft-widths to the right of the shaft (ref `x 1360-1400, y 620-735` for post 2).
- **P-house**: the stone house with the blue door above the strip, above post 1's crown (ref `x 760-1290, y 120-440`).
- **P-figure**: her torso, the middle 60 % of its width between hips and shoulders; **P-behind-fig**: the picture
  beside her, same rows, a band one body-width wide starting half a body-width right of her (keep off post 1).

Reference values (`previews/feel_lab/street_behind_54.jpg`): P-lane mean (56.2, 55.9, 57.4); P-wall (60.0, 57.0, 52.0)
(the sketch's stone is warm; the engine must be neutral, below); **P-house luminance 30.9**. Round K's engine still had
P-lane (41.5, 10.5, 28.2) and P-wall (29.2, 10.4, 32.8): the purple.

1. **Neutral.** For P-lane and P-wall each: (max - min of the three channel means) / (their average) **<= 0.06**.
   Knobs, in this order: `key_color` (lower its R and G for a cooler light, raise them for a warmer one), then
   `sky_light_tint` the same way. Leave the grade at 6500 K / tint 0; touch `grade_temperature_k` only if the two
   knobs cannot do it, and say so.
2. **Posts read.** luminance(P-post2) / luminance(P-behind2) **>= 1.6**, and the same for post 3. Knob: `key_lux` in
   steps of 0.2 (do not pass 3.0). `key_elevation_deg` / `key_azimuth_deg` only within +-15 degrees of the start
   values, and only if a shaft is in its own bar's shadow. If 3.0 lux does not reach 1.6, stop and report the ratios
   (the tint will go paler here, not by you).
3. **The houses keep their light.** luminance(P-house) within **10 %** of the reference's 30.9 (27.8 - 34.0). The key
   must not change the cards (they are unlit pictures): if P-house moved, it is the auto-exposure; bring it back with
   the four cards' `nits` (front and far alike, steps of 0.05) or, if nits would pass 1.2, with `"exposure_bias_ev"`
   (add the field; the dusk hour's own value is 0.2). Then re-check steps 1 and 2.
4. **She reads.** luminance(P-figure) / luminance(P-behind-fig) **>= 1.6**. Normally given by step 2; if not, report
   the ratio (do not raise `key_lux` past 3.0).
Report a table: each step, the values you tried, the numbers measured, the one you kept.

## 5. What you report back (and what you do NOT commit)
- The final `"look"` object (copy it whole) and the cards' nits. **Do not commit `probe_feel.json`**: it is generated
  on Linux; the values come back to `feel_tool` here and the file is regenerated. Restore it before the zip (step 6).
- Stills AFTER tuning at x 54, 62, 70 (`street_K2_after_<x>.jpg`), beside the befores.
- Also take one still after the goal's end (light all six lamps: the sky slides to 20.6): the words cream, posts
  still visible (`goal_end_K2.jpg`).
- **One record replayed as a regression:** the goal record, as round J-2 section 3 (c): expect `events 50/50 matched`,
  `digest 34c1bfed92fb8254 expected 34c1bfed92fb8254 RESULT OK`. A mismatch is a real fault: report the first bad
  mark, fix nothing. (The look is presentation; no digest reads it.)
- Frame rate at x 54 (F1), with round K's 139 fps.

## 6. The friends' zip, as round K made it
Exactly `feel_lab_pc_roundK.md` section 5 (Gen/Meshes and the 11 `mus_*` out, `Gen/Backdrops` stays, `Paketle.bat
arkadas`, back, proof table, smoke test, rename older zips to `GONDERME_...`). **The zip ships the committed
`probe_feel.json`** (restore it with `git checkout -- Sunturn/Content/Sunturn/Data/probe_feel.json` before packaging);
if your tuned values look clearly better, say so in the Turkish lines: the owner gets the next zip after Linux
regenerates them. Smoke test: the lab opens at dusk with the street, the lane grey (not purple), the posts pale, the
words cream; Space jumps, J strikes, Esc quits. Report the zip's full path, size (MB and bytes), build id.

## 7. The report
`REPORT.md`: three Turkish lines for the owner; the build card; the `feel lab:` log lines; the before stills; the
tuning table (section 4) and the final `"look"`; the after stills and the goal-end still; the replay; the frame rate;
the zip steps and proof table; every deviation from this brief.
