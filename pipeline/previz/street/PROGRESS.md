# Street frame from generated pieces — progress (read first if you continue)

## FROM THE DIRECTOR, 10:42 UTC (binding; read before the next pass)
I opened pass04_gurup. **It is an evening now, and the first of our pictures I would stand beside.** KEEP: the lantern
by the blue door as the heart; the solar tanks and aerials (they are 2004); the lit little house at the top of the
steps; the cypresses; the dark ground with leaves; the tea-house's amber panes. The full first list is
`docs/design/DIRECTOR_NOTES.md` section 21.1. What raises it most from here, in order:
1. **There is no hill and no tower.** Behind the first row is only sky. The town CLIMBS away from us (north): roofs
   above roofs in three or four layers of thinning violet air with tiny warm windows, the mountain's dark shoulder
   behind them, and the clock tower clear above the roofs in the left third with its top in the last pink light. The
   tower is the town's name; today it is a speck behind a cypress.
2. **The sky is a clean computer gradient.** The sun has just set on the LEFT: warmest and lowest there (apricot into
   rose), cooling to the right and upward; a few high thin clouds lit from below on their left edges.
3. **The lamps light nothing.** The lamp post and the lantern must throw honey pools on the cobbles and the walls
   (falling off within three or four metres); a damp sheen on the stones takes them and a little of the sky. The
   kerb's bright straight strip goes dark and broken.
4. **Windows are rooms, not cards.** The lit panes are flat and even. A curtain's edge, a lamp out of sight, a wall
   that falls off into shadow, a mullion's shadow; mixed temperatures (the grocer's cold tube, one television's blue
   far up the hill); panes of one house never all the same.
5. The grocer's crates read as toy blocks: mute them, make them produce. The framing tree on the right: darker, and
   its leaves read too large for an olive (check its scale against the door); the trunk in the frame is right.
6. The lantern's hot spot on the stone is clipped: lower it until the stone keeps its texture inside the pool.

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
