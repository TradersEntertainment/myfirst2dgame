# Tripo test set 2 (new direction), 2026-11-27 (PC session)

**Owner (Turkish):** Lütfen Tripo Studio'daki kredi geçmişine bakıp 1. setin (14 model) ve 2. setin (10 model,
1 rig, 2 animasyon aktarımı, 2 dışa aktarma) kaç kredi tuttuğunu bize yazın; araçlar bunu göstermiyor.

**Status: 10 of 10 models, rig done; walk / idle succeeded on the server but cannot be downloaded through
the MCP.** The first attempt was blocked by the permission check. The owner then approved in this session:
"kredi onayın var her şey serbestsin" ("you have credit approval, you are free to do everything").
`docs/design/DIRECTION_V2.md`, named in the brief, was not on the branch when I started; the brief's own
prompts were the reference.

Files: `<id>/model.glb` + `model_preview.webp` for the ten assets; `v2_woman/rigged.glb` + `rigged_preview.webp`,
`v2_woman/rigged_export.glb`, `v2_woman/rigged_export.fbx`; `manifest.json` (every call: parameters incl. the
full prompt and the negative prompt, task / model ids, server seconds, URL path + expiry, stats incl.
skin joints); `glb_stats.py` (set-1 script plus skins and animation clips). All files ≤ 5.3 MB, 54 MB in total,
all committed; `_big/` unused.

## Calls and credits

15 credit-relevant calls: 10 × `tripo_text_to_model` (HD `v3.1-20260211`, texture + PBR, standard 2K,
delight, `quad=false`, the given face limits, prompt = description + the common tail, the given negative
prompt), 1 × `tripo_rig_model`, 2 × `tripo_retarget_model`, 2 × `tripo_export_model`. Plus free reads (polls,
schemas, motion-preset lists, asset reads). No call used 4K / 8K or any "extreme" tier. **No credit figures:**
no tool reports a price or balance, and no task record carries one.

## Results (Tripo's own previews; soft studio light and contact shadow, so baked light must be checked in Blender)

Every model file: 1 mesh, 1 material, Color + ORM (JPEG) + NormalGL (PNG) at 2048², meshopt + quantised
(`gltfpack 1.2`), **normalised to a 1-unit box with the pivot at the centre**, as in set 1. They will need real-world
scale and a base pivot in our pipeline.

| id | tris (limit) | s | verdict |
|---|---|---|---|
| v2_woman | 77,334 (80k) | 69 | adult, realistic: yes |
| v2_tortoise | 57,180 (60k) | 113 | realistic animal: yes; wrong lamp, no strap |
| v2_house_front | 88,954 (100k) | 130 | realistic, but a whole house, not a facade |
| v2_wall_lantern | 38,666 (40k) | 73 | realistic, but the wrong lamp type |
| v2_workshop_door | 56,250 (60k) | 75 | strong |
| v2_street_cat | 49,704 (50k) | 82 | realistic, but a shard-like fur artefact |
| v2_astrolabe | 47,916 (50k) | 99 | good material, wrong details |
| v2_plane_tree | 93,616 (100k) | 82 | right bark, wrong tree |
| v2_fountain | 58,452 (60k) | 91 | strong |
| v2_flower_pots | 38,646 (40k) | 114 | good, wrong flower species |

- **The direction change worked.** Not one of the ten drifts back to cartoon or toy. Proportions are
  naturalistic, the surfaces are worn (peeling paint, patina, stains, scuffed leather), and the colours are mostly
  muted. The negative prompt and the common tail did their job.
- **v2_woman**: an adult woman with realistic head-to-body ratio; a long rust-brown double-breasted wool coat
  with wear, a red scarf, a canvas satchel with a leather flap across the body, worn boots. The face is
  realistic, calm, slightly heavy; plausible, not glamorised. Wrong or missing: the pose is nearer a
  **T-pose than an A-pose** (arms almost horizontal); **the braid is not visible**; trousers olive green, not
  dark; the blouse barely shows. As a base for our hero it is in the right family. Clean-up: arm angle (or let
  the rig handle it), hair, trouser colour, scale (it is 1 unit tall).
- **v2_tortoise**: a convincing real tortoise with heavy scaly forelegs, a realistic head and a domed shell
  with growth rings. Closer to a sulcata or leopard tortoise than *Testudo graeca* (spiky legs, a
  higher-ridged shell). **The lamp is a hurricane oil lantern, not a small candle lantern, and the leather strap is
  missing**; the lantern simply sits on the shell. Fused into one mesh, so it cannot be swapped without
  re-modelling.
- **v2_house_front**: excellent material read: lime-washed rubble stone ground floor, a timber-framed
  plastered upper floor, a small central bay, wooden shutters, terracotta tiles. But it is **a whole small house (a box
  with sides), not a street facade**; the bay barely projects; **an odd ornament / finial on the roof ridge**
  and **a stray small chair at the right corner** (an extra object). Usable after cutting away the sides and
  junk.
- **v2_wall_lantern**: a wrought-iron scroll bracket with a weathered brass and iron lamp, but it is **a
  hurricane kerosene lamp (glass globe, wire guard), not a four-pane Ottoman street lantern**; the glass
  surface looks crumpled (mesh noise in a transparent part, which will also need a separate glass material).
