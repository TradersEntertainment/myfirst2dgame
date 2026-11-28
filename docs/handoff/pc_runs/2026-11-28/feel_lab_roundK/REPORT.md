# Feel lab round K (the dusk street behind the strip) + the friends' zip: PC report, 2026-11-28

**Sahip için (Türkçe):**
1. **`Hisset.bat`a çift tıklayınca artık şeridin arkasında akşam sokağı görünüyor:** mavi kapılı ev, FIRIN, BAKKAL, merdivenli yeşil ev. Kutular yok.
2. **Yeni zip hazır (ölçülen parlaklıkla):** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6452296.zip` (**251 MB**). İçinde sokak da var. Diğer dört zip `GONDERME_…` adını aldı; onları gönderme.
   Arkadaşlara göndermeden önce bir kez kendin dene. Başka bir Windows kullanıcısıyla deneme hâlâ yapılmadı.
3. **Hâlâ zayıf olan:** resim biraz karanlık ve morumsu. Şeridin direkleri ve babaları koyu duvarların önünde zor seçiliyor.
   Parlaklık artık ölçtüğüm değerde (0.8).

**Changed in this round:** nothing committed except this report. During the cook, `Gen/Meshes` and the music were
moved out of Content and back (counts below). `probe_feel.json` was changed only temporarily for the F5 trials and
then put back; git shows no change. `Sunturn/Build/` (written by packaging) is left untracked. No ini, `.uproject`,
facts or C++ was touched.

## 1. Does the street show?

**Yes: the houses, as in the references.** First still, at once: `street_start_first_nits0.5.jpg`. It shows the
stone house with the blue door and its lantern behind post 1, FIRIN's lit window, the timber house with lit windows
to the left, and the far town in haze above. Not black, not white, not boxes.

- **The material:** the imported material is in use (`emit_card`, parent
  `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Mask` for the fronts, `MI_Default_Opaque` for the far card).
  The picture's own light came through, so **the fallback (`use_unlit_cards`) was not needed and not run.** The zip
  ships with the imported material.
- **Logs:** `Sunturn.log` has `feel lab: 4 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)` and four
  `slot emission: bkd_gurup_* slot 0 'emit_card' EmissiveFactor (1.000, 1.000, 1.000) EmissiveStrength 0.50 (...)`
  lines. There is no `has no slot` warning.

## 2. Import and build

- **Order:** I built **before** opening the editor (the shell's C++ had changed, and an out-of-date module gives a
  rebuild prompt). `Build.bat SunturnEditor`: **Succeeded, 0 errors, 0 warnings**, 42 s, 16 compiles. No change.
- **The setup:**
  - It ran on opening the editor: `found 67 meshes and 239 sounds ...; 178 to import` (all re-imported).
  - It ended with `Sunturn setup finished: 67 meshes, 239 sounds, 0 errors (75 s)`,
    `enhancement card built: /Game/Sunturn/Gen/Materials/M_Sunturn_Card.M_Sunturn_Card` and
    `3 of 8 enhancements built`.
  - The four `backdrop card` lines and the `imported as` lines are in `setup_lines.txt`.
- **One difference from the brief:** each front card has **1 texture**, not 2:
  `backdrop card bkd_gurup_front_0: 1 textures (bkd_gurup_front_0_picture...)`. So `Gen/Backdrops` holds
  **12 files**: 4 meshes, 4 `emit_card` materials and 4 textures, not about 15.
- **Texture settings (step 2.3):** **not checked by hand.** I cannot click in the editor, and no banding is visible
  in the stills, so BC7 was not set.

## 3. Brightness (F5)

Trials at front = far = 0.5, 0.8 and 1.1 (`nits_0.5_0.8_1.1_vs_ref54.jpg`, with the reference at the bottom right).
The house area's mean luminance (0-255) against the reference's **33.1** was:
- 0.5 → 29.0;
- **0.8 → 34.3**;
- 1.1 → 38.9.

**Recommended: front 0.8, far 0.8.** I did **not** commit it, because `probe_feel.json` is generated on Linux, and the
zip carries the committed 0.5. The far card is not greyed out by the fog.

## 4. The stills against the references (at nits 0.8)

| still | same houses at the same place | feet / gap | banding | brightness | readability | edges |
|---|---|---|---|---|---|---|
| `street_54.jpg` | **yes**: blue door and lantern by post 1, FIRIN behind | no gap or pale stripe visible; the lane is very dark, so the line is hard to judge | none seen | matches the reference (above) | lamp line and title readable (cream); **posts and bollards hard to read**: dark brown on dark walls, where the reference's are pale | roofs clean against the far card; nothing black or flat grey |
| `street_62.jpg` | **yes**: BAKKAL with its awning and the pale misty wall, as in the reference | as above | none | ok | posts hard to read | clean |
| `street_70.jpg` | **yes**: the green plaster house with its outside stair, BAKKAL at the left | as above | none | ok | posts hard to read; the lamp line readable | clean |
| `street_zone1_start.jpg` | the houses continue behind zone 1; there is no reference for this spot (x 35 was not reached) | — | none | ok | the zone 1 pillar is dark on dark | clean |

- **Overall:** the engine frame has a **purple cast** where the reference is neutral. The lane and the area below
  it are dark purple, not the reference's grey.
- **Parallax** (the far card sliding more slowly than the house row): **not measured.** My two stills about 8 m apart
  show the far town moving a little, but I could not measure it.
- **x 35:** not reached. It needs climbing onto the 1.2 m ledge, which cannot be steered blind.

## 5. Frame rate and memory

- **Frame rate:** F1 at x 54 shows **139 fps** at 2560×1440 (round J2: 130 fps, measured in the packaged build).
- **GPU memory:** `nvidia-smi`: **5.7 GB** in use on the whole card (about 3 GB of it is the desktop), at 90 % GPU.

## 6. Replays (logs: `*_log.txt`)

All **RESULT OK** on the unchanged J2 digests:

| run | events | final digest | keys |
|---|---|---|---|
| A, no keys | 137/137 | `687493cdf1204f21` | — |
| A, keys | 137/137 | `687493cdf1204f21` | no warning |
| B, no keys | 95/95 | `e8476e68a6db4556` | — |
| B, keys | 95/95 | `e8476e68a6db4556` | no warning |
| goal, no keys | 50/50 | `34c1bfed92fb8254` | — |
| goal, keys | 50/50 | `34c1bfed92fb8254` | no warning |
| garden, keys | 71/71 | `a94078ac4b25c0dc` | — |

## 7. The friends' zip

- **Moves:** `Gen/Meshes` (349 files) and the 11 `mus_*.uasset` moved out, then back: 349 and 11. `Gen/Backdrops`
  (12 files) stayed in.
- **The cook:** `Paketle.bat arkadas` → **BASARILI**, `0.1.0+7ac105d`, **0 errors, 0 warnings**.
  Build 46.49 s, cook 37.32 s, stage 45.91 s, BuildCookRun 131.42 s.
- **The zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_7ac105d.zip`, 250.7 MB (262,859,405 bytes);** the
  archive folder is 373 MB. That is 6.5 MB more than J2's `498f270`.
