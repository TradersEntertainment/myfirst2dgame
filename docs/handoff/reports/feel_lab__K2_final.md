# Feel lab pass K2: the dusk reads (final report)

Brief: `docs/handoff/briefs/feel_lab_passK2.md`. PC brief: `docs/handoff/briefs/feel_lab_pc_roundK2.md`.
Progress log: `docs/handoff/reports/feel_lab__K2_PROGRESS.md`. Date 2026-11-28. Start HEAD 6452296.

**Sahip için:** Motor karesindeki mor örtünün kaynağı bulundu. Alacakaranlık saatinin gölgelere eklediği mor renk ve pembe sis, kendi
havası zaten olan resimlerin üstüne biniyordu. Artık sokağın görünüşü `probe_feel.json` içinde ayarlanabilir: sis çok az, renk
düzeltmesi nötr, şeridi kameranın tarafından yumuşak, hafif soğuk bir ışık aydınlatıyor. Direkler biraz daha açık renk. Yazılar karanlıkta
krem rengine dönüyor, başlık artık sütunla kesişmiyor. PC'de henüz hiçbiri denenmedi: yardımcı F5 ile ölçerek ayarlayacak.

## 1. What was wrong (round K's `street_54.jpg` against `previews/feel_lab/street_behind_54.jpg`)
Measured on the stills (sRGB means): the lane's top in the engine (41.5, 10.5, 28.2), its front wall (29.2, 10.4, 32.8):
green almost absent, red and blue lifted equally. That is the dusk row's **grade shadow offset (0.012, 0, 0.025)**
(`SunturnProbeSky.cpp`, `ColorOffsetShadows`): added in linear light, it lifts every near-black pixel to about
(28, 0, 44) sRGB, the exact signature. On top of it: the pink fog colour (0.40, 0.25, 0.25), the pink sky-light tint
(0.95, 0.80, 0.85), saturation 1.10, 7000 K. The posts were dark because the only light near dusk besides the
ambient is the moon, and the sky table puts it **behind** the scene (+Z 0.42) and 4 degrees up: the strip is back-lit.
The zone-1 pillar is the west end wall (x 26-26.6, drawn 12 m tall, top y 6).

## 2. A. The look as data: what it controls, the first values and why
`probe_feel.json` top-level `"look"` (portable: `stdemo::LabLook`, `read_probe_feel_look`, `apply_lab_look` in
`Shell/Demo/st_feel_lab.h/.cpp`). Read only when a backdrop is present (otherwise one message "look: ignored").
Applied in `DrawFeelLab` after the hour's evaluation, every frame, so it holds through the goal's slide to 20.6.
Every field optional (absent = the hour's value); out-of-range values are clamped and named in ONE line
(`look: clamped key_lux 25 -> 20, ...`); a wrong type or an unknown field: one line each, ignored. Colours linear.

| field | range | first value | why |
|---|---|---|---|
| `fog_density_scale` | 0-4 | **0.1** | the cards carry their own air; 0.03 -> 0.003 leaves a trace of depth on the strip only |
| `fog_color` | 0-4 | **[0.2, 0.21, 0.23]** | neutral cool grey instead of the dusk row's pink (0.40, 0.25, 0.25) |
| `sky_light_intensity` | 0-10 | **1.2** | the dusk row's value, held so the strip's ambient does not rise toward night's 1.8 during the goal's slide |
| `sky_light_tint` | 0-4 | **[0.9, 0.94, 1]** | cool-neutral instead of pink: the lane's and walls' stone tints are warm, a cool ambient lands them grey |
| `exposure_bias_ev` | -3..3 | **absent** | on purpose: the hour's value (0.2 at dusk) is what the helper matched the cards at 0.8 nits with, and its fall toward night keeps the goal's darkening |
| `grade_temperature_k` | 1500-15000 | **6500** | neutral (dusk row 7000) |
| `grade_tint` | -1..1 | **0** | neutral |
| `grade_saturation` | 0-2 | **1** | dusk row 1.10 lifted the pinks; the pictures are graded already |
| `grade_contrast` | 0.5-1.5 | **1** | neutral (1.02) |
| `grade_gain` | 0-4 | **[1, 1, 1]** | neutral |
| `grade_shadow_tint` | -0.2..0.2 | **[0, 0, 0]** | the purple's source (see 1) |
| `grade_highlight_tint` | -0.5..0.5 | **[0, 0, 0]** | the lamps and the picture's windows are warm by themselves |
| `key_lux` | 0-20 | **1.4** | the moon light as the play plane's key. At the dusk auto-exposure floor (EV100 -0.5, mid grey ~0.088 cd/m²) 1.4 lux at ~0.78 incidence on a chalk post (albedo ~0.58) gives ~0.2 cd/m², about 2.3 x mid grey: pale against the dark house row, still "soft" (14 % of the stylised noon sun, 10 lux) |
| `key_color` | 0-4 | **[0.8, 0.88, 1]** | cool-neutral; under it the warm stone `#4B4741` comes out within ~5 % per channel and the warm chalk reads pale grey |
| `key_elevation_deg` | 2-89 | **32** | high enough for short shadows on the lane, low enough to light the posts' and her front faces |
| `key_azimuth_deg` | -180..180 | **-20** | 0 = from the camera; -20 = from the camera's left, so the round shafts get a lit and a dark side and shadows fall back-right |

The key is the sky rig's existing moon light (lux, colour, and its direction: the frame carries `MoonDir`, so the
azimuth is honoured by rebuilding the direction from elevation + azimuth; one angle given alone keeps the other from
the hour). No new light type. It does not light the cards: their material has base colour black and specular 0
(pass K), so a directional light adds nothing to them (unverified in the engine; PC step 4.3 checks it with numbers).
The moon's disc in the atmosphere moves with it; the far card covers the sky.

