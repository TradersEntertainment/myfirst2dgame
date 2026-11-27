# Entry B — "NABIZ" · Alevin Nabzı / The Flame's Pulse

Design contest for Sunturn's action layer, 2026-11-27. Starting point: **music first**.
Status: a contest entry. The numbers marked [P] are proposals for the feel lab. Numbers from the
research digests carry their tags there ([S] sourced, [D] derived). Where I am unsure, I say so.

> **Ateş, yakıldığı saati unutmaz — ve o saatin nabzını da.**
> Fire does not forget the hour it was lit, nor that hour's pulse.

---

## 0. The pitch in three sentences

Lale runs, jumps and strikes with her grandfather's lamplighter's pole. Every brass cap, clay jar,
bell and shutter-hook she strikes sounds a note, and a run of strikes is a phrase of the chapter's
own melody, which she performs while the town slowly joins in under her.

Every flame keeps a **pulse** as well as an hour. The pulse is the tempo of its hour (night slow,
noon quick), and it starts on the beat the fire was first struck. Whatever the flame's light touches
keeps time by that pulse: it rings in that hour's mode, it bounces Lale exactly one beat high and
its machinery swings at that tempo. So kindling a lamp sets the music and the route at once.

The fun is that of an instrument. It sounds right from the first touch, because there are no wrong
notes. It gets deeper the longer you play, because rhythm makes you stronger without ever being
required, and you choose the tempo of the world by choosing which fire to bring.

---

## 1. The pleasures, and where each one comes from

| Pleasure | When it arrives | Where it comes from |
|---|---|---|
| **Touch** (the first ten seconds) | Second 3: she lands from a jump. Second 6: her pole strikes a brass lamp cap, a note rings in tune, and she is thrown up. | Snappy jump numbers. The pogo bounce is fixed and straight down. A strike is never a wrong note: the modes are pentatonic and every strike plays the *next note of a melody*, never a random pitch. Hit-stop, rumble and sound all land on the same step. |
| **Rhythm** (the first minute) | A pogo on one bell returns her to it exactly one beat later, so the second strike is on the beat on its own. | **Bounce airtime equals one pulse of the struck thing's hour** (§3.4). The game puts the player on the beat (the Hi-Fi Rush lesson), and the player soon wants to stay there. |
| **Flow** (the first set piece) | A phrase of 12 notes. Her stride lengthens, the coat flies, the town's drone and its counter-melody come in. | The phrase (*ezgi*) adds stems to the music and up to 0.8 m/s of running speed. Every move exits into running (the Pizza Tower lesson). |
| **Mastery** (hours 1–3) | Carrying a phrase across pools of different tempo. Ending it on a downbeat to make a full cadence. Lighting a row of lamps from one fire so that they breathe in unison, then riding them. | Polyrhythm between hours on one screen. Lamps take their phase from the fire that lit them. The ringing grade (§3.3). The order in which flames are touched (R2 at speed). |
| **Expression** | The melody stays the same, but **which** object she strikes chooses the register (bell high, jar middle, beam low) and **which hour** lights it chooses the mode. Two players play the same tune differently. | Material sets the register, the hour sets the mode, the player sets the timing. |
| **Surprise** | The first time she turns the sky and the valley's tempo changes, while the tortoise's little light keeps the old beat. The first time a night-lit bell throws her twice as high. | The hour rule, heard and felt. |
| **Stillness** (the counterweight) | Standing still, the same button stops striking and waits (§3.1). After a full cadence: 0.3 s with no rumble and no sound but her breath. | Rests are part of the music. The quiet is designed, not left over. |

---

## 2. What changes in the rule (MECHANIC.md), each change argued

This design does not sit beside the rule. **Take away "a flame keeps its hour" and nothing here is
left:** there would be one tempo, one mode and one bounce height everywhere, which is just a
platformer with a soundtrack. The changes below add a musical reading to the rule. None of them
changes any hour, so every puzzle of CHAPTERS_V2 stays solvable as written.

### C1 · R1.2 and R2.2: a flame also keeps a pulse phase
- **Change.** A lit flame stores its hour `h` and its **kindling step** `k` (the core step on which
  its fire was struck: by a match, through a lens, or from data for flames lit before the chapter).
  When fire passes by R2, the taker takes the giver's `h` **and its `k`**. A match or a lens starts a
  new `k`.
- **Why.** "The same fire carried on" (the gloss of R1) then means something you can see. A taper lit
  at his lantern **breathes in step with the lantern**. Two flames with the same hour but different
  fires breathe out of step. The rule gains a second tell for R2 next to the bloom: after flames
  meet, both breathe together. The director's notes ask S0 to show whether players read the bloom;
  this cue costs one integer per flame and gives a second chance to read it. Nothing in progress
  ever reads `k` (it is a toy for K7), so no validator check changes.

### C2 · R7.1: each band gets a tempo and a mode; the sky has a pulse
Tempos are chosen so that one pulse is a whole number of core steps (`7200 / BPM`).

| Band | Tempo | Steps per pulse | Mode (scale degrees from the chapter tonic) [P] | Bounce height (§3.4) |
|---|---|---|---|---|
| 0 night | 60 BPM | 120 | 1 ♭2 4 5 ♭6 (hushed, Phrygian colour) | **1.85 m** |
| 6 evening | 66.7 BPM | 108 | 1 2 ♭3 5 6 (Dorian pentatonic) | **1.48 m** |
| 1 before dawn | 72 BPM | 100 | 1 2 ♭3 5 ♭6 | **1.26 m** |
| 5 blue hour | 80 BPM | 90 | 1 ♭3 4 5 ♭7 (minor pentatonic) | **1.00 m** |
| 2 dawn | 90 BPM | 80 | 1 2 4 5 6 (suspended, open) | **0.78 m** |
| 4 sunset | 100 BPM | 72 | 1 2 4 5 ♭7 | **0.62 m** |
| 3 day | 120 BPM | 60 | 1 2 3 5 6 (major pentatonic) | **0.42 m** |

- The **sky's pulse** is the tempo of the sky band. Its phase comes from the chapter clock. Turning
  the astrolabe across a band edge changes the sky's tempo at the next bar line.
- **Where the place's clock has stopped, the sky has no pulse.** That is Saatli from the first minute
  until Lale winds the tower in F2. Under Saatli's sky every strike is a dry, unpitched knock. Only
  the light of flames sings there, and at first that means only his lantern.
- **Why.** This makes hour layer 4 (the hour voice) much stronger. It also adds a cue that needs
  neither colour nor hearing: **motes and glass breathe on their flame's pulse**, brightening by
  15 % on each beat and decaying over a third of a pulse. "The world is slower at night" is a
  stylisation in the same family as the akşam sefası closing at 02:00, and it is learnable in one look.

### C3 · new R12 "Çalgı / Instruments": struck things keep their hour's time
- 12.1 Only objects of the place that are authored `calgi` (material, register, `bounce`, `hook`) can be
  struck. **Never** a person, an animal, Lokum, his lantern, a fixed flame or glass.
