# Feel lab round L (the living body) + the owner's zip: PC report, 2026-11-29

**Sahip için (Türkçe):**
1. **Zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3fa6143.zip` (**251 MB**). **Bu zip yalnızca senin bakman için, arkadaşlara gönderilecek zip değil:** Linux'taki jüri bedene 10 üzerinden 7 verdi, 8 gerekiyordu. Eski zip'lerin hepsi `GONDERME_…` adını taşıyor.
2. Derleme temiz (0 hata, 0 uyarı); üç kayıt da birebir tuttu. Hepsi ekranına, klavyene ya da hoparlörüne dokunmadan yapıldı.
3. Motor bedenin tamamını çiziyor: örgülü saç, kırmızı atkı, ceket parçaları, koyu botlar; sırık elinde. Eksik ya da yerinden çıkmış parça görmedim. Bakman gereken: koşarken, zıplarken ve inerken ona bakmak istiyor musun? Açık renkli ceketle kolları gövdesinden zor ayrılıyor.

**Changed in this round:** no configuration, facts, data or code file was committed; only this report and its
pictures.
- `probe_feel.json` was changed only in the working copy for the coat trial and restored.
- The stills record was copied into `Data` and moved back out to scratch. (The delete command was blocked; see the
  deviations.) `git status` shows `Content/Sunturn/Data` clean.
- HEAD is `3fa6143`. Every start of the game used the silent path (hidden, off-screen, no sound, the watchdog), and
  the watchdog never fired.

## Build card

- **Build:** `Build.bat SunturnEditor Win64 Development`: **Succeeded, 0 errors, 0 warnings**, 30 s, 12 compiles,
  **including `st_lab_figure.cpp`** (its `.obj` is 0.8 MB). MSVC accepted the 3465 new lines as written. **No fix.**
- **`feel lab:` lines** (`L_start_log.txt`): the `feel.json cd29be44d1a30551` record line and
  `feel lab: 4 backdrop cards behind the strip, 0 skipped (goal end hour 20.60)`. No other `feel lab:` line and
  **no `bad tint colour` warning.**

## The three replays (silent, no keys)

| record | loaded | result |
|---|---|---|
| A | 5564 steps, 17 marks, 137 events, 5 retunes | 17 OK, events 137/137, `digest 687493cdf1204f21 expected 687493cdf1204f21 RESULT OK` |
| B | 4122 steps, 19 marks, 60 events, 0 retunes | 19 OK, events 95/95, `digest e8476e68a6db4556 ... RESULT OK` |
| goal | 2974 steps, 8 marks, 36 events, 0 retunes | 8 OK, events 50/50, `digest 34c1bfed92fb8254 ... RESULT OK` |

## The committed K2 values (run t8), checked

Patches on `body_start.jpg`, at the zone-2 start:

| patch | this round | t8 |
|---|---|---|
| P-lane spread | **0.02** (27.2, 27.5, 27.6) | 0.03 |
| P-wall spread | **0.04** | 0.04 |
| P-house luminance | **30.6** | 30.6 |

Posts: 36 / 66, the same as t8. Figure against her background: 3.3 (t8: 4.4, with the old pale mannequin; the new
body has a dark head and boots).

## The dark plate (goal end, `goal_end_plate.jpg`)

**"Hepsi yandı · 0:20" is now clearly readable** on the plate; the lit window no longer shows through.
- The plate is about **904 px wide**. That is **right**: it holds the longest line (the English subtitle, which ends
  about 75 px before the plate's edge).
- It covers the left half of the BAKKAL sign behind it, which does no harm.

## The eight stills against the reference

Files: `body_<nn>_<mark>.jpg`. Side by side with the reference panels, cropped around her and doubled:
`compare_body_vs_reference_1.jpg` (B1-B4) and `_2.jpg` (C1-C4). All eight are **the new body**: braid, red scarf
and tie, dark hair and boots, coat panels, a nose. None is the blocky mannequin.

| still | panel | parts and places | pole | colours | shadows |
|---|---|---|---|---|---|
| `00_b0_start` | B1 | complete; standing, staff upright beside her, as B1 | upright in her hand | hair and boots dark, scarf red; the pale coat merges with her arms | faint on the dark lane |
| `03_l1_run` | B2 | complete; the run's lean and stride as B2 | across her body, flame end forward-up, as B2 | as above | faint |
| `04_l2_apex` | B3 | complete; the stretched apex, braid trailing, as B3 | horizontal across her, as B3 | as above | not on the lane (she is high) |
| `07_l5_landing` | B4 | complete; the landing with the dust disc at her feet, as B4 | upright behind her, as B4 | as above | faint |
| `02_b2_bounce_give` | C1 | complete; the wheel after the strike | down beside the post, flame end at the foot, as C1 | as above | faint |
| `05_l3_plant` | C2 | complete; knees up, as C2 | **planted: its butt on the bollard's top**, as C2 | as above | faint |
| `06_l4_spring` | C3 | complete; flown feet first, as C3 | across her, flame end toward the post, as C3 | as above | not on the lane |
| `08_b3_take_younger` | C4 | complete; the fold, with the translucent dust discs at her feet, as C4 | upright by her, as C4 | as above | faint |

- **No part missing, detached, left at the origin, turned the wrong way or wrongly sized that I can see at this
  size.** (40 parts are not countable one by one in a 21 m still.)
- **Nothing black or untextured.**
- The camera's perspective shifts her against the posts a little compared with the flat reference, as expected.
- Her shadows are faint on the dark lane: present, not judged as whole.

## The coat trial (`coat_trial.jpg`; side by side: `coat_pale_vs_trial.jpg`)

- **Pale coat (`#C9C1B3`, committed):** her arms and the coat panels are hard to tell from her trunk; the body reads
  as one pale shape. The whole body stands out well from the street (3.3 against her background).
