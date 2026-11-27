# PC turu kuyruğu / The PC round queue

*AD-31. The owner's PC (UE 5.8.4, RTX 3090) is the critical path: every engine step goes there as **one brief file**, run by
the helper session. Created 2026-11-27 (night) by the technical director (m0-ship-proof). Whoever sends, finishes or adds a
round updates this file in the same commit.*

## Türkçe özet (sahip için)

Bilgisayarınızda sırada **7 tur** bekliyor. Önerilen sıra aşağıda. Sizden istenenler: **yarın akşamdan önce 5 dakikalık bir
kopyalama** (yardımcı yapar, siz yalnızca izin verirsiniz), paketlenmiş oyunu **bir kez çift tıklamak**, his laboratuvarında
**10–15 dakika kolla oynamak**. Geri kalanını yardımcı tek başına yapar.

## The rules

1. **One brief file per round**; the director sends the helper only the file path (the helper's context is small).
2. **One build at a time on the PC**, and no Blender render-farm job during a build, a cook or a timing measurement (boot
   times and frame times are meaningless while the GPU renders).
3. **Before a round is sent**: `bash tools/ci/gate.sh --head` is green on the commit the PC will pull (the `tree` step catches a
   file that is on disk here but not in git — round 8 broke three times on that), and the round's files are committed and pushed.
4. **Restart the helper before its context fills.** Rule: a fresh helper session for every round that builds, or whenever the
   helper's last turn was long (it was "nearly full" on 2026-11-27). The owner only has to keep `claude remote-control` running in
   `C:\Sunturn`; the director starts the new session (HANDOFF §2). **Re-read checklist for a fresh helper** (send as the first
   message): `CLAUDE.md`; `HANDOFF.md` §2 and §2d; `docs/KURULUM.md` (how the owner's PC is set up); the newest
   `docs/handoff/pc_runs/*/REPORT.md` (last round's state); `docs/TOOLCHAIN.md` (the pins); then the one brief file. Authorise it
   explicitly to commit and push its report to the session branch.
5. A round that needs the owner says so in its row; the owner's tasks go on one card (`docs/handoff/KARAR_KARTI.md`), at most
   three a week, each with a default.

## The queue, in the recommended order

| # | Round (brief file) | Waiting since | What it proves | Needs before it | Needs from the owner | Size |
|---|---|---|---|---|---|---|
| **0** | **`m0_pc_round.md` §0–§2 only** (archive copy, toolchain JSON, two licence PDFs) | 2026-11-27 23:50 | the 12 paid Tripo files that exist only on the PC are safe **before their links expire (2026-11-28 ~20:30 UTC)**; the pins are reported; the Unreal EULA and Tripo terms are on file | nothing (no build) | none (if OneDrive is not signed in: one line from him) | 20 min, helper only — **send first, today** |
| 1 | `core_pc_round9.md` | 2026-11-27 23:01 | MSVC builds the integrated core (293 tests on Linux) with 0 errors / 0 warnings; round 8's replay still `RESULT OK` | the feel lab close-out committed (it is editing `Core/st_body.*`, `st_feel.*`, `Shell/Demo/*` tonight) so that one PC build covers both; gate `--head` green | none | 40 min |
| 2 | `m0_pc_round.md` §3–§11 (the double-click zip) | 2026-11-27 23:50 | first Shipping zip; cook check; boot times; Turkish path; SmartScreen / Defender / long paths; **wave-1 gate item 6** | round 1 green (same commit or later); `Paketle.bat` and `tools/version.py` committed | **double-click the zip once (5 min)**; optionally a second Windows user (10 min) | 1.5–2 h (cook + shaders) |
| 3 | `feel_lab_pc_round0.md` + `feel_lab_pc_roundA.md` (one session; A says run 0 first) | 2026-11-27 22:56 / 22:58 (being revised tonight) | the pad's two motors; the body in the owner's hands (jump within 10 s, five scores) | the revised briefs committed by the feel lab close-out; round 1 green | **10–15 min with the pad** (and which pad he owns) | 1 h |
| 4 | `kf1_pc_round.md` | 2026-11-27 20:19 | KF1 in the real engine (frames A and B beside the Blender frame); feeds Q04 image-stack and wave-1 gate item 4 | round 1 green; KF1 round 2's data if the director wants the newer frame (`kf1_round2.md`) | none (Play only if the helper asks) | 1–1.5 h |
| 5 | `lale_motion_pc_round.md` | 2026-11-27 20:59 | the core's motion dump plays on Lale's skinned FBX in the engine (an experiment on `SunturnSkelTest`) | round 1 green | none | 1 h |
| 6 | `pc_render_farm.md` | 2026-11-27 21:21 — **in progress** | Blender (bpy) with Cycles on the 3090 for the pipeline's own scripts | none; must not run during rounds 1–5's builds or measurements | possibly approve an install the helper's permission system asks about | runs in idle gaps |

**Why this order.** (0) is the only thing with a deadline and costs no build. (1) is a compile that every later round needs, and
the PC builds the commit, so it should build once after tonight's feel-lab commit. (2) is the wave-1 exit item that has never
been tried and the highest-likelihood late failure (technology-production §4, first risk); it reuses round 1's build. (3) is the
first time the owner holds the game; it needs him present, so it goes when he is. (4) and (5) are look experiments that need no
owner and can run any night. (6) fills idle GPU time.

**Not in the queue yet (known to be coming):** Q04 image-stack's engine round; Lokum's generation round (Q07, credits under the
owner's typed approval); the nightly replay task (P13; the owner allows a scheduled task once); a weekly copy to OneDrive (AD-60).
Each gets a row when its brief file exists.

## Done

| Round | Brief | Report | Result |
|---|---|---|---|
| 1–8 | (various, 2026-11-27) | `docs/handoff/pc_runs/2026-11-27/REPORT.md` | probe, setup, maquette, characters, replay: built and run; see the report |
