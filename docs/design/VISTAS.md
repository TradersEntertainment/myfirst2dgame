# Saatli'nin manzaraları — THE VISTA BIBLE (binding)

Environment art direction for Saatli, version 1 of the game (one town, late October – 5 December 2004).
Written 2026-11-28 from the first draft (`docs/design/vistas/VISTAS_DRAFT.md`), the three look-dev studies
(`pipeline/vista/`, `previews/vistas/`), and three critics (a painter, the owner's critic, a technical
artist). Serves `DIRECTION_V2.md` §4.6d ("the backdrop is a painting, and the land is the largest clock"),
`DIRECTOR_NOTES.md` §11–12 and `QUALITY_BAR.md`.

**Status.** Binding for everything at z > 60 m and for the sky. Where it disagrees with `ART_DIRECTION.md`
(older), this file wins until the director pastes `docs/design/vistas/ART_DIRECTION_section_vistas.md` in.
The draft stays as the record of the full tables (§2 land tables, §3 vista plans, §4.2–4.3 swatches, §5
calendar); this file **carries them by reference, as amended here**. Section 9 lists every critique finding
with its decision.

Marks: **[M]** measured on a render tonight; **[C]** computed (pipeline/sky or ray-cast); **[P]** proposal
not yet proven in the engine; **[D]** a decision of this file, open to the director's veto.

## Sahip için (Türkçe özet)
- Arka plan resmin yarısından fazlası; o yüzden **bir tablo gibi** kurulur: önce dört-beş büyük değer şekli
  (notan), sonra hava, sonra ışık, en son ayrıntı. Ayrıntı "bakana" kalır; ilk bakışta sakin büyük şekiller.
- **Toprak saattir**: aynı güneş, ay ve gök hem gökyüzünü hem toprağı aydınlatır; tepenin gölgesi sabah ovadan
  kasabaya çekilir, akşam adanın gölgesi denizi geçer.
- **Gökyüzü konudur**: açık manzaralarda gün dikişinde bulut zorunlu (%10–30), güneşin çevresinde ışık halesi,
  deniz gökten bir adım koyu.
- **Takvim kanundur**: her resmin tarihinin olayları (bayraklar, hilal, kırk mevlidi, sis gölü, çıplak kavaklar)
  resimde olmak zorunda; yoksa çalışma teslim edilmez.
- Motor tarafı için en ucuz sağlam yol yazıldı (§6): katman başına derinlik ağı + üç doku, tek güneş, tek hava,
  pencereler ve yıldızlar ayrı ışık noktaları.

---

## 1. Principles (each passes or fails on a picture)

Measured on the displayed frame in OKLab/OKLCh. "Vista" = everything at z > 60 m (the level's `near_cut_m`)
plus the sky. "Day" = sun > +6°; "seam" = sun +6° … −12°; "night" = sun < −12°.

### Value — the painting is designed before it is built
- **P1 The notan comes first.** Before any build, every vista key has a hand-drawn **3–4 value notan**
  (a 192 × 108 PNG, flat greys, stored next to the scene file as `<id>__<key>.notan.png`). The render is
  measured against it: blur the 96-px thumbnail (σ 1 px), posterise to 4 levels by the notan's own
  thresholds, and score **IoU ≥ 0.7 per notan shape**; the **largest connected region per level** must be
  the notan's (not histogram peaks, not quantile bands — the old "five values" sheet always passes and is
  retired). Inside one vista layer the L std is under half its step to the next layer.
- **P2 Order of planes by day** (unchanged): sky > flat ground and far sea > slopes > uprights; named
  exceptions only (lime-wash in sun, a grazing sea, the last-lit ridge).
- **P3 Inversion at the seams and at night** (unchanged): from sun −1° the horizon sky beats every land
  layer by ≥ 0.15; at night the brightest pixels are practicals or hour-light, the moon disc excepted; no
  land pixel below L 0.06; night land mean ≥ 0.14.
- **P3b Masses, not mosaics.** A town or grove seen beyond 150 m is painted in **two values** (the faces
  the key light reaches, and everything else), plus at most one accent (one lime-washed wall, one lit
  window group). The roofline is grouped into 3–4 clusters with gaps where a cypress, a plane, a minaret
  break it.

### Air
- **P4 The air law** (unchanged): contrast t = exp(−3.912 d / V) per layer, ±25 %. V per atmosphere,
  written in the scene file: poyraz 60 km, clear 30 km, still-cold (the kırkı) 40 km, pastırma / chimney
  smoke 15 km, lodos 8 km, valley fog 0.3 km inside it.
- **P5 Colour from the sky behind** (unchanged): a far layer's colour lies on the OKLab line from its lit
  colour to the horizon sky of its own azimuth at (1 − t) ± 0.1. No fixed "distance blue".
- **P6 Chroma ceilings** per layer and hour: the draft's table stands. Vegetation is held by hue as well:
  **olive crowns OKLab h 120–135°, C ≤ 0.04** in every light, with a cool silver rim where light grazes the
  crown; yellow only on planes, poplars and garden fruit trees, and only in the calendar weeks that say so.

### Skyline, sky and sea
- **P7 Sky share, computed and written back.** Closed ≤ 15 % (A); semi-closed 15–35 % (B at the play
  camera); open ≥ 40 % (C, D, E). **Posters may differ** and say so: B′ (the crane poster of study (a))
  is 46 % [M]. Every study's measured share is written in its scene file.
- **P8 A drawn skyline** (as the draft) — the sea horizon is the one true straight line, always
  interrupted somewhere.
