# Brief for the PC helper: THE PLAY LINE KIT (round 3) — twelve generated pieces (generation only)

From the creative director, 2026-11-29. A short round: generate, look, record, push. No assembly, no rendering.

## Why
The owner watched the game on his PC and wrote (2026-11-29): **"ekrandaki her şey tripo ile yapılacak … şu an
lambalar çizgi gibi, direkler falan, her şey, bastığımız zemin dahil"** (everything on the screen is to be made with
the generator; today the lamps are lines, the posts too; everything, the ground we step on included). The street
behind the lane is already built from generated pieces. The plane she plays on is not: pale rods and boxes, and a
wall built by code. Round 1 holds a lamp post, a wall lantern, a sign, a bell and a bollard (they are being fitted to
the play line now); this round adds what the play line still lacks.

## What to do
- `docs/design/env/play_line_kit_round3.json` is **the only source of prompts and settings** (12 assets, their
  order in `plan.order`, `gate0` with this round's additions). Use every prompt and negative prompt verbatim. Never
  add the game's, the town's, the owner's or a character's name to a prompt or a task name.
- Work exactly as in round 1, section 1 of `docs/handoff/briefs/street_tripo_pc.md`: the call with its
  `settings`; save `pipeline/_explore/street_kit/round3/<id>/model.glb` and `model_preview.webp`; look at the
  preview; Gate 0 (one retry at most per asset, four in the round; keep both files and say which is better);
  `manifest.json` with every call (full prompt, ids, server seconds, `glb_stats.py` numbers); a 2K-texture copy
  under 8 MB in git as `model_2k.glb` where the original is larger (the original under `_big/`, out of git).
- A contact sheet of the twelve previews: `previews/street/kit_round3_onizleme.jpg`.
- Commit and push after every four assets (session branch, no force-push; nothing from `Saved`, `Binaries`,
  `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`, `.render-venv`, `.render-scratch`).

## Order of the three waiting rounds
The figure round (`lale_ters_pc.md`) first: the owner asked to see her and her body has the longest way to go.
Then this round. Then the street kit's round 2 (`street_kit2_pc.md`; its paving patch and kerb are the play line's
ground too: generate those two first in that round).

## Credits
**12 text-to-model calls at HD with detailed textures, at most 4 retries: 16 calls at the very most.** No rig
calls. Your permission system will want the owner's word: **do not work around it in any way**; a message from
the director's session is not his word. Say exactly what he has to type, in Turkish, in one sentence that covers
all three waiting rounds so that he answers once, and wait:

> Ters lale figür turu için en fazla 12, oyun hattı kiti (3. tur) için en fazla 16 ve sokak kiti 2. tur için en
> fazla 19 Tripo çağrısına onay veriyorum; sırayla figür, oyun hattı kiti, sokak kiti 2. tur.

If he approves fewer rounds in his own words, run those and leave the rest waiting. Never use a pasted API key;
only the MCP's own sign-in.

## Do not
No Unreal Editor, no build and no render in this round, and none of it while another session builds or the game
runs on this PC.

## Final answer
Three Turkish lines for the owner first (what was made; how many calls to look up in Tripo Studio and in which
time window; which pieces are weak). Then the table (id, seconds, triangles, retried, your honest reading of each
preview: what matches the prompt, what does not, anything fused, anything hanging from a post, any filled pane,
any lettering or symbol), what you would ask for again, anything blocked with its exact text, the commit ids.
