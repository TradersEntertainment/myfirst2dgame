# playkit stage 1 — progress (read first if you continue)

Brief: `docs/handoff/briefs/play_line_kit_fit.md` + coordinator's widening (2026-11-29): no round 3 soon, every kind
must be served from round 1 pieces joined by code; the ground (wall under the lane, lane top) is in scope; iron first.

Code: `pipeline/playkit/` (run from `pipeline/` as `python -m playkit.<module>`). Cache `pipeline/playkit/_cache/`
(git-ignored by `pipeline/playkit/.gitignore`). Pictures `previews/feel_lab/kit/`.

## Steps
- [x] 0 Read brief, S2b brief, engine stills (roundN hit_07, hit_13; roundS strip_S_62, strip_S_70), lab code
  (`st_feel_lab.cpp` zone2_statics / world_view / build_zone2_world), `previz/street/pieces.py`, `draw_street.py`.
- [x] decode: the 9 pieces decoded with cozykit's gltf_decode.mjs (SUNTURN_TRIPO_TOOLS=/tmp/sunturn-tripo-tools)
  into `_cache/dec/`.
- [x] measure: `playkit.measure` (profile + front view with grid) for lamp post, wall lantern, sign, bell, bollard.
- [x] 1 table: `playkit.table` -> `pipeline/playkit/out/play_line_table.json` (19 things + door lamps + ground blocks).
  Finding: the lab draws ONE sign gallows (post x 76.5, arm 8.9 m) since pass M appended sign_3/sign_4.
- [ ] 2 fit (iron)
- [ ] 3 renders per piece + frames 54/62/70/80
- [ ] ground (wall + lane top from stone pieces)
- [ ] 4 export + manifest
- [ ] 5 report
