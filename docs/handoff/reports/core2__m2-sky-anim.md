# Report: core M2 — sky / time model and puppet animation (single agent, 2026-11-27)

The director re-ran the gate after the agent finished: `make -C native JOBS=2 test` → lint self-test 50/50,
lint 65 files 0 findings, **89 tests, 0 failed in each of gcc17 gcc20 clang17 clang20 asan libcxx**.
(54 tests existed before; 35 are new: test_mood 6, test_sky 13, test_rig 5, test_anim 11.)
`validate_schemas.py`: all 10 data files ok. `make sim` (`st_sim --check-data`): 0 errors.

## What the engineer found
- The previous engineer had most of the substance right: the frozen sun/moon formula matched DATA_FORMATS 3.4;
  time control (fixed / arc with soft stop / loop), cyclic monotone-cubic mood tracks, shadow and sunbeam
  helpers were correct; 14 tasteful built-in presets; reasonable rig and clip parsers and Puppet runtime.
- Wrong or missing:
  - the lint failure was a **false positive** (a parameter continuation line in st_anim.cpp looked like a
    file-scope object to the line-based check);
  - no pure, off-hour sky query (the mood could only be read through the Sky object);
  - springs used explicit damping, which blows up inside the allowed data ranges; the spring "render
    interpolation" was wrong;
  - repeated warnings allocated a string every call; error messages had no JSON paths;
  - `lean` and `upper` were read by the loader but missing from the rig schema; no per-part emissive or scale;
  - no tests at all; field ranges and defaults were looked up by a loop on every frame;
  - **bug in the architect's stick clips:** reach, carry, astrolabe, sit and similar clips swung limbs
    backwards, away from the camera (signs fixed, checked on a frame strip from the dump tool).

## What was implemented
- `Core/st_mood.{h,cpp}`: constexpr table of default and range per field; `sky_field_default`,
  `sanitize_sky_field`.
- `Core/st_sky.{h,cpp}`: two layers. An immutable `SkyModel` plus **pure functions** that never allocate and may
  be called for any hour any number of times per frame (measured: about 1.2 µs for a full mood sample, 1.6 µs
  for a full SkyView). `Sky` is a thin stateful wrapper (a `SkyModel` plus the gust clock) that uses exactly
  those functions; a test checks both paths agree bit for bit. Wind = the mood's hour track + seeded gust noise.
- `Core/st_rig.{h,cpp}`: strict validation with `file:line:col: <json path>` messages; `parts` optional;
  `make_placeholder_rig`, `load_puppet_data` (a bad or missing rig becomes a one-box placeholder; bad clips
  leave the rest pose).
- `Core/st_anim.{h,cpp}`: implicit spring-damper integration at fixed 1/240 s sub-steps; per-part emissive and
  scale; `outfit_variant`, `part_index`; `part_asset` returns `string_view`; the clip-name contract for Lale
  and Lokum including the kindling clips documented in the header. About 9 µs per puppet update + emit
  (stick rig: 17 joints, 2 springs).
- **Joint output for skinned meshes** (director's request after the owner's change of art direction): a rig
  with zero parts loads and animates. `joint_count`, `joint_name`, `joint_parent`, `joint_local`,
  `emit_joints(world, local*)`: joints in rig order, world and parent-relative, no allocation after the
  first call. Explained in the st_anim.h header and DATA_FORMATS §4.1; test
  `anim_joint_output_for_skinned_meshes`.
- Tests cover: the frozen formula against literal numbers (including the sandbox sundial window and the
  −15.83° beam angle); wrap across midnight; time control in all three modes; pure versus stateful sky;
  continuity of every SkyView field over 48 h; bone-length preservation; loop seam and on-twos; cross-fades
  including an interrupted one, with a positive control that a hard cut does pop; layers, events, look-at
  limits, lean, breath; springs at dt 1/240 … 1/15 (settle within 1 cm of each other; an extreme chain stays
  stable); teleport handling, sockets, outfits and the run-time glass swap; determinism bit for bit; NaN input;
  about 30 malformed rig and clip cases plus 120 random corruptions of the real stick files (also under ASan).
