# Feel lab pass S, stage 2a (the east end) — progress (read first if you continue)
Brief: docs/handoff/briefs/feel_lab_passS2_east_end.md (binding). Working copy /home/user/wt/east. Started 2026-11-29.
Director's additions (round 1): (1) the end wall at x 103 showed a pale west side face in the engine (perspective camera
sees it; a card facing the camera cannot cover it): solve it and say how. (2) Stone and street are emissive pictures
(nits per card); lights do nothing on them: every new picture carries its own light, graded as the stretch beside it.
Jury hand-over: /tmp/east_r1/ F0..F5.png (draw_street.py --dressed frames, 1920 wide, no text): F0 x62, F1 86, F2 90,
F3 94, F4 97, F5 97 + dark 1.65 m figure over the vault gap.
Budget: 4 cores shared with another pass: <=2 build jobs, one render at a time, <=2 threads, long runs in background.
Cache (link, 3.4 GB, never copy or delete): pipeline/previz/street/_cache.

## Steps
- [x] read the brief; looked at round-M stills breath_16/18/19 (s4)
- [ ] build feel_tool (gcc20), draw today's frames at 86 90 94 97 and 62, look, write what they show
- [x] feel_tool built (gcc20, 2 jobs); drawn today's frames: previews/feel_lab/strip_dressed_{62,86,90,94,97}_full.jpg
## What today's frames show (before any change)
- x 62 (finished stretch, the reference): houses full height, stone wall under the lane with kerb, posts pale.
- x 86: house row to x 92 (screen ~1590 px), then the far card's hazy lower flank: a flat pink rectangle under a
  ragged navy band; the stone ends at x 93 (1810 px), then bare boxes (end-wall top edge visible at right).
- x 90: the row's tile ends like a knife at 1170 px (x 92); right of it the far card: hill flank, navy band with a
  thin orange line, flat pink below; the street block (x 93-103) and the terrace are bare flat boxes.
- x 94: same; pink flat fills ~60% of the frame between y -0.46 and the navy band; the terrace a bare box.
- x 97 (camera rest over the gap): left 435 px garden of tile 3, then the pink flat over the whole gap; end wall card
  (rubble, wrong picture: stage-1's pillar_e moved by hand) at 1690-1770; right of it NOTHING (the draw's canvas).
- The engine's s4 stills (breath_16/18/19) show the same, and the pale area at the right is NOT the end wall's west
  face: by projection (camera 97, z -0.81, tan_h 0.3892) the west face spans screen 1627-1693 px and is DARK in
  breath_19; the pale band right of the wall's card (and the pale band 1715-1815 in breath_18) is the engine's sky
  beyond the far card's raw east edge (x 162.8 at z 200 -> screen 960 + (162.8-cx)*11.12 = 1692 at cx 97, ~1708 at
  cx 95.5). Both get solved: the view card covers that edge; the pier's west face gets a dark stone tint.
- camera_x_hi = 97 (st_feel_lab.cpp): over the gap the camera stands still at x 97.
## Plan (decided after tests 0-7; code pipeline/previz/street/east.py, renders in pipeline/previz/street/_tmp/east/)
- Measured (tools in my scratch: farmask.py): the finished stretch's frames x 54/62/70 see the OLD far card through
  the gaps above the roofs at far-y 11..43 over most far-x: the far card cannot change without changing them, and the
  far card's mountain fills the upper frame at x 97 (no sky behind her). So the view is its own card, NEAR: z 3.5,
  rect x 94.5..110, y -1.5..11.5 (100 px/m), rendered by Cycles with the game camera at rest (x 97, y 2.74, 21 m,
  level) through that rectangle. It is out of every frame with camera x < 85, and its west edge (apparent x
  94.1..94.6 on the house plane for camera 85..97) stays behind the last house + its chimney stack + a cypress.
  Price: on the 11 m walk to the rest it slides like a near layer. Layer 'far' in backdrop.json (C++ knows
  front/far only) -> bkd_gurup_far_1, nits 1.1.
- Front tile layer_front_4.png x 92..112 (z 2.5): the backdrop world + the row's last house (env_house_cumba side-on,
  x 92.3-96.0, top 8.0), chimney stack to 9.7, cypress, terrace wall cut by a boolean inside the house, cobbles /
  kerb / pavement on to the parapet, the parapet (terrace plaster over plinth, kerb-stone coping, top y 0.55).
