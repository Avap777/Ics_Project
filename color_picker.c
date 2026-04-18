#include "color_picker.h"


#define SW_W       26.0f    
#define SW_H       26.0f    
#define SW_GAP      5.0f    
#define SW_START_X 600.0f   

// places all swatch rects in the toolbar
void color_picker_init(ColorPicker *cp, float toolbar_h) {
    // vertically center swatches in the toolbar
    float sw_y = (toolbar_h - SW_H) * 0.5f;
    for (int i = 0; i < PALETTE_COUNT; i++) {
        cp->swatch[i] = (SDL_FRect){
            SW_START_X + i * (SW_W + SW_GAP), 
            sw_y,                              
            SW_W, SW_H                         
        };
    }
}



bool color_picker_handle_event(ColorPicker *cp, SDL_Event *e, SDL_Color *out_color) {
    if (e->type != SDL_EVENT_MOUSE_BUTTON_DOWN) return false;
    if (e->button.button != SDL_BUTTON_LEFT)    return false;

    float mx = e->button.x;
    float my = e->button.y;

    for (int i = 0; i < PALETTE_COUNT; i++) {
        SDL_FRect *r = &cp->swatch[i];
        if (mx >= r->x && mx <= r->x + r->w &&
            my >= r->y && my <= r->y + r->h) {
            *out_color = PALETTE[i]; 
            return true;             
        }
    }
    return false;
}


void color_picker_draw(SDL_Renderer *ren, ColorPicker *cp, SDL_Color cur_color) {
    for (int i = 0; i < PALETTE_COUNT; i++) {
        
        SDL_SetRenderDrawColor(ren,
            PALETTE[i].r, PALETTE[i].g, PALETTE[i].b, 255);
        SDL_RenderFillRect(ren, &cp->swatch[i]);

        
        SDL_SetRenderDrawColor(ren, 140, 140, 150, 255);
        SDL_RenderRect(ren, &cp->swatch[i]);

        
        if (PALETTE[i].r == cur_color.r &&
            PALETTE[i].g == cur_color.g &&
            PALETTE[i].b == cur_color.b) {
            SDL_SetRenderDrawColor(ren, 70, 130, 220, 255);
            SDL_FRect hi = {
                cp->swatch[i].x - 2,
                cp->swatch[i].y - 2,
                cp->swatch[i].w + 4,
                cp->swatch[i].h + 4
            };
            SDL_RenderRect(ren, &hi);
        }
    }
}