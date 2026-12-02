# native/demo - builds and tests the light maquette's portable logic (Sunturn/Source/Sunturn/Shell/Demo)
# without Unreal. Separate from native/Makefile on purpose (the core team owns that one).
#
#   make -C native/demo test          lint + every configuration: unit tests, replay round trips, the
#                                     play-through and its replay record (both must equal the committed files),
#                                     the feel lab's rumble test page (rumble_tests, test_rumble_page.cpp),
#                                     the feel lab strip (feel_tests, test_feel_lab.cpp; the play-through of
#                                     phase A and its record must equal the committed files; probe_lab.json
#                                     must equal what feel_tool writes, and chapter I's hand-edited
#                                     probe_feel.json must carry the lab's own version, demo, looks and strike;
#                                     the committed record must replay),
#                                     phase B (feel_b_tests, test_feel_b.cpp; feel_playthrough_B.txt and its
#                                     format-2 record must equal the committed files and replay; --trace feel twice),
#                                     the rework's movement targets (feel_tool feel-targets: every target of
#                                     docs/design/REWORK_2026_12.md section 4 measured through the lab, all met)
#   make -C native/demo feel_playthrough   regenerate feel_playthrough_A.txt, _B.txt, _goal.txt (J5), _breath.txt (pass M)
#                                     and their records (gcc20)
#   make -C native/demo probe_lab     regenerate Sunturn/Content/Sunturn/Data/probe_lab.json, the lab's own strip that the
#                                     records replay on (gcc20; pass K: with the backdrop cards of
#                                     pipeline/backdrop/gurup/backdrop.json); "probe_feel" is its old name
#   make -C native/demo feel_previews regenerate previews/feel_lab/*.png (draw_feel.py, needs the venv)
#   make -C native/demo street_previews  pass K: previews/feel_lab/street_behind_<x>.jpg, the engine camera's view with the
#                                     backdrop cards (draw_street.py, needs the venv): the PC helper's reference
#   make -C native/demo motion_sheets pass L (the living body): previews/feel_lab/motion/: the four motion strips of the figure
#                                     (new_1..4.png) and of the body as it was drawn before pass L (old_1..4.png: the lab's
#                                     Mannequin style), a clip per strip (new_<n>.mp4 at 60 frames a second, new_<n>_half.mp4
#                                     at half speed, both_<n>.mp4: before | after), and the figure's measures (the largest
#                                     slide of a planted foot, the aim's error, the three records' digests) as
#                                     measures.txt (draw_motion.py; needs the venv and ffmpeg)
#   make -C native/demo playthrough   regenerate native/demo/playthrough.txt (gcc20)
#   make -C native/demo replay        regenerate Sunturn/Content/Sunturn/Data/probe_demo_replay.txt (gcc20)
#   make -C native/demo previews      regenerate previews/demo1/*.png (draw_state.py, needs the venv)
#   make -C native/demo levels        the content pass: tools/levels' checks once (build.py 1 --check: chapter I's file is what its
#                                     description builds; the Python tests: the modules, the builder, reach.py's model and
#                                     chapter I's reachability), needs the venv
#   make -C native/demo chapter_record regenerate chapter I's bot record (chapter_bot.cpp, gcc20) and the variant it is made on
#   make -C native/demo chapter_records regenerate chapters II and III's routes and bot records (stage 2a; gcc20)
#   make -C native/demo chapter_records_b regenerate chapters IV and V's routes and bot records (stage 2b; gcc20)
#   make -C native/demo clean
#
# Configurations: gcc17 gcc20 clang17 clang20 (TECH_SPEC 4.1 warning flags) and asan
# (clang -fsanitize=address,undefined when available, otherwise g++).

REPO     := ../..
SRC      := $(REPO)/Sunturn/Source/Sunturn
DEMO_DIR := $(SRC)/Shell/Demo
CORE_DIR := $(SRC)/Core
BUILD    := build
JOBS     ?= 2
PY       ?= /opt/sunturn/venv/bin/python
DATA     := $(REPO)/Sunturn/Content/Sunturn/Data
REPLAY   := $(DATA)/probe_demo_replay.txt
FEEL_REPLAY := $(DATA)/feel_playthrough_A_replay.txt
# the lab's own probe (the generator's whole file; probe_feel.json until the v1.0 sprint made that chapter I's own data)
FEEL_PROBE  := $(DATA)/probe_lab.json
# chapter I's hand-edited probe: of it the generator owns only version, demo, looks and strike (feel_tool probe-owned)
FEEL_CHAPTER1 := $(DATA)/probe_feel.json
FEEL_REPLAY_B := $(DATA)/feel_playthrough_B_replay.txt
FEEL_REPLAY_GOAL := $(DATA)/feel_playthrough_goal_replay.txt
FEEL_REPLAY_BREATH := $(DATA)/feel_playthrough_breath_replay.txt
# pass K: the street's picture tiles behind the strip (cozykit/cards.py made the bkd_* cards from it)
BACKDROP := $(REPO)/pipeline/backdrop/gurup/backdrop.json
# pass S: the strip's front faces as the street's wall (cozykit/strip.py made the bkd_serit_* cards and this list)
STRIP_CARDS := $(REPO)/pipeline/backdrop/serit/lab_cards.json
# stage 2 of the play line from generated pieces: the kit's pieces for the lab (cozykit/kit.py wrote them beside the
# playkit manifest; the assets are in Sunturn/SourceAssets/meshes/kit/)
KIT := $(REPO)/pipeline/playkit/out/lab_kit.json
# body stage 1: the test body's rest file (its bones, the measures the lab takes) and the solve's reference poses (body
# stage 2: the game's figure is named by Data/body.json; wear_tests keeps h1 for the springs, it has a skirt)
BODY_REST := $(REPO)/pipeline/body/rest_h1.json
BODY_POSES := $(REPO)/pipeline/body/test_poses.json

