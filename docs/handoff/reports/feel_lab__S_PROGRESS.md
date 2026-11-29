# Feel lab pass S, stage 1 (the stone) — progress (read first if you continue)
Brief: docs/handoff/briefs/feel_lab_passS_strip_stone.md. Working copy /home/user/wt/feel-j. Started 2026-11-29.
Render budget ~60 min, one at a time, <=6 small tests first. Cache for new files: pipeline/previz/street/_cache/strip/.

## Steps
- [x] read brief, K report, street PROGRESS BACKDROP, backdrop.json; looked at round-L stills (lower third flat slab)
- [ ] read feel_tool.cpp statics/backdrop, draw_street.py, cozykit/cards.py
- [x] read feel_tool probe_json / dump-strip, draw_street.py, cozykit/cards.py, street backdrop.py
## Plan (decided)
- Blender part: pipeline/previz/street/strip.py (new; backdrop.build() = the round-3 dusk scene exactly, ground
  deleted, houses hidden from camera; a rubble wall from r3.cobbles stood upright at game z -0.8, dressed piers in
  the kerb material, plaster patches, drains, iron rings, roots; damp/moss in its own material). Parts: wall
  (x 24..96, y -4..2.2; brief said 24..78 but the blocks run to 93.6 and the camera sees to ~95), pillar_w/pillar_e
  (end walls' upper parts to y 4 / 6), kerb (separate course at y 8, 0.18 m). Grade = backdrop.grade_card. Output
  previews/street/strip/{wall.jpg,kerb.png,strip.json}; EXRs in _cache/strip/.
- cozykit tool: pipeline/cozykit/strip.py: feel_tool dump-strip (gains z0/z1) -> one card per visible front face
  (+ the void's back, darker), kerb along each top -> pipeline/backdrop/serit/ tiles + backdrop.json (layer 'strip',
  cards.py ids bkd_serit_<n>) + lab_cards.json (probe "backdrop" format) -> feel_tool probe-json --strip <it>.
- [x] code: previz/street/strip.py (own polygonal rubble, not r3.cobbles: the cobbles read as a pebble mosaic in test 2),
  cozykit/strip.py, cozykit/cards.py (layer 'strip' -> bkd_serit_<n>), feel_tool (dump-strip z0/z1, probe-json --strip),
  Makefile (STRIP_CARDS), draw_street.py (--dressed, near cards after the shapes, STILL_X by correlation)
- [x] tests 1-5 (20/100/100/100/50 ppm, 16 spp; logs _cache/strip/test*.log). Fixed after looking: pebbles -> coursed
  rubble; wedge facets (inset now affine); ashlar stripes (world coords); kerb too dark (own paler stone, lip, KERB_LIFT);
  wall gain 2.0 -> 1.4 -> 1.25 (median ~0.06 sRGB vs house ground floors 0.03 median / 0.12-0.16 p75)
- [x] stills' camera x by correlation: body_03 53.0, body_04 54.5, body_07 57.5, body_08 58.0, goal_end_plate 66.5
- [ ] FINAL render running: `bash pipeline/previz/street/_cache/strip/final.sh` (wall, pillars, kerb at 100 ppm 64 spp,
  then --assemble; logs _cache/strip/final.log, assemble.log; prints ALLDONE in final.out). If the machine restarted, run it again.
- then: cd pipeline && python -m cozykit.strip && make -C ../native/demo probe_feel; draw_street.py --dressed; tests; gate
- [x] FINAL render done (wall 533 s, pillars 19 s, kerb 20 s; ~10 min; total rendering this pass ~15 min), assembled
- [x] cozykit.strip -> 18 cards bkd_serit_0..17, assets.json +18; probe_feel regenerated (22 backdrop cards);
  composites previews/feel_lab/strip_dressed_{35,42,54,62,70}.jpg opened (wall quieter than the houses, kerbs read)
- [x] PC brief docs/handoff/briefs/feel_lab_pc_roundS.md; GAP_PLAN rows added
- [ ] make -C native/demo test JOBS=3; gate; final report feel_lab__S1_final.md
- [x] tests green (digests unchanged), gate green 399 s; dead helpers removed; final report feel_lab__S1_final.md. DONE.
