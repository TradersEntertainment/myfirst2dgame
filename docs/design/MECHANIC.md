# Işığın Saati / The Hour in the Light — mechanic specification

Status: lead designer's full design, 2026-11-27, after the contest (`docs/design/contest/`).
Companions: `CHAPTERS_V2.md` (every v1 chapter rebuilt on this), `CORE_DELTA.md` (what to build).
Binding once the director signs it; until then it overrides nothing in `GAME_BIBLE.md`.

> **Her alev, yakıldığı saati hatırlar.**
> Every flame remembers the hour it was lit.

The sky keeps the chapter's hour, and Lale turns it with the astrolabe as before. A flame keeps
an hour of its own. Whatever that flame's light touches lives by the flame's hour.

---

## 1. The rules

Numbered so that tests and data can cite them (`R4.2`). "Sky hour" is the chapter's `hour`.
"Of the place" means an object authored with `of_place` (rule 6).

### R1. Flames
1.1 A **flame** is a lit thing that can light another flame. In v1 these are: Lokum's candle,
    a taper (`mum`), the lamplighter's pole wick, and props authored with a `flame` block
    (oil lamps, gas lamps, stone lanterns, ovens and hearths, braziers, the balloon burner, the
    lighthouse lamp, the Saatli face lamp and the finale's festival lamps). Nothing else is a flame: embers, incense,
    coals, windows, the sun, the moon, the aurora and every scenery light that comes and goes
    with the sky are not flames, carry no hour and cannot light anything.
1.2 Every lit flame stores one **hour** `h ∈ [0, 24)` and a **band** (R7.1). The value never
    changes while the flame burns. Time passing, turning the sky, wind, rain and water do not
    touch it.
1.3 A flame is **kindled** in exactly one of three ways:
    - (a) **struck fresh** (a match): it takes the sky hour of that moment;
    - (b) **from another flame** (taper to Lokum, Lokum to taper, taper or pole to lamp, lamp to
      taper): it takes that flame's hour;
    - (c) **through a lens**: it takes the lens's hour (R8). A lens is caught first light, a
      burning-glass of its place's hour. Lenses are never used up.
1.4 Kindling a flame that already burns replaces its hour. This is **rekindling**.
1.5 A flame goes out only when: the player puts it out (R9.4); a taper leaves Lale's hand (put
    back, swapped for another item, or returned home); a chapter ends (flames reset to the next
    chapter's authored state); or an authored script says so. Nothing goes out by itself.
1.6 A **fixed flame** (`fixed: true`) cannot be put out or rekindled. v1 has one: Grandpa's
    lantern over the workshop door in Saatli (18:47).

### R2. Reach (the pool)
2.1 A lit flame shines its hour over a sphere of radius **reach** around its flame point. This
    is its **pool** (`ışık havuzu`).
2.2 Reach by kind:

| Flame | Reach | Notes |
|---|---|---|
| Lokum's candle, **walking** (following Lale, riding in her pack) | **1.2 m** | the flame burns low while he plods (`kısık alev`) |
| Lokum's candle, **settled** (sent to a paw mark and arrived, told to stay, asleep, riding a ride) | **3.0 m** | the flame stands up when he settles (`açık alev`) |
| Taper in Lale's hand | 0.8 m | from the wick |
| Lamplighter's pole wick | 1.0 m | from the tip |
| Lamps, stone lanterns, ovens, braziers | authored, 1.5 m default, 2.5 m for street lamps | `flame.reach` |
| Balloon burner | 0 | its flame goes up into the envelope: light only, no hour |
| Saatli festival lamps (finale) | 4 m | five lamps in five corners of the town |
| Lighthouse beam (XII only) | a widening band along the beam (R4) | |

2.3 Lokum's reach changes over time, not in a step: settle → grows from 1.2 to 3.0 m in 0.8 s
    (`out_back`); starts walking → shrinks to 1.2 m in 0.5 s (`in_quad`). Gameplay uses the
    current animated value, so what is seen is what counts.
2.4 **Anchor.** Each object of the place is tested at one point, its anchor: a prop's base
    position (or its authored `hour_anchor`), an actor's **schedule anchor** (its home spot,
    not where it is walking), an emitter's centre, a sound emitter's position.
2.5 **Hysteresis.** An anchor enters a pool when its distance is ≤ reach and leaves only when the
    distance is > reach + 0.3 m.

### R3. What stops hour-light
3.1 **Rooms.** A zone can be a room (`room: true`). Hour-light reaches an anchor only if the flame
    and the anchor are in the same room (everything outside every room is one room, "outdoors").
    Light never passes through a portal. Walls between rooms therefore cost nothing to author.
