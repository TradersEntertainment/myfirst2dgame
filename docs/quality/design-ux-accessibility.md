# Oyun tasarımı, arayüz ve erişilebilirlik — kalite çıtası, denetim, iş paketleri
# Game design, interface and accessibility — the bar, the audit, the work packages

Game-design director's audit, 2026-11-27 (night), for `docs/QUALITY_BAR.md` and `docs/quality/GAP_PLAN.md`.
Scope: the player's hours — first ten minutes, teaching without words, pacing, puzzle and action standards,
saving, length and return, optional depth, the interface as an instrument, first run, accessibility, glyphs,
error states, playtesting. Marks: **[S]** sourced (list at the end), **[D]** my deduction or arithmetic,
**[P]** a starting value to test. Neighbouring audits own their parts and are cross-referenced, not repeated:
brightness and the first sixty seconds (`camera-cinematics.md` P8, P9), subtitle and caption *style*
(`audio.md` V3), flash and motion meters (`vfx-atmosphere.md` FX1, FX13, V9).

> **Sahibi için (Türkçe özet).** Mekaniğin kuralları ve "nezaket" kanıtları (hiçbir bulmacada sıkışma yok,
> ölüm yok, kaybedilen tek şey sopadaki ateş) bu sınıftaki en iyi oyunların seviyesinde ve otomatik testlerle
> kanıtlanıyor; bu büyük bir güç. Eksik olan, oyuncunun saatleri: ilk on dakika tek kasaba için yeniden
> yazılmadı; öğretme sırası hâlâ dünya turuna göre; ipucu merdiveninin son basamağı yok; renk körü bir oyuncu
> yedi saat renginden ikisini karıştırıyor — üstelik sabah ile akşam tarafını, yani karaltı taktiğinin kendisini
> (ölçtüm: döteranopide gece ile şafak, ΔE 11); ayarlar menüsünde tek bir erişilebilirlik seçeneği yok; kolda X
> tuşu iki iş görüyor, klavyede J hem vuruş hem defter; günlük hâlâ Kapadokya'lı; kayıt ve "kaldığım yer"
> kuralı yazılmadı; gerçek insanlarla oyun testi programı yok. 14 iş paketi öneriyorum; ilk üçü (ajanların
> göremediğini ölçen araçlar, kontrol sözleşmesi, saat renklerinin erişilebilirliği) bu gece başlayabilir.
> Reddedilecekler de listede: zorluk seçimi ekranı, harita işaretçileri, toplanabilir sayaçlar, yazılı öğretici.

---

## 1. The bar (testable statements)

The game is short (7–9 hours [P]), side-on, one town, a heroine 190 px tall in a 1080 p frame (KF1 A measures
≈ 190 px, `previews/kf1/pass_10_A.jpg`), a world in which only light has colour, made by one owner and agents.
"Finished" in my discipline means: a stranger plays the first hour without a word of instruction, never stops
because the game failed them, can play it with their body and senses as they are, and wants to come back
tomorrow evening. Each line below is pass / fail; an absent one is what makes a reviewer write "unfinished".

### 1.1 The first ten minutes and teaching without words
- **D1** Control within 60 s of a warm launch, 90 s on first run (with `camera-cinematics.md` C31). No
  "press any key" screen.
- **D2** Every verb is taught in a **safe space first** (failure impossible or free), then **tested** once,
  then **twisted** once, in that order, each in its own screen-width [D; S: Limbo talk].
- **D3** No text instruction appears unless the player has failed to use a verb for a measured time:
  a contextual glyph (never a sentence) appears after **8 s** idle in a teaching space [P], and is retired for
  good after **2 successful uses**. The rules card (ACTION App. A) lives only in the pause menu.
- **D4** In the first ten minutes, 4 of 5 first-time players (humans, §1.12) jump within 10 s unprompted, find
  the pole's strike in Son Tur without a prompt, and can say what a kept flame does after P2 ("the cat came for
  her supper under the lantern"). Measured, not assumed.
- **D5** **Teach before test** is machine-checked: every hour distinction, verb and rule a progress condition
  depends on has been shown in a safe context earlier on every route (validator rule, §3 DX5).
- **D6** A required hour distinction is **cross-side** (morning versus evening) unless the scene holds an
  object that states the hour (clock face with its sun/moon aperture, a learned routine) — the lesson of
  `BLIND_ROUND1.md` (same-side distinctions: 0 of 5 read them unprompted) made into a rule.

### 1.2 Pacing, session and length
- **D7** A beat chart of the whole game exists and is regenerated from scene data: minutes of *think*, *move*,
  *walk / look*, *shiver*, *rest* per scene; no stretch of > 12 min without a change of mode [P]; one shiver per
  household arc; ACTION §7's rules (no iron within 3 min before a shiver) visible on the chart.
- **D8** A session unit exists and ends cleanly: one in-game **evening-to-morning** (or day) of 40–70 min [P]
  closes at a natural rest (Lale sleeps at his house; the calendar can turn), with an autosave and a line in her
  hand. A player can stop at any time with ≤ 2 min lost (D20).
- **D9** Total first playthrough 7–9 h [P], 100 % of the optional layer ≤ 12 h; no padding: no back-tracking
  run longer than 60 s without new content or a new route (the second pass of a street is new by design).

### 1.3 Puzzles (morning)
- **D10** Never stuck: the kindness properties K1–K11 hold and are proven by the validator (they are).
- **D11** No pixel hunting: every interactable that a progress condition needs is ≥ 24 px on its short side at
  1080 p in the play camera, lit or silhouetted, and announces itself by a prompt within reach; nothing required
  hides in the dark at 2 % luminance difference.
- **D12** A complete **hint ladder** with a last rung: the player can always obtain the next step without leaving
  the game; rungs are animal behaviour → instrument → his sketch → an explicit staged step on request. Timers are
  player-adjustable (off, normal, frequent).
