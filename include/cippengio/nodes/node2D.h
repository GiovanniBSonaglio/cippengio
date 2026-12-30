#pragma once

#include <math.h>

#include "cippengio/primitives.h"
#include "cippengio/nodes/node.h"
#include "cippengio/canvas/drawableNode.h"
#include "cippengio/canvas/transform2D.h"

namespace cippengio {

class Node2D : public DrawableNode {
public:
    Node2D() = default;
    explicit Node2D(Vec2 pos) : position(pos) {}
    Node2D(const Node2D&) = delete;
    Node2D& operator=(const Node2D&) = delete;

    Vec2 position{0, 0};
    float rotation = 0.0f; // in radian
    Vec2 scale{1.0f, 1.0f};

    Transform2D getGlobalTransform() const {
        Transform2D global = getTransform();

        // Loop ancestors
        for(const auto &ancestor : getAncestors()) {
            if (const auto* ancestor2D = dynamic_cast<const Node2D*>(ancestor)) {
                global = ancestor2D->getTransform() * global;
            }
        }
        return global;
    }

    Vec2 globalPosition() const {
        const SDL_FPoint origin = getGlobalTransform().origin;
        return {origin.x, origin.y};
    }

    // Maps this node's local coordinates into its parent's coordinates
    Transform2D getTransform() const {
        return Transform2D::fromPositionRotation({position.x, position.y}, rotation, {scale.x, scale.y});
    }

    void setScale(Vec2 scale) { this->scale = scale; }
    void setPosition(Vec2 position) { this->position = position; }
    float getRotationDeg() { return rotation * 180 / M_PI; }
    void setRotationDeg(float degRotation ) { rotation = degRotation * M_PI / 180; }
}; // class Node2D

} // namespace cippengio