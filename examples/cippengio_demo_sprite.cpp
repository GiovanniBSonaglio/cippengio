#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cippengio/core.h>
#include <cippengio/canvas/canvasEngine.h>
#include <cippengio/canvas/texture2D.h>
#include <cippengio/canvas/sprite2D.h>
#include <cippengio/nodes/node2D.h>

// Plays all the sprite sheet's frames in a loop, 10 frames per second.
class WalkingSprite : public cippengio::Sprite2D {
protected:
    void _process(double delta) override {
        time_on_frame += delta;
        while (time_on_frame >= kFrameDuration) {
            time_on_frame -= kFrameDuration;
            setFrame((getFrame() + 1) % (getTotalFrames()));
        }
    }

private:
    static constexpr double kFrameDuration = 0.1;
    double time_on_frame = 0.0;
};

int main(int argc, char *argv[])
{
    cippengio::CanvasEngine engine;
    cippengio::Core core(engine);

    std::string error;
    engine.setViewportSize(800, 600, error);
    engine.setStretchAspect(cippengio::StretchAspect::Expand, error);
    engine.initDisplay(error, SDL_SCALEMODE_PIXELART);
    if(!engine.isInitialized()) {
        SDL_Log("Failed to initialize display: %s", error.c_str());
        return -1;
    }

    cippengio::Node2D playerNode;
    playerNode.node_name = "Player";
    playerNode.setPosition({400.0f, 300.0f});

    cippengio::Texture2D* playerTexture = engine.loadTexture("player_walk.png", std::nullopt, error);
    if (playerTexture == nullptr) {
        SDL_Log("%s", error.c_str());
        return -1;
    }
    
    cippengio::Sprite2D &playerSprite = playerNode.addChild<WalkingSprite>();
    playerSprite.setTexture(playerTexture);
    playerSprite.setHframes(8);
    playerNode.setScale({5, 5});
    
    core.addRootNode(1, &playerNode);

    // Main game loop
    bool running = true;

    while(running) {
        SDL_Event event { 0 };
        while (SDL_PollEvent(&event)) {
            engine.handleEvent(event);

            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                running = false;
                break;

            case SDL_EVENT_KEY_DOWN:
                switch (event.key.key) {
                    case SDLK_W:
                        playerNode.position.y -= 10.0f;
                        break;
                    case SDLK_A:
                        playerNode.position.x -= 10.0f;
                        break;
                    case SDLK_S:
                        playerNode.position.y += 10.0f;
                        break;
                    case SDLK_D:
                        playerNode.position.x += 10.0f;
                        break;
                    case SDLK_SPACE: 
                        playerNode.setRotationDeg(playerNode.getRotationDeg() + 45.0f); 
                    break;
                    default: break;
                }
            
            default:
                break;
            }
        }
        
        core.processFrame(); // updates every node, then draws
    }
    return 0;
}