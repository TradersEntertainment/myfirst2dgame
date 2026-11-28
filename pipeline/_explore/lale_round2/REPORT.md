**Sahibine:** Bu tur için Tripo Studio geçmişinde **28 Kasım 2026, 03:51–04:24 (Türkiye saati)** arasındaki
**29 işleme** bakın:
- 11 metinden model (2'si sunucuda başarısız oldu, model gelmedi);
- 6 iskelet (rig);
- 12 dışa aktarma (6 FBX + 6 GLB).

Araçlar kredi göstermiyor. Tur, yönetmenin isteğiyle **lale_r2_b3'ten sonra durduruldu**; görüntü rotaları
çalıştırılmadı.

*(English: look up 29 calls in Tripo Studio's history, 2026-11-28 00:51–01:24 UTC: 11 text-to-model including 2
server failures, 6 rig, 12 export. The MCP shows no credits. Paused by the director after lale_r2_b3.)*

# Lale, round 2: the two finalists, six text routes (PC report): PAUSED BY THE DIRECTOR AFTER lale_r2_b3

- **Brief:** `docs/handoff/briefs/lale_round2_pc.md`.
- **Prompts:** `docs/design/character/lale_round2.json`, all six sent **verbatim** (checked byte for byte;
  914–1021 characters, so no shortening).
- **Calls:** every call is in `manifest.json` (parameters with the full prompt, ids, server seconds,
  `glb_stats.py` statistics, board timings).
- **Comparison sheets** (`character.compare`, the six boarded ids): `previews/character/lale_r2_faces.jpg`,
  `previews/character/lale_r2_costume.jpg`.
- **The pause:** the director paused the round after the model in hand: no new generation, rig, export or
  texture call, and **no image route** (`lale_r2_h_img` and `lale_r2_b_img` were not run). By then all six text
  entries were generated, rigged, exported and boarded.

## Summary

| id | idea in five words | triangles | seconds: generate / rig / FBX / GLB / board | retried | rig ok | board device |
|---|---|---:|---|---|---|---|
| lale_r2_h1 | plain face, baseline costume, knot | 41 428 | 80.1 / 23.6 / 7.9 / 16.4 / 562 | **yes, the retry is kept** | yes, 80 joints | OptiX for the first phase, **then CPU** (see "The GPU switch") |
| lale_r2_h2 | same face, ten years tired | 41 560 | 92.9 / 62.2 / 8.8 / 9.7 / 53 | yes; the first is kept | yes, 80 | OptiX, every phase (launcher) |
| lale_r2_h3 | same face, early-2000s clothes | 39 794 | 84.6 / 22.7 / 10.5 / 7.5 / 53 | no | yes, 80 | OptiX, every phase (launcher) |
| lale_r2_b1 | composed face, baseline costume, knee | 39 780 | 90.2 / 21.8 / 11.1 / 7.5 / 50 | yes; the resubmission is kept | yes, 80 | OptiX, every phase (launcher) |
| lale_r2_b2 | same face, coat to mid-calf | 40 650 | 87.1 / 21.2 / 8.6 / 9.5 / 49 | the retry **failed on the server**; the first is kept | yes, 80 | OptiX, every phase (launcher) |
| lale_r2_b3 | same face, early-2000s clothes | 40 622 | 90.4 / 20.2 / 9.3 / 6.7 / 53 | no (the retries were used up) | yes, 80 | OptiX, every phase (launcher) |

- **Settings:** `hd`, `v3.1-20260211` (the newest HD version the tool lists; the Nexus versions belong to the
  other family), texture + PBR, `detailed`, `delight`, `quad=false`, `face_limit` 42 000.
  - **Seeds: not set.** `tripo_text_to_model` has no `model_seed` or `texture_seed` parameter (I read the
    schema, without calling it, before the first call), so 201–203 could not be used. A "retry with the next
    seed" is therefore a new generation under a new key.
- **Calls:** 11 `tripo_text_to_model`, 6 `tripo_rig_model`, 12 `tripo_export_model` = **29 of the 38-call
  budget**.
  - **Two server failures:**
    - `r2v-b1-1`: status `fail` after 84.7 s, no model, no message. Resubmitted once as `r2v-b1-1b`, which
      succeeded; this is not a Gate-0 retry.
    - `r2v-b2-2`: the fourth Gate-0 retry, also `fail` after 81.7 s, no model. The first b2 is kept, as the
      brief says after the fourth retry.
  - **No permission prompt or credit block** came up.
- **Exports:** FBX with embedded textures, 6.96–7.56 MB; GLB with `texture_size` 2048, 1.82–2.08 MB. Every rig
  has 80 joints in Unreal-mannequin names.
- **Files over 8 MB** (in `_big/`, git-ignored): `lale_r2_h2_model.glb` (8.44 MB) and
  `lale_r2_h2_rigged.glb` (8.56 MB). Everything else is in git, including the two unused retries
  (`model_retry.glb` in h2 and b1) and the chosen h1 retry.
- **Safety copy:** round 2's files are in the local copy `D:\Gundondu_Arsiv\2026-11-28\_explore\` (round M0a).

### Gate 0 (preview and board)

**All six first results were double-breasted**: two rows of buttons, against "single-breasted". With round 1
that makes 12 double-breasted coats out of 14, so the generator does not follow this word.

I spent the four retries two per finalist:
- **h1 and h2** (Sade: the baseline and the "tired" face);
- **b1 and b2** (the composed face: at the knee and at mid-calf).

h3 and b3 (the year tests) kept their only result.

| id | one figure | single-breasted | knot at the nape | arms 35–50° | kept |
|---|---|---|---|---|---|
| h1 first | yes | no | yes | **no** (T-pose) | |
| h1 retry | yes | **closest yet**: one button column per panel; open, it reads single-breasted (a tailor might call the cut double) | yes | yes (~40°) | **kept** |
| h2 first | yes | no | yes (loose) | ~30° | **kept** (the face is the idea) |
| h2 retry | yes | no | (not boarded) | ~35° | |
| h3 | yes | no | yes | ~45° | kept |
| b1 (resubmitted) | yes | no | **no** | ~40° | **kept** |
| b1 retry | yes | no | (not boarded) | **no** (T-pose) | |
| b2 first | yes | no | **no** | ~35° | kept (the retry failed) |
| b3 | yes | no | **no** | **no** (T-pose) | kept |

- **Fully passing:** none. h1 passes three of the four points, and arguably the fourth.

## The boards

- **Command:** each was rendered with the brief's command, from `C:\Sunturn\pipeline`, with
  `SUNTURN_RENDER_DEVICE=GPU`, `SUNTURN_RENDER_QUALITY=8`, the two scratch variables, `--title` and `--idea` from
  the JSON, `--standins scarf,braid,lighter,pole`, and no `--out`. The boards are in
  `previews/character/lale_r2_*/` (`board.jpg`, `board_1920.jpg`, `key.jpg`, `parts/`; about 4.6 MB each,
  largest file 1.04 MB).
- **Subjects:** for h1 the subject was the chosen file, passed explicitly (`model_retry.glb` + its
  `rigged.glb`). For h2 it was the `_big` pair. For the others it was `model.glb` + `rigged.glb`.
- **What runs on Windows now:** the Linux side's fonts in the repository (Turkish letters render correctly), the
  `tempfile` defaults and the GPU switch.

### The GPU switch: the first board fell back to the CPU after its first phase

- **The first board's device line:** `[character] render device: OPTIX (NVIDIA GeForce RTX 3090)`.
- **But it took 562 s:** `atelier` 66.8 s, `world` 247.9 s, `key` 244.3 s (the key image 2880×1620 at
  160 spp took 242.8 s). Only one device line is logged, at the first `stage.reset()`.
- **The cause, verified on this PC:**
  - `bpy.ops.wm.read_factory_settings(use_empty=True)` resets the Cycles add-on preferences. Before:
    `compute_device_type=OPTIX`, the RTX 3090 enabled. After: `compute_device_type=NONE`, nothing enabled.
  - `stage._setup_gpu()` caches its first answer (`_GPU`) and returns it without setting the preferences again.
  - So every phase after the first runs with `scene.cycles.device = 'GPU'` but no compute device, which means
    the CPU, while the log still says OPTIX.
- **The fix, for the Linux side:** in `_setup_gpu()`, cache only the detected kind, and set
  `compute_device_type` plus the devices' `use` on **every** call. Also set
  `scene.cycles.denoising_use_gpu = True` (its default is False: OIDN on the CPU).
- **What I did (no pipeline file changed):** I rendered h2, h3, b1, b2 and b3 through a throwaway launcher in the
  git-ignored scratch folder (`.render-scratch/board_gpu2.py`). It runs `character.board` unchanged and, after
  every `stage.reset()`, sets OptiX on the 3090 and GPU denoising, as in the render-farm round.
- **Result:** **46–51 s of rendering per board, every phase on OptiX** (key image about 10 s, the world about
  12 s). The pictures are the same as on the CPU, only faster.
- **h1's board** stays as rendered (CPU for the world and key phases); the picture is equivalent.
- **Note on speed:** 50 s at quality 8 is the GPU speed; the "about 20 s" of the render-farm report was quality 1.

## Per model (from the preview, the board and the two comparison sheets)

- **Shared:** across all six:
  - **Fingers: fused on every model.** In the hand detail, four fingers form one paddle with only the thumb
    free; the same on both hands (as far as the turnaround shows).
  - **Skirt weights:** the board's weight panel shows the coat below the hip weighted to the legs on all six.
    This is round 1's "thighs, not pelvis" fault, unchanged.
  - **Hair under studio light:** it **reads silver-grey** on every board (the turnaround, the faces, the
    nape), although it is dark brown to black in Tripo's previews. Under the warm candle and night lights it
    reads dark. Probably a sheen of the generated hair material; it may push the blind viewers' age read up.
  - **Trousers:** both legs show under every coat, between the open panels and below the hem.
- **Back vent:** a centre-back seam runs to the hem on all six. A vent opening is not distinct at board size.
- **Sameness:** the generator does not hold a face across a finalist's three prompts. h1, h2 and h3 are three
  different women, and so are b1, b2 and b3.

**lale_r2_h1, Sade, sözle (the retry).**
- **Coat:** one button column on each panel, worn open; reads single-breasted from the front (the only one of
  the six).
- **Knot:** a **low bun at the nape**, the hair ending clean above the collar.
- **Hem:** below the knee.
- **Arms:** about 40°.
- **Face:** an adult of about 30–35, pale pink skin, light grey-green eyes, a plain face.
- **Night 1:1:** the bun shows against the lit wall, and she reads as a woman.
- **Nothing fused.**

**lale_r2_h2, Sade, yorgun.**
- **Coat:** double-breasted.
- **Knot:** a low **loose knot with strands**; not clean at the nape.
- **Hem:** below the knee, nearly mid-calf.
- **Arms:** about 30°.
- **Face:** **the strongest face of the round**: olive, tanned skin, darker eyes, heavy lids, reads about 40 and
  tired rather than old.
- **Fused:** **a thin rod-like piece on the cheek** (in the three-quarter face), like a hairpin or a cigarette.
- **Night 1:1:** reads as a woman (the knot).

**lale_r2_h3, Sade, 2004.**
- **Coat:** double-breasted.
- **Knot:** a **textured bun**.
- **Clothes:** faded grey jeans and a fine knit; they date to the early 2000s.
- **Arms:** about 45°.
- **Face:** about 30, smooth and model-pretty, green eyes, pale skin. The "fashion" risk again.
- **Night 1:1:** reads as a woman.

**lale_r2_b1, Onun paltosu, sözle (the resubmission).**
- **Coat:** double-breasted.
- **Knot: no.** The hair is braided tight to the skull, with no bun (fails Gate 0 on this point).
- **Hem:** below the knee.
- **Arms:** about 40°.
- **Face:** composed, about 33, grey eyes, pale skin.
- **Night 1:1:** a smooth round head; it reads more as "a person in a coat" than as a woman.

**lale_r2_b2, Onun paltosu, uzun.**
- **Coat:** double-breasted, **hem at mid-calf** (the long one, as asked); the legs show below it.
- **Knot: no** (a smooth cap that reads as short hair).
- **Arms:** about 35°.
- **Face:** about 30, grey-blue eyes.
- **Lighting:** the darkest key image of the six; the face is in shadow.
- **Night 1:1:** androgynous.

**lale_r2_b3, Onun paltosu, 2004.**
- **Coat:** double-breasted, at the knee, over jeans.
- **Knot: no.**
- **Arms:** **T-pose**.
- **Face:** young, about 25.
- **Night 1:1:** androgynous.

## My two picks (from the previews and the boards; the decision follows the blind viewers)

1. **lale_r2_h1:** the only coat that reads single-breasted. It has the knot, the arm angle and a plain adult
   face. It is the one closest to the brief.
2. **lale_r2_h2:** the most specific, "tired, not old" face of the round, and the knot. It needs the cheek
   artefact removed and is double-breasted.

The b side lost its knot in all three results. If one model from each finalist is wanted, b1 is the best of
the b side.

## Not done (paused) and what is open

- The two image routes, `tripo_texture_model`, and any further retry.
- **For the Linux side:** the `_setup_gpu()` fix above. The board command must be re-run for all eight after it
  (the director's plan). The h1 retry is boarded from `model_retry.glb`; the folder also holds the rejected
  first `model.glb`.
