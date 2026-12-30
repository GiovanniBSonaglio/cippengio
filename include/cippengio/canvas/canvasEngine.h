#pragma once

#include <unordered_map>
#include <string>
#include <memory>
#include <cmath>

#include "cippengio/primitives.h"
#include "cippengio/canvas/transform2D.h"
#include "cippengio/canvas/texture2D.h"
#include "cippengio/canvas/drawableNode.h"

namespace cippengio {

struct ExecuteCommand {
    SDL_Renderer* renderer;
    Transform2D viewportFromLocal;

    bool operator()(const RenderRect& command) const {
        return submitQuad(command.bounds, nullptr, {}, command.color);
    }

    bool operator()(const RenderLine& command) const {
        const SDL_FPoint from = viewportFromLocal.applyToPoint(command.from);
        const SDL_FPoint to = viewportFromLocal.applyToPoint(command.to);
        const SDL_FColor color = command.color;
        return SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a)
            && SDL_RenderLine(renderer, from.x, from.y, to.x, to.y);
    }

    bool operator()(const RenderSprite& command) const {
        if (command.texture == nullptr) {
            return SDL_SetError("A sprite requires a texture");
        }
        return submitQuad(command.destination, command.texture->get(), command.uv, command.tint);
    }    

    bool operator()(const RenderCircle& command) const {
        constexpr int kSegments = 64;
        SDL_Vertex vertices[kSegments + 1];
        int indices[kSegments * 3];

        // Vertex 0 is the center; vertices 1..kSegments go around the edge
        vertices[0] = {viewportFromLocal.applyToPoint(command.center), command.color, {0.0f, 0.0f}};
        for (int i = 0; i < kSegments; ++i) {
            const float angle = 2.0f * SDL_PI_F * i / kSegments;
            const SDL_FPoint edge = {command.center.x + command.radius * std::cos(angle),
                                     command.center.y + command.radius * std::sin(angle)};
            vertices[i + 1] = {viewportFromLocal.applyToPoint(edge), command.color, {0.0f, 0.0f}};

            // One triangle: the center, this edge point and the next one (wrapping to the first)
            indices[i * 3 + 0] = 0;
            indices[i * 3 + 1] = i + 1;
            indices[i * 3 + 2] = (i + 1) % kSegments + 1;
        }
        return SDL_RenderGeometry(renderer, nullptr, vertices, kSegments + 1, indices, kSegments * 3);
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
        constexpr int indices[6] = {
            0, 1, 2, // First triangle (Top-Left -> Top-Right -> Bottom-Right)
            2, 3, 0  // Second triangle (Bottom-Right -> Bottom-Left -> Top-Left)
        };

        return SDL_RenderGeometry(renderer, texture, vertices, 4, indices, 6);
    }

    bool submitCircle(SDL_FPoint centre, float radius, SDL_FColor color) const {
        if (radius <= 0.0f) return false;

        const int max_segments = 256;
        int segments = (int)(radius * 1.5f);
        if (segments < 16) segments = 16;
        if (segments > max_segments) segments = max_segments;

        SDL_Vertex vertices[257]; // 1 center + max_segments perimeter vertices
        int indices[256 * 3];

        vertices[0] = (SDL_Vertex){ { centre.x, centre.y }, color, { 0.0f, 0.0f } };

        const float step = (2.0f * SDL_PI_F) / (float)segments;
        for (int i = 0; i < segments; ++i) {
            float theta = i * step;
            vertices[i + 1] = (SDL_Vertex){
                { centre.x + radius * SDL_cosf(theta), centre.y + radius * SDL_sinf(theta) },
                color,
                { 0.0f, 0.0f }
            };

            int idx = i * 3;
            indices[idx]     = 0;
            indices[idx + 1] = i + 1;
            indices[idx + 2] = (i + 1) % segments + 1;
        }

        return SDL_RenderGeometry(renderer, nullptr, vertices, segments + 1, indices, segments * 3);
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

    CanvasEngine(const char* assets_path = nullptr) {
        const char* base = assets_path ? assets_path : SDL_GetBasePath();
        assets_root_path = std::string(base ? base : "") + "assets/";
    }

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

    Texture2D* loadTexture(const std::string& path, std::optional<SDL_Color> colorKey, std::string& error);

    bool renderCanvas(std::unordered_map<NodeId, Node*>& rootNodes);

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

    std::string assets_root_path;
    // Textures will live inside the engine to be reused, if needed. This way, we only load once
    std::unordered_map<std::string, std::unique_ptr<Texture2D>> textures_hash_map;

    bool applyStretch(std::string& error);
    void prepareRenderer();
    void swapPresentBuffer();

    bool renderNode(Node* node, const Transform2D& viewportFromParent);
    bool executeDrawList(const DrawList& commands, const Transform2D& viewportFromLocal);

}; // class display

} // namespace cippengio