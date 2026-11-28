# Street frame from generated pieces — progress (read first if you continue)

## BACKDROP (brief docs/handoff/briefs/street_backdrop_for_the_lab.md) — DONE (tiles in previews/street/backdrop/)
Code: backdrop.py (new; render.py/post.py untouched, the finals unchanged). It patches layout.PIECES / r3.lane in
memory, calls render.build_scene('gurup'), deletes the stair-foot lamp, the bollard, the wall bell and the mercury
pole in front of the house line, adds the long street, then renders PARTS (one Blender process each):
  front_l / front_r : level ORTHO camera looking north, y 0..12, x game 16..92 (scene = game - 57.5), 2 halves
                      with a 64 px crossfade overlap; only objects nearer than z 12 seen by the camera (alpha).
  band              : ORTHO tilted 30 deg down, ground only (cobbles, kerb, pavement): the card below the lane,
                      y -3.5..0 (v = (z - 2.5) sin 30).
  far               : perspective game camera (level, y 2.9, scene x -5.2), tan x +-0.5, tan y -0.25..0.45;
                      only z > 12 (hill, town, tower, mountain); sky painted by post.grade (one image: no seams).
  --assemble        : grade, tiles cut from ONE graded front image (seams invisible by construction), json,
                      onizleme, pencere windows.
Steps:
- test 1 (20 px/m, 16 spp, ~60 s all): works. Band showed area lights as shapes (hidden from the band camera
  now); the gardens / low neighbour showed a flat hazed hill slab -> three second-terrace houses (bd_T1-3, z ~10.7).
  far_windows specks on front houses read as noise -> only bd_C, bd_E, bd_T1, cell 1.4, share 0.3.
- test 2: terrace houses read; setting visible_camera=True on lights in the front part made point lights show as
  blown discs (bakery, a room) -> lights are only hidden in the band part now. 2 of 6 tests used.
- FINALS: front_l 465 s, front_r 476 s, band 350 s, far 275 s; assembled. Band mirrored the area lights (bake_flight,
  fluo_spill) as hard bright rectangles -> area lights not glossy-visible in the band; band re-rendered.
- band re-render 419 s. Far card: under the terrace edge the far camera saw painted sky (pink, visible on a
  jump) -> assemble fills those rows with the hill's last rows, darkening (a hard line remains there).
- Windows checked: 54 lantern + blue door + FIRIN read; 62 stair, BAKKAL, shop; 70 whitewash box (round 3 fault)
  and bd_E; 35 is the dullest (stone house, garden wall, dark second-terrace house, cypress).
