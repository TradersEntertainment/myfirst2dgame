# Lale, round 1: the selection panel (art director and character lead in one), 2026-11-28

**Özet (sahibine, altı satır):**
1. Sekiz adayın hiçbiri bugün olduğu gibi oyuna giremez. Yedisinde parmaklar kaynamış, hepsinde saç plastik bir kask, hepsinde paltonun eteği bacaklara yapışık. 2. turdan geçecek olan modeller değil, seçtiğimiz yüz ve kostüm.
2. Gece, oyun boyunda "bu bir kadın" okuması kuralı (yeni kapı) dört adayı eledi: a, c, f, g (f ile g ayrıca yaş kapısında da kaldı). e ise "oyuncak bebek yüzü" kapısında kaldı. Kalan b, d, h da yalnızca 3× büyütmede kadın okunuyor. Gerçek boyutta neredeyse kimse karar veremedi.
3. Kapılardan geçen ve en yüksek puanı alan aday açık ara **h (Sade)**: 500 üzerinden 302. Düz ışıkta üç izleyicinin üçü de ona "hemşire" dedi. Yaşı 40 okundu, bandın üst ucunda.
4. **1. finalist:** h'nin yüzü ve bedeni, b'nin kostümü (gri kazak, koyu palto), tasarımdaki gibi dizin hemen altına kesilmiş ve tek sıra düğmeli.
   **2. finalist:** b olduğu gibi, yani başka bir yüz ve baldır ortasına inen uzun palto.
5. Hiçbir aday şunları vermedi: örgüye yer bırakan ense, ayrı parmaklar, bacaktan ayrı etek, Ege'li bir yüz (24 cevabın hiçbiri Akdeniz demedi), 2004 (24 cevabın 24'ü 1910–1940 dedi), yorgunluk, alevde kadın kalan yüz.
6. Ayrıca bir uyarı, seçimin dışında: 24 izleyicinin 22'si kaplumbağayı ve feneri Momo'daki Kasiopeia'ya benzetti. Özgünlük için yönetmenin önüne konmalı.

---

## 0. What I looked at, and how
I opened every picture named in the task with Read:
- both comparison sheets (`lale_r1_faces.jpg`, `lale_r1_costume.jpg`);
- every `key.jpg` and `board.jpg` (a to h);
- every `parts/face_040.jpg` and `parts/portrait.jpg`;
- `lale_r1_d/parts/detail_eller.jpg`;
- a montage I made of the eight `world_night_3x.jpg` crops, side by side.

I read the measured skirt weights and palettes from each `parts/parts.json`. The viewers' words below are quoted verbatim. "V1/V2/V3" are the three viewers of that candidate. P1 is the cover, P2/P3 the night game frame (full, 3×), P4 the turnaround, P5 the face.

**Three things the studio's pictures did not give us, which bear on the verdict:**
- **The night world frames carry no red band and no braid loop.** Every viewer says the scarf "disappears" after P1, and the 3× crops confirm it. The woman-read gate was therefore run without the two shapes the design counts on to separate her (`LALE.md` §3.1). That makes it a harder test than the game will be. It does not change the gate: the body has to carry a woman read on its own too, as KF1 showed.
- **No mid-thigh cross-section, no re-weighted motion render, no basket carry** (studio report, "Limits"). Leg read is judged from the raw-weight silhouettes only.
- **Only the right hand is rendered.** The finger gate speaks of "both hands"; I read the right hand as standing for both, because both come out of the same generator pass.

## 1. The gates

