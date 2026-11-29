# Gündöndü / Sunturn — the action layer · "Tek Nefes" (One Breath)

Status: **binding** (revision 2, 2026-11-27, night), in the same way as `MECHANIC.md`. It replaces the
lead designer's synthesis of the same date after its stress test: three adversaries (the thumb; the rule
and the tone; the cost) filed 59 findings, and each one was accepted, accepted in part or rejected with a
reason (Appendix B). It stands on `DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md` ("İki Ruh") and
`MECHANIC.md` (whose changes are listed in §4.3 and written into it, dated). Record of the contest:
`docs/design/action/entry_*.md`, `research_*.md`.

For: a **designer** (§1–§8), an **engineer** (§3 rules A1–A14, §10, §13), an **animator** (§9). The
**feel lab** (§11, brief `docs/handoff/briefs/feel_lab.md`) is the first thing built from it.

Marks: **[S]** sourced through the research digests in `docs/design/action/`; **[D]** arithmetic from
sourced or chosen numbers; **[P]** a starting value to be tuned in the feel lab; **[?]** not sure, with
the test that settles it. Times in seconds and in **core steps** (1 step = 1/120 s = 8.33 ms). Scene space
as TECH_SPEC §3 (metres, +X right, +Y up, +Z into the screen).

Every number is a **starting value**, never a promise of feel. Nothing Unreal-side can run on this
machine; feel is judged only in the owner's hands on the owner's PC. `feel.json` (§10.1) is the single
source of every number below; the garden demo's `BodyParams` and the motion brief's assumed speeds are
superseded by it.

---

## 1. The pitch and the pleasures

### 1.1 The pitch

Lale carries her grandfather's lamplighter's pole through Saatli, and the pole is three things in one
hand: something to **jump with**, something to **strike with**, and something that **carries an hour**.
A sweep of the pole into a lamp is the rule's own moment: two flames meet and the younger one gives its
hour. A straight-down plant on polished iron throws her into the air; a running plant vaults her over a
gap. A run of contacts without coming to rest is **one breath** (*tek nefes*): in it she can take an hour
from one lamp and lay it on the next faster than the night can follow, and when her feet finally stop she
breathes out and the street answers behind her, window after window, at the hours she gave it.

In the evening the street has people's evening halves in it, the **karaltılar**. She does not fight them.
She lifts the night off them with the right morning hour, holds them with light, and leads them home.

**The thesis.** The action layer is **R2 ("the younger flame gives") played at speed**, in a body that is
a pleasure to move. Take the hour rule away and the strike is worthless, because the strike's only effect
on fire *is* the rule. The layer adds verbs, never a second rule system.

The player's grammar in two sentences (the whole tutorial; no screen shows them):
- **"Plant for height, sweep for fire."** Down + strike is height in the air and distance on the ground.
- **"A fresh fire paints; a capped pole listens."**

### 1.2 The pleasures

| Pleasure | Where it comes from | First felt |
|---|---|---|
| **Touch** | she leaves the ground within one step of the press; every contact holds the world for a few steps while the flame alone keeps moving; the struck lamp sways; rumble is written with the sound (§6) | second 3 (the first jump); Son Tur (the first strike, P) |
| **Mastery** | two grades of every timed input (plant, vault, socket hold), never a fail grade; reading which iron is in reach; copying and laying hours in the right order inside one breath | Son Tur; the Street at night |
| **Flow** | every contact leaves her moving: an air sweep on a fixture gives a small lift, a perfect plant keeps and adds speed, a breath survives a quick landing or a roll (the step link) | the first line of lamps |
| **Power in the body** | each link of a breath lengthens the **ember ribbon** that trails the pole tip and raises her run cap; every fourth link the place answers once | the first breath of four links |
| **Surprise** | the world answers *behind* her: a pool grows over 0.8 s (R2) and people react after 0.5 s (R6.5), so windows open after she has passed | Son Tur |
| **Rhythm** | not gated; a bounce cycle is about 0.7 s (a walking heart); each link plays the next note of the street's own iron (§6.4) | Son Tur |
| **The big move** | the running vault, and the release of a perfectly held socket | Son Tur (vault), the Street (release) |
| **Care** | the karaltı's face for a moment, turned to its own window; the calmed karaltı walking behind her at her pace | the first evening |

### 1.3 The first ten seconds, ten minutes, three hours

- **Ten seconds, no pole.** She steps off the night bus. A low garden wall: she jumps it. Take-off is
  instant, the coat flares, the landing is a small knee bend, a dull scuff and one soft low-motor pulse.
  That is all, and it must already be good.
- **Ten minutes.** The morning after the funeral is the body only: walk, run, jump, land, the garden steps,
  a handcart (P1–P2, MECHANIC's "morning is for thinking"). In P3 she finds the pole on his bench, its
  hood half-threaded under the loupe, and finishes his repair. After P4 comes **Son Tur**, his round down
  the tower lane: the first sweep rings a cold hanging bell, the first copy takes his lantern's 18:47,
  the first plant, the first vault, and his six lamps lit in passing (§8.1).
- **Three hours.** The verbs have not grown; what she can read has. Which lamp is younger than her pole?
  Which awning only rolls out at the baker's hour, and with it the iron arm she needs? Which morning hour
  does this karaltı need, and where can she find it in the street? The hook swing (A5) enters only if the
  lab shows the verbs go stale (§14 Q4).

---

## 2. The verbs, the inputs and every number of feel

### 2.1 The verbs

| Verb (TR / EN) | What it is |
|---|---|
| **Koş** / Run | grounded walk and run in the play plane |
| **Sek** / Jump | a grounded adult jump with variable height; distance grows with run-up |
| **Vur** / Strike: **süpürme** (sweep) | an arc of the pole: flames meet (R2), iron rings, bells sing, the night is lifted off a karaltı |
| **Vur** / Strike: **çakma** (plant) | in the air with down held: the pole straight down onto polished iron, and she vaults off it |
| **Atla** / Vault | on the ground, running, down + strike: she plants the pole and vaults |
| **Dik** / Plant at a socket | standing at an iron socket with a lit pole, down + strike, held: the pole stands as a lamp; let go to release |
| **Kapa** / Cap | a tap of the cap button: the pole's hood closes; its flame is out |
| **Söndür** / Put out | the cap button **held 0.6 s**, standing at a lamp or at Lokum: she snuffs that flame with the hood (R10) |
| **Asıl** / Hook | Tier 2, lab phase E only: the strike held near an authored hook catches and she swings (A5) |
| Astrolabe, kindling, Lokum | unchanged in meaning (R10, R11), only while she stands still (A13) |

### 2.2 Inputs

| Verb | Gamepad (Xbox layout) | Keyboard and mouse | Notes |
|---|---|---|---|
| Move | left stick (deflection below 0.6 walks) | A / D (run); hold **Left Shift** to walk | circular deadzone 0.30, clamped to length 1, blowback filter 3 steps [S→P] |
| Down (plant, vault, socket) | stick **within 35° of straight down**: y ≤ −0.5 and \|x\| ≤ 0.7·\|y\| | **S** | read only together with the strike; holding down on the ground never brakes (A1.6) |
| **Jump** | **A** | **Space**; **W** also jumps where W is not the astrolabe's (the feel lab) | variable height (A1.4) |
| **Strike** | **X** | **left mouse button** (J still works, unshown) | fires **on press**; aim is automatic (A2) |
| Strike held | hold X | hold LMB | at a socket: keep the pole planted (A12); after `lamps_ok`, at grandfather's lantern: cup and breathe in (M16) |
| **Cap** | **LB** tap | **right mouse button** tap (**F** also works; K still works, unshown) | LB turns the sky only while the astrolabe is raised |
| Vault / plant with one key | (down + X) | **Left Ctrl** or the **middle mouse button**: exactly S held with a left click | the shell holds "down" and "strike" while the key is held and presses "strike" once; the rule is not touched (`docs/handoff/briefs/keys_defaults.md`) |
| **Put out** | LB **held 0.6 s**, standing within 1.2 m of a lamp or Lokum | RMB / F held 0.6 s | with a taper in hand and nothing in focus: a tap pinches the taper out |
| **Hands** (pick up, open, push, lift, put back a taper) | **B** | **E** | E also does every standing fire act of R10 (kindle, meet) |
| Fire acts at Lokum (kindle, meet) | X at Lokum | E or LMB at Lokum | a standing strike-press at Lokum is the kneel or the dip, never a sweep |
| Astrolabe raise / turn / choose | LT / stick, LB, RB / stick ↑↓, D-pad | Tab / A, D, wheel / W, S | only grounded and slower than 0.5 m/s (A13) |
| Lokum come / go | Y | Q | unchanged |
| Book, pause | View, Menu | **Tab** in the feel lab (the book of `ITEMS.md`), Esc; the chapters' N and the astrolabe's Tab are re-homed under the left hand when the chapters take the one-hand layout | |
| Back to the start (the feel lab only) | B | **R held** about a third of a second | a brush of the key does nothing |

Keys are bound by **physical position**, not by letter, if the engine's input allows it (verify into
`docs/ue_api_facts.json`; until then a Turkish F-layout keyboard moves the letters) [?]. **Full rebinding**
is in the options (§6.6). **One layout (the owner, 2026-11-29): one hand on W A S D and the keys round
it, the other on the mouse.** Every verb of play is under one of the two; nothing on the keyboard's right
half is shown or needed. The cap is the right mouse button, so the left hand never lifts off A/D/S/Space
to cap in the air. No input needs analog precision:
pad and keyboard aim at the same skill ceiling (perfect-grade rates within 15 %, measured in the lab).

**What is deliberately not here:** no dash, double jump, wall jump, wall run, air dash, charge attack,
lock-on, cursor aim, rope simulation, health, score, style letters, combo counter, ranged attack, launch
props, Lokum as a weapon. Design by subtraction [S, research_adult-action].

### 2.3 Body numbers (a grown woman in a coat: the Limbo band, not the mascot band)

> **Director's amendment, 2026-11-28 (after the feel lab's close-out; `docs/handoff/reports/feel_lab__0A_final.md` §5).**
> The table below was computed without the apex hang, so its gravities and launch speeds contradict its own
> outcomes once the hang exists. **The OUTCOMES are the specification; every gravity and speed is derived from
> them when the tuning loads** (`Core/st_body.*`, `feel.json`):
> - running jump: apex **1.10 m** reached at step **33**, the hang included; about 2.40 m long at the default length;
> - standing jump: apex 0.90 m;
> - the minimum jump is **0.40 m for every jump released by step 4**, standing or running (two cut gravities, lerped
>   by take-off speed; a running tap stops hard, by design, until hands say otherwise);
> - the stop is **9 steps and a 0.10 m skid** (a curve, not one deceleration);
> - a mantle is measured **at the feet** (0.30 m below a lip), never at the hands;
> - a fall into a void puts her back on a foothold **0.75 m from every brink** (a lab number), and the stick held
>   through the cut is ignored until it is released (as built; if hands find it sticky, only the component that
>   points back at the same brink is ignored).
> The phase-A gates read: *missed jumps* into the 2.4 m gap (falls that began with a jump) at most two, walk-offs
> counted and reported apart; "within 10 s without instructions" is measured from the first input.
>
> **2026-11-28: the first player's hands rejected the earlier jump (0.95 m at 0.39 s, standing 0.50 m, air control
> 0.4); DIRECTOR_NOTES section 32.** Pass J (`docs/handoff/reports/feel_lab__J1_final.md`) put the numbers below
> and the outcomes above on the director's rulings; the plain jump still reaches no bar, port or crown.

