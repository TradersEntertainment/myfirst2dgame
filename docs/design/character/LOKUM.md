# Lokum — creature design (yaratık tasarımı) · v1.1, phase 1 (review closed 2026-11-28; gates still open, §8.5)

Written 2026-11-27 (night) by the creature designer of package `lokum` (gap plan Q07; brief
`docs/handoff/briefs/quality/lokum.md`). Sources: `QUALITY_BAR.md` §0c, §3 CH-4/CH-6/CH-7, §4 M-8;
`quality/characters-creatures.md` B8–B12, A5–A10, P2–P3, §4; `DIRECTION_V2.md` §3, §4.6c; `CHARACTERS.md`
"Lokum"; `ART_DIRECTION.md` §2.2, §4.1, §8.4, §11; `MECHANIC.md` §3, §5; `ACTION.md` §9.3; `LALE.md` v2 (the
cover, §3.3, §8); `SAATLI.md`, `saatli/HOUSEHOLDS.md`, `STORY_V3.md`, `SLICE_V3.md` (signed tonight); the
three generator reports and `tripo_eval/EVALUATION.md`; `previews/kf1/KF1_A.jpg` and `BLIND_KF1.md`; the
measurements of the stand-in made tonight (§10). Public natural-history descriptions are cited in §1.5;
no photograph was copied.

This document is **binding for his look** (shape, size, surfaces, the lantern and harness, his states and
what he never does). His motion is phase 2 (rig, gait, clips; `lokum_rig.py`, not yet written); §6 and §9
say what the motion must respect. The owner's half page is `LOKUM_TR.md`. The generation round is
`pipeline/_explore/lokum/lokum_round1.json` + `docs/handoff/briefs/lokum_pc_round.md`.

> **Sahip için tek cümle:** Lokum, yetmiş iki yaşında bir Anadolu tosbağası; kabuğu yaşlılıktan
> cilalanmış gibi düz ve mat, sol arka kenarında eski bir araba tekerleği çentiği var; sırtında, iki deri
> kayışla bağlı, kararmış pirinçten küçük bir mum feneri taşıyor — ve hiçbir şey için poz vermiyor.

---

## The cover (kapak) — his half of the one image

*The first dusk in Saatli* (`LALE.md`, the cover). He stands **side-on in front of her knee, facing screen right** (the way
he walks behind her all game), on four straight legs, plastron a finger's width off the wet cobbles, head out and level, the neck's loose skin in
two folds. He is not looking at her or at the match; he is looking at the street ahead, the way a tortoise
waits for the next thing. His **right** side is toward her and the camera, so
the lantern's door (§4.1, on his right side) is open toward her and toward us; the match flame is a hand's
width from the wick. What the frame must show of him, from nearest to farthest in importance:

1. **The dome** as a high, smooth, worn shape: one long curve from the nuchal to the supracaudal, highest
   behind the middle, the scutes' seams as dark lines, the crown polished a little where branches and
   doorframes rubbed it for seventy years. Not a cobbled lumpy shell; not glossy.
2. **The legs**: a foreleg's front face covered in large flat overlapping scales like roof tiles; five short
   dark blunt claws; a hind foot round and columnar like a small elephant's.
3. **The head**: small for the shell, blunt, a horny beak, a dark eye under a heavy lid, no white of the eye.
4. **The lantern** as an object of brass, glass and a candle, with a bright ring on top: tarnished dark
   everywhere except where hands lift it.

**Decided (v1.1): he faces screen right in the cover.** The door is on his right side so that Lale opens it
from the camera's side; a cover facing left would put the door, her hands and the match behind the shell.
The consequence: the chipped rear marginal (§3.1, on his left) is **not in the cover**: it is found, not
shown, as everywhere else when he walks right (§11.6).
**Blocked tonight** (`previews/character/lokum/standin_tripo3/parts/cover_night_*.jpg`, §10.6): the frame
works only if the match comes down to the wick (0.27 m): the studio's kneel holds the match ≈ 0.36 m above
the lantern top (§11.8).

---

## 0. Why the stand-in fails, and what this design must beat

The stand-in is `pipeline/_explore/tripo_test3/cmn_tortoise` (+ `cmn_lokum_lantern`). Looked at tonight
(server preview, a vertex silhouette sheet, texture statistics, and our board, §10). Numbers measured with
`pipeline/_explore/lokum/measure_standin.py` and `shell_numbers.py`.

