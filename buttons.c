#include "buttons.h"

void draw_button(SDL_Renderer *ren, SDL_FRect rect) {
    // Shadow
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 40);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_FRect shadow = {rect.x + 2, rect.y + 2, rect.w, rect.h};
    SDL_RenderFillRect(ren, &shadow);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

    // Button fill
    SDL_SetRenderDrawColor(ren, 230, 230, 235, 255);
    SDL_RenderFillRect(ren, &rect);

    // Button border
    SDL_SetRenderDrawColor(ren, 160, 160, 170, 255);
    SDL_RenderRect(ren, &rect);
}