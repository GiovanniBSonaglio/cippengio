#pragma once

#include "cippengio/primitives.h"
#include "cippengio/nodes/node2D.h"

namespace cippengio {

class Primitive2D : public Node2D {
public:

    // void setSize(float w, float h) { width = w; height = h; queueRedraw(); }
    void setColor(SDL_FColor color) { shape_color = color; queueRedraw(); }
    SDL_FColor getColor() const { return shape_color; }

protected:
    // protected because then only subclasses can create Primitive2D
    Primitive2D(Vec2 pos, SDL_FColor color) : Node2D(pos), shape_color(color) {}

    // Every primitive must implement how it draws itself.
    void _draw() override = 0;

private:
    SDL_FColor shape_color;
}; // class Primitive2D

} // namespace cippengio