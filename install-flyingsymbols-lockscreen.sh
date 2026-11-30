#!/bin/sh
set -eu

if [ "$#" -gt 1 ]; then
    printf '%s\n' 'Usage: flyingsymbols-lockscreen-installer.run [--help]' >&2
    exit 2
fi
if [ "$#" -eq 1 ]; then
    if [ "$1" = --help ] || [ "$1" = -h ]; then
        printf '%s\n' 'Usage: flyingsymbols-lockscreen-installer.run'
        exit 0
    fi
    printf 'Unknown option: %s\n' "$1" >&2
    exit 2
fi

for command in awk tail tar xz kpackagetool6 kwriteconfig6; do
    command -v "$command" >/dev/null 2>&1 || {
        printf 'Required lockscreen installer tool is missing: %s\n' "$command" >&2
        exit 1
    }
done

marker_line=$(awk '$0 == "__FLYINGSYMBOLS_LOCKSCREEN_PAYLOAD__" { print NR + 1; exit }' "$0")
[ -n "$marker_line" ] || { printf '%s\n' 'Installer payload marker is missing.' >&2; exit 1; }
work=$(mktemp -d "${TMPDIR:-/tmp}/flyingsymbols-lockscreen.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
tail -n +"$marker_line" "$0" | xz -dc | tar -xf - -C "$work"
test -f "$work/plasma/metadata.json" || {
    printf '%s\n' 'The Plasma lockscreen package is incomplete.' >&2
    exit 1
}
"$work/install-lockscreen.sh"
exit 0