- **D13** Fairness: every ★ puzzle's answer is observable before it is needed (witness exists, D5), wrong attempts
  always show something true (K8), and its median solve time in human tests lies in its authored band (★: 3–10
  min [P]); no puzzle has a "stuck > 10 min" rate above 20 % without a rung reaching it.

### 1.4 Action (evening)
- **D14** No death, no fail screen, the only loss is the pole's fire and a walk ≤ 20 s (A14; V20) — held.
- **D15** The critical path never needs a perfect grade (V19) and every set piece has a lower line (V22) — held.
- **D16** Assists are named neutrally, are never punished (no badge on the save, no lost secret), and can be
  changed at any time from pause (A14.6, [S: Celeste]).
- **D17** After **3** failures of the same leg the game *offers* (one quiet line in pause, never a pop-up) the
  relevant assist; after 5, the "atla" line (A14.6). Failure counts are per leg and reset on success.

### 1.5 Saving, checkpoints, resume
- **D18** Autosave at every checkpoint, at session end, on quit from pause and on window close; ≤ 2 min of play is
  ever lost, measured by a kill-at-random-frame test.
- **D19** Three save slots; a save indicator in the instrument style (a small lantern flame, bottom-right, ≥ 0.5
  s); no "do not turn off" text; a damaged save never costs settings (already in `st_save`).
- **D20** Resuming after days shows *where was I* without a recap screen: her last written line, Lokum looking at
  the current target, the journal opened on the active household for one beat if the gap was > 24 h [P].

### 1.6 Return, mastery, optional depth
- **D21** Mastery grows with fixed verbs: what the player can *read* grows (ACTION 1.3); perfect-grade rates
  rise over the game in tests (target: first evening ≤ 30 %, last ≥ 60 % [P]); every street has an upper line
  that a returning player can now take.
- **D22** The player always leaves a session with one open, named wish (a door they saw by day and want to try
  by night; a karaltı glimpsed; a household half-known) — written as a check on each session end in the beat
  chart.
- **D23** Optional depth without a checklist: secrets are found, never counted; the journal draws what was found
  (a sketch in his margins, a household page filling) and never shows "7 / 40" or empty slots.
- **D24** After the end: free return to any day and hour of the finished town (household select), with all
  verbs; no New Game+ remix.

### 1.7 The interface as an instrument
- **D25** No persistent HUD; everything on screen is diegetic or in the brass-instrument style (ART 10).
- **D26** Text body height (descender to ascender) ≥ **26 px at 1080 p** by default for everything readable in
  play and menus, ≥ 9 px (target 12) at 1280×800 [S: XAG 101, Steam Deck]; subtitles ≥ 46 px option [S: GAG];
  glyph letters meet the same minimum.
- **D27** Text contrast ≥ 4.5:1 against the actual pixels behind it in every shipped frame (halo or plate),
  measured on renders, not judged [S: XAG 102].
- **D28** Every action's glyph is derived from the live binding (rebinding changes prompts), for the last-used
  device, in Xbox, PlayStation and keyboard / mouse sets; one button never shows two verbs in one context.
- **D29** Pause opens within one frame, freezes everything including rumble, and offers: Devam, Defter,
  Ayarlar (Görüntü, Ses, Kontroller, Erişilebilirlik, Kolaylıklar), Kurallar, Kayıt yuvası, Çıkış — Turkish first.
- **D30** The astrolabe, the carried hour and Lokum's hour are readable at a glance in play: the hour on the pole
  must be knowable without reading a 6 px glass (option HUD echo, §DX3).

### 1.8 First run
- **D31** First run asks, in order and each skippable: language (exists) → text size and subtitles (with live
  preview) → brightness (`camera-cinematics.md` P9) → sound range (headphones / speakers / night) → the device
  found ("Kol algılandı" with its glyph set). ≤ 90 s total.

### 1.9 Accessibility (to published guidelines: GAG basic + intermediate, XAG, APX)
- **D32** Full remapping of pad and keyboard / mouse, every action, conflicts refused, per-context.
- **D33** Every hold has a toggle / two-tap alternative ("Basılı tut yerine dokun", A14.6), including the
  astrolabe raise (LT) and put-out (0.6 s).
- **D34** The seven hour bands are separable by **something other than hue** at play size: a mark (engraved
  sign) on glass and lens, mote drift, sound; cross-side pairs are separable in protanopia, deuteranopia,
  tritanopia and greyscale simulation (ΔE00 ≥ 20 on the swatch set and the mark always present) [P].
