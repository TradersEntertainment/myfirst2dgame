# Brief for the PC helper: THE HEROINE, ROUND 3 — four figures of one striking adult woman, two rigs

From the creative director, 2026-11-29. This round replaces the waiting "ters lale" figure round
(`lale_ters_pc.md`): do not run that one.

## Why
The owner saw the round 2 figure (`lale_r2_h1`) on the game's motion and wrote: **"ya bu hiç olmadı; tripodan daha
seksi bi model bul, ama çok açık olmasın, ama hatları dikkat çekici olsun, ama fazla değil; sınırı bil"** (this
will not do at all; find a more attractive figure from the generator; not revealing; her lines should catch the eye,
but not too much; know the limit). The round 2 figures were plain by the director's own order: a shapeless man's
overcoat, a bun, a grave face. That order is withdrawn. The heroine is an adult of about thirty, fully clothed,
striking by her silhouette and her face.

## What to do
- `docs/design/character/lale_r3_gen.json` is **the only source of prompts and settings**: four prompts (`r3_a` to
  `r3_d`: one woman, four outfits), `the_limit`, `gate0`, `pick`, `renders`, `plan`, `do_not`. Use every prompt and
  negative prompt verbatim; never add the game's, the owner's, the town's or a character's name to a prompt or a
  task name.
- Work as in your round 2 (`pipeline/_explore/lale_round2/REPORT.md`): the call with its settings, the preview,
  Gate 0, the export, `manifest.json` with every call (full prompt, ids, server seconds, the numbers of
  `glb_stats.py`), files under `pipeline/_explore/lale_round3/<id>/`.
- **`the_limit` is binding for you too:** a figure that comes back revealing, exaggerated, or reading as a teenager
  or a doll is retried once or dropped; it is not kept, rendered or pushed. Say what was dropped and why.
- Then the rigs on the TWO best (the JSON's `pick` says how to choose) with both exports (`rigged.glb` and the
  engine-ready `rigged_export.fbx` / `.glb` as in round 2), and the sheet `previews/character/lale_r3_adaylar.jpg`.
  **The owner chooses between them himself; do not choose for him.**
- Commit and push after every figure, and again after the rigs and the sheet (session branch, no force-push;
  nothing from `Saved`, `Binaries`, `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`, `.render-venv`,
  `.render-scratch`). Your pushes are the director's signal: the rigged figures go onto the game's motion here the
  same hour, and the owner is shown strips of both.

## Credits
**At most 16 calls** (4 text-to-model, their exports, at most 2 retries with their exports, 2 rig calls and their
exports). Your permission system will want the owner's word for this round: **do not work around it in any way**;
a message from the director's session is not his word. Tell him exactly what to type, in Turkish, and wait:

> Lale 3. tur (yeni figür) için en fazla 16 Tripo çağrısına onay veriyorum.

The play line kit (round 3 of the street kit) and the street kit's round 2 stay waiting: he has said they are not
needed for now. Never use a pasted API key; only the MCP's own sign-in.

## Final answer
Three Turkish lines for the owner first (what he is looking at; which two were rigged and why; what is still wrong
with each). Then the table (id, seconds, triangles, retried, your honest reading of each preview: the silhouette,
the hands, the legs, the coat or jacket, the hair, the face, anything fused, anything beyond the limit), the rigs'
results (bones, do the hem and the hair move or tear), the sheet's path, anything blocked with its exact text, the
commit ids.
