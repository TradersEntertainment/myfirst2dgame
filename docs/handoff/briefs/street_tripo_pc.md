# Brief for the PC helper: THE STREET FROM GENERATED PIECES — a background worth looking at, with things that answer

From the creative director, 2026-11-28. **This round comes BEFORE the feel-lab round** (`feel_lab_pc_round0.md` /
`feel_lab_pc_roundA.md`): do this first, the feel lab after it, in the same session.

## Why
The owner looked at every picture we have shown him and said today (translated from Turkish): **"The backgrounds in
the pictures you sent me are not aesthetic at all. Try using Tripo."** and then **"While you are making it with
Tripo anyway, the background could also hold things that can be interacted with."** He is right: our code-built
houses are boxes, and the small generator test of two days ago (`pipeline/_explore/tripo_test2/`: a house front, a
door, a fountain, a plane tree; picture `previews/_explore/tripo_eval/set2_neutral_stage.jpg`) was far richer than
anything built by code since. You are, for this round, the environment artist: you generate the street's pieces,
assemble ONE street frame from them on this PC's RTX 3090, light it twice, look at every render and improve it until
a person would stop to look, then make it move for six seconds. The game: an atmospheric 2.5D side-on game for
adults; one street of an old hill town on the Aegean coast of western Turkey, autumn 2004; its mechanic is light
(every flame keeps the hour it was lit in), so **light is the subject of every frame**.

## Read first
- `docs/design/env/street_kit_round1.json`: **the only source of prompts and settings** (24 assets: facades, the clock
  tower, two blocks of far town, the interactive pieces, life; `gate0`; `plan`; the pieces that already exist and are
  reused). Use every prompt and negative prompt verbatim. Never add the game's, the town's, the owner's or a
  character's name to a prompt or a task name.
- How generation was done before on this PC (the relay, the manifest, `glb_stats.py`, the honesty):
  `pipeline/_explore/tripo_test2/REPORT.md`, `pipeline/_explore/lale_round2/REPORT.md`.
- How this PC renders (Blender as a Python module, Cycles/OptiX): `docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`
  (`C:\Sunturn\.render-venv`, `SUNTURN_RENDER_DEVICE=GPU`, denoise on the GPU, absolute output paths).
- What we learned about these files in Blender: `pipeline/_explore/tripo_eval/EVALUATION.md` (the occlusion channel is
  empty; glass comes back painted; every file faces its own way and sits in a unit box; decode with
  `pipeline/cozykit/tools/gltf_decode.mjs`; `pipeline/_explore/tripo_eval/ingest.py` and `lookdev.py` show how they
  were loaded, turned, scaled and lit).