- **Proof table** (`UnrealPak.exe <container> -List` over `Sunturn-Windows.utoc`, `.pak` and `global.utoc`):

  | string | count |
  |---|---:|
  | `mus_` | 0 |
  | `Characters/` | 0 |
  | `Mannequin` | 0 |
  | `T_UE_Logo` | 0 |
  | `Gen/Exp` | 0 |
  | `Gen/Meshes` | 0 |
  | `Plugins/NNE` | 0 |
  | `onnxruntime*` / `DirectML*` files | 0 |
  | **`Gen/Backdrops/bkd_gurup_`** | **16** |
  | **`M_Sunturn_Card`** | **1** |
  | `/InterchangeAssets/gltf` | 0 |

  - The `/InterchangeAssets/gltf` row reads 0 only because the listing writes the plugin's mount path as
    `Engine/Plugins/Interchange/Assets/Content/gltf/`. **The cards' parents are there**: `MI_Default_Mask`,
    `MI_Default_Opaque` (and the `_DS` variants), `M_Default`.
  - The loose data has `probe_feel.json` and `gen_manifest.json`, the latter with 8 lines naming `bkd_gurup_`.
- **Smoke test:**
  - Extracted with Explorer's zip engine into a fresh `C:\Users\Public\Masaüstü\Oyun Deneme K\`, started with no
    arguments.
  - The lab opens in zone 2 at dusk with the street behind her and **"Lambalar 2 / 6 · Lamps 2 / 6" in cream**
    (`zip_start_7ac105d.jpg`).
  - Space jumped and J struck (the record has `in 1 0 Jj`, `took_off`, `landed`, `in 1 0 Ss`); Esc quit.
  - `OKU_BENI.txt`: `vc_redist.x64.exe` named, both dialogs named, Turkish letters intact, no `[DOĞRULANACAK` or
    `[TO VERIFY` line. `THIRD_PARTY.txt`: UTF-8 and Turkish intact, no such line.
  - The test folder is deleted.
