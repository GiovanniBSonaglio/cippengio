#pragma once

#include <SDL3/SDL.h>

constexpr SDL_FColor WHITE_COLOR{ 1.0f, 1.0f, 1.0f, 1.0f };
constexpr SDL_FColor BLACK_COLOR{ 0.0f, 0.0f, 0.0f, 1.0f };
constexpr SDL_FColor RED_COLOR{ 220 / 255.0f, 40 / 255.0f, 40 / 255.0f, 1.0f };

struct Vec2 {
    float x;
    float y;
};

struct Vec3 {
    float x;
    float y;
    float z;
};