#include <cmath>
#include <string>
#include <memory>
#include <algorithm>
#include <filesystem>

#include "cippengio/primitives.h"
#include "cippengio/nodes/node2D.h"
#include "cippengio/canvas/canvasEngine.h"

namespace cippengio {

bool CanvasEngine::initDisplay(std::string &error, SDL_ScaleMode defaultTextureScaleMode) {
    if (sdl_window || sdl_renderer) {
        error = "Display already initialized.";
        return false;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(display_name.c_str(), display_width, display_height, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        error = std::string("Creating renderer failed: ") + SDL_GetError();
        return false;
    }
    
    sdl_window.reset(window);
    sdl_renderer.reset(renderer);
    
    if (!SDL_SetDefaultTextureScaleMode(renderer, defaultTextureScaleMode)) {
        error = std::string("Setting the texture scale mode failed: ") + SDL_GetError();
        return false;
    }

    return applyStretch(error);
}

void CanvasEngine::prepareRenderer() {
    if(!isInitialized())
        return;

    // Black bars on display when stretching viewport
    SDL_SetRenderDrawColorFloat(sdl_renderer.get(), 0.0f, 0.0f, 0.0f, 1.0f);
    SDL_RenderClear(sdl_renderer.get());
    SDL_SetRenderDrawColorFloat(sdl_renderer.get(), display_bg_color.r, display_bg_color.g, display_bg_color.b, display_bg_color.a);
    SDL_RenderFillRect(sdl_renderer.get(), nullptr);
}

void CanvasEngine::swapPresentBuffer() {
    if(!isInitialized())
        return;

    SDL_RenderPresent(sdl_renderer.get());
}

bool CanvasEngine::applyStretch(std::string& error) {
    visible_width = viewport_width;
    visible_height = viewport_height;
    if (!isInitialized()) {
        error = "Display not initialized.";
        return false;
    }

    int outputWidth = 0;
    int outputHeight = 0;
    if (!SDL_GetRenderOutputSize(sdl_renderer.get(), &outputWidth, &outputHeight)) {
        error = std::string("Getting the window size failed: ") + SDL_GetError();
        return false;
    }
    if (outputWidth <= 0 || outputHeight <= 0) {
        return true; // minimized
    }

    // KeepWidth, KeepHeight and Expand show more of the game instead of adding bars
    const bool growWidth = stretch_aspect == StretchAspect::KeepHeight || stretch_aspect == StretchAspect::Expand;
    const bool growHeight = stretch_aspect == StretchAspect::KeepWidth || stretch_aspect == StretchAspect::Expand;
    SDL_RendererLogicalPresentation mode;

    if (stretch_scale_mode == StretchScaleMode::Integer) {
        // Largest whole scale at which the viewport still fits (at least 1)
        const int scale = std::max(1, std::min(outputWidth / viewport_width, outputHeight / viewport_height));

        // Fill the leftover space with more game at that same scale
        if (growWidth) {
            visible_width = std::max(viewport_width, outputWidth / scale);
        }
        if (growHeight) {
            visible_height = std::max(viewport_height, outputHeight / scale);
        }
        mode = SDL_LOGICAL_PRESENTATION_INTEGER_SCALE;
    } else {
        const float outputAspect = static_cast<float>(outputWidth) / outputHeight;
        const float viewportAspect = static_cast<float>(viewport_width) / viewport_height;
        const bool outputIsWider = outputAspect > viewportAspect;
        if (growWidth && outputIsWider) {
            visible_width = static_cast<int>(std::lround(viewport_height * outputAspect));
        }
        if (growHeight && !outputIsWider) {
            visible_height = static_cast<int>(std::lround(viewport_width / outputAspect));
        }
        mode = (stretch_aspect == StretchAspect::Ignore) ? SDL_LOGICAL_PRESENTATION_STRETCH
                                                         : SDL_LOGICAL_PRESENTATION_LETTERBOX;
    }

    if (!SDL_SetRenderLogicalPresentation(sdl_renderer.get(), visible_width, visible_height, mode)) {
        error = std::string("Setting the viewport failed: ") + SDL_GetError();
        return false;
    }
    return true;
}

void CanvasEngine::handleEvent(SDL_Event& event) {
    if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        std::string error;
        if (!applyStretch(error)) {
            SDL_Log("%s", error.c_str());
        }
    }
    if (isInitialized()) {
        SDL_ConvertEventToRenderCoordinates(sdl_renderer.get(), &event);
    }
}

// This functions normalizes the path so that the path itself can be used as an ID for the texture
// "./sprites//player.png" and "sprites/../sprites/player.png" both become "sprites/player.png"
static std::string normalizeAssetPath(const std::string& path) {
    return std::filesystem::path(path).lexically_normal().generic_string();
}

Texture2D* CanvasEngine::loadTexture(const std::string& path, std::optional<SDL_Color> colorKey, std::string& error) {
    const std::string key = normalizeAssetPath(path);
    const auto found = textures_hash_map.find(key);

    // texture already exists
    if (found != textures_hash_map.end()) {
        return found->second.get();
    }

    if (!isInitialized()) {
        error = "Display not initialized.";
        return nullptr;
    }
    std::unique_ptr<Texture2D> texture = Texture2D::load(sdl_renderer.get(), assets_root_path, key, colorKey, error);
    if (!texture) {
        return nullptr;
    }
    Texture2D* result = texture.get();
    textures_hash_map.emplace(key, std::move(texture));
    return result;
}

bool CanvasEngine::renderCanvas(std::unordered_map<NodeId, Node*>& rootNodes) {
    if(!isInitialized())
        return false;

    prepareRenderer();

    bool allNodesRendered = true;
    for (const auto& [nodeId, node] : rootNodes) {
        if (!renderNode(node, Transform2D{})) {
            allNodesRendered = false;
        }
    }

    swapPresentBuffer();
    return allNodesRendered;
}

bool CanvasEngine::renderNode(Node* node, const Transform2D& viewportFromParent) {
    bool allNodesRendered = true;

    Transform2D viewportFromLocal = viewportFromParent;
    if (const auto* node2D = dynamic_cast<const Node2D*>(node)) {
        viewportFromLocal = viewportFromParent * node2D->getTransform();
    }

    // Render the current node (if it's a DrawableNode)
    DrawableNode* drawableNode = dynamic_cast<DrawableNode*>(node);
    if (drawableNode) {
        try {
            if (!executeDrawList(drawableNode->getDrawList(), viewportFromLocal)) {
                allNodesRendered = false;
            }
        } catch (const std::exception& e) {
            SDL_Log("Drawing '%s' failed: %s", node->node_name.c_str(), e.what());
            allNodesRendered = false;
        }
    }

    // Recursively render child nodes
    for (const auto& child : node->getChildren()) {
        if (!renderNode(child.get(), viewportFromLocal)) {
            allNodesRendered = false;
        }
    }

    return allNodesRendered;
}

bool CanvasEngine::executeDrawList(const DrawList& commands, const Transform2D& viewportFromLocal) {
    const ExecuteCommand execute{sdl_renderer.get(), viewportFromLocal};
    for (const DrawCommand& command : commands) {
        if (!std::visit(execute, command)) {
            return false;
        }
    }
    return true;
}

}