| What the stand-in shows (measured) | Why it fails | What this design does instead |
|---|---|---|
| Forelegs covered in **raised conical tubercles**, some sticking out like studs; long pale talon-claws (5 visible) | that is a sulcata / leopard foreleg; *T. graeca* has large **flat** overlapping scales lying like tiles, claws short and dark | §1.1 forelimbs; prompt words "flat overlapping scales lying like roof tiles", "short blunt dark claws"; negative "spikes, spurs on the forelegs, studded legs, long claws, sulcata, leopard" |
| Dome height **0.54–0.57 of carapace length**, sides nearly vertical in the front view, top flattened (a box with a lid) | a high box reads as a box; graeca is ≈ 0.45–0.46, rounded, highest behind the middle, sides falling away | §2: 0.170 on 0.380 (45 %); in the B8 checklist ±0.03 |
| Scutes as **raised lumps** with dark scribble seams; resin "crack" as random lines | pyramiding look; an old garden animal's shell is worn flat, the areolae smooth | §1.2 age; prompt "smooth worn scutes, flat, polished by age, faded growth rings" |
| Base-colour **roughness median 0.38** (p10 0.14): specular highlights everywhere | glossy = plastic = toy (ART 11.3); keratin is matte with a faint sheen on the polished crown only | §3.2 roughness: 0.75–0.85, crown 0.55 |
| **28 % of shell texels above C 0.065** (OKLCh); honey-orange | breaks the chroma ceiling (ART 4.1: 98 % ≤ 0.065) | §3.2 palette, all ≤ C 0.06 |
| Head: smooth, large round eye with a white catchlight, a "smiling" mouth line; head ≈ 0.061 m wide at 0.38 m carapace (+23 %) | the frog / cartoon head the eval named; a smile is a face | §1.1 head; prompt "small blunt head, horny beak, dark eye under a heavy lid, no visible white"; negative "smile, big eyes, catchlight" |
| Lantern: brass **L 0.67, C 0.105, roughness 0.38**; glass in the same material, painted opaque white; melted soft edges; four little feet | new saturated gold; no glass slot to tint by the hour; feet make it a free-standing lamp, not a strapped one | §4: tarnished brass L ≈ 0.48, C ≤ 0.06, ring only bright; panes our own `glass` slot; a flat base tray in a saddle |
| In KF1 A at game size: **"the blank box on the ground at left"** (blind viewer, `BLIND_KF1.md`); a white-lavender glowing block, no shell | the panes glow brighter than everything near them and nothing lights the shell; the plastron's gap and the legs are not read | §5: the pane glow capped; the crown lit by its own lantern; the dark gap under the shell is the "tortoise" cue |
| The studio's stand-in scale: `stage.tortoise_with_lantern` scales the **whole model including the head** to 0.38 m | the carapace comes out ≈ 0.32 m: every board so far shows Lokum 16 % too small | §10: our board scales the carapace; flagged to the studio's owner (§11) |

---

## 1. Reference sheet — the animal (natural history, in words)

### 1.1 The species points (*Testudo graeca*, the Anatolian form, often called *ibera*)
- **Carapace**: rounded and domed, **highest behind the centre**, sides falling away steeply; height
  ≈ 45–46 % of length in the Anatolian populations measured (e.g. *anamurensis* 45.9 %); width ≈ 67 % of
  length; the rear rim **slightly flared and slightly serrated**; a broad cervical notch at the front.
- **Scutes**: 5 vertebrals (broader than long; the 5th widened), 4 pleurals a side, **11 marginals a
  side**, a long narrow cervical (nuchal), and a **single, undivided supracaudal** over the tail (Hermann's
  tortoise has it divided: the field mark). Each scute has an areola (its first, central plate) and growth
  rings around it.
- **Plastron**: well developed; the rear lobe slightly mobile on a weak hinge; the gulars at the front
  thickened; **male: plastron concave**, tail longer and thicker, the vent beyond the carapace rim. Lokum
  is a male (`CHARACTERS.md`).
- **Forelimbs**: the front face covered by **3–7 longitudinal rows of large overlapping scales** over bony
  osteoderms; in the Anatolian form their free edges are pointed, but they **lie flat, like roof tiles,
  not raised as studs**. **Five claws, short and dark**. The forelimb is flattened, a digging paddle.
- **Hind limbs**: columnar, the foot round and "elephantine", **four claws**, small scales; no spur on the
  heel.
- **The thigh spur** (the name of the species, "spur-thighed"): **one conical horny tubercle on the back of
  each thigh**, beside the tail; about 8–12 mm on an animal his size. Present on Lokum, small, worn.
