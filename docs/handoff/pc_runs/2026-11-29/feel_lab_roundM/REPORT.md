# Feel lab round M (one breath, the pole vault, the ember ribbon): PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_60f899a.zip` (**252 MB**). Yine yalnızca senin bakman için (jüri 10 üzerinden 7 verdi; sokağın en doğu ucu henüz çıplak). Eski zip'lerin hepsi `GONDERME_…` adını taşıyor.
2. Derleme bir küçük düzeltmeyle temiz (oyunun mantığına dokunmadan, bir başlık dosyasında dört satırın yeri değişti). Dört kaydın dördü de birebir tuttu.
3. Işık şeridi motorda gerçekten bir şerit: sırığın ucunun ardında altın renkli, kıvrılan bir bant. Dene: koşarken zıpla, havadayken J ile vur, yere değmeden bir sonrakine vur; koşarken S+J ile sırıkla atla.

**Changed in this round:** **one compile fix, committed** (`60f899a`, `Shell/SunturnDirector.h`; diff below and in
`compile_fix_SunturnDirector.h.diff`). Nothing else: no configuration, facts or data file. The ribbon trials changed
`st_breath_show.cpp` only in the working copy; it was restored and rebuilt. Every start used the silent path (the
watchdog never fired).

## Build card

**First build: FAILED, in Unreal's generated code, not in the new files.**

```
SunturnDirector.gen.cpp(148,210): warning C4305: 'initializing': truncation from 'size_t' to 'uint16'
SunturnDirector.gen.cpp(148,210): error C4309: 'initializing': truncation of constant value
... the same pair at (151,208), (153,214), (155,212)
Result: Failed (OtherCompilationError)
```

- **The cause:** those lines are UHT's property tables for `DemoGlowComps`, `DemoGlowMids`, `DemoMoteComps` and
  `DemoMoteMids`. Their `STRUCT_OFFSET(ASunturnDirector, ...)` must fit a 16-bit offset. Pass M made the plain
  `FSunturnProbe Probe` member (declared before them) larger: `lab_max_glows` 64 → 256, `lab_max_world_parts`
  64 → 96. That pushed their offsets past 65535.
- **The new portable files compiled cleanly in that same run:** `st_breath.cpp` and `st_breath_show.cpp`, plus the
  additions in `st_strike`, `st_feel_lab` and `st_lab_figure`. MSVC gave no warning on them.
- **The fix (smallest; a declaration move, no behaviour change):** the four `UPROPERTY()` containers move from after
  the KF1 switches to just after `SkelTest`, before `// ---- plain C++ state ----`. A comment marks the old place.
  The full diff is in `compile_fix_SunturnDirector.h.diff`.
- **Second build:** **Succeeded, 0 errors, 0 warnings**, 33 s.

**For the Linux side:** the mock compile cannot see this limit, because it is UHT's code. Any further growth of
plain state before a `UPROPERTY` in `ASunturnDirector` will hit it again.

## The start (`M_start.jpg`)

- **Log:** `feel lab: feel.json 8ad66e329df63af0, ...`, then
  `feel lab: 22 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)`. No warning.
- **The same as round S2's `S2_start.jpg`:** wall 13.5 / 13.5, house 30.6 / 30.6, lane top in the shade 27.0 / 27.0.
  The only visible differences are her idle pose and the HUD's keys line, which now names `koşarken S+J`.
- **Diagnostics:** `fps: 134.5 viewport 1920x1080`; `138 static instances in 32 groups, 82 props, 2 local lights`.

## The four replays (silent, no keys)

| record | loaded | result |
|---|---|---|
| A | 5564 steps, 17 marks, 137 events, 5 retunes | 17 OK, events 137/137, `digest 687493cdf1204f21 ... RESULT OK` |
| B | 4122 steps, 19 marks, 60 events, 0 retunes | **19 OK** (the six new mark digests included), events 95/95, `digest e8476e68a6db4556 ... RESULT OK` |
| goal | 2974 steps, 8 marks, 36 events, 0 retunes | 8 OK, events 50/50, `digest 34c1bfed92fb8254 ... RESULT OK` |
| **breath** | 3726 steps, 21 marks, 75 events, 0 retunes | **21 OK, events 128/128, `digest 8425b391d40eb753 ... RESULT OK`** |

## How the breath looks (the 21 stills `breath_<nn>_<mark>.jpg`; zoom: `breath_zoom_vault_and_line.jpg`)