- **Older zips renamed:** `GONDERME_Gundondu_0.1.0_2f6c336.zip`, `GONDERME_Gundondu_0.1.0_98632c1.zip`,
  `GONDERME_Gundondu_0.1.0_498f270.zip`.
- **Second Windows user:** not tried (waiting for the owner's sentence).

Nothing is left running.

## Brightness 0.8 and the zip again

- **The pull:** HEAD `6452296`. In code and data, only `Shell/Demo/st_feel_lab.h` (the two default `nits` constants)
  and `probe_feel.json` (four cards at 0.8) changed.
- **Build:** `Build.bat SunturnEditor`: **Succeeded, 0 errors, 0 warnings**, 24 s.
- **`Hisset.bat`:** all four `slot emission` lines say **EmissiveStrength 0.80**. The start still
  (`street_start_nits0.8_default.jpg`) measures 34.4 in the house area, against 34.3 for my F5 trial at 0.8 and 33.1
  for the reference. The house row sits as in the trial.
- **Regression:** record B without keys: `events 95/95 matched, digest e8476e68a6db4556 expected e8476e68a6db4556
  RESULT OK`.
- **The zip, as in round K:**
  - `Gen/Backdrops` (12 files) stayed in. `Gen/Meshes` (349) and the 11 music files moved out and back; the counts
    match.
  - `Paketle.bat arkadas`: **BASARILI**, `0.1.0+6452296`, 0 errors, 0 warnings. Build 35.97 s, cook 22.31 s,
    stage 44.28 s, BuildCookRun 104.21 s.
  - **Proof:**
    - 0 hits for `mus_`, `Characters/`, `Mannequin`, `T_UE_Logo`, `Gen/Exp`, `Gen/Meshes`, `Plugins/NNE`, and no
      onnxruntime or DirectML file;
    - `Gen/Backdrops/bkd_gurup_` 16, `M_Sunturn_Card` 1, the Interchange glTF parents (`MI_Default_*`) 6;
    - the staged `probe_feel.json` has four `"nits": 0.8`.
  - **Smoke test:** a fresh folder, no arguments. The street at dusk with the lamp line; the house area measures
    34.0 (`zip_start_6452296.jpg`). J struck (`in 1 0 S`); Esc quit. The test folder is deleted.
- **THE zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6452296.zip`, 250.7 MB (262,859,868 bytes).**
- **Renamed:** `Gundondu_0.1.0_7ac105d.zip` → `GONDERME_Gundondu_0.1.0_7ac105d.zip`. All four older zips now start
  with `GONDERME_`.
- **Second Windows user:** still waiting for the owner's sentence. Nothing is left running.
