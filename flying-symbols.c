#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_ttf.h>
#include <fontconfig/fontconfig.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <librsvg/rsvg.h>
#include <glib/gstdio.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include "settings.h"
#include "pride-flags.h"

static volatile sig_atomic_t stop_requested;

static void request_stop(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static gchar *instance_file(void)
{
    const gchar *runtime = g_get_user_runtime_dir();
    gchar *directory = g_build_filename(runtime, "flying-symbols", NULL);
    if (g_mkdir_with_parents(directory, 0700) < 0) {
        g_free(directory);
        directory = g_build_filename(g_get_user_cache_dir(), "flying-symbols", NULL);
        if (g_mkdir_with_parents(directory, 0700) < 0) {
            g_free(directory);
            return NULL;
        }
    }
    gchar *path = g_build_filename(directory, "flyingsymbols.pid", NULL);
    g_free(directory);
    return path;
}

static int end_running_instance(void)
{
    gchar *path = instance_file();
    gchar *contents = NULL;
    gsize length = 0;
    if (!path || !g_file_get_contents(path, &contents, &length, NULL)) {
        g_printerr("Flying Symbols is not running.\n");
        g_free(path);
        return EXIT_SUCCESS;
    }
    gchar *end = NULL;
    long value = strtol(contents, &end, 10);
    while (end && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t'))
        ++end;
    if (value <= 1 || !end || *end != '\0') {
        g_unlink(path);
        g_printerr("Removed a stale Flying Symbols process file.\n");
        g_free(contents);
        g_free(path);
        return EXIT_SUCCESS;
    }

    gchar *proc_path = g_strdup_printf("/proc/%ld/cmdline", value);
    gchar *command_line = NULL;
    gsize command_length = 0;
    gboolean matches = g_file_get_contents(proc_path, &command_line, &command_length, NULL) &&
        g_strstr_len(command_line, (gssize)command_length, "flyingsymbols") != NULL;
    g_free(proc_path);
    if (!matches || kill((pid_t)value, SIGUSR1) < 0) {
        if (errno == ESRCH || !matches)
            g_unlink(path);
        g_printerr("Could not signal the running Flying Symbols process.\n");
        g_free(command_line);
        g_free(contents);
        g_free(path);
        return EXIT_FAILURE;
    }

    g_print("Sent a close request to Flying Symbols (PID %ld).\n", value);
    g_free(command_line);
    g_free(contents);
    g_free(path);
    return EXIT_SUCCESS;
}

static gchar *register_running_instance(void)
{
    gchar *path = instance_file();
    if (!path)
        return NULL;
    gchar *pid = g_strdup_printf("%ld\n", (long)getpid());
    gboolean written = g_file_set_contents(path, pid, -1, NULL);
    g_free(pid);
    if (!written) {
        g_free(path);
        return NULL;
    }
    return path;
}

static FcConfig *load_font_config(void)
{
    const gchar *font_dir = g_getenv("FLYINGSYMBOLS_FONT_DIR");
    const gchar *config_file = g_getenv("FONTCONFIG_FILE");
    if (!font_dir || !config_file)
        return FcInitLoadConfigAndFonts();

    FcConfig *config = FcConfigCreate();
    if (!config || !FcConfigParseAndLoad(config, (const FcChar8 *)config_file, FcTrue) ||
        !FcConfigAppFontAddDir(config, (const FcChar8 *)font_dir) || !FcConfigBuildFonts(config)) {
        if (config)
            FcConfigDestroy(config);
        return NULL;
    }
    FcConfigSetCurrent(config);
    return config;
}

static const Uint32 glyphs[] = {
    0x2620, 0, 0, 0, 'X', 'O', 0x2691, 0x2690,
    0xff71, 0xff72, 0xff73, 0xff74, 0xff75, 0xff76, 0xff77, 0xff78,
    0xff79, 0xff7a, 0xff7b, 0xff7c, 0xff7d, 0xff7e, 0xff7f, 0xff80,
    '0', '1', '2', '3', '4', '5', '6', '7', 0, 0
};

static const struct {
    int start, count;
} icon_glyphs[ICON_STYLE_COUNT] = {
    {0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 2}, {6, 2}, {8, 24}, {32, 1}, {33, 1}
};

typedef struct { SDL_Texture *texture; SDL_Surface *mask; double aspect; } Glyph;

typedef struct {
    double x, y, z;
    double age, color_phase;
    Uint32 color_seed;
    int speed_px, size_percent;
    int icon_style;
    Uint32 glyph_seed;
    SDL_Color color;
    int pride_flag;
} Particle;

static SDL_Surface *pride_glyph(SDL_Surface *glyph,int flag)
{
 SDL_Surface *s=SDL_ConvertSurfaceFormat(glyph,SDL_PIXELFORMAT_RGBA32,0); if(!s)return NULL;
 if(SDL_LockSurface(s)<0){SDL_FreeSurface(s);return NULL;} int top=s->h,bottom=-1;
 for(int y=0;y<s->h;y++){Uint8*r=(Uint8*)s->pixels+y*s->pitch;for(int x=0;x<s->w;x++)if(r[x*4+3]){top=SDL_min(top,y);bottom=y;break;}}
 int bands=flag_bands[flag]; for(int y=top;y<=bottom;y++){Uint8*r=(Uint8*)s->pixels+y*s->pitch;int band=(y-top)*bands/(bottom-top+1);for(int x=0;x<s->w;x++)if(r[x*4+3] && r[x*4]>180 && r[x*4+1]>180 && r[x*4+2]>180)SDL_memcpy(r+x*4,flag_rgb[flag][band],3);}
 SDL_UnlockSurface(s);return s;
}

static SDL_Surface *vector_glyph(int style)
{
    static const char *const paths[ICON_STYLE_COUNT] = {
        [ICON_SKULL] = "M50 6C25 6 12 22 12 43c0 16 7 25 19 30v15q0 6 6 6h26q6 0 6-6V73c12-5 19-14 19-30"
            "C88 22 75 6 50 6ZM31 36c-6 0-11 5-11 11s5 10 11 10 11-4 11-10-5-11-11-11Zm38 0c-6 0-11 5-11 11"
            "s5 10 11 10 11-4 11-10-5-11-11-11ZM50 52l-7 13h14Zm-9 24h5v12h-5Zm13 0h5v12h-5Z",
        [ICON_ANARCHY] = "M76 20C61 10 43 10 28 19 14 28 10 46 14 61c4 22 23 35 43 32 20-2 35-19 "
            "35-40 0-11-4-20-12-28C79 23 77 21 76 20Z M73 24c1 2 2 5 3 7 6 7 9 15 8 24 "
            "-1 16-12 29-28 31-17 2-32-9-36-26-4-15 1-28 "
            "13-36 12-8 29-7 40 0Z M18 89 27 92 55 22 75 98 83 95 59 3 52 7Z M6 63 7 70 96 52 94 45Z",
        [ICON_LIGHTNING] = "M43 8H76L58 42H81L30 94 43 59H22Z"
    };
    if (style < 0 || style >= ICON_STYLE_COUNT ||
        (!paths[style] && style != ICON_SMILEY && style != ICON_PIRATE_SMILEY))
        return NULL;

    char *svg;
    if (style == ICON_SMILEY || style == ICON_PIRATE_SMILEY) {
        const char *features = style == ICON_PIRATE_SMILEY
            ? "<path d='M22 14L95 39' stroke='white' stroke-width='3' stroke-linecap='round'/>"
              "<ellipse cx='68' cy='35' rx='17' ry='12' transform='rotate(17 68 35)' fill='white'/>"
              "<ellipse cx='35' cy='37' rx='8' ry='11' fill='white'/>"
            : "<ellipse cx='35' cy='37' rx='8' ry='11' fill='white'/><ellipse cx='67' cy='37' rx='8' ry='11' fill='white'/>";
        svg = g_strdup_printf(
            "<svg xmlns='http://www.w3.org/2000/svg' width='160' height='160' viewBox='0 0 100 100'>"
            "<circle cx='50' cy='50' r='46' fill='none' stroke='white' stroke-width='6'/>"
            "%s"
            "<path d='M19 54Q25 80 52 82Q78 80 83 54' fill='none' stroke='white' stroke-width='3' stroke-linecap='round'/>"
            "</svg>", features);
    } else {
        svg = g_strdup_printf(
            "<svg xmlns='http://www.w3.org/2000/svg' width='160' height='160' viewBox='0 0 100 100'>"
            "<path fill='white' fill-rule='%s' d='%s'/></svg>",
            style == ICON_SKULL ? "evenodd" : "nonzero", paths[style]);
    }
    GError *error = NULL;
    RsvgHandle *handle = rsvg_handle_new_from_data((const guint8 *)svg, strlen(svg), &error);
    g_free(svg);
    if (!handle) {
        if (error) g_error_free(error);
        return NULL;
    }
    cairo_surface_t *image = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 160, 160);
    cairo_t *context = cairo_create(image);
    RsvgRectangle viewport = {0, 0, 160, 160};
    gboolean rendered = rsvg_handle_render_document(handle, context, &viewport, &error);
    cairo_destroy(context);
    cairo_surface_flush(image);
    SDL_Surface *pixels = rendered ? SDL_CreateRGBSurfaceWithFormatFrom(
        cairo_image_surface_get_data(image), 160, 160, 32,
        cairo_image_surface_get_stride(image), SDL_PIXELFORMAT_ARGB8888) : NULL;
    SDL_Surface *copy = pixels ? SDL_ConvertSurfaceFormat(pixels, SDL_PIXELFORMAT_RGBA32, 0) : NULL;
    SDL_FreeSurface(pixels);
    cairo_surface_destroy(image);
    g_object_unref(handle);
    if (error) g_error_free(error);
    return copy;
}

static SDL_Surface *font_glyph(FcConfig *config, Uint32 code)
{
    char description[48];
    SDL_snprintf(description, sizeof(description), "sans-serif:charset=%x:color=false", code);
    FcPattern *request = FcNameParse((const FcChar8 *)description);
    if (!request)
        return NULL;
    FcConfigSubstitute(config, request, FcMatchPattern);
    FcDefaultSubstitute(request);
    FcResult result;
    FcPattern *match = FcFontMatch(config, request, &result);
    FcPatternDestroy(request);

    SDL_Surface *glyph = NULL;
    FcChar8 *path;
    int index = 0;
    if (match && FcPatternGetString(match, FC_FILE, 0, &path) == FcResultMatch) {
        FcPatternGetInteger(match, FC_INDEX, 0, &index);
        TTF_Font *font = TTF_OpenFontIndex((const char *)path, 160, index);
        if (font) {
            if (TTF_GlyphIsProvided32(font, code))
                glyph = TTF_RenderGlyph32_Blended(font, code, (SDL_Color){255, 255, 255, 255});
            TTF_CloseFont(font);
        }
    }
    if (match)
        FcPatternDestroy(match);
    return glyph;
}

static int create_glyphs(SDL_Renderer *renderer, Glyph *cache, const Settings *settings, FcConfig *config)
{
    for (int style = 0; style < ICON_STYLE_COUNT; ++style) {
        if (!(settings->icon_styles & (1u << style)))
            continue;
        for (int i = 0; i < icon_glyphs[style].count; ++i) {
            int index = icon_glyphs[style].start + i;
            Uint32 code = glyphs[index];
            SDL_Surface *surface = code ? font_glyph(config, code) : vector_glyph(style);
            if (!surface && style == ICON_MATRIX)
                surface = font_glyph(config, (Uint32)('0' + i % 10));
            if (!surface)
                return SDL_SetError("Could not render icon style %d (U+%04X)", style + 1, code);

            cache[index].aspect = (double)surface->w / surface->h;
            if (settings->color_mode == COLOR_PRIDE) {
                SDL_Surface *colored=pride_glyph(surface,1); SDL_FreeSurface(surface); surface=colored;
                if(!surface)return -1;
            } else if(settings->color_mode==COLOR_PRIDE_FLAGS) { cache[index].mask=surface; continue; }
            cache[index].texture=SDL_CreateTextureFromSurface(renderer,surface); SDL_FreeSurface(surface);
            if (!cache[index].texture)
                return -1;
            SDL_SetTextureBlendMode(cache[index].texture, SDL_BLENDMODE_BLEND);
        }
    }
    return 0;
}

static int choose_icon(unsigned enabled)
{
    int styles[ICON_STYLE_COUNT];
    int count = 0;
    for (int i = 0; i < ICON_STYLE_COUNT; ++i) {
        if (enabled & (1u << i))
            styles[count++] = i;
    }
    return count ? styles[rand() % count] : ICON_CROSSBONES;
}

static int glyph_for(const Particle *icon, double age)
{
    int style = icon->icon_style;
    Uint32 variant = icon->glyph_seed;
    if (style == ICON_MATRIX) {
        Uint32 stride = icon->glyph_seed & 1 ? 5u : 7u;
        variant += (Uint32)(age * 10.0) * stride;
    }
    return icon_glyphs[style].start + (int)(variant % (Uint32)icon_glyphs[style].count);
}

static double random_unit(void)
{
    return (double)rand() / RAND_MAX;
}

static int next_pride_flag(void)
{
    static int order[PRIDE_FLAG_COUNT];
    static int position = PRIDE_FLAG_COUNT;
    if (position >= PRIDE_FLAG_COUNT) {
        for (int i = 0; i < PRIDE_FLAG_COUNT; ++i) order[i] = i;
        for (int i = PRIDE_FLAG_COUNT - 1; i > 0; --i) {
            int j = rand() % (i + 1);
            int value = order[i]; order[i] = order[j]; order[j] = value;
        }
        position = 0;
    }
    return order[position++];
}

static void spawn(Particle *p, SDL_bool initial, const Settings *settings)
{
    static const SDL_Color colors[] = {
        {255, 91, 112, 255}, {255, 156, 67, 255}, {255, 224, 96, 255},
        {155, 255, 104, 255}, {72, 245, 190, 255}, {80, 214, 255, 255},
        {109, 143, 255, 255}, {188, 123, 255, 255}, {255, 113, 218, 255}
    };
    p->icon_style = choose_icon(settings->icon_styles);
    p->glyph_seed = (Uint32)rand();
    p->pride_flag = next_pride_flag();
    p->age = 0;
    p->color = settings->color_mode == COLOR_SINGLE ? settings->color : colors[rand() % SDL_arraysize(colors)];
    int spread = settings->max_speed_px - settings->min_speed_px;
    p->speed_px = settings->randomize_speed ? settings->min_speed_px + rand() % (spread + 1)
                                            : settings->speed_px;
    spread = settings->max_size_percent - settings->min_size_percent;
    p->size_percent = settings->randomize_size ? settings->min_size_percent + rand() % (spread + 1)
                                               : settings->size_percent;
    if (settings->color_mode == COLOR_CYCLE) {
        p->color_seed = ((Uint32)rand() << 16) ^ (Uint32)rand();
        p->color_phase = random_unit();
    }
    p->x = (random_unit() * 2.0 - 1.0) * 1.25;
    p->y = (random_unit() * 2.0 - 1.0) * 1.25;
    p->z = initial ? 0.16 + random_unit() * 1.8 : 1.65 + random_unit() * 0.35;
}

static SDL_FPoint project(const Particle *p, int width, int height)
{
    return (SDL_FPoint){
        (float)(width / 2.0 + p->x * width * 0.46 / p->z),
        (float)(height / 2.0 + p->y * height * 0.46 / p->z)
    };
}

static double ray_length(const Particle *p, int width, int height)
{
    double x = p->x * width;
    double y = p->y * height;
    return SDL_sqrt(x * x + y * y);
}

// The projected radius is proportional to reciprocal depth.
static double depth_rate(const Particle *p, int width, int height)
{
    return p->speed_px / SDL_max(1.0, 0.46 * ray_length(p, width, height));
}

static SDL_FPoint advance(Particle *p, double dt, int width, int height, int margin, const Settings *settings)
{
    p->age += dt;
    p->z = 1.0 / (1.0 / p->z + dt * depth_rate(p, width, height));
    if (p->z < 0.12)
        spawn(p, SDL_FALSE, settings);
    SDL_FPoint point = project(p, width, height);
    margin = SDL_max(margin, (int)(SDL_min(width, height) * 0.0004 * p->size_percent / p->z));
    if (point.x < -margin || point.y < -margin ||
        point.x > width + margin || point.y > height + margin) {
        spawn(p, SDL_FALSE, settings);
        point = project(p, width, height);
    }
    return point;
}

static SDL_Color blend_colors(SDL_Color from, SDL_Color to, double fraction)
{
    return (SDL_Color){
        (Uint8)(from.r + (to.r - from.r) * fraction),
        (Uint8)(from.g + (to.g - from.g) * fraction),
        (Uint8)(from.b + (to.b - from.b) * fraction), 255
    };
}

// Derive stops from the icon and time index so trail samples retain their past colors.
static SDL_Color cycle_color(Uint32 seed, Uint32 stop)
{
    Uint32 value = seed + stop * 0x9e3779b9u;
    value = (value ^ (value >> 16)) * 0x45d9f3bu;
    value = (value ^ (value >> 16)) * 0x45d9f3bu;
    value ^= value >> 16;
    return (SDL_Color){(Uint8)(value >> 16), (Uint8)(value >> 8), (Uint8)value, 255};
}

static SDL_Color tint_at(const Particle *icon, const Settings *settings, double age)
{
    if (settings->color_mode != COLOR_CYCLE)
        return icon->color;

    double phase = icon->color_phase + age / 0.8;
    Uint32 stop = (Uint32)phase;
    double fraction = phase - stop;
    SDL_Color from = cycle_color(icon->color_seed, stop);
    SDL_Color to = cycle_color(icon->color_seed, stop + 1);
    return blend_colors(from, to, fraction);
}

static void set_tint(SDL_Texture *sprite, const Particle *icon, const Settings *settings,
                     double depth, double age)
{
    double shade = SDL_min(1.0, 0.56 + 0.28 / (0.45 + depth));
    SDL_Color tint = (settings->color_mode==COLOR_PRIDE||settings->color_mode==COLOR_PRIDE_FLAGS) ? (SDL_Color){255,255,255,255} : tint_at(icon,settings,age);
    SDL_SetTextureColorMod(sprite, (Uint8)(tint.r * shade), (Uint8)(tint.g * shade), (Uint8)(tint.b * shade));
}

static double spawn_opacity(const Particle *icon, double age)
{
    double duration = SDL_clamp(48.0 / icon->speed_px, 0.12, 1.0);
    double progress = SDL_clamp(age / duration, 0.0, 1.0);
    return progress * progress * (3.0 - 2.0 * progress);
}

static double glyph_height(double unit_height, double depth)
{
    return SDL_max(2.0, unit_height / depth);
}

static SDL_FPoint trail_center(SDL_FPoint center, SDL_FPoint direction,
                               double head_height, double head_aspect, double sample_height, double sample_aspect)
{
    // Account for the growing glyph so the trail is measured from its rear edge.
    double width_growth = SDL_max(0.0, SDL_max(2.0, head_height * head_aspect) - SDL_max(2.0, sample_height * sample_aspect));
    double height_growth = head_height - sample_height;
    double offset = 0.5 * (SDL_fabs(direction.x) * width_growth + SDL_fabs(direction.y) * height_growth);
    return (SDL_FPoint){(float)(center.x - direction.x * offset), (float)(center.y - direction.y * offset)};
}

static void draw_glyph(SDL_Renderer *renderer, SDL_Texture *sprite, SDL_FPoint center,
                       double height, double aspect, Uint8 opacity)
{
    double width = SDL_max(2.0, height * aspect);
    SDL_FRect rect = {(float)(center.x - width / 2), (float)(center.y - height / 2),
                      (float)width, (float)height};
    SDL_SetTextureAlphaMod(sprite, opacity);
    SDL_RenderCopyF(renderer, sprite, NULL, &rect);
}

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Glyph glyph_cache[SDL_arraysize(glyphs)];
    Glyph pride_cache[SDL_arraysize(glyphs)][PRIDE_FLAG_COUNT];
    SDL_Texture *background;
    Particle icons[MAX_ICONS];
    Uint32 window_id;
} Screen;