- View: valley terrain (index 6, own "deep air" in assemble: darker near, dissolving into the horizon sky far),
  mountain range flattened in the middle (behind the gap) and standing to the right with its alpenglow, far
  quarter of 14 house blocks + tower at 1-1.4 km low over the parapet (tan y -0.078..-0.042), 51 lit windows,
  cypresses, olives; sky = post.grade with view_lights() (the round-3 sky remapped to this camera's directions).
- [x] tests 0-7 (20-60 px/m, 16 spp) looked at; t7: sky behind the gap, valley pale far / dark near, town lit.
- [x] strip.py: parts wall_e/kerb_e (x 95..107, EXRs in pipeline/previz/street/_tmp/strip_east/, NOT the shared
  cache), build_east (rubble, gate pier 103-103.6 to y 4.3 in dressed blocks + cap stone, the gap's drain, plaster,
  root, kerb on), --assemble-east (wall_e.jpg / kerb_e.jpg x 92..107: wall.jpg's own pixels to 95.3, crossfade to 96,
  new beyond; strip.json gains wall_e, kerb_e, pier, caps, beyond; wall.jpg/kerb.jpg untouched)
- [x] cozykit/strip.py: a face is cut from the first picture that holds it (old faces keep wall.jpg: serit_0..16
  verified byte-identical), the pier gets no kerb, the cap is its own card 1 cm further forward, 'beyond' = the wall
  past the gate (103.6-106.6, no block), no kerb where a face stands on another (street block under the terrace)
- [x] cozykit/cards.py --append-from <east.json> (appends tiles after the old ones: old ids unchanged)
- [x] feel_tool.cpp: east end wall drawn to y 4.3 (east_wall_drawn_top), its static tinted #2E2A25 (dark stone: its
  west face, seen by the perspective camera, reads as the pier's shaded flank); collision unchanged
- [x] draw_street.py: --clean --out <dir> (frame_<x>.png, no words), --fig x,y,h,#hex (stand-in), --sides (blocks'
  visible flanks x0.55). Old frames 54/62/70 identical before/after the data change (checked with test pictures).
- [x] preview with test pictures (/tmp/claude-0/s2a/p1/): 97 reads as the brief's picture; fixed after looking: the
  house's windows showed the sky (dark rooms box inside), the gap right of the pier (beyond card)
- [x] FINALS done (front 210 s, band 78 s, view 227 s, wall_e 240 s, kerb_e 12 s); cards appended (gurup 6),
  cozykit.strip 24 cards (serit_0..16 byte-identical, GLBs too; only their sidecars' source_hash moved: the tool's
  bytes changed), probe_feel regenerated (30 backdrop cards). Old frames 54/62/70 pixel-identical (with and w/o --sides).
- [x] looked at 86/90/94/97 + F5: reads as the brief's picture. FOUND: a step at the x 92 seam in the terrace wall
  (new render 30 % darker there: the last house shaded it; measured by leaving objects out). FIX: the house, rooms,
  chimney and cypress cast no shadow / bounce (visible_shadow/diffuse off); match_seam() also matches row gain over
  the last 0.5 m, fading over 0.6 m. Re-rendering front,band (log _tmp/east_render2.log), then assemble + cards again.
- (was) FINALS running in background: `bash pipeline/previz/street/_tmp/east_final.sh` (east front,band,view 100 px/m
  64 spp, assemble; strip wall_e,kerb_e, assemble-east); prints ALLDONE in _tmp/east_final.out. If the machine
  restarted: run it again (it re-renders everything, ~25 min).
- then: `cd pipeline && python -m cozykit.cards --append-from ../previews/street/east/east.json && python -m cozykit.strip
  && make -C ../native/demo probe_feel` (twice is harmless), draw the jury frames, tests, gate, PC brief, report.
- NOTE: the workflow harness commits my working copy as "wip: pass S2a (snapshot N)"; test_* pictures got committed
  that way: delete previews/street/east/test_* and previews/street/strip/test_* before the end.
