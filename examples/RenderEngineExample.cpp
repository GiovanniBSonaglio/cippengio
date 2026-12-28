#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

struct Transform2D {
    SDL_FPoint xAxis{1.0f, 0.0f};
    SDL_FPoint yAxis{0.0f, 1.0f};
    SDL_FPoint origin{0.0f, 0.0f};

    SDL_FPoint apply_vector(SDL_FPoint vector) const {
        return {
            vector.x * xAxis.x + vector.y * yAxis.x,
            vector.x * xAxis.y + vector.y * yAxis.y,
        };
    }

    SDL_FPoint apply(SDL_FPoint point) const {
        const SDL_FPoint transformed = apply_vector(point);
        return {origin.x + transformed.x, origin.y + transformed.y};
    }
};

Transform2D operator*(const Transform2D& parent, const Transform2D& local) {
    return {
        parent.apply_vector(local.xAxis),
        parent.apply_vector(local.yAxis),
        parent.apply(local.origin),
    };
}

struct FillRect {
    SDL_FRect bounds;
    SDL_FColor color;
};

struct DrawLine {
    SDL_FPoint from;
    SDL_FPoint to;
    SDL_FColor color;
};

struct DrawSprite {
    SDL_Texture* texture;
    SDL_FRect destination;
    SDL_FRect uv{0.0f, 0.0f, 1.0f, 1.0f};
    SDL_FColor tint{1.0f, 1.0f, 1.0f, 1.0f};
};

using DrawCommand = std::variant<FillRect, DrawLine, DrawSprite>;
using DrawList = std::vector<DrawCommand>;

struct ExecuteCommand {
    SDL_Renderer* renderer;
    const Transform2D& viewportFromLocal;

    bool operator()(const FillRect& command) const {
        return submitQuad(command.bounds, nullptr, {}, command.color);
    }

    bool operator()(const DrawLine& command) const {
        const SDL_FPoint from = viewportFromLocal.apply(command.from);
        const SDL_FPoint to = viewportFromLocal.apply(command.to);
        const SDL_FColor color = command.color;
        return SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a)
            && SDL_RenderLine(renderer, from.x, from.y, to.x, to.y);
    }

    bool operator()(const DrawSprite& command) const {
        if (command.texture == nullptr) {
            return SDL_SetError("A sprite requires a texture");
        }
        return submitQuad(command.destination, command.texture, command.uv, command.tint);
    }

private:
    bool submitQuad(SDL_FRect rect, SDL_Texture* texture,
                    SDL_FRect uv, SDL_FColor color) const {
        const float right = rect.x + rect.w;
        const float bottom = rect.y + rect.h;
        const float uRight = uv.x + uv.w;
        const float vBottom = uv.y + uv.h;

        const SDL_Vertex vertices[] = {
            {viewportFromLocal.apply({rect.x, rect.y}), color, {uv.x, uv.y}},
            {viewportFromLocal.apply({right,  rect.y}), color, {uRight, uv.y}},
            {viewportFromLocal.apply({right,  bottom}), color, {uRight, vBottom}},
            {viewportFromLocal.apply({rect.x, bottom}), color, {uv.x, vBottom}},
        };
        constexpr int indices[] = {0, 1, 2, 0, 2, 3};

        return SDL_RenderGeometry(renderer, texture, vertices, 4, indices, 6);
    }
};

bool executeDrawList(SDL_Renderer* renderer, const Transform2D& viewportFromLocal,
                     const DrawList& commands) {
    const ExecuteCommand execute{renderer, viewportFromLocal};
    for (const DrawCommand& command : commands) {
        if (!std::visit(execute, command)) {
            return false;
        }
    }
    return true;
}

using CanvasItemId = std::uint64_t;
constexpr CanvasItemId noCanvasItem = 0;

class Node2D;
class SceneTree;

class CanvasRenderer {
public:
    CanvasRenderer() = default;
    CanvasRenderer(const CanvasRenderer&) = delete;
    CanvasRenderer& operator=(const CanvasRenderer&) = delete;

