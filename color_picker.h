#ifndef COLOR_PICKER_H
#define COLOR_PICKER_H

#include <SDL3/SDL.h>
#include <stdbool.h>

#define PALETTE_COUNT 9      

// preset colors
static const SDL_Color PALETTE[PALETTE_COUNT] = {
    {20,  20,  20,  255},   // black
    {220, 30,  30,  255},   // red
    {220, 120, 15,  255},   // orange
    {210, 175, 0,   255},   // yellow
    {30,  155, 45,  255},   // green
    {15,  90,  205, 255},   // blue
    {120, 30,  185, 255},   // purple
    {220, 55,  155, 255},   // pink
    {255, 255, 255, 255},   // white
};

typedef struct {
    SDL_FRect swatch[PALETTE_COUNT]; 
} ColorPicker;

void color_picker_init(ColorPicker *cp, float toolbar_h);
bool color_picker_handle_event(ColorPicker *cp, SDL_Event *e, SDL_Color *out_color);
void color_picker_draw(SDL_Renderer *ren, ColorPicker *cp, SDL_Color cur_color);

#endif