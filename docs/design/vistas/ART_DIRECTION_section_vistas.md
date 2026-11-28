# Section for `docs/ART_DIRECTION.md` — "10. The vistas: the backdrop is a painting"

*(For the director to paste in as a new §10 after §9 "The hour-light". The full rules, numbers and
reasons are in `docs/design/VISTAS.md`; this section is the short form an artist keeps open.)*

## 10. The vistas: the backdrop is a painting, and the land is the largest clock

**Sahip için.** Oyunda karelerin yarısından fazlası arka plandır. Arka plan, bir ressamın yapacağı sırayla
kurulur: önce dört büyük değer şekli, sonra hava, sonra ışık, en son "bakana" ayrıntı. Gök konudur; deniz
gökten bir adım koyudur; takvimin o günkü olayları resimde olmak zorundadır.

### 10.1 Order of work (every vista, every key)
1. **Notan first.** A hand-drawn 3–4 value notan per vista and key (192 × 108, flat greys) is stored with the
   scene file before anything is built; the render must match it (IoU ≥ 0.7 per shape at 96 px).
2. **Air second.** Each far layer keeps contrast exp(−3.912 d / V) of its own and takes its colour from the
   horizon sky of its own azimuth. V per day: poyraz 60 km, clear 30 km, still-cold 40 km, pastırma 15 km,
   lodos 8 km. No fixed distance blue.
3. **Light third**, from the same sun, moon and sky as the dome (one sun for the whole game).
4. **Detail last**, ≥ 2 px after the engine's depth of field, and never raising the vista's local contrast
   behind the play.

### 10.2 The rules an artist checks on every vista frame
- **Masses, not mosaics.** Beyond 150 m a town or a grove is two values (the faces the key light reaches; the
  rest) and at most one accent. The roofline is 3–4 groups with gaps.
- **One hardest edge, at the focal point.** Edges soften with distance and air (≈ 1 px per 0.15 of 1 − t);
  every skyline has one lost passage (land = sky within ΔL 0.02). No cut-paper islands.
- **No tangents, no exits.** Edges of different layers cross or keep 1 % of the width apart; a head clears every
  horizontal edge by 3 % of the height; the sun or moon is on open sea, in open sky, or cut by a slope — never
  touching a vertex or a toe; nothing important is cut by the frame; skylines leave the two sides at different
  heights; the brightest land patch is 10 % of the width inside the frame; no wire across open sky.
- **The sky is the subject in an open vista at a seam, and on a moonlit night**: cloud covers 10–30 % of the
  sky, on one wind, in perspective (converging to a vanishing point on the horizon), each deck lit by its own
  altitude (low cloud greys at sun −1°, cirrus holds colour to −6°), never darker than the sky behind it.
- **The sun in clean air** is a pale `#FFF1D0` disc with a soft limb, flattened near the line, inside a painted
  aureole (core 1–2°, warm falloff to ~10° stretched along the horizon, the low band lifted toward its
  azimuth; colours from the hour's `glow`/`hSun`, C ≤ 0.12). Orange only with a named smoke or dust cause.
- **The sea is under the sky it mirrors** (× 0.80–0.90), darker and cooler toward the shore, a hard horizon with
  one thin Fresnel line, darker wind lanes. The glitter is the only exception: broken horizontal strokes,
  narrow far and wide near, white at the core, warm at the rim, fading through the sun's penumbra.
- **Olive is evergreen.** Olive crowns stay grey-green (OKLab h 120–135°, C ≤ 0.04) in every light, silver
  where the light grazes; yellow belongs to planes, poplars and garden fruit trees in their weeks only.
- **No sign by accident.** Every prop and roof-furniture silhouette (grave markers, poles, chimney hoods, aerials,
  tanks) is checked at 160 px
  and 1:1 for cross, star and crescent shapes; hoods ≤ 1.4× the stack, never with arms, off the ridge.
- **Life in every still**: at least three far life marks (smoke on the one wind, boats, birds, a vehicle's
  lights, people at work), checked at 1:1.
- **The calendar is the authority.** A frame shows its date's events (flags on 29 Oct, the Bayram crescent on
  14 Nov, bare poplars from the 20th, the fog lake on 18–21 Nov, the kırkı's door lamps and people on 5 Dec);
  the scene file lists them; a study with an unlisted item is not delivered.
- **The far secret is findable**: one per vista, placed on purpose, never lit or animated to call attention,
  checked in a 1:1 crop of every delivered still.

### 10.3 What belongs to the engine (and never to a plate)
Stars, the moon, cirrus on the dome; windows, door lamps, boats and road lights (After-DOF sprites ≥ 2 px,
switched by the households' hours); the sea (a curved shader mesh); the air (the vista material's own law,
engine fog cut at the vista's near distance). Plates carry albedo with AO, normal and a horizon map, on a
depth mesh at their true distance; they are painted in their inputs, not after the tone curve.

### 10.4 Depth of field on vistas
At §6.2's f/1.4 the vista is blurred ≈ 7 px at 1920; masses are designed for it and judged with it in the
previz. Open vista zones (C, D, E) stop down to f/2.8 if the owner agrees (≈ 3.5 px).