- **Tail**: short, no horny tip spike (Hermann's has one), carried tucked to one side.
- **Head**: moderate, a **non-protruding snout**, the upper jaw **weakly hooked and tricuspid**, a large
  frontal scale on top, small scales elsewhere; a horny beak with a sharp cutting edge. **Eye**: iris dark
  brown to black, no visible white, a heavy upper lid and a lower lid that closes up from below.
- **Colour (Anatolian)**: a horn-coloured to brownish-olive ground with dark blotches at the seams and
  areolae; plastron yellow-horn with dark blotches; skin yellowish brown to grey. **Old animals fade
  toward one dull horn-olive.** Never the bright yellow-and-black of a young western animal.
- **Size**: the Anatolian form is the largest, to about 35 cm. **Lokum's 38 cm** is the one deliberate
  stylisation (`ART_DIRECTION.md` §2.2): an old, unusually large male; within 10 % of the record for the
  form. His weight 9 kg is canon.

### 1.2 What seventy-two years do to a tortoise (the wear)
- **No pyramiding.** He grew up on weeds in a dry garden: the scutes are flat. Pyramiding (raised
  cones) is a fault of fast-fed captive young and must not appear.
- **Areolae worn flat and faintly polished** on the crown (vertebrals 2–4), where branches, doorframes and
  the cupboard gap rubbed him: the only satin sheen on him.
- **Growth rings faded** on top; still visible as fine parallel lines on the lower pleurals and the
  marginals' outer faces, where nothing rubs.
- **Seams slightly grooved and darker**, collecting dust and, after rain, a green film in the rear seams.
- **Front marginals and the gulars scuffed and chipped** from digging and pushing; the plastron scratched,
  the abdominals worn paler; the rear marginals' serration blunted.
- **Claws worn blunt**, the beak's edge worn and a little chipped.
- **Skin**: the neck loose, in folds and crepey; the eyes a little sunken; the leg scales' edges worn
  round.
- **The healed injury** (§3.1): a cart wheel, long ago.

### 1.3 The season (Saatli, the first days of October to 14 November 2004)
An Aegean hill town in autumn: days 18–24 °C in October, falling to 12–17 °C by mid-November; nights
8–12 °C; rain spells. This is the true frame of his three states (§6):
- A spur-thighed tortoise is **slow until the sun has warmed him**: on cold mornings he sits with the head
  half out, eyes half shut, and moves only after basking. **He seeks the sunlit wall** — the canon "bask"
  clip (neck and back legs stretched flat on warm stone) is a real thermoregulation posture, and his one
  individual trait (`ART_DIRECTION.md` §8.4).
- **He eats less in autumn** and stops eating two to four weeks before winter sleep. Hilmi's daily
  "lettuce argument" (`HOUSEHOLDS.md`: Lokum turns his head away from the outer leaf) is therefore true
  behaviour, not a joke the animal makes: he is not hungry. Keep it that way.
- **Winter sleep** begins in this region in the second half of November. By the fortieth day (14 November)
  a real Lokum is at the edge of it: he tries to dig in at the edges of paths (the canon "try to dig in
  (cold)" clip). See §11 for a choice this offers the story team; this document decides nothing about it.
- The clocks go back on 31 October; **he does not**. His day follows the light. (A line for the writers if
  they want it; the animal shows nothing.)

### 1.4 Not this animal (the confusion list the generator falls into)
| looks like | the field marks that betray it | how we avoid it |
|---|---|---|
| African spurred (sulcata) | big conical spurs on the forelegs, flat-topped shell, deeply serrated front marginals, pale sandy colour, 2–3 thigh spurs | negative "sulcata, spikes, spurs on forelegs, serrated shell"; checklist B8.3 |
| Leopard tortoise | very high dome, spotted pattern, no nuchal | negative "leopard pattern, spots"; dome ±0.03 |
| Hermann's tortoise | divided supracaudal, horny tail tip, no thigh spur, yellow-black contrast | checklist B8.2, B8.5 |
| Horsfield's / steppe | four front claws, flat round shell | five front claws in the checklist |
| A box turtle, a pond slider, any water turtle | hinged front, webbed feet, flat shell, red/yellow head stripes | "land tortoise", "elephantine hind feet"; negative "webbed feet, aquatic, stripes" |
| The cartoon tortoise | big round eyes, smile, glossy, a cute face | negative from ART 11.4 + "smile, catchlight, big eyes" |

### 1.5 Sources (public descriptions; read 2026-11-27)
- Turtles of the World (ETI / Naturalis), *Testudo graeca* account: carapace shape, height ratios by
  population, scute counts, supracaudal, forelimb scale rows, thigh tubercle, *ibera* size and its pointed
  scales and short dark claws, plastron, sexual dimorphism —
  https://turtles.linnaeus.naturalis.nl/linnaeus_ng/app/views/species/taxon.php?id=8177
- IUCN/SSC Tortoise and Freshwater Turtle Specialist Group, species accounts of the *T. graeca* complex
  (eastern and western) — https://iucn-tftsg.org/wp-content/uploads/file/Accounts/crm.5.120.eastern.graeca.v1.2023.pdf
- Turkish Journal of Zoology 27(2), morphology of *T. graeca* in south-east Anatolia (conical thigh
  tubercles) — https://journals.tubitak.gov.tr/zoology/vol27/iss2/7/
- Already in the audit's sources: Ewart et al. 2022 (treadmill locomotion of spur-thighed tortoises),
  the self-righting study (walking at 6 cm/s), Hermann's forelimb kinematics — for phase 2.
- The season and appetite facts (§1.3) are general keeper and field knowledge of Mediterranean *Testudo*;
  they must be checked by the native reader of the households (a person in the town who kept one).

---

## 2. The scale drawing

`previews/character/lokum/olcek_cizimi.png`, drawn by `pipeline/_explore/lokum/scale_drawing.py` from the
table below (change both together). Side (walking, head right), top, front, rear, the lantern at 4:1, the
pair beside Lale at 1:10. It is a schematic for proportions and parts, not an illustration.

| Measure | Value | Note |
|---|---|---|
| carapace length (straight) | **0.380 m** | ART 2.2 |
| carapace width | **0.255 m** | 0.67 L |
| carapace height above the plastron's underside | **0.170 m** | 0.45 L; highest point 0.165 m from the rear rim (behind the centre) |
| plastron clearance, walking | **0.035 m** | legs straight under the body; the **dark gap** that says "tortoise" (§5) |
| plastron clearance, settled / asleep | 0 | the shell is lowered onto the ground |
| head | 0.050 wide × 0.065 long × 0.034 high | small for the shell |
| neck, walking | head's back edge 0.06 m beyond the nuchal, level, at 0.07–0.08 m | slow swing ±8° |
| neck, crane (the hint) | 0.11 m beyond the nuchal, head raised 0.05 m | the extended neck *is* the hint (ART 8.4) |
| neck, pulled in | the head behind the nuchal, the forelegs folded across the opening | the scaled forelegs close the door |
| legs | fore at 0.315 m from the rear rim, hind at 0.060 m | fore: 5 claws; hind: 4 claws, columnar |
| tail | ≈ 0.04 m visible, tucked to one side | male, thick |
| thigh spur | one conical tubercle each side, ≈ 10 mm | behind the thigh |
| **lantern** | 0.080 × 0.080 m base; **0.160 m to the top of the ring** | ART 2.2 |
| saddle + felt | 0.100 × 0.090 m leather saddle, 6 mm felt pads | on vertebral 3 (the crown) |
| straps | two girths, 0.020 m wide, 0.070 m apart, over the bridge | §4.2 |
| bell | Ø 0.012 m | on a split ring at the rear girth's end on his right side, at the rim; §4.2 |
| **resulting heights (walking)** | shell top 0.205 m; lantern base 0.211 m; **flame ≈ 0.27 m**; ring top ≈ 0.38 m | the flame at Lale's **shin**, the ring a little above her boot top |
| resulting heights (settled) | shell top 0.170 m; flame ≈ 0.24 m (the flame itself stands up ≈ 1.5 cm taller) | |

**Two consequences for other documents (not mine to change; §11):**
1. `MECHANIC.md` R3.1 / `st_hourlight.h` put his **gameplay flame point at root + 0.45 m walking, + 0.55 m
   settled**, and the table says "sockets are for drawing only", so this is an allowed abstraction. But the
   visible flame is at **≈ 0.27 m walking and ≈ 0.24 m settled: it goes down, not up, when he settles.** The
   pool's light (MECHANIC §4 "a point light at the flame point") must be drawn from the socket, or the pool
   will appear to come from 0.3 m above the lantern.
2. `LALE.md` §8 says "the lantern ring ≈ 0.33 m … his flame point (0.45–0.55 m) at her knee". With the
   canonical dimensions the ring is ≈ 0.38 m and the flame ≈ 0.27 m: **at her shin**. The composition (two
   lights, a line through her hands and face) still holds; the "at her knee" phrase does not.

---

## 3. The individual

### 3.1 The healed chip (canon: "the rear marginal scute on the left chipped by a cart wheel")
- **Where**: the left rear marginals **L9–L10** (counting from the front), at the carapace's widest rear
  curve.
- **What**: a shallow notch ≈ **26 mm wide, 14 mm deep** into the rim, its edge rounded by decades,
  **healed with pale grey new keratin** (`#9A958A`), rough and without growth rings; the seam between L9
  and L10 does not continue through it; a hairline healed crack runs 30 mm up into the pleural above.
- **When it shows**: the animal's left side faces the camera when he walks **screen left**, and from behind
  and above. Walking screen right (his usual direction behind Lale, and the cover), the chip is out of
  sight: it is found, not shown.
- **Never**: a fresh wound, a crack that reads as damage today, resin or a plate, a "battle scar" read.

### 3.2 Palette and values (base colour, sRGB; OKLCh L / C; every dielectric ≤ C 0.065)
| part | hex | L | C | note |
|---|---|---|---|---|
| shell ground (horn-olive) | `#7C6D50` | 0.54 | 0.046 | most of the carapace (v1.1: raised from `#76674A`, L 0.52, which failed the day contrast rule below) |
| worn areolae, crown | `#958662` / polish `#8C7E5E` | 0.62 / 0.60 | 0.054 / 0.049 | the satin crown, roughness 0.55 |
| seams and old blotches | `#3E3528` | 0.34 | 0.025 | fine lines at game size: 1 px |
| plastron | `#9C8E6C` | 0.65 | 0.051 | dark blotches `#3E3528`; abdominals worn paler |
| skin (neck, head) | `#6C6858` | 0.52 | 0.025 | grey-olive |
| leg scales / their edges | `#7A745F` / `#4C4839` | 0.56 / 0.40 | 0.032 / 0.025 | the tile pattern reads by the dark edges |
| claws, beak | `#3E362C` | 0.34 | 0.020 | |
| eye | `#2A221C` | 0.26 | 0.016 | no catchlight at game size (CH-5) |
| healed keratin (the chip) | `#9A958A` | 0.67 | 0.017 | |
| moss film (after rain) | `#5E6A44` | 0.50 | 0.059 | in the rear seams only, two days |
| brass, tarnished | `#6B5A3A` | 0.48 | 0.052 | metal; ART 4.1 allows ≤ 0.10, we stay low |
| brass, the bright ring | `#B39556` | 0.68 | 0.089 | metal; ≈ 3 % of the lantern's area |
| leather harness | `#5A4232` | 0.40 | 0.042 | dark, oiled, edges paler |
| felt pads | `#7E766A` | 0.57 | 0.021 | |
| wax on the felt | `#E2D9C2` | 0.89 | 0.032 | old layers yellowed |

**Roughness (ORM green):** shell 0.75–0.85, the polished crown 0.55, skin 0.80, leg scales 0.70, claws and
beak 0.60, eye 0.35 (wet, but small enough to give no catchlight at game size), plastron 0.80; brass §4.1.

**Day contrast rule:** the shell's ground colour must sit **≥ 0.06 L above the cobbles** (`#5E5B55`, L 0.472)
as base colour (`#7C6D50`: +0.069; the worn crown +0.15), and on the noon frame the **lit crown** must sit
≥ 0.06 L above the lit cobbles beside him (to be measured on the round-1 winner's noon frame; the stand-in
fails it in the shade); **≥ 0.08 L below** a lime-washed wall where he passes in front of one; the seams and
the plastron's shadow carry the rest.

---

## 4. The lantern and the harness

### 4.1 The lantern (a working candle lantern of the 1930s–50s, tinned and brass, re-made by him)
Parts, bottom to top (drawn in the scale drawing at 4:1):
- **base tray** 88 × 88 × 12 mm with a raised lip, **no feet** (it sits in the saddle); the candle socket
  in the middle; the tray holds the candle's own drips.
- **four corner posts** 5 mm square; **four panes** 2 mm glass, 76 × 95 mm. **One pane is a door** (on his
  right side, so Lale opens it from the camera's side when he walks right, and in the cover); its latch
  rubbed bright.
- **one newer pane** (canon: *"Lokum'un camı çatladı, değiştirdim"*, his log, the second-to-last evening):
  **on his left side**: flatter (modern float glass, a clean straight reflection), unscratched, its putty
  line fresh and pale. The three old panes are faintly wavy, have one small bubble each and fine
  scratches, and a greenish edge when seen edge-on.
- **a soot film on the top 18 mm of every pane**, inside; the bottom of the panes clear.
- **the cap**: a four-sided hood, pierced with a ring of round vents, soot inside; a short chimney.
- **the ring** (a bail in two ears on the chimney): **hinged, it lies forward or back and taps the cap when
  he walks** — the lantern's only free part and a sound. **Bright where hands lift it**, dark elsewhere.
- **the candle**: a plain white household candle stub, Ø 20 mm, 20–34 mm tall; the flame is the game's.
  It stands in a **push-fit socket** (a short brass tube soldered to the tray). **Changing it**: the door is
  opened, the old stub is pried out of the socket with a knife point (scratches on the socket's rim, a
  little old wax round it), a new stub is pushed in through the door. Done with the lantern on him or off.
- **The glass is its own material** (`glass` slot). Its tint is the band of his flame's hour (`MECHANIC.md`
  R7.2; `CHARACTERS.md` "Glass bands"), dark when out; the flame stays candle-warm. It is driven, so it can
  never be painted into the brass's texture.
- **Brass**: tarnished to a dark brown-olive everywhere except the ring, the door latch and the four upper
  corners of the cap (handled); **no shine anywhere but those**. Hammer marks on the cap; one dent in the
  tray's lip. Roughness 0.55 tarnished, 0.30 on the bright places.

### 4.2 The harness (how it is strapped so the shell can still roll)
- **A saddle**: a stiff leather plate 100 × 90 mm, its underside lined with **four felt pads** shaped to the
  crown of vertebral 3; the lantern's tray sits in a shallow leather cup on the saddle, held by **two thin
  straps over the tray's lip, each closed by a small brass buckle** on the cup's front and back.
- **How the lantern comes off**: the two small buckles are undone and the lantern is lifted out of the cup
  **by its ring**; it is carried on its own, by the ring, like any candle lantern, and put back the same way.
  **The animal is never lifted by the lantern** (9 kg on a ring and a saddle would hurt him; nobody in the
  family would do it). He is lifted, when he must be, with two hands round the shell's sides at the bridge
  (`CHARACTERS.md`: he rows his legs, then gives up). The ring is bright from these lifts; the two small
  buckles' tongues are bright too.
- **Two girths**, 20 mm oiled leather, 70 mm apart, run from the saddle down both sides **over the bridge**
  (the part of the shell between the fore and hind leg openings) and **under the plastron**; each is
  **buckled under the bridge on his left side**, the brass buckles tucked under the rim's overhang where
  they cannot scrape. No strap crosses a leg opening, the head opening or the tail: he can walk, dig in a
  little, pull in completely, and the shell can rock its 3–5° (phase 2) with the lantern riding on it.
- **Felt**, not leather, on the shell: the shell is never rubbed. **The old wax drips are on the felt pads
  only** — creamy layers down the pads' outer edges where the tray overflowed when the lantern
  was tipped coming out of or going back into its cup, or when he dug in with a full tray; older layers
  yellowed. Never a drop on the scutes (canon; `story2__reviews.md`).
- **The bell**: pea-sized (Ø 12 mm), brass, on a split ring where the **rear girth** meets the rim on his **right** side (the side
  the camera sees when he walks right), hanging 6 mm below the rim: it swings with his steps and rings at
  each right footfall; when he settles it comes to rest against the plastron's edge and goes silent.
  **Silence is the sign that he has settled** (a sound for the audio team: `audio.md` F6).
- **What is never on him**: a collar, a lead, a name tag, a bow, a hat, a shell-cosy, paint, a number.
  The harness is a tool for finding him in the dark, and it looks like one.

### 4.3 What moves (for phase 2; listed so the model is built with these parts separate)
The lantern body rocks on the felt (a stiff spring, ±3°); the ring swings in its ears (a free pendulum,
±25°, taps the cap); the bell swings on its ring (a pendulum, ±30°); the flame leans on stop and turn. In
the rig these are the "lantern chain ×2 and bell" of the brief. The straps are skinned to the shell root and
never move on it.

### 4.4 At night: never "a lit box"
At the game camera (117 px/m at 1080p) the lantern is **9 × 19 px**; its posts (5 mm) are **under one pixel**
and cannot carry the read. So the lantern reads by its **shape** (a pale upright rectangle with a dark
hooded cap and a bright dot of ring on top) and **by what it lights**:
- the pane glow is **capped**: the panes' emission so their pixels sit at L ≈ 0.80–0.85, never clipped, no
  bloom wider than 2 px; the cap and tray stay dark against them;
- the candle's light falls **outward and down** through the panes onto the **crown of the shell** around the
  saddle: a warm crescent on the upper scutes, brightest just below the lantern, falling off toward the
  rim. This crescent is what draws the dome at night. The lantern's own base must not shadow the whole
  crown (the tray is small; the light leaves through the panes' lower edge);
- a **warm pool on the cobbles** around him (MECHANIC's 1.2 m walking pool), against which the **dark
  plastron gap and the legs** stand out: a shell lifted on legs over a lit floor is unmistakably an animal;
- the sky rim (the night's cold light from above-behind) on the dome's top edge and the head.
**The meter** (`lokum_board.py`, `pane_meter`, written into `board.json` for every night frame): max and
p99 OKLab L of the lantern's pixel box, clipped pixels (any channel ≥ 250) inside it and how far clipped
pixels reach beyond it. Pass: max L ≤ 0.85, no clipped pixel, reach ≤ 2 px. The stand-in's night frame
fails: max L 0.998, 38 clipped pixels inside the 9 × 21 px box, reach 0 px (no bloom: the clip is in the
panes themselves).
**A pass** (B10): at game size by night ≥ 4 of 5 blind viewers say "tortoise" unprompted and name the
lantern. **A fail**: any "box", "lamp on the ground", "light", "toy car".

---

## 5. Silhouette and reading at game size

At 117 px/m: carapace **44 × 20 px**, clearance **4 px**, head **6 × 4 px**, legs 4–5 px wide, lantern
9 × 19 px, total height with the ring ≈ 44 px — about a fifth of Lale's 194 px.
The three shapes a stranger would draw from memory:
1. **a half-egg dome**, highest behind the middle, the front edge lifted a little over the neck;
2. **a gap and four short legs** under it (walking), or the dome flat on the ground (settled);
3. **a small head on a neck** reaching forward and level, swinging slowly — or gone (pulled in).
Plus the lantern on the crown: **a pale rectangle with a dark hat and a bright point**.
Silhouette test (filled black, 44 px and 22 px, side view, walking and settled, on a mid wall and on the
night street): the head-and-neck separated from the dome by a notch; the plastron gap open in walking; the
lantern separated from the dome by the saddle's dark line; the dome's highest point behind the middle.

---

## 6. His states

He has no emotional arc: he is an animal. The states are **temperature and time of day**, true to §1.3.
| state | when | what shows | what never shows |
|---|---|---|---|
| **cold morning** | before the sun reaches him (Saatli mornings, more so after 31 Oct) | the head half out, lids half shut, the neck short; the shell sits low (clearance 2.5 cm); he stops in the first patch of sun and basks before he follows; slower blinks (0.7 s) | shivering, misery, a "sad" face |
| **warm (noon, afternoon)** | after basking | neck long, head level and higher, more looking round, a steadier rhythm; the bask clip on warm stone | playfulness |
| **evening** | after sunset | as warm, but he heads for his places (the brass discs) and settles sooner; the lantern lit, the flame stands up when he settles | a "bedtime" act |
| **cold / wet (November)** | rain days; the last week before the kırkı | moss film in the rear seams (two days); tries to dig in at the edge of paths (clip); pulls in sooner, hisses more readily; refuses food | a blanket, a cosy, being carried in view to "help" him (QUALITY_BAR §0c: he is never carried; the basket is the pack, off screen) |
| **settled** | on a disc, sent and arrived | the shell lowered onto the ground, legs folded in, then the flame stands up a moment later (canon) | anything on his shell that shows knowledge (MECHANIC §5) |
| **asleep in his basket** | at night by the cot | pulled in, the head just behind the nuchal, the candle as she left it (SAATLI R21) | a face in the basket rim |
| **the scarf** | canon: "the scarf goes round Lokum's forelegs — the only time the red travels" | if the story keeps it (§11): her scarf laid loosely over his forelegs and the front of the shell as he sleeps, never tied, never worn walking | dressing him |

---

## 7. What he never does (binding)
Perform; look into the lens; react to the player; show an expression (no smile line, no frown, no knowing
look); wiggle, wag, dance, hurry comically, bounce; peek out of a bag or over a basket rim; ride on her
shoulder or head; guide her; be dressed (§4.2); be carried in view during play (§0c); be cute; eat or
disturb anything a puzzle reads (flowers, laundry, pots); know anything ahead of time. He follows; he
stops dead to look at things; he turns his whole body to look (`CHARACTERS.md`); he settles.

---

## 8. The model: what the generator makes, what we make, how we choose

### 8.1 Asked of the generator
The **animal only**, standing on four straight legs, plastron clear of the ground, the head out, level and
low (not raised on an upright neck: the eval's "stands like a person" fault), mouth closed, in the
real-animal vocabulary of `ART_DIRECTION.md` §11.2 and §1 of this document; and, separately, **the lantern's
brass body with empty pane openings** (no glass, no candle, no ring if it fuses), as one fallback.
**Never asked**: the lantern on the shell, a strap, a harness, a bell, a candle, a flame, wax, moss, the chip
(the generator would make a wound): these are ours.

### 8.2 Made by us (code, in `pipeline/_explore/lokum/` and then a cozykit recipe)
The saddle, felt pads, two girths and buckles, the bell and its ring, the lantern's glass panes (`glass`
slot, one newer), the candle and its socket, the bail ring (separate, hinged), the wax on the felt; the
chip (a boolean notch + a healed-keratin texture patch), the moss mask; a re-grade of whatever the
generator gives into §3.2 and the roughness of §3.2.

### 8.3 The round (`pipeline/_explore/lokum/lokum_round1.json`; PC brief `docs/handoff/briefs/lokum_pc_round.md`)
Three text-to-model variants (HD, detailed texture, face limit 36,000 = creature budget 40k − 10 %):
- **A "field guide"** — the anatomy in plain real-animal words, without the species name.
- **B "named species"** — the same, with the scientific name and the field marks in naturalist vocabulary.
- **C "old male"** — the wear first: the faded, flat, worn shell of a very old animal; darker and more
  uniform; the flared, blunt rear rim.
Plus **one lantern body** (fallback), and **one image route** (`from_image`): multiview from our own
rendered proxy of the scale drawing, to run only when its three input pictures exist (the eval found the
image route steers proportions far better than text; the proxy is not built tonight).

### 8.4 Choosing (the B8 checklist; each line pass / fail, on our board in our light)
| # | check | pass |
|---|---|---|
| B8.1 | dome height / carapace length | 0.42–0.48; highest point behind the middle; sides falling, not vertical |
| B8.2 | supracaudal | single, undivided |
| B8.3 | forelimb front faces | large flat overlapping scales lying like tiles; **no studs, cones or spikes** standing off the skin |
| B8.4 | claws | five front, four hind; short, dark, blunt |
| B8.5 | thigh spur | one small conical tubercle each side (if missing: add by code; not a fail by itself) |
| B8.6 | head | small (≤ 0.055 m wide at 0.38 m), blunt beak, dark eye, no white, no smile, no catchlight |
| B8.7 | shell surface | flat worn scutes, areolae smooth, faded growth rings; no pyramids, no lumps |
| B8.8 | roughness | median ≥ 0.65 after ingest (the generator's map may be re-scaled; a glossy *shape* cannot be fixed) |
| B8.9 | colour | ≥ 98 % of base-colour texels ≤ C 0.065 after re-grade; hue horn-olive, not orange (meter: `measure_standin.py`, `b8_9_chroma`) |
| B8.10 | scale | 0.380 m carapace; width 0.24–0.27 m |
| B8.11 | stance | plastron clear of the ground on straight legs; head level, not raised high |
| B8.12 | wear marks ours | chip at L9–L10, moss mask, wear map applied (by us) |
| B8.13 | blind read | at board size a viewer with no context names "tortoise" and a species group ("land tortoise", "Greek/spur-thighed", "Mediterranean") |
Rank: B8.3, B8.1, B8.6, B8.7 cannot be fixed after generation (shape); B8.8, B8.9 can (maps). A variant
that fails any shape line is out, however good it looks.

### 8.5 Gates
G0 the generator's preview (one figure, no props fused, no studs); G1 our board (this checklist + §4.4 at
game size day and night, with the pane meter + the cover-blocking frame); G2 blind viewers (B8.13 and B10,
five neutral viewers started by the director: `previews/character/lokum/BLIND_PROTOCOL.md`); then phase 2 (rig and gait); G5 the engine frame from
the PC helper. Nothing goes to the owner before G2 (CH-7).

---

## 9. For phase 2 (constraints the model must allow; no design of the motion here)
- The head and the forelegs must be **separable from the shell's rim** (no skin fused into the marginals),
  so the retract channel can pull them in behind the nuchal; the forelegs fold across the opening.
- The plastron must exist as a surface (a model with legs fused into a slab under the shell cannot walk
  with a gap).
- The speed question (A10) stays with the design lead: at 0.38 m an honest stride (≈ 0.12–0.15 m) at
  0.6 m/s is 4–5 strides a second, a scurry. Phase 2 renders 0.3 / 0.45 / 0.6 m/s strips and hands the
  choice over. Nothing in this document assumes an answer.

---

## 10. What the stand-in taught tonight

Filled from the board `previews/character/lokum/standin_tripo3/board.jpg` and its parts (made by
`pipeline/_explore/lokum/lokum_board.py`; numbers from `standin_cmn_tortoise.json`,
`standin_cmn_lokum_lantern.json`). The checklist line by line is `pipeline/_explore/lokum/standin_b8.json`
(printed on the board): **7 FAIL, 1 PASS (stance), 3 not legible, 1 not applicable (our marks), 1 open
(the blind read)** for the tortoise; the lantern fails both static B11 lines; B10 is open. Every number on it
comes from a checked-in tool: shape from `shell_numbers.py` (dome 0.537, clearance **0.038 m** at 0.38 m),
maps from `measure_standin.py` (roughness median 0.38; **28.2 %** of base-colour texels above C 0.065;
lantern base map median L 0.685, C 0.096, roughness 0.36), the panes from `pane_meter`. The lessons, in order of weight:
1. **The species is wrong where it cannot be fixed**: the foreleg studs (B8.3), the box-like dome (B8.1),
   the lumpy scutes (B8.7) and the head (B8.6) are geometry. A re-grade fixes only gloss and colour (B8.8,
   B8.9). So the stand-in is a stand-in for phase 2's rig tests only, never a candidate.
2. **Stance is the generator's one good habit**: four straight legs and a plastron gap (0.038 m at scale,
   `shell_numbers.py`).
   Keep "standing on four straight legs, shell lifted clear of the ground" in every prompt.
3. **At game size by day** the shell reads as "a shell with legs and a head" once it is at its true 0.38 m;
   the bright gold lantern is the loudest thing on him, louder than the dome.
4. **At game size by night**, with the stand-in lantern and our capped pane glow (1.5), the shell is nearly
   black and the lit lantern is a small bright upright rectangle: the dome is drawn only by a faint rim. This is
   the KF1 "box" in the making; §4.4's rules (light falling out of the panes' lower edge onto the crown, the
   warm pool under the gap) are not yet met by any model and must be tested on the round-1 winner.
5. **Two pipeline faults found and fixed in our copy**: the studio scales the tortoise by its total length
   (head included: carapace ≈ 0.32 m) and places the lantern's root, not its base, on the crown; and a new
   light's world matrix must be updated before it is re-parented (our first renders had the candle on the
   ground under the plastron). Neither fix touches the studio's files (§11.5).
6. **The cover, blocked** (`--only cover`; night, the draft Lale in the studio's kneel `p8_diz_cokme`
   without the studio's tortoise, the stand-in at 0.38 m side-on facing right, the lantern not yet lit, a
   lit match, the game camera at 1080p and a 3× crop). What it shows: (a) the kneel does not hold on the
   draft model (foot IK 18–19 cm off: a lunge, not a kneel); (b) the match sits **0.36 m above the lantern
   top**, and he had to be pushed 0.30 m right to clear her front foot: the pose was made for a taller,
   nearer lantern; (c) at game size, lit only by a match, he is a dark lump at her foot: the cover is a film
   still (`pipeline/character/key.py`), not a game-camera frame, and at the game camera it needs the candle
   caught (the two lights) to read. Its blind read is part of G2.

---

## 11. Open, for the director
1. **Flame point.** Gameplay +0.45 / +0.55 m vs the visible flame +0.27 / +0.24 m (§2). Recommend: keep the
   gameplay numbers if the seams were proven with them, and make the pool's *light* come from the socket;
   or lower the gameplay points to the socket and re-run the seam checks (V28, V30). The core owner decides.
2. **`LALE.md` §8**: "flame point at her knee" → "at her shin" (ring 0.38 m).
3. **The scarf moment** was written for the cold chapters of the journey; Saatli has none. A cold November
   night of the kırk gün would carry it (after the clocks go back). The story team decides; §6 is ready.
4. **Winter sleep** (§1.3): on 14 November a real Lokum is at the edge of it. The story may use this (he
   digs into the garden bed after the kırkı, and the year closes) or ignore it; it must not contradict it
   (no lively Lokum on a frosty morning).
5. **The studio's tortoise scale** (`pipeline/character/stage.py`, `tortoise_with_lantern`) scales the model
   by its total length including the head: Lokum is ≈ 16 % small on every board made so far, and the
   lantern sits sunk into the shell (its root is placed at the crown, not its base). Not my file: the
   studio's owner to fix (copy `lokum_board.py`'s `load_tortoise` and `load_lantern`).
6. **The cover's facing — decided: screen right** (v1.1; the door is on his right side, toward her and the
   camera). The chip is not in the cover. If the director wants the chip in the cover instead, the door must
   move to his left side and §4.1, §4.2 (bell), the scale drawing and the cover text all change together.