**Gates are applied at two levels, and I say so plainly.** Round 2 does not reuse any round-1 mesh. It regenerates from input images (`ROUND1_PROTOCOL.md` §5.1–2). So:
- **Gates on the mesh** (fused fingers, no legs) kill the mesh.
- **Gates on the design** (age read, woman read, children's read, a doll face the texture pass cannot fix) kill the face or costume as a source for round 2.

Applied literally, the finger gate fails seven of eight. Only d's fingers are separate, and even those are joined at the base (`detail_eller.jpg`). **No round-1 mesh survives as a mesh.** That is the honest result. Round 2 must re-run this gate on its own model. The finalists below are design sources, chosen among the candidates that pass every design gate.

| Gate | a | b | c | d | e | f | g | h |
|---|---|---|---|---|---|---|---|---|
| Median age read (Q2, plain light / cover) | 31 / 33 | 32 / 25 | 35 / 21 | 35 / 28 | 28 / 22 | **21** / 21 | **22** / 22 | 40 / 30 |
| Age gate (<25 or >45) | pass | pass | pass | pass | pass | **FAIL** | **FAIL** | pass (upper edge) |
| "For children" from ≥2 | pass | pass | pass | pass | pass | pass | pass | pass (flag) |
| Doll face a texture pass cannot fix | pass | pass | pass | pass (borderline) | **FAIL** | pass (boyish, not doll) | pass (borderline) | pass |
| No legs and hem below mid-calf | pass | pass (untested: no cross-section) | pass | pass | pass | pass | pass | pass |
| Fingers fused (mesh) | **FAIL** | **FAIL** | **FAIL** | pass | **FAIL** | **FAIL** | **FAIL** | **FAIL** |
| **New: a woman at game size by night, ≥2 of 3** | **1/3 FAIL** | 3/3 (weak) | **0/3 FAIL** | 2/3 | 2/3 | **0/3 FAIL** | **1/3 FAIL** | 2/3 |

How I ruled the close calls:
- **Age.** The protocol takes the median of Q2. I take the informed read (turnaround and face) as the gate, and count the cover read in blind truth. Every cover read younger, because the cover face is half in shadow and the head bowed. That is a light problem shared by all eight, not a property of one face.
- **f and g.** They read 21 and 22 on every picture, so the gate is clean.
- **Children.** Nobody answered "yes". Two of h's viewers said "not sure, leaning yes", and so did one each of b, c and e. All of them blame the tortoise with a candle, which is the same in every cover. I record it as a flag on h, not a fail.
- **A Q7 failure shared by every candidate.** The protocol also wants a firm "no" from four of five viewers. No candidate gets it: 23 of 24 viewers said "not sure". That belongs to the cover and the companion, not to the choice between candidates (§6).
- **Doll face.** e fails it. Its large, glassy, symmetrical eyes and young, smooth bone are geometry, not texture. The brief asked for "gaunt" and got the opposite (PC report). d and g are model-pretty and smooth, but there is bone under the smoothness (d's firm jaw, g's long nose) that a face pass can age. I score them low instead.
- **Woman read.**
  - b: I count V1's "hard to tell… slightly more as a woman" as a lean. b's 3/3 is the weakest unanimous result possible: all three hedge, and V3 says "in picture 2… I couldn't tell man from woman".
  - d: V1 "probably a woman", V2 "probably a woman", V3 "leaning man". Passes.
  - e: V1 "a man or a boy… maybe a woman", V2 "probably a woman or a slim youth", V3 "I'd guess a woman". Passes.
  - h: V1 "probably a woman, but only from the slim build and the face profile when enlarged", V2 "looks like a woman in picture 3… in picture 2 I can't tell", V3 "I'd guess a man". Passes.
- **Where my eye disagrees with the viewers.**
  - a: in the 3× crop it is, to me, the most male of the eight (broad, hands in pockets, wide coat). V1's "probably a woman" is generous. The fail stands either way.
  - d: it reads as the most female of the eight at 3×, and the reason is the costume: a fitted coat that shapes the waist and flares at the hip ("the hips and the way the coat flares look female", d V2). That is a finding for round 2 (§5), even though d itself is not a finalist.

**Gate result.**
- Design-level survivors: **b, d, h**.
- Eliminated:
  - a: woman read.
  - c: woman read. This costs us the best costume, see §3.
  - e: doll face.
  - f: age and woman read.
  - g: age and woman read.

## 2. The weighted score (0–5 × weight; maximum 500)
I scored all eight, so the losers can be compared too. A failed gate stands whatever the total.

| id | Cover ×25 | Blind ×20 | Face ×15 | Leg ×15 | Pipeline ×10 | Value ×10 | Original ×5 | **Total** | Gates failed |
|---|---|---|---|---|---|---|---|---|---|
| **h** | 2.5 | 3.5 | 3.5 | 2.5 | 3 | 3 | 4 | **302.5** | fingers (mesh) |
| c | 2 | 2 | 3 | 2.5 | 2 | 3 | 4 | 242.5 | woman read; fingers |
| **b** | 2.5 | 2.5 | 2.5 | 2 | 1.5 | 3 | 2.5 | **237.5** | fingers (mesh) |
| g | 2 | 1 | 2 | 3 | 3 | 3 | 3.5 | 222.5 | age; woman read; fingers |
| d | 2 | 2.5 | 1.5 | 2 | 3 | 1.5 | 3.5 | 215 | — |
| a | 1 | 2.5 | 2 | 2.5 | 2.5 | 3 | 2 | 207.5 | woman read; fingers |
| e | 2 | 2 | 1 | 2.5 | 3 | 2.5 | 2 | 207.5 | doll face; fingers |
| f | 1.5 | 1 | 1 | 2.5 | 2 | 2.5 | 1.5 | 162.5 | age; woman read; fingers |

How each column was judged:
- **Cover.** "Would you remember her": not one of 24 viewers remembers her face. All remember the tortoise.
  - a is lowest, because the face is in the dark ("the face is in shadow").
  - b and h hold the face in the flame. b reads as concentrating ("reading a … map by a tiny candle flame"). h's face is stern and lit.
  - Every cover shares three faults: the coat-sheet "tray"; the right shin and fused coat read as "a sack or bundle behind them" (a V1, a V2, g V2); and the red stand-in reads as a neck ring.
- **Blind truth.**
  - Q3: "lamplighter / night watchman" counts as night work, so every candidate hits.
  - Q4: Northern, Central or Eastern Europe in all 24 answers, a miss for every candidate.
  - Q6: a "quiet melancholy fable" is half an adult quiet story.
  - Q7: "not sure" everywhere.
  - The difference is Q2 and the P4 job. h is the only candidate called **"a nurse"** by all three viewers (V1 "a nurse or driver from wartime", V2 "a nurse off duty", V3 "a nurse or ambulance driver"). b, c and d got "working woman / clerk / factory worker", which is a "worker" hit. f and g got "street orphan", "student" and "drifter", and missed the age.
- **Face.** Specific, adult, tired, not pretty for the camera.
  - h: heavy lower face, long face, strong straight nose, unsmiling. The most specific.
  - c: thinner, older, plain, tired, but a soft jaw.
  - b: composed, 30s, firm.
  - a: groomed brows, model-ish.
  - d: a model face.
  - e: young and doll-like.
  - f: boyish ("a young Leonardo DiCaprio", f V1 and V3).
  - None reads Aegean, and none keeps a woman's face under the flame: every viewer of every candidate wrote some form of "by the flame… harder, more masculine, almost a different person".
- **Leg read.** Run and vault silhouettes at 194/40 px look the same across all eight. The legs read only because the skirt is welded to them and moves as trousers. Measured share of skirt vertices below the hip with leg weight ≥ 0.9: g 76 %, e 80 %, h 82 %, a 86 %, f 86 %, d 87 %, c 92 %, b 93 %. b's mid-calf hem hides more knee. d's burgundy trousers lose the value step in lit frames.
- **Pipeline.** Every candidate has the helmet hair with no knot, a bare neck and no invented objects (good). d is the only one with separable fingers. b is in a T-pose. e, g and h are in a 40–45° A-pose. The arms are short (≈ 0.45 m shoulder to wrist).
- **Value.** The coat should be L ≈ 0.34 with trousers about +0.06. The coat measured L 0.23–0.34: g's coat is the closest at 0.34, a's and f's the darkest. d's dark burgundy trousers break the step. e's coat has a "blotchy, noisy pattern… stamped over the coat and trousers" (e V3).
- **Originality.** A famous heroine named by two or more viewers is a red flag:
  - a: Ellie, 3/3.
  - b: Abby or Ellie, 2/3.
  - e: Amicia, 3/3.
  - f: Abby or Ellie, 2/3, plus a male actor twice.
  - None for c, d, g or h. h got "nobody specific", and "Amicia's *mother*" once.

## 3. Per candidate (three lines each)

**a: Vardiya sonu.** Fails the woman read (1/3) and the fingers.
- Viewers: "the short dark hair, the broad heavy coat and the bulky silhouette all read as male" (V1, P1). "Probably a man… the profile looks softer and could be a young woman" (V2, P2/3).
- The costume is the cleanest baseline: single-breasted, below the knee.
- The cover is dead, because the match is hidden and the face never meets the flame. The face is "generic, like a stock 3D female head" and "like Ellie" (three of three).

**b: Onun paltosu.** Passes every design gate, total 237.5.
- On the night frames: "Hard to tell, probably a woman: slim build, a hand on the hip, a softer profile" (V2). "At first I read the figure as a woman… in picture 2… so small and dark that I couldn't tell" (V3).
- The only candidate with the thin grey pullover. In plain light: "a practical, tough woman in men's clothes" (V2), "older and sturdier than I took her for" (V3).
- Against it: a mid-calf coat with the worst skirt weights (93 %), a T-pose, and "Abby" named twice. The cover's concentration is the second best of the round.

**c: Uykusuz.** Fails the woman read (0/3). This is the costly loss.
- "Nothing about it read as female" (V2, P1). "I'd say a man… it's honestly hard to tell" (V2, P2/3). "Probably a man" (V3).
- Yet in plain light it is "a woman of about 30 to 40" (V1, V2, V3), with the most "hers" costume: single-breasted coat, olive knit.
- The studio ranked it second. The gate says that this head and silhouette, without the loop, are a man at night. Its knit and single-breasted cut stay in round 2 as a costume note (§4), not as a finalist.

**d: Kendi paltosu.** Passes every design gate (woman read 2/3), but scores low.
- "At this size the coat and skirt-like hem make the figure read as female" (V1). "The hips and the way the coat flares look female" (V2). The costume does the gender work that the head does not.
- The face: "a generic, evenly pretty, smooth 3D face" (V3). "Like a clerk, a teacher, a detective" (V2).
- The burgundy trousers and glossy oxblood boots break the value step and the 2004 read. Its one gift is the only separated fingers of the round, and the lesson that **shape at the waist reads "woman" at night**.

**e: Oyuk.** Fails the doll-face gate.
- "Smooth, doll-like and generic, with plasticky skin and glassy eyes" (V1). "Close to a default 3D head" (V3). "Amicia", three of three.
- It reads as a woman at night (2/3): "the figure is slim, the legs look bare or pale below the coat" (V3).
- The "gaunt, could pass forty" brief came back as a 25–30 face with big eyes. The idea did not happen.

**f: Sağlam.** Fails the age gate (median 21) and the woman read (0/3).
- "A slim youth of about 17-20, perhaps a young woman dressed in men's clothes" (V1, P4). "Probably a young man… flat-chested shape" (V3).
- "A young Leonardo DiCaprio-type period character" (V1, V3).
- The brief asked for solid and broad-jawed and got a boy. The PC report's warning ("a man in a coat at game size") is confirmed.

**g: Keskin.** Fails the age gate (median 22) and the woman read (1/3).
- "I'd lean man… straight build and long coat read as masculine" (V1). "At this size the figure reads more male than in picture 1" (V2). "Smooth and androgynous… early to mid 20s" (V1, P5).
- It has the best skirt weights (76 %), the coat value closest to the target, and a good A-pose: the best mesh, with the wrong person in it.
- The PC helper's first pick and the studio's third. The gates disagree with both.

**h: Sade.** Passes every design gate. Highest total, 302.5.
- "Clearly a woman, around 35-45… a nurse or driver from wartime" (V1). "A nurse off duty" (V2). "A nurse or ambulance driver… stern, tired and closed off, like someone tough who has seen hard things" (V3).
- The night read is 2/3, and only from P3: "only from the slim build and the face profile when enlarged" (V1). At 1:1, "too small and dark to read at all" (V1).
- Risks:
  - Age reads 40, the top of the band; Lale is 31. The face pass must take years off without making her pretty.
  - Children's read: two viewers said "not sure, leaning yes", both blaming the candle tortoise.
  - The hair is the "slicked-back auburn helmet" (V2).

## 4. The two finalists

**Finalist 1: the face and body of h, in the costume of b.** The coat is cut to the design's length, just below the knee, and single-breasted (a's cut).
- *Why h's face.* h wins the face axis outright (face 3.5, blind truth 3.5) and is the only one the strangers named a nurse without being told. It is also the only adult, heavy-boned face that holds in the flame, and nobody names a heroine after it.
- *Why b's costume.* b is the only surviving candidate of a–d that carries the brief's layering: the thin grey pullover under the dark coat, the collar out. d's coat breaks the value step and the period.
- *What round 2 must do with it:*
  - Take the age down from 40 toward the mid-30s with the face pass (under-eye colour, the brow lines, the scar), not with smoothing.
  - Hold the woman read at 1:1 through the loop, the red point and a hint of waist in the coat's cut (the d lesson).

