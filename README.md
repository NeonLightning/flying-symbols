# Flying Symbols

Flying Symbols is a fullscreen symbol screensaver with a configurable Plasma 6 lockscreen wallpaper.

Run `./flyingsymbols` to start it, `./flyingsymbols --config` to edit settings, or `./flyingsymbols --end` to close a running instance. The color options include the original Pride rainbow and Pride flags, which shuffles 30 pride flag palettes and deals them out without repeats until reshuffling.

## Installers

- `flyingsymbols-installer.run` installs only the app to `~/.local/bin/flyingsymbols`.
- `flyingsymbols-lockscreen-installer.run` installs and selects only the Plasma lockscreen wallpaper.

Build them with `./package-installer.sh` and `./package-lockscreen-installer.sh` after building the AppImage and updating the Plasma package.

## Source files

- `flying-symbols.c`, `settings.c`, `settings.h`, `icon-styles.h`, and `pride-flags.h` contain the app source.
- `plasma/` contains the integrated Plasma wallpaper package and its pride flag artwork.
- `generate-pride-flags.py` regenerates the flag artwork and C palette table.
- `install-lockscreen.sh` installs or updates the wallpaper package for the current user.
- `assets/` contains the small Matrix glyph font subset and its license.

`package-appimage.sh` builds the standalone executable from an AppImage Type 2 runtime and the system development libraries. The resulting AppImage bundles application libraries and assets; it uses the host's C runtime and graphics drivers.

## Screenshots

Captured from the standalone app at 1600×900. Each setup uses a 256 ms trail; randomized motion means each capture differs.

| Pride flags (random) | Pride rainbow |
| --- | --- |
| <img src="screenshots/pride-flags.png" width="640" alt="Flying Symbols using shuffled pride flag palettes"> | <img src="screenshots/pride-rainbow.png" width="640" alt="Flying Symbols using the Pride rainbow palette"> |
| 45 icons, all styles, random speeds and sizes, dark solid background | 55 skull and vector icons, Pride rainbow, random speeds, deep purple background |

| Color cycle | Multicolor and random background |
| --- | --- |
| <img src="screenshots/color-cycle.png" width="640" alt="Flying Symbols using color cycle with Matrix and flag styles"> | <img src="screenshots/multicolor-random-background.png" width="640" alt="Flying Symbols with multicolor icons and a random background"> |
| 60 X/O, flag, and Matrix icons; color cycle; randomized speed and size | 55 icons across all styles; multicolor; random background |

| Single color and solid background |
| --- |
| <img src="screenshots/single-color-solid-background.png" width="640" alt="Flying Symbols using single color on a blue solid background"> |
| 45 skull, anarchy, and lightning icons; selected icon color; solid blue background |
