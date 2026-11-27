# KARALTI — the evening half of a living person (design, phase 1)

Owner of this file: the karaltı team (GAP_PLAN Q06). Status: **phase 1 draft for the director's signature**
(2026-11-27, night). Turkish half page for the owner: `KARALTI_TR.md`. Binding sources it answers to, in order:
`SAATLI.md` (R16, R18), `saatli/HOUSEHOLDS.md` (4 Rahmi, 8 Cevdet), `ACTION.md` A11 and §9.4, `PREMISE_V3.md` §5,
`saatli/research_self-and-shadow.md` rules 1–18, `QUALITY_BAR.md` CH-3 / M-8 / S-1 / FX-6 / §0b,
`quality/characters-creatures.md` B15–B20, `character/LALE.md` §3 ("she must never read as a karaltı").

Phase 1 covers the look (body, pull, cloth, material) and the sound concept. Motion (phase 2) and the engine
(phase 3) are written here only as the numbers the look already fixes; they are proposals, not signed.

---

## 0. The one sentence

**A karaltı is the person themselves, held in the gesture they will not stop making, under a dark cloth that
clings above the knee and pools on the ground below it. Evening fire does not land on it: no lamp warms its body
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
| **The sheet ghost** (*hayalet*) | a cloth longer than the body, the head covered | the cloth **clings** above the knee (offset 3–4 cm, §3); the head keeps its skull, ears, cap and neck. The cloth only loosens below the knee. The arms and hands read as arms and hands. |
| **A woman in a çarşaf** (cultural falseness, and an insult in a Turkish town) | a full-length dark garment with the head covered | the cloth **never falls from the crown**: it follows the skull and lets go at the shoulders. No hood peak, no face opening, no fold across the face, no gathered fabric under the chin. A man's karaltı keeps a man's head and neck; a woman's keeps her own headscarf shape only if she wears one by day. |
| **A dementor / reaper** | a dark robe with arms forward | no point at the head, no sleeves wider than the arm, no reaching above shoulder height except Cevdet's knock (§6.2), fingers closed. Hands always soft, palms down or in. |

Separation from **Lale** (LALE.md §3): no karaltı has a loop of hair at the nape, a red accent, or a light at the
end of a line; no karaltı holds a long vertical.

Separation from **the living** at night (QUALITY_BAR CH-1: "nobody living reads as a karaltı"). Measured on KF1_A:
the heroine's body sits at OKLab L **0.106** against the lime wall at **0.267**, a gap of **0.16**. A living person
at night is already a hard, near-black silhouette, so **value alone cannot separate them**.

The first hypothesis was "the karaltı is lighter and softer than the living". It **failed** in the look-dev (§8):
the opaque candidates measured ΔL 0.25–0.26 against the living man's 0.15. The separation is therefore built from
**what fire does**:

| | living person at night | karaltı |
|---|---|---|
| evening fire on the body | lands: warm key on face, hands, clothes (LALE §3) | **never lands** (light channel, §4): the body is lit by sky and moon only, cool and even |
| value under its local background (ΔL) | measured 0.15 (look-dev) / 0.16 (KF1) | measured 0.25–0.26 (kadife); contract 0.04–0.28, never a hole |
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
| skull, face, neck | **3 cm** | follows the head's shape. A cap, glasses pushed up, or a headscarf keep their shape under it. No opening, no features. |
| shoulders, arms, hands | **3 cm** | follows the anatomy. Hands are soft mittens that keep the thumb. *(Was 4–5 cm. At 5 cm a forearm doubled in width at game size and the figure read as heavy and ape-like (look-dev test 4). 3 cm is the brief's minimum.)* |
| chest, back, belly, hips | **3.5 cm** (+2 cm at an apron's bib) | follows the clothes' mass. |
| thighs to the knee | **4 cm** | |
| knee to ground | widens to **1.15 × hip width** at the ground | a bell that lets go of the legs. It is **8 % longer than the body**: it pools 10–15 cm on the ground and hides the feet. |
| hem, the last 12 cm | fringe | frays into **soft fibres** 2–6 cm long, ≈ 1 mm thick, drifting downwind at most 3 cm. They are never longer than 8 cm and never move against the wind. No tendrils. |

**Springs** (the core's chains, same solver as Lale's coat; stiffness = (2πf)², LALE.md v2 §5): hem 8 chains × 4
joints round the bell, f = **0.55 Hz**, ζ = 0.35, gravity multiplier **0.3**. The cloth falls slowly, as if half its
weight were missing. Wind response 1.4 × Lale's coat. Two chains under each forearm (f 0.8 Hz, ζ 0.4) so the cloth
lags under the held arms. Nothing above the elbow swings. Cloth simulation is refused (§0b); these springs are the
whole cloth.

**The swell (SAATLI R18.3: a wrong band feeds it).** *The body never changes size.* The cloth fills like a sail
over 0.5 s. Below the knee the offset goes from 4 cm to 16 cm, the bell to 1.5 × hip width, the fibres to 10 cm,
and the edge takes the wrong band's colour (§4). It deflates when the sky next turns or when it is lifted. This is
how +1.0 m of reach is *shown* without a scale-up. *Conflict for the director:* A11.8 says "no growth", R18.3 (newer,
signed) says it swells, and this brief says "no size change". The cloth swell keeps all three true for the body. If
the director rules otherwise, delete this paragraph.

## 4. Shading (three candidates; the director signs one)

Common to all three:
- **Value contract (revised after measuring).** The body's mean OKLab L sits **0.04–0.28** below the mean L of its
  local background (a ring 0.3–0.8 m around its silhouette, excluding other figures, at the game camera). Its
  darkest 5 % of pixels stay ≥ L 0.06 absolute: never pure black, never a hole. Measured at 05:17 and 20:00 (B17).
  The upper bound 0.28 is the "hole" limit. It is a judgement from tonight's frames, to be confirmed blind.
- **Evening fire does not land on its body.** Flames are on a light channel the karaltı's body does not receive
  (Cycles: light linking; Unreal: lighting channels). The body is lit by sky and moon only. A flame reaches it only
  through the shader's `edge` / `band_colour` parameters (the core says which flame is near). This is the same law
  as "it throws no shadow", applied to light. It is why the living, whom fire does touch, never read as a karaltı.
  It is also the visual root of Rahmi's gulp.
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
| base colour (linear) | 0.018, 0.019, 0.024 | 0.016, 0.017, 0.022 over the transmitted street | 0.018, 0.019, 0.024 |
| edge | sheen weight 1.0, sheen roughness 0.5 | sheen 0.6 + the thinning cover | translucency on grazing faces only (facing^2), tinted by the flame behind; sheen 0.4 |
| value contract | must be **tuned** per frame (an opaque dark against a changing street) | **holds by construction**: L follows its background | tuned like A |
| strength | the most solid "body"; clearly a person-shape | the softest; the most "gölge"; separates from the hard living silhouettes by nature | the most Turkish image; colour comes from the lamp, which is the game's whole rule |
| risk | can go flat or become a hole if the street is dark | can read as a ghost (*hayalet*) if the cover drops below ≈ 70 % | the backlit edge can read as a **glow**: it must stay below the flame's own pool brightness, and only appears with a flame behind |
| engine cost | lowest: an opaque material, one sheen lobe | translucent sorting; it must not be lit by fog | opaque plus a cheap back-light term from the nearest band flame (core-fed) |

**Measured** (game camera, OKLab ΔL under the local background; living man in the same light 0.155 / 0.156):
A kadife **0.257** at 20:00, **0.260** at 05:17; B tül **0.159** / **0.146**; C tasvir **0.177** / **0.178**. All
of them clear B17's 0.04 floor, and none is a hole (darkest 5 % at L ≥ 0.11).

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
  waist flex **28°**, chest flex 10°, neck flex 10° down; **head turned 22° to its left** (he never turns left; it
  always does). Upper arms hang near the body, 4° forward of vertical and 10° out; forearms 58° forward of down and
  40° inward; hands flexed 62° down. The hands meet **below the belly, palms down, pressing**, a hand's width
  lower than a real trough: they knead **nothing**. Knees soft 8° (hip −8°, knee −16°, ankle +8°). Hips back 4 cm,
  half of a living man's counterweight.
  *(Revised by the look-dev: the first numbers put the hands level at chest height and read as "zombie arms"; the
  second hung them long and loose and read as "ape". Hands together, low, close to the body read as a man bent over
  work.)*
- **Held beat**: at its station the arms make a kneading push every 2.4 s, **with one beat missing**. The rhythm
  had two pairs of hands for thirty-three years; it keeps only his.
- **Cloth**: the cap's flat crown and the cap's back edge survive under the 3 cm skull offset (his signature at 40
  px). The apron's bib adds 2 cm at the chest. The bell from the knee falls round the slippers.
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
- **Pull**: upper-back flex 18° (the counter stoop, deeper), neck flex 10°; **right hand raised to head height,
  forearm vertical, loose fist, knuckles toward a door 8 cm away: never knocking**; left arm down, the hand turned
  in against the thigh as if holding a closed book. **Head bowed 12° and turned toward the raised hand**: toward the
  door of whoever owes, where Nimet's columns are, the handwriting he will not read.
- **Cloth**: the **glasses on the forehead** keep a 1 cm ridge under the 3 cm skull offset (his signature at 40 px:
  a high brow line). The shop coat's skirt gives the bell a straighter start at the knee than Rahmi's.
- **Wrap** (A11.4): wrapped round its own door lamp it stands close with both arms round the lamp's bracket and
  the cloth over the lamp, like a man shielding a match. The lamp's pool reads as nothing; the glass's colour shows
  through the cloth only where thin (material C) or not at all (A). While wrapped, a lift is refused: the cloth
  holds tight.
- **Under the lift**: the brown shop coat and the pencil behind the ear in colour.

### 6.3 Why these two read as different people at 40 px (B16)

Rahmi is broad, bent at the waist, arms forward and level, flat crown. Cevdet is narrow and tall, stooped at the
shoulders, one hand high, a high brow ridge. Morning silhouettes carry the same masses (Rahmi's cap and belly,
Cevdet's height and coat), so a viewer can match each pair by proportion and by the one gesture.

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

The sketches belong in `pipeline/audio/karalti/` and `previews/audio/karalti/`. **None were made tonight** (see
§9). They need recorded sources (an oven door, a sieve, a sack, a ratchet). Phase 2 makes them, synced to the
strips.

## 8. Look-dev, phase 1 (what was made tonight, and how it was judged)

Tools: `pipeline/_explore/karalti/` (bpy, Cycles CPU, 2 threads, `nice -n 10`). The bodies are **code-built proxies**
(a joint graph with radii, skinned by Blender's skin modifier). No rigged heavy man exists yet; the only rigged
bodies in the repository are women (`_explore/lale_round1`). The living man and his karaltı share the same graph
and radii, and differ only by the pull pose and the cloth. This follows the method; the real person's mesh replaces
the proxy when Rahmi's model exists. Pictures: `previews/character/karalti/`. The measured numbers are in the `.json` beside each picture (OKLab L of each
body, its 5th and 95th percentile, its ring background, and ΔL).

The results are written in `previews/character/karalti/LOOKDEV_P1.md` (what each picture shows, the numbers, the
judgement, what failed). In short: the general language held at game size (a person, no feet, no shadow, no face,
no glow). Three readings had to be designed out and are now rules: zombie arms, ape arms, and hole-dark. One
reading is still open: the full-length bell plus a narrow covered head reads as a hooded robe on the tall figure
(Cevdet). The fix is §9.

## 9. What phase 1 still owes (for the director's gate)

- **Blind round (B15, B16)**: five fresh viewers with no context, the game-size sheets, the person / monster word
  lists, feelings, and a 1-of-4 match. It has **not been run**: this team had no way to start blind viewers tonight.
  The protocol and neutral sheets are ready to be run by whoever holds the Agent tool (`LOOKDEV_P1.md` §Blind).
- **The hooded-robe reading on Cevdet** (look-dev picture 2): start his bell at mid-shin, not above the knee; let
  the shop coat's straight hem show as a step in the cloth at the knee; let the head's 3 cm offset show the ears and
  the glasses' ridge. Re-render beside his living silhouette.
- The three materials at 05:17 at the game camera, with the luminance meter, from the real KF1 street rather than a
  test wall. In tonight's test street the honey lamp dominates both hours, and the 05:17 frame is nearly identical
  to 20:00. As staged, it does not yet test 05:17.
- A real heavy-man body for Rahmi. The proxies are skin-modifier blobs: a "person" at game size, nothing closer.
- Cevdet's karaltı rendered; Rahmi's on the real bakery roof with Sevim's skylight.
- The fibres (§3) as cards, not hair, so they cost the same in the engine.
- Sound sketches (§7).

## 10. Numbers for the engine contract (phase 3 proposal; the core lead owns the FrameView)

`KaraltiView` (SLICE_V3 already names `veil`, `sun_shimmer`, `colour_reveal`): `pull` 0..1, `lift` 0..1 (cloth
drawn up, 0.25 s to the shoulders), `colour_reveal` 0..1 (the face plane, 0.6 s), `band_colour` (RGB of the band
at its edge), `edge` 0..1 (proximity × 0.35; 0.7 at telegraph), `swell` 0..1 (R18.3, §3), `hem_drift` (m/s,
wind), `sun_shimmer` 0..1. The brief's name `edge_glow` is renamed `edge`, because nothing on a karaltı glows. All
values are deterministic outputs of the core; the shell only shades.
