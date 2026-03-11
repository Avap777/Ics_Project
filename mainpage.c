#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define WINDOW_WIDTH  900
#define WINDOW_HEIGHT 650
#define TOOLBAR_HEIGHT 60
#define CANVAS_TOP    TOOLBAR_HEIGHT
#define PENCIL_SIZE   4
#define ERASER_SIZE   20

typedef enum {
    TOOL_PENCIL,
    TOOL_ERASER
} Tool;

// Draw a filled circle on the canvas surface
static void draw_circle(SDL_Surface *surf, int cx, int cy, int radius, SDL_Color color) {
    Uint32 pixel = SDL_MapRGBA(SDL_GetPixelFormatDetails(surf->format), NULL,
                               color.r, color.g, color.b, color.a);
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx*dx + dy*dy <= radius*radius) {
                int px = cx + dx;
                int py = cy + dy;
                if (px >= 0 && px < surf->w && py >= 0 && py < surf->h) {
                    Uint32 *pixels = (Uint32 *)surf->pixels;
                    pixels[py * (surf->pitch / 4) + px] = pixel;
                }
            }
        }
    }
}

// Interpolate between two points and draw circles along the line
static void draw_line_thick(SDL_Surface *surf, int x0, int y0, int x1, int y1,
                            int radius, SDL_Color color) {
    int dx = x1 - x0, dy = y1 - y0;
    int steps = (int)SDL_sqrt((double)(dx*dx + dy*dy));
    if (steps == 0) steps = 1;
    for (int i = 0; i <= steps; i++) {
        int x = x0 + dx * i / steps;
        int y = y0 + dy * i / steps;
        draw_circle(surf, x, y, radius, color);
    }
}

// Draw a rounded rectangle for toolbar buttons
static void draw_button(SDL_Renderer *ren, SDL_FRect rect, SDL_Color bg, SDL_Color border, bool active) {
    // Shadow
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 40);
    SDL_FRect shadow = {rect.x + 2, rect.y + 2, rect.w, rect.h};
    SDL_RenderFillRect(ren, &shadow);

    // Fill
    if (active) {
        SDL_SetRenderDrawColor(ren, 70, 130, 220, 255);
    } else {
        SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, bg.a);
    }
    SDL_RenderFillRect(ren, &rect);

    // Border
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, border.a);
    SDL_RenderRect(ren, &rect);
}

// Draw pencil icon
static void draw_pencil_icon(SDL_Renderer *ren, float cx, float cy) {
    SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);
    // Body
    SDL_FRect body = {cx - 4, cy - 14, 8, 22};
    SDL_RenderFillRect(ren, &body);
    // Tip triangle (approximate with lines)
    for (int i = 0; i < 6; i++) {
        SDL_RenderLine(ren, cx - 3 + i * 1.0f, cy + 8, cx, cy + 14);
    }
    // Eraser end
    SDL_SetRenderDrawColor(ren, 240, 100, 100, 255);
    SDL_FRect eraser = {cx - 4, cy - 18, 8, 5};
    SDL_RenderFillRect(ren, &eraser);
}

// Draw eraser icon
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

