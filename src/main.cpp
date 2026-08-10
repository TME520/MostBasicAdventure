#include <SDL.h>
#include <SDL_image.h>

#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace {
constexpr int kInitialWidth = 960;
constexpr int kInitialHeight = 540;
constexpr int kMapWidth = 960;
constexpr int kMapHeight = 540;

struct SdlDeleter {
    void operator()(SDL_Window* value) const { SDL_DestroyWindow(value); }
    void operator()(SDL_Renderer* value) const { SDL_DestroyRenderer(value); }
    void operator()(SDL_Texture* value) const { SDL_DestroyTexture(value); }
};

using Window = std::unique_ptr<SDL_Window, SdlDeleter>;
using Renderer = std::unique_ptr<SDL_Renderer, SdlDeleter>;
using Texture = std::unique_ptr<SDL_Texture, SdlDeleter>;

struct PointOfInterest {
    SDL_Point position;
    int radius;
    const char* image;
    const char* windowTitle;
};

// Adding a destination only requires another entry and its PNG in assets/.
constexpr std::array<PointOfInterest, 3> kPointsOfInterest{{
    {{177, 135}, 22, "basic/background.png", "Most Basic Adventure — Home"},
    {{432, 372}, 22, "background.png", "Most Basic Adventure — School"},
    {{806, 134}, 22, "basic/background.png", "Most Basic Adventure — Swimming pool"},
}};

std::string assetPath(const char* filename) {
    std::unique_ptr<char, decltype(&SDL_free)> basePath(SDL_GetBasePath(), SDL_free);
    return basePath ? std::string(basePath.get()) + "assets/" + filename
                    : std::string("assets/") + filename;
}

Texture loadTexture(SDL_Renderer* renderer, const char* filename) {
    const std::string path = assetPath(filename);
    Texture texture(IMG_LoadTexture(renderer, path.c_str()));
    if (!texture) {
        std::cerr << "Could not load " << path << ": " << IMG_GetError() << '\n';
    }
    return texture;
}

void fillCircle(SDL_Renderer* renderer, SDL_Point center, int radius) {
    for (int y = -radius; y <= radius; ++y) {
        const int halfWidth = static_cast<int>(
            std::sqrt(static_cast<double>(radius * radius - y * y)));
        SDL_RenderDrawLine(renderer, center.x - halfWidth, center.y + y,
                          center.x + halfWidth, center.y + y);
    }
}

void drawMap(SDL_Renderer* renderer, SDL_Texture* background, SDL_Point mouse) {
    SDL_SetRenderDrawColor(renderer, 10, 14, 25, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, background, nullptr, nullptr);

    // A wide shadow and a narrow highlight make a readable Mario-style route.
    const std::array<SDL_Point, 5> route{{
        {80, 430}, kPointsOfInterest[0].position, kPointsOfInterest[1].position,
        kPointsOfInterest[2].position, {880, 220},
    }};
    SDL_SetRenderDrawColor(renderer, 25, 40, 55, 255);
    for (int offset = -5; offset <= 5; ++offset) {
        auto shifted = route;
        for (auto& point : shifted) {
            point.y += offset;
        }
        SDL_RenderDrawLines(renderer, shifted.data(), static_cast<int>(shifted.size()));
    }
    SDL_SetRenderDrawColor(renderer, 240, 205, 95, 255);
    for (int offset = -2; offset <= 2; ++offset) {
        auto shifted = route;
        for (auto& point : shifted) {
            point.y += offset;
        }
        SDL_RenderDrawLines(renderer, shifted.data(), static_cast<int>(shifted.size()));
    }

    for (const auto& poi : kPointsOfInterest) {
        const int dx = mouse.x - poi.position.x;
        const int dy = mouse.y - poi.position.y;
        const bool hovered = dx * dx + dy * dy <= poi.radius * poi.radius;
        SDL_SetRenderDrawColor(renderer, 25, 35, 45, 255);
        fillCircle(renderer, poi.position, poi.radius + 5);
        SDL_SetRenderDrawColor(renderer, hovered ? 255 : 245,
                              hovered ? 225 : 245,
                              hovered ? 70 : 235, 255);
        fillCircle(renderer, poi.position, hovered ? poi.radius + 2 : poi.radius);
        SDL_SetRenderDrawColor(renderer, 210, 45, 45, 255);
        fillCircle(renderer, poi.position, 7);
    }
    SDL_RenderPresent(renderer);
}