- 12.2 A struck object sounds in the **mode** of its **sounding hour**: its own flame's hour if it is a
  lit flame, otherwise its local hour by R5. It keeps time to that hour's pulse and its owner's
  phase `k` (or the sky's pulse).
- 12.3 A `bounce` object throws Lale up with an **airtime of one pulse of its sounding hour** (minus
  the hit-stop, §3.4). Night-lit things throw her high; noon-lit things throw her low and quick.
  **The hour sets the height; timing never does** (timing adds at most +8 %, §3.3).
- 12.4 The grade (ringing or plain) never feeds a trigger (K7). The height from 12.3 may carry
  progress, and then it is a witness like any other: new validator **V18** checks, for every route a
  bounce opens, that a producible hour reaches it and that every other band is truly short. It uses
  the exact physics, the 0.25 m mantle and a 0.10 m margin.
- **Why.** Here the action layer *is* the rule. "Give that bell a night flame and it will lift you
  onto the roof" is a light puzzle that you solve with your feet. It is honest to R6.3 (behaviour is
  a function of local hour) and to R6.2 (Lale's body takes no hour: the bell does). The heights are
  continuous in tempo but, for progress, only two tiers are authored:
  - **high**: night, evening, before dawn;
  - **low**: sunset, day.

  Blue and dawn fall wherever V18 says they do, and a player who tries them sees the truth.

### C4 · new R13 "Yerin temposu / The pace of the place": machinery keeps its hour's tempo
- Mechanisms of the place with a cycle (swinging signs, shaduf beams, bell clappers, water-wheel
  buckets, the Orloj figures, a ferry's oars, the lighthouse lens cage) **cycle once per bar** (four
  pulses) of their local hour. A change of hour changes the tempo at the next bar line, with a
  0.6 s smoothing (R6.6). A mechanism never stops mid-cycle (in the spirit of R6.5).
- **Why.** This is opposition that exists only because of the rule. A noon-lit sign swings fast and
  the crossing is hard. Light it with an evening flame and it swings slowly. The player chooses the
  difficulty of an obstacle *by choosing a fire*, and everything else under that light changes with
  it.

### C5 · R10 and R2.1: one button that strikes in motion and waits in stillness
- **Çal** (play / strike) is the existing interact button: X on the pad, E or the left mouse button
  on the keyboard.
  - **In motion** (airborne, or grounded faster than 0.5 m/s) it **strikes on press**.
  - **In stillness** (grounded, slower than 0.5 m/s, with a flame, Lokum, an item or a door in focus)
    it behaves exactly as R10 does today: tap or hold, decided on release. That covers kindling,
    flames meeting and putting a flame out.
- R2.1 gains one way for flames to meet: a **pass-kindle**, a strike with the lit pole on a flame
  prop. It obeys R2.2 to the letter: the younger gives, a refusal by `catch_if` spits, a fixed flame
  never takes.
- **Why.** Every puzzle input of R10 is unchanged, because puzzles are solved standing.
  - **F2 is protected and charged with meaning.** His lantern is never a strike target. The button the
    thumb has pressed hard for six chapters, at the lantern and standing still, waits. Then it is
    held, with no hit-stop, no rumble and no note.
  - Taking his fire is a strike; letting it go is a rest. (The Brothers principle, in our own form.)

### C6 · kept on purpose
- **R1.5 stays whole.** Nothing goes out by itself: no wind, no rain and no timer snuffs a flame. A
  failure costs the *music* (the phrase and its stems), never the flame. A music-first design does not
  need a flame-loss threat, and the Candleman neighbour stays far away.
- **R6.2 stays whole.** Lale's ear is not an anchor. The ringing judgment uses the *struck object's*
  pulse, and her stride bonus comes from the phrase, not from any hour.
- **Hours never mix.** Each object has one sounding hour. Overlapping pools give separate
  instruments, never a blend.

### C7 · content changes this forces (small)
- **The pole.** Lale takes grandfather's pole from its hooks under the workshop eaves in P2: the first
  new verb of the game.
  - In IX1 the old lamplighter lends nothing. He shows her the gas cock with his own hook once (a
    gesture), because his knee no longer lets him climb.
  - In F1 the plane-tree lamp uses her pole (unchanged in effect).
  - GAME_BIBLE §7.2 "his long lighting pole hangs under the eaves" becomes "the empty hooks under the
    eaves".
- **Movement.** P's opening walk becomes the set piece of §7.1 (the director has already retired the
  rail for Lale).

---

## 3. Verbs, inputs and the numbers of the feel

**Gamepad (Xbox layout), keyboard and mouse.** On the keyboard, E and the left mouse button do the
same thing.

| Verb | Pad | Keyboard + mouse | Notes |
|---|---|---|---|
| Move: walk to run (analogue) | LS | A / D (run), hold Shift = walk | circular deadzone 0.3 |
| **Sıçra / Jump** (variable) | A | Space | |
| **Çal / Strike** (forward; up with ↑; dip with ↓ in the air; plant with ↓ on the ground) | X | LMB or E (+ W / S for up / down) | strikes in motion, waits in stillness (C5) |
| Hook and swing | hold X near a hook, in the air | hold LMB / E | release to launch |
| **Dinle / Listen** (hold) | B | RMB or R | stand still; pulses grow loud and visible |
| Kindle, meet, put out (R10) | X while still | E / LMB while still | unchanged |
| Lokum come / send | Y | Q | unchanged |
| Astrolabe (hold), turn, choose | LT, LS / LB RB, D-pad | Tab, A/D or wheel, W/S | unchanged |
| Book | View | J | |

### 3.1 Ground and air ([P], from research_feel §1–3, §13)
- **Walk** 1.4 m/s. **Run** 3.4 m/s; **in stride** (a phrase of depth 4 / 8 / 12, §4) 3.7 / 4.0 /
  4.2 m/s.
- From standstill to run in **22 steps** (0.18 s). Stop in **18 steps** (0.15 s).
- Turn-around in **26 steps** with a 0.12 m skid and a turn bonus of +75 % deceleration.
- Run-cycle playback follows the actual speed.
- **Jump (running):** apex 0.90 m, time to apex 0.38 s, `g_up = 12.5 m/s²`, `v0 = 4.74 m/s`, fall
  gravity 22.4 m/s², terminal fall 9.5 m/s. Air time is about 0.66 s (79 steps).
  - **Standing jump:** about 0.5 m; `v0` is scaled linearly with run-up. A standing jump with the
    stick held starts at 70 % of run speed.
  - **Variable height:** minimum hold 6 steps; on release `g_cut = 32 m/s²`, which gives a minimum
    hop of 0.35 m.
  - **Apex hang:** ×0.65 gravity while |vy| < 0.8 m/s and jump is held. No hang on bounces.
  - **Air control:** 40 % of ground acceleration. No full reversal in the air. Maximum air speed is
    the take-off speed, or the stride speed.
