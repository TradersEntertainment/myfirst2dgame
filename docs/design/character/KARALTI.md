# KARALTI — the evening half of a living person (design, phase 1)

Owner of this file: the karaltı team (GAP_PLAN Q06). Status: **phase 1 draft for the director's signature**
(2026-11-27, night; revision 2 after the adversarial review, 2026-11-28). Turkish half page for the owner: `KARALTI_TR.md`. Binding sources it answers to, in order:
`SAATLI.md` (R16, R18), `saatli/HOUSEHOLDS.md` (4 Rahmi, 8 Cevdet), `ACTION.md` A11 and §9.4, `PREMISE_V3.md` §5,
`saatli/research_self-and-shadow.md` rules 1–18, `QUALITY_BAR.md` CH-3 / M-8 / S-1 / FX-6 / §0b,
`quality/characters-creatures.md` B15–B20, `character/LALE.md` §3 ("she must never read as a karaltı").

Phase 1 covers the look (body, pull, cloth, material) and the sound concept. Motion (phase 2) and the engine
(phase 3) are written here only as the numbers the look already fixes; they are proposals, not signed.

---

## 0. The one sentence

**A karaltı is the person themselves, held in the gesture they will not stop making, under a dark cloth that
clings to the body and, from where the legs meet (mid-shin on a tall person), flares and pools on the ground. Evening fire does not land on it: no lamp warms its body
and it throws no shadow. It is lit only by the sky, cool and even. It has no feet. Its edge takes colour only from
someone else's flame.**

*(Revised after the look-dev, §8. The first version said "a little lighter than a living silhouette". The pictures
showed that an opaque dark cannot be lighter than a lamp-lit person, so the separation now comes from fire landing
on the living and not on the karaltı.)*

Everything below is the numbers for that sentence.

## 1. What it must never be (checked on every picture)

Refused (QUALITY_BAR §0b, characters §4, research rules 5, 10, 11, 13): eyes, a mouth, any self-light or emission,
claws or spread fingers, new anatomy, a change of body size, ink / tar / goo / tendrils, particles rising into the
sky, a bestiary or named types, a boss form, death or despawn, a growl or scream or stinger or braam.

Three **readings this shape invites if it is done carelessly**. Each has its own counter-rule:

| Risk reading | Why the shape invites it | Counter-rule (binding) |
|---|---|---|
| **The sheet ghost** (*hayalet*) | a cloth longer than the body, the head covered | the cloth **clings** to the body (offset 1.2–4 cm, §3); the head keeps its skull, ears, cap and neck. The cloth only loosens at the bell (§3). The arms and hands read as arms and hands. |
| **A woman in a çarşaf** (cultural falseness, and an insult in a Turkish town) | a full-length dark garment with the head covered | the cloth **never falls from the crown**: it follows the skull and lets go at the shoulders. No hood peak, no face opening, no fold across the face, no gathered fabric under the chin. A man's karaltı keeps a man's head and neck; a woman's keeps her own headscarf shape only if she wears one by day. |
| **A dementor / reaper / ringwraith** (the hooded film wraiths) | a tall uniform tube of dark robe, a covered head, a hand raised to the face | no point at the head, no sleeves wider than the arm, no reaching above shoulder height except Cevdet's knock (§6.2), fingers closed. Hands always soft, palms down or in. **The head is a head on a neck** (neck offset 1.2 cm, §3), with the person's own head-mass (cap and brim, ears, the glasses' ridge, a hair knot). **No full-length tube on a tall figure**: the bell starts at mid-shin on tall people, and a coat's hem shows as a step at the knee. A raised hand stays a forearm's length away from the face and is staged at a door (§6.2). |
| **The generic shadow-creature of older games** (a featureless soft dark humanoid that rises from the floor) | featureless, dark, soft | the karaltı is always **one particular person**, recognisable by its mass and its gesture (cap, coat, bundle), never a type. It never rises from or sinks into the floor (the reunion lies down *as a shadow cast by a flame*, §5), has no eyes of any kind and no smoke. We take the principle (darkness as absence, not threat) and nothing of the form. |
| **An ape / golem** (look-dev t4, review rev 2) | a long arm hanging forward to the knee from a hunched swollen torso | hands **together and close to the belly**; the forearms in against the body; waist bend ≤ 18° (§6.1); width above the knee ≤ 1.2 × the living person's at the same yaw (measured; §8). |
| **A statue on a pedestal / legs in a vase** (review rev 2 frames) | a straight-sided bell, or a bell whose top is a collar wider than the legs | the bell **flares** (≥ 1.4 × its top at the ground) and starts where the legs already meet (mid-thigh) or at mid-shin, sized from the shell there, never wider. |

Separation from **Lale** (LALE.md §3): no karaltı has a loop of hair at the nape, a red accent, or a light at the
end of a line; no karaltı holds a long vertical.

Separation from **the living** at night (QUALITY_BAR CH-1: "nobody living reads as a karaltı"). Measured on KF1_A:
the heroine's body sits at OKLab L **0.106** against the lime wall at **0.267**, a gap of **0.16**. A living person
at night is already a hard, near-black silhouette, so **value alone cannot separate them**.

The first hypothesis was "the karaltı is lighter and softer than the living". It **failed** in the look-dev (§8):
the opaque candidates measured ΔL 0.25–0.26 against the living man's 0.15 (revision 2, wall ring: kadife 0.17–0.20 against the living man's 0.14–0.15). The separation is therefore built from
**what fire does**:

