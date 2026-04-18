
#ifndef SAVE_H
#define SAVE_H

#include <SDL3/SDL.h>
#include <stdbool.h>

#define SAVE_SLOT_COUNT  3


void   save_slot_path(int slot, char *buf, int buf_size);


bool save_canvas_to_file(SDL_Renderer *renderer,
                         SDL_Texture  *canvas,
                         int           w,
                         int           h,
                         const char   *filepath);

bool load_canvas_from_file(SDL_Renderer *renderer,
                           SDL_Texture  *canvas,
                           const char   *filepath);


bool save_file_exists(const char *filepath);

#endif 
