#include "settings.h"
#include <gtk/gtk.h>
#include <stdlib.h>

#define GROUP "Flying Symbols"
#define LEGACY_GROUP "Flying Skulls"

static char *settings_path(const char *directory)
{
    return g_build_filename(g_get_user_config_dir(), directory, "settings.ini", NULL);
}

static int read_int(GKeyFile *file, const char *group, const char *key, int fallback, int min, int max)
{
    GError *error = NULL;
    int value = g_key_file_get_integer(file, group, key, &error);
    if (error || value < min || value > max)
        value = fallback;
    g_clear_error(&error);
    return value;
}

static SDL_Color unpack_color(int rgb)
{
    return (SDL_Color){(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255};
}

static int pack_color(SDL_Color color)
{
    return (color.r << 16) | (color.g << 8) | color.b;
}

Settings load_settings(void)
{
    Settings settings = {
        .icon_styles = ICON_DEFAULT,
        .count = DEFAULT_ICONS, .speed_px = DEFAULT_SPEED_PX, .trail_ms = DEFAULT_TRAIL_MS,
        .randomize_speed = SDL_TRUE, .randomize_size = SDL_TRUE,
        .min_speed_px = DEFAULT_MIN_SPEED_PX, .max_speed_px = DEFAULT_MAX_SPEED_PX,
        .size_percent = DEFAULT_SIZE_PERCENT, .min_size_percent = DEFAULT_MIN_SIZE_PERCENT,
        .max_size_percent = DEFAULT_MAX_SIZE_PERCENT, .key = SDLK_ESCAPE,
        .color_mode = COLOR_CYCLE, .color = {255, 91, 112, 255},
        .background_mode = BACKGROUND_SOLID, .background_color = {0, 0, 0, 255},
        .background_image = "", .monitor_count = 0,
    };
    char *path = settings_path("flying-symbols");
    const char *group = GROUP;
    if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
        g_free(path);
        path = settings_path("flying-skulls");
        group = LEGACY_GROUP;
    }
    GKeyFile *file = g_key_file_new();
    if (g_key_file_load_from_file(file, path, G_KEY_FILE_NONE, NULL)) {
        settings.icon_styles = (unsigned)read_int(file, group, "IconStyles", ICON_DEFAULT, 1, ICON_ALL);
        settings.count = read_int(file, group, "Count", settings.count, 1, MAX_ICONS);
        int legacy_percent = read_int(file, group, "SpeedPercent", 0, 10, 500);
        int legacy_speed = legacy_percent ? (legacy_percent * 3 + 1) / 2 : settings.speed_px;
        settings.speed_px = read_int(file, group, "SpeedPixelsPerSecond", legacy_speed, 1, MAX_SPEED_PX);
        settings.randomize_speed = read_int(file, group, "RandomizeSpeed", settings.randomize_speed, 0, 1);
        int min_speed = read_int(file, group, "MinimumSpeedPixelsPerSecond",
            DEFAULT_MIN_SPEED_PX, 1, MAX_SPEED_PX);
        int max_speed = read_int(file, group, "MaximumSpeedPixelsPerSecond",
            DEFAULT_MAX_SPEED_PX, 1, MAX_SPEED_PX);
        settings.min_speed_px = SDL_min(min_speed, max_speed);
        settings.max_speed_px = SDL_max(min_speed, max_speed);
        settings.size_percent = read_int(file, group, "SizePercent", DEFAULT_SIZE_PERCENT,
            MIN_SIZE_PERCENT, MAX_SIZE_PERCENT);
        settings.randomize_size = read_int(file, group, "RandomizeSize", settings.randomize_size, 0, 1);
        int min_size = read_int(file, group, "MinimumSizePercent", DEFAULT_MIN_SIZE_PERCENT,
            MIN_SIZE_PERCENT, MAX_SIZE_PERCENT);
        int max_size = read_int(file, group, "MaximumSizePercent", DEFAULT_MAX_SIZE_PERCENT,
            MIN_SIZE_PERCENT, MAX_SIZE_PERCENT);
        settings.min_size_percent = SDL_min(min_size, max_size);
        settings.max_size_percent = SDL_max(min_size, max_size);
        settings.trail_ms = read_int(file, group, "TrailMilliseconds", settings.trail_ms, 0, 600);
        settings.key = read_int(file, group, "ExitKey", settings.key, 1, G_MAXINT);
        settings.modifiers = read_int(file, group, "ExitModifiers", 0, 0, G_MAXUINT16);
        int multicolor = read_int(file, group, "Multicolor", -1, 0, 1);
        settings.color_mode = read_int(file, group, "ColorMode",
            multicolor < 0 ? settings.color_mode : (multicolor ? COLOR_RANDOM : COLOR_SINGLE),
            COLOR_RANDOM, COLOR_PRIDE_FLAGS);
        settings.background_mode = read_int(file, group, "BackgroundMode",
            BACKGROUND_SOLID, BACKGROUND_SOLID, BACKGROUND_IMAGE);
        settings.background_color = unpack_color(read_int(file, group, "BackgroundColor", 0, 0, 0xffffff));
        char *image = g_key_file_get_string(file, group, "BackgroundImage", NULL);
        if (image) {
            SDL_strlcpy(settings.background_image, image, sizeof(settings.background_image));
            g_free(image);
        }
        int count = read_int(file, group, "MonitorCount", -1, 0, MAX_MONITORS);
        if (count >= 0)
            settings.monitor_count = 0;
        if (count < 0) {
            char *name = g_key_file_get_string(file, group, "Monitor", NULL);
            if (name)
                settings.monitor_count = 0;
            if (name && name[0]) {
                Monitor *monitor = &settings.monitors[settings.monitor_count++];
                SDL_strlcpy(monitor->name, name, sizeof(monitor->name));
                monitor->position.x = read_int(file, group, "MonitorX", 0, G_MININT, G_MAXINT);
                monitor->position.y = read_int(file, group, "MonitorY", 0, G_MININT, G_MAXINT);
            }
            g_free(name);
        }
        for (int i = 0; i < count; ++i) {
            char group[24];
            g_snprintf(group, sizeof(group), "Monitor %d", i + 1);
            char *name = g_key_file_get_string(file, group, "Name", NULL);
            if (name && name[0]) {
                Monitor *monitor = &settings.monitors[settings.monitor_count++];
                SDL_strlcpy(monitor->name, name, sizeof(monitor->name));
                monitor->position.x = read_int(file, group, "X", 0, G_MININT, G_MAXINT);
                monitor->position.y = read_int(file, group, "Y", 0, G_MININT, G_MAXINT);
            }
            g_free(name);
        }
        int rgb = read_int(file, group, "Color", pack_color(settings.color), 0, 0xffffff);
        settings.color = unpack_color(rgb);
    }
    g_key_file_unref(file);
    g_free(path);
    return settings;
}

