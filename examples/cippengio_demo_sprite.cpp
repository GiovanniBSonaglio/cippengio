#include <string>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cippengio/canvas/canvasEngine.h>
#include <cippengio/nodes/node2D.h>
#include <cippengio/canvas/texture2D.h>
#include <cippengio/canvas/sprite2D.h>

int main(int argc, char *argv[])
{
    cippengio::CanvasEngine engine;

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
    
    cippengio::Sprite2D &playerSprite = playerNode.addChild<cippengio::Sprite2D>();
    playerSprite.setTexture(playerTexture);
    playerSprite.setHframes(8);
    playerNode.setScale({5, 5});
    
    engine.addRootNode(1, &playerNode);

    // Main game loop
    bool running = true;

    while(running) {
        SDL_Event event { 0 };
        while (SDL_PollEvent(&event)) {
            engine.handleEvent(event);
            
            int playerFrame = playerSprite.getFrame();
            if(playerFrame >= 7) {
                playerFrame = -1;
            }

            switch (event.type)
            {
            case SDL_EVENT_QUIT:
                running = false;
                break;

            case SDL_EVENT_KEY_DOWN:
                switch (event.key.key) {
                    case SDLK_W:
                        playerNode.position.y -= 10.0f;
                        playerSprite.setFrame(playerFrame + 1);
                        break;
                    case SDLK_A:
                        playerNode.position.x -= 10.0f;
                        playerSprite.setFrame(playerFrame + 1);
                        break;
                    case SDLK_S:
                        playerNode.position.y += 10.0f;
                        playerSprite.setFrame(playerFrame + 1);
                        break;
                    case SDLK_D:
                        playerNode.position.x += 10.0f;
                        playerSprite.setFrame(playerFrame + 1);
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
        
        engine.renderCanvas();
    }
    return 0;
}