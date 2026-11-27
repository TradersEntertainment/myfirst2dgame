# sky — gerçek gökyüzü aracı / the true sky tool

**Türkçe özet.** Bu paket, herhangi bir tarih, yerel saat ve konum için gökyüzünü gerçeğe uygun
hesaplar ve çizer: Güneş ve Ay'ın yeri (Ay'ın evresi, aydınlık kenarının yönü, görünür çapı, tutulma),
doğuş–batış ve alacakaranlık saatleri, çıplak gözle görülen yıldızlar (Yale Parlak Yıldız Kataloğu,
8404 yıldız), Venüs/Mars/Jüpiter/Satürn, Samanyolu, zodyak ışığı ve fiziksel temelli bir alacakaranlık
ve gece göğü. Çıktılar: tüm gök haritası (eşdikdörtgen ve kubbe), oyun kamerası görünümleri, Blender
için dünya dokusu (.hdr), motor için en parlak yıldızlar tablosu (.json) ve "ne nerede" listesi.
Varsayılan konum 38,5° K, 27,3° D; saat Türkiye'nin o yılki yerel saati (2004: 31 Ekim'e kadar
UTC+3 yaz saati, sonra UTC+2). Sanatçılar için hazır resimler ve liste: `previews/vistas/sky/MOMENTS.md`.

Dependencies: numpy and pillow only (bpy optional, for `outputs.blender_world_setup`). Run from
`pipeline/`:

```
/opt/sunturn/venv/bin/python -m sky.where 2004-10-29 05:17            # what is where (+ day's events)
/opt/sunturn/venv/bin/python -m sky.where 2004-10-29 05:17 --lantern  # eye adapted to a lantern
/opt/sunturn/venv/bin/python -m sky.moments [--quick] [--only KEY..]   # the reference pictures
/opt/sunturn/venv/bin/python -m sky.build_catalog /path/to/ybsc5       # rebuild data/bsc5.csv
/opt/sunturn/venv/bin/python -m unittest tests.test_sky -v             # tests (from pipeline/)
```

From Python:

```python
from sky import render, tonemap, outputs, model
st = render.moment_state('2004-12-07', '05:17')                 # Turkish civil time; or utc_offset_hours=
st = render.moment_state('2004-12-07', '05:17', settings=model.SkySettings(adaptation='lantern'))
res = render.render(st, render.Camera(yaw=180, pitch=-1.91, vfov=24.7, width=1920, height=1080))
res['linear']        # H x W x 3 float32, linear Rec.709, luminance in cd/m2 (nits)  -> np.save
tonemap.to_png(res, 'view.png', state=st)                        # the perceptual picture
outputs.blender_world_image(st, facing_azimuth=180, width=4096, path_hdr='world.hdr')
outputs.blender_world_setup(bpy, 'world.hdr', camera_only=True)  # inside Blender
outputs.save_engine_table('stars.json', st, n=300, facing_azimuth=180)
```