static SDL_Texture *load_background(SDL_Renderer *renderer, const char *path)
{
    GError *error = NULL;
    SDL_RendererInfo info;
    int max_width = 4096;
    int max_height = 4096;
    if (SDL_GetRendererInfo(renderer, &info) == 0) {
        if (info.max_texture_width > 0)
            max_width = SDL_min(max_width, info.max_texture_width);
        if (info.max_texture_height > 0)
            max_height = SDL_min(max_height, info.max_texture_height);
    }
    int image_width = 0, image_height = 0;
    gdk_pixbuf_get_file_info(path, &image_width, &image_height);
    GdkPixbuf *image = image_width > max_width || image_height > max_height
        ? gdk_pixbuf_new_from_file_at_scale(path, max_width, max_height, TRUE, &error)
        : gdk_pixbuf_new_from_file(path, &error);
    if (!image) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not load background image: %s", error->message);
        g_error_free(error);
        return NULL;
    }

    Uint32 format = gdk_pixbuf_get_has_alpha(image) ? SDL_PIXELFORMAT_RGBA32 : SDL_PIXELFORMAT_RGB24;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(gdk_pixbuf_get_pixels(image),
        gdk_pixbuf_get_width(image), gdk_pixbuf_get_height(image), gdk_pixbuf_get_bits_per_sample(image) *
        gdk_pixbuf_get_n_channels(image), gdk_pixbuf_get_rowstride(image), format);
    SDL_Texture *texture = surface ? SDL_CreateTextureFromSurface(renderer, surface) : NULL;
    if (!texture)
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Could not prepare background image: %s", SDL_GetError());
    SDL_FreeSurface(surface);
    g_object_unref(image);
    return texture;
}