void drawPlace(SDL_Renderer* renderer, SDL_Texture* image) {
    // Clear first so that no part of the map survives when the viewport changes.
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, image, nullptr, nullptr);
    SDL_RenderPresent(renderer);
}

const PointOfInterest* hitTest(SDL_Point point) {
    for (const auto& poi : kPointsOfInterest) {
        const int dx = point.x - poi.position.x;
        const int dy = point.y - poi.position.y;
        if (dx * dx + dy * dy <= poi.radius * poi.radius) {
            return &poi;
        }
    }
    return nullptr;
}

SDL_Point windowToLogical(SDL_Renderer* renderer, int x, int y) {
    float logicalX = 0.0F;
    float logicalY = 0.0F;
    SDL_RenderWindowToLogical(renderer, x, y, &logicalX, &logicalY);
    return {static_cast<int>(logicalX), static_cast<int>(logicalY)};
}
}  // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return 1;
    }
    struct SdlGuard { ~SdlGuard() { SDL_Quit(); } } sdlGuard;

    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
        std::cerr << "PNG support initialization failed: " << IMG_GetError() << '\n';
        return 1;
    }
    struct ImageGuard { ~ImageGuard() { IMG_Quit(); } } imageGuard;

    Window window(SDL_CreateWindow("Most Basic Adventure — Map",
                                   SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                   kInitialWidth, kInitialHeight,
                                   SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        return 1;
    }

    Renderer renderer(SDL_CreateRenderer(window.get(), -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
    if (!renderer) {
        renderer.reset(SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE));
    }
    if (!renderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << '\n';
        return 1;
    }
    SDL_RenderSetLogicalSize(renderer.get(), kMapWidth, kMapHeight);

    Texture map = loadTexture(renderer.get(), "map-ready.png");
    if (!map) {
        return 1;
    }

    Texture place;
    SDL_Point mouse{-100, -100};
    bool showingMap = true;
    bool running = true;
    drawMap(renderer.get(), map.get(), mouse);

    while (running) {
        SDL_Event event{};
        if (SDL_WaitEvent(&event) == 0) {
            std::cerr << "Event wait failed: " << SDL_GetError() << '\n';
            return 1;
        }

        if (event.type == SDL_QUIT) {
            running = false;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
            if (showingMap) {
                running = false;
            } else {
                showingMap = true;
                place.reset();
                SDL_SetWindowTitle(window.get(), "Most Basic Adventure — Map");
                drawMap(renderer.get(), map.get(), mouse);
            }
        } else if (event.type == SDL_MOUSEMOTION && showingMap) {
            mouse = windowToLogical(renderer.get(), event.motion.x, event.motion.y);
            drawMap(renderer.get(), map.get(), mouse);
        } else if (event.type == SDL_MOUSEBUTTONUP &&
                   event.button.button == SDL_BUTTON_LEFT && showingMap) {
            const SDL_Point click =
                windowToLogical(renderer.get(), event.button.x, event.button.y);
            if (const PointOfInterest* poi = hitTest(click)) {
                Texture nextPlace = loadTexture(renderer.get(), poi->image);
                if (nextPlace) {
                    place = std::move(nextPlace);
                    showingMap = false;
                    SDL_SetWindowTitle(window.get(), poi->windowTitle);
                    drawPlace(renderer.get(), place.get());
                }
            }
        } else if (event.type == SDL_WINDOWEVENT &&
                   (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
            if (showingMap) {
                drawMap(renderer.get(), map.get(), mouse);
            } else {
                drawPlace(renderer.get(), place.get());
            }
        }
    }
    return 0;
}