- **P8b Tangents and exits.** (1) No two shape edges from different layers meet within 1 % of frame width
  without crossing. (2) A figure's head clears every other horizontal edge by ≥ 3 % of frame height.
  (3) The sun and moon never touch a skyline vertex or an island's toe: the disc is either on open sea, in
  open sky, or **cut** by a slope — never tangent. (4) No peak, crown, belfry or cypress group is cut by
  the frame edge. (5) The skyline meets the left and right frame edges at different heights, never at a
  corner or at the midpoint. (6) A wire never crosses open sky as a near-level line; it sags against land or
  leaves through the top 15 %. (7) The brightest land patch is ≥ 10 % of frame width inside the frame.
- **P9 The true sky** (unchanged; `pipeline/sky`): sun, moon, planets and stars for the date and minute.
  Moon disc at true size, lit limb toward the sun, earthshine on crescents under 15 %. Stars are drawn by
  the engine from the catalogue (§6.7), never baked.
- **P9b The sun's disc and aureole.** In clean air the disc is pale yellow-white `#FFF1D0` with a soft
  limb, flattened by refraction within 2° of the line (vertical : horizontal ≈ 0.82). Round it, a
  **forward-scatter aureole** painted as its own term: a hot core of 1–2°, a warm falloff to ~10°
  elongated along the horizon when the sun is low (×2.2 at the line), and a lift of the lower 8° band toward
  the sun's azimuth (±30°). Its colours are the hour table's `glow` and `hSun` swatches; its maximum C is
  0.12. An orange disc is allowed **only** with a named smoke or dust cause in the scene file. This is a
  grade the physical dome does not compute; it is declared in the scene file (`paint.sun`).
- **P10 Cloud is required where the sky is the subject.** Every open vista at a seam key, and every
  moonlit night, carries cloud covering **10–30 % of the frame's sky**, on **one wind**. Clouds are drawn
  on a ceiling plane in perspective: strands converge toward a vanishing point on the horizon (the wind's
  azimuth) and their spacing compresses toward it; flatter, closer and lower in contrast toward the
  horizon. Each deck is lit by the sun's altitude test at its own height: low cloud (≈ 1.5 km) loses colour
  at sun ≈ −1°, high cirrus (6–8 km) at ≈ −6°; undersides warm against cool tops. A red sky only with a
  stated cause. Moonlit cirrus has lit edges on the moon's side.
- **P10b The sea is under the sky it mirrors.** Far sea = the sky at the mirrored angle × **0.80–0.90** in
  luminance; near sea ≥ 0.06 darker than far sea and 10–15° cooler in hue; the edge to the sky stays hard,
  with one thin Fresnel line (1–2 px, +0.03 L) just under it; wind lanes and cat's-paws a step darker,
  in world space. **The glitter is the only exception**: a road of discrete horizontal strokes, narrow at the
  horizon and widening toward the viewer, near-white at the core and warm only at its rim — never a blurred
  rectangle, never "orange soup". When the sun enters the island the road fades through the sun's 0.53°
  penumbra over 3–4 minutes; it is never switched off. A crescent's road stays a faint trace (the road's
  brightness is absolute, not normalised).

### Detail and edges
- **P11 Fall-off by pixels** (unchanged): nothing in the vista smaller than 2 px at 1080p; beyond 1 km
  nothing under 3 m on its own; beyond 5 km masses and lines. **Measured after the engine's depth of field
  (§6.6)**, not on a sharp previz.
- **P12 An edge hierarchy, not crisp edges everywhere.** There is **one hardest edge per frame, at the
  focal point**. Edge width grows with distance and air: about 1 px per 0.15 of (1 − t). Every skyline has
  at least one **lost passage** where land equals sky within ΔL 0.02. At night interior texture of far masses
  drops by ≥ 50 % against day (removed, not blurred across the edge). Cut-paper islands and capes are a fault.

### What the vista owes the play (unchanged from the draft; P14 numbers stand)
- **P13** the land tells the sky's hour (a stranger names the half of the day at 96 px, 4 in 5);
  **P14** calm and opposite behind the meaning (local contrast ≤ 60 % of the play's in the play band;
  ≥ 0.12 opposite ΔL behind every pool and behind Lale; the brightest vista patch ≥ 10 % of width from any
  pool and never at the edge; no seam vista behind a pool of the same half of the day; no vista colour with
  C > 0.05 within ΔE_OK 0.10 of an hour-band colour). Painterly detail added to a vista never raises its
  local contrast behind the play.
- **P15 Life, with one wind.** At least **three far life marks baked into every still** and three movers in
  the engine: smoke, birds, boats, a vehicle's lights, people at work, laundry, cloud shadow. Each is checked
  at 1:1 in the delivered still.

### Truth
- **P16 One light for land and sky — and one sun for the whole game** (§6.2): the land, the sea, the cloud,
  the dome and the street's Lumen take their sun and moon from the core.
- **P17 The night's lights are few and drawn** (unchanged): three colours (tungsten `#FFD1A0`, sodium
  `#FFB25E`, cold-white boats `#E6EEF2`); lights are **instances** (§6.5), not texture.
- **P18 One far secret per vista**, placed on purpose, findable at 1:1 by the eye that looks for it (checked
  in a crop in every delivery), never lit or animated to call attention.
- **P19 The place, not a postcard** (unchanged), plus: **no religious or political sign by accident.** Every
  prop (grave markers, poles, fences) and every roof furniture variant (chimney caps, aerials, tanks, vents) is checked at 160 px and 1:1 for cross, star
  and crescent silhouettes; a chimney hood is never wider than 1.4× its stack and never has side vents
  aligned as arms; a stack stands off the ridge.
