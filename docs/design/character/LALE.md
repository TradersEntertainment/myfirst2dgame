# Lale — character design (karakter tasarımı)

Written 2026-11-27 (night) by the character designer, from `DIRECTION_V2.md` §4 (4.6, 4.6b, 4.6c),
`PREMISE_V3.md`, `DIRECTOR_NOTES.md`, `CHARACTERS.md`, `GAME_BIBLE.md`, `ART_DIRECTION.md`, the three Tripo
reports and the two action research digests. It **extends** the Lale sheet of `CHARACTERS.md` (height,
colours, the scarf, the watch, the clips stay); where it proposes a change, the change is marked
**[öneri / proposal]** and waits for the director. The owner's summary in plain Turkish is `LALE_TR.md`;
the first round of generation is `lale_round1.json`.

> **Sahip için tek cümle:** Lale'yi bir kostüm değil, bir insan olarak tasarladık: on yıl gece çalışmış bir
> hemşirenin bedeni, dedesinin saati ve feneri arasında bölünmüş bir gün — sabahları düğmeli, toplu ve
> sessiz; akşamları açık, saçı örgü halinde savrulan ve elinde dedesinin yanan sırığıyla.

---

## 0. Why the first draft fails, and what this design must beat

`previews/character/lale_taslak_0.jpg` is competent and anonymous. Read honestly, at the size she is played:

| What the draft shows | Why it fails | What this design does instead |
|---|---|---|
| a smooth, porcelain, early-twenties face | she is 31 and has worked nights for ten years; the generator's default "woman of thirty" is a model of twenty-two | age is written into the prompt as specific facts (§1.2), and the negative prompt forbids the doll |
| hair as a sculpted helmet with a bun | nothing for the owner's "saç güzel oynasın" to move | the generator makes only a close skull-cap of hair and a small knot; the braid is **our** skinned mesh (§5.1) |
| a heavy red loop wrapped like a towel | the one saturated colour is a shapeless blob that hides the neck and jaw | a narrow scarf, wound once; red at the throat by morning, a red line in the air by evening (§4) |
| a double-breasted coat as a sack, arms near T-pose | no waist, no vent, no tails; nothing reads in motion | a man's single-breasted overcoat with a deep back vent, skirts that split into four moving panels (§5.3) |
| nothing she carries, nothing she has done | "a mannequin in a coat; no one would remember her" | every piece carries the work it has done and one secret (§2) |

The neighbour in the same set (`chr_neighbour`) is the proof that it can be done: the generator gave her
age, weight, a real face, because her prompt was made of facts. Lale's prompt never was.

---

## 1. Who she is in the body

### 1.1 The frame
- **1.66 m, 7.5 heads (head 0.22 m), lean and wiry, not slight.** Ten years of turning, lifting and
  carrying patients: the strength is in her back, thighs and forearms, and it shows only in how she lifts
  (from the legs, close to the body) and in the tendons of her forearms when her sleeves are pushed up. No
  sculpted muscle, no athletic glamour, no hourglass. Narrow hips, square-ish shoulders (2.0 head widths),
  long forearms, long hands.
- **The posture of nights.** The shoulders roll forward a little (clavicles protracted ≈ 8°) from bending
  over beds; the head is carried level and the chin slightly down — the posture of someone who reads
  charts by a desk lamp and watches a monitor from the side of her eye. Her upper back is a little rounded;
  her lower back is straight. She never slumps from the waist; when she is tired, it is the neck that goes.
- **How she stands when she thinks nobody looks.** Weight on the left leg, right foot turned out 15°, both
  hands in the coat pockets — or arms folded with each hand tucked into the opposite elbow (the night ward is
  cold at four). Then, the private one: she pulls the braid forward over her right shoulder and runs its end
  through her fist, the thumb working the knot of the tie (§2.9). She stops the moment someone appears.
