# Feel lab, pass K — the street stands behind the strip (the backdrop cards in the build)

From the creative director, 2026-11-28. One engineer. Working copy `/home/user/wt/feel-j` only.

## Why
The owner, after his friend played the first packaged build (translated): **"and the background was not like the
one you sent me: boxes, squares, bad; there was no Tripo in it."** The street built from generated pieces exists
only as rendered frames. An artist is rendering it now as a long, straight-on dusk picture cut into tiles
(`/home/user/myfirst2dgame/previews/street/backdrop/`, with `backdrop.json`: per tile its file, layer, world
rectangle x0 x1 y0 y1 in metres, depth z behind the lane, pixels per metre; brief
`docs/handoff/briefs/street_backdrop_for_the_lab.md` in that checkout). **Your job: those tiles stand behind the
playable strip in the engine build, as flat cards that show the picture by their own light, and the strip is
dressed for dusk.** DIRECTION_V2 §4.6d names exactly this: "built as layers: far cards with baked pictures".
You may READ files under `/home/user/myfirst2dgame/previews/street/backdrop/` and copy them into the working
copy; you write only in the working copy.

## What exists that you build on (read these, and little else)
- The asset contract and builder: `docs/TECH_SPEC.md` (assets; "Assets are built only through `pipeline/cozykit`"),
  `pipeline/cozykit/` (how a GLB asset with an emissive material is authored: `glass.py` and the `emit_*`
  conventions), `Sunturn/Content/Sunturn/Data/assets.json`, `Sunturn/SourceAssets/meshes/`.
- How an imported mesh reaches the screen by its asset id, with an emissive strength in nits:
  `Sunturn/Source/Sunturn/Shell/SunturnFrame.h` (the statics and their `AssetId`, `Nits`), `SunturnScenery.*`,
  `SunturnAssetLibrary.*`; how the light maquette's frame fills its statics (`Shell/SunturnProbeDemo.cpp`,
  `Shell/Demo/st_demo_game.*`) and how the feel lab fills its own (`DrawFeelLab`, `Shell/Demo/st_feel_lab.*`).
- How assets are imported on the PC: `Sunturn/Content/Python/sunturn_setup/` (`importer.py`, `materials.py`,
  `manifest.py`); the gate's `setup` and `assets` steps test these on Linux.
- `docs/handoff/reports/feel_lab__J2_final.md` (the state of the lab you start from).

## Deliver
1. **The cards as assets.** A small tool in the pipeline (through cozykit, as the contract demands) that reads
   `backdrop.json` and writes one asset per tile: a flat rectangle of the tile's size in metres whose material
   shows the tile's picture by itself (emissive from the picture, base colour black, no specular, two-sided off;
   alpha from the picture's alpha where the layer has one, by a cut-out, never by blending), under a new asset
   category for backdrops, with ids that say what they are (`bkd_gurup_front_0` …), listed in `assets.json` as the
   contract asks. The pictures stay as they are (no rescaling beyond what a texture limit forces; say the limit you
   assumed and why). `cozykit validate` (the gate's `assets` step) passes.
   If the artist's tiles are not there yet when you reach this step, build and test the tool on a stand-in tile
   you make from `/home/user/myfirst2dgame/previews/street/sokak_gurup.jpg`, and leave the real run as ONE
   command in your report.
2. **The lab shows them.** `probe_feel.json` gains a `backdrop` list (asset id, x, y, z, width, height, nits),
   generated from `backdrop.json` by the lab's own generator (`make -C native/demo probe_feel`); the lab reads it
   and its frame carries one static per card at that place; a card with a missing asset is skipped with one log
   line, never an error. In the lab's portable code and its tests: the list is read, the statics are in the frame,
   the order is far to near. The body, the strike layer and every digest are untouched (prove it: the three
   play-through records still replay to their digests).
3. **The strip is dressed for dusk when a backdrop is present:** the lab starts at the backdrop's hour (dusk; the
   goal's end then slides from dusk to night instead of from day to dusk: choose the hours so that the end is
   still a visible change, and say them); the lane's top takes a dark wet-stone tint instead of chalk; the strip's
   front wall and the test blocks take a dark stone tint; the lab's own posts, bollards, bells and signs keep
   their shapes and stay readable against the picture (check their tints against a dusk picture and adjust).
   The on-screen line "… oyunun görüntüsü değildir" stays.
4. **The Unreal side, thin and conservative.** Nothing there can be run here. Prefer the path the light maquette
   already uses for meshes by asset id; add the fewest lines; every new engine call must be one that
   `docs/ue_api_facts.json` already lists as VERIFIED or KNOWN (the mock compile enforces it). In the setup
   package: the importer imports the new category like the others, and the cards' textures are imported so that
   a dark gradient does not band (name the texture setting you choose and mark it for the PC helper to confirm).
   Name ONE fallback for the case that the picture's own light does not come through the engine's importer (for
   example the setup package's own unlit material with the picture as its parameter), build it if it is cheap,
   and tell the PC helper how to switch to it without a new build.
5. **What ships.** The friends' zip keeps `/Game/Sunturn/Gen/Meshes` out except the backdrop cards: say exactly
   which folders or files the PC helper must leave in place when it moves the meshes out for the cook (a category
   folder of their own makes that one line), and what the container listing must show.
6. **Checks you can make here:** a picture, drawn with the lab's preview tool or a few lines of Python from the
   lab's own frame data and the tiles, of what the engine camera should see at x = 35, 54, 62 and 70 (cards,
   strip, posts, the figure): `previews/feel_lab/street_behind_<x>.jpg`. Open them. They are the PC helper's
   reference for "does the engine show the same".
7. **The PC brief** `docs/handoff/briefs/feel_lab_pc_roundK.md`: pull; the setup's asset import (how it is run on
   that PC and what its log must say for the new assets); `Derle.bat`; the three replays against their digests;
   `Hisset.bat`: four stills at the x positions of point 6, each compared with your reference picture (same
   houses behind, right height, no gap between the lane and the houses' feet, no banding, the picture neither
   blown out nor dim: the helper may tune each card's nits in `probe_feel.json` and reload with F5, and reports
   the values it settled on); the frame rate with the cards; then the friends' zip as round M0-F2 made it, with
   point 5's difference, the proof table, the new zip's path and size, older zips renamed `GONDERME_…`.
   Three Turkish lines for the owner first.

## Done when
`bash tools/ci/gate.sh` (working-tree mode) is green in every step (paste the table); `make -C native/demo test`
passes; your report `docs/handoff/reports/feel_lab__K_final.md` lists every Unreal-side line you added as
"unverified until the PC round", the fallback and how to switch to it, the one command that rebuilds the cards
from `backdrop.json`, and what a player now sees in the first ten seconds.

## Rules
Portable code rules as always in `Core/` and `Shell/Demo/` (C++17/20, no Unreal includes, no exceptions or RTTI,
snake_case functions, no macros). Never run a state-changing git command. Keep
`docs/handoff/reports/feel_lab__K_PROGRESS.md` current after every step. At most 3 build jobs (an artist is
rendering on this machine). The account's weekly usage is nearly spent: read only what a step needs; one full
gate run at the end.