- **Forgiveness:**
  - Coyote time **14 steps**, with ×0.3 gravity for the first 10 of them.
  - Jump buffer **14 steps**; strike buffer **12 steps**, which also covers landing recovery and
    hit-stop.
  - Head corner correction up to 0.20 m. Ledge mantle if the hands pass within 0.25 m below a lip.
  - Landing recovery can be cancelled after 4 steps (light landing) or 14 steps (fall of 1.5 m or
    more). A fall of more than 2.5 m plays a stumble that still accepts a buffered jump.
- Feet leave the ground within **1 step** of the press, from bridge frames in the run cycle.

### 3.2 Çal: the strike ([P])
- **Contact** on step 4 after the press (33 ms). The swing has no anticipation; the weight is in the
  follow-through and in the coat.
- **Reach** (the pole is 2.1 m long):
  - forward arc from the shoulder: 1.7 m;
  - up: 1.9 m above the head;
  - **dip** (↓ in the air): a straight-down column 0.7 m wide and 1.4 m deep below the feet.
- **Recovery** 18 steps on contact, 22 on a whiff. Jump cancels at any time after contact; a new
  strike can start from step 12. Every strike exits into running.
- **Dip (pogo).** Straight down only, and it bounces only on `bounce` objects (the Shovel Knight
  lesson). It cannot be cancelled before the apex of the bounce.
  - **Magnetism:** if a bounce target lies within 0.6 m sideways under her, she is eased up to
    0.25 m toward it over the 4 contact steps.
  - Bounce height: §3.4. A plain bounce keeps 85 % of horizontal speed; a ringing bounce keeps 100 %.
- **Plant (vault).** On the ground, running at 2.5 m/s or more, ↓ + Çal: the pole is planted for
  6 steps, then she launches to an apex of 1.4 m, keeping her speed + 0.4 m/s (airtime ≈ 0.85 s).
  The ground is not an instrument, so a plant makes no note. Can be cut (§10).
- **Hook.** In the air, if a `hook` (lamp bracket, beam ring, mooring post) is within 1.2 m of the
  pole tip, holding Çal catches it.
  - The catch snaps in 4 steps. The swing is a rigid pendulum projected every step, with an authored
    length of 1.2–2.0 m. The stick pumps it at ±10 % of the swing energy per half-swing.
  - **Release** launches along the tangent at ×1.1, capped at 6 m/s. Releasing on the hook's pulse
    rings it and gives ×1.2.
- **Pass-kindle.** A strike with the **lit** pole (its hooded wick) on a flame prop is a meeting
  under R2.
  - Hit-stop 9 steps, a `fwump` tuned to the theme note, and the giving flame blooms.
  - A refusal spits: a dry "no" note, and the phrase goes on.
  - The pole's hood has reach 0 (R3), so running with fire never paints hours by accident.
- **With a taper in hand**, the pole is slung across her back: Çal in motion does nothing. A held
  taper is a held note: she walks with her free hand cupped. This is a quiet state.

### 3.3 The beat: ringing and plain (*çınlayan* / *düz*) ([P], built on NecroDancer and Hi-Fi Rush)
- Each struck object is judged against **its own** pulse (C3).
  - **Ringing:** the contact falls within **±90 ms** (±11 steps) of one of its pulses.
  - **Snap:** if the press is 0–50 ms early, contact is delayed onto the pulse by stretching the
    swing (at most 6 steps). It is never delayed more than that, so it never feels late.
- **Auto-calibration:** a leaky average of the offsets of presses that land within ±150 ms of a
  pulse shifts the player's window, capped at ±60 ms. In Options there is also a manual calibration:
  tap along to the tower clock's tick.
- **A ringing strike gives:**
  - the full, sustained note, with a soft fifth below;
  - +8 % bounce height and full horizontal speed;
  - in a phrase, double growth (§4);
  - a slightly brighter hit-stop flash.
- **A plain strike gives** the *same note*, shorter and drier, and every function. **A plain strike
  never fails and never sounds wrong.** No route, puzzle or progress ever asks for ringing.

### 3.4 Bounce height from the hour, and the hit-stop that respects it
- Bounce airtime is one pulse `T` of the sounding hour, minus the hit-stop `s`. With the jump's two
  gravities and no hang: `h = ((T − s) / 0.4941)² / 2`, where `0.4941 = 1/√12.5 + 1/√22.4`.
- With `s` = 6 steps (0.05 s), this gives the heights in the table in C2: **1.85 m** at night down to
  **0.42 m** at noon.
- So a **bounce roll** on one object (dip, bounce, dip again on landing) is on its beat **by itself**
  once the first strike is ringing. That is the "groove": the hour holds you in time.
- **Hit-stop freezes only Lale and the struck object** (Sakurai: both parties). The music clock, the
  pulses and the world go on, so the music never stutters. The bounce subtracts the freeze from its
  airtime so that it still lands on the beat.
- Hit-stop values:
  - plain strike 5 steps; ringing 7; dip 6; pass-kindle 9; ringing finisher 12;
  - **cap 20 steps per event, and at most 24 frozen steps in any second.**

### 3.5 Dinle / Listen (hold, standing)
- She tilts her head and the camera eases in 2 %. Ambience ducks by −6 dB.
- Every pulse in earshot becomes audible as its pool's *pulse voice*. Motes and glass breathe at
  ×2.5. Strikable brass in view glints on its downbeats.
- With the "information" rumble on, the high motor ticks the nearest pulse.
- This is the count-in. It teaches tempo without a word, and it is the quietest verb in the game.

---

## 4. Strike and combo: the *ezgi* (phrase)

**What can be struck, and why.** The things a lamplighter's granddaughter would tap with a
lamplighter's pole, and nothing else:
- lamp caps and brackets, bells and their crowns, shutter hooks, weathervanes;
- the end of a shaduf beam, hanging clay jars and dovecote pots;
- drying racks and timber beams;
- stretched awnings and laundry lines (soft cloth bounces, only when they are out, which depends on
  their hour!);
- the iron of a gas cock and a ship's bell.

Each is a place's own instrument. Its **material sets the register**:
- bell, brass and glass collar: high;
- clay and copper: middle;
- timber and cloth: low.

People, animals, Lokum and the fixed flames are never targets. The tone rule: *real crafts make
real sounds*. No boings, no slide whistles, no cartoon "plink".

**How a phrase starts.** On the first connected strike of a `calgi`, or on a pass-kindle.

**How it grows.**
- Each new note in the phrase adds to its **depth**:
  - a plain note adds +1;
  - a ringing note adds +2;
  - a note in a **different hour from the note before** (a *modulation*: carrying the phrase from
    one pool into another) adds +1 more.
- Striking the **same object** again adds nothing, but it still plays (the Tony Hawk rule against
  repetition). One bell can play the whole tune; the town only joins in when you travel.
- **Landing does not end a phrase.** Running between instruments is the rest.

