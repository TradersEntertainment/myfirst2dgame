# Report: shell:python-setup (shell workflow)

> **Note added after the step-1 verification (2026-11-27):** the import timeouts quoted below are out of date.
> `Sunturn/Content/Python/sunturn_setup/config.py` and `docs/SETUP_SCRIPT.md` are authoritative
> (sync "nothing appeared" 10 s / 200 ticks, async 180 s / 60 ticks). The package also changed in the fix pass:
> see `docs/handoff/reports/verify__fix-python.md`.

The editor-time setup package (TECH_SPEC §9.4, v1) is written, and all 36 tests pass against the strict fake `unreal` module. Nothing here ran inside Unreal: every claim about real engine behaviour below is untested until the owner opens the editor.

**Files written**
- `/home/user/myfirst2dgame/Sunturn/Content/Python/init_unreal.py` — schedules the setup from a post-tick callback, waits at least 60 ticks and for `is_loading_assets()` to be False, then runs once. It cannot raise. Setting the environment variable `SUNTURN_SETUP_DISABLE=1` turns the automatic run off.
- `/home/user/myfirst2dgame/Sunturn/Content/Python/sunturn_setup/`:
  - `__init__.py` — `run(force=False)` and `status()`.
  - `config.py`, `log.py`, `scan.py`, `importer.py`, `discover.py`, `manifest.py`, `materials.py`, `runner.py` — the modules you asked for.
  - Two small helper modules I added: `ueutil.py` (guarded `setp`/`getp`, asset-registry listing) and `fileio.py` (atomic UTF-8 JSON writes).
- `/home/user/myfirst2dgame/pipeline/tests/fake_unreal/unreal.py` — the strict fake. Every implemented name has a `# facts:` comment. Unknown attributes or editor properties raise AttributeError.
- `/home/user/myfirst2dgame/pipeline/tests/test_setup.py` — works with plain unittest and with pytest.
- `/home/user/myfirst2dgame/docs/SETUP_SCRIPT.md` — Turkish first, then English.
- Facts files, additions only:
  - `/home/user/myfirst2dgame/docs/UE_API_FACTS.md` — new section "Additions by the editor setup-script task".
  - `/home/user/myfirst2dgame/docs/ue_api_facts.json` — 10 member entries. JSON formatting was preserved byte for byte.
  - I checked these with curl against Epic's 5.8 Python pages (saved in `/tmp/sunturn-setup/pages/`).
  - One finding matters for anyone using colours: `unreal.LinearColor` defaults alpha to 0.0 in Python, so always pass `a=1.0`.

Your main session committed a snapshot while I was working (commit ac9980c). The changes I made after that, to `config.py`, `importer.py`, `log.py`, `runner.py` and the fake, are uncommitted; `test_setup.py` and `SETUP_SCRIPT.md` are untracked. I ran no state-changing git commands.

