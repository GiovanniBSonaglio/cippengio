#pragma once

#include "cippengio/primitives.h"
#include "cippengio/canvas/primitive2D.h"

namespace cippengio {

class RectanglePrimitive2D : public Primitive2D {
public:
    RectanglePrimitive2D(Vec2 pos, float w, float h, SDL_FColor color)
        : Primitive2D(pos, color), width(w), height(h), filled(filled) {}

    void setSize(float w, float h) { width = w; height = h; queueRedraw(); }
    
private:
    float width;
    float height;
    bool filled;

    void _draw() override {
        SDL_FRect frect = {-width / 2, -height / 2, width, height};
        drawRect(frect, getColor());
    }
}; // class RectanglePrimitive2D

} // namespace cippengio