static void draw_background(Screen *screen, SDL_Color color, int width, int height)
{
    SDL_SetRenderDrawColor(screen->renderer, color.r, color.g, color.b, 255);
    SDL_RenderClear(screen->renderer);
    if (!screen->background)
        return;

    int image_width, image_height;
    if (SDL_QueryTexture(screen->background, NULL, NULL, &image_width, &image_height) < 0)
        return;
    double ratio = (double)width / height;
    SDL_Rect crop = {0, 0, image_width, image_height};
    if ((double)image_width / image_height > ratio) {
        crop.w = SDL_max(1, (int)(image_height * ratio));
        crop.x = (image_width - crop.w) / 2;
    } else {
        crop.h = SDL_max(1, (int)(image_width / ratio));
        crop.y = (image_height - crop.h) / 2;
    }
    SDL_RenderCopy(screen->renderer, screen->background, &crop, NULL);
}

static SDL_Color random_background(void)
{
    return (SDL_Color){(Uint8)(8 + rand() % 57), (Uint8)(8 + rand() % 57),
                       (Uint8)(8 + rand() % 57), 255};
}

static Glyph *glyph_for_icon(Screen*s,int i,const Particle*p,const Settings*settings){
 if(settings->color_mode!=COLOR_PRIDE_FLAGS)return &s->glyph_cache[i];
 Glyph*g=&s->pride_cache[i][p->pride_flag];if(!g->texture){SDL_Surface*m=pride_glyph(s->glyph_cache[i].mask,p->pride_flag);if(!m)return &s->glyph_cache[i];g->aspect=s->glyph_cache[i].aspect;g->texture=SDL_CreateTextureFromSurface(s->renderer,m);SDL_FreeSurface(m);if(g->texture)SDL_SetTextureBlendMode(g->texture,SDL_BLENDMODE_BLEND);}return g->texture?g:&s->glyph_cache[i];
}
static void draw_frame(Screen *screen, const Settings *settings, double dt, SDL_Color background)
{
    SDL_Renderer *renderer = screen->renderer;
    Particle *icons = screen->icons;
    int width, height;
    if (SDL_GetRendererOutputSize(renderer, &width, &height) < 0 || width <= 0 || height <= 0)
        return;
    draw_background(screen, background, width, height);

    int short_side = SDL_min(width, height);
    SDL_FPoint centers[MAX_ICONS];
    int order[MAX_ICONS];
    for (int i = 0; i < settings->count; ++i) {
        centers[i] = advance(&icons[i], dt, width, height, short_side / 3, settings);
        int j = i;
        while (j > 0 && icons[order[j - 1]].z < icons[i].z) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = i;
    }
    for (int i = 0; i < settings->count; ++i) {
        int index = order[i];
        Particle icon = icons[index];
        int samples = (settings->trail_ms + 31) / 32;
        double unit_height = short_side * 0.0008 * icon.size_percent;
        double head_height = glyph_height(unit_height, icon.z);
        const Glyph *head = glyph_for_icon(screen,glyph_for(&icon,icon.age),&icon,settings);
        double ray = SDL_max(1.0, ray_length(&icon, width, height));
        SDL_FPoint direction = {(float)(icon.x * width / ray), (float)(icon.y * height / ray)};
        double rate = icon.speed_px / SDL_max(1.0, 0.46 * ray);
        for (int step = samples; step >= 1; --step) {
            double fraction = (double)step / samples;
            double delay = settings->trail_ms * fraction / 1000;
            double inverse_depth = 1.0 / icon.z - rate * delay;
            if (icon.age < delay || inverse_depth <= 0)
                continue;
            Particle past = icon;
            past.z = 1.0 / inverse_depth;
            double sample_height = glyph_height(unit_height, past.z);
            double age = icon.age - delay;
            const Glyph *sample = glyph_for_icon(screen,glyph_for(&icon,age),&icon,settings);
            SDL_FPoint center = trail_center(project(&past, width, height), direction,
                head_height, head->aspect, sample_height, sample->aspect);
            Uint8 opacity = (Uint8)((78 - 51 * fraction) * spawn_opacity(&icon, age));
            set_tint(sample->texture, &icon, settings, past.z, age);
            draw_glyph(renderer, sample->texture, center, sample_height, sample->aspect, opacity);
        }
        set_tint(head->texture, &icon, settings, icon.z, icon.age);
        Uint8 opacity = (Uint8)(255 * spawn_opacity(&icon, icon.age));
        draw_glyph(renderer, head->texture, centers[index], head_height, head->aspect, opacity);
    }
    SDL_RenderPresent(renderer);
}

