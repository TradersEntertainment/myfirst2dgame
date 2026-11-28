# Manzara çalışmaları — geçişler / Vista studies — passes

## Türkçe özet
Üç manzara, `pipeline/vista/` ile katman katman kuruldu ve boyandı. **(a) 05:17**: ay ışığında kule ve
mahalle iyi bir gece resmine dönüştü (değer planı tutuyor, sahur pencereleri gruplar halinde), ama gök
hâlâ fazla düz ve bulutlar soluk. **(b) Gurup**: temiz havanın rengi doğru (turuncu çorba yok), sıra
"gün batımı → mor ışık → mavi saat" okunuyor, 40. günün güneşi burnun ucundan açık denize batıyor; ama
deniz düz, bulutlar görünmüyor, Bayram hilali gerçek boyutta ama zor seçiliyor. **(c) Sabah**: en zayıfı;
kompozisyon kuzeye bakan sokak kuralıyla sıkışık, zeytinlik köpük gibi, sis gölü uzakta incecik bir şerit.
"Biri durup bakar mı?" sorusuna dürüst cevap: (a) yaklaşıyor, (b) sakin ve doğru ama yalın, (c) henüz hayır.

Every pass below was looked at. Pictures of early passes are in `/tmp/sunturn-vistas/lookdev/` (scratch).

## Study (a) — "05:17, iki saatin gecesi" (vista B, KF1 Frame B, 2.39:1)
1. **A1** (480/8) first end-to-end run: layers render; sky and land the same value (L ≈ 0.27); no sea gap.
2. **A2** (960/16) value plan as per-layer art keys (target L, compress). Found: from Frame B's eye (1.2 m
   above the square) the square's own edge hides everything below −0.3°: no bay, no plain lights. Land fix:
   the square's west end becomes the head of the stepped lane; ray-cast check: the bay now clears by 0.2–0.3°.
3. **A3** tower: ashlar courses, iron bezel, hands at 5:17, door, slits; the dial's normal pointed into the
   tower (dark disc) — fixed. A street-row house intersected the tower (black AO on its lower 9 m) — fixed.
4. **A4** the square's edge was 2-m wall boxes reading as a row of drums → one run; railing only on the west
   edge; seven lamp boats in the bay now show through it. Cape redesigned (summit, sea cliff, saddle, notch).
5. **A5/A6** 160-px check: tower + quarter diagonal + sky = three masses, but the quarter was salt-and-pepper;
   compress 0.6 + Kuwahara 3: one calm mass with the sahur constellation in groups and gaps.
6. **A7** moonlit cirrus only on the moon's side (az −70…5), drawn with the one wind; they read, faintly.
7. **A8** found the cause of every "drum": Blender 4.1+ meshes without `sharp_face` are smooth-shaded. Houses
   now have flat walls and hipped roofs; the quarter reads as plastered houses stepping up the bank.
8. **Final** 1920 × 803, 16 samples (`study_a_0517.jpg`); with the plain dark row and the honey light
   (`study_a_0517_with_play.jpg`): the pool wall L 0.74 against the vista behind it L 0.28 (Δ 0.46 ≥ 0.12).

## Study (b) — "Gurup" (vista D, mosque-yard parapet, yaw 242°)
1. **B1** (960) W4: the sun sets into the island's south slope (true for 14 Nov), Lale reads in the right
   third; but the plane-branch framer was a crumpled low-poly cloud, the cypress a black bar, chimney smoke
   made dark stains across the sea, the island a bland hump, and the draft's "roofs below" are hidden by the
   parapet (−9…−17° lies under the parapet line at −4.7°).
2. **B2** framers moved to their own layer with depth of field; smoke given forward scattering; the island
   redesigned (summit, saddle, shoulder). Seven keys W3…W8 + 5 Dec rendered: the strip reads in order.
   Found a dark band between the sea's dipped horizon (−0.42°) and alt 0 — the sky tool paints "ground" there.
3. **B3** horizon band lifted to sky; backlit smoke glowed as orange soup at W3 → smoke removed from this
   vista (the roofs that make it are under the parapet anyway); framers excluded from the painting.
4. **B4** the sun's disc below alt 0 was not drawn by the sky tool → drawn in `compose` down to the sea's
   horizon; the 40th day now shows the sun's half-disc on open sea just left of the cape's tip (the secret).
