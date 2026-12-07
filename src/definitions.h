#pragma once

const int screenWidth = 1280;
const int screenHeight = 780;
const int circleCount = 31000;
inline float g = 0.f;
const float eps = 0.000001;
const float unitLength = 100;
const float viewportWidth = screenWidth / unitLength;
const float viewportHeight = screenHeight / unitLength;
const float pixelInScale = 1.0f / unitLength;
inline float e = 0.85f;
const int stepSubdivisions = 8;
const int collisionIterations = 2;
const float cellLength = 0.09f; // metres
const float wallSnapDistance = 0.02f; // metres: wall penetrations smaller than this snap instead of reflecting

// + 0.5f rounds, so float error in e.g. 12.8 / 0.2 = 63.9999 can't drop a cell
const int gridCellsPerRow = (int) (viewportWidth / cellLength + 0.5f);
const int gridCellsPerColumn = (int) (viewportHeight / cellLength + 0.5f);

const float minSpeed = 2.f;
const float maxSpeed = 10.f;
const float minMass = 5;
const float maxMass = 50;
const float radiusMultiplier = 1.f;
const float twoPi = 6.2831853f;

// A few huge outliers (radius ~ sqrt(5 * mass / pi): 3000 -> ~69px, 10000 -> ~126px)
const float outlierChance = 0.0f; // each circle independently: ~5 outliers out of 50
const float minOutlierMass = 700;
const float maxOutlierMass = 3000;
const float minOutlierSpeed = 0.5f;
const float maxOutlierSpeed = 2.f;

const float kb = 1.380649e-3;
