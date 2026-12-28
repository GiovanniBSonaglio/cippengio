#pragma once

#include <cmath>

#include <SDL3/SDL.h>

namespace cippengio {

// Maps points from one coordinate space into another
class Transform2D {
public:
    SDL_FPoint vec_x{1.0f, 0.0f}; // where the local X axis points
    SDL_FPoint vec_y{0.0f, 1.0f}; // where the local Y axis points
    SDL_FPoint origin{0.0f, 0.0f}; // where the local (0, 0) lands

    static Transform2D fromPositionRotation(SDL_FPoint position, float radians,
                                            SDL_FPoint scale = {1.0f, 1.0f}) {
        const float cos = std::cos(radians);
        const float sin = std::sin(radians);
        return {{cos * scale.x, sin * scale.x}, {-sin * scale.y, cos * scale.y}, position};
    }

    SDL_FPoint applyToPoint(SDL_FPoint p) const {
        return {origin.x + vec_x.x * p.x + vec_y.x * p.y,
                origin.y + vec_x.y * p.x + vec_y.y * p.y};
    }

    Transform2D operator*(const Transform2D& inner) const {
        return {applyToVector(inner.vec_x), applyToVector(inner.vec_y), applyToPoint(inner.origin)};
    }

private:
    SDL_FPoint applyToVector(SDL_FPoint v) const {
        return {vec_x.x * v.x + vec_y.x * v.y, vec_x.y * v.x + vec_y.y * v.y};
    }

}; // class Transform2D

} // namespace cippengio