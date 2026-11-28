# PC turu kuyruğu / The PC round queue

*AD-31. The owner's PC (UE 5.8.4, RTX 3090) is the critical path: every engine step goes there as **one brief file**, run by
the helper session. Created 2026-11-27 (night) by the technical director (m0-ship-proof). Whoever sends, finishes or adds a
round updates this file in the same commit.*

## Türkçe özet (sahip için)

Bilgisayarınızda sırada **6 tur** var; iki tur (KF1 motorda, çekirdeğin MSVC derlemesi) bu gece bitti. **Bugün gönderilecek
ilk tur derleme istemiyor**: yalnızca bu bilgisayarda duran 12 ücretli 3B dosya, bağlantıları **bu akşam ~23:30'da
(Türkiye saati)** sona ermeden OneDrive'a kopyalanacak. Derleme isteyen turlar, Linux kapısı yeniden yeşile dönene kadar
bekliyor (son PC turunun kodu sahte motor başlıklarında henüz tanımlı değil). Sizden istenenler: paketlenmiş oyunu **bir kez
çift tıklamak** ve **ikinci bir Windows kullanıcısında** denemek (ya da yardımcıya geçici hesap için izin vermek), his
laboratuvarında **10–15 dakika kolla oynamak**.

## The rules

1. **One brief file per round**; the director sends the helper only the file path (the helper's context is small).
2. **One build at a time on the PC**, and no Blender render-farm job during a build, a cook or a timing measurement (boot
   times and frame times are meaningless while the GPU renders).
3. **Before a round that builds, cooks or compiles is sent**: `bash tools/ci/gate.sh --head` is green on the commit the PC will
   pull (the `tree` / `tree-wt` steps catch a file that is on disk here but not in git — round 8 broke three times on that), the
   director writes that commit's hash into the message, and the round's files are committed and pushed. **Exempt:** rounds that
   build nothing (copy, report, save a page, generate with a cloud tool: rows 0 and 1 below) — they are sent without waiting for
   the gate. **After any PC round pushes shell code** (as round 9 did in `e4f322c`), the mock owner updates
   `docs/ue_api_facts.json` and the stubs for every new engine call **before the next gate**; a mock RED on code that MSVC
   already built is still RED (B-019) — the gate is not weakened, the stubs are brought up to date.
4. **Restart the helper before its context fills.** Rule: a fresh helper session for every round that builds, or whenever the
   helper's last turn was long (it was "nearly full" on 2026-11-27). The owner only has to keep `claude remote-control` running in
   `C:\Sunturn`; the director starts the new session (HANDOFF §2). **Re-read checklist for a fresh helper** (send as the first
   message): `CLAUDE.md`; `HANDOFF.md` §2 and §2d; `docs/KURULUM.md` (how the owner's PC is set up); the newest
   `docs/handoff/pc_runs/*/REPORT.md` (last round's state); `docs/TOOLCHAIN.md` (the pins); then the one brief file. Authorise it
   explicitly to commit and push its report to the session branch.
5. A round that needs the owner says so in its row; the owner's tasks go on one card (`docs/handoff/KARAR_KARTI.md`), at most
   three a week, each with a default.

## The queue, in the recommended order (revised 2026-11-28 00:30 UTC)

**Naming note:** "round 9" now names two different rounds. The KF1 engine round ran as **PC round 9** (`e4f322c`); the brief
called `core_pc_round9.md` ran as **PC round 10** (`020854a`). From here, rounds are named by their brief file, not a number.

**State of the gate:** RED on HEAD `ca33f54`, step `mock` only (B-019: round 9's shell code uses eight engine calls the stubs
lack, and one non-ASCII literal). Rows 2–4 wait for it.

| # | Round (brief file) | Waiting since | What it proves | Needs before it | Needs from the owner | Size |
|---|---|---|---|---|---|---|
| **0** | **`m0a_archive_pc_round.md`** (archive copy, toolchain JSON, licence PDFs; **builds nothing**) | 2026-11-27 23:50 (split out 2026-11-28) | the 12 paid Tripo files that exist only on the PC are safe **before their links expire (2026-11-28 ~20:24–20:30 UTC)**; the pins are reported; the Unreal EULA and Tripo terms are on file | nothing (exempt from rule 3) | none (if OneDrive is not signed in: one line from him) | 20 min, helper only — **send first, now** |
| 1 | `lokum_pc_round.md` (the tortoise: 3 generated variants + a lantern body; **builds nothing**) | 2026-11-27 23:40 | the companion's right species from the generator, before Lokum's phase 2 | nothing (exempt from rule 3); may share row 0's helper session if its context is short | **credits under his typed approval** (the brief cites HANDOFF §2d; if the permission system asks again, the helper stops and asks him) | 1 h, 4–7 Tripo calls |
| 2 | `m0_pc_round.md` (the double-click zip, §3–§11) | 2026-11-27 23:50 | first Shipping zip; cook check; crash-upload off; boot times; Turkish path; **a second Windows user (required)**; SmartScreen / Defender / long paths; **wave-1 gate item 6** | row 0's report committed; **B-019 fixed and gate `--head` green**; `version.json` untracked (`docs/LFS_POLICY.md` §3); `Paketle.bat` and `tools/version.py` committed; a fresh helper | **double-click the zip once (5 min)**; **a second Windows user (10 min) or his yes to a temporary account the helper creates and deletes** | 1.5–2 h (cook + shaders) |
| 3 | `feel_lab_pc_round0.md` + `feel_lab_pc_roundA.md` (one session; A says run 0 first) | 2026-11-27 22:56 / 22:58 (being revised tonight) | the pad's two motors; the body in the owner's hands (jump within 10 s, five scores) | the revised briefs committed by the feel lab close-out; gate green on that commit (it adds shell code) | **10–15 min with the pad** (and which pad he owns) | 1 h |
| 4 | `lale_motion_pc_round.md` | 2026-11-27 20:59 | the core's motion dump plays on Lale's skinned FBX in the engine (an experiment on `SunturnSkelTest`) | gate green | none | 1 h |
| 5 | `pc_render_farm.md` | 2026-11-27 21:21 — **in progress** | Blender (bpy) with Cycles on the 3090 for the pipeline's own scripts | none; must not run during rows 2–4's builds or measurements | possibly approve an install the helper's permission system asks about | runs in idle gaps |

**Why this order.** (0) is the only thing with a deadline and builds nothing. (1) builds nothing either and unblocks Lokum's
next phase; it spends credits, so it goes only with the owner's approval in force. (2) is the wave-1 exit item that has never
been tried and the highest-likelihood late failure (technology-production §4, first risk); it needs a green gate and the
owner (or his yes) for the second user. (3) is the first time the owner holds the game; it needs him present. (4) is a look
experiment that needs no owner. (5) fills idle GPU time.

**Not in the queue yet (known to be coming):** Lale round 2 on the PC (`lale_round2_pc.md`, being written by the Lale
selection workflow); KF1 round 2 in the engine (after `kf1_round2.md` on Linux); Q04 image-stack's engine round; the nightly
replay task (P13; the owner allows a scheduled task once); a weekly copy to OneDrive (AD-60). Each gets a row when its brief
file exists — **whoever writes a PC brief adds its row in the same commit.**

## Done

| Round | Brief | Report | Result |
|---|---|---|---|
| 1–8 | (various, 2026-11-27) | `docs/handoff/pc_runs/2026-11-27/REPORT.md` | probe, setup, maquette, characters, replay: built and run; see the report |
| 9 | `kf1_pc_round.md` | `docs/handoff/pc_runs/2026-11-27/kf1/REPORT.md` (commit `e4f322c`) | KF1 frames A and B in the engine; 0 errors / 0 warnings; light levels match the previz; glass glow, halo and stars missing; pushed shell code (→ B-019) |
| 10 | `core_pc_round9.md` | `docs/handoff/pc_runs/2026-11-27/core9/REPORT.md` (commit `020854a`, built `e4f322c`) | whole core incl. `st_body` / `st_feel` under MSVC, 0 errors / 0 warnings (incremental and `-Rebuild`); replay still `RESULT OK` |
