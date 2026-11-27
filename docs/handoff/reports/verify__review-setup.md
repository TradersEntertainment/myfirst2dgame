# Report: review:setup (shell verification workflow, step 1)

## Summary

I reviewed the editor Python setup for a real Windows UE 5.8 editor (first launch, Turkish locale) and found no blockers. Every unreal.* name the package uses exists with the right spelling in Epic's 5.8 Python reference. The four Python files that use the engine run on Python 3.11 (I compiled them with python3.11; UE 5.4+ ships 3.11). Then I deleted the .pyc files that created, and the repo is unchanged. The test suite passes: `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` gives "Ran 36 tests in 1.303s / OK".

All findings are about what happens over time (interrupting the run, ordering, cost, OGG fallback) or about hygiene. Nothing here was run in a real editor. Claims about engine behaviour (sync Interchange import, SoundFactory OGG support, init_unreal in -game) are medium/low confidence, as marked on each finding.

CHECKED AND CORRECT (do not "fix" these):
- **Names checked against the 5.8 Python reference** (pages fetched once, cached in /tmp/sunturn-pyreview):
  - AssetImportTask: `filename`, `destination_path`, `automated`, `replace_existing`, `replace_existing_settings`, `save`, `async_` (trailing underscore is right), `factory`, `options`, `imported_object_paths`. `result` is deprecated but the script never reads it.
  - Interchange: ImportAssetParameters `is_automated` / `replace_existing` / `force_show_dialog` / `override_pipelines`. InterchangeManager `get_interchange_manager_scripted`, `create_source_data`, `can_translate_source_data`, `scripted_import_asset_async`. InterchangePipelineStackOverride `add_pipeline`. `SoftObjectPath(path_string)` is a real constructor.
  - InterchangeGenericAssetsPipeline `use_source_name_for_asset`, `asset_type_sub_folders`, `import_offset_uniform_scale`, and the three sub-pipelines. They are [Read-Only] pointers, but changing properties on the sub-objects they return is fine.
  - Common meshes: `force_all_mesh_as_type`, `vertex_color_import_option`, `recompute_normals`, `import_lods`. Mesh pipeline: `import_static_meshes`, `build_nanite`, `collision` and `import_collision` (both exist), `generate_lightmap_u_vs`, `combine_static_meshes` (deprecated, set with quiet=True; a deprecated property only warns). Material pipeline: `material_import`, `search_location`, `texture_pipeline`.
  - Enum members: IFMT_STATIC_MESH, IVCIO_IGNORE, IMPORT_AS_MATERIAL_INSTANCES, LOCAL, MP_EMISSIVE_COLOR / MP_BASE_COLOR / MP_ROUGHNESS, BLEND_ADDITIVE / BLEND_OPAQUE, MSM_UNLIT / MSM_DEFAULT_LIT.
  - SoundFactory: `formats` (Array[str], Read-Write, entries look like "ext;Description") and `auto_create_cue`.
  - Asset registry: AssetData `asset_class_path` (+ deprecated `asset_class`), `package_name`, `asset_name`. TopLevelAssetPath `asset_name`. AssetRegistry `scan_paths_synchronous`, `get_assets_by_path`, `is_loading_assets`.
  - StaticMaterial `material_slot_name`, `imported_material_slot_name`, `material_interface`. StaticMeshEditorSubsystem `remove_collisions`, `get_nanite_settings`, `set_nanite_settings(mesh, settings, apply_changes)`. MeshNaniteSettings `enabled`.
  - ScopedSlowTask `make_dialog_delayed`, `enter_progress_frame`, `should_cancel`. EditorAssetLibrary `delete_directory` / `delete_asset` / `save_directory` / `save_loaded_asset` / `make_directory` / `does_directory_exist`.
  - MaterialEditingLibrary `recompile_material` (returns Array[str] in 5.8, empty = success; the code handles both list and None), `get_statistics`, `delete_all_material_expressions`, `layout_material_expressions`, `get_material_expression_input_names`, `connect_material_property`. MaterialStatistics `num_pixel_shader_instructions`.
  - Expression properties: `parameter_name`, `default_value` (float / LinearColor), `coordinate_index`, `const_exponent`, `const_b`.
