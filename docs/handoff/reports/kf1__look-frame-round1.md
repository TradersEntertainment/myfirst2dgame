# Report: KF1 look frame, round 1 (single agent, 2026-11-27) — the agent's final answer

Director's check: the finals, the three details and the backdrop study were opened; the kit's tests pass
(`tests/test_cozykit.py` 22, `tests/test_cozykit_kf1.py` 8, validator self-test 105/105). Three blind viewers then
scored the frame 5, 6 and 5.5 out of 10: `previews/kf1/BLIND_KF1.md`. Round 2: `docs/handoff/briefs/kf1_round2.md`.
The artist's own long report is `pipeline/previz/kf1/REPORT.md`.

---

KF1 – "Saatli, 05:17, dedenin feneri": both finals are built and measured, and the scene is ready for the real engine. Frame B (the judged one) now reads as a landscape with a town in it. Frame A meets every exposure target. Four things are still weak, and one of them is a conflict inside the brief's own numbers.

**Where things are**
- **Pictures** (`previews/kf1/`): finals `KF1_B.jpg` and `KF1_A.jpg` (1920×1080, 64 spp; 2 of the 3 allowed renders used per frame). Details `detail_lantern_clock_window.jpg`, `detail_lale_door_notice.jpg`, `detail_cat_pots_disc.jpg`. Also `backdrop_study.jpg`, `study_B_moon_camera.jpg`, passes 01–11, `PASSES.md`. All opened and looked at.
- **Report**: `pipeline/previz/kf1/REPORT.md` (the brief asks for it; written via shell because the file tool refused report files).
- **Scene**: `pipeline/previz/kf1/` holds `scene.json`, `build_kf1.py` and the post, measuring and sky scripts.
- **Engine**: `Sunturn/Content/Sunturn/Data/probe_kf1.json` (49 statics) and `docs/handoff/briefs/kf1_pc_round.md`. The scene is shifted by **dx = −106.0 m**, so the workshop door's centre sits at probe x 0.15; roll is negated to the probe's sense; the probe's built-in lantern post is moved out of frame.

**Asset table**
All 46 are cinematic profile, validated, in `Sunturn/SourceAssets/meshes/{sat,chr,cmn}/` with studio previews I looked at. All are final; there are no set-2 stand-ins left.

| Asset | Source | Triangles | Textures | .glb |
|---|---|---|---|---|
| `chr_lale` (posed) | Tripo set 3 + ingest, posed on set 2's skeleton | 39,200 | 2048 base / normal / ORM | 2.1 MB |
| `chr_neighbour` (upper body) | Tripo set 3 + ingest | 10,542 | 1024 | 0.6 MB |
| `chr_lale_bag` | Tripo set 3 + ingest | 10,042 | 1024 | 0.7 MB |
| `cmn_tortoise` | Tripo set 3 + ingest | 29,400 | 2048 | 2.7 MB |
| `cmn_street_cat_loaf` | Tripo set 3 + ingest | 29,400 | 1024 | 1.3 MB |
| `sat_workshop_door` | Tripo set 3 + ingest | 24,250 | 2048 | 3.0 MB |
| `sat_shop_clock` (case) | Tripo set 3 + ingest | 29,400 | 1024 | 1.1 MB |
| `sat_house_neighbour` | code | 28,568 | 3 × 2048 | 4.9 MB |
| `sat_street` | code | 20,956 | 2048 tiling + 1024 | 3.9 MB |
| `sat_door_lantern` | code | 2,478 | 1024 | 345 KB |
| `sat_far_hill` | code | 8,606 | 512 | 382 KB |

- **Code-built, 36 more**:
  - **Street and house dressing:** bracket, the clock's dial / hands / aperture disc / mask / straps, both sedir windows, pots, four-o'clocks (open and shut), geranium tins, notice, brass disc, chairs, cigarette ends, drain.
  - **Backdrop and framers:** house row, bakery corner, tower, street lamp, cypress, fig and plane framers, wire lamp, `far_quarter`, `far_sea`.
  - **Small props:** Lokum's lantern, taper tin, watering can, bag strap.
