#pragma once

#include <cmath>
#include <unordered_map>

#include <SDL3/SDL.h>

#include "cippengio/nodes/node.h"
#include "cippengio/canvas/canvasEngine.h"

namespace cippengio {

// Owns the node tree and the timing, drives physics, updates and draws each frame
class Core {
public:
    // The engine must outlive the Core
    explicit Core(CanvasEngine& canvasEngine) : canvas(canvasEngine) {}
    virtual ~Core() = default;
    Core(const Core &) = delete; // Deleting copy constructor
    Core& operator=(const Core&) = delete; // Deleting copy assignment

    bool processFrame() {
        const Uint64 now = SDL_GetTicksNS();
        double delta = 0.0;
        
        if(last_frame_ns != 0){
            delta = std::min((now - last_frame_ns) / 1e9, 0.25);
        }
        last_frame_ns = now;

        // Physics: fixed steps, as many as the elapsed time covers (0, 1 or more)
        physics_time += delta;
        while (physics_time >= kPhysicsStep) {
            physics_time -= kPhysicsStep;
            for (const auto& [nodeId, root] : root_nodes_hash_map) {
                continue;
                // TODO: Implement the physicsProcess
                // root->physicsProcess(kPhysicsStep);
            }
            // physics.step(kPhysicsStep);
        }

        // Animations and drawing: once per drawn frame, with the real frame time
        for (const auto& [nodeId, root] : root_nodes_hash_map) {
            root->process(delta); // _process(): for animations of each node
        }
        return canvas.renderCanvas(root_nodes_hash_map); // render canvas
    }

    void addRootNode(NodeId nodeId, Node* node) {
        if(root_nodes_hash_map.find(nodeId) != root_nodes_hash_map.end())
            return;

        node->nodeId = nodeId;
        root_nodes_hash_map.emplace(nodeId, node);
    }

    void removeRootNode(NodeId nodeId) {
        root_nodes_hash_map.erase(nodeId);
    }

private:
    Uint64 last_frame_ns = 0;
    double physics_time = 0.0;
    static constexpr double kPhysicsStep = 1.0 / 60.0; //fixed at 60 FPS
    std::unordered_map<NodeId, Node*> root_nodes_hash_map;
    CanvasEngine& canvas;
    
}; // class Core

} // namespace cippengio