**What it plays.** Every chapter has a **theme**: 32–64 notes written in *scale degrees*, not
pitches.
- The *n*-th note of a phrase is theme note *n*, placed in the **mode of the struck object's hour**
  and in the object's register.
- The player performs the chapter's melody: in the dawn mode by the baker's lamp, in the noon mode by
  the seamstress's. The next phrase continues the theme where the last one stopped; at its end the
  theme turns to its second half (A → B → A').
- The music director adds the place's own layers by depth:

| Depth | What joins in (one-shot samples, sequenced on the pulse by the core) |
|---|---|
| 1–3 | your notes alone, over the ambience |
| 4–7 | the place's **drone** (in IX a barrel organ's held bass; in P an oud open string) |
| 8–11 | a **counter-line** on the pulse (in IX frame-drum brushes; in X a wood block, sparse) |
| 12+ | the theme's **harmony**: the place answers each of your notes |

- When the phrase moves into another pool, the accompaniment holds one drone note through the bar,
  then re-enters at the new tempo (a pivot, never a jolt).

**How it ends.**
- The phrase ends after **two pulses of the last struck object's hour without a note**. That is
  1.0–2.0 s, so a slow hour gives a longer breath.
- It also ends on a stumble-reset.
- Nothing about it is a timer on a flame.
- **Full cadence (*tam karar*):** the last note was ringing, landed on a **downbeat** (pulse 1 of
  its hour's bar) and the depth is 4 or more. Then:
  - the accompaniment resolves to the tonic chord of that mode;
  - every lamp lit during the phrase **blooms together** and breathes in unison if it shares a fire;
  - the reserved rumble peak plays (§6);
  - **0.3 s of silence follows**: no rumble, no music, only her breath and the cloth.
- **Half cadence (*yarım karar*):** any other ending. The accompaniment comes to rest on the fifth and
  fades over one bar. It is still music, and it is not punished; it is simply unresolved.

**What it gives.**
1. **Stride:** +0.3 / +0.6 / +0.8 m/s of top run speed at depth 4 / 8 / 12. It eases off over 0.6 s
   after the cadence.
2. **The town's music:** the stems above. That is the reward a player actually feels.
3. **The lit chain:** lamps you pass-kindled breathe on together. Things in the world stay changed
   (permanence, the Vlambeer lesson, our R1.5).
4. **A line in the book:** the longest phrase of each place is written in the margin of its page, in
   Lale's pencil, as a short staff of notes. The book can play it back on the music box (it is
   expression and a souvenir, not a score). There are **no numbers, letters or pop-ups anywhere.**

**The skill ceiling.**
- Ringing every note. Cadences on downbeats.
- Bounce rolls held across tempo changes.
- **Phase-locked lamp rows:** light a row of lamps from one fire and they breathe as one, so you can
  ride the whole row on a single groove. Light them from different fires and they syncopate.
- **The relay** (R2 at speed): touching an older lamp gives it your hour; touching a younger one
  takes its hour onto your pole. The order of touches decides which hour the row ends with, and
  therefore every bounce height along it.
- Using the hour as a tempo dial for machinery (C4): an expert may *choose* the fast noon tempo for
  more notes per metre.
- Speed routes and "postcard" encores.

All of this is optional. A player who never thinks about the beat still runs, jumps, strikes, lights
lamps and hears a melody.

---

## 5. Opposition: what presses against her (nothing alive, nothing killed)

1. **The pace of the place (C4).** Swinging signs, clappers, shaduf beams, wheel buckets and the
   Orloj's turning figures move on their hour's bar.
   - Contact never hurts. It **shoves** her: 2.5 m/s away, an 8-step stagger, the phrase continues.
   - On a height, a shove can drop her to the **lower line** of the route.
   - The player can **slow an obstacle by lighting it with a slower hour**, or brave it fast.
2. **Weather on the sky's pulse.** Gusts push sideways at 6 m/s² for 0.3 s on fixed beats of a
   pattern that belongs to the place, for example XII's long–short–short, which is the lighthouse's
   own character. They are learnable, never random (the Clair Obscur and Limbo lesson). Gusts never
   snuff a flame (R1.5).
   - **Brace:** holding toward the wind halves the push.
3. **The place's schedule.** A routine closes or opens a way at its hour: a drawbridge that rises at
   the bell, shutters that close, a ferry that leaves. Hour-light can hold such a thing in its hour
   long enough to pass.
4. **Height and gaps.** Roofs, rigging, galleries, snow eaves.

**Why it is not killing:** what opposes her is time, weather and the town's own machinery, which you
*play along with*. Animals move by their hour and are never struck. There is no grief monster, no
arena, no wave, no locked door that waits for a fight.

**Failure and retry.**
- Every set piece is built in **two lines**:
  - an **upper line**, the melody: dense instruments, high hooks;
  - a **lower line**, the bass: fewer notes, plain timber and stone, slower but always onward.
- A miss usually means falling to the lower line and carrying on. **Failure is the music thinning,
  not the game stopping.**
- Into water or a real drop: a **stumble cut of 0.6 s or less** (a camera dip, a page-turn sound, no
  death pose), back to the last safe foothold. The core snapshots one on every grounded step on safe
  ground.
  - The phrase ends with a half cadence.
  - The flames are untouched. The music keeps its bar position (the Inside rule: no music entrance
    and no book line is ever replayed).
- After 5 resets in the same set piece, the pause menu (never a pop-up) offers **"Bu geçidi atla /
  Skip this passage"**.
- The **Yardım / Assist** page has neutral options:
  - ringing window ±150 ms, or "always ringing";
  - game speed 100 → 60 %;
  - auto-dip (hold Çal to repeat bounces);
  - gusts off;
  - hit-stop off;
  - camera shake 0–10;
  - stronger visual pulse.
- **Lale never dies.** There is no counter, no life bar, no lost flame.

---

## 6. Feedback: rumble, hit-stop, shake, sound

Two motors are the baseline: **L** is weight (the low-frequency motor) and **H** is edge (the
high-frequency motor). Patterns are written as *strength, attack/hold/release in steps* [P] (after
research_haptics §4). **Rumble follows pitch**, as audio-derived haptics do (the Returnal principle):
low register drives L, high register drives H, and the middle register splits 50/50.

