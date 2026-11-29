# Feel lab round N (the hit answers, the ribbon in steps, lower glow levels): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Zip:** henüz hazırlanmadı; bu dosyanın sonraki güncellemesinde yolu ve boyutu yazacak. Yine yalnızca senin bakman için (jüri 10 üzerinden 6 verdi).
2. Derleme temiz (bu sefer düzeltme gerekmedi), dört kaydın dördü de birebir tuttu.
3. Vuruş artık vurulan şeyde görünüyor: temas noktasında ışıktan bir halka açılıyor, çanlar eğiliyor, kuşların kanadı var. Ama alevler hâlâ beyaza yakın: fenerlerin camı ve şeridin ortası beyaz.

**Changed in this round:** nothing committed except this report and its stills. No configuration, facts, data or
code file; no compile fix. HEAD is `d7dc3c5`. Every start used the silent path (hidden, off-screen, `-nosound`,
watchdog clean).

## Build card

`Build.bat SunturnEditor Win64 Development`: **Succeeded, 0 errors, 0 warnings**, 39 s. No fix.

## The start (`N_start.jpg`)

- **Log:** `feel lab: feel.json 8ad66e329df63af0, ...`, then
  `feel lab: 22 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)`. No warning.
- **Equal to round M's `M_start.jpg`:** wall 13.5 / 13.5, house 30.6 / 30.6, lane top 27.0 / 27.0. Only her idle
  pose differs.
- **Frame rate:** `fps: 111.7 viewport 1920x1080` against round M's **134.5**, at the same idle start, where nothing
  of the breath is lit. The scenery line is unchanged: `138 static instances in 32 groups, 82 props, 2 local lights`.
  That is a **17 % drop**, measured once and off-screen, so provisional. I did not repeat it.

## The four replays (silent, no keys)

| record | result |
|---|---|
| A | 17 OK, events 137/137, `digest 687493cdf1204f21 ... RESULT OK` |
| B | 19 OK, events 95/95, `digest e8476e68a6db4556 ... RESULT OK` |
| goal | 8 OK, events 50/50, `digest 34c1bfed92fb8254 ... RESULT OK` |
| breath (showpiece) | 21 OK, events 128/128, `digest 8425b391d40eb753 ... RESULT OK` |

## How a hit looks now

Pictures: the 21 stills `hit_<nn>_<mark>.jpg`. Round M beside N, cropped around her:
`compare_M_vs_N_1.jpg` (`s1_struck`, `s1_exhale`, `s2_bar`, `s2_crown`, `s3_answer_4`) and `compare_M_vs_N_2.jpg`
(`s3_answer_8`, `_12`, `_16`, `s3_exhale`, `s4_upper_landing`).

I compared against round M only. **I did not hold the stills against the Linux drafts in `previews/feel_lab/hit/`**
(not done in this push), so there are no draft corrections here.

1. **The ribbon: better than round M, but its core is still white.**
   - **Shape:** at `s3_answer_4` it is a smooth tapered band, no longer beads. At `_8` to `_16` it is mostly smooth,
     with single beads only at its thin tail.
   - **Colour:** the core is **near white**, with a pale gold edge.
   - **Length** (her height is about 1.65 m):

     | mark | length |
     |---|---|
     | `_4` | about 1.5 × her height (2.5 m) |
     | `_8` | about 1.5 × (2.5 m) |
     | `_12` | about 1.7 × (2.8 m) |
     | `_16` | about 2 × (3.3 m) |

     So it grows a little, not in clear steps.
   - **Strands:** **I do not see a second and third fine strand** at `_8` or `_12`; there is one band and loose
     sparks.
2. **The hit: clearly better than round M.**
   - **The ring:** within a few steps of a contact (`s2_bar`, `s2_crown`, `s3_answer_4`, `_8`), **a ring opens from
     the contact point**. It is a circle of separate bright dots (pale yellow-white) around a white-hot round core
     about the size of her head. Round M had nothing there.
   - **Sparks:** some sparks now have **short tails**, clearest as small vertical streaks at `s3_answer_12`, left of
     her. Most are warm-white dots.
   - **The thing struck moves:** at `s3_answer_12` and `_16` **the bell boxes hang tilted**; the sign boxes at
     `_8` / `_12` are turned. One still cannot show a swing.
3. **The lamps: the same as round M.** A lit lamp's glass is **white**, and so is the pole's tip; neither keeps a
   colour I can name.
4. **The exhale: different, partly better.**
   - **`s3_exhale`:** round M's dome **is gone**. In its place there is **a row of five round warm glows along the
     lane**, with a warm light on her body. **That row reads as a row of beads on the ground.**
   - **`s1_exhale`:** a low warm glow strip on the lane under her, softer than round M's.
