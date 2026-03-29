#include <stdio.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <stdbool.h>
#include "buttons.h"
#include "tools.h"
#define TOOLBAR_HEIGHT 82
#define BTN_Y    6.0f
#define BTN_H    70.0f
#define BTN_W    70.0f
#define BTN_GAP  12.0f
#define BTN_START 6.0f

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
    SDL_Texture *canvas = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_TARGET,
        w, h
    );
    SDL_SetRenderTarget(renderer, canvas);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderTarget(renderer, NULL);
    Tool  current_tool = TOOL_PENCIL;
    float last_x       = 0;
    float last_y       = 0;
    bool  is_drawing   = false;
    bool running = true;
    SDL_Event event;
     while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                running = false;
            if (event.type == SDL_EVENT_KEY_DOWN)
                if (event.key.key == SDLK_ESCAPE)
                    running = false;
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                float mx = event.button.x;
                float my = event.button.y;
                if (mx >= pencil_btn.x && mx <= pencil_btn.x + pencil_btn.w &&
                    my >= pencil_btn.y && my <= pencil_btn.y + pencil_btn.h)
                    current_tool = TOOL_PENCIL;
                if (mx >= eraser_btn.x && mx <= eraser_btn.x + eraser_btn.w &&
                    my >= eraser_btn.y && my <= eraser_btn.y + eraser_btn.h)
                    current_tool = TOOL_ERASER;
                if (my > TOOLBAR_HEIGHT) {
                    is_drawing = true;
                    last_x = mx;
                    last_y = my;
                }
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP)
                is_drawing = false;
            if (event.type == SDL_EVENT_MOUSE_MOTION && is_drawing) {
                float mx = event.motion.x;
                float my = event.motion.y;

                if (my > TOOLBAR_HEIGHT) {
                    SDL_SetRenderTarget(renderer, canvas);
                    if (current_tool == TOOL_PENCIL)
                        draw_pen_stroke(renderer, last_x, last_y, mx, my, 3.0f);
                    if (current_tool == TOOL_ERASER)
                        erase_stroke(renderer, last_x, last_y, mx, my, 12.0f);
                        SDL_SetRenderTarget(renderer, NULL);
                }
                last_x = mx;
                last_y = my;
            }
        }
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, canvas, NULL, NULL);
        SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        SDL_FRect toolbar = {0, 0, w, TOOLBAR_HEIGHT};
        SDL_RenderFillRect(renderer, &toolbar);
        SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
        SDL_RenderLine(renderer, 0, TOOLBAR_HEIGHT, w, TOOLBAR_HEIGHT);
        SDL_SetRenderDrawColor(renderer, 70, 130, 255, 255);  //highlighting active tool
        if (current_tool == TOOL_PENCIL)
            SDL_RenderRect(renderer, &pencil_btn);
        if (current_tool == TOOL_ERASER)
            SDL_RenderRect(renderer, &eraser_btn);
        draw_icon_on_button(renderer, pencil_btn, pencil_icon);
        draw_icon_on_button(renderer, eraser_btn, eraser_icon);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    destroy_icon(pencil_icon);
    destroy_icon(eraser_icon);
    SDL_DestroyTexture(canvas);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}