3.2 **Occluders.** Authored 2D segments in the x/y play plane with a z band (the beam evaluator's
    blocker format, plus `z`). A pool reaches an anchor only if the straight line from the flame
    to the anchor crosses no active occluder whose z band contains the line's z at the crossing.
    Every occluder names the mesh whose shadow it stands for; the shell may place a hidden shadow
    caster there so the rendered shadow agrees. Gameplay always uses the core's answer.
3.3 **Lale's body** (a 0.45 m wide, 1.25 m tall box at her position) is an occluder **only for
    objects authored `lale_shade: true`**. Such objects may never appear in a progress condition
    (validator error). In v1 Lale's shade is a secret toy: a sleeping cat stays asleep if she
    stands between it and Lokum. It never helps or hinders progress.
3.4 Nothing else blocks hour-light: not Lokum, not props without an occluder, not fog.

### R4. Beams (XII only)
4.1 A beam puzzle whose source lamp is a flame carries that flame's hour along its drawn
    segments. Anchors within the band `half_width + spread · d` of a segment (d = distance along
    the beam from its origin) are in the beam's light.
4.2 A beam stops where the beam evaluator stops it (blockers, targets, max length).
4.3 Point pools beat beams: an anchor reached by any point pool ignores beams.

### R5. Which hour an object lives by
5.1 For each object of the place: collect every pool that reaches its anchor (R2, R3) and every
    beam band containing it (R4). If there are none, the object lives by the **sky hour**.
5.2 Otherwise the **nearest** reaching flame wins (distance flame → anchor). An object keeps its
    current flame unless another reaching flame is at least 0.25 m nearer. Exact ties go to the
    flame listed first in the chapter (Lokum's candle and Lale's hand flame count as listed last).
5.3 That hour is the object's **local hour** (`yerel saat`). Hours never mix: there is no
    blending of two flames' hours in v1.
5.4 A pool whose hour is within 0.25 h of the sky hour on the 24 h circle is **quiet**
    (`sessiz havuz`). It still decides local hours (so nothing changes when the sky moves past
    it), but it shows no mote ring and plays no hour voice (R7).

### R6. What an hour does, and does not, change
6.1 **Opt-in.** Only objects authored `of_place: true` follow a local hour: props, lights,
    particle emitters, sound emitters and actors. Everything else follows the sky as today.
    The sky, sun, moon, sky light, fog volume, clouds, aurora, global ambience layers, global
    wind, the tide and the sea are always the sky's, everywhere. (So the sea never parts.)
6.2 Never affected by any hour: Lale, Lokum, items, slot contents, latched variables, the
    astrolabe, the sun direction used by shadow and beam puzzles, lens catching (the chapter's
    hour is always caught from the real sky).
6.3 **Pure function.** An object's look and routine are a pure function of its local hour: its
    hour bindings (`by: "here"`) and its schedule (`clock: "here"`) read the local hour instead
    of the sky hour. Nothing about an object of the place is remembered between steps except
    smoothing and the actor dwell (6.5).
6.4 **Only light is added.** A pool never makes a patch of darkness. A Noon pool at night makes
    laundry hang out and night flowers close; it does not paint daylight on the walls. A
    Midnight pool by day wakes owls and closes flowers; it does not darken the ground.
6.5 **Actors** evaluate their schedule from the local hour at their schedule anchor and react
    only after the new hour has held for 0.5 s (the dwell). A cat sent off to supper by a pool
    at her pot stays at supper as long as her pot is lit, wherever she walks. Creatures are
    therefore never herded by pool edges and never freeze mid-stride.
6.6 **Bindings smooth their output**, not their input: a jump from 05:17 to 18:47 evaluates the
    keys at 18:47 and eases the value there over 0.6 s (default for `here` bindings). It never
    sweeps through the hours in between.
6.7 **Things that count time** (integrators and counters authored with `per: "sky_forward"`, such
    as the X incense ember) advance only by forward turning of the sky and only while they live
    by the sky's hour. In any flame's light they hold still. A lens light never makes a counter
    jump.
6.8 **Puzzle results latch** through triggers as today. Moving or changing a light afterwards
    only ever restores looks and routines; it never undoes progress.
6.9 **Rail gates** that read a local hour are tested only when someone enters the segment
    (as all `open_if` gates). Nobody is ever stranded.

### R7. What the hour looks and sounds like
7.1 **Bands.** Each hour falls in one of seven bands. The band picks the lantern glass, the mote
    colour and the hour voice. Five band colours are the lens colours.

