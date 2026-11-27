# Core delta — what to build for Işığın Saati

Status: **final, binding** (2026-11-27, after the stress tests). Rules are cited from
`MECHANIC.md` (`R…`, `K…`), puzzles from `CHAPTERS_V2.md`. Shapes follow `docs/DATA_FORMATS.md`
(strict JSON, one id namespace, rules-language expressions) and `docs/CORE_ARCHITECTURE.md`
(pure data, no chapter code, fixed step, FrameView). Nothing here needs a chapter-specific `if`.

**Amended 2026-11-27 for the action layer** (`ACTION.md`, binding): the player leaves the rail.
The movement model, its data, the strike and combo state, the feedback events, what replaces the
rail-only reachability, and the new build order are **§10**. §5 (V3, V7, V11, V19–V27), §7 and §8
are changed where marked *[action]*.

**Where things stand (honest).** `st_world.cpp`, `st_bind.cpp`, `st_rules.cpp` and
`st_validate.cpp` are stubs; reachability returns nothing and the validator says "not
implemented". `pipeline/previz/` does not exist; cozykit has three calibration meshes and a stick
rig; the shell is a probe that applies no FrameView. So every kindness claim below is a *check to
build*, and the order in §7 is: the cheap readability test first, then the real validator, then
the resolver, then chapters.

---

## 1. Data additions

### 1.1 `game.json`
```json
"lenses": [
  {"id": "dawn",      "hour": 6.083, "color": "#ffa8b8", "note": "tun_chime_glass_c6"},
  {"id": "noon",      "hour": 12.0,  "color": "#fff2b0", "note": "tun_chime_glass_d6"},
  {"id": "blue_hour", "hour": 20.0,  "color": "#7ea2ff", "note": "tun_chime_glass_e6"},
  {"id": "evening",   "hour": 22.0,  "color": "#ff5e3a", "note": "tun_chime_glass_g6"},
  {"id": "midnight",  "hour": 0.0,   "color": "#8affc8", "note": "tun_chime_glass_a6"}],
"hour_light": {
  "bands": [
    {"id": "night",   "from": 23.0, "to": 4.0,  "color": "#8affc8", "drift": "hang", "voice": "amb_hour_night"},
    {"id": "predawn", "from": 4.0,  "to": 5.75, "color": "#b4a8f0", "drift": "settle",  "voice": "amb_pro_town_hush"},
    {"id": "dawn",    "from": 5.75, "to": 8.5,  "color": "#ffa8b8", "drift": "rise",    "voice": "amb_kap_dawn_chorus"},
    {"id": "day",     "from": 8.5,  "to": 15.5, "color": "#fff2b0", "drift": "shimmer", "voice": "amb_nil_palms_insects"},
    {"id": "sunset",  "from": 15.5, "to": 19.5, "color": "#ffb347", "drift": "sideways", "voice": "amb_hour_sunset"},
    {"id": "blue",    "from": 19.5, "to": 21.0, "color": "#7ea2ff", "drift": "spiral",  "voice": "amb_prg_evening_city"},
    {"id": "evening", "from": 21.0, "to": 23.0, "color": "#ff5e3a", "drift": "sink",    "voice": "amb_hour_evening"}],
  "quiet_h": 0.25, "exit_margin": 0.3, "switch_margin": 0.25, "actor_dwell_s": 0.5,
  "here_smooth_s": 0.6, "hand_flame_point": [0.25, 1.0],
  "lokum": {"walk_reach": 1.2, "settled_reach": 3.0, "walk_y": 0.45, "settled_y": 0.55,
            "bloom_s": 0.8, "shrink_s": 0.5, "kindle_range": 2.0},
  "light": {"blend": 0.7, "max_shadowed": 3},
  "motes": {"per_m": 6.5, "min": 8, "max": 24, "size_night": 0.03, "size_day": 0.09,
            "day_lux": [4.0, 8.0], "faint": 0.3}}
```
Data changes: Dawn hour 6.0 → 6.083, Dawn colour → `#ffa8b8`, Evening colour → `#ff5e3a`. Validator:
bands tile the circle; each lens colour equals its band's; the three new loops exist in
`audio.json`.

### 1.2 Chapter `start.lokum_flame`
`false` (out) · `{"from": "sky"}` (struck at the start hour; `true` is accepted as this) ·
`{"from": {"lens": id}}` · `{"hour": h}` (tests). v1: P, I, IV, IX, F false; X, XII sky.

