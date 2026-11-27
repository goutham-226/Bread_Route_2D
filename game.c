
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define SCREEN_WIDTH 500
#define SCREEN_HEIGHT 600
#define TRUCK_SPEED 5
#define ROAD_SCROLL_SPEED 4
#define ROAD_LEFT_BOUND 90
#define ROAD_RIGHT_BOUND 450
#define OBSTACLE_COUNT 3
#define COLLECTIBLE_COUNT 5
#define MIN_OBSTACLE_GAP 200
#define LANE_COUNT 3
#define LANE_WIDTH ((ROAD_RIGHT_BOUND - ROAD_LEFT_BOUND) / LANE_COUNT)
#define TARGET_FPS 60
#define BREAD_GOAL 100

SDL_Texture *collectibleTexture;
SDL_Rect collectibles[COLLECTIBLE_COUNT];
int collectiblesCollected = 0;//Global collectibles counter.

// x position that centres an object of width w in a random lane
static int randomLaneX(int w) {
    int lane = rand() % LANE_COUNT;
    return ROAD_LEFT_BOUND + lane * LANE_WIDTH + (LANE_WIDTH - w) / 2;
}

static void respawnCar(SDL_Rect *car, int extraOffset) {
    car->w = 64;
    car->h = 64;
    car->x = randomLaneX(car->w);
    car->y = -car->h - extraOffset - rand() % SCREEN_HEIGHT;
}

static void respawnCollectible(SDL_Rect *c) {
    c->w = 32;
    c->h = 32;
    c->x = randomLaneX(c->w);
    c->y = -c->h - rand() % SCREEN_HEIGHT;
}

void renderText(SDL_Renderer *renderer, TTF_Font *font, const char *text, SDL_Color textColor, SDL_Color outlineColor, int x, int y) {
    (void)outlineColor;
    if (!font) return;
    SDL_Surface *textSurface = TTF_RenderText_Solid(font, text, textColor);
    if (!textSurface) return;
    SDL_Texture *textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    if (textTexture) {
        SDL_Rect textRect = {x, y, textSurface->w, textSurface->h};
        SDL_RenderCopy(renderer, textTexture, NULL, &textRect);
        SDL_DestroyTexture(textTexture);
    }
    SDL_FreeSurface(textSurface);
}

void resetGame(bool *gameStarted, bool *collision, SDL_Rect *truckRect, SDL_Rect obstacles[], SDL_Rect collectibles[],SDL_Rect obstacle1[]) {
    *gameStarted = false;
    *collision = false;
    collectiblesCollected = 0;

    truckRect->x = (SCREEN_WIDTH - truckRect->w) / 2;
    truckRect->y = SCREEN_HEIGHT - truckRect->h - 20;

    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        respawnCar(&obstacles[i], i * MIN_OBSTACLE_GAP);
        respawnCar(&obstacle1[i], i * MIN_OBSTACLE_GAP + MIN_OBSTACLE_GAP / 2);
    }
    for (int i = 0; i < COLLECTIBLE_COUNT; i++) {
        bool validPlacement = false;
        while (!validPlacement) {
            respawnCollectible(&collectibles[i]);
            validPlacement = true;
            for (int j = 0; j < OBSTACLE_COUNT; j++) {
                if (SDL_HasIntersection(&collectibles[i], &obstacles[j]) ||
                    SDL_HasIntersection(&collectibles[i], &obstacle1[j])) {
                    validPlacement = false;
                    break;
                }
            }
        }
    }
}