    bool render(SDL_Renderer* renderer, const Transform2D& viewportFromWorld = {}) const {
        for (const CanvasItemId root : roots_) {
            if (!render_item(renderer, root, viewportFromWorld)) {
                return false;
            }
        }
        return true;
    }

private:
    friend class Node2D;
    friend class SceneTree;

    struct CanvasItem {
        CanvasItemId parent = noCanvasItem;
        Transform2D local_transform;
        DrawList commands;
        std::vector<CanvasItemId> children;
    };

    CanvasItemId create_item(CanvasItemId parent) {
        auto& siblings = parent == noCanvasItem ? roots_ : items_.at(parent).children;
        if (next_item_ == noCanvasItem) {
            throw std::overflow_error("Canvas item IDs exhausted");
        }

        const CanvasItemId id = next_item_++;
        const auto item = items_.try_emplace(id).first;
        item->second.parent = parent;
        try {
            siblings.push_back(id);
        } catch (...) {
            items_.erase(item);
            throw;
        }
        return id;
    }

    void destroy_item(CanvasItemId id) noexcept {
        const auto item = items_.find(id);
        assert(item != items_.end() && item->second.children.empty());
        const CanvasItemId parent = item->second.parent;
        auto& siblings = parent == noCanvasItem ? roots_ : items_.find(parent)->second.children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), id), siblings.end());
        items_.erase(item);
    }

    void set_transform(CanvasItemId id, const Transform2D& transform) {
        items_.at(id).local_transform = transform;
    }

    void replace_commands(CanvasItemId id, DrawList&& commands) {
        items_.at(id).commands.swap(commands);
    }

    bool render_item(SDL_Renderer* renderer, CanvasItemId id,
                     const Transform2D& viewportFromParent) const {
        const CanvasItem& item = items_.at(id);
        const Transform2D viewportFromItem = viewportFromParent * item.local_transform;
        if (!executeDrawList(renderer, viewportFromItem, item.commands)) {
            return false;
        }

        for (const CanvasItemId child : item.children) {
            if (!render_item(renderer, child, viewportFromItem)) {
                return false;
            }
        }
        return true;
    }

    CanvasItemId next_item_ = 1;
    std::unordered_map<CanvasItemId, CanvasItem> items_;
    std::vector<CanvasItemId> roots_;
};

class SceneTree {
public:
    explicit SceneTree(CanvasRenderer& canvas);
    ~SceneTree();

    Node2D& root() { return *root_; }
    void flush_redraws();

private:
    friend class Node2D;

    CanvasItemId attach_node(Node2D& node, CanvasItemId parent) {
        const CanvasItemId item = canvas_.create_item(parent);
        try {
            redraw_targets_.emplace(item, &node);
            pending_redraws_.push_back(item);
        } catch (...) {
            redraw_targets_.erase(item);
            canvas_.destroy_item(item);
            throw;
        }
        return item;
    }

    void detach_node(CanvasItemId item) noexcept {
        redraw_targets_.erase(item);
        canvas_.destroy_item(item);
    }

    CanvasRenderer& canvas_;
    std::unordered_map<CanvasItemId, Node2D*> redraw_targets_;
    std::deque<CanvasItemId> pending_redraws_;
    bool flushing_redraws_ = false;
    std::unique_ptr<Node2D> root_;
};

class Node2D {
public:
    explicit Node2D(SceneTree& scene, CanvasItemId parent = noCanvasItem)
        : scene_(scene), canvas_item_(scene.attach_node(*this, parent)) {}

    Node2D(const Node2D&) = delete;
    Node2D& operator=(const Node2D&) = delete;

    virtual ~Node2D() {
        children_.clear();
        scene_.detach_node(canvas_item_);
    }

    template <class Child, class... Args>
    Child& emplace_child(Args&&... args) {
        auto child = std::make_unique<Child>(
            scene_, canvas_item_, std::forward<Args>(args)...);
        Child& result = *child;
        children_.push_back(std::move(child));
        return result;
    }

    void set_local_transform(const Transform2D& transform) {
        scene_.canvas_.set_transform(canvas_item_, transform);
    }

