# Efekt ve atmosfer — ateş, saat ışığı, hava, su, hava durumu: kalite çıtası, denetim, iş paketleri

*VFX and atmosphere — fire, hour-light, air, water, weather: the bar, the audit, the work packages.*
Written 2026-11-27 (night) by the VFX and atmosphere director brought in for the AAA quality-bar round
(workflow `sunturn-quality-bar`). Scope: fire first (every flame, its light, its pool, its motes, its seam),
then the action layer's effects, the air (smoke, fog, mist, breath, dust), weather over the forty days, wind,
water, small life (insects, birds), engine technique, determinism, budgets, quality levels, and how effects
are previewed in Blender and matched in the engine. Out of scope (owned elsewhere, referenced): the far vista
and the sky (workflow `sunturn-vistas`), material wetness values and the forty-days look plan
(`docs/quality/art-environment.md` WP5, WP15), cloth and hair springs (`animation-acting.md`), sound.
Binding sources above this document: `docs/design/DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md`,
`MECHANIC.md`, `ACTION.md`, `docs/TECH_SPEC.md`.

## Sahip için özet (Türkçe)

- **Oyunun yıldızı ateş, ama henüz bir alevimiz yok.** Bugüne kadarki her resimde alev ya parlak bir
  leke (KF1) ya da beyaz bir ampul küresi (gerçek motordaki ışık maketi). Bir alevin nasıl durduğu,
  rüzgârda nasıl eğildiği, Lale koşarken nasıl titrediği, nasıl tutuştuğu, parmakla söndürülünce nasıl ince
  bir duman ipliği bıraktığı — hiçbiri tasarlanmadı. İlk iş: **"alev kitabı"** ve hem Blender'da hem
  motorda aynı davranan tek bir alev düzeneği.
- **Işık havuzunun kaynağı alev olmalı; zerreler toz olmalı, pırıltı değil.** Kör testte izleyiciler
  havuzu okudu ama kaynağını okuyamadı; beyaz zerreleri "ateş böceği" sandı. KF1'deki zerreler hâlâ beyaz
  iğne uçları gibi. Yeni görünümde ikinci kör test şart.
- **"Gündüz gölge ister"** (gündüz tutulmuş bir akşam) için bir teknik yok; önerim fiziksel bir hile: havuzun
  üstünde görünmez bir bulut gölgesi. Denenmeli.
- **İki havuzun birleştiği "dikiş" çizgisinin görüntüsü yok.** Kural henüz imzalanmadı; ama kuralı görüntü
  doğurmalı, tersi değil. Üç aday çizip kör testle seçmeyi öneriyorum.
- **Aksiyonun efektleri yalnızca sayı olarak var**: kor şeridi (ember ribbon) kaç metre, belli; neye benzediği
  belli değil. Demir kıvılcımı, çan, karaltının üstünden gecenin toz gibi kalkması, yanlış saatin dumanı:
  hiçbirinin resmi yok.
- **Baca dumanı, nefes buharı, yağmur, düşen yaprak, çeşme, kuşlar, lamba etrafındaki pervaneler**: hiçbiri yok.
  Kırk gün boyunca hava durumu (poyraz, lodos, ilk yağmur, ıslak kaldırım) bir sistem olarak yok.
- **Motorda efekt çizecek bir yöntem seçilmedi.** Teknik kurallar Niagara'yı yasaklıyor (doğru karar);
  çekirdeğin parçacık sistemi 512 parçacıkla sınırlı ve motorda hiç çizilmedi. Önerim: tüm efektleri çekirdek
  hesaplar, motor bunları kodla kurulan birkaç malzemeyle "örnekli kartlar" olarak çizer; Blender önizlemesi de
  aynı veriden çizer.
- **Ajanlar hareketi göremez**: o yüzden ilk paket, efektleri resim şeridine, titreme grafiğine, "6 piksel"
  testine ve kör izleyiciye çeviren araçlar.
- Aşağıda 14 iş paketi sırayla var; çoğu bu gece başlayabilir.

---

## 1. The bar (testable statements)

Numbers assume the game camera of `TECH_SPEC.md` §8 at 1920×1080: Lale (1.65 m) ≈ 190 px, so **1 m ≈ 115 px**;
a candle flame (3 cm) is ≈ 3–4 px, the pole's wick flame ≈ 6–7 px, a lantern's glass ≈ 15–20 px. "Reads" means:
a blind viewer (P1) names it unprompted in at least 4 of 5 trials. Every statement below can be passed or failed.

### 1.1 The flame (the star)
- **F1 Fire is fire.** Every flame has, in close-up (≥ 80 px tall): a dark zone round a black wick, a small
  blue base, a luminous body of candle-warm `#FFE2B0` core fading to `#FFB46B`, a soft tip; never a sphere,
  never a cone of one colour, never a sprite with a hard edge. The flame itself never takes the band colour
  (ART §9: "the fire is fire"); the glass does.
- **F2 It reads at 6 px.** At the game camera every lit flame is identifiable as *a flame* (not a bulb, not a
  window) and its **band** is identifiable from glass + halo + light on the nearest surface, in a 1080p still,
  for each of the 7 bands, at night and by day. Electric lamps fail the same test as flames (a bulb is steadier,
  whiter, enamel-shaded: "a bulb hums, a flame flickers", ART §6).
- **F3 Still air, steady flame.** A candle in still air is nearly steady (measured flames only oscillate when
  disturbed or bundled; free "puffing" is ~10–12 Hz). Idle flicker: slow drift 0.5–3 Hz, ≤ 8 % intensity
  (ART §6); faster flutter appears only as an *event* (a draft, a door, a body passing), never as constant noise.
- **F4 Light, shape and sound flicker together.** The flame's light intensity, its light position (follows
  the lean, ±2–3 cm, so shadows breathe), its glass emissive and the flame sound's gain come from **one
  signal** computed by the core. A strip of 60 frames shows the wall brightness curve and the flame height curve
  correlated ≥ 0.8.