## 3. B. The strip's own things
Every post shaft, ladder bar, arm, bollard, sign plate and rod is `LabTint::Chalk` (bells, rings, edges: brass;
lantern glass: glass). For dusk the chalk goes from `#C2BBAE` to **`#CFC9BD`** (albedo ~0.50 -> ~0.58, a shade less
warm): the key does most of the work; the paler tint is the margin where a post stands before a lit wall (post 1
before the lantern, the misty wall at BAKKAL). The zone-3 round dressing posts (x 81.6, 89.6), dark stone in pass K,
take the same chalk. Brass `#C8A050`, polish, the body and coat unchanged. In `feel_tool` (data); the references
were redrawn (`previews/feel_lab/street_behind_{35,54,62,70}.jpg`).

## 4. C. The words and the pillar
- **Ink rule** (portable `stdemo::lab_words_cream(has_backdrop, goal_done, sky_hour)`): cream when a picture stands
  behind the strip, or the goal is done, or the sky's hour (`goal_sky_hour(Hour)`) lies from 18:00 to 06:00 (the
  probe sky's sunset and sunrise); otherwise the dark ink. `BuildFeelLabUi` uses it for the title, the sub-line, the
  top-right lines, the goal's lines and the hint (the goal lines' own `bDusk` is now the same rule).
- **Pillar:** the smaller change was the pillar's drawn top: the west end wall's static is drawn to y 4.0 (was 6.0),
  its 1 cm top skin with it. Collision is written from the blocks, not from the statics, so it keeps the 6 m wall
  (test `backdrop_cards`: the committed file's collision equals the compiled one). Nobody reaches above ~3.1 m there
  (floor 0 + the 1.3 m jump + 1.7 m body), so the invisible 2 m above the drawn top is never met. In the camera's
  view the top now sits ~290 px below the frame's top, under the title and the goal line (checked on a drawn
  still at x 28, not kept).

## 5. E. Unreal side: every line unverified until the PC round
- `Shell/SunturnProbe.h`: member `stdemo::LabLook FeelLook;`.
- `Shell/SunturnProbeDemo.cpp`, anonymous namespace: `stdemo::LabLookRgb ToLook(const FLinearColor& C)` (reads
  `C.R`, `C.G`, `C.B`) and `FLinearColor FromLook(const stdemo::LabLookRgb& C)` (`FLinearColor(r, g, b)`).
- `LoadFeelLab`, after `bFeelBackdrop = ...`: `FeelLook = stdemo::LabLook();`, the call
  `stdemo::read_probe_feel_look(*Root, bFeelBackdrop, FeelLook, LookMessages)` and `Diag.Warn` per message.