- **P20 True depth** (unchanged): every card at its true distance; no hand-set parallax.
- **P21 The backdrop stands alone** (unchanged).
- **P22 The calendar is the authority.** Every study and every shipped key lists the events of its date
  from §5 in its scene file (`calendar`), each `present` or `waived` with a reason; `pipeline/vista/deliver.py`
  refuses to deliver a study otherwise.

---

## 2. The land of Saatli

The draft's §2 (frame W: x east, y north, h up, metres, origin at the tower's foot; sun and moon table;
spot heights; relief proxy; plan and section; the four kinds of view) is binding **with the look-dev's land
corrections**, which are adopted [D] because ray-casting showed the draft's geometry could not hold its own
vistas:

| change | why |
|---|---|
| **Mosque moved** from W (−160, 170) to **(−55, 312)**, on the quarter's high ground; its yard's WSW parapet is on the east lip of a side valley. Vista D's camera: W (−64.7, 317.6), eye 178.0. | At the draft's place the mosque lies 37° outside every north frame and below the eye. |
| **Cami Deresi**, a side valley running NNW past the mosque (`land.side_valley`). | Without it the quarter hides the plain and the bay from every street camera; the "sea gap" of B had no ground. |
| **A bay NW of the plain**, closed by a redesigned cape. | The north frames need sea in their gap. |
| **The square's west end is the head of the stepped lane.** | From Frame B's eye the square's own edge hid everything below −0.3°. |
| **The south bank is level** round the square. | The draft's rib made it 20 m lower than the square. |
| **Fog-lake top at 38 m a.s.l.** (13–35 m deep over the plain). | At 60 m deep no poplar (16–24 m) or the press chimney (18 m) could pierce it. |
| **Terraces (seki) have 1.5–2.5 m risers**, none where the slope is steeper than ≈ 0.3–0.5, none inside the town; the ground every wall, house and tree stands on is the terraced ground (`world.ground_h`). | 3.2 m risers folded into saw-teeth on steep ground; walls stood up to a step above or below the drawn ground. |
| "Roofs below" in D are visible only from a standing eye (178.0, +0.8 m). | From the seated eye they lie under the parapet line at −4.7°. |

**Two suns [D, director to confirm]:** the core's sun is a frozen stylised arc per chapter (`st_sky.h`); the
vistas use the true ephemeris. For version 1 the rule is: **the core is the one sun**; `pipeline/sky` gets
`fit_body_path(zone_yaw, date_band)` that fits the chapter's rise, set, peak and azimuths to the ephemeris at
the seams and reports the worst angular error per key; the vistas are baked and lit from that fitted path.
The ephemeris stays the source for stars, the moon's phase and limb, and the calendar's far secrets, whose
geometry (the 5 Dec sun clear of the cape) must survive the fit within 0.2° (checked).

---

## 3. The five vistas

The draft's §3 plans for A–E stand (layers, composition, light, far secret, movers), amended as follows.

- **A Karşı Duvar** (closed, morning) — unchanged. Its far secret (the woman with the peppers and tarhana)
  must be findable at 1:1: a red sheet ≥ 4 × 2 px on the third roof terrace.
- **B Kule ve Mahalle** (semi-closed; the prologue at 05:17) — the **poster is B′**, a crane 12.5 m over the
  square's south edge (W (8, −50), eye 173, yaw 2°, pitch 3.5°, vfov 22°, 2.39:1), so the tower stands a third
  from the left **with its belfry and cap inside the frame and sky above it** (P8b-4). The play camera
  (Frame B / the zone camera) does not use the poster's plates (§6.3). The tower is level geometry, never a
  plate. The quarter is painted as two values with the sahur constellation; Republic Day flags beside lit
  windows on 29 Oct; the bay one step lighter than the land with the seven lamp boats as ≥ 2 px cold points
  with short reflections; a car's lights in the gap; smoke from the sahur chimneys on the one wind (to NE).
  The tower's dial is pale enamel catching the moon (L 0.35–0.45, the lightest object on the land) with the
  hands at exactly 5:17, readable at 96 px; its west arris carries a thin cold edge.
- **C Üst Yokuş** (open; noon, harvest, first light) — the north street frame is kept for play (yaw −8° in
  the study so the fog and the bay come inside the frame). Its near layer is **one dark framing shape**
  (L ≤ 0.27 in shadow, one sunlit coping line, < 12 % of frame height); olive groves are **shapes** (patches
  of 20–80 trees, bare terrace bands between), grey-green by P6; poplars bare from the 20th. **The fog-lake
  hero frame is a second camera C-west** (yaw ≈ 270°, from the upper lane's west end) for 18–21 Nov dawns,
  with the poplar tops and the press chimney piercing the fog — not forced into the north frame.
- **D Gurup Sekisi** (open, west; the evening seam; the reward) — eye 178.0 (standing), so the parapet is
  the bottom ≈ 10 % of the frame and the lower town's roofs show between it and the plain as one dark mass.
  **Lale sits at x ≈ 0.33** facing the sun across open space (P8b); her silhouette is drawn (sloped
  shoulders, neck, hair breaking the outline, one knee drawn up under her arm, the near leg hanging below the
  coping, the back hand flat on the stone beside the **first, undated sight-mark**). Her head is against
  the plain band at this eye height (ΔL ≥ 0.2, rim-lit 1–2 px warm) — accepted against the painter's "head in
  the sea band", because the town below is what makes it Saatli [D]. **The 5 Dec frame keeps the same camera
  on purpose**: the parapet's marks and the island are the ruler the sun walks along; the centred sun on
  the fortieth day is the climax, with the island and Lale as the counterweights. The kırkı has its own air
  (still, cold, V 40 km, paler and greener horizon, slate sea, a sharper island), its own lights (every
  door lamp in the roofs below) and its own people (the mevlid's people at the parapet's left).
- **E Ova Kapısı** (open, low; midnight) — unchanged.

---

## 4. The hours

The draft's §4.1 mechanism and its swatch tables §4.2 (north) and §4.3 (west) are binding, with these
changes:

1. **Key coordinate.** A key is indexed by **(sun altitude signed by rising/setting, moon illuminance on the
   land)**, with one key set per face of the day (morning, noon, evening, midnight; `PREMISE_V3.md`). The
   same altitude in the morning and the evening are different keys; below −18° the moon decides.
2. **Every key names four things** beyond its swatches: its **focal point and value**; its **key** (high,
   mid or low) and its **darkest and lightest shapes**; and the **gradients** of sky, sea and each land layer
   — ΔL and Δh along the sun's (or moon's) azimuth and from top to bottom. The keys of tonight's studies:

