# Report: facts:ue-api (shell workflow)

I built both files. 741 of the 1,045 documented engine members are VERIFIED against Epic's Python API reference, which documents UE 5.8. No C++ was compiled and no editor was run, so nothing here has been tested in a real engine.

**Files written (only these two in the repo):**
- `/home/user/myfirst2dgame/docs/UE_API_FACTS.md` (3,416 lines). It is the human-readable reference.
- `/home/user/myfirst2dgame/docs/ue_api_facts.json`, in the requested format. Two fields were added:
  - `side`: `cpp` entries feed the stub headers. `editor_python` entries document the Python API, and their `cpp` field holds the Python call form.
  - Each class carries `class_confidence` and, where available, the Python page's own file, module and base classes.
- The fetcher, parser, builder, spot-check script and the 283 cached pages are in `/tmp/sunturn-apifacts/`. To regenerate, run `cd /tmp/sunturn-apifacts/tools && python3 -I build.py <out.json> && python3 -I assemble.py`.

**How VERIFIED was checked:** the builder looks every Python name up in the parsed pages and will not mark a member VERIFIED unless it is there. For Blueprint-callable functions it also compares the C++ parameter count with the Python parameter list. All mismatches were fixed or are explained in the notes (Blueprint `K2_` wrappers and out-parameters).

**Spot-check:** I re-opened the raw downloaded HTML for 62 members spread across 30 pages. All 62 were found with the exact spelling; the list is in §11.1 of the MD.

**What it covers:**
- **Core:** FString, FName, FText, UTF-8 conversion, file paths and file I/O, command line, dates, logging, math, containers, object pointers and Json.
- **Framework:** UObject macros, actor/component lifecycle, spawning, game mode, player controller input and view target, key names, HUD/Canvas drawing, fonts, gameplay statics, user settings, console variables.
- **Scene:** scene, primitive, static mesh, instanced static mesh, static mesh asset, materials and dynamic material instances (including parameter discovery), textures.
- **Lighting and atmosphere:** all light types, sky light, sky atmosphere, height fog with volumetric fog, volumetric clouds, post-process component and 52 post-process fields with their `bOverride_` flags, camera.
- **Audio:** audio component, sound base, sound wave, attenuation settings, fade curves.
- **Build and config:** templates with every line justified (`.uproject`, both `Target.cs`, `Build.cs`, module boilerplate, header rules, warnings-as-errors list, how plain std-library C++ compiles inside the module), plus a 27-line ini table.
- **Editor Python:**
  - Startup via `init_unreal.py` with a tick callback and a re-entrancy guard.
  - Two complete glTF import recipes: an asset-tools import task using the default Interchange stack (optionally overridden), and an import through the Interchange manager with our own pipeline.
  - Audio and font import.
  - A discovery/verification recipe that assumes no asset names.
  - Building materials with the material editing library, including the trick for reading the scene texture inside a Custom node.
  - The material expression classes with their pin names.
  - A section on Epic's glTF material instances (UNSURE).
- 30 traps under "Things that look right but are wrong", and a version-notes table for UE 5.3 to 5.8.

**Counts by confidence:**

| | VERIFIED | KNOWN | UNSURE | total |
|---|---|---|---|---|
| members (191 types) | 741 | 287 | 17 | 1,045 |
| console variables | 1 | 35 | 3 | 39 |
| ini lines | 4 | 21 | 2 | 27 |

**Riskiest UNSURE items and the fallback for each:**
1. **Epic's glTF material parent paths and parameter names.** The editor script records each material's parameter names into `gen_manifest.json` using verified functions (`MaterialEditingLibrary.get_scalar/vector/texture_parameter_names`). The shell then:
   - matches names case-insensitively;
   - if the manifest has none, falls back to the instance's own overridden values (`UMaterialInstance::ScalarParameterValues`, verified);
   - if still nothing is found, logs it and leaves emissive alone.
2. **TTF text through `FSlateFontInfo(path, size)` and the matching Slate canvas text constructor.** Primary path: the editor imports each TTF as a font asset (`FontFileImportFactory`), and the shell draws it with `FCanvasTextItem` (KNOWN). Last resort: `GEngine->GetLargeFont()`, which covers Turkish letters.
3. **Whether UE 5.5 can import `.ogg`.** The script checks `SoundFactory.formats` first. I recommend the audio task also ships a `.wav` copy of every loop; Unreal re-encodes on cook anyway, so nothing is lost.
4. **The internal HLSL names used by the painterly post-process filter** (`SceneTextureLookup`, `GetDefaultSceneTextureUV`). The script checks compile errors (`recompile_material`) or shader statistics (`get_statistics`) and writes a manifest flag; the shell only enables the filter when the flag says it compiled.
5. **The engine's default volumetric cloud material path, and cooking of string-only references.** Load it with `LOAD_NoWarn`; if it is null, hide the clouds. Packaged builds also need `DirectoriesToAlwaysCook` for `/Game/Sunturn/Gen`, or every asset referenced only by path will be missing.
6. **Mouse-wheel polling.** Read both the wheel axis key and the scroll-up/down keys and use whichever reports.
7. **`GetAllScalarParameterInfo`.** Use the manifest names, then the instance's parameter arrays (both verified).
8. **Enhanced Input being the default player-input class since 5.1.** Key polling should still work. If it does not on your PC, add the two legacy input-class lines to `DefaultInput.ini`.
9. **Packaged builds only:** whether Epic's glTF parent materials are flagged for instanced static meshes. Read the cook log; the robust fix is our own parent materials with the flag set.

**Not verified:**
- **Enum casing and defaults:** the C++ spelling of enum values (Python upper-cases them), default arguments, and C++ access levels.
- **Members new since 5.5:** which members in the 5.8 docs do not exist in 5.5 is judged from memory; they are flagged as "late addition".
- **Most ini keys:** renderer, packaging and Windows settings are not in the Python reference. Only the game-maps keys are VERIFIED.
- **Behaviour claims** are knowledge only. Each comes with a verification step or fallback. They are: whether import is synchronous, when `init_unreal.py` runs, Slate font behaviour, and material usage flags in cooked builds.