- **v2_workshop_door**: a peeling dark-green double door with a glazed upper half, a brass handle, a worn
  threshold, a weathered plank sign with a clock face. **The clock face has Roman numerals** (characters,
  though no words). Strongest "real" asset of the set together with the fountain.
- **v2_street_cat**: a realistic ginger tabby sitting upright, good anatomy and posture, but **the fur is built as
  flaky geometric shards** along the body and tail (a typical generator artefact). The whiskers are thin geometry
  (bad at game scale); the nicked ear is not obvious. Needs a re-surface or a fur pass.
- **v2_astrolabe**: convincing worn brass with a suspension ring and rim sockets, but **about 16-18 sockets, not
  twelve**, and the "rete" is a set of crossed rules rather than a pierced plate; the engraving is shallow. If
  the twelve sockets matter for gameplay, it must be remodelled; as a background museum object it is fine.
- **v2_plane_tree**: the **bark is right** (grey / cream / olive mottling), but it is a **thin young tree**, not a
  massive old plane, and the leaves are a few solid orange geometric clumps, not foliage cards. Not usable as a
  hero tree; trees need our own pipeline (cards, LODs, wind).
- **v2_fountain**: a pale weathered marble wall fountain, pointed-arch niche, rosette in the gable, carved
  tympanum, brass spout, moss traces. **A round basin instead of a trough.** Very good.
- **v2_flower_pots**: three weathered terracotta pots on a worn wooden step, magenta and yellow flowers. **The
  flowers read as petunias, not four o'clocks**, a little saturated and plastic; flowers and leaves are solid
  geometry. Good as a background prop.

## Character pipeline (the question "can our people be skinned, animated models?")

- **Rig** (`tripo_rig_model`, topology `biped`, `spec="unreal"`; specs offered: `tripo, mixamo, actorcore, unity,
  unreal, vrm`): success in **26 s**. `rigged.glb`: same mesh (77,334 tris), 1 skin `Armature`, **80 joints**, with
  the pivot now at the feet (Y 0..1). Joint names: `root, pelvis, spine_01-05, neck_01-02, head, clavicle_l/r,
  upperarm_l/r, lowerarm_l/r, hand_l/r, upperarm_twist_01-02, lowerarm_twist_01-02, thigh_l/r, calf_l/r, foot_l/r,
  ball_l/r, thigh_twist_01-02, calf_twist_01-02`, and **full fingers** (thumb 01-03; index / middle / ring / pinky
  metacarpal + 01-03). **This is the UE5 mannequin (Manny / Quinn) naming and hierarchy**, so it should retarget to
  UE5 animations through the IK retargeter, or even share the mannequin skeleton, after a scale fix (the model
  is 1 unit tall; Manny is ~180 cm). No face or hair joints, so the braid and coat skirt would need extra
  bones or physics.
- **Motions**: the server offers 100+ biped presets (`preset:biped:walk`, `idle`, `run`, `sit`, `look_around`,
  `standing_relax`, `wait`, ...), plus `tripo_text_to_motion` (1-5 text segments of 1-10 s) and retargeting.
  Cheapest route used: `tripo_retarget_model` with `preset:biped:walk` and `preset:biped:idle`. Both **succeeded
  in 4-6 s**. **But they could not be downloaded:** the task returns only
  `retarget_result.animation_clip = "creation/algo/mdl/<account>/<task>/tripo_retarget_<task>.glb"` (a storage
  path; HTTP 403 without a signature on both storage hosts), `tripo_list_motion_assets` is empty, and
  `tripo_get_model_asset` on the rigged model still points to the rig-only GLB.
- **Exports** of the rigged model: `rigged_export.glb` (GLB export: 82 nodes, 1 skin, 80 joints, **0 animations**,
  generator "Tripo") and `rigged_export.fbx` (binary FBX: skinned, `Deformer` 163 / `LimbNode` 160, **0
  `AnimationStack`**). So **walk.glb / idle.glb are missing**. As the brief says, I stopped this branch after
  one export each and did not retry. The clips probably appear in the Tripo Studio web UI for download; the MCP
  does not deliver them.
- Verdict on skinning: **yes**, Tripo can produce a skinned, UE5-named humanoid in under a minute. For animation,
  our own clips (or Unreal's mannequin animations through retargeting) look more promising than Tripo's,
  because the MCP does not deliver its clips.

## Honest first impression of set 2

In the new direction Tripo is **much better than in set 1**: every asset reads as a real, adult, weathered thing
with believable PBR materials. It still **does not obey specific details**: lamp type, strap, socket count, flower
species, facade vs house, extra objects. It struggles with **thin and organic detail** (fur shards, crumpled
glass, solid leaves, a thin tree). Worth using for **hard-surface props and architecture fragments** (doors,
fountains, pots, signs, lanterns once the type is right), with a clean-up pass: scale, pivot, cutting junk,
and separate glass. Also for **character bases with the UE5-compatible rig**. Not for trees, fur, foliage, or any
object whose exact details carry gameplay (the astrolabe's sockets).
