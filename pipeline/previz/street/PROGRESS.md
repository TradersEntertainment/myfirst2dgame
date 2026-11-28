# Street frame from generated pieces — progress (read first if you continue)

## FROM THE DIRECTOR, 10:35 UTC (binding; read before the next pass)
I opened `previews/street/passes/pass01_gurup.jpg`. The pieces are right and stay. The picture is not an evening yet:
read **`docs/design/DIRECTOR_NOTES.md` section 21.1** (added after you started) and work down its list in order:
(1) not a fog at noon: a dusk value plan in four shapes, thin air that only steps the layers; (2) light is the subject:
the lamp post, his lantern, rooms coming on as ROOMS, composed as a line for the eye; (3) the ground is a computer tile;
(4) the steps climb into a blank wall; (5) the plane tree is loose leaves in a corner; (6) the generated surfaces carry
baked daylight: grade them; (7) the bakery pane, the tower and the far town are missing from the frame.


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