# The four feel-lab records' final digests (A, B, the goal, the showpiece), pinned here and in test_wear.cpp. Re-pinned ONCE
# by the rework of 2026-12-01 (docs/design/REWORK_2026_12.md 1.2 and ruling 1): the v1.0 sprint's ungated body change (32
# body defaults, two body fields, the double jump, the void cut that falls, the ledge pop, air control, and the strip's
# two chasms) and the rework's movement pass (section 4: run-up 4-5 steps, the 2.4 m jump, the 0.9 m tap, the fall,
# coyote 13, buffer 14, the dash) left pass J's records unplayable; the four scripts were re-authored for the new numbers
# on today's strip (feel_script.cpp, feel_script_b.cpp) and the records written again (make feel_playthrough).
# Pass J's digests were 687493cdf1204f21, e8476e68a6db4556, 34c1bfed92fb8254, 8425b391d40eb753.
DIGEST_A := d7c27cca8c3a693b
DIGEST_B := 49e19c47460284cd
DIGEST_GOAL := 3b3a1a6e86e4e6de
DIGEST_SHOWPIECE := a497135f402f0e0f
# The integration (engineer A, 2026-12-01): the first combat record, on the tests' own strip (native/demo/probe_play_test.json:
# one moth, one beetle, a lamp checkpoint, a death and a wake; test_play.cpp first_record). Pinned in test_play.cpp too.
# Re-made by the balance designer's chapter check (2026-12-02; make play_record): her wake resets the strip's Saatli guardian
# to its new full health, which the digest folds (the same keys and steps); it was c43c834bfb2b6dff.
DIGEST_PLAY_FIRST := b21dbfb04542e09e
PLAY_RECORD := play_first_record.txt
PLAY_PROBE := probe_play_test.json
# The integration (engineer B, 2026-12-01): the combat test chapter (Content/Sunturn/Data/probe_combat_lab.json, written by
# make_probe_combat_lab.py) and its six records played through the lab's real loop (test_combat_lab.cpp: the foes, the
# keeper, Lokum's acts, the forge, a death and a wake, the memory dungeon), committed as
# Content/Sunturn/Data/combat_lab_<name>_replay.txt and pinned here and in test_combat_lab.cpp.
COMBAT_LAB_RECORDS := foes keeper lokum forge death dungeon
DIGEST_LAB_FOES := 12b9f61ab39320b8
# The balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md) re-made keeper, dungeon
# and death with their own tool after its data change (keeper I and the Saatli guardian: health, blows; death: her wake
# resets the keepers to their new full health); they were edfb2726b63c6292, 28f46c662a41fde6, 53ecae4ea9175513.
DIGEST_LAB_KEEPER := ca5f30d656d96614
DIGEST_LAB_LOKUM := 3843236d0bfed623
DIGEST_LAB_FORGE := ec66d89d7fe848a7
DIGEST_LAB_DEATH := bcbe89bd14d3feb4
DIGEST_LAB_DUNGEON := 6485fb5cb819d9ed

# The content pass (2026-12-01): chapter I's bot record (chapter_bot.cpp: make chapter_record), pinned here and in test_chapters.cpp.
# Since integration B's merge (the director, 2026-12-01 23:10): made on chapter I itself (Data/probe_feel.json); the bot plays
# from the start lamp through the street, the memory dungeon and its bell (Kor Atilmasi), the ember-dash run and the keeper
# to the summit lamp (15366 steps). probe_chapter1_stage1.json (the chapter without the bell's data) is kept for its read test.
# Re-made (all five) by the balance designer's chapter check (2026-12-02; docs/handoff/reports/balance__chapters.md) after
# its keeper and guardian data change, with these targets: the same bot, routes and chapter files; I was f0aec0be1b0e640f,
# II 42db39833827db33, III ac0a40b76fa32f3c, IV f5e97f5a8a5e494f, V 31fdb1f35b0c368f.
DIGEST_CHAPTER1 := 69acb9a5d77b14df
CH1_RECORD := chapter1_record.txt
# The integration's shell (engineer C): the PC replays it by -SunturnDemoReplay, which reads Content/Sunturn/Data only, so a
# byte copy lives there (rework PC round 1's stills); the suite fails when the two differ (make chapter_record writes both).
CH1_DATA_COPY := $(DATA)/chapter1_replay.txt
CH1_DATA := $(DATA)
CH1_STEM := probe_feel
# The content pass's stage 2a (2026-12-01): chapters II (Kapadokya) and III (Kyoto), written by tools/levels/build.py; their
# bot records (make chapter_records) start owning the abilities and the forge levels each chapter assumes (the route's
# header: II Kor Atilmasi, staff 2, vessel 2; III and Gunes Cakilmasi, staff 3, vessel 3) and play from the start lamp
# through the memory dungeon and its bell to the summit lamp. Pinned here and in test_chapters.cpp.
DIGEST_CHAPTER2 := f587265b2cef13f8
DIGEST_CHAPTER3 := 7d3a7316b1f5202c
CH2_RECORD := chapter2_record.txt
CH3_RECORD := chapter3_record.txt
# The content pass's stage 2b (2026-12-02): chapters IV (Prag) and V (Kuzey), each from its own plan (content__PROGRESS.md);
# their records start owning chapters I - III's abilities (IV: staff 4, vessel 4) and I - IV's (V: staff 5, vessel 4) and play
# from the start lamp through the memory dungeon and its bell to the summit lamp. Pinned here and in test_chapters.cpp.
DIGEST_CHAPTER4 := e991f9c6e744b6de
DIGEST_CHAPTER5 := 5a51007011d05dfc
CH4_RECORD := chapter4_record.txt
CH5_RECORD := chapter5_record.txt

