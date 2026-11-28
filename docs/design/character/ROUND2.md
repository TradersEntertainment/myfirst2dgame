# Lale, round 2: the two finalists, the critic, and the gates

2026-11-28, character designer. Prompts and image routes: `lale_round2.json`. PC brief:
`docs/handoff/briefs/lale_round2_pc.md`. Panel report: `docs/handoff/reports/lale__round1-selection.md`. Sheet:
`previews/character/lale_finalistler.jpg`.

## The two finalists

**1. Sade (round 1's h): face and body.**
- The panel's top score (302.5). It is the only face that three of three strangers called "a nurse" in plain light.
- It is heavy-boned and adult, and it holds in candlelight. V3: "a long face, a strong straight nose, thin lips and
  heavy-lidded eyes … stern, tired and closed off".
- Its faults are the age read (35–45, median 40, against a design age of 31) and every fault round 1 shares.

**2. Onun paltosu (round 1's b): its face, and the long-coat question.**
- The only face inside the target age: plain-light reads of 30–35, 28–35 and 30–35 (median 32). V2: "determined,
  wary and reserved, someone who has been through hardship and doesn't smile easily".
- In plain light, three of three called her a woman.
- h reads 40 and b reads 32. The design's 31 lies between them, so the two finalists put **one question to the
  owner: which face.** The length (knee or mid-calf) is decided by the run silhouettes (seed b2), not by taste.

**I did not take the panel's finalists as written.**
- "h's face in b's costume with a's cut" exists only as a sentence, and no stranger has seen it. Round 2 generates
  it.
- I take only b's face. b's mesh is in a T-pose, double-breasted, and has the worst skirt weights (93 %).

## What the critic said, and what I did

| # | The critic | Decision |
|---|---|---|
| 1 | "Nurse" is a costume read of a wartime nurse | **Accepted.** "Nurse" counts only when no war or pre-1950 decade comes with it. The things that make her a nurse are built in the face pass and the cover (§1–2 of LALE: hands, the yawn, the syringe hold on the match). The upside-down fob watch is ours, as in LALE, and is added to the round-2 cover. |
| 2 | h's game-size pass is 0 of 3 at 1:1 | **Accepted.** Only the 1:1 frame counts, with the braid loop and the red band modelled. The 3× crop is evidence, never a pass. Daylight and the mid-value wall are added. |
| 3 | Paint adds years; the jaw holds them | **Accepted.** h's prompts ask for young-adult fullness under the cheekbones and a firm, rounded jaw. h's image route softens the jaw angle in the mesh (6 mm) before anything is painted. The target is 29–34 in plain light; the gate is 28–40 in both lights. |
| 4 | Finalist 1 is a chimera; finalist 2 is "Abby" | **Accepted for 1:** it is generated four ways and blind-tested. **Rejected in part for 2:** b's face is the age the design needs, so it stays, but "Abby" becomes a gate. Its jaw is narrowed and its chin lengthened in the image route. Answers of the form "X's mother" or "a side character from …" count against a face. **Nothing goes to the owner before the gates** (QUALITY_BAR CH-7). |
| 5 | Eight faces are one generator default; use photographs of real Aegean women | **Diagnosis accepted, remedy declined.** I will not feed a real person's photograph into a generator. A stranger's face becoming our heroine's is a likeness and consent problem, and round 1's rules forbid it. Instead: (a) both image routes start from **our** corrected meshes, so the generator's default head is not the starting point; (b) the face is asked for by its bones; (c) a knot changes the skull's read; (d) a new gate requires that strangers remember a specific feature. If this fails again, a paid human concept painter is the next step, not photographs. |
| 6 | The cover is a picture of the tortoise | **Accepted.** The cover becomes a deliverable with its own gate: the match-lighting frame of LALE; her face lit and three-quarter to camera; the narrow scarf, never a torus; the fob watch; a real wall with a shutter behind her; hands lit only by the match; no sheet of paper. The studio's changes are listed in the JSON (`studio_before_round2`). |
| 7 | The clothes date her before 1950; nothing reads Aegean | **Accepted.** The coat stays (LALE §2.1), but it is said as single-breasted with soft civilian shoulders, and the greatcoat, khaki and period words are negated. Seeds h3 and b3 put the coat over a fine-knit jumper and faded grey jeans to test the year. **If only those seeds pass "what year", I ask the director to amend LALE §2.2/2.5.** Olive skin, near-black hair and dark eyes are asked for and graded in the routes. "Which year" and "which country" become gates. |

## What round 2 produces

Each finalist is generated four ways:
- three text prompts (the same person, said better);
- one multiview route from our own render. Both routes use **the same corrected body**: a's single-breasted coat
  cut to 0.42 m, a back vent, an air gap between coat and legs, b's grey pullover, spread fingers, forearms
  lengthened to 0.50 m and a knot at the nape. So the two routes differ only in the head.

That makes 8 generations, 8 rigs, 16 exports and at most 4 retries (≤ 38 calls). Every result gets a board and a
cover rendered on the owner's RTX 3090 (≈ 20 s each), then two comparison sheets.

Then three fresh blind viewers look at each model, with protocol §3 plus these questions: "man or woman" on the
1:1 night frame, "what year", "which country", and a delayed face recall. Only models that pass go to the owner,
on one sheet with one question each.

**Before the image routes can run,** the studio builds `character.mvinput` and the cover changes.

## The gates a round-2 model must pass to become her

**From protocol §4:**
- median age read within 25–45;
- not "for children" from 2 or more viewers;
- no doll face that a texture pass cannot fix;
- legs under the coat;
- fingers not fused.

**Plus:**
1. **She reads as a woman at game size by night, 1:1:** 3 of 3, with the braid loop and the red band rendered.
   In daylight and on the mid-value wall: at least 2 of 3.
2. **Her age reads within 28–40** in plain light and by the flame. The target is 29–34 in plain light.
3. **Nobody names a famous heroine,** and nobody names a heroine's mother or a side character from a franchise.
   Two viewers naming the same character is a fail; one is a flag.
4. **Her fingers are separate:** four gaps on both hands, and one finger bends without dragging its neighbour.
5. **Her nape takes the braid:** the hair ends clean above the collar, with at least 2 cm of bare neck; the knot
   sits at the low occiput where `braid_01` roots, and does not touch the collar.
6. **The legs can leave the skirt:** the coat is a separate shell, and the mid-thigh section shows two trouser legs
   and a gap. After the strip-and-reweight, no skirt vertex has more than 0.3 leg weight, and the run-passing pose
   shows the knee. The vent shows from the back. The hem is at 0.42 m.
7. **2004 and here:** no year before 1960 from more than one viewer; at least 2 of 3 name the southern or eastern
   Mediterranean, Turkey, Greece or the Balkans; "nurse" is counted without a war attached.
8. **She is remembered:** at least 2 of 3 name a specific feature of her face after a delay, and in the cover they
   name her before the tortoise.
9. **Her skin is not waxy** (CH-5 wax meter); her eyes are dark brown; her skin is olive; the coat is
   single-breasted; nothing invented.

## What I am least sure of
- Whether any text prompt will deliver a knot and a single-breasted coat. Round 1 ignored both. The image routes
  are the real bet.
- Whether multiview keeps a grafted face at all. Round 1 never tested it.
- Whether a 2004 read can come from the body alone, without the bag, the phone or a street of 2004 behind her.
