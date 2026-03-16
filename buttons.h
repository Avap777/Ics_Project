#ifndef BUTTONS_H
#define BUTTONS_H

#include <SDL3/SDL.h>
void draw_button(SDL_Renderer *ren, SDL_FRect rect);
SDL_Texture* load_icon(SDL_Renderer *ren, const char *filePath);
void draw_icon_on_button(SDL_Renderer *ren, SDL_FRect buttonRect, SDL_Texture *texture);
void destroy_icon(SDL_Texture *texture);

#endif