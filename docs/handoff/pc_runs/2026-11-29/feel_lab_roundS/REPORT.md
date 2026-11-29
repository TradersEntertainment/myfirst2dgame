# Feel lab round S (the strip wears the street's stone; body pass L2; the coat): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3969c95.zip` (**252 MB**). **Yine yalnızca senin bakman için, arkadaşlara gönderilecek zip değil:** jüri bedene dördüncü kez 10 üzerinden 7 verdi. Eski zip'lerin hepsi `GONDERME_…` adını taşıyor.
2. İçeri alma, derleme ve üç kayıt temiz. Şeridin ön yüzü artık sokağın taş duvarı.
3. Bakman gereken: ayağının altındaki taş, arkadaki sokakla bir mi? **Bu zip'te taş duvar, bizim resimlerimizdekinden yaklaşık yarı yarıya karanlık.** Ölçtüğüm doğru parlaklık (1.8) bir sonraki zip'e girecek.

**Changed in this round:** no configuration, facts, data or code file was committed; only this report and its
pictures.
- `probe_feel.json` was changed only in the working copy for the brightness trials, and restored with `git checkout`
  after each.
- The import added 18 cards under `Content/Sunturn/Gen` (not committed; generated).
- HEAD is `3969c95`. Every start of the game used the silent path except the import's editor window.

## Build and import

- **Build:** `Build.bat SunturnEditor`: **Succeeded, 0 errors, 0 warnings**, 40 s. That includes `st_lab_figure.cpp`
  (pass L2). **No fix.**
- **The import:** the editor was opened once, visibly, which rule 2 allowed: the PC had been idle for 1981 s.
  - `found 85 meshes and 239 sounds ...; 18 to import`.
  - **18 lines `backdrop card bkd_serit_<n>: 1 textures (bkd_serit_<n>_picture...), material emit_card (parent
    /InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque.MI_Default_Opaque)`** (first `bkd_serit_0`, last
    `bkd_serit_9`), and 18 `imported as /Game/Sunturn/Gen/Backdrops/bkd_serit_*`.
  - `Sunturn setup finished: 85 meshes, 239 sounds, 0 errors (12 s)`. The lines are in `setup_lines.txt`.
- **Texture setting:** round K set none, so none is set here either. No banding is visible.
- `Gen/Backdrops` now holds 66 files (22 meshes, 22 materials, 22 textures).

## Replays (silent)

| record | result |
|---|---|
| A | 17 OK, events 137/137, `digest 687493cdf1204f21 ... RESULT OK` |
| B | 19 OK, events 95/95, `digest e8476e68a6db4556 ... RESULT OK` |
| goal | 8 OK, events 50/50, `digest 34c1bfed92fb8254 ... RESULT OK` |

Every start logs `feel lab: 22 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)` and **18**
`slot emission: bkd_serit_* slot 0 'emit_card'` lines. There is no `bad tint colour` warning.

## Five stills against the composites (`strip_S_<x>.jpg`, engine left, composite right)

| x | mark | (a) seam | (b) cards meet | (c) wall darker and quieter | (d) lane top | (e) cut |
|---|---|---|---|---|---|---|
| 35 | A `sec5_gap_fall` | one street: the kerb sits under the houses' feet with no light line | yes, no slit seen | **much darker** than the composite (near black), quiet | a dark blue-grey slab line, thin (RGB in the table below) | — |
| 42 | A `sec7_second_pass` | the same | yes | the same | the same | — |
| 54 | A `sec14_buffer` | the same | yes | the same | a slab line | inside the cut: dark stone, darker; its sides flat dark (known) |
| 62 | goal `g3_post3` | the same | yes | the same | the same | — |
| 70 | goal `g4_post6` | the same | yes | the same | the same | — |

- At x 42 and 70 the replay marks are a few metres off the composite's x, so those pairs are offset.
- At x 35 and 42 she stands on the zone-1 steps, not on the lane.

**Lane top RGB at three points** (start still, x 53.3; the composite at x 54 is (41.1, 39.2, 39.7)):

| point | x | y | RGB |
|---|---:|---:|---|
| right of her, in post 1's lamp light | 1100-1380 | 758-770 | (40.8, 41.5, 43.4) |
| left | 400-600 | 758-770 | (20.2, 26.8, 34.5) |
| far right | 1600-1800 | 758-770 | (20.5, 27.1, 34.5) |

