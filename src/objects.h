#pragma once

#include "raylib.h"
#include "rlgl.h"
#include <cmath>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "definitions.h"

class Object;

// Same geometry as raylib's DrawCircle (36 segments, emitted as 18 quads), but with the unit circle
// computed once instead of 108 sinf/cosf calls per circle, which are slow in the Windows C runtime
inline void drawCircleFast(float x, float y, float radius, Color color) {
    const int segments = 36;
    static const auto unitCircle = [] {
        std::vector<glm::vec2> points(segments + 1);
        for (int i = 0; i <= segments; i++) {
            float angle = twoPi * i / segments;
            points[i] = {std::cos(angle), std::sin(angle)};
        }
        return points;
    }();

    Texture2D texture = GetShapesTexture();
    Rectangle rect = GetShapesTextureRectangle();
    float u0 = rect.x / texture.width, u1 = (rect.x + rect.width) / texture.width;
    float v0 = rect.y / texture.height, v1 = (rect.y + rect.height) / texture.height;

    rlSetTexture(texture.id);
    rlBegin(RL_QUADS);
        for (int i = 0; i < segments; i += 2) {
            const glm::vec2 &p0 = unitCircle[i], &p1 = unitCircle[i + 1], &p2 = unitCircle[i + 2];
            rlColor4ub(color.r, color.g, color.b, color.a);
            rlTexCoord2f(u0, v0); rlVertex2f(x, y);
            rlTexCoord2f(u1, v0); rlVertex2f(x + p2.x * radius, y + p2.y * radius);
            rlTexCoord2f(u1, v1); rlVertex2f(x + p1.x * radius, y + p1.y * radius);
            rlTexCoord2f(u0, v1); rlVertex2f(x + p0.x * radius, y + p0.y * radius);
        }
    rlEnd();
    rlSetTexture(0);
}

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
            // DrawCircle took int coordinates, so truncate the same way
            drawCircleFast((int) x, (int) y, radius * unitLength, color);

            if (isObjectSelected && selectedObject == this) {
                int fontSize = 10;
                std::string massString = std::to_string((int) mass) + "kg";
                int textWidth = MeasureText(massString.c_str(), fontSize);
                DrawText(massString.c_str(), x - textWidth / 2, y - fontSize / 2, 4, WHITE);
            }
        }
};
