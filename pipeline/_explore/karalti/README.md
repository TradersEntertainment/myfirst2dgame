# pipeline/_explore/karalti — karaltı look-dev (phase 1, revision 2)

**Kısaca:** Karaltı görünüm denemesi. Kodla kurulmuş vekil kişiler (eklem grafiği + yarıçap, Blender deri
değiştiricisi), A-pozunda bir kez kurulup Lale iskeletinin eklem adlarıyla bir iskelete bağlanıyor ve o iskeletle
pozlanıyor: canlı kişi ve karaltısı aynı örgü, aynı kemik. Karaltının farkı yalnızca "çekiş" pozu ve gece örtüsü
(gövdenin kendi ağırlıklarıyla bağlı kabuk + bacakların birleştiği yerden açılan etek + etek ucunda kısa püsküller).
Üç malzeme (kadife, tül, tasvir) ve bir "delik" denetim figürü; oyun kamerasında çizim, maske ve OKLab ölçümü;
kör test sayfaları. Tasarım: `docs/design/character/KARALTI.md`. Sonuçlar: `previews/character/karalti/LOOKDEV_P1.md`.

## Run (from the repository root; one render at a time, niced, 2 threads)

```
P=/opt/sunturn/venv/bin/python; O=previews/character/karalti
nice -n 10 $P pipeline/_explore/karalti/lookdev.py --shot materials --hour 20:00 --scale 1.5 --samples 24 --out $O/p1_malzemeler_2000
nice -n 10 $P pipeline/_explore/karalti/lookdev.py --shot materials --hour 05:17 --scale 1.5 --samples 24 --out $O/p1_malzemeler_0517
nice -n 10 $P pipeline/_explore/karalti/lookdev.py --shot pairs --hour 20:00 --material kadife --scale 1.5 --samples 24 --out $O/p1_ciftler_2000
nice -n 10 $P pipeline/_explore/karalti/lookdev.py --shot lineup --scale 1.5 --out $O/p1_dizi_siluet          # masks only, ~10 s
nice -n 10 $P pipeline/_explore/karalti/lookdev.py --shot rig --out pipeline/_explore/karalti/rig/proxy_rig   # no render
$P pipeline/_explore/karalti/sheets.py                                                                       # blind sheets
```
A 1.5× / 24-sample frame takes 2–2.5 min on the shared machine; `--scale 1 --samples 8` ≈ 35 s for development.
Outputs: `<out>.png`, `<out>_1x.png` (game size, 117 px/m), `<out>_mask(_1x).png` (Cycles emission ids: figures
k/16, lantern glass 13/16, floor 14/16) and `<out>.json`: per figure body L mean / p05 / p95, ring L and ring-wall L
(floor excluded), ΔL and ΔL wall, edge − core, hem tuft pixels, widths above the knee and the ratio to its living
person at the same yaw; the bind and no-feet checks; and a `checks` block (pass/fail with the number).

## What is in it
- **Persons** `RAHMI`, `CEVDET`, `HILMI`, `MELIHA` (households 4, 8, 6, 9): joint graphs with true body radii.
  `Person` builds the mesh once in the A-pose `BIND`, binds it (soft weights by distance to the segments, at most
  3 bones) and `posed_person` poses it by an armature named after the Lale rig (`BONE`). Each build checks Blender's
  deformation against our own linear-blend skinning and that no bone changed length.
- **Poses**: `living_pose`, `pull_pose` (KARALTI.md §2, §6). Arms are solved by two-bone IK to a target (`solve_arm`),
  not posed by angles.
- **Night cloth**: `shell_rest` (offsets by zone, `SHELL`; coat step and bib by `CLOTH`), cut 3 cm inside the bell's
  top in pose space; `bell_geometry` sized from the shell at its top, flaring to the ground, with a tuck ring;
  `inside_bell` = the no-feet check; `hem_cards` = the tufts (cards, not hair).
- **Materials** `karalti_material(kind, band, edge)`: `kadife`, `tul`, `tasvir`, and `delik` (the hole control).
  The velvet edge is an albedo ramp (core → rim by facing), tinted toward the band by `edge`.
- **Rules shown in the render**: no shadow (`visible_shadow = False`); evening fire does not land on the body
  (`fire_does_not_land`: the lamps' light linking excludes it).
- **Street**: lime-wash wall, plinth, cobbles, a sky per hour, the moon, a honey street lamp (half at 05:17), a
  small lavender lantern with an iron cap per figure (one hung behind C), and a shop door for Cevdet in `pairs`.
- `rig/proxy_rig.json`: each person's bones (Lale names), the cloth settings, and the hem / forearm spring chains in
  the Lale rig's `springs` format (named and parented only; not solved here).
- `sheets.py`: the neutral blind sheets and their key (LOOKDEV_P1.md §Blind).

## Limits
Proxies, not the people's models (no heavy man exists yet). The springs are not solved (stills only). The street is
a test wall, not KF1; 05:17 and 20:00 differ only by the sky and the lamp's strength. The hem-tuft meter is crude.
The hole ladder in `sheets.py` remaps body L in 2D, not a re-render. Not tested on Windows.
