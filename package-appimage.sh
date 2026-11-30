#!/bin/sh
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    printf '%s\n' 'Usage: package-appimage.sh APPIMAGE_RUNTIME [OUTPUT]' >&2
    exit 2
fi

runtime=$(realpath -- "$1")
project=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
output=$(realpath -m -- "${2:-$project/flyingsymbols}")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
appdir="$work/AppDir"
usr="$appdir/usr"
lib="$usr/lib"
docs="$usr/share/doc/flying-symbols"

[ "$(uname -m)" = x86_64 ] || { printf '%s\n' 'This package target is for x86-64.' >&2; exit 1; }
[ "$(od -An -t x1 -j 8 -N 3 "$runtime" | tr -d ' \n')" = 414902 ] ||
    { printf '%s\n' 'Expected an AppImage Type 2 runtime.' >&2; exit 1; }
install -d "$usr/bin" "$lib/pixbuf-loaders" "$usr/share/fonts" "$docs" "$usr/etc" \
    "$usr/share/X11/locale/en_US.UTF-8"
make -B -C "$project" OUTPUT="$usr/bin/flyingsymbols"
strip --strip-unneeded "$usr/bin/flyingsymbols"

# Leave libc and graphics-driver interfaces on the desktop host.
bundle_dependencies() {
    ldd "$1" > "$work/dependencies"
    if grep -q 'not found' "$work/dependencies"; then
        cat "$work/dependencies" >&2
        return 1
    fi
    awk '$2 == "=>" && $3 ~ /^\// {print $1, $3}' "$work/dependencies" |
        while read -r soname path; do
            case "$soname" in
                libc.so.*|libm.so.*|libpthread.so.*|libdl.so.*|librt.so.*|libresolv.so.*|libutil.so.*|libnss_*.so.*|\
                libGL.so.*|libGLX.so.*|libGLdispatch.so.*|libEGL.so.*|libGLESv*.so.*|libvulkan.so.*|\
                libdrm.so.*|libgbm.so.*|libwayland-*.so.*|libxcb*.so.*|libX11*.so.*)
                    continue
                    ;;
            esac
            if [ ! -e "$lib/$soname" ]; then
                cp -L -- "$path" "$lib/$soname"
                printf '%s\n' "$path" >> "$work/bundled-files"
            fi
        done
}

bundle_dependencies "$usr/bin/flyingsymbols"
loader_dir=$(pkg-config --variable=gdk_pixbuf_moduledir gdk-pixbuf-2.0)
loader_query=$(pkg-config --variable=gdk_pixbuf_query_loaders gdk-pixbuf-2.0)
for loader in "$loader_dir"/*.so; do
    cp -L -- "$loader" "$lib/pixbuf-loaders/"
    printf '%s\n' "$loader" >> "$work/bundled-files"
    bundle_dependencies "$loader"
done
"$loader_query" "$loader_dir"/*.so |
    sed "s|^\"$loader_dir/|\"/proc/self/fd/8/usr/lib/pixbuf-loaders/|" > "$usr/etc/pixbuf.cache"
grep -q '/proc/self/fd/8/usr/lib/pixbuf-loaders/libpixbufloader-svg.so' "$usr/etc/pixbuf.cache"

for font in /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf; do
    cp -- "$font" "$usr/share/fonts/"
    printf '%s\n' "$font" >> "$work/bundled-files"
done
cp -- "$project/assets/NotoSansCJK-Matrix.otf" "$usr/share/fonts/"
printf '%s\n' /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc >> "$work/bundled-files"
cp -- /usr/share/X11/locale/en_US.UTF-8/Compose "$usr/share/X11/locale/en_US.UTF-8/Compose"
printf '%s\n' /usr/share/X11/locale/en_US.UTF-8/Compose >> "$work/bundled-files"

if [ -d /usr/share/icons/Adwaita ]; then
    install -d "$usr/share/icons"
    cp -a /usr/share/icons/Adwaita "$usr/share/icons/"
    printf '%s\n' /usr/share/icons/Adwaita/index.theme >> "$work/bundled-files"
fi
if [ -r /usr/share/glib-2.0/schemas/gschemas.compiled ]; then
    install -D /usr/share/glib-2.0/schemas/gschemas.compiled "$usr/share/glib-2.0/schemas/gschemas.compiled"
fi

if command -v dpkg-query >/dev/null 2>&1; then
    while IFS= read -r path; do
        { dpkg-query -S "$path" 2>/dev/null || dpkg-query -S "/usr$path" 2>/dev/null || true; } |
            sed 's/:[^: ]\+: .*//; s/: .*//'
    done < "$work/bundled-files" | sort -u > "$work/packages"
    while IFS= read -r package; do
        if [ -r "/usr/share/doc/$package/copyright" ]; then
            install -D "/usr/share/doc/$package/copyright" "$docs/licenses/$package"
        fi
        dpkg-query -W -f='${Package}\t${Version}\n' "$package"
    done < "$work/packages" > "$docs/bundled-packages.tsv"
    if [ -d /usr/share/common-licenses ]; then
        cp -a /usr/share/common-licenses "$docs/"
    fi
fi
if [ -r "$runtime.LICENSE" ]; then
    cp -- "$runtime.LICENSE" "$docs/AppImage-runtime.LICENSE"
fi

cat > "$usr/etc/fonts.conf" <<'FONTS'
<?xml version="1.0"?>
<!DOCTYPE fontconfig SYSTEM "urn:fontconfig:fonts.dtd">
<fontconfig>
    <dir prefix="relative">../share/fonts</dir>
    <cachedir prefix="xdg">fontconfig</cachedir>
    <alias><family>sans-serif</family><prefer><family>DejaVu Sans</family></prefer></alias>
</fontconfig>
FONTS

cat > "$appdir/AppRun" <<'APPRUN'
#!/bin/sh
set -eu
appdir=${APPDIR:-$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)}
usr="$appdir/usr"
# Pixbuf loader paths use this directory descriptor so the cache is relocatable.
exec 8<"$appdir"
export LD_LIBRARY_PATH="$usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export FONTCONFIG_FILE="$usr/etc/fonts.conf"
export FLYINGSYMBOLS_FONT_DIR="$usr/share/fonts"
export GDK_PIXBUF_MODULE_FILE="$usr/etc/pixbuf.cache"
export XCOMPOSEFILE="$usr/share/X11/locale/en_US.UTF-8/Compose"
export XDG_DATA_DIRS="$usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
if [ -r "$usr/share/glib-2.0/schemas/gschemas.compiled" ]; then
    export GSETTINGS_SCHEMA_DIR="$usr/share/glib-2.0/schemas"
fi
exec "$usr/bin/flyingsymbols" "$@"
APPRUN
chmod +x "$appdir/AppRun"

cat > "$appdir/flyingsymbols.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Flying Symbols
Exec=flyingsymbols
Icon=flyingsymbols
Categories=Graphics;
DESKTOP
cp -- "$project/plasma/contents/ui/skull-only.svg" "$appdir/flyingsymbols.svg"
ln -s flyingsymbols.svg "$appdir/.DirIcon"

mksquashfs "$appdir" "$work/payload.squashfs" -noappend -all-root -comp zstd -Xcompression-level 22 -processors 2 -no-progress
result=$(mktemp -- "$output.tmp.XXXXXX")
trap 'rm -rf -- "$work"; rm -f -- "$result"' EXIT
cat -- "$runtime" "$work/payload.squashfs" > "$result"
chmod 755 "$result"
test "$("$result" --appimage-offset)" -eq "$(wc -c < "$runtime")"
mv -f -- "$result" "$output"
printf 'Packaged %s\n' "$output"
