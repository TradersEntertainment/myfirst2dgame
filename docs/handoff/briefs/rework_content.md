# The rework's content: five chapters three times longer, five memory dungeons, five keepers' arenas (brief)

From the creative director, 2026-12-01. Follows the integration (`docs/handoff/briefs/rework_integration.md`; its final
report names the chapter data format). Binding: `docs/design/REWORK_2026_12.md` §10, §11, §15, §16; the code map's
chapter section (`docs/handoff/reports/rework__code_map.md`).

## What exists
Five chapter files (`probe_feel.json` = I Saatli, `probe_chapter2..5.json` = II Kapadokya, III Kyoto, IV Prag, V
Kuzey), each a flat strip of about 77–81 m (50–64 m of play), two ground levels 0.6 m apart, 6–8 lamps with hours,
scenery by asset id (most of those meshes live only on the owner's PC), two seam houses and a townsperson (now data,
after the integration). Chapters II–V were written on the PC by a script that is not in git.

## What to build
1. **A level builder in git** (`tools/levels/`, Python, stdlib + numpy): a compact chapter description
   (`tools/levels/chapters/<n>.json`: a sequence of modules with parameters) → the chapter's probe sections:
   collision (ground, walls, one-way ledges for balconies and roofs, voids), lamps with hours and windows (checkpoint
   lamps every 25–35 m), strike points, the combat block (foes in groups of two or three, elders from II, breakables,
   hazards, pogo bulbs, ground lamps, plates and their doors, gear platforms, the keeper's arena and gates, the
   guardian), regions (the street and its dungeon), seams, the townsperson and the forge near the middle, Lokum's
   start and hour, the camera clamps, the gate, the scenery (the chapter's existing scenery ids placed again along the
   new length by module, never a new asset id), the backdrop cards extended. Modules at least: street run, stair up,
   balcony run, roof run with gaps, a hidden niche (top storey), a pogo chain over a drop, a Lokum plate door, a beetle
   gate (a beetle in a narrow way), a crow gap (a long jump under crows), a moth lamp square (moths and lit lamps), a
   gear-platform climb, a seam house, a forge square, the keeper's arena, the tower climb with the summit lamp.
2. **A reachability check** (`tools/levels/reach.py`): conservative jump envelopes from the movement numbers (the
   jump, the double jump, the dash, the pogo, Lokum's springboard and the abilities owned at that point), proving every
   platform and niche reachable and the critical path walkable; and for each chapter **a scripted bot record** played
   through the real lab (the integration's tools) from the start to the summit lamp, its digest pinned: the chapter's
   regression test.
3. **The five chapters** (150–180 m, three storeys, three acts of §11), each keeping its country's look and scenery,
   difficulty rising from I to V (I teaches: moths, a beetle, one crow, the dash and the parry; V asks everything),
   the economy of §8 (a chapter yields 350–450 sparks; the charms of §8.3 in their chapters' hidden niches).
4. **The five dungeons** (50–65 m, two or three storeys, 12–16 m high, dark-gold clockwork): turning gear platforms, a
   pogo chain, a Lokum plate door, two fights (the second with an elder), the guardian, the Memory Bell and its gifts
   (§10), the exit.
5. **Drafts to look at**: for each chapter and dungeon a schematic (collision, storeys, lamps, foes, plates, the
   critical path) and a draft render in the game's frame at the 19 m camera at four places (start, the dungeon's
   middle, the arena, the summit); look at each.
6. **Tests**: every chapter loads, its bot record replays to its digest in all configurations, the reachability check
   passes, the camera clamps cover the chapter, no card edge at 22 m.

## Not in this pass
New generated scenery (the chapters reuse the scenery they have; new pieces are a later round with the owner's word).
