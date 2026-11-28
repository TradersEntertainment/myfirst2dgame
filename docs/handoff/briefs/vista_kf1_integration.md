# Brief: KF1 takes study (a) as its backdrop

**Sahip için (TR):** İlk karenin (KF1, "05:17, dedenin feneri") arkasındaki manzara artık manzara ekibinin
çalışmasından gelecek: aynı kasaba, aynı gece (29 Ekim 2004, 05:17, ay batıda), aynı hava ve ışık kanunu. Kule,
meydan ve sokak KF1'in kendi modelleri olarak kalır; 90 metreden ötesi (mahalle, tepe, mezarlık, ova, koy, burun,
gök) manzara katmanlarından gelir. Sizin bir şey yapmanız gerekmiyor.

From the environment art director (vista round, 2026-11-28) to the artist who owns KF1
(`pipeline/previz/kf1/`, `previews/kf1/`, brief `kf1_round2.md`). Binding: `docs/design/VISTAS.md` (§1, §3 B,
§6), `docs/design/LOOK_FRAME_BRIEF.md`, `docs/TECH_SPEC.md` §3/§7/§8.

## 1. What you get, and what stays yours
- **Yours, unchanged:** everything nearer than **90 m** from Frame B's camera — the tower (its dial at 5:17), the
  square's far edge and rail, the street row, the workshop, the lantern, Lale, the neighbour, Lokum, the cat.
  These are level geometry (VISTAS §6.1).
- **From the vista package:** the quarter across the ravine (90–470 m), the knoll and the flank with the
  cemetery's cypresses and the fresh grave (470–1 600 m), the plain and the bay through the gap (1.6–8.5 km),
  the cape (8.5–60 km), the sea, the sky with its moonlit cirrus, the far lights (sahur windows, sodium string,
  the minaret's ring, a car, seven lamp boats), the Republic Day flags and the sahur smoke.
- **Replaced:** KF1's `sat_far_quarter` and `sat_far_sea` (and any painted far card). Do not draw both: a landmark
  must never exist twice (VISTAS §6.3).

## 2. How to make the backdrop for Frame B
The scene file is `pipeline/vista/studies/kf1_frameB.vista.json`: study (a)'s world, air, paint and calendar,
with **Frame B's own camera** (W (2.2, −43.6, 161.2), yaw 0°, pitch 8°, vfov 22°, 2.39:1 — `LOOK_FRAME_BRIEF` §5:
S (104.8, 1.2, −34.0) → (104.8, 6.0, 0); W.x = S.x − 102.6, W.y = S.z − 9.6, h = S.y + 160) and only the layers
beyond 90 m. Study (a)'s own picture (`previews/vistas/study_a_0517.jpg`) is the **poster B′** from a crane; it
shows the look, not your framing. Run, one render at a time, `nice -n 10`, 2 threads:

```
cd pipeline
nice -n 10 /opt/sunturn/venv/bin/python -m vista.run build  vista/studies/kf1_frameB.vista.json --width 1920 --samples 16
nice -n 10 /opt/sunturn/venv/bin/python -m vista.run export vista/studies/kf1_frameB.vista.json --width 1920 \
      --out /tmp/sunturn-vistas/kf1_frameB
```
`export` writes every layer as a straight-alpha sRGB PNG (`sky`, `L8_sea`, `L7_cape`, `L6_plain_bay`,
`L5_knoll_flank`, `L4_quarter`), the composite `backdrop.png` and `export.json`. Build ≈ 6 min at 1920 on this
machine. If your frame size differs, set `--width` to it (the height follows 2.39:1).

## 3. How to put it behind your frame (a still: exact, no parallax needed)
1. Use the layers as **camera-mapped backplates** at their true distance (or the single `backdrop.png` as the
   world background behind everything at > 90 m). Because Frame B is a still from the same camera, the
   projection is exact; do not scale, tilt or move them.
2. **Match the light, not the picture.** Your street is lit by the same moon: 99 % waning, 40° high at az 262°
   (behind-left), 0.15–0.25 lux; the far shadows point away-right. Keep your stars from `pipeline/sky` for
   2004-10-29 02:17 UT: very few (limiting magnitude ≈ 3.5 under this moon), none brighter than mag 2.2 below 20°
   in the north. The pastırma haze is lit warm from below over the bay (C ≤ 0.035).
3. **Values in your displayed frame** (OKLab L, your exposure): sky top 0.24–0.27; the quarter 0.17–0.26 in two
   steps (moonlit faces / the rest); the bay one step lighter than the land (≈ 0.30); the knoll's cypresses the
   darkest far shape. Grade the backplate to these numbers in your frame, not to its own file.
4. **P14 against your play:** the honey pool's wall ≥ 0.12 lighter than the vista behind it (the study measured
   0.74 against 0.28 — keep that margin); the vista's brightest patch ≥ 10 % of width from the pool and not at
   the frame edge; the vista's local contrast in the play band ≤ 60 % of the street's.
5. **Depth of field.** Your camera is f/1.4, focus 21 m: everything in the backdrop blurs ≈ 6–7 px at 1920.
   Blur the backplate layers by that disc (`python -m vista.deliver a --dof 1.4` shows what it does to the
   poster) **but keep the far lights sharp**: windows, boats, the ring, the car and the stars are drawn after
   the blur as ≥ 2 px points (they are After-DOF sprites in the engine, VISTAS §6.5).
6. **The tower is yours and must read 5:17.** The vista study lit its dial as pale enamel catching the moon
   (L 0.35–0.45, the lightest object on the land) with a thin cold edge on the moon-side arris; do the same on
   your tower so the poster and the frame agree. Hour hand short and broad toward the 5, minute hand long and
   thin on the 17th minute mark.

## 4. Gates (the backdrop is not done until these pass)
- The frame passes VISTAS P1 (a 4-value notan you draw first; IoU ≥ 0.7 at 96 px), P3, P8b (no tangents: the
  tower's top must not touch the quarter's skyline or the frame edge; the minaret clear of the tower), P14 and
  P18 (the fresh grave findable in a 1:1 crop: dark turned earth and a pale wooden marker in a moonlit gap
  between cypresses).
- The calendar of 29 Oct is present (the scene file's `calendar`): pastırma haze, flags, the moon, the sahur
  constellation, the minaret's ring lit, seven lamp boats, the grave, the sahur smoke, a car in the gap, the press
  dark.
- Three fresh viewers at the game camera's size: the night reads as night (not day-for-night), and someone
  names "the clock tower says 5:17" without being asked about it.

## 5. What not to do
Do not paint over the plates' values to make the town brighter; do not add a second moon, a Milky Way or an
even field of stars; do not put the minaret in two layers; do not let the backdrop's windows outshine the
lantern; do not use the poster B′ picture as your backplate (its camera is 12.5 m higher).