- Data: `rigs/stick.json` and `clips/stick.json` are now written by `native/tools/gen_stick_puppet.py`
  (69 clips, 17 joints, 19 parts): a hanging lantern on a second spring chain, a 7-band `glass` part set, a
  flame part, `lean` and `upper`, hip position tracks, and the CORE_DELTA kindling clips (Lale:
  kneel_kindle_match, kneel_kindle_lens, blow_lantern, pinch_taper, reach_up_lamp; Lokum: settle_bloom,
  rise_lower, flame_sneeze, crane_flicker).
- Tool: `native/tools/st_puppet_dump.cpp` → `native/build/st_puppet_dump` dumps part (and optionally joint)
  transforms per frame as JSON (format: DATA_FORMATS §9 "P").

## Public functions other modules should call
`body_direction(path, hour, &elev)` (also the "little sun" direction at a pool's hour) · `body_state` /
`body_elevation_deg` / `body_azimuth_deg` · `shadow_point_on_plane(tip, L, P, n, out)` ·
`sunbeam_direction_2d` / `sunbeam_angle_deg` · `body_xy` · `elevation_of` / `azimuth_of` ·
`time_control_step(spec, input, dt, t, v)` · `time_clamp`, `time_for_hour` ·
`build_sky_model(chapter, catalog*, model, errors)` / `set_sky_keys` · `sample_mood(model, hour, out)` /
`sample_mood_field` · `fill_sky_view` / `sample_sky_view` · `gust_sample` / `wind_vector` ·
`Sky::init`, `update(dt)`, `mood_at(t, m)`, `fill_view(t, m, out)`, `model()`, `gust()` ·
`parse_sky_presets`, `add_builtin_sky_presets`, `resolve_mood_preset` ·
`load_puppet_data(loader, rig_id, rig, clips, errors)` · `missing_clips` ·
`Puppet`: `init`, `play`, `play_upper` / `stop_upper`, `sync_speed`, `set_root_yaw`, `set_look_target`,
`set_lean`, `set_on_twos`, `set_outfit(set, variant)`, `set_part_emissive` / `set_part_scale`,
`update(dt, wind)`, `pending_events` / `drain_events`, `socket_world`, `emit_parts(view, parts, assets)`,
`emit_joints`.

## Changes outside M2's own files (all additive; logged in native/INTEGRATION_NOTES.md)
- `native/Makefile`: appended an `st_puppet_dump` target; `all` and `test-all` depend on it.
- `native/tools/gen_schemas.py` + regenerated `pipeline/schemas/rig.schema.json`: `lean`, `upper`; `parts`
  no longer required.
- `docs/DATA_FORMATS.md`: one paragraph in §4.1 and the new §9 "P".
- New: `native/tools/gen_stick_puppet.py`, `native/tools/st_puppet_dump.cpp`. `native/tools/gen_stick.py`
  (ARCH) is now out of date for the stick files.

## Known gaps
- MSVC was not run (the PC build will compile these files).
- No Blender previz for puppet dumps yet (poses were checked with a quick 2D image only).
- "No allocation" is by design and inspection, not instrumented.
- Band and tint helpers for the hour light are left to the architect's `st_hourlight`.
- The new kindling clip names are not yet in `st_player.h` (M3 owns it).

## For the integrator, M1 and M3
- **M3:** the World's call order is in st_sky.h. For off-hour questions (a pool's hour, the little sun) call
  `sample_mood(sky.model(), h)` and `body_direction(sky.model().sun, h)`; they never change the sky's state.
  Load puppets with `load_puppet_data`. Add the kindling clip names to the contract lists.
- **M1:** shadow and beam evaluators must use `body_direction`, `shadow_point_on_plane`, `sunbeam_*` (sandbox
  numbers are pinned in test_sky.cpp). `Catalog::load` should call `parse_sky_presets` then
  `add_builtin_sky_presets`. A chapter with no `"moon"` key currently gets a default path 06:00–18:00 (same as
  a default sun): the loader should default the moon to a night path.
- **Integrator / ARCH:** retire `gen_stick.py`. On this shared machine run with `JOBS=2`: the `test` target
  ignores `-j` and uses `JOBS` (default 4).
