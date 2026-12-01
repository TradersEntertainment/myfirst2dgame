# The rework's content, stage 1 — chapter I (Saatli) and its memory dungeon

**Sahip için:**
1. Bölüm I'de akşam 18:47'de liman sokağında Lokum'la başlıyorsun: fenerleri yakıyor, ışığa üşüşen güveleri ve kemerin altındaki böceği yeniyor, Lokum'un kabuğunu levhaya yollayıp kapıyı açtırıyor, merdivenden balkonlara, oradan damlara çıkıyor, kargayı yenip atılarak boşlukları geçiyorsun; her katta bir gizli niş var.
2. Dedenin Atölyesi'nin kapısından anı zindanına giriyorsun (karanlık altın bir saat makinesinin içi, üç kat): dişliyle yukarı çıkıp boşluğun üstündeki ampullerden seke seke karşıya geçiyor, yaşlı bir güveyi ve muhafızı yeniyorsun; Anı Çanı'nı çalınca Kor Atılması senin oluyor, dışarıda Zaman Köprüsü kuruluyor.
3. Köprüden geçip alçak kemerin altındaki paslı dişleri Kor Atılması'yla aşıyor, saat kulesinin salonunda 05:17'nin Gölge Bekçisi'ni yeniyor, kulenin içinden tırmanıp tepedeki feneri yakınca bölüm bitiyor (bir bot ana yoldan hiç ölmeden 2,3 dakikada bitirdi; keşifle daha uzun).

