**Sahibine:** Bu tur için Tripo Studio geçmişinde **27 Kasım 2026, 23:22–23:39 (Türkiye saati)** arasındaki
**37 işlemin** kredisine bakın: 13 metinden model (HD, ayrıntılı doku), 8 iskelet (rig), 16 dışa aktarma
(8 FBX + 8 GLB). Araçlar kredi ve bakiye göstermiyor; harcama yalnızca orada görünür. Tekrar deneme olmadı.

*(English: look up 37 calls in Tripo Studio's history, 2026-11-27 20:22–20:39 UTC: 13 text-to-model, 8 rig,
16 export. The MCP reports no credits or balance. No retries.)*

# Lale, round 1 — the eight variants, the pole heads and the bags (PC report)

Brief: `docs/handoff/briefs/lale_round1_pc.md`. Source of every prompt and setting:
`docs/design/character/lale_round1.json`. Every call is in `manifest.json` (parameters with the full prompt,
task, model and export ids, server seconds, `glb_stats.py` statistics, signed URLs with the query string
removed and their expiry, 2026-11-28 ~20:30 UTC).

## Summary

| id | idea in five words | triangles | seconds (generate / rig / FBX / GLB) | retried | rig ok |
|---|---|---:|---|---|---|
| lale_r1_a | night-shift nurse, man's overcoat | 39 338 | 67.9 / 21.6 / 10.7 / 8.8 | no | yes |
| lale_r1_b | his coat, mid-calf, swallowing | 39 792 | 84.6 / 62.6 / 13.1 / 9.5 | no | yes |
| lale_r1_c | thinner body, thicker knit pullover | 41 250 | 70.3 / 28.8 / 8.6 / 5.8 | no | yes |
| lale_r1_d | her own city women's coat | 41 192 | 80.2 / 16.9 / 10.5 / 8.9 | no | yes |
| lale_r1_e | gaunt, hollow-cheeked, could pass forty | 41 308 | 84.0 / 21.8 / 10.5 / 11.7 | no | yes |
| lale_r1_f | solid, broad-jawed, strong shoulders | 39 386 | 89.9 / 16.0 / 13.6 / 11.9 | no | yes |
| lale_r1_g | narrow, sharp, long neck, nose | 41 676 | 76.0 / 73.4 / 21.8 / 11.4 | no | yes |
| lale_r1_h | plain face, heavier lower face | 40 796 | 70.8 / 28.0 / 11.0 / 10.6 | no | yes |
| pole_head_a_cengel_fitillik | iron hook, lidded brass cup | 8 866 | 66.3 | no | — (no rig) |
| pole_head_b_kandil | hook, open lamp-mouth cup | 8 642 | 65.2 | no | — |
| pole_full_test | whole 1.95 m pole, one piece | 17 126 | 60.7 | no | — |
| bag_a_messenger | brown canvas messenger, no strap | 3 764 | 128.6 | no | — |
| bag_b_city_shoulder | plain zip-top city shoulder bag | 3 906 | 130.3 | no | — |

- **Calls:** 13 `tripo_text_to_model`, 8 `tripo_rig_model`, 16 `tripo_export_model`; all `success`, none
  repeated. Server time in total: 1075 s generating, 269 s rigging, 178 s exporting.
- **Settings:** family `hd`, `model_version` `v3.1-20260211` (the newest HD version listed on the day),
  texture + PBR, `texture_quality` `detailed`, `delight`, `quad=false`, `face_limit` from the JSON (42 000 /
  9 000 / 18 000 / 4 000). Every triangle count came out under its limit (no overshoot this time).
- **Prompts:** all 13 prompts and negative prompts were sent **verbatim**: the builder compares the sent text
  with the JSON (`prompt_verbatim_from_json: true` in every entry). The longest is c, 1018 characters; none
  needed the shortening rule.
- **Rig:** biped, spec `unreal`. Every `rigged.glb` and `rigged_export.glb` has one skin with 80 joints in
  UE5-mannequin naming (`root, pelvis, spine_01…05, neck_01/02, head`, the fingers, the twist bones), and no
  animation. The rig task reports its own `model_version` `v3.0-20260909`; recorded as is. "Rig ok" means the
  call succeeded and the skin is there. **The weights are not judged here** (the skirt heat-map belongs to the
  Linux sheets).
- **Exports:** `rigged_export.fbx` (embedded textures, size not set, so the server default; 7.2–7.7 MB) and
  `rigged_export.glb` (`texture_size` 2048, 1.9–2.1 MB). The 4K originals are in `model.glb` / `rigged.glb`.
  Both GLBs are meshopt-compressed and quantised, as in sets 2 and 3.
- **Scale:** every file is a 1-unit box (characters 1.0 tall, +Y up). The protocol scales characters to
  1.66 m and the full pole to 1.95 m.
- **Gate 0:** all eight variants pass. Each is one adult figure with adult proportions. Nothing is fused over
  the neck or the nape. The arms are away from the body. **No retries** were made. e missing its own idea
  (see below) is not a Gate 0 reason, so it was not regenerated.
