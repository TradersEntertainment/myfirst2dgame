# Brief: M0 — PROOF OF SHIPPING: a double-click zip, a licence verdict, a gate on every push, and a production spine

From the director's chief of staff, 2026-11-27 (night), under the owner's standing brief. You are the technical director
and producer of GÜNDÖNDÜ · SUNTURN (UE 5.8.4 shell on the owner's Windows PC, portable C++ core tested on Linux, Blender
pipeline, outside generators). Gap plan row Q11, rank 11; it absorbs `shipping-build` (dry run), `legal-ledger`,
`ci-gate`, the LFS **policy**, the residue of `plan-risks`, and AD-27 (ledger seed), AD-31 (PC queue), AD-32 (archive),
AD-59 (pinned toolchain), AD-61 (the friend test plan). Several parts; run them in the order given; say how big each is.

## Why
No packaged or Shipping build has ever been made; the risks named by the technology audit are the things nobody has
tried (packaging, string-loaded assets not cooked, first-run shader hitches, a friend's Windows refusing an unsigned exe).
There is **one real legal risk**: the eleven music pieces come from ElevenLabs Music, whose terms exclude "Studio Games"
on every plan below Enterprise Music, apart from a conditional Indie Game clause; nobody has recorded which plan made
them. No licence ledger exists for Tripo, ElevenLabs, fonts or the engine. `.git` is 655 MB with no LFS; paid generations
live in `/tmp` folders. The PC helper is the critical path (more than forty rounds ahead) with a nearly full context.

## Read first
1. `docs/QUALITY_BAR.md` §10 (T-1…T-8), §0.
2. `docs/quality/technology-production.md` — §1, §2, packages P01, P02, P03, P12, P15, §4 risks, §5 schedule, §6 the
   owner's hands, §7 refuse.
3. `docs/quality/addendum_round1.md` AD-27, AD-31, AD-32, AD-33; `addendum_round2.md` AD-54…AD-61.
4. `docs/quality/GAP_PLAN.md` (the waves and the WIP ceiling your PLAN.md must carry).
5. `HANDOFF.md` §2d, §5; `docs/KURULUM.md`; `Sunturn/Derle.bat`, `Oyna.bat`, `Hisset.bat`; `Sunturn/Config/*.ini`,
   `Sunturn.uproject`; `docs/handoff/pc_runs/2026-11-27/REPORT.md`; `docs/handoff/briefs/demo1_pc_round8.md` (the form of a
   PC round brief); `.gitattributes`, `.gitignore`; `docs/AUDIO.md`, `docs/handoff/reports/audio__audio_elevenlabs.md`,
   `tripo__evaluation.md`.

## Where you write (and nowhere else)
`Sunturn/Paketle.bat`, `tools/version.py`, `Content/Sunturn/Data/version.json` (generated), `tools/ci/gate.sh`,
`tools/ci/tree_complete.py`, `.github/workflows/gate.yml` (written, not pushed), `docs/legal/**` (LICENSES.md, dated copies
or excerpts of terms you can obtain, the music verdict), `THIRD_PARTY.txt` (draft, Turkish + English), `docs/TOOLCHAIN.md`,
`docs/PLAN.md` (Turkish summary first), `docs/RISKS.md`, `docs/BUGS.md`, `docs/handoff/pc_queue.md`,
`docs/handoff/briefs/m0_pc_round.md`, `docs/legal/GENERATIONS.md` (the archive manifest), `docs/LFS_POLICY.md`. No change
to `.gitattributes` or any history: the LFS migration needs the director's go and is a later package.

## Deliver (in order)
1. **The licence ledger and the music verdict** — read the current terms of each tool whose output ships (3D generator,
   voice/sound/music generator, fonts, the engine EULA's attribution and Notice of Distribution, any library) and record
   them with date and source in `docs/legal/LICENSES.md`; the **music verdict**: which plan and date the eleven pieces were
   made under (the owner must tell you — write the 2-minute Turkish question into your report for the director's card),
   what the Indie Game clause requires, and a recommendation ("usable under X" / "do not ship; replace"); the honest
   AI-disclosure text a store will ask for (draft).
2. **The archive before any pruning** — a manifest of every paid generation (Tripo sets, Lale's eight candidates,
   ElevenLabs outputs): prompt, task id, seed, plan, date, where it lives now; the `/tmp/sunturn-*` work folders reviewed
   and listed (move-into-repo or keep-elsewhere recommendation per folder — do not delete anything). The copy to durable
   storage is a decision for the director (LFS archive branch or the owner's drive): write the options and costs.
3. **The gate on every push** — `tools/ci/gate.sh` runs the core suite, lint, the mock compile and its self-test, the Python
   setup tests, the data validator, `st_sim --solve-all` and a tree-completeness check (every file the shell build needs
   is tracked — the three round-8 breakages); a summary table red/green with timings; the GitHub workflow file.
4. **The double-click zip, dry run on the light maquette** — `Paketle.bat` (ASCII, CRLF, like `Derle.bat`): finds the engine,
   runs `RunUAT BuildCookRun` for Win64 Shipping with cook, stage, pak, archive and prerequisites (verify every flag against
   5.8 documentation; mark unverified ones), writes a log, zips to `Builds/Gundondu_<version>_<hash>.zip`, prints BAŞARILI /
   HATA in Turkish with the failing lines; `tools/version.py` writes `version.json` (semver + short hash + date); Shipping
   behaviour (no F-keys, no debug HUD, the maquette's "test rig" label kept, `bSendUnattendedBugReports=False` stated, a
   crash marker and one quiet Turkish line on next start); a cook check that every string-loaded path is cooked; the PC
   round brief: build, unzip under a **second Windows user** into `C:\Users\<user>\Masaüstü\Oyun Deneme\` (spaces and
   Turkish letters on purpose), run, report size, cold and warm boot, log path; and the **friend test plan** (AD-61):
   SmartScreen, Defender, Mark-of-the-Web, long paths, the one-line Turkish instruction per case, the delivery channel
   options (Steam Playtest once a page exists vs a signed zip; the certificate's cost) as a decision memo.
5. **The production spine** — `docs/TOOLCHAIN.md` (UE 5.8.4, MSVC 14.44, Blender/bpy, generator model ids, Python packages;
   the owner's "do not press update" card); `docs/PLAN.md`: the milestones of technology §5 re-cut to GAP_PLAN's waves,
   with dates in weeks, exit tests (QUALITY_BAR ids), feature freeze, content lock, **text lock** before voice, polish
   ≥ 25 %, the WIP ceiling of 8, the standing cut review at each milestone, the owner's hands per milestone; `docs/RISKS.md`
   (owner, cheapest test, date); `docs/BUGS.md` seeded from disk (the start-up GPU hang 1 in 15; stars not drawn; emissive
   does not bloom; lamps burning all day; English phase names on the PC HUD; the calibration cube; the pad X / keyboard J
   double bindings; Esc quit — fixed in round 8, verify and close) with severity and owner; `docs/handoff/pc_queue.md`
   (every round waiting, since when, one brief file each, and the rule to restart the helper before its context fills).

## Conditions
Nothing Unreal-side runs here: every engine step goes to the PC helper as one brief file. Never guess a flag; mark it.
Light CPU; leave nothing running. Do not change git history or attributes; no state-changing git command. Never put the
owner's or the project's name, or the game's titles, into a web search or any outside service — read licence pages
directly by their URLs, and record what you could not read.

## Done means
- The music verdict is written (with the plan if the owner has answered, or as the one question that remains).
- `tools/ci/gate.sh` runs here and prints its table; it fails on a planted untracked-but-needed file.
- The PC helper's round produces a zip that starts under a second Windows user from a Turkish path; the build card (zip
  size, cold boot, warm boot, log path) is in the report; the owner double-clicked it once.
- PLAN.md, RISKS.md, BUGS.md, TOOLCHAIN.md, pc_queue.md and the generations manifest exist and the director signs PLAN.md.

## Final answer (plain text, complete — it is saved as your report)
The licence table in one line per tool; the music verdict; the gate's table; the build card; the friend-test decision
memo in five lines; the plan's milestones with weeks; the questions for the owner (at most three, each with a default).
