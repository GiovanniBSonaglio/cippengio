#pragma once

#include "cippengio/canvas/drawableNode.h"
#include "cippengio/primitives.h"

namespace cippengio {

class Shape2D : public DrawableNode {
public:
    Shape2D(Vec2 position, float w, float h, SDL_FColor color)
        : pos(position), width(w), height(h), rect_color(color) {}

    Shape2D(const Shape2D&) = delete;
    Shape2D& operator=(const Shape2D&) = delete;

    Vec2 pos;
    float width;
    float height;
    SDL_FColor rect_color;

private:
    void _draw() override {
        SDL_FRect frect = {pos.x, pos.y, width, height};
        drawRect(frect, rect_color);
    }
}; // class Node2D

} // namespace cippengio