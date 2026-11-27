# Gündöndü / Sunturn — the action layer · "Tek Nefes" (One Breath)

Status: **lead designer's synthesis, 2026-11-27, for the director's signature.** Binding once signed,
in the same way as `MECHANIC.md`. It is built on entry E ("Tek Nefes", all three judges' winner) with
the grafts and cuts of the three judgments (feel, soul, build), and it takes `PREMISE_V3.md` ("İki Ruh")
as given. Record of the contest: `docs/design/action/entry_*.md`, `research_*.md`.

For: a **designer** (verbs, rules, set pieces), an **engineer** (§3 rules A1–A14 and §10), an
**animator** (§9). The **feel lab** (§11) is the first thing built from it.

Marks used: **[S]** sourced through the research digests in `docs/design/action/`; **[D]** arithmetic
from sourced or chosen numbers; **[P]** a proposal, a starting value to be tuned in the feel lab;
**[?]** not sure, with the test that settles it. Times in seconds and in **core steps**
(1 step = 1/120 s = 8.33 ms). Scene space as in TECH_SPEC §3 (metres, +X right, +Y up, +Z into the
screen).

Every number in this document is a **starting value to be tuned**, never a promise of feel. Nothing
Unreal-side can be run on this machine; feel is judged only in the owner's hands on the owner's PC.

---

## 1. The pitch and the pleasures

### 1.1 The pitch

Lale carries her grandfather's lamplighter's pole through Saatli, and the pole is three things in one
hand: something to **jump with**, something to **strike with**, and something that **carries an hour**.
A sweep of the pole into a lamp is the rule's own moment, two flames meeting with the younger one giving
its hour. A straight-down plant on polished iron throws her into the air; a running plant vaults her over
a gap. A run of contacts without coming to rest is **one breath** (*tek nefes*): in it she can take an
hour from one lamp and lay it on the next faster than the night can follow, and when her feet finally stop
she breathes out and the street answers behind her, window after window, at the hours she gave it.

In the evening the street has people's evening halves in it, the **karaltılar**. She does not fight them.
She strikes the night off them with the right morning hour, holds them with light, and leads them home.

**The thesis.** The action layer is not a second game. It is **R2 ("the younger flame gives") played at
speed**, in a body that is a pleasure to move. Take the hour rule away and the strike is worthless,
because the strike's only effect on fire *is* the rule.

The player's grammar in two sentences (they are the whole tutorial, and no screen ever shows them):
- **"Plant for height, sweep for fire."** Down + strike is height in the air and distance on the ground.
- **"A fresh fire paints; a capped pole listens."**

### 1.2 The pleasures, and where each comes from

| Pleasure | Where it comes from | First felt |
|---|---|---|
| **Touch** | she leaves the ground within one step of the press; every contact freezes the world for a few steps while the flame alone keeps moving; the struck lamp sways on its bracket; rumble is written together with the sound (§6) | second 3 (the first jump); minute 1.5 (the first plant) |
| **Mastery** | two grades of every timed input (plant, vault, hook release, socket hold), never a fail grade; reading which iron is in reach; copying and laying hours in the right order inside one breath | minute 10; chapter I |
| **Flow** | every contact leaves her moving: a sweep in the air gives a small lift, a perfect plant keeps and adds speed, a breath survives a quick landing (the step link); nothing makes her stop | the first street of lamps |
| **Power in the body** | each link of a breath adds reach to the sweep and speed to the run, the pole's flame stands taller and its collar brightens | the first breath of four links |
| **Surprise** | the world answers *behind* her: a pool grows over 0.8 s (R2) and people react after 0.5 s (R6.5), so windows open and cats move after she has passed. She sees it from the top of her last bounce | P's set piece |
| **Rhythm** | not gated. A bounce cycle is about 0.7 s (a walking heart); each link plays the next note of the town's stopped tower chime | P |
| **The big move** | the running vault (4 m gaps) and, in each chapter, one socket release that throws her across a space | P (vault), I (release) |
| **Care** | the karaltı unveiled for a moment, its face turned toward its own window; the calmed karaltı walking behind her at her pace | first evening |

### 1.3 The first ten seconds, ten minutes, three hours

- **Ten seconds, no pole.** She steps off the night bus. A low garden wall: she jumps it. Take-off is
  instant, the coat flares, the landing is a small knee bend, a dull scuff and one soft low-motor pulse.
  That is all, and it must already be good. The body numbers (§2.3) are tuned for exactly this.
- **Ten minutes.** She has the pole (hoodless, a cold stick: §8.1). A bollard planted on throws her up
  with an iron note; a running plant vaults her over a gap in the lane; a cold lamp swept gives a dry wooden
  *tock*. After P3 the hood is finished and the first fire goes on the pole.
- **Three hours.** The verbs have not grown; what she can read has. Which lamp is younger than her pole?
  Which shutter only opens at the baker's hour, and with it the stay-hook she needs? Which karaltı cannot
  bear which morning? Where is the socket from which a release will throw her over the square? The hook
  swing (A5) arrives once the iron staircases have been learned, as a third way of moving (§8, §12 Q4).

---

## 2. The verbs, the inputs and every number of feel

### 2.1 The verbs

| Verb (TR / EN) | What it is |
|---|---|
| **Koş** / Run | grounded walk and run in the play plane |
| **Sek** / Jump | a grounded adult jump with variable height; distance grows with run-up |
| **Vur** / Strike: **süpürme** (sweep) | an arc of the pole forward and up: flames meet (R2), iron rings, bells sing, a karaltı is unveiled |
| **Vur** / Strike: **çakma** (plant) | in the air with down held: the pole straight down onto polished iron, and she springs off it |
| **Atla** / Vault | on the ground, running, down + strike: she plants the pole and vaults |
| **Asıl** / Hook | in the air, the strike held near an authored hook: the pole's iron hook catches and she swings (A5; built after the vertical slice's first pass, tested in the feel lab's phase E) |
| **Dik** / Plant at a socket | standing at an iron socket with a lit pole, down + strike, held: the pole stands as a lamp; let go to release |
| **Kapa** / Cap | a tap: the pole's hood closes; its flame is out |
| **Söndür** / Put out | hold the strike 0.6 s, standing, at a lamp or Lokum: that flame is put out (R10) |
| Astrolabe, kindling, Lokum | unchanged in meaning (R10, R11), now only while she is standing (A13) |

### 2.2 Inputs

| Verb | Gamepad (Xbox layout) | Keyboard and mouse | Notes |
|---|---|---|---|
| Move | left stick (deflection below 0.6 walks) | A / D (run); hold **Left Shift** to walk | circular deadzone 0.30, stick clamped to length 1, blowback filter 3 steps [S→P] |
| Down (plant, vault, socket) | stick down ≥ 0.5 | **S** | read only in combination with the strike |
| **Jump** | **A** | **Space** | variable height |
| **Strike** (sweep; with down: plant / vault / socket) | **X** | **J** or **left mouse button** | fires **on press**; aim is automatic, no cursor aim (§3.2) |
| Strike held | hold **X** | hold **J** / **LMB** | in the air near a hook: catch (A5). Standing at a lamp or Lokum 0.6 s: put out. At a socket: keep the pole planted |
| **Cap** | **LB** (tap) | **F** (tap) | LB turns the sky only while the astrolabe is raised; otherwise it caps |
| **Interact with the hands** (pick up, open, push the cart, lift a pot, put back a taper) | **B** (moved from X) | **E** | E on the keyboard also does every standing fire act of R10 (kindle, meet, put out), exactly as before |
| Fire acts at Lokum (kindle, meet) | **X** at Lokum | **E** or **J/LMB** at Lokum | a standing strike-press at Lokum is the kneel or the dip, never a sweep |
| Astrolabe raise / turn / choose | LT / stick, LB, RB / stick ↑↓, D-pad | Tab / A, D, wheel / W, S | only standing and slower than 0.5 m/s (A13); pressing it while running brakes her to a stop over 0.2 s first |
| Lokum come / go | Y | Q | unchanged |
| Book, pause | View, Menu | **N**, Esc | J is the strike now, so the book moves to **N** on the keyboard |

One button, X, means **fire and contact**; B means **hands**. The keyboard needs only the right hand for
J (or the mouse button) and F, so A/D, S and Space stay comfortable under the left. No input needs analog
precision: pad and keyboard reach the same skill ceiling (target: perfect-grade rates within 15 %, §11).

**What is deliberately not here:** no dash, no double jump, no wall jump, no wall run, no air dash, no
charge attack, no lock-on, no cursor aim, no rope simulation, no health, no score, no style letters, no
combo counter, no ranged attack, no Lokum as a weapon. Design by subtraction [S, research_adult-action]:
an instrument with few keys that each sound right.

### 2.3 Body numbers (a grown woman in a coat: the Limbo band, not the mascot band)

All [P] unless marked. The judges asked for a snappier body than entry E: 0.11 s to full run and a
running jump of about 2.5 m.

| Quantity | Starting value | Steps | Reason |
|---|---|---|---|
| Walk | 1.4 m/s | — | research_feel §1 |
| Run | **3.6 m/s** | — | brisk adult run |
| Run cap growth inside a breath | +0.15 m/s per link, at most +0.6 (4.2 m/s) | — | power in the body (A7.6) |
| 0 → run | **0.11 s** (32.7 m/s²) | 13 | Venturelli's 60–100 ms "responsive" band, nudged for weight [S→P]; lab range 0.10–0.14 s |
| Run → stop, no input | 0.12 s (30 m/s²), a 0.10 m skid | 14 | never the 0.5 s limp stop [S] |
| Turn bonus | +75 % acceleration while input opposes velocity | — | reactivity [S] |
| Turn skid pose | 0.18 s | 22 | Limbo's turn [S] |
| **Running jump** | apex **0.95 m**, time to apex **0.39 s** → g_up 12.49 m/s², v0 4.87 m/s | 47 | `g = 2h/t²`, `v0 = 2h/t` [S, D] |
| Standing jump | apex 0.50 m (v0 3.53 m/s); v0 interpolated by \|vx\| / 3.6 | — | take-off speed grows with run-up [S] |
| Standstill assist | a standing jump with the stick held sets vx to 2.5 m/s (70 % of run) | — | Psychonauts 2 [S] |
| Fall gravity | × 1.8 = 22.5 m/s²; terminal 9.5 m/s | — | a heavier fall sells mass [S] |
| Release cut (variable height) | after at least 6 steps of rise, g_cut = v0² / (2 · 0.35) = 33.9 m/s² → minimum jump 0.35 m | 6 | [S, D] |
| Apex hang | gravity × 0.65 while \|vy\| < 0.8 m/s and jump is held | — | gentler than Celeste's × 0.5 |
| Air control | 40 % of ground acceleration; may brake to 0, never reverses; air speed never exceeds take-off speed | — | Celeste 65 %, Limbo 0 % [S] |
| Running-jump length | ≈ 0.72 s of air → **≈ 2.5 m** at run, ≈ 2.9 m at the grown cap | 86 | [D]; lab tests 2.25 / 2.5 / 2.8 m |
| Take-off latency | feet leave the ground within **1 step** of the press | 1 | input beats animation [S] |
| Momentum storage | jumping off a moving thing (a cart, a hoist) adds its velocity for 0.10 s after it stops | 12 | Celeste [S], from entry C |

**Forgiveness** (invisible; integer step timers in the core):

| Timer | Value | Steps |
|---|---|---|
| Coyote time | 0.117 s; gravity × 0.3 for its first 10 steps so a late jump does not start low | 14 |
| Jump buffer; strike buffer (also through landing recovery and hit-stop) | 0.108 s | 13 |
| Head corner correction | up to 0.20 m sideways | — |
| Ceiling grace (variable jump kept after a head bump) | 0.05 s | 6 |
| Ledge mantle | hands pass within 0.30 m below a lip while moving toward it → mantle 0.36 s, cancellable into a jump after 24 steps | 43 / 24 |
| Light landing (< 6.0 m/s, a fall under ~0.8 m) | recovery 4 steps | 4 |
| Hard landing (6.0–8.5 m/s) | recovery 14 steps | 14 |
| **Roll landing** (≥ 6.0 m/s, stick held forward, ground speed ≥ 2.6 m/s) | a 0.40 s roll that keeps 90 % of speed, instead of the hard landing | 48 |
| Stumble (≥ 8.5 m/s, a fall of more than ~1.6 m, no roll) | 30 steps; no damage, ever | 30 |
| Any buffered jump | cancels light, hard and stumble recovery | — |
| Void cut | water and drops deeper than 4 m cut back in ≤ 0.5 s to the last safe foothold (any landing that lasted ≥ 6 steps on authored safe ground) | ≤ 60 |
| Support vanishes | if what she stands on is taken away by a state change she gets 0.3 s of coyote ground | 36 |

**A body without cartoon.** No non-uniform scaling. The coat is the squash and stretch: the hem lags 2–4
frames, flares on take-off and slaps down on landing. Pelvis drop on landing ∝ `min(vy / 9.5, 1)`
(0.05–0.25 m). She leans into acceleration. The run cycle's playback follows her real speed. Hair, braid,
scarf, satchel, coat tails and the pole's hood and flame are the core's spring chains (DIRECTION_V2 §4.6c).

### 2.4 The pole

Grandfather's (Sabri Usta's) lamplighting pole, 1.8 m: three ash sections joined by brass sleeves, folding
to 0.65 m on her satchel strap for buses and for climbing. At the tip a wick under a hinged brass **hood**
whose glass collar shows the band of the flame's hour (R7.2); below it an iron hook. The grip is worn pale
where his hand held it. Carried, its reach is **0** (R3.1): the pole carries an hour, it never lights the
world around it. In P it is found **hoodless**: the hood lies on his bench under the loupe, his last repair,
half-threaded (§8.1).

