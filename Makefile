# raylib project — Apple Silicon / Homebrew

CXX     := clang++
TARGET  := build/game
SRC_DIR := src
OBJ_DIR := build/obj

RAYLIB  := $(shell brew --prefix raylib)
GLM     := $(shell brew --prefix glm)

CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -g -MMD -MP -I$(RAYLIB)/include -I$(GLM)/include
LDFLAGS := -L$(RAYLIB)/lib -lraylib \
           -framework OpenGL -framework Cocoa -framework IOKit \
           -framework CoreVideo -framework CoreAudio -framework AudioToolbox

SRCS := $(shell find $(SRC_DIR) -name '*.cpp')
OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

-include $(OBJS:.o=.d)
