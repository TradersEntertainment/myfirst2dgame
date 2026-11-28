# Lale, reduced: the four surreal directions, the strangers, the critics, and what comes next

2026-11-28, character lead. Owner's page (Turkish): `SURREAL_TR.md`.
- Sheet: `previews/character/lale_surreal_yonler.jpg` (2868×3286); 1920 copy: `previews/character/surreal/yonler_1920.jpg`.
- Generator round and final-frame commands: `lale_surreal_gen.json`. PC brief: `docs/handoff/briefs/lale_surreal_pc.md`.
- Report: `docs/handoff/reports/lale__surreal-directions.md`.
- Per-direction design pages: `surreal/{ters_lale,serbest,boya,mermer}.md`. The scout's principles: `surreal/PRINCIPLES.md`.

> **Sahip için tek cümle:** Dört yönden hiçbiri henüz kahraman değil. Öneri, Ters Lale'nin çan paltosunu, Boya'nın
> yüzünü ve Serbest'in "ateşte gölgesi on sekizindeki kız" fikrini birleştirmek. Önce ortak bedeni düzelteceğiz,
> sonra yabancılara göstereceğiz.

**Bottom line: nothing here is good enough to be the heroine yet.**
- Twelve strangers saw the stylised directions. All twelve said some form of "mannequin / doll / blockout /
  unfinished".