| | living person at night | karaltı |
|---|---|---|
| evening fire on the body | lands: warm key on face, hands, clothes (LALE §3) | **never lands** (light channel, §4): the body is lit by sky and moon only, cool and even |
| value under its local background (ΔL) | measured 0.15 (look-dev) / 0.16 (KF1) | measured 0.17–0.20 (kadife, wall ring, rev 2); contract ≥ 0.04, upper bound set by the blind hole ladder (§4) |
| edge | hard | soft: velvet sheen at grazing angles + a 2–6 cm fibre fringe at the hem; band colour when a band flame is near |
| feet | contact, shadow | none: the hem pools 10–15 cm on the ground |
| shadow from evening fire | yes (visible on the wall in every look-dev frame) | **none** (FX-6) |
| weight | heel strike, bob | none (phase 2) |

The word we want from viewers is still *gölge*: a shadow standing up. Our blind lists count it as a person word.

## 2. Built from the person

- **Same mesh, same skeleton, same proportions** as the person's own character model. Scale is locked at 1.0
  (a rig-level assert, phase 3). No joints are added or removed. The cloth is a second mesh skinned to the same
  skeleton (§3).
- **The pull** is the person's posture of what they suppress. It is an **additive pose layer** on top of the base
  pose, with a weight `pull` 0..1. It is authored in three parts and nothing else:
  1. **the held gesture**: an ordinary act from the person's own day, held too long (rule 15: ordinary life acted
     out, never a disorder). Rahmi kneads; Cevdet knocks. It is never a gesture of attack.
  2. **the line of the spine**: one curve, chosen from the person's age and trade (the baker bent at the waist,
     the grocer stooped at the upper back).
  3. **the head's direction: toward what the person will not look at.** The morning person keeps their eyes off
     one thing (HOUSEHOLDS, "what he will not look at"). The karaltı's head is turned to exactly that. This is the
     whole design in one rule. It is why the karaltı looks in at its own window (A11.9): what they will not look at
     is in the house.