With a **taper** in her hand the pole is folded on her strap: she can walk and jump, X is the R10 meeting
at a lamp or Lokum, and nothing else. **The taper is the morning's tool, the pole the evening's.**

### 2.5 Strike numbers

| Verb | Timing | Reach and forces |
|---|---|---|
| **Sweep** | startup **3**, active **8**, recovery **14** steps; a jump cancels the recovery at any time; the next strike may start 6 steps into recovery | an arc from the shoulder (1.38 m above her feet), radius **1.75 m** (+0.1 per link, cap +0.4), from −35° to +80° of the facing horizontal. From 1.2 m away a 2.2 m port is 1.45 m off at 34°: inside [D]. On the ground it is an upper-body layer: she keeps running at 85 % speed |
| **Hitch** (air sweep that connects with a fixture) | on the contact step | `vy = max(vy, +1.8 m/s)`, once per fixture per breath (a hand's height up) |
| **Plant** | startup **2**; active until contact or landing (at most 30); **uncancellable** once in contact | a capsule straight down from her feet to **1.10 m** below them, **±0.45 m** sideways (widened from E's 0.95 / ±0.35 as E's own risk 3 anticipated). Ordinary: `vy = 5.0 m/s` (**1.00 m** above contact), `vx × 0.9`. **Perfect** (contact ≤ 8 steps after the press): `vy = 5.6 m/s` (**1.26 m**), `vx` kept + 0.4 m/s, capped at 4.4 m/s |
| **Vault** | running ≥ 2.6 m/s, grounded, down + X: plant **12**, pivot **36**, then flight | apex **1.60 m** (feet), forward speed kept. **Perfect**: jump pressed within **±4 steps** of the pole's vertical (pivot step 18): apex 1.85 m, +0.3 m/s. Clears ≈ 3.5 m (ordinary) to ≈ 4.2 m (perfect) of gap or a 1.4 m wall [D]. Needs 2.4 m of headroom; authored *no-vault* volumes in interiors and near people |
| **Hook** (A5) | strike held at step 12 after the press with a valid hook in range → catch; release by letting go | catch range 1.9 m from the shoulder, above shoulder height; rigid length = distance at catch, clamped 1.2–2.0 m; swing gravity 13.0 m/s²; damping 0.08/s; pump +2.5 m/s² tangential on the downswing; tangential cap 7 m/s; position projected back onto the circle every step [S]. Release: velocity kept, +10 % sideways drift for 0.2 s. **Tick release** 25°–60° past the bottom on the forward upswing: +0.8 m/s along the motion and +0.6 m/s up [from entry A] |
| **Cap** | 8 steps, an upper-body additive thumb flick; works on the ground, in the air, on a hook | — |
| **Socket plant** (A12) | standing within 0.6 m of a socket (she slides in from up to 1.5 m when slower than 2.6 m/s), down + X, then held: plant **30**, hood opens, pool grows **48** steps to 1.5 m | flame point = socket + 1.9 m up. **Lift** on release: 18 steps; the pool snaps shut in **12** steps |
| **Put out** (lamp, Lokum) | standing, strike held **72** steps (0.6 s) | unchanged R10 |

Typical timings [D]: an ordinary bounce cycle back to the same height takes 0.40 s up + 0.30 s down =
**0.70 s**; a perfect one 0.45 + 0.34 = **0.79 s**. A cap (8 steps) fits easily inside a bounce's rise.

### 2.6 What the geometry gives (a lamp post as the unit of level design)

A Saatli lamp post: ladder bar 1.4 m, port 2.2 m, crown 2.6 m, sign bracket 2.1 m. A bollard 0.6 m. The
plant reaches fixtures between her feet and 1.10 m below them; an ordinary bounce off a fixture at height
*H* lifts her feet to *H* + 1.00 m, a perfect one to *H* + 1.26 m [D]:
- from the ground, a running jump (feet ≤ 0.95 m) reaches bollards, newel caps, a fountain spout, a cart rim;
- bollard → bar: ordinary;
- bar → crown: **perfect only** (feet to 2.66 m);
- bar → sign bracket → crown: ordinary.

**Routes are staircases of iron; perfect plants open the steeper ones; the vault covers the gaps between
them on the ground.** The critical path never needs a perfect grade (V18).

---

## 3. The strike, the bounce, the breath — rules A1–A14

Numbered like `MECHANIC.md` so tests and data can cite them (`A7.4`). "Connect" means a strike that
resolves against a valid target on some step. "Standable" means authored ground, roof, ledge or bar.

### A1. The body
1.1 Lale is a kinematic body in the play plane: a **0.45 × 1.70 m** box (the R4.2 shade box stays
    0.45 × 1.25 m and unchanged), moving against authored 2D collision: segments, one-way ledges, narrow
    footings, void volumes. Depth is a set of authored lanes joined at doors and stairs (R6.9 as changed).
1.2 All movement numbers are §2.3; all forgiveness timers are integer steps.
1.3 Hours never touch her body (R6.2). Strike points never collide with her (A9.4). The only collision an
    hour can change is a launch prop's (A12.5), under its safety rules.
1.4 No fall hurts her. Only void volumes cut back (A14.2).

### A2. The sweep
2.1 X without down, on the ground or in the air, fires a sweep on the press step: startup 3, active 8,
    recovery 14 (§2.5).
2.2 **One target per strike.** The candidates are every valid strike point (A9) inside the arc. The one
    nearest the arc's centre wins, preferring a target **ahead of her motion** (a 10° bonus). Ties: karaltı
    > port > bell > iron.
2.3 **No accidental overwrite.** A lit port whose hour the strike would change is chosen only if it is the
    nearest to the arc's centre by a margin of at least **10°**. A strike aimed at a karaltı standing in
    front of a lamp never touches the lamp (the karaltı > port priority of entry E is removed).
2.4 A sweep that connects with a port is a **flame meeting** (R2 as changed: M4). It resolves on the
    contact step. The giving flame blooms on that step, and the pole's collar takes its new band on that
    step. The table of meetings is A6.
2.5 A sweep on iron rings it; on a bell it sings; on a karaltı see A11; on anything living see A10.
2.6 In the air, a connect with a fixture gives the **hitch** (§2.5), once per fixture per breath.
2.7 A sweep that finds nothing is a whiff: no sound but cloth and air, no rumble, no hit-stop.

### A3. The plant (in the air)
3.1 X with down held, in the air, is a plant: startup 2, active until contact or landing.
3.2 It connects **only with marked iron and brass** (A9). Straight down only.
3.3 Once in contact it cannot be cancelled. She springs off (§2.5): ordinary, or **perfect** when contact
    comes ≤ 8 steps after the press. Pressing early is never wrong: the long active window is the buffer.
3.4 **The plant never meets fire.** A plant on a lamp's crown bounces her and leaves the flame alone.
3.5 Grandfather's lantern and its bracket are never a stepping stone: a plant there slides off with no
    bounce, and the pole is lifted away from it.

### A4. The vault (on the ground)
4.1 X with down held, grounded, running at ≥ 2.6 m/s, outside a no-vault volume: she vaults (§2.5).
4.2 Perfect grade: jump pressed within ±4 steps of the pole's vertical.
4.3 The vault is a move, not a contact: it **adds no link** (A7.2). It can bridge a landing (A7.4).
4.4 Down + X grounded and slower than 2.6 m/s: at a socket, the socket plant (A12); elsewhere a short
    lean on the pole (0.3 s, no effect).
4.5 Near a living thing (A10.3) the vault becomes a plain jump.

### A5. The hook (third movement verb; stage 2 of the build, tested in the feel lab's phase E)
5.1 **Hook points** are authored on assets: lamp brackets, sign scrolls, a balcony rail's eye, a hoist
    beam. They carry a polished spot like every strike point.
5.2 A strike whose button is still held **12 steps** after the press, in the air, with a hook point within
    1.9 m of the shoulder and above it, catches that hook (after the sweep has resolved whatever it hit:
    she can light a bracket lamp and swing from its bracket in one move).
5.3 A hook with a bird or any living thing on it is skipped (A10).
5.4 The swing is a rigid-length pendulum projected back onto its circle every step (§2.5). No rope
    simulation.
5.5 Letting go releases. The tick release (25°–60° past the bottom on the forward upswing) adds +0.8 m/s
    along the motion and +0.6 m/s up.
5.6 A catch is a link (A7.2). Hanging still (tangential speed below 0.3 m/s) for 1.0 s ends the breath:
    she breathes out on the hook.
5.7 Grandfather's lantern bracket is never a hook.

### A6. The meeting grammar (all of it is R2; nothing new)

| The pole | The flame swept | Result |
|---|---|---|
| lit | unlit | the flame **takes** the pole's hour (*fwump*) |
| capped (unlit) | lit | the pole **takes** the flame's hour (*fwip*) |
| lit | lit, older than the pole | the pole **gives**: the pole's hood blooms first |
| lit | lit, younger than the pole | the flame **gives**: the lamp blooms first; the pole takes |
| any | grandfather's lantern (fixed) | it never takes; a capped pole takes 18:47 |
| unlit | unlit | a dry *tock*; nothing |
| any | refused (`catch_if`) | the wick spits, a wooden tock; the lamp's dial shows what it takes |

6.1 By M2 (rule C3 of entry C, written into MECHANIC R1.4): **a flame that takes is kindled on that step**,
    so after any meeting the taker is the youngest flame in play. This is what makes "paste" work:
    - **Copy:** cap (LB / F), sweep the lamp whose hour you want.
    - **Paste:** sweep the next lamp. The pole took a moment ago, so it is younger than any other burning
      flame, and it gives.
6.2 **Shared breathing** (a pure visual tell, from entry B): after a meeting, the two flames' glass and
    motes brighten and dim together for 2 s, so the eye sees which two flames are now one fire.

### A7. The breath (*tek nefes*)
7.1 **Starts** when her feet leave anything standable: a jump, a step off a ledge, a vault release, a
    bounce, a hook catch from a ledge.
7.2 **Links.** Each connect with a *different* fixture, flame or karaltı adds one link: a sweep on a port
    (including a dry tock and a refusal), on iron, on a bell, a right-hour sweep on a karaltı (A11.3), a
    plant contact, a hook catch. A vault, a cap, a whiff and a wrong-hour pass add nothing.
7.3 The same thing struck again in one breath bounces her and hitches her, but adds no link (THPS [S]).
7.4 **The step** (from entry A, after Tony Hawk's manual [S]): a landing does not end the breath if she
    jumps, vaults or leaves the ground again within **24 steps** (0.20 s), *provided the airborne stretch
    before that landing added at least one link.* A step adds no link. (So flat streets can carry long
    lines, but empty hops cannot keep a breath alive.)
7.5 **Ends** when she lands and does not step; when she hangs still on a hook for 1.0 s; when she raises
    the astrolabe, kneels at Lokum, interacts with her hands, bumps a person (A10.4) or stumbles. Nothing
    else ends it: **no timer, no miss, no late press.** A whiff is just air.
7.6 **Power in the body**, per link while the breath lasts: run cap +0.15 m/s (cap +0.6), sweep radius
    +0.1 m (cap +0.4), the pole's flame +12 % taller (cap +60 %), the collar's emissive +10 % (cap +50 %).
    All return over 0.6 s after the exhale.
7.7 **The chime.** Each link plays the next note of the place's tower chime, in the struck material's
    timbre. In Saatli it is the tower clock's **sixteen-note hour chime** (four quarter-phrases, an
    original melody written for Saatli), stopped since 05:17: link *n* plays note *n*, and after sixteen
    it holds on the last. The scale restarts after the exhale.
7.8 **Her breath.** From link 2 her running breath falls silent: she is holding it. Ambience ducks −1 dB
    per link to at most **−2 dB**. From link 3 the camera eases back 2 % per link to at most **4 %**
    (switchable off). On the exhale she breathes out (short, medium, long by link count 0–2, 3–5, 6+), the
    hush lifts and the hour voices of everything she lit come in together.
7.9 **Nothing is lost when it ends.** No score, no counter, no number, no word. Every lamp she lit stays
    lit (R1.5): the lit chain is the record.
7.10 **The hush flag** (from entry D): when a ★ beat or a reunion is one step from latching, links play
    only cloth and wood, rumble and hit-stop switch off, and the chime stops. Every shiver arrives in
    quiet (DIRECTION_V2 §2b rule 3).

### A8. Hit-stop
8.1 Hit-stop freezes the world step: Lale, the struck thing, people, motes' drift, karaltılar. Input is
    sampled and buffered through it. Rumble envelopes and audio keep running (the freeze is when the hand
    feels them).
8.2 **The flame never freezes** (from entry A): the pole's flame and the struck flame keep moving. For a
    few frames everything holds except the fire.
8.3 The struck object shivers during the freeze, 6 mm sideways decaying to 0 (up and down for a plant)
    [S, Sakurai]; after it, lamps and bells swing on their brackets for 2–3 s (spring chains).
8.4 Durations: §6.2. **Rules:** at most 16 steps for one event; a second hit within 30 steps (0.25 s)
    gets half; three or more contacts within 60 steps (0.5 s) drop to 3 steps each; at most 30 steps of
    freeze in any rolling 120 (Sakurai's crowd warning [S]); under the hush flag, 0.
8.5 Hit-stop is presentation the core applies to its own step; it never changes outcomes (D5: a run
    with hit-stop off produces the same latches and the same flame hours).

### A9. What can be struck: strike points
9.1 **Strike points are authored per asset**, not per placement: `strike: {kind: port | iron | bell |
    hook | socket, sweep: bool, plant: bool, note, material, polish: bool}`. A lamp post knows its bar,
    crown, port and bracket.
9.2 **The polished spot.** Every strike point carries a small bright worn patch where the metal is rubbed
    to its bare colour (Shovel Knight's lesson: strikable things are placed and marked [S]). In Saatli
    these are the places his pole touched every evening for fifty years. **Polish only what a lamplighter
    on foot and on a ladder could touch** (soul judgment): bell crowns, a roof ridge or a perfect-only crown
    may be strikable but are **not** polished; they are marked instead by a pigeon's wear or a sign-painter's
    brass. In F the five wedding-lamp brackets are the only brackets in Saatli with no polish at all.
9.3 **Routine fixtures.** A strike point on an object of the place exists only in the states its local
    hour gives it (a shutter's stay-hook while the shutter is open). One routine-fixture family per place.
9.4 **Strike points never collide with Lale's body.** Only the pole meets them. A fixture that appears or
    vanishes can never trap, shove or carry her.
9.5 A plant resolves against the fixture's state on the contact step.
9.6 Strike points, routine fixtures and the breath **never feed a trigger** (K7 as extended).
9.7 Hours are **laid, not worn** (from entry C): only settled light changes a routine fixture or a launch
    prop. A pool counts for them only if its flame point has moved less than 0.10 m in the last 36 steps.
    Lamps and a settled Lokum count; a walking Lokum, a moving taper and the carried pole (reach 0 anyway)
    do not.
9.8 Routine fixtures change state after the local hour has held **0.2 s** at the anchor, then a **0.15 s**
    telegraph (a hand on the shutter hook), then the state [P; judges cut C's 0.30 + 0.25 s; tuned in the
    lab].

### A10. The living
10.1 **Never struck:** Lokum, people, morning souls, sleepwalkers, animals, birds, plants, windows,
     crockery, Lale's own things.
10.2 At Lokum a strike-press is the slow dip of the wick to his lantern (the R2 meeting) or the kneel
     (kindling): never a sweep.
10.3 **Check-swing** (from entry A): if anything living is within 1.0 m of the sweep's arc, she gathers the
     pole to her chest (a 0.25 s clip) and makes no contact. Vaults near the living become plain jumps.
10.4 **People are soft obstacles.** Running into a person: she stops, lifts a hand, murmurs *pardon*; the
     person steps aside; the breath ends. No rumble.
10.5 A hook or crown with a bird on it is not a target until the bird has gone.

### A11. The karaltılar (from PREMISE_V3 §5; nothing is killed)
11.1 **Its morning.** Every karaltı has its owner's **morning hour**, shown by the house's sun/moon sign
     and by the lamp at the owner's door. "Right hour" means a pole flame in the same band.
11.2 **Shared base behaviour.** If the lamp at its owner's door burns a morning-side hour, it **wraps** it
     (R3.6: the pool counts for nothing; the window above stays dark). Otherwise it drifts at 1.0 m/s
     toward any open evening-side flame within 8 m, Lale's pole included. It never enters a non-quiet
     morning-side pool except to wrap its own door lamp; it never comes within 3.5 m of a settled Lokum.
     Walking through it slows Lale to half speed, like wading; it never touches her otherwise.
11.3 **Unveil (one strike).** A sweep with its right hour lifts the night off it like dust beaten from a
     carpet. For **0.6 s** the person's face shows, turned **toward its own window, never toward Lale**. It
     recoils 0.6 m and is **unveiled** for 4.0 s (480 steps): it stops, lets go of any lamp it wrapped, and
     stands with its head turned to its house.
11.4 **Settled by the rule, not by a count.** An unveiled karaltı is calmed by any one of:
     (a) **its own morning:** the lamp it let go of opens its morning pool over it (0.8 s), and the light it
         cannot bear moves it gently to the pool's edge (reach + 0.3 m, the R3.5 margin);
     (b) **held light:** it stands at the edge of a non-quiet morning-side pool that Lale holds there, a
         planted socket (A12) or a lamp she lit in the same breath;
     (c) **a seam** reaching its anchor (R12, placeholder: built only once signed);
     (d) **a second right-hour touch inside the same breath** as the unveil (a stitched breath).
     Left alone unveiled for 4.0 s, the night settles back over it and it drifts again. **Lab variable B:**
     entry E's three right-hour strikes, kept only if the lab shows (a)–(d) are too thin (§12 Q1).
11.5 **Wrong hour: a soft, cold answer.** The pole passes through it as through smoke: a faint high tick,
     smoke curling round the pole, the karaltı **leaning toward the pole** with its edge taking that band's
     colour. No hit-stop, no hitch, no link. If the wrong hour is evening-side it **grows**: +10 % in size
     per touch (cap +30 %), decaying over 6 s, and its closing distance (A11.6) grows with it.
11.6 **It closes on fire.** If an open evening-side flame on the pole stays within **0.6 m** of it (0.8 m
     when grown) for **48 steps**, it closes over it: the hood is shut (R1.5 as changed), she staggers back
     0.5 m, and it drifts on. That is the whole penalty. It never touches lamps, Lokum or fixed flames.
11.7 **Calmed:** it stands at the light's edge looking in at its own window. It follows an evening-side
     flame on her pole at 2 m and 1.0 m/s, so leading it is *walking*. It stands still on a seam. Sweeps
     no longer touch it (the pole lifts, as at the living). Brought to its threshold, where a morning pool
     and an evening pool meet at the place's dawn or dusk, it can be **reunited** (PREMISE_V3 §4); the
     reunion is never part of a set piece and is done with the astrolabe, standing.
11.8 **Each karaltı is designed from its person.** The six rules above are the shared base; each household
     adds **one signature behaviour**, a single parameter set on the same agent. Templates:
     - *swallows flames* (a hungering half): it wraps **any** morning lamp in reach, moving lamp to lamp;
     - *stitches the street shut* (a half that keeps others out): it lays a dark thread between two iron
       fixtures, which removes their strike points until the thread is swept with its morning hour;
     - *undoes what she did* (a half that will not let the day move): it re-wraps the last lamp Lale lit
       within 6 s, walking her trail;
     - *chases the light* (a half afraid of the dark): drawn to her pole when it is **capped**, not lit.
     At most **two** karaltılar in a space and at most one signature behaviour active in the vertical
     slice. Shapes: the person's silhouette pulled by what they suppress; uncanny and sad, never gross,
     never comic.
11.9 **Never:** health, damage numbers, a count, a death animation, a despawn, a victory sound. A calmed
     karaltı walks behind her. The rumble for an unveil is a muffled thump; the calming is a swell no
     stronger than L 0.30 (§6.1): **the calming is not a victory.**
11.10 Never call it "combat", "combo" or "enemy" in player- or owner-facing text. The chain is *tek nefes*.

### A12. Sockets: the evening's hold and release (from entry D, without its fronts)
12.1 **Sockets** (*sırık yuvası*) are authored points, like paw marks: an iron ring in the cobbles by a
     gate, a lamplighter's rest stone, the worn ring beside the workshop door where Sabri Usta stood his
     pole every sunset. Each is a strike point of kind `socket` with a polished spot.
12.2 **Plant.** Standing at a socket with a **lit** pole, down + X held: she stands it upright and opens
     the hood. While the button is held the pole is a **1.5 m pool** of its hour at socket + 1.9 m (R3.1 as
     changed), and a hand flame at a fixed offset for every rule. She cannot walk; she can turn her head,
     crouch, flinch, and **shift her footing by one stride** (within 0.6 m of the socket, keeping her hand on
     the pole), which is how she steps onto a launch prop's pad.
12.3 **Pressure and the perfect hold.** A karaltı reaching the edge of a held morning-side pool stops there
     (A11.2) and presses: the pad feels a low rising pressure while it does. If the hood finishes opening
     within **±8 steps** of the first contact of a karaltı (or of an authored arrival: a launch prop's
     ambient state flipping) with the pool's edge, the hold is **perfect**: a single high-motor click, and the
     release that follows is 25 % stronger.
12.4 **Release.** Letting go lifts the pole: the pool snaps shut in 12 steps, and **everything it held
     catches up at once** with its ambient hour (the sky's or another pool's), after a 0.2 s anticipation.
12.5 **Launch props** are the only objects whose collision an hour may change. Each is a two-state
     traversal prop placed only beside a socket in a set piece (a counterweighted flour-loft hatch, a
     hoist beam, a folding stall board), with an **authored launch**: a vector and apex (1.5–3.0 m) that it
     transfers to Lale if she stands on its launch pad when it flips. Their safety rules (from entry C):
     a change that would add collision inside her box is held **pending** until her box is clear; never
     from under her except as its authored launch; 0.3 s coyote ground if support vanishes; a 0.2 s
     anticipation pose; they **never feed a trigger**; V21 enumerates them.
12.6 A planted pole at a socket counts for puzzles exactly like a held taper at a fixed offset, so V7 and
     V14 can list sockets as deliveries. Sockets are placed in puzzle spaces only where they add an honest
     second answer.
12.7 **His ring in F.** At the worn ring by the workshop door, planting and lifting launches nothing. It is
     the one socket in the game whose release moves only the light.

### A13. Stillness is a rule
13.1 Raising the astrolabe, kindling at Lokum and every standing fire act need her **grounded and slower
     than 0.5 m/s**. Pressing LT while running brakes her to a stop in 0.2 s first; it cannot be raised in
     the air, on a hook or mid-vault.
13.2 **The survey frame** (from entry C): raising the astrolabe inside an action space eases the camera
     over 0.6 s to that space's authored frame, which shows every routine fixture and gap the turn will
     change.
13.3 **The sky turns in stillness; flames carry hours in motion.** No action verb turns the sky.

### A14. Failure and retry (kindness)
14.1 **Lale never dies, is never hurt, never sees a fail screen.**
14.2 A void (water, a drop deeper than 4 m) cuts back in ≤ 0.5 s to the last safe foothold. No death
     animation; music keeps its bar; no line replays; no stinger (Inside's discipline [S]).
14.3 **What can be lost: only the fire on the pole** (A11.6). The walk back to a burning flame (Lokum, a
     lamp she lit, his lantern) is the cost, kept under 20 s by V19.
14.4 **What can never be lost:** a latch (K1), a lit lamp, a calmed karaltı, a lens, a reunion, progress
     of any kind. Nothing is undone by failure.
14.5 **The two lines** (from entry B): every set piece has an **upper line** (dense iron, hooks, the
     beautiful way) and a **lower line** that always continues onward on the ground. A missed plant drops her
     to the lower line, never back to a start. V22 checks it.
14.6 **Kolaylıklar** (assists, named neutrally): game speed 70–100 %; wider perfect windows (8 → 14 steps;
     ±4 → ±8 for the vault); **automatic plant** (a strike in the air over marked iron plants without down);
     karaltılar do not close on fire; hit-stop Reduced / Off; the breath camera off; after **five**
     failures of the same set-piece leg, a quiet "skip" line in the pause menu only.

---

## 4. The action layer and the hour rule are one thing

### 4.1 How

- **The strike is a flame meeting.** R2.1 already says flames meet when Lale uses the pole on a flame
  prop; the sweep is that use, done at speed and in the air. It carries no damage, no stun and no
  "power", only hours.
- **"The younger flame gives" is the combo's grammar** (A6). The order of touches inside one breath is the
  skill.
- **The pool's 0.8 s growth and the 0.5 s actor dwell become spectacle:** the street answers behind her.
- **Routine fixtures** make the route depend on the hours she lays (A9.3); **launch props at sockets** make
  one release per space a big move (A12).
- **In the evening** the karaltılar react to the *hour* of what touches them (A11): "the hour on the pole is
  the tactics" is A6 plus A11.
- **Lokum stays the hearth** (R2.3): lenses and matches kindle only him; every chain begins at the tortoise
  or at a fixed flame.
- **The pole's carried reach stays 0.** Running through a street with a lit pole changes nothing; only a
  deliberate strike or a planted, held pole does.
- **The sky turns only in stillness** (A13): action and puzzle alternate by rule.

### 4.2 Walkthrough 1 — the prologue's rule puzzle (P2, "The Cat's Supper"), with the new verbs

*Situation:* minute 3. Lale has jumped walls since the bus, found the hoodless pole under the eaves at
minute 1.5, vaulted a gap in the lane and planted on three newel caps.

| Step | What the player does with the new verbs | Better | Breaks | Change |
|---|---|---|---|---|
| Arrives under the lantern | sweeps the lantern with the hoodless pole | a dry *tock*: the tip has no wick. A cold, honest answer and a foreshadow (the hood is on his bench, seen in P3) | if the pole had a hood, it would take 18:47 and give it to Lokum, solving P2 without ever discovering the taper (the signed teaching order) | **the hood is his unfinished repair**; the pole carries fire only after P3 (soul graft). P2 is solved exactly as signed |
| Tries to climb to the neighbour's window | jumps and plants around the door | nothing strikable near the door except bollards on the lane; the bracket of his lantern slides her off (A3.5) | free movement could reach anchors from new places | anchors are home spots (R3.4); no strike point within 3 m of P2's anchors (lint V20, §4.6); his bracket is never a stepping stone |
| Taper | E/B at the tin, X at the lantern | unchanged: the taper catches 18:47 | the taper in hand plus the pole: which hand? | with a taper in hand the pole is folded on her strap; X is the R10 meeting; she can still jump |
| Taper by the cat | holds it near the pot | she can now jump with the taper: the taper's pool moves with her, but the cat answers only after 0.5 s of held hour (R6.5): no flicker | none | none |
| Solution | taper → Lokum (younger gives) → send to the paw mark → cat to supper → pot → key | unchanged; the walk is quicker | none | none |
| After P2 | the door, P3, the hood | **P3 gains one close interact at his bench**: she threads the wick and fits the hood (3 s, her hands, a close shot). His last repair finished by her: the first fire on his pole is an act of finishing his work | none | P3 gets the beat; Lale's clip `hood_repair` |

*Verdict:* P2 survives unchanged; its teaching order is protected by the hood; the verbs add only the walk
and a cold, readable "no" at the lantern.

### 4.3 Walkthrough 2 — Kapadokya's "The Calm" (I3)

*Situation:* the field, one frame (camera at 20 m): bench at x 161, basket at 165, windsock at 173, paw
marks 6 m apart. The Calm is the chapter's ★ beat and its stillest puzzle.

| Step | With the new verbs | Better | Breaks | Change |
|---|---|---|---|---|
| Ropes, cart | B (hands) unties rope A, pushes the cart | unchanged | X used to be interact; at speed she would strike instead of untie | interact moves to **B** (§2.2) |
| Turning the sky | LT while running | brakes her, raises; the field camera is already the survey frame | mid-air or mid-vault sky turns would bypass routes and the validator's finite search | A13: grounded and < 0.5 m/s |
| Answer B: calm at the sock | kindle before 05:45, send Lokum to `paw_sock`, turn to daylight | the run between bench and sock is faster | **a lit pole held near the sock?** reach 0 while carried: nothing. A socket there would be a third delivery the validator must list | **no socket and no lamp in the field** (fixture density zero: the shiver's space is quiet by construction); any cave-door lamp on the ridge path stays ≥ reach + 0.3 m from both anchors (V20) |
| Answer C: a taper held still | taper at either anchor | unchanged; "laid, not worn" (A9.7) does not apply to actors, so the held taper still answers after 0.5 s | none | none |
| The pilot | she runs into him | he is a person: she stops, lifts a hand, *pardon* (A10.4); the breath ends | none | — |
| The shiver | the valley sinks into lavender stillness except one island | the action set piece before it (§8.2) ends 1–3 minutes earlier, the iron thins, rumble is silent, hush flag on the latch step (A7.10) | a breath landing on the latch step would chime over the shiver | hush flag |

*Verdict:* nothing in I3 gets easier to *solve*; the action layer is kept out of the field by fixture
density and by the stillness rule. The kindle-under-one-sky idea is pre-taught in the legs (§8.2).

### 4.4 Walkthrough 3 — the Street of Four Hours (IX2 by day; by night it is the set piece, §8.4)

*Situation by day:* four identical houses at x 70, 76, 82, 88, each with the same kit; lamps at 2.2 m on
the first three; the puppeteer at 88 keeps the sky's hour; the sky 18:40–21:30.

| Step | With the new verbs | Better | Breaks | Change |
|---|---|---|---|---|
| Dawn → Lokum → pole → lamp 70 | she sweeps lamp 70 from the ground while running | **faster to do, not easier to solve**: every new hour still comes from Lokum (lenses kindle only him, R2.3) | none | none |
| Noon → lamp 76, on the way past 70 | runs past 70 with a fresh Noon pole | — | **accidental overwrite:** a mis-aimed sweep at 70 paints it Noon (the pole is younger) | A2.2–2.3: one target, ahead of motion, a lit port that would change only with a 10° margin; never automatic |
| Copy instead of returning to Lokum | caps, sweeps 70, pastes on 82 | a player who understands A6 saves walks | copy-paste could replace the lens beat | it cannot: the four hours still need Dawn, Noon and two sky kindlings; copy only moves hours that already exist |
| Evening at 82 | turns the sky to 21:00–21:30 standing; survey frame shows the four signs | the survey frame shows all four windows at once | none | a **socket** (an iron ring in the arcade opposite 82) gives an honest second delivery for 82's evening (A12.6, listed in V7/V14) |
| The basket | the puppeteer sends the rooster down | unchanged | free movement could let her climb to the windows | windows and people are never struck; the latch reads only residents' hours (K7) |
| The new house kit | bollard, ladder bar, crown, sign bracket, stay-hooks (routine: present while that house's shutters are open) | by day the iron is a playground on the way, never required | routine fixtures appear and vanish with hours | they never collide with her (A9.4); only settled light changes them (A9.7) |

*Verdict:* the morning puzzle is untouched in logic and quicker in the hand. The real change is at night
(§8.4), where the same street becomes the set piece.

### 4.5 What breaks in general, and the fix

| Risk found in the walkthroughs | Fix |
|---|---|
| The pole would solve P2 before the taper is learned | hoodless until P3 (§8.1, M1) |
| A lit pole that *takes* from a younger lamp reads as a bug | the giver blooms on the contact step, the collar changes on the same step, "weight then click" rumble differs from "edge then swell", shared breathing (A6.2), targeting margin (A2.3), copy taught first with only one lamp burning (I) |
| Strike and interact on one button | interact to B (§2.2) |
| Sky turned in the air | A13 |
| Shivers drowned by chimes and rumble | hush flag (A7.10), fixture density, one set piece per chapter ending 1–3 minutes before the shiver (§7) |
| Moving pole as a bubble of hour | reach 0 carried; "laid, not worn" (A9.7) |
| Free body strands her | two lines (A14.5), void cut, lane gates tested on entry, V18–V22 |

### 4.6 Every change to `MECHANIC.md`: old rule → new rule → why

| # | Old | New | Why |
|---|---|---|---|
| **M1** | R1.1: "the lamplighter's pole" is a flame (carries only) | **Grandfather's pole** is Lale's from P; in P it is **hoodless** and cannot hold fire until she finishes the hood at his bench (P3, chapter data `pole_hood: false`). The IX lamplighter no longer lends his pole; he watches hers | one tool for the whole game (fewer carriers, smaller V3/V14 search); protects P2's taper discovery; the first fire on his pole is finishing his work |
| **M2** | R1.4: "Kindling a burning flame replaces its hour" | add: **"A flame that takes an hour in a meeting is kindled on that step: it becomes the youngest flame in play."** | "paste" (A6.1) and the relay depend on it; R1.4 implied it, nobody stated it (entry C's C3) |
| **M3** | R1.5: a flame goes out only when the player puts it out, a hand flame leaves her hand, the chapter ends, or a script says so | add: **"…or a karaltı closes over the pole's open flame (A11.6)."** | the only teeth the opposition has; it costs a capability, not a life (Journey's torn scarf [S]); lamps, Lokum and fixed flames are never touched, so "nothing goes out by itself" stays true of the world |
| **M4** | R2.1: flames meet when Lale *uses* a held taper or pole on Lokum or a flame prop | **"…when Lale sweeps a flame's port with the pole (standing, running or in the air), dips the pole or a taper to Lokum, uses a taper on a flame prop, or when Lokum reaches a wick. A pole meeting resolves on the step the sweep connects."** | input must beat animation; R10's tap-or-hold-on-release added up to 0.6 s of latency (the classic cause of limp controls [S]) |
| **M5** | R2.2: "The giving flame blooms first" | add: **"on the contact step; the pole's collar takes its new band on the same step; for 2 s afterwards the two flames breathe together."** | readability of "the younger gives" at speed (the judges' second risk) |
| **M6** | R3.1 table: pole "0 while carried … tip, when raised to a lamp" | add a row: **pole planted and held at a socket: 1.5 m; flame point socket + 1.9 m; grows over 48 steps, shuts in 12 on release** | sockets (A12): the evening's hold and release; enumerable like paw marks |
| **M7** | (none) | new **R3.6 Wrapped lamps:** "A lamp wrapped by a karaltı keeps burning and keeps its hour, but its pool counts for nothing while it is wrapped." | the opposition presses on the light without putting flames out; precedent R3.3 (the hint bead) |
| **M8** | R6.2: never touched by any hour: Lale, Lokum, items… | add: **"Strike points and routine fixtures never touch Lale's body. Launch props (R15.5) are the only collision an hour can change, and never become solid inside her box."** | hours shape routes without ever shoving or trapping her; the fairness rules of research_worldstate §8 |
| **M9** | R6.9: rail gates read a local hour, tested on entry; K6 "Rail" | **lane gates:** Lale moves freely in the play plane; depth is a graph of authored lanes joined at doors and stairs; an hour gate is still tested on entry. K6 becomes "Lanes" | DIRECTOR_NOTES §5 moved the player off the rail; minimum text |
| **M10** | R10 inputs table (E / X interact, Tab / LT, Q / Y) | the table of §2.2: strike X / J / LMB (sweep, plant, vault, socket, hook, fire acts); cap LB / F tap; hands B / E; put out = strike held 0.6 s standing; book N | X cannot be both strike and pick-up at speed; LB is free while the astrolabe is lowered |
| **M11** | R10: "Tap and hold are told apart on release" | **kept only for standing E / taper acts.** Pole meetings resolve on press (M4); capping is its own tap; nothing is ever pending | latency; no accidental caps in the air (the hold-0.2 s cap of entry E is **cut**) |
| **M12** | (none) | new **R12 Seams — placeholder [P], not signed by this document.** Entry E's proposal stands as the working text: bands 1–3 are the morning side, bands 4–6 and 0 the evening side; where a non-quiet morning-side pool and a non-quiet evening-side pool both reach, the overlap is a seam; hours still never mix; a seam matters only to karaltılar (A11.4c, A11.7) and to reunions | PREMISE_V3 §7 leaves the seam rule to its own round; nothing seam-dependent is built before it signs (build judgment) |
| **M13** | (none) | new **R13 Strike points:** A9.1–A9.9 in full (authored per asset; routine fixtures exist only in the states their local hour gives; never collide; plant resolves at contact; never feed triggers; only settled light counts; 0.2 s dwell + 0.15 s telegraph) | the action layer touches the world only through authored, enumerable points |
| **M14** | (none) | new **R14 The living:** A10 in full (never struck; check-swing; birds skip hooks; people are soft obstacles) | tone and the director's default on violence |
| **M15** | (none) | new **R15 Sockets:** A12 in full, with **R15.5 launch props** | entry D's best moment without its fronts |
| **M16** | R1.6 / F2: grandfather's lantern is put out by hold E | **put out by release:** at his lantern, X does not strike; while held she cups her hands and breathes in; **letting go after at least 1.2 s is the breath out that blows it out**; letting go sooner, the flame leans and stands; moving the stick lowers her hands. His bracket is never a stepping stone or a hook (A3.5, A5.7) | the story's last act in the hand: the thumb that learned to hold is asked to let go (§8.7) |
| **M17** | R10: astrolabe when owned; kindle when Lokum within 2 m | **only while grounded and slower than 0.5 m/s** (A13); survey frame on raise | the quiet built into the rule; the validator's sky search stays at standing nodes |
| **M18** | §6 teaching order: one rule idea per chapter | add a column "the hand": P jump, plant, vault, sweep (cold), first fire after P3; I perfect plant, copy in one lamp; IV the long line (step link); IX copy/paste at speed, socket release, the first karaltı; X stillness (holding a socket a long time); XII the hook swing in the storm rigging; F letting go | one new thing per chapter for the hand too |
| **M19** | §7 kindness K1–K8 | K3 extended: the pole can always be capped (LB / F) or rekindled; K7 extended: strike points, routine fixtures, launch props, the breath and every grade **never feed a trigger**; new **K9 Two lines** (A14.5); new **K10 Only fire is lost** (A14.3–4) | the free body needs its own kindness guarantees |
| **M20** | §8 not in v1 | add: dash, double jump, wall jump, rope simulation, moving hour fronts, hour-dependent collision except launch props, a combo counter or score, burn timers | scope and tone |
| **M21** | validator V1–V17 | add **V18** critical path needs no perfect grade, no hook tick and no grown run cap; at most one routine fixture whose state comes from a lamp's hour on it; **V19** in every karaltı space a source of each karaltı's morning hour is within 20 s of travel from any point; **V20** no strike point or lamp within reach + 0.3 m of a ★ progress anchor unless the chapter intends it; **V21** sockets and launch props enumerated as deliveries and as state changes, with a witness; **V22** every set piece has an unbroken lower line | proofs for the new freedoms |
| **M22** | R7.2 glass | add the shared-breathing tell (A6.2) to the glass and the motes | cheap readability for R2 |
| — | **§11.8 "Saatli's street lamps are electric"** | **unchanged.** Entry E's "cold oil lamps everywhere" is put to the director as an explicit question (§12 Q9). P's set piece uses **his own round** of old oil bracket lamps on the tower lane instead (§8.1) | a signed chapter detail is not changed by an action proposal (all three judges) |

Unchanged on purpose: R1.2, **R2.2 and R2.3**, R3.1's carried reach 0, R4 rooms, R5 which hour wins, R6.4
only light is added, R7 bands, R8 lenses, R9 beams, R11 Lokum and his hints.

---

## 5. Opposition, failure and retry

### 5.1 Who opposes her, and when

| Hour face (PREMISE_V3 §2) | What presses | Action density |
|---|---|---|
| **Morning** | nothing alive; gravity and gaps; the place's schedule | sparse iron; set pieces of pure movement (P's "Son Tur") |
| **Evening** | the karaltılar (A11), drawn to evening fire, wrapping morning lamps | dense iron, sockets, one or two karaltılar per space |
| **Noon** (open) | a person's shadow detached into a karaltı inside an evening pool | an island of action in a puzzle |
| **Midnight** (open) | karaltılar at their strongest; a sleepwalker to protect | a sleepwalker is living: never struck, a soft obstacle she guides with light |
| **Seams** | nothing: the reunion is still | no action |

Noon and midnight are left to the premise's design round; the verbs need nothing new for them.

### 5.2 Why it is not killing, and why it is still a fight

Nothing is hurt or ended. A strike removes night, not substance; what is under it is a face turned toward
its own window. The verb's arc ends in a reunion. But it is still a fight in the hand: **pressure** (they
are drawn to her fire; her pole is the risk), **reading** (which hour, which signature), **position**
(sockets and lamps fence a street; the 0.6 m closing distance), **timing** (the perfect socket hold, the
stitched second touch), **resource** (the fire on the pole, and the walk back if it is lost).

### 5.3 Failure, retry, kindness

As A14. Summarised for the designer: **the only thing that can be lost is the fire on the pole, and the
only cost is the walk back to a burning flame.** Lale never dies; voids cut back; lamps, latches, calmed
karaltılar and lenses are permanent; a missed line drops to the lower line; respawn is not a load; assists
include auto-plant, wider windows, no closing on fire, and a quiet skip after five failures.

---

## 6. The feedback map

Principle (Returnal's restraint [S]): a middle-ground baseline, peaks reserved. **The full stack
(hit-stop + rumble peak + kick + sound peak) is spent only on the biggest events.** Rumble only on a
confirmed contact, never on a miss. Every layer is written together with the sound and fired by the
core on the contact step, so picture, sound and rumble are exactly in sync [S].

### 6.1 Rumble for a plain dual-motor pad

L = low motor (weight), H = high motor (edge). Patterns: `strength, hold steps, release steps`. **Minimum
pulses: H ≥ 4 steps (≈ 33 ms), L ≥ 8 steps (≈ 67 ms)**; motor inertia makes shorter pulses mostly unfelt
(research_haptics §0.2 [D]); measured on the owner's pad in the lab, lengthened to 45 ms / 90 ms if they
blur. Class decides ducking.

| Event | Pattern | Class |
|---|---|---|
| Footsteps, running, whiffs | **none** | — |
| Cap (hood flick) | H 0.15 hold 4 (*Hareket*; off at slider 0) | 1 |
| Jump take-off | H 0.10 hold 4 | 1 |
| Landing (by fall speed) | L = 0.15 + 0.55k, hold 8 + 8k, release 6; H 0.20 hold 4; `k = clamp((v − 4)/8, 0, 1)`; nothing below 4 m/s | 2 |
| Roll landing | L 0.20 hold 10 release 10 | 2 |
| Sweep → flame **gives** (a fire being born: warm and slow) | H 0.30 hold 4 → L swell 0 → 0.18 over 24, release 36 | 2 |
| Sweep → pole **takes** (weight passes up the pole, then the click in the hand) | L 0.22 hold 8 → H 0.25 hold 4 | 2 |
| Dry tock | H 0.12 hold 4 | 1 |
| Refused | H 0.45 hold 4, gap 4, H 0.20 hold 4 (the "no" shape) | 2 |
| Sweep on iron (ring + hitch) | H 0.20 hold 4 + L 0.10 hold 8 | 1 |
| Plant, ordinary | H 0.28 hold 4 + L 0.30 hold 8 release 4 | 2 |
| Plant, perfect | H 0.40 hold 5 + L 0.38 hold 10 release 6 | 2 |
| Vault plant / perfect release | L 0.25 hold 8 / + H 0.30 hold 4 | 2 |
| Hook catch (weight then edge, up the pole) | L 0.20–0.40 by speed hold 8 → H 0.20 hold 4 | 2 |
| Swinging | L 0.04–0.10 at the bottom of each swing, by speed | 0 |
| Hook tick release | H 0.18 hold 4 | 1 |
| Bell | L 0.25 attack 4 hold 10 release 40 + H 0.20 hold 4 | 2 |
| Link bonus | + 0.05 H and + 0.04 L per link from link 2; cap + 0.20 / + 0.16 | — |
| Karaltı, wrong hour (cold answer) | H 0.08 hold 4 | 1 |
| Karaltı **unveiled** (a carpet beaten: muffled) | L 0.36 hold 8 release 10 + H 0.12 hold 4 | 2 |
| Karaltı **calmed** (never a victory) | L swell 0 → **0.25** over 36, release 72, then 60 steps of rumble silence | 3 |
| Karaltı closes on her fire | L 0.45 hold 10 release 10, no H | 3 |
| Socket plant / hood open | L 0.30 hold 8 / H 0.15 hold 4 | 2 |
| Socket pressure (a karaltı pressing) | L ramp 0.05 → 0.30 while it presses | 2 |
| Perfect hold click | H 0.35 hold 4 | 2 |
| Socket release (ordinary) | L 0.45 hold 10 release 10 + H 0.30 hold 4 | 3 |
| **Socket release, the chapter's action peak** (once per chapter, the set piece's) | L **0.75** attack 1 hold 14 release 12 + H 0.55 hold 6; then **36 steps of silence** | 3 |
| Breath exhale (≥ 3 links) | L 0.25 hold 8 release 24, after the landing pulse; then 36 steps in which classes 0–1 are silent | 2 |
| Bumping a person | **nothing** | — |
| **Reserved peak** | L **0.9** swell over 60, hold 30, release 90: **only** the seam line drawing itself at a reunion, once per chapter | 3 |
| F: the clock wound | after Lale winds the tower clock, **H 0.15 hold 4 once a second in step with the tower's tick**, the first periodic rumble of the game, until she leaves the clock room (fading over the last 8 ticks), under the first full sounding of the chime | story |
| F: grandfather's lantern | **nothing at all** | — |

**Mixer** (in the core, natively tested): max per motor, never a sum; class 3 ducks classes 0–1 to 30 % for
18 steps; floor 0.06; zero at once on pause, focus loss and under the hush flag. Hit-stop never freezes the
envelopes. The shell plays **two numbers per frame** through two `PlayDynamicForceFeedback` handles (one per
motor pair) **once that signature is confirmed on the owner's PC** (research_haptics §9; until then a
`requires` check with a no-rumble fallback, TECH_SPEC §9.6).

### 6.2 Hit-stop (steps; rules A8)

| Event | Steps |
|---|---|
| Sweep → flame gives / takes | 5 |
| Sweep → dry tock / refused / iron | 2 / 3 / 3 |
| Sweep → bell | 8 |
| Plant ordinary / perfect | 6 / 9 |
| Vault plant / hook catch | 2 / 3 |
| Karaltı unveiled / wrong hour / calmed | 8 (lab variant: 4, muffled) / **0** / 12 |
| Socket release / perfect | 12 / 16 |
| Per link from link 3 | + 1, at most + 3 |
| Under the hush flag | 0 |

During every freeze the flame keeps moving (A8.2).

### 6.3 Camera

- **Kicks, not shake** (one cycle, back over 10 steps): plant 2.5 cm down; sweep connect 1 cm along the
  strike; vault release 2 cm back; hard landing 3 cm down. Caps 4 cm and 0.3° (1 cm ≈ 1.2 px at 21 m).
- **Trauma shake** only for bells (0.15) and the chapter's action peak (0.3): decay 1.8/s, exponent 2,
  deterministic value noise in the core.
- **Framing:** re-centre on landing, never follow the arc, except during a breath of ≥ 3 links, when the
  frame rises to hold her apex; dual forward focus with hysteresis; look-ahead 1.0 m walking, 2.0 m running
  (Keren [S]); breath dolly 2 % per link, cap 4 %, settling over 1.2 s, switchable off; the survey frame
  (A13.2); 2.39:1 letterbox only in set pieces.

### 6.4 Sound

Three layers per action: **body** (cloth, breath, a small effort, never a shout), **contact** (glass, iron,
brass, wood: the thing's own), **world answer** (*fwump*, a shutter, a bird lifting). Pitch ± 0.08 with
round robins on cloth and footsteps. Link pitch follows the place's chime (A7.7), not semitones. Lale's
breath follows exertion and stops inside a breath. **The bigger the moment, the quieter the bed beneath it;
the loudest thing in a breath is the street answering after she lands.** Contact sounds are fired by the
core on the contact step.

**Saatli has no pulse** (from entries B and D): while the tower is stopped the town is dry, without a beat;
the only melodic sound of the action layer is the chime's fragments that her breaths play. When she winds
the clock in F, the whole sixteen-note chime sounds for the first time, the pad ticks with the tower, and
the player recognises the tune of every good line they ever made in this town.

### 6.5 Keyboard and mouse players

Every visual and audio layer, plus substitutes for the motors [S→P, research_haptics §7]:
- every low-motor pulse → a **sub-bass layer** (40–80 Hz, 60–150 ms) in the contact sound;
- every high-motor edge → a crisp transient plus a **2-frame emissive flash** on the struck polished spot;
- swells → a warm **bloom swell** on the flame and a faint vignette breath;
- socket pressure → a low rising tone under the held pool;
- the exhale and the hush for the breath; the tower tick in F as sound alone.
Hit-stop is identical on every device. Nothing is carried by rumble alone. These substitutes stay on for
pad players too.

### 6.6 Options (Turkish first)

*Titreşim* on/off · *Titreşim gücü* 0–150 % · categories *Darbe* (strikes), *Hareket* (body), *Dünya*
(fire, bells, sockets), *Hikâye* (story beats) · *Vuruş donması* (hit-stop) Açık / Azaltılmış / Kapalı ·
*Kamera sarsıntısı* 0–10 · *Nefes kamerası* on/off · the assists of A14.6.

---

## 7. Quiet and motion: the pacing rules

1. **The breath is the unit of action, and it is short** (1–4 s, a long one 8 s). Between breaths she is on
   the ground and the street is answering.
2. **Fixture density is the volume knob.** Mornings, interiors and the approach to every shiver have little
   or no iron. The verbs still work and find nothing to answer them. Nobody takes a verb away.
3. **The sky turns only in stillness** (A13). Every set piece has breaths built in by rule: kindling at Lokum
   is a 1.4 s kneel with input locked; the astrolabe stops her.
4. **The hearth does not travel.** Lokum never rides during action; he is settled at a paw mark (his 3 m
   standing flame) and every action space radiates from him and returns to him.
5. **One set piece per chapter, 60–150 s**, ending **1–3 minutes before** the chapter's shiver (Chen's
   intensity graph; Celeste's respite [S]). After it the iron thins and the sound bed drops.
6. **One action peak per chapter** (normally the set piece's socket release, L 0.75; in P the vault) and
   **one story peak** (the reunion's seam, L 0.9). Nothing else uses the top of the rumble.
7. **The hush flag** on every ★ latch (A7.10).
8. **Rumble is silent most of the time:** no footstep texture, no continuous hum, nothing in cutscenes but
   authored beats.
9. **Leading a calmed karaltı is a walk** (1.0 m/s): the fight ends in walking, never in a fanfare.
10. **The town answers behind her.** Rewards are seen after she has moved on, never in her face.

---

## 8. What each chapter gains

The chapter list is the signed one (`CHAPTERS_V2.md`). **The owner has not yet chosen between one town
and the journey** (DIRECTOR_NOTES §7). So: P and F are Saatli either way and are designed in full; the
**Street of Four Hours** is designed so that it can become a Saatli street (PREMISE_V3 §7); the journey
chapters' set pieces are sketched, carry no new names, and each has a Saatli re-home. Nothing is built on
the journey set pieces until the owner decides.

### 8.1 P — Saatli, 05:17 · morning side, no karaltı · **vertical slice**

**What the hand learns:** jump (minute 0–1, the bus-stop wall, garden steps, a handcart); the pole at
minute 1.5, hoodless: plant on a bollard (first bounce), a dry *tock* on a cold lamp, **the first vault** over
the gap where the lane's steps have fallen in (minute 2); newel caps on the stair (a short iron staircase,
minute 2–3). P2 unchanged (§4.2). P3: **the hood** (his last repair, finished by her). The chalk arrows on
Saatli's walls (her own shortcut as a girl, never washed off) mark the line of her first breaths: his round
in rubbed iron, hers in chalk.

**Set piece — "Son Tur" / The Last Round** (≈ 90 s, after P4, from the tower down to the gate and the bus).
- The stepped lane from the tower to the gate keeps **his own round**: six old oil bracket lamps that the
  town replaced with electric lamps decades ago and that Sabri Usta went on lighting every evening anyway,
  by habit, on his way home (a private ritual, like the lantern; §11.8 untouched: the street lamps are
  electric, these six are his). Cold since he died.
- She can go down the plain stairs (the lower line). Or she takes his evening down with her: cap, sweep his
  lantern (18:47), and light his round as she goes. Each lamp opens a small honey pool. **Saatli's routine
  fixture is the shutter:** at 18:47 the neighbours are up, their shutters swing open, and with them the
  stay-hooks that make a high line along the house fronts (the upper line).
- At each lit window someone is at their evening at five in the morning: tea, geraniums, a radio, a man in
  his vest with a paper. Nobody sees her. They are at his hour.
- **The action peak is the vault** over the fallen steps at the lane's last turn (≈ 3.8 m, a perfect vault
  clears it with room; the plain stairs beside it are the lower line). P has no lens and no launch: a
  release throws her only if the ambient hour flips a launch prop, and nothing in P can carry another hour
  against 05:17 except his evening.
- **His rest stone** at the same turn has an iron ring (the first socket). Planting the honey pole there and
  letting go moves only the light: the small honey pool shuts and the street stays as it was. It is a
  rehearsal of his ring in F (A12.7), placed so that a player who finds it does not know yet what it is for.
  The first release with a launch is felt in I.
- At the gate the bus idles; its headlights are the only light at 05:17 that is not a flame. She folds the
  pole. From the bus step: a staircase of honey windows under a lavender sky. The player made it; nothing
  says so.
- Pacing: shiver (P2's second tea glass) → reward (P4) → motion (Son Tur) → stillness (the bus pulls away).

### 8.2 I — Kapadokya, arc 04:45–07:15 · **vertical slice** · journey frame

**The hand:** the perfect plant and **copy with only one lamp burning**; the first **socket release with a
launch**. **Routine fixtures:** dovecote landing boards (open from first light, ≥ 05:45) and the company
baskets' burner frames (standing only before first light) — the chapter's idea, "the sky gives calm or
light, never both", in the legs before it reaches the head at I3.

**Set piece — the ridge path between I2 and I3** (≈ 100 s). Gully 1 is crossed on the dovecote boards (dawn
only), gully 2 on the baskets (before dawn only). Answer: kindle Lokum before dawn, light the cave-door lamp
by the baskets with lavender, turn the sky to dawn: boards everywhere, baskets in the lavender pool. *The
copy* (optional): cap in the air over gully 1, take the cave lamp's hour in passing, paste it on the second
lamp on the way down. **The action peak:** a socket in an old poplar-balcony hole in the tuff, beside a
pigeon-keeper's hoist board. Before first light the board rests on the ledge (standable); at first light the
keeper hauls it up to the loft door. Under the dawn sky it is up. She plants the lavender pole: after its
dwell and telegraph the board comes down beside her, held in its before-dawn place by her light. She shifts
onto it (one stride) and **lets go**: the held lavender shuts, the board swings up into its dawn state and
throws her across gully 2 (apex 2.4 m). 12 steps of freeze, L 0.75, silence. Ends at the field's edge, 1–3 minutes before I3; the field itself has no iron (§4.3).
*Risk:* islands of one hour echo I3's shiver image; the set piece's islands are lamp-sized, the shiver's is
the valley [? previz]. *Saatli re-home:* the roofs above the baker's at first light, pigeon lofts and the
baker's boards.

### 8.3 IV — Nil, noon · journey frame

**The hand:** the **long line**: the step link (A7.4) carries breaths along the flat temple forecourt and
the reed-boat jetty. **Set piece:** the irrigation channel's sluice posts and shaduf beams as iron (the
shaduf's counterweight beam is a launch prop beside a socket at the farmer's field, flipped by a Dawn pole
held against the noon). No karaltı (noon is open in the premise). *Saatli re-home:* the market at noon,
awning frames and the well-sweep.

### 8.4 IX — the Street of Four Hours, by night · **vertical slice, the stand-alone room**

The four houses (x 70, 76, 82, 88) on the night pass: sky 20:00 (blue band); the day's puzzle solved. Each
house's kit carries its iron: kerb bollard, lamp post (bar 1.4, port 2.2, crown 2.6), sign bracket 2.1, a
small cold **threshold lamp** by each door (reach 1.5 m), stay-hooks while the shutters are open, and one
**socket** (the iron ring in the arcade opposite 82) beside a folding stall board (a launch prop that stands
up at the day band). Lokum is settled under the arcade at x 63, kindled with **Dawn** (rose). Lamp 70 still
burns Dawn from the day (the baker kneads in a rose pool with frost on his sill). Lamp 76 burns Noon, but the
**seamstress's karaltı** wraps it. Beyond 82 a second karaltı, the **clockmaker's**, drifts. Both use the
base behaviour; the slice's one signature behaviour (A11.8) is chosen after the feel lab's phase D and added
to the room then. Names are left to the households round.

**Sixty seconds** (the revised beat sheet; the seam beats are built only after R12 signs, and until then the
socket does their work):
- **0:00** The arcade; the blue hour's city sound with the baker's rose island breathing frost 7 m away. She
  looks at the wrapped lamp; so does the player.
- **0:03** X at Lokum: the slow dip, not a strike. Rose on the collar. Rose is wrong for the seamstress (her
  sign shows a high sun: the day band).
- **0:07** The only white-gold in the street is inside the karaltı's grip. Lokum has the Noon lens too.
- **0:09** She raises the astrolabe (she stops; the survey frame shows the four signs and the stay-hooks;
  detent ticks under the thumb), chooses Noon, kneels (1.4 s). Lokum's glass goes white-gold; a pigeon under
  the arcade struts out as if it were midday. Pole to Lokum: *fwip*.
- **0:16** She runs. Bollard at x 73.5: **jump, down + X**, an iron *tonk*, 6 steps, she rises 1 m (link 1;
  her breath stops). At the top: **X** across the karaltı's shoulder: 8 steps, a muffled thump in the palms,
  night lifting like dust off a carpet, and for 0.6 s **a woman's face, turned toward her own window**
  (link 2). It recoils, lets go of the lamp, and stands. (One strike: A11.3.)
- **0:18** Falling past the lamp post: the ladder bar, down + X late: **perfect**, 9 steps, she rises 1.26 m
  (link 3). The Noon pool opens from the released lamp over 0.8 s; the light the karaltı cannot bear moves it
  to the pool's edge, where it stays, looking in (**calmed**, A11.4a: L swell 0.25, then nothing). Shutters
  swing out with their stay-hooks; sheets unroll in the blue night; a cat rolls belly-up; at the window,
  half a second later, the seamstress, sewing, lit like noon.
- **0:20** Still in the breath: a stay-hook is now there; she plants on it (link 4) and is above the street.
  She lands on the far kerb and jumps again within 0.2 s (a step) — but the second karaltı has seen her fire.
- **0:24** The clockmaker's karaltı comes down the street toward her lit pole. Her pole carries Noon,
  morning side: it is not drawn to *her*; it is drawn to the open evening sky-lamp at 88. She caps anyway
  (LB: *tink*), plants on bollard 76, sweeps lamp 76 with the capped pole: **copy** (weight, then the click).
- **0:27** Bounce on 76's bar, sweep cold lamp 82: **paste**, Noon. The clockmaker's house wakes into day
  (his window empty: he keeps the evening; the wrong hour is harmless and true). Two noons now fence the
  street; the karaltı wavers at the edge between them and cannot come forward. She lands; a long exhale; the
  hush lifts; two hours are audible on one street.
- **0:34** Walking. To hold the clockmaker's karaltı where it is, she needs morning light at its edge that
  she controls. The socket opposite 82: she stops, plants the Noon pole, holds. The karaltı turns, reaches
  the pool's edge exactly as the hood finishes opening: **perfect hold**, one click. It presses: a low rising
  pressure in the palms. She holds. *(Seam version, after R12: she takes blue from 88 and lights the
  threshold lamp by the seamstress's door, and the line where blue meets white-gold holds the first karaltı
  at its own threshold.)*
- **0:44** **The action peak.** Beside the ring is a stall board, folded up against the wall at night and
  let down as a counter by day; it stands outside lamp 82's pool, so under the blue sky it is folded. Her held
  Noon has let it down beside her. She shifts onto it, still holding. She lets go: the pool shuts in 12
  steps, the board folds up into its evening place and throws her up and over the street to the clockmaker's
  balcony rail (12 steps of freeze, L 0.75, 36 steps of silence), out of the karaltı's reach and above its
  own window.
- **0:52** From the rail, above the clockmaker's own window, she looks down: his karaltı is still held at
  the edge of the two noons, its head turned up toward the window where his morning half is not (he keeps
  the evening). She drops to the kerb, lands, breathes out.
- **0:60** Stillness. One karaltı calm at its window, one held at the edge of two noons, two houses awake at
  the wrong hours, the baker in his rose frost, the real evening at 88. The sky is still 20:00. The reunion is
  minutes away and asks for the sky to be turned to the turning of the day: the next thing the player does,
  standing still, with the astrolabe. The reunion carries the chapter's reserved L 0.9.

The level must keep one property true at every moment: **two or three good next moves** (designer's lint,
playtested). *Saatli re-home:* four Saatli households, Saatli's iron and polish, shutters as the routine
fixture.

### 8.5 X — the snow temple, evening · journey frame

**The hand:** **stillness as a skill**: holding a socket a long time. **Set piece:** the stone-lantern path
in snow (sparse iron, bells), one socket at the hall's threshold: the monk's doors close at 21:00; a held
blue pole keeps them open while the incense burns (an action form of X3's answer B; the puzzle is
unchanged). Releasing at the right moment lets the doors close behind her as she slips in. The peak is the
quietest in the game: a release whose launch is a door closing. *Saatli re-home:* the mosque courtyard or the
hamam at evening.

### 8.6 XII — the lighthouse, midnight · journey frame

**The hand:** **the hook swing** (A5), fully taught: the storm rigging of the pier, the lamp gallery's rail
eyes, the hoist beam. **Set piece:** the climb to the lamp in wind (gust zones are *not* added; the rigging
swings by authored animation only), lighting the great lamp's wick door with a sweep. The peak: a socket on
the gallery and the hoist beam as launch prop, released to swing her onto the lamp deck. *Saatli re-home:*
the clock tower's own scaffold and bell frame, climbed at midnight.

### 8.7 F — Saatli, the whole day · after the lantern, the morning

**The hand:** letting go. **Set piece — "Beş Fener" in motion:** F1's five lamps hung and lit across the
town (each corner its own tool as signed); between corners, the town's whole iron is open to her, every
route she has learned, his polish everywhere, except on the five wedding brackets, the only bare iron in
Saatli. Lale's own karaltı (PREMISE_V3 §6) is for the story round to place; the verbs need nothing new.
- **The last breath under his pool.** The last line of F1 ends under grandfather's 18:47 pool. Normally the
  exhale brings in the hour voices of everything she lit; here the chord **does not resolve**: the voices stop
  as if broken, though she did not fall (from entry C). Nothing says why: this one hour was never part of the
  day.
- **The lantern (M16).** She presses X: **nothing strikes**, no rumble, no freeze — the first press of that
  button in the whole game that answers nothing. She leans the pole against the wall. While the button is
  held she cups her hands round the glass and **breathes in**, one long in-breath in a town gone quiet; the
  camera does not move. **Letting go is the breath out, and it blows the lantern out.** (Under 1.2 s, the
  flame leans and stands back up.) The thumb that learned all game that holding keeps the fire is asked to let
  go.
- **His ring by the door** (A12.7): planting and lifting there moves nothing but the light.
- **The clock.** At the first sunrise she winds the clock and sets it by the sun. The clock strikes the whole
  sixteen-note chime for the first time; the pad ticks once a second with the tower (§6.1). *"Bu sabah ben
  kurdum."*

---

## 9. The animation list

Skinned clips on the generated Lale rig with spring chains (coat tails, scarf, braid, satchel, the pole's
hood and flame) driven by the core. "Additive" means a layer over another clip. **Tier 0** = blocked
mannequin clips for the feel lab (§11); **Tier 1** = the vertical slice; **Tier 2** = later.

### 9.1 Lale

| Group | Clips | Tier 1 | Tier 2 |
|---|---|---|---|
| Ground | idle; walk; run (pole carried); turn skid; run stop | 5 | idle fidget (1) |
| Air | take-off running (one lead); take-off standing; rise; apex; fall; land light; land hard; stumble-recover; mantle | 9 | take-off other lead; **roll** (2) |
| Pole | sweep ground (upper-body layer); sweep air up; sweep air down (an aim pair); plant extend; spring off iron; hitch; hood flick (additive); standing dip (Lokum and lamps; shared with the taper); snuff a lamp with the cap | 9 | — |
| Vault | run-plant; pivot-and-release | 2 | — |
| Socket | plant in; hold loop (with a flinch additive as a karaltı presses); lift | 3 | flinch as its own additive (1) |
| Hook | — | 0 | catch; swing (forward and back poses of one blend); release (4) |
| The living, opposition | check-swing (gather the pole); bump-and-*pardon*; stagger back (fire taken) | 3 | — |
| Breath | inhale-hold (additive chest and shoulders); exhale (additive, three lengths by rate) | 2 | — |
| Story | hood repair at his bench (P3, close) | 1 | F: hands cupped round the lantern, breathing in (1); narrow footing pair: land on a bar, balance (2) |
| **Total** | | **34** | **12** (46 in all) |

Honest note: the build judge asked for about 24 Lale clips in the slice. The grafts the feel and soul
judges required (vault, socket, check-swing, *pardon*, hood repair) add about ten. If the slice must be cut,
cut in this order: stumble-recover (use land hard), standing take-off (use running), the snuff clip (reuse
the dip), the aim pair's second clip.

### 9.2 Lokum

New: **withdraw-and-peek** (a karaltı passes within 2 m: head in, then out to look; 1 clip, Tier 1). Head
tracking of Lale on iron is procedural. Everything else exists (M2: settle-bloom, rise-lower, flame sneeze,
crane). His lantern swing and flame lean are spring chains. He is never struck, thrown, carried in action, or
used as a weapon.

### 9.3 Karaltı (one shared rig; silhouettes vary per person)

Drift; wrap loop; unveiled (night lifting, face turned to the window: 2 variants); recoil; calmed stand
(looking in); follow-walk; press at a pool's edge = **8** (Tier 1). Signature behaviours: one clip each
(thread-laying, lamp-swallowing, trail-walking, cowering from the dark) = 4, Tier 2, per household designed.

### 9.4 Townsfolk

Step aside (shared, 1). Shutter, stall-board, hatch and hoist states belong to the chapter kits.

### 9.5 Animation rules

- Input beats animation: take-off within 1 step; bridge frames in the run cycle.
- No squash and stretch on Lale's body; the coat does it.
- The karaltı strike must read as **care**: the gesture beats dust from a hung carpet (a flat, sweeping
  stroke, never a downward blow to a head), the face is turned toward its own window, never toward Lale.
- The plant is a **vault off iron**, never riding a pogo stick; no tucked-knee bounce.
- Her first sweep is too practised for someone who never did it: she walked his round with him as a girl.

---

## 10. What the core must add, and what the Unreal side must add

### 10.1 The core (portable C++, TECH_SPEC §4.1, natively tested; rule numbers in tests)

1. **`st_body` — the player body** (replaces the rail for Lale; companions and people may stay on rails or
   lanes): kinematic controller in the play plane, every §2.3 number in data, integer step timers, authored
   2D collision (segments, one-way ledges, narrow footings, lanes joined at doors and stairs, void volumes,
   no-vault volumes, safe ground), safe-foothold recording, the void cut, momentum storage. Tests: jump apex
   and length per number, coyote, buffer, corner correction, mantle, landing classes, void cut, D5
   determinism.
2. **Collision data** per chapter: `collision: {segments, one_way, footings, lanes, voids, no_vault, safe}`
   in scene metres; strike points per **asset** in the catalogue (`strike: [...]`, A9.1); hook points,
   sockets and launch props (state collision sets, authored launch vector) in chapter data.
3. **`st_strike` — the strike resolver:** sweep sector test, plant capsule test, vault, hook catch, socket
   plant; target choice (A2.2–2.3); the routine-state filter (A9.3); "laid, not worn" (A9.7); dwell and
   telegraph (A9.8); flame meetings through the existing R2 code on the contact step (M4); the check-swing
   (A10.3).
4. **`st_breath` — the breath tracker:** links, the visited set, the step link, per-link growth, chime note
   index, exhale class, hush flag.
5. **`st_feedback` — feedback:** the hit-stop scheduler with its rules (A8); camera kicks and trauma
   (deterministic noise) into `CameraView`; rumble envelopes, classes and the mixer (§6.1) producing **two
   motor levels per frame**; contact sounds as `AudioCmd` on the contact step; keyboard substitutes as
   audio and emissive cues.
6. **`st_karalti` — the agent:** steering in the plane, wrap, unveil, settle (A11.4), wrong-hour growth,
   closing on fire, follow, edge-standing, signature parameters; and the **seam evaluator** (R12, behind a
   flag until signed: an overlap test on existing pool data).
7. **Sockets and launch props** in the hour field and props: the held pool as a hand-flame source (M6), the
   pending-collision rule (A12.5), launch transfer.
8. **Validator:** V18–V22 (§4.6 M21). V18's free-arc search is the unmeasured cost [?]: start with the
   jump, plant and vault arcs as fixed parabolas between authored standables only.
9. **`st_sim`:** feel traces (`--trace feel`: every input, contact, grade, link, hit-stop and motor level per
   step) byte-equal across runs; `.sol` scripts for set pieces that play them with ordinary grades only.
10. **FrameView additions** (`st_frame.h`): `RumbleView { float low; float high; }` set every frame (the
    existing one-shot `FeedbackEvent` list stays as information for the platform: hit-stop, camera shake,
    one-shot rumbles); `BreathView` (links, note, hush) for the audio director; strike debug shapes in
    `debug` (sweep arc, plant capsule, targets, polish) for the F1 overlay; Lale's pose request (clip ids,
    weights, the upper-body layer, additives) through the existing skinned-character path.
11. **Data:** a `feel.json` of every tunable in §2 and §6, hot-reloadable (F5).

**The action layer adds no new hour logic** beyond M2–M7 and M12–M15. R2 meetings, pools, routines, bands,
the astrolabe, `FeedbackEvent` and the spring chains already exist.

### 10.2 The Unreal shell (thin; verified API only; TECH_SPEC §9)

1. **Input polling** for the new keys (J, F, N, LMB, LB, B, stick down) through the existing polling
   controller; key names added to `ue_api_facts.json` honestly where new.
2. **Rumble:** two `PlayDynamicForceFeedback` handles (low pair, high pair) updated each frame from
   `RumbleView`, stopped on pause and focus loss — **behind a `requires` check with a no-rumble fallback until
   the signature is confirmed on the owner's PC** (research_haptics §9).
3. **Hit-stop presentation:** on `Hitstop` events hold particle time and the pitch of looping sounds if it
   wants (the core has already frozen its own step).
4. **Keyboard substitutes:** the sub-bass and flash are ordinary core audio commands and emissive scales on
   dynamic instances (existing paths).
5. **Debug overlay** page on F1 with the live tunables and the strike shapes; F5 reloads `feel.json`.
6. **Options UI** is the core's draw list; the shell stores nothing.
7. The shell **plays no rumble, shake or hit-stop of its own** and makes no decision about any of them.

---

## 11. THE FEEL LAB

The smallest playable test of the feel that can be added to the existing white test rig ("Saat Bahçesi",
`docs/handoff/briefs/demo1_hour_garden.md`) so that the owner can hold it in their hands. It is a **test rig**
in the chalk-white maquette look (the only colour is light), never called a demo of the game.

### 11.1 Where and how

- **Code:** a new module beside the garden, `Sunturn/Source/Sunturn/Shell/Demo/feel/` (namespace `stdemo`,
  same hard rules as the garden: portable C++17/20, no Unreal includes, fixed 1/120 s steps, no per-step
  allocation), tests in `native/demo/feel/`. It is written **as the core's future modules** (`st_body`,
  `st_strike`, `st_breath`, `st_feedback`, a karaltı stand-in) with the rule numbers of this document, so its
  tests and numbers carry over even if the code is rewritten by the core team.
- **Data:** `Sunturn/Content/Sunturn/Data/probe_feel.json` (the strip and every tunable of §2 and §6), loaded
  with `-SunturnProbeFile=probe_feel`; F5 reloads it on the PC without a rebuild. A `Hisset.bat` beside
  `Oyna.bat`.
- **The strip:** east of the garden's cottages, x 30 to 90, the same chalk white with brass for every strike
  point and a brighter bare-metal patch for each polished spot:
  - **zone 1, body (x 30–45):** a 0.6 m wall, garden steps, a 1.2 m ledge (mantle), a 2.4 m gap with a
    lower path under it, a 4 m drop onto a floor, a 1.6 m drop for the roll, a void (a dark channel) with a
    safe foothold before it;
  - **zone 2, iron (x 45–70):** six lamp posts (bar 1.4, port 2.2, crown 2.6, sign bracket 2.1), four
    bollards (0.6), two wall-bracket lamps, one bell, two houses whose shutters and stay-hooks follow their
    local hour, a 3.5 m vault gap with a lower path, one socket beside one launch prop (a folding board,
    apex 2.4 m), two hook brackets (phase E only);
  - **zone 3, evening (x 70–90):** two houses with door lamps, sun/moon signs and threshold lamps; Lokum
    settled with Dawn and Noon; the sky at 20:00; **one person-shaped karaltı stand-in** (a dark figure built
    from the engine's basic shapes at a person's height and proportions, with a pale face plane that turns
    toward its window when unveiled — never a column, so that the tone test is honest) wrapping one lamp; a
    second for the third-encounter test.
- **The mannequin:** the garden's stand-in with **about 10 blocked clips** (idle, run, take-off, rise/fall,
  land, sweep layer, plant, spring, vault pivot, socket hold) and a single spring-chain coat tail so that
  weight can be judged. Its look is not judged.
- **Records:** every session writes its input stream; a native replay (`native/demo/feel/replay`) reproduces
  the run byte for byte and prints the measures of §11.3.

### 11.2 The order of building, and the gate after each phase

Nothing in a later phase is built until the earlier gate passes in the owner's hands (or the director
decides).

| Phase | Build | **Gate: what must feel right before anything else is built** |
|---|---|---|
| **A · The body** | `st_body` subset: run, jump, forgiveness, mantle, landings, roll, void cut; the camera framing; live tunables; the overlay | with no instructions, a tester jumps and lands within 10 s and says the jump is "hers" (not floaty, not stiff); 0.11 s acceleration vs 0.14 s and 2.5 m vs 2.25 m jump compared blind; nobody falls into the 2.4 m gap more than twice without understanding why |
| **B · Strike and plant** | sweep, plant, polished spots, lamps with the garden's R2 subset, hit-stop with its rules, rumble mixer and two handles (pad), sub-bass and flash (keyboard) | a tester strikes a lamp within 30 s and bounces within 60 s, unprompted; strike and plant are never confused (≤ 1 confusion in 10 minutes); the flame-never-freezes hit-stop reads as "weight", not as a stutter; the rumble API works on the owner's pad and the 30 ms / 60 ms floors are felt |
| **C · The breath and the hour** | breath tracker (links, step link, growth, chime, exhale, hush), cap on LB/F, copy and paste, the vault, the socket and launch prop | **at least 3 of 5 testers copy and paste in one breath without being told** (after 20 minutes); accidental overwrites: fewer than 1 in 10 minutes, and every tester who overwrote can say why; the vault is found without being told; the socket release makes testers grin (asked, not scored) |
| **D · The karaltı** | the person-shaped stand-in: unveil, settle by its own lamp, held at a socket's edge, wrong-hour cold answer, closing on fire; variant B (three strikes) behind a switch; muffled hit-stop variant | **hard gate: no tester describes the karaltı strike as violence** ("hitting", "beating", "killing", "enemy") in a free description; the fight is still interesting at the **third** encounter (asked: would you want a fourth?); one strike + rule vs three strikes compared |
| **E · The hook** (optional toggle) | A5 on two brackets | runs only after D; settles §12 Q4 |

### 11.3 Measures recorded (from the replays)

Time to first jump, first strike, first plant, first vault, first copy-paste; perfect-grade rate per 10
minutes (pad vs keyboard, target within 15 %); breath-length distribution; caps used; accidental overwrites;
strike/plant confusions; karaltı encounters to calm; time spent standing still (the quiet must survive:
in zone 3, at least a third of the time); keyboard vs pad descriptions.

### 11.4 Protocol

Five testers who have never seen the game, plus the owner; the owner's pad (a plain dual-motor Xbox-layout
pad) and keyboard; 20 minutes each, no instructions except "this is a test of how it feels"; then three
questions: describe what you did to the dark figure; what was the best moment; what felt wrong. Nothing on
screen explains anything.

### 11.5 What it does not decide

The look; story beats; the seam rule; the chapter set pieces. It decides **numbers, the button map, the
karaltı strike's tone and model, and whether the hook is needed.**

---

## 12. Open questions and the test that settles each

| # | Question | Default until settled | The test |
|---|---|---|---|
| Q1 | Is the karaltı fight interesting and non-violent with **one strike + the rule** (A11.4), or does it need three strikes? | one strike + rule | lab phase D, both variants, five testers; violence in any free description fails the variant |
| Q2 | Does "the younger gives" read in the air, or does a lit pole that *takes* look like a bug? | the tells of M5 and A6.2 | lab phase C: copy-paste rate ≥ 3/5; overwrite explanations |
| Q3 | Body numbers: 0.11 vs 0.14 s acceleration; 2.25 / 2.5 / 2.8 m jump; plant capsule 1.10 / ±0.45 | §2 | lab phase A–B, blind A/B |
| Q4 | Do two verbs plus vault and socket go stale by hour two — is the hook needed in v1? | the hook is designed (A5) and scheduled after the slice's first pass | lab phase E plus a 40-minute session on the iron zone: if testers stop using plants voluntarily after 20 minutes, the hook enters v1 |
| Q5 | Do 0.2 s dwell + 0.15 s telegraph make routine fixtures feel like lag? | 0.2 + 0.15 | lab phase C with 0.1+0.1 / 0.2+0.15 / 0.3+0.25 |
| Q6 | Is the hit-stop with breath camera seasick or stuttery on the owner's screen? | dolly cap 4 %, ducking −2 dB, rolling cap | lab, owner's PC, with the camera options toggled |
| Q7 | Do the rumble patterns blur on the owner's pad? Does `PlayDynamicForceFeedback` exist with the assumed signature? | §6.1; fallback without rumble | PC helper round: verify the API into `ue_api_facts.json`; a rumble test page in the lab |
| Q8 | Is the pole-vault read as childish (a pogo) or adult? | vault off iron, no tuck | lab with the first real Lale clips (Tier 1), not the mannequin |
| Q9 | **Director:** should Saatli's street lamps become cold oil lamps (entry E's proposal), changing MECHANIC §11.8? | **no**; his six oil lamps on the tower lane carry P's set piece | director's decision; story round |
| Q10 | The seam rule (R12) | placeholder; socket holds stand in | PREMISE_V3's design round |
| Q11 | One town or the journey | P, F, the Street are designed for either; journey set pieces are sketches | the owner |
| Q12 | Can the rigs from the generator carry hand and pole IK well enough for the sweep, plant and socket? | blocked mannequin in the lab | the second Tripo set's rigging test with one sweep and one plant clip |
| Q13 | V18's cost: a free-arc reachability search with hours | fixed parabolas between standables only | prototype on the lab strip; time it |
| Q14 | Do players miss a visible "combo" read, or is the flame, collar, chime and exhale enough for the owner's "kombo"? | flame +12 % per link, collar, chime, exhale | owner's word after the lab |

---

## 13. Originality notes

Learned from many games; copied from none. No character, name, level or signature move is taken as it is.

| Neighbour | What it does | How we differ |
|---|---|---|
| **Shovel Knight / DuckTales** | straight down-pogo on a shovel or cane, only on marked things | we took the rule (straight, marked, uncancellable) and nothing visible: Lale **vaults off iron** with a 1.8 m pole and does not ride it; the plant never touches anything alive and never meets fire |
| **Hollow Knight / Silksong** | pogo on enemies and spikes; diagonal dive | no pogo on anything hostile or alive; no hazards as springs; straight down only |
| **Ori** (Bash) | launch off enemies, projectiles and lanterns with an aiming freeze | no launch off a lantern, no aim freeze; lamps are lit by the sweep and only their iron crowns bounce |
| **The Pathless** | strike talismans to keep speed; auto-aim | our targets change the world's hour; the puzzle spaces use the same verb |
| **Tony Hawk's Pro Skater / OlliOlli** | multiplier chains, the manual, perfect grades | no score, no banking, no counter; the step link and two grades only; the "multiplier" is a held breath and a street that answers |
| **Dustforce** | combo by cleaning dust off creatures | closest image to the unveil; we have no letter grades, no meter; the karaltı is a person's half, unveiled once, calmed by its own light, and followed home |
| **Persona** (Shadows: the self one will not face) | battles against one's suppressed self | premise-level neighbour only: no battle, no health, no defeat; the half is never fought, it is reunited at a seam made of two carried flames, standing still |
| **Blasphemous / Castlevania / Bionic Commando** | flail and swing lines | we retired entry A's chain-and-bob; the hook is a rigid pole on a bracket, a lamplighter's real hook, released on the upswing |
| **Rain World / escape sequences** | the time cycle as the threat | entry D's moving fronts are cut; time never chases her |
| **Celeste** | forgiveness numbers, assists named neutrally | numbers and the assist philosophy only; no dash, no stamina, no climbing system |
| **Limbo / Inside** | the grounded body; respawn without load | weight and run-up only; no trial-and-error deaths |
| **Sky: Children of the Light** | a candle lights lanterns and others' candles | our flame carries an **hour** passed by a precedence rule at speed; no social light, no flight |
| **Candleman** | a burn budget | nothing burns down (R1.5) |
| **Rayman Legends, Hi-Fi Rush, NecroDancer** | music-timed action | nothing is gated to a beat; the chime follows links, not a tempo |
| **Michael Ende, *Momo*** | grey men, stopped time, a tortoise | no grey stillness as an enemy (entry F's Durgunluk is cut); the karaltılar are half of living people, not thieves of time; Lokum is an animal |

**What we believe has not been done** (the worldstate scout found none; a small or jam game may exist [?]):
at-speed strikes that copy and paste a continuous quantity (an hour) between many owned sources under a
precedence rule (the younger gives), so that the order of touches in one airborne breath is the skill, the
world's routines answer it behind the player, and the evening's opposition is calmed by laying the right hour
rather than by damage.

Never used in the game or its marketing: "combo", "combat", "enemy", "kill", "timeshift", "time bubble".
The chain is **tek nefes**.

---

## Appendix — the rules card (what a player could learn from one page; Turkish first)

> **SEK · VUR · ATLA · TUT**
>
> **Sek** — Zıpla. Koşarak zıplarsan daha uzağa gidersin. · *Jump. A running jump goes farther.*
>
> **Vur** — Dedenin fener sırığıyla vur. Bir fenerin ağzına vurursan iki alev buluşur.
> *Strike with grandfather's pole. Strike a lamp's port and two flames meet.*
>
> **Havada aşağı + Vur** — parlak demire çakarsın, sıçrarsın. Son anda çakarsan daha yükseğe.
> *In the air, down + strike: plant on bright iron and spring off it. At the last moment, higher.*
>
> **Koşarken aşağı + Vur** — sırığa dayanıp atlarsın. · *Running, down + strike: vault.*
>
> **Kapa** (LB / F) — sırığın başlığı kapanır, alevi söner. · *Cap: the pole's flame is out.*
>
> **Alevler buluşunca** · *When flames meet*
> Yanan sırık, sönük fener → fener **senin saatini** alır. · Kapalı sırık, yanan fener → sen **onun
> saatini** alırsın. · İkisi de yanıyorsa → **daha yeni yakılan verir**; veren önce parlar. · Dedenin feneri
> kimseden almaz.
> *Lit pole, dark lamp: the lamp takes your hour. Capped pole, lit lamp: you take its hour. Both lit: the
> more recently kindled gives; the giver blooms first. Grandfather's lantern takes from no one.*
>
> **Tek nefes** — Ayakların yerden kesildiği andan durana kadar bir nefestir. Durunca sokak cevap verir.
> *From the moment your feet leave the ground until you stop is one breath. When you stop, the street
> answers.*
>
> **Akşam** — Karaltılar ateşe çekilir. Sahibinin sabah saatini taşıyan sırıkla vur: üstündeki gece dökülür.
> Yanlış saat içinden geçer. Kendi sabah ışığı onu yatıştırır.
> *Karaltılar are drawn to fire. Strike with the pole carrying its owner's morning hour and the night falls
> off it. A wrong hour passes through. Its own morning light calms it.*
>
> **Yuva** — Yanan sırığı demir halkaya dik, tut: ışığın orada kalır. Bırakınca her şey yetişir.
> *Socket: plant the lit pole in an iron ring and hold: your light stays there. Let go and everything
> catches up.*
>
> Lale düşmez, ölmez. Ateşini kaybedersen yanan bir alevden yeniden al. Parlak, aşınmış demir vurulabilir.
> *Lale does not fall to harm or die. If you lose your fire, take it again from a burning flame. Bright,
> worn iron can be struck.*
