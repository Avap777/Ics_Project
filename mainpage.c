#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

#define WINDOW_WIDTH  1100
#define WINDOW_HEIGHT 680
#define TOOLBAR_HEIGHT 70
#define CANVAS_TOP    TOOLBAR_HEIGHT
#define PENCIL_SIZE   4
#define ERASER_SIZE   20

typedef enum {
    TOOL_PENCIL,
    TOOL_ERASER,
    TOOL_RECT,
    TOOL_CIRCLE,
    TOOL_TRIANGLE,
    TOOL_LINE
} Tool;

// ---- Surface drawing helpers ----

static void draw_circle_surface(SDL_Surface *surf, int cx, int cy, int radius, SDL_Color color) {
    Uint32 pixel = SDL_MapRGBA(SDL_GetPixelFormatDetails(surf->format), NULL,
                               color.r, color.g, color.b, color.a);
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx*dx + dy*dy <= radius*radius) {
                int px = cx + dx, py = cy + dy;
                if (px >= 0 && px < surf->w && py >= 0 && py < surf->h) {
                    ((Uint32 *)surf->pixels)[py * (surf->pitch / 4) + px] = pixel;
                }
            }
        }
    }
}

static void set_pixel(SDL_Surface *surf, int px, int py, Uint32 pixel) {
    if (px >= 0 && px < surf->w && py >= 0 && py < surf->h)
        ((Uint32 *)surf->pixels)[py * (surf->pitch / 4) + px] = pixel;
}

static void draw_line_surface(SDL_Surface *surf, int x0, int y0, int x1, int y1, SDL_Color color, int thickness) {
    int dx = x1 - x0, dy = y1 - y0;
    int steps = (int)SDL_sqrt((double)(dx*dx + dy*dy));
    if (steps == 0) steps = 1;
    for (int i = 0; i <= steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        draw_circle_surface(surf, x, y, thickness, color);
    }
}

static void draw_rect_outline(SDL_Surface *surf, int x0, int y0, int x1, int y1, SDL_Color color, int thickness) {
    int lx = (x0 < x1) ? x0 : x1;
    int rx = (x0 > x1) ? x0 : x1;
    int ty = (y0 < y1) ? y0 : y1;
    int by = (y0 > y1) ? y0 : y1;
    draw_line_surface(surf, lx, ty, rx, ty, color, thickness); // top
    draw_line_surface(surf, lx, by, rx, by, color, thickness); // bottom
    draw_line_surface(surf, lx, ty, lx, by, color, thickness); // left
    draw_line_surface(surf, rx, ty, rx, by, color, thickness); // right
}

static void draw_ellipse_outline(SDL_Surface *surf, int cx, int cy, int rx, int ry, SDL_Color color, int thickness) {
    Uint32 pixel = SDL_MapRGBA(SDL_GetPixelFormatDetails(surf->format), NULL,
                               color.r, color.g, color.b, color.a);
    // Midpoint ellipse outline, then thicken
    int steps = (int)(2.0 * M_PI * SDL_sqrt(((double)rx*rx + (double)ry*ry) / 2.0));
    if (steps < 100) steps = 100;
    for (int i = 0; i <= steps; i++) {
        double angle = 2.0 * M_PI * i / steps;
        int x = cx + (int)(rx * cos(angle));
        int y = cy + (int)(ry * sin(angle));
        draw_circle_surface(surf, x, y, thickness, color);
    }
}

static void draw_triangle_outline(SDL_Surface *surf, int x0, int y0, int x1, int y1, SDL_Color color, int thickness) {
    // x0,y0 = start drag, x1,y1 = end drag
    // Apex at top-center, base at bottom
    int ax = (x0 + x1) / 2, ay = (y0 < y1) ? y0 : y1;
    int bl = (x0 < x1) ? x0 : x1;
    int br = (x0 > x1) ? x0 : x1;
    int by = (y0 > y1) ? y0 : y1;
    draw_line_surface(surf, ax, ay, bl, by, color, thickness); // left side
    draw_line_surface(surf, ax, ay, br, by, color, thickness); // right side
    draw_line_surface(surf, bl, by, br, by, color, thickness); // base
}

// ---- Renderer drawing helpers ----