| key | focal point (value) | key | lightest / darkest shape | gradients |
|---|---|---|---|---|
| N1 (05:17, moon W) | the tower's dial, L 0.42 | low key, one warm accent family (windows) | dial and the bay's band / the tower's shaft | sky +0.045 L and cooler toward the left (moon side); quarter two values; sea one step over the land |
| N4–N5 (08:05, sun SE behind-right) | the fog lake's lit top, inside the frame, L ≈ 0.74 | high key | fog top / the near wall's shadow side (≤ 0.27) | sky +0.06 L and warmer to the right (sun side); lit faces +0.02 C toward h 70, shadows toward h 250 |
| W4 (sun on the line) | the sun's disc cut by the island's slope | mid key with a high-value accent | the disc and aureole / the parapet | aureole core 1.5°, falloff 7°, ×2.2 along the horizon; sea ×0.86 of the mirrored sky, −0.08 L and cooler to the shore |
| W5 (−3°, green and gold) | the crescent's 5 % limb in a clean band | mid-low key | the gold band ≤ 1.5° tall over the sun's place / the roofs | gold band C ≤ 0.06; high cirrus still warm, low cloud grey |
| W7 (−9°, blue hour) | the lamp boats leaving in a line | low key | the horizon band over the sun's place / the parapet | sea one step under the sky; the crescent's road a trace |
| kırkı 5 Dec (sun at the line on open sea) | the disc on open sea, its road | mid key, cooler | the disc / the parapet | paler, greener horizon; slate sea (C ×0.55); the island one step sharper |

3. **The sea rule is P10b.** The W table's `seaF` values obey it (W4 `seaF` 0.74 under `hSun` 0.86; W3 0.80
   under 0.90); `seaN` is ≥ 0.06 under `seaF` in every row.
4. The sun disc colour and the aureole are P9b. The W table's `glow` column now has geometry.

---

## 5. The forty days

The draft's §5 calendar is binding and **is the authority for what each frame must show** (P22). Amendments:
- **20–21 Nov**: first hoarfrost **in the town's shade on the 20th** after three still clear nights, on the
  plain's fields on the 21st (the study (c) frame of 20 Nov keeps its frost).
- **5 Dec (40)**: still, cold, **40 km** (a dry cold high after the drizzle week; the island one step
  sharper than on 14 Nov's 30 km).
- Each row's "what changes in the vistas" cell is copied into the scene file's `calendar` for any key of that
  date (`pipeline/vista/studies/*.vista.json` show the form).

---

## 6. The layer contract (pipeline ↔ engine) — the cheapest robust version

One `<vista>.vista.json` per **zone** (not per still). Its numbers are frozen constants: nothing is computed
from what the camera sees at run time.

### 6.1 What is geometry and what is a plate
- Everything nearer than the level's **`near_cut_m`** (≥ 60 m; written by the level) is level geometry: the
  tower, the parapet, Lale, the garden wall, the square's far side. `pipeline/vista/near.py` builds these
  **for previz only**; the vista package names which of KF1's far assets (`sat_far_quarter`,
  `sat_far_sea`) it replaces.
- Beyond `near_cut_m`: **plates** in depth bands (typically 60–470 m, 0.47–1.6 km, 1.6–8 km, 8–60 km).
  Bands share boundary rings (same radius and azimuth samples), overlap 1–2 %, carry a skirt down from the
  near edge, and put their boundaries behind ridges or walls where possible.

### 6.2 One sun, one sky, one air
- **Sun and moon** direction and colour come from the core (`fit_body_path`, §2). **Sky** comes from a table
  baked from `pipeline/sky` every 5 minutes per date band: sun/moon direction and E rgb, SH9 sky irradiance,
  horizon colour in 16 azimuth bins, zenith colour, exposure EV; plus a small HDR sky LUT (≈ 256 × 64 BC6H per
  row) drawn by an Is-Sky dome material. Plates, sea and dome all read it; SkyAtmosphere stays only if a fit to
  the table passes ΔL ≤ 0.03.
