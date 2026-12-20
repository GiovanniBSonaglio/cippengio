#pragma once

#include <SDL3/SDL.h>

struct SDL_color {
    int r;
    int g;
    int b;
    int a;
};

constexpr SDL_color WHITE_COLOR{ 255, 255, 255, 255 };
constexpr SDL_color BLACK_COLOR{ 0, 0, 0, 255 };
constexpr SDL_color RED_COLOR{ 220, 40, 40, 255 };

struct Vec2 {
    float x;
    float y;
};

struct Vec3 {
    float x;
    float y;
    float z;
};