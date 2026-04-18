#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void save_slot_path(int slot, char *buf, int buf_size)
{
    SDL_snprintf(buf, buf_size, "canvas_save_%d.bmp", slot + 1);
}
bool save_canvas_to_file(SDL_Renderer *renderer,
                         SDL_Texture  *canvas,
                         int           w,
                         int           h,
                         const char   *filepath)
{
    if (!renderer || !canvas || !filepath) {
        SDL_Log("save_canvas_to_file: NULL argument");
        return false;
    }
    SDL_Texture *readback = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!readback) {
        SDL_Log("save: create readback texture failed: %s", SDL_GetError());
        return false;
    }

    SDL_SetRenderTarget(renderer, readback);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, canvas, NULL, NULL);

    SDL_Rect full = {0, 0, w, h};
    SDL_Surface *surf = SDL_RenderReadPixels(renderer, &full);

    SDL_SetRenderTarget(renderer, NULL);
    SDL_DestroyTexture(readback);

    if (!surf) {
        SDL_Log("save: SDL_RenderReadPixels failed: %s", SDL_GetError());
        return false;
    }

    bool saved = SDL_SaveBMP(surf, filepath);
    SDL_DestroySurface(surf);

    if (!saved) {
        SDL_Log("save: SDL_SaveBMP to '%s' failed: %s", filepath, SDL_GetError());
        return false;
    }

    SDL_Log("Canvas saved → '%s'", filepath);
    return true;
}
bool load_canvas_from_file(SDL_Renderer *renderer,
                           SDL_Texture  *canvas,
                           const char   *filepath)
{
    if (!renderer || !canvas || !filepath) {
        SDL_Log("load_canvas_from_file: NULL argument");
        return false;
    }

    SDL_Surface *surf = SDL_LoadBMP(filepath);
    if (!surf) {
        SDL_Log("load: SDL_LoadBMP '%s' failed: %s", filepath, SDL_GetError());
        return false;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_DestroySurface(surf);
    if (!tex) {
        SDL_Log("load: create texture failed: %s", SDL_GetError());
        return false;
    }

    SDL_SetRenderTarget(renderer, canvas);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, tex, NULL, NULL);
    SDL_SetRenderTarget(renderer, NULL);

    SDL_DestroyTexture(tex);
    SDL_Log("Canvas loaded ← '%s'", filepath);
    return true;
}
bool save_file_exists(const char *filepath)
{
    if (!filepath) return false;
    FILE *f = fopen(filepath, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}

