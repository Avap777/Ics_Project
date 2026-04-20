#include <stdio.h>
#include <SDL3/SDL.h>
#include <stdbool.h>
#include "color_picker.h"
#include "buttons.h"
#include "tools.h"
#include "shapes.h"
#include "save.h"
#define TOOLBAR_HEIGHT 82
#define BTN_Y    6.0f
#define BTN_H    70.0f
#define BTN_W    70.0f
#define BTN_GAP  12.0f
#define BTN_START 6.0f
#define UNDO_MAX 20
//Samyak's code
typedef struct{
    SDL_Texture *snapshots[UNDO_MAX];                   //creaing an array that holds up to 20 photos of the canvas
    int          top;   
    int          count; 
} UndoStack;
static void undo_push(SDL_Renderer *ren, UndoStack *us, SDL_Texture *canvas, int w, int h) {           //to push a snapshot on top of stack
    SDL_Texture *snap = SDL_CreateTexture(ren,
        SDL_PIXELFORMAT_RGBA8888,                            // each pixel stores Red, Green, Blue and Alpha values, 8 bits each
        SDL_TEXTUREACCESS_TARGET,
        w, h);                                               //creates new canvas
    if (!snap) return;

    
    SDL_SetRenderTarget(ren, snap);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_RenderClear(ren);
    SDL_RenderTexture(ren, canvas, NULL, NULL);
    SDL_SetRenderTarget(ren, NULL);                           //copies current canvas on it

    
    us->top = (us->top + 1) % UNDO_MAX;

    
    if (us->snapshots[us->top]){
        SDL_DestroyTexture(us->snapshots[us->top]);              //deletes old snapshot is if slot was already used
    }
    us->snapshots[us->top] = snap;
    if (us->count < UNDO_MAX) us->count++;                       //stores new snapshot and increases count
}


static bool undo_pop(SDL_Renderer *ren, UndoStack *us, SDL_Texture *canvas){                       //to pop the newest snapshot
    if (us->count == 0) return false;

    SDL_Texture *snap = us->snapshots[us->top];
    us->snapshots[us->top] = NULL;
    us->top = (us->top - 1 + UNDO_MAX) % UNDO_MAX;
    us->count--;

    SDL_SetRenderTarget(ren, canvas);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_RenderClear(ren);
    SDL_RenderTexture(ren, snap, NULL, NULL);
    SDL_SetRenderTarget(ren, NULL);

    SDL_DestroyTexture(snap);
    return true;
}


static void undo_destroy(UndoStack *us){                        //to destroy all snapshots when program closes
    for (int i = 0; i < UNDO_MAX; i++){
        if (us->snapshots[i]) {
            SDL_DestroyTexture(us->snapshots[i]);
            us->snapshots[i] = NULL;
        }
    }
}