static SDL_Window *open_window(SDL_bool defer_fullscreen, int display)
{
    int position = SDL_WINDOWPOS_UNDEFINED;
    if (display >= 0)
        position = SDL_WINDOWPOS_CENTERED_DISPLAY(display);

    Uint32 flags = SDL_WINDOW_ALLOW_HIGHDPI |
        (defer_fullscreen ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_FULLSCREEN_DESKTOP);
    return SDL_CreateWindow("Flying Symbols", position, position, 640, 360, flags);
}

int main(int argc, char **argv)
{
    if (argc == 2 && SDL_strcmp(argv[1], "--end") == 0)
        return end_running_instance();
    if (argc == 2 && SDL_strcmp(argv[1], "--config") == 0) {
        Settings preferences = load_settings();
        FcConfig *fonts = load_font_config();
        if (!fonts) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not load fonts for settings.");
            return EXIT_FAILURE;
        }
        int result = show_settings(preferences);
        FcConfigDestroy(fonts);
        return result;
    }
    if (argc != 1) {
        SDL_Log("Usage: %s [--config | --end]", argv[0]);
        return EXIT_FAILURE;
    }
    Settings preferences = load_settings();
    const Settings *settings = &preferences;
    if (init_video() < 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        return EXIT_FAILURE;
    }
    if (TTF_Init() < 0) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", TTF_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }
    gchar *pid_path = register_running_instance();
    if (!pid_path) {
        SDL_SetError("Could not register the running instance");
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return EXIT_FAILURE;
    }
    struct sigaction stop_action = {0};
    stop_action.sa_handler = request_stop;
    sigemptyset(&stop_action.sa_mask);
    sigaction(SIGUSR1, &stop_action, NULL);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    SDL_bool wayland = SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0;
    int displays[MAX_MONITORS];
    int screen_count = configured_displays(settings, displays);
    SDL_bool defer_fullscreen = SDL_FALSE;
    if (screen_count == 0) {
        displays[0] = mouse_display();
        defer_fullscreen = wayland && displays[0] < 0;
        screen_count = 1;
    }

    FcConfig *fonts = load_font_config();
    Screen *screens = calloc((size_t)screen_count, sizeof(*screens));
    int status = EXIT_FAILURE;
    if (!screens) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not allocate screensaver windows.");
        goto cleanup;
    }
    if (!fonts) {
        SDL_SetError("Could not load installed fonts");
        goto startup_error;
    }
    Uint64 last = SDL_GetPerformanceCounter();
    double frequency = (double)SDL_GetPerformanceFrequency();
    srand((unsigned)last);
    SDL_Color background = settings->background_color;
    SDL_Color background_from = background;
    SDL_Color background_to = background;
    double background_time = 0;
    if (settings->background_mode == BACKGROUND_RANDOM) {
        background = background_from = random_background();
        background_to = random_background();
    }
    for (int i = 0; i < screen_count; ++i) {
        Screen *screen = &screens[i];
        screen->window = open_window(defer_fullscreen, displays[i]);
        if (!screen->window)
            goto startup_error;
        screen->window_id = SDL_GetWindowID(screen->window);
        screen->renderer = SDL_CreateRenderer(screen->window, -1, 0);
        if (!screen->renderer)
            goto startup_error;

        if (create_glyphs(screen->renderer, screen->glyph_cache, settings, fonts) < 0)
            goto startup_error;

        if (settings->background_mode == BACKGROUND_IMAGE && settings->background_image[0])
            screen->background = load_background(screen->renderer, settings->background_image);
        for (int j = 0; j < settings->count; ++j)
            spawn(&screen->icons[j], SDL_TRUE, settings);
        draw_frame(screen, settings, 0, background);
    }

    if (defer_fullscreen) {
        // Let the compositor assign the newly presented surface to an output.
        Screen *screen = &screens[0];
        Uint32 deadline = SDL_GetTicks() + 150;
        while (!SDL_TICKS_PASSED(SDL_GetTicks(), deadline)) {
            SDL_PumpEvents();
            SDL_Delay(5);
        }
        if (SDL_SetWindowFullscreen(screen->window, SDL_WINDOW_FULLSCREEN_DESKTOP) < 0)
            goto startup_error;
    }

    Uint32 exit_window = 0;
    SDL_Scancode exit_scancode = SDL_SCANCODE_UNKNOWN;
    while (!stop_requested) {
        Uint64 start = SDL_GetPerformanceCounter();
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE)) {
                status = EXIT_SUCCESS;
                goto cleanup;
            }
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST &&
                event.window.windowID == exit_window)
                exit_window = 0;

            // Consume the key release before another window can take focus.
            if (event.type == SDL_KEYUP && exit_window && event.key.windowID == exit_window &&
                event.key.keysym.scancode == exit_scancode) {
                status = EXIT_SUCCESS;
                goto cleanup;
            }
            if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == settings->key &&
                normalized_modifiers(event.key.keysym.mod) == settings->modifiers) {
                for (int i = 0; i < screen_count; ++i) {
                    if (event.key.windowID == screens[i].window_id) {
                        exit_window = event.key.windowID;
                        exit_scancode = event.key.keysym.scancode;
                        break;
                    }
                }
            }
        }

        // Ignore long pauses such as a suspended session, while honoring slow frames.
        double dt = SDL_min(1.0, (double)(start - last) / frequency);
        last = start;
        if (settings->background_mode == BACKGROUND_RANDOM) {
            background_time += dt;
            if (background_time >= 4) {
                background_time -= 4;
                background_from = background_to;
                background_to = random_background();
            }
            background = blend_colors(background_from, background_to, SDL_min(1.0, background_time / 1.25));
        }
        for (int i = 0; i < screen_count; ++i) {
            Screen *screen = &screens[i];
            draw_frame(screen, settings, dt, background);
        }
        double elapsed_ms = (double)(SDL_GetPerformanceCounter() - start) * 1000 / frequency;
        if (elapsed_ms < 16)
            SDL_Delay((Uint32)(16 - elapsed_ms));
    }
    status = EXIT_SUCCESS;
    goto cleanup;

