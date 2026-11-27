# PC round: KF1 in the real engine ("Saatli, 05:17, dedenin feneri")

**Sahip için (TR):** Bu tur, Blender'da kurulan KF1 karesini gerçek motorda göstermek içindir. Bilgisayardaki
yardımcı oturum kabuğa üç küçük şey ekleyecek (kamera seçimi, dosyadan ışıklar, sabit bir gece havası) ve
iki kare çekecek: A (oyun kamerası) ve B (iki saatin göründüğü afiş karesi). Sizin yapmanız gereken bir şey yok;
yalnızca Play'e basmanız gerekirse yardımcı söyleyecek.

From the KF1 artist (2026-11-27). Scene data: `Sunturn/Content/Sunturn/Data/probe_kf1.json` (written by
`pipeline/previz/kf1/make_probe.py` from `pipeline/previz/kf1/scene.json`). Pictures to match:
`previews/kf1/KF1_A.jpg`, `previews/kf1/KF1_B.jpg` (Blender, Cycles). Specification:
`docs/design/LOOK_FRAME_BRIEF.md`. Units: `docs/TECH_SPEC.md` §3, §7, §8.

## 0. What is in the file today, and the shift

- `statics`: every placement of the frame as a static mesh (characters and animals as posed static meshes:
  `chr_lale` posed from `pipeline/assets/chr/poses/lale_kf1.json`, `chr_neighbour` cut to the upper body,
  `cmn_tortoise`, `cmn_street_cat_loaf`). The current loader reads them as they are.
- **Shift: the whole scene is moved by dx = −106.0 m** (scene x 106.15, the workshop door's centre, is probe
  x 0.15), because the probe's built-in figure stands at x = −3 and its built-in lantern post at x = 6. The
  built-in lantern post is moved out of both frames with `"lantern": {"x": 14, "z": 6, "cd": 0}`. The built-in
  figure (x = −3) stands near Lokum (probe x −3.2): hide it for the captures (point 2).
- `roll` in the probe is the negative of scene.json's roll (the probe's roll turns +X toward +Y); the file is
  already converted. Clock hands are statics rolled to 6:47; the aperture disc is rolled to 72° (the sun half
  under the sea).
- The block `kf1` (lights, cameras, atmosphere, grade, runtime materials) is **not read by the current shell**.
- Assets: all ids in `statics` are in `Sunturn/SourceAssets/meshes/{sat,chr,cmn}/` (cinematic profile, validated).
  Import them with the usual setup step before the round.

## 1. What the helper adds to the shell (small, behind the probe file; no core change)

1. **Camera switch** — `-SunturnCam=A|B` (or a `kf1.cameras` key): position, look-at, vertical FOV, sensor width
   64 mm, f/1.4, focus distance from `kf1.cameras.<key>`; Frame B adds a 2.39:1 letterbox (bars 12.8 % of the
   height each). Physical DOF in the CineCamera (`FocusSettings.ManualFocusDistance`, `CurrentAperture`,
   `Filmback.SensorWidth`); verify the property names in `docs/UE_API_FACTS.md` before use (§9.1 of TECH_SPEC).
   S → U: `U = 100·(x, −z, y)`.
2. **No HUD for captures** — `-SunturnNoHud` hides the dial, texts, prompts and the built-in figure / lantern.
3. **Lights from the file** — for each `kf1.lights` entry: `point` → UPointLightComponent at `pos`, colour, intensity
   in candela (`IntensityUnits = Candelas`), `AttenuationRadius = radius·100`, `SourceRadius = source_radius·100`,
   `CastShadows = shadow`, inverse-squared falloff; `spot` (the street lamp) → USpotLightComponent pointing along
   `direction`, outer cone `cone_deg/2`; `sun` with `lux` > 0 (the moon, 0.15 lux, `#B7C3D9`, direction toward
   `toward`) → the directional light at that illuminance. `sky` → the sky light at a fixed intensity tuned so the
   moonlit wall at x 3..4 (probe) reads L 0.24–0.30 (start from the r4_night value). The sun is off (0 lux).
4. **Fixed mood** — `-SunturnHour` is ignored for KF1: sky colours (zenith `#182033`, horizon `#4A4A62`, stars,
   **no dawn seam**), exponential height fog density 0.020, falloff 0.25, inscattering `#2A3550`, start 8 m,
   volumetric fog on with forward scattering 0.3 and albedo `#C8CEDA`; the lantern's volumetric scattering low
   (halo ≤ 0.6 m). Exposure fixed (manual), white balance 5600 K, contrast 1.08, saturation 0.92, bloom 0.35
   threshold 1.0, vignette 0.25, grain 0.05, no chromatic aberration, no lens dirt (`kf1.grade`).
5. **Runtime materials on statics** — the shell scales `emit_*` only for dynamic props today (round 5): for KF1
   set, once at load, the `glass` slot emission of the lantern to honey `#FFB347` 12 nits, Lokum's lantern
   glass lavender `#B4A8F0` 4 nits, the bakery's steamed glass `#F2D2A6` 5 nits, `emit_fire` 45 / 20 nits,
   `emit_bulb` 40, `emit_oven` 10, the far windows 4 (`kf1.runtime_materials`). Glass slots are
   alphaMode BLEND: translucent, no shadow.

## 2. Captures (1920 × 1080, unattended, `-SunturnShot`)

| Shot | Camera | Must show |
|---|---|---|
| `kf1_A` | A | one honey pool on the lime wall under a soot fan; the lantern's pierced cap throwing dots up; the shop clock readable at 6:47 with the sun half in the sea in its window; Lale a dark figure against the lit wall, head up toward the window; Lokum's small lavender light at the left; the bakery window paler and steadier at the left edge; the shuttered window and the cat on the large pot outside the pool in blue; stars above the roofs |
| `kf1_B` | B (letterbox) | the tower's dead face at 5:17 above the roofs and the shop clock under the lantern in one picture; the town stepping up the hill to the right in fog; the minaret on the left; the stars; the street lamp on the right wall |
| `kf1_A_close` | A, FOV 6° on (104.9, 2.2, 1.0) | the clock, the lantern, the window (texture and normal-map check at 1080p) |

Report: the engine's frame mean L and the moonlit-wall L (or just the pictures; the artist measures with
`pipeline/previz/kf1/measure.py` if the EXR or a lossless PNG is supplied), import warnings, fps.

## 3. Known differences to expect (honest)

- The previz halo is a post glow (a Cycles volume was too noisy); the engine's volumetric fog will draw its own.
- The previz fog uses Unreal's units ×2 (the town layers separate); the engine's will be weaker or stronger.
- The neighbour cannot be lit directly by the lantern: a 14 cd flame 0.2 m off the wall, under a capped lantern,
  reaches her window at about 1 lux (the sky's level). Expect her as a pale shape, not a honey-lit face (see
  `pipeline/previz/kf1/REPORT.md`).
- Statics have no emissive control at run time (round 5): point 5 is needed or the lantern glass shows its
  file colour (pale glass, no honey).