- [x] front,band re-rendered (224 s / 83 s), assembled: seam row gain 0.98..1.04; cards + strip + probe again; old
  frames 54/62/70 pixel-identical again; seam at x 92 looked at (invisible).
- [x] jury folder /tmp/east_r1/F0..F5.png (1920x1080, no words; F0 = x 62, F1-F4 = 86/90/94/97, F5 = 97 with a dark
  1.65 m stand-in at x 99.3, feet 1.5); all six opened. Copies: previews/feel_lab/east/jury_r1_F*.jpg; PC composites
  previews/feel_lab/east/frame_<x>.jpg for x 82..97.
- [x] PC brief docs/handoff/briefs/feel_lab_pc_roundS2a.md; final report docs/handoff/reports/feel_lab__S2a_final.md
- [x] make -C native/demo test JOBS=2: all five configurations green, digests 687493cdf1204f21, e8476e68a6db4556,
  34c1bfed92fb8254, 8425b391d40eb753 unchanged
- [x] gate (worktree, GATE_JOBS=2, GATE_TMP=/tmp/s2a_gate): all 12 steps green, 671 s (docs/handoff/reports/feel_lab__S2a_gate.txt). DONE (round 1).

## ROUND 2 (2026-11-29, after the jury of round 1 gave 4/4/4; their words are in the director's task)
Hand-over folder this time: /tmp/east_r2/ F0..F5.png (same frames as round 1). Work on what they named, no restart.
What they named, all three: the lane top a flat brown band; the black strip between the houses' feet and the lane; the
parapet a black notched bar; the raised slabs / steps / end-wall flank grey boxes ("the vault point is the most
box-like"); the retaining wall's vertical seams (ashlar stretch x 80.4-84.6 and pier 88.8 read as tile patches); no warm
light anywhere after F0; the valley a flat gradient with stamped tree sprites, the mountain a flat cut-out wedge; F1's
blue polygon in the sky gap (the old far card's mountain through the gap x 85.8-88) and the flat terrace wall below
y 3.1 with its ruler top.
### Plan (decided)
- Cards that LIE (pass S2a r2): a card's GLB may lie flat ("facing": "up", the lane's / terrace's / step's / landing's
  tops) or stand side-on ("facing": "west": the flanks the camera sees: terrace 93.5, step 100.5, landing 101.1, the
  gate pier 103.0 above the landing). The shell places a card by position only (geometry is in the GLB), so no shell
  change; C++ LabCard gains `facing` (read, written, validated) so probe-json passes it on; draw_street draws it.
- The back of the lane (z 1.22, front-facing card): from x 78.7 the raised pavement's kerb face (lane -0.46 to 0.14,
  under the houses' feet) and from x 95.4 the parapet (to 0.5, a newel at its start), lit stone. The tile's own parapet
  goes (it showed as the black notched bar above the card).
- West limit of everything new: what the finished stretch's frames see. Frame 70 sees z -0.81 to x 77.86, the tops'
  back edge (z 1.2) to 78.64, z 1.22-1.25 to 78.66, the house tiles (z 2.5) to 79.15, z 3.5 to 79.53. So: tops and back
  card from 78.7; the wall picture replaced from 77.9 (blend to 78.15, seen by no jury frame); layer_front_3.png
  replaced from 79.2 (blend to 79.4).
- One new front render x 78.5..112 (east.py): the townhouse bd_F's right-hand windows lit (room, lamp, curtain), a
  house on the upper terrace at game ~87 (covers the far card's mountain in the gap, two lit windows), a coping on the
  terrace wall, the last house's upper room lit, no parapet in the tile; front_3 amended from 79.2, front_4 from 92.
- The wall: strip.py part wall_m x 77.6..110.6 (rubble without the ashlar and pier 88.8, the drains/ring/plaster/roots
  kept, the gate pier with a plinth and a heavier cap, a 2 m dressed-block face for the pier's flank card at 108.6+).
- strip.py parts tops_e (top-down) and back_e (front) in the strip world (wall objects hidden), with the same window
  lights, so the warm pools fall on the lane and the kerb face physically.
- The view: richer land (fields, groves, a river line), less haze, fewer and grouped trees, a ragged mountain ridge
  with texture; nothing bright behind her flight.
### Round 2 steps
- [x] C++: LabCard.facing (front/up/west/east) read (validated), written by feel_tool probe-json only when not front;
  test_feel_b backdrop_cards checks it (feel_b_tests green, gcc20).
- [x] cozykit/cards.py: card_glb(facing): up (origin the near edge's middle, picture top = far edge), west/east.
- [x] east.py: add_town (T4 house on the upper terrace, terrace coping, LIT_PANES curtain panes + area spills, the
  last house's lantern); RENDER_GX 78.5..112; parapet out of the tile; assemble amends layer_front_3.png from 79.2
  (old pixels from git baa6a6b: the engine-verified tile); view: mat_range (rock/maquis), ragged higher right range
  (alpenglow on its summit), mat_land (Voronoi fields), groves and cypress rows, DEEP_AIR less.
- [x] strip.py: build_round2 (strip world + east houses/lights unseen), build_mid / build_tops / build_back, parts
  wall_m,tops_e,back_e (--round2 / --test-round2 / --assemble-round2), TOP_GAIN 3.2, BACK_GAIN 2.0.
- [x] cozykit/strip.py: patches (wall_m over every face from 77.9, blend to 78.15), lying(): tops (cut around what
  stands on them), west flanks (pier: its own built flank; low ones: rubble + kerb lip), the back card (PNG cut-out).
- [x] draw_street.py: card_corners per facing, painter's order back -> tops -> flanks -> faces, posts clipped by
  the back card's outline.
- [ ] test chain at 100 px/m 16 spp (running: _tmp log /tmp/claude-0/s2a/r2/t_strip100.log)
- [x] test chain at 100 px/m 16 spp: drawn (/tmp/claude-0/s2a/r2/d2): reads as the brief's picture; frames 54/62/70
  pixel-identical to round 1's references once the wall patch starts at x 78.0 (MID_BLEND: a JPEG block boundary
  of serit_16; at 77.9 the tile's last 8-px block changed by +-1). Tuned after looking: window panes less saturated,
  no lime patches on the wall (blotches), flanks lighter (they face the afterglow), view haze far 0.44 / mountain
  0.4, DEEP_AIR 0.52, the land's contour bands and hedge lines painted in deep_air, groves beyond z 760.
- [ ] FINALS running in background: `bash pipeline/previz/street/_tmp/east_final2.sh` (strip round2 parts, assemble,
  east front/band/view, assemble; ~35 min; prints ALLDONE). If the machine restarted: run it again.
  Then: `cd pipeline && python -m cozykit.cards --append-from ../previews/street/east/east.json && python -m cozykit.strip
  && make -C ../native/demo probe_feel`, draw the jury frames into /tmp/east_r2/, tests, gate, PC brief, report.
  NOTE: pipeline/backdrop/serit + SourceAssets bkd_serit_* + assets.json currently hold the TEST pictures' cards.
- [x] FINALS done (wall_m 914 s, tops 265 s, back 107 s, front 511 s, band 300 s, view 544 s); cards appended,
  cozykit.strip 38 cards (serit_0..15 unchanged), probe_feel 44 backdrop cards (11 lying). Frames 54/62/70 pixel-identical
  to round 1's references (F0 = round 1's F0 exactly).
- [x] jury folder /tmp/east_r2/F0..F5.png (F5: stand-in x 99.3, feet 1.5, 1.65 m, #1A1716); all six opened; copies
  previews/feel_lab/east/jury_r2_F*.jpg; PC composites previews/feel_lab/east/frame_<x>.jpg (82..97) redrawn.
- [x] test_* pictures deleted from previews/street/{east,strip}.
- [x] make -C native/demo test JOBS=2: all five configurations green; digests 687493cdf1204f21, e8476e68a6db4556,
  34c1bfed92fb8254, 8425b391d40eb753 unchanged.
- [x] PC brief rewritten for round 2 (lying cards: bounds after import, mips/shimmer, 44 cards); final report rewritten.
- [x] gate (worktree, GATE_JOBS=2, GATE_TMP=/tmp/s2a_gate_r2): all 12 steps green, 604 s (feel_lab__S2a_gate.txt).
  ROUND 2 DONE: hand-over /tmp/east_r2/F0..F5.png; final report and PC brief written.