Projections: `Equirect(w)` (azimuth 0 = north at the left edge, south in the middle, zenith at the
top), `Dome(size)` (all-sky chart seen from below: north up, east LEFT), `Camera(yaw, pitch, vfov, w,
h)` (rectilinear; yaw = compass azimuth of the optical axis, pitch = its altitude), and
`outputs.BlenderEquirect(w, facing_azimuth)` (Blender's Environment Texture layout with the game
camera's forward axis, scene +Z = Blender +Y, facing that azimuth).

Directions: ENU (x east, y north, z up), azimuth from north through east. Scene space S of
TECH_SPEC 3 (+X right, +Y up, +Z into the screen) for a camera facing azimuth A0:
`outputs.enu_to_scene(v, A0)`; Unreal = 100·(x, −z, y) for positions (use unit vector × far-layer radius).

## Formulas and their errors (measured, `tests/test_sky.py`)

| Quantity | Method | Measured error vs JPL Horizons (12 dates 1990–2026, 38.5 N 27.3 E) |
|---|---|---|
| Sun alt/az | Meeus ch. 25 (low accuracy) + nutation in longitude, topocentric | max 0.007° (target 0.05°) |
| Moon alt/az | Schlyter's mean orbit of date + 12/5/2 largest perturbation terms, nutation, **topocentric parallax** (WGS84) | max 0.066° (target 0.3°) |
| Moon illuminated fraction, diameter | phase angle from Sun–Moon geometry; 2·asin(R/Δ_topo) | ≤ 0.55 %, ≤ 3.3″ |
| Venus, Mars, Jupiter, Saturn | Schlyter's elements of date + his Jupiter/Saturn perturbations; magnitudes from his phase laws | max 0.027° |
| Sidereal time | Meeus 12.4 + equation of the equinoxes | — |
| Stars | BSC5 J2000 + proper motion, precession IAU 1976 (Lieske); no nutation/aberration (≤ 0.006°) | Polaris alt = latitude within 1° |
| Refraction | Saemundsson, 1010 hPa, 10 °C | ~0.1° near the horizon, standard |
| Rise/set/twilight | root finding on true altitude; upper limb −(34′ + SD); twilight −6/−12/−18° | ≤ 2 min vs Horizons (sun 13 cases, moon 2) |
| Moon phases 2004 | elongation in ecliptic longitude = 0/180° | ≤ 15 min vs Espenak's table |
| Civil time of Turkey | rules 1986–2016+ written out in `timescale.py` | identical to tzdata 1986–2030 (hourly check) |

ΔT (TT−UT) from the Espenak–Meeus polynomials (2004: 64.6 s).

## The light model (`model.py`, `tonemap.py`)

Everything is computed in **real units** (nits, TECH_SPEC 7). Terms, each with its source:
1. **Night sky** — zenith 21.2 V mag/arcsec² (a rural sky near a small town, 2004, Bortle ≈ 4; a
   pristine sky is 21.8) brightening to the horizon by the Garstang/van Rhijn law of Krisciunas &
   Schaefer 1991; plus a faint generic town glow along the horizon. Optional light domes per azimuth.
2. **Twilight** — the zenith luminance follows the sun's altitude through a table fitted to measured
   twilight illuminance (≈ 500 lx at sunset, 3 lx at −6°, 0.008 lx at −12°, night at −18°); a glow
   centred on the sun's azimuth whose width and height shrink as the sun sinks (the twilight arch:
   ~25° high at sunset, ~4° at −12°) and whose colour goes from yellow to orange to a low red band
   while the zenith turns deep blue (ozone); opposite the sun, for sun +2…−8°, the Earth's shadow
   (blue-grey band whose top rises ≈ 1.1 × the sun's depression) and the pink anti-twilight arch above it.
3. **Moonlight in the air** — Krisciunas & Schaefer 1991 (eq. 15–21), phase and airmass dependent.
4. **Milky Way** — procedural band in galactic coordinates: brightness profile along l
   (Sagittarius–Scutum ≈ 20.5, Cygnus ≈ 21, anticentre ≈ 22.5 mag/arcsec²), width per l, the bulge
   below the plane, the Great Rift as dark lanes from Cygnus to Ophiuchus, deterministic noise for
   the star clouds. Faint by design: a fraction of the night sky, never a poster.
5. **Zodiacal light** — Leinert et al. 1998 table (rounded), excess over the mean: the cone along the
   ecliptic in the east before autumn dawns.
6. **Extinction** k = 0.17/0.25/0.40 mag per airmass (R/G/B; V 0.25, humid coastal autumn) on all
   light from beyond the air: stars redden and fade near the horizon, the moon turns amber.

**Stars**: catalogue V + extinction; visible if brighter than the naked-eye limiting magnitude
(Schaefer 1990, two-branch Hecht/Blackwell threshold: night and day vision) computed from the sky brightness *at
that point* — so stars fade in through twilight, thin out around the moon and near the horizon.
Two eyes (an ordinary attentive person: Schaefer's trained-observer thresholds − 0.3 mag): `dark`
(dark-adapted: NELM ≈ 5.9 at the zenith on a moonless night, ≈ 4.1 under the full moon of 29 Oct 2004) and `lantern` (adapted to a lantern-lit street, background 0.5 nits: NELM ≈ 3.2); in civil twilight ≈ 2.1, so the first bright stars and planets appear as they do.
In the linear output each star is a Gaussian point integrated over the pixels whose **sum equals its
illuminance** (2.512× per magnitude, tested); colour from B−V → black-body temperature (Ballesteros)
→ CIE 1931 (Wyman–Sloan–Shirley fit) → sRGB, white-balanced on a sun-like star and pulled 45 % toward
white (the eye sees star colour faintly). No spikes, no crosses, no flares.

**Moon**: a sphere lit from the true direction of the sun (phase and bright-limb orientation follow
from geometry, tested against the position angle formula), Lommel–Seeliger reflectance, an albedo
map of the major maria and bright rayed craters at their approximate selenographic positions
(no libration), brightness normalised to the magnitude law V = −12.73 + 0.026|i| + 4·10⁻⁹ i⁴,
earthshine ≈ 1.2·10⁻⁴ × Lambert phase of the Earth, the Danjon limit (no crescent within 7° of the
sun), and the Earth's umbra and penumbra (Meeus ch. 54) with a deep-red umbral light.

**Picture (PNG)**: a log tone curve around the adaptation luminance (night stays dark — display value
0.10 at a moonless sky — dusk bright), colour fading to a blue-grey at scotopic levels (Purkinje),
saturation × 0.85; stars redrawn perceptually: amplitude 1.2 × the sky at the limit, 10^(0.32 Δm)
above it; the eye's veiling glare around the moon (Stiles–Holladay, 1.5·E/θ²). The `.npy` is the
physical one; the PNG is how a person standing there would describe it.

## Catalogue and licence

`data/bsc5.csv`: **Yale Bright Star Catalogue, 5th Revised Edition** (Hoffleit & Warren 1991;
NASA Astronomical Data Center / CDS catalogue V/50), ASCII edition from the Smithsonian Astrophysical
Observatory, `http://tdc-www.harvard.edu/catalogs/ybsc5.gz` (fetched 2026-11-27). Kept: 8404 stars with
V ≤ 6.5; columns HR, Bayer/Flamsteed designation, J2000 RA/Dec, proper motion, V, B−V, spectral class
(2 chars). Licence: the BSC5 is a public-domain-style scientific catalogue produced with NASA support
and distributed by NASA ADC, CDS and SAO without restriction on reuse; no licence file accompanies it.
Credit line used here: "Yale Bright Star Catalogue, 5th rev. ed., Hoffleit & Warren (1991), NASA
ADC/CDS V/50". Constellation stick figures (`catalog.py`) and the Turkish constellation names (the
standard Turkish IAU names) are written by hand; proper star names are the IAU/traditional ones.
Moon-phase checks use F. Espenak's table ("Moon Phases Table courtesy of Fred Espenak,
www.Astropixels.com"); position checks use JPL Horizons (NASA/JPL, public).

## Modelled / not modelled

Modelled: sun, moon (phase, orientation, maria, earthshine, eclipses), Venus, Mars, Jupiter, Saturn
(as points with true magnitude and a tint), 8404 stars, Milky Way, zodiacal light, twilight, moonlit
sky, natural night sky, extinction and refraction, limiting magnitude for two eyes, the eye's glare.

Not modelled: Mercury is computed (`ephem.planet_geocentric('mercury', m)`) but not drawn; Uranus,
Neptune, comets, meteors, satellites (in 2004 a few bright satellites and Iridium flares would cross a
dusk sky), aurora (none at 38.5° N), clouds, haze layers, multiple scattering, real city light domes
(Saatli is fictional: give `light_domes` when the map is decided), libration and lunar
topography, the moon's refraction flattening at the horizon, the sky darkening during a lunar eclipse
(the moonlit-sky term ignores the eclipse), stellar scintillation (twinkling: an engine effect),
double stars and variable stars (Mira, Algol drawn at catalogue V), deep-sky objects (the Andromeda
galaxy and the Orion nebula are naked-eye smudges; not drawn). Ground below the horizon is only a dark
placeholder.

## Planets on the reference dates (computed; positions checked against Horizons)

- 28–29 Oct 2004, before dawn: **Venus** (−3.8) rising in the east, alt ≈ 8° at 05:17; **Jupiter**
  (−1.5) just below it, rising; **Saturn** (0.0) high in the SE in Gemini (alt ≈ 65°); Mars below the
  horizon. Venus and Jupiter met (0.55°) on 5 November 2004.
- 12 Nov 2004 06:30: Venus and Jupiter (alt ≈ 26° and 33°, ESE–SE) — clearly visible in the civil
  twilight; Mars (1.7) at 14° in the ESE, lost in the dawn; Saturn high in the WSW.
- 7 Dec 2004 05:17: the crescent moon beside **Jupiter** (SE, alt ≈ 33°) with Spica; **Venus and
  Mars** together, just risen in the ESE (alt ≈ 3°; closest, 1.2°, on 5–6 December); Saturn high in the WSW.
  The moon is 3.5° from Jupiter.