Brief: `docs/handoff/briefs/rework_content.md` (stage 1). Working copy `/home/user/wt/content` (base `bde3390`). Log:
`content__PROGRESS.md`. Nothing committed by me (the director's snapshots are `d467bf7`, `2165540`, `fa8f613`).
**Note:** snapshot `fa8f613` (22:09) caught `Data/probe_feel.json` while the no-bell variant stood in it for the suite
run; the working copy holds chapter I again (`build.py 1 --check` passes) and the next snapshot carries it.

## What was built

| file | what |
|---|---|
| `tools/levels/build.py` | the builder: `chapters/<id>.json` -> the chapter file's sections, merged in place; `--check` (exit 1 when the file differs), `--report` (lengths, lamps, foes, the spark count), `--bare` (the table of bare places), `--route <file>` (the critical path for the bot), `--no-bell --out <file>` (the variant this copy's lab reads), `--act3-test --out` (scratch) |
| `tools/levels/modules.py` | the modules, each a function of (ctx, name, x0, y0, params): street run, moth lamp square, beetle gate, Lokum plate door, stair up, balcony run, roof run with gaps, forge square, seam house, ember run, keeper's arena, tower climb with the summit lamp; the dungeon's hall (storey A), gallery (B), crown (C); the generic pogo chain over a drop, crow gap, hidden niche, gear-platform climb; house fronts for street balconies |
| `tools/levels/geom.py`, `jsonw.py` | the pieces (collision, kit, statics, stand-ins, the reach records); deterministic JSON (4 decimals, members kept byte for byte) |
| `tools/levels/reach.py` | the reachability check (below); exit 1 on any failure |
| `tools/levels/draft.py` | schematics, frames at the game's camera, a contact sheet |
| `tools/levels/chapters/1.json` | chapter I's description |
| `tools/levels/tests/` | 45 tests (builder 18, modules 17, reach 10 incl. the model against the lab's own arc), 32 s |
| `Sunturn/Content/Sunturn/Data/probe_feel.json` | chapter I, written by the builder (63925 bytes, with the Memory Bell's data) |
| `native/demo/chapter_bot.cpp` | the planner bot that plays a chapter through the real lab (FeelLab, LabPlay) and writes a record |
| `native/demo/test_chapters.cpp` | chapter I reads as the shell reads it, its kit and cards read cleanly, a lab starts on it; the record replays byte for byte to its pinned digest |
| `native/demo/chapter1_record.txt`, `chapter1_route.txt`, `probe_chapter1_stage1.json` | the stage-1 record, the route it follows, the variant it is made on |
| `native/demo/Makefile` | the chapter test target only (see "Edits outside my files") |
| `previews/levels/` | 2 schematics, 4 frames, 1 contact sheet |

**What the builder owns in the chapter file** (stated in its header): `about`, `backdrop`, `statics`, `kit`,
`collision`, `strike`, `regions`, `seams`, `townsperson`, `combat`, and inside `lab` its `strip` and its `combat`
switch; it removes `updrafts`. Everything else is kept byte for byte (version, demo, start_hour, goal_end_hour, texts,
looks, look, chapter, the titles, next_chapter, lab.about, lab.camera). It refuses (nothing written) a backdrop whose
edge the dungeon's view would see, a charm that is not a found charm of that chapter in a niche (or twice, or missing),
and an arena whose `floor_y` is not the floor under it.

## Chapter I as built

Street x 0 - 178.5 m (178.5 m), three storeys: the street (y 0), balconies and roofs (3 - 5.6 m), hidden passages
(8.8 m) and the tower (to 12 m). The dungeon is a region of the same file, x 280 - 345 (65 m), 14.5 m high.

| act | module | x | what she meets |
|---|---|---|---|
| 1 | start (street run) | 0 - 11 | Lokum at 1.4 (lokum_hour 18:30), the start lamp (lit, 18:47), a balcony on its house, crates |
| 1 | square (moth lamp square) | 11 - 29 | a lit lamp the moth pair hunts, the morning lamp (05:00 - 06:00), lamp_1, two pogo bulbs, a balcony, a bell, signs |
| 1 | alley (beetle gate) | 29 - 38 | an arcade (ceiling 2.2 m) and the beetle under it with a moth |
| 1 | door (Lokum plate door) | 38 - 48 | the plate, the door it holds (Q sends the shell), bollards, a lane bell, a balcony |
| 1 | stair | 48 - 59 | the stair to a 3 m landing, lamp_2 |
| 2 | balconies (balcony run) | 59 - 73 | three balconies (4.4 - 4.6 m) over a lane, the moth pair, Liman Fırını (seam_2, the small memory room) in the lane, an awning back up, niche 20 (storey 2) |
| 2 | roofs (roof run) | 73 - 100 | four roofs over the harbour water: a 2.4 m gap, the crow gap (3.6 m, one crow), the dash gap (5.2 m); lamp_roofs on roof 2; a hidden passage at 8.8 m to niche 25 (storey 3); a moth; down by an awning |
| 2 | forge (forge square) | 100 - 115 | lamp_3, Rahmi Usta (the townsperson, x 108.5), the forge's door lamps, two pogo bulbs, a pigeon, a balcony |
| 2 | seam (seam house) | 115 - 134.5 | Dedenin Atölyesi (seam_1: E opens the dungeon), niche 22 (storey 1), the chasm the Time Bridge spans (8.5 m, nothing crosses it before the bell), a high bell |
| 3 | arcade (ember run) | 134.5 - 149.5 | lamp_4, the low sea-wall arcade (ceiling 1.62 m) with three strips of rusted teeth: only Kor Atılması crosses unharmed; a beetle and two moths |
| 3 | hall (keeper's arena) | 149.5 - 169.5 | lamp_5, the clock tower's hall: 05:17 Gölge Bekçisi's arena (gates 151.9 - 167.4, 15.5 m: fits the 21 m camera) |
| 3 | tower (tower climb) | 169.5 - 178.5 | five ledges and two pogo bulbs up the tower to the summit (12 m), the summit lamp (lamp_tower: the chapter's end, ruling 16) and the gate |

**The memory dungeon** (grandfather's workshop, dark gold clockwork; entry checkpoint at 283):
storey A (y 0, x 280 - 304): the entry lamp dg_lamp_1, Lokum's plate and the door it holds, the first fight (a beetle
and a moth pair), a fixed gear and a moving gear platform (300, 1.9 - 5.0 m); storey B (y 5): the gallery by the gear,
the drop to storey A with a pogo chain of four bulbs over it, the west gallery, a climb ledge (7 m); storey C (the crown,
y 10, over the machine block): the second fight (an elder moth and a moth), dg_lamp_2, the guardian `muhafiz_saatli`'s
arena (306 - 324), the Memory Bell (328, 11.6 m), the exit door back to the house (334), niche 20.
Its bell (integration B's data, the director's ruling): `{"point": "memory_bell", "ability": "ember_dash", "cores": 1,
"bridge": "time_bridge", "reach": 1.5, "reach_up": 3}`; the Time Bridge is a `geometry` row of kind `bridge`
(124.85 - 133.65 at y 0), there from the ring on.

**Teaching, in order:** the moths at the lit lamp (their dive is parryable: a parry drops them), the beetle under the
arcade (its armour breaks on a parry), Lokum's plate, the double jump to the balconies, the crow over its gap, the dash
gap (dash and double jump together), then in the dungeon the pogo chain and the gear; act 3 asks for the new ability
and the keeper (dash and parry, §8). Foes come in groups of two or three; the elder only in the dungeon.
**Lamps:** 10 (+ 2 ground lamps in the dungeon); the largest gap on the street 32 m (lamp_3 to lamp_4).
**Camera clamps:** street 7.3 - 171.2, dungeon 287.3 - 337.7. **The gate:** `lab.strip.gate` (177.9, 12).
**Backdrop:** chapter I's own four cards, scaled (far x1.74, near x2.18) so no edge shows at 19, 21 and 22 m, 16:9 and
21:9, with a 10 % margin, over the frame range -2.0 - 13.7 m; the dungeon's view stays clear of them (tested).
**Scenery:** chapter I's own ids only (terraces, the bridge arch, the cliff end, the low stair, parapets, planters) and
code-built stand-ins, called so.

## Reachability (reach.py 1)

The model (`tools/levels/reach.py`): her body from feel.json (run 6 m/s, jump apex 2.4 m, rise gravity 57.56, fall 107,
double jump 1.6 m, dash 2.25 m, coyote, the box 0.351 x 1.326) and combat.json (pogo, Lokum's springboard), made
**conservative** (run x0.92, jump -0.2 m, double -0.15 m, pogo -0.1 m, springboard -0.2 m, dash x0.9, a larger box, a
drop at most `void_drop_depth` - 0.1 = 3.9 m: the body cuts back any deeper drop); flights are simulated against the
real collision (floors, one-way ledges, walls, ceilings, doors, voids, hazards, bulbs, gear platforms) per stage of the
abilities and states she has at that point (doors held by Lokum's plates, the bridge and Kor Atılması after the bell).
The conservative model's jump peaks lower and lands shorter than the lab's own arc (`feel_tool dump-arcs`, tested).
The chasm of the Time Bridge is checked with the **optimistic** model (it must stay shut before the bell).
Result: **144 checks, 144 ok, 0 failed** (about 20 s):

```
== critical path ==
  ok    start                                            x    3.00 y   0.00  the start
  ok    lamp lamp_start                                  x    4.90 y   0.00  walk
  ok    lamp lamp_1                                      x   26.50 y   0.00  walk
  ok    send the shell (Q) at the plate                  x   40.60 y   0.00  walk

== Lokum's plates ==
  ok    door_plate                                       x   40.60 y   0.00  the shell slides 2.9 m onto it

== critical path ==
  ok    through the door                                 x   47.50 y   0.00  walk
  ok    lamp lamp_2                                      x   55.40 y   3.00  walk
  ok    the last balcony                                 x   69.70 y   4.60  dash, jump (2 flights)
  ok    roof 1                                           x   75.60 y   5.20  jump (1 flights)
  ok    roof 2                                           x   81.80 y   5.60  jump (1 flights)
  ok    lamp lamp_roofs                                  x   80.90 y   5.60  walk
  ok    roof 3                                           x   89.00 y   5.20  dash, jump (1 flights)
  ok    roof 4                                           x   98.00 y   5.20  double jump, dash, jump (1 flights)
  ok    down by the awning 1                             x  101.70 y   2.60  walk off (1 flights)
  ok    lamp lamp_3 (the forge)                          x  102.90 y   0.00  walk off (1 flights)
  ok    the townsperson                                  x  107.50 y   0.00  walk
  ok    the seam house (E: the memory dungeon)           x  119.60 y   0.00  walk
  ok    the dungeon's entry                              x  283.00 y   0.00  E at the seam house: the loop places her at the entry
  ok    lamp dg_lamp_1 (the dungeon's entry lamp)        x  284.00 y   0.00  walk
  ok    send the shell (Q) at the plate                  x  285.20 y   0.00  walk

== Lokum's plates ==
  ok    hall_a_plate                                     x  285.20 y   0.00  the shell slides 2.3 m onto it

== critical path ==
  ok    through the door                                 x  291.00 y   0.00  walk
  ok    the first fight                                  x  294.50 y   0.00  walk
  ok    up the gears                                     x  300.80 y   5.00  double jump, jump (2 flights)
  ok    over the bulbs                                   x  287.00 y   5.00  dash, pogo, jump (3 flights)
  ok    climb ledge 1                                    x  281.25 y   7.00  jump (1 flights)
  ok    the second fight (an elder)                      x  290.00 y  10.00  double jump, jump (1 flights)
  ok    lamp dg_lamp_2 (before the guardian)             x  300.50 y  10.00  walk
  ok    the guardian beaten                              x  315.00 y  10.00  walk
  ok    the Memory Bell (rung)                           x  327.00 y  10.00  walk

== the Memory Bell ==
  ok    the Time Bridge row in the file                  x  327.00 y  10.00  there (it wakes with the bell)

== critical path ==
  ok    the exit door (E: back to the house)             x  334.00 y  10.00  walk
  ok    over the Time Bridge                             x  134.50 y   0.00  walk
  ok    lamp lamp_4                                      x  134.90 y   0.00  walk
  ok    through the rusted teeth (Kor Atilmasi)          x  146.30 y   0.00  dash, across the teeth (3 flights)
  ok    lamp lamp_5 (before the keeper)                  x  149.40 y   0.00  walk
  ok    the keeper beaten                                x  159.65 y   0.00  walk
  ok    through the east gate                            x  168.40 y   0.00  walk
  ok    tower ledge 1                                    x  171.30 y   2.20  jump (1 flights)
  ok    tower ledge 2                                    x  175.40 y   4.20  jump (1 flights)
  ok    tower ledge 3                                    x  171.50 y   6.20  jump (1 flights)
  ok    tower ledge 4                                    x  175.40 y   8.20  jump (1 flights)
  ok    tower ledge 5                                    x  171.50 y  10.20  jump (1 flights)
  ok    the summit lamp (the end)                        x  175.80 y  12.00  dash, jump (1 flights)

== platforms ==
  ok    start balcony                                    x    8.90 y   3.00  double jump, jump (1 flights)
  ok    start street                                     x    5.50 y   0.00  walk
  ok    square balcony                                   x   25.30 y   3.20  double jump, jump (1 flights)
  ok    square square                                    x   20.00 y   0.00  walk
  ok    alley narrow way                                 x   33.50 y   0.00  walk
  ok    door balcony                                     x   41.00 y   3.30  double jump, jump (1 flights)
  ok    door street                                      x   43.00 y   0.00  walk
  ok    stair foot                                       x   48.75 y   0.00  walk
  ok    stair landing                                    x   56.75 y   3.00  walk
  ok    balconies lane west                              x   64.30 y   0.00  walk off (1 flights)
  ok    balconies lane east                              x   72.30 y   0.00  walk off, jump (2 flights)
  ok    balconies lane awning 1                          x   65.60 y   2.30  double jump, walk off, jump (2 flights)
  ok    balconies balcony 1                              x   59.80 y   4.40  jump (1 flights)
  ok    balconies balcony 2                              x   64.80 y   4.40  dash, jump (1 flights)
  ok    balconies balcony 3                              x   69.70 y   4.60  dash, jump (2 flights)
  ok    roofs roof 1                                     x   75.60 y   5.20  dash, jump (3 flights)
  ok    roofs roof 2                                     x   81.80 y   5.60  dash, jump (4 flights)
  ok    roofs roof 3                                     x   89.00 y   5.20  dash, jump (5 flights)
  ok    roofs roof 4                                     x   98.00 y   5.20  double jump, dash, jump (6 flights)
  ok    roofs hidden passage                             x   83.50 y   8.80  double jump, dash, Lokum's springboard, jump (4 flights)
  ok    roofs awning 1                                   x  101.70 y   2.60  double jump, dash, walk off, jump (7 flights)
  ok    forge balcony                                    x  111.50 y   3.40  double jump, dash, pogo, jump (8 flights)
  ok    forge square                                     x  107.50 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    seam west                                        x  120.00 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    seam east                                        x  134.00 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    arcade arcade floor                              x  142.00 y   0.00  double jump, dash, walk off, jump (8 flights); 4 pieces
  ok    hall hall                                        x  159.50 y   0.00  double jump, dash, walk off, jump, across the teeth (11 flights)
  ok    tower ledge 1                                    x  171.30 y   2.20  double jump, dash, walk off, jump, across the teeth (12 flights)
  ok    tower ledge 2                                    x  175.40 y   4.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth (12 flights)
  ok    tower ledge 3                                    x  171.50 y   6.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth (13 flights)
  ok    tower ledge 4                                    x  175.40 y   8.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth (13 flights)
  ok    tower ledge 5                                    x  171.50 y  10.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth (14 flights)
  ok    tower summit                                     x  176.10 y  12.00  double jump, dash, Lokum's springboard, walk off, jump, across the teeth (15 flights)
  ok    tower tower floor                                x  174.00 y   0.00  double jump, dash, walk off, jump, across the teeth (11 flights)
  ok    hall_a floor                                     x  292.00 y   0.00  walk
  ok    hall_a fixed gear                                x  298.20 y   1.90  jump (1 flights)
  ok    gear platform hall_a_gear                        x  300.80 y   1.90  jump (1 flights)
  ok    gallery_b gallery by the gear                    x  298.80 y   5.00  double jump, jump (2 flights)
  ok    gallery_b west gallery                           x  284.00 y   5.00  double jump, dash, pogo, jump (5 flights)
  ok    gallery_b climb ledge 1                          x  281.25 y   7.00  double jump, dash, pogo, jump (6 flights)
  ok    crown_c crown gallery                            x  314.57 y  10.00  double jump, dash, pogo, jump (7 flights)
  ok    crown_c landing                                  x  282.07 y  10.00  double jump, dash, pogo, jump (7 flights)

== niches ==
  ok    balconies_niche (storey 2)                       x   65.60 y   4.40  from the floor at y 4.40 (x 65.6)
  ok    roofs_niche (storey 3)                           x   85.40 y   8.80  from the floor at y 8.80 (x 85.4)
  ok    seam_niche (storey 1)                            x  116.20 y   0.00  from the floor at y 0.00 (x 114.9)
  ok    crown_c_niche (storey 3)                         x  341.00 y  10.00  from the floor at y 10.00 (x 341.0)

== lamps ==
  ok    lamp_start                                       x    6.00 y   2.20  from the floor at y 0.00 (x 6.0)
  ok    lamp_square                                      x   15.50 y   2.20  from the floor at y 0.00 (x 15.5)
  ok    lamp_1                                           x   27.60 y   2.20  from the floor at y 0.00 (x 27.6)
  ok    lamp_morning                                     x   21.60 y   2.20  from the floor at y 0.00 (x 21.6)
  ok    lamp_2                                           x   56.50 y   5.20  from the floor at y 3.00 (x 56.5)
  ok    lamp_roofs                                       x   82.00 y   7.80  from the floor at y 5.60 (x 82.0)
  ok    lamp_3                                           x  104.00 y   2.20  from the floor at y 0.00 (x 104.0)
  ok    lamp_4                                           x  136.00 y   2.20  from the floor at y 0.00 (x 136.0)
  ok    lamp_5                                           x  150.50 y   2.20  from the floor at y 0.00 (x 149.4)
  ok    lamp_tower                                       x  176.90 y  14.20  from the floor at y 12.00 (x 176.9)
  ok    dg_lamp_1 (ground lamp)                          x  285.00 y   0.00  from the floor at y 0.00 (x 285.0)
  ok    dg_lamp_2 (ground lamp)                          x  301.50 y  10.00  from the floor at y 10.00 (x 301.5)

== crates ==
  ok    start_crate_1                                    x    9.60 y   0.00  from the floor at y 0.00 (x 9.6)
  ok    start_crate_2                                    x   10.50 y   0.00  from the floor at y 0.00 (x 10.5)
  ok    start_balcony_crate                              x    9.20 y   3.00  from the floor at y 3.00 (x 9.2)
  ok    square_crate_1                                   x   28.40 y   0.00  from the floor at y 0.00 (x 28.4)
  ok    square_balcony_crate                             x   25.30 y   3.20  from the floor at y 3.20 (x 25.3)
  ok    alley_crate_1                                    x   29.60 y   0.00  from the floor at y 0.00 (x 28.9)
  ok    door_balcony_crate                               x   41.00 y   3.30  from the floor at y 3.30 (x 41.0)
  ok    stair_crate_1                                    x   58.20 y   3.00  from the floor at y 3.00 (x 58.2)
  ok    balconies_lane_crate_1                           x   60.50 y   0.00  from the floor at y 0.00 (x 60.5)
  ok    balconies_lane_crate_2                           x   64.00 y   0.00  from the floor at y 0.00 (x 64.0)
  ok    balconies_crate_1                                x   70.40 y   4.60  from the floor at y 4.60 (x 70.4)
  ok    roofs_crate_1                                    x   75.60 y   5.20  from the floor at y 5.20 (x 75.6)
  ok    roofs_crate_2                                    x   98.80 y   5.20  from the floor at y 5.20 (x 98.8)
  ok    forge_crate_1                                    x  104.60 y   0.00  from the floor at y 0.00 (x 104.6)
  ok    forge_crate_2                                    x  113.40 y   0.00  from the floor at y 0.00 (x 113.4)
  ok    forge_crate_3                                    x  114.30 y   0.00  from the floor at y 0.00 (x 114.3)
  ok    forge_balcony_crate                              x  111.50 y   3.40  from the floor at y 3.40 (x 111.5)
  ok    seam_crate_1                                     x  118.00 y   0.00  from the floor at y 0.00 (x 118.0)
  ok    seam_crate_2                                     x  123.60 y   0.00  from the floor at y 0.00 (x 123.6)
  ok    arcade_crate_1                                   x  146.10 y   0.00  from the floor at y 0.00 (x 146.1)
  ok    arcade_crate_2                                   x  135.50 y   0.00  from the floor at y 0.00 (x 134.4)
  ok    arcade_crate_3                                   x  136.90 y   0.00  from the floor at y 0.00 (x 136.9)
  ok    tower_crate_1                                    x  171.50 y   6.20  from the floor at y 6.20 (x 171.5)
  ok    tower_crate_2                                    x  175.30 y   4.20  from the floor at y 4.20 (x 175.3)
  ok    hall_a_crate_1                                   x  291.60 y   0.00  from the floor at y 0.00 (x 291.6)
  ok    hall_a_crate_2                                   x  301.60 y   0.00  from the floor at y 0.00 (x 301.6)
  ok    hall_a_crate_3                                   x  297.20 y   0.00  from the floor at y 0.00 (x 297.2)
  ok    gallery_b_crate_1                                x  286.60 y   5.00  from the floor at y 5.00 (x 286.6)
  ok    crown_c_crate_1                                  x  330.50 y  10.00  from the floor at y 10.00 (x 330.5)
  ok    crown_c_crate_2                                  x  337.50 y  10.00  from the floor at y 10.00 (x 337.5)
  ok    crown_c_crate_3                                  x  299.00 y  10.00  from the floor at y 10.00 (x 299.0)

== pogo bulbs ==
  ok    square_bulb_1                                    x   20.40 y   3.30  bounced on
  ok    square_bulb_2                                    x   22.80 y   3.30  bounced on
  ok    forge_bulb_1                                     x  105.00 y   3.60  bounced on
  ok    forge_bulb_2                                     x  107.40 y   3.60  bounced on
  ok    tower_bulb_1                                     x  173.40 y   7.40  bounced on
  ok    tower_bulb_2                                     x  173.40 y  11.40  bounced on
  ok    gallery_b_bulb_1                                 x  290.00 y   6.40  bounced on
  ok    gallery_b_bulb_2                                 x  292.00 y   6.40  bounced on
  ok    gallery_b_bulb_3                                 x  294.00 y   6.40  bounced on
  ok    gallery_b_bulb_4                                 x  296.00 y   6.40  bounced on

== shut before the bell ==
  ok    the chasm of the Time Bridge (x 125.0 - 133.5)   x  129.25 y   0.00  nothing crosses it (optimistic: 6.0 m/s, jump 2.50, double 1.70, dash 2.41 m, coyote 0.65 m)

reach.py: 144 checks, 144 ok, 0 failed
```

## The economy (§8.1: 350 - 450 sparks a chapter)

| source | sparks |
|---|---|
| beetles x3 | 15 |
| crow x1 | 4 |
| elder moth x1 | 12 |
| moths x11 | 33 |
| crates x31 | 118 |
| niches x4 (20 + 25 + 22 + 20) | 87 |
| pogo bulbs x10 (first bounce) | 50 |
| the guardian | 25 |
| the keeper | 40 |
| **total** | **384** |

(The dungeon's one mainspring core is the bell's; guardians give none, keepers one.)

## The bot record

`native/demo/chapter_bot.cpp` plays the critical path the builder writes (`chapter1_route.txt`, 41 waypoints) through
the real lab: at each step it plans moves by simulating candidate inputs on a copy of the lab (walk, jump and hold,
double jump, dash, strikes up and down, Q, E, focus) and keeps the one that gets closest without hurt; it fights what
is near on its storey, lights the lamps, sends Lokum's shell, waits for doors, rings, leaves, crosses the teeth.
Deterministic (the clock only reports how long it took).

- **Pinned (stage 1):** `native/demo/chapter1_record.txt` on `probe_chapter1_stage1.json` (chapter I without the bell's
  data, which this copy's lab cannot read yet): **digest `d82aca1ff0be3468`**, 10447 steps (87.1 s of play), from the
  start lamp through the square, the alley, the plate door, the stair, the balconies, the roofs, the forge, the seam
  house, into the dungeon (its plate door, the first fight, the gears, the pogo chain, the climb, the elder, the
  guardian beaten) to the Memory Bell. **The gap:** the bell's reward (Kor Atılması, the core, the Time Bridge) is
  integration B's code, not in this copy, so the record stops there. Pinned in `native/demo/Makefile`
  (`DIGEST_CHAPTER1`) and `test_chapters.cpp` (`chapter1_digest`); `chapter_tests` replays it and checks it ends in
  the dungeon with the guardian beaten; `feel_tool replay` replays it byte for byte in **all five configurations**
  (gcc17, gcc20, clang17, clang20, asan).
- **With B's code** (a read-only copy of B's sources built in my scratch folder, 21:55): the same bot played the whole
  chapter on the real file: the guardian, the bell (Kor Atılması), the exit, the Time Bridge, the teeth, the keeper,
  the summit lamp, `chapter_end`; 16577 steps (138.1 s), no death, digest `049cf3007d53cb78` (B's code of that hour; not
  pinned). After B is merged here: in `native/demo/Makefile` set `CH1_DATA := $(DATA)` and `CH1_STEM := probe_feel`,
  `make -C native/demo chapter_record`, pin the printed digest in both places (the test then checks `chapter_end`).
- An act-3 check before the bell existed here (`build.py --act3-test`, scratch): from the Time Bridge to the summit,
  5491 steps.

## The tests in this copy

- `make -C native/demo levels`: `build.py 1 --check` and the 45 Python tests: pass.
- **Until B's code is merged, `make -C native/demo test` is red in this copy at four checks**, all because the lab
  here does not know `regions[].bell` ("unknown field"): feel_tests `probe_feel_json` (2 checks), feel_b_tests
  `backdrop_cards_cover` (1), play_tests `chapters_seams_and_townspeople` (2), chapter_tests `chapter1`. With the
  variant swapped in as chapter I for one run (all five configurations, `-j2`, nice; restored after), every suite
  passed but the one check that chapter I carries the bell's data, and the record replayed in all five. (After the
  house fronts were added I re-ran gcc20's chapter checks on the new variant: they pass; statics are not in the
  record's probe hash.)
- The portable-code lint (`make lint`): 0 findings (I touched nothing it covers; my C++ is lab tooling in
  `native/demo`, written like its neighbours: no exceptions, no RTTI, no macros, snake_case; `chapter_bot.cpp` builds
  clean under gcc20, clang17 and clang20).

## Drafts (previews/levels/), looked at

- `ch1_schematic_street.png` (two rows, x 0 - 89 and 89 - 178.5) and `ch1_schematic_dungeon.png`: collision, ledges,
  doors, hazards, voids, stand-ins, lamps, foes, crates, niches, bulbs, plates, the critical path, reach.py's verdict on
  every surface (all green). *Read:* three storeys visible along the street; the dungeon's three storeys stacked west
  of the machine block, the crown over it with the arena, the bell and the exit. *Fixed after looking:* a doubled
  crow-gap note, the keeper's two labels over each other, niche labels hidden under crates; the Memory Bell and the
  exit door had no label.
- `ch1_frame_start.jpg` (19 m): her, Lokum, the lit start lamp, the balcony with its crate, crates, bollards, planters,
  the next post. *Read wrong at first:* the balcony floated in the air with nothing behind it (every street balcony
  did, see the contact sheet). *Fixed:* a house front behind each street balcony (a stand-in, no collision, listed as a
  bare place) - now it reads as a house with a balcony.
- `ch1_frame_dungeon_middle.jpg` (19 m, over the pogo chain): the four bulbs on their cords, a great gear on the back
  wall, the crown's floor above with a crate, the galleries left and right, the plate door's partition below. Reads as
  the inside of a clock.
- `ch1_frame_arena.jpg` (21 m): the hall's back wall, the floor, the keeper; the gates rise with the fight (the lab's
  rows, not drawn). *Reads:* open and plain, as an arena should be for the fight, but bare until the hall's pieces are
  generated (vault, back wall with the clock's works).
- `ch1_frame_summit.jpg` (19 m): her on the summit (12 m) by the summit lamp and the gate, a pogo bulb below the lip, the
  tower's wall, the hall's roof below at the left, the painted town (the east card, no edge) above. *Reads:* the top
  of a tower; the belfry is a stand-in.
- `ch1_contact_sheet.jpg` (a frame every 12 m along the critical path, street and dungeon): no camera-wide stretch of
  bare ground; the street's upper half is the painted backdrop by design (§4.6d); after the fix every balcony hangs
  on a house.

## Bare places (no generated piece yet: drawn by code-built stand-ins; `build.py 1 --bare`)

| needs (a generated piece) | x ranges | storey | modules |
|---|---|---|---|
| a house front of the street a balcony hangs on: wall, windows, a door, eaves (generated) | 6.05 - 11.75, 22.85 - 27.75, 38.45 - 43.55, 59.05 - 63.75, 108.65 - 114.35 | 1.5 | balconies, door, forge, square, start |
| a wooden balcony with its brackets and its underside (generated) | 7 - 10.8, 23.8 - 26.8, 39.4 - 42.6, 58 - 61.6, 63.2 - 66.6, 68 - 71.4, 81 - 86, 100.6 - 102.8, 109.6 - 113.4, 170.1 - 172.7, 174.1 - 176.7 | 1.5, 2, 3 | balconies, door, forge, roofs, square, start, tower |
| an arcade over the street: arches, the mass above (generated) | 30.2 - 36.8 | 1 | alley |
| the house the door opens through: facade over a doorway (generated) | 44.9 - 48.1 | 1 | door |
| a stone stair up a house front (generated; the low stair pk_ege_stairs_low is 0.6 m) | 49.5 - 54.5 | 1.5 | stair |
| a raised stone landing with its retaining wall (generated) | 54.5 - 59 | 1.5 | stair |
| the harbour inlet's water surface and quay walls (generated) | 73 - 100 | 1 | roofs |
| a house of the street: facade, roof edge (generated) | 73.5 - 77.7, 79.9 - 83.7, 87.1 - 90.9, 95.9 - 100.1 | 2 | roofs |
| the sea wall's low arcade: arches, the wall above (generated) | 137.5 - 145.5 | 1 | arcade |
| rusted gear teeth along the floor (generated; a hazard) | 138.9 - 140.1, 141.5 - 142.7, 144.1 - 145.3 | 1 | arcade |
| the clock tower's hall: its vault and the walls over its doors (generated) | 150.9 - 168.4 | 1 | hall |
| the hall's west door: the wall over the gate (generated) | 150.9 - 152.2 | 1 | hall |
| the hall's back wall with the clock's works behind (generated) | 151.9 - 167.4 | 1 | hall |
| the hall's east door: the wall over the gate (generated) | 167.1 - 168.4 | 1 | hall |
| the clock tower's inner wall and stair (generated) | 169.5 - 178.5 | 3 | tower |
| the belfry's floor and parapet at the top of the tower (generated) | 173.7 - 178.5 | 3 | tower |
| the clock tower's shaft: its walls, the clock face (generated) | 178.3 - 179.7 | 3 | tower |
| the memory workshop's back wall: shelves, clock faces, gear trains in dark gold (generated) | 274 - 351 | 0 | hall_a |
| the workshop's ceiling beams (generated) | 279 - 346 | 0 | hall_a |
| the workshop's end wall (generated) | 279 - 280, 345 - 346 | 0 | hall_a |
| the workshop's floor boards (generated) | 280 - 304 | 1 | hall_a |
| the workshop's floor or gallery in dark gold (generated) | 280 - 345 | 1.5, 2, 2.5, 3 | crown_c, gallery_b, hall_a |
| the clockwork on the workshop's wall: gear trains, a pendulum (generated) | 280.5 - 287.6, 290.4 - 295.6, 297 - 302.2, 305.7 - 309.3, 311.8 - 316.2, 319.4 - 322.6, 326.1 - 328.9, 331 - 335, 337.9 - 341.1, 342.8 - 345.2 | 0 | hall_a |
| the workshop's partition over the plate door (generated) | 289.65 - 290.35 | 1 | hall_a |
| the workshop's great clock movement under the upper gallery (generated) | 304 - 345 | 0 | hall_a |
| the workshop's door back to the street (generated) | 333.3 - 334.7 | 3 | crown_c |

Also needed from integration B / C's props (drawn by the shell from the combat data, not stand-ins of mine): the
plates and plate doors, the moving gear, the pogo bulbs, the crates and niches, the arena gates, the ground lamps
(`pk_prop_*` exist); the Memory Bell's piece `pk_dio_bell` (the shell's manifest checks it; not in the repo's meshes).

## Edits outside my files

- `native/demo/feel_tool.cpp` (`probe-owned`: chapter I's strike is the chapter's own now), `native/demo/test_feel_lab.cpp`
  (`test_probe_feel_json`: chapter I's strike is its own; the combat-off check reads `probe_lab.json`),
  `native/demo/test_play.cpp` (`test_chapters_seams_and_townspeople`: what chapter I's houses and townsperson are, not
  where they stand). Each was pinned to the old chapter I.
- `native/demo/Makefile`: the chapter test target (allowed by the brief): `DIGEST_CHAPTER1`, `CH1_RECORD`, `CH1_DATA`,
  `CH1_STEM`; the `chapter_tests` and `chapter_bot` links; three lines at the end of each configuration's run (the
  chapter tests, the record's replay); `levels`, `chapter_record`; `test: lint levels`.

## Requests to the integration (status)

1. An arena's fight begins only near its floor - being added by B (the director, 22:15). Chapter I's arenas carry the
   right `floor_y` (0 and 10) and the builder checks it; nothing else is needed from the data.
2. `breakables[].charm` - being added by B. The builder writes a niche's charm (checked against gear.json); chapter I
   has none (§8.3), so stage 2 uses it.
3. The shell's seam houses and townsperson from the probe's data instead of its tables (they stand at chapter I's old
   x) - engineer C's, next, before this chapter goes to the PC.
4. After B's merge: re-make and re-pin chapter I's record as above.

## What could not be done (and why)

- **The pinned record stops at the Memory Bell:** the bell's reward is B's code (above). The whole-chapter run exists
  only under B's code, unpinned.
- **The suite in this copy is red at the four bell-reading checks** until B's merge (above). The committed chapter file
  carries the bell because the director asked for it.
- **Nothing on screen is a generated piece of mine:** every place listed above is a stand-in until the owner's
  generation round; the dungeon's look (back wall, clockwork) is all stand-ins.
- **Turning gear platforms** (B's `path: circle | arc`) are not used: chapter I's gear moves straight up and down
  (B's turning path landed in B's copy while I built; stage 2 can use it).
- **No found charm in chapter I** (§8.3). Chapters II - V are stage 2.
- **Scratch:** early on I ran `rm -rf <scratchpad>/data` in the session's shared scratch folder (meaning my own copy);
  if another agent kept a `data` folder there, it was deleted. Since then all my scratch lived in
  `<scratchpad>/content1/`, deleted at the end.
