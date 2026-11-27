# Lale — character design (karakter tasarımı) · v2, binding

Rewritten 2026-11-27 (late night) by the character designer, after three critics (the owner's critic; the
animator and technical artist; truth and originality). Sources: `DIRECTION_V2.md` §4 (4.6, 4.6b, 4.6c),
`PREMISE_V3.md`, `DIRECTOR_NOTES.md`, `CHARACTERS.md`, `GAME_BIBLE.md`, `ART_DIRECTION.md`, the three Tripo
reports, `action/research_feel.md`, `action/research_strike.md`, and the core's `st_rig.h` / `st_anim.h`.
This document is **binding for her look**. Where it changes `CHARACTERS.md` it says so in §11; every decision
taken after the critique, and the reason, is in §12. The owner's summary in plain Turkish is `LALE_TR.md`;
the first round of generation is `lale_round1.json`; what happens to its results is `ROUND1_PROTOCOL.md`.

> **Sahip için tek cümle:** Lale, bit pazarından alınmış büyük bir erkek paltosu giymiş, on yıldır gece
> çalışan, otuz bir yaşında bir hemşire; çekirdek çitler, saklamadan esner, saatine bakarak odadan çıkar —
> ve akşamları dedesinin yanan sırığını taşır.

---

## The cover (kapak) — the one image that sells her

**Every variant is judged in this frame, not in A-pose.** (§9.2 gives the pose numbers; `ROUND1_PROTOCOL.md`
§1 gives the shot.)

*The first dusk in Saatli.* She kneels on her right knee on wet cobbles, back straight as on a ward, the coat
pooled behind her. Lokum stands side-on in front of her knee; his small brass lantern is open. Her left hand is
cupped round a struck match as a wind shield; her right hand holds it to the wick, upright and away from her,
the way she holds a syringe. The match is the only key light: it lights her chin from below, the knuckles of
the cupped hand, the grey-and-cream stripe of the turned-back cuff, the underside of the brows; the brass rim
of the astrolabe at her hip catches it. Above her, out of focus, the dark town and one lit window. On the
cobbles by her knee lies a cheap plastic lighter that did not work. Her face is not sad: it is concentrating,
mouth a little open, the way a person looks threading a needle.

