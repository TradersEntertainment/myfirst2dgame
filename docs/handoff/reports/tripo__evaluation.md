# Report: evaluation of the Tripo test sets in Blender (single agent, 2026-11-27)

Full write-up (Turkish summary first): `pipeline/_explore/tripo_eval/EVALUATION.md`. Pictures:
`previews/_explore/tripo_eval/` — look first at `set2_neutral_stage.jpg`, `hd_neutral_stage.jpg`,
`overview_game_camera.jpg`, then `ingested_overview.jpg`, `night_practicals.jpg`.
24 files measured (14 of set 1 with toy prompts, 10 of set 2 in the new direction); 8 ingested files committed
under `pipeline/_explore/tripo_eval/ingested/`, all passing `cozykit.validate`.

## The three findings that matter
1. **The prompt decides the look; clean-up cannot.** Set 1's distance from the new direction is in proportion
   and surface design. Set 2 (material-and-age wording, a negative prompt that names cartoon traits) came out
   adult and believable on the first try. Image input steers even harder — and copies everything in the picture
   (blur, light, a tree in front) as geometry.
2. **Always use HD; never Smart Mesh.** HD files are watertight single shells with clean UVs and take our light
   like our own assets; decimated by us from 48k to 3.9k they keep 98–99 % of the silhouette (down to about 39k
   the loss is nil). Smart Mesh files are different designs, multi-shell, leaky, with fragmented UVs.
3. **Tripo's maps have gaps:** the occlusion channel is EMPTY in all 24 files (bake AO at ingest); glass comes
   out as painted opaque white (glazed objects need a glass slot); every file faces its own way; 1024 px is
   enough for small and medium props (2048 and 1024 indistinguishable at 2.2 m), buildings fall short
   (59–118 px/m against about 210–235 needed at 4K).

## Recipe (cinematic profile)
- Small props and clutter: **use** (HD, face limit 20–30k, standard textures, ingest at 1024 with full maps).
- Animals that are not heroes: **with care** (real-animal wording or image-to-3D from a photograph; then try
  the rig).
- Building pieces (doors, fountains, lanterns, brackets): **use**. Whole buildings, landforms, trees, foliage,
  fur: **do not use** — build massing in code with tiling materials.
- Hero characters: **base mesh only**.
- Always: HD, `delight` on, a per-file turn, AO bake, a glass and metal split.

## What the kit's ingest lacks (measured)
With the ORM dropped, roughness falls back to 0.5 for every file (real values 0.27–0.95); it exports the empty
AO channel as an occlusion map; it does not weld split vertices before decimating; it cannot size four-legged
animals by shoulder height; it has no metal-slot split. (Passed on to the KF1 artist, who may fix them.)

## Not done
Nothing was checked in Unreal (normal-map green channel, occlusion with Lumen, Nanite, texel density at 4K).
