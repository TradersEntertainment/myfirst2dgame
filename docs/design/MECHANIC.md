# Işığın Saati / The Hour in the Light — mechanic

Status: **final, binding** (2026-11-27), revised after three stress tests (softlock, feasibility,
player). Overrides older text in `GAME_BIBLE.md` where they differ. **Amended the same night for the
action layer** (`ACTION.md`, binding after its own stress test): each changed rule is marked
*[action, 2026-11-27]*; the list is `ACTION.md` §4.3. Story, tone and look:
`DIRECTION_V2.md` (binding). Companions: `CHAPTERS_V2.md` (the v1 puzzles), `CORE_DELTA.md`
(what to build, the validator, the readability test). Record of the contest: `contest/`.

> **Ateş, yakıldığı saati unutmaz.** — Fire does not forget the hour it was lit.
> (The contest's line, *Her alev, yakıldığı saati hatırlar*, said so that it stays true when a
> flame is passed on.)

The sky keeps the chapter's hour, and Lale turns it with the astrolabe as before. A flame keeps an
hour of its own, and whatever its light touches lives by that hour.

*Gloss:* a flame lit from another flame is the same fire carried on, so it keeps the hour its
fire was first struck; a match makes new fire; a flame lit through a lens was struck by that
hour's own sun. A taper lit at 05:17 from Grandpa's lantern carries 18:47: its fire was struck
that evening.

---

## 1. The rules

Numbered so that tests and data can cite them (`R5.2`). "Sky hour" is the chapter's `hour`.
"Of the place" means an object authored `of_place: true`.

### R1. Flames
1.1 A **flame** is a lit thing that can light another flame. In v1: Lokum's candle, a taper
    (`mum`), the lamplighter's pole, and props with a `flame` block (oil and gas lamps, stone
    lanterns, the lighthouse lamp, the finale's festival lamps, Grandpa's lantern,
    the keeper's lantern). Embers, incense, coals, fires behind an oven door or a grate, electric
    lamps, windows, the sun, the moon and the aurora are not flames: they carry no hour and light
    nothing. **Every visible open flame in a chapter is a flame prop** (validator V16): the rule
    is never visibly false.
    *[action, 2026-11-27]* The lamplighter's pole is **grandfather's**: Lale finds it in P3 on his
    bench, hoodless, and finishes the hood; from then on it is hers for the whole game. The IX
    lamplighter no longer lends his pole.
1.2 Every lit flame stores one **hour** `h ∈ [0, 24)`. It never changes while the flame burns:
    time passing, turning the sky, wind and water do not touch it.
1.3 A flame is **kindled** in exactly one of three ways:
    (a) **struck fresh** with a match: it takes the sky hour of that moment;
    (b) **from another flame**: it takes that flame's hour (R2);
    (c) **through a lens**: it takes the lens's hour (R8).
1.4 Kindling a burning flame replaces its hour (**rekindling**). *[action, 2026-11-27]* **A flame
    that takes an hour in a meeting is kindled on that step: it becomes the youngest flame in
    play.** (Copy and paste with the pole depend on it: `ACTION.md` A6.1.)
1.5 A flame goes out only when: the player puts it out (R10); a hand flame leaves Lale's hand
    (put back, swapped for another item, or **spent** lighting an ember, after which the taper
    returns to its bundle); the chapter ends; or a script says so; *[action, 2026-11-27]* or a
    karaltı closes over the pole's open evening-side flame (`ACTION.md` A11.5). Lamps, Lokum and
    fixed flames are never touched by a karaltı. Nothing goes out by itself.