- **F5 It leans with the world.** Lean = f(wind at the flame, the carrier's velocity, turning): the flame
  trails motion within 0.1 s, overshoots once and settles in 0.4–0.8 s; Lokum's flame leans when he stops or
  turns; the pole's flame streams back when she runs (and to a bead in the air: MECHANIC R3/ACTION 1.8).
- **F6 Guttering never kills.** A gust or a fast pass within 0.6 m flattens and dims the flame (to ≥ 60 %)
  with a 10 Hz flutter decaying in ≤ 0.8 s, and it always recovers: nothing goes out by itself (R1.5).
- **F7 Every state change is drawn.** Kindle (a blue bead on the wick, the flame climbs in 0.2–0.4 s, then the
  bloom 1 → 0.3 → 1.25 → 1 of MECHANIC §2.2), meeting (the giver blooms first), refused catch (the wick spits:
  2–4 sparks, no flame), cap (the hood closes: light dies in 0.15 s, a smoke thread escapes the slots), snuff,
  blow-out (lean hard, tear, a smoke curl), pinch (wick glows red 1–2 s, then a white-grey thread rises
  0.3–0.5 m and curls for 2–4 s). No state change is a cut.
- **F8 Heat is shown only where the eye is.** Heat shimmer above chimneys of lamps and the bakery's vent in
  close shots only; at the game camera it is absent (it would read as a fault).
- **F9 The flame never freezes.** In hit-stop the flame, its light and its smoke keep moving (ACTION A8.2);
  in a kept hour the flame burns as fire burns (only things that count time stand still, R6.7).

### 1.2 The hour as light: pools, motes, seams, shade
- **H1 The flame is the visible sun of its pool.** Brightest at the flame, falling off with distance,
  shadows cast away from the flame point, no off-screen "little sun". Blind test: ≥ 4/5 name the lamp or
  Lokum as the cause of the different light (the old look scored ≤ 1/5: `BLIND_ROUND1.md`).
- **H2 Motes are dust, not sparkle.** Soft, out-of-round, size-varied (1.5–3 cm by night, 8–10 cm by day),
  lit from the flame side (forward-scattering: brighter between camera and flame), born at the flame and
  carried outward by the band's drift, thinning to nothing at the reach: no ring, no edge, no twinkle, no
  star shape. Blind test: 0/5 viewers say "fireflies", "magic", "glitter", "snow".
- **H3 Bands differ in motion, not only colour.** The seven drifts (hang, settle, rise, shimmer, sideways,
  spiral, sink) are distinguishable in a 2 s strip by a viewer with colour removed (greyscale) ≥ 4/5 for the
  pairs that meet in play (morning side vs evening side).
- **H4 Day needs shade.** A kept evening-side hour by day reads unprompted (≥ 3/5) through physically
  motivated shade (the sun blocked over the pool, as under a cloud), in which the flame, glass and windows glow;
  never by a colour grade inside a circle (ART forbids it).
- **H5 The seam is a line, and it is beautiful.** Where a morning-side and an evening-side pool overlap,
  their overlap's boundary reads as one line at 6 px wide, in a still, ≥ 4/5 blind; it is made of the two
  pools' own matter (their motes and light), the hours never mix colour; it appears only in an overlap (pools
  keep "no ring, no edge" everywhere else).
- **H6 Ordinary dust is never mistaken for hour motes.** Dust in a sunbeam, in the workshop, kicked up by a
  landing, is neutral in colour, lives only inside a visible beam or a burst, and is never authored within a
  non-quiet pool's reach + 1 m. Blind: 0/5 call the workshop's beam "another hour".

### 1.3 The evening's language (action effects)
- **E1 The ember ribbon is fire, not a sword trail.** It is drawn as glowing embers and a thin smoke wake
  hanging where the pole tip went (ACTION A7.6), candle-warm with band-tinted cooling, 0.35 m per link to
  2.5 m, hanging 0.6 s after the exhale then falling as sparks that die before they reach the ground. No
  smear arc, no additive white swoosh. Readable at 4.5 m/s in a 120 Hz strip.
- **E2 Contact is felt in the picture.** Every connect has a contact effect sized to the material and grade:
  iron — 3–12 short orange streaks with gravity, one bounce on stone, ≤ 0.4 s, rust flakes and dust from old
  iron; bell — the bell swings (core spring), dust and a pigeon's feather fall from the frame, no drawn sound
  rings; lamp meeting — the bloom (F7). Whiffs draw nothing but cloth and air (ACTION 2.7).
- **E3 The night comes off like dust.** On a right-hour lift the karaltı sheds its dark as fine soot-dust
  drifting **upward and away from the pole**, catching the pole's band at its edges, gone in ≤ 1.2 s, and
  the person's face shows for 0.6 s (A11.6). Never an explosion, never a dissolve-to-sparks "kill", never gore.
- **E4 The wrong hour is cold smoke.** A wrong-hour pass curls thin smoke round the pole and the figure's edge
  takes the band's colour (A11.8): visibly *not* the lift (blind: ≥ 4/5 tell "worked" from "didn't").
- **E5 The body touches the ground.** Landings, rolls, plants and slides raise dust or splash by surface and
  wetness (dry cobble, wet cobble, puddle, dirt, leaves); a hard landing differs from a soft one in a still.
- **E6 Breath is part of the combo.** On cold nights her exhale at the end of a breath is visible: short,
  medium, long by link count (ACTION A7.9), plus idle breath every 3–4 s; never on warm days.

### 1.4 Air, weather, water, life
- **W1 Air has depth and motive.** Height fog and volumetric fog per hour; each practical has a small halo
  (≤ 0.6 m, never a sphere); valley and sea mist by the clock (vista round). Every frame has at least one
  thing moving in the air (smoke, mist, a leaf, a moth, breath) at hand scale, and at most three kinds at once.
- **W2 Smoke has a source and a direction.** Every lit chimney, oven and pinched wick smokes, and all smoke
  in one frame bends with the same wind. No smoke column without a source.
- **W3 One wind.** A single wind field (direction, strength, gusts travelling across the frame at the wind's
  speed) drives flames, smoke, cloth, foliage, laundry, leaves and rain; a gust is seen moving across the
  frame left to right (or right to left) in a strip, not everywhere at once.