- **Skipped:** `lale_r1_a_img`, because `lale_r1_a_img/input/` does not exist (brief step 3).
  `lale_r1_face_graft_img` is round 2 only.
- **Blocked:** nothing. No permission prompt or credit block came up.

### Files over 8 MB (git-ignored, in `_big/`, named `<id>_<file>`)
`model.glb` and `rigged.glb` of a, c, d, e, g (8.5–8.9 MB); `model.glb` of `pole_full_test` (10.7 MB) and of
`pole_head_b_kandil` (9.5 MB). They stay on this PC; ask if the Linux side needs them sent another way.
In git: every preview and every `rigged_export.fbx` / `.glb`. Also in git: `model.glb` + `rigged.glb` of b, f
and h, plus `model.glb` of `pole_head_a` and of both bags.

## What all eight have in common (from the server previews, front view only)

- **Neck:** bare in all eight, with no scarf, shawl or roll-neck invented. c's knit has a shirt collar over
  it, not a roll-neck.
- **No invented objects** visible from the front in any variant: no watch, brooch, belt, buckle, strap,
  pouch, bag or hat.
- **Hair:** dark brown, pulled back flat on top in all eight. The nape (knot or bun fused to the collar) cannot
  be seen from the front. It needs the Linux back and three-quarter-back views.
- **Hands:** open at the end of the arms, with fingers apparently apart at preview size. The cuffs end at the
  wrist in all eight, with no sleeve over the knuckles.
- **Legs:** two trouser legs show below the hem and through the open front in all eight. The mid-thigh
  cross-section and the side gap between hem and calves need the renders.
- **Value:** the coat is dark and the trousers clearly lighter in all but d. d's trousers are dark burgundy:
  no step, and a hue. Skin is not orange in the preview light.
- **Back vent:** not visible in any front preview.
- **The comparison is not as clean as planned. Neither the face nor the costume held across prompts.**
  - Faces a–d: four different faces, although they share the face clause. The costume comparison therefore
    mixes costume with face.
  - Coats e–h: the costume baseline asks for a *single-breasted* coat, and only a has one. **e, f, g and h are
    double-breasted** (b and d are too; c is single-breasted).
  - Pullover: the *thin grey wool pullover* shows only in b. a and e–h wear the shirt alone; c has the olive
    knit of its own prompt.
  - Turned-back sleeves: they read clearly on g and e, and as a light cuff on a and h. The grey stripe of the
    lining cannot be seen at preview size.
  - So e–h compare faces on slightly different coats. The Linux side may want to judge the faces with the
    coats masked out.

## Per variant

**a — off a night shift (baseline).**
- **Matches:** the coat is dark, single-breasted, straight-cut and open, just below the knee. The shirt is
  pale grey-green, the trousers khaki and lighter than the coat, the boots brown lace-up ankle boots. The arms
  are about 30° below horizontal, a good A-pose.
- **Does not match:** no pullover. The face reads as about 30 and plain, but slightly model-pretty: groomed
  brows, smooth skin.
- **Checks:** the age read is inside 28–40. It does not read as a child's-game figure. A fashion-model read
  is a mild risk. Whether she becomes a mannequin when posed must be judged in the cover frame.

**b — his coat on her (the long one).**
- **Matches:** the coat comes to mid-calf, darker and double-breasted, with a grey pullover under it (the
  only one that has it). The face is composed, about 30–35.
- **Does not match:** "swallowed by the coat" reads only a little: **the shoulders fit**, and the coat is
  long rather than too big.
- **Arms:** horizontal (T-pose). Fine for the rig, but the furthest from the others' A-pose.
- **Checks:** shoulder collapse when the arms come down is less of a worry than feared, because the coat is
  not oversized at the shoulder. Whether a knee drive reads at mid-calf needs the run silhouettes.

**c — the sleepless body.**
- **Matches:** an olive cable-knit pullover with a shirt collar, under a long grey-brown single-breasted coat.
  The trousers are light, and the legs are clear under the coat. The face is thinner and older, about 35.
  This is the most inward silhouette of a–d, as intended.
- **Arms:** about 20° down.
- **Checks:** she still reads as a person who could run and vault: upright, not frail. The knit reads as
  knitting by texture (vertical cables), not as lumpy geometry, at preview size.

**d — her own city coat.**
- **Matches:** a fitted dark green-grey double-breasted women's coat just above the knee, a white shirt,
  dark burgundy trousers, polished dark shoes.
- **Arms:** about 30° down.
- **Does not match:** this is the smartest look of the four, and the face is the most model-like: strong
  groomed brows, a made-up look.
- **Checks:** to my eye it reads closer to a current fitted coat than to 2004. Side by side with a, a is
  more hers, so **d does not win clearly**. The trousers break the value step (see above).

