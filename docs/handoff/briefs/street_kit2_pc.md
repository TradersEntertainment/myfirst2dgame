# Brief for the PC helper: THE STREET KIT, ROUND 2 — fifteen more generated pieces (generation only)

From the creative director, 2026-11-28. A short round: generate, look, record, push. No assembly, no rendering.

## Why
The street built from round 1's pieces was shown to six strangers (`previews/street/BLIND_STREET.md`, summary in
`docs/handoff/reports/street__first-frames.md`): 7 of 10 for the dusk, and nobody said toy, low-poly or AI. What
they did say decides this list: the far town is "a pasted cutout", the lane "a tiled texture", the right third "a
black mass", the cat "a fallen fruit", and not one of six said Turkey first (the tower came back as a bell tower).
The director's rulings: `docs/design/DIRECTOR_NOTES.md` section 25.

## What to do
- `docs/design/env/street_kit_round2.json` is **the only source of prompts and settings** (15 assets, their order
  in `plan.order`, `gate0` with this round's additions). Use every prompt and negative prompt verbatim. Never add
  the game's, the town's, the owner's or a character's name to a prompt or a task name.
- Work exactly as in round 1, section 1 of `docs/handoff/briefs/street_tripo_pc.md`: the call with its
  `settings`; save `pipeline/_explore/street_kit/round2/<id>/model.glb` and `model_preview.webp`; look at the
  preview; Gate 0 (one retry at most per asset, four in the round; keep both files and say which is better);
  `manifest.json` with every call (full prompt, ids, server seconds, `glb_stats.py` numbers); a 2K-texture copy
  under 8 MB in git as `model_2k.glb` where the original is larger (the original under `_big/`, out of git).
- A contact sheet of the fifteen previews: `previews/street/kit_round2_onizleme.jpg`.
- Commit and push after every five assets (session branch, no force-push; nothing from `Saved`, `Binaries`,
  `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`, `.render-venv`, `.render-scratch`).

## Credits
**15 text-to-model calls at HD with detailed textures, at most 4 retries: 19 calls at the very most.** No rig
calls. The owner asked for generated backgrounds in his own words and approved a first round; your permission
system may still ask him for this one: **if it asks or blocks, do not work around it in any way**; stop, say
which call was blocked and what he has to answer. Never use a pasted API key; only the MCP's own sign-in.

## Do not
No Unreal Editor, no build and no render in this round, and none of it while another session builds or the game
runs on this PC.

## Final answer
Three Turkish lines for the owner first (what was made; how many calls to look up in Tripo Studio and in which
time window; which pieces are weak). Then the table (id, seconds, triangles, retried, your honest reading of each
preview: what matches the prompt, what does not, anything fused, any lettering or symbol), what you would ask for
again, anything blocked with its exact text, the commit ids.