static void draw_button(SDL_Renderer *ren, SDL_FRect rect, SDL_Color bg, SDL_Color border, bool active) {
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 40);
    SDL_FRect shadow = {rect.x + 2, rect.y + 2, rect.w, rect.h};
    SDL_RenderFillRect(ren, &shadow);

    if (active)
        SDL_SetRenderDrawColor(ren, 70, 130, 220, 255);
    else
        SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(ren, &rect);

    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, border.a);
    SDL_RenderRect(ren, &rect);
}

static void draw_pencil_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);
    SDL_FRect body = {cx - 4, cy - 14, 8, 22};
    SDL_RenderFillRect(ren, &body);
    for (int i = 0; i < 6; i++)
        SDL_RenderLine(ren, cx - 3 + i * 1.0f, cy + 8, cx, cy + 14);
    SDL_SetRenderDrawColor(ren, 240, 100, 100, 255);
    SDL_FRect eraser = {cx - 4, cy - 18, 8, 5};
    SDL_RenderFillRect(ren, &eraser);
}

static void draw_eraser_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 220, 200, 200, 255);
    SDL_FRect body = {cx - 12, cy - 6, 24, 14};
    SDL_RenderFillRect(ren, &body);
    SDL_SetRenderDrawColor(ren, 180, 80, 80, 255);
    SDL_FRect bottom = {cx - 12, cy + 4, 24, 4};
    SDL_RenderFillRect(ren, &bottom);
    SDL_SetRenderDrawColor(ren, 120, 120, 120, 255);
    SDL_RenderRect(ren, &body);
}

static void draw_rect_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 40, 90, 180, 255);
    SDL_FRect outline = {cx - 12, cy - 9, 24, 18};
    SDL_RenderRect(ren, &outline);
    SDL_SetRenderDrawColor(ren, 130, 170, 230, 100);
    SDL_RenderFillRect(ren, &outline);
}

static void draw_circle_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 40, 160, 90, 255);
    int steps = 40;
    for (int i = 0; i < steps; i++) {
        double a0 = 2.0 * M_PI * i / steps;
        double a1 = 2.0 * M_PI * (i + 1) / steps;
        SDL_RenderLine(ren,
            (int)(cx + 12 * cos(a0)), (int)(cy + 9 * sin(a0)),
            (int)(cx + 12 * cos(a1)), (int)(cy + 9 * sin(a1)));
    }
}

static void draw_triangle_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 200, 120, 30, 255);
    SDL_RenderLine(ren, (int)cx, (int)(cy - 11), (int)(cx - 12), (int)(cy + 9));
    SDL_RenderLine(ren, (int)cx, (int)(cy - 11), (int)(cx + 12), (int)(cy + 9));
    SDL_RenderLine(ren, (int)(cx - 12), (int)(cy + 9), (int)(cx + 12), (int)(cy + 9));
}

static void draw_line_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 160, 30, 160, 255);
    SDL_RenderLine(ren, (int)(cx - 12), (int)(cy + 10), (int)(cx + 12), (int)(cy - 10));
    SDL_RenderLine(ren, (int)(cx - 12), (int)(cy + 9),  (int)(cx + 12), (int)(cy - 9));
    SDL_RenderLine(ren, (int)(cx - 11), (int)(cy + 10), (int)(cx + 12), (int)(cy - 8));
}

// Draw shape preview on renderer (not committed to canvas yet)
static void draw_shape_preview(SDL_Renderer *ren, Tool tool, int x0, int y0, int x1, int y1) {
    SDL_SetRenderDrawColor(ren, 30, 100, 200, 180);

    switch (tool) {
        case TOOL_RECT: {
            int lx = (x0 < x1) ? x0 : x1;
            int rx = (x0 > x1) ? x0 : x1;
            int ty = (y0 < y1) ? y0 : y1;
            int by = (y0 > y1) ? y0 : y1;
            SDL_FRect r = {(float)lx, (float)(ty + CANVAS_TOP), (float)(rx - lx), (float)(by - ty)};
            SDL_RenderRect(ren, &r);
            break;
        }
        case TOOL_CIRCLE: {
            int cx = (x0 + x1) / 2;
            int cy = (y0 + y1) / 2;
            int rx = abs(x1 - x0) / 2;
            int ry = abs(y1 - y0) / 2;
            int steps = 80;
            for (int i = 0; i < steps; i++) {
                double a0 = 2.0 * M_PI * i / steps;
                double a1 = 2.0 * M_PI * (i + 1) / steps;
                SDL_RenderLine(ren,
                    (int)(cx + rx * cos(a0)), (int)(cy + ry * sin(a0) + CANVAS_TOP),
                    (int)(cx + rx * cos(a1)), (int)(cy + ry * sin(a1) + CANVAS_TOP));
            }
            break;
        }
        case TOOL_TRIANGLE: {
            int ax = (x0 + x1) / 2, ay = (y0 < y1) ? y0 : y1;
            int bl = (x0 < x1) ? x0 : x1;
            int br = (x0 > x1) ? x0 : x1;
            int by = (y0 > y1) ? y0 : y1;
            SDL_RenderLine(ren, ax, ay + CANVAS_TOP, bl, by + CANVAS_TOP);
            SDL_RenderLine(ren, ax, ay + CANVAS_TOP, br, by + CANVAS_TOP);
            SDL_RenderLine(ren, bl, by + CANVAS_TOP, br, by + CANVAS_TOP);
            break;
        }
        case TOOL_LINE: {
            SDL_RenderLine(ren, x0, y0 + CANVAS_TOP, x1, y1 + CANVAS_TOP);
            SDL_RenderLine(ren, x0, y0 + CANVAS_TOP + 1, x1, y1 + CANVAS_TOP + 1);
            break;
        }
        default: break;
    }
}

