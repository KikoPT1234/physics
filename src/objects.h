#pragma once

#include "raylib.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "definitions.h"

class Object;

extern bool isObjectSelected;
extern Object *selectedObject;

enum ObjectType {
    CIRCLE
};

class Object {
    public:
        Color color = BLACK;
        glm::vec2 position;
        glm::vec2 velocity;
        int fixedLevel = 0;

        float mass;

        int gridIndex;
        ObjectType type;

        void tick(float deltaTime) {
            if (!isObjectSelected || selectedObject != this)
                velocity.y += g * deltaTime;
            position += velocity * deltaTime;
            fixedLevel = 0;
        }

        virtual void draw() = 0;
};

class Circle : public Object {
    public:
        float radius;

        Circle() {
            type = CIRCLE;
        }

        void draw() {
            float x = position.x * unitLength;
            float y = position.y * unitLength;
            DrawCircle(x, y, radius * unitLength, color);

            if (isObjectSelected && selectedObject == this) {
                int fontSize = 10;
                std::string massString = std::to_string((int) mass) + "kg";
                int textWidth = MeasureText(massString.c_str(), fontSize);
                DrawText(massString.c_str(), x - textWidth / 2, y - fontSize / 2, 4, WHITE);
            }
        }
};
