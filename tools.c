#include "tools.h"
//defining draw dot function to draw a filled circle at a point 
void draw_dot(SDL_Renderer *ren, float x, float y, float radius, SDL_Color color) {
    SDL_SetRenderDrawColor(ren, color.r, color.g, color.b, color.a);
    for (float dy = -radius; dy <= radius; dy++) {
        for (float dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                SDL_RenderPoint(ren, x + dx, y + dy);
            }
        }
    }
}
//defining another function to draw a smooth line between two points
void draw_pen_stroke(SDL_Renderer *ren, float x1, float y1, float x2, float y2, float radius, SDL_Color color) {
    float dx       = x2 - x1;
    float dy       = y2 - y1;
    float distance = SDL_sqrtf(dx * dx + dy * dy);
    int   steps    = (int)distance;

    for (int i = 0; i <= steps; i++) {
        float t  = (steps == 0) ? 0 : (float)i / steps;
        float px = x1 + t * dx;
        float py = y1 + t * dy;
        draw_dot(ren, px, py, radius, color);
    }
}
//defining another function to erase along a path by drawing white
void erase_stroke(SDL_Renderer *ren, float x1, float y1, float x2, float y2, float radius) {
    float dx       = x2 - x1;
    float dy       = y2 - y1;
    float distance = SDL_sqrtf(dx * dx + dy * dy);
    int   steps    = (int)distance;

    for (int i = 0; i <= steps; i++) {
        float t  = (steps == 0) ? 0 : (float)i / steps;
        float px = x1 + t * dx;
        float py = y1 + t * dy;
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        for (float dy2 = -radius; dy2 <= radius; dy2++) {
            for (float dx2 = -radius; dx2 <= radius; dx2++) {
                if (dx2 * dx2 + dy2 * dy2 <= radius * radius) {
                    SDL_RenderPoint(ren, px + dx2, py + dy2);
                }
            }
        }
    }
}