int main(int argc, char *argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Paint Simulator", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    SDL_Surface *canvas = SDL_CreateSurface(WINDOW_WIDTH, WINDOW_HEIGHT - CANVAS_TOP, SDL_PIXELFORMAT_RGBA8888);
    if (!canvas) { SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    SDL_FillSurfaceRect(canvas, NULL,
        SDL_MapRGBA(SDL_GetPixelFormatDetails(canvas->format), NULL, 255, 255, 255, 255));

    SDL_Texture *canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);

    Tool current_tool = TOOL_PENCIL;
    bool drawing = false;
    int start_x = 0, start_y = 0;
    int last_x  = 0, last_y  = 0;
    int cur_x   = 0, cur_y   = 0;

    // ---- Button layout ----
    // Row of 7 tools + clear button
    float btn_y = 12, btn_h = 46, btn_w = 90;
    float gap = 12;
    float start_x_btn = 16;

    SDL_FRect pencil_btn   = {start_x_btn + 0 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect eraser_btn   = {start_x_btn + 1 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect rect_btn     = {start_x_btn + 2 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect circle_btn   = {start_x_btn + 3 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect triangle_btn = {start_x_btn + 4 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect line_btn     = {start_x_btn + 5 * (btn_w + gap), btn_y, btn_w, btn_h};
    SDL_FRect clear_btn    = {WINDOW_WIDTH - 106.0f, btn_y, 90, btn_h};

    SDL_Color btn_bg     = {230, 230, 235, 255};
    SDL_Color btn_border = {160, 160, 170, 255};
    SDL_Color clear_bg   = {255, 220, 215, 255};
    SDL_Color clear_bdr  = {200, 100, 90, 255};

    SDL_Color draw_color = {20, 20, 20, 255};
    int draw_thickness = 2;

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;

                case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                    float mx = event.button.x, my = event.button.y;
                    if (event.button.button != SDL_BUTTON_LEFT) break;

                    if (my < CANVAS_TOP) {
                        // Toolbar click
                        #define IN_BTN(b) (mx>=(b).x && mx<=(b).x+(b).w && my>=(b).y && my<=(b).y+(b).h)
                        if      (IN_BTN(pencil_btn))   current_tool = TOOL_PENCIL;
                        else if (IN_BTN(eraser_btn))   current_tool = TOOL_ERASER;
                        else if (IN_BTN(rect_btn))     current_tool = TOOL_RECT;
                        else if (IN_BTN(circle_btn))   current_tool = TOOL_CIRCLE;
                        else if (IN_BTN(triangle_btn)) current_tool = TOOL_TRIANGLE;
                        else if (IN_BTN(line_btn))     current_tool = TOOL_LINE;
                        else if (IN_BTN(clear_btn)) {
                            SDL_FillSurfaceRect(canvas, NULL,
                                SDL_MapRGBA(SDL_GetPixelFormatDetails(canvas->format), NULL, 255, 255, 255, 255));
                            SDL_DestroyTexture(canvas_tex);
                            canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                        }
                    } else {
                        drawing = true;
                        start_x = last_x = (int)mx;
                        start_y = last_y = (int)my - CANVAS_TOP;

                        if (current_tool == TOOL_PENCIL || current_tool == TOOL_ERASER) {
                            SDL_Color c = (current_tool == TOOL_PENCIL)
                                ? (SDL_Color){20, 20, 20, 255}
                                : (SDL_Color){255, 255, 255, 255};
                            int r = (current_tool == TOOL_PENCIL) ? PENCIL_SIZE : ERASER_SIZE;
                            draw_circle_surface(canvas, last_x, last_y, r, c);
                            SDL_DestroyTexture(canvas_tex);
                            canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                        }
                    }
                    break;
                }

                case SDL_EVENT_MOUSE_BUTTON_UP: {
                    if (event.button.button != SDL_BUTTON_LEFT || !drawing) break;
                    drawing = false;

                    int ex = (int)event.button.x;
                    int ey = (int)event.button.y - CANVAS_TOP;

                    switch (current_tool) {
                        case TOOL_RECT:
                            draw_rect_outline(canvas, start_x, start_y, ex, ey, draw_color, draw_thickness);
                            break;
                        case TOOL_CIRCLE:
                            draw_ellipse_outline(canvas,
                                (start_x + ex) / 2, (start_y + ey) / 2,
                                abs(ex - start_x) / 2, abs(ey - start_y) / 2,
                                draw_color, draw_thickness);
                            break;
                        case TOOL_TRIANGLE:
                            draw_triangle_outline(canvas, start_x, start_y, ex, ey, draw_color, draw_thickness);
                            break;
                        case TOOL_LINE:
                            draw_line_surface(canvas, start_x, start_y, ex, ey, draw_color, draw_thickness);
                            break;
                        default: break;
                    }

                    if (current_tool == TOOL_RECT || current_tool == TOOL_CIRCLE ||
                        current_tool == TOOL_TRIANGLE || current_tool == TOOL_LINE) {
                        SDL_DestroyTexture(canvas_tex);
                        canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                    }
                    break;
                }

                case SDL_EVENT_MOUSE_MOTION: {
                    cur_x = (int)event.motion.x;
                    cur_y = (int)event.motion.y;

                    if (drawing && (current_tool == TOOL_PENCIL || current_tool == TOOL_ERASER)) {
                        int mx = cur_x;
                        int my = cur_y - CANVAS_TOP;
                        if (my >= 0) {
                            SDL_Color c = (current_tool == TOOL_PENCIL)
                                ? (SDL_Color){20, 20, 20, 255}
                                : (SDL_Color){255, 255, 255, 255};
                            int r = (current_tool == TOOL_PENCIL) ? PENCIL_SIZE : ERASER_SIZE;
                            draw_line_surface(canvas, last_x, last_y, mx, my, c, r);
                            last_x = mx; last_y = my;
                            SDL_DestroyTexture(canvas_tex);
                            canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                        }
                    }
                    break;
                }

                case SDL_EVENT_KEY_DOWN:
                    if      (event.key.key == SDLK_ESCAPE)  running = false;
                    else if (event.key.key == SDLK_P)  current_tool = TOOL_PENCIL;
                    else if (event.key.key == SDLK_E)  current_tool = TOOL_ERASER;
                    else if (event.key.key == SDLK_R)  current_tool = TOOL_RECT;
                    else if (event.key.key == SDLK_C)  current_tool = TOOL_CIRCLE;
                    else if (event.key.key == SDLK_T)  current_tool = TOOL_TRIANGLE;
                    else if (event.key.key == SDLK_L)  current_tool = TOOL_LINE;
                    break;

                default: break;
            }
        }

        // ---- Render ----
        SDL_SetRenderDrawColor(renderer, 245, 245, 248, 255);
        SDL_RenderClear(renderer);

        // Canvas
        SDL_FRect canvas_dst = {0, CANVAS_TOP, WINDOW_WIDTH, WINDOW_HEIGHT - CANVAS_TOP};
        SDL_RenderTexture(renderer, canvas_tex, NULL, &canvas_dst);

        // Shape preview while dragging
        if (drawing && current_tool != TOOL_PENCIL && current_tool != TOOL_ERASER) {
            draw_shape_preview(renderer, current_tool,
                start_x, start_y,
                cur_x, cur_y - CANVAS_TOP);
        }

        // Toolbar separator
        SDL_SetRenderDrawColor(renderer, 180, 180, 190, 255);
        SDL_RenderLine(renderer, 0, CANVAS_TOP - 1, WINDOW_WIDTH, CANVAS_TOP - 1);

        // Toolbar gradient background
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int i = 0; i < TOOLBAR_HEIGHT; i++) {
            int g = 248 - i / 3;
            SDL_SetRenderDrawColor(renderer, g, g, g + 4, 255);
            SDL_RenderLine(renderer, 0, i, WINDOW_WIDTH, i);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        // Buttons
        draw_button(renderer, pencil_btn,   btn_bg, btn_border, current_tool == TOOL_PENCIL);
        draw_button(renderer, eraser_btn,   btn_bg, btn_border, current_tool == TOOL_ERASER);
        draw_button(renderer, rect_btn,     btn_bg, btn_border, current_tool == TOOL_RECT);
        draw_button(renderer, circle_btn,   btn_bg, btn_border, current_tool == TOOL_CIRCLE);
        draw_button(renderer, triangle_btn, btn_bg, btn_border, current_tool == TOOL_TRIANGLE);
        draw_button(renderer, line_btn,     btn_bg, btn_border, current_tool == TOOL_LINE);
        draw_button(renderer, clear_btn,    clear_bg, clear_bdr, false);

        // Icons
        draw_pencil_icon  (renderer, pencil_btn.x   + pencil_btn.w   * 0.5f, btn_y + btn_h * 0.5f);
        draw_eraser_icon  (renderer, eraser_btn.x   + eraser_btn.w   * 0.5f, btn_y + btn_h * 0.5f);
        draw_rect_icon    (renderer, rect_btn.x      + rect_btn.w      * 0.5f, btn_y + btn_h * 0.5f);
        draw_circle_icon  (renderer, circle_btn.x   + circle_btn.w   * 0.5f, btn_y + btn_h * 0.5f);
        draw_triangle_icon(renderer, triangle_btn.x + triangle_btn.w * 0.5f, btn_y + btn_h * 0.5f);
        draw_line_icon    (renderer, line_btn.x      + line_btn.w      * 0.5f, btn_y + btn_h * 0.5f);

        // Divider between tools and clear
        SDL_SetRenderDrawColor(renderer, 180, 180, 190, 255);
        SDL_RenderLine(renderer, (int)(clear_btn.x - 14), 10, (int)(clear_btn.x - 14), CANVAS_TOP - 10);

        // Clear "X" icon
        float cbx = clear_btn.x + clear_btn.w * 0.5f;
        float cby = btn_y + btn_h * 0.5f;
        SDL_SetRenderDrawColor(renderer, 180, 50, 40, 255);
        SDL_RenderLine(renderer, (int)(cbx - 8), (int)(cby - 8), (int)(cbx + 8), (int)(cby + 8));
        SDL_RenderLine(renderer, (int)(cbx + 8), (int)(cby - 8), (int)(cbx - 8), (int)(cby + 8));
        SDL_RenderLine(renderer, (int)(cbx - 7), (int)(cby - 8), (int)(cbx + 8), (int)(cby + 7));
        SDL_RenderLine(renderer, (int)(cbx + 8), (int)(cby - 7), (int)(cbx - 7), (int)(cby + 8));

        // Cursor overlay
        if (cur_y >= CANVAS_TOP) {
            if (current_tool == TOOL_ERASER) {
                SDL_SetRenderDrawColor(renderer, 100, 100, 200, 160);
                SDL_FRect cr = {cur_x - ERASER_SIZE, cur_y - ERASER_SIZE, ERASER_SIZE * 2, ERASER_SIZE * 2};
                SDL_RenderRect(renderer, &cr);
            } else if (current_tool == TOOL_PENCIL) {
                SDL_SetRenderDrawColor(renderer, 20, 20, 20, 200);
                SDL_FRect dot = {cur_x - PENCIL_SIZE, cur_y - PENCIL_SIZE, PENCIL_SIZE * 2, PENCIL_SIZE * 2};
                SDL_RenderFillRect(renderer, &dot);
            } else {
                // Crosshair cursor for shape tools
                SDL_SetRenderDrawColor(renderer, 80, 80, 200, 180);
                SDL_RenderLine(renderer, cur_x - 10, cur_y, cur_x + 10, cur_y);
                SDL_RenderLine(renderer, cur_x, cur_y - 10, cur_x, cur_y + 10);
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(8);
    }

    SDL_DestroyTexture(canvas_tex);
    SDL_DestroySurface(canvas);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
