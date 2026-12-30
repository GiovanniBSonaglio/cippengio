#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cippengio/core.h>
#include <cippengio/nodes/node2D.h>
#include <cippengio/canvas/canvasEngine.h>
#include <cippengio/canvas/primitive2D.h>
#include <cippengio/canvas/rectanglePrimitive2D.h>

int main(int argc, char *argv[])
{
    cippengio::CanvasEngine engine;
    cippengio::Core core(engine);

    std::string error;
    engine.setViewportSize(1920, 1080, error);
    engine.setStretchAspect(cippengio::StretchAspect::Expand, error);
    engine.setStretchScaleMode(cippengio::StretchScaleMode::Fractional, error);
    engine.initDisplay(error, SDL_SCALEMODE_PIXELART);

    if(!engine.isInitialized()) {
        SDL_Log("Failed to initialize display: %s", error.c_str());
        return -1;
    }

    cippengio::Node2D playerNode;
    playerNode.node_name = "Player";
    playerNode.setPosition({400.0f, 300.0f});
    playerNode.addChild<cippengio::RectanglePrimitive2D>(Vec2{0.0f, 0.0f},   40.0f, 60.0f, RED_COLOR).node_name = "Body";
    playerNode.addChild<cippengio::RectanglePrimitive2D>(Vec2{0.0f, -45.0f}, 30.0f, 30.0f, WHITE_COLOR).node_name = "Head";
    playerNode.addChild<cippengio::RectanglePrimitive2D>(Vec2{30.0f, 0.0f},  30.0f, 8.0f,  WHITE_COLOR).node_name = "Gun";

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
                    case SDLK_W: playerNode.position.y -= 10.0f; break;
                    case SDLK_A: playerNode.position.x -= 10.0f; break;
                    case SDLK_S: playerNode.position.y += 10.0f; break;
                    case SDLK_D: playerNode.position.x += 10.0f; break;
                    case SDLK_SPACE: 
                        playerNode.setRotationDeg(playerNode.getRotationDeg() + 45.0f); 
                    break;
                    case SDLK_Q: 
                        playerNode.setScale({0.5f, 0.5f}); 
                    break;
                    default: break;
                }
            
            default:
                break;
            }
        }
        
        core.processFrame();
    }
    return 0;
}