- **Limits** (so the pull never becomes a creature): every joint stays inside its ordinary human range at
  `pull = 1`; the hands stay at or below shoulder height except an authored gesture that is itself a daily act
  (Cevdet's knock); fingers together and softly curled, never spread; the head never thrusts ahead of the hands; the
  shoulders never rise above their rest height (a shrug reads as menace at 20 px).
- **Weightless counterweight.** A living person bending 28° at the waist pushes the hips back to keep their balance.
  The karaltı moves its hips back **half** as far. It leans slightly past its balance without falling. This is a
  quiet tell that no weight is there, visible in a still. It feeds M-8.
- **Weights by state** (phase 2 tunes): walking 0.6, at its station 1.0, telegraph 1.0 + lean, unveiled 0.3 (the
  person's own stance shows through), calmed 0.5, following 0.4, on a seam 0.2, reunited 0.

## 3. The night cloth

A second skinned shell over the whole body.

| Zone | Offset from the skin | Behaviour |
|---|---|---|
| skull, face | **3 cm** | follows the head's shape. A cap (with its **2 cm brim step**), the ears, glasses pushed up, a hair knot or a headscarf keep their shape under it. No opening, no features. |
| neck | **1.2 cm** | tight, so the head reads as a head on a neck and never as a cowl that runs into the shoulders (review rev 2: Rahmi's head read as a hood at 3 cm). |
| shoulders, arms, hands | **3 cm** | follows the anatomy. Hands are soft mittens that keep the thumb. *(Was 4–5 cm. At 5 cm a forearm doubled in width at game size and the figure read as heavy and ape-like (look-dev test 4). 3 cm is the brief's minimum.)* |
| chest, back, belly, hips | **3.5 cm** (+2 cm at an apron's bib) | follows the clothes' mass. |
| thighs to the knee | **4 cm**; a knee-length coat **+3.5 cm**, ending in a step at the knee | the coat's hem is the step that breaks a tall figure's tube. |
| the bell, to the ground | starts **where the legs already meet** (mid-thigh) on a short or heavy person, at **mid-shin** on a tall one; its top is sized from the shell there (it wraps the legs, never wider, never cutting through); it **flares** to ≥ 1.15 × hip width and ≥ 1.4 × its top at the ground | a bell that lets go of the legs and pools 8–12 cm on the ground, hiding the feet. Checked geometrically in the look-dev: no shell vertex below the bell's top lies outside the bell (`no_feet`). |
| hem, the last 12 cm | fringe | frays into **soft tufts**: cards 3–7 cm long and ≈ 1.2 cm wide at the root, tapering, leaning out and downwind at most 3 cm. *(Was "≈ 1 mm fibres": at the game camera 1 px ≈ 8.5 mm, so a 1 mm fibre is a tenth of a pixel and never registers; review rev 2 saw a smooth hem.)* Never longer than 8 cm, never moving against the wind. No tendrils. |

**Springs** (the core's chains, same solver as Lale's coat; stiffness = (2πf)², LALE.md v2 §5): hem 8 chains × 4
joints round the bell, f = **0.55 Hz**, ζ = 0.35, gravity multiplier **0.3**. The cloth falls slowly, as if half its
weight were missing. Wind response 1.4 × Lale's coat. Two chains under each forearm (f 0.8 Hz, ζ 0.4) so the cloth
lags under the held arms. Nothing above the elbow swings. Cloth simulation is refused (§0b); these springs are the
whole cloth. *(Look-dev: the chains are named, parented and given these numbers in
`pipeline/_explore/karalti/rig/proxy_rig.json` in the Lale rig's `springs` format; nothing solves them before
phase 2, where the core's spring solver does.)*

**The swell (SAATLI R18.3: a wrong band feeds it).** *The body never changes size.* The cloth fills like a sail
over 0.5 s. Below the knee the offset goes from 4 cm to 16 cm, the bell to 1.5 × hip width, the fibres to 10 cm,
and the edge takes the wrong band's colour (§4). It deflates when the sky next turns or when it is lifted. This is
how +1.0 m of reach is *shown* without a scale-up. *Conflict for the director:* A11.8 says "no growth", R18.3 (newer,
signed) says it swells, and this brief says "no size change". The cloth swell keeps all three true for the body. If
the director rules otherwise, delete this paragraph.

## 4. Shading (three candidates; the director signs one)

Common to all three:
- **Value contract (revision 2).** The body's mean OKLab L sits **at least 0.04** below the mean L of its local
  **wall** background: a ring 0.3–0.8 m around its silhouette at the game camera, excluding other figures, lantern
  glass and the floor (so the lamps' bright floor pools under the figures do not inflate it; `delta_L_wall`). Its
  darkest 5 % of pixels stay ≥ L 0.06 absolute: never pure black.
  **The upper bound is set (director, 2026-11-28, from the blind hole ladder; `previews/character/karalti/BLIND_P1.md`): a karaltı's body is never darker than OKLab L 0.14, and never more than 0.233 below its local wall.** At L 0.14 and 0.18 five of five strangers saw a body; at 0.10 all five put it "in between"; at 0.06 and 0.02 five of five saw a hole or a paper cut-out. The strict reading binds. (The earlier text follows.) **The upper bound was not set at the time of writing.** Revision 1 put it at 0.28, just above tonight's measured 0.257: that was
  fitting the bound to the result, and it is withdrawn as a bound. 0.28 stays only as a *provisional* flag in the
  look-dev's checks. The bound will be set from the blind **hole ladder** (`sheets/sheet_05.png`: the same figure
  at body L 0.02 … 0.20 on the same street; the first step that viewers call "a hole / a cut-out / black paper"
  sets it). A planted control figure at body L 0.008 (`kontrol_delik`) **fails** the hole check in every frame, so
  the check can fail. Measured only against the look-dev's test wall (L 0.30–0.37), never yet against KF1's real
  street (wall 0.267): that is still owed (§9).
- **Evening fire does not land on its body.** Flames are on a light channel the karaltı's body does not receive
  (Cycles: light linking; Unreal: lighting channels). The body is lit by sky and moon only. A flame reaches it only
  through the shader's `edge` / `band_colour` parameters (the core says which flame is near). This is the same law
  as "it throws no shadow", applied to light. It is why the living, whom fire does touch, never read as a karaltı.
  It is also the visual root of Rahmi's gulp.
  **Engine risk, unproven:** in UE5, lighting channels mask *direct* light only. Lumen's indirect light (a lamp's
  bounce off the wall and the street) still reaches the body. This is a **`requires` question for the phase 3 PC
  round**: render a kadife body beside a lamp with and without its channel and measure the body's L. **Fallbacks,
  in order:** (1) a per-material clamp: the karaltı material multiplies its diffuse indirect lighting by a
  core-fed `fire_reject` 0..1 (in a substrate or custom-lighting graph: indirect diffuse × (1 − 0.8 ×
  fire_reject)), and takes its sky term from the sky-light only; (2) if neither the channel nor the clamp holds,
  the body is rendered **unlit** (sky colour × albedo from the core's sky value) and its whole response to fire is
  the core-fed edge. Fallback (2) is cheap and certain; it loses the moon's modelling on the body.
- **No emission of any kind** in the shipped look. Every lit pixel on it is lit by the sky or the moon, or tinted by
  the core-fed edge. *(Look-dev exception: candidate C's backlit edge is emulated with a bounded emission term in
  Cycles, because light linking cannot split diffuse from transmission. The engine version is a back-light term fed
  by the core.)*
- **No specular.** Roughness 1, specular 0. Its only highlight is a **sheen** at grazing angles (velvet). That
  sheen is the edge.
- **The edge takes a band colour only when a flame of that band is near**: within the flame's reach (2.5 m for
  house lamps, 1.5 m for small lamps and Lokum's lantern). Parameter `edge` 0..1 = proximity × 0.35, coloured
  `band_colour`. At the telegraph `edge` rises to 0.7 over 0.35 s (A11.5). On a wrong band it takes that band
  (A11.8). With no band flame near, the sheen is the neutral night colour `#5A6070`.
- **No shadow from evening fire** (FX-6): the cloth and the body are invisible to shadow rays. Sky occlusion is
  allowed if the engine needs it for grounding. It is decided at the PC round, not before.
- **Under a day sky** it lies in its person's ordinary shadow (SAATLI 16.2). At 15:30–sunset in the sun it is a
  heat-shimmer of the person's outline (screen refraction 2–4 px, no darkening). Phase 2.

| | **A · Kadife** (velvet) | **B · Tül** (veil) | **C · Tasvir** (the lamp behind the hide) |
|---|---|---|---|
| idea | an opaque matte dark with a soft sheen at the edge, like old velvet in lamplight | a dense dark gauze: ≈ 75 % covering at its centre, thinning to ≈ 45 % at the silhouette edge. The street shows through faintly. | opaque and matte at its centre. **Where it is thin** (the edge, the hem, the fingers), a flame *behind* it shows through in that flame's colour, like a shadow-play figure held to a lamp (research §1.5, rule 18) |
| base colour (linear albedo; lit by sky and moon only, so it renders dark) | core 0.15, 0.155, 0.18 → grazing rim 0.95, 0.97, 1.0 | core 0.08, 0.083, 0.098 over the transmitted street | as A, rim 0.45, 0.47, 0.53 |
| edge | **velvet albedo ramp**: facing^1.15 from core to rim (the pile catching the sky at its edge), tinted toward the band colour by `edge`; sheen 1.0, sheen roughness 0.35 | sheen 0.6 + the thinning cover | translucency on grazing faces only (facing^3), tinted by the flame behind; the same ramp; sheen 0.4 |
| measured edge − core (2 px inner rim minus the core, 1x) | **0.05** target; see §8 | (rejected) | ≥ 0.05 at both hours |
| value contract | must be **tuned** per frame (an opaque dark against a changing street) | **holds by construction**: L follows its background | tuned like A |
| strength | the most solid "body"; clearly a person-shape | the softest; the most "gölge"; separates from the hard living silhouettes by nature | the most Turkish image; colour comes from the lamp, which is the game's whole rule |
| risk | can go flat or become a hole if the street is dark | can read as a ghost (*hayalet*) if the cover drops below ≈ 70 % | the backlit edge can read as a **glow**: it must stay below the flame's own pool brightness, and only appears with a flame behind |
| engine cost | lowest: an opaque material, one sheen lobe | translucent sorting; it must not be lit by fog | opaque plus a cheap back-light term from the nearest band flame (core-fed) |

**Measured**: see `previews/character/karalti/LOOKDEV_P1.md` (revision 2) and the `.json` beside each frame; the
numbers of revision 1 (0.257 etc.) were measured against a ring that included the floor pools and are superseded.

**Team recommendation (by eye, not blind): A · Kadife, with C's edge as its band-colour response.** B is
rejected: at game size it reads as a ghost, and its own inner layers show through. A is the most solid "person
under dark cloth". C looks like A plus a cool rim; its colour only earns its keep when a flame is *behind* the
figure, which tonight's test staging did not produce. So the director is asked to sign **A, with C's backlit
edge kept as the `edge` response**, and to let a blind round overrule it.

## 5. The lift, the unveiled face, the reunion (look only)

- **The lift** (A11.6, phase 2 motion): the hook end passes over the head. The cloth is drawn **upward off the head
  like a birdcage cover**, from the crown down to the shoulders, in 0.25 s. Under it, **the person's face and their
  one costume item are a lit, coloured plane** for 0.6 s, turned to the window. It is the tasvir held to the lamp:
  flat-lit, saturated within the art direction's ceiling (C ≤ 0.11), with no shading detail beyond the face's own
  texture. The night comes off upward like dust (≤ 1.2 s, FX-6/E3): it catches the pole's band at its edges and
  stops rising within 1.5 m. It never climbs into the sky. The cloth stays round the shoulders (unveil 4.0 s), then
  settles back unless calmed.
- **Closing over the pole** (A11.5): the mirror image of the lift. The karaltı lowers its cloth over her flame
  the way one covers a birdcage for the night. The two acts are the same gesture done in opposite directions, so
  the player learns one shape.
- **Wrong hour** (A11.8): no lift. Thin cold smoke round the pole, and the edge takes the band colour (and the
  swell, §3).
- **Reunion: it lies down into his shadow.** At the seam the calmed karaltı stands in front of its person. The
  cloth slackens, the figure lowers, and it lies along the floor **as the person's own shadow, cast by the seam's
  morning flame**. It is the state a karaltı is in all day (16.2). No particles, nothing rises, nothing is lost:
  the person has a shadow again. It takes 2.0 s of stillness, and the sound carries it (HOUSEHOLDS: the second
  kneading rhythm).

## 6. The two slice karaltılar

### 6.1 Rahmi Usta's (4 · lavender · ★ the slice) — "the arms that knead nothing"

- **The person** (HOUSEHOLDS 4): 58, heavy and broad, 1.74 m; bald under a flat white cloth cap; white apron over a
  grey vest; forearms floured; cracked black slippers. *He will not look at* the second trough, Sevim's apron, the
  lamp: **to his left**.
- **Pull** (degrees on the base pose; `pull = 1` at the station):
  waist flex **18°** in one curve (lower spine 9°, mid 6°, chest 3°); the neck lifts the head back 4° toward
  level; **head turned 22° to its left** (he never turns left; it always does). The arms are solved to their
  target, not posed by angles: the wrists meet **just under the belly, 15 cm below its front, 7 cm either side of
  the middle**, forearms in against the belly, elbows out and back; the hands turn down and in, **palms down,
  pressing**, a hand's width lower than a real trough: they knead **nothing**. Knees nearly straight (4°): a
  weightless thing does not brace its legs. Hips back 2 cm, half of a living man's counterweight for this bend.
  *(Revision 3. Rev 1 put the hands level at chest height: "zombie arms". Rev 2 hung them long and loose from a 28°
  bend: "ape / gorilla", 1.96 × the living man's width at the same yaw. Now: 1.23 × in three-quarter view and in
  profile; the bend itself is most of what is left.)*
- **Held beat**: at its station the arms make a kneading push every 2.4 s, **with one beat missing**. The rhythm
  had two pairs of hands for thirty-three years; it keeps only his.
- **Cloth**: the cap's flat crown and a **2 cm brim step** at its band survive under the 3 cm skull offset (his
  signature at 40 px); the neck under it is tight (1.2 cm). The apron's bib adds 2 cm at the chest. The bell starts
  at mid-thigh, where his thighs meet, and falls round the slippers.
- **Where**: the bakery's flat roof (y 4.2) from the warm chimney to the edge over the skylight. **Station**: the
  roof edge at x 98.5, leaning over the skylight, looking down into his own kneading room at the second trough.
  The skylight is lit from below by **Sevim's lamp (03:00, band 0, aurora green, through frosted glass)**. By the
  rule of §4 this is the only colour on him at his station: his wife's lamp on the underside of his arms and face.
  Kept faint: `edge` ≤ 0.25, never a green uplight on the face (a horror cliché); the frosted glass spreads it.
- **Hunger and the gulp** (R18.1): at the telegraph the lamps' light within 6 m is visibly drawn into it.
  Their pools dim for 3 s (the core's state). On the karaltı: the **sheen on its chest and hands takes the gulped
  lamps' colour** for those 3 s, rising and falling with the pools. It is lit by what it drinks and gives none of
  it back. No emission, no streams of particles, no mouth.
- **Under the lift**: the white cap, the apron and his face in colour; face turned down toward the skylight.
- **Never**: a fat-man joke (rule: adults 7.5 heads, CH-2); bared arms (the floured forearms are the living man's,
  not his karaltı's).

### 6.2 Cevdet Bey's (8 · rose · six seconds in the slice) — "the hand that never knocks"

- **The person** (HOUSEHOLDS 8): 61, lean, 1.80 m, stooped from the counter; thin moustache; reading glasses pushed
  up on his forehead and forgotten; brown shop coat to the knee over a white shirt buttoned up; a black mourning
  ribbon. *He will not look at* Nimet's handwriting.
- **Pull**: upper-back flex 16° (the counter stoop, deeper), neck flex 8°; **right fist at head height, a forearm's
  length (≈ 26–30 cm) ahead of his face and a little to the side, knuckles toward a door ≈ 8 cm away: never
  knocking.** The fist is never against his own head (review rev 2: a fist at the face read as "a hand over the
  face" or a hooded mourner, not a knock). **He is always staged at a door**: in the slice at the debtor's door on
  his round; the look-dev stands him at a shop door, turned three-quarters toward it. Left arm down, the hand
  turned in against the thigh as if holding a closed book. **Head bowed and turned toward the raised hand**: toward
  the door of whoever owes, where Nimet's columns are, the handwriting he will not read. *(The bowed head with the
  raised hand read as grief in revision 1; it is kept.)*
- **Cloth**: the **glasses on the forehead** keep a 1 cm ridge and the **ears** keep their mass under the 3 cm skull
  offset (his signature at 40 px: a high brow line); the neck is tight. The **shop coat stands off 3.5 cm more to
  the knee and ends in a step there**; below it the shins show under the cloth, and **the bell starts at mid-shin**.
  A tall figure never wears one full-length tube.
- **Wrap** (A11.4): wrapped round its own door lamp it stands close with both arms round the lamp's bracket and
  the cloth over the lamp, like a man shielding a match. The lamp's pool reads as nothing; the glass's colour shows
  through the cloth only where thin (material C) or not at all (A). While wrapped, a lift is refused: the cloth
  holds tight.
- **Under the lift**: the brown shop coat and the pencil behind the ear in colour.

### 6.3 Why these two read as different people at 40 px (B16)

Rahmi is broad, bent at the waist, **hands together low, below the belly**, a flat cap with a brim step. Cevdet
is narrow and tall, stooped at the shoulders, one fist at head height a forearm ahead of his face, a coat-hem step
at the knee, a high brow ridge. Hilmi (6) stands straight and tall with a jacket over one forearm; Meliha (9) is
small, head bowed over a bundle held to her chest. Morning silhouettes carry the same masses (Rahmi's cap and belly,
Cevdet's height and coat, Hilmi's height, Meliha's size), so a viewer can match each pair by proportion and by the
one gesture. The four proxies exist for B16's 1-of-4 sheet (§6.4); they are look-dev bodies, not designs of 6 and 9.

### 6.4 Households 6 and 9 (proxies for the matching test only)

- **Hilmi's** (HOUSEHOLDS 6): himself at twenty-five, straight, the station jacket over his left forearm, head
  turned 35° to his window. Bell from mid-shin.
- **Meliha's** (HOUSEHOLDS 9): herself at nineteen, a bundle (the bag) held against her chest with both forearms,
  head bowed 18° and turned away (from "the white"). The low knot keeps its mass under the cloth. Bell from
  mid-thigh.
Their full designs belong to the households' own passes; these exist so that B16 can be built.

## 7. Sound concept (sketches only; S-1, audio A4, F7, P10)

Every karaltı's voice is made of **its own person's day, at the wrong hour**, plus breath without lungs and cloth
without weight. Never a growl, roar, scream, string stab, stinger, braam or reversed cymbal. No pitch in the breath.
It is **heard at least 2 s before it is on screen**.

| Layer | General rule | Rahmi | Cevdet |
|---|---|---|---|
| **displaced day sound** (the identity) | one sound from the person's routine, heard out of its hour, from where the karaltı is | the **oven door's iron latch and hinge**, and the kneading on the board **with one beat missing**, heard from the roof at 16:00 when the oven is cold | the **shutter crank's ratchet**, two clicks, at 20:00 when the shutter is down; the counter tapped in sums |
| **breath without lungs** | granular, unpitched air: an exhale with no inhale, through the person's material | breath through **flour**: a sieve's hiss, slowly | breath through **paper**: a ledger's pages settling |
| **cloth without weight** | a cloth that never lands: slow brushing, no flap-snap, no foley of feet | the flour sack's cloth | the shop coat's cotton |
| **presence bed** | the street's ambience pulled toward the karaltı's hour (its band's hour voice, −10 dB, filtered) | before-dawn hush (`amb_pro_town_hush`) on a 16:00 roof | dawn chorus, thinned, at 20:00 |
| **its verb** | made of the same matter | **gulp**: the lamps' small flame noise ducks for 3 s and a sack fills with air; **overwhelm**: the kneading with one beat missing, 1.5 s | **wrap**: a hand closing round warm glass; a refused lift: cloth pulled tight |
| **lift** | a rising low swell (A11.6) + the cloth drawn off + one sound of the person's day *in its hour* | the oven door at 04:00 | the shutter going up |
| **wrong hour** | a thin high tick (A11.8) + cold smoke's hush | — | — |

**Sketches (revision 2):** two still-frame sketches made with the project's sketch tool (`pipeline/audio/sketch.py`)
from kept/provisional catalogue sounds and its synth recipes: timelines `pipeline/audio/karalti/karalti_rahmi.json`
and `karalti_cevdet.json`, results (mp4 over the neutral sheets, wav, loudness strip and json) in
`previews/audio/karalti/`. Rahmi: the oven door's latch and hinge **without the slam**, off screen first; the
kneading slaps in a four-beat cycle every 2.4 s **with beat three missing**; exhales with no inhale through flour
(high-passed cloth noise as a sieve); the sack's cloth; over the before-dawn hush. Cevdet: the shutter ratchet,
**two clicks**, first off screen left and again at the figure; the counter tapped in a sum that stops; ledger paper
and an exhale through paper; over the hush. Sources: `amb_pro_town_hush`, `sfx_cmn_gate_latch`,
`sfx_cmn_door_wood` (hinge part only), `sfx_prg_clockwork_ratchet` (first 0.42 s), `sfx_kzy_shutter_clack` (as the
tap), synth `bakery` (slaps, mixer off) and `cloth`. `sfx_cmn_brush_paper` is **retired** in the manifest, so the
paper is synthesised. Limits: a still frame cannot show "heard ≥ 2 s before it is on screen" except by panning
from off screen; no real oven door, sieve or ledger recording exists; nobody has listened blind. Phase 2 syncs
sketches to the motion strips.

## 8. Look-dev, phase 1 (revision 2, after the adversarial review)

Tools: `pipeline/_explore/karalti/` (bpy, Cycles CPU, 2 threads, `nice -n 10`; README beside it). The bodies are
still **code-built proxies** (a joint graph with radii, skinned by Blender's skin modifier): no rigged heavy man
exists in the repository. What changed in revision 2 is that each proxy is now **a rigged person**: its mesh is
built once in an A-pose, bound to a skeleton named after the Lale rig's joints (`pelvis`, `spine_01..`,
`clavicle_l`, `upperarm_l`, `lowerarm_l`, `hand_l`, `thigh_l`, `calf_l`, `foot_l`, … plus `x_*` helpers), and
**posed by that skeleton** in Blender (armature modifier). The living person and the karaltı are the same mesh on
the same bones; the night shell is skinned with the body's own weights; the hem chains (8 × 4) and forearm chains
are named and parented in `rig/proxy_rig.json` in the Lale rig's `springs` format but are **not solved** (the core
solves them in phase 2). Checks run on every build: Blender's deformed vertices against our own linear-blend
skinning (max error 0.012–0.056 mm) and every bone's length unchanged (0.0 m: no size change by construction).

The numbers, the frames and the judgement are in `previews/character/karalti/LOOKDEV_P1.md`. In short: the hem
shows no feet (checked geometrically and by eye), the three-quarter width fell from 1.96 to 1.23 × the living man,
Rahmi's cap brim and neck read in profile, Cevdet's fist stands a forearm ahead of his face at a door, the velvet
edge reaches 0.05 at 20:00 but not at 05:17 (0.046), and the hooded-robe / monk risk is reduced but not gone.

## 9. What phase 1 still owes (for the director's gate)

- **Blind round (B15, B16)**: five fresh viewers with no context, the game-size sheets, the person / monster word
  lists, feelings, the 1-of-4 match (sheets 04a/04b) and the hole ladder (sheet 05). **Still not run**: this team
  has no tool to start fresh viewers. It is ready for whoever holds the Agent tool (`LOOKDEV_P1.md` §Blind).
- **The value contract against KF1's real street** at 05:17 (and a 20:00 street, which does not exist yet): the
  look-dev's test wall (L 0.30–0.37) is lighter than KF1's (0.267). Needs the KF1 build to accept proxy figures.
- **The upper value bound**, from the blind hole ladder.
- **Velvet edge at 05:17** (0.046 < 0.05): the rim needs either more sky in the 05:17 key or a core-fed edge term.
- **Width** 1.23 × at three-quarter and in profile (target 1.2): the 18° bend is most of it.
- Rahmi's karaltı **at his station** on the bakery roof over the skylight, Sevim's green lamp below (one render).
- A real heavy-man model for Rahmi (the generator round through the PC helper) to replace the proxy.
- Listening: nobody has listened to the sound sketches blind.

## 10. Numbers for the engine contract (phase 3 proposal; the core lead owns the FrameView)

`KaraltiView` (SLICE_V3 already names `veil`, `sun_shimmer`, `colour_reveal`): `pull` 0..1, `lift` 0..1 (cloth
drawn up, 0.25 s to the shoulders), `colour_reveal` 0..1 (the face plane, 0.6 s), `band_colour` (RGB of the band
at its edge), `edge` 0..1 (proximity × 0.35; 0.7 at telegraph), `swell` 0..1 (R18.3, §3), `hem_drift` (m/s,
wind), `sun_shimmer` 0..1. The brief's name `edge_glow` is renamed `edge`, because nothing on a karaltı glows. All
values are deterministic outputs of the core; the shell only shades.