- **Material graphs are valid.** float2 − 0.5 → dot → ×4 → 1−x → saturate → pow; VectorParameter × Scalar × falloff → emissive. On the second run the existing material is emptied and rebuilt, and create_asset is never called on an existing path.
- **Struct copy semantics are handled.** Real get_editor_property returns copies of structs. The code writes back where it matters: Nanite settings, and the override_pipelines array (get, append, set).
- **No locale or encoding problems.** No locale module and no float parsing in Python. Every text open() uses encoding utf-8 (reads use utf-8-sig); hashing opens in binary. str.lower() does not depend on locale (no Turkish dotless-i problem). json.dumps always uses '.' for decimals. The C++ ReadUtf8File skips a BOM.
- **Paths are fine.** They come from unreal.Paths and convert_relative_path_to_full, not the working directory. Non-ASCII user names and spaces are tested, and the Saved/Logs folders are created when missing. Path lengths stay far below 260 characters.
- **The manifest contract matches the C++ reader field by field.**
  - Python writes `version` int, `engine_version` str, `generated_at` str; `meshes.<id>` = {path "/Game/Sunturn/Gen/Meshes/<id>/<Name>.<Name>", slots [str], bounds_cm [6 numbers]}; `audio.<id>` = {path}; `enhancements.<name>` = {ok bool, path str, note?}; `errors` [str].
  - SunturnAssetLibrary.cpp reads `path` → LoadObject<UStaticMesh>, accepts slots as plain strings, keeps only `ok == true` enhancements, and ignores `note`.
  - Trace cal_board: SourceAssets/meshes/cal/cal_board.glb → MeshJob dest /Game/Sunturn/Gen/Meshes/cal_board → the registry finds the single StaticMesh by class → manifest meshes.cal_board.path → ManifestMeshPaths → LoadMeshPath → UStaticMesh*.
  - Trace ui_select: ui/ui_select.wav → SoundFactory → /Game/Sunturn/Gen/Audio/ui_select.ui_select → LoadObject<USoundBase>. The C++ also has a fallback by naming convention.
- **init_unreal.py cannot raise or hang startup.** Every path is in try/except, the registration only schedules work, there is a re-entrancy guard, and it gives up waiting for the registry after 36000 ticks. Closing the editor mid-import is safe: state and manifest writes are atomic, files are re-hashed on the next run, and the case is handled (but see finding 1 about wasted work).
- **OGG through SoundFactory is very likely supported in 5.8 (medium confidence).** To my knowledge SoundFactory adds "ogg;OGG Vorbis…" to `formats` on Windows. The script reads `formats` at runtime anyway and falls back.
- **Git hygiene:** Saved/, Content/Sunturn/Gen/, gen_manifest.json and __pycache__ are ignored; SourceAssets is not. The only gap is finding 4.

WHAT THE PROBE NEEDS FROM THE IMPORT: three meshes (cal_board, cal_axes, cal_cube) and three sounds — amb_kap_dawn_chorus.ogg and amb_pro_crickets.ogg (both OGG-only, no WAV twin) and ui_select.wav. SourceAssets actually holds 192 .wav + 47 .ogg = 239 audio files. None of the 47 .ogg files has a .wav twin.

NOT VERIFIABLE HERE:
- Whether AssetTools + Interchange import is truly synchronous with async_=False.
- Interchange mesh naming (SM_ prefix or node name).
- Whether Interchange creates sub-folders.
- Whether the Python plugin runs init_unreal.py in a -game process.

The code copes with the first three by looking assets up by class in the asset registry; the fourth is finding 5.

WHERE THE FAKE unreal MODULE IS MORE PERMISSIVE THAN THE REAL ENGINE (none of these makes a test prove something false about the current code):
- It returns live struct objects instead of copies.
- It imports instantly, with no shader compiling.
- AssetImportTask honours `automated` exactly.
- It has no notion of the time a force-rescan costs (see finding 2).

## Findings (6)

### 1. [minor · confidence high · owner python] Closing the editor before the import finishes makes the next launch re-import every file already imported