    void queue_redraw() {
        if (redraw_pending_) {
            return;
        }
        scene_.pending_redraws_.push_back(canvas_item_);
        redraw_pending_ = true;
    }

protected:
    virtual void _draw() {}

    void draw_rect(SDL_FRect bounds, SDL_FColor color) {
        record(FillRect{bounds, color});
    }

    void draw_line(SDL_FPoint from, SDL_FPoint to, SDL_FColor color) {
        record(DrawLine{from, to, color});
    }

    void draw_sprite(SDL_Texture* texture, SDL_FRect destination,
                     SDL_FRect uv = {0.0f, 0.0f, 1.0f, 1.0f},
                     SDL_FColor tint = {1.0f, 1.0f, 1.0f, 1.0f}) {
        record(DrawSprite{texture, destination, uv, tint});
    }

private:
    friend class SceneTree;

    void rebuild_draw_commands() {
        recording_.emplace();
        try {
            _draw();
            scene_.canvas_.replace_commands(canvas_item_, std::move(*recording_));
        } catch (...) {
            recording_.reset();
            throw;
        }

        recording_.reset();
        redraw_pending_ = false;
    }

    void record(DrawCommand command) {
        if (!recording_) {
            throw std::logic_error("Drawing commands must be recorded inside _draw()");
        }
        recording_->push_back(std::move(command));
    }

    SceneTree& scene_;
    const CanvasItemId canvas_item_;
    bool redraw_pending_ = true;
    std::optional<DrawList> recording_;
    std::vector<std::unique_ptr<Node2D>> children_;
};

SceneTree::SceneTree(CanvasRenderer& canvas)
    : canvas_(canvas), root_(std::make_unique<Node2D>(*this)) {}

SceneTree::~SceneTree() = default;

void SceneTree::flush_redraws() {
    if (flushing_redraws_) {
        return;
    }

    flushing_redraws_ = true;
    try {
        // Process only the requests already present when this flush starts.
        const auto count = pending_redraws_.size();
        for (std::size_t i = 0; i < count; ++i) {
            const CanvasItemId item = pending_redraws_.front();
            const auto target = redraw_targets_.find(item);
            if (target != redraw_targets_.end()) {
                target->second->rebuild_draw_commands();
            }
            pending_redraws_.pop_front();
        }
    } catch (...) {
        flushing_redraws_ = false;
        throw;
    }
    flushing_redraws_ = false;
}

class Sprite2D final : public Node2D {
public:
    Sprite2D(SceneTree& scene, CanvasItemId parent, SDL_Texture* texture,
             int columns, int rows, SDL_FRect destination)
        : Node2D(scene, parent), texture_(texture), columns_(columns),
          rows_(rows), destination_(destination) {
        if (texture_ == nullptr || columns_ <= 0 || rows_ <= 0
            || columns_ > std::numeric_limits<int>::max() / rows_) {
            throw std::invalid_argument("Sprite2D requires a texture and a valid frame grid");
        }
    }

    void set_frame(int frame) {
        if (frame < 0 || frame >= columns_ * rows_) {
            throw std::out_of_range("Sprite frame is outside the sheet");
        }
        if (frame_ == frame) {
            return;
        }

        frame_ = frame;
        queue_redraw();
    }

protected:
    void _draw() override {
        const int column = frame_ % columns_;
        const int row = frame_ / columns_;
        const float uSize = 1.0f / static_cast<float>(columns_);
        const float vSize = 1.0f / static_cast<float>(rows_);
        const SDL_FRect uv{column * uSize, row * vSize, uSize, vSize};
        draw_sprite(texture_, destination_, uv);
    }

private:
    SDL_Texture* texture_;
    int columns_;
    int rows_;
    SDL_FRect destination_;
    int frame_ = 0;
};

class HealthBar2D final : public Node2D {
public:
    using Node2D::Node2D;

    float fraction() const {
        return fraction_;
    }