| Band | Hours | Colour | Glass / motes | Hour voice (ambience loop) |
|---|---|---|---|---|
| 0 gece / night | 23:00–04:00 | aurora green `#8AFFC8` (Midnight lens) | `night` | soft aurora hush + far owl |
| 1 tan öncesi / before dawn | 04:00–05:45 | lavender `#B4A8F0` | `predawn` | `amb_pro_town_hush` (reuse) |
| 2 şafak / dawn | 05:45–08:30 | rose-pink `#FFA8B8` (Dawn lens) | `dawn` | `amb_kap_dawn_chorus` (reuse) |
| 3 gündüz / day | 08:30–15:30 | white-gold `#FFF2B0` (Noon lens) | `day` | `amb_nil_palms_insects` (reuse, cicadas) |
| 4 akşamüstü / sunset | 15:30–19:30 | honey-amber `#FFB347` | `sunset` | new: swallows + far tea glasses |
| 5 mavi saat / blue hour | 19:30–21:00 | blue `#7EA2FF` (Blue Hour lens) | `blue` | `amb_prg_evening_city` (reuse, tram bell) |
| 6 akşam / evening | 21:00–23:00 | vermilion `#FF5E3A` (Evening lens) | `evening` | new: crickets + one temple chime |

    The current `game.json` colours for Dawn (`#ffc89a`) and Evening (`#ffb36b`) sit too close to
    the sunset amber of Grandpa's lantern; this design moves them to rose-pink and vermilion so
    seven bands stay apart (data change, `CORE_DELTA.md` §1.1).
7.2 The candle flame mesh itself stays warm candle-coloured. The **glass** around it (Lokum's
    lantern panes, a lamp's chimney, a stone lantern's paper window) shows the band of the
    flame's hour, always, quiet or not. That is the flame's label.
7.3 Every **non-quiet** pool shows a **mote ring** and plays its **hour voice** (R7.1). Quiet
    pools show and play neither.
7.4 Full cue stack and day/night tuning: §4.

### R8. Lenses
8.1 Lens hours (game.json): **Şafak / Dawn 06:05**, **Öğle / Noon 12:00**, **Mavi Saat / Blue
    Hour 20:00**, **Akşam / Evening 22:00**, **Gece Yarısı / Midnight 00:00**.
8.2 A lens kindles a flame with its hour (R1.3c); that is all a lens does. A lens never makes a
    pool by itself, is never placed in the world and never runs out.