- WEAK / NEXT: zone 1 (game 29-45) has no light of its own; far_windows specks barely show; the band's lane is
  near-black except the pools; no chimney plume (post's plume is frame-relative); grocer at game 65 (brief ~68).
- (was) FINALS running (17:5x): _cache/bd_final.sh runs front_l, front_r, band, far (100 px/m, far 3200 px, 64 spp), skipping
  parts whose EXR exists in _cache/exr/backdrop/, then --assemble. Logs _cache/bd_<part>.log. If the machine restarted,
  just run `bash previz/street/_cache/bd_final.sh` again (_cache is git-ignored: if missing, copy it from this note).

## ROUND 3 (brief docs/handoff/briefs/street_round3.md; rulings DIRECTOR_NOTES 25.2) — DONE (finals, report)
Round 2 finals kept as previews/street/passes/final2_gurup.jpg / final2_varis.jpg. Passes: passes/r3_NN_<light>.jpg
(960 wide, 32-48 spp). Budget: at most 8 test passes per lighting, one final each. No round-2 kit piece had arrived
(pipeline/_explore/street_kit/round2/ absent at the start).
CODE (new module r3.py; render.py dress() + windows_and_lamps; post.py flame_colour + mist):
- [x] 1 lane: r3.lane -> ~6.5k cobbles (one mesh, attributes rnd/crown/gut) + 1.6k pavement stones, a gutter line of
  dressed stones (z 1.12-1.5, 2 cm low), bed planes (water in the joints at dusk, rough 0.03), worn doorstep at
  his door (x -4.25). wet_strip, puddle and post.reflect are gone (LIGHTS has no 'reflect').
- [x] 2 land: r3.mountain (vista.land.fbm ridged noise; summit ~900 m at z 3200, x -520; index 5, own haze share);
  dusk: linked sun 'alpen' (az 262, alt 1.5) + a camera-invisible 'earth_shadow' wall at x -3250 (top 760 m) =
  rose summit over blue flanks. Olive groves / olive_far / scatter olives removed; haze soften 0 (no blur);
  far houses tinted per object (build._tint); tower: ivy painted out (build._deivy), foot behind 'tw_hide'.
- [x] 3 arrival: no paleness; light group 'flame' -> EXR Combined_flame; post.flame_colour desaturates to 0.1 + silver
  tint outside the flames' share; post.mist (height from depth; warm near flames). Baker: one room behind both
  windows + the OPEN door (cut), spill light, loaves on shelves, baker silhouette behind the steamed left pane
  (arrival), FIRIN board, two simit trays on the terrace wall. Chairs tipped at the arrival (own table + 3 chairs).
- [x] 4 lamps: lamp (stair foot) lit at dusk with a flame mesh + frosted glass; lamp2 up the stair (3.62, z 5.2) dark;
  unlit glass = moon_glass (no_scale); iron greyed (yellow cap gone); mercury pole r3.mercury_pole at x 8.45 + wires.
- [x] 5 his house: cumba rooms removed, closed shutters on the upper window; grocer upper-right room lit; shoes.
- [x] 6 BAKKAL (grocer's upper board, dark green) / FIRIN (dull red): r3.sign_texture, DejaVu Sans Bold, 22 cm caps.
- [x] 7 right third: olive_front removed; whitewashed one-storey neighbour (x 8.1-12.2, front z 2.05); shop_goods.
- [x] 8 cat v2_street_cat x1.4 in profile (x -2.95); tea glasses (dusk); bicycle under the arbor; washing on the roof.
- [x] 9 loaf cat, pastel tins, wet strip, bar puddle removed.
PASSES: (one line each below; 960 x 540, 32 spp, ~45 s dusk / ~35 s arrival)
- g01: stones + mountain in; mountain too high and pink, BAKKAL hidden (the grocer's board stands 0.6 m proud).
- v01: small hours read; mountain moonlit white (-> mountain_gain 0.3), mercury pool blocked by the awning.
- g02/v02: mountain blue with a rose summit; awning wound in at 05:17; tea glasses/bicycle were hidden (moved).
- g03/v03: mercury pole at x 7.9 arm toward the camera; BAKKAL shows (pole in front of it -> moved to x 8.32).
- g04/v04: dusk far haze lowered (first 0.32, far 0.56); baker's door spot added but at 1/9000 it was 4 % of
  the moon -> bake_light per lighting (arrival 150k/420k W before the practical scale).
- v05-v07: the door's light reached only the lane: the stair piece is convex and ENDS at z 6.1 (2.7 m) with a hole to
  the terrace wall -> 'landing' box + step; the low treads cannot see the door, so 'bake_flight' (a soft warm
  area over the flight, a previz cheat) carries the spill down. Baker figure moved to the room's back (room is only
  ~0.46 m deep: the piece's inner shell).
- v08: the steps glow down from the open door, FIRIN lit by it: the arrival reads "the baker is up". (8/8 used)
- g05: check of all dusk changes. (5/8 used)
FINALS (1920 x 1080, 128 spp, CPU 3 threads): passes/r3_final_gurup.jpg (682 s) and r3_final_varis.jpg (191 s),
copied to previews/street/sokak_gurup.jpg / sokak_varis.jpg. Post-only regrades after: arrival exposure 18 -> 15 and a
darker night sky (mean L 0.278 -> 0.257); the index-5 mask softened (the mountain's edge stepped against the far
roofs). First arrival grade kept as passes/r3_final_varis_a.jpg. Report: docs/handoff/reports/street__round3.md.
JUDGE (round 2 -> round 3): dusk: dead tenths 0 -> 1 (the bottom tenth: the dark lane), rest 0.132 -> 0.068,
detail 0.558 -> 0.603, chroma 1.657 -> 1.835, hue band 0.322 PASS, sky 0.538 / wall 0.353 -> 0.332.
Arrival (--night): mean L 0.257 -> 0.257 PASS, p5 0.071 -> 0.071, sky-wall -0.347 -> +0.053 FAIL (the wall region is
now his shut upper storey under the eave, 0.108), dead 0 -> 0, rest 0.089 -> 0.059, detail 0.645 -> 0.697,
chroma 1.411 -> 2.015. Reports previews/street/judge/sokak_*_r3_report.jpg.
STILL WEAK (next): tower: its lower body's pale arch still shows left of tw_hide (raise tw_hide to ~0.55 of the
tower's height); the shoes and the bicycle barely read at 1920 (the bicycle is dark against the tea-house's dark
front at dusk); the baker's figure does not read (the room is only 0.46 m deep); the boards' flaking is too
spotty (r3.sign_texture: fewer, larger flakes); the grocer's ground floor is still near-black at 05:17 (the
mercury pool falls in front of it); the right third's mercury head is cut by the frame's right edge at dusk.
Signs: the painted boards are kept in signs/ (git): the PC has no DejaVu font and reuses them as they are.

## ROUND 2 (art director's notes, 2026-11-28 afternoon) — DONE (finals, sheet, PC brief)
The first finals are kept as `previews/street/passes/final1_gurup.jpg` / `final1_varis.jpg` (AD: dusk 5, arrival 3.5).
Passes: `passes/r2_NN_gurup.jpg` (01-11), `passes/r2_NN_varis.jpg` (01-05), 1280 x 720 at 16 spp (~40 s each).
Notes in order (what was done):
1. [x] gurup reads dusk: the true sky of 18:49 (sun alt -1.9, az 263.7; skyworld MOMENTS) lights the street, no
   sun on it; a linked pink rim light (rim_receivers: tower, l1_f, l1_a) from the LEFT; the camera's sky is
   painted in post (film transparent, sky_paint: amber-rose low left -> violet-blue top right; left sky ~40 %
   brighter than right in pass 11); exposure 1/60 -> 1/150: wall L 0.33-0.35 (judge regions), lights read as light.
2. [x] value plan: far pieces right of the centre deleted (house3, t2_a, l1_c/d/e, block_a2, cypress3/4/5,
   olive_far2, the stone house + its solar/TV; scatter skips the right half and the centre below z 120); the hill
   climbs only in the left half (layout.climb); one low roof line (block_b, T(2.6)) over the grocer; haze in post
   by depth (haze_share: 0.5 from z ~10, 0.72-0.88 far) toward the sky's low colour (dusk, desaturated, x0.45) or
   '#46526A' (night), far layers softened (soften 7 px at 1920); index 3 (tower, cypress1/2) keeps 60-70 % haze.
   The mountain ridge now falls to the east.
3. [x] lane darkened in post toward the bottom (lane amt 0.3 / 0.45); the wet line is a mesh (wet_strip, z 1.5 ->
   -1.7, x -4.9..1.9; index 7) + a front puddle; a flat puddle seen from 2 m cannot mirror a 2.4 m lantern, so
   post.reflect paints the mirror (squash 9 dusk / 12 night, ripples) inside index 7. Leaves 920 -> 270, gathered
   at the kerb, his doorstep, the stair foot. cat_sit on the blue door's step (x -3.42).
4. [x] olive to (8.35, 0, 1.25) at 0.8, dark; awning: faces below 2.3 m deleted, tilted 14 deg out; shop room with
   a green-white tube (#E2F0CC) + an area spill out of the opening; the grey door panel is cut open (the room
   spans it). varis: the shop dark; olive and awning catch the moon.
5. [x] lamp post to (0.55, 0, 1.15): left of the stair's mouth; linked to exclude the cumba (no flooding of the
   bay); terrace wall = plaster over a dark plinth (mat_plaster_plinth); the stair's left pier replaced by a
   mirrored copy of the piece's own right wall. The stair leads to the lit bakery; right of the bakery the sky and
   the soft far roofs open (no extra turn was built).