    void set_fraction(float fraction) {
        const float clamped = std::clamp(fraction, 0.0f, 1.0f);
        if (fraction_ == clamped) {
            return;
        }

        fraction_ = clamped;
        queue_redraw();
    }

protected:
    void _draw() override {
        constexpr SDL_FRect background{-24.0f, -4.0f, 48.0f, 8.0f};
        draw_rect(background, {0.23f, 0.30f, 0.42f, 1.0f});
        if (fraction_ > 0.0f) {
            SDL_FRect fill = background;
            fill.w *= fraction_;
            draw_rect(fill, {0.24f, 0.78f, 0.50f, 1.0f});
        }
        draw_line({0.0f, -4.0f}, {0.0f, 4.0f}, {1.0f, 1.0f, 1.0f, 0.65f});
    }

private:
    float fraction_ = 1.0f;
};

constexpr int playerFrameSize = 16;
constexpr int playerSheetColumns = 2;
constexpr int playerSheetRows = 2;
constexpr int playerSheetWidth = playerFrameSize * playerSheetColumns;
constexpr int playerSheetHeight = playerFrameSize * playerSheetRows;
constexpr int bytesPerPixel = 4;

static auto make_player_sheet_pixels() {
    using RGBA = std::array<Uint8, bytesPerPixel>;
    std::array<Uint8, playerSheetWidth * playerSheetHeight * bytesPerPixel> pixels{};

    const auto paint = [&pixels](int frame, int x, int y, int w, int h, const RGBA& color) {
        const int tileX = frame % playerSheetColumns * playerFrameSize;
        const int tileY = frame / playerSheetColumns * playerFrameSize;
        for (int row = y; row < y + h; ++row) {
            for (int column = x; column < x + w; ++column) {
                const int offset = ((tileY + row) * playerSheetWidth + tileX + column)
                    * bytesPerPixel;
                std::copy(color.begin(), color.end(), pixels.begin() + offset);
            }
        }
    };

    struct Pose {
        SDL_Point leftBoot;
        SDL_Point rightBoot;
        int leftArmY;
        int rightArmY;
    };
    // Frame 0 is idle. Frames 1 through 3 cycle the arms and boots.
    constexpr Pose poses[] = {
        {{4, 13}, {9, 13}, 8, 8},
        {{3, 12}, {10, 14}, 9, 7},
        {{5, 14}, {8, 13}, 8, 8},
        {{3, 14}, {10, 12}, 7, 9},
    };
    constexpr RGBA outline{32, 45, 70, 255};
    constexpr RGBA helmet{90, 163, 232, 255};
    constexpr RGBA visor{31, 55, 96, 255};
    constexpr RGBA light{167, 248, 231, 255};
    constexpr RGBA body{52, 118, 195, 255};
    constexpr RGBA boots{241, 161, 67, 255};

    for (int frame = 0; frame < playerSheetColumns * playerSheetRows; ++frame) {
        const Pose& pose = poses[frame];
        paint(frame, 2, pose.leftArmY, 2, 4, body);
        paint(frame, 12, pose.rightArmY, 2, 4, body);
        paint(frame, 4, 7, 8, 6, outline);
        paint(frame, 5, 8, 6, 4, body);
        paint(frame, 7, 9, 2, 2, light);
        paint(frame, 4, 1, 8, 7, outline);
        paint(frame, 5, 2, 6, 5, helmet);
        paint(frame, 5, 4, 6, 2, visor);
        paint(frame, 6, 4, 1, 1, light);
        paint(frame, 9, 4, 1, 1, light);
        paint(frame, pose.leftBoot.x, pose.leftBoot.y, 3, 2, boots);
        paint(frame, pose.rightBoot.x, pose.rightBoot.y, 3, 2, boots);
    }

    return pixels;
}

static int reportSdlFailure(const char* operation) {
    SDL_Log("%s failed (%s)", operation, SDL_GetError());
    return 1;
}

