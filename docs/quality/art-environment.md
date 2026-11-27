# Sanat yönetimi — mekânlar, malzemeler, ışık, renk: kalite çıtası, denetim, iş paketleri

*Art direction — environments, materials, light, colour: the bar, the audit, the work packages.*
Written 2026-11-27 (night) by the environment art director brought in for the AAA quality-bar round.
Scope: everything on screen that is not a character and not the far vista (the vista round,
workflow `sunturn-vistas`, owns backdrops and sky). Binding sources above this document:
`docs/design/DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md`, `docs/TECH_SPEC.md`.

## Sahip için özet (Türkçe)

- **En büyük eksik: oyunun bir renk senaryosu yok.** Renk senaryosu, oyunun her duygusal anını küçük
  bir kareyle gösteren şerittir (Pixar'ın filmlerden önce yaptığı şey). Bizde yalnızca tek tek
  bölümlerin palet tablosu var ve o tablo da artık geçersiz olan dünya yolculuğuna göre yazıldı.
  Saatli'nin dört yüzü (sabah, öğle, akşam, gece yarısı) ve kırk günü için renk şeridi ilk iştir.
- **KF1 (ilk kare) iyi bir başlangıç ama henüz bitmiş değil.** Fenerin bal rengi havuzu doğru: karede
  tek sıcak şey o. Ama 10. geçişte (a) A karesinin alt %40'ı boş, karanlık bir kaldırım şeridi;
  (b) B karesi tek tonlu bir mavi (piksellerin %94'ü mavi tonda; gökyüzü duvarlardan parlak);
  (c) fırının tabelası boş koyu bir dikdörtgen; (d) uzak kasaba beyaz kutular. Ölçümler aşağıda.
- **Malzeme kütüphanesi kâğıtta çok iyi, kodda yok.** `ART_DIRECTION.md` §3.2 ustaca yazılmış; ama
  boru hattında bu malzemeleri üreten bir kütüphane, örnek küreler, tek bir ışık altında karşılaştırma
  sayfası yok. 2004'ün malzemeleri (beton, sıva, asfalt yaması, galvaniz, plastik sandalye, PVC,
  emaye sokak levhası) listede hiç yok.
- **Eskime, kir, ıslaklık ve yazı (tabela) için hiçbir sistem yok.** Bunlar "bitmiş" görünümün yarısıdır.
- **Dedenin atölyesinin içi tasarlanmadı.** Oyunun en önemli iç mekânı.
- **Ajanlar hareketi göremez; o yüzden ölçen ve gösteren araçlar** (değer küçük resmi, renk haritası,
  detay yoğunluğu haritası, ekran-genişliği şeridi, kör izleyici) ilk paketler arasında.
- Aşağıda 16 iş paketi sıralı olarak var; her biri bu gece başlatılabilir ya da neyi beklediği yazılı.

---

## 1. The bar (testable statements)

"AAA" here means the finish of the best small-team atmospheric side-on games, not their scale
(`DIRECTION_V2.md` §4). The statements below are the things whose absence makes a player or a
reviewer say "this is not finished". Each is phrased so that a reviewer, a script or a blind viewer
can say pass or fail. Numbers already fixed in `ART_DIRECTION.md` §4–§5 are referenced, not
repeated.

### 1.1 Colour script and emotional colour
- B1. A colour script exists for the whole of version 1: one small frame (≥ 320 px wide) per beat,
  in story order, on one strip, each with its hour, its key, its dominant hue and one line of
  feeling. Every scene that is built names its cell on that strip.
- B2. The strip, viewed at 1600 px wide, shows a designed arc: no two adjacent beats share both
  key hue and mean value; the four faces of the day (morning, noon, evening, midnight) are
  distinguishable from the strip alone by a blind viewer (≥ 4 of 5).
- B3. Every frame obeys "only the light has colour": surface chroma per `ART_DIRECTION.md` §4.1–4.2;
  AND the frame is not monochrome — at night, ≥ 2 distinct light hues (cool sky key + a warm or
  hour-light practical) occupy ≥ 1.5 % of the frame each; no single hue band (30°) holds more than
  85 % of the chromatic pixels (C > 0.03).
- B4. The sky is never the brightest large field of a night frame: the mean L of the sky region is
  at least 0.04 below the moonlit lime wall.

### 1.2 Value and composition
- B5. The frame read at 160 px wide, posterised to 5 values, still shows the focal point, the play
  path and the depth layers (blind viewer names the focal point in ≥ 4 of 5).
- B6. Depth layers step in value: each layer back from the play plane differs from the one in front
  by ≥ 0.04 L (lighter by day and in haze, darker against a lit sky), measured on layer masks.
- B7. No dead band: no horizontal tenth of the frame has both mean L within 0.02 of its neighbours
  AND detail energy below 60 % of the frame's median (the empty cobble strip of KF1-A fails this).
- B8. Rest ≥ 30 % and detail ≤ 40 % of the frame (`ART_DIRECTION.md` §7.2), measured by a detail-
  density map, and detail peaks coincide with the focal point and the play path.

### 1.3 Light
- B9. Every scene × face has a light plot: the key named, its colour and level, every practical with
  its kind (flame / bulb / window / ember) and its job (story, path, interactable, mood).
- B10. Exposure targets of `ART_DIRECTION.md` §5.4 are met on the displayed frame in BOTH the previz
  and the engine; the same frame from both differs by ≤ 0.05 mean L and ≤ 0.02 median chroma.
- B11. Every practical lights something (a falloff on a wall, a shape on the ground) and leaves the
  mark of its life (soot above flames, a dust-free disc under a hung bulb, insects at night).
- B12. The hour-light is always the most saturated thing in its frame (`ART_DIRECTION.md` §9).

### 1.4 Materials and surfaces
- B13. Every surface material in a built scene comes from the coded library (or a written, reviewed
  addition), and the library's swatch sheet exists under three standard lights (moon 0.15 lux,
  lantern 14 cd at 0.5 m, noon sun) with its chroma/roughness checked by script.