- **Exposure is manual per sky hour from the core** (TECH_SPEC §7 to be changed from "auto-exposure with a
  narrow clamp" — director's action). The previz takes that EV and UE's tone curve instead of its own adaptation.
- **Air**: the vista material owns it — exp(−3.912 d / V) toward the horizon colour of that azimuth, the
  ravine mist, the fog-lake top — with the vista json's numbers. Engine fog serves only the street:
  ExponentialHeightFog's Fog Cutoff Distance = the vista's near cut; SkyAtmosphere's aerial-perspective start
  depth beyond the street (to verify in VP0).

### 6.3 A plate
- **Baked per zone**, as a cylindrical plate (azimuth × tan elevation) from the centre of the zone's camera
  rail at the play eye height. Horizontal coverage = play hfov + 2·atan(half travel / r0) + 4°; vertical =
  the union of every play frustum (jump apex and zone height offsets included) + 3°. Posters (B′, the crane)
  are extra renders, **never the engine source**.
- **Mesh**: a depth mesh built from the plate's own Position pass on the bake grid; triangles dropped where
  neighbour depths differ by > 3 %; error-bounded decimation to ≤ 0.5 px at the zone's extremes (≈ 60–150 k
  triangles per layer, inside the 6 M scene budget); UVs = bake pixel coordinates. Disocclusion filled by
  stretching edges from the far side, plus 2 % overscan. Exported as glb through a cozykit `vista` class.
- **Three textures**, imported directly with `AssetImportTask` and explicit compression (never through glTF):
  **A** albedo with AO and alpha, painted (BC7 sRGB); **N** normal (BC5 linear); **H** a horizon map by
  azimuth — the horizon elevation at 8 azimuths covering the season's sun and moon band (two RGBA8),
  ray-marched over the relief and the house boxes. Shadow = smoothstep(h(az) − 0.3°, h(az) + 0.3°, alt),
  interpolated between azimuths; the moon uses the same map. **Z and W are dropped** (the mesh carries depth;
  lights are instances). Streaming Virtual Textures (128-texel tiles) for anything over 4K.
- **The painting is in the inputs.** Kuwahara (and any brush pass) runs on A, AO and N at card resolution,
  radius in texels for the layer's screen density; then the material lights it. Grades are **frozen per key**
  (no frame means): the material does tone → OKLab grade → inverse tone with those constants, or a fitted
  linear gain/lift/saturation/tint per layer per key with its residual reported. The previz's display-space
  passes (`pipeline/vista/paint.py`: two-value massing, vegetation hue, lit/shadow split, rims, the aureole,
  the sea) are **specifications for those constants**, not engine code; each must be shown equal within
  ΔL ≤ 0.02 when moved to the inputs.

### 6.4 The material
`M_Sunturn_VistaPlate` (built in `Content/Python/materials.py`, as `M_Sunturn_Glow` was): Unlit, Masked with
DitherTemporalAA opacity from A's alpha; every lighting input a parameter set per frame by the shell through
one dynamic instance per vista actor. On the component: cast shadow off, Affect Dynamic Indirect Lighting off,
Affect Distance Field Lighting off, mesh distance field off, Visible in Ray Tracing off, Nanite off.
**Gate**: the street wall's L with the vista present minus absent ≤ 0.005 (no Lumen or sky-light leak).

### 6.5 Lights, wires, smoke
- **Windows, door lamps, sodium strings, boats, the minaret ring, car lights**: an **instance list** in the
  vista json — position (W and UE), size, household id, kind (bulb, TV, flame, sodium, boat, ring), nits. The
  shell draws them as translucent sprites, **After DOF**, ≥ 2 px, depth-tested against the land, on/off per
  instance from the core's household schedule. Window glass stays dark in A.
- **Wires**: camera-facing ribbons, ≥ 1.5 px, opacity by true coverage; beyond ≈ 90 m into the plate's A.
- **Smoke**: lit cards on the chimney list, one wind, forward scattering only toward the sun's azimuth.

### 6.6 Depth of field
At TECH_SPEC §8 (f/1.4, 82 mm, focus 21 m) every vista pixel is blurred by ≈ 6.9 px at 1920 (13.8 px at 4K).
The previz must show it before any art judgement (`deliver` adds an engine-DOF still). Masses are designed to
survive it; every small light is an After-DOF sprite (§6.5). Whether vista zones stop down to f/2.8–4
(3.5–2.4 px) is an owner's taste decision (see `OZET_MANZARA_TR.md`); the recommendation is **f/2.8 in the
open vista zones C, D, E**, f/1.4 elsewhere.

### 6.7 Sky objects
The data is the catalogue: J2000 RA/Dec, V and B−V for V ≤ 6.5 (≈ 9 k stars, ≈ 150 KB), plus the moon's phase
and bright-limb angle per time row. Each frame the shell rotates by local sidereal time, latitude and the
world's compass yaw. Stars are instanced camera-facing quads, After DOF, ≥ 1.5 px, intensity through UE's
inverse tone curve at the hour's exposure, occluded by scene depth. Moon is a sprite; cirrus a dome
material. **None of these is ever in a plate or a cross-fade.**

### 6.8 The sea
A curved cap mesh with the same apparent drop as the plates, starting at the coastline; a shader by P10b (sky
reflection from the sky table, Cox–Munk glint, wind lanes in world space); the island's shadow from the H map
of a sea plate; the glint fades over the sun's angular size. **Gate**: the nearest plate plus the level ground
cover the whole play frustum, so the sea never shows under land.