//Abhiraj's Part
int main(int argc, char* argv[]){
    if (!SDL_Init(SDL_INIT_VIDEO)){                    //iniitaializing the window
        printf("SDL Init Failed: %s\n", SDL_GetError());
        return 1;
    }
    int display_count = 0;
    SDL_DisplayID *displays = SDL_GetDisplays(&display_count);//getting the information about the display
    if (!displays || display_count == 0){
        printf("Could not get displays: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(displays[0]);
    if (!mode){
        printf("Could not get display mode: %s\n", SDL_GetError());
        SDL_free(displays);
        SDL_Quit();
        return 1;
    }
    int w = mode->w;                                      //variable for storing the width of the screen
    int h = mode->h;                                      //variable for storing the height of the screen
    SDL_free(displays);                                   //terminating the display pointer after using it
    SDL_Window *window = SDL_CreateWindow("ICS PROJECT", w, h, SDL_WINDOW_FULLSCREEN);//creating the window pointer
    if (!window){
        printf("Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer){
        printf("Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    //here we are creating a space for different icons in the form of rectangular box
    SDL_FRect pencil_btn   = {BTN_START + 0 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect eraser_btn   = {BTN_START + 1 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect line_btn     = {BTN_START + 2 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect rect_btn     = {BTN_START + 3 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect square_btn   = {BTN_START + 4 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect circle_btn   = {BTN_START + 5 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};
    SDL_FRect triangle_btn = {BTN_START + 6 * (BTN_W + BTN_GAP), BTN_Y, BTN_W, BTN_H};

//Avadoot's code  
#define SLOT_BTN_W  44.0f
#define SLOT_BTN_H  32.0f
#define SLOT_GAP     6.0f
#define SLOT_PAIR_W (SLOT_BTN_W * 2 + SLOT_GAP)   
#define SLOT_PANEL_X 895.0f
#define SLOT_PANEL_Y  24.0f
  
    SDL_FRect save_btn[SAVE_SLOT_COUNT];
    SDL_FRect load_btn[SAVE_SLOT_COUNT];
    for (int si = 0; si < SAVE_SLOT_COUNT; si++){
        float px = SLOT_PANEL_X + si * (SLOT_PAIR_W + 10.0f);
        save_btn[si] = (SDL_FRect){ px,SLOT_PANEL_Y,SLOT_BTN_W, SLOT_BTN_H };
        load_btn[si] = (SDL_FRect){ px + SLOT_BTN_W + SLOT_GAP, SLOT_PANEL_Y,SLOT_BTN_W, SLOT_BTN_H };
    }
    ColorPicker color_picker;
    color_picker_init(&color_picker, TOOLBAR_HEIGHT);

    ShapeTool current_shape = SHAPE_LINE;
    float shape_start_x = 0, shape_start_y = 0;
    bool  shape_drawing = false;
    
    //Abhiarj's Part
    //here we have imported the images in the form of bmp format for different icons
    SDL_Texture *pencil_icon = load_icon(renderer, "pencil.bmp");
    SDL_Texture *eraser_icon = load_icon(renderer, "eraser.bmp");
    SDL_Texture *save_icon = load_icon(renderer, "save.bmp");
    SDL_Texture *open_icon = load_icon(renderer, "open.bmp");
    SDL_Texture *line_icon = load_icon(renderer, "line.bmp");
    SDL_Texture *rectangle_icon = load_icon(renderer, "rectangle1.bmp");
    SDL_Texture *square_icon = load_icon(renderer, "square.bmp");
    SDL_Texture *circle_icon = load_icon(renderer, "circle.bmp");
    SDL_Texture *triangle_icon = load_icon(renderer, "triangle.bmp");
    
    bool has_save[SAVE_SLOT_COUNT];
    char slot_path[SAVE_SLOT_COUNT][32];
    for (int si = 0; si < SAVE_SLOT_COUNT; si++){
        save_slot_path(si, slot_path[si], 32);
        has_save[si] = save_file_exists(slot_path[si]);
    }
    
    int  notify_timer   = 0;
    bool notify_is_save = true;
    int  notify_slot    = 0;  

    //Abhiraj's Code
    //Here we are creating the canvs for our window on which the drawing will be done
    SDL_Texture *canvas = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (!canvas){
        printf("Canvas texture creation failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderTarget(renderer, canvas);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderTarget(renderer, NULL);
    
    SDL_Texture *preview_canvas = SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
    SDL_SetRenderTarget(renderer, preview_canvas);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    SDL_SetRenderTarget(renderer, NULL);

    UndoStack undo = {{0}, -1, 0};                                 //initialising undostack structure  
    
    Tool      current_tool = TOOL_PENCIL;
    SDL_Color draw_color   = {20, 20, 20, 255};
    float     brush_size   = 3.0f;   
    float     last_x = 0, last_y = 0;
    bool      is_drawing = false;
    bool      running    = true;
    SDL_Event event;

    while (running){
        //Abhiraj's Part
        //Here we are handling the input from the keyboard and mouse
        while (SDL_PollEvent(&event)){
            if (event.type == SDL_EVENT_QUIT){        //when we will press the cros button the window will be closed
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE){    //giving the condition to window to exit when escape function is pressed
                    running = false;
                }
                //Samyak's and Avadoot's Part
                if (event.key.key == SDLK_Z &&(event.key.mod & SDL_KMOD_CTRL)){            //calling undo_pop
                    undo_pop(renderer, &undo, canvas);
                }
                if (event.key.key == SDLK_S &&(event.key.mod & SDL_KMOD_CTRL)){
                    if (save_canvas_to_file(renderer, canvas, w, h, slot_path[0])){
                        has_save[0]    = true;
                        notify_timer   = 90;
                        notify_is_save = true;
                        notify_slot    = 0;
                    }
                }                
                if (event.key.key == SDLK_O &&(event.key.mod & SDL_KMOD_CTRL)){
                    if (has_save[0]){
                        undo_push(renderer, &undo, canvas, w, h);
                        if (load_canvas_from_file(renderer, canvas, slot_path[0])){
                            notify_timer   = 90;
                            notify_is_save = false;
                            notify_slot    = 0;
                        }
                    }
                }   
                if (event.key.key == SDLK_LEFTBRACKET){                                      //changing brush size
                    brush_size -= 1.0f;
                    if (brush_size < 1.0f) brush_size = 1.0f;
                }
                if (event.key.key == SDLK_RIGHTBRACKET){
                    brush_size += 1.0f;
                    if (brush_size > 50.0f) brush_size = 50.0f;
                }
            }
            //Abhiraj's Part
            //getting the coordinates of the mouse pointer and saving them in a variable for real time use
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN){
                float mx = event.button.x;
                float my = event.button.y;
                //Vedant's Part
                if (color_picker_handle_event(&color_picker, &event, &draw_color))
                    continue;
                if (mx >= pencil_btn.x && mx <= pencil_btn.x + pencil_btn.w &&
                    my >= pencil_btn.y && my <= pencil_btn.y + pencil_btn.h)
                    current_tool = TOOL_PENCIL;
                if (mx >= eraser_btn.x && mx <= eraser_btn.x + eraser_btn.w &&
                    my >= eraser_btn.y && my <= eraser_btn.y + eraser_btn.h)
                    current_tool = TOOL_ERASER;
                if (mx >= line_btn.x && mx <= line_btn.x + line_btn.w &&
                    my >= line_btn.y && my <= line_btn.y + line_btn.h)
                { current_tool = TOOL_SHAPE; current_shape = SHAPE_LINE; }
                if (mx >= rect_btn.x && mx <= rect_btn.x + rect_btn.w &&
                    my >= rect_btn.y && my <= rect_btn.y + rect_btn.h)
                { current_tool = TOOL_SHAPE; current_shape = SHAPE_RECTANGLE; }
                if (mx >= square_btn.x && mx <= square_btn.x + square_btn.w &&
                    my >= square_btn.y && my <= square_btn.y + square_btn.h)
                { current_tool = TOOL_SHAPE; current_shape = SHAPE_SQUARE; }
                if (mx >= circle_btn.x && mx <= circle_btn.x + circle_btn.w &&
                    my >= circle_btn.y && my <= circle_btn.y + circle_btn.h)
                { current_tool = TOOL_SHAPE; current_shape = SHAPE_CIRCLE; }
                if (mx >= triangle_btn.x && mx <= triangle_btn.x + triangle_btn.w &&
                    my >= triangle_btn.y && my <= triangle_btn.y + triangle_btn.h)
                { current_tool = TOOL_SHAPE; current_shape = SHAPE_TRIANGLE; }
                
                {//Avadhoot part
                    bool handled = false;
                    for (int si = 0; si < SAVE_SLOT_COUNT && !handled; si++){
                        
                        if (mx >= save_btn[si].x && mx <= save_btn[si].x + save_btn[si].w &&
                            my >= save_btn[si].y && my <= save_btn[si].y + save_btn[si].h) {
                            if (save_canvas_to_file(renderer, canvas, w, h, slot_path[si])){
                                has_save[si]   = true;
                                notify_timer   = 90;
                                notify_is_save = true;
                                notify_slot    = si;
                            }
                            handled = true;
                        }
                        
                        if (!handled &&mx >= load_btn[si].x && mx <= load_btn[si].x + load_btn[si].w &&my >= load_btn[si].y && my <= load_btn[si].y + load_btn[si].h){
                            if (has_save[si]){
                                undo_push(renderer, &undo, canvas, w, h);
                                if (load_canvas_from_file(renderer, canvas, slot_path[si])){
                                    notify_timer   = 90;
                                    notify_is_save = false;
                                    notify_slot    = si;
                                }
                            }
                            handled = true;
                        }
                    }
                    if (handled) continue;
                }
                if (my > TOOLBAR_HEIGHT){
                    if (current_tool == TOOL_SHAPE){
                        undo_push(renderer, &undo, canvas, w, h);
                        shape_drawing = true;
                        shape_start_x = mx;
                        shape_start_y = my;
                    }
                    else{ 
                        undo_push(renderer, &undo, canvas, w, h);
                        is_drawing = true;
                        last_x = mx;
                        last_y = my;
                    }
                }
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP){
                if (current_tool == TOOL_SHAPE && shape_drawing){
                    float mx = event.button.x;
                    float my = event.button.y;
                    SDL_SetRenderTarget(renderer, canvas);
                    switch (current_shape){
                        case SHAPE_LINE:      draw_line(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                        case SHAPE_RECTANGLE: draw_rectangle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                        case SHAPE_SQUARE:    draw_square(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                        case SHAPE_CIRCLE:    draw_circle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                        case SHAPE_TRIANGLE:  draw_triangle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                        default: break;
                    }
                    SDL_SetRenderTarget(renderer, NULL);
                    shape_drawing = false;
                }
                is_drawing = false;
            }
            if (event.type == SDL_EVENT_MOUSE_MOTION && (is_drawing || shape_drawing)){
                float mx = event.motion.x;
                float my = event.motion.y;
                //Abhiraj's Part
                if (my > TOOLBAR_HEIGHT){
                    SDL_SetRenderTarget(renderer, canvas);
                    if (current_tool == TOOL_PENCIL && is_drawing)
                        draw_pen_stroke(renderer, last_x, last_y, mx, my, brush_size, draw_color);
                    if (current_tool == TOOL_ERASER && is_drawing)
                        erase_stroke(renderer, last_x, last_y, mx, my, brush_size * 4.0f);
                    SDL_SetRenderTarget(renderer, NULL);

                    if (current_tool == TOOL_SHAPE && shape_drawing){
                        SDL_SetRenderTarget(renderer, preview_canvas);
                        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
                        SDL_RenderClear(renderer);
                        switch (current_shape){
                            case SHAPE_LINE:draw_line(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                            case SHAPE_RECTANGLE: draw_rectangle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                            case SHAPE_SQUARE:draw_square(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                            case SHAPE_CIRCLE:draw_circle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                            case SHAPE_TRIANGLE:draw_triangle(renderer, shape_start_x, shape_start_y, mx, my, draw_color); break;
                            default: break;
                        }
                        SDL_SetRenderTarget(renderer, NULL);
                    }
                }
                last_x = mx;
                last_y = my;
            }
        }

        
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, canvas, NULL, NULL);

        if (shape_drawing){
            SDL_SetTextureBlendMode(preview_canvas, SDL_BLENDMODE_BLEND);
            SDL_RenderTexture(renderer, preview_canvas, NULL, NULL);
        }

        
        SDL_SetRenderDrawColor(renderer, 220, 220, 220, 255);
        SDL_FRect toolbar = {0, 0, w, TOOLBAR_HEIGHT};
        SDL_RenderFillRect(renderer, &toolbar);

        
        SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
        SDL_RenderLine(renderer, 0, TOOLBAR_HEIGHT, w, TOOLBAR_HEIGHT);


        SDL_SetRenderDrawColor(renderer, 70, 130, 255, 255);
        if (current_tool == TOOL_PENCIL)   SDL_RenderRect(renderer, &pencil_btn);
        if (current_tool == TOOL_ERASER)   SDL_RenderRect(renderer, &eraser_btn);
        if (current_tool == TOOL_SHAPE && current_shape == SHAPE_LINE)      SDL_RenderRect(renderer, &line_btn);
        if (current_tool == TOOL_SHAPE && current_shape == SHAPE_RECTANGLE) SDL_RenderRect(renderer, &rect_btn);
        if (current_tool == TOOL_SHAPE && current_shape == SHAPE_SQUARE)    SDL_RenderRect(renderer, &square_btn);
        if (current_tool == TOOL_SHAPE && current_shape == SHAPE_CIRCLE)    SDL_RenderRect(renderer, &circle_btn);
        if (current_tool == TOOL_SHAPE && current_shape == SHAPE_TRIANGLE)  SDL_RenderRect(renderer, &triangle_btn);
//Abhiraj's part
//Here we are overwriting the bmp image on the respesctive section of the tool
        draw_icon_on_button(renderer, pencil_btn, pencil_icon);
        draw_icon_on_button(renderer, eraser_btn, eraser_icon);
        draw_icon_on_button(renderer, line_btn, line_icon);
        draw_icon_on_button(renderer, rect_btn,rectangle_icon);
        draw_icon_on_button(renderer, square_btn,square_icon);
        draw_icon_on_button(renderer, circle_btn,circle_icon);
        draw_icon_on_button(renderer, triangle_btn,triangle_icon);

        {
            float sep_x = SLOT_PANEL_X - 10.0f;
            SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
            SDL_RenderLine(renderer, sep_x, 8, sep_x, TOOLBAR_HEIGHT - 8);
        }

        
        static const unsigned char digit_seg[10][5] ={
            {0b111,0b101,0b101,0b101,0b111}, /* 0 */
            {0b010,0b110,0b010,0b010,0b111}, /* 1 */
            {0b111,0b001,0b111,0b100,0b111}, /* 2 */
            {0b111,0b001,0b111,0b001,0b111}, /* 3 */
            {0b101,0b101,0b111,0b001,0b001}, /* 4 */
            {0b111,0b100,0b111,0b001,0b111}, /* 5 */
            {0b111,0b100,0b111,0b101,0b111}, /* 6 */
            {0b111,0b001,0b001,0b001,0b001}, /* 7 */
            {0b111,0b101,0b111,0b101,0b111}, /* 8 */
            {0b111,0b101,0b111,0b001,0b111}, /* 9 */
        };
//Avadhoot part
        for (int si = 0; si < SAVE_SLOT_COUNT; si++){

            
            SDL_SetRenderDrawColor(renderer, 210, 235, 210, 255);
            SDL_RenderFillRect(renderer, &save_btn[si]);
            SDL_SetRenderDrawColor(renderer, 80, 160, 80, 255);
            SDL_RenderRect(renderer, &save_btn[si]);
            
            if (save_icon){
                float pad = 4.0f;
                SDL_FRect ir = { save_btn[si].x + pad, save_btn[si].y + pad,
                                 save_btn[si].w - pad*2, save_btn[si].h - pad*2 - 10.0f };
                SDL_RenderTexture(renderer, save_icon, NULL, &ir);
            }
            
            {
                int digit = si + 1;
                float tx = save_btn[si].x + save_btn[si].w/2 - 4.0f;
                float ty = save_btn[si].y + save_btn[si].h - 11.0f;
                SDL_SetRenderDrawColor(renderer, 30, 100, 30, 255);
                for (int row = 0; row < 5; row++)
                    for (int col = 0; col < 3; col++)
                        if (digit_seg[digit][row] & (0b100 >> col)) {
                            SDL_FRect px = {tx + col*2, ty + row*2, 2, 2};
                            SDL_RenderFillRect(renderer, &px);
                        }
            }

            
            bool slot_exists = has_save[si];
            
            Uint8 lb_r = slot_exists ? 210 : 180;
            Uint8 lb_g = slot_exists ? 220 : 180;
            Uint8 lb_b = slot_exists ? 240 : 180;
            SDL_SetRenderDrawColor(renderer, lb_r, lb_g, lb_b, 255);
            SDL_RenderFillRect(renderer, &load_btn[si]);
            SDL_SetRenderDrawColor(renderer, slot_exists ? 60 : 140,
                                             slot_exists ? 100 : 140,
                                             slot_exists ? 180 : 140, 255);
            SDL_RenderRect(renderer, &load_btn[si]);
        
            if (open_icon){
                SDL_SetTextureAlphaMod(open_icon, slot_exists ? 255 : 100);
                float pad = 4.0f;
                SDL_FRect ir = { load_btn[si].x + pad, load_btn[si].y + pad,
                                 load_btn[si].w - pad*2, load_btn[si].h - pad*2 - 10.0f };
                SDL_RenderTexture(renderer, open_icon, NULL, &ir);
                SDL_SetTextureAlphaMod(open_icon, 255);
            }
            
            {
                int digit = si + 1;
                float tx = load_btn[si].x + load_btn[si].w/2 - 4.0f;
                float ty = load_btn[si].y + load_btn[si].h - 11.0f;
                SDL_SetRenderDrawColor(renderer,
                    slot_exists ? 30 : 120,
                    slot_exists ? 60 : 120,
                    slot_exists ? 140 : 120, 255);
                for (int row = 0; row < 5; row++)
                    for (int col = 0; col < 3; col++)
                        if (digit_seg[digit][row] & (0b100 >> col)) {
                            SDL_FRect px = {tx + col*2, ty + row*2, 2, 2};
                            SDL_RenderFillRect(renderer, &px);
                        }
            }
        }

        
        if (notify_timer > 0){
            notify_timer--;
            float nw = 210.0f, nh = 36.0f;
            float nx = (w - nw) / 2.0f, ny = TOOLBAR_HEIGHT + 12.0f;
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 30, 30, 30, 210);
            SDL_FRect pill = {nx, ny, nw, nh};
            SDL_RenderFillRect(renderer, &pill);
            SDL_SetRenderDrawColor(renderer, notify_is_save ? 80 : 80,
                                             notify_is_save ? 200 : 160,
                                             notify_is_save ? 120 : 220, 255);
            SDL_RenderRect(renderer, &pill);
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

            
            static const unsigned char seg_upper[26][5] ={
                {0b111,0b101,0b111,0b101,0b101},{0b110,0b101,0b110,0b101,0b110},
                {0b111,0b100,0b100,0b100,0b111},{0b110,0b101,0b101,0b101,0b110},
                {0b111,0b100,0b111,0b100,0b111},{0b111,0b100,0b111,0b100,0b100},
                {0b111,0b100,0b101,0b101,0b111},{0b101,0b101,0b111,0b101,0b101},
                {0b111,0b010,0b010,0b010,0b111},{0b111,0b001,0b001,0b101,0b111},
                {0b101,0b110,0b100,0b110,0b101},{0b100,0b100,0b100,0b100,0b111},
                {0b101,0b111,0b101,0b101,0b101},{0b101,0b111,0b111,0b111,0b101},
                {0b111,0b101,0b101,0b101,0b111},{0b111,0b101,0b111,0b100,0b100},
                {0b111,0b101,0b101,0b111,0b011},{0b111,0b101,0b111,0b110,0b101},
                {0b111,0b100,0b111,0b001,0b111},{0b111,0b010,0b010,0b010,0b010},
                {0b101,0b101,0b101,0b101,0b111},{0b101,0b101,0b101,0b010,0b010},
                {0b101,0b101,0b111,0b111,0b101},{0b101,0b101,0b010,0b101,0b101},
                {0b101,0b101,0b010,0b010,0b010},{0b111,0b001,0b010,0b100,0b111},
            };
            char msg[16];
            SDL_snprintf(msg, sizeof(msg), "%s  S%d",
                notify_is_save ? "SAVED" : "LOADED", notify_slot + 1);
            int   msg_len = (int)SDL_strlen(msg);
            float cw      = 3*3 + 4.0f;
            float total   = 0;
            for (int ci = 0; msg[ci]; ci++)
                total += (msg[ci] == ' ') ? cw * 0.6f : cw;
            float tx0 = nx + (nw - total) / 2.0f;
            float ty0 = ny + (nh - 15.0f) / 2.0f;
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            float tx = tx0;
            for (int ci = 0; msg[ci]; ci++){
                if (msg[ci] == ' ') { tx += cw * 0.6f; continue; }
                int idx = msg[ci] - 'A';
                if (msg[ci] >= '0' && msg[ci] <= '9') {
                    int d = msg[ci] - '0';
                    for (int row = 0; row < 5; row++)
                        for (int col = 0; col < 3; col++)
                            if (digit_seg[d][row] & (0b100 >> col)) {
                                SDL_FRect px = {tx+col*3, ty0+row*3, 2, 2};
                                SDL_RenderFillRect(renderer, &px);
                            }
                }
                else if (idx >= 0 && idx < 26) {
                    for (int row = 0; row < 5; row++)
                        for (int col = 0; col < 3; col++)
                            if (seg_upper[idx][row] & (0b100 >> col)){
                                SDL_FRect px = {tx+col*3, ty0+row*3, 2, 2};
                                SDL_RenderFillRect(renderer, &px);
                            }
                }
                tx += cw;
            }
        }

        
        color_picker_draw(renderer, &color_picker, draw_color);

//setting the box displaying brush size        
        {
            float ind_x = w - 120.0f;
            float ind_y = TOOLBAR_HEIGHT / 2.0f;
            SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
            SDL_FRect ind_bg = {ind_x - 55, ind_y - 22, 110, 44};
            SDL_RenderFillRect(renderer, &ind_bg);
            SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
            SDL_RenderRect(renderer, &ind_bg);
            float display_r = brush_size;
            if (display_r > 20.0f) display_r = 20.0f;
            SDL_SetRenderDrawColor(renderer,
                draw_color.r, draw_color.g, draw_color.b, 255);
            for (float dy = -display_r; dy <= display_r; dy++){
                for (float dx = -display_r; dx <= display_r; dx++){
                    if (dx*dx + dy*dy <= display_r*display_r)
                        SDL_RenderPoint(renderer, ind_x + dx, ind_y + dy);
                }
            }
            char buf[8];
            SDL_snprintf(buf, sizeof(buf), "%d", (int)brush_size);
            float tx = ind_x + 26.0f;
            float ty = ind_y - 6.0f;
            SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
            for (int ci = 0; buf[ci]; ci++){
                int digit = buf[ci] - '0';
                static const unsigned char seg[10][5]={
                    {0b111,0b101,0b101,0b101,0b111}, // 0
                    {0b010,0b110,0b010,0b010,0b111}, // 1
                    {0b111,0b001,0b111,0b100,0b111}, // 2
                    {0b111,0b001,0b111,0b001,0b111}, // 3
                    {0b101,0b101,0b111,0b001,0b001}, // 4
                    {0b111,0b100,0b111,0b001,0b111}, // 5
                    {0b111,0b100,0b111,0b101,0b111}, // 6
                    {0b111,0b001,0b001,0b001,0b001}, // 7
                    {0b111,0b101,0b111,0b101,0b111}, // 8
                    {0b111,0b101,0b111,0b001,0b111}, // 9
                };
                for (int row = 0; row < 5; row++){
                    for (int col = 0; col < 3; col++){
                        if (seg[digit][row] & (0b100 >> col)){
                            SDL_FRect px = {tx + col*3, ty + row*3, 2, 2};
                            SDL_RenderFillRect(renderer, &px);
                        }
                    }
                }
                tx += 12.0f; 
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    //Here we are destroying the canvas
    undo_destroy(&undo);
    destroy_icon(pencil_icon);
    destroy_icon(eraser_icon);
    destroy_icon(save_icon);
    destroy_icon(open_icon);
    SDL_DestroyTexture(canvas);
    SDL_DestroyTexture(preview_canvas);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