8.3 Lenses are the only way to bring into a chapter an hour that its arc cannot reach (apart
    from Grandpa's fixed lantern in Saatli, which has no arc). Each chapter's arc deliberately
    leaves out an hour the place still needs, and a lens caught earlier in the journey brings it.
    A puzzle may need only lenses from earlier chapters on the dial (validator).

### R9. Who kindles what, and how a flame is put out
9.1 Lale strikes matches only for Lokum's candle (R10), and lenses kindle only Lokum's candle:
    every other flame takes its hour from Lokum, directly or through a taper or the pole. She owns the matchbox from the prologue
    on; it is a tool like the astrolabe, not an item in her hands, and it never runs out.
9.2 **Hand gives.** At Lokum or at a flame prop, *what Lale holds gives its flame*: a lit taper
    or pole kindles (or rekindles) the thing she uses it on. If what she holds is unlit, it
    takes the other flame instead. (Unlit taper at Lokum → the taper takes his hour. Lit taper
    at Lokum → Lokum takes the taper's hour.)
9.3 Lokum lights props only by companion interactables (the lighthouse lamp, the Saatli face
    lamp): he walks to the wick and the prop takes his hour.
9.4 Putting out: Lokum's candle → astrolabe raised, hold the Lokum button 0.6 s (Lale cups her
    hands and blows). A lamp → hold Interact 0.6 s at it with empty hands (snuffer cap). A
    taper → hold Interact 0.6 s with nothing in focus (she pinches it), or put it back in its
    tin. Fixed flames cannot be put out.
9.5 Some props accept a flame only at certain hours: `catch_if` reads `kindle_hour`, the hour the
    new flame would take. (IX's gas lamps have a clock valve that opens only for a dusk flame.)
    A refused flame gives a wooden "not yet" tock and a picture bubble; nothing is lost.

### R10. Lokum
10.1 Lokum's candle is a flame like any other (R1) whose reach depends on whether he is walking
     or settled (R2.2). Each chapter's data sets his candle at the start: out, or struck fresh
     at the start hour.
10.2 Lokum always answers *come* (Q / Y) from anywhere, as today.
10.3 He kneels to no one: Lale kneels to him (R11).

### R11. Inputs (no new verb)

| What | Keyboard | Gamepad | Condition |
|---|---|---|---|
| Raise the astrolabe (hold) | Tab | LT | owned (chapter I on) |
| Turn the sky | A / D, mouse wheel | left stick ←/→, LB / RB | astrolabe raised |
| Choose the kindling light on the rim: **Gök** (sky) → each owned lens in dial order → Gök | W / S, ↑ / ↓ | left stick ↑/↓, D-pad ↑/↓ | astrolabe raised; the choice resets to Gök each time the astrolabe is raised |
| **Kindle Lokum's candle** with the chosen light | Q (press) | Y (press) | astrolabe raised; Lokum within 2.0 m or in the pack. If he is farther, the press calls him (*come*) and the kindling happens when he arrives, if the astrolabe is still raised |
| Put out Lokum's candle | Q (hold 0.6 s) | Y (hold 0.6 s) | astrolabe raised; Lokum within 2.0 m or in the pack |
| Light a taper from Lokum / a lamp; light Lokum / a lamp from a taper | E | X | holding a taper or the pole (R9.2) |
| Put out a lamp / a taper | E (hold 0.6 s) | X (hold 0.6 s) | R9.4 |
| Send Lokum / call him | Q | Y | at a paw mark / anywhere else (unchanged) |
| Prologue only: light Lokum with the matches item | E | X | holding the matches (no astrolabe yet) |

There is no lens slot to fill, no glass to fit, no "hold" mode: holding an hour is *turn the
sky to it, kindle, turn the sky away*.

---

## 2. Kindling, step by step

### 2.1 What the astrolabe shows (UI, drawn by the core)
When raised, the astrolabe's thin brass arc (bible §3) appears as before, with the sun or moon
on it: that is the **sky hand**. Around it a faint full **rim ring** is now drawn: the 24 hours
as a circle, the chapter's arc the only bright part of it, and the twelve lens sockets at their
hours (06:05, 08, 10, 12, 14, 16, 18, 19, 20, 22, 23, 00). Owned lenses glow in their band
colour; empty sockets are dim brass. No numbers anywhere.
- **Lokum's flame** is a small flame glyph on the rim at his flame's hour, tinted by its band;
  hollow when his candle is out. While Lale turns, the sky hand moves and the flame glyph stays:
  that is "the flame keeps its hour", drawn.
- **The selector** is a small brass ring around the current choice: the sky hand (Gök) or one
  lit socket. Up/Down hops it. The first time a chapter starts with two or more choices, a
  ↑/↓ glyph sits beside the arc until the first use.
- **The prompt** over Lokum's lantern, when he is within 2 m: the Lokum button glyph with a
  match pictogram (Gök) or with a tiny lens tinted in the chosen colour.

### 2.2 The kindling beat (≈ 1.4 s, input locked for Lale only; the sky stops turning)
| t (s) | Lale | Lokum | Sound |
|---|---|---|---|
| 0.00 | lowers the astrolabe to her hip, kneels (0.30 s) | lifts his head toward her | wooden knee-tap on the ground |
| 0.30 | **Gök:** strikes a match (spark 0.1 s). **Lens:** the chosen lens slides out of its socket, she holds it over the wick and it catches the light (0.4 s) | blinks slowly | match strike, or the lens's **glass note** (Dawn C6, Noon D6, Blue Hour E6, Evening G6, Midnight A6) |
| 0.70 | holds the flame to the wick | the old flame shrinks to a bead (0.25 s), holds (0.15 s) | candle catch |
| 1.10 | stands; the lens (if any) slides back into its socket | the flame **blooms** in the new band (scale 1 → 0.3 → 1.25 → 1, `out_back`); the glass changes band; the tail wags once | a soft glass shimmer at the band's pitch |
| 1.10–1.70 | — | the pool re-colours from the flame outward: motes ripple to the new colour, objects inside answer as their dwell and smoothing allow | the old hour voice fades out (0.4 s), the new one fades in (1.2 s) |

Putting Lokum's candle out (hold Q): Lale cups her hands and blows (0.5 s); the flame does a
tiny "sneeze" curl of smoke; the glass goes dark; motes drift inward and vanish (0.6 s);
the hour voice fades (0.6 s).

### 2.3 Passing a flame (taper and lamp)
- Taper at a flame (0.6 s): reach clip; the taper's wick catches with a small `fwip`; its band
  shows on its tiny paper collar; if not quiet, a ring of 8 motes (0.8 m) circles the wick.
- Taper to a lamp (1.0 s): reach-up clip; the lamp's wick catches with a soft `fwump`; the lamp's
  glass takes the band; its pool grows from 0 to reach in 0.8 s (`out_back`); motes spiral out
  from the flame to the ring; its hour voice fades in over 1.5 s. Objects inside answer in order
  of distance as the pool grows, which reads as the hour spreading from the flame.
- A refused flame (R9.5): the wick spits, a wooden tock, a picture bubble over the lamp (moon,
  sun, etc.).

### 2.4 A pool arriving and leaving
- **Lokum settles** (sent and arrived, or told to stay): settle clip, shell lowers with a low
  wooden "bell-jar" thump; the flame stands up (0.4 s); the pool blooms 1.2 → 3.0 m (0.8 s).
- **Lokum gets up**: he stretches his neck, the flame lowers, the pool shrinks to 1.2 m (0.5 s)
  and follows him at walking pace (≈ 0.6 m/s); objects behind him return to the sky's hour, each
  after its 0.5 s dwell and 0.6 s smoothing.
- **A mote ring** is born from the flame (motes spiral out 0.8 s) and dies inward (0.6 s).

---

## 3. The lenses

| Lens (TR / EN) | Hour | Caught in | Colour | Note | Its nature — what visibly happens in its light |
|---|---|---|---|---|---|
| **Şafak / Dawn** | 06:05 | I Kapadokya | rose-pink `#FFA8B8` | C6 | early risers wake and go to work (the shaduf farmer, the baker kneading); morning glories (sabah sefası) open; frost crusts the grass; chimneys start breakfast smoke; roosters crow; sea-smoke thickens pink over cold water; boats that fished all night head home; night flowers close |
| **Öğle / Noon** | 12:00 | IV Nil | white-gold `#FFF2B0` | D6 | snow slumps and drips, carved marks show; fog burns off into clear air; laundry hangs out; windows stand open with people at work (the seamstress); cats sprawl asleep in the "sun"; cicadas sing; lamps and paper lanterns are not wanted (gas valves stay shut) |
| **Mavi Saat / Blue Hour** | 20:00 | IX Prag | blue `#7EA2FF` | E6 | homecoming: fishermen turn for the pier, people come to their windows, shops are closing; gas valves open; bats flit; swallows go to roost |
| **Akşam / Evening** | 22:00 | X Japonya | vermilion `#FF5E3A` | G6 | bedtime: windows go dark one by one, monks close halls, boats put out to the night fishing grounds; crickets; cats curl up |
| **Gece Yarısı / Midnight** | 00:00 | XII Kuzey | aurora green `#8AFFC8` | A6 | owls wake, moonflowers glow open, the town sleeps deep; fog banks roll in over cold water; used only in the finale in v1 |

Each object of the place carries its own hour table (its routine), so "what Noon does" is
defined by the place: Noon melts snow in Japan and empties a market lane in Saatli. The table
above is the promise the art and data must keep for the v1 objects.

---

## 4. The cue stack: how a stranger reads "it is another hour in that light"

The judges' shared risk. The answer is a ranked stack; each layer must work if the ones below
it fail, and the decisive cue for every puzzle is layer 1.

1. **State changes (always, the gameplay layer).** Every pool that matters contains at least one
   big, familiar change of routine that can be read at 16 m: a creature waking or going to
   bed, a person at a window or not, a window lit or dark, flowers open or shut, clock hands at
   a different hour, laundry out or in, snow slumped, fog gone, smoke or no smoke. Rules for
   authors: (a) the same kind of object appears **inside and outside** the pool in the same
   shot, so the difference is a comparison, not a fact to know; (b) at least two independent
   changes per puzzle pool; (c) clocks are the trump card wherever the place has one (Saatli,
   Prag), because their hands *are* an hour.
2. **The mote ring (always on for non-quiet pools).** 20 motes for a 3 m pool, 12 for 1.2–2.5 m,
   8 for a taper: small emissive glints (2.5 cm, band colour) that
   drift along the pool's ground circle and float a little upward inside, orbiting at 0.15 rad/s,
   each twinkling by scale (0.6–1.4, 1.5–3 s period, deterministic phase). Motion is the cue
   that survives Nil noon. Day tuning: the core doubles the mote scale and raises their count by
   half when `sun_lux > 6`. "Glints, not a globe": no dome, no sphere, no wall, no hard edge.
3. **The light of the flame.** A point light at the flame, colour = 70 % band colour over the
   candle warm, intensity 12 cd (candle) to 30 cd (lamps) at night, attenuation radius = reach ×
   1.5, shadows on for settled and prop flames. At night this paints the pool; by day it is
   invisible and does not matter.
4. **The hour voice.** One positional loop per non-quiet pool (R7.1), gain 1 at the flame and 0 at
   reach + 1 m. Walking Lale through a pool moves her from the sky's sound into another hour's
   sound. This is also the accessibility cue for players who see colour poorly.
5. **The glass.** Lokum's lantern panes and every lamp's glass show the band (R7.2). It names
   the hour of a flame before its pool has done anything visible.
6. **Optional dressing (fail soft, never decisive).** (a) A flat ground disc under each
   non-quiet pool, scaled to reach, with an additive radial glow in the band colour (editor
   script material; hidden if missing). Additive only: it never darkens (R6.4). (b) In the night
   chapters only (IX, X, XII and the finale's pre-dawn), a pool of a daylight band may add a
   narrow "little sun" spot light from that hour's sun direction above the pool, for long
   shadows inside it. Marked `dressing`; off in `-SunturnSafe` and at quality 1–2.

By day versus by night:
- **Night (P, IX, X, XII, F):** a daylight pool is the brightest warm thing in a blue frame
  (layers 1–3 all read). A night pool in a night frame (Midnight in XII) reads by layer 1, 2 and
  the green glass.
- **Day (I after sunrise, IV):** layer 3 vanishes. The design leans on layer 1 (the Nil farmer
  stands up and works in a square where everyone else naps), layer 2 at day tuning and layer 4.
  IV is the only full-noon chapter and both of its hour pools surround a person changing
  routine. Whether this is enough is **unproven**; the readability slice (`CORE_DELTA.md` §6)
  decides it before any chapter is rewritten as data.

---

## 5. Lokum

Lokum is the hearth of the game: every flame Lale carries starts at his candle, and every hour
she brings anywhere goes through him. His old traits are now the mechanic.
- **Slow (≈ 0.6 m/s).** The pool arrives where he arrives. Sending him is planning; watching him
  plod there and the light stand up when he sits is the payoff.
- **Settling.** A sent or staying Lokum is a full 3 m pool; a following Lokum is a small
  1.2 m one. The player learns this by seeing the flame stand up.
- **Low gaps and lifts.** He takes an hour where Lale cannot: through the cupboard gap, up the
  lighthouse hoist (and he lights its lamp himself).
- **Weight.** Paw marks are placed so that settling does two jobs (plug the Nil leak *and*
  bring dawn to the farmer).
- **The hearth.** Tapers, the pole and every lamp in the journey take their hour from him, and he
  takes his from the sky, a lens, or another flame.

He never shows anything on his shell and never knows anything ahead of time. He is drawn to the
thing that needs his light, as a moth is drawn to a lamp.

### 5.1 Hints (no text)
Hints are authored per puzzle state: `{target, spot, hour or lens}` (`CORE_DELTA.md` §1.10).
- **Always:** Lokum looks at the current target (as today).
- **After 20 s without progress near the puzzle:** he cranes toward the target and his glass
  **flickers twice in the band colour of the hour it needs** ("this needs morning").
- **After 45 s:** the **hint walk**. He plods to the target's paw mark and settles; for 5 s his
  glass shimmers in the needed band and his pool *previews* that hour. In a preview only looks
  change (flowers, windows, clocks) and creatures merely **stir** (stretch, lift a head, open an
  eye); nobody leaves, and no trigger can see the preview (rules read the true hour). Then his
  real flame returns. He stays on the paw mark, looking back at Lale.
- **After the hint walk, when Lale raises the astrolabe near the target:** the needed lens
  socket pulses on the rim; for a kept sky hour, a soft notch glows on the arc at that hour.
- **Journal:** each puzzle's sketch by Grandpa shows the creature or mechanism with a little
  lantern drawn beside it, painted in the needed band colour.

---

## 6. Teaching order (one new idea per chapter)

| Ch. | The one new idea | First shown by | Required by (impossible without the rule) |
|---|---|---|---|
| **P Saatli** | *A flame carries the hour it was lit in and gives it to the flame it lights; its light makes things live by that hour.* | Grandpa's lantern at the workshop door: under it the shop clock reads 6:47 while the tower reads 5:17, the four-o'clocks are open | the cat's supper (P2) |
| **I Kapadokya** | *You choose a flame's hour by kindling it under the sky you want; it keeps that hour when the sky moves on.* (also: the astrolabe itself) | kindling Lokum for the burner, then turning: everything changes except around him | the calm (I3): pilot wants light, the sock wants calm |
| **IV Nil** | *A lens kindles an hour the sky here cannot reach.* | the rim ring with one lit socket; the ↑/↓ glyph | the dawn shaduf (IV2) |
| **IX Prag** | *Flames left behind keep their hours; many hours live side by side.* | lamps lit at dusk stay lit at dusk when the sky is turned back | the Street of Four Hours (IX2) |
| **X Japonya** | *In a kept light, time stands still for things that count.* | the incense ember holds still beside Lokum | incense and bell (X3); the stone lanterns (X2) also need the Noon lens |
| **XII Kuzey** | *A beam throws its flame's hour far away.* | the lighthouse beam clears a lane of fog | the lost boat (XII3) |
| **F Saatli** | *All the hours together give the sky its own hour back.* | five festival lamps wake five corners of Saatli at five hours | the five lamps (F2) |

The toolbox grows: carry (P) → keep (I) → bring from elsewhere (IV) → leave behind (IX) →
hold time still (X) → throw (XII) → give back to the sky (F). Shade (rooms and occluders) works
from the first minute as an unspoken property of light and is used deliberately only in optional
moments.

---

## 7. Kindness: why nothing can softlock

Stated as properties a validator checks (`CORE_DELTA.md` §5 says how):

- **K1 Forward latches.** Progress lives only in latch variables written by triggers or
  interactables; no action ever lowers a latch. (Retry scripts may reset non-latch working
  values, e.g. the X ember after a wrong strike.)
- **K2 Stateless hours.** Every effect of hour-light is a pure function of (lit flames and their
  hours, Lokum's position and settle state, Lale's position, the sky hour). The only stored
  hour state is the set of flame hours (K3) and forward-only counters (K1 applies to what they
  latch).
- **K3 Every player-made flame is reversible.** The player can rekindle or put out every flame
  she lit, from every place she can be afterwards. Lokum can always be called and his candle
  always rekindled from the sky (matches never run out; in P the matches item and tapers are
  inexhaustible). Fixed flames never sit on a progress-critical anchor unless their hour helps.
- **K4 Canonical reset.** From any reachable state the player can reach a canonical hour state:
  call Lokum, put out every flame she lit, turn the sky to the start hour. The canonical state
  depends only on latches, items and slots, which the existing validator already covers. So a
  softlock in the hour layer would have to be a softlock in the old layer.
- **K5 Witnesses.** Every hour condition on the progress path has a witness: an hour the player
  can produce at that point (the arc, owned lenses, fixed flames) and a placement that delivers
  it to the anchor (the sky, an authored paw mark's settled pool, a lamp the player can light,
  a taper Lale can bring within 0.8 m). `--solve` replays one witness per puzzle.
- **K6 Rail.** Hour-dependent gates are tested only on entry. Nobody is ever stranded.
- **K7 Toys never decide.** Lale's shade, hint previews and dressing layers never feed a trigger.
- **K8 Nothing is consumed.** Lenses, matches and tapers are inexhaustible; flames never go out by
  themselves; wrong hours are harmless and usually funny.

---

## 8. Not in v1, and the growth path

Deliberately out of v1:
- **Mixing hours** where pools overlap (the director's seed F), and the eclipse at opposite hours.
  Kept as a possible flourish for a later chapter or a finale encore, once readability is proven
  (it conflicts with nearest-wins and must be its own taught rule).
- Lale's shade in any required step; beams outside XII; any dry circle in water (the sea never
  parts); local darkness; the "little sun" as a gameplay light (it is dressing only); hour
  chains that fire by proximity (flames are only lit by an action); flames whose hour runs
  (a flame never ages); flames that go out by weather; herding creatures with pool edges;
  shadow puzzles driven by a pool's own sun (entries B and D).
- A prologue tableau: no frozen water, no bird hanging mid-flap. Saatli sleeps and breathes.

Growth path for chapters II–XI (each adds a lens and at most one rule):
- **New lenses** 08 (Samarkand), 10 (Jaipur), 14 (Aegean), 16 (Kenya), 18 (Andes), 19
  (Yucatán), 23 (Polynesia) sit in the rim sockets that v1 shows empty. Every new lens reopens
  old chapters as optional *hour postcards*: Kapadokya under Midnight, Saatli under Noon. That
  costs only hour tables on existing objects.
- Candidate rules, one per chapter: II tiled glass that *tints* a passing flame's light and
  changes its hour by one band; III a stepwell whose water reflects a pool down a level (a
  vertical beam); V windmill sails that carry a flame's wind (a pool moves on a sail); VI animals
  that follow a moving pool on purpose (authored herding); VII a llama that carries a second
  lantern (a second carrier); VIII the Serpent of Light, where overlapping pools blend hours
  (seed F, taught properly); XI a canoe at night carrying a flame across the lagoon.

---

## 9. Originality notes

From `contest/scout.json`. What each neighbour has, and how this design steers clear.
- **The Legend of Zelda: Skyward Sword** (Timeshift Stones, the carried Timeshift Orb, the
  timeshift boat): a sphere of the past around a stone or orb, with a visible sphere wall. Here:
  no sphere, no dome, no orb, no socket that creates a zone. Light comes only from flames, the
  hour is any hour of the day (not past/present), it spreads flame to flame, rooms and occluders
  stop it, and the look is a pool of light with drifting glints. No dry circle crosses water.
  Marketing leads with the Street of Four Hours and a flame passing its hour on.
- **Ary and the Secret of Seasons** (season spheres that freeze water and change plants): no
  spheres, no seasons, no fired projectiles. Our pools only add light and change routines.
- **Braid World 6** (a ring that slows time): we never change the speed of time; a kept light
  holds counters still only because its hour does not move (R6.7).
- **Unbound: Worlds Apart** (a bubble of other rules around the player in 2D): the hour never
  sits around Lale; it sits on flames.
- **Breath of the Wild, the Blue Flame relay**: flame relays are familiar; ours carry a value,
  and the point is many hours at once, not reaching a furnace.
- **Sky: Children of the Light** (candle to candle): shared warmth, but their flame carries no
  state.
- **Majora's Mask, Planet Alpha** (schedules by a global hour): our schedules read a local hour.
- **Flashlight-shows-the-past jams** (Brightened Past, Timelight, Duskbeam): no cone of another
  reality; the hour is a stored property of a flame, not of where you point.
- **Michael Ende's Momo**, the most important neighbour:
  - no frozen town: Saatli at 05:17 is asleep and breathing (cats, wind, a snore, a moth, the
    baker kneading); only its clock has stopped;
  - no hour-flowers: flowers in Sunturn are garden plants that open at their hour; nothing is a
    flower that holds time, and nothing is collected as a flower; lenses are glass;
  - no keeper of time who hands out hours: Grandpa was a craftsman, a muvakkit; his lantern is a
    memory of one evening, not a gift; Lale catches every lens herself from the real sky;
  - Lokum is not Cassiopeia: no messages on his shell, no foresight. His hint walk shows only a
    stir, and is framed as a moth's pull toward the thing, not knowledge of the future;
  - the tortoise is not the only thing that moves: the whole town lives at 05:17.
- Words never used in the game or its marketing: "timeshift", "hour-lily", "time bubble".

---

## 10. Glossary (TR / EN)

| Türkçe | English | Meaning |
|---|---|---|
| Işığın Saati | The Hour in the Light | the mechanic |
| alevin saati | a flame's hour | the stored hour of a lit flame |
| saat ışığı | hour-light | light that carries an hour |
| ışık havuzu (havuz) | pool (of light) | where a flame's hour reaches |
| yerel saat | local hour | the hour an object lives by |
| göğün saati | sky hour | the chapter's hour, turned with the astrolabe |
| tutuşturmak / tutuşturma | to kindle / kindling | lighting or relighting a flame |
| taze alev | fresh flame | struck with a match: takes the sky's hour |
| alevden alev | flame from flame | takes the other flame's hour |
| mercekle tutuşturma | kindling through a lens | takes the lens's hour |
| Gök | Sky (rim choice) | kindle with the sky's current hour |
| kısık alev | low flame | walking Lokum, reach 1.2 m |
| açık alev | standing flame | settled Lokum, reach 3.0 m |
| sessiz havuz | quiet pool | a pool at the sky's own hour |
| zerre halkası | mote ring | the glints at a pool's edge |
| saat sesi | hour voice | the ambience a pool carries |
| cam (fener camı) | glass | shows a flame's band |
| bant | band | one of seven hour colours |
| oda | room | hour-light never leaves its room |
| gölge (saat gölgesi) | shade (time-shade) | where an occluder or Lale blocks a pool |
| buraya ait | of the place | opted in to local hours (`of_place`) |
| sayaç | counter | a thing that counts time (incense ember) |
| söndürmek | to put out | blow out, snuff, pinch |
| sabit alev | fixed flame | cannot be put out (Grandpa's lantern) |
| saat vanası | clock valve | IX gas lamps: catch only from a dusk flame |
| ipucu yürüyüşü | hint walk | Lokum's 45 s hint with a preview |
| kibrit kutusu | matchbox | Lale's tool for fresh flames |
| mum | taper | hand flame, reach 0.8 m |
| fenerci sırığı | lamplighter's pole | hand flame, reach 1.0 m |
| bayram fenerleri | festival lamps | the finale's five lamps |
| Şafak · Öğle · Mavi Saat · Akşam · Gece Yarısı | Dawn · Noon · Blue Hour · Evening · Midnight | the v1 lenses |
