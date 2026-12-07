#include <stack>

#include "objects.h"
#include "grid.h"
#include "physics.h"

float getTotalEnergy(const std::vector<Object*> &objects) {
    float total = 0;

    for (Object* object : objects) {
        total += 0.5 * object->mass * glm::dot(object->velocity, object->velocity);
        if (object->type == CIRCLE) {
            Circle &circle = *(Circle*) object;
            total += g * object->mass * (viewportHeight - circle.radius - object->position.y);
        }
    }

    return total;
}

float getKineticEnergy(const std::vector<Object*> &objects) {
    float total = 0;

    for (Object* object : objects) {
        total += 0.5 * object->mass * glm::dot(object->velocity, object->velocity);
    }

    return total;
}

float getTemperature(const std::vector<Object*> &objects) {
    float energy = getKineticEnergy(objects);

    return 2 * energy / (3 * kb * objects.size());
}

void collidePair(Object &obj1, Object &obj2, float deltaTime) {
    if (&obj1 == &obj2) return;
    if (obj1.type == CIRCLE && obj2.type == CIRCLE) {
        Circle &circle1 = (Circle&) obj1;
        Circle &circle2 = (Circle&) obj2;
        glm::vec2 distanceVector = circle1.position - circle2.position;
        float distanceSquared = glm::dot(distanceVector, distanceVector);
        float maxDistanceSquared = glm::pow(circle1.radius + circle2.radius + eps, 2);

        if (distanceSquared > maxDistanceSquared + 0.00001) return;
        float distance = glm::sqrt(distanceSquared);
        float offset = distance - circle1.radius - circle2.radius - eps;

        glm::vec2 n = distance > eps
            ? (circle2.position - circle1.position) / distance
            : glm::vec2(circle1.mass < circle2.mass ? 1.0f : -1.0f, 0.0f);
        glm::vec2 v1 = circle1.velocity;
        glm::vec2 v2 = circle2.velocity;

        glm::vec2 relativeVelocity = v1 - v2;

        // Position correction, as distances each ball moves apart along n.
        // Normally the overlap is split by mass (the lighter ball moves more)
        float overlap = -offset; // > 0 when overlapping
        float totalMassInv = 1 / (circle1.mass + circle2.mass);
        float circle1Moves = overlap * circle2.mass * totalMassInv;
        float circle2Moves = overlap * circle1.mass * totalMassInv;

        // Shock propagation: if the lower ball is supported (on the floor, or resting on supported
        // balls through steep contacts), it counts as heavier the more vertical the contact is,
        // so the upper ball takes more of the correction. y points down: the lower ball has the larger y
        bool circle1IsUpper = circle1.position.y < circle2.position.y;
        Object &upper = circle1IsUpper ? obj1 : obj2;
        Object &lower = circle1IsUpper ? obj2 : obj1;
        float verticality = glm::abs(n.y); // 1 = stacked straight on top, 0 = side by side

        if (lower.fixedLevel != 0 && verticality > 0.5f) {
            // Touching (within the margin) is enough to pass support upwards
            if (upper.fixedLevel == 0) upper.fixedLevel = lower.fixedLevel + 1;

            // 0 at 60 degrees from vertical, 1 at 30 degrees, smooth in between
            float w = glm::smoothstep(0.5f, 0.87f, verticality);
            // References act like pointers here: they alias circle1Moves / circle2Moves
            float &lowerMoves = circle1IsUpper ? circle2Moves : circle1Moves;
            float &upperMoves = circle1IsUpper ? circle1Moves : circle2Moves;
            lowerMoves *= 1 - w;            // w = 1: lower stays put
            upperMoves = overlap - lowerMoves; // the upper ball takes the rest, so the whole overlap is resolved
        }

        // Only touching within the margin: support was passed on, nothing to correct
        if (distanceSquared > maxDistanceSquared) return;

        circle1.position -= n * circle1Moves;
        circle2.position += n * circle2Moves;

        float projection = glm::dot(relativeVelocity, n);
        if (projection < 0) return;
        // glm::vec2 v1n = n * glm::dot(v1, n);
        // glm::vec2 v2n = -n * glm::dot(v2, -n);

        float restitution = e;
        float restThreshold = 3 * g * deltaTime;
        if (projection < restThreshold) restitution = 0;

        float impulse = (1.f + restitution) * projection / (1/circle1.mass + 1/circle2.mass);

        // glm::vec2 newV1n = v1n * (circle1.mass - circle2.mass) / (circle1.mass + circle2.mass) 
        //                 + v2n * (2.f * circle2.mass) / (circle1.mass + circle2.mass);

        // glm::vec2 newV2n = v1n * (2.f * circle1.mass) / (circle1.mass + circle2.mass)
        //                 + v2n * (circle2.mass - circle1.mass) / (circle1.mass + circle2.mass);

        circle1.velocity -= (impulse / circle1.mass) * n;
        circle2.velocity += (impulse / circle2.mass) * n;
    }
}

