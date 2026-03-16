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
SDL_Texture* load_icon(SDL_Renderer *ren, const char *filePath) {
    SDL_Surface *surface = SDL_LoadBMP(filePath);
    if (!surface) {
        SDL_Log("Failed to load icon '%s': %s", filePath, SDL_GetError());
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(ren, surface);
    SDL_DestroySurface(surface);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    return texture;
}

void draw_icon_on_button(SDL_Renderer *ren, SDL_FRect buttonRect, SDL_Texture *texture) {
    draw_button(ren, buttonRect);
    if (!texture) return;

    float padding = 8.0f;
    SDL_FRect iconRect = {
        buttonRect.x + padding,
        buttonRect.y + padding,
        buttonRect.w - (padding * 2),
        buttonRect.h - (padding * 2)
    };
    SDL_RenderTexture(ren, texture, NULL, &iconRect);
}

void destroy_icon(SDL_Texture *texture) {
    if (texture)
        SDL_DestroyTexture(texture);
}