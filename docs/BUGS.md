# Hata defteri / Bug ledger

*AD-27 (seed), QUALITY_BAR §10 T-1/T-7. One ledger for the whole project (the director may move it to GitHub issues;
until then this file is the truth). Seeded 2026-11-27 (night) from disk by the technical director (m0-ship-proof).*

**Türkçe özet:** Bilinen bütün hatalar tek yerde. Şu an **0 engelleyici (blocker)**, **6 büyük (major)**, 10 küçük, 3 cila. 28 Kasım: Linux kapısı yeniden YEŞİL (B-019 düzeltildi; PC'nin iki dosyayı yeniden derlemesi bekleniyor).
Bir sürüm bir yabancıya gitmeden önce kural: **0 engelleyici, 0 büyük** ("zero-blocker bounce"). Esc ile çıkış 8. turda
düzeltildi; Shipping paketinde bir kez daha doğrulanıp kapatılacak.

## Rules

- **Severity**: *blocker* (crash, hang, data loss, cannot progress, legal) · *major* (wrong behaviour a player meets, a
  stranger would report it) · *minor* (wrong but rare or hidden) · *polish* (looks or reads wrong).
- **Owner** is a role (the package or discipline that fixes it), not a person.
- **Close** a bug only with evidence: the PC round report line, a test, or a picture — written in the "Evidence" column.
- **Triage** at every milestone (PLAN.md); before any build leaves the owner's PC: 0 blockers and 0 majors, or a written
  known-issue line the director signs.
- **Repro**: a replay file (`-SunturnDemoReplay=`), a `st_sim` command, or steps. "Seen once" is allowed but says so.

## Open

| Id | Severity | What | Where seen (evidence) | Repro | Owner | Status |
|---|---|---|---|---|---|---|
| B-001 | **major** | GPU hang at start-up, 1 run in 15: `DXGI_ERROR_DEVICE_HUNG`, page fault in `LumenScreenProbeGather > UpdateWorldRadianceCaches` (software Lumen + VSM) | PC REPORT §15 finding 1 / R3.1 (round 3, first dawn run); none since in ~40 runs | not reproducible on demand; the cheapest test is a 30-run loop with the GPU crash dump on | perf-budget (P10) | open — watch in every nightly; may return with dense content |
| B-002 | **major** | Shipping build keeps the debug keys: F1 overlay, F2 quality cycle, F5 data reload, F9 report are read in every configuration (no `UE_BUILD_SHIPPING` guard anywhere in `Shell/`) | `Shell/SunturnPlayerController.cpp:525-528`; grep 2026-11-27 | press F1/F2/F5/F9 in the M0 zip (`m0_pc_round.md` §7a) | shell (wired-shell, rank 19) — one `#if !UE_BUILD_SHIPPING` around the four reads, mock-compiled | open — confirmed by code, behaviour in Shipping to be recorded by round M0 |
| B-003 | **major** | String-loaded engine shapes are not in the cook: `/Engine/BasicShapes/{Cube,Sphere,Cylinder,Cone,Plane,BasicShapeMaterial}` are loaded by path but `DefaultGame.ini` cooks only `/Game/Sunturn/Gen` and the cloud folder → stand-ins vanish in a packaged build | `Shell/SunturnAssetLibrary.cpp:26-34`, `Config/DefaultGame.ini`; `tools/version.py cook-check` written to catch it | `Paketle.bat` → `Saved/Logs/SunturnCookCheck.txt` | m0 PC round (adds `+DirectoriesToAlwaysCook=(Path="/Engine/BasicShapes")`) | open — fix is in `m0_pc_round.md` §6 |
| B-004 | **major** | Pad X is bound twice: `Gamepad_FaceButton_Left` means Interact (E) and Strike (J) at the same time | `Shell/SunturnPlayerController.cpp:372-374` and `:459-470` (working tree 2026-11-27); GAP_PLAN rank 29 calls it "a one-hour fix"; CORE_STATUS §5 maps pad X → Strike only | press pad X at a lit lamp in the feel lab | input (rank 29) / core integrator | open |
| B-005 | **major** | No crash file and no "last run did not end" notice: a packaged crash writes only the engine's `Saved\Crashes` folder; nothing tells the player in Turkish where it is; no build id in it | technology-production A16, B3; no code exists | crash the Shipping build (`-SunturnCrashTest` does not exist yet) | shell + core (`st_log` file logger, crash marker) — package after M0, see PLAN M1 | open |
| B-006 | minor | Shipping strips logging: a packaged build probably writes no log at all, so the build card's "log path" is empty and a friend's bug cannot be read | expected from UE's Shipping defaults; to be confirmed by `m0_pc_round.md` §7a; `bUseLoggingInShipping` in `Sunturn.Target.cs` likely needs a source engine (refused, technology-production §7) | look under `%LOCALAPPDATA%\Sunturn\` after a run | shell + core (`st_log` writes its own file in Shipping) | open — pending round M0 |
| B-007 | minor | Stars are not drawn: the mood table's `stars` channel reaches `FSunturnSkyState::StarVisibility` and nothing reads it | PC REPORT R3.7 (lines 546-549), `SunturnProbeSky.cpp:199` | any night shot | vista round / image-stack (Q04) | open |
| B-008 | minor | Emissive barely blooms: `EmissiveStrength` 10 reads as ~1–2 at night | PC REPORT R3.7 | night shot of the emissive square | flame-engine (rank 21) with Q04 | open — the mechanic is light: rises to major once flames are emissive |
| B-009 | minor | Lamps burn all day: static meshes have no emissive control, so a lamp's glass stays lit at noon | PC REPORT R5.3 | gallery noon shot | flame-engine (rank 21): one dynamic material instance per instanced group | open |
| B-010 | minor | English phase names on the PC's dial ("dawn", "noon"…): the Turkish-first change was made on Linux after round 3 | HANDOFF §3; round 4 built the Turkish dial (task #11 "Türkçe kadran") | read the dial in any capture | shell | **verify**: round 4 compiled it; the next engine capture must show Turkish names, then close |
| B-011 | minor | Calibration layout: the z = 40 calibration cube is hidden behind the board in the reference layout itself | HANDOFF §3, PC REPORT round 3 | the calibration shot | pipeline (cal assets) | open — tool only, never shown to the owner |
| B-012 | minor | `cal_axes` and `cal_cube` render with the Default Material (instanced components ignore the imported material) | PC REPORT round 3, finding 3 (lines 316-324) | calibration shot | shell (non-instanced component for calibration meshes) | open |
| B-013 | minor | With three prompts the maquette's prompt text overflows its panel | round 8 report (`replay1/REPORT.md`) | `a_05_sky_0700.jpg` state | shell / UI | open |
| B-014 | minor | The environment's ElevenLabs key answers 401 (saved under header `Authorization`, the API wants `xi-api-key`) | HANDOFF §5; re-checked 2026-11-27 23:3x (`GET /v1/user/subscription`, no credits) | the curl in HANDOFF §5 | owner (environment settings, 2 min) | open — blocks reading the plan from the API |
| B-015 | minor | `pipeline/setup_env.sh` installs bpy, numpy, … without versions: a fresh container may render differently | `docs/TOOLCHAIN.md` "Gap" | rebuild the venv | pipeline owner | open |
| B-016 | polish | The packaged exe is `Sunturn.exe` with the engine's default icon and no version resource | QUALITY_BAR §0b ("the engine's default icon") | look at the unzipped folder | identity-marks (rank 101) | open — acceptable for the owner's test zip only |
| B-017 | polish | `mus_cmn_menu` 76 s instead of ~90 s; two clock-tick loops exist | HANDOFF §3 | — | audio (Q10) | moot if the music is retired (MUSIC_VERDICT) |
| B-018 | polish | The packaged zip's entry is a bare `Sunturn.exe` + `OKU_BENI.txt`; no Turkish file name for the game | `Paketle.bat` | — | identity / store-and-demo | open |
| B-020 | minor | The judge kit's blind scorer, after its fix round (122 tests, 37 planted cases, the real KF1 A round equal to two hand counts), still has limits an independent verifier found with adversarial answers: (breaks) A third person with a clothing cue gets counted as the heroine. The result is a silent false PASS.; (wrong) Common English negators are not read. Denials like 'far from a fairy tale' and 'anything but cute' count as banned-word FAILs.; (wrong) In Turkish, 'hiç de X değil' is read as a double negation and counted against the check. It is one emphatic denial.; (weak) The banned family is missing common words: 'childish', 'kid-friendly', 'for kids', 'whimsical' and 'çocuksu'. | `docs/handoff/reports/quality__judge-kit-blind-fix.md`; verifier's verdict in the workflow result (2026-11-28) | the verifier's adversarial answers (to be added as fixtures) | judge kit owner — next kit round | open — standing rule until closed: a blind tally is an aid; the recorder reads every answer and the quoted sentences are the evidence (DIRECTOR_NOTES §16) |
| B-021 | minor | Follow-ups from the gate catch-up's independent verifier (none makes the gate falsely green today): the `FString::Join` stub accepts a braced list the engine would reject; the two rules that made round 11 red (TWeakObjectPtr only through its own header; implicit int32 → float) have no self-test case; the new facts-evidence lint accepts a commit that was never built on the PC and skips notes outside its grammar; two labels for one kind of evidence in the facts (round 7 KNOWN vs rounds 9/11 'VERIFIED call form'). And three real slips in the EXPERIMENT file `Shell/SunturnSkelTest.cpp`: the game camera's focus distance has the wrong sign (`16.0f + Z`, about line 614), a missing range check before a log line (about line 517), file-scope state not reset in Spawn | verifier's verdict, 2026-11-28 (`scratchpad/verify_b019/`; workflow result) | the verifier's break-test driver | gate owner (stubs, self-test, lint); shell / PC helper (the experiment file, with its next rebuild) | open |

## To verify and close

| Id | What | Fixed in | Evidence so far | Close when |
|---|---|---|---|---|
| B-019 | The Linux gate was RED at the mock step after PC rounds 9 to 11 (stale stubs; five lines of `Shell/SunturnSkelTest.cpp` and one of `SunturnProbeKf1.cpp` against the gate's own rules) | catch-up of 2026-11-28 (21 engine facts, stubs, self-test 27 → 51 cases, a facts-evidence lint) + the director's five-line patch (commit `15b14ca`) | `bash tools/ci/gate.sh --head` GREEN on `9ae78f1` (all twelve steps, 1680 s, run by the director); an independent verifier re-ran mock (84/84), self-test (51/51) and setup (70) and rejected 56 of 57 planted wrong uses | the PC rebuilds `SunturnSkelTest.cpp` and `SunturnProbeKf1.cpp` with 0 errors and 0 warnings (the feel-lab round builds the whole module) — then move to Closed |
| B-100 | Esc did not quit the maquette (round 6) | round 8 (`ConsumeEscape`, `QuitThroughEngine`) | round 8: "Esc quits in `-game` within 1.9 s, exit 0; `EKeys::Escape` is VERIFIED" (`pc_runs/2026-11-27/REPORT.md`, Round 8) | the M0 Shipping zip also quits on Esc (`m0_pc_round.md` §7a) — then move to Closed |
| B-101 | Round 8 build broke three times on files not in git (`st_world_hour.cpp`, the controller's `EndPlay`, a stale Core) | `make -C native snapshot-check` + `make committed` (core2 integration fix) and `tools/ci/tree_complete.py` (this package) | `tree_complete.py --rev d1b9cd7` reports `st_world_hour.cpp` NOT IN d1b9cd7 (run 2026-11-27) | the director commits the gate and the next PC round passes the `tree` step before it is sent |

## Closed

| Id | What | Closed by (evidence) |
|---|---|---|
| — | (none yet) | |
