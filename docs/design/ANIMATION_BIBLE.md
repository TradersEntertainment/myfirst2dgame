# The animation bible · Animasyon kitabı

*lale-body (Q08) part A, 2026-11-28. For every agent who poses, keys, tunes or judges a body in this game. It does not
repeat what is binding elsewhere; it says how those rules become motion, and where the one list is. Owner page:
`docs/design/ANIMASYON_TR.md`. Status: **draft for the director's signature.***

Binding above this page: `DIRECTION_V2.md`, `QUALITY_BAR.md` §4 (M-1…M-12), `ACTION.md` (numbers), `character/LALE.md`
(her look and motion design), `DIRECTOR_NOTES.md` §8 (one posing path) and §14. Where this page and one of those
disagree, they win and this page is wrong.

## 1. How this game moves (the principles, in its own words)

1. **Weight without cartoon. The coat is the squash and stretch.** Her body never scales, never smears, never
   anticipates a run. What stretches is wool: the hem lags 2–4 frames, opens like a bell when she leaves the ground,
   comes down after her feet and slaps once. If a move feels weightless, the fix is in the timing of the cloth and the
   pelvis drop, never in a bigger pose.
2. **Few poses, exact timing.** A clip is three to six key poses and their frame numbers. At 194 px tall (18 % of the
   frame) a viewer reads silhouettes and spacing, not fingers. Every key pose passes LALE §3.4's silhouette tests at
   194 px and 40 px, and two keys in a row never overlap more than IoU 0.85.
3. **Input beats animation.** Her feet leave the ground on the press step; the pose reaches the new action's first key
   within 3 frames; no clip ever delays the body or locks input to finish itself. When the body and a clip disagree,
   the clip is wrong.
4. **Posture is emotion.** No face carries a feeling at game distance. Grief is the head carried a little low, the stop
   a beat too long, a hand on a door taken away without pushing. Early evenings she moves "tired / grieving"; late ones
   "freer" (M-6). Nobody names a feeling; the body shows it once and moves on.
5. **Stillness is a rule.** The sky turns only when she stands still (ACTION A13). An authored stillness (the sighting,
   a look a beat long, waiting for Lokum) is not dead time and is never filled with a fidget on a timer. Idles are
   chosen by context, never repeated twice in a row, never inside a hush.
6. **Every swing has a cause.** Hair and cloth move because she moved or because the space's one wind blew. No wind
   indoors, no jelly after a stop, nothing through her body.
7. **Hers, by hand.** Key poses as data, sampled by the core (DIRECTOR_NOTES §8). No motion capture, no engine sample
   clips, no retargets, no Animation Blueprint, no cloth simulation, no motion matching.

## 2. The one clip list

`docs/design/anim/clip_list.json` is the only list. Its guard is
`cd pipeline && python -m charmotion.clip_list_check` (today: 123 live clips — Lale 92, Lokum 16, karaltı 15 — 28 retired,
248 names read from 18 places in the binding documents and the code, **0 orphans**; townsfolk, the girl and the cat
delegated to their packages with the same fields). Each entry has: id, owner (keyed / procedural / blend / pose set /
composition), tier, layer, loop, root speed, named key poses, frames at 60 Hz, events with frames, keyed chains,
props, the body state that requests it, face of the day, gates, status, the package that builds it, sources.

How to add a clip: add the entry (with a source), run the guard, never name a clip in a design document that the list
does not have. How to retire one: move it to `retired` with a reason and its replacement. A design document that
names a new clip without the list is a failing guard, on purpose.