5. **The pigeons (`s3_answer_8`): better.** They now have **two wings each**: grey X-shaped forms, no longer leaves.
6. **Her body:**
   - **Nothing detached, left behind or stretched** in any still.
   - **`s3_exhale`:** she lands in a **deep crouch with an arm forward and down**.
   - **`s4_upper_landing`:** **a deep crouch on the block's edge**, the pole upright behind her.
7. **The caption in the `s4_*` stills:** "**Bölge 3 / Zone 3**", with nothing about "not built".

## A. The intensity of the lab's glows, K (replaces section 5, as the director asked)

- **The trial:** in my working copy only, `Glow.Intensity = G.intensity;` (`SunturnProbeDemo.cpp:1612`) became
  `G.intensity * K` for K = 0.5, 0.25, 0.12 and 0.06. Each value had a rebuild and one silent replay of the showpiece.
- **Every replay** ended `events 128/128 matched, digest 8425b391d40eb753 ... RESULT OK`.
- **Afterwards:** the file was restored with `git checkout`, and the module was rebuilt from the committed sources.
- **Stills:** `K_<value>_<mark>.jpg`, and one comparison picture per mark, `K_compare_<mark>.jpg`: K = 1 (this
  round's still) at the left, then 0.5, 0.25, 0.12 and 0.06.

Measured as the mean colour of the brightest 5 % of a tight crop:

| K | lit lamp's glass (`s1_struck`, post 1) | ribbon's core (`s3_answer_12`) |
|---|---|---|
| 1 | (255, 253, 245) white | (255, 255, 250) white |
| 0.5 | (255, 253, 245) white | (255, 252, 241) white |
| 0.25 | (255, 253, 245) white | (254, 245, 226) near white, slightly warm |
| 0.12 | (255, 253, 245) white | (248, 231, 199) **warm cream** |
| 0.06 | (255, 253, 245) white | (235, 209, 162) **amber**, clearly dimmer |

One line per K:

| K | lamp's glass | pole's tip | ribbon's core | ribbon at a glance | lamps read as lit |
|---|---|---|---|---|---|
| 0.5 | white | white | white | yes | yes |
| 0.25 | white | near white | near white | yes | yes |
| 0.12 | white | warm (by eye) | warm cream | **yes, clearly** | yes |
| 0.06 | white | amber (by eye) | amber | yes, but weaker against the dark street; the exhale's row of glows nearly fades out | yes |

- **The lamp does not change with K at all:** it is pixel-for-pixel the same in all five. Its whiteness does not
  come from the lab's glows that this line scales. It probably comes from its own material or light and the bloom
  around it, which this trial cannot reach.
- **My choice: K ≈ 0.12, or slightly below (0.08-0.10).** That is where the flame's colour shows in the ribbon while
  it still reads at a glance. 0.06 is already too dim for the exhale's glows. The lamps need their own change.
- **The earlier `show_glow_gain` trials** (0.6 and 1.6, run before the director's change; both replays RESULT OK,
  the file restored) are superseded by this table and not reported further.

## B. The frame rate at the idle start, repeated

| start | `fps:` (viewport 1920x1080) |
|---|---|
| N_start | 111.7 |
| rep 1 | 125.2 |
| rep 2 | 122.9 |
| rep 3 | 122.5 |
| **round M** (one start) | **134.5** |

- **The first reading was the low one;** the other three cluster around 123. That is still about 9 % below round M's
  single 134.5. Round M had only one start, so its own spread is unknown.
- I fixed nothing.

## Section 6: the owner's zip

- **Before the cook:** `git status` was clean under `Content/Sunturn/Data` and `Source`. `Gen/Meshes` (349) and the
  11 music files went out and came back; the counts match. `Gen/Backdrops` (66 files) stayed in.
- **The cook:** `Paketle.bat arkadas`: **BASARILI**, `0.1.0+6eb2a76`, 0 errors, 0 warnings. Build 43.40 s, cook
  50.04 s, stage 47.72 s, BuildCookRun 143.46 s.
- **The zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6eb2a76.zip`, 251.7 MB (263,904,015 bytes), build
  `6eb2a76`.** It is built from the committed sources (K = 1, gain 1.0). **For the owner's eyes only.**
- **Proof table:**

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
  | `Gen/Backdrops/bkd_serit_` | 72 |
  | `M_Sunturn_Card` | 1 |
  | `MI_Default_*` | 6 |

  The staged data holds all four `feel_playthrough_*` records.
- **Renamed:** `GONDERME_Gundondu_0.1.0_60f899a.zip`.

**Sahip için, zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6eb2a76.zip` (252 MB), yalnızca senin bakman için.

## Section 7: the screen items

An idle waiter is started after this push. If it fires, the results follow under their rules (the game's own frame
proved before the first key and the first kept still), in `SCREEN.md` here.