static gboolean save_settings(Settings settings, GError **error)
{
    char *path = settings_path("flying-symbols");
    char *directory = g_path_get_dirname(path);
    gboolean saved = FALSE;
    if (g_mkdir_with_parents(directory, 0700) == 0) {
        GKeyFile *file = g_key_file_new();
        g_key_file_set_integer(file, GROUP, "IconStyles", settings.icon_styles);
        g_key_file_set_integer(file, GROUP, "Count", settings.count);
        g_key_file_set_integer(file, GROUP, "SpeedPixelsPerSecond", settings.speed_px);
        g_key_file_set_integer(file, GROUP, "RandomizeSpeed", settings.randomize_speed);
        g_key_file_set_integer(file, GROUP, "MinimumSpeedPixelsPerSecond", settings.min_speed_px);
        g_key_file_set_integer(file, GROUP, "MaximumSpeedPixelsPerSecond", settings.max_speed_px);
        g_key_file_set_integer(file, GROUP, "SizePercent", settings.size_percent);
        g_key_file_set_integer(file, GROUP, "RandomizeSize", settings.randomize_size);
        g_key_file_set_integer(file, GROUP, "MinimumSizePercent", settings.min_size_percent);
        g_key_file_set_integer(file, GROUP, "MaximumSizePercent", settings.max_size_percent);
        g_key_file_set_integer(file, GROUP, "TrailMilliseconds", settings.trail_ms);
        g_key_file_set_integer(file, GROUP, "ExitKey", settings.key);
        g_key_file_set_integer(file, GROUP, "ExitModifiers", settings.modifiers);
        g_key_file_set_integer(file, GROUP, "ColorMode", settings.color_mode);
        g_key_file_set_integer(file, GROUP, "BackgroundMode", settings.background_mode);
        g_key_file_set_integer(file, GROUP, "BackgroundColor", pack_color(settings.background_color));
        g_key_file_set_string(file, GROUP, "BackgroundImage", settings.background_image);
        g_key_file_set_integer(file, GROUP, "MonitorCount", settings.monitor_count);
        for (int i = 0; i < settings.monitor_count; ++i) {
            char group[24];
            g_snprintf(group, sizeof(group), "Monitor %d", i + 1);
            const Monitor *monitor = &settings.monitors[i];
            g_key_file_set_string(file, group, "Name", monitor->name);
            g_key_file_set_integer(file, group, "X", monitor->position.x);
            g_key_file_set_integer(file, group, "Y", monitor->position.y);
        }
        g_key_file_set_integer(file, GROUP, "Color", pack_color(settings.color));
        saved = g_key_file_save_to_file(file, path, error);
        g_key_file_unref(file);
    } else {
        g_set_error(error, G_FILE_ERROR, G_FILE_ERROR_FAILED, "Could not create %s", directory);
    }
    g_free(directory);
    g_free(path);
    return saved;
}