1.6 A **fixed flame** never takes another hour and cannot be put out, except where its data
    allows it once (`snuff_if`). v1 has two: **Grandpa's lantern** over the workshop door in
    Saatli (18:47, lit at sunset on his last evening; the finale's last act is putting it out)
    and **the keeper's lantern** on the pier in Kuzey (20:00, lit every evening for a boat).
    *[action, 2026-11-27]* **Grandfather's lantern, one rule.** Until `lamps_ok` it is a port: a
    capped pole or a taper takes 18:47 from it; it takes from no one; it is never planted on or
    hooked. Once `lamps_ok` latches, and only then, the strike button held at it is the
    cup-and-breathe: while held Lale cups her hands and breathes in; **letting go after at least
    1.2 s is the breath out that blows it out** (sooner, the flame leans and stands back up).

### R2. When two flames meet: the younger gives
2.1 Flames meet when Lale uses a held taper or pole on Lokum or on a flame prop, or when Lokum
    reaches a prop's wick (companion interactable). *[action, 2026-11-27]* With the pole, "uses"
    is a **sweep** of a flame's port (standing, running or in the air) or the dip of the wick to
    Lokum; **a pole meeting resolves on the step the sweep connects** (`ACTION.md` A2).
2.2 If one of the two is unlit, it **takes** the other's hour. If both burn, the one **kindled
    more recently gives** its hour to the other ("genç alev verir"). A fixed flame never takes.
    The giving flame blooms first, so the direction is visible. *[action, 2026-11-27]* It blooms
    **on the contact step**; the pole's collar takes its new band on the same step; for 2 s
    afterwards the two flames' glass and motes breathe together.
2.3 Matches and lenses kindle only Lokum's candle. Every other flame gets its hour from him,
    from a fixed flame, or from a flame that got it from them. Lokum is the hearth.

### R3. Reach (the pool)
3.1 A lit flame lays its hour on everything of the place within a sphere of radius **reach**
    around its **flame point**: its **pool** (`ışık havuzu`).

| Flame | Reach | Flame point (gameplay; sockets are for drawing only) |
|---|---|---|
| Lokum, **walking** (following, in the pack, on a hint walk: see 3.3) | **1.2 m** (`kısık alev`) | root + 0.45 m up |
| Lokum, **settled** (sent and arrived, riding a ride, asleep) | **3.0 m** (`açık alev`) | root + 0.55 m up |
| Taper in Lale's hand | 0.8 m | Lale's root + 0.25 m facing + 1.0 m up |
| Lamplighter's pole | 0 while carried (a hooded wick); it only carries | tip, when raised to a lamp |
| Lamps, lanterns | authored: 1.5 m default, 2.5 m house and street lamps, 4.0 m festival lamps | authored |
| Balloon burner | 0: light only | — |
| *[action, 2026-11-27]* Pole **planted and held at a socket** | 1.5 m, grows over 48 steps, shuts in 12 on release | socket + 1.9 m up |

*[action, 2026-11-27]* **Hand flames and the free body.** A hand flame (the taper; the pole tip at a
meeting) counts in the hour field only while Lale is grounded on standable ground. In the air the
taper's flame streams back to a bead (as on a hint walk, R3.3), so what is seen is still what counts.

3.2 Settling grows Lokum's reach 1.2 → 3.0 m in 0.8 s (`out_back`); getting up shrinks it in
    0.5 s. Gameplay uses the animated value: what is seen is what counts.
3.3 On a **hint walk** (R11.3) Lokum's flame dips to a bead and his pool counts for nothing.
3.4 **Anchor.** Each object of the place is tested at one point: a prop's base or authored
    `hour_anchor`; an actor's **home spot** (not where it walks), at chest height for people.
3.5 **Hysteresis.** An anchor enters a pool at distance ≤ reach and leaves at > reach + 0.3 m.
3.6 *[action, 2026-11-27, new]* **Wrapped lamps.** A karaltı may wrap only its own owner's door
    lamp, and only while that lamp burns a morning-side hour (R7.5). A wrapped lamp keeps burning
    and keeps its hour, but its pool counts for nothing while it is wrapped.

### R4. What stops hour-light
4.1 **Rooms.** Hour-light reaches an anchor only in the flame's own room (everything outside all
    rooms is one room, outdoors). Light never passes a portal. Walls cost nothing to author.
4.2 **Lale's body** (a 0.45 × 1.25 m box) blocks hour-light only for objects authored
    `lale_shade: true`, never the flame in her own hand, and such objects may never be read by
    progress (validator error). It is a secret toy.
4.3 Nothing else blocks hour-light in v1: not props, not Lokum, not fog.

### R5. Which hour an object lives by
5.1 Collect every pool that reaches the anchor (and in XII the beam, R9). None: the object
    lives by the **sky hour**.
5.2 A pool whose hour is within 0.25 h of the sky hour is **quiet** (`sessiz havuz`).
    **A non-quiet pool beats a quiet one**; among equals the **nearest** flame wins, and an
    object changes flame only when another is 0.25 m nearer. Exact ties: authored order.
5.3 That hour is the object's **local hour** (`yerel saat`). Hours never mix in v1.

### R6. What an hour changes, and what it never does
6.1 **Opt-in.** Only objects authored `of_place` follow a local hour. The sky, sun, moon, fog
    volume, clouds, aurora, global wind and ambience, the tide and the sea are always the sky's,
    everywhere. **The sea never parts.**
6.2 Never touched by any hour: Lale, Lokum, items, slots, latches, the astrolabe, the sun
    direction used by shadow and beam puzzles, lens catching. *[action, 2026-11-27]* Strike points
    and routine fixtures never touch Lale's body; **no hour changes any collision in v1.**
6.3 An object's look and routine are a function of its local hour (`by: "here"`, `clock: "here"`).
6.4 **Only light is added.** A pool never makes darkness: a Noon pool at night hangs laundry out
    and closes night flowers; it does not paint daylight on walls.
