# Report: core M4 — UI model, localisation, save, UI rasteriser (single agent, 2026-11-27)

**Director's verification (same night, after the agent finished):**
- `nice -n 5 make -C native JOBS=2 test`: lint self-test 50/50, lint 68 files 0 findings, 38 core headers
  compile on their own; **199 tests, 0 failed** in each of gcc17, gcc20, clang17, clang20, asan, libcxx.
- `make -C native schemas`: every file ok.
- The previews were opened: `previews/ui/_contact_sheet.jpg`, `notebook_P_open_tr_voice_tr.png`,
  `astrolabe_4_three_lenses_selected_tr.png`. They are quiet and adult: letter-spaced capitals with the correct
  Turkish dotted İ ("SAATLİ"), grandfather's hand on paper with every Turkish letter present, an astrolabe
  without numbers. The journal's postcards and sketches are procedural stand-ins, as the report says.
- Not verified by anyone: MSVC; the text baseline against the engine's `DrawText`.

**Director's decisions on the report's open questions:**
- **Fonts: adopt the proposed set** (EB Garamond for the interface, Cedarville Cursive for grandfather's hand,
  Caveat for Lale's; all OFL, licences in `pipeline/ui/fonts/`). Nunito and Patrick Hand are retired with the
  storybook look. The copy into `Data/fonts` and the shell's font table change together, in the integration
  step, followed by a PC round.
- **Gamepad X**: `docs/design/ACTION.md` §2.2 decides — **X is the strike ("fire and contact"), B is the
  hands (interact)**; the fire acts at Lokum stay on X. `ui_glyph_spec` follows that table.
- **The 22:00 lens is "Yatsı"** in Turkish (`DIRECTOR_NOTES.md` §7); the loc string changes in the
  integration step.

The agent's report follows, unchanged.

---

Report: core M4 (UI model, localisation, save, UI rasteriser), 2026-11-27

All four of my modules are now implemented. The full gate is green, and every UI screen has been rendered in both languages and looked at. The previews use a proposed font set (EB Garamond, Cedarville Cursive, Caveat), not the fonts the game ships today. One open question: the gamepad shows X for both strike and interact.

**Gate:** `nice -n 5 make -C native JOBS=2 test` passes:
- lint self-test 50/50; lint 68 files, 0 findings
- 38 core headers compile on their own
- **199 tests, 0 failed in each of gcc17, gcc20, clang17, clang20, asan and libcxx**. 39 of these are mine (test_loc 8, test_text 5, test_save 6, test_ui 20); the other 160 belong to other modules.
- `make -C native schemas` reports all data files ok, including the loc files I added keys to.

## What I found when I arrived
- `st_ui`, `st_text`, `st_loc` and `st_save` were still the architect's stubs: lookups returned `[key]`, the save wrote two fields, wrapping did nothing, and the UI drew only the fade. I rewrote all of them.
- The full `make test` was broken by M1's half-finished `st_rules.cpp` (`start_list` signature). I did not touch it. While it was broken I ran my tests in isolation (g++17, and clang20 with ASan/UBSan); M1 fixed it later and the full gate passed.

## What I implemented
**Core** (`Sunturn/Source/Sunturn/Core/`):
- **`st_loc.{h,cpp}`**
- Tables fall back from the current language to Turkish, then to any other table, then to `[key]`. Each missing key is logged once.
- `{name}` placeholders, plus a check that both languages use the same ones.
- Upper and lower case by an explicit table, never a locale function. Turkish i→İ and ı→I, so "Saatli" becomes "SAATLİ".
- Roman numerals (both directions) and `format_clock`: "05.17" in Turkish, "05:17" in English.
- **`st_text.{h,cpp}`**
- A fallback text measure calibrated on the proposed fonts; it lands within about 5 % of the real width on running text.
- Hand fonts get 1.55× line spacing.
- Word wrap is UTF-8 safe, handles CRLF, empty paragraphs and words longer than a line, and allocates nothing once warm.
- **`st_save.{h,cpp}`**
- Reading is tolerant: wrong-typed fields are reported and defaulted, out-of-range values are clamped, unknown fields are ignored.
- A damaged file keeps its settings if the `settings` object can still be recovered; a file from a newer format keeps only its settings.
- The checkpoint snapshot now has a typed form (`ChapterSnapshot`, `SaveFlame`, `SaveItem`) carrying each flame's hour, kindle serial and reach. A `null` flame means out; the old `"flame": true` reads as struck at the snapshot's hour.
- New fields: `language_chosen`, `progress.crossed`, `lale.pos` (for the action layer), `lokum.spot`.
- **`st_ui.{h,cpp}` and a new `st_ui_menus.cpp`**
- Every widget is drawn with vector commands and text, so nothing depends on an image asset.
- `Ui::set_image_query` tells the UI which images exist; a missing image is never drawn, so the Unreal HUD's magenta box can't appear.
- **Widgets:**
  - **Title card:** numeral · place · hour, letter-spaced capitals.
  - **Prompts:** a row can show several inputs at once (move, jump, strike, interact, companion, astrolabe), with keyboard or gamepad glyphs by the last-used device and hold rings. `draw_chain_hook` is reserved for the combo indicator and draws nothing yet.
  - **Kindle prompt:** match, lens, meet or put-out.
  - **Astrolabe:** the 24 h rim with the chapter's arc bright, the sky hand with sun or moon, the 12 sockets, Lokum's flame glyph (hollow when out), the selector that hops between sky and sockets, the ↑/↓ glyph, the hint pulse and notch, and stops when time is fixed. It draws no numbers.
  - **Notebook page:** grandfather's hand and Lale's hand, the ledger heading, the sketch, line-by-line ink reveal, subtitles and a quiet continue glyph. The page is laid out once from all its lines, so nothing moves as they appear, and the text shrinks to fit a long page.
  - Captions, the bubble as a small engraved sign, fade, letterbox and the debug overlay.
- **Menus:**
  - **Pause:** language, voice language, subtitles, quality, five volume sliders, and quit with a confirmation that defaults to "no".
  - **Journal:** a map dial with the dotted route, chapter pages, postcards, and the lenses with the hour legend.
  - **First-run language choice.**
  - All menus work with keyboard, gamepad and mouse.
- Pure helpers that Game will need: `astrolabe_angle_deg` (midnight at the bottom, noon at the top, clockwise), `astrolabe_arc_angles` (handles arcs across midnight), `notebook_line_ink`, `notebook_needs_subtitle`, `notebook_voice_sound` (falls back to `_tr`), `ui_from_linear`.

**Tests:** `native/tests/test_{loc,text,save,ui}.cpp`. Rule-named tests: `ui_astrolabe_R1_2_flame_glyph_keeps_its_hour_while_the_sky_turns`, and R1.2/R2.2 in the save round-trip. The tests also cover:
- rim geometry and the wrap across midnight
- the notebook layout staying put while lines appear
- menu navigation by keyboard and pointer
- layout determinism
- a NaN/garbage-input fuzz on the UI
- a 1500-round corruption fuzz on the save
- loc coverage of the shipped tables

**Tools and pipeline:**
- `native/tools/st_ui_preview.cpp`, built as `native/build/st_ui_preview`, runs the real `Ui` on hand-made inputs and writes draw-list dumps.
- In `pipeline/ui/`:
- `raster.py`: supersampled PIL rasteriser for every command kind.
- `render_previews.py`: the whole pipeline.
- `notebook_text.py`: copies the notebook lines verbatim from NOTEBOOK.md.
- `make_stand_ins.py`: procedural sketches and postcards.
- `fonts/`: the proposed fonts, with OFL licences and FONTS.txt.

**Previews:** 70 PNGs in `previews/ui/` (35 scenarios in Turkish and English, 17 MB), a contact sheet, and 6 `*_gamefonts.png` comparisons using the fonts shipped today.
- Eight astrolabe situations: prologue without lenses; chapter I turning; a kept flame far from the sky hand; three lenses with the selector on one; flame out; hint pulse; hint notch; mid-raise on gamepad.
- The notebook previews use NOTEBOOK.md's lines verbatim. I re-checked them after the last edits and they had not changed.

Things the previews do not show as final:
- The backdrops are procedural stand-ins, not game art.
- The sketches and postcards are procedural stand-ins drawn by `make_stand_ins.py`.
- The previews use the proposed fonts. The fonts in `Data/fonts` today are Nunito and Patrick Hand, which ART_DIRECTION 10 retires as childish; the `*_gamefonts` images show how much that matters.

## Header changes outside my ownership (small, additive; all logged in INTEGRATION_NOTES)
- `st_platform.h`: `FontId::HandLale` for Lale's hand, and `InputState::pointer_x`, `pointer_y`, `pointer_click` for the mouse.
- `st_frame_dump.cpp`: the font name `hand_lale`.
- `native/Makefile`: appended an `st_ui_preview` target.
- `docs/DATA_FORMATS.md`: §3.5, §5.13, §7 and §9 U now describe what the code does.
- `loc/{tr,en}.json`: 29 new UI keys. No content string was changed.

`st_ui.h` contract (mine, but Game will read it): I removed the old single-prompt and arc-only astrolabe fields, which nothing used. `UiNotebook::lines` must now contain every line of the page, with ink 0 for lines not yet written.

## Known gaps
- MSVC was never run.
- Unreal side, untested here:
- The core assumes a text baseline 0.8 em below the given y; this needs checking against `DrawText` on the PC.
- The HUD ignores image rotation and clipping. My widgets don't depend on either.
- The fallback measure is calibrated on the proposed fonts, not the shipped ones.
- The bubble sign was only glanced at in the contact sheet.
- "No allocation in steady state" is by design, not measured.

## Open questions and what the integrator must do
- **Decision needed — gamepad X:** R10 puts interact on X, and both action-layer drafts put strike on X too, so a controls row would show X twice. `ui_glyph_spec` in st_ui.cpp is the single table to change once ACTION.md decides.
- **Decision needed — evening lens name:** loc says "Akşam" for the evening lens, while GAME_BIBLE says "Yatsı". I left the content string alone.
- **M3 (Game):**
- Fill `UiInput` each frame.
- Open `MenuScreen::Language` when `language_chosen` is false.
- Apply `UiOutput::settings` when they change.
- Write `snapshot_to_json(ChapterSnapshot)` at checkpoints.
- Convert band colours with `ui_from_linear`.
- **Shell:** fill `pointer_*`, and load `hand_lale.ttf` as font index 3 (until then it falls back to hand).
- **Content / integrator:** to make the game match the previews, copy `pipeline/ui/fonts/*` into `Data/fonts`. That is the content owner's call.
- **ARCH:** CORE_ARCHITECTURE §10's image ids `astrolabe_*`, `ui_*`, `glyph_*`, `notebook_continue` and `title_ornament` are no longer needed; I did not edit that document.