- **Trial (`#7F8791`):** the arms and the coat's front and back panels separate clearly from her pale trunk and legs.
  The whole body still stands out (2.5, above 1.6).
- Neither value was committed.

## Frame rate and parts (off-screen; provisional)

From `SunturnDiagnostics-L_start.txt` against round K2's `SunturnDiagnostics-t8.txt` (the same start):
- **L:** `fps: 129.3 viewport 1920x1080`, `104 static instances in 14 groups, 72 props, 2 local lights`.
- **K2 t8:** `fps: 131.2 viewport 1920x1080`, `104 static instances in 14 groups, 50 props, 2 local lights`.

So **72 props as expected**, and the 22 more parts cost about 2 fps.

## The zip

- **Before the cook:** `git status` showed nothing under `Content/Sunturn/Data`. `Gen/Backdrops` (12 files) stayed in.
  `Gen/Meshes` (349) and the 11 music files went out and came back; the counts match.
- **The cook:** `Paketle.bat arkadas`: **BASARILI**, `0.1.0+3fa6143`, 0 errors, 0 warnings. Build 40.42 s, cook
  46.91 s, stage 47.06 s, BuildCookRun 136.61 s.
- **The zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3fa6143.zip`, 250.7 MB (262,928,461 bytes), build
  `3fa6143`. For the owner's eyes only.**
- **Proof table** (`UnrealPak -List` over both containers and the pak):

  | string | count |
  |---|---:|
  | `mus_` | 0 |
  | `Characters/` | 0 |
  | `Mannequin` | 0 |
  | `T_UE_Logo` | 0 |
  | `Gen/Exp` | 0 |
  | `Gen/Meshes` | 0 |
  | `Plugins/NNE` | 0 |
  | `onnxruntime` / `DirectML` files | 0 |
  | `stills_replay` | 0 |
  | `Gen/Backdrops/bkd_gurup_` | 16 |
  | `M_Sunturn_Card` | 1 |
  | the Interchange glTF parents `MI_Default_*` | 6 |

- **The staged `probe_feel.json`'s `looks`:** `"dark": "#4A423A"`, `"scarf": "#922B2F"`, `"coat": "#C9C1B3"`.
  No stills record in the staged data.
- **Older zip renamed:** `GONDERME_Gundondu_0.1.0_6452296.zip`. All five older zips now start with `GONDERME_`.
- **The packaged exe's silent still:** not tried. I am not sure the Shipping exe honours the hidden switches, and
  the brief says not to try then. It waits for section 7.

## Section 7 (needs the screen): not done

Rule 2 was not met: about 4 minutes since the last input when checked. **Not done:**
- the zip's smoke test;
- the four hand stills and the eye checks (breathing, planted feet in turns, arms and pole with the stride);
- F1's frame-rate line;
- the ten-second recording;
- the on-screen / off-screen pair.

## Deviations

- **A permission block:** my permission system refused one command, "Remove-Item on system path 'C:\Sunturn' is
  blocked. This path is protected from removal", which was meant to delete the copied stills record. I did not
  retry it.
  - I **moved** the record out of `Data` into `.render-scratch\L\` instead.
  - It was never committed and is not in the zip (`stills_replay` 0).
- **Older replay pictures:** not moved out of the screenshot folder first. I copied only the pictures each run wrote,
  by their time.

Nothing is running.
