#include "shapes.h"
#include <math.h>

void draw_line(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);//draw the shape in selected color only
    SDL_RenderLine(ren, x1, y1, x2, y2);
}

void draw_rectangle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    float x = (x1 < x2) ? x1 : x2;//to get to the top left corner 
    float y = (y1 < y2) ? y1 : y2;
    float w = SDL_fabsf(x2 - x1);//fabsf is a library function of SDL3 , to get positive value of each dimension 
    float h = SDL_fabsf(y2 - y1);
    SDL_FRect rect = {x, y, w, h};//struct for a float rectangle
    SDL_RenderRect(ren, &rect);
}

void draw_square(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    float size = SDL_fabsf(x2 - x1);
    if (SDL_fabsf(y2 - y1) < size) size = SDL_fabsf(y2 - y1);//making sure smaller one is selected
    float x = (x1 < x2) ? x1 : x1 - size;
    float y = (y1 < y2) ? y1 : y1 - size;
    SDL_FRect rect = {x, y, size, size};//same size of both sides
    SDL_RenderRect(ren, &rect);
}

void draw_circle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    float dx = x2 - x1;
    float dy = y2 - y1;
    float radius = SDL_sqrtf(dx * dx + dy * dy);
    float cx = x1;
    float cy = y1;
    int steps = 360;
    for (int i = 0; i < steps; i++) {
        float angle1 = (float)i * (3.14159f / 180.0f);
        float angle2 = (float)(i + 1) * (3.14159f / 180.0f);
        SDL_RenderLine(ren,
            cx + radius * SDL_cosf(angle1),
            cy + radius * SDL_sinf(angle1),
            cx + radius * SDL_cosf(angle2),
            cy + radius * SDL_sinf(angle2));
    }
}

void draw_triangle(SDL_Renderer *ren, float x1, float y1, float x2, float y2, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    float tx1 = x1;
    float ty1 = y1;
    float tx2 = x2;
    float ty2 = y2;
    float tx3 = x1 - (x2 - x1);
    float ty3 = y2;
    SDL_RenderLine(ren, tx1, ty1, tx2, ty2);
    SDL_RenderLine(ren, tx2, ty2, tx3, ty3);
    SDL_RenderLine(ren, tx3, ty3, tx1, ty1);
}