- The first frame built by code, which this round replaces as a background: `pipeline/previz/kf1/` (its camera and
  axes are the game's: read how it sets them and reuse them), pictures `previews/kf1/KF1_A.jpg`, and what strangers and
  our meter said of it: `docs/design/DIRECTOR_NOTES.md` §14.6 (last bullet), §16 (first bullet), **§18 (binding:
  morning and evening are never mirror images; the sun has a side)**.
- The true sky of a date and hour: `pipeline/sky/` (pure Python; `python -m sky --help` from `pipeline/`).

## Credits
This round spends Tripo credits: **24 text-to-model calls** at HD with detailed textures, **at most 6 retries**, no
rig calls, export calls only if the tool needs them. The owner asked for this round in his own words today and
approved credit spending for this project earlier. Your permission system may still ask him: **if it asks or blocks,
do not work around it in any way**; stop that step, say exactly which call was blocked and what he has to answer,
and do what needs no credits (the frame can be started with the twelve pieces that already exist). Never use a
pasted API key; only the MCP's own sign-in.

## 1. Generate (start here; commit after every six assets)
In the JSON's order (facades and the tower first). For each: the call with its `settings`; save
`pipeline/_explore/street_kit/round1/<id>/model.glb` and `model_preview.webp`; look at the preview; Gate 0 as the
JSON says (one retry at most per asset, six in the round; keep both files and say which is better); write
`manifest.json` (every call with its full prompt, ids, server seconds, `glb_stats.py` numbers) as in earlier rounds.
A file over 8 MB goes to `_big/` (out of git; say so) and you keep a decimated or 2K-texture copy under 8 MB in git
if you can make one with the tools you have.

## 2. Assemble ONE street frame and light it twice
Write your code as a new package **`pipeline/previz/street/`** (you may create and edit files there and only there
in the pipeline; it must run with `C:\Sunturn\.render-venv\Scripts\python.exe -m previz.street.<tool>` from
`pipeline\`, no absolute paths in the code, outputs under `previews/street/`).

**The camera is the game's** (as in `pipeline/previz/kf1`): side-on, looking north, 21 m from the play plane,
vertical field of view 24.7°, 16:9; +X is screen right (east), +Y up, +Z into the screen (north). **The ground line
sits in the lower fifth of the frame** (raise the look-at height; the first frame wasted its lower half on empty
ground). Depth of field as a lens of f/2.8 focused on the play plane.

**The layout** (metres; x along the street, the facades' fronts at z ≈ +2.5 behind the play lane at z = 0; adjust by
eye, this is the intent):
| x | what | notes |
|---|---|---|
| −16 … −10 | `env_garden_gate` | the bougainvillea is the frame's only strong flower colour |
| −10 … −4 | `env_house_cumba` | **his house**: the faded blue door; beside the door, at 2.4 m, the lit lantern on its arm (`sat_door_lantern` or `env_wall_lantern_arm`); above the door the shop clock `sat_shop_clock` |
| −4 … +2 | `env_bakery_front` | its window is lit from inside in both lightings: a warm room behind steamed glass (your own glass pane, slightly frosted, and a simple room box with shelves and a light: never a flat glowing card) |
| +2 … +7 | `env_step_street` | climbs away into depth between the houses: the eye's way into the picture |
| +3 (z +1.2) | `env_lamp_post` | in front of the facades; lit at dusk |
| +7 … +13 | `env_house_stone` | the balcony; one upper room lit at dusk (a wall, a curtain's edge, a lamp out of sight) |
| +13 … +18.5 | `env_grocer_front` | the awning half out; crates; `env_moped` by its wall |
| +10 (z −1.5) | the plane tree (`v2_plane_tree`) | foreground framing element on the right third; `env_tea_table_chairs` under it |
| second row, z 10–20, raised 3–6 m | `env_house_plaster_stair`, `env_teahouse_front`, repeats of the facades turned and tinted | the hill climbs away from the camera: every row higher than the one before |
| z 30–40, x ≈ −6 | `env_clock_tower` | rises above the roofs in the left third; its dial pale, with OUR hands at 5:17 (hour hand short and broad, minute hand long and thin) |
| z 40–120 | `env_hill_block_a/b` repeated, `env_cypress`, `env_olive_tree` | far town in layers of air, each layer lighter and less contrasted than the one before (aerial perspective is physics: a homogeneous volume or per-layer mist) |
| small life | pots (`v2_flower_pots`, `sat_pots`), `v2_street_cat` on a sill, `env_vine_arbor` over a doorstep, `env_shop_sign` at the grocer, `env_bell_bracket` at the tea-house, `env_shutters_pair` on windows (some open, some closed), `env_roof_solar_aerial` on two roofs, `env_bollard_chain` at the step street's foot |
Walls between and behind pieces, the cobbled lane, kerb, gutter and steps you build simply (reuse `previz/kf1`'s
cobble and plaster materials where they are good). **Nothing may read as a box**: where a generated facade ends, a
neighbour, a wall with a vine, a tree or a shadow covers the cut. Bake or fake ambient occlusion where pieces meet
the ground (the files' occlusion channel is empty).

**Lighting A — GURUP (do this first: it is the picture the owner sees first).** Saturday 8 October 2004, 18:35 local,
the sun just under the western horizon, which is screen LEFT (use `pipeline/sky` for the sun's position and the
sky's colour if it runs here; otherwise a physical sky with the sun at −2° altitude, azimuth 262°). The sky warm low
on the left and cooling to the right and upward; the tower's top and the highest roofs still catch pink light; the
street is in cool shadow; **windows are coming on one by one** (warm rooms, one with the blue of a television, the
grocer's cold fluorescent); the lamp post and his lantern are lit (honey-coloured pools that reach the cobbles and
fall off); thin smoke from the bakery chimney; evening air (a little warm dust in the light, soft edges far away).
**Lighting B — THE ARRIVAL.** Thursday 7 October 2004, 05:17: a waning half moon high in the east (upper RIGHT, out
of frame) gives a silver key; the first paleness of dawn is low on the right; the town is ASLEEP (no lit windows
except the bakery's, where a man has been working since four; no people); his lantern burns by the blue door, as it
has since he died two evenings ago; the tower's dial reads 5:17 because the clock stopped. Night is silver and
legible, never black, never saturated blue: the moonlit walls must be lighter than the sky behind them.

**Render** each at 3840 × 2160, at least 512 samples, OptiX, denoised; and a 1920 copy. **Then work like an artist:**
open every render, name its three weakest areas, fix them, render again; at least three passes per lighting; keep the
passes (`previews/street/passes/`) and a line each on what changed. Things to hold yourself to: a clear value plan (a
few big shapes: sky, lit walls, shadowed street, dark framing tree); depth in at least five layers; the lit windows
and lamps as a composed constellation, not a scatter; the lower fifth alive (gutter, leaves, a wet line, a cat, the
chairs); no blown-out window competing with the lantern; no repeated facade readable as a copy. If
`python -m judge frame <picture> --out <prefix> [--night]` runs here (from `pipeline\`; pure Python), quote its
numbers for the finals (dead bands, hue shares, sky against wall).

## 3. Make it move: six seconds of the street answering (1920 × 1080, 24 fps, 64–128 samples)
In lighting A: the camera drifts 1.5 m to the right (so the layers slide and the depth shows); his lantern's flame
and the lamp post's flame flicker (the light itself varies, not only a card); at 1 s the shop sign is "struck" and
swings on its chains (a damped pendulum, its shadow swinging on the wall); at 2 s a pair of shutters opens and that
room's light comes on; the lamp post's head sways and settles as if just struck; a few plane leaves drift down; the
laundry on one line (build a simple cloth card or two) stirs; the cat's tail moves. Encode
`previews/street/sokak_canli.mp4` (H.264; if no encoder is on this PC, commit every fourth frame as JPEG in
`previews/street/frames/` and say so: the Linux side encodes).

## 4. The interactive pieces as data
`pipeline/_explore/street_kit/round1/interactive.json`: for each asset of group `interactive`, after scaling to
`real_size_m`: its bounding box, the positions of its strike points in its own space (the lantern's open pane, the
bar, the crown, the bracket; the sign's board; the bell; the bollard's ring), and the pivots and axes needed to
animate it (the shutter hinges, the sign's chain pivots, the lantern's hook, the awning's arm joints). Measured on the
mesh, not guessed; say how.

## 5. Report and push
`docs/handoff/pc_runs/<today>/street1/REPORT.md`, with **three Turkish lines for the owner first** (what he is
looking at; how many generation calls to look up in Tripo Studio and in which time window; what is still weak).
Then: the generation table (id, seconds, triangles, retried, your honest reading of each preview: what matches the
prompt, what does not, anything fused, any lettering or symbol); the assembly (what was used where, what was left
out and why); per lighting the passes and what you see in the final, frankly; the clip; the interactive data; what
failed; what you would do with another round (which pieces to regenerate, which to add).
Commit and push to the session branch as you go: the kit's files, your code in `pipeline/previz/street/`,
`previews/street/` (finals as JPEG quality 92; nothing over 8 MB; the 4K finals may be 2 files each). No force-push;
nothing from `Saved`, `Binaries`, `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`, `.render-venv`,
`.render-scratch`; nothing made from Epic's content. **No Unreal Editor or game running while you render** and no
render while you build: finish this round before the feel-lab round starts.

## Final answer
The three Turkish lines; the paths of the two finals and the clip; the generation table in short; what is weak and
what you would regenerate; anything blocked, with the exact text; the commit ids. Then go on to the feel-lab round.
