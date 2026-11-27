# Kamera ve sinematik — kalite çıtası, denetim, iş paketleri
# Camera and cinematics — the bar, the audit, the work packages

Director of photography's audit, 2026-11-27 (night). Scope: the camera as a storyteller (lens and framing of play,
behaviour in action and in stillness, composition per space), the finished image pipeline with exact engine
settings, the letterbox, cuts and transitions, the reunions and shivers as directed scenes, the opening sixty
seconds, title and chapter cards, the ending and credits, a photo mode, capture for stills and trailers, and how a
shot is reviewed. Lale's design, the vistas and the sky, environment dressing and the audio mix are other
directors' work; I judge them only where they meet the lens.

## Sahip için özet (Türkçe)

- **Kamera bugün iki ayrı kişi gibi.** Belgeler (TECH_SPEC §8, ART_DIRECTION §6) 21 m mesafe, 64 mm sensör,
  f/1.4 diyor; ama çekirdeğin varsayılanları hâlâ 16 m, 36 mm, f/5.6 (`st_chapter.h`), ışık maketi 16 m'de. Bu
  sayılarla arka plan hiç bulanmaz: kare "sinema" değil "düz karton" gibi okunur. İlk iş: tek bir kamera kanunu.
- **Koşarken kamera geride kalıyor.** 0,6 s yumuşatma ile 3,6 m/s koşuda kamera ~2,2 m geride kalır; ACTION'ın
  2 m'lik "önünü göster" payını tamamen yer. Lale kadrajın ortasına, hatta önüne kayar; önünü göremezsin.
- **Görüntü hattı yarım.** Blender ön izlemesi (KF1) ölçülü ve iyi; motor ise otomatik pozlama ile çalışıyor
  (fenere yaklaşınca bütün gece kararır), pencereler düz beyaz daire gibi patlıyor, bloom neredeyse yok, iki hat
  arasında renk eşleşmesi hiç sınanmadı. Hareket bulanıklığı için üç belge üç farklı şey söylüyor.
- **Hiç yazılmamış olanlar:** kavuşma sahnelerinin çekim dili (oyunun kalbi!), ilk 60 saniye (logo → kontrol),
  parlaklık ayar ekranı, bölüm kartlarının tek kasaba hâli, final ve jenerik, fotoğraf modu, fragman/still
  çekim hattı, ve bir çekimin nasıl onaylanacağı.
- **Elde olan ve iyi olanlar:** KF1'in ölçüm aracı ve geçiş günlüğü, Frame B'nin 2.39:1 oranı, ACTION'ın
  "sarsıntı değil tekme" kuralı ve sessizlik hacimleri, çekirdekte bölge/çekim altyapısı, gözsüz çalışan
  ajanlar için Lale'nin hareket şeritleri.
- Aşağıda 15 iş paketi var; ilk dördü bu gece başlayabilir ve hiçbiri sizin bir şey söylemenizi beklemez.

---

## 1. The bar (testable statements)

"Game size" = the default camera at 1080p: 117 px per metre at the play plane, visible 16.3 × 9.2 m, Lale ≈ 194 px,
her head ≈ 26 px. Every statement names how it is checked: a strip, a sheet, a meter (§3, P3) or a blind viewer.

### 1.1 The lens and framing language of play
- C1. **One camera canon, everywhere.** Distance 21 m, camera 2.6 m above the follow point, look height 1.9 m,
  vFOV 24.7°, filmback 64 mm wide, f/1.4, focus on the play plane. The same numbers are the defaults in the core
  (`CameraParams`, `CameraView`, `ShotSpec`), the previz, every probe file and every brief. Checked by a test that
  diffs them.