- Scores were 4–5 out of 10, the same as the realistic baseline we are leaving.
- What the round did find:
  - one body that reads as a woman at night (Ters Lale; Serbest reads as one too);
  - one face with a person in it (Boya);
  - one surreal idea a stranger could say back (Serbest's shadow), which no stranger has seen yet.

---

## 1. The binding rules (restated; they hold whatever the direction)

1. **Adult.** No big head, no big eyes, no toy, figurine or mascot proportions, no pastel sweetness. About 7.5–8.5
   heads; elongation is allowed. Abstraction must read as sculpture, painting or costume, never as simplification
   for children.
2. **A particular woman,** read as a woman at game size by night: 194 px tall in 1920×1080, and at 40 px. She must
   read without a realistic face.
3. **Arms and hands that act.** She strikes a match, lights a lantern, holds and swings a 1.80 m pole with a flame
   cup, winds a crank and lays a palm on a door.
4. **From LALE.md v2:**
   - 1.66 m tall;
   - her grandfather's man's overcoat, hem about 0.42 m above the ground, with a deep back vent;
   - long dark hair in a doubled braid loop at the nape, tied with lamp wick;
   - a narrow red band at the throat that never flies;
   - the pole;
   - she mirrors with facing.

   The motion bones are braid 4, strands 4, coat 16, bag 2, astrolabe 2 and watch 1.
5. **Light is the mechanic.** She is lit by the game's real lights. Nothing on her emits, unless a rule says how it
   stays honest to "the flame is the visible sun of its pool".
6. **Never a karaltı** (KARALTI.md §1). She has feet on the ground, a shadow, a red point, a loop of hair, and a long
   vertical with a light at its end.
7. **Original.** Keep clear of the Journey traveller, the Gris girl, the boy of Inside and Limbo, Sable, The
   Pathless, the children of Sky, the Monument Valley figures and Momo's tortoise. **A direction that two strangers
   out of three name as one of these is dead.**
8. **True to the place:** an Aegean hill town in Turkey, 2004. Nothing orientalist, folkloric or "exotic".

---

## 2. What was made

Four designers each built a figure by code on one shared kit (`pipeline/_explore/lale_surreal/kit/`). Every figure
uses the same skeleton, the same six poses, the same street, the same lights and the same eight frames:
- F1, night stand;
- F2, run;
- F3, day;
- F4, cover;
- F5, turnaround;
- F6, head;
- F7, silhouettes;
- F8, the three hour pools.

Each designer also made F9, the frame with the baker. The realistic finalist from round 1 was posed through the same
kit as the baseline (`_baseline/`, which has no F9). Serbest made three more frames that show its idea: F10, F10b
and F11.

All frames are draft quality: half resolution, 8–16 samples, CPU.

For the blind test, three fresh strangers per column saw five frames (F1, F3, F4, F5 and F6). They saw no text and
were told no ideas. The two critics saw everything and read the code.

**The sheet.** It has one column per direction plus the baseline, and the same nine rows top to bottom:
1. F1, the whole frame, scaled;
2. F1 at 1:1 around her (what the player actually sees);
3. F2 at 1:1;
4. F4, the cover;
5. F6, the head (plain light | one low flame);
6. F7: stand and run at 194 px, with all five poses at 40 px below them;
7. F8, the hours;
8. F9, with the baker;
9. the idea frame. Only Serbest has one: F10b.

An empty cell means the frame does not exist. I opened the sheet at 1920 and in 1:1 crops of the header, the
crop rows and the silhouette row. The column order is my recommendation order, with the baseline last behind a
thin rule.

---

## 3. The blind tallies (my count, from the verbatim answers)

"Night" is question b, F1 at 194 px. "Day" is question d, F3. "Close" is question h, after F4, F5 and F6.

| | Night: a woman? | Day | Close: sex and age | For whom | Named | Score |
|---|---|---|---|---|---|---|
| **Ters Lale** | **3/3 woman, fairly sure** | 3/3 woman, fairly sure | woman ×3 (one "fairly androgynous"); 18–25, 25–40, 20–30 | teens + adults ×3 | Little Nightmares ×2, Inside ×2, Limbo ×1, Alan Wake ×1, De La Tour ×1 | 4, 4, 5 (4.3) |
| **Serbest** | **3/3 woman, fairly sure** | 2 fairly sure, 1 between fairly sure and guessing | lean woman ×2, lean young man ×1; 20–35, 20–30, 25–40 | teens + adults ×3 | Limbo/Inside ×2 (genre), Little Prince's lamplighter ×2, Little Nightmares ×2, Erzgebirge/Playmobil ×1, De La Tour ×1 | 5, 4, 5 (4.7) |
| **Boya** | man (guessing) ×2, lean woman (guessing) ×1 | man (guessing) ×2, still guessing ×1 | unclear ×3, "a man with a queue" plausible; 30–45 ×3 | teens + adults ×3 | De La Tour ×3, Limbo/Inside ×3 (loosely), Dishonored ×1, Modigliani ×1 | 4, 4, 4 (4.0) |
| **Mermer** | man (guessing) ×2, man (fairly sure) ×1 | man (guessing) ×2, man (fairly sure, less) ×1 | woman ×3; 18–25, 20–35, 20s–early 30s | teens + adults ×3 | Inside ×3, Little Nightmares ×2, **Monument Valley ×2**, Gris ×1, Limbo ×1, Alto's Odyssey ×1, Hammershøi ×1, De La Tour ×1, Little Prince ×1 | 4, 4, 4 (4.0) |
| **Baseline** (realistic) | **3/3 man, fairly sure** | 3/3 man, fairly sure | woman ×3; 30–45, mid-30s–early 40s, 35–45 | teens + adults ×3 | De La Tour ×3, Little Nightmares ×2, Inside ×1, Little Prince ×1, Dishonored/Pathologic ×1 | 4, 4, 4 (4.0) |

**What they would remember** (question f). In all fifteen answers, the first thing is **the lantern's glow**. This is
round 1's tortoise again: the prop wins the cover. After it:
- the bowed or kneeling figure (most answers);
- the red collar: Boya 3/3, Mermer 2/3, Ters Lale 1/3;
- the white cuffs: Ters Lale 2/3;
- negatives: "rubbery legs and hands" (Ters Lale), "the coat like a block" (Serbest), "the twisted bright leg"
  (baseline).

Not one of the fifteen remembered her face.

**Place and year** (question h). For all fifteen, she lives in a European town of the 18th, 19th or early 20th
century: "northern or Eastern European", "Slavic", "Russian or Central Asian flavour" (Ters Lale's stand collar and
cuff trim). **0 of 15 said the Aegean, the Mediterranean or Turkey. 0 of 15 said 2004.** Nobody named anything to
wince at.

**Two corrections to the critics' counts:**
1. **Serbest at night is 3/3 "woman, fairly sure"**, not 2 + 1 leaning. The leaning answers are in close-up (h),
   where one stranger leaned "young man". So at game size Ters Lale and Serbest tie. Ters Lale is the stronger
   silhouette only by the critics' eye and by F7, not by the tally.
2. **Mermer is named as Monument Valley by two strangers of three:**
   - V1: "Gris and some Monument Valley-style minimal characters";
   - V3: "Monument Valley or Alto's Odyssey in their simplified shapes".

   Both critics counted it once. By rule 7, **Mermer is dead.**

**Inside and Limbo** are named in every column, the baseline included, and always for "a small lone figure past a
huge empty wall". That is the kit's staging (a side-on street, a long blank wall, one lamp), not any figure. Watch
it in the level art; it does not count against a direction.

---

## 4. Per direction: the facts, the fatal points, the fixes

### 4.1 Ters Lale (the bell): the body to keep

**Idea.** She is her grandfather's overcoat, belted at the waist and hung like a crown imperial (*ters lale*). In
motion the fronts open like petals, and a pale lining reflects the hour of her pole flame.

**What works:**
- the only 3/3 "fairly sure" in both night and day (tied with Serbest at night);
- F2 (the run) is the best frame of the round: the near front opens back, the tails trail, the pole leads;
- F7 survives at 40 px (bell, loop knob, pole);
- F8 at sunset is close to a painting;
- the name fits grief and fits her, and it is kept out of any motif.

**Fatal or worst** (both critics, and my eye on the sheet):
- **Close up she is a figurine.** A bowl-cut fringe reads as a cap or helmet; there is a tube neck, a mouthless egg
  face, splayed fingers and floating slipper boots. The bell is a rigid cone with no weight.
- **"A woman in a dress".** This is the price of the woman read, and it grows with the bell.
- **Not riggable as built.** `build.py` lofts the coat per pose from a CLOTH table, with petal hinges of 9–120°
  about the side seams. It never reads the 16 coat joints. A spring chain cannot make a 120° rotation about a
  side seam. A skinned 1.5× bell will pinch at the belt and push the hem through the thighs at the jump apex.
- **The lining fails its own proof.** In F8 the whole figure changes colour; I cannot pick the lining out as its
  own colour on the sheet. In F1 it shows nothing. A rule the player cannot see is not a mechanic.
- **Place.** One stranger read the stand collar and the striped cuffs as "Russian or Central Asian".
- **Frames.** In F4 the match is invisible and the left boot is a lump. In the F8 noon panel a black patch shows
  inside the front opening.
- **LALE.md conflict.** §1.3 says "no waist cinch". A tied cloth belt of the coat's own wool is not a cinch, but
  it is a change, and it needs the director's signature.
- **KARALTI.md conflict.** The karaltı's shape is a bell that flares at least 1.4× toward the ground. Ters Lale is
  also a bell. What separates them is the 0.42 m hem with about 50 px of legs below it, plus the belt, the loop and
  the pole. **The hem must never lengthen.**

**Bones.**
- **Coat 16.** The back pair are the vent tails, on springs. The fronts are the petals, and they need 2 hinge bones
  per front rooted at the side seam at the belt, driven by the core from speed and air time, plus one bell-flare
  morph capped at about 1.3×. The springs drive only the hem and the tails, never the petal.
- **Braid 4.** A 0.25 m pendulum loop.
- **Strands 4.** For close shots only.

**Fixes.**
- Keep the silhouette exactly: the belt, the bell that opens into petals in motion, the loop and the pole.
- Make the bell wool: thickness at the hem, two or three gravity folds below the belt, a back vent that parts.
- Hair off the forehead, with a parting and the temple strands.
- A turned-down wool collar; no striped cuff trim.
- The lining: either visible within about 1 m of the pole flame at 194 px in the engine test, or dropped.
- A bigger match flame, with the hand turned to the camera.

### 4.2 Serbest (the two shadows): the idea to keep

**Idea.** Under the moon or the sun her shadow is her own, pole and all. In firelight, from any flame that keeps an
hour that is not now, her shadow is the girl she was at eighteen: a short jacket, one braid, a suitcase, no pole.

**What works:**
- F10 and F10b are the only pictures of the round that could make the owner say "oha".
- It is story-true. She has had no wristwatch since eighteen. LALE §3.2 already names her own last karaltı as
  "the eighteen-year-old: a too-light jacket, the bus holdall, the braid single and short". The shadow girl **is**
  that karaltı, shown from the first night as a shadow only. KARALTI's reunion already "lies down as a shadow cast by
  a flame", so the idea is the ending visible from the start.
- It is playable: shadow gates and ledges, karaltılar that see only the girl, and the finale on the 05:30 bus.
- It is perfectly honest: ordinary darkness from real flames. Nothing emits.
- It gives a clean reading rule: **a karaltı casts no shadow, the living cast their own, Lale casts two.**

**Fatal or worst:**
- **The strangers never saw the idea.** F1 shows nothing of it: the girl's shadow falls on the cobbles, out of the
  game camera's view. So they judged the figure: "Erzgebirge, Playmobil", "a wooden doll", "generic small person
  in a coat".
- **The body is the shared mannequin:**
  - an egg head without a mouth and a peg neck;
  - twig fingers and skate boots;
  - slab coat panels;
  - a white V at the chest read as a "white cravat" (two strangers dated her 18th century from it);
  - a cone in the kneel;
  - the astrolabe "glued to the palm".
- **The idea frames have their own faults:**
  - The suitcase is a boxy toolbox.
  - F11 is too dark, and its suitcase is seen edge-on.
  - The girl is magnified about 3× when the fire is close.
  - A big dark figure on a wall can read as a ghost, which matters in a game whose dark figures are karaltılar.
  - F9 is busy, with four shadows.
- **Engine cost and fragility.** Cycles does it with light linking plus a duplicate of each fire light that lights
  only her. In UE5 that means a hidden-in-game caster with Cast Hidden Shadow, fire lights on a channel that
  excludes Lale, and a second shadowed light per fire for her self-shadow. That doubles the shadowed point lights
  in fire scenes, and lighting-channel support with Lumen and virtual shadow maps is partial. **Untested.**

**Inheritances, named.**
- *Contrast* (2013) made wall-shadow play with a girl its mechanic. Ours differs: the shadow is her own past self,
  it is cast only by flames that keep another hour, and karaltılar cast none.
- Peter Pan has the runaway-shadow trope.
- For a Turkish player, figures on a lit wall will call up Karagöz's perde. That is a quiet root of our own, as long
  as it is never staged as puppetry.

**Bones.**
- **Coat 16:** vent, tails and fronts, with the left front heavier.
- **Braid 4:** the loop's pendulum.
- **Strands 4:** they lift in the run.
- **Bag 2, astrolabe 2, watch 1.**
- **The girl:** the same skeleton with her own mesh and a 3-bone single braid. She is never seen, only cast.

**Fixes.**
- Make the hero frame the idea at game camera: a finished F10b at 1920×1080, with a street-side fire, the girl's
  shadow sharp and only modestly magnified. Show it to strangers as a sixth image and ask "what is happening on
  the wall?".
- Make the girl unmistakably eighteen: a quicker gait, a swinging braid, a soft holdall seen side-on. She is never
  larger than Lale in a hero frame, and always human-shaped with a warm edge, never cloth-like.
- Remove the white V.
- Rebuild the kneel drape.
- Move the astrolabe off the palm.

### 4.3 Boya (the painted figure): the face to keep

**Idea.** A carved woman painted in a few flat colours, who takes the town's real light the way a figure in an oil
sketch does.

**What works:**
- **The only face with a person inside.** Strangers said "tired, closed-off, slightly disdainful" and "a Modigliani
  portrait". It has a mouth, lids and planes, and it acts without facial animation: the light does the acting.
- F8 is the most "art stands in front" image of the round.
- The coat really is lofted on the coat_fl/fr/bl/br joints, so a skinned version is close.
- The paint bakes to an albedo atlas with standard shading.

**Fatal or worst:**
- **At night she is a man,** or the strangers could not tell: 0 of 3 were confident she is a woman.
- Shoulders are still boxy and the coat hangs straight.
- The loop reads as "a lump", "a queue" or "a chain of sausages".
- The temple strands read as spectacle arms.
- The red is a ruffled knotted kerchief, not the signed narrow flat band.
- Bark-noise texture covers every material. "Wooden folk puppet" drifts toward a tourist carving (*turistik*),
  which is where a Turkish player would wince.
- The hands are paddles or tongs. The brass is the brightest point on her in F3.
- **Two light-honesty violations, to forbid:**
  1. the design page proposes the pole flame as a light on her own lighting channel that does not light the world;
  2. a "painter's key" bakes up to 20% top light into the albedo, which contradicts a low flame at her feet.

  Cap the painter's key at 5% or drop it. The pole light must be one real light for her and the world.

**Fixes.**
- Take the face design into the hybrid as marks on a sculpted head, not as painted wood:
  - heavy straight brows, the left cut;
  - heavy deep-set lids;
  - a long nose;
  - a wide thin mouth;
  - the neck 25–30% shorter.
- Optionally, Mermer's red-absorbing blue pigment can go in the lid and brow strokes.
- Keep F8 as the reference for how the town's light sits on any figure.

### 4.4 Mermer (the idol): dead

**Idea.** A calm stone face whose painted eyes come back only in firelight.

**Facts:**
- 3/3 "man" at night.
- Its sentence cannot be said back by anyone who has not been told it: no stranger saw stone, marble or paint.
- 2/3 named Monument Valley, which kills it by rule.
- The kneel drape is round 1's pale "sack" again.

**Salvage only these:**
- the F4 hands (one pinching, one cupping, both lit by the lantern), the best acting hands of the round;
- the plain buttoned coat with a back half-belt, the most 2004-plausible garment;
- the pigment idea, as above.

### 4.5 The baseline (realistic): retired

**Facts:**
- 3/3 "man, fairly sure", both by night and by day.
- A stock face, waxy skin, helmet hair, putty trousers, and a shin through the coat in F4.
- Its one lesson: what reads as adult here is weight (cloth that hangs, a face with fatigue), not realism. In
  firelight its face was "hard, shadowed, a little haunted".

Keep it only as the control in the next blind test.

---

## 5. The recommendation

**A named combination: Ters Lale's body, Boya's face, Serbest's shadow, in one quiet matte sculpted language with
wool weight.**

| From | What | Why |
|---|---|---|
| **Ters Lale** | the belted overcoat that flares to a heavy bell, the fronts opening like petals in run and jump, the loop, the pole | the strongest silhouette at 194 and 40 px; 3/3 woman |
| **Boya** | the face design as carved marks (brows with the cut, lids, nose, mouth), on a shorter, thicker neck | the only head read as a tired adult person |
| **Serbest** | by firelight her shadow is the girl of eighteen | the only surreal sentence a stranger can repeat; story-true, playable, light-honest |

**Why the three do not fight.** Each one acts at a different distance and in a different system:
- the shadow lives in lighting and asks nothing of the surface;
- the bell lives in the outline;
- the face lives in close-ups.

All builds share one skeleton, so heads and coats swap.

**The conflicts, and the rule for each:**
1. **Surface.** Boya's faceted painted wood and Ters Lale's satin give way to one matte sculpted surface. From Boya
   we take only the face design.
2. **Two big dark shapes in a frame.** A flared bell and a large girl's shadow at once is a lot. In authored
   shadow places the fire stands far enough back that the girl is never larger than Lale, and the girl walks
   while Lale may run. Whether the run plus the girl is too much is the owner's eye question.
3. **The lining.** It stays only if the engine test shows it at game size. Otherwise it is dropped, so the coat
   does not carry a second surreal idea.
4. **Scope.** The two critics disagree here: identity (critic 1) or set-piece layer (critic 2).

   **My call: the shadow is her surreal identity in story and marketing, and it appears in play only where a level
   is built for it** (gates, the karaltı that sees only the girl, the bus). It is never a global rule. It is gated on
   the half-day UE5 test. If that test fails, the idea moves to authored cutscenes rendered with the same rule.

**What is still wrong in it:**
- It does not exist yet, and no stranger has seen it.
- Every shared defect is still there: the neck, the hands, the feet, the cone coat, the egg face and the helmet
  hair.
- Place and year do not read at all.
- The bell needs a LALE.md change (§1.3) and sits close to the karaltı's bell; only the leg gap separates them.
- The shadow trick is unproven in Unreal and may read as a ghost.

**The one question for the owner, by eye** (on the sheet, Serbest's bottom cell, F10b): *does the girl with the
suitcase walking the other way on the wall move you: is that the heart of the game, or too much?*

---

## 6. The recommended next round

### 6.1 Linux (character designer; this machine, CPU, draft; about 2 days)
1. **Fix the kit body once,** for everyone:
   - the neck shorter and thicker (neck_01 to head about 0.10 m);
   - a mouth line and deep-set sockets;
   - one sculpted hand in two states (grip, open) replacing the splayed hand, posed for the match, pole, crank and
     door;
   - boots planted with heel weight and no gap;
   - coat panels with wool thickness, folds, pockets, buttons and wear;
   - a real doubled braid loop.
2. **2004 cues:**
   - a knitted pullover at the throat under the narrow flat red band;
   - a turned-down collar;
   - crêpe-soled ankle boots;
   - the nurse's fob watch upside-down on the lapel;
   - no white V, no stand collar, no cuff trim.
3. **Build the hybrid** (`pipeline/_explore/lale_surreal/hybrid/`). The figure is Ters Lale's coat rebuilt on
   bones: springs for the hem and tails, 2 hinge bones per front, a flare morph of at most 1.3×. It carries the
   Boya head marks and the Serbest shadow linking, and it renders the eight kit frames plus:
   - **H1**, the hero frame: finished F10b at the game camera, 1920×1080, with a street-side fire;
   - **H2**, a 2-second run loop (24 frames at 12 fps, as a contact strip and a GIF) with the braid loop swinging,
     the vent and tails opening, and both shadows on the wall. The owner asked that hair "move beautifully", and no
     direction showed motion.
4. **One blind round:** three fresh strangers, with the baseline as the control. Add the question "what is happening
   on the wall?" on H1, plus "what year" and "which country". The gates are 3/3 woman at night at 1:1, nobody naming
   a forbidden figure twice, and at least 2/3 saying something else than "mannequin".

### 6.2 The owner's PC (the PC helper; RTX 3090; brief `lale_surreal_pc.md`)
- the final-quality frames of all four directions and the baseline, through the kit
  (`python -m sheet.final_frames <direction>`): for the owner's eye only, not a new verdict;
- five generator calls (sculpt references: two heads, a hand in two states, a coat), at most 12 calls;
- later, after 6.1, the hybrid's frames and run loop at final quality on the GPU.

### 6.3 Unreal (the shell engineer, on the owner's PC; the core lead for the rig contract)
- **The coat test, 1 day:**
  - a skinned bell coat with springs, hinge bones and the flare morph;
  - a run, jump and vault cycle through three coloured point lights at 194 px;
  - look for the hem through the thigh and pinching at the belt;
  - check whether the lining reads the hour.
- **The shadow test, half a day:**
  - one fire and one moon;
  - a hidden caster, two lighting channels and virtual shadow maps;
  - measure the frame cost, and check whether the girl's shadow survives Lumen.
- Nothing Unreal-side can be tested on Linux.

### 6.4 Money (the owner's call)
A freelance sculptor for one planar head (hers) and one hand in two states. The hands are the verbs of the game
and the weak point of every direction. This is the one paid item both critics would buy; ask the owner only if the
generator references and the code sculpt both fail.

---

## 7. If the owner says yes: what changes in LALE.md and ROUND2.md

**LALE.md** (the director signs; the character designer edits):
- **§1.1:** 7.5 heads (head 0.22 m) becomes about 8 heads (head about 0.206 m), lengthened in the legs and coat,
  not the torso.
- **§1.2:** the face is designed, not generated. It is a sculpted head carrying the listed facts as marks (brows
  with the scar, lids, nose, a wide thin mouth, the two lines between the brows). No catchlights; eyes as shadowed
  sockets with lids.
- **§1.3:** "no waist cinch" becomes "the coat's own wool belt, tied loose; never a corset line".
- **§2.1:** the coat becomes single-breasted, with a turned-down collar, a self belt, and a skirt that flares by cut
  and weight into a bell. The hem stays at 0.42 m, the vent stays, and the lining is conditional on the engine
  test.
- **§3.1:** shape 1 changes from "a dark column that splits below the knee" to "a belted bell that opens below the
  waist"; shapes 2 and 3 stay.
- **§3.2:** add "by firelight she casts two shadows; the second is the girl of eighteen", and add the shadow rule
  for the karaltılar.
- **§3.3:** the red is the narrow flat band (the knotted kerchief is out); its states are kept.
- **§5.3:** add 2 hinge bones per front and a flare morph. That changes `st_rig` and the core lead must agree.
- **§5:** add the girl's 3-bone braid.
- **§6:** no light on a character-only channel; one real pole light; baked "painter's key" no more than 5%.
- **§10:** the pipeline becomes kit-built by code, no generator body. The generator is used only for sculpt
  references.

**ROUND2.md** (the realistic round 2, already generated on the PC on 28 Nov, 03:51–04:24):
- It stops before its blind gate. Its models become references and the control, not candidates.
- Gates 1, 3, 4 and 7 (woman at 1:1 night 3/3; no named heroine; separate fingers; 2004 and here) carry over to the
  hybrid unchanged.
- Gate 8 (remembered before the prop) carries over. The cover must put her gesture before the lantern.
- Gates 5, 6 and 9 (generator nape, reweighted skirt, wax and olive skin) are replaced by the kit's checks: the
  braid roots at `braid_01`; the coat is a separate shell on its own bones; the matte sculpted surface.
- `lale_round2.json` is kept for the record, not run further.

---

## 8. What it means for the townspeople and for the karaltılar

**Townspeople.**
- **The same language.** Each one is a parameter set on the kit, plus one sculpted planar head with a carved fixed
  face (2–3 morphs: lids and the set of the mouth), plus one baked atlas. That is about 1–2 agent-days each, with
  no paid artist and no facial animation.
- Each gets one silhouette mark of their own: the kasket, the white yazma, the apron, the basket.
- They cast **one** shadow, their own.
- **Proof so far.** In F9 every direction's baker separates from her at 194 px. But every baker's apron is a white
  board, and he is not yet the heavy "loaf" of a 60-year-old. That is the townspeople's first fix.
- **What to tell the townspeople's designers:**
  - no bell coat on any woman (the bell is hers);
  - no loop at the nape;
  - no red at the throat;
  - nothing long and lit.

**Karaltılar.**
- **The shadow rule becomes the cleanest read in the game:** no shadow (karaltı), one shadow (the living), two by
  firelight (Lale).
- **Her own last karaltı is the girl of eighteen** (LALE §3.2). In this direction she is seen only as a shadow until
  the finale, which fits the reunion that "lies down as a shadow cast by a flame". The karaltı designers must make
  sure the girl's *shadow* never takes karaltı cloth, and that no karaltı ever casts a shadow.
- **The bell.** A karaltı's bell starts at mid-thigh or mid-shin and reaches the ground with no feet. Lale's bell
  stops at 0.42 m above the ground, over two legs, under a belt. **Never lengthen her hem; never give a karaltı a
  belt.**
