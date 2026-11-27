# Research digest: how the best-looking side-on and 2.5D games build their backdrops

Research scout, `sunturn-vistas` round, 2026-11-27. Serves `DIRECTION_V2.md` §4.6d ("the backdrop is a painting, and the
land is the largest clock"). Marks: **[S]** sourced fact (link given), **[D]** my deduction (from our own numbers or from
what the sources imply), **[P]** proposal for us. Nothing here copies a place, a painting or a frame; neighbours are named
to learn principles.

## Özet (Türkçe)
- En iyi yan görünüşlü oyunlar arka planı 5–7 katmanla kurar (Disney çok-düzlemli kamera "yedi cama kadar", Ori "altı
  katmanlı paralaks"); katmanları değer, renk, sis ve odakla ayırır; yakını gerçek geometri, uzağı boyanmış/işlenmiş
  resim yapar; resmi kabaca modellenmiş bir kabartmaya kameradan yansıtır (Silksong, Planet of Lana).
- Bizim kameramızdan çıkan en önemli sonuç **[D]**: 21 m'den, hemen hemen yatay bakan 24.7°'lik merceğimizle
  **yokuş yukarı bakan bir sokakta gökyüzü neredeyse hiç görünmez** (%25 eğimli bir yamaç kareyi tepeye kadar doldurur).
  "Gökyüzü resmin yarısıdır" kuralı ancak kamera denize/ovaya doğru (aşağıya, batıya) baktığında ya da açık bölgelerde
  kamera yükseltilip yukarı çevrildiğinde tutar. Saatli'nin sokakları "kapalı" (cephe + yamaç) ve "açık" (teras + deniz)
  sahneler olarak dönüşümlü tasarlanmalı.
- Gökyüzünün saatini oyuncu usturlapla sürekli çevirdiği için, uzak katmanlar saat saat "fotoğraf" olarak pişirilemez;
  **yeniden ışıklandırılabilir levhalar** öneriyorum: renk + normal + "güneşin bu noktaya geldiği ve gittiği saat" haritası
  + pencere kimlikleri; ışık, gölge ve sis motorda gökle aynı modelden canlı hesaplanır. Böylece tepenin gölgesi vadiyi
  her saatte kesintisiz geçer ve pencereler tek tek yanar.
- Önerilen katman yığını, sayılarıyla, §5'te; test edilebilir 22 kural §6'da.

---

## 1. Our camera, in numbers (the frame every rule below is written for) [D]

From `TECH_SPEC.md` §8: camera 21 m from the play plane, 2.6 m high, looking at 1.9 m (pitch −1.9°), vertical FOV 24.7°
(horizontal 42.5° at 16:9). For a thing at depth z (scene space, play plane z = 0), distance D = z + 21 m:

| z (m) | layer (§3 of TECH_SPEC) | screen speed vs play plane (21/D) | px per m, 1080p / 2160p | visible width (m) | frame top / bottom at that depth (m above path) |
|---|---|---|---|---|---|
| 0 | play | 1.000 | 117 / 235 | 16 | +6.5 / −2.7 |
| 8 | near/mid edge | 0.724 | 85 / 170 | 23 | +7.9 / −4.8 |
| 40 | mid | 0.344 | 40 / 81 | 47 | +13.8 / −12.9 |
| 60 | mid/far edge | 0.259 | 30 / 61 | 63 | +17.5 / −18.0 |
| 150 | far | 0.123 | 14 / 29 | 133 | +34 / −41 |
| 400 | far | 0.050 | 5.9 / 11.7 | 328 | +80 / −104 |
| 600 | far limit | 0.034 | 4.0 / 7.9 | 483 | +117 / −155 |
| 2 000 | plain | 0.010 | 1.2 / 2.4 | 1 573 | +375 / −511 |
| 8 000 – 25 000 | sea, island | 0.003 – 0.001 | 0.3 – 0.1 | 6 – 19 km | — |

Consequences:
1. **The horizon sits just above the frame centre** (≈ 83 px above centre at 1080p, less the dip of the sea horizon,
   ≈ 0.35° for an eye 120 m above the sea). Everything the camera can see "above the horizon" is the upper ~42 % of the frame.
2. **An uphill backdrop swallows the sky.** A slope rising at angle α fills the frame up to α above horizontal; the frame
   top is only 10.45° above horizontal. A uniform 25 % slope (14°) therefore fills the whole frame; a ridge 120 m above the
   path at 900 m depth puts the skyline ≈ 125 px from the top (sky ≈ 12 % of the frame). KF1 pass 10 A shows exactly this:
   at the game camera there is no sky at all, only façades and the dark mass behind.
3. **Sky as half the painting needs a downhill or across-the-valley view** (the plain and the Aegean beyond a parapet,
   the horizon near the centre, the sky in the upper half) or a zone camera raised and tilted up (+3° to +6°).
4. **Beyond ~2 km parallax is under 1 %**: a 60 m walk scrolls the play plane by ≈ 7 000 px but a layer 5 km away by
   only ≈ 29 px at 1080p. Far land must still be at its true distance, but it is a picture, not a model.
5. **Detail budget is set by px/m**: at z = 150 one 1.2 m window is 17 px tall at 1080p; at z = 600 it is 5 px; at
   2 km it is a single pixel. "Detail dies with distance" (§4.6d) is literally the pixel budget.

---

## 2. Findings, work by work

### 2.1 The multiplane principle — Walt Disney Studios, multiplane camera (1937, *The Old Mill*, then *Snow White*)
- [S] Painted layers on glass at different distances from a vertical camera; farther layers move slower; up to seven
  layers (Wikipedia; D23 says up to six background layers; earlier rigs five). Background and foreground were sometimes
  moved in opposite directions to suggest a turn. *The Old Mill* was its test and won an Academy Award.
  https://en.wikipedia.org/wiki/Multiplane_camera · https://d23.com/a-to-z/multiplane-camera ·
  https://petapixel.com/2025/04/04/how-disneys-multiplane-camera-achieved-the-illusion-of-depth
- [D] The craft lesson that survives: each plane is *painted for its distance* (softer edges, lighter, cooler, fewer
  values), not merely blurred by the optics. Five to seven planes is the historical sweet spot.

### 2.2 Ori and the Will of the Wisps — Moon Studios (2020, Unity)
- [S] Unity's case study: the team needed "a six-layer parallax system" drawn at 120 fps on Xbox, which required
  proprietary additions to Unity's scriptable render pipeline. https://create.unity.com/moon-studios-case-study
  (PDF: images.response.unity3d.com …OriWillofTheWispsCaseStudy_Multiplatform.pdf)
- [S] Art director Jeremy Gritton checked scene values on a monitor shown in greyscale (Inverse interview).
  https://inverse.com/gaming/ori-will-of-the-wisps-interview · GDC talk "The Art of Ori and the Will of the Wisps"
  (Gritton, van Leeuwen): https://www.gdcvault.com/play/1027375/
- [S] The first game's animation talk (James Benson, GDC 2015): the hero reads as a near-white silhouette against the
  dense backgrounds. https://zyzyz.github.io/en/2018/01/GDC2015-Animating-Ori
- [D] Value is checked in grey before colour; the play figure keeps a guaranteed value contrast against whatever layer
  is behind it. Ours: Lale ΔL ≥ 0.12 from her background (ART_DIRECTION §5.4) — the vista must respect that band.

### 2.3 Hollow Knight: Silksong — Team Cherry (2025, Unity)
- [S] The "2D" world is layers placed along a real depth axis that move with the camera; inspected with UnityExplorer
  by a player (80.lv). https://80.lv/articles/hollow-knight-silksong-s-game-world-isn-t-actually-2d
- [S] The first game: 2D art layered in a 3D environment with Unity's 2D tools (Unity case study).
  https://unity.com/case-study/hollow-knight
- [S] Related technique shown by an indie developer (Carnholt, 80.lv): painted pictures projected from a fixed point of
  view onto simple geometry; turning the camera to the side reveals the trick ("I start with painting the texture then I
  model around it from the camera POV"). https://80.lv/articles/check-out-how-game-devs-trick-players-using-simple-layers
- [D] For a side camera whose direction never changes, **camera-projected paintings on rough relief** are the standard
  answer: they give true parallax inside a layer (a hill's foot moves faster than its crest) without full modelling,
  and they break only when the camera leaves its projection neighbourhood — which ours never does.

### 2.4 Planet of Lana — Wishfully (2023, Unity) and Planet of Lana II (2025/26)
- [S] Creative director Adam Stjärnljus: 2D-only was abandoned for "a more 2.5D look with more 3D elements"; 3D rocks,
  cliffs and ground carry hand-painted textures; grass, trees, leaves are 2D sprites; a painted tree is "projected onto a
  3D plane and modeled for a slight depth effect"; lighting is painted onto the rock ("a hand-painted baked lighting
  solution"); real-time lights only for character shadows; hidden shadow planes; a black foreground gives "the feeling of
  looking into a set-piece or theater stage"; the side camera makes framing "much easier to control".
  https://gamedeveloper.com/business/exploring-the-art-and-animation-behind-hand-painted-odyssey-i-planet-of-lana-i-
- [S] For the sequel the team describes "working against" the engine to keep the painterly 2.5D look (Creative Bloq,
  Alan Wen, 2026-01-02). https://www.creativebloq.com/3d/video-game-design/why-ghibli-inspired-planet-of-lana-ii-is-working-against-unity-to-achieve-its-unique-2-5d-aesthetic
- [D] Painted light is the most beautiful and the least flexible choice: it fixes the hour. Lana can do it because its
  hour is authored per scene; we cannot, because our sky's hour is turned by the player (MECHANIC: "Turn the sky").

### 2.5 INSIDE and LIMBO — Playdead (2016, 2010)
- [S] INSIDE's lighting is "targeted high fidelity lighting": layers of hand-placed decals for bounce, specular, rim,
  AO and cast shadows, "no global illumination or even automated AO", chosen because the side camera's position is
  always known, allowing control of detail by distance and by narrative focus (Marek Bogdan, Playdead blog).
  https://blog.playdead.com/articles/the_lighting_of_inside/lighting_of_inside.html
- [S] The GDC 2016 rendering talk (Gjøl, Svendsen, "Low Complexity, High Fidelity") covers local shadowed volumetrics,
  water, and banding: noise with a triangular distribution, ≈ 2 LSB amplitude, added at the shader output (and to alpha,
  ≈ 10× more, so blending does not re-quantise it). https://gdcvault.com/play/1023002/ ·
  https://pixelmager.github.io/linelight/banding · https://bartwronski.com/2016/10/30/dithering-part-three-real-world-2d-quantization-dithering/
- [S] LIMBO: black silhouettes in front, grey fog behind, film grain; a minimal style chosen deliberately (Wikipedia and
  secondary accounts; no primary Jensen quote found). https://en.wikipedia.org/wiki/Limbo_(video_game)
- [D] Two Playdead lessons for us: the known camera allows lighting to be *authored by distance*; and long smooth
  gradients (our pre-dawn sky, sea haze, fog) band at 8 bits unless dithered.

### 2.6 Firewatch — Campo Santo (2016, Unity)
- [S] Jane Ng (lead artist): atmosphere over realism; 23 hand-modelled trees; places scaled to what felt right, not what
  was accurate (NYU talk via 80.lv). https://80.lv/articles/creating-the-world-of-firewatch · GDC 2015 "The Art of
  Firewatch": https://gdcvault.com/play/1022295/
- [S] The look began from one painting by Olly Moss; Moss asked for trees to become "more stylised" further away; the team
  built Unity extensions to author **colour fog** and procedural skies (press reports of the talks:
  https://www.pcgamesn.com/firewatch/there-was-a-lot-of-copy-pasting-jane-ng-talks-creating-firewatchs-wyoming-wilderness ,
  https://www.pcgamer.com/uk/why-less-is-more-when-it-comes-to-firewatchs-beautiful-trees/ ).
- [D] Two ideas we need: fog whose colour is *authored per distance and hour* (a gradient lookup, not one fog colour),
  and **simplification that increases with distance** (fewer, larger shapes), which is the painter's rule in §4.6d.

### 2.7 Little Nightmares I–II — Tarsier (2017, 2021, Unreal Engine 4)
- [S] "We wanted to create a rich simplicity in the light and atmosphere. It's a balance between static and dynamic
  lights, volumetric fog, and color grading and DOF." (Unreal developer interview, LN II; page now blocks fetching, quote via
  search). https://www.unrealengine.com/en-US/developer-interviews/how-little-nightmares-ii-plumbs-the-depths-of-adolescent-angst
- [S] The side camera with depth ("dollhouse" perspective, Edge) was a non-negotiable of the first game (Game Developer).
  https://gamedeveloper.com/design/crafting-the-bizarre-off-kilter-gameworld-of-i-little-nightmares-i-
- [D] The proof that a side-on Unreal game can rely on engine volumetric fog plus DOF for depth — but Tarsier's frames are
  mostly interiors; their far vistas are rare and fogged out. Our open hillside cannot hide in fog: it is the subject.

### 2.8 Octopath Traveler I–II — Square Enix / Acquire (2018, 2023, Unreal Engine 4), "HD-2D"
- [S] Backgrounds mostly real 3D, characters 2D; early tests had "not enough depth" and were "uninteresting", the next
  went too far in resolution and saturation (Famitsu via Siliconera); travel uses a fixed camera; the sequel's main visual
  step was dynamic day and night lighting (Unreal developer interviews).
  https://www.unrealengine.com/en-US/spotlights/octopath-traveler-s-hd-2d-art-style-and-story-make-for-a-jrpg-dream-come-true ·
  https://www.unrealengine.com/developer-interviews/octopath-traveler-ii-builds-a-bigger-bolder-world-in-its-stunning-hd-2d-style
- [D] The strong depth-of-field "diorama" read is exactly what our TECH_SPEC retired (miniature look). The lesson we keep:
  saturation and resolution in the far layers *reduce* depth; restraint there is what makes the near read as near.

### 2.9 Rayman Origins / Legends — Ubisoft Montpellier, UbiArt Framework (2011, 2013)
- [S] Levels built from scanned or digital paintings placed in layers, scalable without loss at 1080p/60 by a few artists
  (Wikipedia, Giant Bomb, GDC talk on the design process). https://en.wikipedia.org/wiki/UbiArt_Framework ·
  https://gdcvault.com/play/1020398/
- [D] Proof that a painting pipeline can be the engine content itself; but cartoon register, so for us only the workflow
  lesson (art made once, reused at many scales and depths) applies.

### 2.10 Cuphead — Studio MDHR (2017)
- [S] All backgrounds are watercolour paintings; some levels used physical hand-built models, painted, lit and
  photographed (CGMagazine interview with Maja Moldenhauer).
  https://www.cgmagonline.com/interviews/cuphead-artist-producer-maja-moldenhauer-studio-mdhr-interview
- [D] The texture of the medium (paper grain, pigment pooling) is what makes painted backdrops read as art rather than as
  "rendered far geometry". Our equivalent: a controlled painterly treatment on far plates only (§4.3), never on the play.

### 2.11 Journey — thatgamecompany (2012) — the landmark seen from everywhere
- [S] The mountain with its beam of light at the summit is visible from most of the journey and is the goal.
  https://en.wikipedia.org/wiki/Journey_(2012_video_game)
- [D] A landmark works when it is (a) one object, unique in silhouette, (b) placed so its *bearing* is consistent from
  every place, (c) lit or marked so it reads at every hour. Firewatch's lookouts and smoke column do the same job.

### 2.12 Ghost of Tsushima / Ghost of Yōtei — Sucker Punch (2020, 2025)
- [S] Art director Jason Connell: "How can colour or atmosphere tell a story before the words are even written?"; the
  team named constant motion in the background (wind, after Kurosawa) as a key feature (Flicks). For Yōtei, a 2026 GDC
  session describes pulling the camera back to show distant scenery more broadly and tuning air and weather for it
  (4Gamer report, Japanese). https://www.flicks.com.au/features/how-the-hit-ps4-game-ghost-of-tsushima-was-influenced-by-kurosawa-and-samurai-cinema/ ·
  https://www.4gamer.net/games/840/G084044/20260310041/
- [D] **The far layers must move**: wind in the cypresses and olives, smoke, cloud shadows, birds, sea glitter. A still
  backdrop behind a living street is the first giveaway of "painted flat".

### 2.13 The sky in a modern engine — Epic (Hillaire 2020), Frostbite (2016), Guerrilla (2015)
- [S] Unreal's Sky Atmosphere (Hillaire, "A Scalable and Production Ready Sky and Atmosphere Rendering Technique",
  EGSR 2020): physically based sky from LUTs, multiple scattering approximated so composition can change at runtime
  without heavy LUT updates. https://diglib.eg.org/handle/10.1111/cgf14050 ·
  https://blog.selfshadow.com/publications/s2020-shading-course/hillaire/s2020_pbs_hillaire_slides.pdf
- [S] UE docs: units in km; aerial perspective is applied to opaque and transparent meshes from a camera-frustum LUT
  (96 km default length, start depth default 100 m); "Aerial Perspective View Distance Scale" thickens haze; the sky's
  Mie term is itself a height fog and can feed Exponential Height Fog (project setting "Support Sky Atmosphere Affecting
  Height Fog"; set the fog's own inscattering colours to black to let the atmosphere drive it); two atmosphere lights
  (index 0 sun, 1 moon; multi-scattering only for the first); the sky is "optimized for scenes that are on ground level".
  https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine
- [S] UE Volumetric Cloud: ray-marched volume; default mode traces at quarter resolution, reconstructs at half; real-time
  sky-light capture time-sliced over 9 frames; Beer shadow maps cheaper than ray-marched shadows; cinematic settings
  `r.VolumetricRenderTarget 0`. https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-in-unreal-engine
- [S] Exponential Height Fog has a second fog layer (own density, falloff, height offset); Volumetric Fog replaces the fog
  inscattering inside its View Distance and cannot be blended exactly with the non-physical exponential fog beyond it.
  https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine ·
  https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine
- [S] Background reading on clouds: Schneider & Vos, "The Real-time Volumetric Cloudscapes of Horizon Zero Dawn"
  (SIGGRAPH 2015 Advances); Hillaire, "Physically Based Sky, Atmosphere and Cloud Rendering in Frostbite" (2016).
  https://media.contentapi.ea.com/content/dam/eacom/frostbite/files/s2016_pbs_frostbite_sky_clouds.pdf
- [S] Streaming Virtual Textures split large textures into fixed tiles (default 128 texels) for a low, steady memory
  footprint. https://dev.epicgames.com/documentation/unreal-engine/streaming-virtual-texturing-in-unreal-engine

### 2.14 Shadows from a moving sun on a fixed picture — horizon mapping (Nelson Max, 1988)
- [S] N. Max, "Horizon mapping: shadows for bump-mapped surfaces", *The Visual Computer* 4(2), 1988: per-texel horizon
  angles let a fixed surface cast correct self-shadows for any light direction.
- [D] Our sun moves along one known daily path (one date, latitude 38.5° N), so the horizon map collapses to **two
  numbers per pixel: the hour the sun reaches it and the hour it leaves**. That is the basis of the relightable plate (§4.2).

---

## 3. What the masters do, across the works

**3.1 How many layers.** [S] Multiplane up to 7; Ori 6 parallax layers. [D] For us: 4–5 painted *value shapes* behind
the mid-ground (§4.6d) plus sky; more than that turns into noise at 18 %-figure scale.

**3.2 How layers separate.** [S/D] In order of strength: **value** (each farther layer lighter by day, the far land
darker-but-flatter than the sky by night), **edge softness** (by the painter's hand first, the lens second: our f/1.4
gives only 5–7 px of far blur, TECH_SPEC §8), **hue** (toward the sky's hour colour), **chroma** (falls with distance;
Octopath's lesson), **detail density** (Firewatch: more stylised farther). Fog does the first four together if it is
authored with colour per distance.

**3.3 Real vs card.** [S] Lana: 3D ground with painted textures, sprite foliage; Silksong: layered planes in 3D;
Octopath: real 3D with 2D figures; Playdead: real 3D with authored light. [D] The common line: **geometry where parallax
inside the layer is visible (z ≤ ~60 m for us: ≥ 4 % speed difference between a thing's front and back), pictures beyond.**

**3.4 Parallax speed.** [D] In a perspective camera the speed is not chosen: it is 21/D. Games that "tune" factors do it
because they are orthographic or fake distances. **Put every card at its true distance and the parallax, the fog, the
DOF and the aerial perspective are all correct by construction.** The only free choice is the camera (zone distance,
height, FOV).

**3.5 Time of day and story.** [S] Octopath II: dynamic day/night as the main visual step; Alto's Odyssey: palettes
change through the day (MacStories review). [D] The great games change the *colour of the air* and the *direction of the
light across the land* — the far layers carry the hour more strongly than the near ones, which also carry their own
practicals. In our premise the vista carries the SKY's hour so that a small pool of another hour reads against it
(BLIND_ROUND1: a pool reads only against the opposite half of the day).

**3.6 Leading the eye.** [S] Ori: greyscale value checks; Lana: framed stage. [D] The vista's lines (ridges, terrace
walls, the road's zigzag, cypress verticals) point to the play's meaning; its brightest patch is never behind a pool;
its highest contrast is never at the frame edge.

**3.7 Avoiding "theatre flats".** [S] The look is exposed when the camera turns (Carnholt, Silksong). [D] Even with a
fixed direction, flats show when: edges are straight and parallel; layers do not overlap; every layer has the same
haze; nothing moves; light does not continue across layers (a cloud shadow that stops at a card's edge); the base of a
far layer meets the ground of the next with a sliding seam. Remedies: projected relief, overlap, haze graded inside
each layer (valley haze at the foot, clearer crest), motion, shared light.

**3.8 The landmark.** [S] Journey's mountain. [D] Built once as real geometry, unique silhouette, lit by its own
practical at night (Saatli's tower dial), never duplicated in a plate.

---

## 4. The technique for our pipeline (Unreal Engine 5, fixed-direction side camera)

### 4.1 Sky: live, not baked [D/P]
- The player turns the sky's hour with the astrolabe (MECHANIC, "Turn the sky"; bindings smooth over 0.6 s). A baked sky
  dome would need every hour; a live **Sky Atmosphere** gives every hour from the sun direction the core already computes.
- Units: our stylised lux (sun 10 lux at noon) is fine; atmosphere radiance is linear in the light's illuminance — set
  exposure for the stylised range (manual exposure, §4.6), not real 100 000 lux.
- Stars and moon from `pipeline/sky` (real positions for the date and 38.5° N), drawn in a custom sky material (Is Sky)
  as point sprites with magnitudes and B−V colours, **no DOF** (TECH_SPEC §8). Moon = directional light index 1 + a
  disc with the true phase and libration-free texture.
- Clouds: **painted, directional cloud cards** at 2–8 km with slow flow and live lighting from a normal + thickness
  map, as the default; UE Volumetric Cloud only for set pieces once profiled on the 3090. [D] Volumetric clouds are
  ray-marched at quarter resolution with temporal reconstruction, i.e. a cost and a ghosting risk we cannot test here.
- Dither every sky and fog gradient (TPDF ≈ 2 LSB at output) and store sky-plate textures as BC6H (HDR), never 8-bit.

### 4.2 Far layers: relightable plates, not one picture per hour [P]
Bake each far layer once (Blender, Cycles CPU, small passes) as channels, and light it live in the material:
- **A** albedo with ambient occlusion baked in (BC7, sRGB) — may be **over-painted** for the painterly read;
- **N** normal relative to the camera (BC5) for N·L of the live sun and moon;
- **T** sun-time map (BC5, two channels): local hour the sun reaches the pixel and the hour it leaves it, over the
  daylight window 06:00–19:00 (8 bits → 3 min resolution); shadow = smoothstep over ±4 min (the sun's 0.53° plus haze).
  Computed in numpy/scipy by ray-marching the terrain heightfield along the real solar path — cheap, no Cycles needed;
- **W** window and lamp IDs (R8): each light has an "on" hour and "off" hour from the town's households, so windows come on
  one by one as the sky turns (§4.6d), and a slot for the bulb or flame colour (a bulb hums, a flame flickers);
- **Z** linear depth (R16) inside the card, for in-layer haze grading and for the previz to reproduce the engine fog.
Material: `L = A·(sky_fill(hour)·AO) + A·sun_col(hour)·max(N·S,0)·sun_vis(T,hour) + A·moon term + W·emission(hour)`,
then fog by the engine. sky_fill and sun_col come from the same sky model as the dome, so land and sky cannot disagree.
- On top, **4–6 art keys per day** (night, pre-dawn seam, dawn, noon, dusk seam, evening): a per-layer grade (lift,
  tint, haze density, a painted overlay of glints and cloud shadows) interpolated by hour. This is where the painter's
  hand on the great hours lives; the physics carries the continuity between them.
- Fallback if this proves too heavy: beauty plates baked every 60 min by day and every 15–20 min inside 90 min of sunrise
  and sunset (≈ 22–26 per day), crossfaded. [D] Crossfading plates *ghosts long shadows* at low sun; avoid if possible.

### 4.3 Relief, not flats [P]
Each plate is projected from the zone's default camera onto a coarse relief mesh of the real land (terrain heightfield
decimated to ~2–5 k triangles per layer, buildings as boxes), at true distance. Projection error stays sub-pixel while the
camera stays within its zone (look-ahead 1.6 m, follow, jumps); test at the zone's extremes. Edges of every layer are
broken (roofline, olive canopy, cypress), never a straight cut.

### 4.4 Mid-ground stays geometry [P]
z 8–60 m (speed 0.72–0.26): real meshes (code-built rows, Tripo details at reduced texture), lit by Lumen with real
window lights, so the near town's light, shadow and parallax match the street exactly. The tower is here or at the near
edge of far, always real.

### 4.5 Fog and haze [D/P]
- One fog system for land and sky: Sky Atmosphere aerial perspective + Exponential Height Fog driven by it (inscattering
  colours black), with the **second fog layer** as the valley/sea haze lying low over the plain; volumetric fog only within
  ~60 m (the street's beams and lantern halos).
- Plates are baked **without** atmosphere (the engine adds it to opaque meshes; baking it in would double it). The previz
  reproduces the engine's formula on the Z channel so Blender and Unreal agree.
- Haze inside a layer is graded by its own depth and height: the foot of each far layer is hazier than its crest — the
  single strongest anti-flat cue.

### 4.6 HDR and exposure [D/P]
- Manual exposure, set by the core per sky hour (smoothed with the sky), never eye adaptation: auto-exposure would brighten
  the night vista and erase the window constellation and the pools (ART_DIRECTION §5.4 targets are on the final frame).
- Far windows 3–12 nits (ART §5.3) are emissive in plates; sky and sun glow are the only things allowed to clip.
- Opaque or masked materials only for cards (dithered masked edges + TSR) so they write depth and velocity: translucent
  cards break DOF, TSR and fog ordering. [D] from Unreal's deferred pipeline; to be confirmed on the PC.

### 4.7 Texture sizes and streaming [P]
Card width = (visible width at its depth + the zone's camera travel) × 1.2 margin; density = 2160p px/m (4K-safe).
Use Streaming Virtual Textures for anything over 4K; at most two art keys resident per layer.

### 4.8 What breaks under a moving camera [D]
Cards at false distances (parallax and fog mismatch with neighbours); projected plates outside their zone (stretching);
1-px far detail (shimmer under subpixel motion: keep far detail ≥ 2 px at 1080p and mip the plates); translucent cards
(TSR ghosts, no DOF); seams where a card meets the next layer's ground (hide behind ridges, walls, canopies); crossfaded
shadows (double shadows); volumetric fog view distance (under-sampling artefacts, [S] UE docs); a still backdrop.

---

## 5. Recommended layer stack for a Saatli vista [P]

Speeds are for our default camera; px at 2160p; "travel" assumes a 60 m camera zone (scale up for longer streets).

| # | layer | z (m) | built as | speed | px/m | plate size (per channel) | moves |
|---|---|---|---|---|---|---|---|
| 0 | framers | −7 … −1.5 | geometry, defocused 9–29 px | 1.08–1.5 | — | — | leaves, wire, laundry |
| 1 | play | −1.5 … 1.5 | geometry | 1.0 | 235 | — | everything |
| 2 | near | 1.5 … 8 | geometry (façades) | 0.93–0.72 | 170–220 | — | shutters, smoke, cats |
| 3 | mid: lower/upper town | 8 … 60 | geometry, Lumen, real window lights; tower | 0.72–0.26 | 61–170 | — | smoke, people at windows |
| 4 | far-near: town edge, terraces, cemetery cypresses | 60 … 250 | relightable plate on relief | 0.26–0.08 | 18–61 | 8192 × 4096 | cypress sway, smoke, birds |
| 5 | far land: olive slopes, ridge / the plain | 250 … 2 000 | relightable plate on relief | 0.08–0.01 | 2.4–18 | 8192 × 2048 | cloud shadows (shared) |
| 6 | sea and island | 5 … 40 km | plate (strip) + live sea glitter | ≤ 0.004 | ≤ 0.5 | 4096 × 1024 (BC6H) | glitter road at low sun |
| 7 | clouds | 2 … 8 km | painted cloud cards, flow, live light | ~0.005 | — | 4096 × 2048 | drift with one wind |
| 8 | sky | ∞ | Sky Atmosphere + true stars and moon (no DOF) | 0 | — | star sprites | rotates with the hour |

Pictures per vista: layers 4–6 each = 1 set of channels (A, N, T, W, Z) + 4–6 art keys per day; **no new bake per hour**.
Fallback (beauty plates): ≈ 24 per layer per day. Memory per relightable layer ≈ 130–170 MB with mips before SVT; resident
far less.

Direction [D]: the Aegean coast faces west. A downhill (+Z = west) view puts the sunset (azimuth ≈ 250° in late October)
and its glitter road in the frame and lets the hill's morning shadow retreat across the plain toward the town; an uphill
(+Z = east) view gets backlit ridge at dawn and golden raking light on the town at evening. Noon sun ≈ 38° high
(declination ≈ −13°) — short shadows, the hour that most needs cloud and haze to stay a painting.

For those who look [S, to be checked by `pipeline/sky`]: a **total lunar eclipse** occurred on 28 October 2004, greatest at
03:04 UT (≈ 06:04 local summer time; Turkey left summer time on 31 October 2004), visible from Europe — a red moon low
over the Aegean before dawn, if the story's date allows. https://eclipse.gsfc.nasa.gov/LEmono/TLE2004Oct28/TLE2004Oct28.html

---

## 6. Rules for our vistas

1. Every card sits at its true distance; no parallax factor is set by hand anywhere (check: card z in the scene file
   equals its land position).
2. Behind the mid-ground, 4–5 value shapes plus sky; at 64 × 36 px the frame separates into them (thumbnail test).
3. Each far layer is lighter (by day) or flatter (by night) than the one in front: ΔL ≥ 0.04 between adjacent far
   layers on the final frame.
4. Chroma falls with distance: no far-layer pixel exceeds the near layer's C, except sky, sun glow and practicals.
5. Geometry up to z = 60 m; relightable plates on relief beyond; sky live. No flat quad without relief beyond z = 60.
6. No straight, horizontal layer edge longer than 5 % of the frame width.
7. Every layer overlaps the next; no seam where two layers meet on open ground is visible at the zone's camera extremes.
8. Haze within a layer is graded: the foot of each far layer is hazier than its crest.
9. Each scene is designed as "closed" (uphill: façades and land, sky ≤ 20 %) or "open" (downhill or across the valley:
   skyline within 35–55 % from the top, sky ≥ 40 %); Saatli alternates them; the skyline position is computed, not guessed.
10. The vista states the SKY's hour by a large signal (terminator on the land, sea value, window constellation, cloud
    colour) readable at thumbnail without the street.
11. Land and sky take their light from the same sun, moon and sky model; a frame whose land and sky disagree is rejected.
12. Shadows on far land move continuously with the sky's hour (sun-time map); no crossfaded double shadows.
13. Far windows come on one by one from the households' hours; they are a drawn constellation (named groups), 3–12 nits.
14. The vista's brightest patch is never within 10 % of the frame width behind a flame's pool, and never at the frame edge.
15. Lale keeps ΔL ≥ 0.12 against whatever vista is behind her at every hour (measured along her path).
16. The tower exists once, as real geometry, in silhouette above all; its dial is lit at night.
17. At least three things move in every far view (trees, smoke, birds, cloud shadow, sea glitter), all with one wind.
18. Far detail is ≥ 2 px at 1080p; nothing finer is painted (no shimmer when the camera moves).
19. Plates are baked without atmosphere; the engine (and the previz with the same formula) adds it.
20. Stars and moon are the true ones for the date, hour and 38.5° N, drawn without DOF; gradients are dithered (TPDF 2 LSB).
21. Exposure is manual and set per sky hour by the core; no eye adaptation in play.
22. Each scene document names: its vista, its layers (with z), its open/closed type, its far secret and its far mover.

---

## 7. What I could not find
- The content of the GDC talks themselves (INSIDE rendering 2016; "The Art of Ori and the Will of the Wisps"; "The Art of
  Firewatch"): only listings and press summaries were reachable; no layer counts, fog curves or distances from them.
- Any primary statement of Ori's per-layer distances, Hollow Knight's layer depths or Planet of Lana's layer count.
- Tarsier's and Octopath's full Unreal interview texts (the pages return 403 to fetching; quotes are via search snippets).
- Measured costs of Unreal Volumetric Cloud and Sky Atmosphere on an RTX 3090 at 1440p/4K, and of Streaming Virtual
  Textures for 8K plates: must be profiled on the owner's PC.
- A documented technique for time-of-day relighting of painted backdrops in a shipped 2.5D game; §4.2 is my proposal,
  built on horizon mapping and film compositing practice, and needs a look-dev test in Blender first.
- Alto's Odyssey's day-cycle implementation (no developer source found), Trine 4's backdrop construction, GRIS's layers.
- Whether Unreal lets an opaque material opt out of sky-atmosphere aerial perspective (assumed no; hence rule 19).
