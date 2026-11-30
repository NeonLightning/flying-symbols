#ifndef FLYING_SYMBOLS_SETTINGS_H
#define FLYING_SYMBOLS_SETTINGS_H

#include <SDL.h>
#include "icon-styles.h"

enum {
    MAX_ICONS = 150, MAX_MONITORS = 64,
    DEFAULT_ICONS = 60, DEFAULT_SPEED_PX = 450, DEFAULT_TRAIL_MS = 256, MAX_SPEED_PX = 3000,
    DEFAULT_MIN_SPEED_PX = 20, DEFAULT_MAX_SPEED_PX = 500,
    MIN_SIZE_PERCENT = 10, MAX_SIZE_PERCENT = 300, DEFAULT_SIZE_PERCENT = 100,
    DEFAULT_MIN_SIZE_PERCENT = 10, DEFAULT_MAX_SIZE_PERCENT = 200
};

typedef struct {
    char name[256];
    SDL_Point position;
} Monitor;

typedef enum {
    COLOR_RANDOM, COLOR_SINGLE, COLOR_CYCLE, COLOR_PRIDE, COLOR_PRIDE_FLAGS
} ColorMode;

typedef enum {
    BACKGROUND_SOLID, BACKGROUND_RANDOM, BACKGROUND_IMAGE
} BackgroundMode;

typedef struct {
    int count;
    unsigned icon_styles;
    int speed_px;
    SDL_bool randomize_speed;
    int min_speed_px;
    int max_speed_px;
    int size_percent;
    SDL_bool randomize_size;
    int min_size_percent;
    int max_size_percent;
    int trail_ms;
    SDL_Keycode key;
    Uint16 modifiers;
    ColorMode color_mode;
    SDL_Color color;
    BackgroundMode background_mode;
    SDL_Color background_color;
    char background_image[4096];
    int monitor_count;
    Monitor monitors[MAX_MONITORS];
} Settings;

Settings load_settings(void);
int show_settings(Settings settings);
int init_video(void);
int mouse_display(void);
int configured_displays(const Settings *settings, int displays[MAX_MONITORS]);
Uint16 normalized_modifiers(Uint16 modifiers);

#endif
