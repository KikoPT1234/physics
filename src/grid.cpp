#include "grid.h"
#include "objects.h"

glm::ivec2 getGridPosFromIndex(int index) {
    return {index % gridCellsPerRow, (int) (index / gridCellsPerRow)};
}

int getGridIndexFromGridPos(glm::ivec2 pos) {
    return pos.y * gridCellsPerRow + pos.x;
}

int getGridIndexFromViewportPos(glm::vec2 pos) {
    // Clamp the cell coordinates (not the position), so anything at or past an edge lands in the edge cell
    glm::ivec2 gridPos = glm::ivec2(glm::floor(pos / cellLength));
    gridPos = glm::clamp(gridPos, {0, 0}, {gridCellsPerRow - 1, gridCellsPerColumn - 1});
    return getGridIndexFromGridPos(gridPos);
}

int getGridIndexFromPixelPos(glm::vec2 pos) {
    return getGridIndexFromViewportPos(pos / unitLength);
}

bool isLarge(Object &object) {
    if (object.type == CIRCLE) {
        Circle &circle = *(Circle*) &object;

        return circle.radius * 2 > cellLength;
    }
    else return false;
}

void build_grid(Grid &grid, const std::vector<Object*> &objects, bool clearLevels) {
    for (GridCell &cell : grid.cells) {
        cell.clear();
    }
    grid.large.clear();
    for (Object *object : objects) {
        int cellIndex = getGridIndexFromViewportPos(object->position);
        if (clearLevels) object->fixedLevel = 0;
        if (isLarge(*object)) grid.large.push_back(object);
        else {
            GridCell &cell = grid.cells[cellIndex];
            cell.push_back(object);
        }
        object->gridIndex = cellIndex;
    }
}