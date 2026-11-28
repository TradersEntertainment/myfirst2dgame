# Sokak, 3. tur / The street, round 3 (2026-11-28)

**Sahibe özet:** Sokak artık gerçek taş (ıslak taşlarda fenerin parıltısı ışın izlemeyle), arkada gerçek bir dağ
(gurupta zirvesi pembe, eteği mavi gölgede), BAKKAL ve FIRIN tabelaları bizim elimizden. Varış artık gece yarısından
sonraki saat: soluk ışık yok, her şey kapalı, renk yalnızca alevde; fırıncı uyanık (açık kapı, merdivene dökülen ışık).
Kareler: `previews/street/sokak_gurup.jpg`, `sokak_varis.jpg` (2. turunkiler `passes/final2_*.jpg`).

Brief: `docs/handoff/briefs/street_round3.md`. Code: `pipeline/previz/street/` (new `r3.py`). No round 2 kit piece arrived.
Passes: 5 dusk, 8 arrival (960 px, 32 spp, 35-65 s each), one final each; log in `pipeline/previz/street/PROGRESS.md`.

## Items 1-9
1. Lane — DONE. ~6.5k rounded cobbles of uneven size as one mesh in loose wavy rows (7 % sunken), a 2 cm-low gutter
   of dressed stones, the kerb, 1.6k smaller pavement stones, a worn sagging doorstep at his door. Dusk wet (crowns
   0.07 roughness, water-film joints): broken glints by ray tracing. Arrival dewed + a low mist in post (height from the
   depth pass, warm near flames). Wet strip, puddle and painted reflection removed.
2. Land — DONE (tower foot partly). A massif built from vista's noise (`vista.land.fbm`, ridged): spurs and ravines,
   summit ~900 m, falling east. Dusk: a linked sun on the mountain + an invisible earth-shadow wall: rose summit over
   blue flanks. Arrival: a dark mass under the stars. Far town: houses only, tinted per object, no blur (soften 0),
   olive groves gone. Tower: ivy painted out; foot behind a rank-1 roof, but its lower pale arch still shows.
3. Small hours — DONE. Paleness removed; light group "flame" (EXR pass Combined_flame) drives post.flame_colour:
   outside the flames' share saturation 0.1 toward silver (done in post with the flames' own contribution).
   Shut: his shutters, awning wound in, roller down, three chairs tipped against the tea table. Baker: door cut open,
   stair landing built (the stair piece stopped 2 m short), light down the steps, steam lit from below, two trays of
   simit on the terrace wall, loaves on shelves. The figure behind the pane does NOT read (room only 0.46 m deep).
4. Lamps — DONE. Stair-foot lamp: flame mesh + frosted glass + pool at dusk, dark at 05:17; second lamp up the stair dark
   at both; unlit glass catches a cold sheen. Yellow cap greyed. One mercury cobra-head on a concrete pole with wires
   at the right (x 8.3), pale at both hours, its pool 7 m from his lamps.
5. His house — DONE. His rooms dark, closed shutters; neighbours lit (shop, the room and the TV above it, tea-house).
   Shoes (28 cm, toes to the street) on the doorstep in the pool: present, but barely read at 1920.
6. Signs — DONE. BAKKAL (dark green) and FIRIN (dull red) on cream, DejaVu Sans Bold, 22 cm caps, brush edge and
   flaking. Boards kept in `previz/street/signs/` (git). Flaking is too spotty at 1:1.
7. Right third — PARTLY. Olive removed; shop with a bare tube, varied tins/jars/bottles/packets/sacks, crates; a lime
   whitewashed neighbour ends the right edge. At 05:17 the grocer's ground floor is still near-black.
8. Life — PARTLY. Cat (the sitting piece, 45 cm, profile) in the lantern pool; tea glasses at dusk; washing on the
   roof (reads well against the sky); a bicycle against the tea-house (too dark to read).
9. Remove — DONE: loaf cat, pastel boxes, wet black shape, bar puddle.

## Judge (round 2 -> round 3)
Dusk (--day): dead tenths 0 -> 1 (bottom tenth, the dark lane) FAIL; rest 0.132 -> 0.068; detail 0.558 -> 0.603;
light chroma 1.657 -> 1.835; hue band 0.322 PASS; sky 0.538 / wall 0.353 -> 0.332.
Arrival (--night): mean L 0.257 -> 0.257 PASS; p5 0.071 PASS; sky-wall -0.347 -> +0.053 FAIL (the wall region is
now his shut upper storey under the eave); dead 0; rest 0.089 -> 0.059; detail 0.645 -> 0.697; chroma 1.411 -> 2.015.
Squint: four shapes hold in both; lantern first at dusk; at 05:17 lantern and baker's door compete (both warm).

## Weakest left
Dusk: (1) left quarter: tea-house front, bicycle and chairs sink into one dark mass; (2) the tower's pale arch
beside tw_hide and the far town still a soft pink band; (3) bottom tenth of the lane too dark/dead.
Arrival: (1) grocer's ground floor near-black (mercury pool lands on the pavement, not the shop); (2) the baker's
figure missing, the room shallow; (3) the far town too legible/grey for 05:17 and the shoes unreadable.
1:1 quarters: TL tower arch; TR flaked boards / mercury head cut by the edge (dusk); BL doorstep shoes; BR shop.

## Kit round 2 that would help most
env2_clock_tower (ends the arch problem), env2_bread_rack, env2_paving_patch (stone variety), the grocer again and
the shop shelves (a real interior), the sitting cat.

## Render times (CPU, 3 threads, 1920 x 1080, 128 spp)
Dusk 682 s, arrival 191 s (round 2: 554 / 171). Post-only regrades after: arrival exposure 18 -> 15, darker sky.

## For the PC (street_pc_finals.md)
New `r3.py` + light group "flame": post.py reads Combined_flame (missing pass = no colour mask, no failure); the
mountain imports `pipeline/vista/land.py` (on path from pipeline/); clip_end 9000; nothing new to decode.
Signs: no DejaVu on Windows -> r3 reuses `previz/street/signs/*.png`; commit that folder.