5. **Final** 1920 × 1080 (`study_b_gurup.jpg` = W4 0°, `study_b_blue_hour.jpg` = W7 −9°,
   `study_b_kirk_5dec.jpg`, every key `study_b_key_*.jpg`, strip `study_b_keys_strip.jpg`) and the seam film
   `study_b_seam_60frames.jpg` (60 frames, 30 s, 240 × 135): mean sky and land L fall smoothly; two steps
   are visible — the glitter switches off within ~1 min when the sun enters the island (true, but it reads as
   a cut) and at 17:05–17:06 the sun's altitude jumps 0.7° in 30 s (the sky tool's refraction near −1°) with
   a faint band in the cirrus as the "sun below horizon" key takes over. No double shadows (one key).

## Study (c) — "Üçüncü hafta, berrak sabah" (vista C, upper lane, 20 Nov 08:05)
1. **C1** (960) washed out (land 0.55, sky 0.68); near wall as drums; smoke and fog premultiplied twice (a
   dark smoke column); wires too heavy; the olive belt a carpet of identical balls.
2. **C2** flat shading fixed; a 1.5 m stepped orange wall filled a third of the frame; the frost (sun-time map
   from four sun positions) covered the north-facing slope wholesale and read as SNOW — the cliché the land
   research forbids.
3. **C3** frost only on the near layer; garden wall 0.75 m either side of his gate; rubble texture with
   irregular courses; groves thinned with clearings and size ±30 %; flank Kuwahara 3.
4. **C4** (1920) still showed big stepped walls: the town generator built garden walls along the rows inside
   the lane's opening, between the camera and the play plane → removed there; rebuilt.
5. **C5 / final** `study_c_morning.jpg` (08:05) and `study_c_0930.jpg` (09:30, 960 wide). **Not solved:** the
   layer sheet shows the big stepped wall is the near layer's own garden wall — `near._wall_run` drops each
   segment's base to the lowest ground under it and the lane falls steeply toward the camera, so a 0.75 m wall
   becomes a 2–4 m stepped retaining wall; and the L4 terrain band shows saw-tooth dark wedges (the terrace
   function folding on the steep slope right of the lane). Both are geometry bugs to fix before the next pass.

## Parallax (plates re-projected on their own relief, camera moved 0/10/20/30 m along the street)
- (a) `study_a_0517_parallax.jpg`: the square's plane and kiosk sweep across, the quarter slides less, the cape
  hardly moves — convincing. Tears 0.2 / 0.4 / 0.6 / 1.0 % of the frame, all at roof edges and behind the
  plane tree (disocclusions a single plate cannot hold); ~0.2 % is a false positive of the detector at the
  skyline. Mid layers (< 60 m) belong to engine geometry, not plates.
- (b) `study_b_gurup_parallax.jpg`: 0 % (sea, island and plain only; framers excluded).
- (c) `study_c_morning_parallax.jpg`: 0.05–0.4 %.

## Costs on this machine (2 threads of a shared 4-core CPU, nice 10)
| study | build 960 × 16 | build 1920 × 16 | compose + sheets 1920 |
|---|---|---|---|
| (a) 6 layers | 3.3–3.8 min | 5.9 min | 1.2 min (painting, layers, values, play) |
| (b) 5 layers | 1.6 min | 4.0 min | 5.5 min (8 keys) ; seam film 60 frames at 240: 0.9 min build + ~4 min |
| (c) 5 layers, 4 sun positions on the near layer | 5.7 min | 11.8 min | 1 min |
| parallax set (480, overscan 0.6, 8 samples) | ~1.5–4 min each | | 10 s |

---

# Round 2 — after the three critics (2026-11-28, the art director of environments / matte artist)

Earlier finals are kept as `*_before.jpg`. Every picture below was looked at; 1:1 crops were checked for the
dial, the grave, the flags, the boats, the sight-marks and the crescent. Code: `pipeline/vista/paint.py` (new),
`compose.py`, `near.py`, `world.py`, `land.py`, `build.py`, `deliver.py`, `run.py`, `sheets.py`, the scene files.

## (a) 05:17 → the poster B′
1. **A9** (960) camera to a crane 12.5 m over the square's south edge (W (8, −50), eye 173, yaw 2°, pitch 3.5°):
   the tower whole — belfry, cap, finial — with sky above, a third from the left. Quarter in two values,
   Kuwahara ×2, dial region lifted to pale enamel, a cold rim on the moon side.
