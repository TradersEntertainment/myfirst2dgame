# Report: fix:python-r1 (shell verification workflow, step 1)

DISPOSITIONS
- F15: fixed on the Python side; the C++ side is still needed (see CPP_FOLLOWUPS). The summary line is unchanged and is still the last line: "Sunturn setup finished: N meshes, M sounds, K errors". When anything was imported, the line just before it now says (TR then EN): "Oyun Play (PIE) içinde açıksa F5'e basın ya da Stop ve tekrar Play: yeni varlıklar yüklenir. / If the game is running in Play (PIE), press F5 or Stop and Play again to load the new assets." probe.json and SunturnProbe.cpp are outside my write scope.
- F16: fixed. scan.plan_imports now trusts the state record: same sha1 and its asset still exists means skip, whatever the manifest says. runner._phase_scan builds an entry for each up-to-date file: the previous manifest entry when its path matches the state record, otherwise one rebuilt from the record (meshes through discover.describe_mesh, audio as {"path"}). If a mesh cannot be described it is queued again. Failed jobs no longer delete their state record; the next run retries anyway when the asset is gone or the sha1 differs. A new extra: post_import_mesh_fixups saves the mesh right after turning collision and Nanite off, so an interrupted run leaves cleaned meshes on disk.
- F17: parts (1)-(3) fixed, part (4) rejected. (1) Import order is now meshes, then the "ambience" and "ui_sounds" ids from Content/Sunturn/Data/probe.json (read only, optional), then the other sounds. (2) gen_manifest.json, in the same shape, is written after the mesh group, after the probe-sound group, and every 25 other sounds. (3) Audio polls do no forced rescan any more: the reported imported_object_paths entry is checked with does_asset_exist, loaded and type-checked. Otherwise the code lists AUDIO_ROOT without recursion and without a rescan; I checked on Epic's 5.8 AssetRegistry page that get_assets_by_path(include_only_on_disk_assets=False) includes UObjects. A sound that stays invisible gets a rescan only every 10th poll (AUDIO_RESCAN_EVERY). (4) AUDIO_SCOPE rejected: with (1) and (2) the probe works early anyway, and a scope filter would leave the manifest incomplete. Two more changes for the director's "calm first launch" rule: a progress line at least every 5 s ("import progress: a/b done; still working on <kind> <id> (<strategy>, N s)"), and the ScopedSlowTask no longer calls make_dialog_delayed, so no progress window opens. Small fix found on the way: each tick now starts at least one job, so a slow clock can never stall the queue.
- F18: fixed. The breaker trips only when SoundFactory does not list .ogg AND OGG_FAIL_STREAK = 2 .ogg files in a row produced nothing. Any .ogg success resets the streak. If SoundFactory lists .ogg, the breaker never trips.
- F19: confirmed (`git check-ignore` says the .tmp is not ignored). Needs the .gitignore line below; I am not allowed to edit .gitignore. The leftover .tmp is overwritten and renamed on the next successful write.
- F20: fixed. There is one definition now; the effective values are kept: SYNC_NOTHING_TIMEOUT 10 s / 200 ticks, ASYNC 180 s / 60 ticks. docs/SETUP_SCRIPT.md has a timeouts table. docs/handoff/reports/shell__shell_python-setup.md still quotes the old values (180 s / 600 ticks, and 10 s / 20 ticks in its OGG example); it is outside my scope.
- F21: fixed. init_unreal._schedule and runner.start both check unreal.is_editor() before scheduling or starting. It is VERIFIED in the facts, and I confirmed it on Epic's module/unreal page: "tells if the editor is running or not". If the call itself raises, the code assumes the editor. Second part, done more generally: a failed import keeps the previous manifest entry when that asset still exists, and logs "import failed, kept the previous asset ...".

TESTS
- Before: "Ran 36 tests ... OK". After: "Ran 47 tests in 2.136s / OK" (/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py).
- Discipline: I tightened the fake first. ScopedSlowTask.make_dialog and make_dialog_delayed now count progress windows, and run_setup asserts the count is 0. The fake also gained these simulation hooks: is_editor() (with a facts comment), a scan_paths_synchronous call log, no_import_hints, registry_needs_scan and bad_audio. With those changes 35 tests went red, then all were green after the package fixes.
- New tests: interrupted run resumes without re-importing; probe sounds come first and a manifest is written right after the meshes; no rescan of the audio folder (with and without reported paths); fallback rescan finds sounds when there are no paths and the registry lags; progress line during a long wait (fake clock); one bad .ogg does not disable the others (2 tests); the .ogg breaker still trips on an unsupported format (test_ogg_not_supported now uses 3 .ogg files); a failed re-import keeps the working asset; no scheduling outside the editor; config assigns each setting once (AST check); mesh saved right after its clean-up.
- I mutation-checked each fix on a scratch copy. Every new test fails when its fix is reverted; the no-rescan test was strengthened after its first version did not catch the revert.
- All package files byte-compile with python3 -m py_compile. The Python 3.9 syntax test passes. No new engine names were used, so the facts files are unchanged by me; they show as modified in git status from someone else's work.

