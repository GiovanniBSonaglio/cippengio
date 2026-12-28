#pragma once

#include "cippengio/nodes/node2D.h"
#include "cippengio/primitives.h"

namespace cippengio {

class Shape2D : public Node2D {
public:
    Shape2D(Vec2 pos, float w, float h, SDL_FColor color)
        : width(w), height(h), rect_color(color) {
            position = pos;
        }

    Shape2D(const Shape2D&) = delete;
    Shape2D& operator=(const Shape2D&) = delete;

    void setSize(float w, float h) { width = w; height = h; queueRedraw(); }
    void setColor(SDL_FColor color) { rect_color = color; queueRedraw(); }
    
private:
    float width;
    float height;
    SDL_FColor rect_color;

    void _draw() override {
        SDL_FRect frect = {-width / 2, -height / 2, width, height};
        drawRect(frect, rect_color);
    }
}; // class Node2D

} // namespace cippengio