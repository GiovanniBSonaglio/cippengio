#pragma once

#include <math.h>

#include "node.h"
#include "cippengio/canvas/drawableNode.h"
#include "cippengio/primitives.h"

namespace cippengio {

class Node2D : public DrawableNode {
public:
    Node2D() = default;
    Node2D(const Node2D&) = delete;
    Node2D& operator=(const Node2D&) = delete;

    Vec2 position{0, 0};
    float rotation = 0.0f; // in radian

    Vec2 globalPosition() const {
        // dynamic_cast + if will make sure the parent has globalPosition()
        const auto* parentNode = dynamic_cast<const Node2D*>(getParent());
        if (!parentNode) {
            return position;
        }

        const Vec2 parentPos = parentNode->globalPosition();
        return {parentPos.x + position.x, parentPos.y + position.y};
    }

    float getRotationDeg() { return rotation * 180 / M_PI; }
    void setPosition(Vec2 position) { position = position; queueRedraw(); }
    void setRotationDeg(float degRotation ) { rotation = degRotation * M_PI / 180; queueRedraw(); }
}; // class Node2D

} // namespace cippengio