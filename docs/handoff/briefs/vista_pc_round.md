# PC round VP0: the first layered vista in the real engine

**Sahip için (TR):** Bu tur, Blender'da boyanan uzak manzaranın **gerçek motorda** da aynı görünüp görünmediğini
sınar: tek bir katman (kulenin arkasındaki mahalle), KF1'in B karesinde, dört farklı saatte, kamera 30 m sağa-sola
ve 3 m yukarı kaydırılarak. Ölçülecek olan: renk ve değer önizlemedekiyle aynı mı, kenarlarda yırtık var mı, sokak
ışığı bozuluyor mu, bellek ve hız sınırın içinde mi. Sizin yapmanız gereken bir şey yok; yardımcı oturum her şeyi
yapar ve resimleri getirir.

From the environment art director (vista round, 2026-11-28). Binding: `docs/design/VISTAS.md` §6 (the layer
contract) and §6.10 (gates), `docs/TECH_SPEC.md` §3/§7/§8/§9.1, `docs/UE_API_FACTS.md` (verify every property name
before use). Picture to match: the Linux previz of the same layer and hours (made in step 0).

**Until VP0 passes, no further frame-level vista look-dev**: numbers tuned on a previz the engine cannot
reproduce do not carry over.

## 0. Prerequisites on Linux (before the PC round is sent)
The round needs three things that do not exist yet; each is a small package for the Linux side:
1. **The plate, baked for the zone, with its depth mesh.** Study (a)'s world, Frame B's zone: one layer,
   `L4_quarter` (90–470 m), baked as a cylindrical plate from the centre of the square's camera rail at the play
   eye height, covering the play frustum plus ±30 m of travel plus the +3 m case (VISTAS §6.3), at
   **4096 × 2048**. Exported as: `vista_B_L4.glb` (the depth mesh: triangles split at > 3 % depth jumps,
   decimated to ≤ 0.5 px at the extremes; UVs = bake pixel coordinates), and three textures **A** (albedo × AO,
   alpha; painted inputs: Kuwahara on A/AO/N at card resolution), **N** (normal), **H** (horizon elevation at 8
   azimuths over the season's sun and moon band, two RGBA8). Plus `vista_B.vista.json` with the frozen per-key
   constants, the air law's V and k_rgb, the instance list of lights, and the sky table rows for the four hours.
2. **`M_Sunturn_VistaPlate`** in `Sunturn/Content/Python/sunturn_setup/materials.py` (as `M_Sunturn_Glow` was
   built): Unlit, Masked, DitherTemporalAA opacity from A's alpha; inputs as scalar/vector parameters — sun dir,
   sun E rgb, moon dir, moon E rgb, SH9 sky irradiance (9 vectors), exposure EV, the H-map shadow softness
   (0.3°), the air (V, k_rgb, horizon colour per 16 azimuth bins as a 16 × 1 texture), the key's grade
   (gain, lift, saturation, tint per layer). The shell sets them every frame through one dynamic instance.
3. **The previz twin**: the same plate lit by the same constants in `pipeline/vista` (Linux), for the four
   hours below, saved as `previews/vistas/vp0_<hour>_previz.png`, so the PC captures have something exact to
   be compared with.

## 1. What to import (on the PC)
- `vista_B_L4.glb` as a static mesh — **not through the glTF material path**: import the mesh only.
- The three textures with `AssetImportTask` and explicit settings: A → BC7, sRGB on; N → BC5 (Normalmap),
  sRGB off; H → uncompressed (or BC7) linear, sRGB off; mips on; **Virtual Texture Streaming on** for anything
  over 4K. One asset per texture, used once.
- Apply `M_Sunturn_VistaPlate` (a material instance per vista actor).
- On the static mesh component: Cast Shadow **off**; Affect Dynamic Indirect Lighting **off**; Affect Distance
  Field Lighting **off**; Generate Mesh Distance Field **off**; Visible in Ray Tracing **off**; Nanite **off**.

## 2. Where to place it
- One actor at the W origin mapped to UE: `UE = 100·(x_S, −z_S, y_S)` with W.x = S.x − 102.6, W.y = S.z − 9.6,
  h = S.y + 160 (VISTAS §2; KF1's probe shift dx = −106.0 m applies as in `kf1_pc_round.md` §0). The mesh is in W
  metres at its true distance; no scaling, no hand-set parallax.
- **Sky**: keep SkyAtmosphere for this round, driven from the sky table's sun/moon; the plate reads the table
  (not the atmosphere). Record whether the real-time Sky Light capture takes the dome's level (one number).
- **Fog**: ExponentialHeightFog **Fog Cutoff Distance** = 9 000 cm (the vista's 90 m near cut), so the engine's
  fog serves only the street; SkyAtmosphere's **aerial perspective start depth** pushed beyond the street (both
  property names to be verified in `UE_API_FACTS.md`). The plate's own material applies the air law.
- **Exposure**: manual, from the sky table's EV for each hour (no auto-exposure).
- The rest of KF1's scene as in its own PC round (street, tower, lantern), so the leak test (§4.3) is meaningful.

## 3. Captures (1920 × 1080, unattended, `-SunturnShot`, `-SunturnNoHud`)
| shot | camera | sky hour | DOF | fog cutoff |
|---|---|---|---|---|
| `vp0_B_0517` | `-SunturnCam=B` | 29 Oct 05:17 (moon 40° W) | on | on |
| `vp0_B_0517_nodof` | B | 05:17 | **off** | on |
| `vp0_B_0517_nocut` | B | 05:17 | on | **off** |
| `vp0_B_am25` | B | morning, sun +25° | on | on |
| `vp0_B_pm3` | B | evening, sun +3° | on | on |
| `vp0_B_noon` | B | noon | on | on |
| `vp0_B_x-30` / `vp0_B_x+30` | B moved −30 m / +30 m along the street (X) | 05:17 and sun +25° | on | on |
| `vp0_B_y+3` | B moved +3 m up (Y) | 05:17 | on | on |
| `vp0_B_novista` | B, the vista actor hidden | 05:17 and sun +25° | on | on |
Also write `stat streaming` (texture memory of the vista) and `stat gpu` / a GPU capture of the plate material's
cost at 1440p into the round's report.

## 4. Measurements and what counts as failure
1. **Value and colour:** mean OKLab L of the plate's land against the previz twin at the same exposure, per hour —
   **fail if |ΔL| > 0.03**, or hue drift > 10° on the quarter's mean.
2. **Card edges and seams:** at ±30 m and +3 m, any visible card edge, hole, hairline, or stretched band of
   pixels on open ground, any part of the frame where the sky or the engine's sea shows **under** land —
   **fail if any**. Mark them with crops.
3. **Leak into the street:** the street wall's mean L with the vista present minus absent (`vp0_B_novista`) —
   **fail if > 0.005** (Lumen or Sky Light picking up the unlit plate).
4. **Doubled or missing air:** the quarter's contrast at 300 m against exp(−3.912·d/V) (the study's V 15 km) with
   the fog cutoff on and off — **fail if the cutoff-on frame differs from the law by > 25 %** (doubled air shows as a
   flatter, greyer quarter in `_nocut`).
5. **Relighting:** at sun +25° and +3° the quarter's shadows fall where the H map says (compare with the previz
   twin) and move continuously between the two captures if a 30-second scrub is filmed — **fail if the land's
   sunlight pops off at any hour** (the old ±8° bug) or shadows double.
6. **Depth of field:** with DOF on, the windows and other far lights are sharp ≥ 2 px points (After-DOF sprites)
   while the masses blur ≈ 7 px — **fail if lights become bokeh discs or vanish**.
7. **Budget:** texture memory of the vista ≤ 70 MB for this one 4K layer (the 8K budget scales to ≈ 134 MB);
   plate material ≤ 0.6 ms at 1440p — **fail if over**.
8. **No pop** when the hour is turned (the astrolabe): a 10 s capture turning from 05:17 to sun +3° — **fail on any
   visible step**.

## 5. Report
`docs/handoff/reports/vista__vp0.md`: each capture as a thumbnail, each measurement with its number and pass/fail,
the property names actually used (for `UE_API_FACTS.md`), and the three worst crops. If the plate fails (1), (2)
or (5), the next round changes the contract before any more look-dev.