It is the Tulip-Era image the bible calls the oldest thing in the design (a candle on a tortoise's back),
made by a nurse. If a variant does not hold this frame, it does not matter how it looks in A-pose.

---

## 0. Why the first draft fails, and what this design must beat

`previews/character/lale_taslak_0.jpg` is competent and anonymous: a mannequin in a coat.

| What the draft shows | Why it fails | What this design does instead |
|---|---|---|
| a smooth, porcelain, early-twenties face | she is 31 and has worked nights for ten years | round 1 spends **half its generations on the face** (four different face and body reads, §10); a named face hand-pass stage with its own close-shot check |
| hair as a sculpted helmet with a bun | nothing can move; the knot sits where our braid must root | the generator gives a smooth, flat skull of hair and nothing else; the braid loop and the temple strands are **our** meshes (§5.1) |
| a heavy red loop wrapped like a towel | the one saturated colour is a shapeless blob fused to the neck | **no scarf from the generator at all**: a bare neck, and our own scarf in three states (§5.2) |
| a double-breasted sack, arms near T-pose | no waist, no vent, no tails; the skirt is weighted to the thighs and moves like trousers | a man's single-breasted coat to just below the knee with a deep vent; the skirt stripped of leg weight and put on four chains (§5.3) |
| nothing she carries, nothing that is hers | no one would remember her | a few things that are only hers and have nothing to do with grief (§2, marked ●) |

---

## 1. Who she is in the body

### 1.1 The frame
- **1.66 m, 7.5 heads (head 0.22 m), lean and wiry, not slight.** Ten years of turning and lifting patients:
  the strength is in her back, thighs and forearms and shows only in how she lifts (from the legs, close to the
  body) and in the tendons of her forearms. No sculpted muscle, no hourglass. Narrow hips, square-ish
  shoulders, long forearms, long hands. (Which exact build — gaunt, solid, narrow, plain — is decided by
  round 1, §10.)
- **The posture of nights** lives in her **clips, not in her rest pose**: shoulders rolled forward a little
  (clavicles protracted ≈ 8°), head level, chin slightly down; the upper back a little rounded, the lower back
  straight. When she is tired, it is the neck that goes. The bind pose is neutral (the rig needs it).
- **How she stands when she thinks nobody looks.** Weight on the left leg, right foot turned out 15°, hands in
  the coat pockets — or arms folded, each hand tucked into the opposite elbow (the night ward is cold at four).
- **Hands of a nurse.** Long, clean, dry; nails short and square, unpainted; knuckles reddened and chapped
  from alcohol rub. **A bare wrist**: she has not worn a wristwatch since eighteen (the one she left behind lies
  under his loupe in P3; the rhyme is for those who look). Steady and economical: she holds a taper the way she
  holds a syringe, upright and away from her body. Ballpoint on the back of the left hand (§2.4).
- **Skin.** Aegean olive gone sallow from sleeping through the days. Faint grey-violet under the eyes (the
  tear trough, not make-up). Three early grey hairs at the left temple that she does not dye.

### 1.2 The face (small in frame, true in close shots)
- **Kind of face:** long rather than round; high flat cheekbones; a strong straight nose; a wide mouth, thin
  upper lip, fuller lower; deep-set dark brown eyes; **heavy straight dark brows**, the left cut by a small pale
  scar (the tower stairs at nine; canon, never mentioned). Two faint vertical lines between the brows. These are
  the starting facts; the generator ignores small ones (the nose bump, the scar), so the face is *chosen* in
  round 1 from four large reads and *finished* by hand (§10, stage 4).
- **Her one tell: the watch.** When she is moved and will not show it, she looks down at the upside-down watch
  on her lapel. Checking the time is her way of leaving a room without moving. At game size it reads as one
  thing — **the head drops to the chest and comes back up** — and the clip `check_watch` is her emotional
  tell, not an idle. After XII it leaves her idle set (canon); in F she never looks at it. Nothing else in her
  emotional script is designed; no "stern face hiding a good heart", no "she never cries" rule. The writers
  and the animator play each scene as it comes.
- **Her unguarded habits (seen early, in P, by the player, not the camera):**
  - **the yawn** — a real one, jaw cracking, eyes watering, not hidden behind a hand: she has been awake for
    twenty-six hours (a morning idle, `yawn`, and it can fire mid-walk);
  - **the seeds** — while she waits for Lokum, arms folded, she cracks *çekirdek* between her front teeth and
    spits the husks into her fist, then into the right pocket (an evening wait idle, `seeds`, replacing a plain
    wait; it is a little undignified, and it is true of every bus station in Turkey).
- **Close shots:** no catchlight sparkle, eyes small and dark, no blush. The light that matters on her face is
  the flame's (§6).

### 1.3 Deliberately NOT designed
- **No glamour.** No make-up, no styled hair, no lip colour, no waist cinch, no neckline, no heels, no
  "beautiful despite being tired". She may be striking; she is never pretty-for-the-camera.
- **No action heroine.** No armour, corset, holster, thigh straps, fingerless gloves, pouch belts, combat or
  high-laced boots, tactical anything, no back-mounted weapon, no hero stance. **No whip-braid; the pole is never
  spun, twirled or held across the body like a quarterstaff** (§7). Her strength is a nurse's; her tool is an
  old man's.
- **No cuteness.** No big eyes, round face, decorative freckles, hair clips, bows, rosy cheeks, bounce.
- **No costume.** A woman of 2004 in plain, second-hand clothes. Not his clothes (no collarless shirt and
  waistcoat on her), not a "lamplighter outfit", not a country coat, not a fashion cardigan, not "mourning
  dress".
- **No flowing scarf.** The red never streams behind her (`ART_DIRECTION` avoid list; Journey). §3.3.
- **No "chosen one" marks.** Nothing glows on her. The only magic near her is fire, and fire is ordinary.

---

## 2. What she wears and carries — piece by piece

Colours are `ART_DIRECTION.md` §4.4 (unchanged unless noted): coat `#3B3631` (L 0.34), linen `#D3CBBB`, scarf
`#922B2F`, bag canvas `#8C8371` and leather `#5A4434`, brass `#B39858`. **New:** trousers a mid grey-brown
wool `#4E4943` (L ≈ 0.40, a value step of +0.06 from the coat, so the legs read in a run); coat body lining a
dull warm grey viscose `#7D766C`; sleeve lining narrow grey-and-cream stripes.

Each piece: **what it is · the wear · the secret (for those who look; never explained)**. ● marks the things
that are only hers and have nothing to do with him or with death.

| # | Piece | What it is | Wear | The secret |
|---|---|---|---|---|
| 2.1 | **Overcoat** (hers) | A **man's** single-breasted charcoal-brown wool overcoat, 1970s, from the Kadıköy flea market; on her it falls **just below the knee** (hem ≈ 0.42 m from the ground, ≈ 1.00 m from the collar seam); notched lapels; four horn buttons, **worn open below the second**; two deep flapped hip pockets; **a centre back vent to the hip**; a little wide in the shoulder, so the sleeves are **turned back one fold** to show the **narrow grey-and-cream striped sleeve lining** at each wrist, which lights her hands | Cuffs and pocket edges rubbed thin; shine on the right hip where the astrolabe knocks (grows through the game); the lining torn at the left pocket (canon); one horn button replaced by a plain black one | **The left front hem is heavier.** Through the torn lining things have slid into the hem: **old-lira coins** (a 250 bin, a few 50 bin), **two hair pins**, a hospital locker key. The left front panel swings a beat late and, on landings, clinks (gravity 1.3, §5.3; a sound line). In F a few new **YTL kuruş** lie in the hem beside the old lira: two currencies in one hem. In F, on the tower stairs, she works the two pins out of the hem to pin her hair up. |
| 2.2 | **Pullover** (hers) | Thin grey wool crew-neck, a man's size small | Pilled under the arms; the right elbow darned in a slightly different grey, neatly | — (a darn, nothing more) |
| 2.3 | **Shirt** (hers) | Unbleached linen, collar open, collar and cuffs out over the pullover (canon); **the neck bare** | Collar points soft and grey along the fold; cuffs frayed | Inside the left cuff, ballpoint bed numbers and times from her last shift. |
| 2.4 | **Her left hand** | — | — | Ballpoint on the back of the hand, as nurses write: **"Paz 23.45 / 17"** — the Sunday night bus back and its seat number. It fades over the chapters and is never rewritten; in F her hand is clean. Close shots only. |
| 2.5 | **Trousers** | Mid grey-brown wool `#4E4943`, straight, plain | **Shine at the right knee**: she always kneels on the right knee | At arrival, dried mud on the hems and boots only (§2.18.1). |
| 2.6 | **Boots** | Flat brown leather lace-up ankle boots on **crêpe soles** | Re-heeled; creased deep at the toe from kneeling | **The heels are worn on the outside edge — exactly like his shoes**, size 43, by the workshop door in P. She walks like him. Her steps are the quietest in the game. |
| 2.7 | **Scarf** (hers) | Narrow (0.18 m) madder-red wool, 1.70 m, hand-hemmed (canon) — **ours, not generated** (§5.2) | Faded along the outward fold; a pulled thread at one end | The hems are uneven: she hemmed it herself, badly, at a night-shift desk. Nothing more. |
| 2.8 | **Fob watch** (hers) | Steel nurse's fob watch, sweep second hand, pinned **upside down** on the left lapel (canon); bought with her first salary | Crystal scratched; the original pin broke, it hangs from a steel safety pin | **The back of the case is worn smooth in one spot by her thumb**: she rubs it during `check_watch`. In F she unpins it and lays it face down on the clock-room bench. The back is otherwise blank. |
| 2.9 | **Braid tie** | — | — | The braid is doubled up and **tied at the nape with flat lamp wick** from his drawer (her elastic snaps the first night). The same wick is in the pole. |
| 2.10 | **Shoulder bag** (hers) — **morning and arrival only** | Brown canvas messenger bag, cross-body from the right shoulder, on the left hip | Strap knotted where it broke (canon); canvas darkened where her hip rubs | Steel loops of bandage scissors in the front pocket; the phone inside switched off (canon). **At dusk she hangs it on the hook under the eaves where the pole was** — the action body carries no bag. |
| 2.11 | **Holdall** (hers) | The worn canvas holdall of Tripo set 3 — her bus luggage | — | Never unpacked; in F still by the bedroom door. |
| 2.12 | **Astrolabe** (his) | Brass, ≈ 0.15 m, on 0.12 m of his steel watch chain, the T-bar through the right pocket flap; at the **right hip**, face toward her thigh | Rim polished by his thumb (canon) | A soft brass tick against her thigh on every right step, only when the music is quiet. |
| 2.13 | **Book** (his) | Inside the coat, left inner pocket; the return ticket in its back (canon) | — | The coat's left breast hangs a little lower. |
| 2.14 | **Matchbox** (his) | Right coat pocket (canon) | — | — |
| 2.15 | ● **Lighter** (hers) | A cheap translucent plastic lighter from a *büfe*, faded green, almost empty | — | She uses it **before she trusts his matchbox**. At the first dusk it fails at Lokum's lantern, she shakes it, tries again, puts it down on the cobbles and takes out his matches (the cover). After that it lives in her pocket, unused. |
| 2.16 | ● **Hospital ID** (hers) | A laminated hospital card on a blue lanyard, in the left coat pocket | Corners split | The photo is of her at twenty-two, smiling, **with a perm**. It falls out once (when she empties her pockets on his bench in P) and she puts it back quickly. |
| 2.17 | ● **Seed husks** (hers) | — | — | *Çekirdek* husks in the right pocket, with his matchbox. §1.2. |
| 2.18 | ● **Folded white *tülbent*** | A plain white cotton head-cloth, folded small | — | Handed to her by a neighbour at the condolence chairs in P, for the Yasin reading. **Never worn on screen.** Found in her pocket later, still folded. |
| 2.19 | **The pole** (his) | §7 | | |
| 2.20 | **His glove** (his) | One brown leather lamplighter's glove, unlined, **right hand only**, too big: her fingertips stop 1 cm short | Thumb and forefinger scorched stiff from fifty years of pinching wicks | The leather still holds the shape of his hand. |
| 2.21 | **His sleeve-covers** (*kolluk*) | Black cotton tubes, elastic at both ends, from the nail by the workshop door (canon) | Oil-spotted, the left one patched | Worn **once**, in F, to wind the tower clock. |
| 2.22 | **Lokum's basket** (his) | His wicker basket with the folded blanket (canon), carried **on her left forearm** when Lokum rides (stairs, rides, between places); his lantern stands up out of it | Rim polished where a forearm held it | — (§7 "How it rides": the basket carry) |

### 2.23 How his things come onto her (her look changes with the story)
The clock was his morning; the lantern was his evening (`PREMISE_V3.md` §6). She takes on **his evening
first** and **his morning last**.

1. **P, arrival (05:17, night).** Only her own things. A night shift, then a night bus that set her down at
   the highway junction (*yol ağzı*) before dawn, then the walk up: **dried mud on the boots and trouser hems
   only**; a crushed line in the coat's nap across the right shoulder where the holdall strap sat; in a close
   shot, a faint sheen of the bus's lemon *kolonya* on her chapped hands. Coat buttoned to the second button,
   scarf high and close, the braid tucked inside the collar, the bag on her hip, the holdall in her hand.
2. **P, later.** His **astrolabe** at her right hip, his **matchbox** in her pocket, his **book** inside her
   coat. Her clothes; his instruments. At the condolence chairs a neighbour (Nebahat) lets her eyes rest once
   on the red at Lale's throat — red does not belong in a house of mourning — and says nothing; the white
   *tülbent* goes into her pocket.
3. **The first dusk.** The lighter fails at Lokum's lantern; his matches work (the cover). She hangs her bag
   on the hook under the eaves and takes **his pole** from it, and **his glove** from the nail. Her hair
   elastic has snapped; she ties the doubled braid with a length of his wick and pulls it out of the collar
   because it is in the way of the coat. From now on dusk is a **working change**, not a ritual of release: bag
   off, pole and glove on, braid out of the collar, scarf loosened (§4).
4. **Through the game.** Wear accumulates in three texture-mask stages (P / middle / F): soot on the right
   cuff and the glove, wax drips down the coat front, the hip shine from the astrolabe, mud to the boot tops,
   the ballpoint fading. (Canon, unchanged: in the cold chapters the scarf goes round Lokum's forelegs — the
   only time the red travels, and it means something.)
5. **F, the last morning.** After she puts his lantern out she **lays the glove on the step beside the second
   tea glass**, takes **his sleeve-covers** from the nail, pulls them on, climbs the tower — **pinning her hair
   up as she climbs, with the two pins from her hem** — unpins the watch, lays it face down, and winds the
   clock. *"Bu sabah ben kurdum."*

---

## 3. Silhouette

### 3.1 At game size (≈ 194 px tall at 1080 p, 117 px/m) and at 40 px on a map
The three shapes a stranger would draw from memory:
1. **A dark column that splits below the knee** — the overcoat, a little wide at the shoulders, falling to
   just below the knee; the back vent opening into two tails when she moves; **about 50 px of lighter trouser
   and boot below it**, so the legs read in every run frame. Value: L 0.34 against mid-to-light walls by day;
   rimmed by night.
2. **A short heavy loop at the nape** — the braid, doubled and tied: a 0.25 m pendulum by evening; by
   morning, nothing (tucked into the collar), and the head reads compact.
3. **A long line with a light at the end** — the pole, 1.95 m: upright beside her when she walks, trailed
   **low** behind her when she runs (the flame at hip height), raised over her only at the top of a strike.

Plus **one still point of red at the throat**, morning and evening. It never moves off her neck.

### 3.2 How she differs from everyone else
- **The townsfolk are mostly old.** The old women wear white *yazma*, the old men *kasket*. The few women of
  her mother's generation are bare-headed with short permed or hennaed hair. **She is the only woman with long
  hair, the only one in a long dark coat, and the only one carrying a pole.** (Tell the townsfolk designers the
  same.) Their stoop is in the spine; hers is in the shoulders. They stand; she stops abruptly.
- **She is the only moving vertical taller than a person** in the play layer (the pole). Townsfolk carry
  baskets, glasses, cans: things held close.
- **Light at the collar and the wrists** — the linen collar and the striped turned-back cuffs put three light
  points on the dark column, so the hands read at 18 %.
- **She must never read as a karaltı.** The separation is built in, not lit in: her face and hands lit by her
  own flame (from above and in front) and by Lokum's (from below); the linen points; the red; and she moves with
  mass (contact, breath, lag in cloth), where karaltılar move without weight. Rule for the karaltı designers:
  **no karaltı has a loop of hair at the nape, a red accent, or a light at the end of a line.** Her own karaltı,
  the last one, the eighteen-year-old: **a too-light jacket, the bus holdall in one hand, the braid single and
  short** — no coat, no pole. Not loose hair.

### 3.3 The one saturated colour, and where it sits
The scarf, `#922B2F`, **always at the throat**, in three states (our meshes, §5.2):
- **Morning:** wound close and high, a 6–8 cm band between the shirt collar and the jaw; the ends inside the
  buttoned coat. Red under the face, pulling the eye to the face at game distance.
- **Evening:** loosened as a nurse loosens her collar at handover: the wrap drops to the collarbones, wider
  and lower, the ends tucked inside the open coat. More red, still a still point. It moves with her neck,
  never behind her.
- **Midnight / cold:** pulled up to the nose.
- **Absent** in the cold chapters (on Lokum), and wherever the player leaves it in F.

The moving line of the evening is **the flame**. Colour belongs to the light; the light wins.

### 3.4 The silhouette tests
Each key pose (§9) **and the run cycle** (contact, passing, apex, landing) must pass as a filled black
silhouette at 194 px and at 40 px, on a mid-value wall and on the 05:17 night value: the pole separated from
the body by a gap; at least one hand clear of the coat; the knee drive readable under the coat; the head's
direction readable from the nose and the braid loop; the vent or tails showing the direction of motion. The
basket carry (§7) is tested at 160 px.

---

## 4. Morning and evening — one woman, two halves, no costume swap

The premise splits everyone; Lale is split upside down: a night nurse whose working self wakes at dusk.
**The same garments, worn closed by morning and open by evening.** Every change is played on screen as a short
clip under her hands, never cut.

| | **Sabah — morning (thinking)** | **Akşam — evening (moving)** |
|---|---|---|
| Hair | the doubled braid **tucked inside the coat collar** (twisted in with one hand, no clip); the head reads compact | the loop **pulled out over the collar** because it is in the way; it swings at the nape |
| Coat | buttoned to the second button; collar down (one shape; no collar-up state) | all buttons open; the fronts part in motion over the grey lining |
| Scarf | high and close (state *morning*) | loosened to the collarbones (state *evening*); midnight: up to the nose |
| Sleeves | down, cuffs turned back once | right sleeve pushed to mid-forearm under the glove's cuff |
| Hands | bare; in pockets, or busy with small things | right hand gloved, left bare; one on the pole |
| Bag | on the left hip | **left on the hook under the eaves** |
| Pole | **on its hook** unless the scene needs it; when carried, unlit, hood closed, **right hand on it, left hand in the pocket** | **lit**, upright beside her as she walks; the iron ferrule taps every second step |
| Gait | heel first, quick, then stopping short; looks at things a beat long; she yawns | longer, lower, more forward; turns plant one foot |
| Light on her | flat cool sky key; a dark vertical with a light collar; nothing on her glows | **between two flames**: the pole's wick above and in front (brow, cheekbone, hands, warm from above); Lokum's lantern from below at 0.5 m (hem, chin); a cool rim on the back edge, the braid loop and the tails |
| Silhouette | compact: column + compact head (+ the bag) | open: column splitting into tails + loop at the nape + vertical line with a flame |

**Clips:** dusk change, 3 s (bag off onto the hook, pole and glove on, braid pulled out of the collar, scarf
loosened); dawn change, 2 s (braid twisted into the collar, scarf up); buttons, 1.5 s, playable while walking.
Mesh swaps (braid loop shown/hidden, scarf state) happen on a frame where the hands cover the place. **Noon**:
morning dress, coat open — the heat. **Midnight**: evening dress, scarf up to the nose — the cold.

---

## 5. What moves — bones, behaviour, and what must never happen

All secondary motion is the core's spring chains on real bones (`DIRECTION_V2.md` §4.6c), identical in the
previz and the engine. The generated base gives 80 joints (UE5 mannequin names); we add the joints below by hand
in Blender, skin our separate meshes to them, and export through the `character` profile (still to be built,
§10).

### 5.0 What the core really does, and the path we take (binding)
`Core/st_rig.h` `SpringChain` = {stiffness (ω², 1/s²), damping (ratio), gravity, wind, limit_deg (max
deviation **from the animated pose**)}. It has **no** collision capsules, ground plane, per-chain mass, twist
limits, runtime blend weight, IK, mirroring or foot planting.

**Path (b), chosen: author the cloth in the clips, use springs as lag only.** The panel and braid bones are
**keyed** in every clip where contact matters (kneel, vault, landing, turn, strikes, sitting, the dusk/dawn
changes); springs add only lag on top, with **limit_deg 20–30° about the keyed pose** — the limit relative to
the animated pose is what prevents penetration today. Nothing in this section relies on a feature the core
lacks.

**One small core request** (native-testable, asked of the core lead, not blocking round 1): a runtime weight per
chain, `set_spring_weight(chain, w, fade_s)`, so chains blend in and out under the dusk/dawn clips instead of
popping. Until it exists the braid chain is simply keyed for the duration of those clips. A twist clamp and
two-bone IK are welcome later; nothing waits for them.

Numbers below are given as core values: **stiffness = (2πf)²**, damping = ζ, gravity multiplier, limit_deg.

### 5.1 Hair
- **Form:** the generator's skull of hair, smooth and flat, rigid on `head`. **Our meshes:** the **doubled
  braid loop** — a three-strand braid of dark brown hair, folded up and tied at the nape with a pale flat band of
  wick, a heavy loop ≈ 0.25 m from the tie to the fold, 40 mm thick (2k triangles, hair cards for stray hairs);
  and **two short temple strands** (0.10 m cards). Morning: the loop is hidden (tucked); the strands stay.
- **Bones:** `braid_01…braid_04` from `head` (root at the tie, low occiput); `strand_l_01–02`, `strand_r_01–02`.
- **Springs:** braid f 0.9 Hz → **stiffness 32**, damping 0.35, gravity 1.2, limit_deg 30; strands f 2.2 Hz →
  **stiffness 191**, damping 0.2, limit_deg 25.
- **Behaviour:** a **slow pendulum, never a whip**. *Run* — swings back 15–25° and sways once every two steps;
  *jump* — lags at take-off, floats at the apex; *landing* — drops onto the collar after the body stops, one
  rebound; *turn* — swings to the far side and back; *strike* — swings opposite the pole's arc (keyed); *wind*
  — the strands first, the loop barely.

### 5.2 Scarf — ours, three meshes, no bones
Skinned to `neck_01`, `neck_02`, `spine_05`; **no chain**. Three swappable meshes: `scarf_morning` (high
band), `scarf_evening` (loosened low band), `scarf_cold` (to the nose); ≈ 1.5k triangles each, one shown at a
time. The generator is asked for a bare neck (§10), so the neck exists under all three.

### 5.3 Coat
- **Skirt:** **four chains** — `coat_fl`, `coat_fr` (fronts), `coat_bl`, `coat_br` (either side of the vent) —
  rooted at the **hip line (≈ 0.88 m)**, `_01…_04` spaced ≈ 0.115 m so the last bone reaches the hem (0.42 m).
  The **side panels** are weighted as a blend of front and back neighbours (≈ 50/50 at the side seam), with a
  horizontal falloff between chains. The vent is the only place the cloth parts. 16 joints. (If round 1 chooses
  the mid-calf length, five bones per chain, hem 0.30 m: 20 joints.)
- **Before any chain:** the generator's skin weights put the skirt on the thighs (measured on set 3: back
  centre ≈ 50/50 `thigh_l`/`thigh_r`, front centre 100 % `thigh_r`, pelvis 0 below 47 % of height). **Step
  "strip leg influence from the skirt"** (§10, stage 5) zeroes leg weight on the skirt, keeps a 3–5 cm blended
  band at the hip, and re-weights to `pelvis` + our chains. Check: no skirt vertex below the hip line with more
  than 0.3 total leg weight.
