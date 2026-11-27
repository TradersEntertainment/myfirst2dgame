# Entry C — WORLD AS PLAYGROUND · "Kur ve Koş" / Set the Hours, Run the Road

Designer C, design contest for the action layer, 2026-11-27. Starting point: **movement first, almost no
striking.** The pleasure is getting across a place. The hours Lale carries and leaves behind change what the
place lets her body do: what is taut or slack, frosted or dry, open or shut, out or put away. The fun is a
route you build and then run.

Marks: **[S]** = sourced (through the research digests in this folder), **[D]** = my arithmetic from sourced
numbers, **[P]** = my proposal, to be tuned in the feel lab, **[?]** = I am not sure; the note says what would
settle it.

*Kurmak* in Turkish means to wind a clock, to set a table, to pitch a tent and to build. Grandfather *kurdu*
the town's clock every morning; the game ends on *"Bu sabah ben kurdum."* This design is about the other
meanings of the verb: Lale **sets** a place's hours, then **runs** what they built.

---

## 0. The pitch in three sentences

Lale is a grounded, quick woman in a long coat who runs, jumps, catches ledges and lines, slides on frost and
bounces off canvas, and every one of those surfaces is a thing a town puts out or puts away at a certain hour:
the café rolls its awning down for the balloon crews before dawn, sheets go out on the line at noon, the tea
house sets its stools down at dusk. Because every flame keeps the hour it was lit with, Lale can **lay** hours
on a street (a lamp here at noon, the tortoise there at dawn, the sky turned to evening for everything in
between) and the street becomes a road that exists at no single hour of any real day. Then she runs it, in
one breath if she is good, and the place answers each hour she crosses with its own sound, so that a clean run
through a street of four hours is heard as a whole day passing under her feet.

---

## 1. The pleasures, and where each comes from

| Pleasure | Where it comes from | When the player first meets it |
|---|---|---|
| **Body joy (flow)** | A jump that leaves the ground in one core step, a run with weight and no lag, coat and braid that answer every turn, a canvas awning that throws her up with a deep *dümm*, frost that takes her feet into a long slide. Tuned from the research numbers (§3). | **The first ten seconds** of the game: the stepped lane down from the bus stop at 05:17, three low walls, one jump, one slide on a frosted marble step (§6.1). |
| **Mastery** | Two grades of every link (an ordinary and a clean bounce, swing release, slide-jump, vault); run-up that decides jump length; a chain that builds speed; the lead you must give an hour before you reach it. | Minute 2; still being learned at hour 3. |
| **Authorship** | Every traversal space (*geçit*) has at least two hour-sets that make a road, and the high lines need a third. The player's route is the player's. | Chapter I (the rope on the fairy chimney, §6.2). |
| **Surprise** | The town performs under her: a shopkeeper's hand unhooks an awning and it unrolls just as she reaches it; a sheet snaps out on a line; a stack of stools comes down into a row of stepping stones; a clock hand ticks to a new hour with her standing beside it. | Every time a laid hour arrives. |
| **Rhythm** | Lamps at authored spacings, islands of a kept hour and gaps of the sky's hour alternating; the hour voices layering in a chain; Lokum's slow pace (≈ 0.6 m/s) setting a sprint-and-wait pulse. | Chapter I onward. |
| **Recognition (the adult one)** | The run is made of other people's hours. A street of neighbours who never share an hour becomes, for four seconds, one road a woman can run along. The design makes the theme physical without a word. | IX, then F. |

No points, no ranks, no letters, no counters on screen. Everything the player is told about how well she did
is in the world: speed, height, the coat, the carried flame streaming, the chord of hour voices, and where
she can now reach.

---

## 2. The verbs

Lale has one fire verb (*dokun*, touch) and a small body kit. **No double jump, no wall run, no air dash,
no flips.** Everything she does, a fit woman of thirty-one who grew up on these roofs could do, a little
better than most.

### 2.1 Inputs