6.5 **Actors** read the hour at their home spot and react after it has held 0.5 s. A cat sent to
    supper by a pool at her pot stays at supper while her pot is lit, wherever she walks: no
    creature is herded by a pool's edge or frozen mid-stride.
6.5a *[action, 2026-11-27, new]* **Karaltılar are the one exception.** They are not of the place:
    a karaltı reads the hour at its own position every step, and a non-quiet morning-side pool
    (R7.5) is a wall to it (it stops at the first edge across its path, reach + 0.3 m). Its
    unveiling and calming are `ACTION.md` A11. Everything else keeps R6.5.
6.6 **Bindings smooth their output** (0.6 s) and never sweep through the hours between. Clock
    hands are the exception: they jump (`interp: step`) with a 0.15 s tick-blink.
6.7 **Things that count time** (`per: "sky_forward"`, e.g. the X incense ember) advance only
    while the sky is turned forward and only while they live by the sky's hour. In any flame's
    light they hold still; a lens never makes them jump.
6.8 **Results latch** through triggers. Moving or changing a light afterwards changes looks and
    routines, never progress.
6.9 **Rail gates** that read a local hour are tested only on entry. Nobody is ever stranded.
    *[action, 2026-11-27]* Lale moves freely in **one play plane per space**; depth changes only
    through portals (doors, stair transitions). An hour gate on a portal is tested on entry.
    Lokum and people keep rails, Lokum's generated from the ground collision.

### R7. What an hour looks and sounds like
7.1 Seven **bands**. A band names a flame's colour, how its motes drift and its hour voice.

| Band | Hours | Colour | Mote drift | Hour voice |
|---|---|---|---|---|
| 0 gece / night | 23:00–04:00 | aurora green `#8AFFC8` (Midnight lens) | sparse, hanging almost still | night hush + far nightjar (new) |
| 1 tan öncesi / before dawn | 04:00–05:45 | lavender `#B4A8F0` | slow, settling | `amb_pro_town_hush` |
| 2 şafak / dawn | 05:45–08:30 | rose-pink `#FFA8B8` (Dawn lens) | rising slowly | `amb_kap_dawn_chorus` |
| 3 gündüz / day | 08:30–15:30 | white-gold `#FFF2B0` (Noon lens) | dense, shimmering in place | `amb_nil_palms_insects` |
| 4 akşamüstü / sunset | 15:30–19:30 | honey-amber `#FFB347` | long, sideways | swallows + far gulls (new) |
| 5 mavi saat / blue hour | 19:30–21:00 | blue `#7EA2FF` (Blue Hour lens) | slow spirals | `amb_prg_evening_city` |
| 6 akşam / evening | 21:00–23:00 | vermilion `#FF5E3A` (Evening lens) | sinking | crickets + far tea glasses (new) |