- **Where:** `Sunturn/Content/Python/sunturn_setup/scan.py:828`
- **Detail:** State is saved after each job (runner._job_finished -> scan.save_state), but gen_manifest.json is written only in the discover/manifest phases, after the WHOLE queue (3 meshes + 239 sounds) is done. If the owner closes the editor mid-run, the next launch has state records but no manifest entries. plan_imports then hits `elif not isinstance(prev, dict) or not prev.get("path"): f.reason = "not in manifest"` for every finished file and queues it again. AudioJob.prepare even deletes the previous asset (prev_path comes from the state record) before re-importing. Nothing breaks, but the multi-minute first import starts over each time it is interrupted. This follows from the code (high confidence).
- **Suggested fix:** In plan_imports, trust a state record whose sha1 matches and whose asset still exists, even when the manifest lacks it: replace the two manifest branches with `elif exists(rec.get("path")): continue` placed before them (keep `reason = "asset missing in project"` otherwise). In runner._phase_discover, fall back to the state record when the previous manifest has no entry: for meshes, re-describe via discover.describe_mesh(rec["path"]); for audio, `{"path": rec["path"]}`.

### 2. [minor · confidence medium · owner python] Audio pass: 239 serial imports with O(n^2) forced rescans; the manifest exists only at the very end, and the probe's ui_select is imported last

- **Where:** `Sunturn/Content/Python/sunturn_setup/runner.py:204`
- **Detail:** The probe plays only amb_kap_dawn_chorus, amb_pro_crickets and ui_select. The queue still holds every file, sorted by path, so ui/ui_select.wav is the last of 242 jobs. Only the head job advances (about one audio job per tick). Each audio job calls list_folder -> assets_in(..., rescan=True) -> scan_paths_synchronous([AUDIO_ROOT], True) three times: before_strategy, the immediate poll, and the next tick's poll. That re-reads the header of every package already in the flat Audio folder: about 3 x sum(1..239) = 86k header reads in total, up to about 700 per tick near the end. The editor stutters for several minutes on first launch. All imported SoundWaves stay resident (about 120 MB of WAV plus decoded OGG). If the owner presses Play before the final 'Sunturn setup finished' line, there is no manifest yet: the C++ falls back to naming conventions and shows placeholders or silence for anything not imported or named differently. Cost estimate: medium confidence. Ordering and timing: high (from the code).
- **Suggested fix:** (1) Order the queue so the probe works early: meshes first, then the sound ids listed in Content/Sunturn/Data/probe.json ('ambience' and 'ui_sounds' values), then the rest. (2) Write the manifest once right after the mesh jobs and then every ~25 audio jobs; it is cheap and atomic. (3) For audio polls, avoid the forced folder rescan: call assets_in(config.AUDIO_ROOT, recursive=False, rescan=False) (in-memory assets are listed anyway because include_only_on_disk_assets defaults to False), and trust a hinted imported_object_paths entry plus EditorAssetLibrary.does_asset_exist before listing the folder. (4) Optionally add config AUDIO_SCOPE = "all" | "probe" so the owner can skip the 236 unused sounds for the first test.

### 3. [minor · confidence high · owner python] One failing .ogg disables every other .ogg in the run, including both ambience beds the probe plays

- **Where:** `Sunturn/Content/Python/sunturn_setup/importer.py:437`
- **Detail:** AudioJob._give_up sets _SOUND_FORMATS["ogg_failed"] = True when every attempt text contains 'skipped', 'nothing' or 'no SoundWave'. A genuine per-file failure also produces 'timed out ... (no SoundWave found for ...)', for example one OGG that libsndfile cannot decode. From then on, AudioJob.prepare skips every remaining .ogg with 'an earlier .ogg could not be imported'. The OGGs are sorted by path, and ambience/amb_fin_festival_square.ogg is the very first OGG in the queue. One bad file therefore silences amb_kap_dawn_chorus and amb_pro_crickets, the probe's only ambience; neither has a WAV twin. Logic: high confidence.
- **Suggested fix:** Trip the breaker only when the format itself is unsupported: set ogg_failed only if the soundfactory attempt was skipped because 'SoundFactory does not list .ogg' (i.e. 'ogg' not in soundfactory_formats()). Alternatively require two consecutive OGG failures before skipping the rest. Keep per-file timeouts otherwise.

### 4. [minor · confidence high · owner python] gen_manifest.json.tmp in Content/Sunturn/Data is not git-ignored