- C2. **Three distances, each with a reason**, and no others without a written one: *wide* 24–28 m (squares,
  arrivals, the survey frame, vistas), *play* 21 m (streets, puzzles, the evening's running), *close* 14–16 m
  (action spaces of ACTION A9.3, interiors, a reunion's two-shot at 10–12 m in an authored shot only).
  Moves between them are eased (≥ 1.2 s), never popped.
- C3. **The heroine's place in the frame.** Walking: her centre at 40–45 % of the width from the trailing edge;
  running at steady speed: 33–40 %; she never crosses the centre line toward the leading edge for more than
  0.3 s except when she reverses. Measured on a frame-position plot (P3) of a 30 s replay.
- C4. **The ground band.** On flat streets the walking line sits at 22–26 % of the frame height from the
  bottom (TECH_SPEC's 28–32 % leaves an empty dark third at night: KF1 pass 10 A). Lower only where the space has
  drops the player must see (C9).
- C5. **Two flames and a face.** When the mechanic is in play (a kept flame and the sky, two pools touching), both
  sources and Lale are in frame together, with ≥ 6 % of the width between each source and the frame edge; the
  survey frame (ACTION A13.2) guarantees it for the astrolabe. Checked on the readability frames of every puzzle.
- C6. **Verticals stay vertical.** Camera pitch within ±3° in play; poster shots that look up (Frame B) keep
  architecture verticals within 0.5° of plumb in the final frame (lens shift / off-axis projection, or a wider
  render cropped, never a tilted camera).
- C7. **Depth reads without being a miniature** (ART §6.2 table holds): play layer ≤ 0.5 px blur, near ≤ 2 px,
  far 5–7 px, framers 9–29 px, no vertical blur gradient on the ground, stars and far points never bokeh discs.
  Measured with the thin-lens calculator and on the rendered frame.

### 1.2 The camera in action
- C8. **Lead and lag are separate.** The look-ahead target eases over 0.6–0.9 s when the direction changes and
  ignores direction flicks shorter than 0.25 s; the follow itself is tight (horizontal smoothing ≤ 0.25 s at
  running speed). At 3.6 and 4.5 m/s she still has ≥ 9.5 m of street visible ahead (≥ 2.1 s of running).
- C9. **Vertical: platform snap.** The camera does not follow a jump arc (ACTION 6.3); it re-frames on landing
  over 0.35–0.5 s. Falls longer than 1.5 m start a look-down after 0.15 s so that the landing is in frame
  ≥ 0.25 s before contact. A breath of ≥ 3 links holds her apex (ACTION). Roof and tower routes use vertical
  zones with their own ground band. Checked on jump and fall strips.
- C10. **Threat and target framing.** A karaltı within 6 m and every strike or plant target that the glint marks
  (ACTION A9.3) is inside the frame with ≥ 1 m margin; cue attractors bias the frame by ≤ 1.5 m toward them and
  never fight player input.
- C11. **Kicks, not shake** (ACTION 6.3 signed, overrides ART §6.4's "no shake"): plant 2.5 cm, sweep 1 cm,
  vault 2 cm, hard landing 3 cm, caps 4 cm and 0.3°; trauma only on bells and the chapter peak; every kick and
  the breath dolly switchable off and recorded in the replay header.
- C12. **The void cut** (ACTION A14.2) is a cut, not a pan: ≤ 0.5 s, the camera's `cut` flag set, temporal
  history and motion blur reset, no smear frame. Checked on a capture of three void cuts.
- C13. **Nothing in action is lost to the frame**: in a 10-minute lab replay no strike, plant, landing or karaltı
  contact happens outside the visible area or under a foreground framer (meter, P3).

### 1.3 Stillness and composition per space
- C14. **When she stops, the camera settles** within 1.0 s and then does not move by more than 1 px per second
  (no idle drift, no breathing handheld noise in play).
- C15. **Every camera zone is a composed frame** with a card: its distance, ground band, the one focal area,
  the far thing that moves the heart (DIRECTION §4.6d), its framers, its rest area (≥ 30 %), at least the three
  hours it is played at; and a 160-px-wide thumbnail that reads as a five-value painting. Zones without a card
  are not finished.
- C16. **Per-space rules**: street (one long rest band of wall or sky; verticals on the third opposite her
  travel); square (wide, horizon at 55–62 %, the tower never dead centre); interior (14.5 m, cut-away plane
  never shows a bare section edge, one practical key); stairs and tower (vertical follow, the frame leads up);
  roofline (sky ≥ 45 % of the frame, the town below as the painting).
- C17. **Interactables are found through the lens** within one second at game size by a blind viewer, at every
  hour the space is played (ART §7.3), including under the 2.39 bars when they are in.

### 1.4 The image pipeline (the finished image)
- C18. **One look in two renderers.** A grade-parity chart (grey ramp, palette swatches, emissive ramp 1–60 nits,
  a flame, a window) rendered in the previz and in the engine with the same mood key differs by ≤ 0.03 OKLab L
  and ≤ 0.02 C per patch after both pipelines. Until it passes, no previz frame is called "the look".
- C19. **Exposure does not breathe in play.** Brightness is driven by the hour's mood key (manual exposure); when
  Lale walks into a lantern pool the moonlit wall in the same frame changes by ≤ 0.02 L. Authored adaptation only
  at portals (0.8 s).
- C20. **Highlights roll off.** Flame cores may clip; window glass, lantern glass and the wall in a pool never
  clip a channel (≤ 0.2 % of pool pixels at 255); bloom halos stay within 0.4 × the flame's reach (ART §5.5) and
  never draw spikes, streaks or rings.
- C21. **Grain, vignette, blur are film, not filters**: grain σ on a flat night sky 0.004–0.010 L, temporally
  varying, weighted to shadows; vignette ≤ 0.2 in play; motion blur visible on the pole's sweep and a fast run,
  invisible on a slow pan; no chromatic aberration, lens flare or dirt mask anywhere.
- C22. **Temporal artefacts**: no ghost trail behind the pole's flame, the motes or Lokum's lantern longer than
  2 frames at 60 fps; no shimmer on cobbles or tile edges in a slow pan (TSR), checked on a 120-frame capture.
- C23. **Darkness is calibrated.** A first-run brightness screen (and in options) sets the display so the night
  targets of ART §5.4 are seen as designed; the game never ships a night frame that depends on a bright room.

### 1.5 Letterbox, cuts and transitions
- C24. **2.39:1 has meaning**: set pieces, arrivals, shivers, reunions and poster frames only; bars pure black,
  12.8 % each, eased in over 1.5 s and out over 1.0 s; the framing compensates (no head or flame within 4 % of a
  bar); grain, vignette and UI never draw on the bars; subtitles of the notebook sit in the lower bar.
- C25. **A grammar of transitions, written once and used everywhere**: continuous camera inside a space; hard cut
  on a door's motion with the next space's sound leading by 0.3 s (J-cut); dip to the scene's darkest colour
  (not black) for stairs and portals (≤ 0.4 s); fade to black only for an ellipsis of time (day ↔ night);
  never a cross-dissolve, wipe, iris or zoom-blur. Every transition sets the `cut` flag.
- C26. **Control is never taken without cause**: a camera that takes control (shot, insert) holds ≤ 4 s in play
  unless the scene is a directed scene; input during an insert ends it; no camera move ever moves Lale.

### 1.6 Directed scenes (the reunions and shivers)
- C27. **The player causes the moment in camera.** The causal input happens in the play frame; the camera
  answers only after it (≥ 0.5 s later), never cuts away from it.
- C28. **A reunion has a written shot list** (beats, framing, lens, duration, focus, letterbox, sound cue,
  return to control) and an animatic strip before it is built; two halves and the seam are framed on one line;
  faces lit from the practical side; one insert at most (a hand, an object).
- C29. **Sound leads the cut** (DIRECTION §2b.3): the scene goes quiet first; no cut lands on a music downbeat
  in a shiver; the one new sound arrives on a held frame.
- C30. **The return to play is a blend, not a cut**, from the scene's last frame to the follow camera over
  1.2–2.0 s, letterbox out with it; the player can move during the last 0.5 s.

### 1.7 The opening, title, chapter cards, ending, credits
- C31. **Sixty seconds from launch to control** on a warm start (≤ 90 s first run with language and brightness),
  with no engine splash, no unskippable logo longer than 3 s, no menu before the first image on a new game.
- C32. **The opening is one composed sequence**: black, the first line in her voice, the first image (wide, a
  vista), the first controllable frame within 25 s of the line; nothing on screen is a placeholder.
- C33. **The title card is a shot**, not a menu: type over a composed image, letterboxed, the theme entering;
  chapter cards are part of the image (no slide-ins), Turkish first, readable at 1 m on a 24" screen.
- C34. **The ending and credits are cinema**: the last line, then the credits over the town held at its new
  dawn; roll speed 50–70 px/s at 1080p, one serif, Turkish first; a final image after the roll; no
  "thank you for playing" splash.

### 1.8 Photo mode, capture, review
- C35. **Photo mode exists** (the art is meant to be stopped for): freezes the world but not flames (the flame
  never freezes, ACTION A8.2), free camera within authored bounds, focal length, focus, aperture, exposure ±2 EV,
  four frame ratios, hide Lale / Lokum / UI, a 2× supersampled PNG; opened from pause and one button.
- C36. **Stills and trailers come from the game**, deterministic replay at fixed time step, 4K or 2× supersampled,
  lossless; any frame can be recaptured identically.
- C37. **No shot is approved without its card**: the frame, the meters, the strip, a blind viewer's answer, and the
  DP's pass / fail per statement above.

---

## 2. Audit (what exists tonight)

State: **fine** · **weak** · **missing** · **in progress, under-scoped** · **in hand** (being built now; not a gap).

| # | Item | State | Evidence |
|---|---|---|---|
| 1 | Default lens numbers in the documents | fine | TECH_SPEC §8, ART §6.1/6.2: 21 m, 24.7°, 64 mm, f/1.4; thin-lens table checks out (far 6.9 px, near 1.9 px at 1920) |
| 2 | Same numbers in the core | **weak** | `Core/st_chapter.h` `CameraParams`: distance 16, look_height 1.6, lookahead 1.2, aperture 5.6, sensor 36; `ShotSpec` aperture 2.8; `st_frame.h` `CameraView` 16 / 5.6 / 36. With 36 mm at f/5.6 the far layer blurs ≈ 1.3 px: no depth at all |
| 3 | Same numbers in the maquette and briefs | **weak** | `probe_demo.json` distance 16; `briefs/lale_motion_rnd.md` "side-on from 16 m, long lens" |
| 4 | Follow behaviour (lead, lag) | **weak** | `st_camera.h`: one critically damped follow, smooth 0.6 s; at 3.6 m/s the lag (≈ v·T = 2.2 m) cancels ACTION's 2.0 m run look-ahead; at 4.5 m/s she sits 0.7 m ahead of centre |
| 5 | Vertical camera, falls, roof routes | missing | ACTION 6.3 has "re-centre on landing" only; no fall look-down, no vertical zone rules; Saatli hub research lists a roof line space |
| 6 | Kicks, trauma, breath dolly, survey frame | fine (designed) / in hand (built by feel lab) | ACTION A7.9, A13.2, §6.3; `briefs/feel_lab.md` |
| 7 | Conflict: shake | **weak** | ART §6.4 "no shake, no zoom punches" vs ACTION §6.3 kicks and trauma (signed later); ART not amended |
| 8 | Threat / target framing in action | missing | nothing on keeping karaltılar or glinting targets in frame |
| 9 | Composition per space (cards) | **weak** | ART §7 general rules; P_saatli "Camera" gives distances only; no zone cards, no thumbnails |
| 10 | Ground band | **weak** | KF1 pass_10_A: walking line at ≈ 31 % from bottom, the lower third an empty dark cobble band with one puddle |
| 11 | Poster frame B | in hand, notes | pass_10_B / 11_B: 2.39 bars exact (138 / 1080); tower dead centre and symmetric; camera at y 1.2 looking up ≈ 8° (keystone risk); Lale ≈ 95 px, under-read |
| 12 | Frame A (game camera) | in hand, notes | pass_10_A: one honey pool, Lale readable as silhouette against it; bakery window still competes; floor band (row 10) |
| 13 | KF1 measuring tool | fine | `pipeline/previz/kf1/measure.py` (OKLab on displayed JPEG, region masks, thin-lens DOF) and `previews/kf1/PASSES.md` — the model for all reviews |
| 14 | Previz post stack | fine for previz | `pipeline/previz/kf1/post.py`: exposure → bloom (practicals) → WB → ACES-like curve → grade → vignette → grain → letterbox; grade in `scene.json` (exposure 0.3, contrast 1.08, sat 0.92, bloom 0.35/1.0, vignette 0.25, grain 0.05) |
| 15 | Engine post stack | **weak** | `Shell/SunturnSkyRig.cpp`: histogram auto exposure (speed 2/2) with EV clamps; physical bloom threshold −1; vignette and grain from mood curves; tonemapper curve left at engine defaults; no local exposure |
| 16 | Grade parity previz ↔ engine | missing | no chart, no test; KF1's engine round (`kf1_pc_round.md`) only copies grade numbers |
| 17 | Exposure stability | **weak** | auto exposure adapts at speed 2.0 when a lantern fills the frame; REPORT round 8 needed manual tuning (`exposure_ev_night` 0.8) |
| 18 | Highlights and bloom in engine | **weak** | `pc_runs/.../demo1/r8_t0n_ev08_cd4.jpg`: windows clip to flat white discs; REPORT: the emissive "shows almost no bloom" |
| 19 | Motion blur | **weak** (three answers) | ART §6.4 "subtle, shutter ≈ 90°"; shell sets `MotionBlurAmount = 0`; KF1 grade silent |
| 20 | TSR / temporal artefacts | missing | never captured in motion; motes and pole flame have no velocity / responsive-AA rule |
| 21 | Camera `cut` flag | **weak** | `CameraView::cut` exists in the core; nothing in `Shell/` reads it (no history reset) |
| 22 | Brightness calibration | missing | nothing in UI (`previews/ui/_contact_sheet.jpg`), nothing in docs, for a game mostly at night |
| 23 | Letterbox | in progress, under-scoped | `st_ui` `draw_letterbox`, ART §6.4 timing; no framing compensation rule, no subtitle placement, no "what is a set piece" list for one town |
| 24 | Transitions grammar | missing | `st_world` has a fade; Saatli hub research notes "these games turn corners by cutting"; no rules |
| 25 | Directed-scene tooling | **weak** | core: zones, single shots with blend, entity follow, letterbox, focus; no shot sequence, no push / crane path, no rack focus over time, no FOV animation |
| 26 | Reunions as directed scenes | missing | PREMISE_V3 §4 gives the logic; ACTION A7.11 hush volumes give the sound floor; no staging, blocking, shot list, animatic |
| 27 | Shivers staging | weak (journey frame) | `chapters/F_saatli.md` "the camera holds"; `P_saatli.md` holds still on x 104–112; frame superseded by the one-town re-plot (not done) |
| 28 | Opening 60 s | **weak** | `P_saatli.md` "Opening image" (bus, black, the line) is good bones in the journey frame; no timing from launch, no logo policy, no first-run order |
| 29 | Title card | weak | `P_saatli.md` pull-back through the frosted face; contact sheet `title_saatli_tr` is type over a generic skyline placeholder |
| 30 | Chapter cards | **weak** | contact sheet `title_kapadokya_tr`, `title_kuzey_fading_tr`: journey chapters over a storybook skyline; nothing for one town |
| 31 | Ending and credits | missing | F_saatli "sitting on the ring bench starts the credits"; no design of the roll, the last image, legal attributions |
| 32 | Photo mode | missing | no mention in any document |
| 33 | Capture for stills / trailers | weak | `-SunturnShot` unattended captures at 1920×1080 (good for review); no high-res, no deterministic sequence capture, no store spec |
| 34 | Aspect ratios, ultrawide, safe areas | missing | play is 16:9 only; nothing for 21:9, 16:10, title-safe |
| 35 | Camera accessibility options | weak | ACTION §6.6 toggles kicks and dolly; no motion blur, letterbox or brightness options |
| 36 | Tools to judge camera without seeing motion | **weak** | motion strips exist for Lale (`previews/character/motion/*`, a good pattern); nothing plots the camera, the frame position, exposure over time or temporal ghosts |
| 37 | Review protocol for shots | weak | KF1's PASSES log is per-pass, not per-statement; no shot card, no sign-off role |
| 38 | Audio for scenes | not mine, flagged | `docs/AUDIO.md` has "light caught / arrival / postcard" stingers: celebratory cues that contradict "nothing explains"; music not re-judged |

---

## 3. Work packages (ordered)

Costs: 1 = one agent one hour. Impact: what the finished game gains (1–10).

### P1 · `cam-canon` — one camera, one set of numbers (impact 8, cost 2) — needs nothing
**Deliverables:** (1) `docs/design/CAMERA.md` §1 "Canon": the defaults of C1, the three distances of C2, ground
band C4, follow constants (P4 fills them), DOF, letterbox, with the thin-lens table recomputed at 1080p and
1440p. (2) Patch requests (not edits) for the owners of `Core/st_chapter.h` (`CameraParams`: 21, 2.6, 1.9,
24.7, lookahead per ACTION, aperture 1.4, sensor 64), `ShotSpec` (aperture 2.8 → per-shot, default 2.0),
`st_frame.h` `CameraView`, `probe_demo.json`, `briefs/lale_motion_rnd.md`. (3) Amendment text for ART §6.4
(kicks per ACTION 6.3; motion blur decision of P2) and ART §6.2's misworded line ("far horizon never softer than
≈ 8 px" → "between 5 and 8 px"). (4) `native/tests/test_camera_canon.cpp` and a Python check that diff every
default against `CAMERA.md`'s table.
**Done means:** the diff test passes in `make -C native test` and `pipeline/tests`; a previz render at the
default camera measures far blur 5–7 px and near ≤ 2 px with `measure.py`.
**Owner will no longer say:** "Why does the game look flat and the picture you showed me look like cinema?"

### P2 · `image-stack` — the finished image pipeline in the engine (impact 9, cost 5) — needs P1
**Deliverables:** `docs/design/CAMERA.md` §2 "Image": the table below, adopted; the shell change in
`SunturnSkyRig.cpp` / `SunturnCameraRig.cpp` behind `requires` checks; the facts for every field added to
`docs/ue_api_facts.json` (fields marked VERIFIED already: `FilmSlope`, `ToneCurveAmount`, `FilmGrainIntensity`,
`MotionBlurAmount`, `BloomMethod`; the `LocalExposure*` and grain sub-fields are 5.1+ and must be verified on
the PC); a brief for the PC helper with captures.

| Setting | Play | Set piece / poster | Photo mode |
|---|---|---|---|
| Tonemapper | engine filmic curve, project-wide: slope 0.88, toe 0.55, shoulder 0.26, black clip 0, white clip 0.04, ToneCurveAmount 1 — never changed per shot | same | same |
| Exposure | **manual**, EV from the hour's mood key; histogram auto off in play; authored 0.8 s ramps at portals only | authored per shot | ±2 EV |
| Local exposure | start: highlight contrast 0.8, shadow contrast 1.0, detail 1.0, blurred-luminance blend 0.6 (tune on the parity chart) | same | same |
| Bloom | Standard; intensity 0.35 night / 0.2 day; threshold 1.0 (practicals only); size scale 4; warm-neutral tints | same | convolution bloom allowed (soft disc kernel, no spikes) |
| Depth of field | CineCamera, filmback 64 × 36 mm, f/1.4, focus play plane; stars on a no-DOF layer | f/2–f/4 for 10–14 m two-shots, rack focus 0.6–1.2 s | user aperture f/1.4–f/16 |
| Motion blur | amount 0.3, max 2 % of width, target 30 fps (frame-rate independent); off by option | 0.4 | off by default |
| Grain | intensity 0.05, shadow-weighted (shadows 1.0, mids 0.5, highlights 0.1), texel 1 at 1080p, animated | 0.06 | 0–0.10 |
| Vignette | 0.2 (ACTION's keyboard "vignette breath" ≤ +0.05) | 0.3 | 0–0.5 |
| Off everywhere | chromatic aberration, lens flare, dirt mask, light-shaft bloom on sun and moon, sharpen beyond TSR's own | | |
| AA | TSR at 100 % on the owner's display; translucent motes and flames write velocity / responsive AA | | 2× supersampled |
| Grade | WB, saturation, contrast, shadow / highlight tint from the mood key (KF1 night start: 0.92 / 1.08 / `#1C2333` 15 %); **never** inside a pool (ART §9.4); no LUT until P3's parity passes | | |
| Letterbox | UI bars `#000000`, 12.8 % each, 1.5 s in / 1.0 s out (sine) | | 16:9, 2.39, 4:5, 1:1 |

**Done means:** KF1 A and B from the engine pass `measure.py` targets; C19 (walk into the pool, wall ΔL ≤ 0.02),
C20 (pool pixels clipped ≤ 0.2 %), C21 (grain σ in range) and C22 (no ghost > 2 frames) pass on captures.
**Owner will no longer say:** "In Blender it was beautiful, in the game it is washed out / it gets dark when I
walk to the lamp."

### P3 · `dp-judge-kit` — tools that let agents judge the camera without seeing motion (impact 8, cost 4) — needs nothing
**Deliverables** in `pipeline/review/` (Python, venv), each with a test and a sample output in `previews/review/`:
1. **Grade-parity chart**: a scene file (grey ramp, palette swatches of ART §3.2, emissive ramp 1–60 nits, a
   flame, a window, a moonlit wall) rendered by the previz and captured by the engine; a comparer that prints
   per-patch ΔL / ΔC and a side-by-side sheet. (C18)
2. **Frame-position plot**: from a replay's per-frame camera and Lale positions (core `FrameView`), a PNG of her
   screen x / y over time with the C3 / C4 bands drawn, plus lead / lag numbers. (C3, C8, C9)
3. **Camera strip**: every Nth frame of a capture as a contact sheet with a thin overlay (thirds, ground band,
   2.39 safe lines, Lale's box), and a silhouette version. (C5, C10, C17)
4. **Exposure-over-time meter**: mean L, darkest 5 %, moonlit-wall L and clipped-pixel % per frame of a capture,
   plotted; flags any step > 0.02 L not caused by an authored change. (C19, C20)
5. **Temporal-ghost meter**: on a 120-frame capture, the trail length of the brightest moving emitter and the
   shimmer energy on static edges. (C22)
6. **Blind-viewer protocol**: a script that builds a 1-second and a 5-second viewing set from captures, with the
   questions ("where is she", "where will she go", "what can be struck", "what hour is the light") and a scorer.
**Done means:** each tool runs on the KF1 pictures and the maquette captures in `pc_runs/2026-11-27/demo1/` and
produces its sheet; the sheets are looked at and a one-page note says what they show.
**Owner will no longer say:** "Did anyone actually look at it moving?"

### P4 · `follow-camera-v2` — the play camera, number by number (impact 9, cost 5) — needs P1; ACTION signed; M3's seam
**Deliverables:** `Core/st_camera.{h,cpp}` extended (portable rules, snake_case, no exceptions): separate lead
(look-ahead target with 0.6–0.9 s ease and a 0.25 s flick filter) and follow (≤ 0.25 s horizontal at run);
dead zone 0.6 m wide around the lead point; platform snap (re-frame over 0.35–0.5 s on landing, no arc follow;
apex hold in a breath of ≥ 3 links); fall look-down (falls > 1.5 m, after 0.15 s); cue attractors (≤ 1.5 m bias,
priority, never against input); threat framing (karaltı within 6 m stays ≥ 1 m inside); kicks and trauma from
`st_feedback` added, not mixed into the follow; breath dolly; survey frame; vertical zones; `cut` on void cut and
transitions. Every number in `Content/Sunturn/Data/camera.json` (F5 reload in the lab), every number with a
native test (`native/tests/test_camera.cpp`), deterministic under replay.
**Done means:** the frame-position plot (P3.2) of the lab's 10-minute replay meets C3, C8, C9, C10, C13; the
feel lab's phase A gate adds the line "the owner never asks to see ahead".
**Owner will no longer say:** "When I run I can't see where I'm going." / "The camera jumps when I jump."

### P5 · `space-cards` — composition rules and a card per camera zone (impact 8, cost 3) — needs P1; the Saatli design (in hand) for zone list
**Deliverables:** `docs/design/CAMERA.md` §3 "Spaces": the per-space rules of C16 with numbers (distance,
ground band, horizon, rest area, framer zones, focal area, which hours); a card template
(`docs/design/camera_cards/<space>.md`) and cards for the first slice spaces (the workshop lane at 05:17, the
square, the tower stair, the roofline, one interior). Each card holds a previz thumbnail at 160 px and 960 px
for two hours, the far thing that moves the heart, and the seam / pool framing for its puzzle.
**Done means:** every card's thumbnail reads as five values (blind viewer names the focal area in 1 s, ≥ 4/5);
the C16 checks pass on the previz frames; the vista director and the environment director have signed the
cards where they meet.
**Owner will no longer say:** "This part of town looks like a corridor."

### P6 · `directed-scenes-core` — shot sequences, pushes, rack focus, cuts (impact 8, cost 5) — needs P1
**Deliverables:** in the core, a `ShotSequence` (data: shots with start time, duration, cut or blend, a camera
path of ≤ 4 keys with monotone cubic interpolation and speed cap 0.3 m/s, FOV keys, focus keys for rack focus,
letterbox keys, "hold until input / until event" steps, an end blend back to follow over 1.2–2.0 s); a chapter
task to start one; the `cut` flag on every cut; native tests for every interpolation and the determinism under
replay. In the shell, read `CameraView.cut` and reset temporal history (TSR, motion blur) on that frame (facts
entry, `requires` check). Blender previz renders sequences from the same data as an animatic strip.
**Done means:** a test sequence (the P title pull-back) plays identically in `st_sim`, in the previz animatic
and on the PC capture; the temporal-ghost meter shows no smear on its cuts.
**Owner will no longer say:** "The story scenes look like the camera is just following her."

### P7 · `reunion-grammar` — the reunions as directed scenes (impact 10, cost 4) — needs P6's data shape (can start on paper tonight); households from the Saatli design
**Deliverables:** `docs/design/REUNIONS_STAGING.md`: the grammar every reunion uses — (a) the causal frame
(play camera, both pools and the threshold in frame, C5); (b) the hush (ACTION A7.11) and 0.5 s of nothing;
(c) the camera answers: a slow push (≤ 0.3 m/s) to a 10–12 m two-shot staged on the seam line, letterbox easing
in; (d) the held frame where the one new sound arrives; (e) at most one insert (a hand, the thing kept);
(f) the cost on Lale (her reaction in profile, lit from the practical); (g) the blend back and the lamp on the
tower's face seen in the vista. Blocking diagrams (top view, metres), lens / focus / duration per beat, the sound
cue sheet with the audio director, the rule on faces (true side, LALE.md §facing). Then one reunion fully shot
listed and an animatic strip (12–20 frames, previz, final look where it exists).
**Done means:** the animatic is shown to three blind viewers with no explanation: ≥ 2 of 3 say what was rejoined
and that the player caused it; the meters show the causal input in the play frame (C27); the sheet passes C28–C30.
**Owner will no longer say:** "The most important moment of the game just happened and it felt like nothing."

### P8 · `first-sixty-seconds` — from launch to control (impact 9, cost 3) — needs P2's brightness screen; story in hand
**Deliverables:** `docs/design/OPENING.md`: a second-by-second timing sheet from process start to first control,
first run and warm start (C31, C32); logo policy (no engine splash; one studio mark ≤ 3 s, skippable; the
engine's licence notice goes in the credits — the EULA's exact attribution clause must be read and quoted); the
order of the first run (language → brightness → black → the line); the first image as a composed shot card;
the sound under each second; an animatic strip; the shell and UI changes it needs, as patch requests.
**Done means:** the animatic and the timing sheet total ≤ 60 s warm and ≤ 90 s first run; every frame in it passes
the "no placeholder" check; a blind viewer shown the first 30 s says "a film / a grown-up story", not "a game for
children".
**Owner will no longer say:** "The first thing I saw was a menu and a logo."

### P9 · `brightness-and-display` — calibration, aspect ratios, safe areas, camera options (impact 7, cost 2) — needs P2
**Deliverables:** a brightness screen in the instrument UI style (a lantern symbol at the near-black step that
must be "barely visible", a moonlit wall at the moonlit target), its gamma mapping in the post stack, in the
first run and in options; aspect rules: 16:9 reference, Hor+ up to 21:9 inside each zone's x clamp, pillarbox
beyond, 16:10 shows more height; title-safe 90 %; camera options (motion blur, kicks, breath dolly, letterbox
on / off for set pieces, brightness) in Turkish first; captures at 21:9 and 16:10 of KF1.
**Done means:** at 21:9 nothing outside the authored world shows; at every ratio the C24 safe rule holds; the
options round-trip through save.
**Owner will no longer say:** "On my monitor I can't see anything at night." / "On the wide screen the edge of
the world shows."

### P10 · `cards-ending-credits` — title, chapter cards, ending, credits (impact 7, cost 3) — needs the one-town structure; P6
**Deliverables:** `docs/design/TITLES.md`: the title card as a shot (P's pull-back through the frosted face,
letterboxed, the theme entering); the one-town chapter card system (by day and household, not country: the
contact sheet's KAPADOKYA / KUZEY cards retire); type sizes, tracking, the serif, Turkish first; the ending as a
shot list (the last line, the held dawn, the roll at 50–70 px/s, the image after the roll, no "thank you"
screen); the credits' content list including every licence notice; renders of three cards and the credit roll
start as previz stills over final-look frames.
**Done means:** the stills pass the blind "children's game?" test (no); text readable at 1 m on a 24" display; the
roll speed meter (P3.4 on a capture) is in range.
**Owner will no longer say:** "The chapter titles look like a slideshow."

### P11 · `transition-grammar` — cuts, dips and fades (impact 7, cost 2) — needs P6
**Deliverables:** `docs/design/CAMERA.md` §4: the transitions of C25 with durations, colours (the dip colour is
the scene's darkest 5 % mean, never pure black except the fade of an ellipsis), sound overlaps (J-cut 0.3 s,
L-cut on leaving), the day ↔ night ellipsis (fade 1.2 s, hold 0.4 s on black with one sound of the hour, fade in
1.5 s), the void cut, pause in / out (the world holds, the flame keeps moving); the data for each in the chapter
format; a capture strip of each.
**Done means:** every transition in the slice is one of the listed kinds (a lint over chapter data), each sets
`cut`, and the strips show no frame of smear or half-loaded world.
**Owner will no longer say:** "Going through a door feels cheap."

### P12 · `photo-mode` (impact 6, cost 4) — needs P2, P6
**Deliverables:** a spec and the implementation in the core (state, bounds, inputs) and the shell (capture):
world held except flames, motes and cloth settling; free camera inside the zone's authored volume (no looking
behind the set); focal length 24–135 mm equivalent, focus by pick, aperture, exposure ±2 EV, grain and vignette
sliders, four frame ratios, hide Lale / Lokum / UI, 2× supersampled PNG to the user's pictures folder with a
Turkish-safe path; open from pause and one button; never a sticker, a frame border or a filter preset that
recolours the hour.
**Done means:** ten photo-mode captures from the slice look composed and finished at full size (DP review);
nothing outside the set can be framed; the files open on Windows with non-ASCII user names.
**Owner will no longer say:** "I wanted to take a picture of this."

### P13 · `capture-pipeline` — stills and trailer material (impact 6, cost 3) — needs the replay (in hand), P2
**Deliverables:** a capture mode in the shell: replay at fixed time step, every frame rendered at 200 % screen
percentage and downsampled, PNG sequence and a high-res still (`HighResShot`-style) on a frame number; a
capture spec (store stills 3840×2160 and 1920×1080, trailer 60 fps lossless, colour space sRGB); a script that
encodes review movies here; a guide for the PC helper.
**Done means:** two captures of the same replay are bit-identical in frames 0–300 (or differ only by documented
temporal noise); one 4K still of KF1 B and a 10 s run strip exist from the engine.
**Owner will no longer say:** "The screenshots for the store are blurry."

### P14 · `shot-review` — how a shot is approved (impact 7, cost 1) — needs P3 (works without it on stills)
**Deliverables:** `docs/quality/SHOT_REVIEW.md`: the shot card (id, statement list of §1 that apply, frames,
strips, meter outputs, blind answers, pass / fail per statement, the DP's line); the dailies rhythm (every pass
logs against the card, as KF1's PASSES.md does, but per statement); who may sign; what is never shown to the owner
(a frame failing any C-statement marked "shown to owner"); a template filled for KF1 A and B tonight.
**Done means:** KF1 A and B have filled cards; the next three previz passes of any scene use them.
**Owner will no longer say:** "Why did you show me this?"

### P15 · `kf1-camera-notes` — notes into the frame in progress (impact 6, cost 1) — needs nothing (KF1 is in hand)
**Deliverables:** a note to the KF1 artist (`docs/handoff/briefs/` addendum) with: A — lower the walking line to
22–26 % (look height up ≈ 0.7 m or zone value) or give the floor band a composed element (the gutter's
reflection line, a step, the drain); B — move the tower off centre to a third, keep verticals plumb (render wider
and crop, or off-axis projection; no 8° tilt), lift Lale to ≥ 120 px or bring her into a pool of light so she
reads at poster size; both — check the bakery window against the lantern with the exposure meter; the engine
round uses P2's manual exposure and records the clipped-pixel %.
**Done means:** pass 12 of A and B logged with these numbers measured.
**Owner will no longer say:** "Where is she in this picture?"

### Order
Tonight: P1, P3, P15, P14 (no dependencies; small). Next: P2 and P4 (with the feel lab), P6. Then P5 and P7 (as the
Saatli design lands), P8, P11, P9. Then P10, P12, P13.

---

## 4. What to refuse (scope that would hurt)

- A free or orbiting camera in play, camera rotation round corners, or a 3D "turn the corner" move: the side-on
  frame is the style; corners are cuts (Saatli hub research).
- Handheld noise, idle sway or "breathing" camera in play; Dutch angles; zoom punches; whip pans.
- Cutscenes that take the decisive act from the player; quick-time events in scenes.
- Pre-rendered video for story scenes: everything plays in engine from the same data as play.
- Engine Sequencer or Animation Blueprints as the scene system: the core directs, the shell only renders (TECH_SPEC).
- Lens flares, chromatic aberration, dirt masks, anamorphic streaks, god-ray spam, heavy vignettes, LUT "looks"
  copied from films, bloom on walls.
- Per-shot tonemapper changes; re-grading inside hour pools; exposure tricks to make the mechanic read.
- A 2.39 letterbox in ordinary play, or letterbox used for every small event (it stops meaning anything).
- HDR output before an SDR master is finished and a calibration screen exists; ray-traced reflections for the
  camera's sake (pinned off for stability).
- A photo mode with stickers, frames, filters, poses or emotes.
- Multiple studio and engine splash screens; an unskippable intro; a "press any key" screen before the first image.
- Long close-up dialogue scenes: faces stay small; emotion is in posture and staging.
- A trailer camera that the game itself cannot produce.

## 5. What I could not check

- Nothing moves for me: no motion capture of any camera exists; every follow and transition statement above is
  computed from the numbers (lag ≈ v·T for a critically damped follow) and must be confirmed with P3's plots.
- The engine field names for local exposure, grain sub-ranges, motion blur target fps, TSR responsive flags and
  any off-axis projection are not all in `ue_api_facts.json`; they are marked for verification on the PC.
- The Unreal EULA's exact attribution requirement for credits was not read tonight.
- I did not listen to any audio; the cue sheets in P7 and P8 depend on the audio director's re-judgement.
- The Saatli one-town design is still running; the zone list of P5 and the reunions of P7 wait for it.
- Web sources were read through search summaries; the full talks were not watched.

## 6. Sources

- Itay Keren, "Scroll Back: The Theory and Practice of Cameras in Side-Scrollers" (GDC 2015; camera window,
  platform snapping, dual forward focus, cue attraction, smoothing):
  https://www.gamedeveloper.com/design/scroll-back-the-theory-and-practice-of-cameras-in-side-scrollers ·
  https://www.gdcvault.com/play/1022243/
- John Nesky, "50 Game Camera Mistakes" (GDC 2014; thatgamecompany): https://gdcvault.com/play/1020460/50-Camera ·
  https://gamedeveloper.com/design/video-50-common-game-camera-mistakes----and-how-to-fix-them
- Playdead, "The Lighting of INSIDE" and the INSIDE presentations (fixed side camera as a lighting advantage):
  https://blog.playdead.com/articles/the_lighting_of_inside/lighting_of_inside.html ·
  https://blog.playdead.com/articles/inside_presentations/inside_publications.html
- Analysis of INSIDE's side camera: https://www.giantbomb.com/profile/gamer_152/blog/detached-the-design-of-inside/114715/
- Epic, "Color Grading and the Filmic Tonemapper" (set film values project-wide; grade with colour controls):
  https://dev.epicgames.com/documentation/unreal-engine/color-grading-and-the-filmic-tonemapper-in-unreal-engine
- Epic, "Auto Exposure" and Local Exposure (Lens > Local Exposure; recommended with Lumen):
  https://dev.epicgames.com/documentation/unreal-engine/auto-exposure-in-unreal-engine ·
  https://dev.epicgames.com/documentation/fortnite/local-exposure
- Epic, "Post Process Effects": https://dev.epicgames.com/documentation/unreal-engine/post-process-effects-in-unreal-engine
- Epic, "Cinematic Rendering Image Quality Settings" (temporal vs spatial samples, high-resolution tiling):
  https://dev.epicgames.com/documentation/unreal-engine/cinematic-rendering-image-quality-settings-in-unreal-engine
- FRAMED community, "The Photo Mode Wishlist": https://framedsc.github.io/the_photomode_wishlist.htm
- "How to help players shoot better in-game photos": https://gamedeveloper.com/art/how-to-help-players-shoot-better-in-game-photos-for-no-cost
- Virtual photographers on photo modes: https://blog.hyperx.com/article/12849/virtual-photographers-on-what-makes-a-good-video-game-photo-mode
- Project evidence: `docs/TECH_SPEC.md` §8, `docs/ART_DIRECTION.md` §5–7, `docs/design/ACTION.md` A7–A14 and §6,
  `docs/design/PREMISE_V3.md` §4, `docs/chapters/P_saatli.md`, `F_saatli.md`, `Core/st_camera.h`,
  `Core/st_chapter.h`, `Core/st_frame.h`, `Shell/SunturnSkyRig.cpp`, `Shell/SunturnCameraRig.cpp`,
  `pipeline/previz/kf1/{post,measure}.py`, `scene.json`, `previews/kf1/pass_10_A.jpg`, `pass_10_B.jpg`,
  `pass_11_B.jpg`, `study_B_moon_camera.jpg`, `previews/ui/_contact_sheet.jpg`, `previews/demo1/`,
  `docs/handoff/pc_runs/2026-11-27/REPORT.md` and `demo1/r8_*.jpg`, `previews/character/motion/`.
