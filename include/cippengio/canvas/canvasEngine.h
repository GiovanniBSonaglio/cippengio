#pragma once

#include <cstdint>
#include <string>
#include <memory>
#include <unordered_map>

#include "cippengio/primitives.h"
#include "cippengio/canvas/transform2D.h"
#include "cippengio/canvas/drawableNode.h"

namespace cippengio {

struct ExecuteCommand {
    SDL_Renderer* renderer;
    Transform2D viewportFromLocal;

    bool operator()(const FillRect& command) const {
        return submitQuad(command.bounds, nullptr, {}, command.color);
    }

    bool operator()(const DrawLine& command) const {
        const SDL_FPoint from = viewportFromLocal.applyToPoint(command.from);
        const SDL_FPoint to = viewportFromLocal.applyToPoint(command.to);
        const SDL_FColor color = command.color;
        return SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a)
            && SDL_RenderLine(renderer, from.x, from.y, to.x, to.y);
    }

    bool operator()(const DrawSprite& command) const {
        if (command.texture == nullptr) {
            return SDL_SetError("A sprite requires a texture");
        }
        return submitQuad(command.destination, command.texture, command.uv, command.tint);
    }

private:
    bool submitQuad(SDL_FRect rect, SDL_Texture* texture,
                    SDL_FRect uv, SDL_FColor color) const {
        const float right = rect.x + rect.w;
        const float bottom = rect.y + rect.h;
        const float uRight = uv.x + uv.w;
        const float vBottom = uv.y + uv.h;

        const SDL_Vertex vertices[] = {
            {viewportFromLocal.applyToPoint({rect.x, rect.y}), color, {uv.x, uv.y}},
            {viewportFromLocal.applyToPoint({right,  rect.y}), color, {uRight, uv.y}},
            {viewportFromLocal.applyToPoint({right,  bottom}), color, {uRight, vBottom}},
            {viewportFromLocal.applyToPoint({rect.x, bottom}), color, {uv.x, vBottom}},
        };
        constexpr int indices[] = {0, 1, 2, 0, 2, 3};

        return SDL_RenderGeometry(renderer, texture, vertices, 4, indices, 6);
    }
};

enum class StretchAspect {
    Ignore,     // fill the window, distorting the image
    Keep,       // keep ratio, add black bars
    KeepWidth,  // keep the width
    KeepHeight, // keep the height
    Expand,     // keep the ratio but show more where it has room
};

enum class StretchScaleMode {
    Fractional, // fills as much of the window as possible
    Integer,    // whole multiples only: every game pixel stays the same size
};

class CanvasEngine {
public:

CanvasEngine() = default;
CanvasEngine(const CanvasEngine &) = delete; // Deleting copy constructor
CanvasEngine& operator=(const CanvasEngine&) = delete; // Deleting copy assignment

bool initDisplay(std::string &error, SDL_ScaleMode defaultTextureScaleMode);

bool isInitialized() const {
    return sdl_window != nullptr && sdl_renderer != nullptr;
}

uint16_t getDisplayWidth() const {
    return display_width;
}

bool setDisplayWidth(uint16_t width, std::string& error) {
    error.clear();
    if (isInitialized() && !SDL_SetWindowSize(sdl_window.get(), width, display_height)) {
        error = std::string("Setting window width failed: ") + SDL_GetError();
        return false;
    }
    display_width = width;
    return true;
}

uint16_t getDisplayHeight() const {
    return display_height;
}

bool setDisplayHeight(uint16_t height, std::string& error) {
    error.clear();
    if (isInitialized() && !SDL_SetWindowSize(sdl_window.get(), display_width, height)) {
        error = std::string("Setting window height failed: ") + SDL_GetError();
        return false;
    }
    display_height = height;
    return true;
}

const std::string& getDisplayName() const {
    return display_name;
}

bool setDisplayName(const std::string& name, std::string& error) {
    error.clear();
    if (isInitialized() && !SDL_SetWindowTitle(sdl_window.get(), name.c_str())) {
        error = std::string("Setting window title failed: ") + SDL_GetError();
        return false;
    }
    display_name = name;
    return true;
}

SDL_FColor getDisplayBgColor() const {
    return display_bg_color;
}

void setDisplayBgColor(SDL_FColor color) {
    display_bg_color = color;
}

bool setViewportSize(int width, int height, std::string& error) {
    if (width <= 0 || height <= 0) {
        error = "Viewport size must be positive.";
        return false;
    }
    viewport_width = width;
    viewport_height = height;
    return applyStretch(error);
}

bool setStretchAspect(StretchAspect aspect, std::string& error) {
    stretch_aspect = aspect;
    return applyStretch(error);
}

bool setStretchScaleMode(StretchScaleMode mode, std::string& error) {
    stretch_scale_mode = mode;
    return applyStretch(error);
}

int getVisibleWidth() const { return visible_width; }
int getVisibleHeight() const { return visible_height; }

void handleEvent(SDL_Event& event);

void addRootNode(NodeId nodeId, Node* node) {
    if(rootNodes.find(nodeId) != rootNodes.end())
        return;

    node->nodeId = nodeId;
    rootNodes.emplace(nodeId, node);
}

void removeRootNode(NodeId nodeId) {
    rootNodes.erase(nodeId);
}

bool renderCanvas();

private:
using WindowPtr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
using RendererPtr = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;

WindowPtr sdl_window{nullptr, SDL_DestroyWindow};
RendererPtr sdl_renderer{nullptr, SDL_DestroyRenderer};

std::string display_name = "SDL3 Demo";
SDL_FColor display_bg_color = BLACK_COLOR;

// Starting window size
uint16_t display_width = 800;
uint16_t display_height = 600;

// Game own resolution
int viewport_width = 800;
int viewport_height = 600;

// Area the game can "see"
int visible_width = 800;
int visible_height = 600;

StretchAspect stretch_aspect = StretchAspect::Keep;
StretchScaleMode stretch_scale_mode = StretchScaleMode::Fractional;

std::unordered_map<NodeId, Node*> rootNodes;

bool applyStretch(std::string& error);
void prepareRenderer();
void swapPresentBuffer();

bool renderNode(Node* node, const Transform2D& viewportFromParent);
bool executeDrawList(const DrawList& commands, const Transform2D& viewportFromLocal);

}; // class display

} // namespace cippengio