### 6.9 Budget
A + N + H ≈ 3 B/px: L4 (8192 × 4096) ≈ 134 MB, L5 (8192 × 2048) ≈ 67 MB, far strip ≈ 11 MB → **≈ 210 MB per
vista before streaming** (the README's A/N/T/W/Z set was ≈ 430 MB). A transition holds two vistas; the
streaming budget per vista is written into the profile and read from `stat streaming` in VP0. GPU cost of the
plate material ≤ 0.6 ms at 1440p.

### 6.10 Gates (the previz is not trusted until these pass)
1. **Parallax against ground truth**: for each Δ (−30, +30 m along the rail, +3 m vertical, the jump apex) one
   small Cycles render (240 px, 4 samples) from the moved camera; report uncovered pixels (truth has land,
   no warped land arrives) and wrong pixels (ΔE_OK > 0.05). `parallax.py` rasterises the depth mesh, not
   points. **Uncovered = 0 at the zone's extremes.**
2. **Relighting**: one in-between minute compared with a direct Cycles bake at that minute, ΔL ≤ 0.02 on land;
   the 60-frame seam film re-run with shadows that move.
3. **VP0 on the owner's PC** (`docs/handoff/briefs/vista_pc_round.md`).
Until VP0 passes, no further frame-level look-dev tuning: numbers tuned on a previz that the engine cannot
reproduce do not carry over.

---

## 7. The three studies after critique (2026-11-28) [M]

See `previews/vistas/manzaralar.jpg` (the owner's sheet) and `previews/vistas/PASSES.md` (pass log).
Earlier finals are kept as `*_before.jpg`.

| study | what changed | what it shows now (honestly) | stopped because |
|---|---|---|---|
| **(a) 05:17** → poster **B′** | crane camera; tower whole, a third from the left; quarter in two values; dial as pale enamel; cold rim; flags; five or six sahur plumes; boats ≥ 2 px with reflections; a car in the gap; the square's plane left out; the grave's cross-shaped marker replaced by planks and painted findable | a night poster that stands: the dark tower with its dead face at 5:17 (read at 1:1) against a slate sky lifted toward the moon, the quarter one dark mass climbing to the cypress crown with the sahur constellation in groups. Sky share 46 % [M] (58 % before), land mean L 0.21, land C95 0.015. **Weak:** the moonlit cirrus is still barely there, so the upper third is quiet rather than designed; the houses are still boxes up close (the painted quarter is the next package); the crude mass-coherence measure fell (0.88 → 0.67) because the tower now cuts the dark level in two — by design | the machine's time: the next gain needs painted cloud cards and the painted quarter, not more grading |
| **(b) Gurup** | sea from the mirrored sky (×0.86, darker and cooler to the shore, Fresnel line, lanes, stroke glitter); aureole and pale disc; two cloud decks; Lale redrawn at x 0.33; eye +0.8 m (roofs below, parapet ≈ 10 %); the roofs below folded into one warm-dark mass (value and hue); the kırkı with its own air, sea, lights and people | the sunset is clean and calm and now reads as light: a pale sun inside a warm aureole stretched along the line, a sea a step under the sky, the island one flat step off the sky; on 5 Dec the disc stands on open sea with a broken road of light under it and two townspeople at the parapet's left. W4 pixels with C > 0.08: 0.9 % [M]. **Weak:** cirrus reads only from W5 on; the two kırkı figures are stiff; Lale's head sits against the plain band (accepted, §3 D) | a further pass no longer improved it at this level of grading; next are painted cloud cards and Lale's finalist model |
| **(c) Berrak sabah** | the three bugs gone (persimmon fins, stepped wall, wire); chimney hoods; terraces 1.5–2.5 m, none on steep ground or in town; groves as patches with bare bands; olive hue clamp; bare poplars and planes; lit/shadow split; sky gradient toward the sun; yaw −8° | a morning that reads: a pale sky warmer on the sun's side, the terraced olive flank as grey-green patches with contour bands, the fog lake's lit top with bare poplar tips inside the frame, the cape cool and far; the near wall a dark framing shape; flat cloud with lit upper edges crossing the sky on the one wind. **Weak:** the lower-right third is the lane's flat dark slope (the play floor) and reads empty in a backdrop-only still; the near wall's coping steps visibly; the harvest is under 3 px; the fog lake still touches the left edge — the C-west camera is the real answer | the north camera's limits: the hero frame for this date is C-west (§3), not more passes here |

---

## 8. Open decisions

**The owner's (taste and money)** — asked in `docs/design/vistas/OZET_MANZARA_TR.md`.

**The director's** — (1) one sun: confirm the core's frozen arc is fitted to the ephemeris (§2) rather than
re-opened; (2) TECH_SPEC §7 to manual exposure per sky hour; (3) paste the `ART_DIRECTION` section; (4) add
to `GAP_PLAN.md`: the C-west fog-lake camera; a lodos-and-rain variant of one study (V 8 km, darkened tiles,
roofs mirroring the sky, the island gone); the painted quarter (brush strokes along structure, a wall-material
map, roofline breakers, curtains); near olives with open crowns and pale twisted trunks; the refraction fix in
`pipeline/sky` (multiply refraction by smoothstep(−3°, −0.5°, alt) and add observer dip; re-run the seam film
with max |Δalt| per 30 s ≤ 0.13°); the notan + IoU measure in `sheets.py`.

---

## 9. Decisions after critique (one line per finding)

Sources: **Pa** painter, **Oc** the owner's critic, **Ta** the technical artist. "Done" means in the code and in
tonight's pictures; "bible" means written above as a rule, not yet built.

| # | finding | decision | how / why |
|---|---|---|---|
| Pa1 | (c) foreground bugs take the focal point | **accepted, done** | the "shark fins" were a persimmon twig mesh moving a base vertex (`v[3:]` → `v[4:]`); free walls follow the ground per course with a stepped coping and a 0.3 m plinth; the near layer is graded as one dark shape (two values ≤ 0.25, lit coping); its top < 12 % of the frame |
| Pa2 | (b) sea brighter than the sky, one flat value | **accepted, done** | `paint.sea_paint`: mirrored sky × 0.86, −0.08 L and cooler toward the shore, Fresnel line, world-space lanes, stroke glitter; rule P10b |
| Pa3 | (b) the sun is an orange sticker, no aureole | **accepted, done** | `paint.sun_aureole` (core 1.5°, falloff 7° elongated ×2.2, lower band toward the sun's azimuth, W-table swatches), pale `#FFF1D0` disc with soft limb, flattened; declared in the scene file as a grade the dome does not compute (P9b) |
| Pa4 | (b) no cloud in "the most important sky" | **accepted, done (weak)** | two decks on one wind (cirrus 7.5 km converging left of the sun; low remnants 1.5 km over the island), each lit by its own altitude test; `cover` is now the frame's fraction (the old threshold gave 0 %). They read, but too faintly: the next pass paints cloud cards (§8) |
| Pa5 | (a) sky 58 % and dead | **partly** | the poster became B′ (crane): the tower whole, sky 46 % [M] (from 58 %), a value lift toward the moon side; the moonlit cirrus field still reads too faintly — logged; P7 now records posters' own share honestly |
| Pa6 | (a) the quarter a mosaic | **accepted, done** | two-value massing (moonlit faces / the rest), Kuwahara ×2; roofline grouping by geometry not done (P3b written) |
| Pa7 | (a) the tower a slab leaving the frame | **accepted, done** | B′ crane: belfry, cap and finial inside with ≥ 6 % sky above; a cold rim on the moon side; the dial lifted to pale enamel |
| Pa8 | (c) chimney reads as a church cross | **accepted, done** | every chimney now has a pitched tile hood ≤ 1.4× the stack (or a clay pipe with a tin cowl), off the ridge; P19 rule; an automatic silhouette test is not built (logged) |
| Pa9 | (c) a wire halves the frame | **accepted, done** | removed from (c); P8b-6 |
| Pa10 | (c) olive belt is speckle foam | **partly, done** | groves generated as patches of 20–80 trees with bare terrace bands along the contour; edge-only texture not done |
| Pa11 | (c) morning not readable | **partly, done** | lit faces warm (h 70) and shadows cool (h 250) on the flank, sky +0.06 L and warmer toward the sun's side, camera yaw −8° so the fog's lit top is inside the frame; cast shadows are in the plates but small at this size |
| Pa12 | (b) tangents and bullseye | **partly** | Lale moved to x ≈ 0.33; at W4 the disc is cut by the slope, not tangent; the kırkı's centred sun is **kept on purpose** (same camera so the sight-marks are a ruler; the island and Lale are the counterweights) |
| Pa13 | (b) Lale reads as a bollard | **accepted, done** | a drawn proxy (`near._lale_seated`): shoulders, neck, hair, knee drawn up under her arm, the near leg below the coping, the back hand on the stone, a warm 1–2 px rim |
| Pa14 | (b) empty foot of the picture | **accepted, done** | eye +0.8 m: the parapet is the bottom ≈ 10 %; the roofs below show as one dark mass; plain poplars massed (Kuwahara 3) |
| Pa15 | (a) the left side is dead | **partly** | lamp boats ≥ 2 px with short reflections; bay graded a step lighter; the round tree by the minaret is flattened by the massing; the cape's crest is still smooth (logged) |
| Pa16 | P1 measures the wrong thing | **accepted (bible)** | P1 rewritten: hand notan per key, IoU ≥ 0.7 per shape, largest connected region per level; the measuring tool is not built yet (logged) |
| Pa17 | P12 "crisp at every hour" is wrong craft | **accepted (bible)** | P12 is an edge hierarchy with lost passages |
| Pa18 | no rule against tangents or exits | **accepted (bible)** | P8b |
| Pa19 | swatches by area mean forbid gradients | **accepted (bible)** | §4: every key names focal point, key, lightest/darkest shape and gradients; tonight's keys filled |
| Pa20 | the sea rule allows the error | **accepted (bible)** | P10b; the W table checked |
| Pa21 | clouds optional where they are the subject | **accepted (bible)** | P10: required at seam keys of open vistas and moonlit nights, 10–30 %, in perspective, lit per deck |
| Pa22 | disc colour and aureole unspecified | **accepted (bible)** | P9b |
| Oc1 | (c) delivered with geometry bugs | **accepted, done** | all three gone (see Pa1, Pa9; the terrace saw-teeth by lower risers, no terraces on steep ground or in town, `ground_h` = the drawn ground) |
| Oc2 | chimney reads as a cross | **accepted, done** | as Pa8 |
| Oc3 | olives read as an autumn wood | **partly, done** | olive crowns held to h 128°, C ≤ 0.038 with a silver rim where light grazes (`paint.layer_extras` veg); near olives with open crowns and twisted trunks not built (logged) |
| Oc4 | the kırkı frame equals 14 Nov | **accepted, done** | its own air (V 40 km, still, paler greener horizon), slate sea, every door lamp below, the mevlid's people at the parapet, the sight-marks; the minaret ring cannot be in a west frame (it stands behind the camera) |
| Oc5 | the calendar's events are missing | **accepted, done** | `calendar` checklist in every scene file; `deliver.py` refuses to deliver otherwise; (a) flags + pastırma glow; frost date amended in §5 |
| Oc6 | the tower kills the composition; 5:17 unreadable | **accepted, done (mostly)** | B′ crane, tower a third from the left, dial pale with hands at 5:17 (geometry was right; it was unlit); irregular ashlar and the stain under the dial not done |
| Oc7 | the quarter is CG boxes | **partly** | massing and flags done; brush strokes along structure, a wall-material map, roofline breakers, curtains: specified (§6.3 "the painting is in the inputs"), not built tonight — the largest remaining gap of (a) |
| Oc8 | the Aegean a milky slab | **accepted, done** | as Pa2; the road fades through the sun's penumbra (`sea_sun_shadow` soft by 0.0093·range) |
| Oc9 | the skies are empty | **partly** | decks in all three; visible but weak — the next pass is painted cloud cards with normals (draft layer 7) |
| Oc10 | the heroine is a toy | **accepted, done (proxy)** | as Pa13; the finalist model replaces it |
| Oc11 | dead foreground, town invisible (b) | **accepted, done** | as Pa14; weathered marble and lichen on the coping not done; smoke from the roofs below left out again (backlit smoke still risks orange soup — revisit with lit cards) |
| Oc12 | sea, bay and fog crushed into the edges | **partly** | (a) the crane widens the bay; (c) yaw −8° brings fog and bay inside; **the fog-lake hero frame is a second camera C-west** (§3), not built tonight |
| Oc13 | no life in the far view | **partly** | (a) sahur smoke on the wind, a car's lights, boats; (b) boats leaving at blue hour, the mevlid's people; (c) nets, tractors, smoke; gulls and families at 20–30 px not drawn (logged) |
| Oc14 | season and cold not felt | **partly** | bare poplars and planes in (c), cool shadows, the kırkı's cold air; the lodos-and-rain variant not rendered (logged) |
| Oc15 | small far secrets not findable | **partly** | sight-marks enlarged with the undated first one by her hand; the crescent stays true-size (an earthshine "legibility lift" made it read as a full disc in daylight — rejected); grave crop checked at 1:1 (see §7) |
| Oc16 | 0.7° sun jump in the seam | **partly** | cause confirmed (refraction cut at −1.9°); the fix belongs to `pipeline/sky` and is handed to its owner (§8); not patched in compose |
| Ta1 | not relightable: sun off beyond ~8° | **accepted (bible); code unchanged** | H horizon map replaces T (§6.3); the README's "one bake per season band" claim corrected; proof test written as gate 2 (§6.10) |
| Ta2 | two suns | **accepted [D, director]** | the core is the one sun, fitted to the ephemeris (§2); the 5 Dec secret must survive the fit within 0.2° |
| Ta3 | plates baked for the poster | **accepted** | bake per zone envelope (§6.3); study (a) is now explicitly the poster B′ |
| Ta4 | the tear metric is blind | **accepted (bible)** | ground-truth parallax gate (§6.10-1); not built tonight |
| Ta5 | relief mesh cannot reproduce the tested parallax | **accepted (bible)** | depth mesh from the Position pass, error-bounded decimation, glb through a cozykit `vista` class |
| Ta6 | the painting is after tonemapping | **accepted (bible)** | paint the inputs; freeze every statistic per key; tonight's new passes are declared specifications, each to be moved to the inputs and checked ΔL ≤ 0.02 |
| Ta7 | DOF blurs every vista pixel ~7 px | **accepted** | the previz must show it (§6.6); small lights become After-DOF sprites; the f-stop in vista zones is put to the owner |
| Ta8 | air and fog doubled or missed | **accepted (bible)** | the vista material owns the air; engine fog cut at the near cut; measured in VP0 |
| Ta9 | the sky lighting the land is not the sky seen | **accepted (bible)** | one sky table + dome LUT from `pipeline/sky` |
| Ta10 | no engine material or import path | **accepted (bible)** | `M_Sunturn_VistaPlate`, component flags, direct texture import, the street-leak gate |
| Ta11 | windows cannot follow households | **accepted (bible)** | instance list, After-DOF sprites ≥ 2 px |
| Ta12 | memory over budget | **accepted (bible)** | A + N + H ≈ 210 MB per vista; SVT |
| Ta13 | stars handed over as a 300-star snapshot | **accepted (bible)** | catalogue rotated by sidereal time in the engine |
| Ta14 | refraction step | **accepted, handed over** | as Oc16 |
| Ta15 | plate bands overlap level geometry | **accepted** | `near_cut_m`; `near.py` previz-only |
| Ta16 | flat sea plane; glint switches off | **partly, done in previz** | curved cap mesh (bible); the penumbra fade is in the previz |
| Ta17 | keys indexed by altitude alone | **accepted (bible)** | (signed altitude, moon illuminance), one set per face of the day |
| Ta18 | bands do not share boundary vertices | **accepted (bible)** | shared rings, overlap, skirts |
| Ta19 | wires in screen space | **accepted (bible)** | ribbons ≥ 1.5 px, into A beyond 90 m |
| Ta20 | TECH_SPEC still says auto-exposure | **accepted, director's action** | manual exposure per sky hour (§6.2) |
| AD1 | *(found in this pass)* the fresh grave's temporary marker had a crossbar: a cross on a Muslim grave | **fixed** | a plain raw-wood plank at the head and a low one at the foot; P19's sign check now covers every prop, not only roof furniture |
| AD2 | *(found in this pass)* the (c) poles' crossarms sat 0.5 m under the top: a cross on the skyline | **fixed** | crossarm at the very top (a T) |
| AD3 | *(found in this pass)* a crescent's glitter road was as loud as the sun's | **fixed** | the road's brightness is absolute against the horizon sky (P10b) |
| AD4 | *(found in this pass)* the roofs under the parapet read as a city of pale posts though their value was right | **fixed** | it was hue, not value: cool grey stacks on a warm plain; the roofs' hue and chroma are folded into one warm-dark mass |