- **W4 Weather is a system over forty days.** Each of the forty days has a deterministic weather (from the
  authored key days + a seed): wind regime (poyraz: cold, dry, clear; lodos: warm, damp, sea up), cloud, rain,
  wetness drying curve, morning fog, temperature (which decides breath). A day-by-day sheet shows it and it is
  true to the Aegean in October–November 2004 (`research_the-real-town.md`).
- **W5 Rain is finished.** Streaks lit only where light is, splash and ripples on puddles, drips from eaves
  and from her pole's hood, wet-down that darkens and gloss-shifts surfaces and dries over hours in streaks
  (edges and sun first), puddles that persist. Rain never covers the hour cues (H1–H5 still pass in rain).
- **W6 Water lives.** The fountain's stream has a stable column, a broken splash, overflow and a wet stone
  apron; puddles reflect lights and ripple from steps and drips; the far sea glitters under sun or moon on
  the vista card and changes with the hour.
- **W7 Life is true to the season.** Birds and insects are those of an Aegean hill town in October–November
  (pigeons at the tower, gulls toward the sea, sparrows, jackdaws, starlings in flocks late in the season; few
  moths at the electric lamps on mild nights); no species out of season is used as a cue.

### 1.5 Technique, determinism, budget, access
- **T1 One source of truth.** Every effect that the previz and the engine both show is computed by the core
  (deterministic, seeded, fixed step) and drawn by both from the same frame data; the Blender previz and the
  engine frame of the same step match (P14 thresholds).
- **T2 Effects never feed back.** No effect state is read by rules, triggers, saves or the validator; quality
  levels change counts and resolution, never outcomes; replays are byte-equal across quality levels.
- **T3 Gameplay cues never scale away.** Flames, glass, pool lights, hour motes, seams, the karaltı veil and the
  ribbon are identical at every quality level; only decoration (rain density, smoke detail, leaf counts, fog
  resolution, heat) scales.
- **T4 Budget.** Effects (particles, smoke cards, fog, refraction) cost ≤ 2.5 ms GPU at Epic, 1440p on the
  owner's RTX 3090, and ≤ 1.0 ms CPU in the core step at the worst authored frame; translucent overdraw over
  the effect's screen area ≤ 4 layers mean, ≤ 12 peak. Measured, not estimated, on the PC.
- **T5 Access.** "Reduce flashing" and "reduce motion / particles" options exist (XAG 117/118); no effect
  produces more than 3 large-area luminance flashes per second (checked by meter on strips of the brightest
  sequences: the kindle bloom, "window after window", the finale); camera shake and hit-stop have their own
  sliders (ACTION).
- **T6 Nothing is a placeholder.** No default engine sprite, no white sphere, no stacked-ball smoke, no
  untextured quad is ever in a picture shown to the owner.

---

## 2. The audit (2026-11-27, night)

