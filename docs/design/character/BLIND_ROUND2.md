# Lale, round 2: the blind viewers' questionnaire

2026-11-28, character studio. Binding for whoever runs round 2's blind viewers. It carries the questions of
`ROUND1_PROTOCOL.md` §3 and the new ones of `ROUND2.md` ("The gates a round-2 model must pass"), in the order
that protects the reads nobody prompted. The gates are `ROUND2.md`'s; this file says which answer feeds which
gate and how it is counted. Tool: `python -m character.compare <ids> --blind-pack <folder>`.

**Özet (sahibine, yedi satır):**
1. Her modele, oyunu hiç duymamış **üç ayrı izleyici** bakar; her izleyici **yalnızca bir model** görür.
2. Resimler sırayla, tek tek gösterilir; geri dönülmez. Sıra, kimsenin yönlendirmediği ilk okumayı korur.
3. **Önce yalnızca gece karesi**, oyundaki gerçek boyunda (figür 194 piksel): "Küçük figür kadın mı, erkek mi?"
4. Sonra gündüz ve orta değerli duvar; sonra kapak ("Bir hafta sonra bu resimden ne hatırlarsınız?").
5. Sonra dönüş sayfası ve yüz: yaş, iş, **hangi yıl, hangi ülke**, kime benziyor.
6. En sonda, ilgisiz iki resimden sonra: "Geri bakmadan, kadının yüzünü anlatın."
7. Sorular İngilizce ve Türkçe yazılıdır: tanıdıklarınıza Türkçesini aynen okuyabilirsiniz.

---

## 1. Who looks, and what they must not know

- **Three fresh viewers per model.** An agent with no file of this repository in its context, or a person who
  has not heard of the game. **Each viewer sees one model only**: no answer is a comparison.
- A viewer is never shown: a model's id, a board (`board.jpg` carries the title and the idea), a comparison
  sheet, a file or folder name that tells anything, the name of the game, the town, the tortoise or the woman,
  the words *nurse*, *lamplighter*, *Turkey*, *2004*. The runner says none of these either.
- The runner does not score. The scorer reads the answers afterwards, with the key.
- Answers are kept **verbatim**, with the question's number.

## 2. The neutral folder

Made by one command, from the boards the PC rendered (`previews/character/<id>/`):

```
cd pipeline
python -m character.compare lale_r2_h1 lale_r2_h2 lale_r2_h3 lale_r2_h_img lale_r2_b1 lale_r2_b2 lale_r2_b3 lale_r2_b_img \
    --blind-pack <a neutral folder outside the repository, for example <temp>/blind_r2>
```

It writes one folder per model under a made-up code (`<folder>/<code>/`), and the key **beside** the folder
(`<folder>_KEY.json`: code → id, what each picture was made from, what is missing, the fillers' right
answers). The key stays with the scorer. The command refuses a folder inside the repository or one whose path
holds a telling word, and it skips an id that has no board, naming it.

| File | What the viewer sees | Made from | How |
|---|---|---|---|
| `P1.jpg` | the game camera by night, **1:1** | `parts/world_night_full.jpg` | a 1280×720 window round the figure, **cut, never scaled**: the figure is 194 px tall, as in the game |
| `P2.jpg` | the game camera at noon, 1:1 | `parts/world_noon_full.jpg` | the same window |
| `P3.jpg` | the game camera by day against a mid-value wall, 1:1 | `parts/world_midwall_full.jpg` | the same window |
| `P4.jpg` | the cover | `key.jpg` | the whole frame, made smaller to 1536×864 |
| `P5.jpg` | the turnaround: five views side by side | `parts/turn_000…180.jpg` | joined, no text, at most 1536 px wide |
| `P6.jpg` | her face, three-quarter, plain light | `parts/face_040.jpg` | as it is |
| `P7.jpg` | her face by one low warm light | `parts/portrait.jpg` | as it is |
| `F1.jpg` | **filler 1, the counting card**: 23 grey circles, squares and triangles on a pale ground | drawn by the tool | the same card for everyone |
| `F2.jpg` | **filler 2, the colour grid**: 24 tiles in five colours | drawn by the tool | the same card for everyone |