int main(void) {
    // Load assets relative to the executable, not the current directory
    char *basePath = SDL_GetBasePath();
    if (basePath) {
        if (chdir(basePath) != 0) perror("chdir");
        SDL_free(basePath);
    }
    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (TTF_Init() != 0) fprintf(stderr, "TTF_Init: %s\n", TTF_GetError());
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);

    SDL_Window *window = SDL_CreateWindow("Bread-Route", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        return 1;
    }
    // Keep drawing in 500x600 game coordinates; SDL scales and letterboxes on resize
    SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) != 0)
        fprintf(stderr, "Mix_OpenAudio: %s\n", Mix_GetError());
    Mix_VolumeMusic(MIX_MAX_VOLUME / 2);
    Mix_Music *music = Mix_LoadMUS("music.wav");
    if (!music) fprintf(stderr, "music.wav: %s\n", Mix_GetError());
    else Mix_PlayMusic(music, -1);

    SDL_Texture *bgTexture = IMG_LoadTexture(renderer, "road.png");
    SDL_Texture *truckTexture = IMG_LoadTexture(renderer, "truck.png");
    SDL_Texture *obstacleTexture = IMG_LoadTexture(renderer, "obstacle.png");
    collectibleTexture = IMG_LoadTexture(renderer, "image.png");
    SDL_Texture *obstacle1Texture = IMG_LoadTexture(renderer, "cars(1).png");
    if (!bgTexture || !truckTexture || !obstacleTexture || !collectibleTexture || !obstacle1Texture)
        fprintf(stderr, "Failed to load an image: %s\n", IMG_GetError());

    Mix_Chunk *sound = Mix_LoadWAV("sound.wav");
    TTF_Font *font = TTF_OpenFont("arcade.ttf", 30);
    TTF_Font *font1 = TTF_OpenFont("arcade.ttf", 20);
    if (!font || !font1) fprintf(stderr, "arcade.ttf: %s\n", TTF_GetError());

    SDL_Color textColor = {255, 255, 255, 255};
    SDL_Color outlineColor = {0, 0, 0, 255};

    bool running = true, gameStarted = false, collision = false;
    SDL_Event event;
    SDL_Rect truckRect = {SCREEN_WIDTH / 2 - 32, SCREEN_HEIGHT - 100, 64, 80};
    SDL_Rect obstacles[OBSTACLE_COUNT];
    SDL_Rect obstacle1[OBSTACLE_COUNT];
    resetGame(&gameStarted, &collision, &truckRect, obstacles, collectibles, obstacle1);

    int roadY = 0;
    const Uint32 frameMs = 1000 / TARGET_FPS;

    while (running) {
        Uint32 frameStart = SDL_GetTicks();

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                if (event.key.keysym.sym == SDLK_ESCAPE) running = false;
                if (event.key.keysym.sym == SDLK_RETURN) {
                    if (collision) {
                        resetGame(&gameStarted, &collision, &truckRect, obstacles, collectibles, obstacle1);
                    } else if (!gameStarted) {
                        gameStarted = true;
                        Mix_ResumeMusic();
                    }
                }
            }
        }

        if (gameStarted && !collision) {
            // Smooth movement while arrow keys are held
            const Uint8 *keys = SDL_GetKeyboardState(NULL);
            if (keys[SDL_SCANCODE_LEFT])  truckRect.x -= TRUCK_SPEED;
            if (keys[SDL_SCANCODE_RIGHT]) truckRect.x += TRUCK_SPEED;
            if (truckRect.x < ROAD_LEFT_BOUND) truckRect.x = ROAD_LEFT_BOUND;
            if (truckRect.x + truckRect.w > ROAD_RIGHT_BOUND) truckRect.x = ROAD_RIGHT_BOUND - truckRect.w;

            roadY += ROAD_SCROLL_SPEED;
            if (roadY >= SCREEN_HEIGHT) roadY = 0;

            for (int i = 0; i < OBSTACLE_COUNT; i++) {
                obstacles[i].y += ROAD_SCROLL_SPEED;
                obstacle1[i].y += ROAD_SCROLL_SPEED;
                if (obstacles[i].y > SCREEN_HEIGHT) respawnCar(&obstacles[i], MIN_OBSTACLE_GAP);
                if (obstacle1[i].y > SCREEN_HEIGHT) respawnCar(&obstacle1[i], MIN_OBSTACLE_GAP);

                if (SDL_HasIntersection(&truckRect, &obstacles[i]) ||
                    SDL_HasIntersection(&truckRect, &obstacle1[i])) {
                    collision = true;
                    Mix_PauseMusic();
                }
            }

            for (int i = 0; i < COLLECTIBLE_COUNT; i++) {
                if (collectiblesCollected >= BREAD_GOAL) break;
                collectibles[i].y += ROAD_SCROLL_SPEED;
                if (collectibles[i].y > SCREEN_HEIGHT) respawnCollectible(&collectibles[i]);
                if (SDL_HasIntersection(&truckRect, &collectibles[i])) {
                    respawnCollectible(&collectibles[i]);
                    collectiblesCollected++;
                    if (sound) Mix_PlayChannel(-1, sound, 0);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, bgTexture, NULL, &(SDL_Rect){0, roadY - SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT});
        SDL_RenderCopy(renderer, bgTexture, NULL, &(SDL_Rect){0, roadY, SCREEN_WIDTH, SCREEN_HEIGHT});

        for (int i = 0; i < OBSTACLE_COUNT; i++) SDL_RenderCopy(renderer, obstacleTexture, NULL, &obstacles[i]);
        for (int i = 0; i < OBSTACLE_COUNT; i++) SDL_RenderCopy(renderer, obstacle1Texture, NULL, &obstacle1[i]);
        if (collectiblesCollected < BREAD_GOAL)
            for (int i = 0; i < COLLECTIBLE_COUNT; i++) SDL_RenderCopy(renderer, collectibleTexture, NULL, &collectibles[i]);
        SDL_RenderCopy(renderer, truckTexture, NULL, &truckRect);

        if (!gameStarted) {
            renderText(renderer, font1, "OH-NO, Your Delivery Truck Dropped Bread on its way!", textColor, outlineColor, 25, 350);
            renderText(renderer, font1, "Avoid Obstacles and collect Bread_Hit enter to start!", textColor, outlineColor, 25, 375);
            renderText(renderer, font1, "Mission-1: Collect 100 bread", textColor, outlineColor, 25, 400);
        }
        if (collision) {
            renderText(renderer, font1, "Game Over! Hit ENTER to Restart", textColor, outlineColor, 25, 350);
            if (collectiblesCollected < BREAD_GOAL) {
                renderText(renderer, font, "Mission Failed:", textColor, outlineColor, 25, 375);
                renderText(renderer, font, "PLease Collect 100 Bread", textColor, outlineColor, 25, 405);
            }
        }
        char scoreText[50];
        snprintf(scoreText, sizeof scoreText, "Bread Collected: %d", collectiblesCollected);
        renderText(renderer, font, scoreText, textColor, outlineColor, 20, 20);

        SDL_RenderPresent(renderer);

        // Frame cap in case vsync isn't available
        Uint32 elapsed = SDL_GetTicks() - frameStart;
        if (elapsed < frameMs) SDL_Delay(frameMs - elapsed);
    }

    if (font) TTF_CloseFont(font);
    if (font1) TTF_CloseFont(font1);
    if (sound) Mix_FreeChunk(sound);
    if (music) Mix_FreeMusic(music);
    SDL_DestroyTexture(bgTexture);
    SDL_DestroyTexture(truckTexture);
    SDL_DestroyTexture(obstacleTexture);
    SDL_DestroyTexture(obstacle1Texture);
    SDL_DestroyTexture(collectibleTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    Mix_CloseAudio();
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return 0;
}