startup_error:
    SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
cleanup:
    // Let Wayland deliver outstanding frame callbacks before destroying surfaces.
    if (SDL_GetCurrentVideoDriver() && SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
        for (int i = 0; i < 3; ++i) {
            SDL_PumpEvents();
            SDL_Delay(16);
        }
    }
    if (screens) {
        for (int i = 0; i < screen_count; ++i) {
            Screen *screen = &screens[i];
            for (size_t j = 0; j < SDL_arraysize(screen->glyph_cache); ++j) {
                if(screen->glyph_cache[j].texture)SDL_DestroyTexture(screen->glyph_cache[j].texture);
                if(screen->glyph_cache[j].mask)SDL_FreeSurface(screen->glyph_cache[j].mask);
                for(int f=0;f<PRIDE_FLAG_COUNT;f++)if(screen->pride_cache[j][f].texture)SDL_DestroyTexture(screen->pride_cache[j][f].texture);
            }
            if (screen->background)
                SDL_DestroyTexture(screen->background);
            if (screen->renderer)
                SDL_DestroyRenderer(screen->renderer);
            if (screen->window)
                SDL_DestroyWindow(screen->window);
        }
    }
    free(screens);
    if (fonts)
        FcConfigDestroy(fonts);
    if (pid_path) {
        gchar *contents = NULL;
        if (g_file_get_contents(pid_path, &contents, NULL, NULL)) {
            char *end = NULL;
            long owner_pid = strtol(contents, &end, 10);
            if (owner_pid == (long)getpid())
                g_unlink(pid_path);
            g_free(contents);
        }
        g_free(pid_path);
    }
    TTF_Quit();
    SDL_Quit();
    return status;
}
