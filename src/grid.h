#pragma once

#include <glm/glm.hpp>
#include <vector>
#include "definitions.h"

class Object;

using GridCell = std::vector<Object*>;

struct Grid {
    std::vector<GridCell> cells;
    std::vector<Object*> large;
};

glm::ivec2 getGridPosFromIndex(int index);
int getGridIndexFromGridPos(glm::ivec2 pos);
int getGridIndexFromViewportPos(glm::vec2 pos);
int getGridIndexFromPixelPos(glm::vec2 pos);
bool isLarge(Object &object);
void build_grid(Grid &grid, const std::vector<Object*> &objects, bool clearLevels = true);