State: **missing** (nothing exists), **weak** (exists, fails the bar), **under-scoped** (in progress, but
its brief does not reach the bar), **in hand** (being built tonight and adequately briefed), **fine**.

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| V1 | Flame look (shape, layers, colours) | **missing** | `previews/kf1/pass_10_A.jpg`: the lantern's flame is a blown-out blob behind glass; `previews/demo1/unreal_gecenin_icinde_ogle.jpg`: Lokum's candle is a white emissive sphere (a bulb); no flame asset, shader or card in `pipeline/` | the star of the game has no face (F1) |
| V2 | Flame behaviour (lean, gutter, kindle, cap, pinch, blow-out) | **weak** | timings exist in `MECHANIC.md` §2.2 and ACTION A6/A8.2; nothing computes or draws them; `st_hourlight` animates reach only | every verb of the game is a flame state change (F5–F7) |
| V3 | One flicker signal for light, shape, sound | **missing** | ART §6 gives 0.5–3 Hz ≤ 8 %; no core signal; KF1 lights are constant | uncorrelated flicker is the tell of a cheap fire (F4) |
| V4 | Flame at 6 px; flame vs bulb | **missing** | no test; KF1 measured the dial (59 px) but never the flame; electric street lamps stay (DIRECTOR_NOTES §10) | the rule depends on telling flames from bulbs at a glance (F2) |
| V5 | The pole's flame and hood | **missing** | `previews/character/motion/lale_strip_strike_120hz.png`: the pole has no flame, no glow, no hood light; the hood is a yellow disc on the bag | the evening's hero object is unlit |
| V6 | Lokum's lantern flame lean and swing | **under-scoped** | DIRECTION §4.6c asks for it; the springs are the animators'; the flame's lean is nobody's | the tortoise "moving beautifully" includes his fire |
| V7 | Pool reads from its flame | **in progress / unbriefed** | `BLIND_ROUND1.md`: source 0–1/5; KF1 A at night: the pierced cap throws honey dots up the wall — good; no new-look day test is briefed | the readability risk named in HANDOFF §2b |
| V8 | Motes as dust | **weak** | KF1 A: crisp white-gold pinpoints scattered round the lantern read as fairy lights; maquette: white specks; blind round: "white = fireflies, pink = magic" | the mechanic's main cue reads as decoration (H2) |
| V9 | Band drift distinguishable | **missing** | `HourMoteParams`/`MoteDrift` exist in `st_hourlight.h`; never rendered in motion; no greyscale test | colour-blind players and day frames depend on it (H3) |
| V10 | "Day needs shade" | **missing** | proposed in `BLIND_ROUND1.md` §3; ART line ~511 forbids grading inside a circle; no technique | the premise's evening-in-morning is invisible without it (H4) |
| V11 | Seam (*dikiş*) visual | **missing** | MECHANIC R12 unsigned; PREMISE §4 calls it "a readable, useful object"; no picture | the reunion — the game's emotional verb — happens on it (H5) |
| V12 | Ambient dust vs hour motes | **missing** | no rule anywhere; ART asks for "dust in the hall's blade of light" (IV) and dust in beams | a sunbeam in the workshop would teach a false hour (H6) |
| V13 | Ember ribbon look | **under-scoped** | ACTION A7.6 and `feel_lab.md` fix length, cap, hang; nothing fixes how it looks; the owner will judge it in a white lab | first impression of the combo (E1) |
| V14 | Iron sparks, bell, hitch, landing dust | **missing** | ACTION lists sound and rumble per contact; no visual column | contact without a picture feels like a whiff (E2, E5) |
| V15 | Karaltı: night off like dust; wrong-hour smoke | **missing** | PREMISE §5, ACTION A11.6/A11.8 in words only | the "lift, never strike" promise lives in this effect (E3, E4) |
| V16 | Pinched-wick smoke | **missing** | MECHANIC §2.2 "a tiny smoke curl"; nothing | the last act of the game is putting a flame out |
| V17 | Chimney and oven smoke | **missing** | KF1 PASSES notes 2: "smoke threads from the chimneys: not done"; maquette: stacked spheres | ART P asks for bakery chimney smoke; a 05:17 town breathes through it (W2) |
| V18 | Fog, haze, halos, mist | **in hand** | KF1: height fog, aerial fog, post halo ≤ 0.6 m; `kf1_pc_round.md` gives engine fog values; valley/sea mist in the vista round | previz halo is post, engine is volumetric: parity unproven (V27) |
| V19 | Breath in cold air | **missing** | ART §8 P: "breath not visible (mild)"; ACTION A7.9 breath system has no visual; nights cool through November | free coupling of feel and atmosphere (E6) |
| V20 | Rain, wet-down, drips | **weak** | KF1 has static wet bands and one puddle (good); no rain, no drying, no drips; env WP5 covers wetness values only | October's first rains are part of the forty days (W5) |
| V21 | Wind | **weak** | `SkyView::wind` (one vector) and `EmitterView::wind_response` exist; no gust field, no spec; foliage sway material "optional, not built" (PC diag: particles "not built yet") | everything that moves answers the wind (W3) |
| V22 | Falling leaves | **missing** | KF1: plane leaves lie in the gutter; none fall; October–November is leaf fall | the season, shown |
| V23 | Weather over forty days | **missing** | env WP15 (look plan) proposed; no simulation, no state per day | the calendar is the town's strongest truth (W4) |
| V24 | Water: fountain, puddles, sea | **weak** | KF1 puddle reflects the lantern (fine); no fountain; the sea is the vista round's painting with no motion | a hill town's square has a çeşme; water is the other living element (W6) |
| V25 | Insects and birds | **missing** | ART §8 P: "a moth at the street lamp"; none built; MECHANIC R7.1 band 4 uses **swallows** as the sunset cue, and swallows have left the Aegean by October | a cue that is false for the setting (W7) |
| V26 | Engine technique for effects | **missing** | TECH_SPEC §9.1 bans Niagara; `st_particles.h` budget 512 CPU particles; shell "instanced-mesh fallback" not written; enhancement "GPU particle sprites" not built | nothing can be drawn in the engine yet (T1) |
| V27 | Previz–engine parity for effects | **weak** | `kf1_pc_round.md` l. 67–68: halo and fog differ by design between Blender and engine; no parity sheet | the owner judges previz; plays the engine |
| V28 | Determinism policy for effects | **weak** | TECH_SPEC §4 determinism; CORE_DELTA motes deterministic; ACTION A8.5 replay header; no written rule on what effects may/may not do | quality levels must not change replays (T2) |
| V29 | Budgets and quality levels | **missing** | F2 cycles engine scalability only; no effect budget, no tier table | a 3090 hides waste until the first slower PC (T4) |
| V30 | Flash and motion safety | **missing** | ACTION has hit-stop and shake settings; no flash meter; the kindle bloom (×1.25) and chained answers are untested | XAG 118 asks every game to test (T5) |
| V31 | Judging tools for motion effects | **weak** | `pipeline/_explore/hour_light/blind.py` (blind viewer) exists; env WP16 proposes `motion_strip.py`; nothing measures flicker, pop, flash, overdraw | agents cannot see motion; without meters every effect ships unjudged |
| V32 | Emissive levels (nits) | **fine** | TECH_SPEC §6 and ART §6 nits table; KF1 corrected the bakery (5 nits) and Lokum's glass (4 nits) against it | keeps the flame the loudest thing |
| V33 | Glass takes the band | **in hand** | spec ART §9 / R7.2; KF1 uses emission + transparency for glass | the flame's label (F2) |
| V34 | Effect–sound sync | **missing** | 239 sounds made for the storybook look, not re-judged (HANDOFF §3); no contract that the flame sound follows the flicker signal | F4 fails if the sound is a loop |

---

## 3. Work packages (ordered)

Each package is ready to hand over. "Impact" and "cost" are 1–10 (cost 1 = one agent, one hour). All new core
code obeys TECH_SPEC §4.1 (portable C++, no macros, no ALL_CAPS, snake_case, a native test for every number).
Agents write only the directories named in their package.

### FX1 — `fx-judge`: the instruments that let an agent judge effects it cannot watch
- **Impact 9 · Cost 3 · Needs:** nothing (reuses `blind.py`; coordinates with env WP16 `motion_strip.py`).
- **Deliverables:** `pipeline/judge/fx/` with: (1) `fx_strip.py` — renders N frames of an effect at fixed dt
  from a core frame dump or a Blender scene into a strip at the game camera AND a close-up, with onion-skin;
  (2) `flicker_meter.py` — luminance-over-time of a chosen region (flame, lit wall, glass), its spectrum, the
  correlation between two regions (F3, F4); (3) `six_px.py` — downsamples a crop to game scale and back, and
  builds the "which band / flame or bulb" sheet for blind viewers (F2); (4) `pop_meter.py` — frame-to-frame
  jumps per region above a threshold (pops, popping particles, light snaps); (5) `flash_meter.py` — counts
  large-area luminance flashes per second (a Harding-style approximation; T5); (6) `overdraw_map.py` —
  projected translucent layers per pixel from the core's particle and card list (T4); (7) a blind-viewer
  protocol `docs/quality/fx_blind_protocol.md` (fresh agents, no project context, unprompted questions first).
- **Done means:** each tool runs on KF1 pass 10 A and on a synthetic test with a known answer (a 2 Hz
  sinusoid is reported as 2 Hz; a planted pop is found; a 5 Hz strobe fails the flash meter); a README with
  one command per tool.
