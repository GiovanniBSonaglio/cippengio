#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cippengio/canvas/canvasEngine.h>
#include <cippengio/nodes/node2D.h>
#include <cippengio/nodes/shape2D.h>

int main(int argc, char *argv[])
{
    cippengio::CanvasEngine engine;

    std::string error;
    engine.initDisplay(error);
    if(!engine.isInitialized()) {
        SDL_Log("Failed to initialize display: %s", error.c_str());
        return -1;
    }

    cippengio::Node2D playerNode;
    cippengio::Node2D& childNode2D = playerNode.addChild<cippengio::Node2D>();

    playerNode.node_name = "Player Node";
    childNode2D.node_name = "Test Node 2D";
    childNode2D.position = { 100.0f, 100.0f };
    childNode2D.rotation = 45.0f;

    cippengio::Shape2D& grandchild_shape2D =
    childNode2D.addChild<cippengio::Shape2D>(Vec2{300.0f, 200.0f}, 150.0f, 150.0f, RED_COLOR);
    grandchild_shape2D.node_name = "First Shape";

    engine.addRootNode(1, &playerNode);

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
                    case SDLK_W: playerNode.position.y -= 10.0f; break;
                    case SDLK_A: playerNode.position.x -= 10.0f; break;
                    case SDLK_S: playerNode.position.y += 10.0f; break;
                    case SDLK_D: playerNode.position.x += 10.0f; break;
                    case SDLK_SPACE: grandchild_shape2D.setSize(200.0f, 200.0f);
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