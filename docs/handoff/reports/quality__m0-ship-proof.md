# m0-ship-proof: closing report (after the adversarial review)

*Package Q11 m0-ship-proof, closed 2026-11-28 ~01:00 UTC by the technical director. Brief:
`docs/handoff/briefs/quality/m0-ship-proof.md`. This replaces the first report of 2026-11-27.*

## Türkçe özet (5 satır)

1. **Bugün hemen gönderilecek tek dosya `docs/handoff/briefs/m0a_archive_pc_round.md`.** Derleme istemiyor. Yalnızca PC'de duran 12 ücretli Tripo dosyasını, indirme bağlantıları **bu akşam ~23:30'da (TSİ)** sona ermeden OneDrive'a kopyalıyor. Sürüm bilgisini raporluyor, iki lisans sayfasını PDF olarak saklıyor.
2. **Linux kapısı bugünkü commit'te kırmızı.** Yalnızca `mock` adımı kırmızı: 9. PC turunun kabuk kodu, sahte motor başlıklarında olmayan sekiz çağrı ve bir Türkçe harfli satır içeriyor (B-019). Kapıyı gevşetmedim. Başlıkları güncellemek benim yazma alanımın dışında kalıyor (mock sahibinin işi). Paketleme turu bu düzeltmeyi bekliyor.
3. Müzik kararı aynen geçerli: **11 parça gönderilmez, yenisiyle değiştirilir.** Yapay zekâ beyanında metin, hikâye ve çeviri satırı artık zorunlu; kod yazımındaki yapay zekâ payı da açıkça yazılı.
4. Paketleme denemesi **ikinci bir Windows kullanıcısında zorunlu.** Sahip ya kendisi yapar ya da yardımcıya geçici bir hesap izni verir. İkisi de olmazsa M0 açık kalır.
5. Planın hane sayısı imzalı tasarımla aynı: **8 aydınlık + 3 karanlık.** İçerik penceresi yeniden hesaplandı; esneyen şey sürüm-1 tarihi: 8 hanede **3 Ekim 2027**, sahip 6 + 2'ye "evet" derse **5 Eylül 2027**. Cila payı %25'te kalıyor.

## What exists and where

All of it is in the repository. Another session's snapshot committed everything listed here in **`2b52c1e`**. I ran no git command that changes state.

| Piece | File | State |
|---|---|---|
| Linux gate | `tools/ci/gate.sh`, `tools/ci/tree_complete.py`, `.github/workflows/gate.yml` | runs here; the workflow has never run on GitHub |
| Version string, toolchain check, cook check, player texts | `tools/version.py` (`write`, `print`, `toolchain-check`, `cook-check`, new `stage-texts`) | Linux-tested; `cook-check` and `stage-texts` have never run on Windows |
| Double-click zip | `Sunturn/Paketle.bat` (ASCII, CRLF) | never run |
| PC round: archive, pins, licence PDFs (no build) | `docs/handoff/briefs/m0a_archive_pc_round.md` (**new**) | ready to send |
| PC round: packaging, second user, friend-test checks | `docs/handoff/briefs/m0_pc_round.md` (§3–§11) | waits for B-019 and a green gate |
| Licences | `docs/legal/LICENSES.md`, `MUSIC_VERDICT.md`, `AI_DISCLOSURE.md`, `terms/` (5 dated excerpts), `THIRD_PARTY.txt` | written; Tripo terms and the Unreal EULA are known only second-hand until M0a saves them |
| Archive manifest | `docs/legal/GENERATIONS.md` | written; the durable copy is round M0a |
| Production spine | `docs/TOOLCHAIN.md`, `docs/PLAN.md`, `docs/RISKS.md`, `docs/BUGS.md`, `docs/LFS_POLICY.md`, `docs/handoff/pc_queue.md` | written; **PLAN.md waits for the director's signature** |
| Generated file (to be untracked) | `Sunturn/Content/Sunturn/Data/version.json` | still tracked (`0.1.0+4fe3a85.dirty`); the director's two commands are in `LFS_POLICY.md` §3 |

### The gate today (`bash tools/ci/gate.sh --head`, full run, here, exit 1)

