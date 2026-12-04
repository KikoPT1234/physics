# raylib project — macOS (Apple Silicon / Homebrew) or Windows (raylib installer / w64devkit)

SRC_DIR := src
OBJ_DIR := build/obj

ifeq ($(OS),Windows_NT)
# raylib's Windows installer puts gcc, make and a prebuilt raylib under C:/raylib.
# GLM is header-only and fetched into external/ on first build.
CXX     := g++
TARGET  := build/game.exe
RAYLIB  ?= C:/raylib/raylib/src
GLM     ?= external/glm
GLM_HDR := $(GLM)/glm/glm.hpp

INCLUDES := -I$(RAYLIB) -I$(GLM)
LDFLAGS  := -L$(RAYLIB) -lraylib -lopengl32 -lgdi32 -lwinmm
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

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(GLM_HDR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

ifdef GLM_HDR
$(GLM_HDR):
	git clone --depth 1 --branch 1.0.1 https://github.com/g-truc/glm.git $(GLM)
endif

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

-include $(OBJS:.o=.d)