**e — gaunt.**
- **Matches:** a proper A-pose (about 45°), the coat knee-length and worn, the legs clear.
- **Does not match:** **the idea did not come through.** The face is smooth and young (late 20s), with large
  eyes and no hollow cheeks.
- **Checks:** the "too far" risk did not happen. The opposite one did: she is the second-prettiest face of
  the round. On the brief's own test she fails as *gaunt*, though she passes the age band.

**f — solid.**
- **Matches:** a squarer face and jaw, heavier brows, a slightly broader build. White shirt, double-breasted
  dark coat.
- **Does not match:** the strong forearms are only mildly visible (the coat sleeves hide them). The hair
  looks short or cropped from the front.
- **Arms:** near horizontal.
- **Checks:** "a woman at 40 px?" is **a real risk.** The short-looking hair, the square jaw and the broad
  coat together could read as a man in a coat at game size. Up close the face reads as a woman.

**g — narrow and sharp.**
- **Matches:** slim, with a long neck, a narrow face, a long nose and close, straight brows. It reads as
  briefed. The coat sleeves are turned back with a light lining showing, the trousers grey-brown and lighter,
  the boots lace-up.
- **Arms:** A-pose about 45°.
- **Silhouette:** the best-balanced of the round.
- **Checks:** whether the nose is the strongest thing in profile needs the 194 px profile render. From the
  front it is the dominant feature.

**h — plain.**
- **Matches:** a plain face with a heavier lower face and a wide mouth: the least "pretty" of the round. It is
  a woman you could pass in a corridor.
- **Arms:** A-pose about 40°.
- **Checks:** "plain must not slide to soft or round" holds. The face is heavy and stern, not soft.
- **Risk:** she reads **about 38–42**, at the top of the 28–40 band or just over it.

## The pole heads and the full pole (no rig)

**pole_head_a_cengel_fitillik (hook + lidded cup).**
- **Matches:** the hook and the cup are separate and readable from the side. The lid is a separate hinged
  flap (open in the preview), so it can be cut off at the hinge as its own part.
- **Risks:**
  - The cup sitting on a horizontal tube makes the whole head read like **a long tobacco pipe** more than a
    lantern tool.
  - The hook's tip curls into a small scroll.
  - The shaft stub came out grey, like iron pipe, not oiled ash.
  - The brass is bright new-gold and needs the grade to C ≤ 0.10.
  - The lid's slot is not visible at preview size.
  - Small wire ends hang under the second brass band (probably the "mended with brass wire"); they read as
    drips.

**pole_head_b_kandil (hook + open cup).**
- **Does not match:** the cup came out as **a stemmed goblet standing upright** on the shaft, on a short arm,
  with a pale wick stick in it. That reads like a chalice, the liturgical read the negative prompt tried to
  prevent. It is not "the mouth of an oil lamp".
- **The hook** is long, pale and dominant. At 25 px this head risks reading as a crook, which the JSON counts
  as a failure. Of the two heads, A is the better start.

**pole_full_test.**
- **Better than expected:** the shaft is **straight**; there is no bending and no melting.
- **Problems:**
  - The shaft is pierced with diamond-shaped holes like a flute.
  - The three grip zones came out as pale rings.
  - The head is tiny: a small brass cage cup and a small hook.
  - The bottom end is a small **hatchet-like blade**, not a blunt ferrule, so the ferrule is not clean enough
    to keep.
- **Scale:** the length lies along Z (1.0); ingest to 1.95 m.

## The bags (no rig)

**bag_a_messenger.**
- **Matches:** brown canvas with a flap, two leather straps with metal buckles, and a front pocket with
  scissors in it. **No shoulder strap**, only side rings or clips, so the strap stays ours.
- **Soft sag:** moderate. The canvas creases, but the overall shape is close to a rectangular box.
- **Scissors:** the loops look thin and silver, but they tangle at preview size. Rebuilding them may be
  simpler.

**bag_b_city_shoulder.**
- **Matches:** a zip top, one outside pocket, leather corner patches, side clips and a short top handle. It
  reads as **a city working woman's bag**, not an adventurer's satchel.
- **Colour:** a warm rust-tan, clearly more saturated than bag_a. It needs the grade (C ≤ 0.065).

## My two picks (from the previews alone; the decision is the Linux side's)

1. **g — narrow and sharp, for the face and body.** It is the most specific adult face that is not pretty for
   the camera: long nose, close brows, long neck. Its costume is the closest to the baseline (turned-back
   cuffs, open collar, lighter grey-brown trousers, lace-up boots), apart from the double-breasted front. It
   has the best-balanced silhouette and a clean 45° A-pose for the rig.
2. **c — the sleepless body, for the costume.** It is the most inward and, to my eye, the most "hers" of a–d.
   Its coat is single-breasted, as the baseline asks. The knit reads by texture, the legs are clear, and its
   thinner, older face is a second face candidate too.

- **Close third:** h, the most honest plain face. She may read over 40.
- **Against:** d (leans fashion), e (missed "gaunt": young and smooth), f (risk of a male read at 40 px).
