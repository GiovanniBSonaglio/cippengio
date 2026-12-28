#pragma once

#include <cstdint>
#include <string>
#include <memory>
#include <unordered_map>
#include <utility>

#include "cippengio/primitives.h"
#include "cippengio/canvas/drawableNode.h"

namespace cippengio {

class CanvasEngine {
public:

CanvasEngine() = default;
CanvasEngine(const CanvasEngine &) = delete; // Deleting copy constructor
CanvasEngine& operator=(const CanvasEngine&) = delete; // Deleting copy assignment

bool initDisplay(std::string &error);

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

SDL_color getDisplayBgColor() const {
    return display_bg_color;
}

void setDisplayBgColor(SDL_color color) {
    display_bg_color = color;
}

void addRootNode(NodeId nodeId, Node* node) {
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

uint16_t display_width = 800;
uint16_t display_height = 600;
std::string display_name = "SDL3 Demo";
SDL_color display_bg_color = BLACK_COLOR;

std::unordered_map<NodeId, Node*> rootNodes;

void prepareRenderer();
void swapPresentBuffer();

bool renderNode(Node* node);

}; // class display

} // namespace cippengio