**Retired, with their reasons in the list:** `hop`, `cheer`, `wave` (children's-game signals, QUALITY_BAR 0b), `paint`
(the postcard is retired), `stairs_up`, `stairs_down`, `ladder` (stairs are portals with a scripted walk; no ladder in
Saatli), Lale's on-the-spot `turn` (the mirror and the turn skid), `hurry`, `carry_hurry` (one walk ↔ run blend),
`idle_hum` (a timer fidget), `kneel_kindle_lens` (the lens is retired), `ride_stand`, `ride_sit` (no ride in Saatli v1),
`basket_carry_with_pole` (QUALITY_BAR 0c: Lokum is never carried in view — this overrides LALE §11), the never-made
`pardon`, the draft's `jump`, `jump_keyed`, `run_keyed`, `strike_overhead`; Lokum's `trot`, `pack_ride`, `hop_off`,
`ride_sit`, `flame_sneeze`, `light_offer`, `crane_flicker`, `push` (DIRECTOR_NOTES 14.2: he never performs, points,
leads or helps). The replacement `st_player.h` arrays are a patch proposal in `docs/design/anim/core_requests.md` R12.

## 3. The body-state → clip contract (one language with the feel lab)

The feel lab's mannequin and Lale read the same table (`clip_list.json` → `body_contract`), keyed on `Core/st_body.h`
as it is today (BodyPhase, ArcKind, LandingClass, BodyEvent kinds) and on `st_strike`'s phases:

| Body | Clip |
|---|---|
| Grounded, \|vx\| < 0.05, no recovery | the idle set (by face of day and context) |
| Grounded, moving | `locomotion` (walk ↔ run, phase-synced; weight = clamp((\|vx\| − 1.4) / 2.2, 0, 1)) |
| 0 → run (13 steps) | `start` |
| no input, the 14-step stop with its 0.10 m skid | `stop` |
| TurnSkid, 22 steps | `turn_skid` (head 2 frames before shoulders, shoulders before pelvis; the coat swings the old way) |
| TookOff, Airborne | `air_set`: rise / apex / fall weighted by vy every step; **the take-off step already shows rise** |
| Landed Light / Hard / Roll | `land_light` (additive) / `land_hard` / `roll` (Tier 2); pelvis drop = `landing_pelvis_drop(speed)` |
| Mantle (43 steps, cancellable after 24) | `mantle_one_hand` |
| sweep 3 / 8 / 14 | `sweep` + `sweep_aim` + `pole_slide`; upper layer over locomotion when running |
| plant 2 / seek / latch → resolve | `plant_extend` → `spring_off_iron` → `air_set` |
| vault 8 / 24 / off on step 32 | `vault_run_plant` → `vault_pivot_release` → `air_set` |
| socket 30 / held / 18 | `socket_plant_in` → `socket_hold` → `socket_lift` |
| check-swing | `check_swing_gather` |
| hit-stop | the contact pose held; only the flame and its chain move (A8.2; core request R11) |
| Footstep (st_body) | gameplay only; sound, rumble and dust fire from the clip's footstep events (M-10) |

Transitions: an inertial blend of at most 3 frames into the new clip's first key, never a hold.

## 4. Timing charts (60 Hz frames; the core steps at 120 Hz)

| Clip | Keys (frame) | Holds | Spacing | Events |
|---|---|---|---|---|
| walk_evening 1.4 m/s | contact 0, down 6, pass 16, up 25, contact (mirror) 32, … 64 | none | even, slow-in to the contact | footstep_r 0, pole tap 0 (every second step), footstep_l 32 |
| run 3.6 m/s | contact 0, down 4, pass 10, up 16, contact (mirror) 21, … 42 | none | fast out of contact | footstep_r 0, footstep_l 21 |
| start | first step 0, push 4, run contact 7 | none | zero anticipation | footsteps 0, 5 |
| stop | brake 0, skid 1–7 (0.10 m), settle 18 | settle | fast in, slow out | footsteps 0, 9 |
| turn_skid | plant 0, head 1, shoulders 3, pelvis 5, out 11 | — | — | — |
| air_set | by vy: rise ≥ +1.5, apex \|vy\| < 0.8, fall ≤ −1.5 m/s | apex while the hang lasts | — | takeoff 0 |
| land_hard | contact 0, compress 3 (head 2 frames late), rise 6 | — | fast in | land 0, ferrule 1 |
| sweep | gather 0–1, contact 2 (held through the hit-stop), follow 4, recover 13 | contact | the startup never travels the flame end more than 40 mm per frame beyond the carry it starts from | whoosh 1, contact 2 |
| vault_pivot_release | plant 0 (in run_plant), vertical 6 (perfect window ± 2.5 frames), release 12 | — | — | pivot tick 6 |
| socket | plant-in 15, hold loop, lift 9 (plant-in reversed) | hold | — | ring 14 |
| the ten poses (LALE §9) | each is a key of one clip: door → `palm_on_door`, the cover → `kneel_kindle_match`, first step → `start`, vault → `vault_pivot_release`, beat → `sweep` (air), landing → `land_hard`, astrolabe → `astrolabe_turn`, flame out → `pinch_wick` / `cupped_hands_lantern`, dawn step → `sit_step_dawn`, winding → `wind_crank` | | | |

Generated timing pictures and strips of these come with part C (the evening body); the judge kit's strip tool makes them
from a dump (`python -m judge strip --dump …`).

## 5. Hair and cloth (springs worth watching)

**Method (LALE 5.0, path b):** keyed cloth for every contact that matters (landing, take-off, turn, kneel, vault,
strike, the changes) and springs for the lag on top. The tuned table is `pipeline/charmotion/specs/lale_v2.json`
(`springs`, `spring_world`); it needs the core requests R1–R8 (`docs/design/anim/core_requests.md`); on today's core it is
**not enough**.

| Chain | Designed | Stiffness · ζ · gravity · limit | Taper (k, ζ, limit) | Measured (prototype, free swing) |
|---|---|---|---|---|
| braid | 0.9 Hz pendulum about the tie, **hanging from the tie** (R13 hang 0.8, head frame) | 36 · 0.40 · 0.3 · 25° | 12, 4, 0.4 | v3: 1.023 Hz (+13.7 %), 3 half swings, 1.54° after 1 s; with contacts 0.907 Hz but 4 half swings, 3.3° (fails). v2's 0.893 Hz held the bind's "?" hook (blind round: "frozen hook", 5/5) |
| back tails | 1.4 Hz | 93.2 / 89.2 · 0.55 · 1.0 · 14° | 4, 1.6, 0.7 | 1.396 / 1.386 Hz, 2, 0.08° / 0.04° |
| fronts | 1.2 Hz; the coin hem (fl) heavier and late, 1.1 Hz | 58.9 / 40.5 · 0.55 · 1.0 / 1.3 · 14° | 4, 1.6, 0.7 | 1.191 / 1.091 Hz, 2, 0.42° / 0.81° |
| strands | 2.2 Hz, settle ≤ 3 half swings | 121.2 · 0.75 · 0.3 · 25° (12° at game distance) | 2 | 2.065 / 2.042 Hz, 3, 0.40° / 0.69° |
| astrolabe | 1.6 Hz, never turns | 105.8 · 0.45 · 1.0 · 20° (10° at game distance) | 4 | 1.608 Hz, 2, 0.12° |
| watch | 3 Hz | 505.6 · 0.6 | — | 2.99 Hz, 1 half swing; **rigid at the game camera** (no chain), a chain only in close shots |
| bag (morning) | 1.0 Hz, a thud | 20.4 · 0.55 · 0.6 · 15° | 4, 1.6 | 0.997 Hz, 2, 1.64° |

Rules: the designed frequency is the measured damped frequency of the whole chain, not `sqrt(k)/2π`. One wind field per
space, zero indoors. Primary chains (back tails, braid) are the only big arcs at the game camera; tertiary (strands,
astrolabe, watch) are near still there (LALE 5.6). The coat in the air falls in her gravity (R6): a bell at take-off
(22–30° keyed), a float at the apex (25°), never wings. The front panel rides the driving thigh (R7: 0.6 of the thigh,
capped at 50°): it drapes over a raised knee, it does not stand out from it.

## 6. Eye contact (AD-45)

**In play nothing looks into the lens.** The look-at system rejects any target within 10° of the camera axis unless the
clip is tagged `authored_glance`; a lint test proves it (core-motion-runtime). **One authored exception: Lokum, once,
at the very end** — on day 40, after the bus has gone and before he digs into the garden bed (DIRECTOR_NOTES 14.2 (4)),
he lifts his head and his eye meets the lens for one slow blink (about 0.5 s), then he turns to the bed. Not on the menu:
the untouched menu is his sleep. A reunited person may glance once at the end of their seam (AD-45), toward Lale, never
the lens. Lale never looks into the lens; close shots are authored facing screen right (LALE 5.8). *(The director picks
the Lokum moment per AD-45; this is the proposal.)*

## 7. Acting rules

- **Never** (ART_DIRECTION 8.3 "must not", LALE 1.3, animation-acting 4): mugging, winking, waving at the camera,
  bouncing, squash and stretch on a body, cartoon anticipation, "happy bounce", "look up in wonder", fidgets on a timer,
  synchronised crowds, a spinning pole, a whipping braid, a flying scarf, a lance carry, a fixed jump clip.
- **Faces by distance:** at game size head direction only; in close shots blinks every 3–6 s (100–150 ms), gaze shifts,
  breathing, a murmur jaw; no lip-sync (nobody speaks on screen).
- **Hands meet the world** within 1 cm of the grip; eyes ≥ 6 frames before the hand; props swap only on hidden frames.
- **Gesture vocabulary of Saatli** (seed list for town-acting P9, each checked by a cultural reviewer): the upward head tilt
  with raised brows for "no"; tea held by the rim; the right hand to the chest with the condolence nod ("Dostlar sağ
  olsun"); the palm laid flat (not pushed) on a door; a man's hand on another's shoulder for two beats; bread kissed and
  put to the forehead when picked up from the ground; the evening shutter pulled down with the whole arm.

## 8. Gates (M-12: before any eyes but the team's)

| Gate | What | Who signs |
|---|---|---|
| G-M1 | spec sheet: the clip's entry in the list, key poses, timing chart, events | animation lead |
| G-M2 | strip: contact sheet + silhouettes at 194 px and 40 px (judge kit strip) | animation lead (looked at) |
| G-M3 | meters: judge kit `motion` passes M-1…M-5 on the core's dump | the kit (exit 0) |
| G-M4 | blind description matches intent (≥ 4/5 by the pass rule written before the round) | director, from verbatim answers |
| G-M5 | engine parity: the same dump on her skinned mesh in the engine, silhouette IoU ≥ 0.97 | the PC round's report |

## 9. Proposed wording for ART_DIRECTION §8.3 (for the art director; stale today)

Replace the **Speed** item by:
> - **Speed**: the speeds are ACTION.md §2.3's: walk 1.4 m/s (evening; the morning walk about 1.2 m/s, heel first and
>   stopping short), run 3.6 m/s, growing to 4.5 m/s inside a breath. Every speed in between is one phase-synced
>   walk ↔ run blend, never a clip played faster. Feet never slide to fit a speed (≤ 5 mm per contact, M-1).

and in **Must not**, replace "fidget loops" by:
> fidgets on a timer or in a loop (one-shot tells chosen by context — the yawn, the seeds, the watch, the knee rub —
> are designed in LALE.md and are not fidget loops);

and add to **Must**: "the coat is the squash and stretch: hem 2–4 frames late on landing, a bell on take-off, never
wings". The 2.4 m/s and the "about 1.7 m/s" sentence go.

## 10. What is not done yet

**Status 2026-11-28 (close-out):** the first blind round of the tuned strips FAILED (5/5 "stiff / rubber / wire" for an
AFTER strip; landing AFTER chosen 0/5). v3 answers its causes (braid rest shape R13, landing hem keyed up at contact,
run bell halved, pole hidden in the strips, astrolabe R14, TEST turn and kneel clips, a gusty wind field); a re-run is
out. **M-5 is FAIL** while frame-rate parity is 3.1° / 1.87° / 1.68° (bar 1°). The astrolabe disc still sinks into the
coat in the last two frames of the run strip.

### Open body faults (part C), with the number to beat (judge kit `motion`, keyed test sequence)

| Fault (PC round 11 / judge) | Today | Bar | Clip that fixes it |
|---|---|---|---|
| pole pops shortly after the walk starts | walk-start transition contact 277.1 mm (r foot, 0.89 s); the pole rides the hand | ≤ 15 mm | `start` (ACTION 9.1) + the trail carry (`run_trail`, LALE 7): the pole is carried low behind, so the walk start has no lance to swing |
| strike wind-up arrives in 2–3 frames | pop at the clip change 405.4 mm (hand_l into strike_overhead, 6.28 s); tips 89.0 mm (braid_04) | ≤ 15 mm body, ≤ 40 mm tips | `sweep` with a held gather (≥ 4 frames at 60 Hz) and an inertial transition (M-3) |
| walk loop drift | 14.2 mm (l foot) | ≤ 5 mm | `walk` re-keyed in C |
| black glossy coat material | engine only | coat mid-tone L 0.25–0.30, roughness ≥ 0.8 | PC brief `lale_springs_pc_round.md` step 1 (experiment); the real material is the round-2 model's |

These rows are for `docs/quality/GAP_PLAN.md` (Q08); this package may not write there — the director copies them.

### Older notes


Turn and kneel have no clip on the draft, so their cloth behaviour is specified (keyed `cloth_v2_turn`, `cloth_v2_kneel`
to be authored with the clips in part C) but not shown. The wind moment shows almost no motion at game scale in either
version. Frame-rate parity within 1° is met at 60 fps only (R8). The run still carries the pole like a lance and the
strike's wind-up still snaps: both are body clips of part C.