- B14. The library covers the real year: concrete and cement render, asphalt patching on cobbles,
  galvanised steel, enamel plates, oil paint on iron and wood in period colours, plastic (chairs,
  crates, water cans), PVC pipe, marble thresholds, tin cans as planters — each aged.
- B15. Generated (Tripo) and code-built assets placed side by side are indistinguishable in
  treatment: albedo value and chroma within the library bands, roughness from real ORM (never a
  flat 0.5), texel density within ±25 % of its layer's target. A lineup sheet proves it.
- B16. No surface in the play and near layers is clean or uniformly noisy: every one carries wear
  with a cause (feet, hands, rain, soot, sun, cats, carts), at least one mend, and grime gathered in
  corners and at the foot of walls.

### 1.5 Wear, decals, wetness
- B17. A decal and trim kit exists (soot, rust run, damp rise, hand grime, poster remnant, chalk,
  oil, tyre and cart marks, bird droppings, cat prints, pencil marks), each with a placement rule
  "cause → place", usable in Blender and as engine decals with the same textures.
- B18. Wetness is a parameter, not a separate asset: darkening + roughness drop + puddle mask that
  matches in previz and engine; wet appears only where water stands or falls (a night is not wet by
  default).

### 1.6 Props, street furniture, signage
- B19. Every prop at hand scale has a history tag (who uses it, since when, what wore it) in its
  sidecar; at least one third of the props in a scene are specific to the household or trade,
  not generic town clutter.
- B20. Street furniture is true to an Aegean hill town in autumn 2004 (concrete poles and overhead
  wires, meter boxes, the blue enamel street name and door-number plates, a muhtarlık notice board,
  a fountain with a dated inscription, plastic chairs at the tea house, gas-cylinder cages, a
  dolmuş stop) and contains no real brand, logo or legible trademark.
- B21. Every visible sign and notice is designed type: hand-painted signs show brush logic (stroke
  contrast, uneven baselines, repaints showing through), printed notices use period-plausible
  type; all text is Turkish, correct in spelling and dotted/undotted i, and either readable and
  written down in the scene document or deliberately unreadable at game distance. No blank sign
  boards, no lorem, no English.
- B22. No accent paint on interactables; they are found by light, polish, motion or Lokum within
  1 s (`ART_DIRECTION.md` §7.3), tested blind.

### 1.7 Interiors and dressing as storytelling
- B23. The timekeeper's workshop is designed as a room with a history (layout, every wall, the bench,
  the tagged repairs, his corner, what changed after his death) and judged by a key frame before any
  other interior.
- B24. Every screen-width has the three layers of detail; each "secret" is listed in a per-scene
  ledger (position, what it says, who placed it in the fiction, when it is visible) and a script
  checks that every screen-width of the play path has ≥ 1 entry.
- B25. Each household's set dressing says three things without words: who lives here, what they
  do every day, what they lost (the routine that goes around it — `PREMISE_V3.md` §3).
- B26. The same street, played by morning and by evening, shows the trace of the other pass (a
  door left open, a lamp still burning, a knot, a ladder) — dressing is stateful and scripted.

### 1.8 Vegetation near the play
- B27. Plants are true to the place and the season (October–November on the Aegean: plane leaves
  turning and falling, figs bare of fruit, vines yellowing, geraniums and basil in tins, weeds in
  cobble joints, olive and cypress behind) and move with the wind of the scene (no plant is
  static in a scene with wind).
- B28. Flowers obey the colour ceiling: no plant colour competes with Lale's scarf or an hour band
  (red geraniums are faded, in shade, or replaced by pink and white ones).

### 1.9 Review and finish
- B29. No scene is called finished until it has passed a written gate: block-out → light → dress →
  secrets → grade → engine parity → blind test, each with its picture on disk and its numbers.
- B30. Nothing shown to the owner contains a box, a stand-in, a blank board, a default material, a
  test overlay or a debug colour (`DIRECTION_V2.md` §4.6b).

---

## 2. The audit (2026-11-27, night)

