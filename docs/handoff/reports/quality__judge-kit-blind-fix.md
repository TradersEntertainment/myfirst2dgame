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
