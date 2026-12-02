# Makefile for nabla — GNU/Linux out-of-source build.
#
#   make                                                  release build into build/
#   make LENGTH_SIZE=64 BUILD_DIR=build64                 64-bit build into build64/
#   make BUILD_DIR=build-debug CXXFLAGS="-std=c++20 -O0 -g -Wall -Wextra"
#                                                         debug build into build-debug/
#   make clean                                            remove the default build/
#   make BUILD_DIR=build-debug clean                      remove a named build directory
#
# The executable lands at $(BUILD_DIR)/nabla — or $(BUILD_DIR)/nabla64 when
# LENGTH_SIZE=64 — and the object files at $(BUILD_DIR)/*.o, so no artifacts are
# written beside the sources.  Each
# compile also emits a build/*.d header-dependency file (DEPFLAGS), which
# the -include below pulls in so a header edit rebuilds its dependents.
#
# The tool sources in this directory are linked with the shared library
# sources in ../lib/ (the LCS library extracted from nabla).
#
# CXX, CPPFLAGS, and CXXFLAGS honor environment overrides and are also
# overridable on the make command line (GNU convention); DEPFLAGS is
# fixed (:=) and not meant to be overridden.

CXX      ?= g++
CPPFLAGS ?= -I../lib
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra
DEPFLAGS := -MMD -MP

# Position index width: `make LENGTH_SIZE=64` builds a specialized release
# with 64-bit positions (LENGTH_SIZE_64); the default is 32-bit.
LENGTH_SIZE ?= 32
ifeq ($(LENGTH_SIZE),64)
CPPFLAGS += -DLENGTH_SIZE_64
endif

# Build identifier (git short hash when available; empty otherwise).  Passed to
# the compiler so `-V` can report it.  Override with: make BUILD_ID=...
# The inner quotes make the value a C string literal; the outer single quotes
# carry them through the shell.  When empty, the flag is omitted so Version.h's
# fallback (empty) applies.
BUILD_ID ?= $(shell git rev-parse --short HEAD 2>/dev/null || true)
ifneq ($(BUILD_ID),)
CPPFLAGS += -DBUILD_ID='"$(BUILD_ID)"'
endif

BUILD_DIR ?= build

# Rebuild Version.o whenever BUILD_ID changes: record it in a stamp file that
# Version.o depends on, so make notices a changed -D flag (it cannot otherwise).
BUILD_ID_STAMP := $(BUILD_DIR)/.build-id

$(BUILD_ID_STAMP): FORCE
	@mkdir -p $(BUILD_DIR)
	@printf '%s' '$(BUILD_ID)' | cmp -s - $@ 2>/dev/null || printf '%s' '$(BUILD_ID)' > $@

.PHONY: FORCE
FORCE:

$(BUILD_DIR)/Version.o: $(BUILD_ID_STAMP)

# Keep `all` (not the stamp rule above) as the default goal.
.DEFAULT_GOAL := all

SOURCES := $(wildcard *.cpp)
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
LIB_SOURCES := $(wildcard ../lib/*.cpp ../lib/*/*.cpp ../lib/*/*/*.cpp)
LIB_OBJECTS := $(patsubst ../lib/%.cpp,$(BUILD_DIR)/%.o,$(LIB_SOURCES))
DEPS    := $(OBJECTS:.o=.d) $(LIB_OBJECTS:.o=.d)
TARGET  := $(BUILD_DIR)/$(if $(filter 64,$(LENGTH_SIZE)),nabla64,nabla)

.PHONY: all clean
all: $(TARGET)

$(TARGET): $(OBJECTS) $(LIB_OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: ../lib/%.cpp | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(DEPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Pull in the generated .d files so header edits rebuild their dependents.
-include $(DEPS)

clean:
	rm -rf $(BUILD_DIR)
