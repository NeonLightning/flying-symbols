#!/bin/sh
set -eu

bin_dir=${XDG_BIN_HOME:-"$HOME/.local/bin"}
while [ "$#" -gt 0 ]; do
    case "$1" in
        --bin-dir)
            [ "$#" -ge 2 ] || { printf '%s\n' 'Missing directory after --bin-dir.' >&2; exit 2; }
            bin_dir=$2
            shift 2
            ;;
        --help|-h)
            printf '%s\n' 'Usage: flyingsymbols-installer.run [--bin-dir DIRECTORY]'
            exit 0
            ;;
        *) printf 'Unknown option: %s\n' "$1" >&2; exit 2 ;;
    esac
done

for command in awk tail tar xz install; do
    command -v "$command" >/dev/null 2>&1 || {
        printf 'Required installer utility is missing: %s\n' "$command" >&2
        exit 1
    }
done

marker_line=$(awk '$0 == "__FLYINGSYMBOLS_APP_PAYLOAD__" { print NR + 1; exit }' "$0")
[ -n "$marker_line" ] || { printf '%s\n' 'Installer payload marker is missing.' >&2; exit 1; }
work=$(mktemp -d "${TMPDIR:-/tmp}/flyingsymbols-installer.XXXXXX")
trap 'rm -rf -- "$work"' EXIT
tail -n +"$marker_line" "$0" | xz -dc | tar -xf - -C "$work"
test -x "$work/flyingsymbols" || { printf '%s\n' 'The app payload is incomplete.' >&2; exit 1; }

install -D -m 755 "$work/flyingsymbols" "$bin_dir/flyingsymbols"
printf 'Installed screensaver: %s/flyingsymbols\n' "$bin_dir"
printf '%s\n' 'Run flyingsymbols --config to open settings.'
printf '%s\n' 'Run flyingsymbols --end to close a running screensaver.'
exit 0