7.2 **Glass.** The candle flame stays candle-warm; the glass around it (Lokum's panes, a lamp's
    chimney, a stone lantern's paper, a taper's paper collar, the pole's hood) always shows the
    band of the flame's hour. It is the flame's label.
7.3 **Motes** (`zerreler`) and the hour voice belong to non-quiet pools only. Motes are dust
    turning in the light, not sparkles, scattered through the pool and thinning to nothing at its
    reach: **no ring, no edge**. They burn at full
    strength only where at least one object of the place is inside ("the glints gather where
    something answers"), faintly otherwise.
7.4 The full cue stack and its day and night tuning: §4.
7.5 *[action, 2026-11-27, new]* **The two sides.** Bands 1–3 (before dawn, dawn, day) are the
    **morning side**; bands 0 and 4–6 (night, sunset, blue hour, evening) are the **evening side**.
    Used by karaltılar (R3.6, R6.5a) and reunions. The seam rule built on it stays unsigned (R12).

### R8. Lenses
8.1 **Şafak / Dawn 06:05 · Öğle / Noon 12:00 · Mavi Saat / Blue Hour 20:00 · Akşam / Evening
    22:00 · Gece Yarısı / Midnight 00:00.** Each lens is the caught first light of its place, a
    burning-glass of that hour.
8.2 A lens only kindles Lokum's candle with its hour. It is never placed, never makes a pool by
    itself and never runs out.
8.3 Each chapter's arc leaves out an hour the place still needs; a lens caught earlier brings it.
    A puzzle may need only lenses caught earlier on the journey (validator V9).

### R9. Beams (XII only)
9.1 The lighthouse beam carries its lamp's hour. An anchor is in the beam's light when it lies
    within `half_width + spread · d` of a drawn segment, measured **in the beam's own plane**
    (x/z), with segments extended to the far edge of the target they hit. A beam target counts
    as lit exactly when the beam evaluator hits it.
9.2 A point pool beats the beam.

### R10. Inputs (no new verb)

| What | Keyboard | Gamepad | When |
|---|---|---|---|
| Raise the astrolabe (hold) | Tab | LT | owned (chapter I on) |
| Turn the sky | A / D, wheel | stick ←/→, LB / RB | raised |
| Choose the kindling light: **Gök** (sky) or an owned lens | W / S | stick ↑/↓, D-pad | raised; resets to Gök on each raise |
| **Kindle Lokum** (kneel, strike or lens) | E (tap) at Lokum | X (tap) | Lokum within 2 m or in the pack. Astrolabe raised: the chosen light. Lowered, empty hands: a match. Works with an item in hand; it stays lit and held |
| Flames meet (R2) | E at Lokum or a lamp | X | holding a taper or the pole, astrolabe lowered |
| Put a flame out | E (hold 0.6 s) | X (hold) | at Lokum or a lamp: blow or snuff it; nothing in focus: pinch the taper or the pole's wick |
| Lokum: come / go to a paw mark | Q | Y | unchanged; never kindles, never sends while the astrolabe is raised |

Tap and hold are told apart **on release** (under 0.6 s = tap). If Lokum is farther than 2 m,
the kindle prompt does not appear; Q calls him. Nothing is ever pending. There is no slot to
fill and no "hold" mode: holding an hour is *turn the sky to it, kindle, turn the sky away*.

*[action, 2026-11-27]* **Inputs with the pole** (full table: `ACTION.md` §2.2). Strike = gamepad X,
keyboard J or the left mouse button: sweep, plant, vault, socket, and the meeting at Lokum (the dip).
**Cap** = LB, K or the right mouse button (F also), a tap. **Put out** = the cap button **held 0.6 s**
standing within 1.2 m of a lamp or Lokum (the strike button never puts out). **Hands** (pick up,
open, push) = B / E; E on the keyboard keeps every standing fire act of the table above. Book = N.
Pole meetings resolve **on press**; tap-or-hold-on-release is kept only for E and taper acts. The
astrolabe and kindling need Lale **grounded and slower than 0.5 m/s**.

### R11. Lokum
11.1 His candle is a flame like any other. Each chapter's data sets it at the start: out, or
     struck at the start hour.
11.2 He always answers *come*.
11.3 **Hints, as animal behaviour, never as knowledge.** Always: he looks at the current
     target. After 20 s without progress near it: he cranes toward it. After 45 s, **only while
     he is following**: the hint walk, he plods to stand beside the target with his flame dipped
     to a bead (R3.3), stays 5 s, and walks back. When Lale raises the astrolabe near the target
     afterwards, the needed lens socket pulses, or a notch glows on the arc at the needed sky
     hour (the instrument, not the animal). Grandpa's notebook page for the place shows his
     sketch with a small lantern painted in the needed band. Nothing previews an answer.

### R12–R15 *[action, 2026-11-27, new]*
- **R12 Seams — placeholder, not signed.** Where a non-quiet morning-side pool and a non-quiet
  evening-side pool both reach, the overlap is a seam; hours still never mix; a seam matters only to
  karaltılar and reunions. Nothing seam-dependent is built before this rule is signed (PREMISE_V3 §7).
- **R13 Strike points** (`ACTION.md` A9): authored per asset; routine fixtures exist only in the
  states their local hour gives them and read it only from settled sources; never collide with Lale;
  never feed a trigger.
- **R14 The living** (`ACTION.md` A10): never struck; the check-swing; no strike point within 1.5 m of
  an occupied window; people are soft obstacles.
- **R15 Sockets** (`ACTION.md` A12): a pole planted and held at a socket is a 1.5 m pool (R3.1); its
  release moves only light; sockets are deliveries for V7/V14.

---

## 2. Feel

### 2.1 What the astrolabe shows (core-drawn UI)
The thin brass arc with the sun or moon (the **sky hand**) as before, inside a faint full
**rim ring**: 24 hours as a circle, the chapter's arc its only bright part, the twelve lens
sockets at their hours (06:05, 08, 10, 12, 14, 16, 18, 19, 20, 22, 23, 00), owned ones glowing in
their band. No numbers.
- **Lokum's flame glyph** sits on the ring at his flame's hour in its band, hollow when out.
  When Lale turns, the sky hand moves and the glyph stays: *the flame keeps its hour*, drawn.
- **Selector:** a brass ring around the sky hand or one owned socket; a ↑/↓ glyph until first
  used in a chapter that offers a lens.
- **Prompt** over Lokum within 2 m: the Interact glyph with a match, or a tiny lens in its colour.

### 2.2 The kindling beat (≈ 1.4 s; Lale's input locked, the sky stops)
| t (s) | Lale | Lokum | Sound |
|---|---|---|---|
| 0.00 | kneels with her free hand (a held item stays in the other) | lifts his head | wooden knee-tap |
| 0.30 | strikes a match, or the lens slides out and catches the light (0.4 s) | slow blink | match strike, or the lens's glass note (Dawn C6, Noon D6, Blue Hour E6, Evening G6, Midnight A6) |
| 0.70 | holds the flame to the wick | the old flame shrinks to a bead | candle catch |
| 1.10 | stands; the lens slides home | the flame **blooms** (1 → 0.3 → 1.25 → 1), the glass takes the band | glass shimmer at the band's pitch |
| 1.10–1.70 | — | motes ripple out in the new colour and drift; things inside answer after their dwell | old hour voice out (0.4 s), new in (1.2 s) |

Blowing out: Lale cups her hands (0.5 s), a tiny smoke curl, the glass goes dark, the motes
drift inward and vanish. Flames meeting: the giving flame blooms, the taking wick catches with a
`fwip` (taper) or `fwump` (lamp); a lamp's pool grows from the flame in 0.8 s so things answer in
order of distance: the hour visibly spreads. A refused flame (`catch_if`): the wick spits, a
wooden tock, and the lamp's own small dial or sign shows the hour it takes. No picture bubbles.

### 2.3 Pools arriving and leaving
Lokum settles with a low wooden thump; the flame stands up (0.4 s) and the pool blooms. He gets
up, stretches his neck, the flame lowers, the pool shrinks and follows him at ≈ 0.6 m/s; things
behind him return to the sky's hour after their dwell.

---

## 3. The lenses as portable hours

| Lens | Hour | Caught in | What visibly happens in its light (each place's objects carry their own hour table) |
|---|---|---|---|
| **Şafak / Dawn** | 06:05 | I Kapadokya | early workers start (the shaduf farmer, a baker kneading); morning glories (sabah sefası) open; frost; breakfast smoke; pink sea-smoke thickens over cold water |
| **Öğle / Noon** | 12:00 | IV Nil | laundry out; windows open with people at work; cats sprawl; snow slumps and shows what it hid; fog clears; gas valves stay shut |
| **Mavi Saat / Blue Hour** | 20:00 | IX Prag | homecoming: boats turn for the pier; people come to their windows; gas valves open; pigeons and swallows roost |
| **Akşam / Evening** | 22:00 | X Japonya | bedtime: windows go dark, halls close, cats curl up |
| **Gece Yarısı / Midnight** | 00:00 | XII Kuzey | the town sleeps deep; hedgehogs come out; night flowers glow open; used in the finale |

---

## 4. The cue stack: how a stranger reads "it is another hour in that light"

Ranked; each layer must work if the ones below it fail. **Layer 1 decides every puzzle; by day
it is the only layer counted.**

1. **State changes.** Every pool that matters holds at least two big, familiar routine changes
   readable at 16 m. Authoring rules: (a) **the same kit inside and outside the pool** in the
   same shot (identical houses, the same flowers, the same cat), so the cue is a comparison;
   (b) by day, at least two of the changes are **silhouettes that do not depend on brightness**
   (a person's or animal's pose, a big cloth, a shutter); (c) hero clocks carry a **24 h sun/moon
   aperture** (a painted disc: sun rising, sun high, sun sinking into the sea, moon), so a clock
   says *which* hour, not just "a different one"; (d) cues must be unambiguous about morning
   versus evening (swallows, tea at a window, stools coming down mean evening; open flowers alone
   do not).
2. **Motes** (R7.3): dust turning in the light, in the band's colour and drift (deterministic
   phases). By day they grow to 8–10 cm and are bright enough
   to beat sunlit ground (a scene value of at least 8; `CORE_DELTA.md` §4), blended in by
   `smoothstep(4, 8, sun_lux)`, never stepped.
3. **The flame's light.** A point light at the flame point: 70 % band colour over candle warm,
   attenuation `reach × 1.5`. At night it paints the pool; by day it is invisible. At most three
   pool lights cast shadows per camera zone (a settled Lokum and the two prop flames nearest the
   frame centre); walking Lokum and hand flames never do.
4. **The hour voice** (R7.1), its gain computed by the core from Lale's distance to the pool
   along the path. Walking through a pool walks her into another hour's sound. This is also the
   cue for players who see colour poorly, together with the band's mote drift.
5. **The glass** (R7.2): names a flame's hour before its pool has done anything.
6. **Optional dressing, never decisive, fail soft:** a flat additive ground glow under non-quiet
   pools whose falloff ends at 0.7 × reach (never darkens). A "little sun" spot light in night
   chapters is **not built** unless the readability test's experimental frame shows it earns
   its cost (`CORE_DELTA.md` §6).

"Glints, not a globe": no dome, no sphere, no wall, no ring at the reach, no hard edge.

---

## 5. Lokum

Lokum is the hearth. Every flame Lale carries starts at his candle or at a fixed flame; matches
and lenses light only him.
- **Slow (≈ 0.6 m/s):** the pool arrives where he arrives. Sending him is planning; watching the
  flame stand up when he settles is the payoff.
- **Two flames:** a following Lokum is a small 1.2 m pool, so he does not spoil sky puzzles
  behind Lale; a settled Lokum is a full 3 m pool.
- **Low gaps and lifts:** he takes an hour where Lale cannot (the cupboard gap, the temple
  cat-gap, the lighthouse hoist).
- **Weight:** paw marks make settling do two jobs (the Nil leak *and* dawn for the farmer).

He never shows anything on his shell and never knows anything ahead of time.

---

## 6. Teaching order (one new idea per chapter)

| Ch. | The new idea | Required by |
|---|---|---|
| P Saatli | *A flame carries the hour of its fire and passes it on; its light makes things live by that hour.* | P2 the cat's supper |
| I Kapadokya | *Kindle under the sky you want; the flame keeps that hour when the sky moves on.* (and the astrolabe) | I3 the calm |
| IV Nil | *A lens kindles an hour the sky here cannot reach.* | IV2 the dawn shaduf |
| IX Prag | *Flames left behind keep their hours; many hours live side by side.* | IX2 the Street of Four Hours |
| X Japonya | *In a kept light, things that count time stand still.* | X3 incense and bell (X2 also needs Noon) |
| XII Kuzey | *A beam throws its flame's hour far away; a flame lit for someone carries their hour.* | XII3 the lost boat |
| F Saatli | *A kept hour ends when you put out its flame and let the sky come.* | F1 the five lamps (F2 is the rule's last act) |

The toolbox grows: carry (P) → keep (I) → bring from elsewhere (IV) → leave behind (IX) → hold
still (X) → throw (XII) → put out (F).

*[action, 2026-11-27]* **The hand, one new thing per chapter:** P jump (P1–P4); in Son Tur the sweep,
the copy at his lantern, the plant and the vault · I the perfect plant · IV the long line (the step
link) · IX copy and paste at speed, the socket hold, the first karaltı · X stillness (holding a socket
a long time) · XII the hook, only if the feel lab admits it · F letting go.

---

## 7. Kindness: why nothing can softlock

Each property names the check that proves it (`CORE_DELTA.md` §5). None is assumed.
- **K1 Forward latches.** Progress lives only in latches; no action lowers one. Retry scripts may
  reset only non-latch values (e.g. `reset ember`). — V1, V2.
- **K2 Hours are a function plus hysteresis.** Local hours depend only on lit flames and their
  hours and reaches, Lokum's and Lale's positions, the sky hour, and the hysteresis memory
  (owner per anchor, actor dwell); *[action, 2026-11-27]* and each karaltı's wrap state (R3.6),
  which no puzzle progress condition may read (morning puzzles are agent-free: no karaltı is in a
  space while a progress condition there is open; V23). On load and checkpoint the memory is
  cleared and resolved fresh. — D5.
- **K3 Every flame the player lit can be put out or rekindled** from wherever she can be
  afterwards: Lokum by E (match, lens) or a hold-E; lamps by a hold-E or by a younger flame;
  tapers and the pole by a pinch. *[action, 2026-11-27]* With the pole: the cap (tap) puts the
  pole out, the cap held 0.6 s puts out a lamp or Lokum. Fixed flames sit near no progress anchor
  whose need they do not meet. — V3, V4.
- **K4 Canonical reset.** From any reachable state: call Lokum, rekindle him from the sky, put
  out or rekindle every other flame, turn the sky. — proven per puzzle by V14 (the flame-graph
  search) on top of the rail reachability of V3.
- **K5 Witnesses.** Every hour condition on the progress path has a producible hour and a
  placement that delivers it. — V6–V9, V15, V17; `--solve` replays one witness per puzzle.
- **K6 Rail.** Hour gates are tested on entry. — V11. *[action, 2026-11-27]* **Portals**: hour
  gates on portals are tested on entry. — V11.
- **K7 Toys never decide.** Lale's shade and dressing never feed a trigger. — V10.
  *[action, 2026-11-27]* Nor do strike points, routine fixtures, the breath, the ember ribbon or
  any grade (perfect / ordinary). — V10.
- **K8 Nothing is used up.** Lenses, matches and taper bundles are endless; a spent taper goes
  back to its bundle; wrong hours are harmless and always show something true. *[action,
  2026-11-27]* A wrong hour on the pole passes through a karaltı harmlessly; only evening-side fire
  held near one can be closed over (K10).
- **K9 Two lines** *[action, 2026-11-27]*. Every set piece and iron lane has a lower line that
  always continues onward on the ground. — V22.
- **K10 Only the pole's fire is lost** *[action, 2026-11-27]*. Nothing else can be lost by failure;
  the walk back to a burning flame stays under 20 s. — V20.
- **K11 Lokum can always be reached** *[action, 2026-11-27]*. From every foothold Lale can reach
  there is a path back to a node where Lokum answers *come*; no barrier on a Lokum-only route is
  lower than full height. — V24, V25.

---

## 8. Not in v1

- **Mixing hours** where pools overlap, and the eclipse at opposite hours (the director's seed):
  a possible finale encore or later chapter, once readability is proven; it must be its own
  taught rule because it conflicts with nearest-wins.
- The hint preview; general occluders (only rooms and Lale's box stop light); the little sun as
  anything but a tested option; beams outside XII; any dry circle in water; local darkness;
  flames that age or go out by weather; herding with pool edges (*[action, 2026-11-27]* except
  karaltılar, R6.5a); "stay anywhere" for Lokum (paw marks keep the solution space finite and
  provable).
- *[action, 2026-11-27]* Dash, double jump, wall jump, rope simulation, hour-dependent collision,
  launch props, depth lanes, a combo counter or score, burn timers, unnamed karaltılar.
- A prologue tableau: no frozen water, no bird mid-flap. Saatli sleeps and breathes.

Growth for chapters II–XI: each adds a lens (08, 10, 14, 16, 18, 19, 23), which reopens old
chapters as optional *hour postcards* at the cost of hour tables only, and at most one rule
(e.g. II tiled glass that shifts a passing light by one band; VIII the Serpent of Light, where
overlapping pools blend: the mixing rule taught properly).

---

## 9. Originality

From `contest/scout.json`.
- **Skyward Sword** (Timeshift Stones, the carried orb, the timeshift boat): no sphere, dome, orb
  or socket-zone; light comes only from flames, any hour of the day (not past/present), passed
  flame to flame and stopped by walls; motes scatter with no edge. No dry circle on water.
  A pool riding on the balloon (I4) is allowed in play and never shown in marketing.
- **Ary and the Secret of Seasons:** no spheres, no seasons, no projectiles. The X2 snow slump is
  never used in marketing.
- **Braid World 6:** time's speed never changes; a kept light holds counters only because its
  hour does not move.
- **Unbound, Majora's Mask, Planet Alpha, flashlight-shows-the-past jams:** the hour sits on
  flames, not around Lale or in a cone; schedules read a local hour.
- **Michael Ende's Momo**, the closest neighbour:
  - no frozen town: Saatli at 05:17 is asleep and alive; only its clock has stopped;
  - no hour-flowers, nothing collected as a flower; lenses are glass Lale catches herself;
  - no keeper of time: Grandpa was a craftsman (muvakkit); his lantern is a memory of one
    evening, not a gift;
  - Lale is a grown woman; Lokum is an animal, not Cassiopeia: no messages, no foresight, no
    preview; no room of clocks that answers him, no flowers opening at his feet;
  - the ending is a renunciation, not a rescue: Lale puts his lantern out, lets the sunrise
    come and winds the clock herself.
- Never used in the game or its marketing: "timeshift", "hour-lily", "time bubble".
- **Marketing leads with** the Street of Four Hours and a flame passing its hour to another flame.

---

## 10. Glossary (TR / EN)

| Türkçe | English | Meaning |
|---|---|---|
| Işığın Saati | The Hour in the Light | the mechanic |
| alevin saati | a flame's hour | stored when the flame is kindled |
| ışık havuzu | pool (of light) | where a flame's hour reaches |
| yerel saat / göğün saati | local hour / sky hour | what an object lives by / the chapter's hour |
| tutuşturmak | to kindle | light or relight a flame |
| taze alev · alevden alev · mercekle | fresh · from a flame · through a lens | the three kindlings |
| genç alev verir | the younger flame gives | R2 |
| Gök | Sky | the rim choice for a match |
| kısık alev · açık alev | low flame · standing flame | walking 1.2 m · settled 3.0 m |
| sessiz havuz | quiet pool | at the sky's own hour |
| zerreler | motes | the glints in a pool |
| saat sesi | hour voice | a pool's ambience |
| cam | glass | shows a flame's band |
| bant | band | one of seven hour colours |
| oda | room | hour-light never leaves it |
| buraya ait | of the place | opted in (`of_place`) |
| sayaç | counter | counts sky time (the ember) |
| söndürmek | to put out | blow, snuff, pinch |
| sabit alev | fixed flame | Grandpa's lantern, the keeper's lantern |
| saat vanası | clock valve | IX gas lamps: catch only a dusk flame |
| güneş-ay penceresi | sun/moon aperture | a hero clock's 24 h disc |
| mum · fenerci sırığı · kibrit kutusu | taper · lamplighter's pole · matchbox | |
| bayram fenerleri | festival lamps | the finale's five lamps |

---

## 11. Decisions after the stress tests

1. **"The younger flame gives"** replaces "what Lale holds gives" (R2): the old rule undid the
   written IX and F solutions. The pole can be pinched out; every carrier has a way out (K3).
2. **Kindling is one input:** E at Lokum (a match; with the astrolabe raised, the chosen light),
   tap or hold decided on release, never pending, works with an item in hand. Q only calls and
   sends. The prologue's match and chapter I's kindling are the same act.
3. **Non-quiet beats quiet** (R5.2): a plain Lokum walking up can no longer erase Grandpa's
   evening exactly when the player looks.
4. **No hint preview.** The hint walk runs only while Lokum follows, with his pool switched off;
   it cannot undo a setup, solve a puzzle or look like foresight.
5. **Puzzle hour windows follow band edges** (lint V15), so a flame's glass colour always tells
   whether it fits. I's calm is now "before dawn" (local < 05:45) and the pilot needs daylight
   (≥ 05:45); IX's valve opens from 19:30; X's doors close at 21:00.
6. **Motes are dust scattered through the pool with no ring**, a different drift per band, full strength
   only where something answers; drawn with the existing glow material, big and bright by day.
7. **Gameplay flame points are fixed offsets**, not animated sockets; the carried pole has no
   reach. Anchors for people sit at chest height.
8. **Every visible open fire is a flame** (V16): Saatli's street lamps are electric, ovens burn
   behind doors.
9. **P:** the hero clocks get a sun/moon aperture; the room-of-clocks walk and the flowers that
   open at Lokum's feet are cut (Momo); a neighbour with tea and geraniums at her window replaces
   the ghostly annex window; the baker tosses the cat a crust.
10. **I3:** the pilot waits on a bench 4 m from the basket and the windsock moves to 8 m from
    it, so the puzzle cannot be solved by accident and both halves share a frame.
11. **IV:** the farmer is not a napping stereotype: at noon he lunches in the shade with his
    grandson; at dawn he waters his own field.
12. **IX:** the four houses of the Street repeat one kit (laundry, window box, cat, sun/moon house
    sign), so each lamp is read as a comparison; lamps hang at 2.2 m.
13. **X3:** the bell strikes by itself when the ember ends, and the incense can be lit only while
    the hall's doors are open where they stand: the sky alone can no longer solve it.
14. **XII:** the keeper's lantern (fixed 20:00, lit for the boats) makes the answer deducible;
    Blue Hour is the second answer. The lamp can always be relit; beam distance is measured in
    the beam's plane; the fog banks are opaque meshes and the boat's heading is the decisive cue.
15. **F (with `DIRECTION_V2.md`):** clear festival glass, each corner showing what it waits for,
    five different tools; no face lamp. The last act is putting out Grandpa's lantern (the only
    time a fixed flame can be put out), then the first sunrise and Lale winding the clock;
    each lamp's shutter closes when the turning sky reaches its hour.
16. **Cut for cost:** glass mesh variants (one tint material instead), mote shapes (one dust
    mesh; bands differ by drift), general occluders, the X1 second answer, the X monkey shade toy
    (a snow cat instead), two of XII's four wrong-lens behaviours, the I landing flowers, the
    replay-based soak recovery. The owl becomes a hedgehog; the temple chime is no longer every
    evening's sound.
17. **The readability test comes first and is hand-placed** (S0, no core needed), with a decoy,
    a foil, the real P2 and IX2 frames, 6 s clips and at least five testers.
18. **Kept from the lead designer:** Grandpa's lamp is the door lantern at 18:47; the two-reach
    Lokum; rose-pink Dawn and vermilion Evening; lenses kindle only Lokum (Lokum stays the
    hearth; letting lenses kindle a held taper would make him optional in IX and F).
19. **Aligned with `DIRECTION_V2.md`:** no picture bubbles (lamps show their wanted hour on their
    own dial or sign; people gesture); Lokum's hints are attention only (no glass flicker); motes
    are dust, not sparkles; no slapstick. The player test's "sad in the wrong way" finding is
    overruled where the director wants the empty chair (P3's two tea glasses): it is the point.
20. *[action, 2026-11-27]* **The action layer** (`ACTION.md`, revised after its own stress test)
    adds verbs, not hour logic: R1.1 (his pole), R1.4 (the taker is kindled on that step), R1.5 (a
    karaltı can close over the pole's fire), R1.6 (the lantern's one rule), R2.1–2.2 (the sweep;
    contact step), R3.1 (socket row; hand flames grounded), R3.6, R6.2, R6.5a, R6.9, R7.5, R10, R12–
    R15, K2, K3, K6–K11, §6's hand column and §8. Everything else above is unchanged.