int init_video(void)
{
    SDL_SetMainReady();
    if (SDL_getenv("WAYLAND_DISPLAY"))
        SDL_SetHintWithPriority(SDL_HINT_VIDEODRIVER, "wayland,x11", SDL_HINT_DEFAULT);
    return SDL_Init(SDL_INIT_VIDEO);
}

static Monitor detected_monitor(int display)
{
    Monitor monitor = {0};
    const char *name = SDL_GetDisplayName(display);
    SDL_strlcpy(monitor.name, name ? name : "Display", sizeof(monitor.name));
    SDL_Rect bounds;
    if (SDL_GetDisplayBounds(display, &bounds) == 0)
        monitor.position = (SDL_Point){bounds.x, bounds.y};
    return monitor;
}

int configured_displays(const Settings *settings, int displays[MAX_MONITORS])
{
    int count = SDL_clamp(SDL_GetNumVideoDisplays(), 0, MAX_MONITORS);
    int selected = 0;
    SDL_bool used[MAX_MONITORS] = {0};
    Monitor detected[MAX_MONITORS];
    for (int display = 0; display < count; ++display)
        detected[display] = detected_monitor(display);

    for (int i = 0; i < settings->monitor_count; ++i) {
        const Monitor *monitor = &settings->monitors[i];
        int match = -1;
        for (int display = 0; display < count; ++display) {
            if (used[display] || SDL_strcmp(detected[display].name, monitor->name) != 0)
                continue;
            if (match < 0)
                match = display;
            if (detected[display].position.x == monitor->position.x &&
                detected[display].position.y == monitor->position.y) {
                match = display;
                break;
            }
        }
        if (match >= 0) {
            used[match] = SDL_TRUE;
            displays[selected++] = match;
        }
    }
    return selected;
}

int mouse_display(void)
{
    const char *driver = SDL_GetCurrentVideoDriver();
    if (SDL_strcmp(driver, "x11") == 0) {
        SDL_Point pointer;
        SDL_GetGlobalMouseState(&pointer.x, &pointer.y);
        return SDL_GetPointDisplayIndex(&pointer);
    }
    if (SDL_strcmp(driver, "wayland") != 0)
        return -1;

    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus)
        return -1;
    GVariant *reply = g_dbus_connection_call_sync(bus, "org.kde.KWin", "/KWin", "org.kde.KWin",
        "activeOutputName", NULL, G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NO_AUTO_START,
        500, NULL, NULL);
    int match = -1;
    if (reply) {
        const char *output;
        g_variant_get(reply, "(&s)", &output);
        int count = SDL_GetNumVideoDisplays();
        for (int display = 0; display < count; ++display) {
            const char *name = SDL_GetDisplayName(display);
            if (name && SDL_strcmp(name, output) == 0) {
                match = display;
                break;
            }
        }
        g_variant_unref(reply);
    }
    g_object_unref(bus);
    return match;
}

Uint16 normalized_modifiers(Uint16 modifiers)
{
    return ((modifiers & KMOD_CTRL) ? KMOD_CTRL : 0) |
           ((modifiers & KMOD_SHIFT) ? KMOD_SHIFT : 0) |
           ((modifiers & KMOD_ALT) ? KMOD_ALT : 0) |
           ((modifiers & KMOD_GUI) ? KMOD_GUI : 0);
}

static SDL_Keycode keycode(guint keyval)
{
    switch (keyval) {
    case GDK_KEY_Return: case GDK_KEY_KP_Enter: return SDLK_RETURN;
    case GDK_KEY_Escape: return SDLK_ESCAPE;
    case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: return SDLK_TAB;
    case GDK_KEY_BackSpace: return SDLK_BACKSPACE;
    case GDK_KEY_Delete: return SDLK_DELETE;
    case GDK_KEY_Page_Up: return SDLK_PAGEUP;
    case GDK_KEY_Page_Down: return SDLK_PAGEDOWN;
    default: break;
    }
    const char *name = gdk_keyval_name(keyval);
    SDL_Keycode key = name ? SDL_GetKeyFromName(name) : SDLK_UNKNOWN;
    gunichar letter = gdk_keyval_to_unicode(gdk_keyval_to_lower(keyval));
    return key != SDLK_UNKNOWN ? key : (letter >= 32 ? (SDL_Keycode)letter : SDLK_UNKNOWN);
}

typedef struct {
    Settings settings;
    GtkButton *button;
    gboolean capturing;
} Shortcut;

static void update_shortcut(Shortcut *shortcut)
{
    Uint16 mods = shortcut->settings.modifiers;
    char *text = g_strdup_printf("%s%s%s%s%s",
        mods & KMOD_CTRL ? "Ctrl+" : "", mods & KMOD_ALT ? "Alt+" : "",
        mods & KMOD_SHIFT ? "Shift+" : "", mods & KMOD_GUI ? "Super+" : "",
        SDL_GetKeyName(shortcut->settings.key));
    gtk_button_set_label(shortcut->button, text);
    g_free(text);
}

