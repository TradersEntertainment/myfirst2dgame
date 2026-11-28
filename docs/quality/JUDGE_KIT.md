# Yargı takımı · The judge kit (`pipeline/judge/`)

*Paket Q01 (GAP_PLAN 1. sıra), brief `docs/handoff/briefs/quality/judge-kit.md`. 2026-11-27 gecesi; inceleme
bulgularından sonra 2026-11-28'de düzeltildi (`docs/handoff/reports/quality__judge-kit.md`).*

## Türkçe özet

Ajanlar hareketi izleyemez, sesi duyamaz. Bu yüzden "güzel oynuyor", "gece okunuyor" artık yazarın sözüyle
kabul edilmiyor: her bitti/bitmedi kararı (QUALITY_BAR §0 madde 2) bu takımdan geçer. Tek kütüphane, tek
sayfa biçimi (`*_report.jpg` + `*_report.json`, eşikler `thresholds.json` içinde, her biri bir QUALITY_BAR
maddesine bağlı, [P] = altın dilimde yeniden ayarlanacak başlangıç değeri), tek şerit motoru (resim dizisi,
video, çekirdek dökümü), tek kör izleyici protokolü. Üstüne altı disiplin ölçeri: **kare** (değer, renk,
ölü bant, gök–duvar), **efekt** (titreme, flaş, sıçrama, altı piksel), **hareket** (ayak kayması, sıçrama,
ağırlık, ikizlik, yay, içe girme), **ses** (yerel BS.1770 ölçer, tekrar bulucu, ezgi doğrulayıcı, sahibin kör
A/B sayfası `listen.html`), **arayüz** (yazı boyu, kontrast, renk körlüğü, tuş çakışması), **metin** (satır,
hece, ses süresi, yasaklı ve emekli sözcükler, Türkçe dizgi, çeviri anahtarları).

Bu gece ne buldu: KF1 A'nın en alt iki onda biri ölü bant (sokak, 0.17 / 0.17) — artık elle çizilmiş bölge
dosyası olmadan da bulunuyor; KF1 B'de piksellerin %99'u tek mavi bantta ve gök (0.33) duvardan (0.30) parlak;
A da tek renkli (%97 mavi), bunu sanat denetimi yazmamıştı. 320 pikselde B'de Lale duvarından yeterince
ayrılmıyor (ΔL 0.072 < 0.08); A'da sınırda (0.088).
Saat bantlarında tan öncesi / mavi saat çifti normal görüşte bile çok yakın (12.8 ΔE00) ve renk körlüğünde
4.5–7.2'ye düşüyor. Eski `st_ui.cpp` sürümündeki X/X ve J/J çakışmalarını buluyor; bugünkü dosyada yalnız
klavyede Esc'nin usturlapta hem "geri" hem "duraklat" olması kaldı (karar girdi paketinin). Kasaba sessizliği
yatağı 27.4 saniye: oyunda döngülenirse 120 saniye kuralını çiğner. Yerelleştirmede 7 emekli dize (Mavi Saat,
Mercek, Kartpostal, Test Garden, Grandpa). Defterdeki Kapadokya, Hıdır, Mansur, Japonya, Shōkei… emekli
değil, STORY_V3'e göre "sonraki kasabalar için ayrılmış": yalnız uyarı, sayfayı düşürmez.

Ses dosyaları `Sunturn/SourceAssets/audio/` altında (ambience, loops, music, sfx, tuned, ui);
`Sunturn/Content` içinde ses yok.

