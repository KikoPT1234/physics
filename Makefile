# raylib project — macOS (Apple Silicon / Homebrew) or Windows (raylib installer / w64devkit)

SRC_DIR := src
OBJ_DIR := build/obj

ifeq ($(OS),Windows_NT)
# raylib's Windows installer puts gcc, make and the raylib sources under C:/raylib.
# Its prebuilt libraylib.a is only -O1, so raylib is rebuilt at -O2 into external/ on first build,
# as is header-only GLM.
CXX     := g++
TARGET  := build/game.exe
RAYLIB  ?= C:/raylib/raylib/src
GLM     ?= external/glm
GLM_HDR := $(GLM)/glm/glm.hpp
RAYLIB_BUILD := external/raylib
RAYLIB_LIB   := $(RAYLIB_BUILD)/libraylib.a

INCLUDES := -I$(RAYLIB) -I$(GLM)
LDFLAGS  := -L$(RAYLIB_BUILD) -lraylib -lopengl32 -lgdi32 -lwinmm
else
CXX     := clang++
TARGET  := build/game
RAYLIB  := $(shell brew --prefix raylib)
GLM     := $(shell brew --prefix glm)

INCLUDES := -I$(RAYLIB)/include -I$(GLM)/include
LDFLAGS  := -L$(RAYLIB)/lib -lraylib \
            -framework OpenGL -framework Cocoa -framework IOKit \
            -framework CoreVideo -framework CoreAudio -framework AudioToolbox
endif

CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -g -MMD -MP $(INCLUDES)

# Recursive wildcard, so no dependency on a Unix `find`
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
SRCS := $(call rwildcard,$(SRC_DIR),*.cpp)
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS) | $(RAYLIB_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(GLM_HDR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

ifdef GLM_HDR
$(GLM_HDR):
	git clone --depth 1 --branch 1.0.1 https://github.com/g-truc/glm.git $(GLM)
endif

ifdef RAYLIB_LIB
$(RAYLIB_LIB):
	rm -rf $(RAYLIB_BUILD)
	mkdir -p $(RAYLIB_BUILD)
	cp -r $(RAYLIB)/. $(RAYLIB_BUILD)
	rm -f $(RAYLIB_BUILD)/*.o $(RAYLIB_BUILD)/*.a
	$(MAKE) -C $(RAYLIB_BUILD) PLATFORM=PLATFORM_DESKTOP RAYLIB_SRC_PATH=. RAYLIB_RELEASE_PATH=. CUSTOM_CFLAGS=-O2
endif

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

-include $(OBJS:.o=.d)
