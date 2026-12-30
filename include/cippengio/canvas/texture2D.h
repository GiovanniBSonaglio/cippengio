#pragma once

#include <memory>
#include <optional>
#include <string>

#include <SDL3/SDL.h>

namespace cippengio {

class Texture2D {
public:

    static std::unique_ptr<Texture2D> load(SDL_Renderer* renderer, const std::string& assetsRoot, const std::string& path,
                                            std::optional<SDL_Color> colorKey, std::string& error) {
        const std::string file = assetsRoot + path;
        SDL_Surface* surface = SDL_LoadSurface(file.c_str());
        if (surface == nullptr) {
            error = "Loading '" + file + "' failed: " + SDL_GetError();
            return nullptr;
        }
        if (colorKey) {
            SDL_SetSurfaceColorKey(surface, true, SDL_MapSurfaceRGB(surface, colorKey->r, colorKey->g, colorKey->b));
        }

        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_DestroySurface(surface); // after texture is created, surface is no longer needed
        if (texture == nullptr) {
            error = "Creating a texture from '" + file + "' failed: " + SDL_GetError();
            return nullptr;
        }

        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART); // sharp pixel art
        return std::unique_ptr<Texture2D>(new Texture2D(texture, path));
    }

    const std::string& getPath() const { return path; }
    SDL_Texture* get() const { return texture.get(); }

    const float getWidth() const { return width; }
    const float getHeight() const { return height; }

private:
    float width = 0.0f;
    float height = 0.0f;

    Texture2D(SDL_Texture* texture, const std::string& path) : texture(texture, SDL_DestroyTexture), path(path) {
        SDL_GetTextureSize(texture, &width, &height);
    }

    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture;
    std::string path;
}; // class Texture2D

} // namespace cippengio