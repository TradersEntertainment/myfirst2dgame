# Üretim planı / The production plan

*technology-production P15 and §5 re-cut to `docs/quality/GAP_PLAN.md`'s waves; AD-33 (locks, polish share, quota), AD-54
(WIP ceiling), AD-56 (standing cut review), AD-61 (friend test). Written 2026-11-27 (night) by the technical director and
producer (package m0-ship-proof). **The director signs it** (bottom). Week 1 starts **Monday 2026-11-30**. Every date is an
estimate in calendar weeks of agent work with one or two PC rounds a day and about 30 minutes of the owner a day; it is
re-cut at each milestone with measured numbers.*

*Revised 2026-11-28 after review: the household target is the signed **SAATLI 8 + 3** (SAATLI.md, "This is the plan
now, not a fallback"); story-spine's **6 + 2** is a proposal pending the owner's yes (`docs/design/saatli/CONTENT_BUDGET.md`).
The content window is re-costed against CONTENT_BUDGET's own numbers (§1b) and the **version-1 date** is what gives, not
the polish share and not the count. M0's second-Windows-user test is required (QUALITY_BAR T-4).*

## Sahibi için yarım sayfa (Türkçe)

**Ne zaman oynayabilirim?**
- **Bu hafta (1. hafta, 4 Aralık'a kadar):** ilk paketlenmiş zip — sadece ışık maketi, "deneme" etiketli. Bir kez çift
  tıklayacaksınız; bir de ikinci bir Windows kullanıcısında denenecek (siz ya da izninizle yardımcı). Aynı hafta: his laboratuvarında Lale'nin koşusu ve zıplaması, kolla (10–15 dakika).
- **2. haftada:** gri kutulardan bir akşam sokağı ("kroki") elinizde; beş soruya puan vereceksiniz.
- **5. haftanın sonunda (3 Ocak 2027 civarı): "altın dilim"** — KF1 sokağında 90–120 saniyelik bir akşam, her açıdan
  bitmiş: Lale, sırık, ateş, karaltı, ses, kamera. Oyunun ölçüsü bu olacak.
- **11. haftanın sonunda (14 Şubat 2027 civarı): dikey dilim** — 30–40 dakika: varış, bir sabah bulmacası, bir akşam, bir
  kavuşma. Zip'i **bir arkadaşınıza** göndereceksiniz.
- **16. haftanın sonunda (21 Mart 2027 civarı): yabancılara demo** — 30–45 dakika, cilalı.
- **33. hafta (18 Temmuz 2027): içerik kilidi** — imzalı kasaba tasarımındaki **sekiz hane** (üçü karanlık kalır) bitmiş.
- **44. hafta (3 Ekim 2027 civarı): sürüm 1.** Son on bir hafta yalnızca hata, cila ve performans (planın %25'i).
- **Altı + iki önerisine "evet" derseniz** (CONTENT_BUDGET): içerik kilidi 30. hafta (27 Haziran), sürüm 1 **40. hafta
  (5 Eylül 2027)**. Bu tarihler tahmindir; 11. haftada (dikey dilim) ölçülen sayılarla yeniden kesilir.

**Kilitler:** özellik dondurma 22. hafta sonu; **metin kilidi 18. hafta sonu (seslendirmeden önce)**; içerik kilidi 33. hafta
sonu (6 + 2'de 30. hafta). **Kural:** aynı anda en fazla 8 iş paketi açık; her kilometre taşında en zayıf sahne kesilir ya da yeniden yapılır.
**Sizden:** haftada en çok üç karar, tek kartta, her birinin varsayılanıyla.

## 1. Milestones (calendar weeks from 2026-11-30)

| Milestone | Weeks (dates) | GAP_PLAN wave | Contents | Exit test (QUALITY_BAR ids) | The owner's hands |
|---|---|---|---|---|---|
| **M0 — Proof of shipping** | 1 (to Fri 2026-12-04) | wave 1, shift A | Q11 m0-ship-proof: gate, licence ledger + music verdict, `Paketle.bat` dry run on the maquette, pins, archive, bug ledger, PC queue, this plan | **T-4** on the maquette zip (runs by double-click from a Turkish path with spaces **under a second, clean Windows account** — required; if the owner refuses both ways in `m0_pc_round.md` §7b, M0 stays open); **T-6** gate green on HEAD; music verdict written (T-4); toolchain reported (T-6) | double-click the zip (5 min); answer the ElevenLabs plan question (2 min); a second Windows user (10 min) — or allow the helper to create and delete a temporary one |
| **Wave 1 gate — eyes, ears, fire, spine** | 1–2 (to 2026-12-11) | wave 1 (A, B, C) | Q01 judge kit, Q02 flame book, Q03 hour look, Q04 image stack, Q05 follow camera, Q06/Q07 phase 1, Q08 phase 1, Q10 audio direction + theme, Q12 story spine, Q13 play books, Q14 colour strip, Q15 card | GAP_PLAN wave-1 gate 1–7: judge kit catches planted faults; **FX-1** ≥ 4/5; **FX-4** ≥ 4/5, 0/5 "magic"; **C-6** on KF1 A from the engine; **S-11** the owner heard the KF1 sketch and the chime; **T-4** zip opened; **N-1 / G-13** household count chosen (signed 8 + 3 kept, or the owner's yes to CONTENT_BUDGET's 6 + 2), beat board signed | listen twice (KF1 sketch, chime), answer CONTENT_BUDGET's yes/no line, hold the card (≈ 30 min in all) |
| **M1 — The wired game** | 2–3 (to 2026-12-18) | wave 2, engine track start | shell driven by `st::Game` (rank 19) + render interpolation; figure component first pass (24); saves (30); input basics + pad X fix (29); Shipping hygiene: F-keys off, own log file, crash marker + one Turkish line (B-002, B-005, B-006) | Lale runs and kindles in the engine from the real core; pacing strip monotonic at 60/120/144 (**T-2** part); save kill test 200/200 (**T-5**); a Shipping zip of the *wired* game starts (T-4) | plug in every pad he owns (15 min); feel lab play if not done in M0 week |
| **M2 — Golden slice** | 2–5 (gate end of week 5, 2027-01-03; fallback week 6) | wave 2 | 90–120 s evening lane in the KF1 street, finished in every discipline, packaged, frozen as the reference (AD-53); Q09 greybox lane in week 2 with the owner's five scores | GAP_PLAN wave-2 gate: the owner and two strangers watch and play; nobody says "unfinished"; Q09 scores ≥ 7 on fun and control (**G-2**); 0 hitches > 25 ms after warm-up on the 3090 (**T-2**); shot cards green on the engine capture (**C-6**); p99 on the stand-in measured (**T-2**, labelled) | play the greybox lane (week 2, 10 min, five scores); play the golden slice (week 5, 15 min) |
| **M3 — Vertical slice** | 6–11 (gate end of week 11, 2027-02-14) | wave 3 | first household (Rahmi) morning + evening + seam; second household; the first hour; finale built right after; workshop; options and first run; reaches-a-friend; nightly replay (P13); first standing cut review | **T-1** (30 unattended replays, 0 crashes; 2 h soak), **T-2**, **T-3** on the owner's PC; T-2 on a modest PC or labelled stand-in; a friend plays the zip without help (AD-61); 5 new humans play the first hour; first cut review logged (AD-56) | send the zip to one friend, forward their sentence (10 min); approve the nightly scheduled task once (5 min) |
| **M4 — Stranger demo** | 12–16 (to 2027-03-21) | later | 30–45 min polished; settings complete; crash file; capture build; legal file final; store page draft; identity set from the slices | 5 strangers play from a zip, 0 crashes, where each stopped recorded; **T-4** complete (THIRD_PARTY + dated licences, version everywhere); **T-8** for everything shown | approve the AI-disclosure text and THIRD_PARTY (10 min); decide the voice budget (card); Steam account and page if the channel memo says so |
| **Text lock** | end of week 18 (2027-04-04) | — | every line the player reads or hears is final in both languages (notebook v3, chart lines, captions); after this, a text change needs the director's signature and a cut to pay for it | canon checker green; glossary + style guide applied (**N-4**, **N-8**, **N-10**) | read the Turkish notebook once (30 min) |
| **M5 — Content complete** | 17–33 (feature freeze end of week 22 = 2027-05-02; **content lock end of week 33 = 2027-07-18**; with the owner's yes to 6 + 2: 17–30, lock 2027-06-27) | later | the households at the signed count **8 lit + 3 dark** (SAATLI.md); 6 core + 2 stretch only if the owner says yes to CONTENT_BUDGET's line; voice recorded after text lock (weeks 19–22); score recorded; per-zone art lock (last zone end of week 30; week 27 with 6 + 2) | all content in; all assets validated; goldens approved; standing cut review at week 22 and at the content lock | play each new household once as it lands (15 min each) |
| **M6 — Version 1** | 34–44 (to 2027-10-03; with 6 + 2: 31–40, to 2027-09-05) | later | bug, polish, performance only — **11 of 44 weeks = 25 %** (10 of 40 with 6 + 2) (AD-33); certification-style checklist | every QUALITY_BAR line passes; 0 blockers, 0 majors in `docs/BUGS.md`; Shipping build on the modest preset (**T-8**) | final play-through (2 h); submit Epic's Notice of Distribution and the store before any sale (30 min) |

**Polish share.** Weeks 34–44 are polish only (25 %), plus the polish inside each milestone's gate. Moving any feature work
past week 22 takes a week out of M6 and needs the director's signature.

## 1b. The content window, re-costed (why M5 is 17 weeks, not 11)

The first draft of this plan gave M5 weeks 17–27 (11 weeks) and did not re-cost it. CONTENT_BUDGET §1 costs its numbers
against **M5 = weeks 17–30 (14 weeks)**: six core households + finale + clock-change night ≈ 88 %, the signed eight ≈ 115 %.
In 11 weeks those become **≈ 112 %** (six) and **≈ 146 %** (eight): neither fits. Three numbers could give:

| What gives | Six core (owner's yes) | Signed eight (current) | Verdict |
|---|---|---|---|
| the polish share (keep v1 at week 36, M5 17–30, M6 31–36 = 6 of 36 = 17 %) | fits at 88 % | 115 %: does not fit | **refused**: AD-33 fixes polish ≥ 25 % |
| the count (keep weeks 17–27) | 112 %: does not fit either | 146 % | **refused**: SAATLI signs 8 + 3 "not a fallback"; cutting is the owner's answer, not the plan's |
| **the version-1 date** | M5 17–30 (14 wk, 88 %), M6 31–40: **v1 week 40, 2027-09-05** | M5 17–33 (17 wk, ≈ 95 %), M6 34–44: **v1 week 44, 2027-10-03** | **chosen** |

All of these are CONTENT_BUDGET's **[P] estimates**; the three SAATLI §7.2 measurements on the vertical slice replace them at
the M3 gate (week 11), and this table is re-cut then.

## 2. The work-in-progress ceiling and the backlog

- **At most 8 packages of GAP_PLAN in progress at once** (AD-54). None starts until one finishes; work running before the plan
  (vista round, Lale round 1, feel lab close-out, core round 9) does not count against the ceiling but does count against the
  machine (4 cores: at most two renders and one native build at a time).
- The one ranked backlog is `docs/quality/GAP_PLAN.md` (107 rows); it is re-ranked at each milestone with measured costs.
- **Quota per wave** (AD-33): wave 1 ≈ 100 agent-hours + 3–4 PC rounds; wave 2 ≈ 130 agent-hours + 8–10 PC rounds; wave 3
  ≈ 250 agent-hours + ≈ 15 PC rounds. **At most a quarter of any wave is tools and documents**; the rest is something the owner
  can play, see or hear. This package (m0) is wave-1 "tools and documents" and counts toward that quarter.

## 3. The standing cut review (every milestone from M3)

At M3, M4, week 22 and M5 every scene, household, puzzle and set piece is ranked on blind strips and session-log engagement;
the bottom 10 % is cut or reworked whether or not the schedule slipped (AD-56), after checking QUALITY_BAR §0c (do-not-fix).
Each cut is logged in `docs/CUTS.md` with its reason. M2 has no cut review (there is only one scene); it has the golden-slice
gate instead.

**Cut list decided now** (technology-production §5, re-cut): the household count is **not** pre-cut here. SAATLI.md signs 8 lit +
3 dark, and Saniye's night is one of the three ranked *full*. A smaller count happens only through the owner's answer to
CONTENT_BUDGET's yes/no line (story-spine proposes 6 core + 2 stretch, the stretch being Hilmi & Fatma and Saniye), or at the
M3 cut review with measured numbers and the director's signature. If M3 slips more than two weeks, the version-1 date moves
first (§1b), then that cut review decides; polish is never the first thing cut. If M4 slips, HDR, ultrawide beyond 21:9 and pad remapping go (keyboard
remapping stays). **Never cut:** the replay regression, save safety, the packaged smoke test, the text lock.

## 4. The owner's hands, all in one list

| When | What | Time |
|---|---|---|
| week 1 | double-click the M0 zip; a second Windows user (or allow the helper a temporary one); tell us the ElevenLabs plan (and company or individual); whether a second, weaker Windows PC exists; untick the launcher's auto-update | 25 min |
| week 1–2 | feel lab with the pad; listen to the KF1 sketch and the chime; yes/no on CONTENT_BUDGET's "6 + 2" line (default: the signed 8 + 3 stands) | 30 min |
| week 2 | greybox evening lane: five scores | 10 min |
| week 3 | plug in every pad (input test card) | 15 min |
| week 5 | play the golden slice | 15 min |
| week 11 | send the slice zip to one friend; approve the nightly task once | 15 min |
| week 16 | approve the AI disclosure and THIRD_PARTY; voice budget; store account | 30 min |
| week 18 | read the Turkish notebook once before the text lock | 30 min |
| weeks 19–33 | play each new household as it lands | 15 min each |
| week 44 (40 with 6 + 2) | final play-through; Notice of Distribution; store submission | 2.5 h |

## 5. What M0 delivers (this week) and where

| Deliverable | File | State on 2026-11-27 |
|---|---|---|
| Linux gate + workflow | `tools/ci/gate.sh`, `tools/ci/tree_complete.py`, `.github/workflows/gate.yml` | written; ran here (`--head`), see the package report; workflow not pushed |
| Version string | `tools/version.py`, `Content/Sunturn/Data/version.json` (generated) | written; shell does not read it yet (M1: title corner, log, crash file, save) |
| Double-click zip | `Sunturn/Paketle.bat`, `docs/handoff/briefs/m0_pc_round.md` | written; **never run** — the PC round runs it |
| Licences | `docs/legal/LICENSES.md`, `MUSIC_VERDICT.md`, `AI_DISCLOSURE.md`, `terms/`, `THIRD_PARTY.txt` | written; Tripo terms and Unreal EULA second-hand until the PC saves them |
| Archive | `docs/legal/GENERATIONS.md` | written; durable copy = PC round M0a (`m0a_archive_pc_round.md`, no build, send first) |
| Production spine | `docs/TOOLCHAIN.md`, this file, `docs/RISKS.md`, `docs/BUGS.md`, `docs/handoff/pc_queue.md`, `docs/LFS_POLICY.md` | written; the director signs this file |

## 6. Milestone review checklist (run at every gate)

1. Exit tests of the milestone, each with its evidence (report line, picture, meter value).
2. `docs/BUGS.md` triage: 0 blockers; majors either fixed or written as known issues the director signs.
3. `docs/RISKS.md` reviewed; every risk whose date passed has its test result written in.
4. Standing cut review (from M3).
5. Re-rank GAP_PLAN with measured costs; re-cut the dates of this file; the quota spent vs the wave's estimate.
6. The owner's card for the next week (at most three questions, each with a default).

## 7. Decision memo: how the game reaches a friend (AD-61) — five lines

1. **Today an unsigned zip triggers SmartScreen** ("Windows bilgisayarınızı korudu") on a friend's PC once the zip carries the
   Mark-of-the-Web; the one-line instruction is "Ek bilgi → Yine de çalıştır" (in `OKU_BENI.txt` of every zip). The M0 round
   measures what actually shows (`m0_pc_round.md` §8).
2. **Recommended channel: Steam Playtest** as soon as a store page exists (one Steam Direct app fee, about US$100 per game,
   recoupable — from memory, verify at purchase): no SmartScreen prompt (Steam starts the exe, so there is no downloaded-file
   mark), updates delivered, keys revocable, the friend needs only a Steam account. It needs the store page and the AI-disclosure text (M4
   items pulled forward to the M3 friend build).
3. **Fallback: a signed zip.** An OV code-signing certificate costs roughly US$200–500 a year and since 2023 lives on a hardware
   token or a cloud HSM; it does **not** remove SmartScreen at once (reputation builds with downloads); Microsoft's cloud signing
   service is cheaper but its eligibility for individuals outside the US/Canada was limited when last known. **Prices and
   eligibility are from memory and unverified tonight — check before buying.**
4. **For the M3 friend test (week 11):** use Steam Playtest if the page exists by week 10; otherwise send the unsigned zip through a
   link (not as an e-mail attachment) with the one-line instruction, test it first on a second Windows account with
   Mark-of-the-Web set, keep the zip under 4 GB and paths under 200 characters, and **never with the retired music in the cook**.
5. **Decision for the director:** (a) Steam Playtest, page by week 10 *(recommended)*; (b) buy a certificate now; (c) unsigned zip
   + instruction only. Default if undecided by week 8: (c) for the one friend, (a) for M4's five strangers.

## 8. Signature

The director signs that this plan is the plan, and that its dates are estimates to be re-cut at every milestone.

Signed: the creative director (the director's session), 2026-11-28 — as the working plan; every date is an estimate and is re-cut at each gate from measured numbers (DIRECTOR_NOTES §14.6). The household build order is the core six first; whether the seventh and eighth may fall away is the owner's answer (default yes).
