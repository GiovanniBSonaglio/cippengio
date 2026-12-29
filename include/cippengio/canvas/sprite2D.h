#pragma once

#include <cmath>

#include "cippengio/nodes/node2D.h"
#include "cippengio/primitives.h"

namespace cippengio {

class Sprite2D : public Node2D {
public:    
    SDL_Texture* getTexture() const { return texture; }
    void setTexture(SDL_Texture *texture) { 
        if (texture != nullptr && !SDL_GetTextureSize(texture, &texture_width, &texture_height)) {
            SDL_Log("Failed to get texture size: %s", SDL_GetError());
            return;
        }

        this->texture = texture; 
        queueRedraw(); 
    }
    
    int getFrame() const { return frame; }
    void setFrame(int frame) {
        if(frame >= hframes * vframes || frame < 0 ) return;
        this->frame = frame;
        queueRedraw();
    }

    int getHframes() const { return hframes; }
    void setHframes(int hframes) {
        if(hframes <= 0) return;
        this->hframes = hframes;
        if (frame >= hframes * vframes) frame = 0;
        queueRedraw();
    }

    int getVframes() const { return vframes; }
    void setVframes(int vframes) {
        if(vframes <= 0) return;
        this->vframes = vframes;
        if (frame >= hframes * vframes) frame = 0;
        queueRedraw();
    }

    bool getRegionEnabled() const { return region_enabled; }
    void setRegionEnabled(bool region_enabled) { this->region_enabled = region_enabled; queueRedraw(); }

    SDL_FRect getRegionRect() const { return region_rect; }
    void setRegionRect(SDL_FRect region_rect) { this->region_rect = region_rect; queueRedraw(); }

    bool getFlipH() const { return hflip; }
    void setFlipH(bool hflip) { this->hflip = hflip; queueRedraw(); }

    bool getFlipV() const { return vflip; }
    void setFlipV(bool vflip) { this->vflip = vflip; queueRedraw(); }

private:
    SDL_Texture *texture = nullptr;
    int frame = 0;
    int hframes = 1;
    int vframes = 1;
    bool region_enabled = false;
    SDL_FRect region_rect = {0, 0, 0, 0};
    bool hflip = false;
    bool vflip = false;
    float texture_width = 0.0f;
    float texture_height = 0.0f;

    SDL_FRect getUVCoords(SDL_FRect frameRect) {
        SDL_FRect uv = {frameRect.x / texture_width, frameRect.y / texture_height,
                        frameRect.w / texture_width, frameRect.h / texture_height};
        if (hflip) { uv.x += uv.w; uv.w = -uv.w; }
        if (vflip) { uv.y += uv.h; uv.h = -uv.h; }

        return uv;
    }

    SDL_FRect getFrameRect() {
        SDL_FRect texture_area;

        if(region_enabled && region_rect.w > 0 && region_rect.h > 0) {
            texture_area = region_rect;
        } else {
            texture_area = SDL_FRect{0.0f, 0.0f, texture_width, texture_height};
        }

        float frameWidth = texture_area.w / hframes;
        float frameHeight = texture_area.h / vframes;

        int frameCol = frame % hframes;
        int frameRow = frame / hframes;

        return {
            texture_area.x + frameCol * frameWidth,
            texture_area.y + frameRow * frameHeight,
            frameWidth,
            frameHeight
        };
    }
    
    void _draw() override {
        if (texture == nullptr) {
            return;
        }

        const SDL_FRect frameRect = getFrameRect();
        const SDL_FRect uv = getUVCoords(frameRect);

        SDL_FRect destination = {std::floor(-frameRect.x / 2), std::floor(-frameRect.y / 2), frameRect.w, frameRect.h};
        drawSprite(texture, destination, uv);
    }
}; // class Sprite2D

}