- **Springs:** back tails f 1.4 Hz → **stiffness 77**, damping 0.5, gravity 1.0, limit_deg 25; fronts f 1.2 Hz →
  **stiffness 57**, damping 0.5, limit_deg 25; **`coat_fl` (the coin hem): stiffness 48 (×0.85), gravity 1.3.**
- **Behaviour:** *walk* — fronts part a little at each stride over the grey lining, back tails sway; *run* —
  the tails lift (up to 30–40°, keyed in the cycle), the front opens round the leading thigh so the **lining frames
  the knee**; *jump* — the hem flares like a bell at take-off, floats at the apex ("the coat is the squash and
  stretch", research_feel); *landing* — the hem comes down 2–4 frames after the feet (keyed), settles in one
  swing; *turn* — the skirt swings the old way for one beat; *kneel* — the back panels **keyed** to pool on the
  ground, the front draped over the planted thigh.
- **No collar bones.** One collar shape (down, lapels closed at the top button). Evening "open" is the
  buttons open plus a lapel bone offset of ≤ 10° only if needed (`lapel_l`, `lapel_r`, optional; not counted).

### 5.4 Bag (morning only)
`bag_01` (strap tab on the left hip, from `spine_02`) + `bag_02`: f 1.0 Hz → stiffness 39, damping 0.6, gravity
2.0, **limit_deg 15**; the bag body sits 3–4 cm outside the coat surface; the skirt under it partly weighted to
`bag_01`. It thuds; it does not bounce. Mornings are walking, not running.

### 5.5 Astrolabe and watch
- `astro_chain` + `astro_disc` from `pelvis` at the right pocket flap: f 1.6 Hz → stiffness 101, damping 0.3,
  limit_deg 20. Must never spin: until a twist clamp exists, the disc is keyed facing her thigh and the limit is
  kept small; if it twists in the previz, it becomes rigid on `thigh_r` with a 1-bone swing.
- `watch` from `spine_05` at the left lapel: f 3 Hz → stiffness 355, damping 0.5, limit_deg 15. Close range only.

### 5.6 Motion hierarchy (what is allowed to be seen moving)
At 194 px a braid, two strands, six panels, a bag, an astrolabe and a watch all answering every turn is noise.
- **Primary — the only big arcs:** the coat's **back tails** and the **braid loop**. (The pole's flame is the
  moving light line; it is not cloth.)
