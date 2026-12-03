#pragma once

#include <vector>
#include "grid.h"

void collideWalls(const Grid &grid, float deltaTime);
void collide(const Grid &grid, const std::vector<Object*> &objects, float deltaTime);
float getTotalEnergy(const std::vector<Object*> &objects);
float getKineticEnergy(const std::vector<Object*> &objects);
float getTemperature(const std::vector<Object*> &objects);
