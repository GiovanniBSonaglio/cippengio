#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cippengio/canvas/canvasEngine.h>
#include <cippengio/nodes/node2D.h>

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
    cippengio::Node2D& testNode2D = playerNode.addChild<cippengio::Node2D>();

    playerNode.node_name = "Player Node";
    testNode2D.node_name = "Test Node 2D";
    testNode2D.position = { 100.0f, 100.0f };
    testNode2D.rotation = 45.0f;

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