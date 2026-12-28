#pragma once

#include "cippengio/canvas/drawableNode.h"
#include "cippengio/primitives.h"

namespace cippengio {

class Shape2D : public DrawableNode {
public:
    Shape2D(Vec2 position, float w, float h, SDL_FColor color)
        : position(position), width(w), height(h), rect_color(color) {}

    Shape2D(const Shape2D&) = delete;
    Shape2D& operator=(const Shape2D&) = delete;

    void setPosition(Vec2 position) { position = position; queueRedraw(); }
    void setSize(float w, float h) { width = w; height = h; queueRedraw(); }
    void setColor(SDL_FColor color) { rect_color = color; queueRedraw(); }
    
private:
    Vec2 position;
    float width;
    float height;
    SDL_FColor rect_color;

    void _draw() override {
        SDL_FRect frect = {position.x, position.y, width, height};
        drawRect(frect, rect_color);
    }
}; // class Node2D

} // namespace cippengio