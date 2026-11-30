#!/bin/sh
set -eu

package_id=org.neonlightning.flyingsymbols
old_package_id=org.neonlightning.flyingskulls
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
package="$project_dir/plasma"

for tool in kpackagetool6 kwriteconfig6; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        printf 'Required Plasma 6 tool is missing: %s\n' "$tool" >&2
        exit 1
    fi
done

if [ ! -f "$package/metadata.json" ]; then
    printf 'The Flying Symbols wallpaper package is missing: %s\n' "$package" >&2
    exit 1
fi

if kpackagetool6 --type Plasma/Wallpaper --show "$package_id" >/dev/null 2>&1; then
    kpackagetool6 --type Plasma/Wallpaper --upgrade "$package"
else
    kpackagetool6 --type Plasma/Wallpaper --install "$package"

    # Preserve this user's settings when moving from the previous package ID.
    old_settings='IconStyles IconCount SkullCount SpeedPixelsPerSecond RandomizeSpeed MinimumSpeedPixelsPerSecond MaximumSpeedPixelsPerSecond SpeedPercent SizePercent RandomizeSize MinimumSizePercent MaximumSizePercent TrailMilliseconds ColorMode Multicolor BackgroundMode BackgroundColor BackgroundImage IconColor SkullColor'
    for key in $old_settings; do
        value=$(kreadconfig6 --file kscreenlockerrc --group Greeter --group Wallpaper \
            --group "$old_package_id" --group General --key "$key" --default '')
        if [ -n "$value" ]; then
            kwriteconfig6 --file kscreenlockerrc --group Greeter --group Wallpaper \
                --group "$package_id" --group General --key "$key" "$value"
        fi
    done
fi

kwriteconfig6 --file kscreenlockerrc --group Greeter --key WallpaperPlugin "$package_id"
if kpackagetool6 --type Plasma/Wallpaper --show "$old_package_id" >/dev/null 2>&1; then
    kpackagetool6 --type Plasma/Wallpaper --remove "$old_package_id"
fi
printf '%s\n' 'Flying Symbols is selected as your Plasma lock-screen wallpaper.'
