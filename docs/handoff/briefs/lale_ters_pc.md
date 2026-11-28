# Brief for the PC helper: "Ters Lale" as a whole figure from the generator (three figures, one rig)

From the creative director, 2026-11-28.

## Why
The owner looked at the four surreal directions for the heroine and wrote: **"ters lale görelim bi"** (let us see
the inverted tulip): her grandfather's coat gathered at the waist, opening like a bell when she runs. That direction
exists only as a code-built study that strangers scored 4.3 of 10. He trusts the generator's hand (the street built
from its pieces was the first picture he accepted). This round asks the generator for the whole figure, three times,
and rigs the best one, so that he can SEE her and so that the game's new procedural skeleton has a body to wear.

## What to do
- `docs/design/character/lale_ters_gen.json` is **the only source of prompts and settings**: three prompts (`tl_a`,
  `tl_b`, `tl_c`), `gate0`, `pick`, `renders`, `plan`, `do_not`. Use every prompt and negative prompt verbatim; never
  add the game's, the owner's, the town's or a character's name to a prompt or a task name.
- Work as in your round 2 (`pipeline/_explore/lale_round2/REPORT.md`): the call with its settings, the preview,
  Gate 0, the export, `manifest.json` with every call (full prompt, ids, server seconds, the numbers of
  `glb_stats.py`), files under `pipeline/_explore/lale_ters/<id>/`.
- Then the pick and ONE rig call on it, and the renders the JSON's `renders` asks for (GPU only when no Unreal
  session uses it; another helper may be tuning the game on this PC: check before you render, and wait if it is).
- Commit and push after every figure (session branch, no force-push; nothing from `Saved`, `Binaries`,
  `Intermediate`, `DerivedDataCache`, `Content/Sunturn/Gen`, `.render-venv`, `.render-scratch`).

## Credits
**At most 12 calls** (3 text-to-model, their exports, at most 2 retries, 1 rig and its export). Your permission
system will want the owner's word for this round: **do not work around it in any way**; say exactly what he has to
type, in Turkish, and wait. The street kit's second round is still waiting for his word in your session: say both
in one message so that he can answer once. Never use a pasted API key; only the MCP's own sign-in.

## Final answer
Three Turkish lines for the owner first (what he is looking at; which of the three you would keep and why; what
is still wrong with her). Then the table (id, seconds, triangles, retried, your honest reading of each preview),
the pick and the rig's result (bones, does the hem move or tear), the sheet's path, anything blocked with its
exact text, the commit ids.