static void capture_shortcut(GtkButton *button, gpointer data)
{
    Shortcut *shortcut = data;
    shortcut->capturing = TRUE;
    gtk_button_set_label(button, "Press a key or shortcut…");
}

static gboolean shortcut_pressed(GtkWidget *widget, GdkEventKey *event, gpointer data)
{

    Shortcut *shortcut = data;
    if (!shortcut->capturing)
        return FALSE;
    GdkKeymap *map = gdk_keymap_get_for_display(gtk_widget_get_display(widget));
    guint unshifted = event->keyval;
    gdk_keymap_translate_keyboard_state(map, event->hardware_keycode, 0, event->group,
                                        &unshifted, NULL, NULL, NULL);
    SDL_Keycode key = keycode(unshifted);
    if (!event->is_modifier && key != SDLK_UNKNOWN) {
        shortcut->settings.key = key;
        shortcut->settings.modifiers =
            ((event->state & GDK_CONTROL_MASK) ? KMOD_CTRL : 0) |
            ((event->state & GDK_SHIFT_MASK) ? KMOD_SHIFT : 0) |
            ((event->state & GDK_MOD1_MASK) ? KMOD_ALT : 0) |
            ((event->state & (GDK_SUPER_MASK | GDK_META_MASK | GDK_MOD4_MASK)) ? KMOD_GUI : 0);
        shortcut->capturing = FALSE;
        update_shortcut(shortcut);
    }
    return TRUE;
}

static void add_row(GtkGrid *grid, int row, const char *text, GtkWidget *control)
{
    GtkWidget *label = gtk_label_new_with_mnemonic(text);
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_label_set_mnemonic_widget(GTK_LABEL(label), control);
    gtk_widget_set_hexpand(control, TRUE);
    gtk_grid_attach(grid, label, 0, row, 1, 1);
    gtk_grid_attach(grid, control, 1, row, 1, 1);
}

static void mode_changed(GtkComboBox *mode, gpointer color)
{
    gtk_widget_set_sensitive(GTK_WIDGET(color), gtk_combo_box_get_active(mode) == COLOR_SINGLE);
}

typedef struct {
    GtkWidget *color;
    GtkWidget *image;
} BackgroundControls;

static void background_mode_changed(GtkComboBox *mode, gpointer data)
{
    BackgroundControls *controls = data;
    int selected = gtk_combo_box_get_active(mode);
    gtk_widget_set_sensitive(controls->color, selected == BACKGROUND_SOLID);
    gtk_widget_set_sensitive(controls->image, selected == BACKGROUND_IMAGE);
}

static GtkWidget *color_button(SDL_Color color)
{
    GdkRGBA rgba = {color.r / 255.0, color.g / 255.0, color.b / 255.0, 1.0};
    return gtk_color_button_new_with_rgba(&rgba);
}

static SDL_Color chosen_color(GtkWidget *button)
{
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(button), &rgba);
    return (SDL_Color){(Uint8)(rgba.red * 255 + 0.5), (Uint8)(rgba.green * 255 + 0.5),
                       (Uint8)(rgba.blue * 255 + 0.5), 255};
}

typedef struct {
    GtkToggleButton *automatic;
    GtkWidget *checks[MAX_MONITORS];
    int count;
    gboolean updating;
} MonitorChecks;

static void monitor_check_toggled(GtkToggleButton *button, gpointer data)
{
    MonitorChecks *checks = data;
    if (checks->updating)
        return;

    checks->updating = TRUE;
    if (button == checks->automatic && gtk_toggle_button_get_active(button)) {
        for (int i = 0; i < checks->count; ++i)
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(checks->checks[i]), FALSE);
    }
    gboolean any_fixed = FALSE;
    for (int i = 0; i < checks->count; ++i)
        any_fixed |= gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(checks->checks[i]));
    gtk_toggle_button_set_active(checks->automatic, !any_fixed);
    checks->updating = FALSE;
}

