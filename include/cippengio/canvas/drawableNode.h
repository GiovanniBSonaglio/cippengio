#pragma once

#include <variant>
#include <vector>
#include <optional>

#include "cippengio/nodes/node.h"
#include "cippengio/primitives.h"

namespace cippengio {

struct FillRect {
    SDL_FRect bounds;
    SDL_FColor color;
};

struct DrawLine {
    SDL_FPoint from;
    SDL_FPoint to;
    SDL_FColor color;
};

struct DrawSprite {
    SDL_Texture* texture;
    SDL_FRect destination;
    SDL_FRect uv{0.0f, 0.0f, 1.0f, 1.0f};
    SDL_FColor tint{1.0f, 1.0f, 1.0f, 1.0f};
};

using DrawCommand = std::variant<FillRect, DrawLine, DrawSprite>;
using DrawList = std::vector<DrawCommand>;

class DrawableNode : public Node {
public:
    DrawableNode() = default;
    DrawableNode(const DrawableNode&) = delete;
    DrawableNode& operator=(const DrawableNode&) = delete;

    DrawList recordDrawList() {
        draw_list.emplace();
        try {
            _draw();
        } catch (...) {
            draw_list.reset();
            throw;
        }
        DrawList commands = std::move(*draw_list);
        draw_list.reset();
        return commands;
    }

protected:
    virtual void _draw() {}

    void drawRect(SDL_FRect bounds, SDL_FColor color) {
        recordDrawCmd(FillRect{bounds, color});
    }

    void drawLine(SDL_FPoint from, SDL_FPoint to, SDL_FColor color) {
        recordDrawCmd(DrawLine{from, to, color});
    }

    void drawSprite(SDL_Texture* texture, SDL_FRect destination,
                     SDL_FRect uv = {0.0f, 0.0f, 1.0f, 1.0f},
                     SDL_FColor tint = {1.0f, 1.0f, 1.0f, 1.0f}) {
        recordDrawCmd(DrawSprite{texture, destination, uv, tint});
    }

private:
    std::optional<DrawList> draw_list;

    void recordDrawCmd(DrawCommand command) {
        if (!draw_list) {
            throw std::logic_error("Drawing commands must be recorded inside _draw()");
        }
        draw_list->push_back(std::move(command));
    }

}; // class Node2D

} // namespace cippengio