- **D35** Every gameplay-relevant sound has a visual equivalent and every gameplay-relevant visual a sound
  (karaltı reach: lean + rumble + sound; the shiver's "one new sound" has a caption option).
- **D36** Options for: subtitle size / background / speaker, sound captions, text size (3 steps), handwriting
  shown as print, screen shake 0–10, camera kicks, breath dolly, flashes reduced, motion reduced, rumble
  categories and strength, game speed 70–100 %, timing windows, hint frequency, astrolabe numerals, HUD echo.
- **D37** One-handed play is possible on keyboard (left or right hand preset) and on pad with a preset that
  needs no simultaneous face + stick press ("Kendiliğinden çakma" exists; extend).
- **D38** Cognitive load: at most one new idea per teaching space; the journal recalls what is known about
  each household; nothing time-pressured in the morning; the rules card is reachable from pause.
- **D39** No more than 3 large flashes per second anywhere (`vfx-atmosphere.md` T5); the setting cannot be
  overridden by authored scenes.

### 1.10 Error states
- **D40** Controller disconnect pauses within one frame with a panel naming the device and the glyph to resume;
  device change re-skins prompts within one frame; focus loss pauses and silences rumble (exists in the shell
  for rumble).
- **D41** Save write failure, full disk, missing language file, audio device loss each have a Turkish-first
  message in the instrument style and a way on; no engine dialog, no magenta, no English-only text.

### 1.11 Glyphs and language
- **D42** Keys are bound by physical position (Turkish F and Q layouts both play) and the glyph shows the key's
  printed letter on the player's layout [?: engine support, see §5].
- **D43** Turkish typographic correctness everywhere (İ/ı casing — `st_loc` does this), English as complete.

### 1.12 Playtesting and measurement
- **D44** Every milestone that changes the first hour is played by **5 new humans** who have never seen it,
  silent observation + think-aloud, with the same measures each round (time to each verb, stuck episodes > 60 s,
  hint rung reached, failures per leg, quit points, "would you play another hour?").
- **D45** The core records a local, opt-in session log (events, no personal data), replayable by `st_sim`, and a
  tool turns logs into stuck maps and beat timelines over level strips.
- **D46** Before humans, agents judge with instruments (strips, meters, colour-vision sheets, blind viewers,
  headless bot players); no claim of readability rests on the author's eye.

---

## 2. The audit (what exists tonight)

State: **fine** · **in progress** (in hand tonight, named) · **under-scoped** · **weak** · **missing**.

| # | Item | State | Evidence |
|---|---|---|---|
| A1 | Kindness, never stuck (K1–K11), validator proofs | **fine** | `MECHANIC.md` §7; validator V1–V25 in M1 (`core2__m1-data-rules.md`); `st_sim --solve-all`, `--soak 300 --recover` PASS (`core2__m3-world-sim.md`) |
| A2 | Death-free action, two lines, assists list | **fine** | `ACTION.md` A14, V19–V22; A14.6 Kolaylıklar |
| A3 | Feel forgiveness (coyote, buffers, corner correction, void cut) | **fine** (on paper), **in progress** (feel lab phase A) | `ACTION.md` §2.3; `test_body`/`test_feel` in M3's 277 tests; `briefs/feel_lab.md` |
| A4 | Rumble map, KBM substitutes, haptic options | **fine** (design), **in progress** (phase 0 on the owner's pad) | `ACTION.md` §6.1, §6.5, §6.6; `briefs/feel_lab_pc_round0.md` |
| A5 | First ten minutes | **under-scoped** | `ACTION.md` §1.3 has ten lines in the journey frame; no beat-by-beat script, no prompt policy, no measures; P's re-plot for one town not done (`DIRECTOR_NOTES.md` §6–7, contest entry `saatli/entry_A-dial.md` only) |
| A6 | Teaching order | **weak** | `MECHANIC.md` §6 teaches across P, I, IV, IX, X, XII (countries); one-town structure retires that order; no teach-before-test check exists in the validator |
| A7 | Same-side hour readability as a puzzle rule | **missing** (lesson known) | `BLIND_ROUND1.md`: day-in-day 0 / 5 unprompted; not yet a design or validator rule |
| A8 | Hint ladder | **under-scoped** | `MECHANIC.md` R11.3: look → crane 20 s → walk 45 s (only while following) → socket pulse / notch → sketch; no last rung, no player control of timing, no definition of "progress"; previews `astrolabe_6_hint_pulse`, `_7_hint_notch` exist |
| A9 | Action failure ladder | **under-scoped** | A14.6: "atla" after five failures; no offer of the assist at 3, no per-leg counter spec |
| A10 | Pacing rules (action) | **fine** for action | `ACTION.md` §7 (eleven rules) |
| A11 | Pacing of the whole game, session unit, total length | **in progress, under-scoped** | ≈ 9 h table in `entry_A-dial.md` §1 (contest entry, not signed); no beat chart, no session-end rule, no tool |
| A12 | What brings the player back | **weak** | the forty-day calendar is in the entry (strong hook); not designed as session-end wishes; no rule |
| A13 | Progression / mastery with fixed verbs | **fine** (principle) | `ACTION.md` §1.3 "what she can read grows", §2.6 upper lines; no targets measured yet |
| A14 | Optional depth without checklist | **under-scoped** | DIRECTION §4.6 "secret for those who look" in every screen-width; journal still shows postcards as empty slots (`previews/ui/journal_postcards_tr.png`: empty frames for Japonya, Kuzey) = a checklist |
| A15 | Journal | **weak** (wrong frame) | `journal_map_tr`, `journal_pages_tr`: a world dial with countries I–XII and Kapadokya pages; nothing for households, people, what is known |
| A16 | Saving and checkpoints | **under-scoped** | `st_save` robust (corruption fuzz 1500 rounds; settings survive) — fine; but one file `Saved/SunturnSave.json`, no slots, checkpoints only "between action lists" (`CORE_ARCHITECTURE.md` §7.5, §10.8), no save-on-quit rule, no loss budget, no indicator, no resume rule |
| A17 | Pause menu | **weak** | `previews/ui/pause_menu_tr.png`: Devam, Dil, Anlatım dili, Altyazılar, Görüntü kalitesi, five volumes, Çıkış. No controls, no accessibility, no assists, no rules card, no slots; heading "I · KAPADOKYA" (journey frame) |
| A18 | Quit confirmation | **fine** | `pause_quit_confirm_tr.png`: defaults to "Hayır" |
| A19 | Settings model | **missing** for access | `st_platform.h:85` `Settings`: language, voice, subtitles, quality, volumes, on_twos, debug, safe_mode — not one field from ACTION §6.6 or A14.6 exists yet |
| A20 | Controls: one button, two verbs | **weak** (bug in data) | `st_ui.cpp:375–376`: pad Strike = X **and** Interact = X; director decided B for hands (`core2__m4` header) but the table is unchanged; `prompts_controls_gamepad_tr.png` shows "X Vur · X Kullan" |
| A21 | Controls: keyboard conflicts | **weak** (bug in data) | `st_ui.cpp:382` Journal = **J**, but ACTION §2.2 Strike = **J**, Book = **N**; `:381` Hurry = Shift while ACTION has Shift = *walk*; glyphs are a hard-coded table, not read from bindings |
| A22 | Rebinding, physical keys, glyph sets | **missing** | ACTION §2.2 asks for full rebinding and physical-position keys "[?]"; no input map in core; glyphs Xbox letters + keys only; no PlayStation set; no Steam Deck check |
| A23 | Hold versus toggle | **under-scoped** | "Basılı tut yerine dokun" in A14.6 covers strike-holds; astrolabe raise (LT hold, R10) and put-out (0.6 s) not named |
| A24 | Colour-blind safety of the seven bands | **missing**, measured here | MECHANIC R7.1 colours, simulated (Machado 2009, CIELAB ΔE76, swatches): normal vision predawn↔blue **17.5**; deuteranopia night↔**dawn 11.1**, sunset↔evening 16.5; protanopia predawn↔blue 11.5, night↔**day 12.1**; tritanopia dawn↔**sunset 8.5**. Three of these pairs cross the morning/evening side that karaltı tactics depend on (R7.5). `vfx-atmosphere.md` V9 found the drift untested |
| A25 | Carried hour legible at 190 px | **missing** | the pole's hood glass names the hour (ACTION §2.4); at 190 px the hood is ≈ 6–8 px [D]; KF1 A shows Lale as a dark silhouette on a dark wall, the hood not separable |
| A26 | Text sizes | **weak** | ART §10 "body 26–30 px, nothing under 22 px" (em size, not body height); `st_ui.cpp:655` prompt labels 25 px, `:1082` notebook subtitle 29 px — below XAG 26 px body height and far below the 46 px subtitle option; no text-size setting |
| A27 | Text contrast over the picture | **weak** | `prompts_controls_gamepad_tr.png`: bone labels with halo over a pale day haze, visibly low contrast; nothing measures it |
| A28 | Handwriting legibility | **under-scoped** | ART §10: grandfather's and Lale's lines are hand-lettered images; `notebook_needs_subtitle` (`st_ui.cpp:897`) shows a print line only when voice ≠ text language, so a Turkish player with Turkish voice reads cursive only |
| A29 | Subtitles and sound captions | **under-scoped** (owned by audio V3) | `audio.md` row 19; the shiver's "one new sound" (DIRECTION §2b.3) is lost to deaf players without captions |
| A30 | Brightness / first run | **in progress** (camera P8, P9) | `language_first_run_tr.png` exists (fine); brightness, sound range, device detection absent |
| A31 | Flash / motion safety | **in progress** (vfx FX13) | ACTION §6.3 caps kicks; 2-frame emissive flash on strikes (§6.5) needs the meter |
| A32 | Error states | **missing** | none designed; PC report: Esc did not quit in round 6 (fixed round 8), no disconnect handling beyond rumble stop (`feel_lab_pc_round0.md`) |
| A33 | Playtesting with humans | **missing** | blind *agent* viewers exist (`BLIND_ROUND1.md`, `character/ROUND1_PROTOCOL.md` §3); feel lab asks the owner six questions (`feel_lab.md` "What to ask"); the maquette has never been played by anyone (HANDOFF §2d) |
| A34 | Telemetry / session log | **missing** | `st_sim` replays solution scripts and soaks; the demo replay records measures (`briefs/demo1_replay.md`); no player event log, no stuck map |
| A35 | Tools for agents to judge UX | **weak** | `st_ui_preview` + `pipeline/ui/render_previews.py` render every UI screen in both languages (fine, strong base); no text-size meter, no contrast meter, no CVD sheet, no binding linter, no beat strip |
| A36 | Astrolabe readability | **in progress** | eight states rendered; no numbers by design; no numeral option for players who cannot learn a 24 h ring; selector ↑/↓ glyph only "until first used" — fine |
| A37 | Interface tone | **fine** | contact sheet: quiet, adult, correct Turkish casing; no mascots; retired fonts noted |

---

## 3. Work packages (ordered; each ready to brief)

Order: tools first (agents cannot judge my discipline by eye), then the contracts that cost most to change late
(controls, band access), then the player's first hour, then the systems, then people.

### DX1 · `ux-judging-kit` — meters and sheets that let an agent judge UX (impact 9 · cost 3)
**Needs:** nothing; starts tonight. **Writes:** `pipeline/ux/` and `pipeline/tests/test_ux.py` only.
**Deliverables** (Python, `/opt/sunturn/venv`, each with a README and a self-test on planted failures):
1. `text_meter.py` — reads `st_ui_preview` draw-list dumps, computes each text run's **body height** from font
   metrics, flags < 26 px at 1080 p and < 9 px (warn < 12) when scaled to 1280×800; glyph letters included.
2. `contrast_meter.py` — composites a UI dump over a real render (KF1, previz), samples the pixels under each
   glyph box (inner 80 %), reports the WCAG ratio of text colour (with its halo) against the 10th-percentile
   worst background; fails < 4.5:1.
3. `cvd_sheet.py` — any image or swatch list → a 2×3 sheet: normal, protan, deutan, tritan (Machado 2009 at
   severity 1.0), greyscale, and a 25 % downscale; plus `band_matrix.py`: ΔE00 matrix of the seven bands under
   each simulation, highlighting cross-side pairs (R7.5).
4. `binding_lint.py` — reads the input map (DX2) and the glyph table, reports any context where one physical
   input carries two actions, any action without a binding on either device, and any keyboard binding that sits
   under the wrong hand per ACTION §2.2's hand rule.
5. `beat_strip.py` — from a beat list (JSON: scene, mode, minutes) draws a horizontal timeline of the game
   coloured by mode, with intensity curve, shiver marks and ACTION §7 violations (iron within 3 min of a shiver).
**Done means:** each tool catches its planted failure (a 20 px label, a 3:1 label, the predawn/blue pair, the
current X/X and J/J conflicts, a planted iron lane before a shiver); run on tonight's `previews/ui/` it produces a
report the director can read in two minutes.
**Owner will no longer say:** "Kimse yazıların okunup okunmadığına bakmadı mı?"

### DX2 · `controls-contract` — one input map, rebinding, glyphs from bindings (impact 9 · cost 4)
**Needs:** ACTION.md §2.2 (signed); DX1's `binding_lint.py` (can run in parallel). **Writes:** `Core/st_input.*`
(new), `Core/st_ui.cpp` glyph table, `Data/input.json`, tests; shell patch requests as a brief, not edits.
**Deliverables:**
- `Data/input.json`: contexts (play-ground, play-air, taper-in-hand, astrolabe-raised, at-lokum, at-socket,
  menu, notebook) × actions × default bindings for pad and KBM, exactly ACTION §2.2; physical key codes.
- `st_input`: context resolution, rebinding with conflict refusal per context, hold / toggle / two-tap mode per
  action (astrolabe raise and put-out included, D33), left- and right-hand keyboard presets and a pad one-hand
  preset (D37), serialisation into the save's settings; native tests named by rule.
- Glyph sets: Xbox, PlayStation (shapes drawn as engraved vectors, no vendor artwork), generic pad, keyboard
  with printed letters, mouse; `ui_glyph_spec` replaced by "glyph of the current binding of action A in
  context C on device D". Fix the two bugs now: Interact = B / E; Journal = N, walk = Shift.
- A rebinding screen rendered by `render_previews.py` in TR and EN, keyboard and pad.
- A short engine-facts question for the PC helper: physical-key binding in Enhanced Input and the printed
  label for a Turkish F layout (D42), recorded in `docs/ue_api_facts.json` before shell work.
**Done means:** `binding_lint` reports 0 conflicts on defaults and on 1000 random rebinding sequences; prompts in
previews change when a binding changes; a test proves no action can be left unbound by the UI.
**Owner will no longer say:** "Kolda aynı tuş iki şey yapıyor" / "Tuşları değiştiremiyorum."

### DX3 · `hour-band-access` — the hour readable without hue, and the carried hour at a glance (impact 10 · cost 4)
**Needs:** DX1 (`cvd_sheet`, `band_matrix`); coordinate with `vfx-atmosphere.md` V9 (mote drift) and the art
director (glass design). **Writes:** `docs/design/HOUR_MARKS.md`, previz renders in `previews/ux/bands/`,
`Core/st_ui*` HUD echo, settings fields.
**Deliverables:**
- **Seven hour marks**: one engraved sign per band, drawn as his own maker's marks (e.g. phases of the sun and
  moon on a horizon line: below-horizon moon, thin crescent rising, half sun, full sun, half sun setting, sun
  gone with a star, crescent high) — shapes legible at 12 px, distinct in silhouette. Etched on every glass
  (lantern panes, hood collar, lens rim) at all times (diegetic, so not an option), and in the journal legend.
- **Band colour revision proposal** to separate the failing pairs (predawn/blue in normal vision; night/dawn,
  sunset/evening in deutan; night/day in protan; dawn/sunset in tritan) using lightness as well as hue, with
  the matrix before and after; the art director decides; marks ship regardless.
- **HUD echo** (option "Taşınan saat", default on for the first evening, then off [P]): a 28 px engraved mark
  and arc tick beside the astrolabe's rest position while the pole or a taper carries fire.
- **Option "Saat rakamları"**: numerals on the astrolabe ring (6, 12, 18, 24) for players who cannot learn the
  ring; off by default.
- Renders: KF1 A and three maquette frames with marks, through `cvd_sheet` at play size.
**Done means:** every cross-side pair is distinguishable in all four simulations by mark alone (blind agents
5/5 name morning vs evening side from a cropped flame at play size); `band_matrix` before/after attached; the
director signs the colours.
**Owner will no longer say:** "Renk körü bir arkadaşım sabahı akşamdan ayıramadı."

### DX4 · `first-hour-script` — the first ten minutes and the first hour, beat by beat (impact 10 · cost 4)
**Needs:** the Saatli design workflow's signed documents (SAATLI / SLICE_V3, task 19) for P's re-plot;
`camera-cinematics.md` P8 for seconds 0–60. Can start the method and the measures tonight.
**Writes:** `docs/design/FIRST_HOUR.md`, strips in `previews/ux/first_hour/`.
**Deliverables:**
- A second-by-second sheet from the bus to the end of Son Tur, then minute-by-minute to the end of the first
  reunion: for every verb and every rule its **safe / test / twist** spaces (D2), the camera framing that shows
  the cause, the sound that confirms, the prompt policy (D3) and its exact idle timer.
- The "no word" audit: every word on screen in the first hour listed with its reason (notebook, title card,
  context glyph) — anything else removed.
- A teaching map for the whole game in the one-town frame, replacing `MECHANIC.md` §6's country order: one new
  idea per household arc, the hand's growth per evening.
- Storyboard strips (previz) of the ten teaching spaces through the play camera at 1080 p.
- The measures (D4) and the pass line for the first human round (DX13).
**Done means:** every verb and rule of the first hour appears in the sheet with three spaces; DX5's validator
accepts the teaching data; three blind agents shown the strips in order describe the jump, the strike and
"the cat comes because of the lantern's hour" without the rules card.
**Owner will no longer say:** "Oyunu ilk açan biri ne yapacağını bilmiyor."

### DX5 · `teach-before-test` — validator rules for fair teaching (impact 8 · cost 3)
**Needs:** M1 validator (done); DX4's teaching map. **Writes:** `Core/st_validate*` additions, `native/tests/`,
`docs/DATA_FORMATS.md` §(validator) entries.
**Deliverables:** data fields `teaches: [concept]` on safe spaces and `requires: [concept]` on progress
conditions; concepts named in a closed list (verbs, R-rules, band distinctions, karaltı rules); new checks:
**V26** every required concept is taught on every route before it is required; **V27** a required hour
distinction within one side of the day (R7.5) needs an hour-stating object in the anchor's frame (D6); **V28**
no teaching space contains an open progress condition or iron (ACTION §7.2). Native tests with planted failures.
**Done means:** the three rules reject their planted cases; the sandbox and calibration chapters pass; the
validator report lists the teaching order it found.
**Owner will no longer say:** "Bunu daha önce hiç göstermedin ki."

### DX6 · `hint-ladder` — never stuck, never told too early (impact 9 · cost 4)
**Needs:** `MECHANIC.md` R11.3; `st_world` (M3, done); DX2 for the request input. **Writes:** `docs/design/
HINTS.md`, `Core/st_hint.*`, tests, notebook data.
**Deliverables:**
- A definition of **progress** (a latch, a new hour delivered to an anchor, a new area) and of **stalled time**
  (seconds of play since progress while inside the current target's zone; pause and notebook excluded).
- The ladder: 0 the place (staging) · 1 Lokum looks (always) · 2 cranes (20 s) · 3 hint walk (45 s; also when
  he is settled: he gets up and goes, then returns) · 4 the instrument (socket pulse / notch on raise) · 5 his
  sketch washed in the needed band · **6 on request only**: "Dedemin notu" in the notebook — three staged
  lines in his voice for this puzzle (what to look at; what hour it needs; how to bring it), revealed one per
  press, never automatic. Timers scaled by the option *İpucu*: Kapalı / Olağan / Sık (×1.6 / ×1 / ×0.5).
- The action side: per-leg failure counter, the assist offer at 3 (one pause line), "atla" at 5 (A14.6).
- Tests: a stalled-bot in `st_sim` (wanders, never solves) reaches rung 5 on every ★ puzzle within the bands;
  rung 6 text exists for every ★ puzzle in both languages (data check).
**Done means:** bot run reports rung timings per puzzle; no ★ puzzle lacks rung 6; option round-trips in save.
**Owner will no longer say:** "Takıldım ve oyun bana hiç yardım etmedi" — nor "çok erken söyledi."

### DX7 · `save-and-resume` — loss budget, slots, indicator, "where was I" (impact 8 · cost 3)
**Needs:** `st_save` (done), M3 Game facade. **Writes:** `Core/st_save*`, `Core/st_game*` (checkpoint
policy only, through the core team), tests, `docs/DATA_FORMATS.md` §7.
**Deliverables:** three slots + an autosave per slot; checkpoint triggers (each latch, each household arc
beat, session end, entering a new lane, pause-quit, window close); mid-action-list saving through a resumable
snapshot or, where impossible, the last checkpoint ≤ 2 min back; the lantern indicator (UI widget + preview);
the resume beat of D20; the post-game household select (D24) as save data.
**Tests:** `st_sim --kill-random N` kills at random frames over the three chapters, reloads, and reports lost play
seconds (p95 ≤ 120 s) and invariant holds; slot round-trip; indicator never during a cutscene start.
**Done means:** the kill test passes; previews of the slot screen and indicator in both languages.
**Owner will no longer say:** "Kapattım, yarım saatim gitti."

### DX8 · `settings-and-access` — the full options model and its screens (impact 9 · cost 5)
**Needs:** DX2 (bindings), DX3 (band options), audio V3 spec, vfx FX13 toggles, camera P9 brightness.
**Writes:** `Core/st_platform.h` Settings (through the core team), `Core/st_ui_menus.cpp`, loc keys, tests,
previews.
**Deliverables:**
- The Settings struct with every option of D36 and ACTION §6.6 / A14.6, with defaults, ranges and sanitising;
  save round-trip; each option wired to the core value it changes (a table: option → consumer → test).
- Pause rebuilt (D29): Devam · Defter · Ayarlar (Görüntü, Ses, Kontroller, Erişilebilirlik, Kolaylıklar) ·
  Kurallar (ACTION App. A) · Kayıt · Çıkış; each option with a one-line description and a live preview where
  it shows something (text size, subtitle box, shake demo, rumble test pulse).
- Text size in three steps (100 / 125 / 150 %) scaling every UI text and glyph; subtitles up to ≥ 46 px;
  "El yazısını düz yazıyla göster" (print line under every hand-lettered line, any language).
- Presets: "Önerilen", "Hareket hassasiyeti" (no shake, no kicks, no dolly, reduced motion), "Tek el",
  "Görme" (largest text, marks + HUD echo, captions) — presets set values, never lock them.
**Done means:** `text_meter` and `contrast_meter` pass on every menu preview at every text size; every option
has a test proving its consumer reacts; previews in TR / EN.
**Owner will no longer say:** "Erişilebilirlik ayarları nerede?"

### DX9 · `ui-legibility-pass` — the instrument at size, over the real picture (impact 8 · cost 3)
**Needs:** DX1; KF1 frames (in hand tonight); fonts decision (done: EB Garamond). **Writes:** `Core/st_ui*`
constants, `docs/ART_DIRECTION.md` §10 numbers (with the art director), previews.
**Deliverables:** raise prompt labels and subtitles to D26 sizes (body height), ART §10 rewritten in body-height
terms; a contrast rule for text over the picture (stronger halo, or a breath of shade drawn as a soft engraved
plate under prompt rows by day only); glyph ring and letters ≥ 26 px body; safe area 90 %; layouts at 16:9,
21:9, 16:10 and 1280×800; prompts placed above the thing so they never cover Lale at 190 px; renders of all
prompt and menu screens over KF1 A / B and a day maquette frame (not over procedural skylines).
**Done means:** 0 failures from both meters across all previews at all four layouts; three blind agents read
every prompt in a 1280×800 downscale.
**Owner will no longer say:** "Yazılar çok küçük, gündüz görünmüyor."

### DX10 · `first-run` — from launch to the first line, set up for this player (impact 7 · cost 2)
**Needs:** DX8 (options exist), camera P8 / P9 (brightness screen, the opening timing). **Writes:** `Core/st_ui_menus`,
previews, a section in `docs/design/FIRST_HOUR.md`.
**Deliverables:** the D31 sequence in the instrument style, each step skippable with one button and
remembered (`language_chosen` exists; add `first_run_done`); text-size step shows a live notebook line; sound
range step plays one bell and one whisper; device step names the found pad or keyboard and shows its glyph set;
a "change later in Ayarlar" line once; a timing sheet ≤ 90 s with the camera director.
**Done means:** previews of every step TR / EN; the timing sheet totals ≤ 90 s; nothing in it fails the meters.
**Owner will no longer say:** "İlk açılışta ayarları bulamadım, ekran karanlıktı."

### DX11 · `town-ledger` — the journal for one town, depth without a checklist (impact 8 · cost 4)
**Needs:** the signed Saatli design (households, map); DX3 marks. **Writes:** `docs/design/LEDGER.md`,
`Core/st_ui_menus.cpp` journal pages, previews.
**Deliverables:** retire the countries map, the country pages and the postcard slots; new sections:
**Kadran** (the tower face as the town map: households placed, numerals lit after reunions, Lale's position,
Lokum's), **Haneler** (one page per person: what she has seen of the morning soul and the evening one, as small
graphite sketches that appear when observed — never a list of tasks, never empty frames), **Saatler** (the band
legend with the marks), **Kurallar**, and his margins, where found secrets appear as his sketches (D23). A rule:
no counts, no "?" placeholders, no percentage.
**Done means:** previews of every page in both languages over final-look paper; a blind agent asked "what is
left to do?" answers from people ("I don't know what the baker lost") and not from a count.
**Owner will no longer say:** "Günlük hâlâ eski oyunu gösteriyor" / "Toplanacak şeyler liste gibi."

### DX12 · `pacing-length-return` — the beat chart, the session unit, the next-evening hook (impact 8 · cost 3)
**Needs:** DX1 `beat_strip.py`; the Saatli design. **Writes:** `docs/design/PACING.md`, `Data/beats.json`,
`previews/ux/beat_strip.png`.
**Deliverables:** the whole game as beats (≈ 9 h, D9), mode per beat, the session units (D8) and what each ends
on (rest, written line, an open wish, D22); the intensity curve of evenings (density of iron, karaltılar) and
mornings (puzzle size); the mastery targets per evening (D21); the post-game household select (D24); the list of
second-pass changes per street that make a return new (D9). Checks drawn on the strip: ≤ 12 min without a mode
change, shiver spacing, ACTION §7 rules.
**Done means:** the strip renders with zero rule violations or each violation signed by the director; every
session end names its wish.
**Owner will no longer say:** "Bir yerden sonra sıkıldım" / "Ertesi akşam neden geri döneyim?"

### DX13 · `error-states` — disconnects, failures, device changes (impact 6 · cost 2)
**Needs:** DX2 (device model), DX8 (menus). **Writes:** `Core/st_ui_menus`, loc keys, shell patch request brief.
**Deliverables:** the D40–D41 states as UI with previews: pad disconnected (pause, glyph to resume, keyboard
works meanwhile), device switched (prompt re-skin), save failed / disk full (retry, continue without saving,
quit), missing loc key (falls back to Turkish, already in `st_loc`), audio device lost (continue silently, note
in pause); shell requests: disconnect event, save write result.
**Done means:** each state previewed TR / EN; a core test for each transition; the PC helper triggers a
disconnect in an unattended run where the API allows and captures the frame.
**Owner will no longer say:** "Kolun pili bitti, oyun bir şey demedi."

### DX14 · `playtest-programme` — agents first, then real people, every milestone (impact 9 · cost 4)
**Needs:** M3 (done) for logs; the first playable scene for humans. Phase 0 starts tonight on the maquette.
**Writes:** `docs/design/PLAYTEST.md`, `Core/st_telemetry.*` (local log), `pipeline/ux/stuck_map.py`,
`docs/handoff/playtests/<date>/`.
**Deliverables:**
- `st_telemetry`: opt-in local JSON log of events (verb used, hint rung reached, progress, failure per leg,
  pause, option changed, quit) with game time; no personal data; replayable through `st_sim`.
- `stuck_map.py`: logs → heat map of stalled seconds over level strips + a per-player timeline (beat colours).
- Phase 0 (agents): headless bot players in `st_sim` (wanderer, greedy, button-masher) for stuck states and
  hint timings; blind vision agents shown first-hour strips (DX4).
- Phase 1 (humans, D44): the protocol (recruit five per round: two adults who rarely play, two who play
  platformers, one with a disability that touches the round), a Turkish script for the observer that never
  helps, the fixed measures and the last three questions of `feel_lab.md`, consent text, how the owner runs it
  at home with a friend and a phone camera, and how the logs come back to the repository.
**Done means:** phase 0 report on the maquette with a stuck map; the protocol reviewed by a "first-time
observer" agent; the first human round scheduled at the first dressed scene.
**Owner will no longer say:** "Bunu hiç kimse oynamadı mı?"

---

## 4. Refuse (AAA habits that would hurt this game)

- **A difficulty choice at the start** (Kolay / Normal / Zor). Assists, changeable any time, do this better and
  never ask a stranger to judge themselves before playing.
- **Waypoints, quest markers, a mini-map, objective text.** Lokum's attention and the tower face are the way.
- **Collectible counters, empty slots, "7 / 40", completion percentages, achievements that list secrets.**
  Secrets are found, never counted (D23). Platform achievements, if any, mark story beats only.
- **Text tutorials, tooltip walls, a controls splash on start.** One context glyph after idle, then nothing.
- **Fail screens, death animations, lives, health, score, grades, combo counters** (ACTION already refuses).
- **Unlockable verbs, skill trees, upgrades** to fake progression. The verbs are fixed; reading grows.
- **QTEs and button-mash prompts** at the shivers. The player causes them with the mechanic.
- **Real-time timers that run while the player thinks** (morning is never timed); **forced real-clock play**
  (the "start at your real hour" idea is an option at most).
- **Auto-hints that solve.** Rung 6 is on request and staged; no hint preview (DIRECTOR_NOTES §1).
- **Long logo chains, "press any key", engine splash** (camera P8).
- **Telemetry sent anywhere by default.** Logs are local and opt-in; the owner brings them back by hand.
- **Mouse aiming for the strike, analog-precision inputs.** Pad and keyboard share one skill ceiling (ACTION §2.2).
- **Building an English dub, a photo-mode-first feature list, New Game+ remixes, live-service hooks.** Scope.
- **Chasing every published guideline at once.** The bar is GAG basic + intermediate and XAG's applicable
  items; "advanced" items (screen reader for all menus, full audio description) are a later decision.

---

## 5. What I could not check

- No motion and no sound: I judged stills, data and code. Prompt fade timings, rumble, hit-stop and every
  sound-dependent bar item are unverified by me.
- The Saatli design is mid-workflow (contest entries only); the first-hour and pacing packages depend on it.
- The feel lab's current outputs (task 22) and the maquette have not been played by a person.
- My colour-vision numbers are swatch simulations (Machado 2009 matrices, CIELAB ΔE76) of the R7.1 hex values,
  not of rendered glass at play size; DX3 measures the rendered case.
- Whether Unreal 5.8 Enhanced Input binds by physical key and reports a localised key label (D42) — needs the
  PC helper and `docs/ue_api_facts.json`.
- Licensing of PlayStation-style button shapes: DX2 draws neutral engraved shapes; legal wording not checked.
- XAG 101's 26 px figure is from the current devdocs page; the older page did not show the number.

---

## 6. Sources

Published standards:
- Xbox Accessibility Guidelines 101 (text display; body-height method, 26 px at 1080 p) —
  https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/101 ;
  XAG 102 (contrast) — https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102 ;
  guideline index — https://learn.microsoft.com/en-us/gaming/accessibility/guidelines
- Game Accessibility Guidelines (basic / intermediate / advanced; subtitles ≥ 46 px option, ≤ 40 characters per
  line, two lines) — https://gameaccessibilityguidelines.com/
- Steam Deck compatibility review (smallest text ≥ 9 px at 1280×800, 12 px recommended) —
  https://partner.steamgames.com/doc/steamdeck/compat
- AbleGamers, Accessible Player Experiences (22 patterns, access and challenge) —
  https://accessible.games/accessible-player-experiences/access-patterns/ ; GDC talk
  https://gdcvault.com/play/1026394/Accessible-Player-Experiences-A-New
- Machado, Oliveira, Fernandes, "A Physiologically-based Model for Simulation of Color Vision Deficiency",
  IEEE TVCG 2009 (matrices used for A24).

Craft writing and talks:
- Celeste's Assist Mode, its naming and its revised statement — https://www.vice.com/en/article/celeste-assist-mode-change-and-accessibility ;
  https://www.gamedeveloper.com/design/check-out-i-celeste-s-i-remarkably-granular-assist-options
- Subtitles practice (Hamilton's limits as reported) — https://80.lv/articles/10-golden-rules-on-subtitles-for-games ;
  https://www.gamedeveloper.com/audio/how-to-do-subtitles-well-basics-and-good-practices
- Limbo at GDC Europe (Carlsen) on teaching through the player's own trial —
  https://www.gamedeveloper.com/game-platforms/gdc-europe-i-limbo-i-s-carlsen-on-making-players-your-worst-enemy-and-your-best-friend
- Ron Gilbert, puzzle dependency graphs — https://www.gamedeveloper.com/design/puzzle-dependency-graph-primer
- Low-spoiler, staged hints — https://www.gamedeveloper.com/design/how-and-why-to-write-low-spoiler-hints-for-adventure-games-
- An in-game hint system preferred over leaving for a walkthrough (Indiana Jones and the Great Circle) —
  https://80.lv/articles/indiana-jones-the-great-circle-director-on-its-hint-system/
- The project's own research digests (sources inside each): `docs/design/saatli/research_hub-design.md`
  (connected side-on worlds, landmarks, returns), `research_one-town.md`, `docs/design/action/` (feel, adult action).

Project evidence opened for this audit: `HANDOFF.md` §2d; `DIRECTION_V2.md`; `DIRECTOR_NOTES.md` §5–12;
`PREMISE_V3.md`; `ACTION.md` §1–7, A13–A14; `MECHANIC.md` R7, R10, R11, §4, §6, §7; `saatli/entry_A-dial.md` §1;
`pipeline/_explore/hour_light/BLIND_ROUND1.md`; `core2__m3-world-sim.md`, `core2__m4-ui-loc-save.md`;
`Core/st_ui.cpp` (glyph table, sizes), `Core/st_platform.h` (Settings), `DATA_FORMATS.md` §7; `ART_DIRECTION.md`
§10; `previews/ui/_contact_sheet.jpg`, `pause_menu_tr.png`, `prompts_controls_gamepad_tr.png`;
`previews/kf1/pass_10_A.jpg`, `pass_11_B.jpg`; `previews/demo1/start.png`; `briefs/feel_lab.md`,
`feel_lab_pc_round0.md`; `docs/quality/camera-cinematics.md`, `audio.md`, `vfx-atmosphere.md` (for hand-offs).
