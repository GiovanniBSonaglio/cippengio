#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_Keycode.h>
#include <iostream>

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define WINDOW_NAME "SDL3 Demo"

struct SDL_ctx {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
};

struct SDL_color {
    int r;
    int g;
    int b;
    int a;
};

constexpr SDL_color WHITE_COLOR{ 255, 255, 255, 255 };
constexpr SDL_color BLACK_COLOR{ 0, 0, 0, 255 };
constexpr SDL_color RED_COLOR{ 220, 40, 40, 255 };

struct Vector2 {
    float x;
    float y;
};

struct SDL_movable_rect {
    Vector2 pos;
    float width;
    float height;
    SDL_color rect_color;

    SDL_movable_rect(Vector2 position, float w, float h, SDL_color color)
        : pos(position), width(w), height(h), rect_color(color) {}
    
    void draw(SDL_ctx &sdl_ctx) const {
        SDL_FRect rect = { pos.x, pos.y, width, height };
        SDL_SetRenderDrawColor(sdl_ctx.renderer, rect_color.r, rect_color.g, rect_color.b, rect_color.a);
        SDL_RenderFillRect(sdl_ctx.renderer, &rect);
    }
};

void cleanup(SDL_ctx &sdl_ctx);

int main(int argc, char *argv[])
{    
    SDL_ctx sdl_ctx;
    SDL_movable_rect red_rect{{300.0f, 200.0f}, 150.0f, 150.0f, RED_COLOR};

    if(!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error initializing SDL3", nullptr);
        return 1;
    }

    int width = WINDOW_WIDTH;
    int height = WINDOW_HEIGHT;

    sdl_ctx.window = SDL_CreateWindow(WINDOW_NAME, width, height, 0);
    if(!sdl_ctx.window) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating window", nullptr);
        cleanup(sdl_ctx);
        return 1;
    }

    sdl_ctx.renderer = SDL_CreateRenderer(sdl_ctx.window, nullptr);
    if(!sdl_ctx.renderer) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "Error creating renderer", nullptr);
        cleanup(sdl_ctx);
        return 1;
    }

    // Main game loop
    bool running = true;

    while(running) {
        SDL_Event event { 0 };
        while (SDL_PollEvent(&event)) {
            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                running = false;
                break;

            case SDL_EVENT_KEY_DOWN:
                switch (event.key.key) {
                    case SDLK_W: red_rect.pos.y -= 10.0f; break;
                    case SDLK_A: red_rect.pos.x -= 10.0f; break;
                    case SDLK_S: red_rect.pos.y += 10.0f; break;
                    case SDLK_D: red_rect.pos.x += 10.0f; break;
                    default: break;
                }
            
            default:
                break;
            }
        }

        SDL_color window_bg_color = BLACK_COLOR;
        
        // drawing
        SDL_SetRenderDrawColor(sdl_ctx.renderer, window_bg_color.r, window_bg_color.g, window_bg_color.b, window_bg_color.a);
        SDL_RenderClear(sdl_ctx.renderer);

        red_rect.draw(sdl_ctx);

        // swap and present buffer
        SDL_RenderPresent(sdl_ctx.renderer);
    }

    cleanup(sdl_ctx);
    return 0;
}

void cleanup(SDL_ctx &sdl_ctx) {
    SDL_DestroyRenderer(sdl_ctx.renderer);
    SDL_DestroyWindow(sdl_ctx.window);
    SDL_Quit();
}