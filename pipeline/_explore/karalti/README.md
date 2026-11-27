# pipeline/_explore/karalti — karaltı look-dev (phase 1)

**Kısaca:** Karaltı görünüm denemesi. Kodla kurulmuş vekil bedenler (eklem grafiği + yarıçap, Blender deri
değiştiricisi), aynı iskelet üzerinde "çekiş" pozu ve gece örtüsü (3–4 cm kabuk + dizden aşağı yere yayılan etek
+ kısa lifler); üç malzeme (kadife, tül, tasvir); oyun kamerasında çizim, maske ve OKLab L ölçümü. Tasarım:
`docs/design/character/KARALTI.md`. Sonuçlar: `previews/character/karalti/LOOKDEV_P1.md`.

## Run (from the repository root; one render at a time, niced, 2 threads)

```
nice -n 10 /opt/sunturn/venv/bin/python pipeline/_explore/karalti/lookdev.py --shot materials --hour 20:00 \
    --scale 1.5 --samples 24 --out previews/character/karalti/p1_malzemeler_2000
nice -n 10 /opt/sunturn/venv/bin/python pipeline/_explore/karalti/lookdev.py --shot pairs --hour 20:00 \
    --material kadife --scale 1.5 --samples 24 --out previews/character/karalti/p1_ciftler_2000
```
`--tiny` (480×270, 4 samples) and `--samples 8 --scale 1` are the development sizes (≈ 30 s on a loaded machine).
A 1.5× / 24-sample picture took ≈ 2 min. Outputs: `<out>.png`, `<out>_1x.png` (game size, 117 px/m),
`<out>_mask.png` / `_mask_1x.png` (Cycles emission ids: Workbench needs a GPU context this machine lacks), and
`<out>.json` (per figure: body OKLab L mean / p05 / p95, ring background L, ΔL, height in px).

## What is in the scene
- **Persons** `RAHMI`, `CEVDET`: joint graphs with true body radii (×1.28 to undo the subdivision's shrink).
  Living poses and **pull** poses (`rahmi_pull`, `cevdet_pull`) by FK, with local or world joint rotations.
- **Night cloth**: the posed body offset along its normals by zone (`SHELL`), cut below the knee; a **bell** from
  just above the knee to the ground (1.15 × hip width, pooled 10 cm, folds); hem **fibres** as particle hair
  (4.5 cm, 1.2 mm).
- **Materials** `karalti_material(kind, band, edge)`: `kadife`, `tul`, `tasvir` (KARALTI.md §4).
- **Rules shown in the render**: the karaltı casts no shadow (`visible_shadow = False`), and evening fire does not
  land on its body (`fire_does_not_land`: the lamps' light linking excludes it). The edge colour comes from the
  sheen tint (and in `tasvir` from a bounded emission term that stands in for the engine's core-fed back-light).
- **Street**: lime-wash wall with a plinth, displaced cobbles, a sky dome per hour, the moon, one honey street
  lamp over the street, a lavender lantern (Lokum's reach) behind-left of each figure. Game camera (ART_DIRECTION
  6.1): 21 m, 2.6 m high, looking at 1.9 m, vertical FOV 24.7°, cropped to the band of street the figures stand in.

## Limits
Proxies, not the people's models. No rig, no springs (stills only). The street is a test wall, not KF1. The 05:17
staging is nearly identical to 20:00 (the honey lamp dominates). Not tested on Windows.