static void choose_monitors(GtkButton *button, gpointer data)
{
    Settings *settings = data;
    GtkWindow *parent = GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(button)));
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Select Monitors", parent,
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, "_Cancel", GTK_RESPONSE_CANCEL,
        "_Apply", GTK_RESPONSE_ACCEPT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 430, -1);
    GtkWidget *list = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(list), 16);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(scroll), 360);
    gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(scroll), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), list);
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), scroll);

    GtkWidget *automatic = gtk_check_button_new_with_label("Monitor with mouse focus");
    gtk_box_pack_start(GTK_BOX(list), automatic, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(list), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
    int count = SDL_clamp(SDL_GetNumVideoDisplays(), 0, MAX_MONITORS);
    int selected[MAX_MONITORS];
    int selected_count = configured_displays(settings, selected);
    MonitorChecks checks = {.automatic = GTK_TOGGLE_BUTTON(automatic), .count = count};
    gtk_toggle_button_set_active(checks.automatic, selected_count == 0);
    Monitor detected[MAX_MONITORS];
    for (int display = 0; display < count; ++display) {
        detected[display] = detected_monitor(display);
        SDL_Rect bounds = {0};
        SDL_GetDisplayBounds(display, &bounds);
        char *label = g_strdup_printf("%d. %s (%d × %d at %d, %d)", display + 1,
            detected[display].name, bounds.w, bounds.h, bounds.x, bounds.y);
        checks.checks[display] = gtk_check_button_new_with_label(label);
        g_free(label);
        for (int i = 0; i < selected_count; ++i) {
            if (selected[i] == display)
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(checks.checks[display]), TRUE);
        }
        gtk_box_pack_start(GTK_BOX(list), checks.checks[display], FALSE, FALSE, 0);
        g_signal_connect(checks.checks[display], "toggled", G_CALLBACK(monitor_check_toggled), &checks);
    }
    g_signal_connect(automatic, "toggled", G_CALLBACK(monitor_check_toggled), &checks);

    gtk_widget_show_all(dialog);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT && count > 0) {
        settings->monitor_count = 0;
        for (int display = 0; display < count; ++display) {
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(checks.checks[display])))
                settings->monitors[settings->monitor_count++] = detected[display];
        }
    }
    gtk_widget_destroy(dialog);
}

typedef struct {
    GtkWidget *fixed;
    GtkWidget *minimum;
    GtkWidget *maximum;
} RangeControls;

static void range_mode_changed(GtkToggleButton *toggle, gpointer data)
{
    RangeControls *controls = data;
    gboolean randomize = gtk_toggle_button_get_active(toggle);
    gtk_widget_set_sensitive(controls->fixed, !randomize);
    gtk_widget_set_sensitive(controls->minimum, randomize);
    gtk_widget_set_sensitive(controls->maximum, randomize);
}

static void range_limit_changed(GtkSpinButton *spin, gpointer data)
{
    RangeControls *controls = data;
    GtkSpinButton *minimum = GTK_SPIN_BUTTON(controls->minimum);
    GtkSpinButton *maximum = GTK_SPIN_BUTTON(controls->maximum);
    double lower = gtk_spin_button_get_value(minimum);
    double upper = gtk_spin_button_get_value(maximum);
    if (lower > upper) {
        if (spin == minimum)
            gtk_spin_button_set_value(maximum, lower);
        else
            gtk_spin_button_set_value(minimum, upper);
    }
}

static GtkGrid *add_tab(GtkNotebook *notebook, const char *title)
{
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 18);
    gtk_widget_set_valign(grid, GTK_ALIGN_START);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 18);
    gtk_notebook_append_page(notebook, grid, gtk_label_new(title));
    return GTK_GRID(grid);
}


