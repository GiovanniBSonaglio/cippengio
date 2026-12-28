#include <string>
#include <memory>

#include "cippengio/primitives.h"
#include "cippengio/canvas/canvasEngine.h"

namespace cippengio {

bool CanvasEngine::initDisplay(std::string &error) {
    if (sdl_window || sdl_renderer) {
        error = "Display already initialized.";
        return false;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(display_name.c_str(), display_width, display_height, 0, &window, &renderer)) {
        error = std::string("Creating renderer failed: ") + SDL_GetError();
        return false;
    }
    
    sdl_window.reset(window);
    sdl_renderer.reset(renderer);
    return true;
}

void CanvasEngine::prepareRenderer() {
    if(!isInitialized())
        return;

    SDL_SetRenderDrawColor(sdl_renderer.get(), display_bg_color.r, display_bg_color.g, display_bg_color.b, display_bg_color.a);
    SDL_RenderClear(sdl_renderer.get());
}

void CanvasEngine::swapPresentBuffer() {
    if(!isInitialized())
        return;

    SDL_RenderPresent(sdl_renderer.get());
}

bool CanvasEngine::renderCanvas() {
    for (const auto& [nodeId, node] : rootNodes) {
        if (!renderNode(node)) {
            return false;
        }
    }
    return true;
}

bool CanvasEngine::renderNode(Node* node) {
    // Render the current node (if it's a DrawableNode)
    DrawableNode* drawableNode = dynamic_cast<DrawableNode*>(node);
    if (drawableNode) {
        // TODO: Implement the actual drawing logic for the DrawableNode here.
        // Start with shape2D and sprite2D to test
        // drawableNode->_draw();
    }

    // Recursively render child nodes
    for (const auto& child : node->getChildren()) {
        renderNode(child.get());
    }

    return true;
}

}