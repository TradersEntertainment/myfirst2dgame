# Brief for the PC helper: Lale, round 1 — generate the eight design variants (and the pole and bag parts)

From the creative director, 2026-11-27 (night). The owner asked (translated): *"Have you prepared the visual
of our main character? I want you to go to extreme lengths over it."* A design team wrote her design and
**eight different answers to "who is she at first glance"** as exact generator prompts. You generate them on
the owner's PC through the Tripo MCP exactly as in test sets 2 and 3; the Linux side then renders every one of
them in our own light and chooses two finalists for a second round.

## Read first
- `docs/design/character/lale_round1.json` — **the only source of prompts and settings**: `common` (the shared
  clauses and the character negative prompt), `variants` (eight entries `lale_r1_a` … `lale_r1_h`: `id`, `idea`,
  `prompt`, `negative_prompt`, `settings`, `what_to_check`), `pole` (three entries), `bag` (two entries),
  `from_image` (two image routes, see step 3), `plan`. Variants a–d are four costumes on one face; e–h are four
  faces and bodies in the baseline costume. Use every prompt **verbatim**. Never add the game's, the owner's or
  the character's name to a prompt or a task name: generic words only.
- `docs/design/character/ROUND1_PROTOCOL.md` — what happens to the models afterwards (so you know what the
  files are for); `docs/design/character/LALE.md` if you want to know who she is.
- Your own reports of the earlier sets (`pipeline/_explore/tripo_test2/REPORT.md`, `tripo_test3/REPORT.md`):
  the same relay, the same manifest and statistics script, the same honesty.

## Credits (important)
This round spends Tripo credits: about 13 text-to-model calls at the HD setting with the texture quality the
JSON asks for, 8 rig calls, 16 exports, and at most 8 retries. The owner approved credit spending in your
session twice tonight ("…up to 4,500 credits…" and "you have credit approval, everything is allowed").
**If your permission system asks again or blocks a call, do not work around it in any way**: stop, say in your
report exactly which call was blocked and what the owner has to type, and do the parts that need no credits.
Never use a pasted API key; only the MCP's own sign-in.

## What to do
1. `git pull` the session branch. Read the JSON. If a prompt is longer than the tool accepts, apply the JSON's
   own shortening rule (`prompt_length_note`) and record it; do not rewrite prompts otherwise.
2. For each of the **eight variants**, in the JSON's order:
   a. `tripo_text_to_model` with the variant's `settings` (HD family, the newest HD version the server lists,
      texture + PBR, the texture quality given, delight, `quad=false`, the face limit given) and its negative
      prompt. Save `pipeline/_explore/lale_round1/<id>/model.glb` and the server preview `model_preview.webp`.
   b. Look at the preview. **Gate 0** of the protocol: if the result is not one figure, has a child's or a
      cartoon's proportions, has a scarf, bun, bag or prop fused on in spite of the negative prompt so that it
      covers the neck or the nape, or stands with the arms at the sides so that it cannot be rigged: **one**
      retry with the same prompt (a new seed); keep both (`model_retry.glb`), say which is better and why.
      Never more than one retry per variant.
   c. `tripo_rig_model` on the better one (topology `biped`, spec `unreal`): `rigged.glb`; then
      `tripo_export_model` to **FBX** and to **GLB**: `rigged_export.fbx`, `rigged_export.glb` (the engine
      imports the FBX; the Linux side reads the GLB).
3. The two image routes in `from_image` (`lale_r1_a_img`, `lale_r1_face_graft_img`) need pictures that the
   Linux side renders. Run `lale_r1_a_img` (`tripo_multiview_to_model`, then the rig and exports as above) only
   if its three input pictures exist under `pipeline/_explore/lale_round1/lale_r1_a_img/input/` when you get
   there; otherwise skip it and say so. `lale_r1_face_graft_img` belongs to round 2: never in this round.
4. The **pole** entries and the **bag** entries: `tripo_text_to_model` each with its own settings, no rig:
   `pipeline/_explore/lale_round1/<id>/model.glb` + preview.
5. `pipeline/_explore/lale_round1/manifest.json` (every call: tool, parameters with the full prompt, task and
   model ids, server seconds, statistics from your `glb_stats.py`: triangles, materials, textures and sizes,
   skin joints) and `pipeline/_explore/lale_round1/REPORT.md`:
   - a table: id, the idea in five words, triangles, seconds, retried or not, rig ok or not;
   - per variant, from the server preview and honestly: what matches the prompt, what does not (age that
     shows, the face, the arm angle of the A-pose, the coat's length and vent, whether the legs exist under
     the coat as far as you can see, the hair shape, the scarf, anything fused that should not be), and the
     points of the variant's `what_to_check`;
   - which two you would pick from the previews alone and why (your eye counts; the decision is made on the
     Linux renders);
   - Turkish first line for the owner: how many credits to look up in Tripo Studio's history for this round
     (the tools show none).
6. File sizes: every file under 8 MB (as before; if one is larger, keep it out of git under `_big/` and say
   so). Commit and push to the session branch as you go (after every two variants is fine): the Linux side
   starts rendering as soon as files arrive. No force-push; nothing under `Sunturn/Saved`, `Binaries`,
   `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`.

## Not in this round
No import into the engine, no shell code, no build. (A separate brief, `demo1_pc_round8.md`, asks for a build
and a replay run; if both briefs are waiting, do this one first — generation runs on the server while you
wait, and the owner asked for her first.)

## Final answer
The report's table; your two picks; anything blocked; the commit ids.
