#ifndef TOOLS_H
#define TOOLS_H
#include <SDL3/SDL.h>
typedef enum {    //defining a enum
    TOOL_PENCIL,
    TOOL_ERASER,
    TOOL_SHAPE,
} Tool;           
//defining prototype of functions
void draw_dot(SDL_Renderer *ren, float x, float y, float radius, SDL_Color color);
void draw_pen_stroke(SDL_Renderer *ren, float x1, float y1, float x2, float y2, float radius, SDL_Color color);
void erase_stroke(SDL_Renderer *ren, float x1, float y1, float x2, float y2, float radius);
#endif