int main(int argc, char *argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Paint Simulator", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (!window) {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Canvas surface (CPU-side, for persistent drawing)
    SDL_Surface *canvas = SDL_CreateSurface(WINDOW_WIDTH, WINDOW_HEIGHT - CANVAS_TOP, SDL_PIXELFORMAT_RGBA8888);
    if (!canvas) {
        printf("SDL_CreateSurface failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Fill canvas white
    SDL_FillSurfaceRect(canvas, NULL, SDL_MapRGBA(SDL_GetPixelFormatDetails(canvas->format), NULL, 255, 255, 255, 255));

    SDL_Texture *canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);

    Tool current_tool = TOOL_PENCIL;
    bool drawing = false;
    int last_x = 0, last_y = 0;

    // Button rects
    SDL_FRect pencil_btn = {20, 10, 100, 40};
    SDL_FRect eraser_btn = {140, 10, 100, 40};
    SDL_FRect clear_btn  = {WINDOW_WIDTH - 120, 10, 100, 40};

    SDL_Color btn_bg     = {230, 230, 230, 255};
    SDL_Color btn_border = {160, 160, 160, 255};

    // Status label position
    float label_x = 260, label_y = 22;

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_EVENT_QUIT:
                    running = false;
                    break;

                case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                    float mx = event.button.x;
                    float my = event.button.y;

                    if (event.button.button == SDL_BUTTON_LEFT) {
                        // Check toolbar buttons
                        if (my < CANVAS_TOP) {
                            if (mx >= pencil_btn.x && mx <= pencil_btn.x + pencil_btn.w &&
                                my >= pencil_btn.y && my <= pencil_btn.y + pencil_btn.h) {
                                current_tool = TOOL_PENCIL;
                            } else if (mx >= eraser_btn.x && mx <= eraser_btn.x + eraser_btn.w &&
                                       my >= eraser_btn.y && my <= eraser_btn.y + eraser_btn.h) {
                                current_tool = TOOL_ERASER;
                            } else if (mx >= clear_btn.x && mx <= clear_btn.x + clear_btn.w &&
                                       my >= clear_btn.y && my <= clear_btn.y + clear_btn.h) {
                                SDL_FillSurfaceRect(canvas, NULL,
                                    SDL_MapRGBA(SDL_GetPixelFormatDetails(canvas->format), NULL, 255, 255, 255, 255));
                                SDL_DestroyTexture(canvas_tex);
                                canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                            }
                        } else {
                            // Start drawing on canvas
                            drawing = true;
                            last_x = (int)mx;
                            last_y = (int)my - CANVAS_TOP;

                            SDL_Color color = (current_tool == TOOL_PENCIL)
                                ? (SDL_Color){20, 20, 20, 255}
                                : (SDL_Color){255, 255, 255, 255};
                            int radius = (current_tool == TOOL_PENCIL) ? PENCIL_SIZE : ERASER_SIZE;
                            draw_circle(canvas, last_x, last_y, radius, color);

                            SDL_DestroyTexture(canvas_tex);
                            canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                        }
                    }
                    break;
                }

                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (event.button.button == SDL_BUTTON_LEFT)
                        drawing = false;
                    break;

                case SDL_EVENT_MOUSE_MOTION: {
                    if (drawing) {
                        int mx = (int)event.motion.x;
                        int my = (int)event.motion.y - CANVAS_TOP;
                        if (my >= 0) {
                            SDL_Color color = (current_tool == TOOL_PENCIL)
                                ? (SDL_Color){20, 20, 20, 255}
                                : (SDL_Color){255, 255, 255, 255};
                            int radius = (current_tool == TOOL_PENCIL) ? PENCIL_SIZE : ERASER_SIZE;
                            draw_line_thick(canvas, last_x, last_y, mx, my, radius, color);
                            last_x = mx;
                            last_y = my;

                            SDL_DestroyTexture(canvas_tex);
                            canvas_tex = SDL_CreateTextureFromSurface(renderer, canvas);
                        }
                    }
                    break;
                }

                case SDL_EVENT_KEY_DOWN:
                    if (event.key.key == SDLK_ESCAPE)
                        running = false;
                    else if (event.key.key == SDLK_P)
                        current_tool = TOOL_PENCIL;
                    else if (event.key.key == SDLK_E)
                        current_tool = TOOL_ERASER;
                    break;

                default:
                    break;
            }
        }

        // ---- Render ----
        // Toolbar background gradient-ish
        SDL_SetRenderDrawColor(renderer, 245, 245, 248, 255);
        SDL_RenderClear(renderer);

        // Toolbar bottom separator
        SDL_SetRenderDrawColor(renderer, 180, 180, 190, 255);
        SDL_RenderLine(renderer, 0, CANVAS_TOP - 1, WINDOW_WIDTH, CANVAS_TOP - 1);

        // Draw canvas texture
        SDL_FRect canvas_dst = {0, CANVAS_TOP, WINDOW_WIDTH, WINDOW_HEIGHT - CANVAS_TOP};
        SDL_RenderTexture(renderer, canvas_tex, NULL, &canvas_dst);

        // Draw buttons
        draw_button(renderer, pencil_btn, btn_bg, btn_border, current_tool == TOOL_PENCIL);
        draw_button(renderer, eraser_btn, btn_bg, btn_border, current_tool == TOOL_ERASER);
        // Clear button (red tint)
        SDL_Color clear_bg = {255, 220, 215, 255};
        SDL_Color clear_border = {200, 100, 90, 255};
        draw_button(renderer, clear_btn, clear_bg, clear_border, false);

        // Icons inside buttons
        draw_pencil_icon(renderer,
            pencil_btn.x + pencil_btn.w * 0.28f,
            pencil_btn.y + pencil_btn.h * 0.5f);
        draw_eraser_icon(renderer,
            eraser_btn.x + eraser_btn.w * 0.28f,
            eraser_btn.y + eraser_btn.h * 0.5f);

        // Button text labels (drawn with lines — no font library)
        // "Pencil" label area highlight
        if (current_tool == TOOL_PENCIL) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 80);
            SDL_FRect highlight = {pencil_btn.x + 1, pencil_btn.y + 1, pencil_btn.w - 2, pencil_btn.h / 2};
            SDL_RenderFillRect(renderer, &highlight);
        }

        // Draw cursor overlay on canvas
        float cur_x, cur_y;
        SDL_GetMouseState(&cur_x, &cur_y);
        if (cur_y >= CANVAS_TOP) {
            if (current_tool == TOOL_ERASER) {
                SDL_SetRenderDrawColor(renderer, 100, 100, 200, 160);
                SDL_FRect cursor_rect = {cur_x - ERASER_SIZE, cur_y - ERASER_SIZE,
                                         ERASER_SIZE * 2, ERASER_SIZE * 2};
                SDL_RenderRect(renderer, &cursor_rect);
            } else {
                SDL_SetRenderDrawColor(renderer, 20, 20, 20, 200);
                SDL_FRect dot = {cur_x - PENCIL_SIZE, cur_y - PENCIL_SIZE,
                                  PENCIL_SIZE * 2, PENCIL_SIZE * 2};
                SDL_RenderFillRect(renderer, &dot);
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(8); // ~120 FPS cap
    }

    SDL_DestroyTexture(canvas_tex);
    SDL_DestroySurface(canvas);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