Kör tur: KF1 A için beş izleyicilik paket hazır (`previews/judge/blind_kf1/`); bu oturumda yeni ajan açma
aracı yoktu, turu yönetmen çalıştıracak (`RUN.md`). Puanlayıcı artık bütün sözcükle sayıyor ("kızıl" kız
değil), olumsuzu ayırıyor ("çocuklar için değil" yasaklı değil), her niyeti kendi sorusunda ve Bölüm 1 / 2
ayrı sayıyor ve geçme çizgileri var (kadın ≥ 4/5 kendiliğinden, adam ≤ 1/5).
**28 Kasım onarımı:** ilk gerçek turda puanlayıcı yanıldı ("1.5" numarasını 1. soru sandı, komşu kadını Lale
saydı). Artık izleyicinin kendi numaralandırmasını okuyor, okuyamazsa kırmızı satırla ve hata koduyla duruyor;
kimlik sorularını doğru kişiye bağlıyor (emin olamazsa "belirsiz", asla geçti değil); her cümleyi sayfaya tam
basıyor. Gerçek turun yeni sayıları elle sayımla aynı: Lale'yi kadın diyen 0/5, adam 5/5. 104 test yeşil.

---

## How to run (from `pipeline/`, Python `/opt/sunturn/venv/bin/python`)

Every tool writes `<out>_report.jpg` (look at it) and `<out>_report.json` (every number, every check with
its QUALITY_BAR id) and exits 1 if any check fails. Use `nice -n 10` and `OMP_NUM_THREADS=2` on the shared machine.

