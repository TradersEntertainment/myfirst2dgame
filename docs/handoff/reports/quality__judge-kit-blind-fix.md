# Judge kit: blind scorer fix (2026-11-28)

**Türkçe özet.** İlk gerçek kör turda (KF1 A, beş izleyici) puanlayıcı yanılmıştı: "1.5" gibi numaraları 1. soru
sandığı için Bölüm 2 hep 0/5 çıktı ve "yetişkinler" yanlışlıkla KALDI; pencereden sarkan komşu kadını Lale saydığı
için "kadın" yanlışlıkla 5/5 GEÇTİ. Dört kusur da gerçek cevaplarla yeniden üretildi ve onarıldı. Yeni sayılar elle
sayımla birebir aynı: Lale'yi kadın diyen **0/5**, adam 5/5, yetişkin 5/5, gece 5/5, fener 5/5, saat 5/5 (dördü
çekinceli), komşu 5/5, şafak/sabah 0/5. Sayfa artık her cümleyi tam basıyor; okuyamadığı cevabı kırmızı satırla ve
hata koduyla bildiriyor; kimlik sorusunda emin olamazsa "belirsiz" diyor, asla "geçti" demiyor.

## Faults, reproduced and fixed

| | Reproduced on the real answers | Fix |
|---|---|---|
| (a) `p.q` numbering | `split_answers(V4)` gave questions `[1,1,1,1,2,2,2,2]`; scores.json Part 2 = 0/5 everywhere, adults 0/5 (FAIL) | new splitter (`q`, `p.q`, `Picture p, question q`, `n. soru`, `### n`, letters, TR/EN picture and part headings, restart under a Part 2 heading); an answer it cannot split is **not scored**: red row, `blind.split_failures` (new threshold) fails, exit 1 |
| (b) woman credited from the neighbour | `find_hits(V3, woman/she)`: "She is leaning out", "The woman at the window looks older" all hits; woman 5/5 PASS | `subject` scoping in the intent (cues of the heroine, cues of the neighbour, rival words); a hit counts only in a clause/sentence about the right person; "about another" and "unclear" shown, never counted; scoped intents in `pipeline/judge/intents/kf1_a_frame.json` (the round's `intent.json` stays as recorded) |
| (c) clauses not on the sheet, lines cut | sheet printed only the banned clause, cut at 110 chars | every counted / unclear / about-another sentence printed in full under its mark per viewer; `Sheet` wraps long lines (all sheets); top line "tallies are aids" |
| (d) banned lists | "fairy-tale" not caught; "kids" fired on "older kids could enjoy it" | `BANNED_PAIRS` (English and Turkish for every idea; a test checks both sides); qualified use is a flag; seven-word negation look-back, list clauses inherit it, `credit_if_negated` |

Rule added: an identity PASS must show the sentence it relied on (`JUDGE_KIT.md` → "Reading a blind sheet").

## Verification
- `python -m unittest tests.test_judge tests.test_judge_meters tests.test_judge_blind`: `Ran 104 tests … OK`.
- `python -m judge selftest`: `33 cases, 0 wrong` (new: the real round vs the hand-count, a planted blob).
- Real round re-scored into `previews/judge/blind_kf1/` (answers untouched); sheet opened and read.

## Limits
Words, not meaning; cue lists decide scoping (missing cue → unclear, never a false pass); object marks are not
scoped (the tortoise "lamp" counts for the lantern mark, which is 5/5 on the real lantern anyway); hedges only next
to the word; viewers are agents.

## Second pass (same day, after an independent verifier)

**Türkçe özet.** Bağımsız doğrulayıcı elle saydı ve puanlayıcıyı kandırmaya çalıştı; üç cevabı sessizce geçmişti.
Hepsi kapatıldı ve teste eklendi: bilinmeyen numaralama ("A1:", "Answer one ->") ve kısa tek paragraf artık
kırmızı satırla düşüyor; kapı aralığındaki bir kadın Lale sayılmıyor ("duruyor/kapı" tek başına yetmiyor; aynı
izleyici Lale'ye başka yerde "adam" diyorsa "kadın" sayılmıyor); "hiç şüphe yok ki masal gibi" artık yasaklı sayılıyor.
Kapsamsız kimlik işareti (görevin kendi komutu, --intent olmadan) artık 5/5 basmıyor: reddediliyor, sayı yok,
çıkış 1. "Gece" ayrıldı: gece ya da akşam 5/5, yalnız gece 4/5, yalnız akşam 4/5.

| Verifier finding | Fix | Test |
|---|---|---|
| breaks: short answer numbered `A1:` (list `1.`/`2.` inside A6) split as [1,2], Part 2 woman passed as Part 1; short blob `1. …` split as [1] | the 600-character gate is gone: fewer than half the questions (per picture) fails at any length; three or more lines in a numbering it does not read (`A1:`, `(1)`, `Answer one ->`, `Cevap 1 -`) fail; a question number going back fails; over 400 characters before the first marker fails | `TestVerifierAnswers.test_a1…`, `test_a2…`, `test_d1…`, `test_d2…`; `TestSecondPassRules.test_splitter_*`; selftest `blind_verifier_A1`, `_D2` |
| breaks: "A woman stands in the doorway of the left house." counted for the heroine | `subject.strong_cues` (coat, hat, under the lantern …): a count needs one; "stands"/"doorway" alone are unclear. `contradicted_by`: a viewer whose answer counts the heroine as a man cannot count for woman. Upper-bound marks (man ≤ 1/5) count unclear viewers against them | `test_b…`, `test_b_with_a_strong_cue…`, `test_generic_cue_alone_is_unclear`, `test_upper_bound_mark_counts_unclear_against_it`; selftest `blind_verifier_B` |
| wrong: "There is no doubt it is a storybook scene." / "Nobody would deny it looks like a toy village." read as negated | affirming phrases never negate; a negator must be within three words (Turkish `değil` after); farther or two negators → unclear (banned: counts against the check, shown as `BANNED?`); English negators look forward only; "too" negates only through "for", "rather" only as "rather than" | `test_c…`, `test_affirming_phrases`, `test_far_and_double_negation_are_unclear`, `test_negator_direction_and_special_words`, `test_an_unclear_banned_negation_counts_against_the_check`; selftest `blind_verifier_C` |
| wrong: without `--intent` the round's unscoped intent.json printed woman 5/5 | an identity mark (person words) with a pass mark and no `subject` is refused: no tally (`intent_counts` null), its check n/a, new check `blind.identity_unscoped` fails, exit 1, a red line and a stdout message say pass `--intent`; RUN.md and JUDGE_KIT show `--intent` as required | `test_unscoped_identity_mark_is_refused` |
| polish: "night 5/5" is a merged mark | intents `says night` (4/5) and `says evening` (4/5) added; the merged mark's scope line says MERGED | `test_night_alone_and_evening_alone`; hand-count in tests and selftest |
| polish: short blob not in the planted tests | added (D2) | `test_d2_short_blob_starting_with_1` |

The six fooling answers are verbatim in `pipeline/judge/fixtures/blind_adversarial/`.

Verification: `python -m unittest tests.test_judge tests.test_judge_meters tests.test_judge_blind` → `Ran 122 tests … OK`;
`python -m judge selftest` → `37 cases, 0 wrong`. Real round re-scored with `--intent` (exit 1: woman, man, banned);
tallies equal both hand counts; sheet opened and read. `answers/` and the round's `intent.json` are unchanged (md5
checked).
