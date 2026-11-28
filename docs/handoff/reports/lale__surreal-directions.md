# Lale, the surreal round: four directions in front of the owner (character lead), 2026-11-28

## What was made (by me, this step)
- **The comparison sheet:**
  - `previews/character/lale_surreal_yonler.jpg` (2868×3286), with a copy at `previews/character/surreal/yonler_1920.jpg`.
  - Columns: Ters Lale, Serbest, Boya, Mermer, and the realistic baseline behind a thin rule.
  - Nine identical rows: F1 scaled, F1 at 1:1, F2 at 1:1, F4, F6, F7 (stand and run at 194 px, all five poses at
    40 px), F8, F9 and the idea frame (Serbest's F10b only).
  - Turkish titles and one Turkish line per column; nothing else is written on it.
  - Made by `pipeline/_explore/lale_surreal/sheet/make_sheet.py`, with Pillow and the EB Garamond fonts from
    `pipeline/ui/fonts`.
- **The design pages:** `docs/design/character/SURREAL_TR.md` (one page for the owner) and `SURREAL.md` (full).
- **The PC round:**
  - `docs/design/character/lale_surreal_gen.json`, written by `sheet/write_gen_json.py`. It holds five
    sculpt-reference prompts (all under 700 characters, no names) and the final-frame commands.
  - `docs/handoff/briefs/lale_surreal_pc.md`.
- **The final-quality runner:** `pipeline/_explore/lale_surreal/sheet/final_frames.py` (with `sheet/__init__.py`).
  It runs one direction's frames at final quality into `previews/character/surreal/final/<direction>/` and leaves
  the drafts as they are.

**What I looked at.**
- The sheet at 1920 scale, and 1:1 crops of its header, its 1:1 rows and its silhouette row.
- Ters Lale F1, F2 and F7, Boya F6, and Serbest F10b at full size.
- **First version of the sheet:** the 40 px silhouettes ran into the feet of the 194 px row. I fixed it by
  cropping the head-room off the parts and making the cell taller, then checked again.
- **What is still weak on the sheet:**
  - The 1:1 rows are honest but small. That is the point: it is what the player sees.
  - The empty cells (no F9 for the baseline; an idea frame only for Serbest) are large dark blocks.
  - Serbest's F9 is a different composition from the others (its own two-shadow frame).

## The tallies (my count from the verbatim answers; 3 strangers per column)

| | Night (F1): a woman? | Score | Named (forbidden list in bold) |
|---|---|---|---|
| Ters Lale | 3/3 fairly sure | 4, 4, 5 | Little Nightmares, Inside/Limbo (mood), De La Tour |
| Serbest | 3/3 fairly sure | 5, 4, 5 | Erzgebirge/Playmobil, Little Prince ×2, Little Nightmares ×2 |
| Boya | 2 man (guessing), 1 lean woman | 4, 4, 4 | De La Tour ×3, Dishonored, Modigliani |
| Mermer | 3/3 man (2 guessing, 1 fairly sure) | 4, 4, 4 | **Monument Valley ×2**, **Gris ×1**, Inside |
| Baseline | 3/3 man, fairly sure | 4, 4, 4 | De La Tour ×3, Little Nightmares |

**Common to all columns:**
- Everyone said "teens and adults".
- 0 of 15 said the Aegean, Turkey or 2004. All placed her in an 18th- to early 20th-century European town.
- All 15 remembered the lantern first; nobody remembered her face.
- Every column got "mannequin / unfinished".

**Two corrections to the critics:**
- Serbest is 3/3 "fairly sure" at night. The "leaning" answers are in close-up.
- Mermer was named Monument Valley by 2 of 3 strangers, so it is dead by the brief's rule.

Inside and Limbo appear in every column, the baseline included, for the staging (a lone figure past a long wall).
That is the kit's street, not the figure.

## The critics (in brief)
- **Critic 1:** serbest, ters_lale, boya, mermer, baseline. Serbest's shadow is the one idea worth an "oha", but the
  strangers never saw it. The body is a peg doll.
- **Critic 2:** ters_lale, boya, serbest, mermer, baseline. Ters Lale's coat ignores the coat bones and needs hinge
  bones plus a flare morph, about one day of work. Boya's character-only pole light and its 20% painter's key break
  the light rule. Serbest doubles the shadowed fire lights in UE5 and is only partly supported under Lumen.
- **Both:** none is ready. Fix the shared kit body first: the neck, the hands, the feet, the cone coat, the egg
  face and the helmet hair.

## Recommendation
A named combination: **Ters Lale's body and bell coat, Boya's face design as marks on a sculpted head with a
shorter neck, and Serbest's "by firelight her shadow is the girl of eighteen"** as the one surreal idea.
- The shadow is her identity in the story.
- In play it appears only in authored places, gated on a half-day UE5 test.
- Mermer and the baseline are retired. The baseline stays as the control.

**Next:**
1. The kit body pass and the hybrid build on Linux.
2. The hero frame H1 (a finished F10b at the game camera) and a 2-second run loop H2.
3. A blind round against the baseline that asks "what is happening on the wall?".
4. On the PC: the final frames now, five sculpt references, then the Unreal coat test (1 day) and shadow test
   (half a day).

**The owner's one question, by eye, on F10b:** is the girl on the wall the heart of the game, or too much?

## What is unverified
- **The hybrid does not exist.** No stranger has seen it, and no stranger has seen Serbest's idea at all.
- **`final_frames.py` has only been dry-run** (imports and paths) on Linux. No final-quality frame has been rendered,
  and the kit's GPU path has never run on Windows.
- **The Serbest extras under the runner.** `extra.py` reads its output folder from module globals, and I patch
  `OUT` and `PARTS`. If it also writes elsewhere, the final F10, F10b and F11 could land in the draft folder.
- **The Boya baker under the runner.** It is called with an explicit `out_dir`, and I patched its `OUT` too.
- **Whether the generator gives a sculpted reduced head** rather than its stock realistic face is untested.
- **The engine side is untested:** the riggability of the bell coat, the Unreal shadow trick and whether the lining
  is visible.
- **The approvals this needs:**
  - the LALE.md changes in `SURREAL.md` §7 need the director's signature;
  - the coat hinge bones change `st_rig` and need the core lead.

No render was run by me in this step, no process is left running, and no git command was used.