static int runDemo() {
    constexpr int width = 640;
    constexpr int height = 480;
    SDL_Window* rawWindow = nullptr;
    SDL_Renderer* rawRenderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(
            "Deferred canvas | Arrows move | Page Up/Down rotate | Space changes health",
            width, height, 0, &rawWindow, &rawRenderer)) {
        return reportSdlFailure("Create window and renderer");
    }

    const std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>
        window(rawWindow, SDL_DestroyWindow);
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>
        renderer(rawRenderer, SDL_DestroyRenderer);

    const std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture(
        SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                          playerSheetWidth, playerSheetHeight),
        SDL_DestroyTexture);
    if (!texture) {
        return reportSdlFailure("Create player spritesheet texture");
    }

    const auto sheetPixels = make_player_sheet_pixels();
    if (!SDL_UpdateTexture(texture.get(), nullptr, sheetPixels.data(),
                           playerSheetWidth * bytesPerPixel)
        || !SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST)
        || !SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND)
        || !SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND)) {
        return reportSdlFailure("Set up sprite texture and blending");
    }

    CanvasRenderer canvas;
    SceneTree scene(canvas);
    Node2D& player = scene.root().emplace_child<Node2D>();
    Sprite2D& sprite = player.emplace_child<Sprite2D>(
        texture.get(), playerSheetColumns, playerSheetRows,
        SDL_FRect{-24.0f, -24.0f, 48.0f, 48.0f});
    HealthBar2D& bar = player.emplace_child<HealthBar2D>();
    Transform2D barTransform;
    barTransform.origin = {0.0f, -36.0f};
    bar.set_local_transform(barTransform);

    SDL_FPoint playerPosition{width * 0.5f, height * 0.5f};
    float playerAngle = 0.0f;
    constexpr float moveSpeed = 180.0f;
    constexpr float turnSpeed = 2.5f;
    constexpr float fullTurn = 6.28318530718f;
    constexpr Uint64 walkFrameDurationMs = 120;
    constexpr int walkFrameCount = playerSheetColumns * playerSheetRows - 1;
    Uint64 previousFrame = SDL_GetTicks();

    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                return 0;
            }
            if (event.type == SDL_EVENT_KEY_DOWN
                && event.key.key == SDLK_SPACE && !event.key.repeat) {
                bar.set_fraction(bar.fraction() == 1.0f ? 0.5f : 1.0f);
            }
        }

        const Uint64 now = SDL_GetTicks();
        const float dt = std::min(static_cast<float>(now - previousFrame) / 1000.0f, 0.05f);
        previousFrame = now;

        const bool* keys = SDL_GetKeyboardState(nullptr);
        const float dx = static_cast<float>(keys[SDL_SCANCODE_RIGHT])
            - static_cast<float>(keys[SDL_SCANCODE_LEFT]);
        const float dy = static_cast<float>(keys[SDL_SCANCODE_DOWN])
            - static_cast<float>(keys[SDL_SCANCODE_UP]);
        const float moveLength = std::hypot(dx, dy);
        if (moveLength > 0.0f) {
            playerPosition.x += dx / moveLength * moveSpeed * dt;
            playerPosition.y += dy / moveLength * moveSpeed * dt;
            const int walkFrame = static_cast<int>((now / walkFrameDurationMs) % walkFrameCount);
            sprite.set_frame(1 + walkFrame);
        } else {
            sprite.set_frame(0);
        }

        const float turn = static_cast<float>(keys[SDL_SCANCODE_PAGEDOWN])
            - static_cast<float>(keys[SDL_SCANCODE_PAGEUP]);
        playerAngle = std::remainder(playerAngle + turn * turnSpeed * dt, fullTurn);
        const float cosAngle = std::cos(playerAngle);
        const float sinAngle = std::sin(playerAngle);
        player.set_local_transform({
            {cosAngle, sinAngle},
            {-sinAngle, cosAngle},
            playerPosition,
        });

        scene.flush_redraws();
        if (!SDL_SetRenderDrawColor(renderer.get(), 15, 20, 29, 255)
            || !SDL_RenderClear(renderer.get())
            || !canvas.render(renderer.get())
            || !SDL_RenderPresent(renderer.get())) {
            return reportSdlFailure("Draw frame");
        }
        SDL_Delay(16);
    }
}

int main(int, char**) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return reportSdlFailure("Initialize SDL");
    }
    const int result = runDemo();
    SDL_Quit();
    return result;
}
