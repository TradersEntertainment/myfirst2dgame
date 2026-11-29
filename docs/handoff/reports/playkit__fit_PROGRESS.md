# playkit stage 1 — progress (read first if you continue)

Brief: `docs/handoff/briefs/play_line_kit_fit.md` + coordinator's widening (2026-11-29): no round 3 soon, every kind
must be served from round 1 pieces joined by code; the ground (wall under the lane, lane top) is in scope; iron first.

Code: `pipeline/playkit/` (run from `pipeline/` as `python -m playkit.<module>`; everything: `bash pipeline/playkit/build.sh`
from the repo root). Cache `pipeline/playkit/_cache/` (git-ignored by `pipeline/playkit/.gitignore`). Pictures
`previews/feel_lab/kit/`. Hand-over `pipeline/playkit/out/`.

## Steps
- [x] 0 Read brief, S2b brief, engine stills, lab code (`st_feel_lab.cpp` zone2_statics / world_view /
  build_zone2_world), `previz/street/pieces.py`, `draw_street.py`.
- [x] decode (cozykit gltf_decode.mjs, SUNTURN_TRIPO_TOOLS=/tmp/sunturn-tripo-tools) -> `_cache/dec/`.
- [x] measure (`playkit.measure`): lamp post, wall lantern, sign, bell, bollard, garden gate, step street, two houses.
- [x] 1 table `playkit.table` -> `out/play_line_table.json`. Finding: ONE sign gallows (x 76.5, arm 8.9 m) in the lab.
- [x] 2 fit `playkit.fit` -> `_cache/kit.blend`, `_cache/fit.json` (23 assets). Check sheet `kit/check_fit.jpg` looked at:
  rule points on features. Fixes made after looking: sign chains (the cut took the board's rim), burner cut wider,
  sign_1/sign_2 share one post at 72.95 (x 70.5-72 had become a fence of three posts).
- [x] 3 per-piece renders `kit/pieces/*.png`, sheet `kit/pieces_sheet.jpg` (looked at). Frames 54 60 62 70 72 79 80
  (`playkit.render frame`, `playkit.compose`); engine still x found by correlation (strip_S_62 is really x ~57,
  strip_S_70 x ~60; hit_13 ~72, hit_15 ~79 weak).
- [x] ground `playkit.ground build`: garden wall's clean back face as one 2.34 m course (two courses read as two walls),
  step street's riser+tread as cope and lane top. Test frame 62 looked at: holds as one rubble wall.
- [x] final chain: check, signpost pieces, 7 iron frames (48 spp), 7 ground frames (32 spp), composites; all looked at.
- [x] 4 export (`playkit.export`): 32 GLBs in `out/meshes/` (1.2-2.9 MB, budgets met) + `out/manifest.json`.
- [x] 5 report `docs/handoff/reports/playkit__fit_study.md`.

STATE: stage 1 DONE. build.sh was written from the steps as they were run one by one; it has not been run end to
end as a whole (syntax checked). Decimated meshes not rendered; nothing run in Unreal.