**Finalist 2: b as it is.** Its own composed 30s face and the long mid-calf coat. This follows the protocol's own example ("the mid-calf coat of b"). It is the strongest real alternative on the other axis: a second face, and a second answer on length.
- It passed the woman read 3/3, though weakly.
- It needs:
  - an arms-down re-pose (it is in a T-pose);
  - the worst skirt re-weight of the round (93 % ≥ 0.9);
  - "Abby" named twice to be designed away in the face pass.
- **The owner's two questions** are then clean:
  - which face, h or b ("Bu kadını hatırlar mısınız?" for each);
  - knee or mid-calf.

**What I rejected and why.**
- c's face and knit: a man at night to three of three.
- g's body: the best mesh, but it reads 22 and male.
- d's whole: the face and the burgundy fail. Its waist-and-flare lesson goes into round 2 instead.
- I disagree with the studio's order (h, c, g, b) only where the new gates and the age gate cut c and g. I agree on h.

## 5. What the design asks for that no candidate delivered (round 2's job)
1. **Hair that leaves a place for the braid.**
   - Every head is "a smooth plastic helmet with painted strands" and has no knot at the nape: from behind, every one is a man's crop.
   - It was every viewer's "weakest thing" on a, c, d, g and h.
   - Ask for long hair pulled back flat, a visible low knot at the nape, a clean nape line, loose hairs at the temples. Our braid loop then roots there.