| Event | Rumble | Hit-stop | Shake | Sound |
|---|---|---|---|---|
| Footstep | none | — | — | surface, ±0.08 pitch, round-robin |
| Jump take-off | H 0.15, hold 4 | — | — | cloth and breath, no shout |
| Landing | L 0.15 + 0.55k, hold 4 + 8k, release 6; `k = clamp((v_down − 4) / 8, 0, 1)`; nothing below 4 m/s | — | downward kick 0.05° on a hard landing | contact + body |
| Plain strike | by register: 0.25, hold 4, release 2 | 5 | — | the theme note, dry |
| Ringing strike | by register: 0.35, hold 5 + L 0.15, hold 6, **from the first step of hit-stop** | 7 | kick along the strike, 0.08° | the note, sustained, fifth below |
| Phrase growth | at depth *d*: +0.04·min(*d*, 10) on the strike's pattern (a rising sequence of ticks) | — | — | the stems of §4 |
| Dip / bounce | H 0.3, hold 4, then L 0.25 + 0.03·(airtime in pulses), hold 6 | 6 | upward kick 0.1° | note + spring of the material |
| Pass-kindle (catch) | L 0.2, hold 6, then H 0.25 tick at the hand-over | 9 | — | `fwump` tuned to the note, bloom shimmer |
| Refusal (`catch_if`) | the "no" shape: H 0.35, hold 3, gap 4, H 0.2, hold 3 | 5 | — | wick spit, dry wooden tock (unpitched) |
| Hook catch / release | H 0.3, hold 5 / L 0.3, hold 8 | 4 / — | — | the hook rings on release |
| Shoved by machinery or gust | L 0.5, hold 10, release 10, no H | — | push direction 0.1° | timber creak, wind |
| **Full cadence** | **the reserved peak:** L 0.5 + 0.035·min(*d*, 10) (≤ 0.85), attack 1, hold 14, release 12; H 0.5, hold 6; **then 36 steps of forced silence** | 0 (the music lands instead) | camera breathes 3 % wider over 1 s | the resolving chord, then only breath |
| Half cadence | L 0.15 swell over 24 steps, release 36 | — | — | the fifth, fading |
| Stumble reset | L 0.3, hold 8 | — | — | page turn |
| Still press at his lantern (F2) | **nothing at all** | **none** | none | her breath, the glass, the blow |

**Mixer** (as research_haptics §4.4, run by the core):
- per motor, the maximum of the active voices (never the sum);
- priority ducking: a cadence ducks the rest to 30 % for 18 steps;
- per-source cooldowns (bounce ticks at least 6 steps apart);
- rumble envelopes advance in real time during hit-stop;
- zero on pause or loss of focus.

The shell is two `PlayDynamicForceFeedback` updates per frame. The calls are to be confirmed on the
owner's PC and recorded in `ue_api_facts.json`.

**Options** (Turkish first): Titreşim on/off, a master slider and sliders for *Darbe* (strikes),
*Hareket* (movement), *Müzik* (cadence and phrase growth) and *Dünya* (world). *Bilgi titreşimleri*
(the pulse tick while listening) is off by default.

**Keyboard and mouse players get** (these stay on for pad players too):
- **sub-bass** layered into the sound in place of the L motor: a 50–70 Hz thump of 60–120 ms;
- a crisp transient and a **1–2 frame emissive flash** on the struck thing in place of H;
- the **visible pulse**: motes and glass breathe, and brass glints on the downbeats;
- the camera breath on cadences;
- rising stems.

The beat is always seen and heard. It is never only felt.

---

## 7. Chapters

**Pacing, the sawtooth.** Each chapter has one set piece of 60–150 s that ends 1–3 minutes before the
shiver.
- Outside the set pieces, instruments are **sparse**: about one per screen-width, where life is.
- **Before every shiver the music director ducks every pulse to silence** (the shiver rule: quiet
  first, then one new sound).
- **X** is the stillest chapter: the widest windows and the slowest tempos, with precision instead
  of speed.
- **XII** has the biggest set piece.
- **F** has no opposition at all.

### 7.1 P — Saatli, 05:17. A town without a pulse.
- **What changes:** the sky has **no pulse**, because the tower clock is stopped.
  - From the bus stop to the workshop Lale only runs and jumps. There is no pole yet and nothing
    sings. Her footsteps, the fountain and a snore are the only rhythm.
  - At the workshop door she lifts **his pole** off its hooks under the eaves: the first new verb.
    The first strike of the game lands on the **door knocker inside his lantern's honey pool**, and
    it **rings, in tune**: the sunset mode at 100 BPM, in step with a lantern lit on the evening of
    his death. The oud of `mus_pro_theme` answers with one held string.
  - Then P2 as written. A walking Lokum who carries 18:47 now carries **his pulse** through a
    pulseless town: anything within his 1.2 m sings at his tempo, and the street is dry everywhere
    else.
- **Set piece: *"Duvarın Üstünden" / Over the Wall*** (about 75 s, ending about 2 minutes before P2's
  shiver).
  - The shortcut she took as a girl: over the garden wall, along the gutters, across the bakery roof
    and down the plane tree to the workshop lane.
  - Movement only: jumps, mantles and one long run along a roof ridge. Silent except for her breath,
    the tiles and the moth around the electric lamp.
  - Her body still knows the way. At the end, the one rhythm in town comes up the lane: his lantern's
    slow breathing in its pool.
  - This teaches movement without music, and the absence teaches the rule: music lives in the light
    of flames.

### 7.2 I — Kapadokya, 05:10 → dawn. The sky has a pulse, and the kept flame keeps its own.
- **What changes:** the first sky pulse of the game.
  - 72 BPM before dawn, then 90 at dawn: the valley's tempo changes audibly when she turns the sky.
  - The I2 lesson is heard: when she turns the sky, Lokum's little pool keeps the old tempo. One
    island of a different beat sits around a tortoise.
  - I3 is unchanged as a puzzle. The windsock's island of calm also keeps **before-dawn time**:
    inside it the pennant's tie-ring and the stool's tea glass would ring at 72 while the valley plays
    at 90.
- **Set piece: *"Rüzgârdan Önce" / Before the Wind*** (about 90 s). This is I2 as action: carry
  Lokum's fire on the pole along the tuff ridge to the burner.
  - Instruments:
    - the clay pots set in the dovecote façades;
    - Avanos jars hanging at a potter's yard;
    - apricot-drying frames (low timber);
    - the brass ring bolts of the balloon's tether posts (hooks);
    - stretched balloon envelopes laid out on the field (cloth bounces).
  - The phrase ends with a **pass-kindle on the burner**: its roar *is* the cadence, and the envelope
    fills in three stages on three downbeats.
  - **The choice:**
    - before 05:45 there is calm, 72 BPM and high bounces in the dark;
    - after 05:45 there is light, 90 BPM, lower bounces, and gusts on beats 2 and 4 of every other
      bar.
  - The player learns, with her feet, that the hour sets the tempo, the height and the wind.

### 7.3 IX — Prag, the bridge, and the Street of Four Hours
- **Set piece: *"Fenerci'nin Turu" / The Lamplighter's Round*** (IX1, about 100 s; the
  sixty-second walkthrough is §8).
  - Five gas lamps on the bridge, with saints' brackets as hooks.
  - Wind off the river on the sky's blue-hour pulse.
  - The clock valves still refuse any fire struck before 19:30 (the flame remembers).
  - Lit from one pole, the five lamps breathe as one.