| Quantity | Starting value | Steps | Reason |
|---|---|---|---|
| Walk | 1.5 m/s | — | research_feel §1 (pass J) |
| Run | **4.8 m/s** | — | a quick adult run (pass J; was 3.6) |
| Run cap growth inside a breath | +0.15 m/s per link to link 4, +0.075 per link for links 5–8; at most +0.9 (5.7 m/s) | — | power in the body (A7.6) |
| 0 → run | **0.09 s** (53.3 m/s²) | 11 | the 60–100 ms "responsive" band [S→P]; lab 0.09 / 0.12 s |
| Run → stop, no input | 0.075 s, a 0.10 m skid | 9 | never a limp stop [S] |
| Turn bonus | +75 % acceleration while input opposes velocity | — | [S] |
| Turn skid pose | 0.083 s, only above 2.5 m/s | 10 | [S] |
| **Running jump** | apex **1.10 m**, time to apex **0.275 s**, the hang included → g_up 32.0 m/s², v0 8.51 m/s (derived at load) | 33 | [S, D] |
| Standing jump | apex 0.90 m (v0 7.70 m/s); v0 interpolated by \|vx\| / 4.8 | — | [S] |
| Standstill assist | a standing jump with the stick held sets vx to 3.3 m/s (the old 2.5 / 3.6 of run speed) | — | [S] |
| Fall gravity | × 1.6 = 51.2 m/s²; terminal 15 m/s | — | a heavier fall sells mass [S] |
| Release cut | A1.4: g_cut 114 m/s² standing, 164 running → minimum jump 0.40 m | ≥ 4 | [S, D]; 4 = the old 6 of 47 rise steps scaled to 33 |
| Apex hang | gravity × 0.65 while \|vy\| < 0.8 m/s, **on every arc**, button held or not (A1.5) | — | gentler than Celeste's × 0.5 |
| Air control | 85 % of ground acceleration; may brake to 0, never reverses; air speed never exceeds take-off speed | — | [S] |
| Running-jump length | ≈ 0.50 s of air → **≈ 2.4 m** at run, ≈ 2.85 m at the grown cap | 60 | [D]; lab apex on step 29 / 33 / 38: ≈ 2.1 / 2.4 / 2.7 m |
| Take-off latency | feet leave the ground within **1 step** of the press | 1 | input beats animation [S] |
| Momentum storage | jumping off a moving thing (a cart) adds its velocity for 0.10 s after it stops | 12 | [S] |

**Forgiveness** (invisible; integer step timers):

| Timer | Value | Steps |
|---|---|---|
| Coyote time | 0.117 s; gravity × 0.3 for its first 10 steps | 14 |
| Jump buffer; strike buffer (also through landing recovery and hit-stop) | 0.108 s | 13 |
| Head corner correction | up to 0.20 m sideways | — |
| Ceiling grace (variable jump kept after a head bump) | 0.05 s | 6 |
| Ledge mantle | hands pass within 0.30 m below a lip while moving toward it → mantle 0.36 s, cancellable into a jump after 24 steps | 43 / 24 |
| **Light landing** (< 12.7 m/s: falls up to 1.55 m, so every jump and every ordinary bounce back to its own height) | recovery 2 steps | 2 |
| **Hard landing** (≥ 12.7 m/s: a fall of about 1.6 m or more) | recovery 12 steps; the pelvis drop carries the weight (no separate clip) | 12 |
| **Roll landing** (≥ 12.7 m/s, stick held forward, ground speed ≥ 2.6 m/s) | a 0.32 s roll keeping 90 % of speed, cancellable by a jump after step 8; **the breath stays alive through it** | 38 / 8 |
| Any buffered jump | cancels light and hard recovery, and the roll after its step 8 | — |
| Void cut | water and drops deeper than 4 m cut back in ≤ 0.5 s to the last safe foothold (a landing that lasted ≥ 6 steps on authored safe ground) | ≤ 60 |

There is no stumble (cut: §12). **A body without cartoon.** No non-uniform scaling; the coat is the squash
and stretch (the hem lags 2–4 frames, flares on take-off, slaps on landing). Pelvis drop on landing ∝
`min(vy / 15, 1)` (0.05–0.25 m). She leans into acceleration. The run cycle plays at her real speed.
Hair, braid, scarf, satchel, coat tails and the pole's hood and flame are the core's spring chains.

### 2.4 The pole

Grandfather's (Sabri Efendi's) lamplighting pole, 1.8 m: three ash sections joined by brass sleeves,
folding to 0.65 m on her satchel strap. At the tip a wick under a hinged brass **hood** whose glass collar
shows the band of the flame's hour (R7.2); below it an iron hook. The grip is worn pale where his hand held
it. Carried, its reach is **0** (R3.1): it carries an hour; it never lights the world around it. Lale finds
it in P3 on his bench, **hoodless**: the hood lies under the loupe, half-threaded, his last repair. She
finishes it (a 3 s close interact); the first fire on his pole is finishing his work.

With a **taper** in her hand the pole is folded on her strap: she can walk and jump, X is the R10 meeting at
a lamp or Lokum, and nothing else. **The taper is the morning's tool, the pole the evening's.**

### 2.5 Strike numbers

| Verb | Timing | Reach and forces |
|---|---|---|
| **Sweep, grounded** | startup **3**, active **8**, recovery **14**; a jump cancels the recovery; the next strike may start 6 steps into recovery | an arc from the shoulder (1.38 m above her feet), radius **1.75 m**, from **−35° to +80°** of the facing horizontal; an upper-body layer, she keeps running at 85 % |
| **Sweep, airborne** | as grounded | radius **1.90 m**, from **−75° to +40°** of the facing horizontal (centre −17.5°; while vy < 0 the centre used for choosing is −30°) |
| **Hitch** (air sweep that connects with a fixture) | on the contact step | `vy = max(vy, +2.8 m/s)`, once per fixture per breath (pass J: the old 1.8 m/s lift of 0.115 m under the new rise gravity) |
| **Plant** | press → startup **2** → seeking up to **30** steps → latched → resolve | **latch**: a capsule straight down from her feet to **1.10 m** below them, **±0.45 m** sideways, finds plantable iron and holds it as the target. **Resolve**: the step her feet come within **0.15 m** above the iron's top while above it (the pole bends; she vaults off the iron). **Spring as an absolute apex**, not a velocity: ordinary apex = iron top + **1.00 m**, perfect = iron top + **1.35 m**; `vx × 0.9` ordinary, perfect keeps `vx` and adds 0.4 m/s (capped at max(4.4, the breath's run cap)). **Perfect** = the press came **0–10 steps before the resolve step** (≈ 83 ms; Kolaylıklar 16) |
| **Vault** | running ≥ 2.6 m/s, grounded, down + X: plant **8**, pivot **24**, then flight; she leaves the ground on step 32 | apex **1.60 m** (feet), forward speed kept. **Perfect**: jump pressed within **±5 steps** of the pole's vertical (pivot step 12, cued by a tick and a wood creak): apex 1.85 m, +0.3 m/s. Clears **3.32 m** (ordinary) and **3.71 m** (perfect) lip to lip at the 4.8 m/s run, 3.86 / 4.29 m at the grown cap of 5.7 m/s [measured, feel lab pass M-1, test `vault_2_5_clears_lip_to_lip_3_0_ordinary_3_6_only_perfect`]; needs 2.4 m of headroom; authored *no-vault* volumes indoors and near people |
| **Cap** | 8 steps, an additive thumb flick; ground, air | — |
| **Put out** | cap held 72 steps (0.6 s), standing within 1.2 m of a lamp or Lokum | the hood is brought down over the flame (R10) |
| **Socket plant** (A12) | standing within 0.6 m of a socket (she slides in from up to 1.5 m when slower than 2.6 m/s), down + X, held: plant **30**, then the pool grows **48** steps to 1.5 m | flame point = socket + 1.9 m up. Release: lift **18** steps; the pool shuts in **12** |

The plant seeks from the press: the capsule looks from the press step itself (startup 2 is the pose only), so
a plant that finds nothing ends on its 32nd step, the press step counted (32 steps in all; as built, ruled by
the designer 2026-11-28, DIRECTOR_NOTES 22).

