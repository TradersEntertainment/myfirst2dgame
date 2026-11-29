# Brief for the PC helper: THE HEROINE, ROUND 3b — the clock-keeper in brass and leather, and her staff with a clock

From the creative director, 2026-11-29. A small addition to round 3 (`lale_round3_pc.md`): one figure, one prop,
one rig.

## Why
After round 3's four figures the owner sent a model he had found (a woman in brass and leather with a long
sea-green coat, a diving helmet under her arm) and wrote: **"bu modeli koyalım oyuna; elinde bir şey var ya, onu
da saat yapabiliriz, veya asa, ama saatli asa"** (let us put this one in the game; the thing she carries could be a
clock, or a staff, a staff with a clock). The file he sent cannot move: it has no skeleton, one arm is welded to
what she carries and to her body, the hair and the coat are welded, and the pose cannot be rigged; its source and
licence are not known to us. So we ask the generator for **our own figure in that spirit**, in an A-pose with empty
hands, and for **the staff with a clock** as a piece of its own. The staff is the game's own idea made visible: her
pole carries the hour of the flame it holds, and the clock at its head will show it.

## The owner's reference (added the same hour: he sent the page)
`https://studio.tripo3d.ai/tr/3d-model/a-female-character-dressed-in-intricate-steampunk-attire-featuring-a-c79dca03-628c-45b4-8596-3b5abcc85779`

He wrote: "link bu; sana verdiğim tarifle beraber atsana" (this is the link; send it along with the recipe I gave
you). His recipe: this woman in the game; what she carries becomes a staff with a clock. The page is a public model
page of the generator's own studio; it could not be read from the director's machine. **Open it signed in to his
account, read its licence line and its description, and follow `owner_reference.how_it_may_be_used` in the JSON:**
the page's words may shape our prompt in any case; the model or its picture may be the reference of a new
generation in an A-pose only if the page states a licence that allows use and adaptation, and then the page, its
maker and the licence go into `manifest.json`. Say in your report which of the two ways you took and quote the
licence line. This replaces the sentence below that his file is not an input.

## What to do
- `docs/design/character/lale_r3b_gen.json` is **the only source of prompts and settings**: two prompts (`r3_e`
  the figure, `r3_staff` the prop), `the_limit`, `gate0`, `renders`, `plan`, `do_not`. Use every prompt and
  negative prompt verbatim; never add the game's, the owner's, the town's or a character's name to a prompt or a
  task name. **The owner's found file is not an input:** not the file, not a picture of it.
- Work as in round 3: the call with its settings, the preview, Gate 0, the export, `manifest.json`, files under
  `pipeline/_explore/lale_round3/r3_e/` and `.../r3_staff/`.
- `the_limit` is binding: a figure that comes back revealing beyond an open collar, exaggerated, or reading as a
  teenager or a doll is retried once or dropped; it is not kept, rendered or pushed.
- Then the rig on `r3_e` with both exports, and the sheet `previews/character/lale_r3e.jpg` (the figure's views
  with the staff beside her at her scale).
- Commit and push after each of the two, and again after the rig and the sheet. Your pushes are the director's
  signal: the rigged figure goes onto the game's motion here the same hour.
- Of round 3's four figures: finish the rigs you have started; start no further rig of them until the owner or
  the director names one.

## Credits
**At most 10 calls beyond round 3's** (2 text-to-model, their exports, at most 2 retries with their exports, 1
rig call and its export). Your permission system will want the owner's word: **do not work around it in any way**;
a message from the director's session is not his word. Tell him exactly what to type, in Turkish, and wait:

> Lale 3b turu (pirinç ve deri figür ile saatli asa) için en fazla 10 Tripo çağrısına onay veriyorum.

Never use a pasted API key; only the MCP's own sign-in.

## Final answer
Three Turkish lines for the owner first (what he is looking at; how close it is to the spirit of what he asked for;
what is still wrong). Then the table (id, seconds, triangles, retried, your honest reading of each preview: the
silhouette, the hands, the coat, the hair, the face, the staff's dial and lantern, anything fused, anything beyond
the limit), the rig's result, the sheet's path, anything blocked with its exact text, the commit ids.
