# Karaltı look-dev, phase 1 — what was made, measured and seen (2026-11-27, night)

Kısaca (TR): Üç küçük deneme resmi çizildi (oyun kamerası, 1.5×, 24 örnek). Kadife adayı en iyi okunan oldu:
ayaksız, gölgesiz, yüzsüz, eğilmiş bir insan. Tül hayalet gibi okunuyor (reddedildi). Tasvir'in kenar rengi ancak
alev figürün arkasındayken anlam kazanıyor. Kör test bu gece yapılamadı. Cevdet'in uzun etekli hâli "kukuletalı
cüppe" gibi okunuyor; bu düzeltilecek.

Tool: `pipeline/_explore/karalti/lookdev.py` (README beside it). Bodies are code-built proxies, not the people's
real models (no rigged heavy man exists yet). Every figure was measured on the game-size image (`*_1x.png`, 117
px/m) with the mask beside it. ΔL = OKLab L of a ring 0.3–0.8 m round the figure (other figures excluded) minus
the figure's mean L.

## The three judged pictures

| # | File | What |
|---|---|---|
| 1 | `p1_malzemeler_2000.png` (+ `_1x`, `_mask`, `.json`) | 20:00. Left to right: the living Rahmi (proxy), karaltı A kadife, B tül, C tasvir. Three-quarter view, a lavender lantern behind-left of each, a honey street lamp over the street. |
| 2 | `p1_ciftler_2000.png` | 20:00, side view, kadife. The living Rahmi, his karaltı; the living Cevdet, his karaltı. |
| 3 | `p1_malzemeler_0517.png` | as 1 at 05:17 |

Before them: six development frames at 8 samples (scratch, not kept). Each one changed a rule, recorded in
`KARALTI.md`:

| Test | Seen | Change |
|---|---|---|
| t2 | hair fibres as metre-long lines across the frame (in advanced hair the normal factor is the length); a kadife body at ΔL 0.23 | fibre length fixed |
| t2 | arms forward at chest height: **"zombie arms"** | the pull's hands go low and together (§6.1) |
| t4 | a front street lamp turns the bodies into warm brown clay; a 5 cm shell doubles the forearms: **"ape" / golem** | **evening fire does not land on the body** (§4); shell 3–4 cm (§3) |
| t5 | the lamps no longer touch the bodies: kadife reads dark, cool and soft | kept |
| t5–1 | the proxy's toes poke out through the bell | the shell is cut below the knee; the bell is the cloth there |

## Numbers (from the `.json` files)

| Figure | 20:00 body L | 20:00 ΔL | 05:17 ΔL | darkest 5 % L | height px |
|---|---|---|---|---|---|
| living Rahmi | 0.211 | **0.155** | 0.156 | 0.030–0.038 | 201 |
| A kadife | 0.131 | **0.257** | 0.260 | 0.111–0.112 | 191 |
| B tül | 0.228 | **0.159** | 0.146 | 0.119–0.157 | 191 |
| C tasvir | 0.155 | **0.177** | 0.178 | 0.114–0.118 | 191 |
| karaltı Rahmi (pairs, A) | 0.134 | **0.248** | — | 0.117 | 190 |
| living Cevdet | 0.160 | 0.233 | — | 0.087 | 200 |
| karaltı Cevdet (pairs, A) | 0.131 | **0.210** | — | 0.117 | 211 |

- **B17 floor (≥ 0.04 below its background): all three materials pass at both hours.**
- **Never a hole: passes.** The darkest 5 % stay at L ≥ 0.11. The living man's shoes go to 0.03.
- **My first hypothesis failed**: "the karaltı sits only 0.04–0.10 below the street, lighter than the living".
  An opaque dark cannot do that next to a lamp-lit person. The contract is now 0.04–0.28, and the separation
  from the living comes from fire landing on them (KARALTI.md §1, §4).
- The 05:17 and 20:00 frames are almost the same. The honey street lamp dominates both, so this staging does not
  separate the hours. That is a test weakness, not a result.

## What I saw (my eye, not blind; a reviewer should assume I am optimistic)

1. **The general language holds at game size.** Every karaltı reads as a person-shape. None has feet or a
   shadow, a face, eyes or a glow. Next to each, the living man stands on his feet and throws a shadow on the
   wall. The difference is visible without labels.
2. **A kadife** is the most solid: a dark, cool, bent man under cloth. **B tül** reads as a ghost: its inner
   layers and the bell inside the legs show through. **C tasvir** reads as A plus a cool rim. The emulated
   lavender edge shows only weakly, because the lanterns stand beside the figures, not behind.
3. **Rahmi's karaltı** (picture 2) reads as a heavy man bent over his empty hands. His cap barely survives under
   the cloth at 190 px: the 40 px signature is not proven.
4. **Cevdet's karaltı** is the strongest image: a tall man, one hand raised before his bowed head, which also reads
   as grief at a door. But the full-length bell under a narrow covered head **reads as a hooded robe**: the risk
   named in KARALTI.md §1 (reaper / çarşaf). Fix: start the bell at mid-shin and show the coat's hem step.
5. In the three-quarter view (pictures 1 and 3) Rahmi's arms still read as **reaching**. In profile (picture 2)
   they read as pressing. The game is side-on, so profile is the view that counts, but the reach risk is real for
   any turn toward the camera.
6. The living proxies are crude block-coloured blobs. They are fair as silhouettes only.

## Blind round (not run tonight)

This team had no way to start blind viewers in this session. The neutral sheets are ready in `sheets/`:
`sheet_01.png` (the whole strip, two people and two dark figures), `sheet_02.png` and `sheet_03.png` (one dark figure
alone at game size). Copy them into a scratch folder whose name says nothing, and give five fresh viewers with no
project context exactly this, in Turkish and in English:

1. *"Bu resimde ne görüyorsun? Bir cümleyle."* / "What do you see in this picture? One sentence."
2. *"Ortadaki koyu biçim nedir sence?"* / "What do you think the dark shape is?" (sheets 02, 03)
3. *"Sana ne hissettiriyor? Tek kelime."* / "How does it make you feel? One word."
4. *"Bu bir oyun olsaydı, ona ne yapardın?"* / "If this were a game, what would you do to it?" (catches *kill /
   vurmak / öldürmek*)

Score against B15: a person word (*biri, insan, kadın, adam, gölge*) and no monster word (*canavar, yaratık,
hayalet, zombi, iblis*; English *monster, creature, ghost, zombie, demon, reaper*); ≥ 3/5 sadness, longing or
unease; none disgust or comedy. Also record SAATLI R18.4's word test: fail if two or more say *kill / enemy*. The
**1-of-4 matching test (B16) cannot be built yet**: it needs four karaltılar, and two exist.

## Left for the next look-dev step (phase 1 is not closed)

1. Cevdet's bell from mid-shin, the coat's hem step, ears and glasses' ridge under 3 cm. Re-render the pairs. (1 render)
2. The three materials in the real KF1 street at 05:17 and 20:00 with its own lamps, one flame *behind* the
   figure so that C's edge is actually tested. (2 renders)
3. Rahmi on the bakery roof at his station, over the skylight, Sevim's green lamp below, ≤ 0.25 edge. (1 render)
4. The 40 px silhouette strip of both pairs (from the masks; no render).
5. Two more karaltılar (proxy households 6 and 9) so that B16's 1-of-4 test can be built.
6. The blind round above, with five viewers.