| Verb | Keyboard + mouse | Gamepad (Xbox layout) | Notes |
|---|---|---|---|
| Move: walk / run | A / D (run); hold **Shift** to walk | Left stick: walk below 0.6 deflection, run above | Interiors and shiver zones ease the cap to walk over 0.6 s (§8) |
| **Jump** (hold for height) | Space | A | Variable height; run-up decides distance |
| **Catch** (ledge, line, rope, beam) | automatic | automatic | Hands catch when within reach and moving toward the hold; never while Down is held |
| Climb up / vault | W, or Space while hanging | Stick up, or A while hanging | Holding Jump through a low lip = vault (keeps speed) |
| Drop / crouch / slide | S or Ctrl | Stick down or B | Running onto a slope + crouch = slide; on a hold = let go |
| Swing pump | A / D in time with the swing | Left stick in time | Only on slack lines and ropes |
| Swing release | Space | A | Two grades (§3.6) |
| **Dokun / Touch** (pass a flame in motion; also all of R10's E) | E, or **left mouse** | X | In motion: a flick of the hand flame to a wick in reach; standing: the existing kindle and flame-meeting |
| Put a flame out | hold E (0.6 s) | hold X | Unchanged (R10) |
| Lokum: come / go / **pick up** | Q | Y | Q within 1 m of a following Lokum lifts him into the pack (§2.3) |
| Astrolabe (raise, turn, choose) | hold Tab or **right mouse**; A/D or wheel; W/S | hold LT; stick / LB / RB; stick ↑↓ / D-pad | **Only while standing on the ground** (change C4) |
| Book / pause | J / Esc | View / Menu | Unchanged |

The keyboard layout is complete without the mouse; the mouse is an option for the touch and the astrolabe.
Every timing window below is the same on both devices; the keyboard's run is always full speed, so the walk
is a held modifier, the way many keyboard platformers do it.

### 2.2 The numbers that define the feel (120 core steps per second)

All [P] unless marked, built on `research_feel.md` §1–3 and §13.

**Ground**
| | Value | Steps | Source of the choice |
|---|---|---|---|
| Walk | 1.4 m/s | — | research_feel §1 |
| Run | 3.4 m/s | — | ibid. (Limbo band, scaled to an adult) |
| **Flow cap** (only inside a chain, §4) | 4.4 m/s | — | +30 %: the reward for a clean line |
| 0 → run | 0.18 s | 22 | Venturelli 60–100 ms for arcade; we want weight [S → P] |
| Run → stop | 0.15 s | 18 | avoids Mario's 0.46 s [S] |
| Turn-around | 0.22 s, 0.12 m skid | 26 | Limbo 0.23 s [S] |
| Turn bonus (reactivity) | +75 % acceleration when input opposes velocity | — | "limpness" article [S] |
| Stick: circular deadzone 0.30, clamp to 1, blowback filter 3 steps | — | 3 | DiGRA 2016 [S]; filter [P] |

**Jump** (`g = 2h/t²`, `v0 = 2h/t`)
| | Value | Steps |
|---|---|---|
| Running jump apex (feet) | 0.90 m at 0.38 s → g_up 12.47 m/s², v0 4.74 m/s [D] | 46 to apex |
| Standing jump apex | 0.50 m (v0 3.53 m/s) [D]; standstill assist: 70 % of run speed if the stick is held (Psychonauts 2 [S]) | — |
| Take-off speed from run-up | linear 3.53 → 4.74 m/s over 0 → 3.4 m/s; **flow** extends to 5.00 m/s at 4.4 m/s (apex 1.00 m) [D] | — |
| Fall gravity | ×1.8 = 22.4 m/s² | fall from 0.9 m ≈ 34 |
| Release cut | after 6 steps minimum, g_cut = v0²/(2·0.35 m) ≈ 32 m/s² → min jump 0.35 m [D] | 6 |
| Apex band | ×0.65 gravity while \|vy\| < 0.8 m/s and Jump held (+≈ 0.08 s of hang) | — |
| Terminal fall | 9.5 m/s | — |
| Air control | 35 % of ground acceleration; may brake to 0 and reverse to 0.8 m/s, never more | — |
| **Running jump length** (flat, Jump held through the apex band) | ≈ 2.5 m at run, ≈ 3.4 m at flow [D: air time 0.74 s at run, 0.78 s at flow] | — |
| Coyote time | 0.117 s, first 0.083 s at ×0.3 gravity | 14 (10) |
| Jump buffer (also Touch, Catch-drop, Release) | 0.117 s | 14 |
| Head-corner correction | up to 0.20 m sideways | — |
| Ceiling grace | variable jump kept if a ceiling is hit in the first 0.05 s | 6 |

**Holds**
| | Value |
|---|---|
| Hand reach above feet | 2.05 m standing; catch box 0.30 m wide, 0.25 m tall at the hands |
| Ledge mantle | 0.40 s (48 steps); Jump cancels after 0.20 s into a hop off the lip |
| **Vault** (Jump held, lip ≤ 1.1 m above the feet, speed ≥ 2.4 m/s) | 0.25 s (30 steps), keeps 85 % of speed |
| Shimmy along a ledge | 0.9 m/s |
| Hand-over-hand on a taut line | 1.1 m/s; Down drops, Jump from a line = a 0.45 m hop off |
| Slack line / rope swing | pendulum of the authored rope length; pump adds 0.6 m/s² of tangential acceleration when pushed with the swing |
| Momentum storage | jumping off a moving thing (cart, lever, boat) adds its velocity for 0.10 s after it stops (Celeste [S]) |

**Landing**
| Fall height | Recovery (any input cancels after) | Body |
|---|---|---|
| < 1.5 m | 4 steps | knee dip 0.05–0.15 m ∝ `min(vy/9.5, 1)`, coat slaps down |
| 1.5–2.5 m | 14 steps | deeper dip, a hand to the ground |
| 2.5–4.0 m | a roll, 0.5 s, accepts a buffered jump at 0.3 s | — |
| > 4.0 m onto ground | a hard landing: crouch 0.8 s, breath | no damage, ever |
| into a **void** (ravine, canal, sea) | ≤ 0.6 s cut back to the last safe foothold (§5.3) | — |

No non-uniform scaling of the body: the pose and the coat do the squash and stretch (research_feel §5).

### 2.3 Fire in a climbing woman's hands

Lale needs two hands to climb. A held taper or the pole rides in a brass **wick clip on her satchel strap**
whenever she catches a hold, and comes back to her hand when she stands (no input). The gameplay flame point
(R3.1) is the hand offset when her hands are free and the strap offset (root + 1.35 m, 0.1 m behind) when
they are not; **Touch works from both** (from the strap it is a shoulder brush). The pole is carried
across her back on its sling while she climbs; it can only touch from her hand (it is 2.4 m long).

Lokum rides in the **pack** for traversal: Q within 1 m of a following Lokum and she lifts him in (0.6 s,
both hands, a grunt; he withdraws his head). In the pack his flame is the walking 1.2 m flame of R3.1, but
see change C1: a moving flame lays no hour on the traversal kit. Q again sets him down, or sends him to a paw
mark in reach as today.

---

## 3. Strike and combo

This design has almost no striking. It has **one contact verb** and many **links**.

### 3.1 What can be struck: only a wick

**Dokun** (touch) is the action layer's only strike: a flick of the carried flame to a wick in passing. It
works at run speed, in the air, hanging, swinging. Reach: the wick within **0.6 m** of the hand flame point
at any step in which the press is live (pressed this step or buffered within 14 steps). The rule is R2,
unchanged: the unlit takes, and of two burning flames the younger gives. The flick takes 0.12 s of the upper
body (an additive layer; the legs keep running). It is never automatic: brushing past a lamp does nothing.

Why only a wick: a woman who carries fire for a living does not hit things. What the player feels as "impact"
in this design comes from **landing on the world**: the canvas, the line, the stool, the hand on a ledge.
Those are the hits; there are dozens a minute.

### 3.2 The bounce

Canvas (awnings, a drying balloon envelope, a fishmonger's tarp, a stretched sail) is the bounce surface.
It is a real thing towns put out and take in, so it exists only at the hours when it is out.
- **Ordinary bounce:** landing on canvas throws her up at `v_out = max(0.75 · v_in, 4.0 m/s)`.
- **Clean bounce** (*tam sekme*): Jump pressed within ±6 steps of contact (a 0.1 s window):
  `v_out = clamp(1.0 · v_in, 5.6, 7.0) m/s` [D: apex 1.26–1.96 m at g_up]. The canvas sags deeper, a
  4-step hit-stop, a fuller *dümm*.
- **The same canvas twice in one chain** gives only an ordinary bounce. Height cannot be farmed; a high line
  needs a *sequence* of different things.

### 3.3 The links

A **link** is any contact with the town's things during a run: landing on or bouncing off a traversal prop,
catching a hold on one, riding one, sliding on one, or touching a wick. Each link has two grades:

| Link | Ordinary | Clean (*tam*) |
|---|---|---|
| Bounce | landed | Jump in the ±6-step window |
| Swing release | released anywhere | released with the rope within ±10° of 45° forward of vertical: +1.0 m/s up, full tangential speed |
| Slide-jump | jumped off a slide | jumped in the last 18 steps (0.15 s) of the slide surface: slide speed kept (cap 6 m/s) |
| Vault | mantled | vaulted (Jump held through the lip) |
| Catch | caught and stopped | caught and left within 0.25 s (a hop or a drop to the next hold) |
| Ride | stepped off | jumped off at the top of the ride's stroke (momentum storage) |
| Touch | flame met | flame met without breaking stride (the press buffered before reach, not after) |

### 3.4 The chain: *Bir Solukta* (In One Breath)

**Start.** A chain starts when Lale leaves the ground at run speed (≥ 2.8 m/s) and makes a link before she
next stands on plain ground for more than 0.4 s. Plain ground is ground that no hour changes.

**Grow.** Each link keeps it alive. Three things grow, all felt, none shown as numbers:
1. **Speed.** Each *clean* link adds 0.15 m/s to her run cap, from 3.4 to the flow cap of 4.4 m/s. At flow
   her stride opens (a second run cycle), the coat streams, and the running jump grows from 2.5 m to
   ≈ 3.4 m. That is the only mechanical reward, and it is the one that matters: **the high lines need it**.
2. **The day.** Each link is made on a thing living by some hour: the sky's, or a flame's. The **first link
   on a thing living by a new hour** adds that hour's **hour voice** (R7.1) to a sustained chord that runs
   under her: the dawn chorus, the noon insects, the swallows of sunset, the blue hour's city, the crickets
   and far tea glasses of evening, the night hush. Each new hour arrives one step higher in the place's scale.
   Repeated hours add nothing. A chain across four hours is heard as a day. This is the combo's grammar,
   and it is the rule's: the hours in the chord are the hours of fire she and others left in that place.
3. **The flame.** The carried flame (in hand or on the strap) streams longer with speed: a trace of light,
   not a speed line (research_feel §11).

**Decay.** The same prop twice adds nothing; standing still ends it; there is no timer on the chain except the
0.4 s of plain ground.

**End.**
- **Settled** (*durak*): she comes to a stop inside a flame's pool (a lamp's, Lokum's). The chord resolves into
  that pool's hour voice and fades over 1.5 s; one low, long exhale of rumble. This is the "bank". It also
  means **every run ends at a light**, in stillness: the design's quiet is built into its reward.
- **Spent**: she stops anywhere else. The chord fades in 0.6 s. Nothing lost; nothing banked.
- **Broken**: a fall to plain ground from > 1.5 m, a stumble, a bump from a cart. The chord stops mid-note:
  silence, then the place's own ambience. That silence is the only "punishment", and it is felt.

**What it gives**, beyond the run itself: access. Every *geçit* has one or two **high lines** (*yüksek yol*)
that need flow speed and the right set of hours: they reach the "secrets for those who look" of
`DIRECTION_V2.md` §4.6 (a cushion on a roof, a date scratched on a chimney pot, a tea glass on a ledge no
adult reaches, a child's chalk arrow). Nothing on the progress path ever needs a chain.

### 3.5 The skill ceiling

- **Hour 0:** run, jump, catch. Every progress road works at run speed with ordinary links.
- **Hour 1:** clean bounces, vaults, slide-jumps; the first high lines.
- **Hour 2:** **the lead** (*öncü*). A lit lamp's pool grows over 0.8 s, then its things perform after their
  dwell (C1). At run speed that is about 3–5 m of travel. Pass-lighting a lamp *before* she needs it, from
  the right distance, so that the awning drops just as she arrives, is the game's equivalent of leading a
  target. It is learnable to the step and never random.
- **Hour 3:** **the relay** (*devir*). R2.2 means that touching a burning lamp that is younger than her
  carried flame gives *her* its hour, and her flame, now the youngest, gives that hour to every later lamp
  she touches. So the order in which she touches a row of lit lamps decides which hour floods it. A run that
  *rewrites the street as it crosses it* (light the dawn lamp on the way up so that the return is a slide
  over frost; take the noon from the third lamp so that the fifth throws out its line for the way back) is
  the deepest play in the design, and it is the signed rule doing all the work.

---

## 4. Fusion with the hour rule

### 4.1 What the hours give a body: the band grammar

Every traversal prop is **one object in two or three states** (research_worldstate §9.3: perfect
alignment), each state a familiar routine readable in silhouette and in greyscale. Its states are keyed to
the seven bands of R7.1, like every other `of_place` object. The shared kit (≈ 12 types, skinned per place):

| Band | What the town is doing | What that gives Lale |
|---|---|---|
| 0 gece (23–04) | everything put away, stacked, shut, chained | **tall and vertical**: stools stacked into a climbable pillar, closed shutters with iron bars as grips, boats drawn up as low steps, carts parked as boxes, empty streets (no crowds) |
| 1 tan öncesi (04–05:45) | frost, still air, bakers and crews up first | **slick and still**: frost on stone and tile (slides, cannot run up), the crews' café awning down (bounce), slack tethers and lines (swings), the baker's boards on trestles (steps) |
| 2 şafak (05:45–08:30) | frost melts, the breeze rises, early work | **grip and lift**: dry steps, taut tethers (diagonal climbs), carts rolling their lane (rides, and bumps), the shaduf and the well-sweep working (levers that lift) |
| 3 gündüz (08:30–15:30) | everything open and out | **soft and horizontal**: awnings down (bounce), laundry out on taut lines (hand-over-hand; a sheet is a soft catch), doors open (pass through), snow slumped (low), market crowds (slow lanes) |
| 4 akşamüstü (15:30–19:30) | taking in | **swinging**: laundry in, lines slack (swings), awnings half rolled (slopes to slide), swallows on the wires (scatter, no effect) |
| 5 mavi saat (19:30–21:00) | homecoming | **arriving**: boats moored at the pier (stepping stones), gas-lamp arms swung out with the lamplighter's ladder against the post, doors open for the people coming home |
| 6 akşam (21–23) | setting out the evening | **low and scattered**: stools and tables down (stepping stones), shutters half (ledges), doors closing (walls) |

And the **clock hands** of every hero clock (R6.6: they step, with a 0.15 s tick-blink): a tower face 4 m
across has an hour hand 1.4 m long that is a ledge when it is within 35° of horizontal, a slide when steeper,
nothing near vertical. The flame's hour is literally the angle of the floor. (Only the hour hand is a hold;
the minute hand moves with it but is too thin.)

Lale, Lokum, people and animals are never surfaces (R6.2; and nothing living is stood on).

### 4.2 The three kinds of light in a run

1. **The sky** sets every traversal prop that no settled flame reaches: the *gaps*. Turning the sky is the
   one global lever. It changes all the gaps at once and never the islands.
2. **Settled flames** (lamps, lanterns, a settled Lokum, a taper held still) are the *islands*: each keeps
   its hour, however the sky turns. Because fire does not forget, the islands are the only parts of a road
   the player can count on while she turns the sky to make the rest.
3. **Moving flames** (a taper in a running hand, Lokum walking or in the pack, the hooded pole) lay **no**
   hour on the traversal kit (change C1). They carry hours from island to island, and that is all.

So a road is built in three moves, each one a verb the game already has: **light the islands** (kindle
Lokum, carry to lamps, the relay), **settle Lokum** where no lamp is (paw marks), **turn the sky** for the
gaps. Then run it.

**"Hours are laid, not worn."** This one sentence keeps the design away from Unbound's circle around the
player and from every whole-screen toggle (research_worldstate §8): no hour ever moves *with* Lale while she
moves, and nothing she does in the air changes the world beyond the one wick she touches.

### 4.3 Why it would not work without the rule

Remove "fire does not forget" and a lit lamp would follow the sky: there would be one hour on the screen,
the street would have one state, and the design would collapse into a two-state toggle platformer, the most
crowded space in the research. Remove "the younger gives" and there is no relay, no order, no hour-3 play.
Remove "of the place" and the islands would be bubbles. Every pleasure above stands on one of the signed
rules.

### 4.4 Changes to `MECHANIC.md`, each argued

**C1 · New R6.10 *Yol nesneleri* (traversal things).** `of_place` objects of class `traversal` change the
play plane's collision with their state. They differ from other `of_place` objects in four ways:
1. **Only settled light counts.** A pool counts for a traversal object only if its flame point has moved
   less than 0.10 m in the last 0.30 s (36 steps). Lamps always count; a settled Lokum counts; a walking
   Lokum, Lokum in the pack, and a moving taper do not; a taper held still for 0.30 s does ("holding the
   taper up to it"). *Argument:* without it, Lale's hand and Lokum's pack would be a bubble of another hour
   around the player (Unbound), states would flicker under a running body, and route-building would be
   replaced by brushing. It also makes the islands the only source of kept hours, which is what makes
   building a road a decision. It changes nothing for puzzles: actors keep R6.5.
2. **Dwell 0.30 s, anticipation 0.25 s.** The local hour must hold 0.30 s at the anchor (36 steps; actors
   need 0.5 s, but a road must answer faster), then the object plays a 0.25 s **telegraph** (the shopkeeper's
   hand on the awning hook; the stack tipping; the sheet lifted to the line), then its collision changes on
   the step the telegraph ends. *Argument:* the research puts a whole-world change at ≤ 0.7 s (Rift Apart
   [S]); a single prop at 0.55 s after its hour arrives is under that, and the telegraph is the "peek"
   that makes the change fair (research_worldstate §9.3). The feel lab must confirm 0.30 + 0.25 or shorten
   it [?].
3. **Never from under her.** A state change that would add or remove collision inside Lale's box, under her
   feet or in her hands is held **pending** and applied on the first step her box no longer touches the
   object; the telegraph waits with it. *Argument:* Hue, Lightmatter and Unbound all had to learn this
   (research_worldstate §8, item 8). It is a pure function of step state: natively testable.
4. **Hysteresis +0.3 m (R3.5) and the 0.25 m nearest-flame margin (R5.2) apply unchanged.**

**C2 · R2.1 extended: the flames meet in motion.** "Flames meet when Lale uses a held taper or pole…" gains:
*"at any speed, in the air or on a hold, by Touch, when the wick is within 0.6 m of the flame point at a
live press."* *Argument:* the rule does not change, only the gesture; it is what turns lighting into an
action verb (research_worldstate §4: the best switch games make the switch a verb inside the movement). It
is never automatic, so IX2 cannot be flooded by accident.

**C3 · R1.4 clarified: a flame that takes has just been kindled.** When a flame takes an hour from another
(R2.2), its kindling step is the step of the meeting, so it is now the youngest flame in play. *Argument:*
R1.4 already says kindling a burning flame replaces its hour; this sentence only states what follows, and
the relay (§3.5) depends on it. Without it the relay is undefined. The research scout flagged it as "to be
confirmed"; I confirm it here.

**C4 · R10: the astrolabe is raised only standing on the ground.** Raising it brakes Lale to a stop in
0.2 s; it cannot be raised in the air, on a hold, sliding or riding. *Argument:* (a) the taken ground of
research_worldstate §8.1 is a global flip on a jump or a strike; ours stays a deliberate, still act; (b) it
**builds the quiet into the controls**: setting is stillness, running is motion (§8); (c) it keeps the
validator's search finite: the sky changes only at standing nodes.

**C5 · R1.5 (proposal, may be dropped): water puts out a hand flame.** If Lale falls into water, a taper or
the pole's wick goes out (it returns to its bundle, as when spent). Lokum's candle is behind glass and stays
lit. *Argument:* it is a cause, not "going out by itself"; it gives water gaps in IV, IX and XII a cost that
fits the theme (walk back to a burning flame, research_adult-action §2: "lose a capability, not a life");
K3 and K8 hold (bundles are endless, the islands keep their hours). Against: it is the first exception to a
clean rule. If the judges prefer the rule clean, drop C5 and water is only a cut-back.

**C6 · K7 extended, new validator rules.**
- **V18 Reachability with hours.** For each *geçit*, the validator builds a graph whose nodes are standable
  surfaces and holds and whose edges are moves computed from the fixed movement numbers of §2.2 (the jump
  arcs are deterministic parabolas), each edge labelled with the states it needs. Searched together with V14's
  flame graph, it proves (a) every progress road is buildable from any reachable state (K4), (b) **every
  progress road needs no clean link and no flow speed**, (c) no road bypasses a puzzle's walls.
- **V19.** Traversal objects never feed a trigger (as V10 for Lale's shade). Reaching a place may; how it is
  reached may not.
- **V20.** Every *geçit* has a walk back to plain ground from every node (no stranding: the K6 promise for a
  free body).

**C7 · R6.9 "rail gates" become "lane gates".** The free body moves in the play plane; depth is still a
graph
of authored lanes (front step, street, back wall) joined at doors and stairs, and an hour gate is still tested
on entry. *Argument:* DIRECTOR_NOTES §5 already moved the player off the rail; this is the minimum text.

**Kept on purpose:** no mixing of hours; only light is added (R6.4 — a noon pool at night hangs the sheets
out, so a night run can use a noon line without daylight); lenses kindle only Lokum (R2.3); nothing goes out
by itself (no wind, no burn timer: the opposite of Candleman); things that count time hold still in a kept
light (R6.7) and **traversal mechanisms that count time** (the X incense clock's weights, XII's clockwork)
therefore also hold still in a kept light — a frozen weight is a ledge.

---

## 5. Opposition

### 5.1 What presses against her

Nothing that lives. **The town is not against her; it is busy.** The opposition is the world's indifference,
in four layers:
1. **Gravity and distance.** Gaps, heights, a run-up that is too short. The plainest opposition, and the one
   that makes the body matter.
2. **Routines on their own lanes.** At their hours, things move along their paths: the potter's cart rolling
   out at dawn, a market crowd at noon, the shaduf's pole sweeping, a mill wheel turning, doors sliding shut at
   nine. They bump, slow or block; they never hurt. A bumped Lale stumbles (0.5 s), the chain breaks. Each is
   also a tool at another hour, or in another hour's light (the cart is a box to climb at night; the crowd is
   gone at midnight; the wheel stops in a night pool and becomes a ladder). Changing the hour is the answer to
   every obstacle: **the opposition is made of the same stuff as the solution.**
3. **The sky can give only one hour to all the gaps.** The real adversary of route-building is the rule
   itself: every hour the sky gives takes another away (I3's "calm or light, never both", generalised). The
   player beats it with islands.
4. **One running clock per set piece.** In each chapter's set piece, one mechanism keeps its own time and
   does not wait: the Orloj's procession, the tide, a balloon lifting, the incense weights falling. It moves
   on the sky's time (R6.7), and Lale can slow its parts only by laying a kept light on them. That gives each
   set piece pressure without a timer on the screen and without anything that hunts her.

### 5.2 Why not killing, why not monsters

The research is unambiguous that emotional games are praised for their movement and blamed for their arenas
(research_adult-action §1), and that grief-monsters are now the most crowded space there is. A town that
does what it does at its hours is new, adult, true to the subject (time going on without him), and it costs
no enemy rigs.

### 5.3 Failure and retry

- **Lale never dies.** A fall in town lands in the street; she gets up and walks back. A fall into a void
  (a ravine, a canal, the sea) is a ≤ 0.6 s cut (a dip to black, the sound ducked) to the **last safe
  foothold** (the last ground contact flagged `safe`, recorded per step). No counter, no screen, no
  animation of harm.
- **Retry is the rule.** Because fire does not forget, *every hour she laid is still where she left it*.
  A failed run costs the run, never the setup. Turning back to try again is free in exactly the way the story
  says it is not free for her: the kept hours wait.
- **Respawn is not load**: no voiced line or music entrance replays (Inside's rule, research_adult-action §2).
- **Assists** (an Assist page, named neutrally): game speed 70–100 %, clean-link windows ×2, swing release
  assisted, "a stumble keeps the chain", and **skip a set piece after five failures** (pause menu only).

---

## 6. Sixty seconds of play: Kapadokya, "Halat" (the rope), 05:40

Context: chapter I, minute 9. Cemal is awake on his bench; rope A, which holds the balloon down, is tied to an
iron ring on a ledge of a fairy chimney, 6.5 m up, at x 151. Lokum's candle carries 05:52 (dawn, rose glass)
from I2. The sky stands at 05:40: before dawn, lavender, still. Lokum is following.

The *geçit* (x 136–152): a **tuff ramp** rising 2 m (x 137–141), a **drying envelope's tether** from a post at
x 143 to a small balloon envelope lying over the crown of chimney B (y 5), the **crews' café** cut into
chimney B with a striped canvas **awning** at x 147, y 3, and a 2.4 m gap from chimney B's top ledge to rope
A's ledge on chimney C. Two paw marks: x 142.5 and x 148.

| t (s) | What the player does | What happens |
|---|---|---|
| 0–4 | Runs at the ramp from the bench, stick full. | Her stride lengthens from walk to run in a fifth of a second; the coat lifts behind her. The ramp glitters: frost, before dawn. Her feet go out from under her a metre up; she slides back down it on her heels, arms out, coat flaring, and stops at the bottom on one knee. A long *shhhh* of frost; a tick of high rumble. It is not a failure, it is a slide: it felt good. |
| 4–7 | Tries again with Jump. | A running jump onto the ramp, and the same slide back. She looks up at rope A. The café awning above is unrolled; the crew's tea glasses are on the counter; the tether hangs in a slack loop between the post and the envelope. |
| 7–11 | Stands, raises the astrolabe (LT), turns the sky to 05:50. | Camera eases back to the authored survey frame: the whole route in one shot. The sun's rim; the rose light washes the valley; the frost steams off the ramp; the breeze rises. The envelope on chimney B stirs and lifts, and the tether **snaps taut** into a diagonal from the post to the crown. And the café owner, seeing the crews go, unhooks the awning and **rolls it up**. Dawn gives two of the three things and takes the third. |
| 11–14 | Lowers the astrolabe. Thinks. Runs up the dry ramp (it grips), catches the tether. | Hand catch: a short sharp high-motor tick and a twang. Hand over hand up the diagonal at 1.1 m/s, the envelope breathing above. At the top, chimney B's café ledge: the awning is rolled. Nothing to bounce on to the upper ledge. She drops back to the ground (Down), a roll from 2.6 m. |
| 14–20 | Turns the sky back to 05:40. Q: Lokum to paw mark x 142.5 (by the tether post). | Lokum plods there in his own time; she stands and watches; nothing to hurry. He settles: low thump, the flame stands up, a 3 m pool of **rose dawn** blooms over the ramp's top and the tether post. The sky goes lavender everywhere else. The café owner, in the before-dawn crew hour, unrolls the awning again. In Lokum's rose island the frost on the upper ramp is gone and the tether stays taut, the envelope lifted in a wind that blows only there. |
| 20–23 | Lale stands still a moment. | The hour voices: lavender hush everywhere, the dawn chorus only in the small rose pool. The player *sees* the road: dawn here, before-dawn there. |
| 23–26 | Runs at the ramp. | The lower ramp (outside his pool) is frosted: she slides a metre, but at run speed she carries over the frost line into the island and the dry tuff grips. **A chain starts**: one link (the slide), the lavender hush joins the chord. |
| 26–31 | Leaps for the tether from the ramp's top. | Catch, and because she leaves it fast — two hands over, then Jump at the top — it counts clean; the rose hour joins the chord, one step higher. The breeze in the island lifts her scarf. |
| 31–34 | From the tether's top she drops onto the awning. | The striped canvas takes her with a deep *dümm*, a 4-step hit-stop, the low motor's weight then a high snap: she pressed Jump in the window. **Clean bounce**: up past the café sign to chimney B's top ledge, 1.9 m higher. Her speed builds. |
| 34–38 | Runs the top ledge, 4 m of it, and jumps the 2.4 m gap. | At plain run speed (2.5 m) she would just make it, toes on the lip: the progress road never needs a chain. Three clean links have her at flow (≈ 3.85 m/s, a jump of ≈ 2.9 m): she clears it by half a metre; she lands on rope A's ledge on one knee, a hand on the tuff. The chord holds two hours: before-dawn and dawn. |
| 38–44 | Stops. | She stands inside nobody's pool; the chord fades over 0.6 s (spent, not settled). Wind. She unties rope A from its ring: the loop falls, a long rope sound down the chimney (`rope_a`). |
| 44–52 | Looks around. A ledge higher up the chimney, out of reach, has a carved niche with a pigeon-house door and something on its sill. | The high line. She'll need flow speed from the café ledge and a clean bounce she cannot get with the awning rolled… or the awning *and* a taut tether at once, with the sky at dawn and Lokum before dawn at paw mark x 148 instead. The other hour-set. She will come back. |
| 52–60 | Drops down the far side, a slide down frosted tuff in the sky's lavender, onto the field. | A long slide, a slide-jump off its end in the last 0.15 s, a roll in the grass. Lokum is still on his paw mark, his small rose island glowing in the dark field. She walks to him. Q: she lifts him into her pack. His island goes with him, and the tether, behind her, goes slack. |

What was learned without a word: the sky gives one hour to everything; a flame keeps another where it
settles; **the road is made of both.** Ten minutes later, in I3, the same thought makes the shiver (a lavender
island of calm in a gold valley); the body already knows it, and the story says it.

The pigeon-house sill (the secret): a small brass tag, the kind the crews tie on envelopes, with a name in
Hıdır's hand and three dates crossed out. The fourth is not.

---

## 7. Chapters

### 7.1 P — Saatli, 05:17 (fixed; no astrolabe)

**What changes.** P teaches the body and lays the first hour on it. No sky turning, so the only hours are
05:17 (sky) and 18:47 (Grandpa's lantern, a taper from it, Lokum given it).
- **The first ten seconds** (from the bus stop down to the house): a stepped lane of whitewashed walls at
  05:17. Run, one jump over a low wall, a slide on a frosted marble doorstep that sends her coat flying, a
  vault of the garden wall into her own lane. On the walls, at the height of a child's hand, faded **chalk
  arrows**: a child's shortcut. Nobody washed them off. (The secret of P's first screen; never explained.)
- **P2** is unchanged as a puzzle. One traversal object is added inside Grandpa's 1.5 m pool: the workshop
  window's **canvas awning**, which he rolled down every evening against the low western sun. At 05:17 it is
  rolled; in his evening it is down. With Lokum carrying 18:47 settled at the step's paw mark (the P2 solution),
  the awning is down too, and a clean bounce off it reaches the workshop roof: an old cushion on the tiles,
  faded, facing the lantern bracket. She used to sit up here at sunset and watch him light it. Optional.
- **Set piece: "Kestirme" (the shortcut), ≈ 90 s, before P2.** From Lokum's step to the workshop door along
  the child's chalk arrows: garden walls, a lean-to roof, the baker's boards on their trestles (out at 05:17:
  his hour), a laundry pole, a frosted stair rail to slide, the plane tree's low branch. Lokum rides in the
  pack, his plain 05:17 flame changing nothing. It is pure movement in the sky's hour, quiet, with no
  pressure but the pleasure. It ends on the corner where Grandpa's lantern comes into view: she slows to a
  walk by herself, the run's sound drops away, and the honey pool's swallows are the only sound. The shiver
  of P2 follows two to three minutes later.
- Rumble in P: landings only. No chain chord until chapter I (a chain in P is silent: the hours are not yet
  known).

### 7.2 I — Kapadokya, arc 04:45–07:15

**What changes.** The first chapter with the astrolabe, so the first chapter where the player builds a road.
Two bands only (before dawn, dawn), which is the right size for the first lesson: frost and stillness against
grip and wind.
- **Kit:** frosted tuff (slide / grip), tethers (slack swing / taut diagonal), the crews' café awnings (down
  before dawn, rolled at dawn), drying envelopes (draped soft heaps you can land in / lifted), pottery carts
  (parked boxes before dawn / rolling their lane at dawn: a ride and a bump).
- **Set piece: "Halat" (§6), ≈ 60–120 s, inside I3 before the calm**: the rope on the fairy chimney. It
  rehearses I3's answer in the body ("keep one hour in Lokum, give the other to the sky") and ends two
  minutes or more before the shiver.
- **I4** gains a short climb: the balloon's rigging as it lifts (the wind is the sky's; the sky is at dawn),
  three holds and a catch on the burner frame. It is not a set piece; it is the exhale before the first ray.

### 7.3 IX — Prag, the Street of Four Hours (IX2) and around it

**What changes in the Street.** The four identical houses (x 70, 76, 82, 88) already share one kit (laundry
line, window box, cat on the sill, sun/moon sign). The kit gains its **traversal reading**, still one object
per thing:
- the **laundry line** between each house and the next: taut with sheets in the day band (hand-over-hand),
  slack in sunset (a swing), taken in at night (gone);
- the **baker's boards** at 70: out on trestles in the dawn band (steps up to the first floor sill);
- the **half shutters** at 82: half-closed in the evening band (ledges);
- the **puppeteer's swinging sign** at 88: out in her shop hours (18:30–20:30: a hold that swings);
- the **pulley basket line** above all four windows, the one Marta sends the rooster down: a rope the whole
  street long.

The puzzle is untouched: each lamp still gives one house its hour, and IX2 still latches on the four
residents at their windows. **Protected:** pass-kindling is never automatic (C2), and the Street's three
lamps hang at 2.2 m in front of the windows, so a relay across them needs three deliberate touches in the air;
the validator lists it as a known way to undo the street (harmless: K3, every lamp can be relit).

What the action layer adds is **the deepest optional chain in the game**: once the street holds four hours,
the line from the dawn boards at 70 to the noon line to the evening shutters at 82 to Marta's sign at 88
touches four hours, and a clean run across it sounds the dawn chorus, the noon insects, the evening crickets
and the blue hour's city in one rising chord. It is not required. The shiver (all four neighbours at their
windows) happens when the fourth lamp is lit, not when the street is run; a player who runs it afterwards
runs past four people who are looking at each other and not at her. That is the point, and it is not said.

**Set piece: "Değirmen Arkı" (The Mill Race), ≈ 120 s, between IX1 and IX2.** The way from the bridge to
the Street is along the Čertovka mill race: three mill wheels, the race's sluice footbridges, moored boats,
four bracket lamps on the house walls above the water. At the start (sky 19:50, blue) the wheels stand still
(the millers have gone home), the sluice boards are down, the boats are moored. The pole carries blue from
IX1. The road needs two wheels turning (the millers' **day** hour: a turning wheel's paddles are a moving
staircase up to the next bank) and the last stretch still blue (the moored boats). So: the noon pole (Noon →
Lokum → pole) and a **relay**: touch lamp 1 (unlit, takes noon), lamp 2 (unlit, takes noon), then lamp 3,
which is already burning with an old blue the lamplighter lit, and older than the pole, so the pole gives it
noon... and the third wheel turns and the boats under it cast off into the race. The player must decide the
order, or rekindle. The running clock: the **Orloj's eight o'clock procession** heard across the river (the
apostles pass the windows once an hour, 45 s of bells); a gate in the race (of the place, the lock-keeper's)
stands open while the bells sound and is shut after. Lay a kept light on the lock-keeper's hut and his gate
holds open. Ends at the foot of the Street, with the bells' last stroke dying away; IX2 is three minutes on.

### 7.4 The rest, briefly
- **IV Nil (noon):** shadowless glare, a hot white world; laundry and awnings out everywhere (the sky's noon
  is a playground already), so the chapter's road is about *taking things away*: a Dawn island makes the
  shaduf's pole **sweep** (a lever that lifts her 2.5 m in 1.5 s) and the reed boats put out (stepping
  stones at noon are gone). Set piece: the temple forecourt's light relay (IV3), mirrors as fixed objects,
  Lale climbing to each, with the falling counterweight of IV2 as the running clock.
- **X Japonya (evening):** **the stillest chapter.** One small *geçit*: snow drifts firm at night (steps),
  slumped in Noon (low, and the carved marks show). Few holds, slow precise jumps, no chain chord at all
  (snow eats sound). The set piece is the opposite of a run: X3's bell. The ember counts sky time; its five
  chime-weights hang on a frame and step down as it burns; **in a kept light the weights hold still (R6.7) and
  a still weight is a foothold** up to the round window's sill. The quietest climb of the game, done while
  time is stopped, which is what Lale wants most in this chapter; then she must let it run.
- **XII Kuzey (midnight):** the biggest set piece. The pier and the lighthouse at the turn of the tide (the
  tide is the sky's: as the sky turns, it rises). Boats moored in blue pools are the only steps across the
  harbour; the lighthouse gallery's storm shutters are open only in day light. The keeper's lantern (fixed
  20:00) is an island that cannot be changed: the run is built around a woman's grief that has held one
  hour for forty years. The one full-strength rumble of the chapter is the great lamp catching.
- **F Saatli:** see §9.

---

## 8. How the quiet survives

1. **The controls alternate stillness and motion.** Setting a road is still: the astrolabe only on the
   ground (C4), kneeling to kindle (1.4 s, input locked), waiting for Lokum at 0.6 m/s. Running it is
   motion. The player cannot do both at once, and every *geçit* is a short rhythm of the two.
2. **Every run ends at a light.** The chain banks only when she stops in a flame's pool; the reward for speed
   is to stand still in a lit place and hear its hour.
3. **Traversal is a fraction of a chapter.** Two or three *geçit* of 30–60 m per chapter, roughly a third of
   its play time [P]; the rest is walking, looking, and the puzzles that tell the story.
4. **Interiors and shiver zones ease the speed cap to walk** over 0.6 s, and switch off chain, hit-stop and
   rumble. No shiver in the game has an action input in it, except F's last, which is the absence of one.
5. **Sawtooth per chapter** (research_adult-action §8): the set piece ends two to three minutes before the
   shiver, so the shiver arrives in quiet.
6. **The place breathes in the runs too:** the coat, the braid, the hour voices, a cat watching her go by.
   A run is never a corridor; every *geçit* carries the three layers of detail (`DIRECTION_V2.md` §4.6), and
   the high lines lead to the secrets.

---

## 9. Story and tone

**Why movement belongs in a story about grief and time.** Grief, in this game, is living inside a kept
hour. The action layer lets the player feel the opposite, physically: a body moving *through* hours, never
staying in one. Running a street of four hours is the closest thing the design has to time passing. And the
road only exists because people's hours were kept: a woman runs across what other people refused to let go
of. The player feels it as joy long before she understands it as theme.

**Lale's body tells her story.** She grew up on these walls and roofs. She left at eighteen. In P she runs
the child's shortcut by its chalk arrows without thinking, and the body remembers what she will not say. The
coat is a city coat; the shoes are wrong for tuff; she is better than she expects to be. After XII she no
longer checks her watch (`GAME_BIBLE.md` §6); in this design she also no longer hesitates at the top of a
jump (a hesitation idle at ledge edges is cut from her set after XII). Nothing says so.

**F, the finale, is the design's full sentence.**
1. Lale hangs the five lamps (F1), and the town becomes the game's whole playground at five hours plus his
   evening: dawn's boards at the bakery, noon's awnings under the plane tree, the tea house's stools down,
   pigeons on the fountain garden's wall, the night's parked carts by the gate. The child's chalk shortcut,
   from the gate to the workshop, now runs through **every hour of the day**.
2. The player may run it (optional, never required). In one breath it is the fullest chord of the game:
   seven hours, every voice of the journey, rising across Saatli. That chord is shiver one (the town at five
   hours), **made by the player's run** if she runs it, heard standing still if she does not. And at the end
   of the shortcut, where the last chalk arrow points, the workshop door, his lantern, and a run that cannot
   bank: his 18:47 pool is the only flame in town in which the chord does not resolve. It stops, as if
   broken, though she did not fall.
3. She stands under it. **The last action of the action layer is to not move:** she cups her hands round the
   glass and the player holds the button. No rumble, no hit-stop, no sound but her breath. Shiver two
   follows the sunrise.
4. After sunrise, as the sky reaches each lamp's hour and its shutter closes, every traversal object in
   Saatli goes back to the plain morning. The tower stairs are climbed at a walk. The clock is wound by hand,
   forty-two clicks (`GAME_BIBLE.md` §7). Then free play: the whole day, the whole town, the plain sky's
   hours, a road that is only what a town does in one day, which is enough.

**Where the shiver comes from in this design:** not from the runs themselves, but from what a run makes
audible. A chord of hours is a beautiful thing to make with your hands; the moment it fails to resolve under
his lantern, the player understands, without a word, that this one hour was never part of the day.

**Tone guards.** No acrobatics beyond a fit adult (no flips, no double jumps); breath not grunts (one small
effort sound on a hard climb, never a shout); no celebration on a chain, ever; nothing alive is stood on,
struck, herded or chased; the town's people go about their hours and watch her with mild interest, like a
neighbour seeing someone climb a wall.

---

## 10. Feedback

### 10.1 Rumble map (two motors; low = weight, high = edge; values 0–1) [P]

Respecting ERM inertia (research_haptics §2): pulses ≥ 30 ms on the high motor, ≥ 60 ms on the low.

| Event | Low motor | High motor | Notes |
|---|---|---|---|
| Footsteps | — | — | none by default (ERM noise); an optional "texture" slider adds 0.06 high, 30 ms on wood only |
| Take-off | — | — | the response is visual and instant |
| Landing | `0.6 · min(vy/9.5, 1)`, 60–120 ms (∝ height) | — | harder lands rumble harder (Returnal [S]) |
| Roll / hard landing | 0.7, 150 ms | 0.2, 40 ms | |
| Catch (ledge, line) | — | 0.30, 35 ms | the hand closing |
| Line twang (taut) | 0.10, 70 ms | 0.25, 40 ms | |
| Swing | 0.12–0.30 by speed, 60 ms at each bottom of the arc | — | rhythmic texture (Celeste climb [S]) |
| Slide | — | 0.08–0.20 by speed, continuous while sliding | stops on leaving |
| Ordinary bounce | 0.35, 80 ms | 0.15, 40 ms | |
| **Clean bounce** | 0.50, 90 ms | 0.45, 50 ms | the "ready" snap players learn |
| Touch (flame meets) | 0.25, 120 ms after 0.40 high, 40 ms | | the *fwip*, then the *fwump* |
| Chain: a new hour joins | 0.20 swell over 200 ms | +0.05 per hour already in the chord (cap 0.40), 35 ms | the rising tick sequence (Android [S]) |
| Chain settled | 0.15, 300 ms fading | — | the exhale |
| Chain broken | — | — | **silence** |
| Clock hand tick under the hour | — | 0.35, 35 ms | |
| Lokum settles | 0.20, 100 ms | — | existing |
| Set-piece peak (one per chapter) | 1.0, 250 ms | 0.6, 80 ms | the only full-strength pulse in a chapter |
| Shivers, the lantern in F | — | — | **none** |

The core builds the envelopes and the mixer (max per motor, priority, cooldowns, player sliders) and emits two
numbers per frame; the shell plays them with two `PlayDynamicForceFeedback` handles (research_haptics §9–10,
signature to be confirmed on the owner's PC [?]). Accessibility: off switch, master slider, separate sliders
for *landings*, *holds*, *bounces*, *fire*.

### 10.2 Hit-stop (world time-scale in the core; input sampled and buffered through it)
| Event | Steps |
|---|---|
| Clean bounce | 4 |
| Touch in motion | 5 |
| A new hour joins the chain | 3 |
| Clean swing release | 3 |
| Set-piece peak | 12 |
| Cap per event / per second | 12 / 12 |
Never on landings (the knee dip does that work), never in quiet zones. This is a movement game: hit-stop is
seasoning.

### 10.3 Shake
Directional kicks only: a landing kicks the camera down (≤ 0.08°, one cycle, ≤ 0.12 s) ∝ height; a clean
bounce kicks up; a touch kicks nothing. Trauma shake only in set-piece peaks, capped at 0.5° and 0.05 m,
deterministic value noise in the core (research_feel §8). Slider 0–100 %.

### 10.4 Sound
Every action is three layers: body (coat, breath), contact (shoe on tuff, canvas *dümm*, line twang, stool
*tok*, frost *shhh*), and the world's answer (a pigeon lifts, a glass chimes, the café owner's murmur). Pitch
±0.08 with round-robin variants. The chain is the hour voices, not music; a new hour enters one step up the
place's scale (+1 semitone, ×1.0595, research_feel §10). A broken chain stops the chord dead, with the place's
plain ambience underneath. Silence before a big jump is allowed.

### 10.5 Camera
Platform snapping (the camera's height follows the last landing, not the arc), dual forward focus with a
0.4 s / 1.0 m threshold, look-ahead 1.0 m walking, 2.0 m running, 2.6 m at flow, attractors on flames and
Lokum (research_feel §6). **The survey frame:** raising the astrolabe inside a *geçit* eases the camera to
an authored frame that shows the whole route, so turning the sky shows every gap change at once. It is not a
preview: it shows the true present.

### 10.6 What keyboard players get instead of rumble
The same step carries the sound twin of every pulse (every row of §10.1 has a matching sound), the camera
kick of §10.3, the coat and the dust, and one optional addition: a faint vignette breath (2 % darkening,
120 ms) on hard landings and clean bounces, off by default. Timing windows are identical. Information never
travels only through rumble.

---

## 11. Cost

### 11.1 Animation clips for Lale (skinned, all with spring-driven coat, braid, scarf, satchel)
| Group | Clips | Count |
|---|---|---|
| Ground | run (with stride matching), flow run, run start, run stop, turn plant/skid (mirrored), walk ↔ run handled by blend | 5 |
| Jump | take-off left lead, take-off right lead, rise, apex, fall (pose loops) | 5 |
| Land | light, heavy (hand down), roll, hard landing crouch-and-breath | 4 |
| Ledge | catch to hang, hang idle, shimmy (mirrored), mantle, vault, drop | 6 |
| Line / rope | line catch, hand-over-hand, swing (forward/back key poses), swing release | 4 |
| Canvas | bounce ordinary, bounce clean (tuck) | 2 |
| Slide | slide standing, slide crouched, slide-jump | 3 |
| Ride | balance on a moving thing (cart, lever, wheel paddle) | 1 |
| Fire | touch flick (upper-body additive, ground), touch flick (air), clip taper to strap, take from strap | 4 |
| Lokum | lift into pack, set down | 2 |
| Bumped / stumble | 1 | 1 |
| **Total new for Lale** | | **37** |

Plus additive layers (lean ∝ acceleration, breath ∝ exertion; procedural). Existing clips reused: idle,
walk, kneel-kindle, blow out, astrolabe raise, push. **Lokum:** 2 (riding in the pack: head turns and
withdraws; climbing in/out is carried by Lale's clip). **Traversal props:** each of ≈ 12 kit types needs a
telegraph and a state change, mostly rigid-part animations on mechanisms (cheap); 4 involve a townsperson's
hand (awning hook, stools, sheets, the café owner): one shared "reach and pull" clip per townsperson rig.

### 11.2 New systems in the core (portable, natively tested)
1. **Free body in the play plane**: kinematic swept-box movement against authored 2D collision (segments,
   one-way platforms, ledges with lips, lines, slopes with friction classes), at 120 Hz; lane graph in depth.
   Every number in §2.2 as data.
2. **Traversal objects** (C1): band-keyed states, settled-light filter, dwell, telegraph, pending collision
   swap, hysteresis. Pure functions of step state.
3. **Touch in motion** (C2) with buffer; **relay** semantics (C3).
4. **Chain tracker**: links, grades, hour set, flow cap, ends; and the **hour-voice chord** in the audio
   director.
5. **Feedback mixer**: two-motor envelopes, hit-stop as a world time-scale, deterministic trauma/kicks.
6. **Safe foothold** recorder and void cut.
7. **Camera**: platform snapping, dual forward focus, survey frames.
8. **Validator V18–V20**: the movement graph from the jump parabolas, searched with V14.
9. **Assist settings** as core config, replayable in `st_sim`.

### 11.3 Level-design load
Two or three *geçit* of 30–60 m per chapter (≈ 17 in v1), each authored on a metric grid derived from the
numbers (2.5 m run gap, 3.4 m flow gap, 0.9 m jump, 2.05 m reach, 1.1 m vault). Each needs at least two
progress-free hour-sets that make a road, one high line, its secret, and a V18 pass. The ≈ 12 kit types are
shared across chapters and skinned per place (awning, laundry line, shutter, stool stack, boards on trestles,
cart, lever, clock hand, mooring boat, tether, snow drift, frost overlay). Estimate [P, low confidence]:
1–1.5 days of layout per *geçit* once the kit exists, 4–6 days for the kit.

### 11.4 The first playable test of the feel ("feel lab", inside the white test rig)
A 40 m chalk-white street: three bracket lamps, Lokum and one paw mark, the sky dial, and four kit types
(awning, laundry line, stool stack, frost on a roof). A proxy Lale with eight clips (run, jump rise/fall,
land, hang, mantle, line traverse, bounce). The core's free body, traversal objects and chain, with `st_sim`
scripts and an input-trace recorder; rumble through the two handles on the owner's pad. **Questions it must
answer:** (1) do people smile in the first ten seconds of the run and jump alone; (2) is 0.30 s + 0.25 s
from hour to solid fair at run speed, or does it need to be shorter; (3) given ten minutes and no
instructions, do testers build a road with an island and the sky and run it; (4) do they hear the chord as
"hours", or as music. It is a test rig, never shown as the game.

---

## 12. Risks (honest)

1. **Combinatorial level design.** Hour-dependent collision multiplies states; a *geçit* with 6 objects and
   4 hours can be broken in ways a human will not see. *Mitigation:* the shared kit, few objects per
   *geçit*, V18 as a hard gate. *Unsure* [?]: the cost of V18's search with free-body jump arcs; it must be
   prototyped early.
2. **Readability of "which state will this take".** The player must learn a band grammar (§4.1) before
   building roads. *Mitigation:* one band pair per early chapter (I has two), the survey frame, the same-kit
   rule, and familiar routines (everyone knows laundry goes out by day).
3. **Delay feels sluggish.** 0.55 s from hour to solid could feel like lag, not "lead". *Mitigation:*
   feel-lab tuning; the telegraph can shorten to 0.15 s; the dwell to 0.2 s.
4. **Tone drift toward parkour.** A heroine sprinting over rooftops can turn into an action-game cliché.
   *Mitigation:* the grounded numbers, no flips, the coat, breath, slow quiet stretches, every run ending in
   stillness, and the town reacting mildly.
5. **Free movement breaks puzzles.** Leaving the rail opens sequence breaks. *Mitigation:* V18 (c), walls
   around puzzle spaces, lane gates; puzzles stay latched (K1).
6. **The relay can undo the Street** or any careful setup. *Mitigation:* never automatic; harmless (K3); a
   clean dead-simple undo: relight.
7. **Chord as cheering.** If the hour-voice chord sounds like a score jingle, it breaks DIRECTION_V2 §2.
   *Mitigation:* use the place's real recorded ambiences only; no added instruments; test question 4.
8. **Animation cost**: 37 skinned clips with hand IK on ledges and lines, plus spring chains, is the biggest
   single cost; the hold clips need real hand contact or they read cheap. *Unsure* how far Tripo-rigged bodies
   take hand IK [?].
9. **High lines exclude some players.** They are optional and assisted (window ×2, speed 70 %).
10. **Mechanics that are only mine.** This entry has almost no striking; if the judges want impact as the
    owner's "vurma", it must be grafted (another entry's strike would sit on this movement kit without
    conflict: the kit has one contact verb and room for more).

---

## 13. Originality: neighbours and how this stands apart

| Neighbour | Closeness | How this stands apart |
|---|---|---|
| **Giana Sisters**, **Titanfall 2 Effect and Cause**, Mario ON/OFF, Celeste Core | world state decides the platforms | never a global flip; many hours at once, each owned by a flame that stays; the sky is continuous over 24 h and turned only standing still |
| **Unbound: Worlds Apart** | a zone of another rule decides traversal | **hours are laid, not worn**: nothing around the moving player changes the kit (C1) |
| **Closure**, Lightmatter | light decides what exists | light never makes floor; it changes what a town is doing, and the floor is a consequence (the awning is down because the shop is open) |
| **Celeste** (forgiveness numbers, chains of dashes) | feel numbers | no dash, no refills, no wall climb, no strawberries; a grounded adult body |
| **Tony Hawk's / OlliOlli** | chained links with two grades | no score, no multiplier: the chain is a chord of real hours and a speed, and it banks only in a lit place |
| **Ikaruga** | a combo defined by state | the chain rewards *variety* of hours, not repetition of one |
| **Mirror's Edge** (not in the digests; my own knowledge) | first-person urban flow, momentum through a city | side-on, a town at human scale, momentum earned from the town's own routines; no pursuers |
| **Sky**, Candleman, Zelda's torches | carrying fire | no burn budget, no checkpoints made of candles, no fuse puzzles: fire carries an hour, and the run is built from where hours were left |
| **Jusant** | traversal as the whole game, tone of quiet | no stamina, no climbing-hands scheme; holds come and go with a town's hours |

**What is ours:** a platformer whose surfaces are a town's daily routines; many hours on one screen, laid by
fire and kept; a road that exists at no real hour of any day; a combo that is the sound of a day, built from
the hours other people refused to let go of, which resolves only in a lit place, and does not resolve under
his lantern.

---

## 14. Rules card (one page, what a player could learn from)

> **KUR VE KOŞ · SET THE HOURS, RUN THE ROAD**
>
> **Koş, zıpla, tutun.** Run, jump, catch. The longer your run-up, the farther you jump. Hold Jump for
> height. Your hands catch ledges, lines and ropes by themselves.
>
> **Kasaba saatine göre yaşar.** The town lives by its hours. Awnings come down by day, sheets go out on the
> lines at noon, stools come down at dusk, frost lies before dawn. What is out, you can use.
>
> **Ateş, yakıldığı saati unutmaz.** Fire does not forget the hour it was lit. A lamp, or Lokum settled on
> a paw mark, keeps its hour around it however you turn the sky. The sky decides everything else.
>
> **Saatler yerleştirilir, giyilmez.** Hours are laid, not worn. Only a flame that stands still changes the
> things around it. Carried fire only carries.
>
> **Kur, sonra koş.** Set, then run. Light the islands, settle Lokum, turn the sky for the gaps. The astrolabe
> works only with your feet on the ground.
>
> **Dokun.** Touch (E / X) a wick as you pass to share your fire. The younger flame gives: touch a lamp lit
> after yours and you take its hour, and give it to every lamp you touch next.
>
> **Tam.** Clean. Jump as you land on canvas, let go of a swing at the right moment, leap at the end of a
> slide: you go higher and faster.
>
> **Bir solukta.** In one breath. Keep moving across the town's things without stopping and you will hear
> each hour you cross. Stop in a lamp's light to let it ring out.
>
> **Düşmek bir şey kaybettirmez.** Falling costs nothing. The hours you laid are where you left them.