- **The Street of Four Hours (IX2), what changes.** The puzzle is exactly as written. The music is
  new.
  - Each lamp Lale lights starts that house's **routine as a rhythm part, at its own tempo**:
    - house 70, the baker: dawn, 90 BPM, dough slapped on the trough on the pulse;
    - house 76, the seamstress: day, 120 BPM, the treadle of her machine;
    - house 82, the clockmaker: evening, 66.7 BPM, a spoon against a tea glass, his clocks;
    - house 88, the puppeteer: the real blue hour, 80 BPM, a music box.
  - As she solves it, the street builds a **polyrhythm that never meets**: four neighbours, four
    tempos, out of step for sixty years. That is loneliness in company, played.
  - The laundry lines are cloth bounces only where their hour hangs the laundry out (day, at 76).
    The window-box sills and sign brackets are instruments.
  - **The shiver:** the fourth lamp catches and for one bar all four parts sound together, out of
    step. Then **each of them stops**: the dough, the treadle, the spoon, the music box, because
    each person has looked up from their work and seen the others. Silence (the director ducks every
    pulse). Then the one new sound: the basket's squeak on its line.
  - The music the player built is ended by the people, not by the player. Afterwards the four parts
    resume, softly and still apart, and the street stays playable.

### 7.4 The rest, in one line each
- **IV Nil:** *"Su Çarkı" / The Water Wheel* before IV2.
  - The water-wheel buckets turn on the noon bar (120 BPM) and are fast to ride.
  - Settling a Dawn Lokum by the wheel slows it to 90: a choice of tempo.
  - Reed bundles are the low register, palm boles the middle, the shaduf beam ends the high.
- **X Japonya:** *"Kar Saçakları" / The Snow Eaves*.
  - Slow, exact bounce rolls on lantern roofs at 66.7 BPM. Each ringing dip knocks the snow off an
    eave, and the snow stays fallen.
  - In Lokum's kept light the incense chime's **counter stands still** (R6.7), and so does the pulse
    of that tray: the one place in the game where the beat itself stops. This is X's idea, heard.
- **XII Kuzey:** *"Fırtına Merdiveni" / The Storm Stair*, the biggest set piece (about 150 s).
  - The outer gallery and ladder to the iced-shut lamp room.
  - Gusts in long–short–short, the light's own character. Midnight bounces of 1.85 m off the brass
    storm lamps lit from Signe's 20:00 fire (blue, 1.00 m), so the order of touches matters.
- **F:** no opposition until the lantern.
  - The five corners each pulse at their own hour, with his lantern as a sixth.
  - **After she winds the clock, the sky of Saatli has a pulse for the first time** (60 BPM, the
    tower tick) and every instrument in town rings under the open sky.
  - The movement release is a musical release. The *same* moves, unburdened, in her own time. It
    must be tested so that it does not read as a reward for the death.

---

## 8. Sixty seconds: IX1, the bridge, 19:50, blue hour

Setup: the sky is turned to 19:50 (blue band, sky pulse 80 BPM, one pulse = 0.75 s). Standing at
Lokum she taps Çal: a match, **Gök**, and he blooms blue. She taps Çal again holding the cold pole to
him: it takes 19:50 **and his beat**, and the pole's hood glows blue. Lokum goes into the pack (a
1.2 m pool, quiet). The old lamplighter sits on the parapet at the bridge head, his bad knee out
straight.

- **0:00** The bridge rises in a shallow arch: five unlit gas lamps, a saint's bracket between
  each, the river wind. **She listens (B):** the sky's pulse comes up as a soft tram-bell tick; the
  motes around the pack breathe on it. She lets go and runs.
- **0:03** At full run (3.4 m/s), a running jump to the first lamp. **Strike up into the gas cock**
  at the apex. A pass-kindle: the lamp catches with a tuned `fwump` (theme note 1, blue mode, glass
  register), hit-stop 9, L-then-H rumble. It is a plain note, slightly early.
  - **Phrase depth 1.**
- **0:05** She lands under the lamp and **dips onto the lamp cap** from the jump's fall, ringing this
  time. The cap is now a blue flame's instrument: she is thrown **1.00 m** (one 80 BPM pulse) and
  lands back on it exactly on the next beat. Second dip, on the beat by itself.
  - Notes 2 and 3; the second is a repeat, so it plays but does not grow the phrase.
  - **Depth 3.**
- **0:08** Off the top of the bounce she reaches the saint's bracket. **Hook.** The pendulum swings
  under the statue (1.6 m); the hook rings on release, on its beat. ×1.2 launch.
  - **Depth 5.** The barrel organ's drone enters, low, from the far bank.
- **0:11** Gust (beat 3, second bar): the sky's wind shoves her 0.4 m off line in the air. She holds
  toward it (brace); the coat streams. She catches the second lamp's cock with a forward air strike.
  - Pass-kindle, ringing. Lamp 2 breathes **in step with lamp 1**: same fire.
  - **Depth 7.** Stride +0.3 m/s.
- **0:15** A low stretch. A plant: she vaults the cart of a chestnut seller packing up (his stove burns
  behind an iron door: not a flame, V16), lands running and strikes two mooring-ring hooks on the
  parapet in passing (iron, low).
  - **Depth 10** (a ringing note and a plain one). The brushes of the counter-line come in.
  - The camera has looked ahead 2 m since her stride grew.
- **0:21** Lamp 3 hangs out over the water. She mistimes a dip on its cap in the gust and is shoved
  off the parapet: she falls to the **lower line**, the stone walk under the arches. No reset. Her
  phrase breathes: two pulses (1.5 s) to find a note.
  - **0:22.2** She strikes the iron ring of a moored skiff under the arch: low register, plain. The
    phrase holds (depth 11).
- **0:25** The lower line climbs back by steps. She jumps, **up-strikes lamp 3 from below**:
  pass-kindle, ringing.
  - **Depth 13.** The place answers each of her notes now: the organ plays the harmony of the theme's
    B half.
- **0:30** Lamp 4. On the run she pogos on it twice for height (1.00 m each, two beats). On the
  second bounce she hooks the last saint's bracket, swings, and releases on the beat.
  - The rumble ticks have been rising since the first note; the stride is at +0.8 m/s, the coat
    flat behind her, her breath audible.
- **0:36** Lamp 5 at the bridge's far end, under the tower gate. She arrives early. **She waits:**
  two running steps of nothing, one beat of rest. Then she strikes it on **pulse 1 of the bar**.
  Ringing, a downbeat, depth 15: **full cadence.**
- **0:37** The organ resolves to the tonic of the blue mode. **All five lamps bloom together**, and
  because one fire lit them, they breathe as one down the length of the bridge. The reserved rumble
  peak: a long low swell and one clean high edge. The camera breathes 3 % wider.
  - Then **0.3 s of nothing:** no rumble and no music. The river.
- **0:39** She slows to a walk by herself: the stride eases off. In the lamplight the carved house
  signs over the far bank show the door code (the IX1 lock, unchanged).
- **0:42** At the bridge head, far behind, the old lamplighter lifts his cap to the row of lamps, not
  to her. His one gesture.
- **0:45–1:00** Quiet. The barrel organ is gone. She walks into the old town, Lokum's pack creaking,
  the lamps' slow 80 BPM breath behind her and getting quieter. Up the lane, faint and out of step
  with each other, come a dough trough and a treadle: the Street of Four Hours, two minutes before
  its shiver.