| Tool | Command | What it proves | Planted-fault test (result tonight) | Limits |
|---|---|---|---|---|
| sheet | (library) `judge.sheet.Sheet` | one report format; red/green against `thresholds.json` | `test_sheet_writes_jpg_and_json` | a check is only as good as its threshold; [P] values are starting values |
| strip | `python -m judge strip --images 'd/*.png' --dt 0.0333 --out P` · `--video f.mp4 --dt 0.25` · `--dump core.json --t0 2.3 --t1 3.9 --dt 0.0333` | N frames at fixed dt: contact sheet, onion skin, silhouettes at 194 px and 40 px, spacing chart, timing bar with events | `TestStrip` (masks, events, 40 px row height, alpha masks) | silhouettes of **pictures** are estimated against the median frame and break when light moves (see `samples/strip_video_motiontest`); give RGBA frames (film transparency) for anything gated. Tracked points exist only for dumps |
| frame | `python -m judge frame img.jpg --out P [--regions r.json] [--night\|--day]` | A-2…A-4: mean/p5/p98 L, row and column bands, chroma map, largest 30° hue band, light hues ≥ 1.5 %, **the light is the most saturated thing** (p99 chroma in the light region over p99 elsewhere; light estimated as the brightest 0.5 % when not given), detail density with rest/detail %, **detail on focal + play regions over the frame mean**, dead bands, sky vs wall, five-value 160 px thumbnail, **320 px legibility of each focal region** (its p10 or p90 against a ring around it, ≥ 0.08 L [P]), screen-width strip. Regions file keys: `sky`, `wall`, `layers`, `focal` (`{"lale": {"rects": [...], "polarity": "dark"}}`), `play`, `light` | clean synthetic night passes; planted flat street → dead tenths [8, 9]; one blue → share 1.00; bright sky → +0.062 L; **KF1_A.jpg with no regions file → dead tenths [8, 9]** (selftest case); a louder green poster beats the light → fail; a faint figure at 320 px → fail | estimated sky = per column the unbroken run from the top edge that is smooth at composition and fine scale, within 0.05 L of the top rows, never below 0.6 of the height (a dark empty street is never sky); the lower four tenths are always judged for dead bands; detail = composition-scale band-pass of L (≈ 8–24 px at 1920 wide), [P]; wall estimation is crude; focal, play and layer checks need a regions file (what the focal point *is* is a design fact, not something to estimate); nothing here reads meaning (a blank sign passes; whether Lale reads as a woman is the blind round's question) |
| fx | `python -m judge fx flicker --images … --dt 1/60 --region flame=x0,y0,x1,y1 --region wall=… --out P` · `fx flash --video …` · `fx pop …` · `fx sixpx --image f.jpg --crop a=… --px 6` | FX-2 idle flicker amplitude in 0.5–3 Hz, peak frequency, light/glass/wall correlation; FX-8 flashes per second (WCAG 2.3.1-style); pops; the six-pixel blind sheet | 2 Hz sinusoid read as **2.000 Hz**; 5 Hz strobe → **5 flashes/s, fail**; 2 Hz strobe → 2, pass; light snap found at **frame 50** | flash meter is an approximation (16×9 tiles, 25 % area, no red-flash rule); the regions are given by hand; no real flame clip exists yet to calibrate the 8 % idle mark |
| motion | `python -m judge motion core_dump.json --out P [--settle-dump step.json --t-stop 1.67 --design braid=0.9 …] [--window 2.3,3.9 …]` | M-1 foot drift per contact (loop 5 mm / transition 15 mm), M-2 pops at clip changes (step minus local trend; charmotion's raw ±15-frame jump beside it), M-4 pelvis bob and head lag, M-6 left/right twin, M-5 spring frequency / settle / residual (tip angle **in the chain parent's frame**: head for braid and strands, pelvis for the coat; period from zero crossings, extrema ≥ 20 % of the first swing as a cross-check), penetrations against body capsules (whole dump and per `--window`); strips | sliding foot → **19.4 mm, fail**; 100 mm pop → **99.6 mm on hand_l, fail**; twin legs → fail; jelly braid → 5 half swings, fail; **stored core step dump (`judge/fixtures/core_step_braid.json.gz`) → braid 0.491 Hz, 35.4°, 2 half swings = charmotion's 0.492 / 35.4 / 2**; head lag on a synthetic 50 / 100 ms lag → 50 / 100 ms; on the stored keyed dump (`fixtures/keyed_proto_body.json.gz`) every walk/run contact and every raw pop agree with charmotion within 10 % (test) | definitions vs `charmotion.measure`: contact = ball < 5 cm, \|vy\| < 0.25 m/s, ≥ 0.05 s (same); drift = X **and Z** extent (charmotion X only; the strike's right foot reads 28.2 mm vs 8.6 mm because it slides sideways); pop = step minus local trend within ±3 frames, root removed (charmotion: raw max step within ±15 frames; both are on the sheet); penetrations equal charmotion's in the same windows (104 run, 81 jump; 257 over the whole dump). A spring that never swings through rest has no frequency (n/a, the coat on tonight's core); the core braid's 0.49 Hz rests on a third, slow crossing (half periods 0.58 s and 1.45 s), so read the half periods on the sheet. Head lag 0 ms on the core is real: its head follows the pelvis rigidly (head − pelvis height varies 0.7 mm in the walk). Capsules are the prototype's; frame-rate parity and hand-to-grip distance not built |
| audio | `python -m judge audio report cap.wav [--events ev.json] --kind mix\|voice\|bed --out P` (a **bed** is judged on −24 ± 2 LUFS [P] and on its own loop length ≥ 120 s) · `audio repeat bed.ogg [--capture]` · `audio phrase take.wav --score theme.musicxml` · `audio listen --a x.wav --b y.wav --out d/listen.html` | S-9 / S-7 loudness (native BS.1770-4: K-weighting, gating, LRA, 4× true peak) under an event timeline; S-4 repeats < 120 s; S-5 phrase intervals in cents; the owner's offline Turkish-first A/B page with answers saved as JSON | −23 LUFS tone reads **−23.00**; 0 dBFS 997 Hz reads −3.01 (spec); K-weighting coefficients equal BS.1770-4's at 48 kHz; agrees with ffmpeg ebur128 within 0.15 LU; looped 30 s bed → similarity **1.00 at 30.0 s, fail**; fresh bed 0.18; phrase +20 cents on note 4 → **20.0 c, fail** | pitch = strongest partial: wrong for real bells (strike note); per-bus loudness needs stems; voice detector and tone probe not built; the A/B page embeds the clips (large file) and was syntax-checked, not opened in a browser here |
| ux | `python -m judge ux text dumps_dir --out P` · `ux contrast dump.json --over render.jpg` · `ux cvd img.jpg` · `ux bands` · `ux bindings [--source st_ui.cpp]` | U-3 body height (XAG: ascender to descender) at 1080p and 1280×800; contrast over the real picture (halo copies credited); U-5 colour-vision sheet and band ΔE00 matrix; U-4 one input two verbs per context, drift from ACTION §2.2, migration hazards | 20 px label → 18.2 px body, fail; 3:1 label → **3.00:1, fail**; predawn/blue → **12.8 ΔE00 (normal), fail**; old glyph table → **pad X (Strike + Interact) and kb J (Strike + Journal once J strikes)**, fail | contexts live in `ux_contexts.json` (hand-kept from ACTION §2.2 and st_ui.h); glyph table only (no engine input map yet); text box from the font's advance, not the engine's layout |
| text | `python -m judge text notebook docs/design/NOTEBOOK.md --out P` · `text loc Sunturn/Content/Sunturn/Data/loc --out P` | N-3 voiced lines and minutes (2.6 / 3.4 syll/s [P]); N-8 banned and **retired** words (fail: Mercek, Kartpostal, Mavi Saat, Grandpa, Test Garden), names **held for later towns** (warn only, from STORY_V3's disposition table: Kapadokya, Hıdır, Mansur, Japonya, Shōkei, Cemal, Sayyid, Jiří, Ladislav), Turkish typography, key parity | straight quotes, "!", "...", "05:17", banned "harika", a missing key: all caught; "Hıdır" warns, "Mercek" fails | syllables = vowels; rules are a starting set until the glossary package's `glossary.json`; it cannot judge whether a line names a feeling (it lists candidates) |
| blind | `python -m judge blind prepare --discipline frame\|motion\|fx\|karalti --item a.jpg … --viewers 5 --results D [--intent words.json]` · `blind score --results D --intent F` (exit 1 when any check fails or an answer cannot be split; an identity mark with no `subject` is **refused**: n/a, `blind.identity_unscoped` fails) | neutral folder `/tmp/v<hex>/` with re-encoded, shuffled `1.jpg…`; fixed open questions TR + EN, unprompted first; banned words per discipline as **English–Turkish pairs** (`masal` = fairy-tale / fairy tale / storybook / fable …; the key's old list is extended by the kit's); verbatim answers in `D/answers/V*.txt`; scorer: **whole words** with Turkish / English endings (`kız` never kızıl; `x=` exact; `x{a,b}` only those endings); **splitter** reads `5.`, `5)`, `Q5`, `Soru 5`, `5. soru`, `1.5` / `2.5` (picture.question or part.question), `Picture 1, question 5`, `### 5`, letters `a)`, headings `PICTURE 1` / `Resim 1`, `Part 2` / `Bölüm 2` (Part 2's `1.` = question 5) and **fails loudly** (red row, `blind.split_failures`, exit 1; the answer is not scored) instead of guessing, at any length: fewer than half the questions (per picture), a question starting twice or going back, three lines numbered in a form it does not read (`A1:`, `(1)`, `Answer one ->`), over 400 characters before the first marker; each intent counted only on its own questions, Part 1 and Part 2 apart; **subject scoping** for identity intents (`subject`: cues of the person, cues of the others, rival words): a hit counts only in a clause / sentence about the right person **and** with a cue that locks it to that person (`strong_cues`: coat, hat, under the lantern; "stands" / "doorway" alone are unclear), and not when the same viewer calls her a man elsewhere (`contradicted_by`); "about someone else" and "unclear" are shown and never counted, and an upper-bound mark (`man <= 1/5`) counts its unclear viewers against it; negation: a negator at most three words before the word (or Turkish `değil` after) negates it, one four to seven words away or two negators make it **unclear** (a banned word then counts against the check), affirming phrases ("no doubt it is a storybook scene", "nobody would deny it looks like a toy") never negate, `credit_if_negated`, qualified banned words are flags ("older kids could enjoy it"), hedges marked ("a round clock or sign"); the sheet prints **every counted, unclear and excluded sentence in full**, wrapped, per viewer, under its mark | **the real KF1 A round** (`judge/fixtures/blind_kf1/`, verbatim) scored against the recorder's hand-count: woman for the heroine **0/5** (old scorer: false PASS 5/5), man 5/5, adults **5/5** (old: false FAIL 0/5), night OR evening 5/5 (merged; night alone 4/5, evening alone 4/5), lantern 5/5, clock 5/5 with 4 hedged, the neighbour 5/5, dawn 0/5; V2 "fairy-tale" banned, V1 "older kids" a flag; a planted one-paragraph answer → **could not split, exit 1**; the second-pass verifier's six fooling answers (`judge/fixtures/blind_adversarial/`: `A1:` numbering, `Answer one ->`, a woman in a doorway, "no doubt it is a storybook scene", a long and a short blob) → each fails loudly or scores right; `TestSplitter`, `TestScoping`, `TestNegationAndBanned`, `TestVerifierAnswers`, `TestSecondPassRules` (`tests/test_judge_blind.py`) | see "Reading a blind sheet" below; a cue list that misses a viewer's words makes a true hit "unclear" (never a false pass); viewers are agents, not people |
| selftest | `python -m judge selftest` | all 37 clean / planted cases in one run (sheets to `/tmp/sunturn-judge/selftest/`), three on real artefacts (KF1_A.jpg with no regions file; the stored core step dump; the real KF1 A blind answers against the hand-count, plus a planted unsplittable answer and four of the verifier's fooling answers) | 37 cases, 0 wrong | — |
| stubs | `python -m judge stubs` | the later plug-ins and who builds them | — | — |

Tests: `cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_judge tests.test_judge_meters tests.test_judge_blind` —
122 tests, about 25–35 s on the shared machine. Fixtures (trimmed core dumps) live in `pipeline/judge/fixtures/`.

## Reading a blind sheet (`blind_report.jpg`) · Kör tur sayfası nasıl okunur

*Türkçe:* Sayılar yardımcıdır; kanıt, altlarına tam olarak basılan cümlelerdir. Bir kişinin **kim olduğu**
üzerine verilen GEÇTİ (ör. "Lale'yi kadın olarak adlandırıyor"), ancak dayandığı cümle sayfada görünüyorsa
geçerlidir; cümleyi okuyun, sayıya güvenmeyin. "unclear" (belirsiz) ve "about another" (başkası hakkında)
satırları gösterilir ama asla sayılmaz. Kırmızı "could not split" satırı bir cevabın hiç puanlanmadığını söyler.

1. **Top line and the red "READ THIS FIRST".** The tallies are aids; the sentences are the evidence.
2. **Splitting.** One grey line per viewer: which markers were understood and which questions were found. A red
   **COULD NOT SPLIT** line means that answer was not scored at all (the check `blind.split_failures` fails and
   the command exits 1): fix its markers by hand in a copy, or split it by hand, and score again. Never read a
   sheet with a red split row as a result.
3. **Each mark** (bold heading): `Part 1 a/n, Part 2 b/n, any c/n · unclear · about someone else · hedged`,
   then its scope (questions; "only sentences about <the person>" when the intent is subject-scoped; a legacy
   intent says **NOT subject-scoped** in the scope line and must be read sentence by sentence). An identity
   mark (woman / man) with no subject is **REFUSED**: its heading is red, no tally is printed, its check is n/a
   and `blind.identity_unscoped` fails; score again with `--intent <scoped file>`. A **MERGED** mark says so in
   its scope line ("night or evening" is 5/5 on KF1 A while night alone is 4/5): quote the narrow mark when the
   difference matters.
4. **Under each mark, every sentence it used, in full, per viewer:** `COUNTED` (white), `unclear` (grey: the
   scorer could not tell who the sentence is about, e.g. "She is easy to miss" or "he looks up at the woman"),
   `about another` (grey: the sentence's cues name another person, e.g. the neighbour at the window),
   `hedged` ("a round clock or sign": counted, but the viewer was not sure). The reason is in brackets.
5. **The rule the first round taught (2026-11-28): a scorer's PASS on an identity question must show the
   sentence it relied on.** Before you write "N/5 read her as a woman", find N `COUNTED` lines from N viewers
   under that mark and read them. If a PASS has no such lines, it is not a pass (the scorer turns it to n/a).
6. **Banned words** list `BANNED` (counted; "[an affirming phrase, not a denial]" when a "no doubt" was read
   past), `BANNED?` (a far or double negation: counted against the check until a person reads it), `flag`
   (qualified: "older kids could enjoy it"; not counted) and `negated` ("nothing childish, bright or cartoonish";
   not counted). A flag is for the director to weigh.
7. **An upper-bound mark** ("<= 1/5 call her a man") counts its unclear viewers against it, so it cannot pass
   because the scorer could not tell; a lower-bound mark ("names a woman >= 4/5") never counts them.

**What the scorer cannot know** (also printed at the bottom of every sheet): it reads words, not meaning
(irony, a later self-correction, a word about how the picture was made); subject scoping rests on the cue words
of the intent file, so a viewer who names the heroine without any cue word ("the woman is small") is unclear,
never counted, and a viewer who names her only with a generic word ("a woman stands in the doorway") is
unclear too, as is any viewer whose answer calls her a man elsewhere; negation is local: a negator within three
words negates, one farther away or two of them make the hit unclear, and the affirming phrases ("no doubt",
"nobody would deny") are a hand-made list, so a new idiom of that kind is read as a denial; a short answer whose
numbering the splitter does not know and that uses fewer than three such markers can still be mis-split if it
also contains recognised numbers (it then has to have at least half the questions in order to pass the split); hedges are marked only next to the word; an object word can name the
wrong object ("a small white lamp" on the ground is the tortoise, yet it counts for "a lantern or the light by
the door"; that mark is still 5/5 on the real lantern); the viewers are agents who saw the whole prompt at once.
For a new round, write the intent file with a `subject` for every question about who a person is
(`pipeline/judge/intents/kf1_a_frame.json` is the worked example) and add the round's real answers to
`judge/fixtures/` when a human recorder has hand-counted them.

## Later plug-ins (specified in `judge/stubs.py`, not built)

| Stub | Builds it | Spec in one line |
|---|---|---|
| camera | camera P3 dp-judge-kit (with Q05 / Q04) | frame-position plot vs the 22–26 % line and 33–45 % band, settle/drift, occlusion %, exposure over time vs the AD-47 ceiling, temporal ghosts |
| identity | identity ID-1 | size ladder 16 px…1080 px, brand wall, a neutral store mock (no real store's layout), micro-trailer strip |
| beats | narrative N-07 (+ DX1 beat strip) | beat list → timeline by mode with intensity and ACTION §7 violations; per-shiver greybox strips for blind readers |
| lineup | characters P5 | cast silhouettes at 194 px in three lights, confusion matrix from blind naming, wax meter, karaltı value check |
| overdraw | vfx FX1 remainder (with Q02) | translucent layers per pixel from the core's particle/card list |
| audio-extra | audio P3 remainder (Q10) | hidden-vocal and walla checks, tone probe as a flag |

## Sample sheets (each opened and looked at)

`previews/judge/kf1/` (KF1 A/B frame reports: `KF1_A` / `KF1_B` on the finals with focal regions, `pass_10_A` / `pass_10_B`, and their hand-drawn regions), `previews/judge/samples/`
(strips from an image sequence, a video and a core dump; motion on `d_fix_keyed_proto`; six-pixel sheet of KF1 A;
colour-vision sheet of KF1 A; bands; bindings on today's `st_ui.cpp`; text height over 70 UI dumps; contrast of the
controls row over KF1 A; notebook and loc meters; town-hush bed report (now failing its 27.4 s loop length) and repeat; motion with the core step dump's springs and the run / jump windows; `listen/listen.html`),
`previews/judge/blind_kf1/` (the prepared blind round).
