#include <SDL.h>
#include <SDL_image.h>

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>

namespace {
constexpr int kInitialWidth = 960;
constexpr int kInitialHeight = 540;

struct SdlDeleter {
    void operator()(SDL_Window* value) const { SDL_DestroyWindow(value); }
    void operator()(SDL_Renderer* value) const { SDL_DestroyRenderer(value); }
    void operator()(SDL_Texture* value) const { SDL_DestroyTexture(value); }
};

using Window = std::unique_ptr<SDL_Window, SdlDeleter>;
using Renderer = std::unique_ptr<SDL_Renderer, SdlDeleter>;
using Texture = std::unique_ptr<SDL_Texture, SdlDeleter>;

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

void draw(SDL_Renderer* renderer, SDL_Texture* background, SDL_Texture* character) {
    int width = 0;
    int height = 0;
    SDL_GetRendererOutputSize(renderer, &width, &height);

    SDL_SetRenderDrawColor(renderer, 10, 14, 25, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, background, nullptr, nullptr);

    int imageWidth = 0;
    int imageHeight = 0;
    SDL_QueryTexture(character, nullptr, nullptr, &imageWidth, &imageHeight);
    const float scale = std::max(0.5F, std::min(width / 960.0F, height / 540.0F));
    const int characterWidth = static_cast<int>(imageWidth * scale);
    const int characterHeight = static_cast<int>(imageHeight * scale);
    const SDL_Rect destination{
        (width - characterWidth) / 2,
        height - characterHeight - std::max(12, height / 24),
        characterWidth,
        characterHeight,
    };
    SDL_RenderCopy(renderer, character, nullptr, &destination);
    SDL_RenderPresent(renderer);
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

    Window window(SDL_CreateWindow("Most Basic Adventure — press any key to exit",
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

    Texture background = loadTexture(renderer.get(), "background.png");
    Texture character = loadTexture(renderer.get(), "character.png");
    if (!background || !character) {
        return 1;
    }

    draw(renderer.get(), background.get(), character.get());
    bool running = true;
    while (running) {
        SDL_Event event{};
        if (SDL_WaitEvent(&event) == 0) {
            std::cerr << "Event wait failed: " << SDL_GetError() << '\n';
            return 1;
        }
        if (event.type == SDL_KEYDOWN || event.type == SDL_QUIT) {
            running = false;
        } else if (event.type == SDL_WINDOWEVENT &&
                   (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
            draw(renderer.get(), background.get(), character.get());
        }
    }
    return 0;
}

