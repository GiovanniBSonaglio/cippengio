#pragma once

#include <variant>
#include <vector>
#include <optional>

#include "cippengio/nodes/node.h"
#include "cippengio/canvas/texture2D.h"
#include "cippengio/primitives.h"

namespace cippengio {

struct RenderRect {
    SDL_FRect bounds;
    SDL_FColor color;
};

struct RenderCircle {
    SDL_FPoint center;
    float radius;
    SDL_FColor color;
};

struct RenderLine {
    SDL_FPoint from;
    SDL_FPoint to;
    SDL_FColor color;
};

struct RenderSprite {
    Texture2D* texture;
    SDL_FRect destination;
    SDL_FRect uv{0.0f, 0.0f, 1.0f, 1.0f};
    SDL_FColor tint{1.0f, 1.0f, 1.0f, 1.0f};
};

using DrawCommand = std::variant<RenderRect, RenderCircle, RenderLine, RenderSprite>;
using DrawList = std::vector<DrawCommand>;

class DrawableNode : public Node {
public:
    DrawableNode() = default;
    DrawableNode(const DrawableNode&) = delete;
    DrawableNode& operator=(const DrawableNode&) = delete;

    void queueRedraw() {
        redraw_pending = true;
    }

    const DrawList& getDrawList() {
        if (redraw_pending) {
            cached_draw_list = recordDrawList();
            redraw_pending = false;
        }
        return cached_draw_list;
    }

protected:
    virtual void _draw() {}

    void drawRect(SDL_FRect bounds, SDL_FColor color) {
        recordDrawCmd(RenderRect{bounds, color});
    }

    void drawLine(SDL_FPoint from, SDL_FPoint to, SDL_FColor color) {
        recordDrawCmd(RenderLine{from, to, color});
    }

    void drawCircle(SDL_FPoint centre, float radius, SDL_FColor color) {
        recordDrawCmd(RenderCircle{centre, radius, color});
    }

    void drawSprite(Texture2D* texture, SDL_FRect destination,
                     SDL_FRect uv = {0.0f, 0.0f, 1.0f, 1.0f},
                     SDL_FColor tint = {1.0f, 1.0f, 1.0f, 1.0f}) {
        recordDrawCmd(RenderSprite{texture, destination, uv, tint});
    }

private:
    bool redraw_pending = true;
    std::optional<DrawList> draw_list;
    DrawList cached_draw_list;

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

    void recordDrawCmd(DrawCommand command) {
        if (!draw_list) {
            throw std::logic_error("Drawing commands must be recorded inside _draw()");
        }
        draw_list->push_back(std::move(command));
    }

}; // class DrawableNode

} // namespace cippengio