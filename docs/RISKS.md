# Risk kaydı / Risk register

*technology-production P15 and §4, AD-33, AD-60, AD-61. Written 2026-11-27 (night) by the technical director
(m0-ship-proof). Reviewed at every milestone in `docs/PLAN.md`; a risk closes only with the result of its test written in.
Dates are the latest day the cheapest test runs (week numbers as in PLAN.md: week 1 starts Monday 2026-11-30).*

**Türkçe özet:** En büyük üç risk: (1) paketleme hiç denenmedi — bu hafta deneniyor (M0); (2) oyunu tek bir PC'de, sizin
3090'ınızda test edebiliyoruz — orta seviye bir bilgisayar ya da "taklit profil" gerekiyor; (3) PC'deki yardımcı oturum her
şeyin darboğazı ve bağlamı doluyor — her tur tek dosya, her turda taze oturum. Müziğin lisans riski yazıya döküldü: bu 11 parça
kullanılmayacak.

| Id | Risk | Likelihood | Damage | Owner | Cheapest test | By | Status |
|---|---|---|---|---|---|---|---|
| R-01 | Packaging fails late: string-loaded assets not cooked, Python-made content missing, the loose `Data/` path, editor-only plugins in the game target | high | high | technical director (m0) | `Paketle.bat` on the maquette + `cook-check` (`m0_pc_round.md` §5–6) | week 1 (2026-12-04) | **testing** — one certain miss already found by reading: `/Engine/BasicShapes` (BUGS B-003) |
| R-02 | The 12 Tripo files only on the PC (`_big/`) are lost; their links expire | medium | medium (credits, Lale candidates a/c/d/e/g) | technical director | copy to OneDrive (`m0a_archive_pc_round.md` §0) | **2026-11-28 20:30 UTC** | open — round 0 in `pc_queue.md` |
| R-03 | Music licence: ElevenLabs Music excludes "Studio Games" below Enterprise; the 11 pieces ride in every cook today | medium → low | very high if shipped | director (verdict), audio (Q10) | `MUSIC_VERDICT.md` written; owner confirms the plan (one question) | before any zip leaves the PC | **mitigated**: verdict "do not ship; replace"; future music usable under the Indie Game clause with a revenue watch; music must leave the cook before the M3 friend build |
| R-04 | Tripo's binding terms unread (403 from Linux); MCP-made outputs assumed covered by the paid plan | low–medium | high | director | PC helper saves the Terms as PDF; director reads (`m0a_archive_pc_round.md` §2) | week 1 | open |
| R-05 | Epic EULA notice / Notice of Distribution forgotten before a sale | low | medium | owner (hands), director | EULA saved as PDF (`m0a_archive_pc_round.md` §2); Notice filed in the "before any sale" step | before the store page (M4) | open |
| R-06 | PSO / shader hitches on the first kindle of each hour colour | high | high | perf-budget (P10) | replay with `-SunturnPerfLog` in a packaged build after deleting the driver cache | M2 (week 5) | open |
| R-07 | Judder at 144/165 Hz and VRR (fixed 1/120 step, no interpolation) | certain (by code) | medium | wired-shell + render-interp (rank 19) | `st_sim --pacing 144` strip | M1 (week 3) | open |
| R-08 | Modest PCs cannot hold 60 with Lumen + VSM + volumetric fog | medium | high | perf-budget (P10) | capped stand-in profile on the 3090 (labelled), then a real modest PC | M2 stand-in (week 5), real PC M3 (week 11) | open — **the owner has not said whether a second PC exists** (question in §6 of technology-production) |
| R-09 | The GPU hang returns with dense content (B-001) | low–medium | high | perf-budget (P10) | 30-run loop nightly with the GPU crash dump on | M2 (week 5) | open |
| R-10 | The PC helper is the bottleneck (> 40 rounds) and its context fills | high | medium | director | one brief per round; fresh session per building round; queue in `pc_queue.md` | standing | **mitigated** by `pc_queue.md` rules; measured by rounds per week |
| R-11 | The owner's usage quota runs out before he has played anything | medium | high | director | each wave states its agent-hours; ≤ 25 % of a wave on tools and documents (AD-33) | each wave gate | open — wave 1 ≈ 100 agent-hours |
| R-12 | A friend's Windows blocks the zip (SmartScreen "protected your PC", Defender, Mark-of-the-Web, > 260-char paths) | high (unsigned exe) | medium | technical director (AD-61) | `m0_pc_round.md` §8 on the owner's PC; then one real friend at M3 | week 1 (local), M3 (friend) | open — decision memo in `PLAN.md` §7 |
| R-13 | No log and no crash file in Shipping (B-005, B-006): a friend's crash cannot be read | high | medium | shell + core (`st_log`) | M0 round reports what Shipping writes | week 1 → fix in M1 | open |
| R-14 | Code-posed figures ghost under TSR (motion vectors of a poseable mesh) | medium | medium | figure-component (rank 24) | braid swing capture in the engine | M2 | open |
| R-15 | Streaming hitches in one connected town | medium | high | measured at M2; town-streaming postponed until measured (GAP_PLAN 106) | sprint replay with hitch log across zones | M3 | open |
| R-16 | The repository grows past what GitHub Desktop clones comfortably (`.git` 732 MB tonight, +77 MB since afternoon) | medium | medium | lfs-hygiene (rank 97) | `gh api` LFS quota check + a timed clone on the PC | week 3 | open — policy in `docs/LFS_POLICY.md` |
| R-17 | A save corrupts on a crash | low | very high | saves (rank 30) | truncation fuzz + 200 kills during save | M1 (week 3) | open |
| R-18 | DualSense / DS4 do not work without Steam; Steam Input doubles input | medium | medium | input (rank 29) | the owner plugs each pad in, 5 min (feel lab round) | M1 | open |
| R-19 | The owner's PC is the only test machine; a dead disk loses everything not in git | certain / low | high | no-single-point (rank 43, AD-60) | weekly OneDrive copy; a "new PC from zero" rehearsal | week 4 | open |
| R-20 | An engine or toolchain update arrives mid-production (launcher auto-update) | medium | high | technical director (AD-59) | `toolchain-check` in the gate; the owner's "do not press Update" card | week 1 (helper confirms auto-update off) | open |
| R-21 | Scope: the signed town lights 8 households and leaves 3 dark (SAATLI.md); at the [P] pace 8 fill ≈ 115 % of CONTENT_BUDGET's 14-week window (≈ 146 % of the first PLAN draft's 11 weeks) | high | high | story-spine (Q12) + director | PLAN §1b: the v1 date gives (week 44 for 8 + 3, week 40 if the owner says yes to "6 core + 2 stretch"); remeasure on the slice | M3 gate (week 11) | open — the signed 8 + 3 stands until the owner answers CONTENT_BUDGET's line |
| R-22 | Voice is recorded before the text is final, or the money for two voices is not there | medium | high | narrative + audio; owner (money) | **text lock** date in PLAN.md (week 18) before any casting; owner's budget question on the card at M4 | week 18 | open |
| R-23 | The holiday weeks (late December – early January) slow the owner's hands and the PC rounds | medium | low–medium | director | plan M2's owner play for week 5 with a fallback in week 6 | week 4 | open |

## Review log

| Date | Milestone | Changes |
|---|---|---|
| 2026-11-27 | seed | 23 risks; R-03 mitigated by the music verdict; R-10 by the queue rules |