What the player has felt in that minute:
- **Touch:** the first strike and the bounce.
- **Rhythm:** the self-sustaining dip.
- **Flow:** depth 15, stride.
- **Surprise:** the lamps breathing as one.
- **Mastery:** waiting for the downbeat.
- **Failure:** the drop to the arches, which cost nothing but a few notes.

The puzzle (valves remember) and the rule (one fire, one hour, one pulse) are inside the same motion.

---

## 9. Story and tone: why this belongs in an adult story about grief and time

- **A muvakkit's granddaughter keeps time.** Grandfather set a town's clocks by its sun. This game
  makes keeping time a physical skill in Lale's body. She is good at it, and it irritates her that
  she is, as GAME_BIBLE §3 already says. In every chapter she literally plays to *someone else's
  hour*: his, the pilot's dawn, the clockmaker's bedtime. **She keeps every time but her own.**
- **The arc is musical.** Each stage lands as an event:
  - **P:** the town has no pulse; the only beat in Saatli is his dead evening's, and the tortoise
    carries it.
  - **X:** in a kept light even the beat stops. She learns to stop time, and the silence is the
    lesson.
  - **XII:** the light's character, long–short–short, is the rhythm she climbs to: the rhythm he
    failed to keep.
  - **F:** she puts out his evening and its pulse ends. Then **her own hands give the town a pulse**:
    forty-two clicks of the winding crank, then the tick, and for the first time every instrument in
    Saatli rings under the open sky.

  The opening line is about him winding the clock; the closing line, *"Bu sabah ben kurdum"* (I
  wound it this morning), is about her.
- **Where the shiver comes from.** The shiver comes from rhythm ending.
  - In IX the people stop their routines because they have seen each other.
  - In F the strike button, pressed hard for six chapters, gives no note, no hit-stop and no rumble
    at his lantern. It waits, and then it is held.

  Music is the art of time: the player feels time in the hand all game, so its absence in those two
  moments is physical. Nothing is explained, and no sting plays (DIRECTION_V2 §2b).
- **Adult, not childish:**
  - real materials and crafts sounding as themselves;
  - modes, not jingles;
  - no points, letters, cheers or celebratory sounds;
  - restraint in density;
  - a 0.3 s silence after the biggest moment;
  - nothing living struck.

  The joy is that of a musician, not of a mascot.
- **The quiet survives because rests are written into the music:**
  - stillness turns the button into the gentle press;
  - *Dinle* is the quietest verb;
  - outside the set pieces instruments are sparse;
  - the director ducks everything before each shiver.

---

## 10. Cost

### 10.1 Animation clips for Lale (skinned, all with secondary motion of coat, braid, scarf and satchel)

