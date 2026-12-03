#include "objects.h"
#include "grid.h"
#include "physics.h"
#include <glm/gtc/constants.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <random>

bool isObjectSelected = false;
Object *selectedObject;

void build_objects(std::vector<Object*> &objects) {
    std::mt19937 rng(std::random_device{}());

    // Draw every mass from a mixture: mostly normal, occasionally an outlier
    std::bernoulli_distribution isOutlierDist(outlierChance);
    std::uniform_real_distribution<float> normalMass(minMass, maxMass);
    std::uniform_real_distribution<float> outlierMass(minOutlierMass, maxOutlierMass);

    std::vector<float> masses;
    for (int i = 0; i < circleCount; i++) {
        masses.push_back(isOutlierDist(rng) ? outlierMass(rng) : normalMass(rng));
    }
    // Place the biggest first, while there is still plenty of free space for them
    std::sort(masses.begin(), masses.end(), std::greater<float>());

    for (int i = 0; i < circleCount; i++) {
        Circle* circle = new Circle;

        bool isOutlier = masses[i] >= minOutlierMass;

        circle->mass = masses[i];
        circle->radius = glm::sqrt(circle->mass * radiusMultiplier / glm::pi<float>()) / unitLength;

        // Random position fully inside the window that doesn't overlap an existing circle
        std::uniform_real_distribution<float> randomX(circle->radius, viewportWidth - circle->radius);
        std::uniform_real_distribution<float> randomY(circle->radius, viewportHeight - circle->radius);
        // bool placed = false;
        circle->position = {randomX(rng), randomY(rng)};
        // if (!placed) break; // no room left

        // Random direction (uniform angle) and random speed
        float angle = std::uniform_real_distribution<float>(0.f, twoPi)(rng);
        float speed = isOutlier
            ? std::uniform_real_distribution<float>(minOutlierSpeed, maxOutlierSpeed)(rng)
            : std::uniform_real_distribution<float>(minSpeed, maxSpeed)(rng);
        circle->velocity = glm::vec2(std::cos(angle), std::sin(angle)) * speed;

        objects.push_back(circle);
    }
}

void build_grid(Grid &grid, const std::vector<Object*> &objects) {
    for (GridCell &cell : grid.cells) {
        cell.clear();
    }
    grid.large.clear();
    for (Object *object : objects) {
        int cellIndex = getGridIndexFromViewportPos(object->position);

        if (isLarge(*object)) grid.large.push_back(object);
        else {
            GridCell &cell = grid.cells[cellIndex];
            cell.push_back(object);
        }
        object->gridIndex = cellIndex;
    }
}