States: **missing**, **weak**, **under-scoped** (in progress but the brief does not reach the bar),
**in hand** (being done tonight by someone else; not a gap), **fine**.
Numbers marked (m) were measured tonight on the displayed JPEGs with an OKLab script (no EXR masks:
whole-frame and row-band values only).

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| A1 | Colour script for the game | **missing** | no file; `grep -ri "colour script"` in `docs/` finds nothing; `ART_DIRECTION.md` §4.3 is a per-chapter palette table for the retired seven-chapter journey | without it, every scene is graded alone and the game has no emotional colour arc; the one-town structure (four faces × forty days) makes it MORE needed, since the same streets repeat |
| A2 | Palette for one town (spaces × faces) | **missing** | §4.3 rows I, IV, IX, X, XII describe places no longer in v1; P and F rows survive | the four faces of `PREMISE_V3.md` §2 have no colours |
| A3 | Material library (written) | **fine** | `ART_DIRECTION.md` §3.2: base colours, chroma, roughness, wear causes | the best part of the art direction |
| A4 | Material library (as code, swatches) | **missing** | `pipeline/cozykit/materials.py` (140 lines) builds generic slot materials; no node-group library, no swatch sheet, no chroma check of materials under light | rule B13; agents cannot reuse a lime wash, they re-invent it per asset |
| A5 | 2004 materials | **missing** | §3.2 has no concrete, render, asphalt, galvanised, plastic, PVC, enamel; the town is written as "some decades ago" in places | the research (`saatli/research_the-real-town.md`) fixed the year as 2004; a 1950s town would be the first thing a Turkish player notices |
| A6 | KF1 lighting and focal point | **fine** | `previews/kf1/pass_10_A.jpg`: one honey pool, the only warm thing (warm px 2.0 % (m)); mean L 0.216, darkest 5 % 0.116 (m), inside §5.4 | the mechanic will read |
| A7 | KF1 Frame A composition | **weak** | `pass_10_A.jpg` row bands L 0.21 / 0.17 / 0.17 / 0.17 for the bottom 40 % (m): a wide dark empty cobble field; two puddles only | fails B7; at the game camera the street IS the play path and must carry the most crafted surface |
| A8 | KF1 Frame B colour | **weak** | `pass_10_B.jpg` (letterbox cropped): 94 % of pixels blue (h 200–290, C > 0.03), median C 0.061 (m); one lit window, one lantern, one wall lamp | fails B3: a flat blue night, which `LOOK_FRAME_BRIEF.md` §7 itself names as a fail; `ART_DIRECTION.md` §14 forbids monochrome |
| A9 | KF1 Frame B value structure | **weak** | row bands 0.30 0.31 0.30 0.28 0.25 0.24 … (m): the sky (0.30) is brighter than the façades (0.24–0.25); frame mean 0.275 above the 0.20–0.26 target | fails B4 and B6: the layers do not step; the poster reads as a cut-out against a lit backdrop |
| A10 | KF1 far town | **in hand / weak** | `pass_10_B.jpg`: stacked white boxes with black slot windows; `sat_town_layers` in `previews/assets/sat/_sheet.jpg` | owned by the vista round (DIRECTOR_NOTES §11); listed so that KF1 is not shown to the owner as final with it |
| A11 | Signage in KF1 | **weak** | bakery sign is a blank dark rectangle (`pass_10_A.jpg` left; `sat_bakery_corner` on the sheet); the house row has bare slots | fails B21 and B30; a blank sign is the clearest "unfinished" tell there is |
| A12 | Signage and typography system | **missing** | no lettering kit, no font list for the town, no rules; `ART_DIRECTION.md` §4.3 names "hand-painted shop signs" as P's motif and nothing builds them | the town's own motif has no tool |
| A13 | Street furniture of 2004 | **under-scoped** | KF1 has a meter box, a cable, a wire lamp, a drain, condolence chairs, a death notice (good); nothing else exists: no plates, poles, notice board, tea-house chairs, cylinders | without them the town reads as "somewhere Mediterranean, any decade" |
| A14 | Props with history | **under-scoped** | `sat_*` props are good individually (door, lantern, shop clock, drain); no history tags in sidecars; no prop list per household (the households are being designed tonight) | B19 |
| A15 | Decals, wear, dirt | **weak** | façade wear in KF1 is painted into the code house (rubble patches, rain under the clock); no decal kit; the street texture `sat_street` reads as camouflage patches on the sheet | B16–B17; every new asset re-invents wear |
| A16 | Wetness | **weak** | one wet band and puddles in KF1 (`PASSES.md` pass 05); a per-asset hack, no parameter | November is the rainy month; the forty days will need rain states |
| A17 | Vegetation near play | **weak** | `sat_plane_fore` is a pale stick with sparse leaves; `sat_geranium_tin` carries saturated red flowers (competes with the scarf, B28); framer leaves read as black cut-outs (`PASSES.md` pass 05) | Tripo is not usable for foliage (`tripo__evaluation.md`); code foliage is the only path and it is thin |
| A18 | Interiors — the workshop | **missing** | `ART_DIRECTION.md` KF3 calls the workshop interior "optional"; §14 gives only what it must NOT be | B23; in a one-town game about a timekeeper his workshop is the heart of the set |
| A19 | Interiors — households | **in hand (design) / missing (kit)** | `saatli/research_hub-design.md` proposes 12 shallow cutaways from an interior kit + 6–10 unique props each; no kit exists | B25 |
| A20 | Light plot per scene | **missing** | KF1 has a light table (`LOOK_FRAME_BRIEF.md` §4); no other space or face has one | B9 |
| A21 | Exposure and grade pipeline | **under-scoped** | grade lives in `pipeline/previz/kf1/post.py` (KF1-specific); engine: "fixed exposure per hour", `painterly_post: not built yet` (`pc_runs/2026-11-27/REPORT.md` l.126); no shared LUT | B10: previz and engine will drift; the owner judges the engine |
| A22 | Engine parity of materials | **weak** | REPORT.md l.316–322: imported materials fall back to the Default Material (missing instanced-static-mesh usage flag); Tripo eval: "nothing was checked in Unreal (normal green channel, occlusion with Lumen, texel density)" | the look will break on the first dressed engine scene |
| A23 | Generated vs code-built consistency | **weak** | Tripo ingest once dropped ORM → roughness 0.5 everywhere (`tripo__evaluation.md` l.32; fix status unverified); `previews/assets/sat/_sheet.jpg` shows saturated orange terracotta pots next to grey-white code houses | B15 |
| A24 | Measurement tools | **under-scoped** | `pipeline/previz/kf1/measure.py` is excellent but KF1-only (needs the frame's EXR and hard-coded regions); nothing measures detail density, layer steps, hue spread, dead bands, screen-width secrets | agents cannot see; without meters they will call weak frames finished |
| A25 | Three-layer detail / secrets ledger | **missing** | DIRECTION_V2 §4.6 demands secrets "written down in the chapter document"; no data format, no checker | B24 |
| A26 | Scene review gate | **under-scoped** | `ART_DIRECTION.md` §13 checklists exist (good) but no stages, no required pictures, no sign-off record | B29 |
| A27 | Readability frames (old look) | **fine as test** | `previews/demo1/unreal_dort_saatli_sokak.jpg`: chalk-white houses, coloured pools read | a test rig, correctly labelled; must never be shown as the look |
| A28 | UI screens over the scene | **weak (outside scope, noted)** | `previews/ui/_contact_sheet.jpg`: every screen sits on a generic flat silhouette skyline; the journey chapters (Kapadokya, Kuzey) still titled | if a UI shot is shown to the owner, its backdrop is a placeholder (B30) |
| A29 | Night legibility in KF1 | **fine** | darkest 5 % 0.116 (m), Lale reads as a dark figure in the honey | — |
| A30 | Asset preview discipline | **fine** | every `sat_*` asset has a studio preview and a night variant (`previews/assets/sat/`) | the habit exists; it needs a scene lineup (A23) |
| A31 | Forty days / weather / season | **missing** | research gives Ramadan, the 31 October clock change, Bayram; no visual calendar of weather, light, leaf fall, decorations | the strongest true detail of the setting has no picture |
| A32 | Environment motion inventory | **missing** | `DIRECTION_V2.md` §4.6c lists laundry, awnings, leaves, smoke, water; nothing lists per scene what moves and how it is judged without seeing motion | the owner's "everything moves" rule, applied to the set |

---

## 3. Work packages (ordered)

Order is by what unblocks judgement first, then by impact on the first dressed scene (Saatli,
05:17). Impact and cost are 1–10 (cost 1 ≈ one agent one hour). "Needs" names what must exist first.

### WP1 — `env-judge-tools`: the meters and sheets that let agents see a frame
- **Impact 9 · Cost 3 · Needs:** nothing; starts tonight.
- **Deliverables:** `pipeline/judge/frame_report.py` (+ tests in `pipeline/tests/test_judge.py`)
  that takes any displayed frame (JPEG/PNG, optional EXR position pass and layer masks) and writes
  one `*_report.jpg` sheet and one `*_report.json`:
  1. 160-px thumbnail and its 5-value posterisation side by side;
  2. OKLab L histogram, mean / p5 / p98; row-band and column-band means;
  3. chroma heat map and hue wheel of chromatic pixels; share of the largest 30° hue band;
  4. detail-density map (local band-pass energy) with rest % and detail % (B8);
  5. dead-band detector (B7); layer-step table when masks exist (B6); sky vs wall check (B4);
  6. screen-width strip: the frame cut into game-camera screen widths, numbered, for secret audits.
- `pipeline/judge/blind_sheet.py`: makes anonymised A/B sheets (frames shuffled, no file names)
  and a question form for blind-viewer agents (the protocol of `pipeline/_explore/hour_light/`
  BLIND_ROUND1 generalised): "where does your eye go", "what hour is it", "is this a children's
  game", "what is unfinished".
- Generalise `pipeline/previz/kf1/measure.py` region logic into a reusable module.
- **Done means:** run on `previews/kf1/pass_10_A.jpg` and `pass_10_B.jpg` it reports the faults
  this audit found (A7 dead band, A8 single hue > 85 %, A9 sky brighter than walls) and run on a
  known good test image it reports none; 20+ unit tests on synthetic frames pass.
- **The owner will no longer have to say:** "Bunu görmedin mi? Kare boş / tek renk."

### WP2 — `colour-script`: the colour script of Saatli
- **Impact 10 · Cost 5 · Needs:** a provisional beat list (from `PREMISE_V3.md` §2–§6, the forty-day
  calendar in `saatli/research_the-real-town.md` §0 and KF1–KF10); re-cut when `SAATLI.md` lands.
- **Deliverables:** `docs/design/COLOUR_SCRIPT.md` (Turkish summary first) + `previews/colour_script/`:
  1. a beat list (≈ 30–40 beats: arrival, each face of the day on the main street, each reunion's
     seam, the clock change night, Bayram morning, the putting-out, the first sunrise);
  2. one painted-in-code frame per beat (Blender, block-out geometry of the real spaces is fine;
     the point is light, value and hue, not detail), 480×270, letterbox where the beat is a poster;
  3. the strip `colour_script_strip.jpg` (all beats in order) and a value-only strip;
  4. per beat: key, key colour, mean L target, dominant hue, the hour-light band in play, one line of
     feeling, and what the previous and next beats do (contrast logic);
  5. the arc in one paragraph: where the game is coldest, where it first gets warm, where saturation
     peaks (the seams), how the last sunrise is the only full-chroma sky earned by the story.
- Rules it must keep: only light has colour; no "colour returns to a grey world" as reward
  (`ART_DIRECTION.md` §14, Gris); morning cool-bright, evening warm-dark with practicals, noon high
  and hard, midnight deep with sleepwalkers' lights.
- **Done means:** WP1 strip check passes (no adjacent beats share key hue and mean value); a blind
  viewer names the four faces from the strip in ≥ 4 of 5; every scene document from now on cites a
  beat id.
- **The owner will no longer have to say:** "Oyunun duygusu baştan sona nasıl değişiyor, gösterir misin?"

### WP3 — `matlib`: the material library as code
- **Impact 9 · Cost 6 · Needs:** nothing (WP1 for the check sheet).
- **Deliverables:** `pipeline/cozykit/matlib/` — one parametric Blender node group per library
  material of `ART_DIRECTION.md` §3.2 plus the 2004 additions (WP3b list below), each with
  parameters for age, wear amount, wetness, soot, damp height, and a seed; texture bakes to the
  cinematic profile (base, normal, ORM) at the layer's texel density; a JSON spec per material that
  the engine's master material instances read (same parameter names).
- WP3b additions, each with real reference notes: cement render over rubble; raw and painted
  concrete (poles, steps, kerbs); asphalt patches over cobbles; galvanised steel (gutters,
  cylinder cages); oil paint on iron and timber in period colours (sage, ox-blood faded, Aegean
  blue faded, green shutter paint); enamel (street plates); plastic (chairs, crates, water cans,
  faded by sun); PVC pipe; marble thresholds; tin cans as planters; corrugated sheet.
- `previews/matlib/swatches_<light>.jpg`: every material on a sphere AND a 1 m wall chip under the
  three standard lights (moon, lantern at 0.5 m, noon); chroma and value of the base colour checked
  by script against §4.1 (fails printed red on the sheet).
- **Done means:** the KF1 house, street and props can be rebuilt from matlib with no hand-made
  material; swatch sheets pass; a reviewer can name each material blind from the noon sheet.
- **The owner will no longer have to say:** "Taşlar, sıvalar plastik gibi duruyor."

### WP4 — `ingest-parity`: generated and code assets look like one world
- **Impact 8 · Cost 4 · Needs:** WP3 (for target bands); can start the checks tonight.
- **Deliverables:** an ingest pass in `pipeline/cozykit/` that measures and normalises every
  external GLB: base-colour value and chroma clamped into its library band (report, never silent);
  baked light and occlusion detected (luminance gradient correlated with up-facing normals) and
  rejected; ORM kept (verify the fix of `tripo__evaluation.md` l.32); texel density measured and
  resampled to the layer target; metal split.
- `pipeline/cozykit/tools/lineup.py`: a scene lineup of every asset of a set beside a 1.66 m figure
  and a lime-wash wall chip under the three standard lights → `previews/assets/<set>/_lineup_*.jpg`.
- **Done means:** the `sat` set lineup shows no asset whose value, chroma or roughness reads as
  belonging to another game (WP1 flags outliers > 2σ in L, C or roughness); the terracotta pots
  measured inside the ceiling (C ≤ 0.065) or recorded as a named accent.
- **The owner will no longer have to say:** "Bu saksı başka bir oyundan gelmiş gibi."

### WP5 — `wear-kit`: decals, trims, grime and wetness
- **Impact 8 · Cost 5 · Needs:** WP3 parameters; nothing else.
- **Deliverables:** `pipeline/cozykit/wear/`: a decal atlas (2K, base + normal + ORM + opacity) of
  ≈ 40 decals: soot plume (3 sizes), rust run (5), damp rise (3), hand grime at door and switch
  height, poster remnants and glue ghosts, chalk marks (children's hopscotch, a tally), pencil
  height marks, oil stain, tyre and cart marks, bird droppings, cat prints, a patched crack, a
  painted-over sign ghost, a burnt spot under a stove pipe.
- A placement tool: rules "cause → place" in data (`wear_rules.json`: e.g. soot above every flame
  and pipe within 0.2 m; rust runs below every iron fixing; damp 0–0.4 m on every lime-wash wall
  base; hand grime at every door edge at 0.9–1.2 m), applied by script to a scene, editable by hand.
- Wetness: one global and per-surface parameter (albedo darkening, roughness drop, puddle mask
  from a height map), identical in Blender and as an engine material parameter collection.
- Engine half: the same atlas as DBuffer decals and mesh decals (spec for the PC helper; the
  documentation notes DBuffer decals store base colour, normal and roughness before the base pass).
- **Done means:** KF1 re-dressed with the kit shows wear on every façade with a nameable cause
  (blind viewer asked "why is this dirty here" answers correctly for 8 of 10 marks); a wet and a
  dry KF1-A differ only by the parameter.
- **The owner will no longer have to say:** "Her şey yeni yapılmış gibi, kimse yaşamamış."

### WP6 — `signage-type`: the hand-painted and printed letters of Saatli, 2004
- **Impact 8 · Cost 5 · Needs:** research (part of the package); the household list helps.
- **Deliverables:** `docs/design/SAATLI_SIGNS.md` and `pipeline/signs/`:
  1. research digest: Turkish brush sign-painting (tabelacılık) conventions, the shift from painted
     to printed vinyl and plexi light boxes by the 2000s, municipal plates (street name and door
     number), muhtarlık and mosque notices, death notices (vefat ilanı), election poster remnants of
     the March 2004 local elections (generic, no real party or name), price boards in old lira
     (hundreds of thousands);
  2. a lettering generator that draws signs in code with brush logic (stroke contrast, uneven
     baseline, outline and shadow letters, repaint ghosts) supporting every Turkish glyph
     (ç ğ ı İ ö ş ü, dotted and dotless i correct in capitals); open-licence fonts only for print;
  3. a sign catalogue for the town (every shop, plate and notice: text in Turkish, English gloss in
     the doc, which household, age, state, whether it is legible at game distance);
  4. KF1 bakery sign and the house-row slots replaced.
- Rules: no real brand, logo, party or person; no English; no invented-Turkish errors; signs are
  aged by WP5.
- **Done means:** a Turkish-reading reviewer finds no spelling or glyph error and calls the signs
  "a real town, 2004"; no blank sign in any frame (WP1 cannot test this; the review gate does).
- **The owner will no longer have to say:** "Tabela boş duruyor, bu nasıl bir kasaba?"

### WP7 — `props-2004`: the period prop and street-furniture catalogue
- **Impact 7 · Cost 5 · Needs:** `saatli/research_the-real-town.md`; the household list (when
  `SAATLI.md` lands) for the household-specific third.
- **Deliverables:** `docs/design/SAATLI_PROPS.md`: ≈ 150 items in three tiers — town furniture
  (concrete pole with crossarm and wires, meter box, blue enamel plates, notice board, public
  fountain with inscription, dolmuş stop, tea-house plastic and wooden chairs, gas cylinders in a
  cage, satellite dish on a roof, water tank, bread cart, Ramadan drum, bayram trimmings), trade
  props per shop, household props per household. Each: source (Tripo HD / code / kit), size,
  material ids from WP3, history tag, where it appears, priority (P0 for the 05:17 scene).
- Tripo prompts written to `ART_DIRECTION.md` §11 for every Tripo item; a sidecar field
  `history` added to the cozykit schema (owner, years in use, what wore it, mend).
- **Done means:** the P0 list for the first dressed scene is complete and sent to the PC helper as
  a file; every P0 prop has a preview and passes WP4's lineup.
- **The owner will no longer have to say:** "Burası hangi yıl, hangi ülke? Belli değil."

### WP8 — `kf1-finish`: the corrective pass that the KF1 brief does not ask for
- **Impact 9 · Cost 3 · Needs:** the KF1 artist's current pass; WP1 for the numbers; WP6 for the
  sign (or a single hand-made sign as an exception, recorded).
- **Deliverables:** pass notes and passes 11+ in `previews/kf1/`, fixing:
  1. Frame A's empty street (A7): the cobble field gets the most crafted surface of the frame —
     dished, polished centre path, a gutter, a kerb, a manhole, leaves, cigarette ends, a cat's
     water bowl, the lantern's long reflection; and the camera's look-height re-checked so the
     street is ≤ 30 % of frame;
  2. Frame B's single hue (A8): warm counterpoints placed with intent (two or three far windows
     warmer than the sky and placed as a drawn constellation, the street lamp's pale bulb spill on
     the cobbles, the bakery's oven vent) and the moon in frame or its light on a named edge;
     largest hue band ≤ 85 %;
  3. value structure (A9): sky darker than the moonlit wall, layers stepped ≥ 0.04 L;
  4. the blank sign (A11) and the house-row slots;
  5. a `backdrop_study.jpg` handed to the vista round, not solved here.
- **Done means:** WP1 report of the final A and B shows no fault; a blind "is this a children's
  game / is this finished" round (5 viewers) answers no / yes in ≥ 4 of 5.
- **The owner will no longer have to say:** "Güzel ama boş; alt yarısı kapkara."

### WP9 — `light-plots`: lighting design scene by scene, face by face
- **Impact 8 · Cost 4 · Needs:** WP2 (beats); the space list of `SAATLI.md` (provisional list from
  `research_hub-design.md` until then).
- **Deliverables:** `docs/design/LIGHT_PLOTS.md` — per space × face: key (source, direction,
  colour, level in TECH_SPEC §7 units), fill, every practical (kind, colour, level, radius, shadow,
  flicker, job), atmosphere volume, exposure target, the hour-light band in play and how it must
  stay the loudest; a top-down plot diagram per space; the town's practical inventory (which
  windows are lit at which hour and why — the households' routines decide it).
- Rules: bulbs hum, flames flicker (`ART_DIRECTION.md` §5.3); electric street lamps stay electric
  (DIRECTOR_NOTES §10); midnight's sleepwalkers and noon's shadows get their own light language.
- **Done means:** every space has a plot for all four faces; a 480×270 lighting block-out per plot
  passes WP1 exposure checks; the plots sum to the colour script cells.
- **The owner will no longer have to say:** "Gece her yer aynı mavi, sabah her yer aynı gri."

### WP10 — `grade-parity`: one grade and one exposure, previz and engine
- **Impact 8 · Cost 4 (+ one PC round) · Needs:** WP1; the PC helper for the engine half.
- **Deliverables:** `pipeline/grade/`: the grade of `LOOK_FRAME_BRIEF.md` §6 (white balance,
  contrast, saturation, split toning, bloom threshold, vignette, grain) expressed once as data and
  as a 3D LUT (33³, `.cube`) produced from it; the previz post applies the LUT; a brief
  `docs/handoff/briefs/grade_pc_round.md` for the PC helper: import the LUT as the engine's colour
  grading LUT, set per-hour exposure from the core, render KF1-A at the same camera.
- Choice of tone curve written down with evidence (the engine's default filmic curve vs the
  previz's curve) and one adopted for both.
- Fix the material import usage flags (REPORT.md l.316) in the setup script as part of the round.
- **Done means:** the engine KF1-A and the previz KF1-A differ by ≤ 0.05 mean L and ≤ 0.02 median
  chroma (WP1 diff sheet); no Default Material in the log.
- **The owner will no longer have to say:** "Blender'daki resim güzeldi, oyunda neden böyle değil?"

### WP11 — `workshop`: the timekeeper's workshop, designed and proven in one frame
- **Impact 9 · Cost 6 · Needs:** `GAME_BIBLE.md` / `NOTEBOOK.md` on Sabri Efendi;
  `research_the-real-town.md` §4 (muvakkit, alaturka time); WP3 materials.
- **Deliverables:** `docs/design/WORKSHOP.md`: the room in plan and section (a cutaway 3–5 m deep),
  every wall's contents and why; the bench and his tools (loupe, tweezers, oiler, mainspring
  winder, the alaturka watch he kept), tagged repairs on plain walls (never a shrine, never a gear
  jungle: §14 Hugo / Tanpınar rules), his corner (chair, the radio, the tea things), traces of
  forty years and of the last week (the unfinished repair, the ticket for a watch never collected,
  the neighbours' condolence visits); what each face of the day does to the room; its three
  secrets; Lale's changes over the forty days.
- A look-dev frame `previews/workshop/WS1.jpg` (game camera and one poster camera) built from
  matlib and Tripo props, judged by WP1 and the review gate.
- **Done means:** the frame passes the gate; a blind viewer, asked "who worked here and what
  happened to him", says a clock repairer who died recently in ≥ 3 of 5 without text.
- **The owner will no longer have to say:** "Dedenin atölyesi nerede? Oyunun kalbi orası."

### WP12 — `dressing-ledger`: three layers of detail as data, checked by script
- **Impact 7 · Cost 3 · Needs:** WP1 (screen-width strip); a scene file format field.
- **Deliverables:** a `dressing` section in scene/chapter data (schema in `pipeline/schemas/`):
  per screen-width — large read note, hand-scale life list, secrets (id, position, what it says,
  who placed it in the fiction, from which face of the day it is visible, never explained), the
  traces of the other pass (morning ↔ evening, B26); `pipeline/validate_data.py` rule: every
  screen-width of the play path has ≥ 1 secret and ≥ 1 moving thing; a sheet generator that
  overlays the ledger on the screen-width strip.
- **Done means:** KF1's street is entered as the first ledger; the validator fails a scene with a
  bare screen-width.
- **The owner will no longer have to say:** "Bakana bir şey anlatan detay yok."

### WP13 — `scene-gate`: how a scene is reviewed before it is called finished
- **Impact 8 · Cost 2 · Needs:** WP1; writes on top of `ART_DIRECTION.md` §13.
- **Deliverables:** `docs/quality/SCENE_GATE.md` (Turkish summary first): seven stages (block-out,
  light, dress, secrets, grade, engine parity, blind test), for each the required picture on disk
  (`previews/<scene>/gate_<n>.jpg`), the WP1 numbers, the checklist lines of §13, who signs; a
  record file `previews/<scene>/GATE.md`; the rule that only a scene at stage 7 is shown to the
  owner as the game. Includes the three critics used for art reviews (painter, owner's critic,
  technical artist — as in the vista workflow) and the blind-viewer protocol.
- **Done means:** KF1 is taken through the gate on paper and its record shows which stage it is in.
- **The owner will no longer have to say:** "Bunu bana neden bitmiş diye gösterdin?"

### WP14 — `foliage-near`: vegetation of the play and near layers, season and wind
- **Impact 7 · Cost 6 · Needs:** WP3 (bark, leaf materials); the wind vector of the core (M2 sky).
- **Deliverables:** code-built foliage in `pipeline/cozykit/foliage.py` extended: plane tree (bark
  plates, autumn leaf mix, fallen leaves), fig (bare in November, the smell is not a picture — the
  sticky leaf is), grape vine on a trellis (yellowing), olive, cypress, geranium / basil / mint in
  tins, akşam sefası, weeds in cobble joints and at wall feet, moss on north faces, a bougainvillea
  past its best; each with a wind-response spec (trunk, branch, leaf flutter frequencies) for the
  core's springs; colour rules (B28: flowers faded or pink/white, never scarf red).
- Sheets: per plant a turntable, a game-distance crop, and a 12-frame wind strip.
- **Done means:** `sat_plane_fore` and `sat_geranium_tin` replaced; the KF1 framer reads as a tree
  at 160 px; WP4 lineup passes.
- **The owner will no longer have to say:** "Ağaçlar sopa gibi, hiçbiri kımıldamıyor."

### WP15 — `forty-days`: weather, season and calendar as a visual plan
- **Impact 6 · Cost 3 · Needs:** WP2; `research_the-real-town.md` §0.
- **Deliverables:** `docs/design/FORTY_DAYS_LOOK.md`: per day-group the weather (Aegean
  October–November: clear cold nights, the first rains, wind directions and what they move),
  leaf state, Ramadan's visible traces (drum, lit mosque before dawn, tables set before sunset —
  quiet, never exotic spectacle), the 31 October clock change, Bayram morning; for each, the
  dressing and light changes on the main street; a 12-frame strip (from WP2 frames) of the same
  street across the forty days.
- **Done means:** a Turkish reviewer calls the strip true to an Aegean town in that autumn; each
  change maps to a WP5 wetness value, a WP9 light plot or a WP12 ledger entry.
- **The owner will no longer have to say:** "Ramazan nerede? Yağmur hiç yağmıyor mu?"

### WP16 — `env-motion`: what moves in the set, and how it is judged without seeing motion
- **Impact 6 · Cost 3 · Needs:** WP1; the feel lab's strip conventions.
- **Deliverables:** a per-scene motion inventory (laundry, awnings, shutters, leaves, smoke,
  water, moths, cats, the clock's hands, flames) with frequencies, wind response, what triggers it;
  a strip tool `pipeline/judge/motion_strip.py` (12 frames at fixed intervals + an onion-skin
  overlay + a per-pixel motion-energy map) so an agent can see that something moves, how far and
  whether it pops.
- **Done means:** KF1's six moving things rendered as strips; the motion map shows motion in each
  screen-width and none of it popping (frame-to-frame jump < a set threshold).
- **The owner will no longer have to say:** "Her şey donmuş gibi; rüzgâr yok mu?"

### Order and grouping
| Wave | Packages | Why first |
|---|---|---|
| tonight | WP1, WP2, WP3, WP8, WP13 | the eyes, the arc, the materials, the frame the owner will see, the gate |
| next | WP4, WP5, WP6, WP9, WP10 | consistency, wear, letters, light, engine parity |
| with `SAATLI.md` | WP7, WP11, WP12, WP14, WP15, WP16 | they need the households and spaces |

The households' interior kit (A19) is not a package here: it starts when `SAATLI.md` names the
twelve households, from WP3 + WP5 + WP7 + WP11's method.

---

## 4. What to refuse

- **Generic scanned clutter.** No library of photoscanned "Mediterranean props" dropped in to fill
  space; every prop has a history tag or it does not ship.
- **Detail as noise.** No tiling grunge, no procedural noise on every surface, no "more decals" in
  the rest areas; the 30 % rest is as designed as the 40 % detail.
- **Post as style.** No painterly filter, no chromatic aberration, no lens dirt, no heavy grain,
  no LUT that colours the whole frame in place of the light; the grade is gentle and shared.
- **Resolution as quality.** No 4K textures everywhere, no Nanite-everything for its own sake: the
  layer texel densities of `ART_DIRECTION.md` §3.1 stand; budget goes to the play path.
- **Full dynamic time of day per scene.** The four faces and the forty days are authored states;
  a continuously simulated sky over every scene is not needed and would grade nothing.
- **Orientalism and postcard clichés.** No evil-eye beads on every door, no hookahs, no carpets on
  every wall, no lone fez, no domes in every skyline, no turquoise everywhere (the research's
  cliché list, `research_the-real-town.md` §7, is binding for dressing).
- **Real brands and real people.** No gas-company, soft-drink, party or newspaper logo; no real
  candidate on a poster; no readable real name.
- **Accent paint on interactables, glowing outlines, rim-light on pickups.** Found by light,
  polish, motion and Lokum only.
- **Colour as reward.** No grey world that colours up as the player progresses (Gris); colour
  belongs to the hour and the light.
- **Wet by default.** A night street is not wet unless it rained; puddles are where water stands.
- **Scale creep.** No new spaces, no second town, no "extra interior" before the main street, the
  workshop and the first household pass the gate.
- **Showing a stand-in.** No box, blank sign, default material or test overlay in anything the
  owner sees as the game.

---

## 5. What I could not check

- Motion and sound: nothing in this audit judged moving pictures; the engine rounds' videos were
  not viewed.
- KF1 numbers here are whole-frame and row-band OKLab on the JPEGs; `measure.py`'s region masks
  need the EXR passes, which are not on disk next to pass 10, so the moonlit-wall and pool-wall
  targets were not re-measured.
- Whether the Tripo ingest now keeps ORM (the evaluation's finding) was not re-tested.
- The engine has not rendered any asset of the new look; parity statements are predictions.
- `SAATLI.md` (households, spaces) does not exist yet; the colour script's beat list is provisional.
- Lale's boards and motion test were outside this scope and were only glanced at.

## 6. Sources

- Lou Romano's colour script for *Up* and what a colour script is for:
  [/Film](https://www.slashfilm.com/cool-stuff-lou-romanos-color-script-for-pixars-up),
  [MoMA audio, Pixar: 20 Years of Animation](https://www.moma.org/audio/playlist/192/2575),
  [Blender Studio, "Color scripting"](https://studio.blender.org/blog/color-scripting/).
- Playdead, *INSIDE*: [The Lighting of INSIDE](https://blog.playdead.com/articles/the_lighting_of_inside/lighting_of_inside.html),
  [The Weight of Detail](https://blog.playdead.com/articles/the_weight_of_detail/weight_of_detail.html),
  [GDC 2016, "Low Complexity, High Fidelity"](https://gdcvault.com/play/1023002/contactUs),
  [80.lv summary](https://80.lv/articles/the-rendering-of-inside-low-complexity-high-fidelity).
- Moon Studios, *Ori and the Will of the Wisps*: [GDC, The Art of Ori and the Will of the Wisps](https://www.gdcvault.com/play/1027375/contactUs),
  [TheGamer on hand-painted light maps](https://www.thegamer.com/ori-and-the-will-of-the-wisps-artists-hand-painted-30000-light-maps/),
  [Game Developer Q&A](https://www.gamedeveloper.com/design/q-a-designing-the-gorgeous-metroidvania-i-ori-and-the-will-of-the-wisps-i-).
- Environmental storytelling: Smith & Worch, [GDC 2010 "What Happened Here?"](https://www.gdcvault.com/play/1012647),
  [Nieman Storyboard on Harvey Smith](https://niemanstoryboard.org/2011/01/14/harvey-smith-on-environmental-storytelling-and-embedding-narrative/).
- Naughty Dog environment and materials: [GDC Art Direction Bootcamp, Uncharted 4 environments](https://gdcvault.com/play/1024310/contactUs),
  [Naughty Dog tech-art slides (2016)](https://www.advances.realtimerendering.com/other/2016/naughty_dog/NaughtyDog_TechArt_Final.pdf),
  [80.lv, The Last of Us Part II world](https://80.lv/articles/how-naughty-dog-created-the-immersive-world-of-the-last-of-us-part-ii).
- Nomada Studio, *Gris* (colour script per area; colour as story):
  [PC Gamer](https://www.pcgamer.com/au/lets-explore-the-art-of-these-five-gorgeous-games/),
  [Gamereactor](https://www.gamereactor.eu/what-does-gris-mean-we-talk-to-nomada-studio/).
- Unreal Engine decals: [Decal materials](https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine),
  [Mesh decals](https://dev.epicgames.com/documentation/unreal-engine/using-mesh-decals-in-unreal-engine?lang=en-US).
- Turkish sign painting: [Documenting the signs and sign painters of Bursa](https://bl.ag/documenting-the-signs-and-sign-painters-of-bursa-turkey/),
  [Anadolu University thesis on brush signs](https://acikerisim.anadolu.edu.tr/bitstreams/395206f6-7090-4b47-baf9-afe9badc4623/download),
  [Bilkent thesis on apartment signs](https://repository.bilkent.edu.tr/items/9b2bf114-3c52-4388-ad82-25cdb32968a3/full).
- Modular kits (cited from the repo's own research, not re-read): Joel Burgess, GDC 2013, via
  `docs/design/saatli/research_hub-design.md` §4.4.
- In the repository: `DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md`, `ART_DIRECTION.md`,
  `LOOK_FRAME_BRIEF.md`, `previews/kf1/PASSES.md` and passes 09–10, `previews/assets/sat/_sheet.jpg`,
  `previews/ui/_contact_sheet.jpg`, `previews/demo1/unreal_dort_saatli_sokak.jpg`,
  `docs/handoff/pc_runs/2026-11-27/REPORT.md`, `docs/handoff/reports/tripo__evaluation.md`,
  `docs/design/saatli/research_the-real-town.md`, `research_hub-design.md`.
