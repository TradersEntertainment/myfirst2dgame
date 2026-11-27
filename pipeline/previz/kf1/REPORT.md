# KF1 — "Saatli, 05:17, dedenin feneri": report of the look-frame build

KF1 artist, 2026-11-27. Brief: `docs/handoff/briefs/kf1_look_frame.md`; specification
`docs/design/LOOK_FRAME_BRIEF.md` as revised that evening (Frame B judged; Lale's hands in her pockets,
looking up at the lit window; full night; the condolence chairs) and the director's two sets of notes.
Pictures: `previews/kf1/` — finals `KF1_B.jpg` (judged), `KF1_A.jpg`; details `detail_lantern_clock_window.jpg`,
`detail_lale_door_notice.jpg`, `detail_cat_pots_disc.jpg`; `backdrop_study.jpg`; `study_B_moon_camera.jpg`;
every kept pass and `PASSES.md`.

## Sahip için (TR)
İlk kare kuruldu, ölçüldü ve motor için hazırlandı. B karesi (iki saat: yukarıda kulenin 5:17'de duran
kadranı, aşağıda fenerin altında 6:47'deki dükkân saati) artık bir manzara resmi: tepeye tırmanan eski
mahalle, zeytin setleri, mezarlığın servileri, çentikli sırt, solda denize açılan boşluk ve o sabahın gerçek
yıldızları (tarih, saat ve enleme göre hesaplandı). Her şey kodla yapıldı ya da Tripo 3. setten içe alındı.
Dürüst zayıflıklar: komşu kadını fener aydınlatamıyor (fizik), arka mahallenin evleri hâlâ yalın kutular,
Lale bu uzaklıkta bir siluet, B'nin ortalama parlaklığı hedefin biraz üstünde (gökyüzü karenin yarısı).

## 1. What is built
- **Kit additions** (additive; no existing kit module changed): `cozykit/surface.py` (procedural PBR maps in
  metres: base / height→normal / ORM; the ART 3.2 library: rubble, lime wash, plaster over rubble, soot,
  damp, stains, grey timber, brass / iron / tin / copper with hand polish, rust, terracotta, cobbles, paper;
  `MapAtlas` with metric regions, `canvas()` + `blit()` for seamless façades), `cozykit/glass.py` (the glass
  slot: old glass, alpha BLEND, no emission in the file — the hour band is a runtime parameter; `declare()`
  adds it to a generator), `cozykit/prep.py` + a 10-line hook in `cozykit/ingest.py` (weld, keep, cut,
  stretch, base-colour re-grade, and posing a generated figure from a donor rig: heat weights on a skeleton
  fitted by its own bones, bone tails snapped to child joints, IK + look-at from a pose JSON, solved
  rotations written back, applied as a static mesh). Tests `pipeline/tests/test_cozykit_kf1.py` (8, pass);
  `pipeline/tests/test_cozykit.py` expectations extended for the new sets / assets (22, pass); the catalogue
  fragment regenerated; validator self-test 105/105.
- **Assets**: 46 in `Sunturn/SourceAssets/meshes/{sat,chr,cmn}/`, all cinematic, all validated (V15 warning on
  the plane framer only), previews in `previews/assets/{sat,chr,cmn}/` (looked at; sheets `_sheet.jpg`).
  Ingest intents: `pipeline/assets/{sat,chr,cmn}/ingest/*.json`; generators `pipeline/assets/sat/*.py`,
  `pipeline/assets/cmn/kf1_props.py`, `pipeline/assets/chr/kf1_strap.py`; poses `pipeline/assets/chr/poses/`
  (`lale_kf1.json` with its solved rotations, `lale_f_reach.json` kept for the finale).
- **Previz** `pipeline/previz/kf1/`: `scene.json`, `build_kf1.py`, `post.py`, `exr.py`, `measure.py`,
  `make_sky.py` + `sky_kf1.json`, `make_probe.py`, `asset_table.py`, `ingest_all.py`, `look_asset.py`, `regrade.py`.
- **Engine**: `Sunturn/Content/Sunturn/Data/probe_kf1.json` (49 statics, shift **dx = −106.0 m**: the workshop
  door at probe x 0.15; roll negated to the probe's sense; built-in lantern post moved out of frame);
  `docs/handoff/briefs/kf1_pc_round.md`.

## 2. Stand-ins and deviations (honest)
- No set-2 model remains in the frame. Set 2 survives only as Lale's **donor skeleton** (set 3 has no rig yet).
- Built by code instead of Tripo: the door lantern (set 3's has opaque painted glass; ours has real glass slots
  and the soldered pane), Lokum's lantern (same reason), the pots (set 3's three pots weld into one mass), all
  architecture, plants, street, backdrop.
- Workshop opening **1.20 m** (brief 0.90, left edge kept at 105.55) for set 3's double-leaf door.
- Condolence chairs at z 0.82 against the façade (the brief's z 1.3 is inside the 0.6 m wall).
- Lale's yaw −100 (brief ≈ −130) so the lantern reaches her cheek and scarf for the camera.
- Lokum's glass 4 nits (brief 10), bakery steam 5 nits (brief 8): at the brief's values both outshone the
  pool's glass at thumbnail size. Lokum's candle shadowed (brief: no shadow) so the base shields the shell.
- The neighbour (set 3, no rig) is not posed: cut to the upper body and leaning into the opening; no
  watering can in her hand (one stands on the sill). **She cannot be lit by the lantern**: a 14 cd flame
  0.2 m off the wall, under a capped lantern, gives ≈ 1 lux at her window and ≈ 0.3 lux on her face (tested
  with the light moved). The pierced cap now throws real honey dots up the wall; she reads as a pale shape.
  To light her the brief must choose: a brighter or lower-hung lantern, a window lower on the wall, or her
  own small light at 18:47.
- The halo is a post glow (a Cycles volume gave sampling pepper); the stars, cloud strokes and moon are post
  sky layers; aerial perspective is in post (the engine: height fog + baked far cards).
- Tortoise's chipped rear scute and Lale's braid: as Tripo made them (no edit).
- Chimney smoke threads: not made.

## 3. Measured targets (measure.py on the displayed 1920×1080 frames)
| target | brief | KF1_A | KF1_B |
|---|---|---|---|
| frame mean L | 0.20–0.26 | 0.216 ✔ | 0.280 ✘ (45 % of B is sky at the brief's own zenith/horizon colours) |
| darkest 5 % L | ≥ 0.06 | 0.116 ✔ | 0.156 ✔ |
| moonlit lime wall x 109–110 | 0.24–0.30 | 0.279 ✔ | 0.287 ✔ |
| lime wall 0.5 m from the lantern | 0.75–0.85 | 0.848 ✔ | 0.843 ✔ |
| clipping beyond 0.25 m of the flame | none | 2275 px ✘ | 570 px ✘ (the hot spot round the bracket; physical at 0.2 m) |
| Lale's coat vs the lit wall ΔL | ≥ 0.30 | 0.21 ✘ (coat 0.10, wall 0.32) | 0.18 ✘ |
| chroma outside the pool, 95th pct | ≤ 0.07 | 0.066 ✔ | 0.069 ✔ |
| the pool the most saturated thing | yes | C95 0.093 ✔ | 0.092 ✔ |
| bakery paler than the lantern glass | yes | L 0.53 vs 0.99 ✔ | 0.64 vs 0.99 ✔ |
| shop-clock dial at 1080p | ≈ 59 px | 59.6 ✔ (clock ×1.06, ART 2.1) | 31.5 (B is judged at 2160p: 63) |
| aperture at 1080p | ≈ 23 px (≥ 20) | 23.8 ✔ | 12.6 (2160p: 25) |
| tower shaft DOF blur | ≤ 2 px | 2.14 ✘ (inherent in the brief's lens) | 0.69 ✔ |
| fig framer blur | ≈ 13 px | 14.0 ✔ | — |

## 4. What I saw in the finals
**KF1_B** (judged): the tower's dial at 5:17 is the second-brightest thing, high and just left of centre; the
minaret, thinner and further, answers it on the left; behind the roofs the land climbs to the east in layers
that get bluer and flatter — the gabled quarter, the plane crown and a cypress on the skyline, the olive band,
the ridge with its notch, the cemetery's spears on the shoulder — and falls to the west to a pale sea strip.
Real, sparse northern stars and three thin cloud strokes. Under it all one honey pool: the lantern, the shop
clock above it, the neighbour's pale shape in the window, Lale a small dark figure looking up. The bakery
window at the left is pale and steady but the largest lit area; the far houses are still plain boxes; the
right-hand row is a long, little-varied wall under the street lamp.
**KF1_A** (the game camera): the pool on the lime wall under its soot, the pierced cap's dots and the motes;
the shop clock legible at 6:47 with the sun in its window; the neighbour's face and headscarf at the window,
faint; Lale in silhouette with her head up; the notice on the door, the chairs, the taper tin, the meter box,
the vine stems; Lokum's small light at the left; the puddle carrying the lantern's reflection toward the
lens; framers at the top. The backdrop barely shows (the roofs hide it). The street is a large dark band.

## 5. Three that work / three that do not yet
Work: (1) one warm light in a blue night, measured, with the wall's history under it; (2) Frame B's layered
landscape and real sky — it reads as a place, adult, quiet; (3) the made detail at hand scale: the soldered
pane, the pierced cap, the clock at 6:47 with its sunset aperture, the notice, the chairs, the pencil mark.
Not yet: (1) the neighbour is not lit by "her" 18:47 (a design conflict, not a render fault); (2) the far
quarter's houses are boxes and the near street in A is an empty band; (3) Lale is a silhouette with no
legible face, scarf or hands at either camera.

## 6. The backdrop as layers (for the engine)
L1 street + house row + bakery (meshes) · L2 `sat_far_quarter` (mesh; or a baked card at z 22–95) ·
L3/L4 `sat_far_hill` (landform mesh; or two cards: olive terraces + cemetery, ridge) · L5 `sat_far_sea` (card)
· sky: a dome or sky material carrying `sky_kf1.json` (star directions computed for 2026-10-05 02:17 UTC,
38.45 N 27.15 E from the d3-celestial Hipparcos list, BSD), the cloud strokes and the moon as textures, no DOF.

## 7. What set 3 still has to bring
Lale's own rig (her figure is posed on set 2's skeleton by heat weights); a rigged neighbour (so she can lean
on the sill with the can in her hand); glass as separate parts in every glazed model (both lanterns, a
window); three separate pots; a clock dial without painted hands.

## 8. The three details (looked at)
- `detail_lantern_clock_window.jpg`: the neighbour's face and white headscarf at the window, faint (bounce
  light only), geraniums and lace beside her; the clock legible at 6:47, its window showing dusk and the sun;
  the soldered lantern, the pierced cap's dots on the wall, the soot fan, the motes. Works.
- `detail_lale_door_notice.jpg`: Lale in profile, head up, hands in her coat, against the honey wall; the black
  bordered notice on the grey double door (unreadable), the worn step, the stone lintel. Works; her scarf reads
  as a dark band, not madder red.
- `detail_cat_pots_disc.jpg` (re-graded +1.3 stops for inspection; `detail_cat_pots_disc_frame_exposure.jpg`
  is the frame's exposure, almost black): the cat is a fur lump on the large pot, the medium pot with leaves,
  the small pot; **faults**: the shut-flower cards render as a black spiky shape, the vine stems are crude pale
  zigzags, the brass disc's paving stone stood 3 cm proud of the cobbles (lowered in scene.json and the probe
  after the finals; not re-rendered).
