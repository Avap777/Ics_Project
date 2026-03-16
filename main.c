#include <stdio.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <stdbool.h>
#include "buttons.h"
#define TOOLBAR_HEIGHT 114
#define BTN_Y    12.0f
#define BTN_H    90.0f
#define BTN_W    90.0f
#define BTN_GAP  12.0f
#define BTN_START 16.0f

int main(int argc,char*argv[]){
    if(!SDL_Init(SDL_INIT_VIDEO)){
        printf("Falied %s",SDL_GetError());
        return 1;
    }
    int display_count = 0;
    SDL_DisplayID *displays = SDL_GetDisplays(&display_count);
    if (!displays || display_count == 0) {
        printf("Could not get displays: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(displays[0]);
    if (!mode) {
        printf("Could not get display mode: %s\n", SDL_GetError());
        SDL_free(displays);
        SDL_Quit();
        return 1;
    }

    int w = mode->w;
    int h = mode->h;
    SDL_free(displays);
    SDL_Window *window = SDL_CreateWindow(
        "ICS PROJECT",
        w,
        h,
        SDL_WINDOW_FULLSCREEN
    );
    SDL_Renderer *renderer =SDL_CreateRenderer(window,NULL);
    if (!renderer) {
        SDL_DestroyWindow(window); SDL_Quit(); return 1;
    }
    SDL_FRect pencil_btn = {BTN_START + 0 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect eraser_btn = {BTN_START + 1 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_Texture *pencil_icon = load_icon(renderer, "pencil.bmp");
    SDL_Texture *eraser_icon = load_icon(renderer, "eraser.bmp");
    bool running = true;
    SDL_Event event;
     while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                running = false;
            if (event.type == SDL_EVENT_KEY_DOWN)
                if (event.key.key == SDLK_ESCAPE)
                    running = false;
        }
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        SDL_FRect toolbar = {0, 0, w, TOOLBAR_HEIGHT};
        SDL_RenderFillRect(renderer, &toolbar);
        SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
        SDL_RenderLine(renderer, 0, TOOLBAR_HEIGHT, w, TOOLBAR_HEIGHT);
        draw_icon_on_button(renderer, pencil_btn, pencil_icon);
        draw_icon_on_button(renderer, eraser_btn, eraser_icon);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    destroy_icon(pencil_icon);
    destroy_icon(eraser_icon);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}