- **The owner will no longer have to say:** "Hareket ediyor mu, titriyor mu — kimse bakmadı mı?"

### FX2 — `flame-book`: the flame bible and the look-dev of every flame in the game
- **Impact 10 · Cost 5 · Needs:** FX1 (strips, six_px); KF1 scene files (`pipeline/previz/kf1/`).
- **Deliverables:** `docs/design/FLAME_BOOK.md` — per flame type (Lokum's candle, the taper, the pole's wick
  under its hood, grandfather's lantern, the six oil lamps of the tower lane, the bakery oven seen through its
  door, a match, the electric lamp as the counter-example): size, colour zones, idle flicker, lean response,
  gutter, every state change of F7 with frame timings, its glass, its halo, its smoke, its sound hook.
  Blender look-dev in `pipeline/previz/flame/`: a flame card rig (2–3 camera-facing cards with a procedural
  noise shader: dark zone, blue base, body, tip; driven by lean, height and flicker parameters) that is the
  SAME parametrisation the engine material will use (FX4). Pictures in `previews/fx/flame/`: a close-up sheet
  of each type and state, a game-camera sheet at 1080p, strips of kindle / meeting / cap / pinch / blow-out /
  gutter, a "flame or bulb" blind sheet.
- **Done means:** F1, F2, F3, F7 pass by FX1's tools and a blind round (≥ 4/5 name flame vs bulb, band from
  glass at 6 px); the director signs one picture per type.
- **The owner will no longer have to say:** "Alev ampul gibi duruyor; ateş böyle mi yanar?"

### FX3 — `st_flame_fx`: one flame signal in the core
- **Impact 9 · Cost 4 · Needs:** FX2's numbers (may start on defaults); the core M3 seam (it does not touch
  M3's files beyond one call site negotiated with the integrator).
- **Deliverables:** `Core/st_flame_fx.{h,cpp}` + `native/tests/test_flame_fx.cpp`: per lit flame, per step, a
  deterministic state — flicker (sum of seeded smooth noises in the 0.5–3 Hz band), lean vector (damped spring
  from wind at the flame + carrier velocity + turn rate; overshoot once), gutter events (triggered by gust
  speed, a door, a body passing within 0.6 m faster than 3 m/s; 10 Hz decaying flutter, floor 60 %), state
  transitions (kindle, bloom, cap, pinch, blow-out; with their timings from FX2), smoke emit requests. Output in
  the FrameView: `FlameView {id, pos, lean, height, intensity, light_offset, state, state_t}`; the pool light,
  glass emissive and the audio director's flame gain read it. Hit-stop: advances (A8.2). Data in `feel.json`
  or a new `fx.json` section, validated.
- **Done means:** tests for every number; byte-equal dumps across runs; the light/shape correlation ≥ 0.8 on
  FX1's meter; `make -C native test` green; reviewed for TECH_SPEC §4.1.
- **The owner will no longer have to say:** "Işık bir yanda titriyor, alev başka yanda."

### FX4 — `fx-render`: the engine's effect renderer, without Niagara
- **Impact 9 · Cost 6 · Needs:** FX3's `FlameView` (flame part); the existing `EmitterView`/`CpuParticle`
  for the rest; a PC round.
