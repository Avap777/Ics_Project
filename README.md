# ICS Paint 🎨

A simple paint application built in C using SDL3, made as a course project for ICS1010. Think of it as a lightweight MS Paint clone that runs fullscreen — you can draw, pick colors, drop in shapes, and save your work across multiple slots.

---

## What it can do

- **Pencil tool** — freehand drawing with adjustable strokes
- **Eraser** — because mistakes happen
- **Shape tools** — line, rectangle, square, circle, and triangle
- **Color picker** — 9 preset colors (black, red, orange, yellow, green, blue, purple, pink, white)
- **Save / Load** — 3 save slots, stored as `.bmp` files next to the executable
- **Fullscreen canvas** — auto-detects your screen resolution on startup

---

## Project structure

```
Ics_Project/
├── main.c            # Entry point, event loop, rendering
├── tools.c / .h      # Pencil and eraser stroke logic
├── shapes.c / .h     # Line, rectangle, square, circle, triangle
├── color_picker.c/.h # Color palette UI and selection
├── buttons.c / .h    # Toolbar button rendering and hit-testing
├── save.c / .h       # Save/load canvas to BMP (3 slots)
└── *.bmp             # Toolbar icons (pencil, eraser, shapes, save, open)
```

---

## Building

You'll need **SDL3** installed (or just keep `SDL3.dll` next to the executable on Windows).

### Windows (MinGW / GCC)

```bash
gcc main.c buttons.c tools.c shapes.c color_picker.c save.c -o paint.exe -lSDL3
```

Or just run the pre-built `paint.exe` / `main.exe` included in the repo.

### Linux

```bash
gcc main.c buttons.c tools.c shapes.c color_picker.c save.c -o paint $(sdl3-config --cflags --libs)
```

> Make sure SDL3 is installed: `sudo apt install libsdl3-dev` (or build from source from the [SDL repo](https://github.com/libsdl-org/SDL)).

---

## Running

Just double-click `paint.exe` on Windows, or run `./paint` on Linux. The app launches in fullscreen automatically.

Press **Escape** to quit.

---

## Controls

| Action | How |
|---|---|
| Draw | Click and drag on the canvas |
| Switch tool | Click the toolbar buttons (pencil, eraser, shapes) |
| Pick a color | Click a color swatch in the toolbar |
| Save | Click the save button (3 slots available) |
| Open | Click the open button to load a saved canvas |
| Quit | Press `Escape` |

---

## Save files

Saved canvases are written as BMP files (`canvas_save_1.bmp`, `canvas_save_2.bmp`, `canvas_save_3.bmp`) in the same folder as the executable. The Open button only activates if a save file actually exists for that slot.

---

## Dependencies

- [SDL3](https://github.com/libsdl-org/SDL) — windowing, rendering, input
- Standard C library

---

## Course

ICS1010 — Introduction to Computer Science  
Project built incrementally, starting from a basic drawing window and adding features over time.