static void draw_style_icon(GtkWidget *widget, cairo_t *cr, gpointer data)
{
    int style = GPOINTER_TO_INT(data);
    GtkAllocation allocation;
    gtk_widget_get_allocation(widget, &allocation);
    double side = MIN(allocation.width, allocation.height);
    if (side <= 0)
        return;

    GdkRGBA color;
    gtk_style_context_get_color(gtk_widget_get_style_context(widget),
                                gtk_widget_get_state_flags(widget), &color);
    cairo_save(cr);
    cairo_translate(cr, (allocation.width - side) / 2, (allocation.height - side) / 2);
    cairo_scale(cr, side / 100.0, side / 100.0);
    cairo_set_source_rgba(cr, color.red, color.green, color.blue, color.alpha);
    cairo_set_line_width(cr, 5.0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

    if (style == ICON_SMILEY || style == ICON_PIRATE_SMILEY) {
        cairo_arc(cr, 50, 50, 46, 0, 6.283185307179586);
        cairo_stroke(cr);
        if (style == ICON_PIRATE_SMILEY) {
            cairo_move_to(cr, 22, 14);
            cairo_line_to(cr, 95, 39);
            cairo_stroke(cr);
            cairo_save(cr);
            cairo_translate(cr, 68, 35);
            cairo_rotate(cr, 17.0 * 0.017453292519943295);
            cairo_scale(cr, 17, 12);
            cairo_arc(cr, 0, 0, 1, 0, 6.283185307179586);
            cairo_restore(cr);
            cairo_fill(cr);
            cairo_save(cr);
            cairo_translate(cr, 35, 37);
            cairo_scale(cr, 8, 11);
            cairo_arc(cr, 0, 0, 1, 0, 6.283185307179586);
            cairo_restore(cr);
            cairo_fill(cr);
        } else {
            cairo_save(cr);
            cairo_translate(cr, 35, 37);
            cairo_scale(cr, 8, 11);
            cairo_arc(cr, 0, 0, 1, 0, 6.283185307179586);
            cairo_restore(cr);
            cairo_fill(cr);
            cairo_save(cr);
            cairo_translate(cr, 67, 37);
            cairo_scale(cr, 8, 11);
            cairo_arc(cr, 0, 0, 1, 0, 6.283185307179586);
            cairo_restore(cr);
            cairo_fill(cr);
        }
        cairo_move_to(cr, 19, 54);
        cairo_curve_to(cr, 25, 80, 78, 80, 83, 54);
        cairo_stroke(cr);
    } else if (style == ICON_SKULL || style == ICON_CROSSBONES) {
        if (style == ICON_CROSSBONES) {
            cairo_set_line_width(cr, 9.0);
            cairo_move_to(cr, 23, 80); cairo_line_to(cr, 77, 54); cairo_stroke(cr);
            cairo_move_to(cr, 25, 53); cairo_line_to(cr, 77, 81); cairo_stroke(cr);
            cairo_arc(cr, 20, 82, 5, 0, 6.283185307179586); cairo_fill(cr);
            cairo_arc(cr, 80, 52, 5, 0, 6.283185307179586); cairo_fill(cr);
            cairo_arc(cr, 21, 52, 5, 0, 6.283185307179586); cairo_fill(cr);
            cairo_arc(cr, 81, 82, 5, 0, 6.283185307179586); cairo_fill(cr);
        }
        cairo_set_line_width(cr, 5.0);
        cairo_move_to(cr, 20, 49);
        cairo_curve_to(cr, 17, 22, 32, 12, 50, 12);
        cairo_curve_to(cr, 70, 12, 84, 25, 81, 50);
        cairo_line_to(cr, 76, 65);
        cairo_line_to(cr, 70, 65); cairo_line_to(cr, 70, 82);
        cairo_line_to(cr, 30, 82); cairo_line_to(cr, 30, 65);
        cairo_line_to(cr, 24, 65); cairo_close_path(cr);
        cairo_stroke(cr);
        cairo_arc(cr, 37, 45, 6, 0, 6.283185307179586); cairo_fill(cr);
        cairo_arc(cr, 63, 45, 6, 0, 6.283185307179586); cairo_fill(cr);
        cairo_move_to(cr, 50, 51); cairo_line_to(cr, 46, 58); cairo_line_to(cr, 54, 58);
        cairo_close_path(cr); cairo_fill(cr);
        for (int x = 38; x <= 62; x += 8) {
            cairo_move_to(cr, x, 67); cairo_line_to(cr, x, 80);
        }
        cairo_stroke(cr);
    } else {
        // Keep a quiet aligned icon gutter for styles without a dedicated preview.
        cairo_set_line_width(cr, 3.0);
        if (style == ICON_LIGHTNING) {
            cairo_move_to(cr, 56, 12); cairo_line_to(cr, 74, 12); cairo_line_to(cr, 57, 46);
            cairo_line_to(cr, 76, 46); cairo_line_to(cr, 33, 90); cairo_line_to(cr, 44, 58);
            cairo_line_to(cr, 27, 58); cairo_close_path(cr); cairo_fill(cr);
        } else if (style == ICON_ANARCHY) {
            cairo_arc(cr, 50, 50, 36, 0, 6.283185307179586); cairo_stroke(cr);
            cairo_move_to(cr, 29, 72); cairo_line_to(cr, 50, 25); cairo_line_to(cr, 72, 72);
            cairo_stroke(cr); cairo_move_to(cr, 38, 59); cairo_line_to(cr, 62, 59); cairo_stroke(cr);
        } else if (style == ICON_XO) {
            cairo_move_to(cr, 24, 26); cairo_line_to(cr, 45, 69);
            cairo_move_to(cr, 45, 26); cairo_line_to(cr, 24, 69); cairo_stroke(cr);
            cairo_arc(cr, 72, 48, 18, 0, 6.283185307179586); cairo_stroke(cr);
        } else if (style == ICON_FLAGS) {
            cairo_move_to(cr, 31, 88); cairo_line_to(cr, 31, 17); cairo_stroke(cr);
            cairo_move_to(cr, 34, 20); cairo_line_to(cr, 73, 27); cairo_line_to(cr, 56, 41);
            cairo_line_to(cr, 34, 38); cairo_close_path(cr); cairo_fill(cr);
        }
    }
    cairo_restore(cr);
}

static void icon_toggled(GtkToggleButton *button, gpointer data)
{
    GtkWidget **icons = data;
    if (gtk_toggle_button_get_active(button))
        return;
    for (int i = 0; i < ICON_STYLE_COUNT; ++i) {
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(icons[i])))
            return;
    }
    gtk_toggle_button_set_active(button, TRUE);
}