- **Where:** `.gitignore:10`
- **Detail:** fileio.write_json_atomic writes "<path>.tmp" first. If os.replace fails three times (antivirus or an open viewer holding the file) and the following os.remove(tmp) also fails, or the editor dies between write and rename, Sunturn/Content/Sunturn/Data/gen_manifest.json.tmp stays behind. I checked with `git check-ignore`: only Sunturn/Content/Sunturn/Data/gen_manifest.json is ignored, so the .tmp would show up as an untracked file in the owner's repository. The Saved/*.tmp files are already covered by Sunturn/Saved/.
- **Suggested fix:** Change the line to `Sunturn/Content/Sunturn/Data/gen_manifest.json*` (or add `Sunturn/Content/Sunturn/Data/*.tmp`).

### 5. [minor · confidence high · owner python] Timeout constants defined twice with different values; the handoff report quotes values the code does not use

- **Where:** `Sunturn/Content/Python/sunturn_setup/config.py:60`
- **Detail:** config.py defines `SYNC_NOTHING_TIMEOUT_S = 10.0 / SYNC_NOTHING_TIMEOUT_TICKS = 20`, then the same block again with `SYNC_NOTHING_TIMEOUT_TICKS = 200`; the later value wins. ASYNC_STRATEGY_TIMEOUT_TICKS is 60, while docs/handoff/reports/shell__shell_python-setup.md says 'Interchange async: 180 s / 600 ticks' and its OGG example says '10 s / 20 ticks'. Behaviour is acceptable, but whoever tunes the timeouts will edit the first block and nothing will change.
- **Suggested fix:** Delete the second SYNC_NOTHING_TIMEOUT_* block and keep a single definition with the intended value (200 ticks is the effective one today). Update the report and docs/SETUP_SCRIPT.md to match.

### 6. [minor · confidence low · owner python] No editor-only guard: if Python startup scripts also run in a -game / standalone process, the setup could overwrite a good manifest with an empty one

- **Where:** `Sunturn/Content/Python/init_unreal.py:83`
- **Detail:** _schedule() registers the setup whenever `unreal` imports. If the Python plugin also executes init_unreal.py in an uncooked `UnrealEditor.exe <project> -game` process (Launch Standalone Game), EditorAssetLibrary / AssetTools calls fail outside the editor. In that case: plan_imports' exists() returns False, so every file becomes 'asset missing'; every import fails; _phase_discover skips failed ids, so a manifest with empty meshes/audio overwrites the good one; and _job_finished pops the state records, so the next editor launch re-imports everything. I could not verify whether the plugin runs startup scripts with -game (hence low confidence). The guard is cheap and uses only a VERIFIED name (unreal.is_editor, facts 'unreal (module)').
- **Suggested fix:** In _schedule(), before registering, add: `if not _unreal.is_editor(): _say("info", "not the editor: setup not scheduled"); return` (inside the existing try). Also make discover keep the previous manifest entry when a failure happened in a run where zero imports succeeded.

## Table / raw evidence

```
Test run: /opt/sunturn/venv/bin/python /home/user/myfirst2dgame/pipeline/tests/test_setup.py -> 'Ran 36 tests in 1.303s' / 'OK'.
python3.11 -m py_compile on init_unreal.py and the four engine-facing sunturn_setup modules -> no errors (generated .pyc files deleted afterwards).
Names checked on Epic 5.8 Python reference pages (cached in /tmp/sunturn-pyreview): SoundFactory, TopLevelAssetPath, AssetData, AssetImportTask, ImportAssetParameters, InterchangeManager, InterchangePipelineStackOverride, InterchangeGenericAssetsPipeline / MeshPipeline / MaterialPipeline / CommonMeshesProperties, MeshNaniteSettings, StaticMeshEditorSubsystem, StaticMaterial, AssetRegistry, ScopedSlowTask, EditorAssetLibrary, MaterialEditingLibrary, MaterialStatistics, SoftObjectPath, MaterialExpression{Power, DotProduct, ScalarParameter, VectorParameter, TextureCoordinate}, enums InterchangeMaterialImportOption / InterchangeMaterialSearchLocation / InterchangeForceMeshType / InterchangeVertexColorImportOption / MaterialProperty / BlendMode / MaterialShadingModel -> all used names present.
SourceAssets: 3 .glb (cal_board, cal_axes, cal_cube), 192 .wav + 47 .ogg (0 .ogg files have a .wav twin), 118 MB of audio.
Probe sounds (probe.json): amb_kap_dawn_chorus (.ogg), amb_pro_crickets (.ogg), ui_select (.wav).
```
