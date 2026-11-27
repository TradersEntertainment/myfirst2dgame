# Research digest: the feel of 2D / 2.5D movement

Research scout report for the action layer, 2026-11-27. Topic: what makes running and jumping a pleasure,
and what that means for **Lale**: a grown woman in a coat, 1.66 m tall, on a rail, filmed by a perspective
camera 21 m away (TECH_SPEC §8: about 117 px per metre at 1080p, so Lale stands about 194 px tall) and
simulated by a deterministic core at **120 fixed steps per second**.

How to read this file:
- **[S]** means the number comes straight from a source (link given). **[D]** means it is derived by me from
  sourced numbers (the arithmetic is shown). **[P]** means it is my proposal for Sunturn, a starting value
  to tune, not a fact.
- Times are given in seconds and in **core steps (1 step = 1/120 s = 8.33 ms)**. "Frames" in sources are
  60 fps frames unless stated (1 frame at 60 = 2 steps).
- Where I could not reach a primary source I say so. Two well-known primary talks (Kyle Pittman's GDC 2016
  "Building a Better Jump", Squirrel Eiserloh's GDC 2016 "Juicing Your Cameras With Math") are behind the
  GDC Vault login or video only; I use public implementations that state they follow them and mark that.

---

## 0. The ten things that matter most (short version)

1. **Design the jump from height and time, not from physics.** Pick apex height `h` and time-to-apex `t`;
   then `g = 2h/t²` and `v0 = 2h/t`. Use a **larger gravity on the way down** (1.5-2x). Psychonauts 2 uses
   four phases with gravity multipliers 1.45 / 0.26 / 0.26 / 1.50. ([Double Fine][raz], [gist][gist])
2. **Forgiveness is invisible and mandatory:** coyote time (Celeste 0.10 s, Limbo 0.08 s, Raz 0.20 s,
   Venturelli: at least 0.05 s, 0.13 s "feels great"), jump buffer (Mario 1-2 frames, Braid 0.23 s),
   corner correction (Celeste nudges up to 4 px). ([Celeste source][cel], [DiGRA][digra], [Venturelli I][v1])
3. **Variable jump height**: holding jump sustains take-off speed (Celeste, up to 0.2 s) or adds an upward
   force (Mario); releasing cuts the rise (Meat Boy zeroes it; Limbo applies drag). Always keep a minimum
   jump duration (Meat Boy 0.1 s, Raz 0.05 s). ([DiGRA][digra], [cel])
4. **Apex hang**: Celeste halves gravity while |vy| < 40 px/s and jump is held, a 0.5x band around the top
   of the arc. ([cel], [Thorson][maddy])
5. **Fast in, fast out on the ground**: 0-to-max in 60-100 ms is "responsive", 500 ms is "floaty";
   stopping in 0.5 s from full speed is usually too long. Turning needs an *extra* acceleration.
   ([Venturelli II][v2], [Limpness][limp])
6. **A grounded human is Limbo, not Meat Boy**: Limbo has ~9 m/s² gravity, a 0.06-0.2 s start/stop, a
   take-off velocity that grows with run-up, horizontal speed locked at take-off, and release drag. It reads
   as a real body; the cost is less air control. ([DiGRA][digra])
7. **Input beats animation.** Animation that blocks input is the classic cause of "limp/rigid" controls
   (Prince of Persia, Another World, Dark Souls). Leave the ground within one frame; hide weight in the
   landing and in secondary motion, never in anticipation before take-off. ([Limpness][limp], [Carole][carole])
8. **Hit-stop**: both parties freeze for the same time, longer for heavier hits, with a cap. Smash Ultimate:
   `(damage x 0.65 + 6)` frames, cap 30 frames; Celeste freezes 0.05 s on a dash, 0.1 s on an explosion.
   The struck object shakes during the freeze, amplitude decaying. ([SSB wiki][hitlag], [Sakurai][sakurai], [cel])
9. **Screen shake as "trauma"**: a 0-1 value that decays linearly; visible shake = trauma², sampled from
   smooth noise; translation and rotation caps. Directional shake beats random shake. ([Bevy][bevy], [cel],
   [Vlambeer][vlam])
10. **Rumble and sound are half the feel**: reserve the strongest rumble for the biggest events, scale
    landing rumble by fall speed, design haptics like audio (Returnal). Randomise pitch about ±0.1 (≈ ±1.7
    semitones) on repeated sounds; step pitch up a semitone (x1.0595) per combo link. ([Returnal][ret],
    [pitch][pitch], [Uppsala][uu])

---

## 1. Ground movement: acceleration, deceleration, turning

### What the sources say
- **Venturelli (Game Feel Tips II)** [S]: constant acceleration, per-frame friction, speed cap. Starting
  friction ≈ 25-30 % of acceleration. Ground acceleration **50-200 ms** to full speed in general; his own
  games **60-100 ms**. **500 ms is floaty.** Absolute scale matters, not just ratios: higher values feel
  "violent", lower feel soft. Tune by doubling and halving first. Transitions of 60-100 ms need no
  transition animation; over ~200 ms they want one. Jumps, dashes and knock-backs should *accelerate
  instantly*; impacts should *decelerate instantly* and let animation (squash) spread the stop.
  ([v2])
- **"Platformer controls: avoid limpness and rigidity"** [S]: stopping from full speed in **≈0.5 s is
  usually too long** (ice is the exception). When input opposes velocity, add extra acceleration:
  `speed += accel + accel * reactivityPercent`. Scale max speed and acceleration by analog stick deflection.
  Placeholder sound plus run-animation speed tied to actual speed makes a prototype feel more reactive at
  once. ([limp])
- **Celeste** [S] (source code, px and px/s, 8 px tiles, Madeline's hitbox 8 x 11 px): `MaxRun 90`,
  `RunAccel 1000`, `RunReduce 400` (used only when above max speed in the same direction), `AirMult 0.65`
  (air acceleration is 65 % of ground). [D] 0 → 90 px/s takes 0.09 s; stopping with no input uses RunAccel,
  so it also takes 0.09 s. ([cel])
- **Measured (Fasterholdt, Pichlmair, Holmgård, DiGRA 2016)** [S] — the single best comparative table found:

  | | Super Meat Boy | Super Mario Bros. 3 | Limbo |
  |---|---|---|---|
  | Max ground speed (u/s) | 18 | 6 | 0.226-2.1 (by stick deflection) |
  | Time to full speed | 0.516 s | 0.457 s | 0.06-0.2 s (fixed-duration animation transitions) |
  | Time to stop | 0.016 s (instant) | 0.457 s | 0.06-0.2 s |
  | Turn duration | 0.782 s | 0.657 s | 0.23 s |
  | Skid distance (u) | 2.157 | 0.458 | 0.118 |

  Mario's skid "lends him weight and character" and adds danger to ground movement. Limbo has *no
  acceleration force at all*: speed changes ride fixed-length animation transitions. Deadzones: Limbo
  circular 0.358, Meat Boy 0.5. Stick **blowback** (the stick overshooting centre when released) flipped the
  character in all four games tested; modern pads blow back up to 0.78. Clamp stick vectors to length 1
  (pads overshoot to 1.26). ([digra])

### For Lale [P]
- Walk ≈ 1.4 m/s, run ≈ 3.2-3.6 m/s (Limbo's boy, scaled to 1.5 m, walks 3.15 m/s [S, digra]; that is a
  brisk run for an adult). Reach run speed in **0.15-0.20 s** (18-24 steps); stop in **0.12-0.18 s**;
  turn-around 0.20-0.25 s with a short visible plant of the foot (a 0.10-0.15 m skid). This is the Limbo
  band: weighty but never late. Avoid Mario's 0.46 s stop; it would feel like a puzzle walker again.
- Implement a **turn bonus** (reactivity ≈ 50-100 %) so reversing does not crawl through zero.
- **Blowback filter**: ignore a direction reversal that appears within ~2-3 steps of the stick crossing into
  the deadzone (my proposal; the paper only names the problem). Circular deadzone 0.25-0.35, clamp to 1.
- Drive the run cycle's playback rate from actual speed (stride matching) — it is cheap and is the first
  thing that makes movement feel "connected" ([limp]).

---

## 2. The jump

### 2.1 Building it from height and time
- **Formulas** [S, gist; widely attributed to Pittman's GDC 2016 talk, whose slides I could not open]:
  `g = 2·h_max / t_apex²`, `v0 = 2·h_max / t_apex`. For a release cut: `g_fast = v0² / (2·h_min)`. For
  horizontal reach: `vx = jump_width / (2·t_apex)`. ([gist], [Pittman listing][pitt])
- **Psychonauts 2 (Raz, ≈1.25 m tall)** [S], the clearest published phase design ([raz]):

  | Phase | Gravity multiplier | Ends | Min duration if released |
  |---|---|---|---|
  | Launch (1560 cm/s up) | 1.45x | when vy nears 175 cm/s | 0.05 s |
  | Float A | 0.26x | after 0.32 s | 0.09 s |
  | Float B | 0.26x | after 0.08 s | - |
  | Fall | 1.50x | after 0.08 s, then default gravity | - |

  Plus: **standstill assist** — a jump from rest with the stick held sets horizontal speed to ≈80 % of
  max run instead of accelerating from zero. Launch / Float / Fall are three animation sequences with
  variations; anim notifies fire the launch sound, the "hup" voice and surface-dependent VFX. Rail-follow
  jumps compute the jump on a state struct and apply only its vertical offset to the rail curve (directly
  relevant to our rail). About 80 separately tuned jump assets; tuned with a MIDI controller while watching
  a jump-arc preview. ([raz])
- **Celeste** [S]: `JumpSpeed -105`, `JumpHBoost 40` (adds 40 px/s horizontally in the stick direction),
  `VarJumpTime 0.2` (while held, vertical speed is kept at take-off speed), `Gravity 900`, `MaxFall 160`,
  `FastMaxFall 240` (holding down), `HalfGravThreshold 40`. [D] Full jump ≈ 28 px (≈2.5 x her hitbox
  height, 3.5 tiles) in ≈0.36 s to apex; fall back ≈0.30 s. ([cel])
- **Measured arcs** [S]: Mario 3 gravity 75 u/s², terminal 17.25 u/s, four take-off speeds tiered by run
  speed (13.75 / 14.25 / 14.75 / 15.75 u/s), an additive upward force of 60 u/s² while held and rising
  faster than 8 u/s. Meat Boy: one take-off speed (21 u/s), gravity 41, release sets vy to 0 (instant
  brake), minimum 0.1 s hold. **Limbo: gravity ≈ 9 m/s² ("earth-like"), take-off speed linearly mapped to
  run-up (1.78-2.47 u/s), a fixed horizontal take-off speed 3.5 u/s, no horizontal control in the air,
  air friction 6 u/s², rising 9 u/s² when the stick is released, release drag 3.75 u/s² while rising;
  max jump 0.85 s, minimum 0.65 s.** The paper estimates the boy (assumed 1.5 m) jumps 0.914 m.
  ([digra])

### 2.2 Gravity up vs down; apex hang
- Mario's jump physics are often summarised as "much heavier gravity after the apex"; I could not verify the
  exact factor from a primary source (a course blog repeats "factor of three", [jccc]). Treat as folklore.
- Celeste's apex: `mult = (|vy| < 40 && jump held) ? 0.5 : 1` ([cel]). Thorson: halved gravity at the peak
  gives time to line up a landing ([maddy]).
- Raz: two low-gravity float phases (0.26x) then a short 1.5x snap down ([raz]).

### 2.3 For Lale [P]
A grown woman's jump should be **short, committed and powerful**, closer to Limbo than to Celeste:
- **Running jump**: apex 0.9 m (feet), time to apex 0.38 s → [D] `g_up = 12.5 m/s²`, `v0 = 4.74 m/s`.
  Fall gravity 1.8x = 22.4 m/s² → fall from apex 0.28 s. Air time ≈ 0.66 s (≈ 79 steps). Limbo's
  measured 0.85 s max is the upper bound; above that she reads as floating.
- **Standing jump** lower: v0 scaled by run-up (Limbo's linear mapping; Mario's tiers) so a standing hop is
  ≈ 0.45-0.55 m. Weight reads as "she needs momentum". Add Raz's standstill assist (≈ 60-80 % of run
  speed horizontally if the stick is held) so a standing jump toward a gap is not a trap.
- **Variable height**: hold sustains rise up to ~0.12 s; release after a minimum 0.05 s (6 steps) switches
  to cut gravity `g_cut = v0²/(2·0.35 m) ≈ 32 m/s²` (min jump ≈ 0.35 m).
- **Apex**: a gentle band, not Celeste's: gravity x0.65 while |vy| < 0.8 m/s and jump held. [D] this adds
  ≈ 0.08 s of hang. Enough for a breath and for a strike at the top of the arc; not a mascot float.
- **Air control**: 30-45 % of ground acceleration (Celeste 65 %, Limbo 0 %). Allow braking toward zero
  and a small correction, but no full reversal mid-air. Max horizontal air speed = take-off speed.
- **Terminal fall** ≈ 9-10 m/s; **fast fall** (down held) optional.
- **Rail**: compute the arc in a 1D "along-rail + height" state and map it onto the rail curve, exactly as
  Raz's rail-follow jumps do ([raz]); depth (Z) is never player-controlled mid-air.

---

## 3. Forgiveness (the invisible help)

| Technique | Source numbers | Lale proposal (120 Hz) |
|---|---|---|
| **Coyote time** (ghost jump, "just-in-time jump") | Celeste `JumpGraceTime 0.1 s` [cel]; Limbo ≈0.08 s [digra]; Raz 0.20 s total, first 0.15 s at **25 % gravity** so the late jump starts from almost the same height [raz]; Venturelli ≥ 0.05 s, 0.13 s "feels great" [v1]; Dead Cells calls it "just in time jump" and lists 30-40 such helpers [80lv] | 0.10-0.13 s (12-16 steps) with reduced gravity (x0.3) for the first 0.08 s, so a late jump never starts visibly low |
| **Jump buffer** | Mario 1-2 frames; **Braid 0.23 s** [digra]; Celeste consumes a buffered press [cel], window not in the public file | 0.10-0.12 s (12-14 steps). Also buffer *strike* and *dash* presses during landing recovery |
| **Corner correction (head)** | Celeste tries up to **4 px** sideways when the head clips a ceiling corner (≈ a third of her height) [cel], [maddy] | Up to 0.20 m along the rail, silently |
| **Ledge pop** | Celeste dash corner correction: up to 4 px up/down onto a ledge clipped sideways [cel]; Dead Cells helps climb a narrowly missed ledge [80lv] | If the hands pass within 0.25 m below a ledge lip, auto mantle (an adult, a coat: a mantle reads better than a magic pop) |
| **Ceiling grace** | Celeste keeps var-jump if a ceiling is hit in the first 0.05 s [cel] | same |
| **Wall/edge distance** | Celeste wall jump from 2-3 px away, super wall jump ~5 px [maddy], [cel] | n/a unless walls are used |
| **Momentum storage** | Celeste adds a moving platform's speed to the jump, for a few frames after it stops [maddy] | yes for lifts, carts, the boat |
| **Re-jump on hold** | Limbo re-jumps while held, with a 0.05 s delay after landing [digra] | no: require re-press (a held button should never surprise) |

Principle from Bénard (Dead Cells): if a player jumps from one platform to another they should land unless
the jump is meant to be hard; punishing something the player could not know is unfair ([80lv]). Venturelli:
do not design for jumps from the very last pixel of an edge ([v1]).

---

## 4. Dash and momentum

- **Celeste** [S]: `DashSpeed 240` px/s (2.7x run), `DashTime 0.15 s`, then `EndDashSpeed 160`
  (x0.75 if upward), `DashCooldown 0.2 s`. Dash start: **freeze 0.05 s**, **directional shake 0.2** along
  the dash, **strong-medium rumble**. ([cel])
- Venturelli: dashes accelerate instantly ([v2]).

For Lale [P]: no superhuman dash. A **shoulder-roll / sidestep lunge**: 0.25 s, peak ≈ 2.2x run speed,
exits at run speed (carry momentum into a jump: a "roll-jump" that goes longer is a natural mastery
reward). 4-6 step freeze only if it connects with something; directional micro-shake; short low-frequency
rumble. Cooldown 0.3 s. Must cancel into jump from 0.12 s on.

---

## 5. Body, animation and "squash" for a realistic adult

### Sources
- **Input priority**: games where animation blocks input feel limp/rigid; give input priority even if it
  cuts the animation ([limp]). Critics describe Prince of Persia's rotoscoped detail as the extreme case of
  realism hurting control; "anticipation" is a principle of animation that a designer calls input lag
  ([gs-pop], [goomba]).
- **Bridge ("matrix") frames**: Bye Sweet Carole jumps to the nearest of a few pre-chosen sync frames in the
  run cycle and starts the jump from there; long blends made it feel unresponsive, hard cuts looked poor
  ([carole]).
- **Celeste squash/stretch** [S]: jump sets sprite scale (0.6, 1.4); landing lerps toward (1.6, 0.4) by
  `min(vy / FastMaxFall, 1)`; 4 dust particles on jump, **8 on landing if vy ≥ MaxFall/2**; a
  **"RunStumble"** animation after a fall of more than 50 px at speed; landing sound by surface type;
  light rumble on landing. ([cel])
- **Psychonauts 2**: jump split into Launch / Float / Fall animations with variations; sounds and surface
  VFX fired by animation events ([raz]).
- Limbo replaces acceleration with fixed-duration animation transitions (0.06-0.2 s) ([digra]); it feels
  heavy because of *how* it moves, not because it is late.
- Swink: game feel = real-time control + simulated space + polish; polish is the impression of physicality
  when animation, sound and effects agree with the motion; "metaphor" sets expectations (a running fat man
  should not move like a race car) ([swink]).

### For Lale [P]
- **No non-uniform scaling of a realistic woman.** Celeste's 0.6/1.4 stretch would read as a cartoon. Do
  the same work with the **pose**: take-off = pelvis already low for 1 step then straight leg extension
  (stretch is a long line from toe to raised arm); landing = knee bend depth proportional to
  `min(vy / v_terminal, 1)` (0.05-0.25 m pelvis drop), spine compression, head dips later than pelvis.
- **The coat is the squash and stretch.** Hem and sleeves lag by 2-4 frames, flare on take-off, slap down
  on landing, swirl on turns. Secondary motion conveys weight without delaying input.
- **Zero anticipation before take-off.** The feet leave the rail within 1 step of the press (≤ 2 steps if
  snapping to a bridge frame). Weight goes into the **landing recovery**, which any input cancels after
  3-6 steps (light land) or 12-18 steps (hard land > 1.5 m). A hard landing from > 2.5 m plays a stumble
  (Celeste's RunStumble rule) that still accepts a buffered jump.
- **Run-to-jump bridge frames** at both foot-plants (Bye Sweet Carole's method), and the jump animation
  chooses the left or right lead leg from the current phase.
- **Turn plant**: one foot planted, body leaning; reads weight in 0.2 s.
- **Lean** into acceleration (forward tilt ∝ acceleration, a few degrees), back on braking.

---

## 6. Camera (side-on 2.5D, 21 m away)

### Sources ([keren], Itay Keren, "Scroll Back")
- **Camera window**: camera moves only when the player pushes a window edge (Rastan: window about one jump
  tall; Sonic: narrow and tall).
- **Platform snapping**: camera ignores vertical motion during jumps and re-centres on landing (Super Mario
  World, Rayman). This is the single most important rule for a jump-heavy side-scroller: following the
  arc makes the world bob.
- **Position snapping**: slow re-centring inside the window (Shinobi).
- **Speed-up zones**: SMB puts a virtual point ~25 % off-centre; Metroid speeds the camera after the line.
- **Lerp / physics smoothing**: Donkey Kong Country lerps; lerp lags large fast characters. Pac-Land ramps
  camera speed 1-2-3 px/frame then damps.
- **Forward focus**: Defender keeps ≈25 % of screen width ahead; **dual forward focus** with a threshold so
  a short turn does not swing the camera (Super Mario World); Cave Story scales the shift speed with walk
  speed; **projected focus** leads by velocity (works poorly for jumps).
- **Cue focus / attractors**: an outer ring pulls focus gradually toward a point of interest, an inner ring
  locks on (Insanely Twisted Shadow Planet; Limbo uses attractors on enemies).
- **Zoom-to-fit** for bosses (Yoshi's Story, Klonoa).
- Celeste adds a fixed lead in fast states (e.g. 48 px in the dash direction; 0.2 x speed while flying),
  then lerps and clamps to bounds ([cel]).

### For Sunturn [P]
TECH_SPEC §8 already has a critically damped 0.6 s follow and 1.6 m look-ahead. Add:
1. **Vertical platform snapping**: the camera's height follows the *ground height of the last landing*, not
   Lale's arc. It follows mid-air only when she falls more than ≈1.5 m below the frame's lower third.
2. **Dual forward focus with hysteresis**: the look-ahead side switches only after ≈0.4 s or ≈1.0 m of
   travel in the new direction; the switch eases over ≈0.8 s. Look-ahead grows with speed (≈1.0 m walk,
   ≈2.0 m run, ≈2.5 m dash).
3. **Measure lag at run speed**: a 0.6 s critically damped follow at 3.5 m/s will trail by roughly a metre;
   the look-ahead must cancel it (aim: Lale within ±0.4 m of her framed spot while running).
4. **Attractors** on flames, Lokum and any opponent: an outer ring (≈6 m) blends focus up to 30 %; set
   pieces use authored shots. A pressure scene can widen the shot by 5-10 % (zoom-to-fit), never punch in.
5. **Screen shake on a perspective camera**: shake the camera's *rotation* (a few hundredths of a degree
   to ≤ 0.5°) and small translation, not the image: at 21 m, 1 cm of camera translation is ≈1.2 px, 0.1°
   of yaw is ≈4.4 px at the play plane [D: 21 m x tan 0.1° = 3.7 cm ≈ 4.3 px].

---

## 7. Hit-stop / freeze frames

- **Sakurai (Famitsu column)** [S]: attacker and victim freeze for the **same** time; stronger attacks
  freeze longer, with **a cap**; per-move modifiers (Marth's sword tip > blade); projectiles less, electric
  more. The struck character **vibrates** during the freeze — grounded side-to-side, airborne up-down —
  starting large and decaying; amplitude adjusts to camera distance; hurtboxes stay put. He limits
  hit-stop in games with many enemies because it slows play. ([sakurai])
- **Smash formulas** [S]: Melee `floor(d/3 + 3)` frames, cap 20; Brawl/Smash 4 `d·0.3846 + 5`, cap 30;
  Ultimate `d·0.65 + 6`, cap 30; electric x1.5, crouch-cancel x0.67, shield x0.67. Hitboxes stay active
  during hitlag. ([hitlag])
- **Celeste** [S]: dash 0.05 s (only when time rate > 0.25), explosion launch 0.1 s, tiny hit 0.01 s
  ([cel]).

For Lale [P] (at 120 Hz): light contact 4-6 steps (0.033-0.05 s), firm 8-10 steps, heavy finisher 12-16
steps, **cap 20 steps (0.17 s)**. Cap the *sum* of hit-stop per second so a combo never stutters (Sakurai's
many-enemies warning). The freeze must be implemented in the core as a time-scale on the *world* step,
with input still sampled and buffered during it. Shake the struck object, not only the camera.

---

## 8. Screen shake

- **Trauma model** (Eiserloh GDC 2016; via Bevy's example which says it follows the talk) [S]: trauma in
  [0,1], **decays 0.5 /s** (full trauma gone in 2 s), visible shake = trauma**²** ("shakes don't feel punchy
  when they go up linearly"), max angle 10°, max translation 20 px, noise traversed at 20 units/s.
  ([bevy], [eiserloh])
- **Directional shake** [S]: Celeste shakes along the dash direction (0.2), shakes down on a heavy landing
  (0.5) ([cel]). Vlambeer: shake slightly *opposite* to the gunfire, i.e. kick, not wobble ([vlam]).
- Vlambeer's talk demonstrates ~30 small tweaks (bigger effects, permanence, slow motion) ([vlam]).

For an adult cinematic game [P]: keep the trauma model but scale it down hard: max rotation 0.5°,
max translation 0.05 m (≈6 px), decay 1.5-2 /s, exponent 2-3. Use **directional kicks** (one or two
cycles,
≤ 0.12 s) for strikes and landings; reserve real shake for set-piece events (a bell falls, a bridge goes).
Noise must be deterministic (seeded value noise in the core) so replays and `st_sim` match. Provide an
accessibility slider (0-100 %).

---

## 9. Rumble (controller haptics)

- **Unreal** [S]: Force Feedback Effect assets have channels driving any of four motors (left/right large
  and small), each with an intensity curve; duration = last key; looping; world-placed components with
  attenuation; per-device overrides; DualSense audio-based haptics experimental. ([ue-ff])
- **Celeste** [S]: dash = strong/medium, climb grab = medium/short, dream-block travel = light/medium,
  landing = light ([cel]).
- **Returnal (Housemarque)** [S]: the actuator behaves like a speaker, so audio design principles apply;
  procedurally synthesised rain pulses; one small tap per pickup; dashes weighted to the matching side;
  **harder landings rumble stronger**; distinct pulses as learned cues (weapon ready); a moderate baseline
  so peaks surprise — "reserve power for when it was needed". ([ret])
- Insomniac: audio first, haptics built around it ([gr-ds]).

For Lale [P]: the low-frequency (large) motor for body weight (landing ∝ fall speed, 60-120 ms), the
high-frequency (small) motor for texture (footsteps on stone ≈ 15-25 ms ticks at 10-15 % strength, the
crackle of a flame taking, a strike connecting at 40-80 ms). Pan left/right by screen direction.
**Combo escalation**: each link a little sharper, the finisher the only full-strength pulse. Never
continuous rumble in quiet scenes; a held flame can have a faint heartbeat-like pulse, which also serves the
story. Rumble is decided by the core as audio-like commands (it already owns audio decisions) and played
by the shell; toggle and strength slider in options.

---

## 10. Sound layering and pitch

- Pitch multiplier: x2 = one octave; one semitone = 2^(1/12) ≈ 1.0595. Random small pitch variation on
  frequent sounds (footsteps, hits); **rising pitch by semitone steps for chains**; pitch as information
  (harder impact = higher). ([pitch])
- Common practice: ±0.1 pitch (0.9-1.1, ≈ ±1.7 semitones), several variants, no immediate repeats
  (round-robin), slight volume variation; wider swings turn comic. ([uu], [violet])
- Psychonauts 2 fires launch sound, a voice "hup" and surface footsteps from animation events ([raz]);
  Celeste picks landing sounds by surface index and plays a footstep instead of a land sound for tiny
  drops ([cel]).
- Playdead published talks on the boy's sound and a "game that listens" (audio tied to gameplay, breathing
  as an example) ([playdead]).

For Lale [P]: layer each action from (1) the body (cloth rustle, breath, a small effort sound — no
shouts),
(2) the contact (shoe on stone/wood/wet), (3) the world answer (echo, a bird lifting, glass chiming).
Pitch ±0.08 on footsteps and cloth; combo links step +1 semitone each, resetting after the finisher or
after 0.8 s idle. Breath follows exertion (a run that goes on gets audible). Silence before a big jump is
also a tool (DIRECTION_V2 §2b: sound leads).

---

## 11. Dust, trails and particles

- Celeste: 4 dust particles on take-off, 8 on a landing at ≥ half max fall, a stumble on high falls
  ([cel]). Psychonauts 2: surface-dependent VFX from foot plants (dirt vs honey) ([raz]). Vlambeer:
  permanence (smoke, debris staying) makes actions feel consequential ([vlam]).

For Lale [P]: dust by surface (dust, water splash, leaves, snow) scaled by speed; a **trace of light**
rather than a cartoon speed-line for the dash (her lantern / taper flame streaks; this ties feel to the
fire rule). Footprints or displaced leaves that stay for a while (permanence) — cheap and adult.

---

## 12. Heavier, grounded adult vs bouncy mascot: what to keep, what to drop

| Keep (matters MORE for a heavy body) | Change | Drop |
|---|---|---|
| Coyote time, jump buffer, corner correction, ledge mantle (a heavy character is punished more by misses) | Apex hang: gentle (x0.65), not x0.5 | Non-uniform squash/stretch of the body |
| Faster fall than rise (1.6-2.0x) — the snap down sells mass | Air control 30-45 %, not 65-100 % | Double jump, wall-run, mid-air reversal |
| Take-off within 1 step; weight in landing and coat | Jump height tied to run-up (Limbo / Mario 3) | Long anticipation before take-off |
| Run-up affects distance; skid on turns (0.1-0.15 m) | Hit-stop capped low, shake small and directional | Big random screen shake, slow-motion for ordinary hits |
| Landing rumble ∝ fall speed; footstep texture | Look-ahead larger (camera far, body small on screen) | Following the jump arc with the camera |

On a camera 21 m away Lale is ≈194 px tall (≈18 % of frame height): **silhouette and pose read; small
gestures do not.** Jump poses must be bold in silhouette (long take-off line, tucked knee at apex, wide
landing stance); dust and coat must be big enough to read at that size. A contact shadow under her while
airborne helps judge landings in 2.5D (my suggestion; not from a source I read).

---

## 13. Numbers at 120 Hz (core steps) — quick reference [P unless marked]

| Item | Seconds | Steps |
|---|---|---|
| Coyote time | 0.10-0.13 | 12-16 |
| Jump buffer | 0.10-0.12 | 12-14 |
| Minimum jump hold | 0.05 | 6 |
| Run accel 0 → max | 0.15-0.20 | 18-24 |
| Stop from run | 0.12-0.18 | 14-22 |
| Turn-around | 0.20-0.25 | 24-30 |
| Running jump: to apex / fall | 0.38 / 0.28 | 46 / 34 |
| Landing recovery cancel (light / hard) | 0.03-0.05 / 0.10-0.15 | 3-6 / 12-18 |
| Hit-stop light / firm / heavy / cap | 0.04 / 0.075 / 0.12 / 0.17 | 5 / 9 / 14 / 20 |
| Celeste dash freeze [S] | 0.05 | 6 |
| Smash Ultimate min hitlag [S] | 6 frames = 0.1 | 12 |
| Trauma decay | 1.5-2.0 /s | — |

Jump formulas: `g_up = 2h/t²`, `v0 = 2h/t`, `g_cut = v0²/(2·h_min)`, `h = v0²/(2g)`.

---

## 14. Neighbours (learn from, do not copy)

- **Celeste** — precision mountain climber; dash refills, wall climb with stamina. Learn the forgiveness
  list and the numbers; stay clear of the dash-in-eight-directions-with-refill core, wall-climb stamina and
  its strawberry collectibles.
- **Limbo / Inside** (Playdead) — the closest body: slow, earthly gravity, no air control, momentum from
  run-up, silent world. Learn the weight; stay clear of trial-and-error deaths, the lone boy in silhouette,
  the monochrome / desaturated dread.
- **Super Mario Bros. 3** — speed-tiered jump, skid. Learn run-up → height; stay clear of stomping enemies.
- **Super Meat Boy** — instant stop and instant brake. Not our body; useful as the far end of the scale.
- **Psychonauts 2** — phased jump, rail jumps, anim-event audio. Learn the tooling (arc preview, separate
  jump assets); stay clear of the cartoon float and the double jump.
- **Dead Cells** — 30-40 hidden helpers. Learn the attitude; stay clear of roguelite combat killing.
- **Returnal** — haptics as language. Learn restraint and audio-derived haptics.
- **Smash Bros.** — hit-stop doctrine. Learn freeze, victim shake, cap.
- **Vlambeer games** — maximal juice. Learn the list of tweaks; stay clear of the volume (adult tone).

---

## Sources (all read for this digest unless marked)

- [maddy]: Maddy Thorson, "Celeste & Forgiveness" — https://maddymakesgames.com/articles/celeste_and_forgiveness/index.html
- [cel]: Celeste Player.cs (official source release by the developers) — https://raw.githubusercontent.com/NoelFB/Celeste/master/Source/Player/Player.cs
- [digra]: Fasterholdt, Pichlmair, Holmgård, "You Say Jump, I Say How High? Operationalising the Game Feel of Jumping", DiGRA 2016 — https://dl.digra.org/index.php/dl/article/view/771 (PDF: https://dl.digra.org/index.php/dl/article/download/771/771)
- [raz]: Double Fine, "Behind the Code: Designing Raz's Jump" — https://www.doublefine.com/news/devin-article-raz-jump
- [gist]: jump-from-height/time formulas — https://gist.github.com/Geokureli/ad91c450a356ef4b7597641e8bae741a
- [pitt]: GDC Vault listing, Kyle Pittman, "Math for Game Programmers: Building a Better Jump" (2016; not viewed) — https://gdcvault.com/play/1023148/
- [jccc]: course blog notes on GDC16 (secondary) — https://blogs.jccc.edu/dpatter/2016/03/15
- [v1]: Mark Venturelli, "Game Feel Tips I: The Ghost Jump" — https://www.gamedeveloper.com/design/game-feel-tips-i-the-ghost-jump
- [v2]: Mark Venturelli, "Game Feel Tips II: Speed, Gravity, Friction" — https://www.gamedeveloper.com/design/game-feel-tips-ii-speed-gravity-friction
- [limp]: "Platformer controls: how to avoid limpness and rigidity feelings" — https://www.gamedeveloper.com/design/platformer-controls-how-to-avoid-limpness-and-rigidity-feelings
- [carole]: Unity blog, "Balancing animation fluidity with player inputs in Bye Sweet Carole" — https://unity.com/blog/bye-sweet-carole-animation-fluidity-player-inputs
- [swink]: Steve Swink, "Game Feel: The Secret Ingredient" — https://www.gamedeveloper.com/design/game-feel-the-secret-ingredient
- [keren]: Itay Keren, "Scroll Back: The Theory and Practice of Cameras in Side-Scrollers" — https://www.gamedeveloper.com/design/scroll-back-the-theory-and-practice-of-cameras-in-side-scrollers
- [bevy]: Bevy 2D screen shake example (states it follows Eiserloh's talk) — https://bevy.org/examples/camera/2d-screen-shake/
- [eiserloh]: GDC Vault listing, Squirrel Eiserloh, "Juicing Your Cameras With Math" (not viewed) — https://gdcvault.com/play/1023146/Math-for-Game-Programmers-Juicing
- [vlam]: Game Developer on Jan Willem Nijman, "The Art of Screenshake" — https://www.gamedeveloper.com/design/vlambeer-co-founder-shares-advice-on-building-better-action-games
- [sakurai]: Source Gaming translation of Sakurai's Famitsu column on hitstop — https://sourcegaming.info/2015/11/11/thoughts-on-hitstop-sakurais-famitsu-column-vol-490-1/
- [hitlag]: SmashWiki, Hitlag (formulas) — https://www.ssbwiki.com/Hitlag
- [ue-ff]: Epic, Force Feedback in Unreal Engine — https://dev.epicgames.com/documentation/en-us/unreal-engine/force-feedback-in-unreal-engine
- [ret]: PlayStation Blog, "How Housemarque created Returnal's immersive DualSense controller effects" — https://blog.playstation.com/2021/05/13/how-housemarque-created-returnals-immersive-dualsense-controller-effects/
- [gr-ds]: search summary of Insomniac's process (secondary, not opened) — https://mobilesyrup.com/2023/10/19/insomniac-games-marvels-spiderman-2-ps5-tech-interview
- [pitch]: "The Power of Pitch Shifting" — https://www.gamedeveloper.com/audio/the-power-of-pitch-shifting
- [uu]: Uppsala game design blog, "Maximizing your audio budget using pitch variation" (via search summary) — https://babel.speldesign.uu.se/2018/03/01/2018-03-01-maximizing-your-audio-budget-using-pitch-variation/
- [violet]: Violet Recording, "Sound design for video games" (via search summary) — https://violetrecording.com/sound-design-for-video-games/
- [80lv]: 80.lv, "Dead Cells: hidden tricks that make the game feel fair" — https://80.lv/articles/dead-cells-hidden-tricks-that-make-the-game-feel-fair
- [killscreen]: Kill Screen on Fasterholdt's GDC 2016 jump talk — https://www.goodreads.com/author_blog_posts/10101418-meat-boy-mario-and-the-perfect-platformer-jump?tab=author
- [playdead]: Playdead, INSIDE presentations list — https://blog.playdead.com/articles/inside_presentations/inside_publications.html
- [gs-pop], [goomba]: critiques of Prince of Persia's animation vs control (search summaries) — https://the-avocado.org/2021/03/02/one-giant-leap-1989-prince-of-persia , https://goombastomp.com/prince-of-persia-animation/

### Honest gaps
- Pittman's and Eiserloh's slides were not readable here; their ideas are cited through implementations that
  name them.
- Celeste's jump-buffer length lives in its input class, which is not in the public file; the often-quoted
  0.08 s is unverified.
- Mario's "3x gravity after apex" is unverified folklore.
- I did not find a primary source on screen-space contact shadows for 2.5D jump reading, or on rumble
  millisecond values; those numbers above are proposals.
- The Limbo jump height in the paper (0.914 m) does not quite match its own table (0.529 u x 1.5 m/u ≈
  0.79 m); the order of magnitude is what matters.
