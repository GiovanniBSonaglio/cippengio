#pragma once

#include "cippengio/primitives.h"
#include "cippengio/canvas/primitive2D.h"

namespace cippengio {

class CirclePrimitive2D : public Primitive2D {
public:
    CirclePrimitive2D(Vec2 pos, float r, SDL_FColor color)
        : Primitive2D(pos, color), radius(r) {}

    void setRadius(float r) { radius = r; queueRedraw(); }
    
private:
    float radius;

    void _draw() override {
        SDL_FPoint center = {position.x - radius/2, position.y - radius/2};
        drawCircle(center, radius, getColor());
    }
}; // class CirclePrimitive2D

} // namespace cippengio