- **Decision proposed (director to sign):** keep TECH_SPEC §9.1 (no Niagara: its systems are editor-made
  binary assets, unreviewable here, and their randomness is not ours). The core simulates every effect
  particle (raise `particle_budget` from 512 to tiered pools: 2048 / 4096 / 8192, one pool per class, no
  allocation); the shell draws them with **instanced static meshes and per-instance custom data**
  (`SetNumCustomDataFloats` / `SetCustomDataValue`: VERIFIED in `UE_API_FACTS.md`) and a small family of
  code-built materials (Custom HLSL, built by the setup script): soft sprite with depth fade, flipbook sprite
  (atlases baked in Blender), the flame card (FX2's shader), ribbon segments, mesh particles (leaves, drops).
- **Deliverables:** `Shell/SunturnFx.{h,cpp}` (thin: no rules), materials in `Content/Python/sunturn_setup/`,
  new entries in `docs/UE_API_FACTS.md` + stubs + fake `unreal` module (every API labelled), mock compile
  green, a PC round brief `docs/handoff/briefs/fx_pc_round1.md` with captures: each flame type in each
  state, 4096 particles stress, GPU timings from `stat gpu` / F9 diagnostics.
- **Done means:** the PC captures pass FX1's six_px and pop meters; T4 numbers measured and written into
  this document's successor; `-SunturnSafe` still boots with effects off.
- **The owner will no longer have to say:** "Motorda hiç efekt yok mu?"

### FX5 — `hour-look-2`: the pool as the flame's sun, motes as dust, day as shade (new look)
- **Impact 10 · Cost 5 · Needs:** FX1; FX2's lantern and candle; KF1 scene (street in the new look).
- **Deliverables:** in `pipeline/_explore/hour_light_v2/` and `previews/fx/hour/`: (a) **a morning kept in the
  night** (Lokum's dawn under 05:17) and (b) **a dusk kept in the day** (the lantern's 18:47 at 11:00) on
  KF1's street, plus (c) the workshop's sunbeam with ordinary dust next to a kept pool. Motes redesigned per
  H2 (soft, size-varied, forward-scattering, born at the flame, band drift; candidates for the night palette
  where white reads as "fireflies"); shade tried as a **hidden shadow-caster** high above the pool (a soft
  "cloud" that blocks the sun inside the reach; the engine flag for hidden shadow casting to be verified and
  added to the facts file) with sky-only light below it, against two alternatives; the ground glow dropped or
  tied to the flame (`BLIND_ROUND1.md` §5). Blind round 2 (FX1 protocol) on all of it; results written into
  `MECHANIC.md` §4 proposals (director signs).
- **Done means:** H1 ≥ 4/5, H2 0/5 "sparkle/firefly/magic", H4 ≥ 3/5 unprompted, H6 0/5; the pictures
  composed to KF1's standard (no grey boxes).
- **The owner will no longer have to say:** "Bu ışık nereden geliyor? Bunlar ateş böceği mi?"

### FX6 — `seam-look`: the seam where two hours touch
- **Impact 8 · Cost 3 · Needs:** FX5 (motes and shade settled); PREMISE_V3 §4; R12 remains the designers'.
- **Deliverables:** three candidates drawn in the new look, each built only from the two pools' own matter
  (e.g. A: the two drifts meet and turn along the line, a braid of motes; B: a thin standing shimmer where the
  two lights cross, like heat over a road; C: the line drawn on the ground and walls by the two lights' shadow
  edges, the flames placed so that the line is a crisp terminator), each at 6 px, close, by night and by day,
  with a karaltı standing on it (ACTION A11.9) and a sleepwalker; `previews/fx/seam/` sheets; blind round; a
  one-page visual rule for R12 (what the line is, where it can never appear, cost) for the designers to sign.
- **Done means:** the chosen candidate passes H5 (≥ 4/5 point at the line unprompted) and does not create a
  ring anywhere (FX1 check on every single pool); the director signs it before any seam puzzle is built.
- **The owner will no longer have to say:** "Dikiş dediğiniz yer neresi, ben göremiyorum."

### FX7 — `evening-fx`: ribbon, sparks, bells, dust, the karaltı's night and its wrong-hour smoke
- **Impact 8 · Cost 4 · Needs:** ACTION.md (signed), `feel_lab.md` phases C–D timings; FX2 (pole flame);
  FX4 for the engine version (previz first).
- **Deliverables:** `docs/design/FX_EVENING.md`: a table, one row per contact (sweep on lamp, sweep on iron,
  plant on iron ordinary / perfect, hitch, bell, socket plant and release, cap, roll, landings by surface,
  whiff, karaltı lift right hour, wrong hour, karaltı closing over the pole's flame, calmed follow) with: what
  is drawn, count, life, colour, the frame it starts on (relative to the contact step), what it does in
  hit-stop, its rumble and sound partners (columns copied from ACTION), its quality-level behaviour. Previz
  strips at 120 Hz of each in `previews/fx/evening/`, including the ribbon over a breath of 1, 4 and 8 links;
  the karaltı lift as a 2 s strip next to the wrong hour (E4 blind test). Core data for the feel lab's
  `feel.json` emitter entries.
- **Done means:** E1–E5 pass (E4 ≥ 4/5 blind); the ribbon strip read by viewers as "embers" / "fire", never
  "sword trail" / "magic"; the feel lab's PC round shows them in the white lab with the owner's pad.
- **The owner will no longer have to say:** "Vurunca hiçbir şey olmuyor gibi; kombo nerede görünüyor?"

### FX8 — `air-kit`: smoke, steam, mist, breath, heat, dust — baked in Blender, drawn by the core
- **Impact 8 · Cost 5 · Needs:** FX1; FX4's flipbook material (engine part); the vista round for valley/sea
  mist values.
- **Deliverables:** `pipeline/fx/bake/` — Blender (Mantaflow) bakes rendered to flipbook atlases (with
  normal / lighting-friendly channels) for: chimney smoke (wood and coal stove, by wind), bakery vent steam,
  pinched-wick thread, cap-slot thread, kettle steam at a window, breath (idle, short / medium / long exhale),
  landing dust (dry / damp), street haze wisps; each with its emitter entry in the core's data (rate, life,
  wind response, the breath bound to temperature from FX9 and to ACTION A7.9's exhale). Heat shimmer for
  close shots only (refraction material, verified API). Sheets: each element at game camera and close, in 3
  winds. A rule set in `docs/design/FX_AIR.md` (W1, W2: every smoke has a source; ≤ 3 kinds of airborne
  matter per frame; smoke in one frame bends with one wind).
- **Done means:** KF1 A and B re-rendered with chimney smoke and Lale's breath on a cold night; pop meter
  clean; the director signs the sheets.
- **The owner will no longer have to say:** "Bacalar tütmüyor, soğukta nefes görünmüyor."

### FX9 — `st_weather`: the forty days as a deterministic weather system
- **Impact 8 · Cost 6 · Needs:** env WP15 `FORTY_DAYS_LOOK.md` (look plan; may run in parallel on the
  research file); `research_the-real-town.md` §0; FX3's wind input.
- **Deliverables:** `Core/st_weather.{h,cpp}` + tests: per day (1–40) and hour a state — wind regime (poyraz,
  lodos, calm, imbat by day where true), base wind and a **gust field** that travels across the play plane at
  wind speed (W3), cloud cover, rain intensity, wetness per surface class with a drying curve (edges and sun
  first; puddles keep), morning fog, air temperature (breath on/off); authored key days (the first rain, the
  night of 31 October, Bayram morning) plus a seed. Feeds `SkyView`, the mood, FX3, FX8, foliage and cloth.
  Rain: core-simulated streaks lit only where light is, splash and ripple emitters, eave drips. A 40-day ×
  4-face sheet (`previews/fx/weather/`) and a per-day table.
- **Done means:** byte-equal; every number tested; a Turkish reviewer calls the sheet true to the Aegean
  autumn of 2004; H1–H5 still pass in rain (FX5 rerun on a wet night); T2 holds (weather never changes an
  outcome unless a rule names it).
- **The owner will no longer have to say:** "Kırk gün geçiyor ama hava hiç değişmiyor."

### FX10 — `one-wind`: the wind in trees, laundry, leaves and awnings
- **Impact 7 · Cost 3 · Needs:** FX9's gust field (can start on a stub); env WP14 foliage; the animation
  team's cloth springs.
- **Deliverables:** the foliage wind material parameters fed from the core's field per instance (trunk sway,
  branch, leaf flutter; olive, plane, cypress, fig, vine each tuned); falling plane and fig leaves as mesh
  particles with flutter-and-tumble (core-simulated), rate by day of the forty and by gust; the contract with
  the cloth springs (laundry, awnings, her scarf and coat) to read the same field; strips proving a gust
  crosses the frame in order (W3).
- **Done means:** FX1 strips show a gust travelling (phase lag between left and right objects consistent with
  wind speed); no foliage oscillates in lockstep; leaves never pop in or out inside the frame.
- **The owner will no longer have to say:** "Rüzgâr ağaçta esiyor, çamaşırda esmiyor."

### FX11 — `water`: the fountain, the puddles, the far sea
- **Impact 6 · Cost 4 · Needs:** env (the çeşme's design in the Saatli documents); FX9 (rain ripples); the
  vista round (sea card).
- **Deliverables:** the fountain's stream (a stable mesh column with scrolling normal and a broken splash
  flipbook), overflow, wet apron and moss line; puddle material (reflection, ripple rings from drips, steps and
  rain, core-driven ripple sources); the far sea's glitter and its change with the hour on the vista card
  (sun path, moon path, pewter → white at dawn); strips and close-ups in `previews/fx/water/`.
- **Done means:** a 2 s strip at game camera shows the stream steady and the splash alive; puddle reflects the
  lantern with ripples on a drip; the sea's glitter moves on the card; pop meter clean.
- **The owner will no longer have to say:** "Çeşme akmıyor, deniz bir resim gibi duruyor."

### FX12 — `small-life`: birds and insects of the season, and a truth check of the cues
- **Impact 6 · Cost 4 · Needs:** a short research note (species and behaviour of an Aegean hill town,
  October–November, dawn and dusk); the animation team for close-up creatures.
- **Deliverables:** `docs/design/FX_LIFE.md` (what lives where at which face of the day and which of the forty
  days); deterministic flocks in the core (boids with a seed; pigeons at the tower, gulls high toward the
  sea, sparrows in the plane tree, a starling flock over the plain late in the season; moths at electric lamps
  on mild nights only, never at flames that carry the rule unless the band design wants it); far birds on the
  vista cards; **a flagged correction for MECHANIC R7.1 band 4 ("swallows") and the "swallows mean evening"
  cue** (swallows have gone south by October), with a replacement proposed to the designers.
- **Done means:** a reviewer finds no species out of season; flocks pass pop meter; the cue correction is
  answered by the designers.
- **The owner will no longer have to say:** "Kasabada hiç kuş yok; böcekler nerede?"

### FX13 — `fx-budget-access`: budgets, quality tiers, flash and motion safety
- **Impact 7 · Cost 3 · Needs:** FX1 (flash, overdraw meters); FX4's first PC timings.
- **Deliverables:** `docs/design/FX_BUDGET.md`: the tier table (Low / Medium / High / Epic: what scales — rain
  density, smoke cards, leaf counts, fog resolution, heat — and what never scales: T3's list); per-scene
  budgets (particles per pool, smoke cards on screen, translucent layers); validator rules in
  `st_validate` (an authored scene above budget is an error, as CORE_DELTA does for flames); options in the
  UI spec ("Yanıp sönmeyi azalt / Reduce flashing", "Parçacıkları azalt / Reduce particles"); the flash meter
  run over the brightest sequences (kindle bloom, chained answers, the finale's five hours) with fixes where
  needed; a replay equality test across tiers (T2).
- **Done means:** the validator rejects a planted over-budget scene; replays byte-equal at all tiers; the flash
  meter passes; PC timing at Epic 1440p ≤ 2.5 ms for effects on the worst authored frame.
- **The owner will no longer have to say:** "Başka bilgisayarda oyun kasarsa? Işık gözü yoruyor."

### FX14 — `fx-parity`: the same effect in Blender and in the engine
- **Impact 8 · Cost 4 · Needs:** FX4; FX3; one PC round.
- **Deliverables:** `pipeline/previz/fx_from_dump.py` that draws the core's frame dump effects (flames, motes,
  particles, ribbons) in Blender with the same cards and atlases; a parity sheet per effect: Blender and
  engine side by side at the same step, with FX1 metrics (mean luminance of the effect region within 10 %,
  flicker spectrum peak within 0.3 Hz, particle count equal, halo radius within 20 %); the halo / fog mismatch
  of `kf1_pc_round.md` resolved (one decided treatment for both).
- **Done means:** every effect of FX2/FX7/FX8 has a passing parity row; deviations listed with their cause.
- **The owner will no longer have to say:** "Önizlemede güzeldi, oyunda başka görünüyor."

### Order and grouping
| Wave | Packages | Why |
|---|---|---|
| 1 (tonight) | FX1, FX2, FX5, FX7 (design + previz part) | instruments first; then the star (the flame), the riskiest cue (hour-light in the new look), and the effects the feel lab will put in the owner's hands |
| 2 | FX3, FX4, FX8, FX13 | the flame signal and the engine renderer; air; budgets before content multiplies |
| 3 | FX6, FX9, FX10, FX14 | the seam after the pools are settled; the forty days; one wind; parity |
| 4 | FX11, FX12 | water and life for the dressed scenes (Son Tur, the Street at night) |

Cost of wave 1: about four agents, a working night (FX1 ≈ 3 h, FX2 ≈ 5 h, FX5 ≈ 5 h, FX7 ≈ 4 h); FX5 and FX7
reuse FX1 as soon as `fx_strip.py` and `six_px.py` exist.

---

## 4. What to refuse

- **Sparkle, glitter, lens-flare stars, twinkling.** The hour is dust in light; a single twinkle teaches
  "magic", which DIRECTION §2 forbids.
- **Sword-trail arcs and impact flashes.** The ribbon is fire hanging in air; contact is sparks, dust and a
  bloom, never a white flash frame or a hit-spark starburst from action games.
- **Killing effects.** No dissolve-into-particles, no burst on a karaltı, no "defeated" puff; the night lifts.
- **Glow as a fix.** A volumetric halo larger than 0.6 m, bloom turned up to make a flame "read", a fog ball
  round a lamp: the reading comes from the flame, the glass and the light on surfaces.
- **Grading inside a circle.** No LUT, tint or desaturation masked to a pool; shade comes from blocked light.
- **Niagara, marketplace packs, engine sample effects.** Unreviewable binaries, not ours (TECH_SPEC §9.1,
  DIRECTOR_NOTES §8); the core owns the randomness.
- **Fluid simulation at run time, ray-marched clouds in the play plane, heterogeneous volumes.** Expensive,
  path-tracer-first and unverifiable here; bake in Blender, draw flipbooks.
- **Weather as a showcase.** No storms for spectacle, no snow in an Aegean October; three or four visibly
  different weather states across forty days, not forty.
- **Constant flicker.** A flame that never stops shaking is the cheapest tell there is.
- **Everything moving at once.** At most three kinds of airborne matter in a frame (W1); rest is part of the
  picture.
- **Effects that change outcomes.** No effect is ever read by a rule; quality levels never change a replay.
- **Placeholders in owner-facing pictures.** No stacked-sphere smoke, white-ball flames or default sprites,
  even "for now".

---

## 5. What I could not check

- **Motion.** I saw stills and strips only; nothing of the flame, motes or ribbon has ever been rendered in
  motion. Every motion claim above is a bar to be tested by FX1, not an observation.
- **Sound.** I did not listen; the flame and weather sounds' fitness is the audio director's.
- **The engine.** Nothing Unreal-side runs here. The ISM renderer's cost, the hidden shadow-caster flag and
  local fog volumes are not in `UE_API_FACTS.md` and must be verified on the PC before use.
- **KF1's finals**: `KF1_B.jpg` landed while I wrote and confirms the audit (no chimney smoke, motes as
  pinpoints round the lantern, the flame a blob, nothing in the air); `KF1_A.jpg` was not on disk, so A is
  judged from pass 10 A. The vista round's pictures and the Saatli design (in progress) were not available.
- **Species and weather truth** for the Aegean October–November 2004 are from general knowledge; FX9 and
  FX12 each start with a sourced research note.
- **Performance numbers** in T4 are targets, not measurements; the owner's PC is the only place they can be
  measured.

---

## 6. Sources

Craft and practice:
- Rachel Quitevis, "Controlled Chaos: 12 Principles of Design for VFX", GDC session listing —
  https://schedule.gdconf.com/session/controlled-chaos-12-principles-of-design-for-vfx/914747
- VFX Apprentice, artistic principles of game VFX (shape, value, colour, timing) —
  https://www.vfxapprentice.com/blog/five-artistic-principles-gaming-vfx
- Readable chaos in effects (block out value, scale, silhouette, timing first) —
  https://studios-groundzero.pages.dev/journal/readable-chaos
- Mikkel Gjøl, Mikkel Svendsen, "Low Complexity, High Fidelity: INSIDE Rendering", GDC 2016 —
  https://gdcvault.com/play/1023783/contactUs ; write-up https://80.lv/articles/the-rendering-of-inside-low-complexity-high-fidelity
- Playdead, "The Lighting of INSIDE" — https://blog.playdead.com/articles/the_lighting_of_inside/lighting_of_inside.html
- "The Art of Ori and the Will of the Wisps", GDC — https://www.gdcvault.com/play/1027375/contactUs ;
  readable layered hit effects in 2D: https://www.orithegame.com/rockpapershotgun-how-animation-powers-ori-and-the-will-of-the-wisps/
- Bill Rockenbeck, "Blowing from the West: Simulating Wind in Ghost of Tsushima", GDC 2021 —
  https://gdcvault.com/play/1027350/Blowing-from-the-West-Simulating ; summary
  https://gamedeveloper.com/design/using-vorticles-to-simulate-wind-in-i-ghost-of-tsushima-i-
- Eric Wohllaib, "Procedural Grass in Ghost of Tsushima", GDC — https://gdcvault.com/play/1027214/contactUs
- Sucker Punch on the game's effects — https://blog.playstation.com/?p=345372 ;
  https://80.lv/articles/insights-into-building-vfx-for-ghost-of-tsushima/
- Fire in real time: NVIDIA GPU Gems ch. 6 — https://developer.nvidia.com/gpugems/GPUGems/gpugems_ch06.html ;
  flipbook variation practice — https://realtimevfx.com/t/looking-for-some-tips-for-creating-realistic-fire-effects-in-real-time-vfx/28143

Physics of flames:
- Chen et al., "Frequency and Phase Characteristics of Candle Flame Oscillation", Sci. Rep. 2019 —
  https://www.ncbi.nlm.nih.gov/pmc/articles/PMC6344522/
- Gergely et al., "Flickering candle flames and their collective behavior", Sci. Rep. 2020 —
  https://www.ncbi.nlm.nih.gov/pmc/articles/PMC7719181/ ; https://arxiv.org/abs/2207.02019

Engine (Unreal):
- Niagara determinism and fixed tick (why we keep randomness in the core) —
  https://dev.epicgames.com/documentation/unreal-engine/caching-and-reusing-your-system
- Niagara effect types and budget scaling (the model for our tier table) —
  https://dev.epicgames.com/documentation/unreal-engine/performance-budgeting-using-effect-types-in-niagara-for-unreal-engine
- Heterogeneous volumes (refused for play) —
  https://dev.epicgames.com/documentation/en-us/unreal-engine/heterogeneous-volumes-in-unreal-engine
- Height fog and volumetric fog: as gathered by the vista round, `docs/design/vistas/research_depth-in-games.md`.

Accessibility standards:
- Xbox Accessibility Guideline 117, visual distractions and motion settings —
  https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/117
- Xbox Accessibility Guideline 118, photosensitivity —
  https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/118

Project evidence: `previews/kf1/PASSES.md`, `pass_10_A.jpg`, `pass_10_B.jpg`, `pass_11_B.jpg`;
`previews/demo1/unreal_gecenin_icinde_ogle.jpg`; `previews/character/motion/lale_strip_strike_120hz.png`;
`pipeline/_explore/hour_light/BLIND_ROUND1.md`; `Sunturn/Source/Sunturn/Core/st_particles.h`, `st_frame.h`,
`st_hourlight.h`; `docs/TECH_SPEC.md` §9; `docs/UE_API_FACTS.md`; `docs/handoff/briefs/kf1_pc_round.md`,
`feel_lab.md`; `docs/handoff/pc_runs/2026-11-27/REPORT.md`; `docs/quality/art-environment.md` (WP5, WP14–16).
