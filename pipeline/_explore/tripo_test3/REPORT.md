# Tripo test set 3: the look frame's assets ("Saatli, 05:17"), 2026-11-27 (PC session)

**Owner (Turkish):** Lütfen Tripo Studio'daki kredi geçmişine bakıp 1., 2. ve 3. setin kaç kredi tuttuğunu yazın;
araçlar bunu göstermiyor.

Prompts **verbatim** from `docs/design/LOOK_FRAME_BRIEF.md` §3; negative prompt `docs/ART_DIRECTION.md` §11.4;
settings §11.5: `tripo_text_to_model`, HD `v3.1-20260211`, texture + PBR, `standard` (2K), delight, `quad=false`, face
limit = cinematic budget − 10 % (character 54k for chr_lale, townsfolk 27k for chr_neighbour, creature 36k for the tortoise and
the cat, medium prop 36k for the lanterns, door, clock and pots, small prop 10.8k for the Lokum lantern and the bag).
Approval: the owner's "kredi onayın var her şey serbestsin" ("you have credit approval, you are free to do everything"); no call was blocked.

**Calls: 14** = 10 models + 1 retry (the cat, fur shards) + 1 rig (`chr_lale`, biped, spec `unreal`) + 2 exports (GLB, FBX).
No 4K / 8K / extreme tier. No credit figures (the MCP exposes none). Files: `<id>/model.glb` + `model_preview.webp`,
`cmn_street_cat_loaf/model_retry.glb` + preview, `chr_lale/rigged.glb` (80 joints, UE5 mannequin names, as set 2),
`chr_lale/rigged_export.glb` / `.fbx`, `manifest.json` (every call, parameters, ids, seconds, URL path + expiry,
stats), `glb_stats.py`. Every model file: 1 mesh, 1 material, 2K Color + ORM + Normal, meshopt + quantised,
**1-unit box, pivot at the centre**, so it needs rescaling to the real size, a base pivot and decompression at ingest.

| id | tris (limit) | s |
|---|---|---|
| chr_lale | 51,136 (54k) | 71 |
| chr_neighbour | 26,306 (27k) | 75 |
| cmn_tortoise | 35,622 (36k) | 93 |
| cmn_lokum_lantern | 9,596 (10.8k) | 128 |
| sat_door_lantern | 33,800 (36k) | 85 |
| sat_workshop_door | 31,558 (36k) | 83 |
| sat_shop_clock | 35,064 (36k) | 88 |
| cmn_street_cat_loaf | 35,824 → retry 34,744 (36k) | 90 / 73 |
| sat_pots | 35,094 (36k) | 93 |
| chr_lale_bag | 10,042 (10.8k) | 92 |

## Per asset (matches / does not / clean-up)

- **chr_lale**: matches: an adult woman, realistic; long charcoal-brown wool coat, madder-red scarf, linen collar, dark
  trousers, worn boots, hair tied low, calm face, mouth closed. Does not: the arms are about 20° below horizontal,
  not 40° (near a T-pose); no loose strands visible; the coat reads charcoal-grey with little brown. Clean-up: none
  needed for rigging (the rig worked, 80 joints); the colour grade at ingest.
- **chr_neighbour**: matches: a seated woman of about seventy, dark cardigan, faded printed dress, thin white
  headscarf tied at the nape, a glass in her hand, calm face. Very convincing. Does not: the "tea glass" is an
  opaque green goblet on a stem, not a clear tulip glass; she sits on nothing (the legs merge into a block under the
  dress). Clean-up: replace the glass with a code-built one; give her a seat.
- **cmn_tortoise**: matches: **no lantern, no strap** (as asked), a real animal, head extended, olive-brown and honey.
  Does not: spiky, scaled legs again (sulcata / leopard, not *Testudo graeca*); the shell reads glossy and lumpy; the
  resin-mended crack is only scattered dark lines. Clean-up: raise roughness; possibly regenerate with "smooth
  scaled legs, low dome" wording.
- **cmn_lokum_lantern**: matches: a small square brass candle lantern, four clear panes, candle stub, domed vented
  cap, top ring. Does not: the brass is bright saturated new gold, not tarnished; soft "melted" edges; no wax drips;
  the glass is not a separate material. Clean-up: re-grade the brass, split the glass into the `glass` slot (as the
  brief planned), maybe rebuild in code.
- **sat_door_lantern**: matches: a hexagonal hand-made brass lantern, six panes, a thick candle, a pierced domed cap
  with a ring, a little door with a handle. Does not: the brass is too bright and new; the replaced pane and the
  solder do not read; no soot. Clean-up: re-grade, `glass` and `emit_fire` slots at ingest.
- **sat_workshop_door**: matches: grey weathered vertical planks, faded blue left only in the cracks, forged strap
  hinges and studs, a worn brass knob, an iron keyhole plate, a pale strip at the bottom. Does not: **a double door**
  (one 0.90 m door was asked) and a timber lintel on top ("no frame"). Clean-up: cut the lintel; one leaf, or accept a
  double door in the layout.
- **sat_shop_clock**: matches: round, white enamel dial, black numerals, brass bezel, the small semicircular window above
  the centre, fine cracks. Does not: **it has hands** ("no hands" was asked; they would have to be cut away); the
  numerals are garbled (12, 2, 3 malformed). Clean-up: dial texture repainted (or the dial made in code), hands deleted.
  The case is usable.
- **cmn_street_cat_loaf**: first try matches the pose (a sleeping ginger-and-cream tabby, curled, eyes closed), but a
  **spiky fur fringe** along the whole outline (the shard problem). **Retry with "smooth short coat, clean simple
  surface" fixed it**: a clean silhouette and faded stripes; only the whiskers are thin geometry. Use `model_retry.glb`.
- **sat_pots**: matches: three terracotta pots of three sizes, empty, salt bloom, a little moss. Does not: the salt
  bloom is raised white blobs rather than a bloom; the wire mend hardly shows; the colour is still a fairly saturated
  orange. Clean-up: a texture pass (desaturate, bloom as a texture).
- **chr_lale_bag**: matches: a worn canvas holdall, handles darkened by hands, leather straps and corner patches.
  Does not: studs on the straps (not asked). Good as it is.

## First impression of set 3

The look-frame prompts and the §11.4 negative prompt keep Tripo in the right world: every asset is adult, real and
weathered. The people (chr_lale, chr_neighbour) are the strongest results Tripo has given us. The cost is still
**details**: Tripo invents hands on a clock that must have none, doubles a door, makes metals new and saturated, and
fuses accessories. The prompt fixes that worked: excluding the lantern and strap from the tortoise worked, and the
"smooth short coat" wording removed the fur shards. Plan on a code or ingest pass for every driven part (glass,
clock hands and dials, flames) and a colour grade at ingest.