- **Hands of a nurse.** Long, clean, dry; nails cut short and square, unpainted; the knuckles of both hands
  reddened and a little chapped from alcohol rub (thirty times a shift); a pale ring of skin where a watch
  strap is never worn (nurses don't wear wrist watches — hence the fob watch). Steady, economical: she holds
  a taper the way she holds a syringe, upright and away from her body. Ballpoint ink on the back of the left
  hand (§2.4).
- **Skin.** Aegean olive gone sallow and indoor-pale from sleeping through the days: the colour of someone
  who sees the sun on the way home. Faint grey-violet under the eyes (anatomy, not make-up: a slight hollow of
  the tear trough). Three early grey hairs at the left temple that she does not dye.

### 1.2 The face (small in frame, true in close shots)
- **Kind of face:** long rather than round; high flat cheekbones; a **strong straight nose with a slight bump
  at the bridge** — his nose (the player who has looked at nothing else will not know; the player who has
  seen his reading glasses on the bench, mended at the bridge, might); a wide mouth with a thin upper lip and
  a fuller lower one; a firm jaw; deep-set dark brown eyes; **dark, heavy, straight brows**, the left one cut
  by a small pale scar (the tower stairs at nine; never mentioned). Two faint vertical lines between the
  brows, the beginnings of lines at the eyes. A face that looks stern at rest: strangers think she is angry;
  patients learn she is not.
- **What it does when she is moved and will not show it.** It does not crumple and it does not cry. In
  order: the lips press together and the mouth's corners go down; the jaw muscle tightens once; she breathes
  out through the nose; **and she looks down at her watch.** Checking the time is her way of leaving a room
  without moving. At 26 px this reads as one thing — **the head drops to the chest and comes back up** — and
  it is her signature emotional beat (the clip `check_watch` becomes an emotional tell, not an idle). After
  XII the clip leaves her idle set (canon); in F she never looks at the watch, so the player sees, for the
  first time, the face do the thing it has been avoiding.
- **Close shots:** no catchlight sparkle, eyes small and dark, no blush. The light that matters on her face
  is the flame's (§6).

### 1.3 Deliberately NOT designed
- **No glamour.** No make-up, no styled hair, no lip colour, no waist cinch, no neckline, no high heels, no
  "beautiful despite being tired". She may be striking; she is never pretty-for-the-camera.
- **No action heroine.** No armour, leather corset, holster, thigh straps, fingerless gloves, belts of
  pouches, combat boots, tactical anything, no back-mounted weapon, no hero stance. Her strength is a
  nurse's and her tool is an old man's.
- **No cuteness.** No big eyes, round face, freckles-as-decoration, hair clips, bows, rosy cheeks, bounce.
- **No costume.** Nothing period-theatrical: she is a woman of 2004 in plain clothes, a little old-fashioned
  because she buys second-hand and wears things until they are done.
- **No "chosen one" marks.** Nothing glows on her. The only magic near her is fire, and fire is ordinary.

---

## 2. What she wears and carries — piece by piece

Colours are `ART_DIRECTION.md` §4.4 (unchanged): coat `#3B3631`, linen `#D3CBBB`, scarf `#922B2F`, bag canvas
`#8C8371` and leather `#5A4434`, brass `#B39858`. Each piece: **what it is · the wear · the secret**.

| # | Piece | What it is | Wear | The secret (for those who look; never explained) |
|---|---|---|---|---|
| 2.1 | **Overcoat** (hers) | A **man's** single-breasted charcoal-brown undyed wool overcoat, 1970s, bought for little at the Kadıköy flea market; to mid-calf (1.12 m from the collar seam); notched lapels; four horn buttons; two deep flapped hip pockets; **a centre back vent to the hip** (0.42 m); a little wide in the shoulder, so she wears the sleeves **turned back one fold**, showing a band of the paler lining at each wrist — which lights her hands (§3.4) | Cuffs and pocket edges rubbed thin; shine on the right hip where the astrolabe knocks (grows through the game); the lining torn at the left pocket (canon); one horn button replaced by a plain black one sewn in white surgical thread | **The left front hem is heavier.** Through the torn pocket lining things have slid into the hem: kuruş coins, two hair pins, a hospital locker key. The left tail swings a beat later than the right and, on landings, clinks (spring mass ×1.3, §5.3; a sound designer's line). Nobody in the game hears it but the player. |
| 2.2 | **Pullover** (hers) | A grey wool crew-neck, thin, a man's size small | Pilled under the arms; the right elbow darned in a slightly different grey | **The darn is a surgeon's**: tiny, perfectly even stitches in a grid — she mends cloth the way she closes a wound. Seen in a close shot when the sleeves are pushed up. |
| 2.3 | **Shirt** (hers) | Unbleached linen, collar and cuffs out over the pullover (canon) | Collar points soft and a little grey along the fold; cuff edges frayed | Inside the left cuff, a line of ballpoint numbers — bed numbers and times from her last shift, Thursday night, the night of the funeral. |
| 2.4 | **Her left hand** | — | — | Ballpoint on the back of the hand, as nurses write: in P "Pz 23.45" (the Sunday night bus back). It fades over the chapters and is never rewritten; in F her hand is clean. Close shots only. |
| 2.5 | **Trousers** | Dark charcoal wool, straight, plain | **Shine at the right knee**: she kneels on the right knee, always (canon: one knee down) | A let-down hem with the old crease line still visible: bought for someone shorter, or for an earlier, smaller her. |
| 2.6 | **Boots** | Flat brown leather lace-up ankle boots on **crêpe soles** (quiet on ward floors) | Re-heeled; creased deep at the toe joint from kneeling | **The heels are worn on the outside edge — exactly like his shoes**, size 43, which still stand by the workshop door in P (`CHARACTERS.md`: "the heels worn on the outside edge"). She walks like him. Also: her steps are the quietest footsteps in the game (sound design: everyone else's soles clack on the cobbles). |
| 2.7 | **Scarf** (her mother's) **[öneri]** | Narrow (0.18 m) madder-red wool, 1.70 m, hand-hemmed (canon) | Faded a little along the fold that faces out; a pulled thread at one end | **The two ends are hemmed by two hands**: one with small even stitches (her mother's, Feride's), the other with big crooked ones — a seven-year-old finishing what her mother left unfinished, at his kitchen table. The one deep red in the game is her mother's. |
| 2.8 | **Fob watch** (hers) | A steel nurse's fob watch with a sweep second hand, pinned **upside down** on the left lapel so she reads it by looking down (canon) | Crystal scratched; the original pin broke and it hangs from a steel safety pin | **[öneri]** On the back of the case, small scratched tally marks in fives — one for each patient she was with when they died. Shown once, in F, when she unpins the watch and lays it face down on the clock-room bench before winding. (Alternative if the writers find this too dark: the back is engraved with her nursing-school year, scratched out.) To anyone else the dial reads the wrong hour: time worn so only she can read it. |
| 2.9 | **Braid tie** | — | — | **The braid is tied with lamp wick.** Her hair elastic snaps on the first night; she ties the braid with a length of flat cotton wick from his drawer — the same wick that is in the pole (§7). The pinned coil of the morning is held by four black hospital hair grips. |
| 2.10 | **Shoulder bag** (hers) | Brown canvas messenger bag, leather flap edges and tabs, worn cross-body from the right shoulder, sitting on the **left hip, a little behind** | Strap knotted where it broke (canon); canvas darkened where her hip rubs it; the flap curled | **The steel loops of bandage scissors** stick out of the front pocket (every ward nurse carries them); the phone inside is switched off (canon). |
| 2.11 | **Holdall** (hers, stays in the house) | The worn canvas holdall of Tripo set 3 (`chr_lale_bag`) — her bus luggage | — | It is never unpacked; in F it is still by the bedroom door. |
| 2.12 | **Astrolabe** (his) | Brass, ≈ 0.15 m, on 0.12 m of his old steel watch chain, the T-bar buttoned through the coat's right pocket flap; hangs at the **right hip**, face toward her thigh | Rim polished by his thumb (canon) | It knocks against her thigh as she walks (a soft brass tick on every right step — a sound only when the music is quiet). |
| 2.13 | **Book of Hours** (his) | Inside the coat, left inner pocket; the return ticket in its back pocket (canon) | — | The coat's left breast hangs a little lower from its weight. |
| 2.14 | **Matchbox** (his) | Right coat pocket (canon) | — | The pocket's flap is always half tucked in: she reaches for it more than she thinks. |
| 2.15 | **The pole** (his) | §7 | | |
| 2.16 | **His glove** (his) **[öneri]** | One brown leather lamplighter's glove, unlined, **right hand only**, too big: her fingertips stop 1 cm short and the empty ends bend | Thumb and forefinger scorched dark and stiff from fifty years of pinching wicks | **The leather still holds the shape of his hand** — a crease across the palm where his palm folded, not hers. |
| 2.17 | **His sleeve-covers** (*kolluk*) (his) | Black cotton tubes, elastic at both ends, from the nail by the workshop door (canon) | Oil-spotted, the left one patched | Worn **once**: in F, to wind the tower clock (§2.18). |

### 2.18 How his things come onto her (her look changes with the story)
The clock was his morning; the lantern was his evening (`PREMISE_V3.md` §6). She takes on **his evening
first** and **his morning last**:

1. **P, arrival (05:17, night):** only her own things. Off a night shift and a night bus: hair **coiled and
   pinned**, coat buttoned to the collar, scarf tucked in, hands in pockets, the bag on her hip. She is a
   visitor.
2. **P, later:** his **astrolabe** at her right hip, his **matchbox** in her pocket, his **book** inside her
   coat. Still her clothes; his instruments.
3. **The first dusk in Saatli (the evening layer begins):** her head aches; she pulls out the four grips and
   **the braid comes down** for the first time — she ties it with a length of his wick. She takes **his pole**
   from under the eaves and **his glove** from the nail. From now on, every dusk is this ritual (§4), the
   mirror of his lighting the lantern.
4. **Through the game:** wear accumulates on her as three texture-mask stages (P / middle / F), so the
   player sees time pass on her body: soot on the right cuff and on the glove; wax drips down the coat front;
   the hip shine from the astrolabe; mud to the calf on the boots; the ballpoint on her hand fading. (Canon,
   unchanged: in the cold chapters the scarf goes round Lokum's forelegs — her one colour moves to him.)
5. **F, the last morning:** after she puts his lantern out she **takes the glove off and lays it on the step
   beside the second tea glass**; she takes **his sleeve-covers** from the nail, pulls them on over her pushed-up
   sleeves, climbs the tower — **pinning her hair up as she climbs** (canon) — unpins the watch and lays it face
   down, and winds the clock. She ends the game in his morning: *"Bu sabah ben kurdum."*

---

## 3. Silhouette

### 3.1 At thumbnail size (≈ 195 px tall at 1080 p, and at 40 px on a map)
The three shapes a stranger would draw from memory:
1. **A long dark column that splits at the bottom** — the overcoat, narrow at the shoulders, falling
   straight to mid-calf, the back vent opening into two tails when she moves. Her value block: L 0.34
   against mid-to-light walls by day; rimmed by night.
2. **One rope from the back of the head** — the braid, 0.48 m, swinging. (In the morning: a small knot
   instead, and the head reads compact.)
3. **A long line with a light at the end** — the pole, 1.95 m, longer than she is, carried vertical beside
   her as she walks, trailed low behind her when she runs, raised over her when she strikes. The flame point at
   its head is the brightest pixel near her by night.

Plus **one point of red at the throat** (morning) that becomes **a red line off the shoulder** (evening).

### 3.2 How she differs from everyone else
- **Everyone else in Saatli is old, covered and slow.** Women wear *yazma*, men flat caps; she is the only
  bare-headed woman, and the only person with a long braid. Their stoop is in the spine; hers is only in the
  shoulders. They stand; she stops abruptly.
- **She is the only vertical line taller than a person** in the play layer that moves (the pole). Townsfolk
  carry baskets, glasses, cans: things held close.
- **She is the only one in a dark long coat with light at the collar and the wrists** — the turned-back cuffs
  and the linen collar put three light points (neck, two wrists) on the dark column, so the hands read at
  18 %.
- **She must never read as a karaltı.** A karaltı is a dark figure; so is a woman in a charcoal coat at night.
  The separation is built in, not lit in: her face and hands are lit by her own flame (warm, from above and
  in front) and by Lokum's (from below); the linen points; the red; and she moves with mass (contact,
  breath, lag in cloth), where karaltılar should be designed to move without weight. The karaltı designers
  must be told: **no karaltı has a long trailing line from the head, a red accent, or a light at the end of a
  line.** (A proposal for her own karaltı, the last one: the eighteen-year-old, her hair **unbraided and
  loose**, no coat — the only loose hair in the game.)

### 3.3 The one saturated colour, and where it sits
The scarf, `#922B2F`. **Morning:** wound once, both ends tucked inside the buttoned coat; only a 6–8 cm band
shows between the collar and the jaw — a red at the throat, under the face, which pulls the eye to the face
at game distance. **Evening:** the long end pulled out and thrown back over the right shoulder, 0.45 m
hanging down the shoulder blade — red moves, flies behind her in a run, snaps on a turn. Never a big loop,
never covering the jaw, never in front of the chest (it would compete with the hands and the watch).

### 3.4 The side-view test (each key pose)
Each of the ten poses (§9) must pass as a filled black silhouette at 160 px tall: the pole separated from the
body by a gap, at least one hand clear of the coat, the head's direction readable from the braid and the
nose, the coat's vent or tails showing the direction of motion.

---

## 4. Morning and evening — one woman, two halves, no costume swap

The premise splits everyone; Lale is split upside down: a night nurse whose working self wakes at dusk and
whose tired self walks in the morning. **The same garments, worn closed by morning and open by evening.**

| | **Sabah — morning (thinking)** | **Akşam — evening (moving)** |
|---|---|---|
| Hair | braid coiled flat at the nape, four black grips — the end of a shift, the hand-over | grips out at dusk, braid down and swinging, wick-tied |
| Coat | buttoned to the collar, **collar turned up** (two collar bones raised, §5) | top two buttons open, collar down, lapels lying back; the front skirt opens further in motion |
| Scarf | wound close, ends tucked inside | long end out and over the right shoulder |
| Sleeves | down, cuffs turned back once | pushed to mid-forearm on the right (the glove's cuff over it) |
| Hands | bare, in pockets, or busy with small things | right hand gloved, left bare; one on the pole |
| Pole | **unlit, hood closed**, carried like a workman's tool — horizontal on the right shoulder, hand at the balance point (or left on its hook under the eaves when a morning needs both hands) | **lit**, carried upright as a staff beside her as she walks; the iron ferrule taps the cobbles every second step |
| Gait | heel first, quick, then stopping short; hands in pockets; looks at things a beat long | longer, lower, more forward; the weight is in front; turns plant one foot |
| Light on her | flat cool sky key; she is a **dark vertical with a light collar**; the face in soft, shadowless light; nothing on her glows | **between two flames**: the pole's wick above and in front lights her brow, cheekbone and hands warm from above; Lokum's lantern from below at 0.5 m lights the coat hem and her chin warm; a cool moon or sky rim on the back edge, the braid and the coat tails. Her face sits on the seam between the two warm lights |
| Silhouette | compact: column + small knot + horizontal line on the shoulder | open: column splitting into tails + rope from the head + vertical line with a flame + red line |

The changes happen **on screen**, as clips, never by a cut: at the first light of a morning she twists the
braid up and pins it (3 s, hands behind her head; the braid mesh is hidden on the frame where the hands
cover the nape, the coil shown); at dusk she pulls the grips, drops them into her pocket and shakes the braid
out (2 s). The spring chains blend in and out over 0.5 s during those clips (§5.7). Collar and buttons are
done by hand in a 1.5 s clip that can play while walking. **Noon** (the mixed pole): morning dress, but the
coat open — the heat; **midnight**: evening dress with the scarf wound up again round the face to the nose
— the cold; sleepwalkers are about and she moves quietly.

---

## 5. What moves — bones, behaviour, and what must never happen

All secondary motion is the core's spring chains on real bones (`DIRECTION_V2.md` §4.6c), identical in the
previz and the engine, stable at any frame rate. The generated base gives 80 joints (UE5 mannequin names);
we add the joints below by hand in Blender, skin our separate meshes to them, and export through the
`character` profile. Spring settings are starting points for the feel lab (natural frequency f, damping
ratio ζ, mass m relative to a 1.0 chain).

### 5.1 Hair
- **Form:** a close shell of hair over the skull (from the generator, cleaned), parted a little left of
  centre, smoothed back; **one three-strand braid from the nape, 0.48 m hanging, 45 mm thick at the root
  tapering to 22 mm**, the last 6 cm a loose brush below the wick tie; **two loose strands** at the temples
  (0.12 m), which the wind takes. The braid is our mesh (geometry braid, 2–3k triangles, hair cards for the
  stray hairs along it), skinned to its chain; the generator never makes it (it would fuse it to the coat).
- **Bones:** `braid_01…braid_07` from `head` (root at the occiput, low), 7 bones ≈ 7 cm each; `strand_l_01–02`,
  `strand_r_01–02` from `head`. Morning: the **coil** (a separate 1.5k-tri mesh at the nape, skinned rigidly to
  `head`) replaces the braid; the braid chain is hidden and parked.
- **Springs:** braid f 1.1 Hz, ζ 0.35, m 1.0, the tip lighter (0.6); swing limit 75° from the rest line
  at the root, 40° per joint; strands f 2.2 Hz, ζ 0.2.
- **Behaviour:** *run* — trails back and up 20–35° from vertical, a slow double sway with the stride (one
  sway every two steps, not every step); *jump* — at take-off it stays low (lag), at the apex it floats up
  level with the shoulders, on the way down it lifts above the head for 2–3 frames; *landing* — slaps down
  onto the back after the body has stopped, one rebound; *turn* — swings round the far side of the neck and
  comes over the shoulder to the front for a beat, then falls back; *strike* — whips opposite the pole's arc
  (the counter-line that makes the strike read); *wind* — the strands first, then the braid's tip, the root
  never.
- **Collisions:** capsules on `neck_01`, both `clavicle`, `spine_04–05` (upper back), the scarf's back end
  (as a soft plane). The braid may lie over the scarf; it may never pass through the shoulders, the neck or
  the coat collar.

### 5.2 Scarf
- **Wound part:** skinned to `neck_01`, `neck_02`, `spine_05`; no chain.
- **Long end (evening):** `scarf_01…scarf_05` from `spine_05` at the right shoulder, 0.45 m, 5 bones. Morning:
  tucked (hidden, parked).
- **Springs:** f 1.8 Hz, ζ 0.25, m 0.4 (light wool, it flutters where the braid swings).
- **Behaviour:** *run* — flies back nearly horizontal at full run, its last bone fluttering (a small
  procedural noise in the wind field only, 3–5 Hz, ±8°); *jump* — lifts; *landing* — falls onto the
  shoulder blade and stops quickly; *turn* — snaps across the back (the most visible red of the game, by
  design); *strike* — flicks; *wind* — streams with the chapter's one wind field.
- **Collision:** `spine_03–05`, `clavicle_r`, `upperarm_r`.

### 5.3 Coat
- **Skirt below the waist: six panels, four bones each** — `coat_fl` (front left), `coat_fr`, `coat_sl` (side
  left), `coat_sr`, `coat_bl` (back left of the vent), `coat_br` — each `_01…_04` from `pelvis`, 0.12 m apart down to
  the hem. The vent lets the two back panels part. **`coat_fl` carries the hem weight (m 1.3)**: it swings a
  little later and settles a little lower (§2.1).
- **Collar:** `collar_l`, `collar_r` from `spine_05` — rotated up for the morning collar (§4).
- **Springs:** wool is heavy: f 1.4 Hz, ζ 0.5 (front panels 1.2 Hz with the hem weight on the left); limit 60°
  outward, 15° inward (the leg capsules stop it).
- **Behaviour:** *walk* — the front panels part a little at each stride, the back panels sway; *run* — the
  back tails lift and stream (up to 45°), the front opens around the leading thigh; *jump* (the research's rule:
  "the coat is the squash and stretch") — on take-off the hem flares outward like a bell, at the apex it
  floats, falling it rises around her knees; *landing* — the hem slaps down 2–4 frames after the feet, overshoots,
  touches the ground in a deep landing, settles in one swing (never a wobble); *turn* — the skirt swirls
  round in the old direction for a beat (one swing), then follows; *strike* — the back tails flare on the
  side of the swing; *kneel* — the back panels pool on the ground (ground plane collision), the front panel
  drapes over the planted thigh; *wind* — the far tail first.
- **Collisions:** capsules on both `thigh`, `calf`, the `pelvis`, the bag (a box), the astrolabe (a sphere), the
  ground plane.

### 5.4 Bag
- `bag_strap` (a bone at the lower strap tab on the left hip, from `spine_02`), `bag_01`, `bag_02` (the body of
  the bag), `bag_flap`.
- **Springs:** f 1.0 Hz, ζ 0.6, m 2.0: heavy, it thuds, it does not bounce.
- **Behaviour:** *walk* — a small bump on each left step; *run* — swings back and out, the flap opening a
  finger's width; *jump* — lifts late, a beat after her; *landing* — thuds against her hip (sound, and a
  little camera-free weight in the pelvis); *turn* — swings round to the front for a beat; *strike* — she
  pins it with her left elbow in the two-handed strikes (an authored contact, not physics: real people do).

### 5.5 Astrolabe and watch
- `astro_chain` (from `pelvis` at the right pocket flap) + `astro_disc`: f 1.6 Hz, ζ 0.3, hard limit 50°; it
  knocks her thigh (a contact sound), swings out on turns and strikes. **It must never spin on its chain** (a
  twist limit of ±20°).
- `watch` (from `spine_05` at the left lapel): 1 bone, f 3 Hz, ζ 0.5, limit 25°: a tiny swing that sells the
  run at close range.

### 5.6 The pole, its wick and its flame
- The pole is a **rigid prop** on the `hand_r` socket with a `hand_l` IK target on the shaft (two-handed
  clips) — not a chain. Its **hood** is one hinge joint (open / half / closed by state). Its **flame** is a
  shader-and-card flame driven by the core: it **leans against the velocity of the pole's head** (up to 60°),
  stretches 1.0–1.6× with speed, gutters to a bead on a fast strike and recovers in 0.3 s. It never goes out
  from motion (putting it out is always a deliberate act: the pinch, §9.8).
- The wick's light: by gameplay rule the carried pole has no reach (`MECHANIC.md` §3.1); its warm light on her
  is a **drawing** light only, small (≈ 1 m), so that she is lit, not the world.

### 5.7 Totals and the rules that hold it together
- Added joints: braid 7 + strands 4 + scarf 5 + coat 24 + collar 2 + bag 4 + astrolabe 2 + watch 1 + hood 1
  (on the prop) = **49**, for 129 on her skeleton. Triangles: base ≤ 54k (generated) + braid 3k + coil 1.5k +
  scarf end 1k + bag 4k (separate prop on her skeleton) = **≈ 63.5k**; the `character` profile's 60k budget
  needs a 10 % allowance for her or a base generated at 50k (the round-1 JSON uses 50k for this reason).
- **Every chain has its own frequency** (nothing swings in step with anything else); **every chain settles
  in at most one and a half swings**; **all chains share one wind field per chapter**; no chain is ever
  switched on or off in a frame — it blends over 0.5 s, during a clip that covers it.
- **What must never happen:**
  - a statue with sliding feet (feet are planted by the core at every game speed; walk and run strides are
    authored for the speeds `ACTION.md` will set, never stretched);
  - cloth through the body: a coat tail inside a thigh, the braid through a shoulder, the scarf through the
    collar, the bag through the hip, the pole through her head or her coat — every clip is checked frame by
    frame in the previz at the game camera and at close range;
  - jelly: wobbling after stopping, bouncing on idle, a braid that springs back up like rubber;
  - the coat as a skirt of rigid boards (a "bell" that rotates as one piece): the panels must separate;
  - pops at the morning / evening switch, or when a clip starts;
  - motion with no cause: wind indoors, or one chain blowing against the chapter's single wind field.

---

## 6. How she is lit (two rules beyond the table in §4)

 **by night, the brightest thing on her is her right hand** (it holds the
pole near the flame), which makes the hands — the face of a person at 18 % — the first thing read; and **by
day, her face is the lightest thing on her** above the linen collar, never the scarf.

---

## 7. The pole — *fenerci sırığı*, his

Made by him in 1972, with the five wedding lamps, to hang them at Feride's wedding; used for thirty-two years
to light his own lantern and to trim it at dawn; hung under the eaves the day he died (`GAME_BIBLE.md` F).

| Part | Design |
|---|---|
| **Length** | **1.95 m** overall (1.17 × her height): tall enough to reach a lamp at 3.0 m from the ground standing (her reach with arms raised ≈ 2.05 m + 0.95 m of pole above the hand), long enough to vault a garden wall, short enough to carry through a door upright at an angle |
| **Shaft** | **ash** (straight grain, springy: real tool handles), 30 mm at the butt to 26 mm at the head, linseed-oiled to a dark honey-brown (`#6B5646`), with **two polished, paler and smoother zones where his hands held it**: at 0.55–0.75 m from the butt and at 1.25–1.40 m. Her hands land on the same two places. |
| **Weight** | 1.4 kg, the balance point 0.80 m from the head (the brass head is heavy): it wants to tip forward — she carries it head-up |
| **Head** (brass, 0.22 m) | a **wick tube** (8 mm bore) holding a flat cotton wick with a **hinged hood** over it — the hood has a narrow slot so that, closed, the flame still shows as a line of light in its hour's band colour (MECHANIC: "the pole's hood" shows the band); on one side a **small bell snuffer** (40 mm) on a short arm, for putting out other people's lamps; on the other a **forged iron hook**, 60 mm opening, curving back, for opening lantern doors, pulling valve chains and hanging lamps |
| **Collar** | where the head meets the shaft: brass, with **his mark — a small sun over a key** — and under it, engraved small, the letter **F** (for Feride; the player who looks finds out in F what it means, when the crate's label says *Feride — düğün — 5 fener*; no year is ever shown) |
| **Butt** | a **forged iron ferrule** with a blunt point, worn flat on one side from being stood on stone — the end that is planted in a vault and that strikes in the straight-down strike (iron on a brass lamp cap rings) |
| **Wear of his hands** | the hood's hinge mended with **brass wire, the same mend as on his reading glasses**; soot in the hood; a crust of old wick ash in the tube; the shaft's lower half dented by fifty years of cobbles |
| **Colour** | the only bright thing on it is where hands touch and the hood's slot; the rest is low (brass ≤ C 0.10, polished zones small) |
| **Built how** | the shaft in code (a cylinder with a wear map — Tripo cannot make a 2 m thin object cleanly); the head and the ferrule from Tripo (`lale_round1.json` pole prompts) or code, with the hood as a separate part for its hinge and the slot as a `glass` slot |

**How it rides.**
- **Morning, unlit:** horizontal on the right shoulder, right hand on it at the balance point, head forward.
  Every few seconds she shifts it on the shoulder.
- **Evening, walking:** upright in the hand away from the camera (mirrored with her facing), held at the upper
  polished zone, the head 0.3 m above her head, flame point ≈ 2.25 m; the ferrule taps the cobbles every
  second step — *tak* — and Lokum's pea-sized bell answers when he walks: the pair's walking rhythm.
- **Running:** the **trail carry** — right hand at the balance point at hip height, the pole near horizontal
  and tilted 15° up behind, the ferrule 0.35 m ahead of her pelvis, the head and its flame 1.1 m behind her at
  shoulder height, the flame streaming back: in a run she draws a line of light behind her. The left arm
  pumps free.
- **Striking:** the flame end strikes (lamps are lit by it, the night is beaten off a karaltı by it): from
  the trail carry the natural strike is a **big overhead arc from behind to in front** (a carpet-beater's
  swing — the image the premise uses), then back. The straight-down strike (pogo on lamp caps, bell crowns)
  uses the **iron ferrule**, the pole vertical under her, the flame end up.
- **Standing and waiting:** planted upright beside her, both hands on it at the upper zone — the pole as the
  tallest vertical in the frame, Lokum arriving at her feet.

---

## 8. Lokum beside her — the pair as one composition

- **Scale:** Lokum 0.38 m long, the lantern ring at ≈ 0.33 m: **one fifth of her height**. Beside her he
  is level with her boot tops; his flame point (0.45–0.55 m) is at her knee.
- **Two shapes:** she is the vertical (and with the pole planted, the tallest one); he is the horizontal. In
  every resting composition the pair is **an L or a T**: her line down to the ground, his line along it.
- **Two lights:** by evening the **high light** (the pole's head, ≈ 2.25 m) and the **low light** (his
  lantern, ≈ 0.5 m) are the two warm points of the frame, one above and one below her: a diagonal or a
  vertical between them always passes through her hands and face. They are a morning-and-evening pair in
  miniature — two flames that may carry two hours — and the seam of a reunion can be made of exactly these two
  (`PREMISE_V3.md` §4: "a lamp and the pole"). By morning there is one flame, his.
- **Rhythm:** she moves in bursts and stops; he never changes pace. She leads 1.5–3 m ahead, stops abruptly,
  plants the pole, folds her arms (canon) and waits; he plods into the space at her feet and the composition
  closes. The sound of the pair: the ferrule's *tak* every second step, his bell, his shell scraping.
- **Never:** side by side in step; her looking down at him tenderly in a held shot; him on her shoulder or in
  her bag. In F she looks back at him for the first time (canon) — the pair's one gesture.

---

## 9. Ten poses that define her

Rig convention: UE5 mannequin joints; angles are relative to the A-pose rest; "forward" is the direction she
faces. Every pose is mirrored for the other facing, with the pole in the hand away from the camera.

1. **At his door (P, 05:17).** Standing 0.45 m from the door, facing it, three-quarter away from the camera
   (lost profile). Weight on the left leg (pelvis tilted, left hip up 4°), right knee bent 8°, right foot
   turned out 15°. Spine_01–03 straight, spine_04–05 flexed 6°, clavicles protracted 8° (the night stoop).
   Both hands deep in the coat pockets (upperarms 12° from the body, elbows 70°). Head tilted up 14° toward the
   lit window above the lantern, neck extended. Coat buttoned, collar up, the bag on the left hip. *Variant
   (the gesture to remember):* the right hand out of the pocket, upperarm flexed 65°, elbow 25°, palm flat on the
   door at 1.35 m, fingers spread, head dropped 18°; then the hand is taken away without pushing.
2. **Kneeling to light the tortoise's lantern.** Right knee on the ground, left foot planted forward, left
   thigh horizontal, pelvis 0.52 m high; **back straight and vertical** (the nurse's kneel; no hunch); head
   flexed 35° to the lantern. Left hand cupped round the flame side as a wind shield, 0.08 m from the lantern
   glass; right hand holding a match or the taper upright, fingers pinched, forearm resting on the left knee
   for steadiness. The coat's back panels pool on the ground behind the right knee; by evening the braid has
   fallen forward over the right shoulder. The pole (evening) lies on the ground beside her, along her line.
3. **The first step of a run.** Zero anticipation: the frame after the press. Pelvis lowered 4 cm, body
   leaning forward 12° from the ankle; the rear (right) leg extended pushing (thigh −15°, knee 10°, ankle
   plantar 25°), the front (left) thigh flexed 55°, knee 85°; the pole in the trail carry (§7) in the right
   hand at hip height, the left arm swung forward (shoulder 40°, elbow 80°); head level, eyes ahead. The coat's
   front panels opening around the left thigh; the back tails and the braid still hanging (they have not yet
   caught up — the lag is the read).
4. **The vault.** Apex frame: the ferrule planted 1.2 m ahead of the take-off; the pole at 70° from the
   ground; both hands high on it at the two polished zones (right above left), arms nearly straight; her pelvis
   1.35 m from the ground beside the pole, both legs swung forward and together, knees bent 30°, the torso
   leaning back 25°, head turned to look at the landing beyond the wall. The coat fans open below her like a
   bell turned sideways; the braid streams horizontal behind; the scarf end flies up off the shoulder.
5. **The strike at a lamp in the air.** At the apex of a jump (feet 0.85 m off the ground): the contact
   frame of the overhead strike — both arms extended up and forward (shoulders flexed 150°), the pole an
   extension of the arms at 55° above horizontal, the flame head at the lamp, ≈ 3.2 m high; the body in one
   long line from the rear toe to the pole's head (the research's "stretch as a pose, never as scale"): rear leg
   extended back, front knee tucked to 90°, spine extended 10°, chin up. The braid whipped down and back,
   opposite the pole's arc; the coat tails lifted.
6. **The landing.** The frame of greatest compression after a fall of ≈ 1.5 m: feet apart 0.4 m, knees bent
   to a pelvis drop of 0.22 m, spine flexed 20°, **head 2 frames late** (still dipping); the ferrule planted
   beside the right foot as a third leg, right hand on the pole at the lower polished zone; the left arm out
   for balance at shoulder height. The coat's hem overshooting down to touch the ground; the braid falling over
   the shoulder to the front; the bag thudding against the hip.
7. **Turning the astrolabe.** Standing square, weight even, feet 0.25 m apart. The astrolabe raised on its
   taut chain to sternum height, 0.25 m in front of her, in both hands; elbows in against the body, wrists
   flexed; the right thumb pushing the rim; head flexed 25°, the eyes on the instrument. Evening: the pole held
   vertical in the crook of the left elbow, leaning on the left shoulder. Morning: no pole; the collar up. The
   one pose in which she looks like him (the bench posture).
8. **Putting a flame out.** The pole's own wick: the pole lowered through the left hand until its head is at
   her face height (left hand at shoulder height on the shaft, the shaft vertical in front of her left
   shoulder); the **gloved right hand** reaching across, thumb and forefinger pinching the wick; head turned
   15° away from the smoke, eyes half closed; the hood hinged open. *Variant (F, the climax, canon):* at his
   lantern on the wall, both hands cupped around the glass at 1.7 m, elbows raised to shoulder height, the face
   0.15 m from the glass, lips pursed, the shoulders up — then the breath.
9. **Sitting on his step at dawn.** On the workshop step (0.20 m), knees high, feet flat and apart, forearms
   resting on the knees, hands hanging between them, fingers loosely laced; **the back rounded for the only time
   in the game**; head turned toward the hills (east, screen right), chin a little up, eyes on the sky's seam.
   The braid pulled forward over the left shoulder, its end in her left hand. The pole leaning on the door frame
   beside her; Lokum on the left of the step, on his disc, where his saucer always was. The coat spread on the
   step around her.
10. **Winding the clock (F).** In the clock room, both hands on the crank at chest height, feet 0.6 m apart,
    left foot forward, knees bent, hips dropped; the pull-down phase of the stroke: elbows bent 90° and
    driving down, the whole body weight behind it, back straight, head down. His black sleeve-covers on her
    forearms over the pushed-up sleeves; no glove; the hair **pinned up** (she pinned it on the stairs); the watch
    lying face down on the bench beside her; the coat's skirt swinging with each turn.

---

## 10. From this design to her model (the pipeline)

1. **Round 1** (`lale_round1.json`): eight text-to-model variants, each a different answer to "who is she at
   first glance", with the generator asked for only what it can do well — an adult body, a face, a coat,
   trousers, boots, a close skull of hair with a small knot, a scarf wound close with the ends tucked in —
   and nothing it does badly (no braid, no loose scarf end, no bag, no props, no pole).
2. **Look at every result in our light**, exactly as `lale_taslak_0.jpg` was made: the neutral stage, front /
   three-quarter / side / back / face, **plus** a game-camera frame at 05:17 by the lantern and a morning frame,
   and a filled side silhouette at 160 px. One sheet for all eight, shown to the owner (`LALE_TR.md`).
3. **Round 2** on the one or two the owner chooses: fix in Blender what text could not (arm angle, colour
   grade into the palette, the head's hair cleaned to a shell), render clean neutral-grey **front, side and
   back** views in A-pose at 1024 px or more, and feed them to **multi-view-to-3D** (`tripo_multiview_to_model`)
   for a coherent body; `tripo_texture_model` to retexture if only the colours fail. Image-to-3D from a single
   render only as a fallback (it copies the render's light and blur).
4. **Rig** the chosen base (`tripo_rig_model`, biped, spec `unreal`, 80 joints), then **our** joints (§5),
   our meshes (braid, coil, scarf end, glove, sleeve-covers, bag, astrolabe, watch, pole), skinned in Blender
   by code, and the wear stages as masks. The face gets a hand pass for close shots (the scar, the nose, the
   brows) whatever the generator gives.
5. Then the walk, the run, the jump and the ten poses in the previz at the game camera, with the chains on —
   the test that decides: a stranger watching for ten seconds can draw her from memory.

## 11. Open, for the director
- The hair ritual (coiled by morning, braid by evening) changes `CHARACTERS.md`, which wears the braid at the
  nape at all times. Proposed because it makes the hour readable on her body and gives the evening its motion.
- Her mother's scarf, the tally marks on the watch, the single glove, the F on the pole's collar, the coins in
  the hem: proposals; each is cheap and each is a secret, not a plot point.
- The pole is designed for `PREMISE_V3.md` (one town: his pole, hers from the first dusk). If `ACTION.md`
  chooses a different tool (`entry_A-tool.md` proposed one), §7 is redone, the rest stands.
- The task brief calls him "Sabri Usta"; `GAME_BIBLE.md` insists on **Sabri Efendi**, never Usta. This
  document follows the bible.