void collideCell(int x, int y, const Grid &grid, float deltaTime) {
    int gridIndex = getGridIndexFromGridPos({x, y});
    const GridCell &cell = grid.cells[gridIndex];
    if (cell.size() == 0) return;

    if (y < gridCellsPerColumn - 1) {
        int gridIndexBottom = getGridIndexFromGridPos({x, y + 1});
        const GridCell &bottom = grid.cells[gridIndexBottom];
        for (Object *obj2 : bottom) {
            for (Object *obj1 : cell) {
                collidePair(*obj1, *obj2, deltaTime);
            }
        }
    }
    if (x < gridCellsPerRow - 1 && y < gridCellsPerColumn - 1) {
        int gridIndexBottomRight = getGridIndexFromGridPos({x + 1, y + 1});
        const GridCell &bottomRight = grid.cells[gridIndexBottomRight];
        for (Object *obj2 : bottomRight) {
            for (Object *obj1 : cell) {
                collidePair(*obj1, *obj2, deltaTime);
            }
        }
    }
    if (x < gridCellsPerRow - 1) {
        int gridIndexRight = getGridIndexFromGridPos({x + 1, y});
        const GridCell &right = grid.cells[gridIndexRight];
        for (Object *obj2 : right) {
            for (Object *obj1 : cell) {
                collidePair(*obj1, *obj2, deltaTime);
            }
        }
    }

    if (x > 0 && y < gridCellsPerColumn - 1) {
        int gridIndexBottomLeft = getGridIndexFromGridPos({x - 1, y + 1});
        const GridCell &bottomLeft = grid.cells[gridIndexBottomLeft];
        for (Object *obj2 : bottomLeft) {
            for (Object *obj1 : cell) {
                collidePair(*obj1, *obj2, deltaTime);
            }
        }
    }

    for (int i = 0; i < cell.size(); i++) {
        for (int j = i + 1; j < cell.size(); j++) {
            Object *obj1 = cell[i];
            Object *obj2 = cell[j];
            collidePair(*obj1, *obj2, deltaTime);
        }
    }
}

void collideCells(const Grid &grid, float deltaTime) {
    // for (int y = gridCellsPerColumn - 1; y >= 0; y--) {
    //     // left wall
    //     collideCell(0, y, grid, deltaTime, pin);
    //     // right wall
    //     collideCell(gridCellsPerRow - 1, y, grid, deltaTime, pin);
    // }
    for (int y = gridCellsPerColumn - 1; y >= 0; y--) {
        for (int x = 0; x < gridCellsPerRow; x++) {
            collideCell(x, y, grid, deltaTime);
        }
    }
}

void collideLarge(const Grid &grid, float deltaTime) {
    for (int i = 0; i < grid.large.size(); i++) {
        Object *obj1 = grid.large[i];
        if (obj1->type == CIRCLE) {
            Circle &circle = *(Circle*) obj1;
            glm::vec2 topLeft = circle.position - circle.radius - cellLength / 2;
            glm::ivec2 topLeftGrid = glm::clamp(glm::ivec2(topLeft / cellLength), {0, 0}, {gridCellsPerRow - 1, gridCellsPerColumn - 1});
            glm::vec2 bottomRight = circle.position + circle.radius + cellLength / 2;
            glm::ivec2 bottomRightGrid = glm::clamp(glm::ivec2(bottomRight / cellLength), {0, 0}, {gridCellsPerRow - 1, gridCellsPerColumn - 1});

            for (int x = topLeftGrid.x; x <= bottomRightGrid.x; x++) {
                for (int y = topLeftGrid.y; y <= bottomRightGrid.y; y++) {
                    int cellIndex = getGridIndexFromGridPos({x, y});
                    const GridCell &cell = grid.cells[cellIndex];
                    for (Object *obj2 : cell) {
                        collidePair(*obj1, *obj2, deltaTime);
                    }
                }
            }
        }
        for (int j = i + 1; j < grid.large.size(); j++) {
            Object *obj2 = grid.large[j];
            collidePair(*obj1, *obj2, deltaTime);
        }

    }
}