**Behaviour you should know about**
- **Manifest format:** exactly as specified. Enhancement entries that are not built also carry an extra `"note"` key ("not built yet" or "build failed; stock materials are used"). That is the only addition.
- **Diagnostics go elsewhere:** per-slot material paths, parent material and parameter names go to `Saved/SunturnSetupDetails.json`, so the manifest format stays untouched.
- **Mesh import strategies**, tried in order:
  1. AssetImportTask with the default Interchange glTF stack (gives Epic's stock materials).
  2. AssetImportTask with our own Interchange pipeline override.
  3. Interchange `scripted_import_asset_async`.
- **Waiting and completion:** all waiting happens across ticks. A job is finished when the asset registry shows a StaticMesh (or SoundWave) and the folder content is unchanged for 2 polls.
- **Timeouts:**
  - Strategies 1 and 2: 60 s / 60 ticks, or 10 s / 20 ticks if nothing at all appeared.
  - Interchange async: 180 s / 600 ticks.
- **Asset names are never assumed.** The mesh is picked by class: exact name match first, then a name containing the id, then most triangles. Audio is picked from the paths the import task reports, then any newly appeared SoundWave, then a name match.
- **Changed meshes** have their own `Gen/Meshes/<id>` folder force-deleted before re-import. If a changed file then fails to import, the old asset is gone and the game shows a placeholder until the file is fixed.
- **After the default-stack import:** collision is removed and Nanite turned off.
- **Materials:** an existing material is rebuilt in place (`create_asset` is never called on an existing path), and `automated=True` is set and read back before any import. Together these mean no dialogs.
- **Materials built:** `glow` (unlit additive; emissive = `Color` × `Intensity` × saturate(1 − 4·dot(uv−0.5, uv−0.5))²) and `tint_opaque` (lit; `BaseColor`, `Roughness`). The falloff was checked numerically with a small graph evaluator in the fake. Stubs: wind_foliage, water, sky_dome, particles, painterly_post.

**Test results**
`/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`:
```
Ran 36 tests in 6.695s
OK
```
- Also passes under python3.11, and under pytest in a scratch venv: `36 passed in 4.46s`. The project venv at `/opt/sunturn/venv` has no pytest installed.
- The happy path uses the real `cal_axes`, `cal_board` and `cal_cube` files. Slot names and `bounds_cm` match their sidecars (bounds converted with U = 100·(S.x, −S.z, S.y), within 1 cm), but both come from the fake importer reading the GLB, not from Unreal.
- What the tests cover:
  - Normal runs: incremental re-run with nothing re-imported, a changed file re-imported, `force=True`, an asset deleted in the editor being re-imported, and a removed source file plus a broken manifest.
  - Import failures: one strategy raising, all strategies raising, imports that never complete, a file with no StaticMesh, asset names that differ from file names, OGG unsupported, a WAV twin winning, and a duplicate asset id.
  - Engine and editor edge cases: a folder that cannot be cleared, a material compile error or a refused asset creation isolated from the rest, missing properties on older engines, a re-entrant tick during import, and the user pressing Cancel.
  - Start-up (`init_unreal.py`): non-ASCII paths with spaces, the registry wait, the package failing to import, registration failing, no `unreal` module, the disable variable, and a crash inside a tick being contained.
  - Static checks: Python 3.9 syntax, and every `unreal.X` name in the package must appear in `ue_api_facts.json`.

**Unreal API names used (facts labels)**
- **Module functions:** `register_slate_post_tick_callback`, `unregister_slate_post_tick_callback`, `log`, `log_warning`, `log_error`, `get_editor_subsystem` — VERIFIED.
- **Every object:** `_ObjectBase.get_editor_property`, `set_editor_property`, `get_path_name` — VERIFIED.
- **Paths:** `Paths.project_dir`, `project_saved_dir`, `project_log_dir`, `convert_relative_path_to_full`; `SystemLibrary.get_engine_version` — VERIFIED.
- **Progress:** `ScopedSlowTask(work, desc)` — VERIFIED (added); `enter_progress_frame`, `should_cancel` — VERIFIED; `make_dialog_delayed` — VERIFIED on the 5.8 page (added), not proven to exist in 5.5, so it is only called after a `hasattr` check.
- **Asset registry:**
  - `AssetRegistryHelpers.get_asset_registry`; `AssetRegistry.is_loading_assets`, `scan_paths_synchronous`, `get_assets_by_path` — VERIFIED.
  - `AssetData.package_name`, `asset_name`, `asset_class_path` (with fallback to `asset_class`); `TopLevelAssetPath.asset_name` — VERIFIED.
- **Editor asset library and saving:** `EditorAssetLibrary.does_asset_exist`, `does_directory_exist`, `make_directory`, `delete_directory`, `delete_asset`, `load_asset`, `save_directory`, `save_loaded_asset`; `EditorLoadingAndSavingUtils.save_dirty_packages` — VERIFIED.
- **AssetTools import:**
  - `AssetToolsHelpers.get_asset_tools`; `AssetTools.import_asset_tasks`, `create_asset` — VERIFIED. Calling `create_asset` over an existing asset is UNSURE, and the package never does it.
  - `AssetImportTask.filename`, `destination_path`, `automated`, `replace_existing`, `replace_existing_settings`, `save`, `async_`, `factory`, `options`, `imported_object_paths` — VERIFIED.
  - `SoundFactory.formats`, `auto_create_cue` — VERIFIED.
- **Interchange manager:**
  - `InterchangeManager.get_interchange_manager_scripted`, `create_source_data` (static), `can_translate_source_data`, `scripted_import_asset_async` — VERIFIED.
  - `ImportAssetParameters.is_automated`, `override_pipelines`, `replace_existing` (late addition), `force_show_dialog` — VERIFIED.
  - `SoftObjectPath(path_string)` — VERIFIED (added).
  - `InterchangePipelineStackOverride.add_pipeline` — VERIFIED.
- **Interchange pipeline settings:**
  - `InterchangeGenericAssetsPipeline`: `use_source_name_for_asset`, `asset_type_sub_folders`, `import_offset_uniform_scale`, `common_meshes_properties`, `mesh_pipeline`, `material_pipeline` — VERIFIED.
  - Common meshes: `force_all_mesh_as_type`, `vertex_color_import_option`, `recompute_normals`, `import_lods` — VERIFIED.
  - Mesh pipeline: `import_static_meshes`, `combine_static_meshes`, `build_nanite`, `collision` (fallback `import_collision`), `generate_lightmap_u_vs` — VERIFIED.
  - Material pipeline: `import_materials`, `material_import`, `search_location`, `texture_pipeline`; texture pipeline `import_textures` — VERIFIED.
  - Enums `IFMT_STATIC_MESH`, `IVCIO_IGNORE`, `IMPORT_AS_MATERIAL_INSTANCES`, `LOCAL` — VERIFIED.
  - Whether the transient pipeline passed by soft path is honoured is UNSURE; if not, the default stack is used.
- **Mesh reading and clean-up:**
  - `StaticMesh.get_bounds`, `static_materials`, `get_num_triangles`; `BoxSphereBounds.origin`, `box_extent`; `Vector.x/y/z` — VERIFIED.
  - `StaticMaterial.material_slot_name`, `imported_material_slot_name`, `material_interface`; `MaterialInstance.parent` — VERIFIED.
  - `StaticMeshEditorSubsystem.remove_collisions`, `get_nanite_settings`, `set_nanite_settings` — VERIFIED; `MeshNaniteSettings.enabled` — VERIFIED (added).
- **Sound:** `SoundWave.looping` — VERIFIED.
- **Material editing:**
  - `MaterialEditingLibrary.create_material_expression`, `connect_material_expressions`, `connect_material_property`, `recompile_material`, `get_statistics`, `layout_material_expressions`, `delete_all_material_expressions`, `get_material_expression_input_names`, `get_scalar_parameter_names`, `get_vector_parameter_names`, `get_texture_parameter_names`; `MaterialStatistics.num_pixel_shader_instructions` — VERIFIED.
  - `Material` with `blend_mode`, `shading_model`, `used_with_instanced_static_meshes` — VERIFIED; `MaterialFactoryNew()` — KNOWN.
  - Enums `BlendMode.BLEND_ADDITIVE` / `BLEND_OPAQUE`, `MaterialShadingModel.MSM_UNLIT` / `MSM_DEFAULT_LIT`, `MaterialProperty.MP_EMISSIVE_COLOR` / `MP_BASE_COLOR` / `MP_ROUGHNESS` — VERIFIED.
  - Expression classes TextureCoordinate, Subtract, DotProduct, Multiply, OneMinus, Saturate, Power, ScalarParameter, VectorParameter, with the properties `coordinate_index`, `const_b`, `const_exponent`, `parameter_name`, `default_value` — VERIFIED.
  - `LinearColor(r, g, b, a)` — VERIFIED (added).
  - Pin names marked UNSURE in the facts (for example Power's "Base") are never named directly: the package connects to the first pin with `""` or asks the engine with `get_material_expression_input_names`.

**Three most likely failure points on the owner's PC, and what the log will show**
1. **OGG not accepted by UE 5.5.** `SourceAssets` has 46 `.ogg` files.
   - `SoundFactory formats: wav, ...` without `ogg`.
   - Then `audio amb_x (audio/ambience/amb_x.ogg): import failed (soundfactory: skipped: SoundFactory does not list .ogg; assettools_default: timed out after 10 s / 20 ticks (no SoundWave found ...)) - this engine may not import OGG; ship a .wav twin in SourceAssets`.
   - Every other `.ogg` fails at once with `skipped: an earlier .ogg could not be imported by this engine`.
   - Those ids are missing from `audio` and the summary shows a large K.
   - Fix: give each `.ogg` a `.wav` twin with the same id; the WAV is picked automatically.
2. **The Interchange glTF import behaves differently from what we believe.** It might run asynchronously inside AssetTools, name or nest assets differently, or create no mesh. Possible log lines:
   - Success with a different name: `mesh is named 'SM_x' (file id 'x')`.
   - No mesh: `strategy assettools_default failed: import finished without a StaticMesh (got MaterialInstanceConstant x3, Texture2D x2)`.
   - Nothing at all: `... timed out after 60 s / 60 ticks (nothing appeared)`, then the next strategy's attempt.
   - If all three strategies fail: `mesh <id> (meshes/<set>/<id>.glb): import failed (...)`, and the game shows a placeholder.
   - Slot names decorated by the importer appear in the success line `imported as <path>, slots [...]`.
3. **The start-up path itself does not run, or a required plugin is off.**
   - If the PythonScriptPlugin is disabled, there is no `SunturnSetup.log` and no `[sunturn] setup scheduled` in the Output Log.
   - If EditorScriptingUtilities is off, the log fills with `does_asset_exist(...) failed: AttributeError ...` / `load_asset(...) failed`, and meshes end with `could not load <path>`.
   - If the package will not import: `[sunturn] setup package could not be imported, nothing was done: ...`.
   - In every case the summary line `Sunturn setup finished: N meshes, M sounds, K errors` is missing or has a large K.

Less likely but possible: `enhancement glow failed: BuildError: ...` (a material problem). This is harmless — the game falls back to the stock materials.
