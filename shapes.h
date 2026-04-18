#ifndef SHAPES_H
#define SHAPES_H

#include <SDL3/SDL.h>

typedef enum {
    SHAPE_NONE,
    SHAPE_LINE,
    SHAPE_RECTANGLE,
    SHAPE_SQUARE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeTool;

void draw_line(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color);
void draw_rectangle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color);
void draw_square(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color);
void draw_circle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color);
void draw_triangle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color);

#endif