| Group | Clips | Count |
|---|---|---|
| Locomotion | idle, walk, run (one cycle with stride blend), run start (2 bridge frames), stop/skid, turn plant | 6 |
| Air | take-off (left / right lead), rise, apex, fall loop, light landing, hard landing, stumble, mantle | 9 |
| Strike | çal forward (ground), çal up (ground), çal forward (air), çal up (air), dip, dip-bounce rise (pole tucked) | 6 |
| Plant (can be cut) | plant, flight, landing | 3 |
| Hook | catch, swing (two-pose blend), release | 3 |
| Pressure | shoved (ground), shoved (air), brace walk | 3 |
| Quiet | listen idle, cadence settle (the pole's foot touches the ground, she breathes out), lift pole from the eaves (P, one-off), carrying a taper (cupped-hand additive) | 4 |
| **Total** | | **34** (31 without the plant) |

- The pass-kindle reuses the strike clips with a wrist variant.
- Lokum gets one new clip: head out of the pack.
- The pole is a rigid prop with a spring on the hood and wick.

### 10.2 New systems in the core (all portable, natively tested)
1. **Free platformer controller** in the play plane: authored 2D collision (segments and boxes,
   one-way ledges), the forgiveness timers, safe-foothold snapshots. Already decided by the director.
2. **Pulse clock:**
   - per flame `(tempo, k)`;
   - per object, its owner's pulse from the R5 result, switching on the next bar after a change of
     owner;
   - the sky's pulse;
   - fixed-point phase in steps (integer pulses by construction, C2).
3. **Strike resolver:** hitboxes, the `calgi` component, grades, snap, auto-calibration,
   pass-kindle through the existing R2 code, bounce with hit-stop compensation, hook pendulum with
   rigid projection.
4. **Phrase and music director:**
   - theme (degrees) → mode → pitch → sample id;
   - stems as one-shot samples **sequenced by the core on its own step clock**. That way everything
     shares one latency, which the auto-calibration absorbs, and `st_sim` can write a note log that
     Python renders to a WAV for listening on Linux;
   - pivots between tempos; cadence logic; ducking before a shiver.
5. **Rumble mixer:** two outputs per frame, patterns as data, sliders.
6. **Local hit-stop** (two bodies) with a per-second budget.
7. **Camera:**
   - platform snapping;
   - dual forward focus with look-ahead by speed;
   - attractors on lamps;
   - deterministic micro-kicks.
8. **Validator:**
   - **V18** bounce routes;
   - **V19**: no `calgi` on people, animals, Lokum or fixed flames;
   - lint: each set piece has an unbroken lower line, and instruments are spaced within one breath
     (≤ 2 pulses of running) on the upper line.

### 10.3 Audio and level-design load
- **Per chapter:**
  - a theme of 32–64 notes in degrees, plus three short stem patterns per band used there;
  - one tuned instrument set per material register, rendered by the existing synth pipeline (bell,
    glass, kalimba and music box already exist; clay pot, wood block, brass cap and a plucked
    string by Karplus-Strong are new);
  - one pulse voice per band.

  The composed ElevenLabs themes stay for the quiet scenes.
- **Per set piece:** 25–40 instruments, two lines, gust patterns, one or two tempo-dial machines.
  About 2–3 designer-days each. 6 set pieces in all.
- **Street of Four Hours:** four routine rhythm parts (dough, treadle, spoon, music box) as
  sequenced one-shots.

### 10.4 The first playable test of the feel (inside the white test rig)
A 40 m chalk-white corridor containing:
- run and jump at the numbers in §3.1;
- six instruments: 2 brass caps (bounce), 2 clay jars, 1 cloth line (bounce), 1 hook;
- two lamps, one test flame fixed at **night** and one at **day**, and the lit pole;
- motes that breathe on the pulse;
- a placeholder 32-note theme with three stems;
- the rumble mixer with the ten patterns of §6 and the keyboard substitutes.

**Five questions for five testers:**
1. Is it fun before second ten?
2. Do people find the beat without being told?
3. Does the night bounce versus the day bounce read as "the light changed it"?
4. Does any note ever sound wrong?
5. Does the bridge-style cadence feel earned?

---

## 11. Risks (honest)

1. **Latency and sync in Unreal** (the biggest risk).
   - Input to sound must stay under about 60 ms, or the instrument feels broken.
   - Sequencing every music event from the core keeps them in step with each other, and calibration
     absorbs a constant offset. Frame jitter (±8 ms at 60 fps) remains.
   - Unreal's Quartz clock could schedule more exactly, but **I have not verified it** and it cannot
     be tested here. It is a question for the PC helper.
2. **"The hour sets bounce height" may feel arbitrary.** The fiction is "the hour's breath", a
   stylisation. If testers do not read it, keep C1, C2 and C4 and fix the bounce height (then the
   fusion lives in sound, tempo and machinery only).
3. **Cognitive load.** Hours, pulses and phrases are a lot.
   - Pulses are mostly *felt*, never required. Progress needs only hours, as now.
   - Teach one layer per chapter: P silence versus pulse, I tempo, IV the tempo dial, IX phase and
     polyrhythm, X stillness, XII rhythm against wind.
4. **Polyrhythm may read as mess** in the Street. That is partly the point (loneliness), but mix
   carefully: pools far from Lale duck by −9 dB.
5. **Repetition over three hours.** One theme per chapter, played in seven modes and three registers
   and continued across phrases, should hold, but it needs a composer, not a generator. I am unsure
   how well a melody written in degrees survives every mode. Some modes may need hand-made variants.
6. **Tone slip toward a toy.** Musical platformers (Rayman Legends) lean comic. The material sound
   set and the density limits are the guard, and the first sound pass must be judged by the
   director.
7. **Players who cannot hear or keep rhythm.** Nothing requires rhythm. The pulse is visible. The
   assist offers "always ringing".
8. **Animation cost**: 31–34 clips, plus secondary motion. Cut the plant first.
9. **Pass-kindle at speed can rewrite puzzle lamps by accident.** Set pieces use lamps with no
   puzzle role, or lamps where the set piece *is* the puzzle (IX1, F). Elsewhere, puzzle lamps get
   `strike_kindle: false` and need a still press.
10. **Folk-music sensitivity.** The modes and instruments per culture must be checked by people who
    know them (makam colours, Japanese temple instruments, Czech street music). My modes are
    placeholders.

---

## 12. Originality: who is close, how this stands apart

| Neighbour | What it does | How Nabız differs |
|---|---|---|
| **Rayman Legends** music levels (2013) | Fixed, authored runs where jumps and punches are timed to a licensed song, usually comic covers | No fixed track. The player *composes the timing*, the hour chooses mode and tempo, and many tempos live on one screen. Adult materials, no comedy. |
| **Sound Shapes** (2012) | Collecting notes adds parts to a level's song; level design is composition | Our notes are struck from the world's own crafts, the music depends on the *hours of flames*, and nothing is collected. Missing notes costs only the phrase. |
| **Hi-Fi Rush**, **Crypt of the NecroDancer** | Beat-synced combat; snap and auto-calibration | We borrow the lessons (snap, a wide window, never fail on timing). There is no combat, no fixed BPM, and the beat belongs to each flame. |
| **Sayonara Wild Hearts** | Music-staged flow with a tiny verb set | Not on rails and not timed to a song. Tempo is a world property the player changes. |
| **Wandersong**, Sky's instruments | Singing or playing as a non-violent verb | Ours is percussion through traversal, bound to fire and hour. |
| **The Fenerci seed (Entry F)** | Pole, pogo, flame chain, notes that climb | Shares the pole and the chain. Adds the **pulse as part of the fire** (C1), bounce height from the hour, machinery tempo, the theme performed in modes, the stillness button and the silent prologue. |
| **Shovel Knight / DuckTales** pogo; **Ori**'s Bash off lanterns | Pogo and launch off objects | Straight down only on marked crafts, never off a lantern's light. The pole is planted and hooked like a real lamplighter's tool. |

**Not copied:** no character, name, level or signature move as it is. No beat bar on screen (as in
NecroDancer). No rhythm UI at all. No style letters.

**What I believe is new** (searched, not proven): a world in which **many tempos exist side by side,
each owned by a flame that keeps the pulse it was lit on, passed by contact**, so that kindling a
light sets the music, the bounce and the machinery of whatever it touches.

---

## 13. Rules card (one page the player could learn from)

> **NABIZ · Alevin Nabzı / The Flame's Pulse**
>
> **1. Ateş saatini unutmaz.** Every flame keeps the hour it was lit, and the beat it was lit on.
> Fire passed from flame to flame carries both. *Lamps lit from one fire breathe together.*
>
> **2. Her saatin bir temposu var.** Night is slow, noon is quick. Things in a flame's light keep its
> time; under the open sky they keep the sky's. *Where the clock has stopped, the sky keeps no time.*
>
> **3. Çal.** Moving or in the air, the button strikes (X, E or left mouse). Brass, clay, timber and
> cloth of the place each play the next note of the place's tune. **There are no wrong notes.**
>
> **4. Vuruş saate göre zıplatır.** Strike down onto a cap, a bell or a line and it throws you **one
> beat high**: night-lit things throw you high, noon-lit things low. *Want to reach the roof? Bring a
> slower hour.*
>
> **5. Vaktinde çalarsan çınlar.** On the beat a note rings longer, lifts you a little more and keeps
> your speed. Off the beat it still plays. Nothing ever needs the beat.
>
> **6. Ezgi.** Keep playing and the town joins in. New instruments and new hours grow the phrase;
> running between them is fine. Stop for two beats and the phrase ends. End it on the first beat of
> a bar and the lamps you lit bloom together.
>
> **7. Yerin temposu.** Signs, beams and wheels swing in their hour's time. They push, never harm.
> Light them with a slower hour to slow them.
>
> **8. Durunca beklersin.** Standing still, the same button waits: tap to kindle or pass fire, hold
> to put a flame out. *Strikes are for moving; flames are kept standing.*
>
> **9. Dinle.** Hold B (right mouse or R) to listen: every beat around you is heard and seen.
>
> **10. Düşmek bitirmez.** Miss and you fall to the lower way, or step back to your last foothold.
> Your flames stay lit. Only the music has to begin again.

---

## Sources used beyond the research digests
- Rayman Legends music levels: [Slant Magazine review](https://www.slantmagazine.com/games/rayman-legends/),
  [Game Developer, "The Musical Box"](https://gamedeveloper.com/audio/the-musical-box-27-game-music-level-design),
  [Gamereactor](https://www.gamereactor.eu/?p=16908).
- Sound Shapes: [Engadget review](https://www.engadget.com/2012/08/09/sound-shapes-review-a-live-concept-album/),
  [Kotaku](https://kotaku.com/everyday-shooters-evolution-arrives-on-ngp-as-sound-sha-5805969),
  [GameSpot review](https://www.gamespot.com/reviews/sound-shapes-review/1900-6391004/).
- Everything else: `docs/design/action/research_*.md` (feel, strike, haptics, adult-action, worldstate).