// Spring-damper pulling the selected circle towards the mouse, run once per substep.
// Damping is implicit (solved for the new velocity), so it can't overshoot however big dt gets.
void dragSelected(float deltaTime) {
    if (!isObjectSelected || selectedObject->type != CIRCLE) return;

    Circle &circle = *(Circle*) selectedObject;
    glm::vec2 mousePos = glm::vec2{GetMouseX(), GetMouseY()} / unitLength;
    glm::vec2 target =
        glm::clamp(mousePos, {circle.radius, circle.radius}, {viewportWidth - circle.radius, viewportHeight - circle.radius});

    glm::vec2 d = target - circle.position;
    const float k = 400;
    const float c = 20;

    // v_new = v + (k*d - c*v_new) * dt  =>  v_new = (v + k*d*dt) / (1 + c*dt)
    circle.velocity = (circle.velocity + k * d * deltaTime) / (1 + c * deltaTime);
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "raylib");

    int currentFps = 120;

    SetTargetFPS(currentFps);

    std::vector<Object*> objects;

    build_objects(objects);

    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> normalMass(minMass, maxMass);
    std::uniform_real_distribution<float> outlierMass(minOutlierMass, maxOutlierMass);

    int gridSize = gridCellsPerRow * gridCellsPerColumn; // 2304 for 720p
    
    Grid grid;
    grid.cells.resize(gridSize);


    // Circle *c = new Circle;
    // c->mass = 10000;
    // c->radius = 100;
    // c->position = {viewportWidth / 2, 110};
    // c->velocity = {10000, -100000};
    // objects.push_back(c);

    bool pause = false;
    bool big = false;

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        BeginDrawing();
            ClearBackground(RAYWHITE);

            if (IsKeyPressed(KEY_SPACE)) pause = !pause;
            if (IsKeyPressed(KEY_B)) big = !big;
            if (IsKeyPressed(KEY_BACKSPACE)) {
                for (Object *object : objects) {
                    object->velocity = {0.f, 0.f};
                }
            }
            if (IsKeyPressed(KEY_ENTER)) {
                if (g == 0.f)
                    g = 9.8f;
                else
                    g = 0.f;
            }
            if (IsKeyPressed(KEY_RIGHT_SHIFT)) {
                if (e != 1.f) e = 1.f;
                else e = 0.98f;
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                glm::vec2 mousePos = glm::vec2{GetMouseX(), GetMouseY()} / unitLength;

                if (IsKeyDown(KEY_LEFT_SHIFT)) {
                    for (int i = 0; i < objects.size(); i++) {
                        Object *object = objects[i];
                        if (object->type == CIRCLE) {
                            Circle &circle = *(Circle*) object;

                            if (glm::distance(mousePos, circle.position) < circle.radius) {
                                objects.erase(objects.begin() + i);
                                if (isLarge(circle)) {
                                    for (int i = 0; i < grid.large.size(); i++) {
                                        if (grid.large[i] == object) {
                                            grid.large.erase(grid.large.begin() + i);
                                            break;
                                        }
                                    }
                                } else {
                                    GridCell &cell = grid.cells[object->gridIndex];
                                    for (int i = 0; i < cell.size(); i++) {
                                        if (cell[i] == object) {
                                            cell.erase(cell.begin() + i);
                                            break;
                                        }
                                    }
                                }
                                delete object;
                                break;

                            }
                        }
                    }
                } else {
                    float mass = big ? outlierMass(rng) : normalMass(rng);
                    float radius = glm::sqrt(mass * radiusMultiplier / glm::pi<float>()) / unitLength;
                    glm::vec2 newPos =
                            glm::clamp(mousePos, {radius, radius}, {viewportWidth - radius, viewportHeight - radius});
                        
                    Circle *circle = new Circle;
                    circle->mass = mass;
                    circle->radius = radius;
                    circle->position = newPos;
                    circle->velocity = {0.f, 0.f};

                    objects.push_back(circle);
                }
            }

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                float mouseX = GetMouseX();
                float mouseY = GetMouseY();
                glm::vec2 mousePos = glm::vec2{mouseX, mouseY} / unitLength;

                for (int i = 0; i < grid.large.size(); i++) {
                    Object *object = grid.large[i];
                    if (object->type == CIRCLE) {
                        Circle &circle = *(Circle*) object;

                        if (glm::distance(mousePos, circle.position) < circle.radius) {
                            selectedObject = object;
                            isObjectSelected = true;
                            object->color = RED;
                            break;
                        }
                    }
                }
                if (!isObjectSelected) {
                    // Small balls are narrower than a cell, so the clicked ball's centre is in the
                    // mouse's cell or one of its 8 neighbours
                    glm::ivec2 mouseCell = getGridPosFromIndex(getGridIndexFromViewportPos(mousePos));

                    for (int dx = -1; dx <= 1 && !isObjectSelected; dx++) {
                        for (int dy = -1; dy <= 1 && !isObjectSelected; dy++) {
                            glm::ivec2 cellPos = mouseCell + glm::ivec2(dx, dy);
                            if (cellPos.x < 0 || cellPos.x >= gridCellsPerRow ||
                                cellPos.y < 0 || cellPos.y >= gridCellsPerColumn) continue;

                            GridCell &cell = grid.cells[getGridIndexFromGridPos(cellPos)];
                            for (Object *object : cell) {
                                if (object->type == CIRCLE) {
                                    Circle &circle = *(Circle*) object;

                                    if (glm::distance(mousePos, circle.position) < circle.radius) {
                                        selectedObject = object;
                                        isObjectSelected = true;
                                        object->color = RED;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && isObjectSelected) {
                selectedObject->color = BLACK;
                isObjectSelected = false;
            }

            if (isObjectSelected) {
                glm::vec2 gridPos = getGridPosFromIndex(selectedObject->gridIndex);
                glm::vec2 pixelPos = gridPos * cellLength * unitLength;
                float cellPixels = cellLength * unitLength;

                DrawRectangle(pixelPos.x, pixelPos.y, cellPixels, cellPixels, GREEN);
            }

            if (!pause) {
                for (int i = 0; i < stepSubdivisions; i++) {
                    dragSelected(deltaTime / stepSubdivisions);
                    for (Object* object : objects) {
                        object->tick(deltaTime / stepSubdivisions);
                    }
                    build_grid(grid, objects);
                    collide(grid, objects, deltaTime / stepSubdivisions);
                }
            } else if (isObjectSelected) {
                for (int i = 0; i < stepSubdivisions; i++) {
                    dragSelected(deltaTime / stepSubdivisions);
                    selectedObject->tick(deltaTime / stepSubdivisions);
                    build_grid(grid, objects);
                    collideWalls(grid, deltaTime / stepSubdivisions);
                }
            }
            for (int i = 0; i < objects.size(); i++) {
                Object* object = objects[i];
                object->draw();
            }

            std::string kineticEnergyText = "Total energy: " + std::to_string((int) getTotalEnergy(objects)) + " J";
            std::string temperatureText = "Temperature: " + std::to_string((int) getTemperature(objects)) + " K";

            DrawText(kineticEnergyText.c_str(), 10, 10, 24, BLACK);
            DrawText(temperatureText.c_str(), 10, 35, 24, BLACK);
            DrawText(big ? "Inserting big" : "Inserting small", 10, 60, 24, BLACK);
            if (pause)
                DrawText("Paused", 10, 85, 24, BLACK);
            // DrawText(std::to_string(viewportHeight - objects[0]->position.y).c_str(), 10, 30, 24, BLACK);

            DrawLine(10, 110, 10, 110 + unitLength, BLACK);
            DrawText("1 m", 20, 148, 24, BLACK);

            DrawText(("FPS: " + std::to_string((int) (1.f / deltaTime))).c_str(), screenWidth - 120, 10, 24, BLACK);

        EndDrawing();
    }

    for (Object *obj : objects) {
        if (obj->type == CIRCLE) {
            Circle *circle = (Circle*) obj;
            delete circle;
        }
    }

    CloseWindow();
    return 0;
}