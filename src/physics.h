#pragma once

#include <vector>
#include "grid.h"

void collideCells(const Grid &grid, float deltaTime);
void collideLarge(const Grid &grid, float deltaTime);
void collideWalls(const Grid &grid, float deltaTime);
void collide(Grid &grid, const std::vector<Object*> &objects, float deltaTime);
float getTotalEnergy(const std::vector<Object*> &objects);
float getKineticEnergy(const std::vector<Object*> &objects);
float getTemperature(const std::vector<Object*> &objects);
