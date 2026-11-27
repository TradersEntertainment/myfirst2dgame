# Brief for the PC helper: the tortoise, round 1 — three generated variants and a lantern body

From the creative director, 2026-11-27 (night), package `lokum` of the quality plan (Q07). The owner asked
for the companion tortoise to be made "to the same lengths as the main character" and for him to look like a
real animal: a Turkish player who kept a tortoise notices a wrong one at once. The test model we have
(`pipeline/_explore/tripo_test3/cmn_tortoise`) is the wrong species (studded, spiky forelegs; a glossy, lumpy,
box-like shell). The design is written (`docs/design/character/LOKUM.md`); this round asks the generator three
different ways for the right animal, and once for a fallback lantern body. **Small round: 4 calls, at most 7.**

## Read first
- `pipeline/_explore/lokum/lokum_round1.json` — **the only source of prompts and settings**: `common`,
  `variants` (three entries `trt_r1_a` … `trt_r1_c`: `id`, `idea`, `prompt`, `negative_prompt`, `settings`,
  `what_to_check`), `lantern` (`lan_r1_body`), `from_image` (`trt_r1_img`), `plan`. Use every prompt
  **verbatim**. Never add the game's, the owner's, the town's or the animal's name to a prompt or a task name:
  generic words and the species' scientific name only (the ids are folder names, not task names).
- `docs/design/character/LOKUM.md` §1 (what the animal is), §8 (what the generator is and is not asked for,
  and the checklist the Linux side chooses by).
- Your own reports of earlier sets (`pipeline/_explore/tripo_test3/REPORT.md`,
  `pipeline/_explore/lale_round1/REPORT.md`): the same relay, manifest, statistics script and honesty.

## Credits (important)
This round spends Tripo credits: 4 text-to-model calls at the HD setting with **detailed** texture, at most 3
retries, no rig calls, and whatever export calls the MCP needs to hand you a GLB. The owner approved credit
spending in your session (HANDOFF §2d: "…up to 4,500 credits…", then "you have credit approval, everything
is allowed"). **If your permission system asks again or blocks a call, do not work around it in any way**:
stop, say in your report exactly which call was blocked and what the owner has to type, and do the parts
that need no credits. Never use a pasted API key; only the MCP's own sign-in.

## What to do
1. `git pull` the session branch. Read the JSON.
2. For each of the **three variants**, in order:
   a. `tripo_text_to_model` with the variant's `settings` (HD family, the newest HD version the server
      lists, texture + PBR, `texture_quality` `detailed`, delight, `quad=false`, `face_limit` 36000) and its
      negative prompt. Save `pipeline/_explore/lokum/round1/<id>/model.glb` and the preview
      `model_preview.webp`.
   b. **Look at the preview, the front legs first.** Gate 0 (`plan.gate0_retry`): if it is not one
      animal; if the forelegs carry studs, cones or spikes standing off the skin; if anything is fused on
      the shell (lantern, strap, saddle, candle); if the head is raised on an upright neck; if the face is a
      cartoon's — **one** retry with the same prompt (a new seed); keep both (`model_retry.glb` +
      `model_retry_preview.webp`), say which is better and why. Never more than one retry per variant.
   c. **No** `tripo_rig_model` (the tortoise gets our own quadruped rig). No FBX.
3. The **lantern body** (`lan_r1_body`): `tripo_text_to_model` with its own settings (face limit 10800):
   `pipeline/_explore/lokum/round1/lan_r1_body/model.glb` + preview. No retry.
4. The **image route** (`trt_r1_img`): run it only if its three input pictures exist under
   `pipeline/_explore/lokum/round1/trt_r1_img/input/` when you get there. **They were not made on
   2026-11-27**: expect to skip it and say so.
5. `pipeline/_explore/lokum/round1/manifest.json` (every call: tool, parameters with the full prompt and
   negative prompt, `prompt_verbatim_from_json`, task and model ids, server seconds, `glb_stats.py`
   statistics: triangles, materials, textures and sizes) and `pipeline/_explore/lokum/round1/REPORT.md`:
   - first line in Turkish for the owner: how many operations to look up in Tripo Studio's history for this
     round, with the time window (the tools show no credits);
   - a table: id, the idea in five words, triangles, seconds, retried or not;
   - per variant, from the preview and honestly: the forelegs (flat tiles or studs?), the claws (how many,
     how long, what colour), the dome (high and rounded or a box; where its highest point is), the scutes
     (flat and worn or lumpy), the head (size, eye, mouth), the neck (forward and level or upright), the
     tail end (one scute over the tail or two), gloss, colour, anything fused;
   - which one you would pick from the previews alone and why (your eye counts; the choice is made on the
     Linux boards).
6. File sizes: every file under 8 MB (as before; a larger one goes to `_big/` out of git, say so). Commit and
   push to the session branch when the round is done. No force-push; nothing under `Sunturn/Saved`,
   `Binaries`, `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`.

## Not in this round
No engine import, no shell code, no build, no rig. If another brief is waiting that needs the engine, either
order is fine; this one runs on the server while you wait.

## Final answer
The report's table; your pick; the operations and time window to look up in Studio; anything blocked; the
commit id.

## What must come back to the Linux side
`pipeline/_explore/lokum/round1/<id>/model.glb` + `model_preview.webp` for `trt_r1_a`, `trt_r1_b`,
`trt_r1_c` (and any `model_retry.*`), `lan_r1_body/model.glb` + preview, `manifest.json`, `REPORT.md`, pushed
to the session branch.