Run on HEAD `ca33f54`, 2026-11-28 00:08–00:34 UTC, at nice 10 with 2 jobs, on a machine with load 8–11.

| step | result | seconds |
|---|---|---:|
| tree (needed files are in the commit) | green | 0 |
| tree-wt (needed files left untracked on disk; new) | green | 0 |
| core (lint + 6 compiler configurations) | green | 1283 |
| **mock (shell against engine stubs)** | **RED** | 38 |
| mock-selftest | green | 107 |
| setup | green | 16 |
| data (schemas + V1–V18) | green | 83 |
| sim-check / sim-clips / solve-all | green | 7 / 1 / 3 |
| assets | green | 0 |
| toolchain | green (nothing reported yet) | 0 |
| **total** | **RED (1)** | **1538** |

I re-ran it on the new HEAD `2b52c1e` (`--only tree,tree-wt,mock,assets,toolchain`): mock is still RED and every other step is green. The logs are kept in `<scratchpad>/sunturn-gate-run.4UxStv/{gate-logs,mock-logs}` (420 KB of mock logs). The run took 25.6 minutes, against the 15-minute target. The core step alone took 21 minutes because the machine was shared.

## Done-means items

| Item | Holds? | How it was checked |
|---|---|---|
| The music verdict is written, with the plan or as the one remaining question | **yes** | `MUSIC_VERDICT.md` unchanged by this review (the reviewer confirmed it against the saved terms); the remaining question is the owner's plan name (question 1 below) |
| `gate.sh` runs here and prints its table | **yes** | the full run above, read in full |
| …and fails on a planted untracked-but-needed file | **yes** | `gate.sh --head --plant --only tree,tree-wt,assets,toolchain` turned **tree-wt RED**. It named `NOT IN HEAD: Shell/SunturnPlantedGate.cpp` and `MISSING: … "Core/st_planted_missing_gate.h"`. The plant now goes into a scratch copy of the working tree, not the extract |
| A zip that starts under a second Windows user from a Turkish path; the build card; the owner double-clicked once | **no — open** | nothing Unreal-side has run. It needs round M0 (`m0_pc_round.md`), which waits for B-019 and a green gate. §7b is now required, and M0 stays open if both ways are refused |
| PLAN, RISKS, BUGS, TOOLCHAIN, pc_queue and the generations manifest exist; the director signs PLAN | **exist; signature open** | files present in `2b52c1e`; the signature line in `PLAN.md` §8 is blank |

## Per finding (16)