- `DrawFeelLab`, after `SunturnProbeSky::Evaluate`: `if (bFeelBackdrop && FeelLook.any())` copies 16 fields of
  `Out.Sky` (FogDensity, FogColor, SkyLightIntensity, SkyLightTint, ExposureBiasEv, GradeTemperatureK, GradeTint,
  GradeSaturation, GradeContrast, GradeGain, GradeShadowTint, GradeHighlightTint, MoonLux, MoonColor,
  MoonElevationDeg, MoonDir) into `stdemo::LabSkyFields`, calls `stdemo::apply_lab_look`, and assigns them back
  (`MoonDir = ToS(...)`). The sky rig applies them as before (no change in `SunturnSkyRig.cpp`).
- `BuildFeelLabUi`: `bGoalDone`, `bCreamInk = stdemo::lab_words_cream(bFeelBackdrop, bGoalDone, FeelLab.goal_sky_hour(Hour))`;
  `Ink` / `InkFaint` on `bCreamInk`; the goal lines' `bDusk = bCreamInk`.
- No new engine call; `native/mock_compile.sh`: all passed (uht_lint 0 errors, the usual 11 warnings).

## 6. D. Tests and proof
- New test `street_look` (`native/demo/test_feel_b.cpp`, phase B now 18 tests): absent = no message and every
  field unchanged; a partial look changes only its fields (density scaled, shadow tint replaced); out of range:
  clamped values used and all named in one line; wrong type / unknown field one line each; no backdrop: ignored with
  one line; not an object: ignored; the key's direction (unit, 30 degrees up, camera side, azimuth sign), an elevation
  alone keeps the hour's azimuth and lux; the committed file's look reads cleanly, fog <= 0.2 and grey, the grade
  neutral, the key cool and on the camera's side; the ink rule's truth table.
- `make -C native/demo test` (JOBS 3): lint 0 findings; gcc17, gcc20, clang17, clang20, asan all passed;
  `probe_feel.json: identical to what feel_tool writes`.
- Digests: the record files are untouched (`git status` shows no change) and are regenerated and replayed byte for
  byte in all five configurations: A ends `5564 687493cdf1204f21`, B `4122 e8476e68a6db4556`, goal `2974 34c1bfed92fb8254`.
  The look is read only by the shell; the play scripts never see it; collision equals the compiled one.
- Mock compile: green. Gate: section 8.

## 7. Not verified
Everything in the engine: that the shadow offset is the whole purple; the key's brightness at 1.4 lux and whether it
moves the auto-exposure (and so the cards); that the cards stay unlit by it (base colour black, specular 0 through
Interchange's `MI_Default_Mask`); the moon's shadows (cast on the lane; on the black cards invisible); the cream ink at
the goal's end; the drawn pillar top seen from the clamped camera (x 32.5). The values in section 2 are reasoned, not
measured: the PC brief tunes them with four numbers. The reference stills draw the strip flat x0.8, not lit; their
wall stone is therefore warm (spread 14 %), whereas the engine target is neutral (<= 6 %).

## 8. The gate
`GATE_JOBS=3 GATE_TMP=/tmp/feel-k2-gate bash tools/ci/gate.sh`, run once on the committed snapshot 38f076b
(an earlier start stopped at `snapshot` before the commit had landed and was cancelled):

| step | result | seconds | what |
|---|---|---:|---|
| tree | green | 0 | needed files in HEAD |
| snapshot | green | 1 | Source+native == HEAD |
| core | green | 221 | lint + 6 configs |
| mock | green | 12 | shell vs stubs |
| mock-selftest | green | 60 | mutations caught |
| setup | green | 3 | editor setup tests |
| data | green | 1 | schemas + V1..V18 |
| sim-check | green | 5 | st_sim --check-data |
| sim-clips | green | 0 | st_sim --check-clips |
| solve | green | 2 | st_sim --solve-all |
| assets | green | 1 | cozykit validate |
| toolchain | green | 0 | pins vs PC report |
| **total** | **green** | 306 | mode worktree, HEAD 38f076b |
