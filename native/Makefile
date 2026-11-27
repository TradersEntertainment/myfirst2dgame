# Sunturn native harness. Builds the portable core (Sunturn/Source/Sunturn/Core) out of tree
# in native/build/<config>/ for several compiler / standard / library configurations, runs the
# unit tests, the lint, and the st_sim tool.
#
#   make            build everything (all configs + st_sim), run nothing
#   make test       lint + build + run unit tests in every configuration (parallel, JOBS=4)
#   make sim        build build/st_sim and run its data check over Content/Sunturn/Data
#   make solve      play every chapter's solution script (needs the real M1/M3 modules)
#   make lint       TECH_SPEC 4.1 checks on the core sources
#   make schemas    validate every data file against pipeline/schemas (needs the Blender venv)
#   make clean
#   make test-one CONFIG=gcc20 [FILTER=json]   one configuration, optional test filter
#
# Configurations: gcc17 gcc20 clang17 clang20 asan (clang, ASan+UBSan) and libcxx
# (clang -stdlib=libc++, a second standard library catches missing std includes) when
# libc++ is installed.

CORE_DIR := ../Sunturn/Source/Sunturn/Core
DATA_DIR := ../Sunturn/Content/Sunturn/Data
BUILD    := build
JOBS     ?= 4

CORE_SRC := $(sort $(wildcard $(CORE_DIR)/*.cpp))
TEST_SRC := $(sort $(wildcard tests/*.cpp))
SIM_SRC  := sim/st_sim.cpp

# TECH_SPEC 4.1 flags: every configuration uses exactly these plus its own extras.
WARN := -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Wundef -Wconversion \
        -Wsign-conversion -Wfloat-conversion -Wdouble-promotion -Werror

HASH := \#
LIBCXX_OK := $(shell printf '$(HASH)include <string>\nint main(){std::string s;return 0;}\n' | \
               clang++ -stdlib=libc++ -x c++ - -o /dev/null >/dev/null 2>&1 && echo yes)

# ASan+UBSan prefers clang (needs libclang-rt-18-dev); falls back to g++ (libasan) otherwise.
CLANG_ASAN_OK := $(shell printf 'int main(){return 0;}\n' | \
               clang++ -fsanitize=address,undefined -x c++ - -o /dev/null >/dev/null 2>&1 && echo yes)

CONFIGS := gcc17 gcc20 clang17 clang20 asan
ifeq ($(LIBCXX_OK),yes)
CONFIGS += libcxx
endif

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
libcxx_CXX   := clang++
libcxx_FLAGS := -std=c++20 -O1 -stdlib=libc++
libcxx_LDFLAGS := -stdlib=libc++

.PHONY: all test test-all test-one sim solve lint schemas headers clean configs
.DEFAULT_GOAL := all

define CONFIG_RULES
$(1)_CORE_OBJ := $$(patsubst $(CORE_DIR)/%.cpp,$(BUILD)/$(1)/core/%.o,$(CORE_SRC))
$(1)_TEST_OBJ := $$(patsubst tests/%.cpp,$(BUILD)/$(1)/tests/%.o,$(TEST_SRC))

$(BUILD)/$(1)/core/%.o: $(CORE_DIR)/%.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] core/$$*"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/tests/%.o: tests/%.cpp
	@mkdir -p $$(@D)
	@echo "  CXX [$(1)] tests/$$*"
	@$$($(1)_CXX) $$($(1)_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $$< -o $$@

$(BUILD)/$(1)/st_tests: $$($(1)_CORE_OBJ) $$($(1)_TEST_OBJ)
	@echo "  LD  [$(1)] st_tests"
	@$$($(1)_CXX) $$($(1)_FLAGS) $$^ $$($(1)_LDFLAGS) -o $$@

run-$(1): $(BUILD)/$(1)/st_tests
	@echo "  RUN [$(1)] st_tests"
	@ST_DATA_DIR=$(DATA_DIR) $(BUILD)/$(1)/st_tests $(FILTER) 2> $(BUILD)/$(1)/test.log || \
	  (cat $(BUILD)/$(1)/test.log; echo "*** tests FAILED in configuration $(1)"; exit 1)
	@tail -n 1 $(BUILD)/$(1)/test.log | sed 's/^/        [$(1)] /'

-include $$($(1)_CORE_OBJ:.o=.d) $$($(1)_TEST_OBJ:.o=.d)
endef

$(foreach c,$(CONFIGS),$(eval $(call CONFIG_RULES,$(c))))

# Header self-containment: every core header compiles alone (catches missing std includes that
# another header happened to provide). Uses libc++ when available (stricter transitive includes).
HDR_CXX   := clang++
HDR_FLAGS := -std=c++20 $(if $(filter yes,$(LIBCXX_OK)),-stdlib=libc++,)
CORE_HDR  := $(sort $(wildcard $(CORE_DIR)/*.h))
HDR_STAMP := $(patsubst $(CORE_DIR)/%.h,$(BUILD)/headers/%.ok,$(CORE_HDR))
$(BUILD)/headers/%.ok: $(CORE_DIR)/%.h
	@mkdir -p $(@D)
	@printf '$(HASH)include "%s"\n' $*.h > $(BUILD)/headers/$*.cpp
	@$(HDR_CXX) $(HDR_FLAGS) $(WARN) -I$(CORE_DIR) -fsyntax-only $(BUILD)/headers/$*.cpp && touch $@
headers: $(HDR_STAMP)
	@echo "        [headers] $(words $(CORE_HDR)) core headers compile on their own"

# st_sim (built with the gcc20 objects so it shares their incremental build).
SIM_OBJ := $(BUILD)/gcc20/sim/st_sim.o
$(SIM_OBJ): $(SIM_SRC)
	@mkdir -p $(@D)
	@echo "  CXX [gcc20] sim/st_sim"
	@$(gcc20_CXX) $(gcc20_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(SIM_OBJ:.o=.d)

$(BUILD)/st_sim: $(gcc20_CORE_OBJ) $(SIM_OBJ)
	@echo "  LD  st_sim"
	@$(gcc20_CXX) $(gcc20_FLAGS) $^ -o $@

# st_sim under ASan + UBSan (integrator: soak runs). Not part of "all" or "test".
#   make sim-asan && build/st_sim_asan --data ../Sunturn/Content/Sunturn/Data --chapter sandbox --soak 600 --recover
SIM_ASAN_OBJ := $(BUILD)/asan/sim/st_sim.o
$(SIM_ASAN_OBJ): $(SIM_SRC)
	@mkdir -p $(@D)
	@echo "  CXX [asan] sim/st_sim"
	@$(asan_CXX) $(asan_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(SIM_ASAN_OBJ:.o=.d)

$(BUILD)/st_sim_asan: $(asan_CORE_OBJ) $(SIM_ASAN_OBJ)
	@echo "  LD  st_sim_asan"
	@$(asan_CXX) $(asan_FLAGS) $^ $(asan_LDFLAGS) -o $@

sim-asan: $(BUILD)/st_sim_asan
.PHONY: sim-asan

all: $(foreach c,$(CONFIGS),$(BUILD)/$(c)/st_tests) $(BUILD)/st_sim

configs:
	@echo "configurations: $(CONFIGS)"

lint:
	@python3 lint_core.py $(CORE_DIR)

# make test: lint first, then all configurations in parallel.
test:
	@python3 lint_core.py $(CORE_DIR)
	@$(MAKE) --no-print-directory -j$(JOBS) test-all

test-all: headers $(foreach c,$(CONFIGS),run-$(c))
	@echo "all $(words $(CONFIGS)) configurations passed: $(CONFIGS)"

test-one: run-$(CONFIG)

sim: $(BUILD)/st_sim
	@$(BUILD)/st_sim --data $(DATA_DIR) --check-data

solve: $(BUILD)/st_sim
	@$(BUILD)/st_sim --data $(DATA_DIR) --solve-all

PYTHON_VENV ?= /opt/sunturn/venv/bin/python
schemas:
	@$(PYTHON_VENV) tools/validate_schemas.py $(DATA_DIR)

clean:
	rm -rf $(BUILD)

# M2 (additive): st_puppet_dump - dumps a puppet's part / joint transforms over time as JSON for
# the Blender previz (DATA_FORMATS 9 "P"). Built with the gcc20 core objects like st_sim, and as
# part of `make` and `make test` so it never rots.
PUPPET_DUMP_OBJ := $(BUILD)/gcc20/tools/st_puppet_dump.o
$(PUPPET_DUMP_OBJ): tools/st_puppet_dump.cpp
	@mkdir -p $(@D)
	@echo "  CXX [gcc20] tools/st_puppet_dump"
	@$(gcc20_CXX) $(gcc20_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(PUPPET_DUMP_OBJ:.o=.d)
$(BUILD)/st_puppet_dump: $(gcc20_CORE_OBJ) $(PUPPET_DUMP_OBJ)
	@echo "  LD  st_puppet_dump"
	@$(gcc20_CXX) $(gcc20_FLAGS) $^ -o $@
all: $(BUILD)/st_puppet_dump
test-all: $(BUILD)/st_puppet_dump

# M1 (additive): st_validate_data - the static data validator (catalogue + every chapter through
# the core's loader and st::validate_chapter, V1..V18). pipeline/validate_data.py wraps it.
# Built with the gcc20 core objects like st_sim; part of `make` and `make test` so it never rots.
VALIDATE_OBJ := $(BUILD)/gcc20/tools/st_validate_data.o
$(VALIDATE_OBJ): tools/st_validate_data.cpp
	@mkdir -p $(@D)
	@echo "  CXX [gcc20] tools/st_validate_data"
	@$(gcc20_CXX) $(gcc20_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(VALIDATE_OBJ:.o=.d)
$(BUILD)/st_validate_data: $(gcc20_CORE_OBJ) $(VALIDATE_OBJ)
	@echo "  LD  st_validate_data"
	@$(gcc20_CXX) $(gcc20_FLAGS) $^ -o $@
all: $(BUILD)/st_validate_data
test-all: $(BUILD)/st_validate_data
validate: $(BUILD)/st_validate_data
	@$(BUILD)/st_validate_data --data $(DATA_DIR) --all
.PHONY: validate

# M4 (additive): st_ui_preview - builds every UI widget and screen with the real st::Ui and writes
# UI draw-list dumps (DATA_FORMATS 9 "U") for pipeline/ui/render_previews.py -> previews/ui/*.png.
# Built with the gcc20 core objects like st_sim; part of `make` and `make test` so it never rots.
UI_PREVIEW_OBJ := $(BUILD)/gcc20/tools/st_ui_preview.o
$(UI_PREVIEW_OBJ): tools/st_ui_preview.cpp
	@mkdir -p $(@D)
	@echo "  CXX [gcc20] tools/st_ui_preview"
	@$(gcc20_CXX) $(gcc20_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(UI_PREVIEW_OBJ:.o=.d)
$(BUILD)/st_ui_preview: $(gcc20_CORE_OBJ) $(UI_PREVIEW_OBJ)
	@echo "  LD  st_ui_preview"
	@$(gcc20_CXX) $(gcc20_FLAGS) $^ -o $@
all: $(BUILD)/st_ui_preview
test-all: $(BUILD)/st_ui_preview

# charmotion (additive): st_motion_dump - plays a scripted SEQUENCE of clips on a puppet with the real
# core runtime while moving the root (ground speed, jump arc, hit-stop) and dumps every joint's world
# and parent-relative transform per frame (DATA_FORMATS 9 "P" + "l"). pipeline/charmotion drives it.
# Built with the gcc20 core objects like st_puppet_dump; part of `make` and `make test` so it never rots.
MOTION_DUMP_OBJ := $(BUILD)/gcc20/tools/st_motion_dump.o
$(MOTION_DUMP_OBJ): tools/st_motion_dump.cpp
	@mkdir -p $(@D)
	@echo "  CXX [gcc20] tools/st_motion_dump"
	@$(gcc20_CXX) $(gcc20_FLAGS) $(WARN) -I$(CORE_DIR) -MMD -MP -c $< -o $@
-include $(MOTION_DUMP_OBJ:.o=.d)
$(BUILD)/st_motion_dump: $(gcc20_CORE_OBJ) $(MOTION_DUMP_OBJ)
	@echo "  LD  st_motion_dump"
	@$(gcc20_CXX) $(gcc20_FLAGS) $^ -o $@
all: $(BUILD)/st_motion_dump
test-all: $(BUILD)/st_motion_dump