- **Near the lamp** the lane top matches the composite's brightness and is neutral.
- **Away from it** the lane top is about half as bright and **bluish** (B is 1.7 × R).
- It reads as a smooth dark-blue slab, not as the kerb's stone seen from above.
- I did not tune the tint: one start per value fits a later short round. A warmer, lighter tint than `#49555F` would
  be the knob.

## Tuning as data (one silent start per value, at the zone-2 start)

The anchor is the house row, P-house luminance **30.6** (the composite: 28.7); it never moved.

| strip cards' nits | wall luminance (x 1100-1600, y 850-940) |
|---|---|
| composite at x 54 | **13.7** |
| 1.1 (committed) | 7.2 |
| **1.8 (settled)** | **13.5** |
| 2.0 | 15.3 |
| 3.0 | 23.6 |
| 4.0 | 31.1 |

- **Settled: every `bkd_serit_*` at nits 1.8.** The four street cards stay at 1.1.
- **The lane top tint was not tuned:** it is bluish away from the lamp (above).
- The brief's 0.9 / 1.3 range was too narrow: the committed 1.1 renders the wall at about half the composite's
  brightness.
- Pictures: `start_strip_nits1.8.jpg`, and `nits_1.1_vs_1.8_vs_composite.jpg`. In it, 1.1 is top left, 1.8 top
  right, the composite in the middle, and the x 35 / 42 stills below.
- **The zip carries the committed 1.1** (the working tree must stay clean). 1.8 goes into the next zip once
  regenerated.

## Idle stills (silent, no input)

- **`idle_10s.jpg`:** she holds the staff level in front of her, reaching toward post 1's lamp in a short forward
  step.
- **`idle_25s.jpg`:** she stands upright, the staff planted upright beside her, her head turned right.

(The crop of both is `idle_10s_vs_25s_crop.jpg`.) The coat `#7F8791` separates her arms and the coat's panels from
her trunk and legs.

## Frame rate (off-screen, from the diagnostics at the zone-2 start)

| round | `fps:` line | scenery line |
|---|---|---|
| S | `fps: 137.9 viewport 1920x1080` | `122 static instances in 32 groups, 72 props, 2 local lights` |
| L | `fps: 129.3 viewport 1920x1080` | `104 static instances in 14 groups, 72 props, 2 local lights` |

The 18 opaque cards cost nothing measurable; the difference is within run-to-run noise.

## The zip

- **Before the cook:** `git status` was clean under `Content/Sunturn/Data`. `Gen/Meshes` (349) and the 11 music
  files went out and came back; the counts match. `Gen/Backdrops` (66 files) stayed in.
- **The cook:** `Paketle.bat arkadas`: **BASARILI**, `0.1.0+3969c95`, 0 errors, 0 warnings. Build 38.79 s, cook
  35.43 s, stage 47.08 s, BuildCookRun 123.55 s.
- **The zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3969c95.zip`, 251.6 MB (263,859,775 bytes), build
  `3969c95`. For the owner's eyes only.**
- **Proof table** (`UnrealPak -List` over the containers and the pak):

  | string | count |
  |---|---:|
  | `mus_` | 0 |
  | `Characters/` | 0 |
  | `Mannequin` | 0 |
  | `T_UE_Logo` | 0 |
  | `Gen/Exp` | 0 |
  | `Gen/Meshes` | 0 |
  | `Plugins/NNE` | 0 |
  | onnxruntime / DirectML files | 0 |
  | `Gen/Backdrops/bkd_gurup_` | 16 |
  | **`Gen/Backdrops/bkd_serit_`** | **72** |
  | `M_Sunturn_Card` | 1 |
  | `MI_Default_*` | 6 |

- The staged `probe_feel.json` has `"coat": "#7F8791"`.
- **Renamed:** `GONDERME_Gundondu_0.1.0_3fa6143.zip`. All older zips now start with `GONDERME_`.
- **The smoke test** needs the screen; see `SCREEN.md` if the idle waiter fires.

## Deviations

- **The x 42 and 70 pairs** are offset, because the replay marks sit a few metres from the composites' x.
- **Brightness:** the strip nits settled outside the brief's suggested range (1.8, not 0.9-1.3).
- **The import:** a visible editor window was opened, allowed by rule 2 (idle 1981 s).

Nothing is running.