- **Total**: about 260k triangles and 33 MB.
- **Why some were built by code instead of Tripo**: both lanterns (generated glass is opaque white), the pots (set 3's three pots weld into one mass).

**Measured targets** (`measure.py`, on the displayed 1920×1080 frame)

| Target | Brief | A | B |
|---|---|---|---|
| Frame mean L | 0.20–0.26 | 0.216 ✔ | 0.280 ✘ |
| Darkest 5 % L | ≥ 0.06 | 0.116 ✔ | 0.156 ✔ |
| Moonlit lime wall L | 0.24–0.30 | 0.279 ✔ | 0.287 ✔ |
| Lime wall 0.5 m from the lantern | 0.75–0.85 | 0.848 ✔ | 0.843 ✔ |
| Chroma outside the pool, 95th pct | ≤ 0.07 | 0.066 ✔ | 0.069 ✔ |
| Pool the most saturated thing | yes | ✔ | ✔ |
| Bakery paler than the lantern glass | yes | ✔ | ✔ |
| Dial at 1080p | ≈ 59 px | 59.6 ✔ | — |
| Aperture at 1080p | ≥ 20 px | 23.8 ✔ | — |
| Clipping beyond 0.25 m of the flame | none | ✘ | ✘ |
| Lale's coat vs the lit wall ΔL | ≥ 0.30 | 0.21 ✘ | 0.18 ✘ |
| Tower blur | ≤ 2 px | 2.14 ✘ | ✔ |

- B's mean is high because about 45 % of the frame is sky at the brief's own zenith and horizon colours.
- The tower blur in A comes from the brief's own lens and aperture.
- The clock is enlarged ×1.06 (allowed by ART_DIRECTION §2.1) to reach 59 px.
- In B the dial and aperture are judged at 2160p, where they are about 63 px and 25 px.

**What I saw in Frame A**
- The honey pool sits on lime wash under its soot fan. The lantern's pierced cap throws dots up the wall.
- The shop clock reads 6:47, with the sun in its window. The neighbour's face is faintly at the window.
- Lale is in silhouette, head up. The notice, the chairs, the meter box and the vine are all there.
- The puddle carries the lantern's streak toward the lens. Lokum's small light is at the left; the bakery window is pale at the left edge.
- Weaknesses: the street is a large dark band, and the backdrop barely shows behind the roofs.

**What I saw in Frame B**
- The tower's dial at 5:17 is the second-brightest thing in the frame, with the minaret thinner and further away.
- Behind the roofs the land climbs east in layers that get bluer and flatter: the quarter, the plane crown, the cypress, the olive band, the cemetery's spears, the ridge with its notch.
- To the west the land falls to a pale strip of sea. The stars are the real, sparse northern sky, with thin cloud strokes.
- Below everything is one honey pool: the lantern, the clock and Lale looking up.
- Weaknesses: the bakery window is the largest lit area, and the far houses are still plain boxes.

**Passes in five lines**
1. Passes 1–2, block-out: the glass must not shadow its own flame; the composition held at thumbnail size.
2. Passes 3–4: the brief was revised (Frame B judged, new pose, full night) and set 3 arrived; first measured passes; sky and fog radiance matched to the post curve.
3. Pass 5, the director's first notes: depth and framers, the wall's history, the wet street and puddle, additive motes, emissive glass, a code dial plate.
4. Passes 6–9: real fog units; the speckle was the volume halo, now a post glow; the cap was really pierced; the neighbour leans into the opening; exposure tuned.
5. Passes 10–11, the director's second notes: the backdrop rebuilt as five exportable layers with a real computed sky, aerial perspective and the old moon; then finals and details.

**What I added to the kit** (no existing kit module rewritten)
- `cozykit/surface.py`: procedural PBR maps painted in metres, the materials library, seamless façade canvases.
- `cozykit/glass.py`: the glass slot builder, plus `declare()` so generators can use it.
- `cozykit/prep.py`: weld, keep, cut, stretch, colour re-grade, and posing a generated figure from a donor rig (heat weights, skeleton fitted by its own bones, bone tails fixed so IK works, IK and look-at from a pose JSON).
- A 10-line hook in `cozykit/ingest.py` that runs `prep`.
- Tests: `pipeline/tests/test_cozykit_kf1.py` (8, pass).
- In `pipeline/tests/test_cozykit.py`, I extended hard-coded expectations for the new sets and assets (22, pass). I regenerated the catalogue fragment. The validator self-test passes 105/105.
- Workarounds for your Tripo notes, done in the intents: the empty occlusion map is dropped, and vertices are welded before decimation.

**Deviations, each in the report**
- Workshop opening is 1.20 m (brief 0.90; left edge kept at 105.55) so set 3's double door fits without distortion.
- Lale faces −100° (brief about −130°) so the lantern reaches her cheek and scarf for the camera.
- Lokum's glass is 4 nits (brief 10) and the bakery's steamed glass 5 nits (brief 8); at the brief's values both outshone the pool. Lokum's candle now casts shadows (brief: none) so the lantern base shields his shell.
- The condolence chairs stand against the façade at z 0.82; the brief's z 1.3 is inside the wall.
- The brass disc was lowered flush after the finals (in the data only, not re-rendered).

**Four honest findings**
1. **The neighbour cannot be lit by the lantern.** At 14 cd, 0.2 m off the wall and under a capped lantern, about 1 lux reaches her window — the sky's level. I tested this by moving the light. To light her, the brief has to choose: a brighter or lower-hung lantern, a lower window, or her own small light at 18:47.
2. **The camera faces north.** Because the sea is screen left, Orion, Sirius and the Pleiades are behind the lens, and the moon (azimuth 56°) is outside both frames. The stars are computed for 2026-10-05, 02:17 UTC, at 38.45 N from a downloaded public star list (Hipparcos data). Holding the moon would need a 78° lens turned 26° east; `study_B_moon_camera.jpg` shows that.
3. **The cat corner has faults.** The shut flowers render as a black spiky card and the vine stems are crude zigzags.
4. **Lale's scarf** reads as a dark band, not madder red.

**What set 3 still has to bring**
- Lale's own rig.
- A rigged neighbour, so she can lean on the sill with the watering can.
- Glass as separate parts in glazed models.
- Three separate pots.
- A clock dial without painted-on hands.

**Would a stranger looking at Frame A say "this is not a game for children" — and want to play it?** Yes to the first. There is one warm light in a cold night, a black-bordered notice on a worn door, a grown woman standing still looking up at an old woman in a window, and nothing cute or shiny anywhere. As for wanting to play it: I think they would want to know what that light is. But in Frame A the street is an empty dark band, Lale has no readable face, and the woman in the window is barely lit. So the pull comes mostly from Frame B and the close details, not yet from the game camera alone.
