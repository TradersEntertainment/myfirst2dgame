# native/demo - builds and tests the light maquette's portable logic (Sunturn/Source/Sunturn/Shell/Demo)
# without Unreal. Separate from native/Makefile on purpose (the core team owns that one).
#
#   make -C native/demo test          lint + every configuration: unit tests, replay round trips, the
#                                     play-through and its replay record (both must equal the committed files),
#                                     the feel lab's rumble test page (rumble_tests, test_rumble_page.cpp),
#                                     the feel lab strip (feel_tests, test_feel_lab.cpp; the play-through of
#                                     phase A and its record must equal the committed files; probe_feel.json
#                                     must equal what feel_tool writes; the committed record must replay),
#                                     phase B (feel_b_tests, test_feel_b.cpp; feel_playthrough_B.txt and its
#                                     format-2 record must equal the committed files and replay; --trace feel twice)
#   make -C native/demo feel_playthrough   regenerate feel_playthrough_A.txt, _B.txt, _goal.txt (J5) and their records (gcc20)
#   make -C native/demo probe_feel    regenerate Sunturn/Content/Sunturn/Data/probe_feel.json (gcc20; pass K: with the
#                                     backdrop cards of pipeline/backdrop/gurup/backdrop.json)
#   make -C native/demo feel_previews regenerate previews/feel_lab/*.png (draw_feel.py, needs the venv)
#   make -C native/demo street_previews  pass K: previews/feel_lab/street_behind_<x>.jpg, the engine camera's view with the
#                                     backdrop cards (draw_street.py, needs the venv): the PC helper's reference
#   make -C native/demo playthrough   regenerate native/demo/playthrough.txt (gcc20)
#   make -C native/demo replay        regenerate Sunturn/Content/Sunturn/Data/probe_demo_replay.txt (gcc20)
#   make -C native/demo previews      regenerate previews/demo1/*.png (draw_state.py, needs the venv)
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
FEEL_PROBE  := $(DATA)/probe_feel.json
FEEL_REPLAY_B := $(DATA)/feel_playthrough_B_replay.txt
FEEL_REPLAY_GOAL := $(DATA)/feel_playthrough_goal_replay.txt
# pass K: the street's picture tiles behind the strip (cozykit/cards.py made the bkd_* cards from it)
BACKDROP := $(REPO)/pipeline/backdrop/gurup/backdrop.json

DEMO_SRC := $(sort $(wildcard $(DEMO_DIR)/*.cpp))
CORE_SRC := $(CORE_DIR)/st_math.cpp $(CORE_DIR)/st_str.cpp $(CORE_DIR)/st_json.cpp \
            $(CORE_DIR)/st_feel.cpp $(CORE_DIR)/st_body.cpp $(CORE_DIR)/st_strike.cpp $(CORE_DIR)/st_feedback.cpp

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

.PHONY: all test lint playthrough replay previews feel_playthrough probe_feel feel_previews street_previews clean $(foreach c,$(CONFIGS),run-$(c))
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

$(BUILD)/$(1)/feel_tool: $$($(1)_OBJ) $(BUILD)/$(1)/tools/feel_tool.o $(BUILD)/$(1)/tools/feel_script.o $(BUILD)/$(1)/tools/feel_script_b.o
	@echo "  LD  [$(1)] feel_tool"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

run-$(1): $(BUILD)/$(1)/demo_tests $(BUILD)/$(1)/demo_tool $(BUILD)/$(1)/replay_tests $(BUILD)/$(1)/rumble_tests \
          $(BUILD)/$(1)/feel_tests $(BUILD)/$(1)/feel_tool $(BUILD)/$(1)/feel_b_tests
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
	@$(BUILD)/$(1)/feel_tool probe-json --backdrop $(BACKDROP) > $(BUILD)/$(1)/probe_feel.json 2>&1 || \
	  (cat $(BUILD)/$(1)/probe_feel.json; echo "*** feel_tool probe-json FAILED in configuration $(1)"; exit 1)
	@cmp -s $(BUILD)/$(1)/probe_feel.json $(FEEL_PROBE) || \
	  (diff $(FEEL_PROBE) $(BUILD)/$(1)/probe_feel.json | head -n 20; \
	   echo "*** Content/Sunturn/Data/probe_feel.json differs from what feel_tool writes (make -C native/demo probe_feel)"; exit 1)
	@echo "        [$(1)] probe_feel.json: identical to what feel_tool writes"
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

-include $$($(1)_OBJ:.o=.d) $(BUILD)/$(1)/tools/test_demo.d $(BUILD)/$(1)/tools/demo_tool.d \
         $(BUILD)/$(1)/tools/demo_script.d $(BUILD)/$(1)/tools/test_replay.d $(BUILD)/$(1)/tools/test_rumble_page.d \
         $(BUILD)/$(1)/tools/test_feel_lab.d $(BUILD)/$(1)/tools/feel_script.d $(BUILD)/$(1)/tools/feel_tool.d \
         $(BUILD)/$(1)/tools/feel_script_b.d $(BUILD)/$(1)/tools/test_feel_b.d
endef

$(foreach c,$(CONFIGS),$(eval $(call CONFIG_RULES,$(c))))

all: $(foreach c,$(CONFIGS),$(BUILD)/$(c)/demo_tests $(BUILD)/$(c)/demo_tool $(BUILD)/$(c)/replay_tests $(BUILD)/$(c)/rumble_tests \
     $(BUILD)/$(c)/feel_tests $(BUILD)/$(c)/feel_tool $(BUILD)/$(c)/feel_b_tests)

lint:
	@python3 $(REPO)/native/lint_core.py $(DEMO_DIR)

test: lint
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

probe_feel: $(BUILD)/gcc20/feel_tool
	@$(BUILD)/gcc20/feel_tool probe-json --backdrop $(BACKDROP) > $(FEEL_PROBE)
	@echo "wrote Sunturn/Content/Sunturn/Data/probe_feel.json"

street_previews: $(BUILD)/gcc20/feel_tool
	@$(PY) draw_street.py

feel_previews: $(BUILD)/gcc20/feel_tool
	@$(PY) draw_feel.py --tool $(BUILD)/gcc20/feel_tool --data $(DATA) --out $(REPO)/previews/feel_lab
	@$(BUILD)/gcc20/feel_tool dump-goal --data $(DATA) > $(BUILD)/goal.json && \
	 $(PY) draw_goal.py --dump $(BUILD)/goal.json --out $(REPO)/previews/feel_lab/goal.png

clean:
	rm -rf $(BUILD)
