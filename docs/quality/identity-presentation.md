# Kimlik ve sunum — kalite çıtası, denetim, iş paketleri
# Identity and presentation — the bar, the audit, the work packages

Creative director of identity's audit, 2026-11-27 (night), for `docs/QUALITY_BAR.md` and `docs/quality/GAP_PLAN.md`.
Scope: how the game presents itself before and around play — the two names and the wordmark, the logo animation,
key art, the main menu, pause and journal as objects, loading, the application icon, typography across game and
materials, the end credits' content, screenshots, the trailer, the store page, the demo for strangers, the voice of
every word outside the notebook, naming, and what the owner can show with pride tomorrow, next week and at launch.
Neighbours own their parts and are cross-referenced, not repeated: the first sixty seconds and the staging of title
card, chapter cards and credits roll (`camera-cinematics.md` P8, P10), photo mode and the capture pipeline (P12,
P13), the words of titles, glossary, content notes and store copy (`narrative-localisation.md` N-03, N-13, N-15),
pause-menu contents and settings (`design-ux-accessibility.md` A17–A22), the score and the chime rule
(`audio.md` M3, row 1). Marks: **[S]** sourced (list at the end), **[D]** my deduction, **[P]** a starting value
to test.

> **Sahibi için (Türkçe özet).** Oyunun kendini tanıttığı her şey bugün **yok** ya da eski görünümden kalma.
> Logo yok: "GÜNDÖNDÜ · SUNTURN" hiçbir yerde çizilmiş bir yazı olarak durmuyor. Ana menü yok: çekirdekte yalnızca
> duraklatma, günlük ve dil ekranı var. Uygulama simgesi yok (oyun bugün Unreal'in varsayılan simgesiyle açılır).
> Oyunun içindeki yazı tipleri hâlâ çocuksu yuvarlak Nunito ve Patrick Hand (EB Garamond'a geçiş kararlaştırıldı,
> yapılmadı). Arayüz ön izlemelerinin hepsi düz bir karton siluetin önünde ve dünya turunun bölümlerini anlatıyor.
> Mağaza sayfası, fragman planı, ekran görüntüsü listesi, kredi içeriği, yabancıya gösterilecek demo çerçevesi —
> hiçbiri yazılmadı. **Elde olan güçlü şeyler:** Lale'nin "kapak" karesi tanımlı (`LALE.md`: diz çökmüş, kibritle
> Lokum'un fenerini yakıyor) ve karakter stüdyosu onu taslak modelle bir kez çekti; KF1 B ("iki saat") gerçekten
> bir afiş gibi duruyor; ayrıca `measure.py` ve karakter panoları ajanların göremediğini ölçmeye başladı.
> Önerim: 17 iş paketi. İlk üçü bu gece başlayabilir: **ajanların bu alanı yargılayacağı araçlar**, **isim ve ses
> kuralları**, ve **yarın birine gururla gösterebileceğin tek sayfalık kart**. Senin kararın olan üç şey var
> (zevk ve para): stüdyonun adı ve işareti; mağazada başlığın hangi dille önde duracağı (varsayılanım: Türkçe önde,
> ikisi hep birlikte); logo ve kapak resmine bir insan tipograf / ressam için bütçe ayırıp ayırmamak.

---

## 1. The bar (testable statements)

The frame of reference: a short, side-on game of one town; a heroine about 190 px tall at 1080p; a hushed world in
which only light has colour; one owner, a director and agents. "Finished" in my discipline means: **every surface a
stranger meets before, around and after play looks like it was made by the same hand as the best frame of the game,
says the same thing in the same voice, and promises only what the game keeps.** When any of these is absent, a
player or a reviewer says "this is not finished" — usually in the first ten seconds, on a thumbnail.

### 1.1 Names and voice
- **I1.** The game has exactly one written form of its names, used everywhere (store, window title, executable
  metadata, menus, credits, files the player sees, trailer cards): **GÜNDÖNDÜ · SUNTURN** as the lock-up, *Gündöndü*
  in Turkish running text, *Sunturn* in English running text. A grep of every shipped string and every marketing file
  finds no other spelling ("Sunturn (Gündöndü)", "Gündöndü / Sunturn", "SUNTURN", "Gundondu" outside search aliases).
- **I2.** The double meaning is designed, not accidental: *gündöndü* is a folk name of the sunflower and reads as "the
  day turned"; *Sunturn* carries the second sense into English. One sentence in `NAMING.md` states which meanings the
  materials may lean on (the day turning; the seeds she cracks) and which they never illustrate (a literal sunflower
  mascot, a sun icon).
- **I3.** Every word outside the notebook (menus, prompts, store, trailer cards, credits, error messages, the demo's
  end card) passes the voice rules: no exclamation marks, no superlatives, no "epic / journey of a lifetime / cozy /
  relaxing / wholesome / magical", no second-person hype ("YOU must save…"), Turkish written first and natively,
  English written as English (not translated syntax). A lint over loc and marketing files enforces the banned list.
- **I4.** Things are named the same way in game, store and trailer: the karaltı is never "monster / enemy / shadow
  creature"; the pole is *tek nefes* / "the lamplighter's pole", never a "weapon"; striking is "striking lamps and
  iron", never "combat"; Lokum is never paired with Lale in a title, a tagline or a capsule (`GAME_BIBLE.md`).
- **I5.** The studio presents itself once and briefly: one mark, ≤ 3 s, skippable from the second launch; no engine
  splash (camera C31). Its name is the owner's choice and appears identically in credits, store and metadata.

### 1.2 The wordmark and its motion
- **I6.** A drawn wordmark exists as vector master (SVG + PDF) with: primary lock-up (both names), Turkish-only,
  English-only, a one-line horizontal and a stacked version, each in bone on dark and in ink on paper, plus a
  **small-size cut** (heavier hairlines, opened counters, enlarged diacritics) used below 300 px width.
- **I7.** The six diacritics of GÜNDÖNDÜ survive: at 184×69 (Steam's mid capsule) a blind reader transcribes the
  name with all umlauts; at 120×45 the mark is still recognised as the same mark as at 920×430 (blind match test,
  ≥ 4 of 5 viewers) [S: Steam small-capsule rule; D].
- **I8.** The mark belongs to the game's material world (engraved brass, a timekeeper's dial, lamp-black on laid
  paper; one serif's DNA) and could not be swapped onto another game: three blind viewers shown the mark alone
  name "old / clockmaking / Anatolian or Mediterranean / grown-up" rather than "fantasy / children / tech".
- **I9.** Contrast of the mark against its local background is ≥ 4.5:1 (relative luminance) in every capsule and
  ≥ 3:1 in the library hero area that carries no text by rule; measured, not judged [P].
- **I10.** The logo animation is 3–6 s, made of the game's own matter (a flame catching, an hour hand settling, ink
  drying — one idea), with its own one chosen sound, frame-identical at 24/30/60 fps; it never plays the theme's
  chime whole (audio M3).

### 1.3 Key art
- **I11.** There is **one** master key image, and it is the cover the character team defined (`LALE.md`, "The
  cover": the first dusk, Lale kneeling, a match cupped at Lokum's open lantern, the dead lighter on the cobbles),
  rendered from the game's own final assets in the game's own light — not a different painting promising a
  different game [S: Steam asks capsules to match the game].
- **I12.** It obeys the hushed palette: outside the lit regions the measured mean chroma stays within the game's
  surface limit (OKLCh C ≤ 0.065, as `pipeline/character` measures boards); the only saturated colours are the
  match flame, the lantern's hour, the sky's band and the tulip-red scarf.
- **I13.** It reads as a thumbnail: at 10 % size three blind viewers say "a woman / a light / an animal" (≥ 2 of 3
  name all three) and none says "children's game" (the project's standing blind question).
- **I14.** It is designed for every crop from the start: vertical master ≥ 6000 px tall with the face, the hands and
  the flame inside the 860×380 central safe area when scaled to the library hero; text-free plates for the hero; a
  wide plate for 920×430 and 1232×706; a separate small-capsule composition (mark + one flame), not a shrunk header
  [S: Steam library and store asset pages].
- **I15.** Two companion posters exist and stay subordinate: **the place** (KF1 B, "the two clocks") and **the
  evening** (the pole, a struck lamp's arc, a karaltı lifted — never struck), so the store promises both halves of
  the day.

### 1.4 Menus, pause, journal — screens as objects
- **I16.** The main menu is a **live scene of the game**, not a list on a backdrop: the workshop door and the tower
  lane at the hour of the player's save, flames moving, ambience playing, Lokum present; its few items are set in
  the interface's engraved style; nothing in it is a still image.
- **I17.** The menu shows progress without a counter: what the player restored (households' door lamps lit, the
  tower face's hours) is visible in the scene. A new player and a player at the last act see different menus.
- **I18.** A new game never stops on the menu before the first image (camera C31); "Continue" is the default and
  lands in play within 3 s on the target PC [P].
- **I19.** Pause holds the live frame (dimmed, softened, the flame still moving) and lays the instrument over it;
  there is no generic skyline or flat colour behind any screen (`previews/ui/_contact_sheet.jpg` today).
- **I20.** The journal is the **physical notebook** (laid paper, foxing, gutter, his and her hands as hand-lettered
  images, his pencil sketches), organised by the one town (households, hours, people), never by countries or as a
  checklist of empty frames.
- **I21.** Every screen-to-screen move has an authored transition (page turn, the instrument rising, a dip) with its
  sound; no screen pops in on a frame.
- **I22.** No interface element anywhere uses a rounded sans or a rounded "friendly" panel; no mascot; no
  celebratory sound (ART §10).

### 1.5 Loading, first launch, saving
- **I23.** No loading screen over 2 s appears in normal play on the target PC; where streaming needs time, the game
  holds a composed frame (a dip on the scene's darkest colour, one sound of the hour), never a spinner or a tip.
- **I24.** The first launch's shader / PSO preparation is a crafted screen (black, the first line's typography,
  a thin brass progress hairline, an honest estimate), never a frozen or white window.
- **I25.** The save indicator is one small engraved glyph in the game's language, shown ≥ 1 s, never a disc icon.

### 1.6 Application icon and presence on the machine
- **I26.** A Windows icon exists at 16, 24, 32, 48, 64, 128, 256 px, each size hinted by hand at ≤ 48 px; at 16 px
  it is still distinct from the engine's default and from neighbouring taskbar icons [P].
- **I27.** Steam's icons exist: shortcut icon 256 or 512 PNG/ICO, app icon 184×184 JPG [S: Steam community icons].
- **I28.** The window title, the executable's version info (product name, company, copyright) and the install
  folder use the names of I1; Turkish characters in titles and paths work on a Windows account with a Turkish user
  name (the owner's own machine is the test).

### 1.7 Typography system
- **I29.** One system: EB Garamond (OFL) for everything set in type in the game and in every material; two hands
  (grandfather's, Lale's) as hand-lettered images per line; the wordmark as drawing. No fourth face anywhere.
- **I30.** The shipped font folder contains exactly those files; Nunito, Patrick Hand and any other retired face are
  absent (a test fails the build otherwise).
- **I31.** Turkish typography is correct everywhere: İ/ı casing, Ş Ğ Ç Ö Ü in letter-spaced capitals without
  collisions, â î û where Turkish uses them; a specimen sheet renders every character in every size used.
- **I32.** A written type scale governs game (1080p and 4K), store images, trailer cards, credits and print, with
  tracking for capitals, line length and the halo rule (bone on picture, no box).
- **I33.** Every font's licence notice ships in the credits and in the folder.

### 1.8 Credits
- **I34.** Credits are content-complete: every person and agent role, every tool and generator whose output ships
  (3D generator, voice/sound generator, AI coding agents), every font licence, the engine's required notice (the
  EULA's exact wording, read and quoted), research sources for real places and crafts; Turkish first.
- **I35.** Credits are a scene (camera P10) and are reachable from the main menu at any time.

### 1.9 Screenshots
- **I36.** At least eight store screenshots exist (Steam's minimum is five), each a **real gameplay frame from the
  engine** — never a Blender previz frame, concept, or pre-rendered still — captured at 3840×2160 and delivered at
  1920×1080 minimum, 16:9 [S: Steam screenshot rules; camera C36].
- **I37.** The set covers: the town vista at a great hour; the mechanic (two hours in one frame); a morning puzzle;
  the evening in motion (a strike arc, a jump); a karaltı lifted; the notebook once; Lokum; a close of Lale lit by a
  practical. No debug overlay, no placeholder, no frame from the finale's payoffs.
- **I38.** At least four are marked suitable for all ages (Steam requires this for some placements) [S].
- **I39.** Each passes the blind "children's game?" question with "no" and the "what do you do in this game?"
  question with a verb the game really has.

### 1.10 Trailer
- **I40.** Two films are planned: a **gameplay trailer** (60–90 s, the first video on the page: Steam autoplays it,
  muted, and cuts its micro-trailer from it) and an **announcement teaser** (30–45 s) [S: Steam trailer doc; P].
- **I41.** The first six seconds read without sound and show a frame of play, not a logo; the mechanic (a flame
  keeping its hour) is understood by second 15; the title card comes at the end, with the release line [S: Lieu].
- **I42.** ≥ 70 % of the runtime is gameplay captured from the game with the game's camera; any cinematic shot is a
  shot the game itself plays (camera C36).
- **I43.** The cut has highs and lows (Lieu: "if a trailer feels high energy all the time, none of it will"); one
  quiet held frame with one new sound — the game's own grammar of the shiver.
- **I44.** It spoils no shiver's payoff and nothing of F (the lantern put out, the clock wound); it may show their
  setups. The chime is never heard whole (audio M3).
- **I45.** Music is the game's own theme (not the eleven retired pieces); loudness −14 LUFS integrated ±1, true peak
  ≤ −1 dBTP, a −23 LUFS broadcast master on request [P: common streaming practice].
- **I46.** A six-clip simulation of Steam's micro-trailer (six 1-second clips taken from across the first trailer)
  still looks like the game.

### 1.11 Store page and press
- **I47.** All store assets exist at Steam's sizes: header 920×430, small 462×174, main 1232×706, vertical 748×896,
  library capsule 600×900, library hero 3840×1240 (no text), library logo ≤ 1280×720 transparent, page background
  1438×810 [S: Steam store and library asset pages]; Turkish-localised capsules where the lock-up differs.
- **I48.** Short description (≤ 300 characters [P]) in Turkish and English leads with the premise and the game's real
  verbs; the long description shows (animated strips) before it tells; both pass the voice lint.
- **I49.** Twenty tags are chosen deliberately, none generic, checked against Steam's tag list [S].
- **I50.** The page carries an accurate AI-content disclosure for generated content that ships (3D models, sound,
  voice if any) and calm content notes (grief, death of a child, dementia) [S: Steam AI disclosure; narrative N39].
- **I51.** The page promises only what exists in the build it sells (see §5 "never promise").
- **I52.** A press kit page exists (fact sheet, the two posters, the wordmark files, eight screenshots, the trailer,
  a 100-word and a 300-word description in both languages, contact), downloadable as one archive.
- **I53.** A rendered mock of the store page at Steam's widths is reviewed before anything is uploaded.
- **I54.** Name clearance (both titles as trademarks in TR, EU, US) is done by a person before the store page is
  public; nothing about it is searched by agents.

### 1.12 The demo for strangers
- **I55.** The public demo is a cut of the real game (the opening and one evening), 20–40 minutes [P], with the same
  opening, menu and finish as the full game; never the white light maquette.
- **I56.** Its end is a composed held frame and one line in the game's voice with the wishlist link — never
  "THANK YOU FOR PLAYING!"; its title screen says whether and when the demo ends [S: Steam Next Fest tips].
- **I57.** It contains no debug key, no developer overlay, no missing-string marker; it runs from a non-ASCII path.
- **I58.** Its save carries into the full game, or the demo says plainly that it does not.

### 1.13 What the owner can show, and when
- **I59.** **Tomorrow:** one image and two sentences per language (a "card") that a stranger understands — what it
  is, for whom, how it feels — with no placeholder in it.
- **I60.** **Next week:** a 45–60 s mood film from previz and engine frames with the provisional lock-up, silence and
  ambience instead of retired music, and a one-page pitch in Turkish and English.
- **I61.** **At launch:** I1–I58 all pass; the "brand wall" (every surface on one sheet) looks like one hand.

---

## 2. The audit (what exists tonight)

States: **missing**, **weak**, **under-scoped** (in progress, but its brief does not reach the bar), **fine**.

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| 1 | The two names, one spelling | **weak** | Five spellings in use: `Sunturn.uproject` "Sunturn / Gündöndü"; `DefaultGame.ini` ProjectName=Sunturn; `KURULUM.md` "Sunturn (Gündöndü)"; `DIRECTION_V2.md` "Gündöndü / Sunturn"; `GAME_BIBLE.md` "GÜNDÖNDÜ · SUNTURN"; `OZET_TR.md` "Gündöndü" alone | The name is the first piece of identity; it drifts already |
| 2 | Meaning of the name | **missing** (as design) | Only the finale is titled "Gündöndü" (`CHAPTERS_V2.md` F2); the sunflower sense and her sunflower seeds (`DIRECTOR_NOTES.md` §9.4) are not tied anywhere | A free, deep motif left on the table |
| 3 | Wordmark / logo | **missing** | No file; the only title rendering is `title_saatli_tr.png` (letter-spaced Cormorant "SAATLİ" over a flat skyline); narrative row 34 asks for a both-language lock-up | Every capsule, the menu, the trailer end card need it |
| 4 | Logo animation, studio mark | **missing** | Camera P8 sets the policy (≤ 3 s, no engine splash); no studio name decided | The first seconds of every launch |
| 5 | Key art — which image | **fine** (defined) | `LALE.md` "The cover"; `DIRECTOR_NOTES.md` §9.8 "the cover frame comes first" | The right image, chosen by the character team |
| 6 | Key art — who makes the final | **missing** | No owner, no spec for resolution, crops, safe areas, colour limits; `previews/character/lale_taslak_0b/board_1920.jpg` key frame is a rehearsal with the draft model on a bare stage; `pc_render_farm.md` lists "key art" as a job without a brief | Without an owner the cover becomes "a nice render" in week 10 |
| 7 | Companion posters | **under-scoped** | `previews/kf1/KF1_B.jpg`: a real poster of the place (2.39:1, two verticals, the dead tower face, the pool) — but Lale ≈ 90 px tall, the sky an even field, far quarter still flat boxes (`PASSES.md` "study"); no evening poster at all | The store must promise the evening too (the owner asked for fun) |
| 8 | Main menu | **missing** | `Core/st_ui.h:57` `enum class MenuScreen { None, Pause, Journal, Language }` — no title screen, no main menu, no credits screen | The first screen a player sees after launch |
| 9 | Pause screen as an object | **weak** | `pause_menu_tr.png`: an item list on a generic silhouette skyline, heading "I · KAPADOKYA" (contents owned by design-ux A17) | Looks like a template |
| 10 | Journal / notebook | **weak** | `journal_map_tr`, `journal_pages_tr`, `journal_postcards_tr`: flat beige rectangles floating over the same skyline, countries I–XII, empty postcard frames; notebook pages lack binding, gutter depth, foxing | The only voice of the game presented as a form |
| 11 | All UI previews' backdrop | **weak** | `_contact_sheet.jpg`: 39 screens on one flat storybook skyline with a soft orange blob | Every UI picture shown today reads "prototype" |
| 12 | Loading / first launch / save indicator | **missing** | No design anywhere; UE5 first-run shader preparation not addressed | A frozen window on first launch is a reviewer's first sentence |
| 13 | Transitions between screens | **under-scoped** | `st_ui` blends the astrolabe in; camera P11 covers world cuts, not screen-to-screen | Pop-ins cheapen every screen |
| 14 | Application icon | **missing** | No `.ico` in the repository; the build ships Unreal's default icon; window title "Sunturn" | The icon is on the owner's taskbar every day |
| 15 | Typography — decision | **fine** | `core2__m4-ui-loc-save.md`: EB Garamond + Cedarville Cursive + Caveat adopted, Nunito / Patrick Hand retired; ART §10 sizes | Right faces |
| 16 | Typography — in the build | **weak** | `Content/Sunturn/Data/fonts/`: `ui.ttf` = Nunito, `hand.ttf` = Patrick Hand, `title.ttf` = Cormorant Garamond; `title_saatli_tr_gamefonts.png` shows "Duran Saat" in rounded Nunito under the serif | The engine still draws the retired, childish faces |
| 17 | Typography — system beyond the game | **missing** | No type scale for store, trailer, credits, print; ART §10 says hand lines are images "not a handwriting font" while the adopted set names two script fonts — unresolved | Materials will each invent their own |
| 18 | End credits — content | **missing** | Camera row 31 / P10 owns staging; narrative N-15 owns words; nobody owns the list of tools, generators, licences, engine notice | Legal and honesty, and a scene people watch |
| 19 | Screenshots | **missing** | None; only Blender previz (KF1) and probe captures (`pc_runs/.../auto*`) exist; Steam forbids pre-rendered stills as screenshots | KF1 cannot be a store screenshot |
| 20 | Capture tooling | **under-scoped** (owned by camera P13) | `-SunturnShot` at 1920×1080; no 4K, no deterministic sequence | Needed for I36, I42 |
| 21 | Trailer plan | **missing** | Nothing; music: all eleven pieces retire (`audio.md` row 1) | The most-watched asset of any game |
| 22 | Store page, tags, descriptions | **missing** | Narrative N-15 owns the words; nobody owns capsules, structure, tags, mock, disclosure | The first sentence and picture anyone sees |
| 23 | AI disclosure | **missing** | Tripo models, generated sounds and AI agents are all in the pipeline (`HANDOFF.md` §2b, §2d) | Required on Steam; an honest one is also a voice choice |
| 24 | Press kit | **missing** | — | Every journalist asks for it |
| 25 | Demo for strangers | **missing** | Only "Saat Bahçesi" (`Oyna.bat`), a white test rig that must never be called a demo (`DIRECTOR_NOTES.md` §2) | Next Fest and every first impression |
| 26 | Voice outside the notebook | **under-scoped** | Menu strings are quiet ("Devam et", "Oyundan çıkılsın mı?"); no written rules, no lint, no banned list for marketing | Store copy is where hype creeps in |
| 27 | Naming of things | **under-scoped** (glossary owned by narrative N-03) | karaltı / "shadow" / "dusk-shape" drift (narrative row 31); "Lale and Lokum" ban exists only in the bible | Consistency across store and game |
| 28 | Studio identity | **missing** | No studio name, mark, or web presence; owner's decision | Needed for credits, store, metadata |
| 29 | Name clearance | **missing** | Not checked (agents must not search the titles) | A rename after a store page is expensive |
| 30 | Something to show tomorrow | **weak** | KF1 A/B and the Lale board exist, but no single card a stranger understands; the eight Lale candidates (`lale_r1_sekiz_aday_ham_onizleme.jpg`) are A-pose models on black — not for showing | The owner's pride is a production input |
| 31 | Tools to judge this discipline blind | **under-scoped** | `pipeline/previz/kf1/measure.py` (frame values), `pipeline/character` boards with OKLCh palette, `_explore/hour_light/blind.py`; nothing renders thumbnails at store sizes, no store mock, no micro-trailer simulator, no type lint | Agents cannot see motion or a store page; they need instruments |
| 32 | Photo mode | **fine** (planned, camera P12) | — | Players' screenshots are marketing |

---

## 3. Work packages (ordered; each ready to brief)

Order: tools and rules first (cheap, unblock everything), then what the owner can show, then the marks, then the
screens, then the launch set. Costs: 1 = one agent one hour. Paths under `pipeline/identity/`, `docs/identity/`
and `previews/identity/` are proposed new homes.

### ID-1 · `identity-instruments` — tools to judge identity blind (impact 8, cost 3) — needs nothing
**Owner will no longer say:** "Did nobody look at how this looks on the store / on my taskbar?"
**Deliverables** (`pipeline/identity/`, Python with pillow/numpy, tests in `pipeline/tests/`):
1. `ladder.py IMAGE` — renders an image at every size it will live at (Steam 120×45, 184×69, 231×87, 462×174,
   920×430, 1232×706, 748×896, 600×900, 300×450; 16/32/48/256 icon; phone width 390 px; a 24" screen at 1 m
   simulated), on Steam's dark page colour and on white, into one sheet.
2. `brandwall.py` — one sheet with every identity surface side by side (wordmark variants, capsules, icon, menu,
   pause, journal, credits frame, trailer end card, screenshots) for the "one hand" judgement (I61).
3. `contrast.py` — the wordmark mask against its local background: luminance ratio, OKLCh chroma outside lit masks
   (I9, I12), with pass/fail against the numbers of §1.
4. `storemock.py` — an HTML/PNG mock of a store page and library page at Steam's layout widths from a manifest
   (capsules, screenshots, short description, tags), rendered to PNG headlessly so agents can see it.
5. `microtrailer.py VIDEO` — takes six 1 s clips evenly from a video (Steam's micro-trailer method) and a muted
   first-6-seconds strip, plus a shot-length histogram and integrated loudness / true peak (soundfile + a
   BS.1770 meter).
6. `typelint.py` — fails if a shipped font is not in the allowed list, if a loc or marketing string uses a banned
   word or "!" , or if a Turkish string upper-cases with the wrong i.
7. `blind_identity.md` — the blind-viewer protocol for identity (questions: "what kind of game, for whom, what do
   you do, what does it feel like, what is the name"), answers stored verbatim.
**Done means:** each tool runs on KF1_B.jpg, the contact sheet and one test video; unit tests for contrast,
loudness (against a known −23 LUFS tone), the micro-trailer cut points and the lint; a sample sheet per tool in
`previews/identity/_tools/`.

### ID-2 · `names-and-voice` — the names, the lock-up rule, the voice outside the notebook (impact 8, cost 2) — needs nothing
**Owner will no longer say:** "Why is the name written differently everywhere?"
**Deliverables:** `docs/identity/NAMING.md` (Turkish first): the canonical forms of I1; the default for the store
app name — **"Gündöndü · Sunturn"** with search aliases *Sunturn*, *Gundondu* (owner may veto); the meanings the
materials may use (I2); file, executable, window-title, company and copyright strings; the studio name slot (owner);
the voice rules of I3 with ten before/after examples in each language; the naming table of I4 linked to
narrative's glossary (N-03) rather than duplicating it; the "never pair Lale and Lokum in a title" rule.
A patch list (not applied by this package) for `Sunturn.uproject`, `DefaultGame.ini`, `KURULUM.md`, `CLAUDE.md`,
README headings. A banned-word list in `pipeline/identity/voice.json` for ID-1's lint.
**Done means:** the lint over `docs/`, loc files and `Content/Sunturn/Data` lists every deviation, and the
patch list covers each; two blind readers given only NAMING.md write a store sentence that passes the lint.

### ID-3 · `show-tomorrow-card` — one card the owner can show anyone tomorrow (impact 9, cost 1) — needs KF1 B (in hand)
**Owner will no longer say:** "I have nothing I can show my friend."
**Deliverables:** `previews/identity/kart_TR.jpg` and `card_EN.jpg` (1920×1080 and a 1080×1350 phone crop): KF1 B
regraded (sky given drawn cloud direction per the vista round if ready, otherwise as is), a **provisional** lock-up
set in EB Garamond capitals (clearly a working mark, not the drawn wordmark), and two sentences per language from
§6 drafts; a second card with the Lale board's key frame only if round 2's final model exists.
**Done means:** ID-1's ladder shows it reads on a phone; three blind viewers answer "for adults / atmospheric /
about a place and a loss" and none says "children"; the director signs; the owner gets it with a one-line Turkish
note that the mark is provisional.

### ID-4 · `typography-system` — one system, migrated (impact 8, cost 3) — needs ID-2
**Owner will no longer say:** "The letters in the game look childish."
**Deliverables:** `docs/identity/TYPE.md`: the faces (EB Garamond; the two hands — resolve ART §10's "images, not a
font": the hand fonts are the *drafting tool* for hand-lettered per-line images, never set live; the director
signs which); the type scale for 1080p and 4K game, store images, trailer cards, credits roll, print; tracking for
letter-spaced capitals; the halo rule; numerals (old-style in body, lining in the hour "05.17"); Turkish rules
(I31). A specimen sheet `previews/identity/type_specimen.png` with every Turkish character in every size. The
migration as a patch request for the integration step: `Data/fonts/` gets EB Garamond (regular, italic, medium
for small sizes), Nunito and Patrick Hand removed, licences copied, shell font table updated; a test in
`pipeline/tests/` that fails on any other font file (I30).
**Done means:** specimen passes a Turkish native reader's check (İ ı in capitals, Ş Ğ with cedilla/breve clear at
22 px); `typelint.py` green; the contact sheet re-rendered with the game fonts shows no rounded face.

### ID-5 · `wordmark` — GÜNDÖNDÜ · SUNTURN drawn (impact 9, cost 4) — needs ID-2, ID-4, ID-1
**Owner will no longer say:** "Our game has no logo."
**Deliverables:** three directions as boards (each: primary lock-up, Turkish-only, English-only, small cut, on KF1 B
and on paper), drawn as vectors from EB Garamond's skeleton or a hand-drawn engraved capital, e.g. (a) engraved
brass capitals with a dial hairline between the two names; (b) lamp-black capitals on laid paper with the
umlauts as two small struck dots of the same weight; (c) letter-spaced capitals where one diacritic (never a
gimmick) carries the hour's warmth. Selected direction finished as SVG/PDF masters with the full set of I6, a
construction sheet (grid, spacing, minimum sizes), clear-space rules, misuse examples. Budget option for the
owner: a human typographer refines the chosen direction (one decision, money).
**Done means:** I7 blind tests pass at 184×69 and 120×45; I8's three viewers' words recorded; I9 contrast passes on
every capsule mock; the director and the owner choose one direction.

### ID-6 · `key-art-cover` — the cover rendered as the game's master image (impact 10, cost 6) — needs Lale's round-2 final model and rig, Lokum's final model, KF1 set, the vista layers, `pc_render_farm.md`
**Owner will no longer say:** "Is that really our main character? It looks like a test render."
**Deliverables:** a staged Blender scene `pipeline/identity/keyart/cover/` from the game's own assets: Lale in pose 2
of `LALE.md` §9 (built by the motion team's pose data, not hand-posed), Lokum side-on, the dead lighter, the match
as the only key light, the dark town and one lit window out of focus, the true sky of the first dusk at 38.45° N;
renders on the PC farm: vertical master ≥ 4000×6000, a wide plate ≥ 7680×3240 for the header/main capsule/library
hero, text-free plates; a "finisher" pass in compositing only (grade, glow, grain, edge control), never painted-on
detail that the game lacks. Crop sheet for every Steam asset with safe areas (I14). An optional human paint-over
slot (owner's money decision) on the same plates.
**Done means:** ID-1 ladder, contrast and chroma pass (I12, I13); blind test of I13 passes; the face and hands sit
inside the 860×380 hero safe area; the character director confirms the pose and costume against `LALE.md`.

### ID-7 · `posters-place-and-evening` — the two companion images (impact 7, cost 4) — needs KF1 final, the feel lab's strike/arc look, a karaltı design
**Owner will no longer say:** "The store only shows a sad woman; where is the running and jumping?"
**Deliverables:** (a) **the place**: KF1 B finished as a poster (the vista round's layered quarter, cloud with
direction, the town's far windows as a constellation), 2.39:1 and 16:9 and vertical crops; (b) **the evening**:
one frame of the evening's language — Lale mid-vault on the pole, a struck lamp's arc in its hour, a karaltı lifted
by the hook end passing over its head (never struck), from engine or previz with final assets. Both in the
store-capsule crop sheet. Rules: (b) never reads as combat; no weapon pose aimed at a figure.
**Done means:** blind viewers shown (b) describe "running / jumping / lighting / a dark figure being freed", not
"fighting a monster" (≥ 2 of 3); the brand wall shows all three posters as one family.

### ID-8 · `logo-and-title-motion` — the wordmark's animation and the studio mark (impact 7, cost 3) — needs ID-5; camera P8; audio's theme sketch
**Owner will no longer say:** "The game starts like any other game."
**Deliverables:** one animation idea, 3–6 s, made of the game's matter (default proposal: a match strikes in the
dark, its light reveals the engraved lock-up, the flame settles to the lantern's hour colour), rendered as PNG
sequences at 1080p and 4K, 30 and 60 fps; one chosen sound (struck match, a breath of the town) from audio; the
studio mark ≤ 3 s; the frame-by-frame strip and an animatic with timings; the engine version as data for the
shell's opening sequence (camera P8 integrates it).
**Done means:** the strip reads as one idea in six frames; total from launch to the first image within camera
C31; the chime is absent; skippable after first launch; ID-1 `microtrailer.py` strip archived for review.

### ID-9 · `main-menu-scene` — the menu as a place in the game (impact 9, cost 5) — needs ID-4, ID-5, core M3 world, the workshop door set (KF1)
**Owner will no longer say:** "The menu is a list on a black screen."
**Deliverables:** `docs/identity/MENU.md`: the scene (the workshop door and the tower lane at the hour of the save;
first launch: 05:17 with his lantern; after reunions: their door lamps lit along the lane; after F: the morning);
the camera (a slow, authored drift, never a turntable); items (Devam / Yeni oyun / Ayarlar / Defter / Jenerik /
Çıkış, Turkish first) set in the engraved style at the lower left, keyboard, mouse and pad; transitions (I21) and
sounds; the "Continue lands in play within 3 s" rule. Core: `MenuScreen::Title` and `::Credits` added in `st_ui`,
the scene selection as chapter data, native tests; a previz render of three menu states (new, mid, end) and a
capture strip in the engine once wired.
**Done means:** the three states differ visibly on the brand wall; no still image in the scene; tests green; blind
viewers name the menu "a place in the game".

### ID-10 · `pause-and-journal-objects` — screens as crafted objects (impact 8, cost 4) — needs design-ux A17 contents, narrative's one-town structure, ID-4
**Owner will no longer say:** "The notebook looks like a form."
**Deliverables:** pause over the held, softened live frame (no skyline backdrop anywhere: the stand-in skyline in
`pipeline/ui/render_previews.py` replaced by KF1 frames for all previews); the journal as the physical notebook:
binding, gutter, foxing, page thickness at the edge, ribbon, his pencil sketches, organised by households, hours and
people of Saatli (narrative owns content), no empty frames as checklist; page-turn as a 0.4–0.6 s authored
transition with paper sound; a 4K detail sheet of the notebook object.
**Done means:** the contact sheet re-rendered over real frames shows no generic backdrop and no country; brand wall
passes "one hand"; design-ux and narrative sign the contents.

### ID-11 · `loading-firstrun-save` — no dead screen ever (impact 7, cost 3) — needs ID-4, the shell's packaging
**Owner will no longer say:** "On first launch it froze on a black window."
**Deliverables:** a measured list of every wait on the target PC (first-run shader / PSO preparation, level
streaming, save) from a packaged build (PC helper); the first-run preparation screen of I24; the composed hold of
I23; the save glyph of I25; patch requests for the shell; a test plan for a cold cache.
**Done means:** a packaged build on the owner's PC, cold cache, shows no white or frozen frame (frame capture every
0.5 s from launch to control); no wait > 2 s in play.

### ID-12 · `app-icon-and-os-presence` (impact 6, cost 2) — needs ID-5
**Owner will no longer say:** "The game has Unreal's icon on my taskbar."
**Deliverables:** the icon motif derived from the wordmark or the lantern (a single engraved flame in a brass ring
is the default), hand-hinted bitmaps at 16–256 px, `.ico` with all sizes, Steam shortcut 512 PNG and app 184 JPG;
window title, executable version info and install folder strings from NAMING.md, as shell / config patches; a
Turkish-user-name path test on the owner's PC.
**Done means:** ID-1 ladder at 16/24/32 px shows a distinct shape on light and dark taskbars; the packaged build
shows the icon and the title on the owner's machine (PC helper screenshot).

### ID-13 · `credits-content-and-legal` (impact 6, cost 2) — needs ID-2; camera P10 stages it; narrative N-15 words
**Owner will no longer say:** "Who made this? Did we credit the fonts and tools?"
**Deliverables:** `docs/identity/CREDITS.md`: the full content list of I34 in order, Turkish first (owner and studio;
director and agent roles named by discipline; the 3D generator, the sound/voice generator, the AI coding agents
stated plainly; every OFL font with its notice; the engine notice copied verbatim from the current EULA by a
person; real-place and craft research sources; thanks); the AI-content disclosure text for the store (drafted to
match Steam's form, which a person fills); `credits.json` in the core's format for the roll.
**Done means:** every font file and every generator in the pipeline appears in the list (a script cross-checks
`Data/fonts/` and the pipeline manifests); the owner reads and approves the human names.

### ID-14 · `screenshot-programme` (impact 8, cost 3) — needs camera P13 capture, the dressed first scene
**Owner will no longer say:** "The store screenshots look like a test."
**Deliverables:** `docs/identity/SCREENSHOTS.md`: twelve shots that must exist (I37), each a shot card (scene, hour,
player action, camera, the moment in the replay to capture, what must be in frame, what must not); capture rules
(engine only, 3840×2160 masters, no debug, UI only where it is the game's own instrument, TR and EN versions where
text shows); the selection rule (eight live on the page, four marked all ages); a replay file per shot so each can
be recaptured after art changes; ID-1 ladder and blind tests on the set.
**Done means:** the first four shots exist from the slice; each passes I39; the set on the store mock reads as one
game; none is a Blender frame.

### ID-15 · `trailer-plan` — the films, before any footage (impact 9, cost 4) — needs ID-5, ID-8, camera P13, audio's theme
**Owner will no longer say:** "Make a trailer" — and then "it doesn't feel like our game."
**Deliverables:** `docs/identity/TRAILERS.md`: (a) gameplay trailer 75 s [P] beat sheet — cold open on a play frame
(night street, the lantern, her hand), hook by 0:10 (a flame carried into another hour: the street changes),
morning (a puzzle of light), evening (run, vault, strike lamps, a karaltı lifted), the quiet held frame with one new
sound, the town alight, title card and release line at the end; (b) teaser 35 s; (c) the list of shots that must
exist in the game for these cuts (tagged in the screenshot programme's replay files); spoiler rules (I44); music
brief to audio (the theme's trailer edit with stems, no chime whole); loudness and delivery specs (I45; 4K 60 fps
master, 1080p H.264 for Steam); an **animatic now** from previz and existing captures with temp silence and
ambience, run through `microtrailer.py`.
**Done means:** the animatic's muted first six seconds and six-clip micro-trailer pass three blind viewers ("what do
you do in this game?" answered with the hour verb); the beat sheet signed by director, camera and audio.

### ID-16 · `store-press-demo` — the page, the kit, the demo's frame (impact 9, cost 5) — needs ID-5–7, ID-13–15, narrative N-15
**Owner will no longer say:** "What do we write on Steam? What do we give a journalist? What do strangers play?"
**Deliverables:** (1) the store set: every asset of I47 from ID-6/7 plates with the wordmark, Turkish variants, the
store mock; descriptions with narrative (drafts in §6 are the starting point), long description with three animated
strips (the mechanic, the evening, the town lighting up); 20 tags with reasons; content notes; the AI disclosure
from ID-13. (2) press kit (I52) as a static page and one archive. (3) `docs/identity/DEMO.md`: the public demo's
cut (opening + first evening), its title screen line about availability, its end frame and line, save carry-over
rule, a "strangers' checklist" (no debug key, non-ASCII path, cold-cache run, pad and keyboard), and its timing
against a festival window (owner's decision). (4) the name-clearance task written for a person (I54).
**Done means:** the store mock passes the brand wall and blind tests (a stranger reading only the mock says what
the game is, for whom, and one verb); lint green in both languages; the demo checklist passes on the owner's PC.

### ID-17 · `show-next-week-reel` — a 45–60 s mood film and one-page pitch (impact 8, cost 3) — needs ID-3, ID-5 direction, KF1, Lale round 2, ID-15 animatic
**Owner will no longer say:** "I can only show still pictures."
**Deliverables:** a short film from what exists (KF1 frames with slow camera moves, the backdrop study across hours,
the cover frame, the first engine frames, the first motion test of Lale) with the provisional lock-up at the end,
silence and real ambience (no retired music), Turkish-first cards; a one-page pitch PDF in both languages.
**Done means:** strips and loudness via ID-1; three blind viewers answer "for adults" and describe the light rule
in their own words; nothing in it is the white maquette or an A-pose.

---

## 4. Order and waves
1. **Tonight:** ID-1 (tools), ID-2 (names and voice), ID-3 (tomorrow's card). Cheap, no dependencies.
2. **This week:** ID-4 (type migration rides with the integration step), ID-5 (wordmark directions), ID-13 (credits
   list), ID-15 animatic part, ID-17 (reel).
3. **With the first dressed scene:** ID-6 (cover, needs Lale final), ID-7, ID-8, ID-9, ID-10, ID-11, ID-12, ID-14.
4. **Before any public page:** ID-16, name clearance, the owner's studio name.

## 5. Refuse (AAA habits that would hurt this game)
- **A "cinematic" trailer the game cannot play** (CG target renders, a different camera, fake action). Steam and
  players punish it, and it betrays a game whose truth is its light.
- **Key art painted in a different style** from the game, or a face close-up the game never shows. The cover is the
  game's own frame.
- **Review quotes, award laurels, "Wishlist now!" banners or feature bullets on capsules.** Steam forbids most of it;
  all of it is loud in a hushed game.
- **A menu with a 3D logo flying in, a particle storm, or an orchestral sting.** One flame is enough.
- **Loading-screen tips, lore cards and spinners.** Holds are composed frames.
- **Words:** "epic", "magical", "cozy", "relaxing", "wholesome", "unforgettable journey", "save the town",
  "monsters", "enemies", "combat", "boss", "combo system" in the store copy (the evening's fun is shown, not sold
  with genre words), comparisons to named games or books in our own copy.
- **Promises:** a length in hours before it is measured; "hand-painted" or "hand-crafted" for generated assets;
  "no AI"; "every choice matters"; "open world"; "replayable"; a release date before the vertical slice runs.
- **Spoilers:** the lantern put out, the clock wound, the second tea glass's meaning, any reunion's payoff, the chime
  whole.
- **A mascot icon** (a cute tortoise, a smiling sun, a sunflower) and Lokum next to Lale as a duo in any title.
- **More than one typeface family,** novelty Ottoman-style display faces, faux-calligraphy, gradients on type.
- **Showing the light maquette, A-poses, debug overlays or the storybook-era pictures to anyone outside the team.**
- **Ten trailers.** Two, well made.

## 6. Draft store words (starting point for narrative N-15; voice of I3)
**TR, kısa (≈ 290 karakter):** "Saat kulesi 05.17'de durdu. Dedesinin cenazesinden sonraki gece Saatli'ye dönen
Lale, onun son akşamını taşıyan bir fenerle, sabahı ile akşamı birbirinden kopmuş bir kasabayı yeniden dikiyor.
Ateş, yakıldığı saati unutmaz: ışığının değdiği her şey o saatte yaşar."
**EN, short (≈ 300 characters):** "The tower clock stopped at 5:17. The night after her grandfather's funeral, Lale
comes home carrying the last evening he lit — to a hillside town whose mornings and evenings have come apart. Fire
does not forget the hour it was lit: whatever its light touches lives by that hour."
**Card line (ID-3):** TR "Yetişkinler için, zaman, kayıp ve bırakmak üzerine yandan bakılan bir macera." /
EN "A side-on adventure for adults about time, loss and letting go."
**Tag candidates (check against Steam's list):** Atmospheric, Story Rich, Puzzle Platformer, Adventure, Platformer,
Puzzle, 2.5D, Emotional, Beautiful, Singleplayer, Exploration, Mystery, Female Protagonist, Narrative,
Side Scroller, Great Soundtrack (only if earned), Controller, Relaxing (refused), Cozy (refused).

## 7. What I could not check
- I did not hear any sound; the logo, menu and trailer sound briefs rest on `audio.md`'s judgement.
- Name clearance and the names' availability were not searched (project rule); a person must do it (I54).
- The Unreal EULA's current credits wording was not read; Steam's partner pages on the content survey and AI
  disclosure were read only through secondary reports.
- No engine frame of the new look exists yet; the screenshot and menu packages assume the KF1 set reaches the engine.
- Steam's short-description limit is "a few hundred characters" in Valve's text; 300 is my working cap.
- The sunflower sense of *gündöndü* is from my knowledge of Turkish (dictionary sense: ayçiçeği); a native check in
  ID-2 confirms it before any material leans on it.

## 8. Sources
- Steamworks, store graphical assets (sizes, capsule text rules, screenshot rules, all-ages marking):
  https://partner.steamgames.com/doc/store/assets/standard
- Steamworks, library assets (600×900 capsule, 3840×1240 hero without text, 860×380 safe area, logo):
  https://partner.steamgames.com/doc/store/assets/libraryassets
- Steamworks, community and client icons (shortcut 256/512, app icon 184×184):
  https://partner.steamgames.com/doc/store/assets/community
- Steamworks, trailers (first trailer is gameplay; micro-trailer from six 1-second clips):
  https://partner.steamgames.com/doc/store/trailer
- Steamworks, short description guidance: https://partner.steamgames.com/doc/store/page/description
- Steamworks, Next Fest tips (demo live early; say when the demo ends):
  https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest/tips
- Steamworks, tags: https://partner.steamgames.com/doc/store/tags
- Derek Lieu on trailer structure and restraint (secondary summaries; primary at derek-lieu.com):
  https://www.pcgamer.com/the-art-of-making-effective-game-trailers ;
  https://derek-lieu-yrd2.squarespace.com/blog/2023/4/23/more-trailer-editing-is-not-better-trailer-editing ;
  https://medium.com/@valadria/making-great-game-trailers-with-derek-lieu-c8b5b9243758
- Small-capsule legibility practice: https://presskit.gg/field-guides/steam-capsule-art-guide ;
  https://www.moddb.com/tutorials/one-image-to-rule-them-all-tips-for-your-games-small-capsule-on-steam
- Steam AI disclosure (2024 policy; January 2026 clarification):
  https://www.pcgamer.com/software/ai/steam-updates-ai-disclosure-form-to-specify-that-its-focused-on-ai-generated-content-that-is-consumed-by-players-not-efficiency-tools-used-behind-the-scenes/ ;
  https://www.videogameschronicle.com/news/steam-pages-will-now-disclose-which-games-use-ai-generated-content/
- Unreal Engine credits notice (forum and change log; the EULA itself must be read):
  https://www.unrealengine.com/en-US/eula-change-log/unreal ;
  https://forums.unrealengine.com/t/is-it-a-requirement-for-all-unreal-engine-games-to-display-the-logo/126426
- Menus and immersion: https://gamesradar.com/the-hidden-value-of-video-game-main-menus-and-the-design-secrets-that-compel-you-to-hit-play ;
  https://www.gamedeveloper.com/design/how-to-create-immersive-game-intros
- Project evidence: `previews/kf1/KF1_A.jpg`, `KF1_B.jpg`, `PASSES.md`; `previews/ui/_contact_sheet.jpg`,
  `title_saatli_tr_gamefonts.png`; `previews/character/lale_taslak_0b/board_1920.jpg`,
  `lale_r1_sekiz_aday_ham_onizleme.jpg`; `Sunturn/Content/Sunturn/Data/fonts/`; `Core/st_ui.h`;
  `docs/handoff/reports/core2__m4-ui-loc-save.md`; `docs/design/character/LALE.md`; sibling audits in `docs/quality/`.
