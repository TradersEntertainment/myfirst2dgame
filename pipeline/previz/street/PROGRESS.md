# Street frame from generated pieces — progress (read first if you continue)

Package: `pipeline/previz/street/` (run from `pipeline/` with `/opt/sunturn/venv/bin/python -m previz.street.<tool>`).
Cache (git-ignored): `pipeline/previz/street/_cache/` (dec = decoded GLBs, views = four-side thumbs, norm = normalised .blend).
Rules: ONE render at a time, `nice -n 10`, 3 threads (SUNTURN_RENDER_THREADS), open every picture.

## Done
- [x] package, .gitignore, common.py (paths, device/quality from env)
- [x] decode: all 36 pieces (24 kit + 12 earlier) -> _cache/dec (node + cozykit/tools/gltf_decode.mjs)

## Next
- [ ] views (four sides) -> yaw per piece -> pieces.json -> norm -> contact sheet
- [ ] pass01_gurup (1280x720)
- [ ] dusk passes 02.., arrival passes, finals, judge

## What each piece is (fill in from the views)