2. **Separate fingers.** Seven of eight are mittens. Nurse's hands (long, short square nails, chapped knuckles) are absent everywhere. Plan the hand fix whatever the generator gives.
3. **A skirt that is not welded to the legs.**
   - 76–93 % of the skirt below the hip is at leg weight ≥ 0.9 on every rig. No candidate has a separate shell.
   - No vent shows in any back view; d's prompt asked for one and no vent appears on it either. There is no lining.
   - (`lale__motion-test-1.md`: a separate skirt shell, full trouser legs to the hip, hem at 0.42 m.)
4. **The single-breasted coat.** Only a and c have one; b, d, e, f, g and h are double-breasted against the prompt.
5. **The pullover.** Only b has it.
6. **The age and the tiredness.** Every face is smooth and porcelain. Missing everywhere:
   - grey-violet under the eyes;
   - the two vertical lines between the brows;
   - sallow olive skin;
   - the three grey hairs;
   - the brow scar;
   - "deep-set dark brown eyes" (d, f and g came back with light or blue-grey eyes).
   Nobody saw tiredness in plain light except faintly in c and h.
7. **Aegean, and 2004.** In Q4, 0 of 24 said Mediterranean or Turkish; all said Northern, Central or Eastern Europe. 24 of 24 dated her to the 1900s–1940s ("a 1930s-40s working woman", "wartime courier"). The costume reads as period dress, not as a woman of 2004 in second-hand clothes. Round 2 needs:
   - the modern details: crêpe-soled ankle boots rather than "work boots", a hospital ID lanyard, a cheap plastic lighter, a messenger bag by day;
   - a face and colouring that read Aegean;
   - and to stop the coat reading as a greatcoat.