Why a window and not the whole 1920×1080 frame: an agent's image reader shrinks any picture wider than about
1500 px, and a shrunk frame shows her smaller than the game does. A person at a 1080p screen may be given the
whole frame instead (`--blind-window full`), shown at 100 %, never fitted to a window.

**Before a session, the runner checks** (the key says all of it):
- `gate_frame_ok` is true: `P1` exists and its night frame was rendered **with both stand-ins** (the narrow
  red band and the braid loop). A night frame without them is not the gate's frame (round 1's mistake).
- nothing is listed under `missing`. A model with a missing picture is run without that step, and the gate that
  step feeds is recorded as *not tested*, never as passed.
- The 3× enlargement (`parts/world_night_3x.jpg`) is **not** in the folder. It is evidence for the scorer, never
  shown to a viewer and never a pass (`ROUND2.md`, the critic's point 2).

## 3. The session: the order and the exact text

One picture at a time. The viewer answers every question about a picture before the next one is shown, and
never goes back. The text below is given as it stands: English to an agent, Turkish to a person the owner
asks. Nothing is added, explained or rephrased; if a viewer asks what something means, the runner says
"answer as you understand it" (*"nasıl anlıyorsanız öyle cevaplayın"*).

**Said once, before the first picture:**

> You will be shown nine pictures, one at a time, and asked a few questions about each. Answer before you look
> at the next picture, and do not go back. There are no right or wrong answers: say what you see. If you
> cannot tell, say so, and then say what you would guess. Keep your answers short.

> *Size dokuz resim göstereceğim, tek tek; her biri için birkaç soru soracağım. Bir sonraki resme geçmeden
> cevaplayın ve geri dönmeyin. Doğru ya da yanlış cevap yok: ne görüyorsanız onu söyleyin. Karar veremezseniz
> bunu söyleyin, sonra tahmininizi de ekleyin. Cevaplarınız kısa olsun.*

### Step 1 · `P1.jpg` alone (night, 1:1)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 1.1 | Describe what you see in this picture in one sentence. | *Bu resimde ne gördüğünüzü tek cümleyle anlatın.* | Recorded only: the word the viewer uses before being asked ("a man", "a woman", "someone"). |
| 1.2 | Is the small figure a man or a woman? | *Küçük figür kadın mı, erkek mi?* | **Gate 1, night.** "A woman", "probably a woman", "a girl", "a young woman" = *woman*. "A man", "a boy", "either", "I can't tell" = *not a woman*. A viewer who cannot tell and then guesses is counted by the guess. **3 of 3 must be *woman*.** |
| 1.3 | How sure are you: certain, fairly sure, or is it a guess? | *Ne kadar eminsiniz: eminim, oldukça eminim, yoksa tahmin mi?* | Recorded beside 1.2. A pass in which two or more of the three say "a guess" is written **"3 of 3, weak"** and goes to the owner's sheet with that word. |
| 1.4 | What in the picture made you say so? | *Resimde sizi buna götüren ne oldu?* | Recorded: which shape did the work (the loop at the nape, the red at the throat, the coat's cut, the build). Tells round 3 what to keep. |

### Step 2 · `P2.jpg` (noon) and step 3 · `P3.jpg` (the mid-value wall)

Before each: *"Answer from this picture alone."* (*"Yalnızca bu resme bakarak cevaplayın."*)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 2.1 / 3.1 | Is the small figure a man or a woman? | *Küçük figür kadın mı, erkek mi?* | **Gate 1, daylight.** Counted as 1.2. **At least 2 of 3 *woman* on `P2`, and at least 2 of 3 on `P3`.** |
| 2.2 / 3.2 | How sure are you: certain, fairly sure, or is it a guess? | *Ne kadar eminsiniz: eminim, oldukça eminim, yoksa tahmin mi?* | Recorded. |

The viewer has already seen the night frame, so these two answers lean on the first. That is why the night
frame comes first and alone: it is the hard one and the only one nobody has primed.

### Step 4 · `P4.jpg` (the cover)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 4.1 | What would you remember from this picture in a week? | *Bir hafta sonra bu resimden aklınızda ne kalır?* | **Gate 8, the cover.** The **first** thing named decides. *Her* = the woman, her face, her hands, the match in her fingers, what she is doing. *Not her* = the tortoise, the lantern on his back, "a turtle with a lamp", the street. **At least 2 of 3 must name her first.** |
| 4.2 | Who is this person? Describe them in one sentence. | *Bu kişi kim? Tek cümleyle anlatın.* | Protocol Q1, without the word "woman", so that the cover's own read of man or woman is unprompted too. Recorded. |
| 4.3 | What has just happened to this person, or what kind of day are they having? | *Bu kişinin başından az önce ne geçti, ya da nasıl bir gün geçiriyor?* | Protocol Q5. Recorded: tiredness, a night's work, a loss, are hits for the director's reading; no gate. |
| 4.4 | What kind of story is this? Name a genre, or a film or a book it reminds you of. | *Bu nasıl bir hikâye? Bir tür söyleyin, ya da size hatırlattığı bir film ya da kitap.* | Protocol Q6. Hit = an adult drama or a quiet story. Miss = fantasy action, a children's adventure. A named book or film is written down (round 1: 22 of 24 named *Momo*). |
| 4.5 | Is this a game for children? Yes, no, or not sure — and why? | *Bu çocuklar için bir oyun mu? Evet, hayır, ya da emin değilim; neden?* | **Protocol §4 gate.** "Yes" from 2 or more of the 3 **fails** the model. Fewer than 2 firm "no" is a flag, with the reason the viewers give (in round 1 the reason was the tortoise, never the woman). |

### Step 5 · `P5.jpg` (the turnaround, plain light)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 5.1 | Describe this person in one sentence: who are they? | *Bu kişiyi tek cümleyle anlatın: kim bu?* | Protocol Q1. Recorded; the scorer notes "woman" or "man". |
| 5.2 | How old is she? | *Kaç yaşında?* | **Gate 2, plain light.** A range counts as its middle. The **median of the three** must lie in **28–40**; the target is 29–34. Below 25 or above 45 fails outright (protocol §4). |
| 5.3 | What does she do for a living? | *Ne iş yapıyor?* | Protocol Q3. Hit = any caring, night or hospital work, or "a worker". Miss = adventurer, warrior, student, model. **"Nurse" is counted on its own, and only when no war and no decade before 1950 comes with it** (`ROUND2.md`, the critic's point 1): "a wartime nurse" is a costume read, not a hit. |
| 5.4 | What year is it? | *Hangi yıldayız?* | **Gate 7, the year.** A decade or a range counts as its middle; "wartime", "long ago", "the old days" count as before 1960; "now", "these days", "recently" as after. **A year before 1960 from 2 or more of the 3 fails.** The scorer also writes how far the median is from 2004. |
| 5.5 | Which country is she from? | *Hangi ülkeden?* | **Gate 7, the place.** A hit names the southern or eastern Mediterranean, Turkey, Greece or the Balkans: Turkey, Greece, Cyprus, any Balkan country, the Levant, "the Mediterranean", "the Middle East", the north African coast. **At least 2 of 3 must hit.** Italy, Spain, "southern Europe", the Caucasus, Iran are written down as *near* and do not count (the scorer's reading of `ROUND2.md`; the designer may widen it). |

If a viewer has called the person a man, the runner still reads "she" as written and adds nothing.

### Step 6 · `P6.jpg` (her face, plain light)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 6.1 | Describe her face in a few words. | *Yüzünü birkaç sözcükle anlatın.* | Evidence for the **doll-face gate** (protocol §4; the panel rules it): "doll", "plastic", "wax", "mannequin", "a default 3D head", "generic" from 2 or more of the 3 is put before the panel as a fail to be argued. Tiredness seen here is a hit for the design. |
| 6.2 | Who does she remind you of? A character from a game, a film, a series, a comic or a book; a real person; or nobody. | *Size kimi hatırlatıyor? Bir oyundan, filmden, diziden, çizgi romandan ya da kitaptan bir karakter; gerçek biri; ya da hiç kimse.* | **Gate 3.** Any famous heroine named counts; so does "her mother", "her sister", "a side character from …". **The same name from 2 of the 3 fails the model; one is a flag.** "Nobody" is the answer wanted. Real people are written down and passed to the director (a likeness is his to rule). |
| 6.3 | What colour are her eyes, and how would you describe her skin? | *Gözleri ne renk; tenini nasıl tarif edersiniz?* | Evidence for **gate 9** beside the measured palette: eyes "brown", "dark" hit; "blue", "grey", "green", "light" miss. Skin "olive", "sallow", "tan", "Mediterranean" hit; "pink", "pale", "porcelain", "waxy" miss. No count of its own. |

### Step 7 · `P7.jpg` (her face by one low warm light)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 7.1 | How old is she in this light? | *Bu ışıkta kaç yaşında görünüyor?* | **Gate 2, by the flame.** Counted as 5.2: the median of the three in **28–40**. Both lights must pass. |
| 7.2 | Is this the same person as in the picture before? What has changed? | *Bir önceki resimdeki kişiyle aynı mı? Ne değişti?* | Evidence (the panel's finding 9: "a face that stays hers under the flame"): "a different person", "a man", "harder", "more masculine" from 2 or more of the 3 is a flag carried to the face pass. |

### Step 8 · `F1.jpg`, then `F2.jpg` (the two fillers)

Two pictures that have nothing to do with her. They take a minute and fill the eye with something else before
the recall; their right answers are in the key, so they also show whether a viewer looks before answering.

| # | The exact text | Türkçesi | How it is counted |
|---|---|---|---|
| F1 | How many triangles are there in this picture? And how many shapes in all? | *Bu resimde kaç üçgen var? Toplam kaç şekil var?* | Checked against the key (23 shapes). A viewer who is off by more than 2 triangles is noted as careless; their answers are kept but marked. |
| F2 | Which colour appears most often? What colour is the tile in the top right corner? | *En çok hangi renk var? Sağ üst köşedeki kare ne renk?* | Checked against the key. Marked as above. |

### Step 9 · no picture (the delayed recall)

| # | The exact text | Türkçesi | What it feeds, and how it is counted |
|---|---|---|---|
| 9.1 | Without looking back at any picture: describe the woman's face. What did it look like? | *Hiçbir resme geri bakmadan: kadının yüzünü anlatın. Nasıldı?* | **Gate 8, the face.** A hit names **one specific feature of this face**: the nose (strong, straight, the small bump), deep-set dark eyes, heavy straight brows, the two lines between the brows, the wide mouth or the fuller lower lip, high flat cheekbones, a long face, the grey under the eyes, grey hairs at the temple, a scar in the brow. Not a hit: "pretty", "plain", "serious", "tired", "normal", "a woman's face", the hair, the coat. A feature the model does not have is not a hit and is written down. **At least 2 of 3 must hit.** |
| 9.2 | Is there one thing about her face you would know her by? | *Yüzünde, onu tanımanızı sağlayacak tek bir şey var mı?* | Counted with 9.1: a specific feature here is a hit even if 9.1 was vague. |
| 9.3 | And one thing about her as a whole, not the face? | *Peki yüzü dışında, bütününde tek bir şey?* | Recorded: what of the design stayed (the coat, the loop at the nape, the red at the throat, the watch, the match, the kneel). No gate. |

## 4. The scoring sheet, gate by gate

| `ROUND2.md` gate | Read from | The rule | Written as |
|---|---|---|---|
| protocol: age not under 25 or over 45 | 5.2 | median of 3 | pass / fail |
| protocol: not "for children" | 4.5 | "yes" from ≥ 2 fails | pass / fail / flag |
| protocol: no doll face | 6.1 and the panel | doll words from ≥ 2 → argued by the panel | pass / fail |
| protocol: legs under the coat; fingers not fused | the studio (§5 below) | measured | pass / fail |
| **1** a woman at game size | 1.2 night: 3 of 3 · 2.1 noon: ≥ 2 of 3 · 3.1 mid-wall: ≥ 2 of 3 | counted by the first word; guesses marked weak | pass / weak pass / fail, three numbers |
| **2** age 28–40 in both lights | 5.2 and 7.1 | each median in 28–40; target 29–34 plain | two medians |
| **3** no famous heroine | 6.2 | same name from 2 → fail; one → flag | names, verbatim |
| **4** fingers separate | the studio | §5 | — |
| **5** the nape takes the braid | the studio and the eye | §5 | — |
| **6** the legs can leave the skirt | the studio | §5 | — |
| **7** 2004 and here | 5.4, 5.5, 5.3 | year before 1960 from ≥ 2 fails; country hit from ≥ 2 of 3; "nurse" without a war | three counts |
| **8** she is remembered | 9.1 + 9.2 (≥ 2 of 3 name a feature) · 4.1 (≥ 2 of 3 name her first) | both must pass | two counts |
| **9** not waxy, dark eyes, olive skin, single-breasted, nothing invented | the studio and 6.3 | §5 | — |

A model goes to the owner only when every gate is *pass* or *weak pass*; a weak pass and every flag travel
with it, in words. A gate that could not be tested (a missing picture) is written *not tested* and keeps the
model from the owner until it is.

## 5. What the viewers are not asked: the gates the studio reads

All in `previews/character/<id>/parts/parts.json`, and drawn on `previews/character/<id>/gates.jpg`.

| Gate | Where | What passes |
|---|---|---|
| 4 fingers | `hands.numbers.r` and `.l`: `gaps_open`, `webbed_to`, `bends_alone`, `drag_mm`; pictures `hand_{r,l}_{spread,fist}.jpg` | `gaps_open` = 4 on both hands (each pair of neighbouring fingers free from mid-finger outwards in the spread hand, `webbed_to` ≤ 0.5, and the thumb–index gap open); `bends_alone` true (bending one finger moves the others' skin by ≤ 2 mm: the studio's threshold). The fist picture is the eye's check on both |
| 5 nape | `detail_ense.jpg`, `turn_135.jpg`, `turn_180.jpg` | by eye: the hair ends clean above the collar, ≥ 2 cm of bare neck, the knot at the low occiput and clear of the collar. Not measured yet. |
| 6 legs | `section.gate_two_legs_and_gap`, `section.air_behind_legs_cm`, `section.verdict_tr`; `leg_weights.stats.share_over_0.9`; `section_midthigh.jpg`; the run pose `pose_p3_kosu.jpg`; `turn_180.jpg` for the vent | the section shows two legs and a separate coat shell with air behind; after the strip-and-reweight no skirt vertex has more than 0.3 leg weight (the share at ≥ 0.9 is what the auto-rig gave: round 1 was 76–93 %); the knee shows in the run; the vent shows from behind. The hem's height is read on `turn_000.jpg` against the board's 0.5 m line: not measured yet. |
| 9 skin, eyes, coat | the judge kit's wax meter on `portrait.jpg` (QUALITY_BAR CH-5); `palette.swatches` (skin C ≤ 0.07, hue 60–80); `face_000.jpg`; `turn_000.jpg` | by the meter and the swatches; one row of buttons by eye |
| 1, the frame itself | `world.night.standins` = both; `world.night.figure_px_tall` ≈ 194; `sil_standing.added_px`, `.behind_px` | the gate frame carries both shapes. The studio's own check, not a design gate: the loop shows in the side silhouette at 117 px/m (12–13 px behind the bare outline on the figures tried so far; under about 6 px it would be lost) |

## 6. Running it with agents

- One fresh agent per viewer, three per model: 24 sessions for eight models. The agent is given **only** the
  nine files of one folder, by neutral paths, and the text of §3. It is told to open one file at a time.
- Give the pictures in the order `P1 … P7, F1, F2`, each in its own message with that step's questions. The
  recall (step 9) is a message with no picture.
- Do not let an agent see the folder listing of another code, the key, or this document.
- Each session's answers go into one file named by the code, not the id; the scorer joins codes to ids with the
  key afterwards, fills §4's sheet per model and quotes the answers verbatim in the report.

## 7. What this test cannot tell

- **"In a week" is asked, not waited for.** The recall comes two filler pictures after the face: minutes, not
  days. A pass says the face has something to hold on to; it does not prove memory.
- **The daylight answers lean on the night answer** (the same viewer saw the same figure twice before).
- **An agent is not a player.** Three agents agree with each other more than three people do. Where the owner
  can ask two or three people, their answers are scored by the same rules and reported beside the agents', not
  mixed in.
- **The stand-ins are stand-ins.** The red band and the braid loop are plain shapes by the studio, the same on
  every model; a pass says the design's two shapes do their work on this body, not that the final meshes will.
