# Street frame from generated pieces — progress (read first if you continue)

## FROM THE DIRECTOR, 11:15 UTC (binding; read before the next pass)
I opened pass14_gurup and pass03_varis. The dusk has a town behind it now, a tower, clouds, and pools under the lamps:
this is the direction. The first list stays in `docs/design/DIRECTOR_NOTES.md` section 21.1.
**Dusk, what is left, in order:** (1) the dark mass drawn in DOTS right of the centre at the top (a tree in hashed
transparency) and the noisy violet smoke: no stippling in any final; the smoke thin, grey-warm, lit from the left.
(2) Windows are still cards: the little house's two panes are flat yellow, and the television is a white-blue
rectangle: make it a dim blue that falls on a ceiling or a curtain. (3) The bay window's side is flooded flat orange
by the lamp post: pull it down; **his lantern by the blue door stays the brightest warm thing in the frame.** (4) The
grocer's boxes are still toy colours. (5) The sun set on the LEFT: that side of the sky warmest and lowest, the
tower's top in the last pink.
**The arrival's night is too dark and murky. In order:** (1) the moon is high in the EAST (right, out of frame): the
planes that face it are LIGHTER than the sky behind them, silver, with soft shadows falling to the LEFT; nothing in
the first row is black. (2) The sky is a flat grey-blue band: a night sky, darker to the upper left, a few stars,
and the first paleness low on the RIGHT behind the roofs. (3) The blue door still reads as blue inside the
lantern's pool. (4) The baker's panes are a ROOM (a shelf, a lamp out of sight, steam on the glass). (5) The stopped
dial reads 5:17 (pale face, our hands). (6) Fallen leaves are grey-silver under the moon, not orange. The lamp post
stays dark: nobody has lit the town's lamps for two evenings, and that is the story.

Package: `pipeline/previz/street/` (run from `pipeline/` with `/opt/sunturn/venv/bin/python -m previz.street.<tool>`).
Cache (git-ignored): `pipeline/previz/street/_cache/` (dec = decoded GLBs, views = four-side thumbs, norm = normalised .blend).
Rules: ONE render at a time, `nice -n 10`, 3 threads (SUNTURN_RENDER_THREADS), open every picture.

## Done
- [x] package, .gitignore (`_cache/`), common.py (paths, SUNTURN_RENDER_DEVICE / _QUALITY / _THREADS)
- [x] decode: all 36 pieces (24 kit + 12 earlier) -> _cache/dec (node + cozykit/tools/gltf_decode.mjs)
- [x] views (four sides, `pieces views`), yaw per piece -> pieces.json; `pieces norm` -> _cache/norm/<id>.blend
- [x] contact sheet previews/street/pieces_true_scale.jpg (nothing mirrored, sizes plausible; see table below)
- [x] fronts.py: metric front views of the facades (_cache/fronts) -> window rectangles in render.py
- [x] skyworld.py: true sky (pipeline/sky) for gurup 2004-10-08 18:35 and varis 2004-10-07 05:17 -> _cache/sky
- [x] build.py (pieces, materials, rooms, puddles, leaves, smoke), layout.py (positions), render.py (CLI), post.py
- [x] dusk passes 01-08 (see previews/street/passes/; one line each in "Passes")

## Next
- [x] director's list of 10:42 worked through in passes 09-14 (see Passes)
- [x] varis passes 01-03
- [ ] (now) finals 1920 x 1080, 128 samples: sokak_gurup.jpg, sokak_varis.jpg; judge on both

## Passes (gurup)
- 01: first block-in. Fog at noon, white sky, huge blue tiles, blank wall at the top of the steps.
- 02: exposure from measured radiance (sky ~500 nits vs walls ~20), thin air, small cobbles, leaves, crates, kerb, gutter.
- 03: generated albedo graded (sat 0.8, value 0.78), left third opened (tea-house low, cypresses), sky gradient in post.
- 04: rooms got their light (room depth from ray casts: the pieces have inner shells that swallowed the lamps), bay window cut.
- 05: tower moved to the left third above the tea-house (dial with our 5:17), puddles, lantern stronger.
- 06: lamp post casts no shadow (its closed head swallowed its own flame): light on the steps.
- 07: lamp moved forward to z 0.75 (pool on the cobbles), smoke volume (too thin; a pink streak high up).
- 08: TV-blue window up the steps, far block on the left behind the tower, crest rising west, leaves gathered in the gutter.
- 09: the hill climbs under the sight line over the roofs (layout.ground_y); mountain ridge; tiny lit far windows;
      painted high clouds; broken dark kerb; crates of fruit. Too much: the town ate the sky, bare slope, tower cut.
- 10: each far piece placed by its TOP over the sight line (layout.T): sky back, tower whole. Bare slope still visible.
- 11: scattered far houses/trees (hidden: placed by T). 12: scattered ON the terrain: a forest wall, tower hidden.
- 13: tops capped at 0.03 x distance over the sight line, tower column kept clear: sky + roofs above roofs.
- 14: olive groves on the slopes the low first row leaves open; houses on the left slope; rubble terrace walls.

## Passes (varis)
- 01: practical lights scaled by 1/9000 (the eye adapted to moonlight); fronts black (true moon az 100 grazes them).
- 02: moon turned to az 128, alt 48 (art decision, written in render.py), sky lighting x2.6: silver legible walls.
- 03: first paleness low on the right confined to the sky band; houses on the left slope.

## Learned (pieces)
- Every Tripo facade is a closed shell WITH inner surfaces: a light put "inside the house" is enclosed; rooms must be
  shallower than the first inner hit (free_depth in render.py). Glass is painted: cut_window deletes the pane faces.
- Lamp heads/lanterns are closed: their panes are split off as emitters (glow_panes) and the head casts no shadow.
- The facades' fronts: yaw -90 for most kit facades (front faced +X), 0 for gate/tower/trees; see pieces.json.
- env_house_stone is two-faced (front repeated on the back). v2_plane_tree is weak (orange clumps): replaced by the olive.
- Kit heights give widths of 6.1 (cumba), 8.5 (stone), 8.0 (plaster stair), 3.8 (bakery), 6.8 (grocer), 8.0 (tea-house).
- Verdicts after the passes. STRONG: cumba (empty openings, rooms fit), grocer, stone, plaster stair, tea-house (row of
  panes cut -> lit kahvehane), tower (dial covered + our hands), step street, garden gate, hill blocks a/b (far town),
  olive, cypress (darkened), lamp post (after the pane split), wall lantern arm, solar heater, moped, table, cats,
  pots, fountain. WEAK: bakery (small for its kit size, side walls; fine on the terrace), awning (poles to the ground;
  reads as a blind), shop sign / bell bracket (profile mounting has no wall behind its plate; tiny at 21 m), shutters
  (one piece for a pair; open = two squashed copies). UNUSED: v2_plane_tree (orange clumps), v2_wall_lantern
  (hurricane lamp), v2_workshop_door, sat_workshop_door, sat_door_lantern, v2_house_front used only far.