8. **A woman at 1:1 game size by night.** The passes (b, d, h) all depend on the 3× crop. At full frame the figure is "too small and dark to read at all". Round 2 must render the night world frames **with** the braid loop and the red band (missing from this round's world frames), give the coat a hint of waist, and re-run this gate at 1:1.
9. **A face that stays hers under the flame.** In all 24 answers the face turns "harder, more masculine, almost a different person" in candle light. Part of this is the helmet hair; part is the missing brows, lashes and lip definition; part is the light (from below, no fill).
   - Round 2: the face pass must be checked in the cover light (`ROUND1_PROTOCOL.md` §5.3).
   - The lighting team should look at the cover key.
10. **Being remembered.** Q8 is 0 of 24 for her face; everyone remembers the tortoise. Round 2's cover must put her gesture first:
    - the match visible in her fingers (hidden or tiny in every cover);
    - the plastic lighter legible on the cobbles;
    - the knee pose without the coat-sheet "tray" and the shin that reads as "a sack";
    - a scarf that reads as a scarf, not a neck ring.
11. **Arms long enough and a common A-pose.** Shoulder to wrist ≈ 0.45 m on all eight (the match hand stops short of the lantern). b and f are near T-pose.
12. **Fabric.** e's stamped, mottled overlay is visible on several coats, and on the trousers too. Wool needs real wear (cuffs, pocket edges, right-hip shine) rather than noise.

## 6. Outside the selection, for the director
- **Originality flag on the companion.** 22 of 24 viewers named Michael Ende's *Momo* (the tortoise Cassiopeia) unprompted. Sunturn is original by rule. A tortoise that carries a light at night is now, to strangers, a quotation. This is not this panel's to decide, but it should go to the director and the owner's critic before the cover is shot again.
- **Q7 (for children) fails as a scene.** Nobody gave the firm "no" the protocol needs. The reason given is always the candle tortoise ("a storybook idea"), never the woman. KF1 got a unanimous "no", for teens and adults; the cover frame's empty black void and the fable prop are what changed.
- **Studio gaps to close before round 2's sheets:**
  - the evening stand-ins (loop and red) in the world frames;
  - the mid-thigh cross-section;
  - the re-weighted "beauty" render;
  - the basket carry;
  - the left hand.
