#pragma once

#include "raylib.h"
#include "rlgl.h"
#include <cmath>
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "definitions.h"

class Object;

// Circles up to this many pixels in radius are drawn as one textured square; bigger ones as geometry
const float circleTextureMaxRadius = 64.f;

// A white disc in a 256x256 texture with mipmaps. With trilinear filtering the GPU blends between
// pre-shrunk copies, so it is only ever scaled down (radius <= 64 px is at least 2x down) and stays sharp
inline Texture2D getCircleTexture() {
    static Texture2D texture = [] {
        const int size = 256;
        Image image = GenImageColor(size, size, BLANK);
        ImageDrawCircle(&image, size / 2, size / 2, size / 2 - 1, WHITE);
        Texture2D t = LoadTextureFromImage(image);
        UnloadImage(image);
        GenTextureMipmaps(&t);
        SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
        return t;
    }();
    return texture;
}

// Small circles: one quad (4 vertices) textured with the disc and tinted with the colour.
// Large circles: same geometry as raylib's DrawCircle (36 segments, emitted as 18 quads), but with
// the unit circle computed once instead of 108 sinf/cosf calls per circle
inline void drawCircleFast(float x, float y, float radius, Color color) {
    if (radius <= circleTextureMaxRadius) {
        rlSetTexture(getCircleTexture().id);
        rlBegin(RL_QUADS);
            rlColor4ub(color.r, color.g, color.b, color.a);
            rlTexCoord2f(0, 0); rlVertex2f(x - radius, y - radius);
            rlTexCoord2f(0, 1); rlVertex2f(x - radius, y + radius);
            rlTexCoord2f(1, 1); rlVertex2f(x + radius, y + radius);
            rlTexCoord2f(1, 0); rlVertex2f(x + radius, y - radius);
        rlEnd();
        rlSetTexture(0);
        return;
    }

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
            drawCircleFast(x, y, radius * unitLength, fixedLevel == 0 ? color : BLUE);

            if (isObjectSelected && selectedObject == this) {
                int fontSize = 10;
                std::string massString = std::to_string((int) mass) + "kg";
                int textWidth = MeasureText(massString.c_str(), fontSize);
                DrawText(massString.c_str(), x - textWidth / 2, y - fontSize / 2, 4, WHITE);
            }
        }
};