int show_settings(Settings settings)
{
    if (!gtk_init_check(NULL, NULL)) {
        g_printerr("Could not open the graphical settings window.\n");
        return EXIT_FAILURE;
    }
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Flying Symbols Settings", NULL,
        GTK_DIALOG_USE_HEADER_BAR, "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 480, -1);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_container_add(GTK_CONTAINER(gtk_dialog_get_content_area(GTK_DIALOG(dialog))), notebook);
    GtkGrid *animation = add_tab(GTK_NOTEBOOK(notebook), "Animation");
    GtkGrid *icon_styles = add_tab(GTK_NOTEBOOK(notebook), "Icon Styles");
    GtkGrid *colors = add_tab(GTK_NOTEBOOK(notebook), "Colors");
    GtkGrid *background = add_tab(GTK_NOTEBOOK(notebook), "Background");
    GtkGrid *controls = add_tab(GTK_NOTEBOOK(notebook), "Display & Controls");

    GtkWidget *count = gtk_spin_button_new_with_range(1, MAX_ICONS, 1);
    GtkWidget *speed = gtk_spin_button_new_with_range(1, MAX_SPEED_PX, 1);
    GtkWidget *randomize_speed = gtk_check_button_new_with_mnemonic("_Randomize each icon’s speed");
    GtkWidget *min_speed = gtk_spin_button_new_with_range(1, MAX_SPEED_PX, 1);
    GtkWidget *max_speed = gtk_spin_button_new_with_range(1, MAX_SPEED_PX, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(min_speed), settings.min_speed_px);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(max_speed), settings.max_speed_px);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(randomize_speed), settings.randomize_speed);
    RangeControls speed_controls = {speed, min_speed, max_speed};
    range_mode_changed(GTK_TOGGLE_BUTTON(randomize_speed), &speed_controls);
    g_signal_connect(randomize_speed, "toggled", G_CALLBACK(range_mode_changed), &speed_controls);
    g_signal_connect(min_speed, "value-changed", G_CALLBACK(range_limit_changed), &speed_controls);
    g_signal_connect(max_speed, "value-changed", G_CALLBACK(range_limit_changed), &speed_controls);
    GtkWidget *size = gtk_spin_button_new_with_range(MIN_SIZE_PERCENT, MAX_SIZE_PERCENT, 1);
    GtkWidget *randomize_size = gtk_check_button_new_with_mnemonic("Randomize each icon’s si_ze");
    GtkWidget *min_size = gtk_spin_button_new_with_range(MIN_SIZE_PERCENT, MAX_SIZE_PERCENT, 1);
    GtkWidget *max_size = gtk_spin_button_new_with_range(MIN_SIZE_PERCENT, MAX_SIZE_PERCENT, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(size), settings.size_percent);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(min_size), settings.min_size_percent);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(max_size), settings.max_size_percent);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(randomize_size), settings.randomize_size);
    RangeControls size_controls = {size, min_size, max_size};
    range_mode_changed(GTK_TOGGLE_BUTTON(randomize_size), &size_controls);
    g_signal_connect(randomize_size, "toggled", G_CALLBACK(range_mode_changed), &size_controls);
    g_signal_connect(min_size, "value-changed", G_CALLBACK(range_limit_changed), &size_controls);
    g_signal_connect(max_size, "value-changed", G_CALLBACK(range_limit_changed), &size_controls);
    GtkWidget *trail = gtk_spin_button_new_with_range(0, 600, 1);
    GtkWidget *key = gtk_button_new();
    GtkWidget *mode = gtk_combo_box_text_new();
    GtkWidget *color = color_button(settings.color);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(count), settings.count);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(speed), settings.speed_px);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(trail), settings.trail_ms);
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode), "Multicolor");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode), "Single color");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode), "Color cycle");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode), "Pride rainbow");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(mode), "Pride flags (random)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(mode), settings.color_mode);
    mode_changed(GTK_COMBO_BOX(mode), color);
    g_signal_connect(mode, "changed", G_CALLBACK(mode_changed), color);

    GtkWidget *background_mode = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(background_mode), "Solid color");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(background_mode), "Random colors");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(background_mode), "Image");
    gtk_combo_box_set_active(GTK_COMBO_BOX(background_mode), settings.background_mode);
    GtkWidget *background_color = color_button(settings.background_color);
    GtkWidget *background_image = gtk_file_chooser_button_new("Select Background Image",
        GTK_FILE_CHOOSER_ACTION_OPEN);
    GtkFileFilter *images = gtk_file_filter_new();
    gtk_file_filter_set_name(images, "Images");
    gtk_file_filter_add_pixbuf_formats(images);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(background_image), images);
    if (settings.background_image[0])
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(background_image), settings.background_image);
    BackgroundControls background_controls = {background_color, background_image};
    background_mode_changed(GTK_COMBO_BOX(background_mode), &background_controls);
    g_signal_connect(background_mode, "changed", G_CALLBACK(background_mode_changed), &background_controls);

    GtkWidget *monitor = gtk_button_new_with_mnemonic("_Select Monitors…");
    gboolean video_ready = init_video() == 0;
    gtk_widget_set_sensitive(monitor, video_ready);
    g_signal_connect(monitor, "clicked", G_CALLBACK(choose_monitors), &settings);

    Shortcut shortcut = {settings, GTK_BUTTON(key), FALSE};
    update_shortcut(&shortcut);
    g_signal_connect(key, "clicked", G_CALLBACK(capture_shortcut), &shortcut);
    g_signal_connect(dialog, "key-press-event", G_CALLBACK(shortcut_pressed), &shortcut);
    add_row(animation, 0, "_Icons on screen", count);
    add_row(animation, 1, "S_peed (px/s)", speed);
    gtk_grid_attach(animation, randomize_speed, 1, 2, 1, 1);
    add_row(animation, 3, "Mi_nimum speed (px/s)", min_speed);
    add_row(animation, 4, "Ma_ximum speed (px/s)", max_speed);
    add_row(animation, 5, "Icon s_ize (%)", size);
    gtk_grid_attach(animation, randomize_size, 1, 6, 1, 1);
    add_row(animation, 7, "Minimum size (%)", min_size);
    add_row(animation, 8, "Maximum size (%)", max_size);
    add_row(animation, 9, "_Trail length (ms)", trail);

    const char *icon_labels[] = {
        "Skull and crossbones", "Skull", "Anarchy symbol", "Flat-top lightning bolt",
        "X and O", "Flags", "Matrix-style symbols", "Smiley face",
        "Pirate smiley (eyepatch)"
    };
    GtkWidget *icons[ICON_STYLE_COUNT];
    for (int i = 0; i < ICON_STYLE_COUNT; ++i) {
        icons[i] = gtk_check_button_new();
        GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget *preview = gtk_drawing_area_new();
        GtkWidget *label = gtk_label_new(icon_labels[i]);
        gtk_widget_set_size_request(preview, 24, 24);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        gtk_widget_set_hexpand(label, TRUE);
        g_signal_connect(preview, "draw", G_CALLBACK(draw_style_icon), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(row), preview, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(row), label, TRUE, TRUE, 0);
        gtk_container_add(GTK_CONTAINER(icons[i]), row);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(icons[i]), (settings.icon_styles & (1u << i)) != 0);
        gtk_grid_attach(icon_styles, icons[i], 0, i, 1, 1);
    }
    for (int i = 0; i < ICON_STYLE_COUNT; ++i)
        g_signal_connect(icons[i], "toggled", G_CALLBACK(icon_toggled), icons);

    add_row(colors, 0, "Color _mode", mode);
    add_row(colors, 1, "_Selected color", color);

    add_row(background, 0, "_Background", background_mode);
    add_row(background, 1, "Background _color", background_color);
    add_row(background, 2, "Background _image", background_image);

    add_row(controls, 0, "_Monitors", monitor);
    add_row(controls, 1, "E_xit hotkey", key);

    gtk_widget_show_all(dialog);
    while (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        settings.key = shortcut.settings.key;
        settings.modifiers = shortcut.settings.modifiers;
        settings.icon_styles = 0;
        for (int i = 0; i < ICON_STYLE_COUNT; ++i) {
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(icons[i])))
                settings.icon_styles |= 1u << i;
        }
        settings.count = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(count));
        settings.speed_px = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(speed));
        settings.randomize_speed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(randomize_speed));
        settings.min_speed_px = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(min_speed));
        settings.max_speed_px = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(max_speed));
        settings.size_percent = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(size));
        settings.randomize_size = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(randomize_size));
        settings.min_size_percent = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(min_size));
        settings.max_size_percent = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(max_size));
        settings.trail_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(trail));
        settings.color_mode = gtk_combo_box_get_active(GTK_COMBO_BOX(mode));
        settings.color = chosen_color(color);
        settings.background_mode = gtk_combo_box_get_active(GTK_COMBO_BOX(background_mode));
        settings.background_color = chosen_color(background_color);
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(background_image));
        if (filename) {
            SDL_strlcpy(settings.background_image, filename, sizeof(settings.background_image));
            g_free(filename);
        }
        GError *error = NULL;
        if (save_settings(settings, &error))
            break;
        GtkWidget *message = gtk_message_dialog_new(GTK_WINDOW(dialog), GTK_DIALOG_MODAL,
            GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", error->message);
        gtk_dialog_run(GTK_DIALOG(message));
        gtk_widget_destroy(message);
        g_clear_error(&error);
    }
    gtk_widget_destroy(dialog);
    if (video_ready)
        SDL_Quit();
    return EXIT_SUCCESS;
}