DEMO_SRC := $(sort $(wildcard $(DEMO_DIR)/*.cpp))
CORE_SRC := $(CORE_DIR)/st_math.cpp $(CORE_DIR)/st_str.cpp $(CORE_DIR)/st_json.cpp \
            $(CORE_DIR)/st_feel.cpp $(CORE_DIR)/st_body.cpp $(CORE_DIR)/st_strike.cpp $(CORE_DIR)/st_feedback.cpp \
            $(CORE_DIR)/st_breath.cpp \
            $(CORE_DIR)/st_rng.cpp $(CORE_DIR)/st_combat_types.cpp $(CORE_DIR)/st_combat.cpp $(CORE_DIR)/st_foes.cpp \
            $(CORE_DIR)/st_boss.cpp $(CORE_DIR)/st_gear.cpp $(CORE_DIR)/st_lokum.cpp
# (the integration, 2026-12-01: the gameplay core - the fight, the foes, the keepers, the forge, Lokum - and st_rng, ruling
# 27; Shell/Demo/st_play.cpp steps them in a combat chapter)

WARN := -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Wundef -Wconversion \
        -Wsign-conversion -Wfloat-conversion -Wdouble-promotion -Werror
INC  := -I$(SRC) -I$(DEMO_DIR)

CLANG_ASAN_OK := $(shell printf 'int main(){return 0;}\n' | \
               clang++ -fsanitize=address,undefined -x c++ - -o /dev/null >/dev/null 2>&1 && echo yes)

CONFIGS := gcc17 gcc20 clang17 clang20 asan

gcc17_CXX    := g++
gcc17_FLAGS  := -std=c++17 -O0 -g
gcc20_CXX    := g++
gcc20_FLAGS  := -std=c++20 -O2
clang17_CXX  := clang++
clang17_FLAGS := -std=c++17 -O0 -g
clang20_CXX  := clang++
clang20_FLAGS := -std=c++20 -O2
asan_CXX     := $(if $(filter yes,$(CLANG_ASAN_OK)),clang++,g++)
asan_FLAGS   := -std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
asan_LDFLAGS := -fsanitize=address,undefined

.PHONY: all test lint playthrough replay previews feel_playthrough probe_feel probe_lab play_record probe_combat_lab combat_lab_records feel_previews street_previews motion_sheets clean levels chapter_record chapter_records chapter_records_b balance balance_exploits balance_streets $(foreach c,$(CONFIGS),run-$(c))
.DEFAULT_GOAL := all

define CONFIG_RULES
$(1)_OBJ := $$(patsubst $(DEMO_DIR)/%.cpp,$(BUILD)/$(1)/demo/%.o,$(DEMO_SRC)) \
            $$(patsubst $(CORE_DIR)/%.cpp,$(BUILD)/$(1)/core/%.o,$(CORE_SRC))

$(BUILD)/$(1)/demo/%.o: $(DEMO_DIR)/%.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] demo/$$*"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) $(INC) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/core/%.o: $(CORE_DIR)/%.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] core/$$*"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/tools/%.o: %.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] $$*"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) $(INC) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/demo_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_demo.o
	@echo "  LD  [$(1)] demo_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/demo_tool: $$($(1)_OBJ) $(BUILD)/$(1)/tools/demo_tool.o $(BUILD)/$(1)/tools/demo_script.o
	@echo "  LD  [$(1)] demo_tool"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/replay_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_replay.o $(BUILD)/$(1)/tools/demo_script.o
	@echo "  LD  [$(1)] replay_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/rumble_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_rumble_page.o
	@echo "  LD  [$(1)] rumble_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/feel_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_feel_lab.o $(BUILD)/$(1)/tools/feel_script.o $(BUILD)/$(1)/tools/feel_script_b.o
	@echo "  LD  [$(1)] feel_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/feel_b_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_feel_b.o $(BUILD)/$(1)/tools/feel_script.o $(BUILD)/$(1)/tools/feel_script_b.o
	@echo "  LD  [$(1)] feel_b_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/body_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_body.o
	@echo "  LD  [$(1)] body_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/wear_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_wear.o
	@echo "  LD  [$(1)] wear_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/play_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_play.o
	@echo "  LD  [$(1)] play_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

# the combat test chapter's tests and records (engineer B, 2026-12-01): the play check's players
# (native/sandbox/play_check_players.h) name the core's headers by their own names
$(BUILD)/$(1)/tools/test_combat_lab.o: test_combat_lab.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] test_combat_lab"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) $(INC) -I../sandbox -I$(CORE_DIR) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/combat_lab_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_combat_lab.o
	@echo "  LD  [$(1)] combat_lab_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/chapter_tests: $$($(1)_OBJ) $(BUILD)/$(1)/tools/test_chapters.o
	@echo "  LD  [$(1)] chapter_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/chapter_bot: $$($(1)_OBJ) $(BUILD)/$(1)/tools/chapter_bot.o
	@echo "  LD  [$(1)] chapter_bot"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

# the balance designer's chapter check (2026-12-02): the play check's players (native/sandbox/play_check_players.h) in
# every keeper's and guardian's own arena through the lab's loop; like test_combat_lab.o it names the core's headers by
# their own names
$(BUILD)/$(1)/tools/balance_chapters.o: balance_chapters.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] balance_chapters"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) $(INC) -I../sandbox -I$(CORE_DIR) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/balance_chapters: $$($(1)_OBJ) $(BUILD)/$(1)/tools/balance_chapters.o
	@echo "  LD  [$(1)] balance_chapters"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

$(BUILD)/$(1)/feel_tool: $$($(1)_OBJ) $(BUILD)/$(1)/tools/feel_tool.o $(BUILD)/$(1)/tools/feel_tool_body.o $(BUILD)/$(1)/tools/feel_tool_feel.o $(BUILD)/$(1)/tools/feel_script.o $(BUILD)/$(1)/tools/feel_script_b.o
	@echo "  LD  [$(1)] feel_tool"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

run-$(1): $(BUILD)/$(1)/demo_tests $(BUILD)/$(1)/demo_tool $(BUILD)/$(1)/replay_tests $(BUILD)/$(1)/rumble_tests \
          $(BUILD)/$(1)/feel_tests $(BUILD)/$(1)/feel_tool $(BUILD)/$(1)/feel_b_tests $(BUILD)/$(1)/body_tests \
          $(BUILD)/$(1)/wear_tests $(BUILD)/$(1)/play_tests $(BUILD)/$(1)/combat_lab_tests $(BUILD)/$(1)/chapter_tests
	@$(BUILD)/$(1)/demo_tests --data $(DATA) > $(BUILD)/$(1)/test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/test.log; echo "*** demo tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/test.log | sed 's/^/        [$(1)] /'
	@$(BUILD)/$(1)/replay_tests --data $(DATA) > $(BUILD)/$(1)/replay_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/replay_test.log; echo "*** replay tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/replay_test.log | sed 's/^/        [$(1)] replay /'
	@$(BUILD)/$(1)/rumble_tests > $(BUILD)/$(1)/rumble_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/rumble_test.log; echo "*** rumble page tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/rumble_test.log | sed 's/^/        [$(1)] /'
	@$(BUILD)/$(1)/demo_tool play --record $(BUILD)/$(1)/probe_demo_replay.txt > $(BUILD)/$(1)/playthrough.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/playthrough.txt; echo "*** play-through FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/playthrough.txt playthrough.txt || \
	  (diff playthrough.txt $(BUILD)/$(1)/playthrough.txt | head -n 20; \
	   echo "*** the play-through of $(1) differs from native/demo/playthrough.txt"; exit 1)
	@echo "        [$(1)] play-through: all four guide items, identical to playthrough.txt"
	@cmp -s $(BUILD)/$(1)/probe_demo_replay.txt $(REPLAY) || \
	  (diff $(REPLAY) $(BUILD)/$(1)/probe_demo_replay.txt | head -n 20; \
	   echo "*** the replay record of $(1) differs from Content/Sunturn/Data/probe_demo_replay.txt (make -C native/demo replay)"; exit 1)
	@echo "        [$(1)] replay record: identical to Content/Sunturn/Data/probe_demo_replay.txt"
	@$(BUILD)/$(1)/feel_tool feel-targets --data $(DATA) > $(BUILD)/$(1)/feel_targets.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_targets.txt; echo "*** a movement target of the rework (section 4) is OFF in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/feel_targets.txt | sed 's/^/        [$(1)] feel-targets: /'
	@$(BUILD)/$(1)/feel_tests --data $(DATA) > $(BUILD)/$(1)/feel_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_test.log; echo "*** feel lab tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/feel_test.log | sed 's/^/        [$(1)] /'
	@$(BUILD)/$(1)/feel_tool play --data $(DATA) --record $(BUILD)/$(1)/feel_playthrough_A_replay.txt > $(BUILD)/$(1)/feel_playthrough_A.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_playthrough_A.txt; echo "*** feel play-through FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_A.txt feel_playthrough_A.txt || \
	  (diff feel_playthrough_A.txt $(BUILD)/$(1)/feel_playthrough_A.txt | head -n 20; \
	   echo "*** the feel play-through of $(1) differs from native/demo/feel_playthrough_A.txt (make -C native/demo feel_playthrough)"; exit 1)
	@echo "        [$(1)] feel play-through: every phase A verb, identical to feel_playthrough_A.txt"
	@cmp -s $(BUILD)/$(1)/feel_playthrough_A_replay.txt $(FEEL_REPLAY) || \
	  (diff $(FEEL_REPLAY) $(BUILD)/$(1)/feel_playthrough_A_replay.txt | head -n 20; \
	   echo "*** the feel record of $(1) differs from Content/Sunturn/Data/feel_playthrough_A_replay.txt (make -C native/demo feel_playthrough)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY) > $(BUILD)/$(1)/feel_replay.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_replay.log; echo "*** the committed feel record does not replay in configuration $(1)"; exit 1)
	@echo "        [$(1)] feel record: identical to Content/Sunturn/Data/feel_playthrough_A_replay.txt, replays byte for byte"
	@$(BUILD)/$(1)/feel_tool play --data $(DATA) --trace feel $(BUILD)/$(1)/feel_trace_1.txt > /dev/null 2>&1 && \
	 $(BUILD)/$(1)/feel_tool play --data $(DATA) --trace feel $(BUILD)/$(1)/feel_trace_2.txt > /dev/null 2>&1 && \
	 $(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY) --trace feel $(BUILD)/$(1)/feel_trace_r.txt > /dev/null 2>&1 || \
	  (echo "*** feel_tool --trace feel FAILED in configuration $(1)"; exit 1)
	@test -s $(BUILD)/$(1)/feel_trace_1.txt && cmp -s $(BUILD)/$(1)/feel_trace_1.txt $(BUILD)/$(1)/feel_trace_2.txt || \
	  (echo "*** --trace feel: the same input stream twice gave different body traces in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_trace_1.txt $(BUILD)/$(1)/feel_trace_r.txt || \
	  (echo "*** --trace feel: the committed record replayed traces differently from the play-through in configuration $(1)"; exit 1)
	@echo "        [$(1)] --trace feel: the play-through twice and its record replayed give byte-equal body traces"
	@$(BUILD)/$(1)/feel_tool probe-json --backdrop $(BACKDROP) --strip $(STRIP_CARDS) --kit $(KIT) > $(BUILD)/$(1)/probe_lab.json 2>&1 || \
	  (cat $(BUILD)/$(1)/probe_lab.json; echo "*** feel_tool probe-json FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/probe_lab.json $(FEEL_PROBE) || \
	  (diff $(FEEL_PROBE) $(BUILD)/$(1)/probe_lab.json | head -n 20; \
	   echo "*** Content/Sunturn/Data/probe_lab.json differs from what feel_tool writes (make -C native/demo probe_lab)"; exit 1)
	@$(BUILD)/$(1)/feel_tool probe-owned $(BUILD)/$(1)/probe_lab.json $(FEEL_CHAPTER1) > $(BUILD)/$(1)/probe_owned.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/probe_owned.txt; echo "*** chapter I's probe_feel.json differs from the generator in what the generator owns (version, demo, looks, strike)"; exit 1)
	@echo "        [$(1)] probe_lab.json: identical to what feel_tool writes; chapter I's probe_feel.json carries the lab's own version, demo, looks and strike"
	@$(BUILD)/$(1)/feel_b_tests --data $(DATA) > $(BUILD)/$(1)/feel_b_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_b_test.log; echo "*** feel lab phase B tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/feel_b_test.log | sed 's/^/        [$(1)] /'
	@$(BUILD)/$(1)/feel_tool play-b --data $(DATA) --record $(BUILD)/$(1)/feel_playthrough_B_replay.txt > $(BUILD)/$(1)/feel_playthrough_B.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_playthrough_B.txt; echo "*** feel play-through B FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_B.txt feel_playthrough_B.txt || \
	  (diff feel_playthrough_B.txt $(BUILD)/$(1)/feel_playthrough_B.txt | head -n 20; \
	   echo "*** the feel play-through B of $(1) differs from native/demo/feel_playthrough_B.txt (make -C native/demo feel_playthrough)"; exit 1)
	@echo "        [$(1)] feel play-through B: every phase B verb, identical to feel_playthrough_B.txt"
	@cmp -s $(BUILD)/$(1)/feel_playthrough_B_replay.txt $(FEEL_REPLAY_B) || \
	  (diff $(FEEL_REPLAY_B) $(BUILD)/$(1)/feel_playthrough_B_replay.txt | head -n 20; \
	   echo "*** the feel record B of $(1) differs from Content/Sunturn/Data/feel_playthrough_B_replay.txt (make -C native/demo feel_playthrough)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY_B) > $(BUILD)/$(1)/feel_replay_b.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_replay_b.log; echo "*** the committed feel record B does not replay in configuration $(1)"; exit 1)
	@echo "        [$(1)] feel record B: identical to Content/Sunturn/Data/feel_playthrough_B_replay.txt, replays byte for byte"
	@$(BUILD)/$(1)/feel_tool play-goal --data $(DATA) --record $(BUILD)/$(1)/feel_playthrough_goal_replay.txt > $(BUILD)/$(1)/feel_playthrough_goal.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_playthrough_goal.txt; echo "*** the goal's scripted run FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_goal.txt feel_playthrough_goal.txt || \
	  (diff feel_playthrough_goal.txt $(BUILD)/$(1)/feel_playthrough_goal.txt | head -n 20; \
	   echo "*** the goal run of $(1) differs from native/demo/feel_playthrough_goal.txt (make -C native/demo feel_playthrough)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_goal_replay.txt $(FEEL_REPLAY_GOAL) || \
	  (diff $(FEEL_REPLAY_GOAL) $(BUILD)/$(1)/feel_playthrough_goal_replay.txt | head -n 20; \
	   echo "*** the goal record of $(1) differs from Content/Sunturn/Data/feel_playthrough_goal_replay.txt (make -C native/demo feel_playthrough)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY_GOAL) > $(BUILD)/$(1)/feel_replay_goal.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_replay_goal.log; echo "*** the committed goal record does not replay in configuration $(1)"; exit 1)
	@echo "        [$(1)] goal run (J5): every lamp lit and E again, identical to feel_playthrough_goal.txt; its record replays byte for byte"
	@$(BUILD)/$(1)/feel_tool play-b --data $(DATA) --trace feel $(BUILD)/$(1)/feel_b_trace_1.txt > /dev/null 2>&1 && \
	 $(BUILD)/$(1)/feel_tool play-b --data $(DATA) --trace feel $(BUILD)/$(1)/feel_b_trace_2.txt > /dev/null 2>&1 && \
	 $(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY_B) --trace feel $(BUILD)/$(1)/feel_b_trace_r.txt > /dev/null 2>&1 || \
	  (echo "*** feel_tool play-b --trace feel FAILED in configuration $(1)"; exit 1)
	@test -s $(BUILD)/$(1)/feel_b_trace_1.txt && cmp -s $(BUILD)/$(1)/feel_b_trace_1.txt $(BUILD)/$(1)/feel_b_trace_2.txt && \
	 cmp -s $(BUILD)/$(1)/feel_b_trace_1.txt $(BUILD)/$(1)/feel_b_trace_r.txt || \
	  (echo "*** --trace feel (phase B): the play-through twice and its record replayed traced differently in configuration $(1)"; exit 1)
	@echo "        [$(1)] --trace feel (phase B): the play-through twice and its record replayed give byte-equal body, strike and feedback traces"
	@$(BUILD)/$(1)/feel_tool play-breath --data $(DATA) --record $(BUILD)/$(1)/feel_playthrough_breath_replay.txt > $(BUILD)/$(1)/feel_playthrough_breath.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_playthrough_breath.txt; echo "*** the breath's showpiece (pass M) FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_breath.txt feel_playthrough_breath.txt || \
	  (diff feel_playthrough_breath.txt $(BUILD)/$(1)/feel_playthrough_breath.txt | head -n 20; \
	   echo "*** the showpiece of $(1) differs from native/demo/feel_playthrough_breath.txt (make -C native/demo feel_playthrough)"; exit 1)
	@cmp -s $(BUILD)/$(1)/feel_playthrough_breath_replay.txt $(FEEL_REPLAY_BREATH) || \
	  (diff $(FEEL_REPLAY_BREATH) $(BUILD)/$(1)/feel_playthrough_breath_replay.txt | head -n 20; \
	   echo "*** the showpiece record of $(1) differs from Content/Sunturn/Data/feel_playthrough_breath_replay.txt (make -C native/demo feel_playthrough)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY_BREATH) > $(BUILD)/$(1)/feel_replay_breath.log 2>&1 || \
	  (cat $(BUILD)/$(1)/feel_replay_breath.log; echo "*** the committed showpiece record does not replay in configuration $(1)"; exit 1)
	@echo "        [$(1)] showpiece (pass M): the vault, the upper route, the long line in one breath, the gap; identical to feel_playthrough_breath.txt; its record replays byte for byte"
	@for hs in on reduced off; do \
	  $(BUILD)/$(1)/feel_tool play-breath --data $(DATA) --hitstop $$$$hs --trace feel $(BUILD)/$(1)/feel_m_trace_$$$$hs-1.txt > /dev/null 2>&1 ; \
	  $(BUILD)/$(1)/feel_tool play-breath --data $(DATA) --hitstop $$$$hs --trace feel $(BUILD)/$(1)/feel_m_trace_$$$$hs-2.txt > /dev/null 2>&1 ; \
	  test -s $(BUILD)/$(1)/feel_m_trace_$$$$hs-1.txt && cmp -s $(BUILD)/$(1)/feel_m_trace_$$$$hs-1.txt $(BUILD)/$(1)/feel_m_trace_$$$$hs-2.txt || \
	    { echo "*** --trace feel (pass M, hit-stop $$$$hs): the showpiece twice traced differently in configuration $(1)"; exit 1; }; \
	done
	@$(BUILD)/$(1)/feel_tool replay $(FEEL_REPLAY_BREATH) --trace feel $(BUILD)/$(1)/feel_m_trace_r.txt > /dev/null 2>&1 && \
	 cmp -s $(BUILD)/$(1)/feel_m_trace_on-1.txt $(BUILD)/$(1)/feel_m_trace_r.txt || \
	  (echo "*** --trace feel (pass M): the showpiece record replayed traced differently from the play in configuration $(1)"; exit 1)
	@echo "        [$(1)] --trace feel (pass M): the showpiece twice per hit-stop setting (on, reduced, off) and its record replayed give byte-equal body, strike, breath and feedback traces"
	@$(BUILD)/$(1)/feel_tool figure-measures --data $(DATA) $(FEEL_REPLAY) $(FEEL_REPLAY_B) $(FEEL_REPLAY_GOAL) $(FEEL_REPLAY_BREATH) > $(BUILD)/$(1)/figure_measures.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/figure_measures.txt; echo "*** the living body's measures FAILED in configuration $(1) (a record did not replay under it)"; exit 1)
	@grep -q "$(DIGEST_A)" $(BUILD)/$(1)/figure_measures.txt && grep -q "$(DIGEST_B)" $(BUILD)/$(1)/figure_measures.txt && \
	 grep -q "$(DIGEST_GOAL)" $(BUILD)/$(1)/figure_measures.txt && grep -q "$(DIGEST_SHOWPIECE)" $(BUILD)/$(1)/figure_measures.txt || \
	  (cat $(BUILD)/$(1)/figure_measures.txt; echo "*** pass L: a record's final digest moved under the living body in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/figure_measures.txt | sed 's/^/        [$(1)] the living body (pass L): A, B, goal and the showpiece (pass M) replay to $(DIGEST_A), $(DIGEST_B), $(DIGEST_GOAL), $(DIGEST_SHOWPIECE); /'
	@$(BUILD)/$(1)/feel_tool figure-measures --data $(DATA) $(FEEL_REPLAY) $(FEEL_REPLAY_B) $(FEEL_REPLAY_GOAL) $(FEEL_REPLAY_BREATH) --breath-style off > $(BUILD)/$(1)/figure_measures_off.txt 2>&1 || \
	  (cat $(BUILD)/$(1)/figure_measures_off.txt; echo "*** the living body's measures (breath style off) FAILED in configuration $(1)"; exit 1)
	@cat $(BUILD)/$(1)/figure_measures.txt $(BUILD)/$(1)/figure_measures_off.txt | awk -f pops_ceiling.awk || \
	  (echo "*** pass N: her single-step pops over 6 cm rose above their ceilings in configuration $(1) (pops_ceiling.awk)"; exit 1)
	@echo "        [$(1)] pass N: single-step pops over 6 cm at or under their ceilings in A, B, goal and the showpiece, breath style on and off (pops_ceiling.awk)"
	@$(BUILD)/$(1)/body_tests --data $(DATA) --rest $(BODY_REST) --poses $(BODY_POSES) > $(BUILD)/$(1)/body_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/body_test.log; echo "*** body stage 1 tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/body_test.log | sed 's/^/        [$(1)] /'
	@for bs in on off; do \
	  $(BUILD)/$(1)/feel_tool figure-measures --data $(DATA) $(FEEL_REPLAY) $(FEEL_REPLAY_B) $(FEEL_REPLAY_GOAL) $(FEEL_REPLAY_BREATH) --breath-style $$$$bs \
	    --body $(BODY_REST) > $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt 2>&1 || \
	    { cat $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt; echo "*** body stage 1: a record did not replay with her measures (breath style $$$$bs) in configuration $(1)"; exit 1; }; \
	  grep -q "$(DIGEST_A)" $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt && grep -q "$(DIGEST_B)" $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt && grep -q "$(DIGEST_GOAL)" $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt && grep -q "$(DIGEST_SHOWPIECE)" $(BUILD)/$(1)/figure_measures_body_$$$$bs.txt || \
	    { echo "*** body stage 1: a record's digest moved with her measures in the lab (breath style $$$$bs) in configuration $(1)"; exit 1; }; \
	done
	@echo "        [$(1)] body stage 1: with her measures in the lab (pipeline/body/rest_h1.json) the four records replay to the same four digests, breath style on and off"
	@$(BUILD)/$(1)/wear_tests --data $(DATA) --repo $(REPO) --test-rest $(BODY_REST) > $(BUILD)/$(1)/wear_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/wear_test.log; echo "*** body stage 2 tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/wear_test.log | sed 's/^/        [$(1)] body stage 2 (the figure the game wears, Data\/body.json): /'
	@$(BUILD)/$(1)/play_tests --data $(DATA) --record $(BUILD)/$(1)/play_first_record.txt --probe-out $(BUILD)/$(1)/probe_play_test.json \
	  > $(BUILD)/$(1)/play_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/play_test.log; echo "*** the playable loop's tests (the integration) FAILED in configuration $(1)"; exit 1)
	@grep "first combat record" $(BUILD)/$(1)/play_test.log | sed 's/^  /        [$(1)] /'
	@tail -n 1 $(BUILD)/$(1)/play_test.log | sed 's/^/        [$(1)] the playable loop (st_play): /'
	@cmp -s $(BUILD)/$(1)/play_first_record.txt $(PLAY_RECORD) && cmp -s $(BUILD)/$(1)/probe_play_test.json $(PLAY_PROBE) || \
	  (diff $(PLAY_RECORD) $(BUILD)/$(1)/play_first_record.txt | head -n 20; \
	   echo "*** the first combat record or its probe of $(1) differs from native/demo/play_first_record.txt / probe_play_test.json (make -C native/demo play_record)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(PLAY_RECORD) --data . > $(BUILD)/$(1)/play_replay.log 2>&1 || \
	  (cat $(BUILD)/$(1)/play_replay.log; echo "*** the committed first combat record does not replay in configuration $(1)"; exit 1)
	@echo "        [$(1)] first combat record: identical to native/demo/play_first_record.txt (digest $(DIGEST_PLAY_FIRST)); feel_tool loads its probe and replays it byte for byte"
	@$(BUILD)/$(1)/combat_lab_tests --data $(DATA) --records $(BUILD)/$(1) > $(BUILD)/$(1)/combat_lab_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/combat_lab_test.log; echo "*** the combat test chapter's tests (engineer B) FAILED in configuration $(1)"; exit 1)
	@grep "  record \|  keeper: " $(BUILD)/$(1)/combat_lab_test.log | sed 's/^  /        [$(1)] combat lab /'
	@tail -n 1 $(BUILD)/$(1)/combat_lab_test.log | sed 's/^/        [$(1)] /'
	@grep -q "record foes: .*digest $(DIGEST_LAB_FOES)" $(BUILD)/$(1)/combat_lab_test.log && \
	  grep -q "record keeper: .*digest $(DIGEST_LAB_KEEPER)" $(BUILD)/$(1)/combat_lab_test.log && \
	  grep -q "record lokum: .*digest $(DIGEST_LAB_LOKUM)" $(BUILD)/$(1)/combat_lab_test.log && \
	  grep -q "record forge: .*digest $(DIGEST_LAB_FORGE)" $(BUILD)/$(1)/combat_lab_test.log && \
	  grep -q "record death: .*digest $(DIGEST_LAB_DEATH)" $(BUILD)/$(1)/combat_lab_test.log && \
	  grep -q "record dungeon: .*digest $(DIGEST_LAB_DUNGEON)" $(BUILD)/$(1)/combat_lab_test.log || \
	  (echo "*** a combat lab record's digest in configuration $(1) is not the one DIGEST_LAB_* pins (native/demo/Makefile)"; exit 1)
	@for r in $(COMBAT_LAB_RECORDS); do \
	  cmp -s $(BUILD)/$(1)/combat_lab_$$$$r""_replay.txt $(DATA)/combat_lab_$$$$r""_replay.txt || \
	    { diff $(DATA)/combat_lab_$$$$r""_replay.txt $(BUILD)/$(1)/combat_lab_$$$$r""_replay.txt | head -n 20; \
	      echo "*** the combat lab record '$$$$r' of $(1) differs from Content/Sunturn/Data/combat_lab_$$$$r""_replay.txt (make -C native/demo combat_lab_records)"; exit 1; }; \
	  $(BUILD)/$(1)/feel_tool replay $(DATA)/combat_lab_$$$$r""_replay.txt --data $(DATA) > $(BUILD)/$(1)/combat_lab_replay_$$$$r.log 2>&1 || \
	    { cat $(BUILD)/$(1)/combat_lab_replay_$$$$r.log; echo "*** the committed combat lab record '$$$$r' does not replay in configuration $(1)"; exit 1; }; \
	done
	@echo "        [$(1)] combat lab records ($(COMBAT_LAB_RECORDS)): identical to Content/Sunturn/Data/combat_lab_*_replay.txt; feel_tool loads their probe and replays each byte for byte"
	@cd $(REPO) && $(PY) native/demo/make_probe_combat_lab.py --check > /dev/null || \
	  (echo "*** Content/Sunturn/Data/probe_combat_lab.json differs from what native/demo/make_probe_combat_lab.py writes (make -C native/demo probe_combat_lab)"; exit 1)
	@$(BUILD)/$(1)/chapter_tests --data $(DATA) --demo . > $(BUILD)/$(1)/chapter_test.log 2>&1 || \
	  (cat $(BUILD)/$(1)/chapter_test.log; echo "*** the chapters' tests (the content pass) FAILED in configuration $(1)"; exit 1)
	@grep "chapter I record\|chapter II\|chapter III\|chapter IV\|chapter V" $(BUILD)/$(1)/chapter_test.log | sed 's/^  /        [$(1)] /'
	@$(BUILD)/$(1)/feel_tool replay $(CH1_RECORD) --data $(CH1_DATA) > $(BUILD)/$(1)/chapter1_replay.log 2>&1 && \
	 grep -q "end digest $(DIGEST_CHAPTER1) expected $(DIGEST_CHAPTER1) OK" $(BUILD)/$(1)/chapter1_replay.log || \
	  (tail -n 5 $(BUILD)/$(1)/chapter1_replay.log; echo "*** chapter I's record does not replay to $(DIGEST_CHAPTER1) in configuration $(1) (make -C native/demo chapter_record)"; exit 1)
	@echo "        [$(1)] chapter I's record (the content pass): feel_tool loads its probe and replays it byte for byte to $(DIGEST_CHAPTER1)"
	@$(BUILD)/$(1)/feel_tool replay $(CH2_RECORD) --data $(DATA) > $(BUILD)/$(1)/chapter2_replay.log 2>&1 && \
	 grep -q "end digest $(DIGEST_CHAPTER2) expected $(DIGEST_CHAPTER2) OK" $(BUILD)/$(1)/chapter2_replay.log || \
	  (tail -n 5 $(BUILD)/$(1)/chapter2_replay.log; echo "*** chapter II's record does not replay to $(DIGEST_CHAPTER2) in configuration $(1) (make -C native/demo chapter_records)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(CH3_RECORD) --data $(DATA) > $(BUILD)/$(1)/chapter3_replay.log 2>&1 && \
	 grep -q "end digest $(DIGEST_CHAPTER3) expected $(DIGEST_CHAPTER3) OK" $(BUILD)/$(1)/chapter3_replay.log || \
	  (tail -n 5 $(BUILD)/$(1)/chapter3_replay.log; echo "*** chapter III's record does not replay to $(DIGEST_CHAPTER3) in configuration $(1) (make -C native/demo chapter_records)"; exit 1)
	@echo "        [$(1)] chapters II and III's records (stage 2a): feel_tool loads their probes and replays them byte for byte to $(DIGEST_CHAPTER2), $(DIGEST_CHAPTER3)"
	@cmp -s $(CH1_RECORD) $(CH1_DATA_COPY) || \
	  (echo "*** Content/Sunturn/Data/chapter1_replay.txt differs from native/demo/$(CH1_RECORD) (make -C native/demo chapter_record)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(CH4_RECORD) --data $(DATA) > $(BUILD)/$(1)/chapter4_replay.log 2>&1 && \
	 grep -q "end digest $(DIGEST_CHAPTER4) expected $(DIGEST_CHAPTER4) OK" $(BUILD)/$(1)/chapter4_replay.log || \
	  (tail -n 5 $(BUILD)/$(1)/chapter4_replay.log; echo "*** chapter IV's record does not replay to $(DIGEST_CHAPTER4) in configuration $(1) (make -C native/demo chapter_records_b)"; exit 1)
	@$(BUILD)/$(1)/feel_tool replay $(CH5_RECORD) --data $(DATA) > $(BUILD)/$(1)/chapter5_replay.log 2>&1 && \
	 grep -q "end digest $(DIGEST_CHAPTER5) expected $(DIGEST_CHAPTER5) OK" $(BUILD)/$(1)/chapter5_replay.log || \
	  (tail -n 5 $(BUILD)/$(1)/chapter5_replay.log; echo "*** chapter V's record does not replay to $(DIGEST_CHAPTER5) in configuration $(1) (make -C native/demo chapter_records_b)"; exit 1)
	@echo "        [$(1)] chapters IV and V's records (stage 2b): feel_tool loads their probes and replays them byte for byte to $(DIGEST_CHAPTER4), $(DIGEST_CHAPTER5)"

-include $$($(1)_OBJ:.o=.d) $(BUILD)/$(1)/tools/test_demo.d $(BUILD)/$(1)/tools/demo_tool.d \
         $(BUILD)/$(1)/tools/demo_script.d $(BUILD)/$(1)/tools/test_replay.d $(BUILD)/$(1)/tools/test_rumble_page.d \
         $(BUILD)/$(1)/tools/test_feel_lab.d $(BUILD)/$(1)/tools/feel_script.d $(BUILD)/$(1)/tools/feel_tool.d \
         $(BUILD)/$(1)/tools/feel_script_b.d $(BUILD)/$(1)/tools/test_feel_b.d \
         $(BUILD)/$(1)/tools/test_body.d $(BUILD)/$(1)/tools/feel_tool_body.d $(BUILD)/$(1)/tools/test_wear.d \
         $(BUILD)/$(1)/tools/feel_tool_feel.d $(BUILD)/$(1)/tools/test_play.d $(BUILD)/$(1)/tools/test_combat_lab.d \
         $(BUILD)/$(1)/tools/test_chapters.d $(BUILD)/$(1)/tools/chapter_bot.d \
         $(BUILD)/$(1)/tools/balance_chapters.d
endef

$(foreach c,$(CONFIGS),$(eval $(call CONFIG_RULES,$(c))))

all: $(foreach c,$(CONFIGS),$(BUILD)/$(c)/demo_tests $(BUILD)/$(c)/demo_tool $(BUILD)/$(c)/replay_tests $(BUILD)/$(c)/rumble_tests \
     $(BUILD)/$(c)/feel_tests $(BUILD)/$(c)/feel_tool $(BUILD)/$(c)/feel_b_tests $(BUILD)/$(c)/body_tests $(BUILD)/$(c)/wear_tests \
     $(BUILD)/$(c)/play_tests $(BUILD)/$(c)/combat_lab_tests $(BUILD)/$(c)/chapter_tests)

lint:
	@python3 $(REPO)/native/lint_core.py $(DEMO_DIR)

test: lint levels
	@$(MAKE) --no-print-directory -j$(JOBS) $(foreach c,$(CONFIGS),run-$(c))
	@for c in $(CONFIGS); do cmp -s $(BUILD)/gcc20/feel_b_trace_1.txt $(BUILD)/$$c/feel_b_trace_1.txt || \
	  { echo "*** --trace feel (phase B): configuration $$c traced differently from gcc20"; exit 1; }; done
	@echo "        [all] --trace feel (phase B): byte-equal across $(CONFIGS)"
	@echo "demo: all configurations passed ($(CONFIGS))"

playthrough: $(BUILD)/gcc20/demo_tool
	@$(BUILD)/gcc20/demo_tool play > playthrough.txt
	@echo "wrote native/demo/playthrough.txt"

replay: $(BUILD)/gcc20/demo_tool
	@$(BUILD)/gcc20/demo_tool play --record $(REPLAY) > /dev/null
	@echo "wrote Sunturn/Content/Sunturn/Data/probe_demo_replay.txt"

previews: $(BUILD)/gcc20/demo_tool
	@$(PY) draw_state.py --tool $(BUILD)/gcc20/demo_tool --out $(REPO)/previews/demo1

feel_playthrough: $(BUILD)/gcc20/feel_tool
	@$(BUILD)/gcc20/feel_tool play --data $(DATA) --record $(FEEL_REPLAY) > feel_playthrough_A.txt
	@echo "wrote native/demo/feel_playthrough_A.txt and Sunturn/Content/Sunturn/Data/feel_playthrough_A_replay.txt"
	@$(BUILD)/gcc20/feel_tool play-b --data $(DATA) --record $(FEEL_REPLAY_B) > feel_playthrough_B.txt
	@echo "wrote native/demo/feel_playthrough_B.txt and Sunturn/Content/Sunturn/Data/feel_playthrough_B_replay.txt"
	@$(BUILD)/gcc20/feel_tool play-goal --data $(DATA) --record $(FEEL_REPLAY_GOAL) > feel_playthrough_goal.txt
	@echo "wrote native/demo/feel_playthrough_goal.txt and Sunturn/Content/Sunturn/Data/feel_playthrough_goal_replay.txt"
	@$(BUILD)/gcc20/feel_tool play-breath --data $(DATA) --record $(FEEL_REPLAY_BREATH) > feel_playthrough_breath.txt
	@echo "wrote native/demo/feel_playthrough_breath.txt and Sunturn/Content/Sunturn/Data/feel_playthrough_breath_replay.txt (pass M)"

levels:
	@$(PY) $(REPO)/tools/levels/build.py 1 --check
	@$(PY) $(REPO)/tools/levels/build.py 2 --check
	@$(PY) $(REPO)/tools/levels/build.py 3 --check
	@mkdir -p $(BUILD)
	@$(PY) $(REPO)/tools/levels/build.py 4 --check
	@$(PY) $(REPO)/tools/levels/build.py 5 --check
	@$(PY) -m unittest discover -s $(REPO)/tools/levels/tests > $(BUILD)/levels_test.log 2>&1 || \
	  (cat $(BUILD)/levels_test.log; echo "*** tools/levels' tests FAILED (python -m unittest discover -s tools/levels/tests -v)"; exit 1)
	@tail -n 3 $(BUILD)/levels_test.log | sed 's/^/        [levels] /'

chapter_record: $(BUILD)/gcc20/chapter_bot
	@$(PY) $(REPO)/tools/levels/build.py 1 --route chapter1_route.txt
	@$(PY) $(REPO)/tools/levels/build.py 1 --no-bell --out probe_chapter1_stage1.json
	@$(BUILD)/gcc20/chapter_bot --data $(CH1_DATA) --probe $(CH1_STEM) --route chapter1_route.txt --record $(CH1_RECORD)
	@cp $(CH1_RECORD) $(CH1_DATA_COPY)
	@echo "wrote native/demo/$(CH1_RECORD) on $(CH1_DATA)/$(CH1_STEM).json and its copy Content/Sunturn/Data/chapter1_replay.txt (pin its digest: DIGEST_CHAPTER1 here, chapter1_digest in test_chapters.cpp)"

# stage 2a: chapters II and III's routes and bot records (gcc20); pin the printed digests (DIGEST_CHAPTER2 / 3 here,
# chapter2_digest / chapter3_digest in test_chapters.cpp)
chapter_records: $(BUILD)/gcc20/chapter_bot
	@$(PY) $(REPO)/tools/levels/build.py 2 --route chapter2_route.txt
	@$(PY) $(REPO)/tools/levels/build.py 3 --route chapter3_route.txt
	@$(BUILD)/gcc20/chapter_bot --data $(DATA) --probe probe_chapter2 --route chapter2_route.txt --record $(CH2_RECORD) | tail -n 1
	@$(BUILD)/gcc20/chapter_bot --data $(DATA) --probe probe_chapter3 --route chapter3_route.txt --record $(CH3_RECORD) | tail -n 1
	@echo "wrote native/demo/$(CH2_RECORD) and $(CH3_RECORD) (pin their digests: DIGEST_CHAPTER2 / 3 here, chapter2_digest / chapter3_digest in test_chapters.cpp)"

# stage 2b: chapters IV and V's routes and bot records (gcc20); pin the printed digests (DIGEST_CHAPTER4 / 5 here,
# chapter4_digest / chapter5_digest in test_chapters.cpp)
chapter_records_b: $(BUILD)/gcc20/chapter_bot
	@$(PY) $(REPO)/tools/levels/build.py 4 --route chapter4_route.txt
	@$(PY) $(REPO)/tools/levels/build.py 5 --route chapter5_route.txt
	@$(BUILD)/gcc20/chapter_bot --data $(DATA) --probe probe_chapter4 --route chapter4_route.txt --record $(CH4_RECORD) | tail -n 1
	@$(BUILD)/gcc20/chapter_bot --data $(DATA) --probe probe_chapter5 --route chapter5_route.txt --record $(CH5_RECORD) | tail -n 1
	@echo "wrote native/demo/$(CH4_RECORD) and $(CH5_RECORD) (pin their digests: DIGEST_CHAPTER4 / 5 here, chapter4_digest / chapter5_digest in test_chapters.cpp)"

# The balance designer's chapter check (balance_chapters.cpp; docs/handoff/reports/balance__chapters.md): every keeper and
# guardian in its chapter's arena at the chapter's gear, through the lab's loop, seeds 1 - 8 - the play check's three
# players (balance), the exploit probes (balance_exploits), the act-3 foe groups (balance_streets). Markdown on stdout.
balance: $(BUILD)/gcc20/balance_chapters
	@$(BUILD)/gcc20/balance_chapters --data $(DATA) --routes . --players core --seeds 8

balance_exploits: $(BUILD)/gcc20/balance_chapters
	@$(BUILD)/gcc20/balance_chapters --data $(DATA) --routes . --players exploits --seeds 8

balance_streets: $(BUILD)/gcc20/balance_chapters
	@$(BUILD)/gcc20/balance_chapters --data $(DATA) --routes . --no-fights --streets --seeds 8

play_record: $(BUILD)/gcc20/play_tests
	@$(BUILD)/gcc20/play_tests --data $(DATA) --record $(PLAY_RECORD) --probe-out $(PLAY_PROBE) first_record
	@echo "wrote native/demo/play_first_record.txt and probe_play_test.json (the first combat record and the probe it names)"

# the combat test chapter (engineer B): its probe from its generator, and its six records (gcc20)
probe_combat_lab:
	@cd $(REPO) && $(PY) native/demo/make_probe_combat_lab.py

combat_lab_records: $(BUILD)/gcc20/combat_lab_tests
	@$(BUILD)/gcc20/combat_lab_tests --data $(DATA) --records $(DATA) record_ > /dev/null || true
	@echo "wrote Content/Sunturn/Data/combat_lab_{$(shell echo $(COMBAT_LAB_RECORDS) | tr ' ' ',')}_replay.txt (pin their digests: test_combat_lab.cpp and DIGEST_LAB_* here)"

probe_lab: $(BUILD)/gcc20/feel_tool
	@$(BUILD)/gcc20/feel_tool probe-json --backdrop $(BACKDROP) --strip $(STRIP_CARDS) --kit $(KIT) > $(FEEL_PROBE)
	@echo "wrote Sunturn/Content/Sunturn/Data/probe_lab.json (chapter I's probe_feel.json is hand-edited: copy a changed \"strike\" or \"looks\" into it by hand)"

# the old name: probe_feel.json was the generator's file until the v1.0 sprint made it chapter I's own
probe_feel: probe_lab

street_previews: $(BUILD)/gcc20/feel_tool
	@$(PY) draw_street.py

feel_previews: $(BUILD)/gcc20/feel_tool
	@$(PY) draw_feel.py --tool $(BUILD)/gcc20/feel_tool --data $(DATA) --out $(REPO)/previews/feel_lab
	@$(BUILD)/gcc20/feel_tool dump-goal --data $(DATA) > $(BUILD)/goal.json && \
	 $(PY) draw_goal.py --dump $(BUILD)/goal.json --out $(REPO)/previews/feel_lab/goal.png

MOTION := $(REPO)/previews/feel_lab/motion

motion_sheets: $(BUILD)/gcc20/feel_tool
	@mkdir -p $(MOTION)
	@$(BUILD)/gcc20/feel_tool dump-sheets --figure new --data $(DATA) > $(BUILD)/sheets_new.json
	@$(BUILD)/gcc20/feel_tool dump-sheets --figure old --data $(DATA) > $(BUILD)/sheets_old.json
	@$(PY) draw_motion.py strips --dump $(BUILD)/sheets_new.json --out $(MOTION) --prefix new_
	@$(PY) draw_motion.py strips --dump $(BUILD)/sheets_old.json --out $(MOTION) --prefix old_
	@$(PY) draw_motion.py clips --dump $(BUILD)/sheets_new.json --out $(MOTION) --prefix new_
	@$(PY) draw_motion.py clips --dump $(BUILD)/sheets_new.json --other $(BUILD)/sheets_old.json --out $(MOTION) --prefix both_ --no-half
	@$(BUILD)/gcc20/feel_tool figure-measures --data $(DATA) $(FEEL_REPLAY) $(FEEL_REPLAY_B) $(FEEL_REPLAY_GOAL) > $(MOTION)/measures.txt
	@cat $(MOTION)/measures.txt

clean:
	rm -rf $(BUILD)