2. **A10** (960) a dark smoky band along the quarter's skyline read as a far ridge: it was the sahur smoke of
   ~30 % of the chimneys merging on the wind → 5 % of the chimneys (five or six plumes). Clouds now take
   `cover` as the frame's fraction and are never darker than the sky behind them (`min_rel`).
3. **A11** (1920) the square's young plane was a low-poly umbrella in the bottom-right corner → left out of the
   poster (it stays in KF1). **The fresh grave's marker had a crossbar — it read as a cross on a Muslim grave** →
   a plain raw-wood plank at the head and a low one at the foot; the marker lifted as the moon catches it.
   1:1: the dial reads 5:17 (hour hand just past the 5, minute hand on the 17th mark).
4. **A12** the moonlit cirrus made a step lighter than the sky behind it (`min_rel` 1.7): faint strands now
   cross the upper third from the moon's side. Still quiet; painted cloud cards are the next step.
   Sky share 46 % (58 % before); land mean L 0.21; land C95 0.015; the crude 96-px mass coherence fell
   0.88 → 0.67 because the tower now cuts the dark level in two (by design; the notan + IoU measure will judge it).

## (b) Gurup
1. **B5** (960) sea repainted from the sky it mirrors (×0.86, −0.08 L and cooler toward the shore, Fresnel
   line, lanes, stroke glitter); aureole + pale disc; Lale redrawn at x 0.33 facing the sun; eye +0.8 m.
   Clouds were at **0 %** of the frame: the noise threshold never fired → `cover` is now the frame's fraction.
2. **B6** a 5 % crescent's glitter came out as bright as the sun's (the road was normalised by the frame's own
   maximum) → absolute against the horizon sky's brightness. The "earthshine legibility lift" made the crescent
   read as a full grey disc in a day-bright sky → dropped (the crescent stays true; findable at W5–W7).
3. **B7** (1920) the aureole's core was a round "bulb" halo → core 0.7°, falloff 6°, stretched ×2.8 along the line.
   The roofs below read as a city of pale posts: their values were already one dark step (L 0.30) but their
   cool hue against the warm plain made them read pale → hue and chroma folded into the roofs' warm-dark mass,
   Kuwahara 5. The kırkı: its own air (40 km), slate sea, door lamps, two townspeople (stiff — a proxy).
4. Not solved here: Lale's head sits against the plain band (the price of seeing the town; owner's question 2);
   cirrus reads from W5 on, faintly at W4.

## (c) Berrak sabah
1. **C6** (960) the black "shark fins" were the persimmon's twigs: `column(...)` then `v[3:]` moved one base vertex
   with the top ring → `v[4:]`. The stepped orange wall: free walls now stand on the ground at each course's
   mid-point with a stepped coping. **The chimney cross** → pitched tile hoods / clay pipes, off the ridge. Wire
   removed. Yaw 0 → −5°.
2. **C7** (960) the L4 band's saw-teeth were 3.2 m terrace risers on steep ground → risers 1.5–2.5 m, no terraces
   where the slope > ~0.4 or in the town, and `world.ground_h` now returns the terraced ground (walls and houses
   stand on the drawn surface). Yaw −8° (fog and bay inside the frame). Groves generated as patches with bare
   contour bands; olive hue clamp; bare poplars and planes; lit/shadow split; sky gradient toward the sun.
3. **C8** (1920) the near layer made one dark framing shape (two values ≤ 0.25, chroma ×0.6); a painter's cumulus
   (lit top edge, flat base a step darker than the sky): flat cloud now crosses the sky. The poles' crossarms
   moved to the very top (a T, never a cross).
4. Not solved here: the lane's flat dark slope fills the lower right (the play floor; empty in a backdrop-only
   still); the harvest is under 3 px; the fog lake still touches the left edge — the hero frame is C-west.

## The owner's sheet
`manzaralar.jpg`: the three studies large, one Turkish line under each, the kırkı as an inset beside the sunset.
`study_a_0517_engine_dof_f14.jpg`: the poster with TECH_SPEC's depth of field (f/1.4, focus 21 m; ≈ 5 px on this 2.39:1 poster, lights blurred too) — what the
engine would show (VISTAS §6.6).

## Costs (round 2)
Builds at 1920 × 16 samples on 2 threads, with other agents rendering: (a) 5.3 min (+3.8 min for two layers),
(b) ≈ 5 min + 1.5 min for the kırkı's near layer, (c) ≈ 14 min (world building is slower now that `ground_h`
includes the terraces). Composing: (a) 40–60 s, (c) 70–90 s, (b) 8.5 min for all eight keys and sheets.