Timings [D] (pass J, the body's integrator): an ordinary bounce back to the same height takes 0.26 s up + 0.21 s
down = **0.47 s**; a perfect one 0.30 + 0.24 = **0.54 s**. A cap fits inside a bounce's rise.

### 2.6 The lamp post as the unit of level design

A Saatli lamp post: ladder bar 1.4 m, port 2.2 m, crown 2.6 m, sign bracket 2.1 m; a bollard 0.6 m. **The bar,
the crown and the bracket are plant-only** (`sweep: false`) and **never standable**; only the port (and
bells) answer a sweep. An ordinary bounce off iron at height *H* puts her feet at *H* + 1.00 m, a perfect
one at *H* + 1.35 m [D]:
- from the ground, a running jump (feet ≤ 1.10 m) reaches bollards, newel caps, a fountain spout, a cart rim, never
  the bar;
- **gaps (2026-11-28, pass J-2):** a gap that a plain running jump is MEANT to clear is at most **80 %** of that
  jump's length (1.9 m today, the jump being 2.40 m); from 80 % to 95 % it is a **reach** that the mantle or coyote
  time may save; wider than that needs the pole. The first gap a player meets is always a meant one. (The feel
  lab: the first gap, 1.9 m, gives a 36-step take-off window at a full run; the 2.3 m reach 21 steps, 7 of them
  saved by the mantle or coyote time.)
- bollard → bar: ordinary (feet to 1.6 m);
- bar → crown: **perfect only** (feet to 2.75 m, 0.15 m above the crown; ordinary reaches only 2.4 m);
- bar → bracket → crown: ordinary (2.4 m, then 3.1 m).

**Routes are staircases of iron; perfect plants open the steeper ones; the vault covers the gaps on the
ground.** The critical path never needs a perfect grade (V19).

---

## 3. The rules A1–A14

Numbered like `MECHANIC.md` so tests and data can cite them (`A7.4`). "Connect" = a strike that resolves
against a valid target. **"Standable" = authored ground, roof or ledge; never a bar, crown, bracket or
strike point.**

### A1. The body
1.1 Lale is a kinematic body in **one play plane per space**: a **0.45 × 1.70 m** box (the R4.2 shade box
    stays 0.45 × 1.25 m), moving against authored 2D collision: segments, one-way ledges, void volumes,
    no-vault volumes, safe ground. Depth changes only through portals (doors, stair transitions with a cut
    or a short scripted walk); an hour gate on a portal is tested on entry (R6.9 as changed). No lanes.
1.2 All movement numbers are §2.3; all timers are integer steps; every number lives in `feel.json`.
1.3 Hours never touch her body (R6.2). Strike points never collide with her (A9.4). **No hour changes any
    collision in v1.**
1.4 **The release cut** applies only while the jump button is the only input of this airborne stretch:
    releasing it after at least 4 steps of rise switches to g_cut (minimum jump 0.40 m). Once the strike or
    the cap has been pressed in the stretch, the arc is locked at full height. *Test:* jump, press X at
    step 10, release A at step 12 → apex 1.10 m ± 0.01.
1.5 **Fixed arcs**: bounces, vault flights and hitches set their arc and are never cut. **Apex hang** (× 0.65
    while |vy| < 0.8) applies to every arc. *Tests:* a held and an unheld ordinary bounce reach the same
    apex; the integrated apex of every fixed arc equals its target ± 0.01 m (A3.4).
1.6 Holding down while grounded never brakes: her horizontal velocity is kept for 16 steps after down is
    taken, so a down + X at a gap still finds her at vault speed.
1.7 No fall hurts her. Only void volumes cut back (A14.2).
1.8 **Hand flames and the free body.** A hand flame (the taper, or the pole tip at a meeting) counts in the
    hour field only while Lale is grounded on standable ground. In the air the taper's flame streams back
    and shrinks to a bead (as Lokum's on a hint walk, R3.3): what is seen is what counts. So the
    validator's grounded StandSet stays a superset of every place a hand flame can deliver from.

### A2. The sweep
2.1 X without down, grounded or airborne, fires a sweep on the press step (§2.5, ground or air arc).
2.2 **One target per strike, chosen by category first, then by angle**: karaltı > port > bell > iron; within
    the winning category the one nearest the arc's centre wins, with a 10° bonus for a target **ahead of her
    motion**. Plant-only points (`sweep: false`) are never candidates.
2.3 **No accidental overwrite.** A lit port whose hour the strike would change is chosen only if it beats
    every **other port** in the arc by at least **10°** (iron and bells do not count against it). A meeting
    that would change a **lit pole's** hour (a younger lit lamp) is chosen only on the same margin **and**
    only if the lamp is ahead of her motion. A capped pole is a deliberate copy and has no margin.
2.4 A sweep that connects with a port is a **flame meeting** (R2 as changed). It resolves on the contact
    step; the giver blooms and the pole's collar takes its band on that step (A6).
2.5 A sweep on iron rings it; on a bell it sings; on a karaltı see A11; near anything living see A10.
2.6 Airborne, a connect with a fixture gives the **hitch** (§2.5), once per fixture per breath.
2.7 A whiff: cloth and air only, no rumble, no hit-stop.

### A3. The plant (in the air)
3.1 X with down held (§2.2), airborne, is a plant. Startup 2; then up to **30 seeking steps** in which the
    capsule (1.10 m down, ±0.45 m) looks for plantable iron (A9). If none is found, the plant ends and the
    strike is usable again on the next step; she simply falls.
3.2 Once iron is found it is **latched**. The latch holds for up to 60 steps while she stays within ±0.45 m
    of it horizontally; leaving that, landing elsewhere or running out ends it with nothing.
3.3 **Resolve** on the step her feet come within 0.15 m above the latched iron's top: she vaults off it.
    Once resolved it cannot be cancelled.
3.4 **The spring is an absolute apex**: ordinary iron top + 1.00 m, perfect + 1.35 m. The core chooses vy
    from the body's own apex table (built at load, including apex hang) so that the integrated apex meets the
    target ± 0.01 m wherever between 0 and 0.15 m above the iron the resolve happened.
3.5 **Perfect** when the press came 0–10 steps before the resolve step. An earlier press (the latch waiting
    for her to come down) gives ordinary. *Test:* press at 40, 11, 10, 0 steps before resolve → ordinary,
    ordinary, perfect, perfect. ("Son anda çakarsan daha yükseğe" is now literally true.)
3.6 **The plant never meets fire.** A plant on a lamp's crown bounces her and leaves the flame alone.
3.7 Grandfather's lantern and its bracket are never plantable: a plant there slides off with no bounce.

### A4. The vault (on the ground)
4.1 X with down held, grounded, running at ≥ 2.6 m/s, outside a no-vault volume: she vaults (§2.5).
4.2 **A jump pressed during the plant or pivot is held and evaluated at the pivot's vertical**; it never
    cancels the vault. Perfect: within ±5 steps of pivot step 12. At the vertical the pole ticks (H 0.15
    hold 4) and the wood creaks, so the moment can be learned.
4.3 The vault is a move, not a contact: it adds no link (A7.2). It can bridge a landing (A7.4).
4.4 Down + X grounded and slower than 2.6 m/s: at a socket, the socket plant (A12); anywhere else, an
    ordinary sweep.
4.5 A living thing within 1.0 m of the vault's path turns it into a plain jump.

### A5. The hook (Tier 2; built only if lab phase E shows it is needed)
5.1 Hook points are authored on assets (lamp brackets, sign scrolls, a balcony rail's eye, a hoist beam) and
    carry a polished spot.
5.2 A strike still held 12 steps after the press, airborne, with a hook point within 1.9 m of the shoulder
    and above it, catches that hook (after the sweep has resolved whatever it hit).
5.3 A hook with a bird or anything living within 0.25 m of it is skipped (A10).
5.4 Rigid-length pendulum projected back onto its circle every step: length = distance at catch, clamped
    1.2–2.0 m; swing gravity 13.0 m/s²; damping 0.08/s; pump +2.5 m/s² on the downswing; tangential cap
    7 m/s [S].
5.5 Letting go releases. Tick release 25°–60° past the bottom on the forward upswing: +0.8 m/s along the
    motion, +0.6 m/s up.
5.6 A catch is a link. Hanging still (below 0.3 m/s) for 1.0 s ends the breath.
5.7 Grandfather's lantern bracket is never a hook. No hook within 1.5 m of an occupied window (A10.6).

### A6. The meeting grammar (all of it is R2)

| The pole | The flame swept | Result |
|---|---|---|
| lit | unlit | the flame **takes** the pole's hour (*fwump*) |
| capped (unlit) | lit | the pole **takes** the flame's hour (*fwip*): a copy |
| lit | lit, older than the pole | the pole **gives**: its hood blooms first |
| lit | lit, younger than the pole | the flame **gives**: the lamp blooms first; the pole takes (A2.3 margin) |
| capped | grandfather's lantern, before `lamps_ok` | the pole takes 18:47 (a copy); the lantern takes from no one |
| lit | grandfather's lantern, before `lamps_ok` | nothing passes: the lantern's flame leans away, a soft wooden tock (it takes from no one) |
| any | grandfather's lantern, after `lamps_ok` | X does not strike: M16 (cup and breathe) |
| unlit | unlit | a dry *tock*; nothing |
| any | refused (`catch_if`, `light_by`) | the wick spits, a wooden tock; the lamp's dial shows what it takes |

6.1 By M2 (MECHANIC R1.4 as changed): **a flame that takes is kindled on that step**, so after any meeting
    the taker is the youngest flame in play. This is what makes "paste" work:
    - **Copy:** cap, sweep the lamp whose hour you want.
    - **Paste:** sweep the next lamp. The pole took a moment ago, so it is younger than any other burning
      flame, and it gives.
6.2 **Shared breathing** (a visual tell): after a meeting the two flames' glass and motes brighten and dim
    together for 2 s.
6.3 The pole's collar does its "weight then click" (rumble and sound) only on a deliberate copy (the pole
    was capped). A lit pole that takes from a younger lamp gets the softer "edge then swell" and a visible
    collar change, so an unwanted take is noticed.

### A7. The breath (*tek nefes*)
7.1 **Starts** when her feet leave anything standable: a jump, a step off a ledge, a vault, a bounce.
7.2 **Links.** Each connect with a *different* fixture, flame or karaltı adds one link: a sweep on a port
    (including a dry tock and a refusal), on iron, on a bell, a right-hour lift on a karaltı, a plant
    resolve, a hook catch. A vault, a cap, a whiff and a wrong-hour pass add nothing.
7.3 The same thing struck again in one breath bounces or hitches her but adds no link.
7.4 **The step.** A landing does not end the breath if she jumps, vaults or leaves the ground again within
    **24 steps**, provided the airborne stretch before that landing added at least one link. **A roll keeps
    the breath alive** for its whole length plus 24 steps. A step adds no link.
7.5 **Ends** when she lands and does not step; when she raises the astrolabe, kneels at Lokum, uses her
    hands, or bumps a person (A10.5). **No timer, no miss, no late press.**
7.6 **Power in the body.** Run cap +0.15 m/s per link to link 4, +0.075 per link to link 8 (at most 4.5 m/s).
    The **ember ribbon**: a trail of glowing motes from the pole tip, 0.35 m longer per link (cap 2.5 m),
    drawn in the air and left hanging 0.6 s after the exhale before it drifts down as sparks. The reach of
    the sweep does **not** grow. All return over 0.6 s after the exhale.
7.7 **The place answers.** Every completed fourth link (4, 8, 12, 16) makes the place answer once, behind
    or above her, from its authored answer set (pigeons lifting off a cornice, a row of awnings shivering,
    a dog lifting its head in a doorway, a wind chime across the street). Each town has one optional
    **"his round" line** of sixteen fixtures; laying all sixteen in one breath opens one optional thing
    (a secret of DIRECTION_V2 §4.6), never required (V19), never counted.
7.8 **The notes.** Each link plays the next note of the street's own **iron phrase**: a short authored phrase
    in a pentatonic set native to Saatli, played on the fountain spouts, door knockers, brackets and the
    struck material itself. The phrase walks; it never climbs as a scale. **The tower chime is never heard
    until F** (§6.4).
7.9 **Her breath.** From link 2 her running breath falls silent: she is holding it. Ambience ducks −1 dB per
    link to at most −2 dB. From link 3 the camera eases back 2 % per link to at most 4 % (switchable off).
    On the exhale she breathes out (short, medium, long by link count 0–2, 3–5, 6+), the hush lifts and the
    hour voices of everything she lit come in together.
7.10 **Nothing is lost when it ends.** No score, no counter, no number, no word. The lit chain is the record.
7.11 **Hush volumes.** Every ★ progress anchor and every reunion threshold carries an authored hush volume
    (default radius: the delivering flame's reach + 3 m). A link whose contact point or struck flame lies
    inside plays cloth and wood only, with no rumble, no hit-stop, no note, and the exhale's world-answer
    layer (7.7, 7.9) is suppressed inside it. After a ★ latch the hush holds 4 s. Every shiver arrives in
    quiet (DIRECTION_V2 §2b.3). Lint V27.
7.12 The breath, the ribbon, the answers and every grade **never feed a trigger** (K7).

### A8. Hit-stop
8.1 Hit-stop freezes the world step: Lale, the struck thing, people, karaltılar, every gameplay timer (pool
    growth, dwell, unveil, closing). Input is sampled and buffered through it. Rumble envelopes and audio
    keep running.
8.2 **The flame never freezes**, as presentation: the flame's spring chain, particles and emissive keep
    animating in the frame while all gameplay state is held. For a few frames everything holds except the
    fire.
8.3 The struck object shivers during the freeze, 6 mm sideways decaying to 0 (up and down for a plant); after
    it, lamps and bells swing on their brackets for 2–3 s.
8.4 **Durations are even numbers of steps, 4 or more, or 0** (a 2-step freeze is one 60 Hz frame and reads as
    a dropped frame). Table §6.2. A second contact within 30 steps gets max(4, half, rounded down to even);
    three or more contacts within 60 steps get 4 each; **at most 16 frozen steps in any rolling 120**;
    0 inside a hush volume. The link count never lengthens a freeze.
8.5 **Determinism.** The hit-stop setting (On / Reduced / Off) is recorded in the replay header. Outcomes
    depend on it only through the timing of input; no rule reads it. D5 is tested per setting, and a
    re-aligned comparison (the same contacts at the same world steps) across settings gives identical latches
    and flame hours.

### A9. What can be struck: strike points
9.1 **Strike points are authored per asset**: `strike: {kind: port | iron | bell | hook | socket, sweep:
    bool, plant: bool, note, material, polish: bool}`. A lamp post knows its bar, crown, port and bracket.
9.2 **The read.** Every strike point carries a **polished patch of at least 0.12 m** (≈ 14 px at 117 px/m),
    rubbed to the bare metal. Every plant point reads the same at distance, crowns included; the story
    difference (his polish versus a pigeon's wear on a crown he never reached) shows only up close. In F the
    five wedding-lamp brackets are the only brackets in Saatli with no polish at all.
9.3 **The glint.** The core raises a 2-frame emissive glint on every valid target the moment it enters strike
    reach, and a soft glint on any plant point inside the capsule's forward projection 0.4 s ahead. Action
    spaces may use a closer authored camera zone (14–16 m instead of 21 m).
9.4 **Strike points never collide with Lale's body.** Only the pole meets them.
9.5 **Routine fixtures.** A strike point on an object of the place exists only in the states its local hour
    gives it. One family per place; **Saatli's is the shop awning arm** (rolled out in the day and sunset
    bands, 08:30–19:30; the iron arm is plantable). Routine fixtures are never on homes with people at the
    windows and are a separate kit from every progress tell in the same space (lint V26).
9.6 **Laid, not worn.** A routine fixture reads its local hour **only from settled sources**, for its look and
    its strike point alike: lamps, a settled Lokum, a held socket; a pool counts for it only if its flame
    point has moved less than 0.10 m in the last 36 steps. So an awning never looks open while its arm is
    absent.
9.7 A routine fixture changes after its local hour has held **0.2 s**, then a **0.15 s** telegraph (the
    shopkeeper's hand on the crank), then the state [P]. (It differs from an actor's 0.5 s dwell because a
    strike point needs a visible warning before it appears or goes; both are in `feel.json`.)
9.8 A plant resolves against the fixture's state on the resolve step.
9.9 Strike points and routine fixtures **never feed a trigger** (K7).

### A10. The living
10.1 **Never struck:** Lokum, people, morning souls, sleepwalkers, animals, birds, plants, windows,
     crockery, Lale's own things.
10.2 At Lokum a strike-press is the slow dip of the wick to his lantern (the R2 meeting) or the kneel: never a
     sweep.
10.3 **Check-swing.** If a living thing is **inside the swept arc plus 0.25 m** (sweep), inside the plant
     capsule plus 0.25 m (plant), or within 0.25 m of a hook (hook), she gathers the pole to her chest
     (0.25 s) and makes no contact. The gather has its own soft sound (cloth, the pole's brass against her
     coat button) and the animal visibly flinches, so the cause can be read.
10.4 Vaults near the living become plain jumps (A4.5).
10.5 **People are soft obstacles.** Running into a person: she stops and looks at them (a look-at, no clip),
     a murmur; the person steps aside; the breath ends. No rumble.
10.6 **Windows.** No strike point or hook within **1.5 m of an occupied window's anchor**. High lines run
     along eave brackets, gutter hooks and awning arms above the shopfronts: she passes over lit rooms like a
     cat on the roofs, never beside the faces. Sill cats sit on the side of the window away from the lamp.
10.7 A crown or hook with a bird on it is not a target until the bird has gone.
10.8 Lint V26: no animal path within 0.5 m of a scripted strike in a set piece.

### A11. The karaltılar (PREMISE_V3 §5; nothing is killed)
11.1 **Its morning.** Every karaltı is half of a named person and carries that person's **morning hour**,
     shown by the house's sun/moon sign. "Right hour" = a pole flame in that band. **No unnamed karaltılar in
     v1.** At most two in a space.
11.2 **Its want.** Each karaltı has an authored **want**: the thing its owner lost, learned in the morning
     pass (the seamstress's toward an unfinished dress in her own window; the clockmaker's toward wherever his
     story puts it). It walks at 1.0 m/s along its own authored loop between its home and its want.
11.3 **Morning light is a wall** (MECHANIC R6.5a). It reads the hour at its own position every step. A
     non-quiet morning-side pool (R7.5) stops it at the first edge across its path (reach + 0.3 m). It never
     comes within 3.5 m of a settled Lokum.
11.4 **Its lamp.** While its owner's door lamp burns a morning-side hour, it stands at home wrapped round it
     (R3.6: the pool counts for nothing; the window above stays dark). It wraps **only** its own door lamp.
     It never puts out or rekindles a lamp, Lokum or a fixed flame.
11.5 **It reaches for evening fire.** If an open evening-side flame on her pole comes within **2.5 m**, it
     telegraphs for **0.35 s** (42 steps: it leans, its edge brightens) and lunges at 2.6 m/s for 0.3 s
     (36 steps), then returns to its loop. If an open evening-side pole flame stays within **0.9 m** of it for
     **30 steps**, it closes over it: the hood is shut (R1.5 as changed), she steps back 0.5 m, it walks on.
     That is the whole penalty. Walking through a karaltı slows her to half speed, like wading.
11.6 **The lift (unveil).** A sweep with its right hour whose arc contains the karaltı's head is the
     lamplighter's lift: the pole's hook end passes over its head and **lifts the night off it like a cloth
     from a birdcage**. There is **no contact with its body**, no hit-stop, a rising low swell instead of a
     thump. For **0.6 s** the person's face shows, turned toward its own window, never toward Lale; the
     karaltı turns to its house (it is not pushed) and is **unveiled** for **4.0 s** (480 steps): it lets go
     of its lamp and stands.
11.7 **Settled by pools and positions only.** An unveiled karaltı is **calmed** the moment it stands within
     reach + 0.3 m of a non-quiet pool **in its right band** (any flame: its own door lamp, a lamp she lit, a
     socket she holds, a settled Lokum's pool where reachable) or on a seam (R12, built only once signed).
     A second right-hour lift in the same breath extends the unveil by 2.0 s (feel only; it never calms by
     itself). Left alone, the night settles back over it after the unveil and it resumes its loop (rewrapping
     its lamp if that lamp still burns a morning-side hour). With *Karaltılar beklesin* (A14.6) the unveil
     has no time limit.
11.8 **Wrong hour: a soft, cold answer.** The pole passes through it as through smoke: a thin high tick,
     smoke curling round the pole, the karaltı leaning toward the pole with its edge taking that band's
     colour. No hit-stop, no hitch, no link, **no growth, no harm** (K8).
11.9 **Calmed:** it stands at the light's edge looking in at its own window. It follows her at her own speed up
     to **1.6 m/s**, keeping 2 m; when she runs faster it waits, head turned to its window, and **never loses
     the follow**. It stands still on a seam. Sweeps no longer target it. Brought to its threshold it can be
     **reunited** (PREMISE_V3 §4); the reunion is never part of a set piece and is done with the astrolabe,
     standing. **A calmed karaltı is never lost** (A14.4).
11.10 **Each karaltı is designed from its person** (PREMISE_V3 §5), never from a template. Its one authored
     behaviour acts only through its own loop, its want, its own lamp and its position; it never changes a
     puzzle's progress condition and never touches another lamp. Each reunion has its own authored sound and
     rumble.
11.11 **Morning puzzles are agent-free.** No karaltı is present in a space while a puzzle progress condition
     there is open. Karaltı state feeds only calming and reunion conditions (V23).
11.12 **Never:** health, damage numbers, a count, a death animation, a despawn, a victory sound. Never call it
     "combat", "combo", "enemy" or (in Turkish) *dövüş, düşman, canavar, vurmak (bir karaltıya), dövmek* in
     player- or owner-facing text. The chain is *tek nefes*; the act is *kaldırmak* (to lift).

### A12. Sockets: the evening's hold and release (light only)
12.1 **Sockets** (*sırık yuvası*) are authored points like paw marks: an iron ring in the cobbles, a
     lamplighter's rest stone, the worn ring by the workshop door where Sabri Efendi stood his pole every
     sunset. Kind `socket`, polished.
12.2 **The preview.** While she stands within 1.5 m of a socket with a lit pole, the 1.5 m ring its pool will
     make is drawn on the cobbles as a faint frost (morning bands) or chalk (evening bands) line.
12.3 **Plant.** Down + X held: she stands it upright and opens the hood. While the button is held the pole is a
     **1.5 m pool** of its hour at socket + 1.9 m (R3.1 as changed), and a hand flame at a fixed offset for
     every rule. She cannot walk; she can turn her head, crouch and flinch.
12.4 **Pressure and the perfect hold.** A karaltı stopped at the edge of a held morning-side pool presses: a
     pulse in the hand every 0.5 s (§6.1). The hold is **perfect** when the pool reaches full size within
     **±15 steps** of the first contact of a karaltı with its edge (a walking karaltı arriving, or the growing
     edge reaching a standing one): one high-motor click, and the release's feedback is the stronger pattern.
     (Perfect is feel only; it decides nothing.)
12.5 **Release.** Letting go lifts the pole: the pool shuts in 12 steps and everything it held catches up with
     its ambient hour after a 0.2 s anticipation. **Nothing is launched.**
12.6 A held socket counts for puzzles like a held taper at a fixed offset, so V7 and V14 list sockets as
     deliveries. Sockets go into puzzle spaces only where they add an honest second answer, and never within
     reach + 0.3 m of a ★ anchor (V21).
12.7 **His ring in F.** Planting and lifting at the worn ring by the workshop door moves only the light.

### A13. Stillness is a rule
13.1 Raising the astrolabe, kindling at Lokum and every standing fire act need her **grounded and slower than
     0.5 m/s**. Pressing LT while running brakes her to a stop in 0.2 s first; never in the air.
13.2 **The survey frame:** raising the astrolabe inside an action space eases the camera over 0.6 s to that
     space's authored frame, which shows every routine fixture and gap the turn will change.
13.3 **The sky turns in stillness; flames carry hours in motion.** No action verb turns the sky.

### A14. Failure and retry (kindness)
14.1 **Lale never dies, is never hurt, never sees a fail screen.**
14.2 A void cuts back in ≤ 0.5 s to the last safe foothold. No death animation; music keeps its bar; no
     stinger.
14.3 **What can be lost: only the fire on the pole** (A11.5). The walk back to a burning flame is the cost,
     kept under 20 s by V20.
14.4 **What can never be lost:** a latch, a lit lamp, a calmed karaltı, a lens, a reunion, progress of any kind.
14.5 **The two lines.** Every set piece and iron lane has an **upper line** (dense iron, the beautiful way) and
     a **lower line** that always continues onward on the ground. A missed plant drops her to the lower line,
     never back to a start (V22).
14.6 **Kolaylıklar** (assists, named neutrally): *Oyun hızı* 70–100 %; *Geniş zamanlama* (perfect plant 10 →
     16 steps; vault ±5 → ±9; socket ±15 → ±25); *Kendiliğinden çakma* (a strike in the air over marked iron
     plants without down); *Karaltılar beklesin* (the unveil has no time limit); *Karaltılar ateşe uzanmasın*
     (no reach, no closing); *Basılı tut yerine dokun* (every hold becomes two taps: the first plants or
     holds, the second is the release — still the release that acts, so M16's breath out survives); *Vuruş
     donması* Reduced / Off; *Nefes kamerası* off; after five failures of the same set-piece leg, a quiet
     "atla" line in the pause menu only.

---

## 4. The action layer and the hour rule are one thing

### 4.1 How
- **The strike is a flame meeting.** R2.1 already says flames meet when Lale uses the pole on a flame; the
  sweep is that use, at speed and in the air. No damage, no stun, no power, only hours.
- **"The younger flame gives" is the combo's grammar** (A6). The order of touches inside a breath is the skill.
- **The pool's 0.8 s growth and the 0.5 s actor dwell become spectacle:** the street answers behind her.
- **Routine fixtures** make the route depend on the hours she lays, from settled light only (A9.5–9.7).
- **In the evening** the karaltılar answer the *hour* of what touches them (A11): "the hour on the pole is the
  tactics" is A6 plus A11.
- **Lokum stays the hearth** (R2.3): lenses and matches kindle only him; every chain begins at the tortoise or at
  a fixed flame.
- **The pole's carried reach stays 0.** Only a deliberate strike or a planted, held pole changes anything.
- **The sky turns only in stillness** (A13).

### 4.2 The walkthroughs, re-checked

- **P2, "The Cat's Supper".** Lale has no pole yet (it is found in P3). P2 is played exactly as signed with the
  taper, the lantern and Lokum; the free body adds only jumps on the way. The taper's pool counts only while she
  is grounded (A1.8); the cat answers after 0.5 s of held hour. No strike point within 3 m of P2's anchors (V21);
  the lantern's port is exempt by name because it is P2's intended source.
- **I3, "The Calm".** Unchanged in logic. The field has no iron, no lamp and no socket (fixture density zero);
  the astrolabe stops her (A13); the ridge path before it uses only what I2 has taught (§8.2), so the valley
  shiver is not pre-taught. Hush volume on both anchors.
- **IX2, "The Street of Four Hours", by day.** Faster in the hand, not easier: every new hour still comes from
  Lokum or the sky; copy only moves hours that already exist. Overwrites are guarded (A2.3); windows and people are
  never struck; no plant point within 1.5 m of a resident's window (A10.6).
- **Lokum-sending puzzles (P3, I2, F1's garden).** Every barrier on a Lokum-only route is full height (≥ 2.6 m, or
  a door to the ceiling), so the free body cannot skip the sending step (V24); and from every foothold she can
  reach there is a way back to a node where Lokum answers *come* (V25).

### 4.3 Every change to `MECHANIC.md` (written into it, dated 2026-11-27)

| # | Rule | Change | Why |
|---|---|---|---|
| M1 | R1.1 | the pole is **grandfather's**, Lale's from P3, found hoodless; the IX lamplighter no longer lends his | one tool; protects P2's taper discovery; the first fire on his pole finishes his work |
| M2 | R1.4 | "A flame that takes an hour in a meeting is kindled on that step: it becomes the youngest flame in play." | copy and paste depend on it |
| M3 | R1.5 | "…or a karaltı closes over the pole's open flame (A11.5)." | the opposition's only teeth; lamps, Lokum and fixed flames are never touched |
| M4 | R2.1 | meetings by the sweep (standing, running, airborne), the dip at Lokum, a taper at a flame, Lokum at a wick; a pole meeting resolves on the contact step | input beats animation |
| M5 | R2.2 | the giver blooms on the contact step; the collar changes on the same step; 2 s of shared breathing | "the younger gives" read at speed |
| M6 | R3.1 | new row: pole planted and held at a socket, 1.5 m at socket + 1.9 m; hand flames count only while Lale is grounded on standable ground | sockets; the validator's StandSet stays sound |
| M7 | R3.6 new | wrapped lamps: a karaltı wraps only its own door lamp; it keeps burning and its hour, its pool counts for nothing while wrapped | pressure on light without putting flames out |
| M8 | R6.2 | strike points and routine fixtures never touch Lale's body; **no hour changes collision in v1** | fairness; launch props are cut |
| M9 | R6.5a new | karaltılar are the one exception to "no herding": they read the hour at their own position every step and non-quiet morning-side pools are walls to them | the evening's tactics, signed instead of implied |
| M10 | R6.9, K6 | portal gates: one play plane per space, depth only through portals, hour gates tested on entry | no lanes |
| M11 | R7.5 new | the two sides: bands 1–3 are the morning side, bands 0 and 4–6 the evening side (signed now; the seam rule stays unsigned) | A11 cannot be built without it |
| M12 | R10 | the input table of §2.2: strike X/J/LMB, cap LB/K/RMB (tap), put out = cap held 0.6 s, hands B/E, book N; pole meetings resolve on press; tap-or-hold-on-release kept only for E/taper acts | latency; X never means put out |
| M13 | R1.6 + F2 | grandfather's lantern: before `lamps_ok` a port (a capped pole copies 18:47; it takes from no one; never plantable); after `lamps_ok`, X held at it is cup-and-breathe and **letting go after ≥ 1.2 s blows it out** | one rule instead of three |
| M14 | R12–R15 new | R12 seams (placeholder, unsigned); R13 strike points (A9); R14 the living (A10); R15 sockets (A12, light only) | the action layer touches the world only through authored, enumerable points |
| M15 | §6 | a column "the hand" | one new thing per chapter for the hand too |
| M16 | K2 | adds karaltı wrap state to the inputs of a local hour | the hour field stays a function |
| M17 | K3, K7, K8 | K3: the pole can always be capped or rekindled; K7: strike points, routine fixtures, the breath and every grade never feed a trigger; K8: wrong hours stay harmless (the pole's fire can be closed over only by evening-side fire near a karaltı: K10) | — |
| M18 | K9–K11 new | K9 two lines; K10 only the pole's fire is lost; K11 Lokum can always be reached (V25) | kindness for the free body |
| M19 | §8 | not in v1: dash, double jump, wall jump, rope simulation, hour-dependent collision, launch props, a combo counter or score, burn timers, lanes; "herding with pool edges" kept out except for karaltılar (R6.5a) | scope |
| — | §11.8 "street lamps are electric" | **unchanged** | P's set piece uses his own six oil lamps |

Unchanged on purpose: R1.2, R2.3, R3.1's carried reach 0, R4, R5, R6.4, R7.1–7.4, R8, R9, R11.

---

## 5. Opposition, failure and retry

| Hour face (PREMISE_V3 §2) | What presses | Action density |
|---|---|---|
| **Morning** | nothing alive; gravity and gaps | body only before the pole; afterwards iron lanes of pure movement, never in a puzzle space with an open condition |
| **Evening** | the karaltılar walking toward what their owners lost, reaching for evening fire, wrapping their own lamps | dense iron, sockets, one or two karaltılar per space |
| **Noon / midnight** (open) | left to the premise's design round; the verbs need nothing new | — |
| **Seams** | nothing: the reunion is still | none |

**Why it is not killing, and why it is still a fight.** Nothing is struck on its body. The lift removes night,
not substance; what is under it is a face turned toward its own window, and the arc ends in a reunion. But the
hand still meets **pressure** (they reach for her evening fire; her pole is the risk), **reading** (which hour,
where to find it in the street), **position** (morning pools are walls; the ring preview), **timing** (lift and
lay the right hour inside the unveil; the perfect hold), **resource** (the fire on the pole, and the walk back).

Failure, retry, kindness: A14. **The only thing that can be lost is the fire on the pole, and the only cost is the
walk back to a burning flame.**

---

## 6. The feedback map

Principle (Returnal's restraint [S]): a middle-ground baseline, peaks reserved. Rumble only on a confirmed
contact, never on a miss. Every layer is written with the sound and fired by the core on the contact step.

### 6.1 Rumble for a plain dual-motor pad

L = low motor (weight), H = high motor (edge). `strength, hold steps, release steps`. **Minimum pulses: H ≥ 4 steps
(≈ 33 ms), L ≥ 8 steps (≈ 67 ms); mixer floor 0.12** (below it the motor is mostly unfelt), all re-measured on the
owner's pad in lab phase 0 and tuned per pad.

| Event | Pattern | Class |
|---|---|---|
| Footsteps, running, whiffs, jump take-off | **none** (lab variant: take-off H 0.15 hold 4) | — |
| Cap (hood flick) | H 0.15 hold 4 | 1 |
| Landing (by fall speed) | L = 0.15 + 0.55k, hold 8 + 8k, release 6; H 0.20 hold 4 from a hard landing (12.7 m/s); `k = clamp((v − 9.05)/5.28, 0, 1)`; nothing below 6.03 m/s (pass J: the old 4 / 6 / 3.5 × 1.51, the same fall heights) | 2 |
| Roll | L 0.20 hold 10 release 10 | 2 |
| Sweep → flame **gives** | H 0.30 hold 4 → L swell 0 → 0.18 over 24, release 36 | 2 |
| Sweep → pole **takes**, deliberate copy (weight then click) | L 0.22 hold 8 → H 0.25 hold 4 | 2 |
| Sweep → lit pole takes from a younger lamp | H 0.25 hold 4 → L swell 0 → 0.15 over 24 (the "give" shape, softer) | 2 |
| Dry tock | H 0.18 hold 4 | 1 |
| Refused | H 0.45 hold 4, gap 4, H 0.20 hold 4 (the "no" shape) | 2 |
| Sweep on iron (ring + hitch) | H 0.20 hold 4 + L 0.12 hold 8 | 1 |
| Plant, ordinary | H 0.28 hold 4 + L 0.30 hold 8 release 4 | 2 |
| Plant, perfect | H 0.40 hold 5 + L 0.38 hold 10 release 6 | 2 |
| Vault plant / vertical tick / perfect release | L 0.25 hold 8 / H 0.15 hold 4 / + H 0.30 hold 4 | 2 |
| Bell | L 0.25 attack 4 hold 10 release 40 + H 0.20 hold 4 | 2 |
| Link bonus (sound and rumble only) | + 0.02 H and + 0.016 L per link from link 2; cap **+ 0.10 / + 0.08** | — |
| Karaltı, wrong hour (cold answer) | **H 0.16 hold 6** (a thin, distinct shape) | 1 |
| Karaltı **lifted** (unveil) | L swell 0 → 0.22 over 30, release 30; no H | 2 |
| Karaltı reaches (telegraph) | H 0.14 hold 4 at the lean | 1 |
| Karaltı closes on her fire | L 0.45 hold 10 release 10, no H | 3 |
| Karaltı **calmed** (never a victory) | authored per person, no stronger than L 0.30, a swell | 3 |
| Socket plant / hood open | L 0.30 hold 8 / H 0.15 hold 4 | 2 |
| Socket pressure | **a pulse every 0.5 s**: L 0.10 rising to 0.30 by the press time, hold 8, release 6 | 2 |
| Perfect hold click | H 0.35 hold 4 | 2 |
| Socket release (ordinary) | L 0.45 hold 10 release 10 + H 0.30 hold 4 | 3 |
| **The chapter's action peak** (once per chapter: the set piece's perfect vault in P; the release after a perfect hold in the Street) | L **0.75** attack 1 hold 14 release 12 + H 0.55 hold 6; then 36 steps in which classes 0–1 are silent | 3 |
| Breath exhale (≥ 3 links) | L 0.25 hold 8 release 24, after the landing pulse; then 36 steps in which classes 0–1 are silent | 2 |
| Bumping a person | nothing | — |
| A reunion | authored per person, below L 0.75 | story |
| **Reserved peak** | L **0.9** swell over 60, hold 30, release 90: **once in the game**, the first strike of the wound clock in F | story |
| F: the clock ticking | H 0.15 hold 4 once a second in step with the tower, until she leaves the clock room | story |
| F: grandfather's lantern | **nothing at all** | — |

**Mixer** (core, natively tested): max per motor, never a sum; class 3 ducks classes 0–1 to 30 % for 18 steps;
**forced silences (after a peak, an exhale, a calming) mute only classes 0–1, never a class-2 contact**; floor
0.12; zero at once on pause, focus loss and inside a hush volume. Hit-stop never freezes the envelopes. The shell
plays **two motor levels per frame** through the force-feedback call verified in lab phase 0 (§10.2).

### 6.2 Hit-stop (steps; rules A8)

| Event | Steps |
|---|---|
| Sweep → dry tock / iron / refused | 4 / 4 / 4 |
| Sweep → flame gives / pole takes | 6 / 6 |
| Sweep → bell | 8 |
| Plant ordinary / perfect | 6 / 8 |
| Vault plant / hook catch | 4 / 4 |
| Karaltı lifted / wrong hour / calmed | **0 / 0 / 0** |
| Socket release / after a perfect hold | 12 / 16 |
| Inside a hush volume | 0 |

Cap 16 frozen steps per rolling 120; repeats per A8.4. The flame keeps moving through every freeze (A8.2).

### 6.3 Camera
- **Kicks, not shake** (one cycle, back over 10 steps): plant 2.5 cm down; sweep connect 1 cm along the strike;
  vault release 2 cm back; hard landing (≥ 12.7 m/s) 3 cm down. Caps 4 cm and 0.3°.
- **Trauma shake** only for bells (0.15) and the chapter's action peak (0.3); deterministic value noise.
- **Framing:** re-centre on landing, never follow the arc, except in a breath of ≥ 3 links, when the frame
  rises to hold her apex; look-ahead 1.0 m walking, 2.0 m running; breath dolly 2 % per link (cap 4 %,
  switchable off); the survey frame (A13.2); action spaces may use a 14–16 m camera zone (A9.3); 2.39:1
  letterbox only in set pieces.

### 6.4 Sound
Three layers per action: **body** (cloth, breath, a small effort, never a shout), **contact** (glass, iron, brass,
wood: the thing's own), **world answer** (*fwump*, an awning, a bird lifting). Pitch ± 0.08 with round robins on
cloth and footsteps. Link notes follow the street's iron phrase (A7.8). **The bigger the moment, the quieter the bed
beneath it; the loudest thing in a breath is the street answering after she lands.**

**Saatli has no pulse and no chime.** While the tower is stopped the town is dry, without a beat, and its chime is
never heard, not in fragments, not in her play. Her lines play the town's other iron: fountain spouts, door
knockers, brackets, a tram wire where there is one. When she winds the clock in F the whole chime sounds for the
first time, and inside it, as a quotation of intervals, the player can hear the phrase of their own lines.

### 6.5 Keyboard and mouse players
Every visual and audio layer, plus substitutes for the motors [S→P]: low-motor pulse → a **sub-bass layer**
(40–80 Hz, 60–150 ms) in the contact sound; high-motor edge → a crisp transient and the **2-frame emissive flash**
on the struck polished spot; swells → a warm bloom swell on the flame and a faint vignette breath; socket pressure
pulses → a low pulse under the held pool; the tower tick in F as sound alone. Hit-stop is identical on every
device. These substitutes stay on for pad players too.

### 6.6 Options (Turkish first)
*Titreşim* on/off · *Titreşim gücü* 0–150 % · categories *Darbe* (strikes), *Hareket* (body), *Dünya* (fire,
bells, sockets), *Hikâye* (story beats) · *Vuruş donması* Açık / Azaltılmış / Kapalı · *Kamera sarsıntısı* 0–10 ·
*Nefes kamerası* on/off · **Tuş atama** (full rebinding, pad and keyboard) · the assists of A14.6.

---

## 7. Quiet and motion: the pacing rules

1. **The breath is the unit of action, and it is short** (1–4 s, a long one 8 s).
2. **Fixture density is the volume knob.** Puzzle spaces with an open condition, interiors and the approach to
   every shiver have no iron (the verbs still work and find nothing to answer).
3. **The sky turns only in stillness** (A13).
4. **The hearth does not travel.** Lokum never rides during action; every action space radiates from him.
5. **Per chapter: one set piece of 60–150 s and two iron lanes of 20–40 s** between puzzles, each with its two
   lines; none in the **3 minutes before** the chapter's shiver, none in a ★ puzzle's space (V21). Under the
   one-town premise the evening passes are the hand's home: roughly half of play is evening.
6. **One action peak per chapter** (L 0.75) and **one reserved peak in the game** (L 0.9, F). Reunions have their
   own authored shapes below the action peak.
7. **Hush volumes** on every ★ anchor and reunion threshold (A7.11).
8. **Rumble is silent most of the time:** no footstep texture, no continuous hum, nothing in cutscenes but
   authored beats.
9. **Leading a calmed karaltı is a walk:** the fight ends in walking, never in a fanfare.
10. **The town answers behind her.** Rewards are seen after she has moved on, never in her face.
11. **The morning after the funeral is quiet.** P before the pole is the body only.

---

## 8. What each chapter gains

The chapter list is the signed one (`CHAPTERS_V2.md`, whose action additions are written into it). **The owner has
not yet chosen between one town and the journey.** P and F are Saatli either way and are designed in full; the
Street of Four Hours is designed to become a Saatli street; journey set pieces are sketches, carry no new names, and
each has a Saatli re-home. **The vertical slice of the action layer is P's "Son Tur" plus the Street at night**; I
is not in it until the owner decides.

### 8.1 P — Saatli, 05:17 · morning side, no karaltı · vertical slice

**The hand:** P1–P2 the body only (the bus-stop wall, the garden steps, a handcart). P3: the pole, hoodless, on his
bench; she threads the wick and fits the hood (3 s, her hands, a close shot). P4 unchanged. Then Son Tur. The chalk
arrows on Saatli's walls, her shortcut as a girl, are **fresh**: he went on redrawing them after every rain. Never
explained; placed for those who look.

**Set piece — "Son Tur" / The Last Round** (≈ 90 s, after P4, from the tower foot past the workshop door and down
the stepped lane to the gate and the bus).
- **0–20 s, iron lane:** at the tower foot a cold hanging bell (the old fire bell): the first sweep of the game rings
  it (8 steps of hit-stop, the bell's rumble, pigeons lifting into a high path along the eaves); two shop signs
  swing for 2 s when swept and become hitches. Cold iron, real contact.
- **The copy:** at the workshop door she caps and sweeps his lantern: the capped pole takes 18:47 (*fwip*, weight then
  click). The lantern takes from no one.
- **His round:** the stepped lane keeps six old oil bracket lamps the town replaced with electric ones decades ago and
  that Sabri Efendi went on lighting every evening on his way home. Cold since he died. Each one swept opens a small
  honey pool (the paste is trivial here: the lamps are unlit). At 18:47 the shops' **awning arms** roll out where the
  pools reach them: the routine fixture, an upper line above the shopfronts, together with the eave brackets and
  gutter hooks. People inside the pools are at their evening at five in the morning (tea, a radio, a man with a paper);
  no strike point is within 1.5 m of their windows. Nobody sees her.
- **The first plant** on a bollard below the first lamp; the first breath of four links gets the first answer
  (pigeons off the cornice).
- **The action peak is the vault** over the fallen steps at the lane's last turn: a **3.0 m** gap that an ordinary
  vault clears with room; a **perfect** vault carries on to the upper landing **3.6 m** out (a visible extra: his
  bench on the landing, where he rested). The plain stairs beside it are the lower line.
- **His rest stone** at the same turn has an iron ring (the first socket): planting the honey pole and letting go moves
  only the light. A rehearsal of his ring in F, not explained.
- At the gate the bus idles. She folds the pole. From the bus step: a staircase of honey windows under a lavender sky.
- Pacing: shiver (P2's second tea glass) → reward (P4) → motion (Son Tur) → stillness (the bus pulls away).

### 8.2 I — Kapadokya, arc 04:45–07:15 · journey frame (sketch, not in the slice)

**The hand:** the perfect plant; copy with only one lamp burning. **The ridge path between I2 and I3** (≈ 90 s) uses
only what I2 has taught: a cave-door lamp lit from Lokum at the current sky, and the copy. Its routine fixture is on
one sky state only (the dovecote landing boards are out because the sky is already past 05:45); the boards are
**plant-only strike points, never standable**. No kept hour against a turned sky before I3; no socket on the ridge.
The field (I3) keeps zero fixtures. *Saatli re-home:* the roofs above the baker's at first light.

### 8.3 IV — Nil, noon · journey frame (sketch)

**The hand:** the long line (the step link on flat ground). **Set piece at the ferry and the relay (IV1, IV3)**: jetty
bollards and sluice posts as iron. The shaduf of IV2 stays a working tool and is never a strike point; the farmer's
channel posts may be plant iron outside IV2's space. *Saatli re-home:* the market at noon, awning frames.

### 8.4 IX — the Street of Four Hours, by night · vertical slice, the stand-alone room

**The room.** The four houses (x 70, 76, 82, 88) on the night pass, **before** the street's day is solved (the room
starts in an authored state; in the full game it is the trace of the player's own morning pass). Sky 20:00 (blue
band). Kit per house: kerb bollard, lamp post (bar 1.4 plant-only, port 2.2, crown 2.6 plant-only), sign bracket 2.1
plant-only, an awning arm on the two ground-floor shops (the routine fixture), eave brackets above the windows. Lamps
70 and 76 burn **Dawn** (her own morning traces: she took the seamstress for a morning person); 82 is unlit; **88 has
no lamp** (the puppeteer keeps the sky's hour). One **socket** in the arcade opposite 80, on the clockmaker karaltı's
loop. Lokum settled under the arcade at x 63 with Dawn, and he has the Noon lens. Her pole starts lit with the sky's
blue (evening side).

The **seamstress's karaltı** (morning hour: day band) stands wrapped round lamp 76 (it burns a morning-side hour).
Its want: the unfinished dress on the form in her window. The **clockmaker's karaltı** (morning hour: dawn band; he
wound his clocks at first light) walks its loop from his door at 82 toward its want at the street's end (placeholder
until the households round names it) and back. Both are the base behaviour; each household's own behaviour (A11.10)
is added after lab phase D.

**About sixty seconds:**
- **0:00** The arcade. Her pole burns blue. The clockmaker's karaltı, passing, turns toward her evening fire at 2.5 m,
  leans (its edge brightens), reaches: she skips back. The hour on the pole is the danger, from the first second.
- **0:04** Back to Lokum. She raises the astrolabe (she stops; the survey frame shows the four signs), chooses Noon,
  kneels (1.4 s): Lokum white-gold. X at Lokum: the dip; the fresh Lokum gives, the pole takes Noon. Morning side:
  nothing reaches for it now.
- **0:10** She runs. Bollard at x 73.5: jump, down + X late: perfect, she rises to 1.95 m (link 1, the ribbon starts,
  her breath stops). Near the top, X over the seamstress's karaltı: **the lift**, the night drawn off like a cloth,
  and for 0.6 s a woman's face turned to her own window (link 2). It lets go of lamp 76 and stands, unveiled.
- **0:12** Falling past lamp 76, X at its port: the Noon pole (kindled at the dip) is younger than the lamp's Dawn, so
  it **gives** (link 3). The pool opens over 0.8 s and reaches the karaltı: a right-band pool, so it is **calmed**
  (A11.7: its own authored swell, no freeze). Half a second later, at the window, the seamstress's morning half sews in
  noon light; the tailor's awning arm rolls out.
- **0:14** Still in the breath: she plants on the new awning arm (link 4): the place answers (pigeons off the arcade).
  She lands on the far kerb and jumps again within 0.2 s (a step).
- **0:17** The clockmaker's karaltı comes down its loop. Noon is wrong for it (it would pass through as smoke). She
  needs Dawn: **cap** (LB, *tink*), bounce on bollard 70, X at lamp 70: **copy** (weight, then the click). Dawn on the
  pole, kindled this step.
- **0:21** Bounce on 70's bar; X over the clockmaker's karaltı as it walks: the lift; his face toward his window. It
  stops, unveiled, 1.4 m from the arcade ring.
- **0:23** She lands, slides in to the ring; the frost line of the pool-to-be lies on the cobbles; she sets it under
  the karaltı's feet and plants. The Dawn pool grows and its edge reaches the figure as it completes: **perfect hold**,
  one click. Calmed. She holds; it stands at the edge looking up at his dark window.
- **0:30** She lets go: the Dawn pool shuts, the street catches up, the chapter's action peak (L 0.75), then nothing.
  A long exhale; the hush lifts; Noon and Dawn audible on one blue street.
- **0:35** Walking. Two calmed karaltılar follow at her pace, heads turned to their windows. The reunion is next, and
  asks for the sky turned to the turning of the day: standing still, with the astrolabe.

Two or three good next moves at every moment (designer's lint, playtested). Every scripted strike lies inside its arc
(V26). *Saatli re-home:* four Saatli households, Saatli's iron and polish, awning arms.

### 8.5 X — the snow temple, evening · journey frame (sketch)

**The hand:** stillness as a skill: holding a socket a long time. **Set piece on the stone-lantern path** (sparse
iron, bells), with one socket there. X3's hall doors are untouched and are never a socket's subject. *Saatli re-home:*
the mosque courtyard at evening.

### 8.6 XII — the lighthouse, midnight · journey frame (sketch)

**The hand:** the hook swing (A5), only if the lab admits it. **Set piece:** the climb in the pier's storm rigging,
ending at the gallery, **before** XII2. The great lamp's wick door is **not a sweep target** (Lokum or a taper only):
Lokum's hoist role stays. *Saatli re-home:* the clock tower's scaffold at midnight.

### 8.7 F — Saatli, the whole day

**The hand:** letting go. **F1 stays a standing puzzle** with its five tools enforced by data (`CHAPTERS_V2.md` F1).
**The run between corners comes after `lamps_ok`**, as the walk to the lantern: the town's whole iron open, his polish
everywhere, except on the five wedding brackets, the only bare iron in Saatli.
- **The last breath under his pool.** Its exhale's chord **does not resolve**: the voices stop as if broken, though
  she did not fall. Nothing says why.
- **The lantern (M13).** She leans the pole against the wall first, in plain view. She presses X: the first press of
  that button whose answer is her hands, not the pole. While held she cups her hands round the glass and breathes in;
  the camera does not move; nothing rumbles. **Letting go after at least 1.2 s is the breath out, and it blows the
  lantern out.** (Sooner: the flame leans and stands back up.)
- **His ring by the door** (A12.7): planting and lifting moves nothing but the light.
- **The clock.** She winds it and sets it by the sun. The whole chime sounds for the first time (the reserved L 0.9);
  then the pad ticks once a second with the tower. *"Bu sabah ben kurdum."*

---

## 9. The animation list

Motion is authored by us as key poses (DIRECTOR_NOTES §8) and in-betweened by the core; **everything that can be
procedural is procedural**. Tier 0 = blocked mannequin clips for the lab; Tier 1 = the slice; Tier 2 = later.

### 9.1 Lale — Tier 1 keyed (16)
idle · walk · run (pole carried) · turn skid · **air pose set** (rise / apex / fall: one 3-pose blend driven by vy,
replacing take-off, rise, apex and fall) · land (light and hard by the existing pelvis drop) · mantle · sweep (one
clip) · plant extend · spring off iron · vault run-plant · vault pivot-release · socket plant-in · socket hold (lift =
plant-in reversed) · check-swing gather · hood repair (P3, close).

### 9.2 Lale — procedural in the core
- the pole **slides along its own axis in the hand socket** so the tip meets the strike point exactly on the contact
  step (no arm IK);
- an **additive aim rotation** on clavicle and spine for the sweep (one clip covers every height and the air arc);
- the hood flick as a rotation of the pole's own joint; put out = the existing `reach_up_lamp` plus the hood held down;
- inhale-hold and exhale through `st_anim`'s breathing parameter;
- people: stop plus a look-at (no *pardon* clip); stepping back when her fire is closed over: a root offset over the
  hard-landing pose;
- the ember ribbon is particles.
Tier 2: roll; F's cupped hands at the lantern; the hook set (catch, swing poses, release).

**One clip contract.** The merged action + puzzle clip list replaces `st_player.h` `player_clip_names` (core team; see
`CORE_DELTA.md` §10.8): rail-era clips (`hop`, `stairs_up/down`, `ladder`, `turn` on the spot) are retired before
anything is keyed.

### 9.3 Lokum
New: **withdraw-and-peek** when a karaltı passes within 2 m (1 clip, Tier 1). Head tracking of Lale on iron is
procedural. Never struck, thrown or carried in action.

### 9.4 Karaltı (one shared rig; silhouettes per person)
Root motion plus held poses: walk, wrapped, lean (the reach), press at a pool's edge, calmed stand, follow-walk. The
lift is a **material effect** (the night drawn off upward, the pale face plane shown 0.6 s), not a clip. Each
household's behaviour: one pose each, Tier 2.

### 9.5 Rules
Input beats animation. No squash and stretch on Lale; the coat does it. The lift reads as **care**: the hook end
passes over the head, never a stroke toward a body. The plant is a **vault off iron**, never a pogo; no tucked knees.
Her first sweep is practised: she walked his round with him as a girl.

---

## 10. What the core and the shell must add

### 10.1 The core (portable C++, TECH_SPEC §4.1, natively tested; rule numbers in tests)
1. **`st_body`** — the player body: kinematic controller in one play plane, §2.3 in data, integer timers, collision
   (segments, one-way ledges, voids, no-vault, safe ground), the apex table (A3.4), landing classes, roll, mantle,
   void cut, A1.4–1.8.
2. **Collision and strike data**, authored in the Blender layout scene as named curves and empties and exported by
   `pipeline/cozykit` into chapter JSON; strike points per asset in the catalogue (A9.1); sockets in chapter data.
3. **`st_strike`** — sweep (ground and air arcs), plant (seek, latch, resolve, grade), vault, socket plant, cap and
   put-out; target choice (A2.2–2.3); routine-state filter and settled-source rule (A9.5–9.7); the check-swing
   (A10.3); meetings through the existing R2 code on the contact step.
4. **`st_breath`** — links, the visited set, the step link, run-cap growth, ribbon length, answer index, note index,
   exhale class, hush volumes.
5. **`st_feedback`** — hit-stop scheduler (A8), camera kicks and trauma, rumble envelopes, classes and the mixer
   producing **two motor levels per frame**, contact sounds as `AudioCmd` on the contact step, glints and keyboard
   substitutes.
6. **`st_karalti`** — loop and want, morning-pool walls (R6.5a), wrap, reach and closing, lift, settle (A11.7),
   follow; per-person parameters; the seam evaluator behind a flag until R12 signs.
7. **Sockets** in the hour field (the held pool as a hand-flame source).
8. **Validator** V19–V27 (`CORE_DELTA.md` §5) with a **route bot** for movement proofs.
9. **`st_sim`** — feel traces (`--trace feel`) byte-equal across runs; puzzle `.sol` scripts use `goto <stand point>`;
   route scripts are separate.
10. **FrameView:** `RumbleView {low, high}` every frame; `BreathView` (links, note, ribbon, hush); strike debug shapes;
    Lale's pose request through the skinned-character path.
11. **`feel.json`**: every tunable of §2 and §6, hot-reloadable (F5); the single source.

The action layer adds **no new hour logic** beyond M2–M7, M9, M11 and M13.

### 10.2 The Unreal shell (thin; verified API only)
1. Input polling for J, K, N, LMB, RMB, LB, B and stick down, bound by physical key if verified; key names added to
   `ue_api_facts.json` honestly.
2. **Rumble:** two motor levels per frame from `RumbleView`, through the force-feedback call that **lab phase 0
   verifies against the real 5.8.4 headers** (candidates: `APlayerController::PlayDynamicForceFeedback` with a
   handle, or `IInputInterface::SetForceFeedbackChannelValues` [?]); stopped on pause and focus loss. Nothing in
   phase B is built until the owner says "I feel both motors".
3. Hit-stop presentation: hold particle time if wanted (the core has frozen its own step).
4. Keyboard substitutes are ordinary core audio commands and emissive scales.
5. Debug overlay on F1 with live tunables and strike shapes; F5 reloads `feel.json`.
6. Options and rebinding are the core's draw list; the shell stores nothing.
7. The shell plays no rumble, shake or hit-stop of its own and decides none of them.

---

## 11. The feel lab (summary; brief: `docs/handoff/briefs/feel_lab.md`)

A strip beside the white test rig ("Saat Bahçesi"), in the chalk-white maquette look, **never called a demo of the
game**. **Its code is the game's code**: `st_body`, `st_strike`, `st_breath`, `st_feedback` and later `st_karalti` are
written directly in `Sunturn/Source/Sunturn/Core/` with tests in `native/tests/`; the demo only builds the strip and
calls them. Phases, each gated in two tiers (**the owner plus replay measures, binding**; outside testers optional and
able only to raise a concern):

| Phase | Build | Binding gate |
|---|---|---|
| **0 · Rumble** | verify the force-feedback call on the owner's PC; a rumble test page (each motor 0.1–0.9; pulses 33/45/67/90 ms) | the owner: "I feel both motors" and names the shortest pulse they feel |
| **A · The body** | run, jump, forgiveness, mantle, landings, roll, void cut; framing at the real 21 m camera; F5 tunables | the owner jumps and lands within 10 s unprompted, calls the jump "hers" (not floaty, not stiff), picks 0.11/0.14 s and 2.25/2.5/2.8 m blind; replay: no more than two falls into the 2.4 m gap |
| **B · Strike and plant** | ground and air sweeps, plant latch/resolve, polished spots and glints, lamps with the R2 subset, hit-stop, rumble mixer, keyboard substitutes | the owner strikes within 30 s and bounces within 60 s; replay: ≤ 1 strike/plant confusion per 10 minutes, perfect rate pad vs keyboard within 15 %; the owner can name the next strikable thing at the real camera |
| **C · The breath and the hour** | breath, ribbon, answers, cap/copy/paste, vault, socket hold | the owner finds copy and paste without the rules card within 20 minutes; replay: < 1 overwrite (lamp or pole) per 10 minutes; the vault found unprompted |
| **D · The karaltı** | the person-shaped stand-in: loop, wall, wrap, reach and closing, lift, settle, follow; the three-lift variant behind a switch | the owner describes what they did to the figure in their own words first; none of *vurmak, dövmek, dayak, düşman, canavar, öldürmek* (or hitting, beating, killing, enemy); "did the third figure tell you something the first two didn't?"; a capture to 2–3 people the owner chooses, if possible |
| **E · The hook** (optional) | A5 on two brackets | only if C/D show the verbs going stale |

---

## 12. The cut list (applied)

Cut from v1: **launch props** (and every hour-dependent collision); **lanes**; the **stumble** landing; the **standing
take-off**, **snuff**, ***pardon*** and second aim clips; **I from the slice**; **sweep-radius growth**; the **tower
chime's fragments** in play; the **unveil's hit-stop** and the beaten-carpet gesture; **wrong-hour growth**; the
**0.3 s lean**; **the stitched second touch as a way to calm**; **template behaviours** (*swallows flames*, *stitches
the street shut*, *undoes what she did*, *chases the light* as reusable types) and **unnamed karaltılar**; **holding X
to put out**; **standable bars, crowns, brackets and dovecote boards**; **swinging rumble**; **the continuous socket
hum**; **Lale's 2- and 3-step freezes**. Deferred: the hook (phase E), the seam rule (R12), noon and midnight play.

---

## 13. The order of building

| # | Step | Done when |
|---|---|---|
| 1 | **Lab phase 0** (PC round): the force-feedback call verified into the facts files and stubs; rumble test page | the owner feels both motors |
| 2 | `st_body` native, with every number tested; the strip's collision; **lab phase A** | phase A gate |
| 3 | `st_strike`, `st_feedback` (hit-stop, mixer, kicks, glints); **lab phase B** | phase B gate |
| 4 | `st_breath`, cap/copy/paste, vault, sockets; **lab phase C** | phase C gate |
| 5 | `st_karalti` with the person-shaped stand-in; **lab phase D** | phase D gate |
| 6 | Core M3 (world simulation) rewritten for the free body: `st_body` in the step, RailGraph kept only for Lokum's generated path and people | `make -C native test` green |
| 7 | Validator V19–V27, route bot, `goto` puzzle proofs, collision export from Blender, the reachability overlay on previz stills | D1–D5 green on P |
| 8 | The slice: P with Son Tur, then the Street at night as a stand-alone room | PC captures; the owner plays |
| 9 | Lab phase E (hook) only if needed; then the remaining chapters' set pieces and iron lanes | per chapter D1–D5 and route bots |

---

## 14. Open questions and the test that settles each

| # | Question | Default | The test |
|---|---|---|---|
| Q1 | Is one right-hour lift + the rule enough, or does the fight need three lifts? | one lift + rule | lab D, both variants |
| Q2 | Does "the younger gives" read in the air? | the tells of A6 | lab C: copy/paste found; overwrite logs |
| Q3 | Body numbers (0.11/0.14 s; 2.25/2.5/2.8 m; capsule 1.10/±0.45; resolve 0.15 m) | §2 | lab A–B |
| Q4 | Do the verbs go stale by hour two without the hook? | no hook | lab E plus a 40-minute iron session |
| Q5 | Does 0.2 + 0.15 s make awnings feel like lag? | 0.2 + 0.15 | lab C with 0.1+0.1 / 0.2+0.15 / 0.3+0.25 |
| Q6 | Is hit-stop with the breath camera seasick on the owner's screen? | caps of A8, 4 % dolly | lab, camera options toggled |
| Q7 | Does the force-feedback call exist as assumed, and which pulse lengths does the owner's pad render? | §6.1 | lab phase 0 |
| Q8 | Is the vault read as adult? | vault off iron | lab with the first real Lale clips |
| Q9 | Saatli's street lamps stay electric? | yes | director |
| Q10 | The seam rule (R12) | placeholder | PREMISE_V3's round |
| Q11 | One town or the journey | both designed for | the owner |
| Q12 | Do the generated rigs carry the pole slide and aim additive well? | blocked mannequin | the first real clips |
| Q13 | V19's route-bot cost | ground-to-ground arcs only | time it on the lab strip |
| Q14 | Is the ember ribbon + answers + notes + exhale enough "kombo" for the owner? | yes | the owner's word after lab C |
| Q15 | Do physical key bindings work on a Turkish F keyboard? | physical | PC round |

---

## 15. Originality notes

Learned from many games; copied from none. A web check (2026-11-27) found several small jam games titled
"Lamplighter" in which a player lights lamps in a platformer: **lighting lamps while platforming is not new**, and
nothing below claims it is.

| Neighbour | What it does | How we differ, in the act and not only the words |
|---|---|---|
| **Kena: Bridge of Spirits** [moderately sure] | the feel of combat against the corruption of spirits' unresolved grief, cleansed and helped to let go | no combat at all on the body: the lift passes over the head; the karaltı is half of a living neighbour you meet by day, calmed by its own morning hour laid by the rule, and the reunion is two carried flames at a seam, standing still |
| **Alan Wake** [sure] | light strips a darkness shell from person-shaped enemies before they are fought | no light weapon, no beam, no fight after: the right **hour**, not light, lifts the night, and the wrong hour passes through harmlessly |
| **Sea of Solitude** [moderately sure] | loved ones appear as dark monstrous forms of what they suppress | no monster scale, no boss forms, ever: the karaltı is a person's own silhouette, the size of a person |
| **Gris** [sure] | a wordless adult grief platformer with a dark figure | our grief is carried by a rule about hours and a town of living neighbours; no colour restored by progress, no chase |
| **Planet of Lana** [sure] | a cinematic 2.5D side-on journey with an animal companion | Lokum is the hearth of a rule (every flame starts at him), slow and never a helper in movement |
| **Shady Part of Me** [from the web check] | a girl and her detached shadow solve puzzles together | our halves belong to other people, and they are rejoined, not co-piloted |
| **Shovel Knight / DuckTales** | straight down-pogo on marked things | we took the rule (straight, marked, uncancellable) and nothing visible: she vaults off iron with a 1.8 m pole |
| **Hollow Knight / Silksong** | pogo on enemies and spikes | no pogo on anything hostile or alive; no hazards as springs |
| **Ori** | launch off enemies and lanterns; light against dark | no launch off anything; lamps are lit by the sweep and only their iron bounces |
| **The Pathless** | strike talismans to keep speed | our targets change the world's hour |
| **Tony Hawk / OlliOlli** | chains, the manual, grades | no score, no banking, no counter; the step link and two grades only |
| **Dustforce** | combo by cleaning dust off creatures | no grades, no meter; the karaltı is lifted once, calmed by its own light, and followed home |
| **Persona** | battles against one's suppressed self | no battle, no defeat; the half is reunited at a seam |
| **Celeste** | forgiveness numbers, assists named neutrally | numbers and philosophy only; no dash, no stamina, no climbing |
| **Limbo / Inside** | the grounded body; respawn without load | weight only; no trial-and-error deaths |
| **Sky: Children of the Light** | a candle lights others' candles | our flame carries an **hour** passed by a precedence rule at speed |
| **Momo** (Michael Ende) | grey men, stopped time, a tortoise | the karaltılar are half of living people, not thieves of time; Lokum is an animal |

**What we believe has not been done** (no example found; a small game may exist [?]): at-speed strikes that copy and
paste a continuous quantity (an hour) between many owned sources under a precedence rule (the younger gives), so that
the order of touches in one breath is the skill, the world's routines answer it behind the player, and the evening's
figures are calmed by laying the right hour rather than by damage. This sentence is not used in marketing until a
fuller search ("shadow halves reunion game", "hour-carrying flame platformer") has been run again before release.

Never used in the game or its marketing: "combo", "combat", "enemy", "kill", "timeshift", "time bubble".

---

## Appendix A — the rules card (Turkish first)

> **SEK · VUR · ATLA · TUT**
>
> **Sek** — Zıpla. Koşarak zıplarsan daha uzağa gidersin. · *Jump. A running jump goes farther.*
>
> **Vur** — Dedenin fener sırığıyla vur. Bir fenerin ağzına vurursan iki alev buluşur.
> *Strike with grandfather's pole. Strike a lamp's port and two flames meet.*
>
> **Havada aşağı + Vur** — parlak demire çakar, üstünden sıçrarsın. Son anda basarsan daha yükseğe.
> *In the air, down + strike: plant on bright iron and spring off it. Press at the last moment for more height.*
>
> **Koşarken aşağı + Vur** — sırığa dayanıp atlarsın. · *Running, down + strike: vault.*
>
> **Kapa** (LB / K) — sırığın başlığı kapanır, alevi söner. Bir fenerin ya da Lokum'un yanında basılı tutarsan
> o alevi söndürürsün. · *Cap: the pole's flame is out. Held beside a lamp or Lokum: you put that flame out.*
>
> **Alevler buluşunca** · *When flames meet*
> Yanan sırık, sönük fener → fener **senin saatini** alır. · Kapalı sırık, yanan fener → sen **onun saatini**
> alırsın. · İkisi de yanıyorsa → **daha yeni yakılan verir**; veren önce parlar. · Dedenin feneri kimseden almaz.
> *Lit pole, dark lamp: the lamp takes your hour. Capped pole, lit lamp: you take its hour. Both lit: the more
> recently kindled gives; the giver blooms first. Grandfather's lantern takes from no one.*
>
> **Tek nefes** — Ayakların yerden kesildiği andan durana kadar bir nefestir. Durunca sokak cevap verir.
> *From the moment your feet leave the ground until you stop is one breath. When you stop, the street answers.*
>
> **Akşam** — Karaltılar akşam ateşine uzanır. Sahibinin sabah saatini taşıyan sırıkla üstünden geç: gecesini
> kaldırırsın. Yanlış saat içinden geçer, zarar vermez. Kendi sabah saatinin ışığı onu yatıştırır.
> *Karaltılar reach for evening fire. Pass the pole carrying its owner's morning hour over it: you lift its night.
> A wrong hour passes through, harmless. The light of its own morning hour calms it.*
>
> **Yuva** — Yanan sırığı demir halkaya dik, tut: ışığın orada kalır. Bırakınca her şey yetişir.
> *Socket: plant the lit pole in an iron ring and hold: your light stays there. Let go and everything catches up.*
>
> Lale düşüp incinmez, ölmez. Ateşini kaybedersen yanan bir alevden yeniden al. Parlak, aşınmış demir vurulabilir.
> *Lale is never hurt and never dies. If you lose your fire, take it again from a burning flame. Bright, worn iron
> can be struck.*

---

## Appendix B — the stress test, finding by finding

A = accepted and the design changed; P = accepted in part; R = rejected. Section numbers of the old text are the
findings' own; the new rule is given.

| # | Source | Finding | Verdict | Where now |
|---|---|---|---|---|
| T1 | thumb | plant capsule makes bounce height vary; "perfect" the default | **A** | A3: latch buffer, resolve at 0.15 m, absolute apex, perfect 0–10 steps before resolve; perfect apex raised to +1.35 so bar → crown has 0.15 m to spare |
| T2 | thumb | every running jump lands hard or rolls; the roll kills the breath | **P** | §2.3: light < 7.2, hard ≥ 7.2 (12), roll 38 steps cancellable after 8 and breath-keeping; landing rumble k from 6; **stumble cut entirely** (cost) instead of moving it to 9.3 |
| T3 | thumb | a karaltı on the ground is outside the air sweep | **A** | §2.5 air arc −75°..+40°, 1.9 m, down-weighted when falling; one clip + aim additive; V26 |
| T4 | thumb | holding X to put out runs a meeting first | **A** | put out = cap held 0.6 s (§2.2, M12) |
| T5 | thumb | striking while rising cuts the jump | **A** | A1.4–1.5 with tests |
| T6 | thumb | four targets on one lamp post; overwrite margin unmeetable | **A** | §2.6 plant-only bar/crown/bracket; A2.2 category first; A2.3 margin vs ports only |
| T7 | thumb | diagonal stick plants; down brakes at the lip | **A** | §2.2 35° cone; A1.6 velocity kept 16 steps; lean cut (A4.4) |
| T8 | thumb | vault slow, jump undefined, P's peak needs a perfect | **A** | plant 8 + pivot 24, perfect ±5 at step 12, held jump, tick + creak; P's gap 3.0 m, perfect reaches the landing at 3.6 m |
| T9 | thumb | the breath has no payoff and can't be seen | **P** | answers every four links and "his round" line (A7.7); ember ribbon (A7.6); radius growth cut; run cap tapered to link 8. Not taken: the stopped tower hand twitching (the tower stays dead until F) |
| T10 | thumb | the first ten minutes give the weakest feedback | **P** | the cold bell and swinging signs open Son Tur instead of a lane before P2 (the morning after the funeral stays the body only, see R14); dry tock 4 steps, H 0.18 |
| T11 | thumb | the encounter is over in two seconds | **P** | the reach and closing at 0.9 m / 30 steps (A11.5); in the slice the wrapped lamp burns a wrong morning hour and the lift must be followed by laying the right hour, plus a copy for the second figure. Not taken: signature behaviours as "third-encounter variety" templates (see R16) |
| T12 | thumb | the freeze budget stutters | **A** | A8.4, §6.2 even steps, 16 per 120, no link bonus on freezes |
| T13 | thumb | rumble: links outrank peaks, silences swallow contacts, a hum, pulses below the floor | **A** | §6.1: bonus cap +0.10/+0.08, silences mute classes 0–1 only, pressure pulses, floor 0.12, wrong hour H 0.16 hold 6, take-off none, swinging none |
| T14 | thumb | the keyboard cap is under the left index | **A** | cap = K / RMB (F kept); physical binding to verify; rebinding; lab check |
| T15 | thumb | the check-swing bubble cancels strikes silently | **A** | A10.3 arc + 0.25 m, gather sound and flinch; V26 |
| T16 | thumb | the perfect socket hold can't be read; nothing pulls the karaltı to a morning pool | **A** | A12.2 ring preview; ±15 steps; R6.5a walls; the slice's socket sits on the loop |
| T17 | thumb | strike points too small; perfect-only routes unmarked | **A** | A9.2 0.12 m patches, same read for crowns; A9.3 glints |
| T18 | thumb | long holds tire the thumb | **A** | *Basılı tut yerine dokun* (A14.6) |
| T19 | thumb | the keyboard can't walk slowly enough to lead | **A** | A11.9 follow at her speed up to 1.6 m/s, never lost |
| T20 | thumb | too little action | **P** | one set piece + two iron lanes per chapter (§7.5); "his round" line; evenings as half of play under the premise. Not taken: iron lanes in puzzle spaces with an open condition |
| R1 | rule-tone | karaltılar herded by pools against R6.5/§8 | **A** | MECHANIC R6.5a, §8 amended, R7.5 sides signed |
| R2 | rule-tone | an agent decides local hours; K2/V14 broken | **A** | K2 amended; A11.4 own lamp only; A11.11 agent-free puzzles; V23 |
| R3 | rule-tone | the free body clears Lokum's gates and strands him | **A** | full-height barriers; V24, V25; K11 |
| R4 | rule-tone | the lantern is three things at once | **A** | M13, A6 rows; V21 exemption by name; F's beat made honest (§8.7) |
| R5 | rule-tone | putting out starts a meeting | **A** | = T4 |
| R6 | rule-tone | the Street at night contradicts the solved day; check-swing blocks it | **A** | the night room starts before the day is solved, 82 unlit, no lamp at 88; A10.3 narrowed; sill cats away from lamps |
| R7 | rule-tone | the ridge path pre-teaches I3 | **A** | §8.2; boards plant-only; launch props cut anyway |
| R8 | rule-tone | set pieces sit on ★ puzzles | **A** | V21 hard; IV to the ferry/relay; X doors untouched; XII wick door not sweepable; F1 standing, run after `lamps_ok` |
| R9 | rule-tone | F1's five tools collapse | **A** | CHAPTERS F1: `light_by` per corner, the bakery lamp inside the shop, the garden wall full height |
| R10 | rule-tone | routine fixtures follow a second hour rule | **A** | A9.5–9.7: settled sources for look and hook alike; separate kit; the dwell difference stated |
| R11 | rule-tone | wrong hours do harm | **A** | growth dropped (A11.8); K8 stays true |
| R12 | rule-tone | the breath decides a permanent state | **A** | A11.7 pools and positions only; the second lift only extends the unveil |
| R13 | rule-tone | the overwrite guard ignores the carried hour | **A** | A2.3, A6.3; pole overwrites logged separately in lab C |
| R14 | rule-tone | the morning after the funeral is a platforming tutorial | **A** | P1–P4 body only; pole in P3; plant, vault and sweep taught in Son Tur |
| R15 | rule-tone | the unveil is a blow; *dövmek* | **A** | A11.6 the lift: no body contact, no freeze, a swell; Turkish banned words; Turkish speakers in gate D |
| R16 | rule-tone | a bestiary with a ritual peak | **P** | wants per person, no templates, no unnamed karaltılar, per-reunion sound and rumble, L 0.9 once in the game, the new gate question. Kept: one shared trait (the short reach for evening fire), because the pole's fire is the only thing that can be lost and needs a readable cause |
| R17 | rule-tone | the stopped clock's chime spent from minute 2 | **A** | A7.8 the street's iron phrase; chime unheard until F; intervals quoted there |
| R18 | rule-tone | windows become climbing iron | **A** | A10.6; check-swing extended to plant and hook (A10.3) |
| R19 | rule-tone | the hush comes too late | **P** | authored hush volumes (A7.11, from C8) rather than a core prediction; 4 s hold after the latch; the exhale's world layer suppressed |
| R20 | rule-tone | the closest neighbours are missing | **A** | §15 rows; web check run; the novelty sentence narrowed |
| R21 | rule-tone | the hit-stop determinism claim is false | **A** | A8.5 |
| R22 | rule-tone | "never touches lamps" contradicts wrapping | **A** | A11.4 |
| R23 | rule-tone | thirteen-year-old chalk | **A** | §8.1: he redrew them |
| C1 | cost | the lab is written twice | **A** | modules in `Core/`, tests in `native/tests/` (§11, brief) |
| C2 | cost | rumble unverified and late | **A** | lab phase 0 first |
| C3 | cost | gates need testers the project lacks | **A** | two tiers (§11) |
| C4 | cost | the validator unsound with hand flames in the air | **P** | A1.8: hand flames count only while grounded on standable ground (the speed clause dropped: actors' dwell and V7 on stand points already cover walking); bars never standable |
| C5 | cost | the animation bill | **A** | §9: 16 keyed clips, the rest procedural; one clip contract |
| C6 | cost | `.sol` scripts break on every feel tweak | **A** | `goto <stand point>` for puzzles, route bots for movement (CORE_DELTA §10) |
| C7 | cost | "the flame never freezes" vs determinism | **A** | A8.2 presentation only; A8.1 freezes every gameplay timer |
| C8 | cost | the hush flag fires too late | **A** | A7.11 hush volumes; V27 |
| C9 | cost | lanes are a subsystem | **A** | A1.1 one play plane per space; M10 |
| C10 | cost | two maps for Lokum and Lale | **A** | Lokum's path generated from ground collision (CORE_DELTA §10.4) |
| C11 | cost | launch props are expensive | **A** | cut (§12) |
| C12 | cost | the slice builds a chapter the owner may delete | **A** | slice = Son Tur + the Street at night |
| C13 | cost | polished spots are a few pixels | **A** | A9.2–9.3; lab at the real camera; closer action zones |
| C14 | cost | platforming geometry typed as JSON | **A** | Blender authoring and export; reachability overlay; budget revised (CORE_DELTA §8, §10) |
| C15 | cost | rail work still scheduled | **A** | CORE_DELTA §7, §10: the player rail contract withdrawn; RailGraph for Lokum and people; platform StandSet |
| C16 | cost | three sources disagree on the body | **A** | `feel.json` the single source; the motion brief's 4.8 m/s / 1.15 m and the garden's 2.4 / 4.6 m/s are superseded (their owners amend them before any run or jump clip is keyed) |

No finding was rejected outright; where one was taken only in part, the reason is in its row.