1. **The ribbon** (`breath_11_s3_answer_4` to `breath_14_s3_answer_16`):
   - **One continuous band of light** behind the pole's tip, following its curving path. It is built of overlapping
     beads, which **show as separate dots only in its thin tail**.
   - **Colour:** warm gold with near-white cores. Bright, but not a flat white blob, and **not lost** against the
     street.
   - **It does not hide her.**
   - **Length:** about the same from link 4 to link 16, roughly 2-3 m in each still. **It does not visibly grow.**
     The shape changes (a hook at 4, a loop at 8, a long sweep at 12, a tall S at 16).
   - **Size trials at `s3_answer_12`** (rebuild each, working copy only; `ribbon_x1.5.jpg`, `ribbon_x2.jpg`,
     side by side in `ribbon_x1_x1.5_x2_crop.jpg`):

     | size | against her forearm | how it reads |
     |---|---|---|
     | ×1 | about the same | beaded |
     | **×1.5** | about the same to a little thicker | **reads best: the beads merge into one smooth band** |
     | ×2 | thicker | heavy, its core burns out to white |

     Both trials replayed to the same digest. Nothing is committed.
2. **Sparks and the flash:** small warm sparks show around the links in every long-line still. At `s3_exhale`
   (`breath_15`): **a warm dome of light on the stone under her**, quite solid and round, and the ribbon **hangs in
   the air** behind her as an S-curve, with sparks around it.
3. **The place's answers:**
   - **Signs at `s3_answer_4`:** the swinging sign by the post is seen at an angle (turned). One still cannot show
     the swing itself.
   - **Pigeons at `s3_answer_8`:** several flat grey ovals with a small dark tip, high on the wall at the left of the
     frame. They read as small grey leaves or stones more than as birds.
   - **Bells at `s3_answer_12`:** the pale bell boxes at the left are tilted, so they stir.
4. **Her body:**
   - **`s2_vault_plant`:** both hands up on the pole, the pole running down to the lane in front of the bollard,
     her body leaning on it.
   - **`s2_vault_release`:** her legs shoot forward, the pole behind and below her.
   - **The pole** is straight in both stills; **I see no bow**.
   - **No part is detached, left behind or stretched** in these or in the long line's stills: her hands stay on
     her arms, the pole stays in her hands.
5. **The east end** (`breath_17` to `19`): besides the bare blocks (known):
   - **a large pale lavender empty field** fills the upper middle: the far card's sky, with its lower edge showing
     as a dark wavy band across the frame;
   - **the street's stone card ends with a hard vertical edge** at the left;
   - at the right, **a tall pale, untextured vertical face**, probably the wall at x 103 without stone.
   - There is no free-standing stone card and nothing black apart from the bare blocks.
6. **The frame rate:**
   - `M_start` writes `fps: 134.5` (round S: 137.9).
   - **The breath replay writes no diagnostics file and no `fps` line.** Its log has only the replay's own pace:
     `3726 updates in 58.9 s of real time (63 per second, the still pictures included)`. Record B gives 70 per
     second by the same measure. Neither is a frame rate.

## The zip

- **Before the cook:** `git status` was clean under `Content/Sunturn/Data` (the compile fix committed first, so the
  version is not dirty). `Gen/Meshes` (349) and the 11 music files went out and came back; the counts match.
  `Gen/Backdrops` (66 files) stayed in.
- **The cook:** `Paketle.bat arkadas`: **BASARILI**, `0.1.0+60f899a`, 0 errors, 0 warnings. Build 57.84 s, cook
  26.14 s, stage 48.77 s, BuildCookRun 134.64 s.
- **The zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_60f899a.zip`, 251.7 MB (263,884,458 bytes), build
  `60f899a`. For the owner's eyes only.**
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

- **The staged data** holds `feel_playthrough_breath_replay.txt` (with A, B and goal).
- **Renamed:** `GONDERME_Gundondu_0.1.0_7888767.zip`.

## Section 6 (the screen): waits

An idle waiter is started after this push (ten idle minutes, at most 110 minutes). It covers:
- the new zip's first start and one vault;
- F1;
- the four hand stills;
- F1's breath line.

If it fires, they go into `SCREEN.md` here.

## Deviations

- **The compile fix** in `SunturnDirector.h` (above): the brief expected fixes in the new files; the error was in
  the generated code.
- **The ribbon trials** ran although the ribbon is a band: it is beaded, and ×1.5 reads clearly better.
- **No frame rate at the busiest moment:** the replay writes none.