7. **Canon text that contradicts this document** (not mine to change; the owners of those files):
   - `CHARACTERS.md` line 126, "honey and olive" → "**dull horn-olive** with dark seams" (honey reads orange
     and breaks the chroma ceiling, §3.2).
   - `CHARACTERS.md` line 129, "heavily scaled forelegs with the thick spurred scales of the species" →
     "forelegs covered in **large flat overlapping scales, like roof tiles**; a small horn tubercle behind
     each thigh" (the "spurred scales" wording is the sulcata's, §1.4).
   - `CHARACTERS.md` line 145, "Lale carries him more, in his basket" → "he is **slower and settles sooner**;
     between places he rides in his basket off screen, never carried in view during play" (QUALITY_BAR §0c).
   - `LALE.md` 2.22, the basket "carried on her left forearm when Lokum rides" → keep the object, add "**off
     screen or in a cut only** (stairs, between places); never in play (QUALITY_BAR §0c)".
   - `LALE.md` line 239, "Lokum's lantern from below at 0.5 m (hem, chin)" → "from below at **≈ 0.27 m**
     (boots, hem, the underside of the hands; the chin only when she bends to him)".
   - `LALE.md` §8, "flame point at her knee" → "at her shin" (item 2).
8. **The cover pose vs the flame height** (§10.6). With the canonical lantern the wick is at ≈ 0.27 m; the
   studio's kneel `p8_diz_cokme` holds the match ≈ 0.36 m above the lantern top. `LALE.md`'s cover asks for
   a straight vertical back *and* a match 0.08 m from the door: at 0.27 m both cannot hold. Either she
   inclines from the hips and lowers the right forearm below the left knee (my recommendation: the nurse
   bending to a patient's bed), or the lantern is lifted out of its cup and set on the cobbles to be lit
   (§4.2 allows it). The character studio and the director decide; the cover-blocking frame re-runs it.