MANIFEST CONTRACT
Unchanged (version 1). It is now written several times per run, always in this shape; an intermediate one simply lists fewer entries.
{
  "version": 1,
  "engine_version": "5.8.0",
  "generated_at": "2026-11-27T12:00:00+00:00",
  "meshes": {
    "cal_board": {
      "path": "/Game/Sunturn/Gen/Meshes/cal_board/cal_board.cal_board",
      "slots": ["opaque", "emit_test"],
      "bounds_cm": [-100.0, -20.0, 0.0, 100.0, 20.0, 209.0]
    }
  },
  "audio": {
    "ui_select": { "path": "/Game/Sunturn/Gen/Audio/ui_select.ui_select" }
  },
  "enhancements": {
    "glow": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_Glow.M_Sunturn_Glow" },
    "tint_opaque": { "ok": true, "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_TintOpaque.M_Sunturn_TintOpaque" },
    "painterly_post": { "ok": false, "path": "", "note": "not built yet" },
    "particles": { "ok": false, "path": "", "note": "not built yet" },
    "sky_dome": { "ok": false, "path": "", "note": "not built yet" },
    "water": { "ok": false, "path": "", "note": "not built yet" },
    "wind_foliage": { "ok": false, "path": "", "note": "not built yet" }
  },
  "errors": []
}
The cal_board slot names and bounds are illustrative: the real values are read from the imported asset.

CPP_FOLLOWUPS
1. F15 text, in both probe.json texts.import_missing and the built-in defaults in SunturnProbe.cpp:178-181. Replace lines 1 and 3 with:
   TR: "Varlıklar henüz içe aktarılmadı. Python kurulumu bitince (Output Log: 'Sunturn setup finished') F5'e basın ya da Stop ve tekrar Play."
   EN: "Assets have not been imported yet. When the Python setup has finished (Output Log: 'Sunturn setup finished'), press F5 or Stop and Play again."
   The log phrase is exact.
2. Nothing else is required. Optional: the shell cannot tell an intermediate manifest from a final one (the contract is unchanged on purpose). F1 already shows the counts; if a "setup still running" hint is wanted later, it needs a new manifest key, which is a contract change for the director to decide.

GITIGNORE
Sunturn/Content/Sunturn/Data/gen_manifest.json.tmp
(or replace the existing line with: Sunturn/Content/Sunturn/Data/gen_manifest.json*)

SPEC QUESTIONS
none

REMAINING RISKS
1. Unverified here: does the real 5.8 import task fill imported_object_paths, and does the registry list a fresh in-memory SoundWave without a rescan? The doc says it does, but I could not run it. If neither works, every sound waits until the every-10th-poll rescan, which is slower but still finds it. If even that fails, each sound times out. Log: "audio <id> (...): strategy soundfactory failed: timed out after 10 s / 200 ticks (no SoundWave found for <id> ...)".
2. Without the progress window there is no Cancel button; to stop, the owner closes the editor, and the next launch resumes. Log every ≥5 s: "import progress: a/b done; still working on mesh <id> (<strategy>, N s)".
3. Imported SoundWaves (roughly 120 MB) stay in memory until the editor closes. No log line; the editor may feel heavier on first launch.
4. A failed re-import whose leftover asset has the old path is "kept", even if that leftover came from a partial import. The error is still listed. Log: "mesh <id>: import failed, kept the previous asset /Game/Sunturn/Gen/Meshes/<id>/<Name>.<Name>".
5. If unreal.is_editor() raises, the setup assumes the editor and runs. Log: "unreal.is_editor() failed (...); assuming the editor".
6. If an engine imports no .ogg at all, two .ogg files spend their full timeouts before the breaker trips. Log: "2 .ogg files in a row produced nothing and SoundFactory does not list .ogg: the remaining .ogg files are skipped - ship .wav twins in SourceAssets".

Files touched:
- /home/user/myfirst2dgame/Sunturn/Content/Python/init_unreal.py
- /home/user/myfirst2dgame/Sunturn/Content/Python/sunturn_setup/{config,discover,importer,runner,scan}.py
- /home/user/myfirst2dgame/pipeline/tests/test_setup.py
- /home/user/myfirst2dgame/pipeline/tests/fake_unreal/unreal.py
- /home/user/myfirst2dgame/docs/SETUP_SCRIPT.md
Epic reference pages are cached in /tmp/sunturn-fixpy/ (module_unreal.html, AssetRegistry.html).