1. **Gate RED on HEAD; queue rule blocks everything.** Reproduced: on `ca33f54` and `2b52c1e` the mock step fails 12 compile runs, and uht_lint gives `ERROR [ascii] SunturnProbeKf1.cpp:515`. There are eight unknown calls, two more than the reviewer listed: `EndsWith`, `AddUnique`, and the default constructor `FLinearColor()`. I fixed part of it. `pc_queue.md` rule 3 now exempts no-build rounds (rows 0–1) and adds "after any PC round pushes shell code, the stubs are updated before the next gate". The stub and shell fix is **not done**: `docs/ue_api_facts.json`, the stubs and the `Shell/*.cpp` files are outside my write list. It is logged as **B-019** with every call and line, owners named. The gate is not weakened.
2. **AI disclosure contradicts the Steam excerpt.** Verified (the excerpt's line 8 names "narrative, localization"). Fixed. The text, story, dialogue and localisation line is mandatory and the "owner decides" bracket is gone. Code-made art now reads "code written with AI assistance and finished with hand-directed edits". Added the ≈ 20 generated handwritten pages (SAATLI §7.1) and one planned Tripo base per main person, plus two fact rows.
3. **The clean-account test was optional.** Verified against T-4 and the done-means. Fixed. `m0_pc_round.md` §7b is **required**: either the owner logs in himself, or the helper asks once and then creates a temporary **standard** account (`New-LocalUser`, run with `runas /profile`), and deletes the account and its profile afterwards. If both are refused, the card reads "not tried (refused)" and M0 stays open. PLAN's M0 row, the owner's list and question 3 are changed to match.
4. **Content window shortened without re-costing; households pre-cut.** Verified: 88 % × 14/11 ≈ 112 % for six, and ≈ 146 % for the signed eight. Fixed with the new `PLAN.md` §1b. The target is the signed 8 + 3; 6 + 2 is the owner's pending yes/no. The table shows that the polish share (refused, AD-33) and the count (refused, SAATLI) cannot give, so the **v1 date** does: M5 17–33 and M6 34–44, v1 2027-10-03 (or week 40, 2027-09-05, with 6 + 2), polish 25 %. The §3 cut list no longer pre-cuts Hilmi & Fatma or Saniye, and points to CONTENT_BUDGET's line. RISKS R-21 is updated.
5. **One brief split across two queue rows.** Verified. Fixed. The new `m0a_archive_pc_round.md` holds §0–§2, says "builds nothing" and ends with "then stop". `m0_pc_round.md` keeps §3–§11, refuses to start without M0a's report, and gains the gate-hash check. Both queue rows and this report are updated.
6. **The queue omitted Lokum and was stale.** Verified: KF1 ran as PC round 9 (`e4f322c`), and **core_pc_round9.md also ran**, as PC round 10 (`020854a`, built `e4f322c`, which includes `st_body`/`st_feel`). Fixed. There is a Lokum row (no build, credits under the owner's typed approval), both rounds are moved to Done, and a naming note explains that "round 9" names two rounds, so rounds are now named by brief file.
7. **Crash-upload privacy not stated.** Verified (grep found it only in the brief, the audit and the facts). Fixed with the new `m0_pc_round.md` §3b. It adds `bSendUnattendedBugReports=False` to `DefaultEngine.ini`. The section is marked [unv]; the helper finds it from `WindowsPlatformCrashContext.cpp:783` and quotes the source line. It also adds `bAgreeToCrashUpload=False` only if that key exists in 5.8.
8. **MSVC pin vs the helper's instruction.** Verified (`SunturnBuild-first.log:14` prints 35230 before the parentheses and 35207 inside them). Fixed. M0a §1 asks for the folder name inside the parentheses, and the pin line in `TOOLCHAIN.md` carries the same comment. The pin stays `14.44.35207`.
9. **toolchain-check passes on a report with no pinned keys.** Reproduced. Fixed: an absent key now counts as a mismatch. The reviewer's fake report now prints 8 × "MISMATCH (key missing from the report)" and exits 1. With no report at all it still passes (`not reported yet`, exit 0).
10. **Untracked files did not make a build dirty.** Verified in the code. Fixed: `--untracked-files=all`, with the version.json filter kept. Tested in a scratch repo: a clean tree gives `0.1.0+<h>`; an ignored `gen_manifest.json` plus a changed `version.json` give clean; an untracked `Source/new.cpp` gives `.dirty`. This repo prints `0.1.0+ca33f54` (clean).
11. **--head could not see needed files left untracked.** Verified. Fixed with the new step `tree-wt`, which runs in `--head` mode and checks the working tree (or its planted copy) against HEAD. `--plant` writes only into the scratch copy. Proven by the planted run (finding row above). On the real tree it is green.
12. **Mock logs deleted.** Verified. Fixed: only the extract, the build folder and the scratch copy are removed, and `mock-logs` are kept (confirmed on disk after the run).
13. **Read-me without Turkish letters, wrong SmartScreen title.** Verified. Fixed: `tools/version.py stage-texts` writes `OKU_BENI.txt` as UTF-8 with BOM and CRLF, with correct letters and «Windows bilgisayarınızı korudu» (output read back; `file` reports "UTF-8 (with BOM) … CRLF"). `Paketle.bat` calls it, with an English-only fallback if Python is missing, and stays ASCII. Not taken: a `tools/OKU_BENI.txt` template, which is outside my write list; the text lives in `version.py` instead. M0's §8 screenshot gives the real title for a one-line correction.
14. **version.json committed; the drafted fix does not untrack it.** Verified (still tracked in `2b52c1e`). Fixed: `LFS_POLICY.md` §3 now has the director's `git rm --cached` together with the ignore line, as a step **before the M0 round** and separate from the LFS migration. `m0_pc_round.md` tells the helper never to commit it. I did not regenerate the file, because that would only add a tracked change.
15. **THIRD_PARTY pointer names the wrong folder.** Verified. Fixed: line 2 reads `<set when packaged>`, and `stage-texts` stamps the real version into the staged copy (tested: `sürüm / version: 0.1.0+ca33f54`).
16. **Unsupported claim in the decision memo.** Fixed: "no antivirus false alarms…" is removed. Line 2 now says "from memory, verify", and the remaining claim is the mechanism (no downloaded-file mark).

## What is unverified

- Every Unreal-side step. `Paketle.bat`, `cook-check` and `stage-texts` have never run on Windows. The BuildCookRun switches and the crash-privacy ini section are [unv] for 5.8.
- Whether `runas /profile` reproduces SmartScreen the way a real log-in does. The brief says it may not, and §8 tests Mark-of-the-Web separately.
- The exact Turkish SmartScreen title. It comes from memory until M0's screenshot.
- The Tripo terms and the Unreal EULA (both 403 from Linux) until M0a saves the PDFs.
- The ElevenLabs plan (inferred Pro; the API key returns 401, B-014).
- The CONTENT_BUDGET hours are [P] estimates; the v1 dates are re-cut at M3.
- `.github/workflows/gate.yml` has never run on GitHub.
- The gate's run time on a dedicated machine (25.6 min here, shared).

## Next phase of this package

The brief has no numbered phases. What remains open in M0, in order:

1. The director sends **M0a now**.
2. The mock owner fixes B-019: the facts and stubs for the eight calls, and the shell owner fixes the ASCII literal.
3. The director untracks `version.json` (LFS_POLICY §3).
4. The gate `--head` is green; the director notes the hash.
5. A fresh helper runs **M0**.
6. A Linux pass reads the M0 report: the build card, toolchain-check against the real JSON, the cook check before and after, and the real SmartScreen title written into `version.py`.
7. The director signs `PLAN.md`.

After that comes the M1 Shipping hygiene (B-002, B-005, B-006).

## Questions for the owner (at most three, each with a default)

1. «ElevenLabs → Ayarlar → Abonelik: planın adı ve ne zamandan beri? Oyunu bir şirket adına mı, kendi adınıza mı yayınlayacaksınız?» Default: Pro, as an individual; nothing changes for the 11 retired pieces.
2. «Elinizde (ya da bir yakınınızda) daha zayıf ikinci bir Windows bilgisayar var mı?» Default: a capped stand-in profile on the 3090, labelled as such.
3. «Paket denemesi ikinci bir Windows kullanıcısında yapılmalı: kendiniz mi denersiniz (10 dk), yoksa yardımcı geçici bir hesap açıp sonra silsin mi?» Default: the helper asks once in the round and does it. **If refused, M0 stays open; there is no deferral.**

## PC-round brief files to send

- **Send now:** `docs/handoff/briefs/m0a_archive_pc_round.md`. It builds nothing and is exempt from the gate. What must come back: `docs/handoff/pc_runs/<date>/m0a/REPORT.md` with the robocopy summary and the `dir /s` of the 12 `_big/` files at their OneDrive path; `toolchain_reported.json` with all 8 keys, `msvc_toolset` taken from the MSVC folder name; and the PDFs of the Unreal EULA, the Notice of Distribution and the two Tripo pages in `docs/legal/terms/`.
- **Send after B-019 is fixed, the gate is green and version.json is untracked:** `docs/handoff/briefs/m0_pc_round.md`. Include the commit hash the gate checked. What must come back: the five-line build card, including the second user and the exact SmartScreen title; an evidence line for every switch; the §3b crash-privacy source line and ini diff; the cook check before and after the BasicShapes fix; the §8 SmartScreen, Defender and long-path answers; and the F1/F2/F5/F9/Esc/console findings.
- Also queued (`docs/handoff/pc_queue.md`): `lokum_pc_round.md` (no build, credits), the feel lab's two rounds and `lale_motion_pc_round.md` (both need a green gate), and `pc_render_farm.md` (in progress, idle gaps).