6. [x] measured (pass 11, 1280, L mean of region): lantern 185 > bakery 97 > lamp 91 (head peak 227 -> glass 95 ->
   55 nits for the finals) > tea-house 48 / shop 53 (tube 14000 -> 9000 W) > TV 18 (a blue raking light on the
   grocer's upper-left room, not a panel). Tea-house: one bare bulb + two tulip glasses at the visible right end.
7. [x] varis: exposure 36 -> 18, sky light 3.4 -> 1.5, moon 0.36 -> 0.3 at (az 128, alt 38: lowered 19 deg so the
   silver reaches under the eaves); painted night sky with the paleness low right (x 0.56-1.0); stars only in the
   upper-left two thirds (x_fade); hill grey-brown; steam painted, warm from below. Judge mean L 0.260 at exp 19.
8. [x] no smoke volume: post.plume (a soft curved strip from the chimney's screen point in <exr>.json).
9. [x] GRADE: normal maps 0.3, roughness >= 0.8, specular 0.1-0.2; cypress at 30 % texture contrast; lime skim on
   the cumba's upper boulder base (_lime_skim).
10. [x] tea-house back at x -10; the garden gate as the back wall of the gap; the vine arbor over its doorstep
   (bougainvillea shows at the left edge); two cables cumba eave -> grocer; a dish on the grocer's upper floor.
CODE: [x] tools/package.json + pieces.decode uses it; [x] render.ensure_pieces runs decode/norm when the cache is
missing; [x] pieces.json written with newline='\n'; [x] stars/grain/blur sizes scaled by width/1920; [x] EXR path
docstring; [x] node + npm step in the PC brief (docs/handoff/briefs/street_pc_finals.md).
FINALS round 2 (1920 x 1080, 128 spp, CPU): previews/street/sokak_gurup.jpg (554 s), sokak_varis.jpg (171 s);
earlier final attempts kept as passes/r2_final_a_*.jpg, r2_final_b_gurup.jpg (fixed after: the tower's kept-haze
mask softened and the dial given the tower's index; the dish turned and greyed (it read as a clock); the lamp post
excluded from its own flame (head peak 236 -> 161)).
Judge (regions_sokak.json): dusk: dead tenths 0, rest 0.132, detail 0.558, chroma 1.657, sky 0.538 / wall 0.353.
Arrival (--night): mean L 0.257 PASS, p5 0.071, sky-wall -0.347, dead 0, rest 0.089, detail 0.645, chroma 1.411.
Light ranking (dusk final, region means): lantern 186 > bakery 95 > lamp 60 > tea-house 48 > shop 45 > TV 18.
Also done: previews/street/once_sonra.jpg (python -m previz.street.beforeafter), interactive.json (python -m
previz.street.interactive; vertices welded at 1 mm before splitting parts: the import splits at UV seams; the
shutter pair is two real leaves, the sign/bell/awning are one welded part each so their pivots are rule guesses
marked approximate), docs/handoff/briefs/street_pc_finals.md (4K finals, checks, clip, interactive data).
Still short (next round): rest share (both far below 0.30: the front row is detailed edge to edge); the tower's foot
is cut by the hill haze; the gate's bougainvillea barely shows; the tea-house is mostly off-frame left; the cat is
tiny at game scale; the stair has no turn of its own (it ends at the lit bakery).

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
- [x] varis passes 01-04; director's list of 11:15 worked through (gurup 15, varis 04)
- [x] finals 1920 x 1080, 128 samples, OIDN: previews/street/sokak_gurup.jpg (520 s), sokak_varis.jpg (205 s);
      judge reports previews/street/judge/ (regions file regions_sokak.json)
- [ ] next day: see "Another day" below

## Judge (frame tool)
- gurup: hue band 0.394 PASS; sky L 0.707 vs wall 0.467 (day frame: n/a); dead tenths 1 (the bottom tenth, the
  cobbles) FAIL; rest share 0.066 FAIL (want >= 0.30); detail share 0.726 FAIL (want <= 0.40); light chroma 1.289 PASS.
- varis (--night): mean L 0.322 FAIL (want 0.20-0.26); p5 0.071 PASS; hue band 0.461 PASS; light hues 2 PASS;
  sky - wall -0.141 PASS; dead tenths 0 PASS; rest 0.014 FAIL; detail 0.836 FAIL; light chroma 1.741 PASS.

## Another day
- Quiet areas: both frames are busy everywhere (rest share far below 0.30): calm the sky band (fewer far houses),
  simplify the right third (grocer + olive), a darker, smoother foreground band with one strong wet reflection.
- The varis frame is 0.06 too bright overall (exposure 36 -> ~30) and its terrace wall is a procedural voronoi wall.
- Smoke is still grainy at 128 spp: a cached VDB or a 2D painted plume in post; far-house edges show stipple (DOF).
- The kit pieces need a few dedicated generations: a real awning without ground poles, a bell bracket and a sign
  with a wall plate facing the camera, a single shutter leaf, a mature plane tree.
- 4K finals on the PC: SUNTURN_RENDER_DEVICE=GPU SUNTURN_RENDER_QUALITY=4 ... --size 3840.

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
- final v1 (1920, 128 spp): stippled olive mass right of centre, violet noisy smoke, bay flooded by the lamp post.
- 15: olive cluster beside the bakery removed; smoke thinner/grey-warm/smoother noise; lamp post to x 1.0 at 6500 cd
      (lantern 2600 cd is the brightest warm thing); bakery glass less frosted (the room shows); TV 520 W aimed at the
      ceiling; tins muted; sun 4000 for the pink on the tower; left sky warmer and higher.

## Passes (varis)
- 01: practical lights scaled by 1/9000 (the eye adapted to moonlight); fronts black (true moon az 100 grazes them).
- 02: moon turned to az 128, alt 48 (art decision, written in render.py), sky lighting x2.6: silver legible walls.
- 03: first paleness low on the right confined to the sky band; houses on the left slope.
- 04: moon 0.2 with a 3 deg disc (soft shadows), sky light x3.4, stars painted in post, upper-left sky darker,
      leaves grey-silver, lantern 1100 cd so the blue door stays blue; the terrace kept flat (its floor was a green plane).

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
