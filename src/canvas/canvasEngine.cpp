#include <string>
#include <memory>

#include "cippengio/primitives.h"
#include "cippengio/nodes/node2D.h"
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

    SDL_SetRenderDrawColorFloat(sdl_renderer.get(), display_bg_color.r, display_bg_color.g, display_bg_color.b, display_bg_color.a);
    SDL_RenderClear(sdl_renderer.get());
}

void CanvasEngine::swapPresentBuffer() {
    if(!isInitialized())
        return;

    SDL_RenderPresent(sdl_renderer.get());
}

bool CanvasEngine::renderCanvas() {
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