- **Secondary:** the front panels; the bag's thud (mornings).
- **Tertiary — close shots only:** temple strands, astrolabe, watch. At the game camera their limit_deg is
  halved (one camera-distance parameter per chain, set by the clip set).

### 5.7 The pole, its wick and its flame
- A **rigid part set**, not a chain (§7): one prop mesh, four attachment variants switched on clip events.
  Its **hood** (the cup's slotted lid) is one hinge joint on the prop. The **flame** is a shader-and-card
  flame driven by the core: it leans against the velocity of the head (≤ 60°), stretches 1.0–1.6× with speed,
  gutters to a bead on a fast strike and recovers in 0.3 s. It never goes out from motion (putting it out is a
  deliberate act: the pinch, §9.8).
- Its light on her is a drawing light only (≈ 1 m), so that she is lit, not the world (`MECHANIC.md` §3.1).

### 5.8 Facing and mirroring (binding)
**The whole character mirrors with her facing** (mesh and props: scale X −1 on the root, with mirrored
clips). In play, the glove, the astrolabe and the coin hem swap sides when she turns; nobody can see that at
194 px. **Close shots and cinematics are authored in one facing only (facing screen right)**, where the
asymmetry is true. Before any clip is authored: a check for negative-scale skeletal meshes goes to the
`UE_API_FACTS.md` keeper, with the fallback of a mirrored skeleton asset. Never "pole in the hand away from the
camera" with a fixed glove hand.

### 5.9 Totals
Added joints: braid 4 + strands 4 + coat 16 + bag 2 + astrolabe 2 + watch 1 = **29** on her (109 total), +1
hood on the pole prop.

| Mesh | Triangles | Note |
|---|---|---|
| generated base (body, face, coat, trousers, boots, skull hair) | ≤ 46,000 | ask `face_limit` 42,000 (it overshoots 3–12 %) |
| braid loop + 2 strands | 2,400 | evening only visible |
| scarf (one of three states) | 1,500 | |
| glove (evening) / bare hand (shared) | 1,500 | |
| astrolabe + chain | 1,500 | |
| watch + pin | 300 | |
| bag (morning) / basket (when Lokum rides) | 4,000 | never both |
| **body total, worst frame** | **≈ 57,200** | inside the 60k character budget |
| pole (separate part) | 3,000–4,000 | shaft in code, head generated or code |
| sleeve-covers (F only) | 800 | swapped in |

### 5.10 What must never happen
- a statue with sliding feet (strides authored for the speeds `ACTION.md` sets, never stretched);
- cloth through the body: a tail in a thigh, the braid through the collar, the bag through the hip, the pole
  through her head or coat — every clip checked frame by frame at the game camera and at close range;
- the coat moving as trousers (the skirt webbing between the knees: the auto-rig's fault, §5.3);
- jelly: wobbling after stopping, bouncing on idle, a braid that springs back like rubber;
- the coat as rigid boards; pops at the morning/evening switch or when a clip starts;
- the red streaming behind her;
- motion with no cause: wind indoors, or a chain against the chapter's one wind field.
- Every chain has its own frequency; every chain settles in at most one and a half swings; all share one wind
  field per chapter.

---

## 6. How she is lit (two rules beyond the table in §4)
**By night, the brightest thing on her is her right hand** (it holds the pole near the flame), so the hands —
the face of a person at 18 % — read first. **By day, her face is the lightest thing on her** above the linen
collar, never the scarf.

---

## 7. The pole — *fenerci sırığı*, his

> **Director's amendment (2026-11-27, after `docs/design/ACTION.md` revision 2 was signed).** Where this
> section and ACTION.md §2.4–2.5 differ, **ACTION.md gives the numbers and the mechanics, this section gives
> the look.** Binding from now on:
> - **Length 1.80 m** (not 1.95): every reach, arc and vault number of the action layer is built on it. It is
>   still longer than she is.
> - **Three ash sections joined by two brass sleeves; it folds to 0.65 m.** The "three polished grip zones"
>   below are the three sections: his hands wore each one pale, and the sleeves carry the dents. By morning it
>   rides folded on her bag's strap (the bag is morning-only, §5.4), which keeps the morning silhouette compact
>   and her hands free for the taper and the basket; **at the first dusk she joins it — two clicks — as part of
>   the ritual of the braid.** In the evening it is never folded.
> - **The head is one design in both documents:** the forged iron hook, and beside it the pierced brass wick
>   cup under its hinged slotted lid — the lid is ACTION's "hood" (the *Kapa* verb closes it), and the slot's
>   small glass collar shows the band colour of the hour the flame carries. She finds the pole in P3 on his
>   bench with the lid off, under the loupe, his last repair, and finishes it herself.
> - **The iron-shod butt plants and vaults; the flame end sweeps and stays up.** The pole is never spun.
> - Stand-ins and prompts that say 1.95 m are read as 1.80 m (the `pole_full_test` prompt may run as written:
>   it is a test of thin long objects, and the shaft is built in code either way).

Made by him in 1972 to hang the five wedding lanterns at Feride's wedding; used for thirty-two years to light
and trim his own lantern; hung under the eaves the day he died (`GAME_BIBLE.md` F). Not a London lamplighter's
pole and not a church candle-lighter: **what a watchmaker-tinkerer in an Aegean hill town would forge to lift
lanterns onto brackets and light them** — closer to a *fener alayı* or *kandil* pole.

| Part | Design |
|---|---|
| **Length** | **1.95 m** (1.17 × her height): reaches a lamp at 3.0 m standing; long enough to vault a garden wall; short enough to carry through a door at an angle |
| **Shaft** | **ash**, 30 mm at the butt to 26 mm at the head, linseed-oiled dark honey-brown (`#6B5646`), with **three polished, paler zones where his hands held it**: 0.55–0.75 m from the butt (low), 1.25–1.40 m (middle), **1.60–1.70 m (his overhead lighting grip)**. Her hands land in his places. |
| **Weight** | 1.4 kg, balance point 0.80 m from the head; she carries it head-up |
| **Head** (≈ 0.20 m) | **a forged iron *çengel*** (hook), 70 mm opening, for lifting a lantern by its bail onto a bracket and off again; and beside it **a brass *fitillik***: a short wick holder inside a **pierced brass cup** (≈ 45 mm across, like the mouth of a *kandil*), with a **hinged lid that has one narrow slot**, so that closed, the flame still shows as a line of light in its hour's band colour (`MECHANIC.md`: the pole's hood). Silhouette: **hook + cup**. No snuffer: she puts flames out with her fingers (§9.8). |
| **Collar** | brass, with **his mark — a small sun over a key** — and under it, small, the letter **F** (Feride; explained only by the crate's label in F) |
| **Butt** | forged iron ferrule with a blunt point, worn flat on one side from stone — planted in a vault, it strikes in the straight-down pogo |
| **Wear of his hands** | the lid's hinge mended with **brass wire, the same mend as on his reading glasses**; soot in the cup; old wick ash; the lower shaft dented by fifty years of cobbles |
| **Colour** | bright only where hands touch and at the lid's slot; brass ≤ C 0.10 |
| **Built how** | the shaft in code (a cylinder with a wear map); the head and ferrule from Tripo (`lale_round1.json` pole prompts) or code; the lid a separate part for its hinge, the slot a `glass` slot |

**Attachment variants (a part set; switched on clip events, no IK):**
`pole_hand_r_balance` (trail carry), `pole_hand_r_upper` (walking staff), `pole_shoulder_r` (on
`clavicle_r`, morning carry, rare), `pole_world` (detached: planted for the vault, the wait and the landing, or
lying on the ground for the kneel). In two-handed clips the **left hand is keyed on the shaft**; cross-fades
between two-handed clips are ≤ 0.1 s.

**How it rides.**
- **Morning:** on its hook unless needed; carried unlit, right hand on it, left hand in the pocket.
- **Evening, walking:** upright in the leading hand at the middle zone, the cup 0.3 m above her head, flame
  point ≈ 2.25 m; the ferrule taps the cobbles every second step — *tak* — and Lokum's bell answers.
- **Running — the trail carry:** right hand at the balance point at hip height, the pole tilted **5–10° down
  behind**, the ferrule ahead of her pelvis, **the flame at hip-to-waist height (0.9–1.0 m) behind her**,
  streaming back. Braid loop at the nape, flame low: the two lines never cross. In a run she draws a line of
  light behind her.
- **Basket carry (Lokum rides):** the basket on the **left forearm**, its lantern at ≈ 1.1 m; the pole
  **sloped back over the right shoulder**, the flame behind and above at ≈ 1.9 m. Two flames at two heights, her
  face between them. Silhouette-tested at 160 px.
- **Climbing / mantle:** one-handed; the pole held in the right hand and swung clear of the ledge, or planted
  as the step. Never on her back.
- **Striking:** tool gestures only — **beat** (overhead arc from behind to in front, a carpet-beater's swing),
  **hook-pull** (the çengel catches and pulls), **plant** (the ferrule straight down, the pogo: its readability
  is its straightness). Never spun, never twirled, never held across the body.
- **Waiting:** planted upright beside her, her hands on it at the middle zone — or her arms folded and the
  pole leaning on her shoulder while she cracks seeds.

---

## 8. Lokum beside her — the pair as one composition
- **Scale:** Lokum 0.38 m long, the lantern ring ≈ 0.33 m: **one fifth of her height**, level with her boot
  tops; his flame point (0.45–0.55 m) at her knee.
- **Two shapes:** she is the vertical, he the horizontal; at rest the pair is **an L or a T**.
- **Two lights:** by evening the high light (the pole, ≈ 2.25 m) and the low light (his lantern, ≈ 0.5 m);
  a line between them passes through her hands and face. By morning, one flame, his.
- **Rhythm:** she moves in bursts and stops; he never changes pace. She leads 1.5–3 m, stops, plants the
  pole, folds her arms, cracks a seed; he plods into the space at her feet and the composition closes. The
  sound of the pair: the ferrule's *tak*, his bell, his shell scraping.
- **Never:** side by side in step; her looking down at him tenderly in a held shot; him on her shoulder or in
  her bag; him guiding. He shows nothing on his shell. In F she looks back at him for the first time (canon).

---

## 9. Ten poses that define her

UE5 mannequin joints; angles relative to the A-pose rest; "forward" is her facing. All poses are authored
**facing screen right**; play mirrors the whole character (§5.8). Panel and braid bones are keyed in every pose.

1. **At his door (P, 05:17).** 0.45 m from the door, three-quarter away (lost profile). Weight on the left
   leg, right knee bent 8°, right foot out 15°. Spine_04–05 flexed 6°, clavicles protracted 8°. Hands in the
   coat pockets (the turned-back cuff covers the entry line). Head tilted up 14° to the lit window. Coat
   buttoned, scarf high, bag on the hip, holdall at her feet. *Variant (the gesture to remember):* the right
   hand out, palm flat on the door at 1.35 m, head dropped 18°; then the hand taken away without pushing.
2. **THE COVER — kneeling to light Lokum's lantern (the first dusk).** Right knee on the cobbles, left foot
   forward, left thigh horizontal, pelvis 0.52 m; **back straight and vertical**; head flexed 35° to the lantern.
   Left hand cupped round the match flame 0.08 m from the lantern's open door; right hand holding the match
   upright, fingers pinched, forearm on the left knee. The back panels pooled on the cobbles behind the right
   knee (keyed); the braid loop out at the nape; the scarf loosened. The pole on the ground beside her, along her
   line; the plastic lighter by her knee. Lokum side-on in front of her knee, head out.
3. **The first step of a run.** Zero anticipation. Pelvis lowered 4 cm, body leaning 12° from the ankle;
   rear (right) leg pushing (thigh −15°, knee 10°, ankle plantar 25°), front thigh flexed 55°, knee 85° — **the
   front panel opening round the knee, the lining framing it**; the pole in the trail carry, the flame low
   behind; the left arm forward (shoulder 40°, elbow 80°). The back tails and the loop still hanging: the lag is
   the read.
4. **The vault.** Apex frame. The ferrule planted 1.2 m ahead of the take-off; the pole at 70°. **Both hands in
   the upper zones: right at 1.65 m from the butt (≈ 1.55 m above the ground), left at 1.30 m (≈ 1.22 m)** — a
   push-over, not a hang: pelvis ≈ 1.40 m beside and past the pole, torso pitched forward over the hands 20°,
   right arm nearly straight down to the grip, left arm bent and pushing; legs swung forward together, knees bent
   30°; head turned to the landing. The coat fanned below her like a bell turned sideways (keyed); the loop
   floating. *(Targets; re-derived in the rig in round 2 before the shaft's wear map is painted.)*
5. **The beat at a lamp in the air.** Apex of a jump (feet 0.85 m up): contact frame of the overhead beat —
   arms extended up and forward (shoulders 150°), hands at the upper zones, the pole at 55°, the cup at the
   lamp ≈ 3.2 m; one long line from the rear toe to the cup; rear leg extended, front knee tucked to 90°. The loop
   swung opposite the arc; the tails lifted.
6. **The landing.** Greatest compression after ≈ 1.5 m: feet 0.4 m apart, pelvis dropped 0.22 m, spine flexed
   20°, **head 2 frames late**; the ferrule planted beside the right foot as a third leg, right hand at the low
   zone; left arm out. The hem coming down after the feet; the loop dropping onto the collar.
7. **Turning the astrolabe.** Standing square, feet 0.25 m apart; the astrolabe raised on its taut chain to
   sternum height in both hands, elbows in, right thumb pushing the rim, head flexed 25°. Evening: the pole in
   the crook of the left elbow, leaning on the shoulder. The one pose in which she looks like him.
8. **Putting a flame out.** The pole lowered through the left hand until the cup is at face height; the
   gloved right hand pinching the wick through the open lid; head turned 15° from the smoke, eyes half closed.
   *Variant (F, canon):* at his lantern on the wall, both hands cupped round the glass at 1.7 m, face 0.15 m
   from it, lips pursed — then the breath.
9. **Dawn on his step.** On the workshop step (0.20 m), knees high, feet flat and apart; **she is rubbing her
   right knee with the heel of her hand** (the kneeling knee, ten years of it), the other forearm on the other
   knee; a glass of tea steaming on the step by her boot; head turned toward the hills, mid-yawn or just after.
   The pole on the door frame; Lokum on the left of the step where his saucer was. A person at dawn, not a
   portrait of grief.
10. **Winding the clock (F).** Both hands on the crank at chest height, feet 0.6 m apart, left forward, hips
    dropped; the pull-down phase, elbows driving down, back straight, head down. His sleeve-covers on her
    forearms; no glove; **the hair pinned up** (with the two pins from the hem); the watch face down on the
    bench; the skirt swinging with each turn.

---

## 10. From this design to her model (the pipeline)

1. **Stage 0 — the cover scene.** Build the cover (`ROUND1_PROTOCOL.md` §1) once in Blender with the draft
   (`tripo_test3/chr_lale/rigged.glb`) as a stand-in, so that every round-1 model is dropped into a composed,
   lit frame and judged there.
2. **Stage 1 — round 1** (`lale_round1.json`): **eight text-to-model generations, two questions.** Four
   *costume* variants on one common face (a–d), and four *face and body* reads in the baseline costume (e–h).
   The generator is asked only for what it does well: an adult body, a face, coat, trousers, boots, a **smooth
   flat skull of hair** and a **bare neck**. Never: the scarf, the braid or a knot, loose strands, the watch, the
   bag, the pole, the glove. Each of the eight is then **auto-rigged** (`tripo_rig_model`, biped, spec `unreal`)
   so the motion questions can be answered in round 1. Two variants also get an image route
   (`lale_round1.json` → `from_image`).
3. **Stage 2 — look in our light** (`ROUND1_PROTOCOL.md` §2): boards per variant (turnaround, face, hands,
   nape, the cover frame, game size day/night, silhouettes, run and strike mock-ups, skirt weight map), the
   comparison sheet, blind viewers, and the owner's choice of **two finalists**.
4. **Stage 3 — round 2** on the finalists (`ROUND1_PROTOCOL.md` §5): in Blender, combine the chosen costume and
   the chosen face (head graft for the input images only), arms re-posed to 40–45°, palette grade; neutral
   front/side/back renders at ≥ 1024 px → `tripo_multiview_to_model` (HD, detailed texture, face_limit 42k);
   `tripo_texture_model` if only colours fail.
5. **Stage 4 — the face pass (named stage, its own check).** Whatever the generator gives: the texture of the
   face redone at higher density (the face UV island enlarged and re-baked), the brow scar, the under-eye
   colour, the grey at the temple, the nose; checked in a close shot by the candle light of the cover. Not an
   afterthought: if the face fails here, she is not finished.
6. **Stage 5 — rig and cloth.** `tripo_rig_model` (biped, `unreal`, 80 joints); re-bind at the corrected
   A-pose; **strip leg influence from the skirt** (§5.3: separate the skirt by texture mask and distance from the
   thigh capsule; check the interior thigh vertices exist; zero thigh/calf weight below the hip band; re-weight
   to pelvis and our chains; the 0.3 check); then our 29 joints and meshes (braid loop, strands, three scarf
   states, glove, sleeve-covers, bag, basket, astrolabe, watch, pole part set), the wear stages as masks.
   **Prerequisites (not ours to build; on the list before round 2):** the `character` profile and a skinned ingest
   in cozykit (meshopt decode via `cozykit/tools/gltf_decode.mjs`, keep JOINTS/WEIGHTS, ≤ 4 influences, rest pose
   facing −Z).
7. **Stage 6 — the ten poses and the cycles** (walk, run, jump, land, beat) in the previz at the game camera,
   with the cloth keyed and the springs on — the test that decides: a stranger watching for ten seconds can draw
   her from memory.

---

## 11. Open, for the director
- **Changes to `CHARACTERS.md` (to be carried over by the director):** coat to just below the knee; trousers a
  value lighter; the braid doubled and wick-tied, tucked into the collar by morning (CHARACTERS has it at the
  nape always, pinned on the ward); the scarf as three states that never fly; the bag left at home by evening;
  the lighter, ID card, seeds and *tülbent*; the yawn and the seeds as idles; old-lira coins; "Paz 23.45 / 17";
  the pole head (çengel + fitillik, no snuffer) and a third grip zone; the townsfolk line about bare heads.
- **Clip list additions:** `yawn`, `seeds` (wait), `dusk_change`, `dawn_change`, `basket_carry_with_pole`,
  `mantle_one_hand`.
- **Core:** `set_spring_weight` (§5.0). **UE facts:** negative-scale skeletal meshes (§5.8).
- **The name:** the task brief says "Sabri Usta"; `GAME_BIBLE.md` insists on **Sabri Efendi**. This document
  follows the bible until the owner says otherwise (`LALE_TR.md` asks him).
- If `ACTION.md` chooses a different tool than the pole, §7 is redone; the rest stands.

---

## 12. Decisions after critique

Three critics, 41 findings. Where they pulled in different directions I chose; the reason is given.

### 12.1 The choices that settle conflicts
- **Hair.** The owner's critic: "letting the hair down at dusk" is a loaded cliché. Truth: a single whipping
  braid with a pole is Lara Croft / Aloy. The keep-list wanted the dusk change on screen. **Chosen:** the braid
  is doubled and wick-tied (a heavy pendulum, never a whip); by morning it is tucked into the collar, by evening
  pulled out because it is in the way — a working change, on screen, without the meaning of release. The
  18-year-old karaltı loses the loose hair.
- **Scarf.** All three critics. **Chosen:** the owner's critic's version (never leaves the throat; the red
  travels only to Lokum), built the animator's way (ours, three meshes, no bones), with truth's rejection of
  the mother's scarf.
- **Coat length.** Animator: below the knee for the leg read. Owner's critic and keep-list: the tails are the
  motion. Truth: v8's fitted knee coat is an adventuress. **Chosen:** the **same man's coat, just below the
  knee** — on a 1.66 m woman a man's knee-length coat falls exactly there, so it stays true — plus lighter
  trousers and a visible lining. The mid-calf length survives as variant **b** and is decided by the run
  silhouettes, not by taste.
- **Cloth system.** Animator's path (a) core work vs (b) authored cloth. **Chosen (b)**, with one small core
  request; nothing waits for the core.
- **Round 1.** Owner's critic: vary faces. Animator: rig and pose in round 1. **Both:** four costumes + four
  faces, all eight auto-rigged.

### 12.2 Finding by finding
| # | Source | Finding | Decision |
|---|---|---|---|
| 1 | owner | No image of her | **Accepted.** The cover (top of this doc, pose 2) is named; stage 0 builds it; every variant is judged in it. I cannot render it inside this task (I write only documents); the character studio builds it first (`ROUND1_PROTOCOL.md` §1). |
| 2 | owner | Evening scarf = Journey scarf | **Accepted.** Scarf chain and 5 bones deleted; red a still point; travels only to Lokum. |
| 3 | owner | Every object is about him or death | **Accepted.** Cut the tally marks, the let-down hem; the darn kept as a plain darn with its meaning removed (it is a cheap physical detail on the keep-list). Added only-hers things: büfe lighter, hospital ID with the perm photo (the faintly embarrassing one), seed husks. |
| 4 | owner | Watch tally marks are fake seriousness | **Accepted.** Back blank, worn smooth by her thumb. |
| 5 | owner | Eight coats on one face | **Accepted.** Four costume variants + four face/body reads; face pass promoted to stage 4. |
| 6 | owner | Stoic sad heroine type | **Accepted.** Watch is the only tell; stern/never-cries rules deleted; the yawn and the seeds added; pose 9 rewritten (rubbing her knee, tea). |
| 7 | owner | Hair down at dusk cliché | **Accepted in part.** Practical motivation and no release meaning; the braid not "lost-grips loose" but doubled and tucked/pulled out (see 12.1). Loose-hair karaltı dropped. |
| 8 | owner | Pale ring contradiction | **Accepted.** Deleted. |
| 9 | owner | Basket missing; hands overbooked | **Accepted.** Basket in §2.22 and §7; bag gone by evening; basket-with-pole pose tested at 160 px. |
| 10 | owner | Everything moves equally | **Accepted.** §5.6 hierarchy; 49 → 29 joints. |
| 11 | owner | v5 and v7 contradict the story | **Accepted.** Both dropped; v5's darkness folded into the baseline as plain dark clothes. |
| 12 | animator | Auto-rig puts the skirt on the thighs | **Accepted.** Stage 5 step and the 0.3 check; round-1 weight heat-map. |
| 13 | animator | §5 specifies cloth the core lacks | **Accepted.** §5.0 path (b); stiffness values restated; `set_spring_weight` requested. |
| 14 | animator | Coat bones stop short; six chains tear | **Accepted.** Four chains from the hip line to the hem; sides blended; 16 joints. |
| 15 | animator | Mid-calf coat hides the run | **Accepted in part.** Hem just below the knee (0.42 m, not 0.48–0.52, which is at the knee), trousers +0.06 L, lining shown; mid-calf kept only as variant b, decided by the run silhouettes. |
| 16 | animator | Generated scarf fused | **Accepted.** Out of all prompts; bare neck asked; ours in three states; a stand-in red band added in round-1 renders. |
| 17 | animator | Generated knot and strands are lumps | **Accepted.** "Smooth and flat, tied out of sight, no bun, no loose strands"; nape close-up is a required check. |
| 18 | animator | Collar up/down tears the coat | **Accepted.** Collar-up dropped; collar bones removed. |
| 19 | animator | Facing undefined | **Accepted.** Whole character mirrors; close shots in one facing; UE check requested. |
| 20 | animator | Pole needs sockets; no IK | **Accepted.** Four-variant part set, keyed left hand, ≤ 0.1 s cross-fades, one-handed mantle. |
| 21 | animator | Vault pose impossible | **Accepted.** Third grip zone at 1.60–1.70 m (his overhead grip, which the beat also uses); push-over pose. |
| 22 | animator | Bag over coat will clip | **Accepted.** The bag is a morning object; if it ever runs, limit 15° and an offset. |
| 23 | animator | Flame, braid, scarf stack behind the shoulders | **Accepted.** Flame trail at hip height, pole 5–10° down behind; the scarf no longer flies. |
| 24 | animator | Rest pose bakes attitude and accessories | **Accepted.** Neutral shoulders in all prompts, sleeves at the wrist, watch removed, negative list extended; arms re-posed in round 2. |
| 25 | animator | Round-1 pictures are all still | **Accepted.** All eight rigged; five side-view poses with raw and keyed cloth; silhouettes at 194 and 40 px; heat-map; thigh cross-section; nape; hands; "leg read: yes/no". |
| 26 | animator | Budget incomplete; no character profile | **Accepted.** §5.9 recount (≈ 57k worst frame; face_limit 42k); profile and skinned ingest listed as prerequisites. |
| 27 | animator | Morning carry contradicts pockets | **Accepted.** Pole on its hook by morning; when carried, one hand in a pocket; cuff covers the entry. |
| 28 | truth | No kuruş in October 2004 | **Accepted.** Old-lira coins in P; YTL kuruş beside them in F. |
| 29 | truth | "Pz" reads Monday | **Accepted.** "Paz 23.45 / 17". |
| 30 | truth | Pale ring and false nurse claim | **Accepted.** Bare wrist since eighteen; the fob watch bought with her first salary. |
| 31 | truth | Pole head is a church candle-lighter on a Victorian pole | **Accepted.** Çengel + pierced brass fitillik cup with a slotted lid; no snuffer, no valve chains. |
| 32 | truth | "Only bare-headed woman" | **Accepted.** Rewritten in §3.2. |
| 33 | truth | Journey + Mikasa | **Accepted.** Red never flies; not her mother's. The mother's hand is not moved elsewhere either (it would be one more grief object). |
| 34 | truth | Braid + pole + vault = Lara/Aloy/Rey | **Accepted.** Doubled braid; pole never spun or held as a quarterstaff; strikes are beat, hook-pull, plant. |
| 35 | truth | v4 waxed coat is British | **Accepted.** v4 dropped. The leather-apron counterpart **rejected**: one of his garments in F (the kolluk) is enough. |
| 36 | truth | v2 is his clothes on her | **Accepted.** His shoulders survive as "a little wide"; his clothes do not. |
| 37 | truth | v7 hygge cardigan | **Accepted** (dropped). His hırka as a cold layer **rejected**: the cold layer stays the wool cap and mittens of ART_DIRECTION §4.4 (and it would be one more of his things). |
| 38 | truth | Tally marks read as a kill count | **Accepted.** Same as 4. |
| 39 | truth | Mourning-household truth | **Accepted.** Red noticed once by Nebahat; the white tülbent in the pocket, never worn on screen. |
| 40 | truth | How a night bus delivers you | **Accepted.** Yol ağzı; mud on boots and hems only; strap line on the shoulder; kolonya sheen. |
| 41 | truth | Truer lining | **Accepted.** Grey-and-cream striped sleeve lining; plain grey viscose body lining. |
