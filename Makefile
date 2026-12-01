.DEFAULT_GOAL := all

CXX = clang++
ARGS =

SRC_DIR = src
BUILD_DIR = build
EXEC = dcm_master

SOURCES = $(wildcard $(SRC_DIR)/*.cpp)

DEBUG_ARGS = -DDEBUG -g -fno-omit-frame-pointer
RELEASE_ARGS = -O2 -Wall -Wextra -march=native

CPPFLAGS = $(shell pkg-config --cflags opencv5 sdl2)
LDLIBS = $(shell pkg-config --libs opencv5 sdl2) \
         -lSDL2_mixer \
         -lavformat \
         -lavcodec \
         -lavutil \
         -lswscale \
         -lavdevice

PREFIX = /usr/local
BINDIR = $(PREFIX)/bin

.PHONY: all build debug debug_fps bench_cpu release music install uninstall clean

all: build

build: release

# Build directories
$(BUILD_DIR)/debug $(BUILD_DIR)/debug_fps \
$(BUILD_DIR)/bench_cpu $(BUILD_DIR)/release:
	mkdir -p $@

# Debug
debug: $(BUILD_DIR)/debug/$(EXEC)

$(BUILD_DIR)/debug/$(EXEC): $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/debug/%.o)
	$(CXX) $(ARGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/debug/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)/debug
	$(CXX) $(ARGS) $(DEBUG_ARGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

# Debug FPS
debug_fps: $(BUILD_DIR)/debug_fps/$(EXEC)

$(BUILD_DIR)/debug_fps/$(EXEC): $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/debug_fps/%.o)
	$(CXX) $(ARGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/debug_fps/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)/debug_fps
	$(CXX) $(ARGS) $(DEBUG_ARGS) -DDEBUG_FPS $(CPPFLAGS) -MMD -MP -c $< -o $@

# CPU benchmark
bench_cpu: $(BUILD_DIR)/bench_cpu/$(EXEC)

$(BUILD_DIR)/bench_cpu/$(EXEC): $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/bench_cpu/%.o)
	$(CXX) $(ARGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/bench_cpu/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)/bench_cpu
	$(CXX) $(ARGS) $(DEBUG_ARGS) -DDEBUG_CPU $(CPPFLAGS) -MMD -MP -c $< -o $@

# Release
release: $(EXEC)

$(EXEC): $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/release/%.o)
	$(CXX) $(ARGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/release/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)/release
	$(CXX) $(ARGS) $(RELEASE_ARGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

# Generate embedded sound header
music:
	xxd -i sfx/clicky-8-bit-sfx.wav > src/sfx.h

# Install
install: release
	install -Dm755 $(EXEC) $(BINDIR)/$(EXEC)

uninstall:
	rm -f $(BINDIR)/$(EXEC)

# Generate compilation database
.PHONY: bear
bear:
	bear -- $(MAKE) -B release

# Clean
clean:
	rm -rf $(BUILD_DIR) $(EXEC)

# Include generated header dependencies
-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)

