# Flying Symbols

Flying Symbols is a fullscreen symbol screensaver with a configurable Plasma 6 lockscreen wallpaper.

Run `./flyingsymbols` to start it, `./flyingsymbols --config` to edit settings, or `./flyingsymbols --end` to close a running instance.

## Installers

- `flyingsymbols-installer.run` installs only the app to `~/.local/bin/flyingsymbols`.
- `flyingsymbols-lockscreen-installer.run` installs and selects only the Plasma lockscreen wallpaper.

Build them with `./package-installer.sh` and `./package-lockscreen-installer.sh` after building the AppImage and updating the Plasma package.

## Source files

- `flying-symbols.c`, `settings.c`, `settings.h`, and `icon-styles.h` contain the app source.
- `plasma/` contains the integrated Plasma wallpaper package.
- `install-lockscreen.sh` installs or updates the wallpaper package for the current user.
- `assets/` contains the small Matrix glyph font subset and its license.

`package-appimage.sh` builds the standalone executable from an AppImage Type 2 runtime and the system development libraries. The resulting AppImage bundles application libraries and assets; it uses the host's C runtime and graphics drivers.

The Plasma wallpaper uses a small Qt Quick renderer in `plasma/renderer/`. It paints each symbol and its trail within one native item. The lockscreen installer includes a prebuilt Qt 6.12 renderer for this system. To rebuild it for another Qt 6 installation, use that system's Qt development packages:

```sh
cmake -S plasma/renderer -B build/renderer -DCMAKE_BUILD_TYPE=Release
cmake --build build/renderer
```

Copy the resulting `libflyingsymbolsrenderer.so` into `plasma/contents/ui/org/neonlightning/flyingsymbols/renderer/` before rebuilding the lockscreen installer.