void collideObjectWithWall(Object &object, float deltaTime, bool pin = false) {
    if (object.type == CIRCLE) {
        Circle &circle = *(Circle*) &object;

        // left
        if (circle.position.x - circle.radius < 0) {
            float offset = circle.position.x - circle.radius;
            if (offset > -wallSnapDistance) offset = 0;
            circle.position.x = circle.radius - offset;
            if (circle.velocity.x < 0)
                circle.velocity.x *= -e;
        }

        // right
        if (circle.position.x + circle.radius > viewportWidth) {
            float offset = circle.position.x + circle.radius - viewportWidth;
            if (offset < wallSnapDistance) offset = 0;
            circle.position.x = viewportWidth - circle.radius - offset;
            if (circle.velocity.x > 0)
                circle.velocity.x *= -e;
        }

        // top
        if (circle.position.y - circle.radius < 0) {
            float offset = circle.position.y - circle.radius;
            if (offset > -wallSnapDistance) offset = 0;
            circle.position.y = circle.radius - offset;
            if (circle.velocity.y < 0)
                circle.velocity.y *= -e;
        }

        // bottom
        if (circle.position.y + circle.radius > viewportHeight) {
            float offset = circle.position.y + circle.radius - viewportHeight;
            if (circle.velocity.y < 2 * g * deltaTime) {
                offset = 0;
                // circle.velocity.y = 0;
                float friction = 0.01 * g * deltaTime;
                if (circle.velocity.x > friction)
                    circle.velocity.x -= friction;
                else if (circle.velocity.x < -friction)
                    circle.velocity.x += friction;
                else circle.velocity.x = 0;
            }
            else if (circle.velocity.y > 0) {
                circle.velocity.y *= -e;
            }

            circle.position.y = viewportHeight - circle.radius - offset;
        }
        if (pin && circle.position.y + circle.radius > viewportHeight - 0.001) {
            circle.fixedLevel = 1;
        }

    }
}

void collideWalls(const Grid &grid, float deltaTime) {
    for (int x = 0; x < gridCellsPerRow; x++) {
        int indexTop = getGridIndexFromGridPos({x, 0});
        int indexBottom = getGridIndexFromGridPos({x, gridCellsPerColumn - 1});

        for (Object *object : grid.cells[indexTop]) {
            collideObjectWithWall(*object, deltaTime);
        }
        for (Object *object : grid.cells[indexBottom]) {
            collideObjectWithWall(*object, deltaTime);
        }
    }

    for (int y = 0; y < gridCellsPerColumn; y++) {
        int indexLeft = getGridIndexFromGridPos({0, y});
        int indexRight = getGridIndexFromGridPos({gridCellsPerRow - 1, y});

        for (Object *object : grid.cells[indexLeft]) {
            collideObjectWithWall(*object, deltaTime);
        }

        for (Object *object : grid.cells[indexRight]) {
            collideObjectWithWall(*object, deltaTime);
        }
    }

    for (Object *object : grid.large) {
        collideObjectWithWall(*object, deltaTime);
    }
}

void collide(Grid &grid, const std::vector<Object*> &objects, float deltaTime) {
    for (int c = 0; c < collisionIterations - 1; c++) {
        collideCells(grid, deltaTime);
        collideLarge(grid, deltaTime);
        collideWalls(grid, deltaTime);
        build_grid(grid, objects, false);
    }

    // std::stack<Object*> stack;

    // for (int x = 0; x < gridCellsPerRow; x++) {
    //     int index = getGridIndexFromGridPos({x, gridCellsPerColumn - 1});

    //     const GridCell &cell = grid.cells[index];

    //     for (Object *object : cell) {
    //         collideObjectWithWall(*object, deltaTime, true);
    //         // bool collided = object->fixedLevel == 1;

    //         // if (collided) stack.push(object);
    //     }
    // }

    // for (Object *object : grid.large) {
    //     collideObjectWithWall(*object, deltaTime, true);
    // }

    collideCells(grid, deltaTime);
    collideLarge(grid, deltaTime);
    collideWalls(grid, deltaTime);

    
}