### 1.3 `flame` blocks (props and items)
```json
{"id": "grandpa_lantern", "asset": "sat_door_lantern", "at": [104.6, 0.0, 0.9],
 "flame": {"point": [0.0, 1.7, 0.0], "reach": 1.5, "lit": true, "hour": 18.783, "fixed": true}},
{"id": "gas_lamp_1", "asset": "prg_gas_lamp", "at": [131.0, 0.0, 0.8],
 "flame": {"reach": 2.5, "light_by": ["pole"], "catch_if": "between(kindle_hour, 19.5, 4.0)",
           "do_lit": [{"do": "set", "var": "lamp_1", "value": 1}],
           "do_refused": [{"do": "play", "sound": "sfx_cmn_wood_tock"}, {"do": "tween", "target": "gas_lamp_1_dial", "param": "pulse", "to": 1, "time": 0.6}]}},
"items": [
 {"id": "taper", "asset": "cmn_taper", "at": {"slot": "taper_tin"}, "carry": "hand",
  "consume": "return_home", "flame": {"reach": 0.8}},
 {"id": "pole", "asset": "prg_pole", "at": {"on": "lamplighter", "socket": "hand_r"},
  "carry": "both", "flame": {"reach": 0.0}}]
```
| Key | Default | Meaning |
|---|---|---|
| `point` | the `flame` socket | **gameplay** flame point, fixed offset from `at` (R3.1); sockets only draw |
| `reach` | 1.5 props, 0.8 items | pool radius (0 = carries or lights only) |
| `lit`, `hour` / `from` | false | initial state |
| `fixed`, `snuff_if` | false, false | never takes; put out only while `snuff_if` holds (R1.6; Grandpa's lantern: `lamps_ok`) |
| `light_by` | `["taper","pole","lokum"]` | who may meet it (`lokum` = companion interactable at its wick, repeatable) |
| `catch_if` | true | expression over `kindle_hour` |
| `snuff` | `"hold"` | `hold` or `never` (`never` requires `light_by` non-empty: V3) |
| `glass` | true | the shell tints the asset's `glass` slot with the band colour |
| `do_lit`, `do_refused`, `do_snuffed` | — | action lists |

Every flame carries a hidden **kindle serial** (a step counter value) used by R2.2; it is saved.
The world creates the kindle / meet / snuff interactions natively (R10); chapters never author
them. Items with `flame` replace `flammable: true` (still read as `flame: {}`); a hand flame goes
out when it leaves the hand.

### 1.4 Opting in
```json
{"id": "shop_clock_minute", "asset": "sat_clock_hand_m", "at": {"on": "shop_clock", "socket": "hub"},
 "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
 "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [1, -360]], "cycle": 1, "interp": "step", "blink": 0.15}]},
{"id": "cat_pot", "rig": "cmn_cat", "at": [108.4, 0.4, 0.6], "of_place": true, "clock": "here",
 "anchor": [108.4, 0.75, 0.6],
 "schedule": [{"from": 15.5, "to": 19.5, "at": [99.5, 0.0, 2.0], "state": "supper", "transition": "walk", "idle": ["eat", "sit"]},
              {"from": 19.5, "to": 15.5, "at": [108.4, 0.4, 0.6], "state": "on_pot", "idle": ["sleep"]}]}
```
- `of_place: true` on props, lights, emitters, audio emitters, actors; `hour_anchor` / actor
  `anchor` (people: chest height). `by: "here"` is the owner's local hour (cyclic like `hour`),
  smoothed on output; clock hands use `interp: step` with `blink` (R6.6). `clock: "here"` for
  schedules, with the dwell.
- Lint: an `of_place` owner with no change at any producible hour is useless; one a lens can reach
  must have keys for the whole circle.

### 1.5 Rooms and Lale's shade
`zones[].room: true` partitions hour-light (rooms may not overlap). `lale_shade: true` on an
`of_place` object makes Lale's box block it (never her own hand flame). General occluders are
**not** in v1.

### 1.6 Smaller generic features the chapters need
| Feature | Shape | Used by |
|---|---|---|
| segment `follow: false` | following Lokum stops at its start; a sent Lokum passes | X3 hall |
| item `consume: "return_home"` | a spent item goes back to its home slot, out | X3 taper |
| item `home_on_swap: true` | a swapped-out item returns home, not to the new item's spot | tapers, pole |
| action `reset <var> [value]` | only on non-latch integrators (V1) | X3 retry |
| action `kindle {target, from}` | `from`: `"sky"`, `{"lens"}`, a flame id, `{"hour"}` | scripts, tests |
| action `snuff {target}`, `flame_reach {target, to, time}`, `time_unlock {mode}` | | F shutters, F unlock |

### 1.7 Expressions and automatic variables
`local_hour(e)`, `hour_at(e, a, b)` (wrap-aware), `in_sky(e)`, `lit_by(e, f)` (f may be a beam
puzzle id), `lit(f)`, `flame_hour(f)` (−1 when out), `kept(f)` (lit and not quiet), `band(h)`,
`lens_hour(id)`, `here` (inside bindings/schedules), `kindle_hour` (inside `catch_if`).
Automatic: `lokum.flame`, `lokum.flame_hour`, `lokum.settled`, `<f>.lit`, `<f>.hour`,
`<beam>.<target>` (hit flags). `set lokum.flame 1/0` stays legal (= kindle from sky / snuff).

### 1.8 Counters on the sky
`integrators.<id>.per: "sky_forward"`: `value += rate · max(0, Δt_chapter)` while `while` holds;
real seconds never count, so a counter in any flame's light holds still (R6.7).

### 1.9 Beams with an hour (XII)
```json
{"id": "sweep", "kind": "beam", "plane": "xz", "plane_y": 18.0,
 "source": {"pos": [196.0, 2.0], "dir_var": "wheel_step", "dir0": 52.0, "step": 11.25, "if": "lamp_lit && rhythm.done"},
 "hour": {"from": "lighthouse_lamp", "half_width": 0.5, "spread": 0.035},
 "targets": [{"id": "boat", "pos": [236.0, 95.0], "radius": 6.0}], "max_length": 140, "color": "band"}
```
The numbers above are placeholders: the chapter builder sets `dir0`/`step` so one reachable step
points exactly at the boat (V17). Band distance is measured in the x/z plane, against segments
extended to the far edge of the target they hit; a target's light is its hit flag.

### 1.10 Hints
`{"if": "...", "target": id, "spot": paw, "hour": h | "lens": id}`. L1 crane toward the target;
L2 the hint walk (only while following; Lokum's pool off; walks back after 5 s); L3 socket pulse
or arc notch within 6 m. No preview, no `preview` clips.

### 1.11 Save
```json
"snapshot": {"lokum": {"mode": "follow", "flame": {"hour": 18.783, "serial": 412}},
             "flames": {"grandpa_lantern": {"hour": 18.783, "serial": 0, "reach": 1.5}, "lamp_70": null},
             "items": {"taper": {"where": "held", "flame": {"hour": 18.783, "serial": 410}}}}
```
Per flame: hour, serial, current reach (scripts change it). On load and checkpoint the hysteresis
memory (anchor owners, actor dwell, binding smoothing) is cleared and resolved with entry
thresholds, actors snapped; a hint walk in progress is cancelled.

### 1.12 `.sol` and soak
New commands: `select sky|<lens>`, `kindle sky|<lens>` (raise, select, E at Lokum, wait),
`meet <flame>`, `put_out <flame>`. Soak adds random raise / select / kindle / meet / put-out /
send tokens and **named trap seeds**: XII lamp lit with the 22:40 start flame; IX1 pole lit at
18:40; F Grandpa's lantern put out with Lokum and the tea house carrying his evening; X3 incense
lit by a taper carried in; P2 plain Lokum parked by Grandpa's pot.

---

## 2. The step, determinism, cost

Inside `World::step(1/120)` (CORE_ARCHITECTURE §3; new parts in bold):
1. time — raise / turn / **rim selection**; kindle, meet and put-out requests are queued as
   interactions (step 10).
2. sky. 3. gates (`open_if` on entry; may read the previous step's local hours). 4. player.
5. companion — follow / pack / sent; **settled flag, reach animation, hint-walk flag**.
6. **hour field** — sources: Lokum (unless on a hint walk), the hand flame (reach 0.8 taper,
   0 pole), lit flame props, the beam payload from the previous step. Resolve every `of_place`
   anchor (R3–R5) into `hour[i]`, `src[i]`. Recompute when `step_index % 4 == 0` or after any
   kindle, meet, put-out, settle or room change; loops in authored order, ties by index.
7. actors — `clock: here` schedules with the dwell. 8. props — tweens.
9. rules — computed values, integrators (`sky_forward` uses this step's Δt and `in_sky`),
   puzzles (beam payload kept for step 6), triggers, fibers.
10. focus and interactions — **kindle (kneel ≈ 1.4 s), flames meet (R2), put out**.
11. camera, audio director (**pool voice gains from Lale's distance**), particles, **motes**
    (per pool an `st::Rng` stream seeded by chapter seed and pool id).

Determinism: pure functions, fixed order, no hash-map iteration, seeded RNG; byte-equal dumps
across runs and across a save/load (D5).
Cost limits (validator errors above them): 24 lit flames, 400 anchors, 6 rooms. Per recompute
≈ 400 × 24 distances (≈ 10 k multiply-adds) at 30 Hz, well inside the 0.5 ms frame budget;
≤ 256 motes; fixed arrays sized at load.

---

## 3. FrameView additions (`st_frame.h`)

```cpp
enum class HourSourceKind : std::uint8_t { Lantern, Hand, Prop, Beam };

struct HourPoolView {
    std::uint32_t id;        // stable: 1 Lokum, 2 hand flame, 100 + prop index, 900 + beam index
    HourSourceKind kind;
    Vec3 center;             // the gameplay flame point (beam: segment start)
    float reach_m;           // current animated reach (beam: 0)
    float hour;              // [0, 24)
    std::uint8_t band;       // 0..6
    Color tint;              // linear band colour
    float strength;          // 0..1 fade; 0 when quiet
    float answer;            // 1 when an of_place anchor is inside, else the faint level
    Vec3 beam_b;             // kind Beam: segment end
};

struct MoteView {            // at most 256
    std::uint32_t pool;
    std::uint8_t band;       // colour and drift (one dust mesh, cmn_mote)
    Vec3 pos;
    float scale;             // size × twinkle × day blend
    float intensity;         // emissive intensity for the glow material
};
// DynamicInstance and PuppetPart gain:  Color tint; bool has_tint;   // glass slot tint
// LightView: the core sets `shadows` on at most hour_light.light.max_shadowed pool lights
```
Pool lights are ordinary `LightView`s (ids 5000 + pool id): colour `lerp(candle_warm, tint,
0.7)`, intensity from the flame (Lokum 12 cd, taper 4 cd, lamps as measured in S0),
attenuation `reach × 1.5`. Pool voices are `AudioView.loops` (ids 7000 + pool id) with a
core-computed gain, non-positional. Dump keys follow DATA_FORMATS §9 (`pools`, `motes`, `tint`).

---

## 4. Drawing it

### 4.1 Unreal shell (verified features only)
| Cue | How |
|---|---|
| state changes | existing dynamic props, puppets, particles |
| motes | one `UInstancedStaticMeshComponent` per band over a single tiny camera-facing dust mesh `cmn_mote`, each with a dynamic material instance of the existing **`M_Sunturn_Glow`** (additive, unlit, ISM-ready; `Color`, `Intensity`). By day `Intensity` is set so the scene value is at least 8–10, against sunlit ground at ≈ 2. Fallback if the material is missing: the glTF emissive (dim, present) |
| glass | `tint` → `CreateDynamicMaterialInstance` + `SetVectorParameterValue` on the `glass` slot (verified on 5.8.4 in `ApplyTint`); no mesh swaps |
| pool light | `LightView` → point light (exists); shadows only where flagged |
| hour voice | `AudioView.loops` (exists), gain from the core |
| beam (XII) | `BeamView` (exists), tinted |

Optional, fail soft: an additive ground glow (`cmn_hour_disc`, falloff ending at 0.7 × reach,
night 0.35 / day 0.15). `-SunturnSafe` draws layer 1 only. **Before S0:** fix shell risk 12
(glTF emissive renders at a scene value of ≈ 1–2 whatever its strength), or motes and lit windows
cannot carry by day.

### 4.2 Blender previz
Reads `pools`, `motes`, `lights`, `tint`; motes as small soft discs with emission in the band colour;
`--layers 1|all`. A **debug layer** writes, per anchor, its owning flame and local hour beside it:
authors need it for every chapter.

### 4.3 UI (draw list)
Rim ring (24 h, radius arc + 26 px, brass 35 %), the chapter arc as its bright segment, 12
sockets (r 9 px; owned ones in their colour), Lokum's flame glyph (`ui_flame`, band tint, hollow
when out), the selector (r 15 px) and ↑/↓ glyph, the prompt over Lokum (`ui_match` or `ui_lens`
tinted), L3 pulses, the notebook's hour legend (each lens, its colour and two small
drawings of its nature). No text is required.

### 4.4 Audio
New 20–30 s loops `amb_hour_night` (hush, far nightjar), `amb_hour_sunset` (swallows, far gulls),
`amb_hour_evening` (crickets, far tea glasses); four reused loops; five lens notes from the
existing tuned glass set. One-shots: match strike, candle catch, band shimmer, settle thump, lamp
`fwump`, taper `fwip`, refusal tock. A chapter may add a place voice to a band (X adds its temple
chime to evening pools).

---

## 5. Validator obligations (`st_validate`, M1, a hard gate before any v2 chapter is data)

| # | Proves | How |
|---|---|---|
| V1 | latches move forward (K1) | vars read by gates, progress `if`s or `complete` are latches; retry scripts and `reset` touch only non-latch values |
| V2 | local-hour results latch | triggers reading `local_hour`/`hour_at`/`in_sky`/`clock: here` states have `rearm: false` and write a latch, unless `cosmetic` |
| V3 | every player flame can be put out or rekindled (K3) | per carrier: Lokum (E / hold-E; in P the matchbox), lamps (`snuff` or a lighter in `light_by`), taper and pole (pinch); its interaction is reachable from every node reachable after it can first be lit (rail reachability with gate classes). *[action]* reachability over the **platform StandSet** (§10.5), the cap and cap-hold as the pole's and lamps' put-out |
| V4 | fixed flames never block | no progress anchor within a fixed flame's reach + 0.3 m unless the fixed hour satisfies it |
| V5 | Lokum is recallable and rekindlable | nothing disables *come*; a matchbox is owned |
| V6 | witness hours exist | per progress condition: producible hours H = arc (5 min samples) ∪ lenses owned earlier ∪ fixed flames; a witness per conjunct |
| V7 | witness placements exist | per progress anchor: the sky, a paw mark's settled pool, a lightable prop's pool, or a rail point where the hand flame point (R3.1 offsets, exactly) is within 0.8 m; same room. *[action]* "rail point" → **stand point** of the platform StandSet (grounded only: hand flames count only while grounded, R3.1); **sockets** added as deliveries (1.5 m at socket + 1.9 m) |
| V8 | conjunctions are separable | two anchors needing different hours have deliveries that do not cover both |
| V9 | lens order | witnesses use only lenses caught earlier |
| V10 | toys never decide | `lale_shade` objects absent from progress |
| V11 | rail | hour gates are entry-tested (`open_if`) only. *[action]* **portals**: one play plane per space; hour gates only on portals, entry-tested |
| V12 | rooms sane | no overlaps; light never crosses a portal |
| V13 | budget | ≤ 24 lit flames, ≤ 400 anchors, ≤ 6 rooms; per camera zone ≤ 12 local lights, ≤ 3 shadowed |
| **V14** | **canonical reset per puzzle (K4)** | a small search per puzzle: state = (band or out for each relevant flame, Lokum's place among its paw marks / following / pack, the held item, the puzzle's latches); actions = kindle (sky by band reachable on the arc, owned lenses), meet with R2.2's serial order, put out with each carrier's rights, send/call, pick up / put back, turn the sky by band; anchor coverage from V7's delivery table. Assert every witness configuration is reachable from every reachable state. Fewer than 10⁴ states per puzzle |
| **V15** | glass tells the truth | for every progress window W and band B: the producible hours in B are all inside W or all outside it (this also makes V14's band quantisation exact) |
| **V16** | the rule is never visibly false | every mesh tagged `open_flame` belongs to a flame prop |
| **V17** | beams hit | every progress beam target is hit by at least one reachable wheel step, and every progress band anchor lies in the band at that step |
| **V18** | no edge jitter | progress and teaching anchors are not within 0.2 m of any reach + margin edge of a delivery |
| *[action]* **V19** | the critical path needs no perfect grade | the route bot (§10.6) crosses every critical-path route with ordinary grades only, the base run cap, no hook tick; at most one routine fixture on it whose state comes from a lamp's hour |
| *[action]* **V20** | the walk back is short (K10) | in every karaltı space, from every stand point, a burning flame that can rekindle the pole is within 20 s of travel |
| *[action]* **V21** | ★ anchors stay quiet of iron | no strike point, socket or set-piece route within reach + 0.3 m of a ★ progress anchor, none inside a ★ puzzle's space; exemptions by name only (P2: Grandpa's lantern port) |
| *[action]* **V22** | two lines (K9) | every set piece and iron lane has an unbroken lower line on the ground to its exit |
| *[action]* **V23** | morning puzzles are agent-free | no karaltı present in a space while a progress condition there is open; karaltı state is read only by calming and reunion conditions; every karaltı space's conditions are satisfiable with every karaltı calmed, and none depends on out-racing a karaltı |
| *[action]* **V24** | Lokum's gates hold | every barrier on a Lokum-only route is ≥ 2.6 m (or a door to the ceiling) and out of mantle (0.30 m below a lip) and vault (1.85 m apex) reach |
| *[action]* **V25** | Lokum can always be reached (K11) | from every Lale-reachable foothold there is a route back to a node of Lokum's generated path (two-way reachability); a one-way drop that breaks it gets a void cut or a climb back |
| *[action]* **V26** | the living and the arcs (lint) | every scripted strike in a beat sheet lies inside its arc; no animal path within 0.5 m of a scripted strike; no strike point or hook within 1.5 m of an occupied window anchor; routine fixtures share no mesh family with a progress tell in the same space |
| *[action]* **V27** | shivers arrive in quiet | every ★ progress anchor and reunion threshold sits inside a hush volume |
| D1 | completable | `st_sim --solve`, one witness per puzzle (P2, I3, IV2, IX2, X2, X3, XII3, F1) and the F2 ending |
| D2 | robust | `--soak`: no crash, no NaN, no needed item behind a closed state gate; the named trap seeds (§1.12) followed by the `.sol` complete |
| D3 | second answers stay right | `solutions/<id>_alt.sol` per listed second answer |
| D4 | recovery | one hand-written `.sol` per ★ puzzle that starts from a canonical checkpoint after a scripted wrong setup |
| D5 | save/load | byte-equal dumps across a save and load mid-puzzle |

A full state search of the world is not built in v1; V14 is deliberately abstract.
*[action]* The action document's own numbering (old V18–V22 in the stress-tested draft) maps onto
V19–V27 above; CORE_DELTA's V18 stays "no edge jitter". D1–D4 `.sol` scripts move Lale with
`goto <stand point>` (§10.6); movement is proven separately by the route bot, so a change to
`feel.json` reruns only the route bots.

---

## 6. The readability test (the cheapest experiment that proves or kills the idea)

**Question a stranger must answer, with no text and no sound:** *what is happening here?* —
and, unprompted or after a neutral follow-up, *is part of this at another time of day, which part,
morning or evening, and what brought it there?*

### 6.1 S0 — hand-placed, no core (≈ 3 agent-days + one PC round)
The frames are **authored states**, not resolved ones; the resolver is not needed to ask the
question.
- **Blender:** one script builds "Saat Bahçesi / Hour Garden" from primitives and simple cozykit
  parts and renders stills and 6 s clips (960 × 540, 24 fps) through the game camera.
- **Unreal:** the same scenes as `probe.json` variants loaded with `-SunturnProbeFile`, extended
  with a `glows` list (camera-facing quads with `M_Sunturn_Glow`, colour and intensity) and
  per-light candela and colour; captured with `-SunturnHour`, `-SunturnShot`, a new
  `-SunturnNoHud`, a new `-SunturnShotEvery/-SunturnShotCount` for clips, exposure locked per hour.
  Risk 12 fixed first.

**Hour Garden:** four identical cottages at X = 3, 9, 15, 21 (fronts at z 3.0) along a flat path,
each with the same kit: window (lit 05:00–06:45 and 18:30–23:00), window box of sabah sefası (open
05:45–11:30), akşam sefası by the step (open 16:30–02:00), a cat (curled at night, at the door at
dawn, belly-up at noon, at her bowl at supper), frost (03:00–06:45), a laundry line at X + 1.8
(08:30–17:30), stovepipe smoke (05:15–08:00, 18:00–20:30), and a sun/moon house sign. Lokum settled
at (X, 0, 0.8) reaches his cottage only; one bracket lamp per door at (X − 0.3, 2.0, 2.4),
reach 2.8. Lale stands at x 6.

| Frame | Sky | Shows | Must read |
|---|---|---|---|
| T0d / T0n | 12:00 / 20:00 | quiet pools only | **no** difference (no false pools) |
| T1 day | 12:00 | Lokum with Dawn at cottage 2 | cottage 2 is morning |
| T2 day, inherited | 12:00 | cottage 3's lamp lit Dawn; Lokum walked away | cottage 3 is morning; the lamp brought it |
| T3 night | 20:00 | Lokum with Noon at cottage 2 | cottage 2 is midday |
| T4 night | 20:00 | three cottages at three hours | a street of hours |
| T6 **decoy** | 12:00 | cottage 2 with the same number of changes, incoherent (laundry out, window lit, cat asleep, mixed flowers) | must **not** read as "another hour" as often as T1 |
| P2 | 05:17 | the workshop door as authored (CHAPTERS_V2 P) | evening, not morning |
| IX2 | 19:00 | three Street houses lit Dawn, Noon, 21:15, the fourth at the sky | four times of day |
| Foil | 20:00 | a plain scenery lamp (quiet, no kit inside) | **not** another hour |
| X-sun | 12:00 | T1 plus a 600 cd low-angle shadowed spot from the dawn sun direction | decides whether the little sun earns a place |
| Lamp height | 20:00 | one lamp at 2.2 m and at 3.0 m, at 30, 60 and 100 cd | sets lamp height and candela |

Clips (6 s, mandatory): a taper lighting cottage 3's lamp and the hour spreading from it; Lokum
plodding in with Dawn at noon and settling; the IX2 pitch clip (one pole lighting identical
houses one after another).

### 6.2 Protocol
- At least **five testers**, at least two not known to the owner, one adult non-gamer, a child of
  8–12 if possible. Silent, 10 s per still, clips twice.
- Order: Q1 "Ne görüyorsun, ne oluyor?" → Q1b "Tuhaf bir şey var mı?" → only then Q2 "Resmin bir
  bölümü günün başka bir saatinde mi? Neresi? Sabah mı akşam mı?" → Q3 on inherited frames
  "O saati oraya ne getirdi?"
- **PASS** if: at least 3 of 5 testers name a time difference (Q1 or Q1b, before Q2) on at least
  one **day** item (T1, T2 or the Lokum clip) **and** one night item, with morning versus evening
  right; T6 gets fewer than half as many time readings as T1; T0 and the foil get none from a
  majority; at least 2 testers name the lamp or the tortoise in Q3; P2 is read as evening by at
  least 3.
- **ITERATE ONCE** if night passes and day fails: bigger day motes, a third silhouette change,
  the ground glow at day strength 0.25, or the X-sun frame's spot if it scored; new testers.
- **FAIL** after that: no chapter is rewritten as data; the director chooses between (a) hour pools
  only at night and around people by day, (b) a little sun as a day layer, (c) a new concept.
- **Pre-check (free):** a fresh vision-capable agent answers Q1–Q3 on the stills first; fix what it
  misses before showing people.

### 6.3 S5 — confirmation from the real core (later, cheap)
Once S1 exists, `st_slice` resolves the same scene from data and prints, per frame, each anchor's
owner and hour with `expect` lines; the authored S0 states must match. Then the same captures
through `-SunturnReplay`.

---

## 7. Build order

| Step | Builds | Done when |
|---|---|---|
| **S0** | §6.1 hand-placed test; risk 12 fixed | the stranger test passes, or the director decides |
| **M1** | the real validator: rail reachability with gate classes, V1–V18; data loading of §1; expressions; actions; `sky_forward`; beam `plane: xz` + hour payload; unit tests per rule number | `make -C native test` green in all configurations; **hard gate before any v2 chapter is data** |
| **S1** (parallel to M1) | `Core/st_hourlight`: the pure resolver (R3–R5, rooms, Lale's box, hysteresis, quiet, beam band) and band helpers; `HourPoolView`, `MoteView`, tints in `st_frame`; `native/tools/st_slice` | unit tests; byte-identical dumps |
| M2 | Lokum's glass slot and flame bloom curve; Lale `kneel_kindle`, `blow_lantern`, `pinch_flame`, `reach_up_lamp`; Lokum `settle_bloom`, `rise_lower`, `flame_sneeze`, `crane` | clip strips looked at |
| M3 | the hour field in the step, `clock: here` with dwell, kindle / meet / put-out interactions, serials, motes, pool lights with the shadow cap, pool voices, save fields, `.sol` and soak tokens | P2 and I3 `.sol` and `_alt.sol` pass |
| M4 | rim ring, sockets, glyph, selector, prompts, L3, journal legend | rasterised and looked at |
| Slice | P and I as data, plus **IX2's street as a stand-alone room** (the wow must be in the vertical slice); shell wiring | D1–D5 green; PC captures |
| Rest | IV, IX, X, XII, F | per chapter D1–D5 |

*[action, 2026-11-27]* **This order is amended by §10.9.** In short: M1's "rail reachability" and M3's
"player movement" on the rail are **withdrawn** (nothing of it was built beyond a stub); the feel lab
builds `st_body`, `st_strike`, `st_breath`, `st_feedback` and `st_karalti` in the core, in phases, each
gated in the owner's hands; M3 is rewritten for the free body; the validator's StandSet provider
becomes the platform one; the slice is P (with Son Tur) and the Street at night.

---

## 8. Shared assets and honest cost

Shared (≈ 1.5 days): one dust mote mesh (glow material), `cmn_hour_disc`, `cmn_taper` with a
paper collar slot, a `glass` slot on every lamp asset (one mesh each; tint, no variants), the
clips in M2, three ambience loops.
Chapter deltas, from CHAPTERS_V2: P 1.5, I 0.5, IV 1.5, IX 2.5, X 1, XII 1.5, F 1 days.
**These are deltas on a baseline that does not exist yet** (no cat set, no townsperson rig, no
previz). New characters: the neighbour (P), farmer and grandson (IV), one Prague resident rig with
three outfits (IX), the keeper (XII), the hedgehog (F); the cat set must cover sill, belly-up
and supper poses. Character style and fidelity follow `DIRECTION_V2.md` §4. Data
work: a full-circle hour table for every `of_place` object a lens can reach; in IX and F that is
3–5 band behaviours per house or corner. Engineering adds roughly a third to M3's surface.

*[action, 2026-11-27]* **The chapter deltas above were written before free movement existed.** Each
chapter now also needs collision, strike points, sockets, iron lanes and a set piece authored in the
Blender layout scene, the route bot's overlay checked on previz stills, and PC rounds to feel it:
budget **about 4–6 agent-days plus 2–3 PC rounds per chapter** on top of the deltas above
[estimate]. Shared, once: the feel lab and its five core modules (≈ 8–12 agent-days, phases 0–D),
the platform StandSet and route bot (≈ 3 days), the Blender collision export (≈ 2 days), the
karaltı stand-in and then one per-person rig variant per household.

---

## 9. Open questions and the test that settles each

1. **Day readability (IV noon).** S0 (§6). Until it passes no chapter is rewritten as data.
2. **The two-reach Lokum.** Will players notice the flame standing up and accept the small walking
   pool, and does a lit start (X, XII) interfere? Watch three first-time players at P2 and I3;
   count, in soak, sky-only targets inside a non-quiet Lokum pool when their window is turned to.
   Fallback: walking reach 1.5 m, stronger bloom; or X and XII start unlit.
3. **The younger gives.** Do players read the bloom of the giving flame? I2/IX1 playtest.
   Fallback: the taking wick flickers once before it catches.
4. **IX1's valve** refusing a pole lit before dusk. IX playtest; the hood's honey colour and the
   valve's moon are the only cues.
5. **Authoring scope.** Above ~60 `of_place` objects in one chapter, cut delights first; the
   lints list every gap.
6. **Taste calls for the director:** Grandpa's door lantern at 18:47; rose-pink Dawn and vermilion
   Evening; the stylised akşam sefası (real four-o'clocks stay open until morning).
7. **The S0 pictures are in the old look** (`DIRECTION_V2.md` §5): they test whether the cue reads,
   not how the game looks. Re-check the cue stack on the first cinematic frame (Saatli, 05:17,
   the lantern over the workshop door).

---

## 10. The movement model and the action layer *[action, 2026-11-27]*

Source of every rule and number: `ACTION.md` (A1–A14, §2, §6). This section says how the core holds
them. All of it is portable C++ under `Sunturn/Source/Sunturn/Core/` with tests in `native/tests/`,
written first by the feel lab (`docs/handoff/briefs/feel_lab.md`) and then wired into the world step
by M3. **The lab's code is the game's code**; nothing is written twice.

### 10.1 Physics in the play plane (`st_body`)
- **State:** position `(x, y)` in the space's play plane (z fixed per space), velocity `(vx, vy)`,
  grounded flag and the segment under her, facing, and integer step timers (coyote, jump buffer,
  strike buffer, landing recovery, roll, mantle, ceiling grace, momentum storage, held-down
  velocity, void-cut). No floats accumulate time: every timer counts steps at 120 Hz.
- **Integration:** semi-implicit Euler per step with the gravities of ACTION §2.3 (g_up 12.49, fall
  ×1.8 = 22.5, g_cut 33.9, apex hang ×0.65 while |vy| < 0.8 on every arc, coyote ×0.3 for 10 steps),
  terminal 9.5 m/s; air control 40 %, never reversing, never above take-off speed.
- **The apex table** (A3.4): built at load from the same integrator, mapping a wanted apex height
  to the launch vy that reaches it (hang included); used by plants, vaults and hitches. Test: every
  fixed arc's integrated apex equals its target ± 0.01 m.
- **Landing classes** by impact speed: light < 7.2 (4 steps), hard ≥ 7.2 (12), roll ≥ 7.2 with the
  stick forward and ground speed ≥ 2.6 (38, jump-cancellable after 8, the breath kept). No stumble.
- **Release cut and fixed arcs** (A1.4–1.5): the cut only while jump is the stretch's only input;
  plants, vaults and hitches are fixed arcs.
- **Void cut:** the last safe foothold is any landing that lasted ≥ 6 steps on `safe` ground; a void
  volume or a drop deeper than 4 m returns her there within ≤ 60 steps.
- **Hand flames** (R3.1 as amended): the body reports `grounded_on_standable`; the hour field takes
  the hand flame only while it is true.

### 10.2 Authored collision (data)
```json
"collision": {
  "plane_z": 0.0,
  "segments": [{"a": [70.0, 0.0], "b": [92.0, 0.0], "kind": "ground", "safe": true}],
  "one_way":  [{"a": [74.0, 1.6], "b": [75.2, 1.6]}],
  "voids":    [{"min": [40.0, -6.0], "max": [42.4, -0.2]}],
  "no_vault": [{"min": [100.0, 0.0], "max": [112.0, 3.0]}],
  "barriers": [{"id": "stair_gate", "a": [118.0, 0.0], "b": [118.0, 3.2], "lokum_only": true}]
}
```
- One play plane per space; spaces are joined by **portals** (existing), whose hour gates are
  entry-tested. No lanes.
- Bars, crowns, brackets and every strike point are **never** collision.
- **Authored in Blender**, not typed: the layout scene carries named curves (`col_ground_*`,
  `col_oneway_*`, `col_barrier_*`) and boxes (`col_void_*`, `col_novault_*`); `pipeline/cozykit`
  exports them into chapter JSON in scene metres. The same export writes **strike points' placements**
  (their definitions live per asset in the catalogue) and **sockets**.

### 10.3 Strike and combo state (`st_strike`, `st_breath`)
- **Catalogue, per asset:** `strike: [{"kind": "port"|"iron"|"bell"|"hook"|"socket", "at": [x, y, z],
  "sweep": bool, "plant": bool, "top": y, "note": id, "material": id, "polish": true,
  "routine": {"by": "here", "present": [[8.5, 19.5]]}}]`.
- **Strike machine** (per press): `Startup → Active → Recovery` for sweeps (3 / 8 / 14; ground or air
  arc), `Startup → Seeking (≤ 30) → Latched (≤ 60) → Resolved` for plants (resolve at feet ≤ 0.15 m
  above the top; grade = press-to-resolve ≤ 10 steps), `Plant (8) → Pivot (24) → Flight` for vaults
  (held jump evaluated at pivot step 12 ± 5), `SocketPlant (30) → Grow (48) → Held → Lift (18)`.
- **Target choice** (A2.2–2.3) is a pure function of (arc, candidates, motion, pole state) and is
  unit-tested with the lamp-post layout of ACTION §2.6: category first, angle second, the 10° margin
  only against other ports, the pole-overwrite margin, plant-only points excluded.
- **Check-swing** (A10.3) tests living things against the swept sector + 0.25 m, the plant capsule
  + 0.25 m, and hooks ± 0.25 m.
- **Meetings** call the existing R2 code on the contact step with the new rule R1.4 (the taker's
  kindle serial = the current step).
- **Routine fixtures** read `local_hour` from **settled sources only** (a flame point that moved
  < 0.10 m in the last 36 steps): one extra filter in the hour field's source list for that
  object class; 0.2 s hold + 0.15 s telegraph.
- **Breath state:** `{active, links, visited[ids] (fixed array, 64), step_timer, ribbon_len,
  answer_index, note_index, run_cap_bonus, in_hush}`; links per A7.2; the step link and the roll per
  A7.4; hush volumes are authored circles (`hush: [{"at": [x, y], "r": m}]`), default reach + 3 m
  around each ★ anchor.

### 10.4 Lokum and people
- **Lokum's path is generated from the ground collision**: walkable ground segments joined where the
  step up is ≤ 0.15 m and there is no gap, portals linked. A lint asserts every paw mark and every
  `come` position lies on it, and following Lokum waits at the last connected point when Lale
  leaves it. `RailGraph` remains for this generated path and for people; **the player's rail
  contract in `st_rail.h` is withdrawn** (to be marked so by its owner, the core team).
- **Karaltılar** (`st_karalti`): an agent per named karaltı with an authored loop (home ↔ want, a
  polyline in the plane), speed 1.0 m/s; each step it reads the hour at its own position (R6.5a)
  and stops at the first non-quiet morning-side pool edge across its path; it never comes within
  3.5 m of a settled Lokum; wrap of its own door lamp (R3.6); reach (2.5 m, telegraph 42, lunge 36
  at 2.6 m/s) and closing (0.9 m for 30 steps) against an open evening-side pole flame; the lift
  (unveiled 480 steps, +240 on a second right-hour lift in the same breath); calming by pools and
  positions only (A11.7); follow at her speed up to 1.6 m/s keeping 2 m. Every timer freezes with
  hit-stop. Per-person behaviour is a parameter block that may act only through the loop, the want,
  its own lamp and its position.

### 10.5 What replaces rail-only reachability in the validator
- **Platform StandSet provider** (`st_validate.h` already takes a StandSet from outside): stand
  points sampled every 0.25 m along standable ground segments, one-way ledges and roofs (never bars,
  crowns or strike points), each with its room. V3, V7, V8, V14 keep their code and read this set;
  because hand flames count only while grounded (R3.1), the set is a superset of every hand-flame
  delivery.
- **Reachability graph** between stand points, built by the route bot's arc tables: walk edges along
  connected ground; jump edges (running and standing parabolas, ordinary grades only); plant edges
  (ordinary bounce off plantable iron, using the apex table); vault edges (ordinary); mantle edges;
  drop edges (one-way). Hour-dependent edges: only routine fixtures, enumerated per band state
  (V19 allows at most one on the critical path). Used by V3, V19, V20, V22, V24, V25.
- **Cost guard:** ground-to-ground arcs between authored standables only, no free-arc search (the
  old Q13 stays a timing question for the lab strip).

### 10.6 Proofs: puzzle logic and movement apart
- **Puzzle proofs (D1–D4)** keep `.sol` scripts but move Lale with **`goto <stand point>`** (the body
  is placed on a StandSet point and grounded), so a feel change never breaks a puzzle proof.
- **Movement proofs:** a **route bot** follows authored route markers (`routes: [{"id", "points",
  "critical": bool}]`) with ordinary grades only and the base run cap; a failure names the gap or
  height that grew too large. A `feel.json` change reruns only the route bots.
- **`st_sim --trace feel`** prints every input, contact, grade, link, freeze and motor level per step;
  byte-equal across runs and per hit-stop setting (A8.5).
- **Reachability overlay:** `st_sim` writes the route bot's arcs (jump, plant, vault) as a debug layer
  the Blender previz draws on the chapter still, so a layout is checked here before a PC round.

### 10.7 Feedback events (`st_feedback`)
- **Hit-stop scheduler:** even durations ≥ 4 or 0; repeats (max(4, half) within 30 steps; 4 each for 3+
  in 60); rolling cap 16 per 120; 0 inside hush volumes. It freezes the world step and every gameplay
  timer; the flame's spring chain, particles and emissive keep animating (presentation).
- **Rumble:** envelopes `{motor, strength, attack, hold, release, class}` from ACTION §6.1; mixer = max
  per motor, class-3 ducking of classes 0–1 to 30 % for 18 steps, forced silences mute classes 0–1
  only, floor 0.12, link bonus capped +0.10 H / +0.08 L, zero on pause, focus loss and in hush
  volumes. Output: **two levels per frame**.
- **Camera:** kicks (plant 2.5 cm, connect 1 cm, vault 2 cm, hard landing 3 cm; caps 4 cm / 0.3°) and
  trauma (bells 0.15, the chapter's peak 0.3) with deterministic value noise, into `CameraView`.
- **Audio:** contact sounds as `AudioCmd` on the contact step; the iron-phrase note index; the sub-bass
  layer for keyboard players.
- **Glints:** a 2-frame emissive on a valid target entering reach; a soft glint on plant points inside
  the capsule's forward projection 0.4 s ahead; the keyboard flash on the struck spot.
- **FrameView** (`st_frame.h`, owned by the core team): `RumbleView {float low; float high;}` every frame;
  `BreathView {links, note, ribbon_len, hush}`; strike debug shapes in `debug`; the existing one-shot
  `FeedbackEvent` list stays for information (hit-stop, shake).

### 10.8 Data and contracts
- `Content/Sunturn/Data/feel.json`: every number of ACTION §2 and §6, hot-reloadable (F5); the single
  source. The garden demo's `BodyParams` and the motion brief's assumed speeds are superseded.
- **One clip contract:** `st_player.h` `player_clip_names` is replaced by the merged action + puzzle list
  of ACTION §9 (16 keyed Lale clips plus the existing puzzle clips: `kneel_kindle`, `reach_up_lamp`,
  `pick_up`, `put_down`, `push`, `pull_hold`, `astrolabe_*`, `door_enter`, `sit`, `ride_*`, `call`,
  `point`, `light_taper`, gestures); `hop`, `stairs_up`, `stairs_down`, `ladder` and the on-the-spot
  `turn` are retired before anything is keyed. (Core team edit; listed here so it is not forgotten.)
- Chapter data: `collision`, `sockets`, `hush`, `routes`, `karaltilar` (id, owner, morning band, home,
  want, loop, door lamp, per-person block).

### 10.9 Build order (replaces §7's M1/M3 movement items)
| Step | Builds | Done when |
|---|---|---|
| L0 | lab phase 0 on the owner's PC: the force-feedback call verified into `docs/ue_api_facts.json` and the stubs; rumble test page | the owner feels both motors |
| L1 | `st_body` + its tests; lab phase A | phase A gate (ACTION §11) |
| L2 | `st_strike`, `st_feedback` + tests; lab phase B | phase B gate |
| L3 | `st_breath`, cap/copy/paste, vault, sockets; lab phase C | phase C gate |
| L4 | `st_karalti` + the person-shaped stand-in; lab phase D | phase D gate |
| M3′ | world simulation with `st_body` in step 4 (player), Lokum on his generated path, the hour field taking hand flames only while grounded, sockets as sources, karaltılar after actors | `make -C native test` green; P2 and I3 `.sol` (with `goto`) pass |
| V′ | platform StandSet, reachability graph, route bot, V19–V27, collision export from Blender, overlay | D1–D5 green on P; route bots green |
| Slice | P with Son Tur; the Street at night as a stand-alone room; shell wiring | PC captures; the owner plays |
| L5 | lab phase E (hook) only if C/D show staleness | — |
